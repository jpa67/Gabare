/* SPDX-License-Identifier: GPL-3.0-only
 * (Gabare 0.10) after Felucca 1.8.1's tests/c1_host.h (gospodindilly-ops, GPL-3.0), itself after Jangada's
 * (github.com/zednaked/jangada, GPL-3.0) */
/* The second core on the computer: a thread plays core 1 (hal/fm1_cpu1.h) and renders the tracks kawa_seq.c app_audio
 * hands it, at the same time as the main thread renders the others. Included before the firmware by
 * tests/dualcore_test.c (tests/run_dualcore_test.sh). Built with -fsanitize=thread, any state two tracks share while
 * they render is reported as a race.
 * env C1_MASK: which tracks go to the thread each block: "auto" (kawa_seq.c trk_split, the firmware's choice, on
 * costs made up from the engines: the computer's clock does not move within a block), "rot" (the default: every split
 * in turn, block by block), or a fixed mask (1..63) */
#include <pthread.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

static pthread_mutex_t c1h_mu = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t c1h_cv = PTHREAD_COND_INITIALIZER;
static void (*c1h_fn)(uint32_t);
static uint32_t c1h_arg, c1h_job, c1h_done, c1h_up, c1h_blocks, c1h_taken;
static int c1h_off;                                 /* 1: no second core (the reference renders) */

static void *c1h_main(void *x)
{
    (void)x;
    pthread_mutex_lock(&c1h_mu);
    for (;;) {
        void (*fn)(uint32_t);
        uint32_t arg;
        while (c1h_done == c1h_job)
            pthread_cond_wait(&c1h_cv, &c1h_mu);
        fn = c1h_fn;
        arg = c1h_arg;
        pthread_mutex_unlock(&c1h_mu);
        fn(arg);
        pthread_mutex_lock(&c1h_mu);
        c1h_done = c1h_job;
        pthread_cond_broadcast(&c1h_cv);
    }
    return 0;
}

static int c1h_run(void (*fn)(uint32_t), uint32_t arg)
{
    if (!c1h_up) {                                  /* started in the child that renders (the test forks) */
        pthread_t th;
        if (pthread_create(&th, 0, c1h_main, 0))
            return 0;
        c1h_up = 1;
    }
    pthread_mutex_lock(&c1h_mu);
    c1h_fn = fn;
    c1h_arg = arg;
    c1h_job++;
    c1h_taken++;
    pthread_cond_broadcast(&c1h_cv);
    pthread_mutex_unlock(&c1h_mu);
    return 1;
}

static int c1h_wait(void)
{
    pthread_mutex_lock(&c1h_mu);
    while (c1h_done != c1h_job)
        pthread_cond_wait(&c1h_cv, &c1h_mu);
    pthread_mutex_unlock(&c1h_mu);
    return 0;
}

static uint32_t trk_split(void);
static void c1h_costs(void);                        /* (dualcore_test.c: costs from the engines, for "auto") */
static uint32_t c1h_split(void)
{
    static const char *e;
    uint32_t b = c1h_blocks++;
    if (!b)
        e = getenv("C1_MASK");
    if (e && !strcmp(e, "auto")) {
        c1h_costs();
        return trk_split();
    }
    if (e && *e && strcmp(e, "rot"))
        return (uint32_t)atoi(e) & 63u;
    return (b * 11u + 3u) % 64u;                    /* every split in turn (0: one core; 63: all on the thread), not in
                                                     * step with the patterns */
}

#define C1_ON() (!c1h_off)
#define C1_RUN(fn, arg) c1h_run(fn, arg)
#define C1_WAIT() c1h_wait()
#define C1_SPLIT() c1h_split()
