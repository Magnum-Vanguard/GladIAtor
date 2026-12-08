#include "world.h"

#include <inttypes.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define WORLD_MAX_ENTITIES 4096
#define WALL_HEIGHT        12      /* anillo exterior: infranqueable con max_climb = 3 */
#define LOS_DEMO_PERIOD    50      /* cada cuántos ticks se imprime la prueba de LOS */

static const char *const ROMAN_NAMES[] = {
    "Maximus", "Spartacus", "Commodus", "Crixus", "Priscus", "Verus",
    "Flamma", "Tetraites", "Carpophorus", "Marcus", "Oenomaus", "Varro"
};
#define ROMAN_NAMES_COUNT ((int)(sizeof ROMAN_NAMES / sizeof ROMAN_NAMES[0]))

const char *entity_kind_name(EntityKind k)
{
    switch (k) {
    case ENT_GLADIATOR: return "gladiador";
    case ENT_OBSTACLE:  return "obstaculo";
    case ENT_STRUCTURE: return "estructura";
    default:            return "nada";
    }
}

/* ---- Ciclo de vida --------------------------------------------------------- */

bool world_create(World *w, int radius, uint64_t seed)
{
    memset(w, 0, sizeof *w);
    if (!grid_create(&w->grid, radius)) return false;

    w->entity_cap = WORLD_MAX_ENTITIES;
    w->entities = calloc(w->entity_cap, sizeof *w->entities);
    if (!w->entities) {
        grid_destroy(&w->grid);
        return false;
    }
    rng_seed(&w->rng, seed);
    w->rules.max_climb = 3;
    w->rules.max_drop = 3;
    w->log_ok_moves = true;
    return true;
}

void world_destroy(World *w)
{
    free(w->entities);
    grid_destroy(&w->grid);
    memset(w, 0, sizeof *w);
}

/* ---- Terreno ----------------------------------------------------------------- */

/* Cono de relieve: pico (o foso si peak < 0) con pendiente `slope` por anillo. */
static void add_relief(World *w, Hex center, int peak, int slope)
{
    Grid *g = &w->grid;
    int mag_peak = abs(peak);
    for (int i = 0; i < g->cell_count; i++) {
        int d = hex_distance(g->hex_of[i], center);
        int mag = mag_peak - d * slope;
        if (mag <= 0) continue;
        int h = (peak > 0) ? mag : -mag;
        if (peak > 0 && h > g->cells[i].height) g->cells[i].height = (int16_t)h;
        if (peak < 0 && h < g->cells[i].height) g->cells[i].height = (int16_t)h;
    }
}

void world_generate_terrain(World *w)
{
    Grid *g = &w->grid;
    int R = g->radius;

    for (int i = 0; i < g->cell_count; i++) g->cells[i].height = 0;

    /* Colinas y fosos. Pendiente 4 > max_climb: acantilados infranqueables. */
    int features = R / 2;
    for (int k = 0; k < features; k++) {
        int idx = (int)rng_below(&w->rng, (uint32_t)g->cell_count);
        int peak = rng_range(&w->rng, 2, 9);
        int slope = rng_range(&w->rng, 1, 4);
        if ((rng_next(&w->rng) & 3u) == 0u) peak = -peak;   /* 25 % fosos */
        add_relief(w, g->hex_of[idx], peak, slope);
    }

    /* Muro exterior del coliseo. */
    for (int i = 0; i < g->cell_count; i++) {
        if (hex_distance(g->hex_of[i], hex_make(0, 0)) == R)
            g->cells[i].height = WALL_HEIGHT;
    }
}

/* ---- Entidades ----------------------------------------------------------------- */

EntityId world_spawn(World *w, EntityKind kind, const char *name, Hex pos)
{
    int idx = grid_index(&w->grid, pos);
    if (idx < 0) return 0;
    if (w->grid.cells[idx].occupant != 0) return 0;
    if (w->entity_count >= w->entity_cap) return 0;

    EntityId id = ++w->entity_count;
    Entity *e = &w->entities[id - 1];
    memset(e, 0, sizeof *e);
    e->kind = kind;
    e->pos = pos;
    snprintf(e->name, sizeof e->name, "%s", name ? name : "");

    w->grid.cells[idx].occupant = id;
    if (kind == ENT_GLADIATOR) grid_macro_add(&w->grid, idx, +1);
    return id;
}

/* Busca una celda libre al azar a una distancia máxima del centro. */
static bool pick_free_cell(World *w, int max_dist, Hex *out)
{
    Grid *g = &w->grid;
    for (int attempt = 0; attempt < 2000; attempt++) {
        int idx = (int)rng_below(&w->rng, (uint32_t)g->cell_count);
        Hex h = g->hex_of[idx];
        if (g->cells[idx].occupant != 0) continue;
        if (hex_distance(h, hex_make(0, 0)) > max_dist) continue;
        *out = h;
        return true;
    }
    return false;
}

void world_populate_demo(World *w, int gladiators, int obstacles)
{
    int R = w->grid.radius;
    Hex h;

    for (int k = 0; k < obstacles; k++) {
        if (!pick_free_cell(w, R - 2, &h)) break;
        world_spawn(w, ENT_OBSTACLE, "", h);
    }

    for (int k = 0; k < gladiators; k++) {
        if (!pick_free_cell(w, R - 3, &h)) break;
        char name[24];
        if (k < ROMAN_NAMES_COUNT) snprintf(name, sizeof name, "%s", ROMAN_NAMES[k]);
        else snprintf(name, sizeof name, "%s-%d", ROMAN_NAMES[k % ROMAN_NAMES_COUNT],
                      k / ROMAN_NAMES_COUNT + 1);

        EntityId id = world_spawn(w, ENT_GLADIATOR, name, h);
        if (id == 0) continue;
        Entity *e = &w->entities[id - 1];
        e->heading = (int8_t)rng_below(&w->rng, 6u);
        e->cooldown = (uint8_t)rng_range(&w->rng, 0, 3);

        int idx = grid_index(&w->grid, h);
        printf("[spawn] %-10s id=%u en (%d,%d) alt %+d\n", e->name, (unsigned)id,
               h.q, h.r, w->grid.cells[idx].height);
    }
}

/* ---- Movimiento --------------------------------------------------------------- */

MoveResult world_check_move(const World *w, Hex from, Hex to)
{
    const Grid *g = &w->grid;

    if (hex_distance(from, to) != 1) return MOVE_NOT_ADJACENT;

    int ti = grid_index(g, to);
    if (ti < 0) return MOVE_OUT_OF_ARENA;
    if (g->cells[ti].occupant != 0) return MOVE_OCCUPIED;

    int fi = grid_index(g, from);
    int dh = g->cells[ti].height - g->cells[fi].height;
    if (dh > w->rules.max_climb) return MOVE_TOO_STEEP_UP;
    if (-dh > w->rules.max_drop) return MOVE_TOO_STEEP_DOWN;
    return MOVE_OK;
}

MoveResult world_move(World *w, EntityId id, Hex to)
{
    Entity *e = &w->entities[id - 1];
    MoveResult res = world_check_move(w, e->pos, to);
    if (res != MOVE_OK) return res;

    Grid *g = &w->grid;
    int fi = grid_index(g, e->pos);
    int ti = grid_index(g, to);

    g->cells[fi].occupant = 0;
    g->cells[ti].occupant = id;
    if (e->kind == ENT_GLADIATOR) {
        grid_macro_add(g, fi, -1);
        grid_macro_add(g, ti, +1);
    }
    e->pos = to;
    return MOVE_OK;
}

/* ---- Línea de vista 2D ----------------------------------------------------------- */

bool world_los_flat(const World *w, Hex a, Hex b, Hex *blocked_at)
{
    Hex line[2 * GRID_MAX_RADIUS + 2];
    int n = hex_line(a, b, line, (int)(sizeof line / sizeof line[0]));
    if (n < 0) return false;

    for (int i = 1; i < n - 1; i++) {
        int idx = grid_index(&w->grid, line[i]);
        if (idx < 0) {
            if (blocked_at) *blocked_at = line[i];
            return false;
        }
        EntityId occ = w->grid.cells[idx].occupant;
        if (occ != 0) {
            EntityKind k = w->entities[occ - 1].kind;
            if (k == ENT_OBSTACLE || k == ENT_STRUCTURE) {
                if (blocked_at) *blocked_at = line[i];
                return false;
            }
        }
    }
    return true;
}

/* ---- Registro de eventos ------------------------------------------------------------- */

static void log_move(const World *w, const Entity *e, Hex from, Hex to, MoveResult res)
{
    const Grid *g = &w->grid;
    int fi = grid_index(g, from);
    int ti = grid_index(g, to);

    if (res == MOVE_OK) {
        if (!w->log_ok_moves) return;
        printf("[t=%06" PRIu64 "] %-10s (%3d,%3d) -> (%3d,%3d) alt %+d -> %+d  OK\n",
               w->tick, e->name, from.q, from.r, to.q, to.r,
               g->cells[fi].height, g->cells[ti].height);
        return;
    }

    char why[96];
    switch (res) {
    case MOVE_OUT_OF_ARENA:
        snprintf(why, sizeof why, "fuera de la arena");
        break;
    case MOVE_OCCUPIED: {
        const Entity *o = &w->entities[g->cells[ti].occupant - 1];
        if (o->kind == ENT_GLADIATOR)
            snprintf(why, sizeof why, "celda ocupada por el gladiador %s", o->name);
        else
            snprintf(why, sizeof why, "celda ocupada por %s", entity_kind_name(o->kind));
        break;
    }
    case MOVE_TOO_STEEP_UP:
        snprintf(why, sizeof why, "desnivel +%d supera el ascenso maximo (%d)",
                 g->cells[ti].height - g->cells[fi].height, w->rules.max_climb);
        break;
    case MOVE_TOO_STEEP_DOWN:
        snprintf(why, sizeof why, "caida de %d supera el maximo (%d)",
                 g->cells[fi].height - g->cells[ti].height, w->rules.max_drop);
        break;
    default:
        snprintf(why, sizeof why, "destino no adyacente");
        break;
    }
    printf("[t=%06" PRIu64 "] %-10s (%3d,%3d) -> (%3d,%3d) BLOQUEADO: %s\n",
           w->tick, e->name, from.q, from.r, to.q, to.r, why);
}

/* ---- Paso de simulación --------------------------------------------------------------- */

/* Marcha aleatoria con rumbo persistente. Placeholder de la IA de la Fase 5. */
static void gladiator_step(World *w, EntityId id)
{
    Entity *e = &w->entities[id - 1];

    if (e->cooldown > 0) {
        e->cooldown--;
        return;
    }

    if ((rng_next(&w->rng) & 3u) == 0u) {
        uint32_t turn = rng_next(&w->rng) & 1u;
        e->heading = (int8_t)((e->heading + (turn ? 1 : 5)) % 6);
    }

    Hex from = e->pos;
    Hex to = hex_neighbor(from, e->heading);
    MoveResult res = world_move(w, id, to);
    log_move(w, e, from, to, res);

    if (res != MOVE_OK) e->heading = (int8_t)rng_below(&w->rng, 6u);
    e->cooldown = (uint8_t)rng_range(&w->rng, 1, 3);
}

static void los_demo(const World *w)
{
    EntityId first = 0, second = 0;
    for (uint32_t id = 1; id <= w->entity_count; id++) {
        if (w->entities[id - 1].kind != ENT_GLADIATOR) continue;
        if (!first) first = id;
        else { second = id; break; }
    }
    if (!second) return;

    const Entity *a = &w->entities[first - 1];
    const Entity *b = &w->entities[second - 1];
    Hex blk;
    bool clear = world_los_flat(w, a->pos, b->pos, &blk);
    printf("[t=%06" PRIu64 "] LOS 2D %s -> %s dist=%d: ", w->tick, a->name, b->name,
           hex_distance(a->pos, b->pos));
    if (clear) printf("despejada\n");
    else       printf("bloqueada en (%d,%d)\n", blk.q, blk.r);
}

void world_step(World *w)
{
    /* Orden fijo por id: el resultado depende solo de la semilla y del tick. */
    for (EntityId id = 1; id <= w->entity_count; id++) {
        if (w->entities[id - 1].kind == ENT_GLADIATOR) gladiator_step(w, id);
    }
    if (w->tick % LOS_DEMO_PERIOD == 0) los_demo(w);
    w->tick++;
}
