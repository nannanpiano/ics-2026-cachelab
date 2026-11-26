/*
 * solver.c - Cache Lab Bonus: reverse-engineer a cache.
 * solve() is called once per mystery cache. See solver.h and README.md.
 */
#include <stdio.h>
#include "solver.h"

#define MAX_LINES 16
#define POLICY_STEPS 20000

/* fits - load n blocks with the given stride, return 1 if a second pass hits */
static int fits(int n, int shift)
{
    int i;

    cache_flush();
    for (i = 0; i < n; i++)
        cache_load((uint32_t)i << shift);
    for (i = 0; i < n; i++)
        if (!cache_load((uint32_t)i << shift))
            return 0;
    return 1;
}

/* A software model of one set with LRU or FIFO replacement */
typedef struct {
    int policy;
    int valid[MAX_LINES];
    int tag[MAX_LINES];
    unsigned stamp[MAX_LINES];  /* LRU: last access, FIFO: fill time */
    unsigned now;
} model_t;

static void model_reset(model_t *m, int policy)
{
    int i;

    m->policy = policy;
    m->now = 0;
    for (i = 0; i < MAX_LINES; i++) {
        m->valid[i] = 0;
        m->tag[i] = 0;
        m->stamp[i] = 0;
    }
}

/* model_access - simulate one access in a set of E lines, return 1 on hit */
static int model_access(model_t *m, int E, int tag)
{
    int i, victim = -1;

    m->now++;
    for (i = 0; i < E; i++)
        if (m->valid[i] && m->tag[i] == tag) {
            if (m->policy == POLICY_LRU)
                m->stamp[i] = m->now;
            return 1;
        }
    for (i = 0; i < E; i++)
        if (!m->valid[i]) {
            victim = i;               /* lowest-numbered invalid line */
            break;
        }
    if (victim < 0) {
        victim = 0;
        for (i = 1; i < E; i++)
            if (m->stamp[i] < m->stamp[victim])
                victim = i;
    }
    m->valid[victim] = 1;
    m->tag[victim] = tag;
    m->stamp[victim] = m->now;
    return 0;
}

static model_t lru_model, fifo_model;

void solve(void)
{
    int b = 0, s = 0, E = 0, n, t, policy, write_allocate;
    int step, blk, actual, lru_ok, fifo_ok;
    unsigned seed = 12345u;

    /* 1. Block size */
    cache_flush();
    cache_load(0);
    while (b < 31 && cache_load(1u << b))
        b++;

    /* 2. Lines per set: all blocks at stride 2^(b+9) share set 0 */
    for (n = 1; n <= MAX_LINES + 1; n++) {
        if (!fits(n, b + 9))
            break;
        E = n;
    }

    /* 3. Set index bits: smallest stride at which E + 1 blocks conflict */
    for (t = 1; t <= 9; t++)
        if (!fits(E + 1, b + t)) {
            s = t;
            break;
        }

    /* 4. Write allocate: does a store miss bring the block in? */
    cache_flush();
    cache_store(0);
    write_allocate = cache_load(0);

    /* 5. Replacement policy */
    policy = POLICY_LRU;
    if (E > 1) {
        cache_flush();
        model_reset(&lru_model, POLICY_LRU);
        model_reset(&fifo_model, POLICY_FIFO);
        lru_ok = fifo_ok = 1;
        for (step = 0; step < POLICY_STEPS && (lru_ok || fifo_ok); step++) {
            seed = seed * 1103515245u + 12345u;
            blk = (int)((seed >> 16) % (unsigned)(E + 1));
            actual = cache_load((uint32_t)blk << (b + s));
            if (model_access(&lru_model, E, blk) != actual)
                lru_ok = 0;
            if (model_access(&fifo_model, E, blk) != actual)
                fifo_ok = 0;
        }
        if (lru_ok)
            policy = POLICY_LRU;
        else if (fifo_ok)
            policy = POLICY_FIFO;
        else
            policy = POLICY_RANDOM;
    }

    printf("b=%d s=%d E=%d policy=%d write_allocate=%d\n",
           b, s, E, policy, write_allocate);
    report(b, s, E, policy, write_allocate);
}
