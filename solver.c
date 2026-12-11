/*
 * solver.c - Cache Lab Bonus: reverse-engineer an unknown cache.
 *
 * solve() is called once per mystery cache.  See solver.h and README.md.
 *
 * The cache exposes only hit/miss results, so every parameter is measured
 * with access patterns whose outcome is known for every allowed value.
 */
#include "solver.h"

/*
 * Blocks that are 2^9 apart always land in the same set, because
 * s <= 9 and the set index is a suffix of the block number.  This lets us
 * build a batch of blocks that contend for a single set without knowing s.
 */
#define SET_STRIDE_BITS 9
#define MAX_E 16
#define POLICY_TRIALS 256

static unsigned int set_stride(int b)
{
    return 1u << (b + SET_STRIDE_BITS);
}

/*
 * The first block offset whose access misses is the block size.
 * Addresses 1, 2, 4, ... inside block 0 all hit until 2^b is reached.
 */
static int detect_b(void)
{
    int b = 0;

    cache_flush();
    cache_load(0);
    while (b < 31 && cache_load(1u << b))
        b++;
    return b;
}

/*
 * Load K blocks that all map to one set, then read them again.  While
 * K <= E every block fits, so the second pass hits every time.  At
 * K = E + 1 one block must have been evicted, so some access misses.
 * This holds for LRU, FIFO and RANDOM alike.
 */
static int detect_E(int b)
{
    unsigned int stride = set_stride(b);
    int k, j, hits;

    for (k = 1; k <= MAX_E + 1; k++) {
        cache_flush();
        for (j = 0; j < k; j++)
            cache_load((unsigned int)j * stride);
        hits = 0;
        for (j = 0; j < k; j++)
            hits += cache_load((unsigned int)j * stride);
        if (hits != k)
            return k - 1;
    }
    return MAX_E;
}

/*
 * Blocks i*2^i apart share a set when i >= s and are in distinct sets
 * otherwise.  With E + 1 blocks, the second pass hits every time while
 * i < s (a set holds at most ceil((E+1)/2) <= E of them), and misses at
 * least once once all blocks collide.
 */
static int detect_s(int b, int E)
{
    int i, j;

    for (i = 1; i <= 9; i++) {
        unsigned int stride = 1u << (b + i);
        cache_flush();
        for (j = 0; j <= E; j++)
            cache_load((unsigned int)j * stride);
        for (j = 0; j <= E; j++) {
            if (!cache_load((unsigned int)j * stride))
                return i;
        }
    }
    return 9;
}

/*
 * Fill one set with E blocks, touch the oldest block, then add one new
 * block.  LRU evicts the second-oldest block, so the touched block is
 * still there; FIFO evicts the touched block itself.  RANDOM sometimes
 * does either, so repeated trials separate it from the deterministic
 * policies.
 */
static int detect_policy(int b, int E)
{
    unsigned int stride = set_stride(b);
    int trial, j, hits = 0;

    if (E == 1)
        return POLICY_LRU;              /* not graded */

    for (trial = 0; trial < POLICY_TRIALS; trial++) {
        cache_flush();
        for (j = 0; j < E; j++)
            cache_load((unsigned int)j * stride);
        cache_load(0);                  /* hit: refreshes LRU only */
        cache_load((unsigned int)E * stride);   /* newcomer */
        hits += cache_load(0);
    }
    if (hits == POLICY_TRIALS)
        return POLICY_LRU;
    if (hits == 0)
        return POLICY_FIFO;
    return POLICY_RANDOM;
}

/*
 * A store miss, followed by a load of the same block.  With write
 * allocate the store brought the block in, so the load hits; without it
 * the load misses.
 */
static int detect_write_allocate(void)
{
    cache_flush();
    cache_store(0);
    return cache_load(0);
}

void solve(void)
{
    int b = detect_b();
    int E = detect_E(b);
    int s = detect_s(b, E);
    int policy = detect_policy(b, E);
    int write_allocate = detect_write_allocate();

    report(b, s, E, policy, write_allocate);
}
