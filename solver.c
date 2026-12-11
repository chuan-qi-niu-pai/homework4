/*
 * solver.c - Cache Lab Bonus: reverse-engineer the mystery cache.
 * solve() is called once per cache. See solver.h and README.md.
 */
#include "solver.h"

void solve(void)
{
    int b, s, E, wa, policy;
    int k, n, t, i;
    uint32_t stride;
    int miss_seen, all_hit, hit_count;

    /* Block offset bits: the first power-of-two offset that misses. */
    b = 0;
    cache_flush();
    cache_load(0);
    while (b < 31 && cache_load(1u << b))
        b++;

    /* Write allocate: after a store miss, does a load hit? */
    cache_flush();
    cache_store(0);
    wa = cache_load(0);

    /*
     * Associativity. With stride 2^(b+9) every block lands in set 0 for
     * any s <= 9. Set 0 holds E blocks; the (E+1)th drives block 0 out.
     * Repeated trials keep RANDOM from being mistaken for a larger E.
     */
    E = 0;
    for (n = 1; n <= 17; n++) {
        miss_seen = 0;
        stride = 1u << (b + 9);
        for (t = 0; t < 60; t++) {
            cache_flush();
            for (i = 0; i < n; i++)
                cache_load((uint32_t)i * stride);
            if (cache_load(0) == 0) {
                miss_seen = 1;
                break;
            }
        }
        if (miss_seen) {
            E = n - 1;
            break;
        }
    }
    if (E == 0)
        E = 16;

    /*
     * Set index bits. For a candidate k, E+1 blocks at stride 2^(b+k):
     * k >= s puts every block in one set (block 0 gets evicted), while
     * k < s spreads them across sets so block 0 always survives.
     */
    s = 1;
    for (k = 8; k >= 1; k--) {
        all_hit = 1;
        stride = 1u << (b + k);
        for (t = 0; t < 100; t++) {
            cache_flush();
            for (i = 0; i <= E; i++)
                cache_load((uint32_t)i * stride);
            if (cache_load(0) == 0) {
                all_hit = 0;
                break;
            }
        }
        if (all_hit) {
            s = k + 1;
            break;
        }
    }

    /*
     * Replacement policy. Fill the set, touch block 0, then bring in one
     * more block. LRU evicts block 1 (block 0 stays), FIFO evicts block 0.
     * RANDOM makes the block-0 revisit vary across trials.
     */
    policy = POLICY_LRU;
    if (E > 1) {
        hit_count = 0;
        stride = 1u << (b + s);
        for (t = 0; t < 100; t++) {
            cache_flush();
            for (i = 0; i < E; i++)
                cache_load((uint32_t)i * stride);
            cache_load(0);
            cache_load((uint32_t)E * stride);
            if (cache_load(0))
                hit_count++;
        }
        if (hit_count == 100)
            policy = POLICY_LRU;
        else if (hit_count == 0)
            policy = POLICY_FIFO;
        else
            policy = POLICY_RANDOM;
    }

    report(b, s, E, policy, wa);
}
