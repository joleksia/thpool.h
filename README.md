<div align="center">

# thpool.h : single-header library for handling multiple thread jobs in C11

</div>

`thpool.h` is a single-header C11 library, using standard `<threads.h>` and `<stdatomic.h>` libraries, for handling [Thread Pools](https://en.wikipedia.org/wiki/Thread_pool).

```c

#define THPOOL_IMPLEMENTATION
#include "thpool.h"

static int worker(void *);

int main(void) {
    /* get CPU 'count' */
    size_t count = /* ... */;

    /* create 'thpool' */
    struct
    thpool_s thpool = { 0 };
    if (!thp_create(&thpool, count)) { return (1); }

    /* push some 'worker's into the 'thpool' */
    for (size_t i = 0; i < count; i++) {
        thp_queue(&thpool, 0, (thfunc_t) worker);
    }

    /* ... */

    /* release 'thpool' */
    thp_delete(&thpool);
    return (0);
}


static int worker(void *data) {
    
    /* ... */

}


```

## API:

`thpool.h` brief API overview:

| Data Types| Description |
|-----------|-------------|
| `thfunc_t` | Function pointer used by each job. |
| `struct thjob_s` | Definition of job structure. |
| `struct thpool_s` | Definition of Thread Pool structure. |

| API Call | Description |
|----------|-------------|
| `thp_create(struct thpool_s *, const size_t);` | Prepare new Thread Pool object, allocating n-number of threads. |
| `thp_delete(struct thpool_s *);` | Release Thread Pool's resources, leftover jobs, join threads. |
| `thp_queue(struct thpool_s *, void *, thfunc_t);` | Push new job into the Thread Pool's job queue. `data` may be null. |
| `thp_dequeue(struct thpool_s *, void *);` | Removes evey job that uses `data` object from the job queue. |

## Resources:

- [https://en.wikipedia.org/wiki/Thread_pool](https://en.wikipedia.org/wiki/Thread_pool)
- [https://github.com/Pithikos/C-Thread-Pool](https://github.com/Pithikos/C-Thread-Pool/)

## AI Disclosure:

This project utilized free-tier **Claude 5.5 Sonnet** with **Low Effort** selected.
Usage was limited to quick debugging and handling minor errors and segmentation faults.

## Licence:

This project is licenced under [lgpl-3](./LICENCE).
