#include "grid.h"

#include <limits.h>
#include <stdlib.h>
#include <string.h>

/* ---- Jerarquía macro ---------------------------------------------------------
 * Nivel 1 agrupa celdas finas de a 7, nivel 2 agrupa sectores de nivel 1 de a 7,
 * etc. Se construye una sola vez al crear la arena. */

static bool build_macro(Grid *g)
{
    const Hex *child = g->hex_of;
    int child_n = g->cell_count;
    Hex *owned = NULL;   /* posiciones de los sectores del nivel anterior */
    Hex *par = NULL;

    for (int lvl = 0; lvl < GRID_MACRO_LEVELS; lvl++) {
        MacroLevel *L = &g->macro[lvl];

        par = malloc((size_t)child_n * sizeof *par);
        if (!par) goto fail;

        int qmin = INT_MAX, qmax = INT_MIN, rmin = INT_MAX, rmax = INT_MIN;
        for (int i = 0; i < child_n; i++) {
            par[i] = hex_parent7(child[i]);
            if (par[i].q < qmin) qmin = par[i].q;
            if (par[i].q > qmax) qmax = par[i].q;
            if (par[i].r < rmin) rmin = par[i].r;
            if (par[i].r > rmax) rmax = par[i].r;
        }
        L->qmin = qmin;
        L->rmin = rmin;
        L->w = qmax - qmin + 1;
        L->h = rmax - rmin + 1;

        size_t slots = (size_t)L->w * (size_t)L->h;
        L->lookup = malloc(slots * sizeof *L->lookup);
        if (!L->lookup) goto fail;
        for (size_t s = 0; s < slots; s++) L->lookup[s] = MACRO_NONE;

        int count = 0;
        for (int i = 0; i < child_n; i++) {
            size_t slot = (size_t)(par[i].r - rmin) * (size_t)L->w + (size_t)(par[i].q - qmin);
            if (L->lookup[slot] == MACRO_NONE) L->lookup[slot] = (uint16_t)count++;
        }
        L->count = count;
        L->sectors = calloc((size_t)count, sizeof *L->sectors);
        if (!L->sectors) goto fail;

        for (int i = 0; i < child_n; i++) {
            size_t slot = (size_t)(par[i].r - rmin) * (size_t)L->w + (size_t)(par[i].q - qmin);
            uint16_t idx = L->lookup[slot];
            MacroSector *s = &L->sectors[idx];
            s->pos = par[i];
            s->parent = MACRO_NONE;
            s->children++;
            if (lvl == 0) g->cells[i].macro = idx;
            else          g->macro[lvl - 1].sectors[i].parent = idx;
        }

        free(owned);
        owned = malloc((size_t)count * sizeof *owned);
        if (!owned) goto fail;
        for (int s = 0; s < count; s++) owned[s] = L->sectors[s].pos;

        free(par);
        par = NULL;
        child = owned;
        child_n = count;
    }
    free(owned);
    return true;

fail:
    free(par);
    free(owned);
    return false;
}

/* ---- API --------------------------------------------------------------------- */

bool grid_create(Grid *g, int radius)
{
    memset(g, 0, sizeof *g);
    if (radius < 1 || radius > GRID_MAX_RADIUS) return false;

    g->radius = radius;
    g->cell_count = 3 * radius * (radius + 1) + 1;
    g->row_base = malloc((size_t)(2 * radius + 1) * sizeof *g->row_base);
    g->cells = calloc((size_t)g->cell_count, sizeof *g->cells);
    g->hex_of = malloc((size_t)g->cell_count * sizeof *g->hex_of);
    if (!g->row_base || !g->cells || !g->hex_of) {
        grid_destroy(g);
        return false;
    }

    int idx = 0;
    for (int r = -radius; r <= radius; r++) {
        int qmin = (r < 0) ? -radius - r : -radius;
        int qmax = (r > 0) ?  radius - r :  radius;
        g->row_base[r + radius] = idx - qmin;
        for (int q = qmin; q <= qmax; q++) g->hex_of[idx++] = hex_make(q, r);
    }

    if (!build_macro(g)) {
        grid_destroy(g);
        return false;
    }
    return true;
}

void grid_destroy(Grid *g)
{
    for (int i = 0; i < GRID_MACRO_LEVELS; i++) {
        free(g->macro[i].sectors);
        free(g->macro[i].lookup);
    }
    free(g->row_base);
    free(g->cells);
    free(g->hex_of);
    memset(g, 0, sizeof *g);
}

int grid_index(const Grid *g, Hex h)
{
    if (hex_distance(h, hex_make(0, 0)) > g->radius) return -1;
    return g->row_base[h.r + g->radius] + h.q;
}

int grid_macro_of(const Grid *g, int cell_idx, int level)
{
    if (level < 1 || level > GRID_MACRO_LEVELS) return -1;
    uint16_t s = g->cells[cell_idx].macro;
    for (int lvl = 1; lvl < level; lvl++) s = g->macro[lvl - 1].sectors[s].parent;
    return s;
}

void grid_macro_add(Grid *g, int cell_idx, int delta)
{
    uint16_t s = g->cells[cell_idx].macro;
    for (int lvl = 0; lvl < GRID_MACRO_LEVELS && s != MACRO_NONE; lvl++) {
        MacroSector *sec = &g->macro[lvl].sectors[s];
        sec->density = (uint16_t)((int)sec->density + delta);
        s = sec->parent;
    }
}
