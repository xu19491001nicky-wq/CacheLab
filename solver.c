/*
 * solver.c - Starter for Cache Lab Bonus.
 * solve() is called once per mystery cache. See solver.h and README.md.
 */
#include "solver.h"

void solve(void)
{
    int b = 0;

    /* Load block 0. The first power-of-two offset that misses is its size. */
    cache_flush();
    cache_load(0);
    while (b < 31 && cache_load(1u << b))
        b++;

    /* The largest permitted set period is 2^(7+9), so this stride
       places every probe in one set for every permitted geometry. */
    uint32_t stride = 1u << 16;
    int E, s, n, i, all_hit;
    for (n = 2; n <= 17; ++n) {
        cache_flush();
        for (i = 0; i < n; ++i)
            cache_load((uint32_t)i * stride);
        all_hit = 1;
        for (i = 0; i < n; ++i)
            if (!cache_load((uint32_t)i * stride))
                all_hit = 0;
        if (!all_hit)
            break;
    }
    E = n - 1;

    /* E+1 blocks fit while spread over multiple sets. The first stride
       that overflows a set is exactly its index period, 2^(b+s). */
    for (s = 0; s <= 9; ++s) {
        stride = 1u << (b + s);
        cache_flush();
        for (i = 0; i <= E; ++i)
            cache_load((uint32_t)i * stride);
        all_hit = 1;
        for (i = 0; i <= E; ++i)
            if (!cache_load((uint32_t)i * stride))
                all_hit = 0;
        if (!all_hit)
            break;
    }

    cache_flush();
    cache_store(0);
    int write_allocate = cache_load(0);
    int policy = POLICY_LRU;
    if (E > 1) {
        int matches_lru = 1, matches_fifo = 1;
        /* Fill 0..E-1, refresh 0, insert E. LRU evicts 1, FIFO evicts 0.
           Test each candidate with a fresh fill so readback cannot alter
           the other observation. Repetition distinguishes RANDOM. */
        for (int trial = 0; trial < 64; ++trial) {
            for (int probe = 0; probe < 2; ++probe) {
                cache_flush();
                for (i = 0; i < E; ++i)
                    cache_load((uint32_t)i * stride);
                cache_load(0);
                cache_load((uint32_t)E * stride);
                int hit = cache_load((uint32_t)probe * stride);
                if (hit != (probe == 0))
                    matches_lru = 0;
                if (hit != (probe == 1))
                    matches_fifo = 0;
            }
        }
        policy = matches_lru ? POLICY_LRU :
                 matches_fifo ? POLICY_FIFO : POLICY_RANDOM;
    }
    report(b, s, E, policy, write_allocate);
}
