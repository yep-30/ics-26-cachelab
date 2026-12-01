/*
 * solver.c - Lab4 Bonus: reverse-engineer a mystery cache.
 *
 * 32-bit addresses; cache = 2^s sets x E lines x 2^b bytes; the set index is
 * bits [b, b+s) of the address, so the block at address t*2^(b+q) lands in
 *   set 0                    if q >= s,
 *   set t mod 2^(s-q)        if q < s.
 * That is the only fact used below.
 *
 * b: flush, load 0, then probe 1<<k, k = 0,1,... . While k < b the probe is
 *    still inside block 0 (hit). At k = b it is block 1, which is a different
 *    set because s >= 1, so block 0 survived and the probe misses.
 *
 * E: with q = 9 all probed blocks share set 0 (s <= 9), so the first L whose
 *    reload misses is E + 1, whatever the replacement policy: E + 1 distinct
 *    blocks cannot fit into E lines.
 *
 * s: at L = E + 1, a q < s spreads the blocks over 2^(s-q) >= 2 sets, each
 *    holding at most ceil((E+1)/2) <= E of them, so every reload hits; a
 *    q >= s puts them all in set 0 and the reload misses. The smallest q
 *    that misses is therefore s.
 *
 * write_allocate: flush, store X, load X. A hit means the store miss brought
 *    the block in.
 *
 * policy (E > 1): fill blocks 0..E-1, touch block 0, load block E to force a
 *    replacement, then test blocks 0 and 1. LRU must keep 0 and drop 1; FIFO
 *    (insertion order, hits ignored) must drop 0 and keep 1. Repeating the
 *    trial TR times makes RANDOM imitate either answer with probability
 *    (1/16)^TR, so any mixed outcome is classified as RANDOM.
 */
#include "solver.h"

#define EMAX 16      /* largest possible associativity */
#define QMAX 9       /* largest possible set index bits */
#define TR   3000    /* policy trials */

static unsigned stride_at(int b, int q)
{
    return 1u << (b + q);
}

/* Load L blocks at spacing 2^(b+q), then reload them. 1 = some reload
 * missed (so those blocks overflowed a set), 0 = all hit. */
static int fill_then_miss(int b, int q, int L)
{
    unsigned st = stride_at(b, q);
    int t;

    cache_flush();
    for (t = 0; t < L; t++)
        cache_load((uint32_t)((unsigned)t * st));
    for (t = 0; t < L; t++) {
        if (!cache_load((uint32_t)((unsigned)t * st)))
            return 1;
    }
    return 0;
}

void solve(void)
{
    int b, s, E, q, L, policy, wa, trial, h0 = 0, h1 = 0;
    unsigned st;

    /* --- block offset bits b --- */
    cache_flush();
    cache_load(0);
    b = 0;
    while (b < 31 && cache_load(1u << b))
        b++;
    if (b < 3)
        b = 3;                 /* spec range is 3..7 */

    /* --- associativity E from an all-set-0 probe (q = QMAX >= s) --- */
    E = EMAX;
    for (L = 1; L <= EMAX + 1; L++) {
        if (fill_then_miss(b, QMAX, L)) {
            E = L - 1;
            break;
        }
    }

    /* --- set index bits s: smallest q whose E+1 blocks collide --- */
    s = QMAX;
    for (q = 1; q <= QMAX; q++) {
        if (fill_then_miss(b, q, E + 1)) {
            s = q;
            break;
        }
    }

    /* --- write allocate --- */
    st = 1u << 20;
    cache_flush();
    cache_store(st);
    wa = cache_load(st) ? 1 : 0;

    /* --- replacement policy --- */
    policy = POLICY_LRU;       /* not graded when E == 1 */
    if (E > 1) {
        st = stride_at(b, s);
        for (trial = 0; trial < TR; trial++) {
            int t;

            cache_flush();
            for (t = 0; t < E; t++)
                cache_load((uint32_t)((unsigned)t * st));
            cache_load(0);                                /* touch block 0 */
            cache_load((uint32_t)((unsigned)E * st));     /* force eviction */
            /* Check block 1 before block 0: a block-0 miss below would
             * reload block 0 and evict another line, corrupting the answer
             * for block 1. LRU evicted 1 (block 1 miss, block 0 hit);
             * FIFO evicted 0 (block 1 hit, block 0 miss). */
            if (cache_load(st))
                h1++;
            if (cache_load(0))
                h0++;
        }
        if (h0 == TR && h1 == 0)
            policy = POLICY_LRU;
        else if (h0 == 0 && h1 == TR)
            policy = POLICY_FIFO;
        else
            policy = POLICY_RANDOM;
    }

    report(b, s, E, policy, wa);
}
