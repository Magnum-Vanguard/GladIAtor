#ifndef GLADIATOR_RNG_H
#define GLADIATOR_RNG_H

#include <stdint.h>

/*
 * PCG32 con semilla de 64 bits. Reemplaza a rand(): misma secuencia en toda
 * plataforma y compilador. Cada Rng es independiente (un estado por arena /
 * por agente), sin estado global.
 */

typedef struct {
    uint64_t state;
    uint64_t inc;
} Rng;

void     rng_seed(Rng *r, uint64_t seed);
uint32_t rng_next(Rng *r);                    /* 32 bits uniformes */
uint32_t rng_below(Rng *r, uint32_t bound);   /* [0, bound) sin sesgo */
int      rng_range(Rng *r, int lo, int hi);   /* [lo, hi] inclusive */

#endif
