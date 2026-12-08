#include "hex.h"

#include <stdlib.h>

const Hex HEX_DIRS[HEX_DIR_COUNT] = {
    { 1,  0},   /* E  */
    { 1, -1},   /* NE */
    { 0, -1},   /* NO */
    {-1,  0},   /* O  */
    {-1,  1},   /* SO */
    { 0,  1},   /* SE */
};

const char *const HEX_DIR_NAMES[HEX_DIR_COUNT] = { "E", "NE", "NO", "O", "SO", "SE" };

Cube hex_to_cube(Hex h)
{
    Cube c = { h.q, -h.q - h.r, h.r };
    return c;
}

Hex cube_to_hex(Cube c)
{
    return hex_make(c.x, c.z);
}

Hex hex_add(Hex a, Hex b)
{
    return hex_make(a.q + b.q, a.r + b.r);
}

Hex hex_neighbor(Hex h, int dir)
{
    return hex_add(h, HEX_DIRS[((dir % 6) + 6) % 6]);
}

int hex_distance(Hex a, Hex b)
{
    int dq = a.q - b.q;
    int dr = a.r - b.r;
    int ds = -dq - dr;
    return (abs(dq) + abs(dr) + abs(ds)) / 2;
}

/* ---- Redondeo cúbico en aritmética entera ---------------------------------
 * Redondea la coordenada cúbica fraccionaria (nx/den, ny/den, nz/den), con
 * nx+ny+nz == 0 y den > 0, al hexágono más cercano. */

static int floor_div(int a, int b)
{
    int q = a / b;
    if ((a % b != 0) && ((a < 0) != (b < 0))) q--;
    return q;
}

static int round_div(int n, int d)
{
    return floor_div(2 * n + d, 2 * d);
}

static Cube cube_round_frac(int nx, int ny, int nz, int den)
{
    int rx = round_div(nx, den);
    int ry = round_div(ny, den);
    int rz = round_div(nz, den);

    int dx = abs(nx - rx * den);
    int dy = abs(ny - ry * den);
    int dz = abs(nz - rz * den);

    if (dx > dy && dx > dz)  rx = -ry - rz;
    else if (dy > dz)        ry = -rx - rz;
    else                     rz = -rx - ry;

    Cube c = { rx, ry, rz };
    return c;
}

/* ---- Jerarquía de apertura 7 ----------------------------------------------
 * Los centros de los padres forman la red generada por A=(2,1) y B=(-1,3)
 * (determinante 7, cerrada bajo rotación de 60°). Un padre (Q,R) tiene su
 * centro en (2Q - R, Q + 3R). Dado un hijo (q,r), (Q,R) real es:
 *     Q = (3q + r)/7      R = (-q + 2r)/7
 * Se redondea y luego se verifica contra la definición exacta (hijo a
 * distancia <= 1 del centro), probando los 6 vecinos si el redondeo cae en
 * una frontera. Como los centros distan >= 3 entre sí, el padre es único. */

Hex hex_center7(Hex p)
{
    return hex_make(2 * p.q - p.r, p.q + 3 * p.r);
}

Hex hex_parent7(Hex h)
{
    int a = 3 * h.q + h.r;
    int b = -h.q + 2 * h.r;
    Hex guess = cube_to_hex(cube_round_frac(a, -(a + b), b, 7));

    if (hex_distance(hex_center7(guess), h) <= 1) return guess;

    for (int d = 0; d < HEX_DIR_COUNT; d++) {
        Hex cand = hex_add(guess, HEX_DIRS[d]);
        if (hex_distance(hex_center7(cand), h) <= 1) return cand;
    }
    return guess; /* inalcanzable: la teselación de apertura 7 es exacta */
}

/* ---- Línea ------------------------------------------------------------------ */

int hex_line(Hex a, Hex b, Hex *out, int cap)
{
    int n = hex_distance(a, b);
    if (n + 1 > cap) return -1;

    Cube ca = hex_to_cube(a);
    Cube cb = hex_to_cube(b);

    if (n == 0) {
        out[0] = a;
        return 1;
    }
    for (int i = 0; i <= n; i++) {
        int nx = ca.x * n + (cb.x - ca.x) * i;
        int ny = ca.y * n + (cb.y - ca.y) * i;
        int nz = ca.z * n + (cb.z - ca.z) * i;
        out[i] = cube_to_hex(cube_round_frac(nx, ny, nz, n));
    }
    return n + 1;
}
