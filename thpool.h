#if defined (__cplusplus)
# pragma once
#endif
#
#if !defined (_thpool_h_)
# define _thpool_h_ 1
#
# /* Define platform macros */
# if defined (__linux__) || \
     defined (__gnu_linux__)
#  define THPOOL_PLATFORM "linux"
#  define THPOOL_PLATFORM_LINUX 1
#
# elif defined (__APPLE__) || \
       defined (__MACH__)
#  define THPOOL_PLATFORM "apple"
#  define THPOOL_PLATFORM_APPLE 1
#
# elif defined (_WIN16)      || \
       defined (_WIN32)      || \
       defined (_WIN64)      || \
       defined (__MINGW32__) || \
       defined (__MINGW64__) || \
       defined (__CYGWIN__)  || \
       defined (__MSYS__)
#  define THPOOL_PLATFORM "windows"
#  define THPOOL_PLATFORM_WINDOWS 1
#
# elif defined (__bsdi__)       || \
       defined (__FreeBSD__)    || \
       defined (__NetBSD__)     || \
       defined (__DragonFly__)  || \
       defined (__MidnightBSD__)
#  define THPOOL_PLATFORM "bsd"
#  define THPOOL_PLATFORM_BSD 1
#
# else
#  error /* No valid platform found */
# endif
#
# /* standard libraries */
# include <stdatomic.h>
# include <threads.h>
#
# if defined (__cplusplus)

extern "C" {

# endif /* __cplusplus */

typedef int (*thfunc_t) (void *);

struct thjob_s {
    /* 'next' : pointer to next 'job' */
    struct
    thjob_s *next;
    
    /* 'func' : pointer to function executed by the 'job' */
    thfunc_t func;

    /* 'data' : pointer to resource used by the 'func' */
    void *data;
};

struct thpool_s {
    /* 'mtx' : pool's thread mutex */
    mtx_t mtx;

    /* 'cnd' : pool's thread condition */
    cnd_t cnd;

    /* 'threads' : vector of threads */
    struct {
        size_t  size;
        thrd_t *data;
    } threads;

    /* 'jobs' : queue of jobs */
    struct {
        size_t size;
        struct
        thjob_s *head,
                *tail;
    } jobs;

    /* 'alive' : atomic boolean storing the liveliness status */
    atomic_bool alive;
};

extern int thp_create(struct thpool_s *, const size_t);

extern int thp_delete(struct thpool_s *);

extern int thp_queue(struct thpool_s *, void *, thfunc_t);

extern int thp_dequeue(struct thpool_s *, void *);

# if defined (__cplusplus)

}

# endif /* __cplusplus */
#
#endif /* _thpool_h_ */
#
#if defined (THPOOL_IMPLEMENTATION)
# if !defined (_thpool_impl_h_)
#  define _thpool_impl_h_ 1
#
# /* standard libraries */
#  include <stdint.h>
#  include <stddef.h>
#  include <stdlib.h>
#  include <string.h>
#
#  if defined (__cplusplus)

extern "C" {

#  endif /* __cplusplus */

/* static API */

static int __thp_pop(struct thpool_s *, struct thjob_s **);

static int __thp_loop(void *);

/* public API */

extern int thp_create(struct thpool_s *self, const size_t size) {
    /* null-check */
    if (!self) { return (0); }

    /* memset 'self' */
    memset(self, 0, sizeof(*self));

    /* create 'mtx' */
    int status = mtx_init(&self->mtx, mtx_plain);
    if (status != thrd_success) {
        thp_delete(self);
        return (0);
    }

    /* create 'cnd' */
    status = cnd_init(&self->cnd);
    if (status != thrd_success) {
        thp_delete(self);
        return (0);
    }

    /* alloc. 'thrd' array */
    thrd_t *thrd = (thrd_t *) calloc(size, sizeof(thrd_t));
    if (!thrd) {
        thp_delete(self);
        return (0);
    }

    /* return to 'threads' */
    self->threads.size = size;
    self->threads.data = thrd;

    /* init. 'thrd's */
    atomic_store(&self->alive, 1);
    for (size_t i = 0; i < size; i++) {
        status = thrd_create(&thrd[i], (thrd_start_t) __thp_loop, self);
        if (status != thrd_success) {
            thp_delete(self);
            return (0);
        }
    }

    /* success */
    return (1);
}


extern int thp_delete(struct thpool_s *self) {
    /* null-check */
    if (!self) { return (0); }

    /* announce 'shutdown' */
    mtx_lock(&self->mtx);
    atomic_store(&self->alive, 0);
    cnd_broadcast(&self->cnd);
    mtx_unlock(&self->mtx);

    /* release 'threads' */
    thrd_t *threads = self->threads.data;
    if (threads) {
        for (size_t i = 0; i < self->threads.size; i++) {
            thrd_t thrd = threads[i];
            if (thrd) {
                thrd_join(thrd, 0);
            }
        }

        free(threads);
    }

    /* release leftover 'jobs' */
    mtx_lock(&self->mtx);
    while (self->jobs.size > 0) {
        /* get 'job' */
        struct
        thjob_s *job = 0;
        __thp_pop(self, &job);

        /* release 'job' */
        free(job);
    }
    mtx_unlock(&self->mtx);

    /* release 'cnd' */
    cnd_destroy(&self->cnd);

    /* release 'mtx' */
    mtx_destroy(&self->mtx);

    /* memset 'self' */
    memset(self, 0, sizeof(*self));

    /* success */
    return (1);
}


extern int thp_queue(struct thpool_s *self, void *data, thfunc_t func) {
    /* null-check */
    if (!self) { return (0); }
    if (!func) { return (0); }

    /* lock 'mtx' */
    mtx_lock(&self->mtx);

    /* alloc. 'job' */
    struct
    thjob_s *job = (struct thjob_s *) calloc(1, sizeof(struct thjob_s));
    if (!job) {
        mtx_unlock(&self->mtx);
        return (0);
    }

    /* prepare 'job' */
    job->next = 0;
    job->func = func;
    job->data = data;

    /* add 'job' to 'jobs' queue */
    switch (self->jobs.size) {
        case (0): {
            self->jobs.size = 1;
            self->jobs.head = self->jobs.tail = job;
        } break;

        default: {
            self->jobs.size++;
            self->jobs.tail->next = job;
            self->jobs.tail = job;
        } break;
    }

    /* signal thread to start executing 'job' */
    cnd_signal(&self->cnd);

    /* unlock 'mtx' */
    mtx_unlock(&self->mtx);

    /* success */
    return (1);
}


extern int thp_dequeue(struct thpool_s *self, void *data) {
    /* null-check */
    if (!self) { return (0); }

    /* count of 'drop'-ped jobs */
    int drop = 0;

    /* lock 'mtx' */
    mtx_lock(&self->mtx);

    /* dequeue 'job' that holds 'data' */
    struct
    thjob_s *curr = 0, 
            *next = 0,
            *prev = 0;
    for (curr = self->jobs.head; curr; curr = next) {
        /* prepare 'next' in advance */
        next = curr->next;

        /* case : 'data' found */
        if (curr->data == data) {
            /* re-position 'head' */
            if (prev) {
                prev->next = next;
            } else {
                self->jobs.head = next;
            }

            /* re-position 'tail' */
            if (self->jobs.tail == curr) {
                self->jobs.tail = prev;
            }

            /* release 'curr' job */
            self->jobs.size--; drop++;
            free(curr);
        }

        /* case : 'data' not found */
        else { prev = curr; }
    }

    /* unlock 'mtx' */
    mtx_unlock(&self->mtx);

    /* return 'drop'-ped jobs */
    return (drop);
}

/* static API */

static int __thp_pop(struct thpool_s *self, struct thjob_s **job) {
    /* null-check */
    if (!self) { return (0); }
    
    /* pop 'head' */
    struct
    thjob_s *head = self->jobs.head;
    switch (self->jobs.size) {
        case (0): break; 
        case (1): {
            self->jobs.head = self->jobs.tail = 0;
            self->jobs.size = 0;
        } break;

        default: {
            self->jobs.head = head->next;
            self->jobs.size--;

        } break;
    }

    /* return 'head' */
    if (job) { *job = head; }

    /* success */
    return (1);
}


static int __thp_loop(void *data) {
    /* null-check */
    struct thpool_s *self = (struct thpool_s *) data;
    if (!self) { return (0); }

    /* loop forever... */
    while (1) {
        /* lock 'mtx' */
        mtx_lock(&self->mtx);

        /* wait for upcoming 'jobs'... */
        while (!self->jobs.head) {
            /* liveliness-check */
            if (!atomic_load(&self->alive)) {
                break;
            }

            /* wait for signals... */
            cnd_wait(&self->cnd, &self->mtx);
        }

        /* break if not 'alive' */
        if (!atomic_load(&self->alive)) {
            mtx_unlock(&self->mtx);
            break;
        }

        /* pop the 'job' */
        struct
        thjob_s *job = 0;
        __thp_pop(self, &job);
        
        /* unlock 'mtx' */
        mtx_unlock(&self->mtx);

        /* exec. 'job' */
        if (job) {
            void *func = job->func;
            void *data = job->data;
            if (func) {
                ((thfunc_t) func)(data);
            }

            /* release 'job' */
            free(job);
        }
    }

    /* success */
    return (1);
}

#  if defined (__cplusplus)

}

#  endif /* __cplusplus */
#
# endif /* _thpool_impl_h_ */
#endif /* THPOOL_IMPLEMENTATION */

