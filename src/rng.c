#include "rng.h"

static uint64_t splitmix64(uint64_t *x)
{
    uint64_t z = (*x += 0x9E3779B97F4A7C15ULL);
    z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ULL;
    z = (z ^ (z >> 27)) * 0x94D049BB133111EBULL;
    return z ^ (z >> 31);
}

uint32_t rng_next(Rng *r)
{
    uint64_t old = r->state;
    r->state = old * 6364136223846793005ULL + r->inc;
    uint32_t xorshifted = (uint32_t)(((old >> 18u) ^ old) >> 27u);
    uint32_t rot = (uint32_t)(old >> 59u);
    return (xorshifted >> rot) | (xorshifted << ((0u - rot) & 31u));
}

void rng_seed(Rng *r, uint64_t seed)
{
    uint64_t sm = seed;
    uint64_t init_state = splitmix64(&sm);
    uint64_t init_seq = splitmix64(&sm);

    r->state = 0u;
    r->inc = (init_seq << 1u) | 1u;
    rng_next(r);
    r->state += init_state;
    rng_next(r);
}

uint32_t rng_below(Rng *r, uint32_t bound)
{
    if (bound == 0u) return 0u;
    uint32_t threshold = (0u - bound) % bound;
    for (;;) {
        uint32_t v = rng_next(r);
        if (v >= threshold) return v % bound;
    }
}

int rng_range(Rng *r, int lo, int hi)
{
    if (hi <= lo) return lo;
    return lo + (int)rng_below(r, (uint32_t)(hi - lo + 1));
}
