#ifndef GLADIATOR_HEX_H
#define GLADIATOR_HEX_H

#include <stdint.h>

/*
 * Geometría hexagonal.
 *
 * Convención: hexágonos "pointy-top", coordenadas axiales (q, r).
 *   - q crece hacia el Este.
 *   - r crece hacia abajo (filas); avanzar r+1 equivale a moverse al Sureste.
 *   - s = -q - r es el tercer eje cúbico y no se almacena.
 *
 * TODO el módulo es aritmética entera (sin float): el resultado es idéntico
 * en cualquier plataforma/compilador, requisito del motor determinista.
 */

typedef struct { int16_t q, r; } Hex;     /* coordenadas axiales */
typedef struct { int x, y, z; } Cube;     /* x = q, y = s, z = r */

#define HEX_DIR_COUNT 6

/* Orden de direcciones: E, NE, NO, O, SO, SE (antihorario desde el Este). */
extern const Hex HEX_DIRS[HEX_DIR_COUNT];
extern const char *const HEX_DIR_NAMES[HEX_DIR_COUNT];

static inline Hex hex_make(int q, int r)
{
    Hex h = { (int16_t)q, (int16_t)r };
    return h;
}

static inline int hex_eq(Hex a, Hex b) { return a.q == b.q && a.r == b.r; }

Cube hex_to_cube(Hex h);
Hex  cube_to_hex(Cube c);
Hex  hex_add(Hex a, Hex b);
Hex  hex_neighbor(Hex h, int dir);
int  hex_distance(Hex a, Hex b);

/*
 * Jerarquía anidada de apertura 7 (estilo H3, pero plana): cada hexágono
 * "padre" agrupa 7 hijos (el centro + sus 6 vecinos). La malla de padres está
 * girada respecto a la de hijos, y es autosimilar, así que la misma función
 * sirve para subir de nivel una y otra vez.
 *
 *   hex_parent7(h)  -> coordenadas del padre (en la malla del nivel superior)
 *   hex_center7(p)  -> coordenadas, en la malla inferior, del centro del padre
 */
Hex hex_parent7(Hex h);
Hex hex_center7(Hex parent);

/*
 * Línea entre dos hexágonos (ambos extremos incluidos). Devuelve el número de
 * celdas escritas en out, o -1 si cap no alcanza. Solo plano 2D: la altura
 * se proyectará sobre esta línea más adelante.
 */
int hex_line(Hex a, Hex b, Hex *out, int cap);

#endif
