# thpool.h : single-header library for handling multiple thread jobs in C11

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

## Resources:

- [https://en.wikipedia.org/wiki/Thread_pool](https://en.wikipedia.org/wiki/Thread_pool)
- [https://github.com/Pithikos/C-Thread-Pool](https://github.com/Pithikos/C-Thread-Pool/)

## AI Disclosure:

This project utilized free-tier **Claude 5.5 Sonnet** with **Low Effort** selected.
Usage was limited to quick debugging and handling minor errors and segmentation faults.

## Licence:

This project is licenced under [lgpl-3](./LICENCE).
