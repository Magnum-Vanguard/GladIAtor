#ifndef GLADIATOR_GRID_H
#define GLADIATOR_GRID_H

#include <stdbool.h>
#include <stdint.h>

#include "hex.h"

/*
 * Arena hexagonal de radio R, almacenada en UN arreglo contiguo.
 *
 * Mapeo (q, r) -> índice, O(1) y sin celdas desperdiciadas:
 *   las filas r = -R..R tienen q en [max(-R,-R-r), min(R,R-r)];
 *   índice = row_base[r + R] + q.
 * Total de celdas: 3R(R+1)+1  (R=30 -> 2791 celdas, ~22 KB: cabe en L1/L2).
 *
 * Datos "calientes" (Cell, 8 bytes) separados de los "fríos" (hex_of, macro).
 */

#define GRID_MAX_RADIUS   120
#define GRID_MACRO_LEVELS 3        /* niveles macro: x7, x49, x343 celdas */
#define MACRO_NONE        0xFFFFu

/* Nivel fino: una celda. */
typedef struct {
    int16_t  height;     /* elevación entera, en "pasos" de celda */
    uint16_t macro;      /* sector macro de nivel 1 al que pertenece */
    uint32_t occupant;   /* EntityId de la entidad que la ocupa; 0 = libre */
} Cell;

/* Sector macro (hexágono anidado). */
typedef struct {
    Hex      pos;        /* coordenadas del sector en la malla de su nivel */
    uint16_t parent;     /* índice del sector padre en el nivel siguiente */
    uint16_t density;    /* contador de uso general (p. ej. gladiadores) */
    uint16_t children;   /* nº de hijos (celdas finas o sectores inferiores) */
} MacroSector;

typedef struct {
    MacroSector *sectors;
    int          count;
    int          qmin, rmin, w, h;   /* caja envolvente para la búsqueda */
    uint16_t    *lookup;             /* (q,r) -> índice de sector */
} MacroLevel;

typedef struct {
    int         radius;
    int         cell_count;
    int        *row_base;
    Cell       *cells;
    Hex        *hex_of;                          /* índice -> (q, r) */
    MacroLevel  macro[GRID_MACRO_LEVELS];        /* macro[0] = nivel 1 */
} Grid;

bool grid_create(Grid *g, int radius);
void grid_destroy(Grid *g);

/* Índice de la celda o -1 si (q,r) cae fuera de la arena. */
int  grid_index(const Grid *g, Hex h);

/* Sector macro (índice) al que pertenece la celda en el nivel 1..LEVELS. */
int  grid_macro_of(const Grid *g, int cell_idx, int level);

/* Suma delta a la densidad de todos los sectores que contienen la celda. */
void grid_macro_add(Grid *g, int cell_idx, int delta);

#endif
