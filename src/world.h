#ifndef GLADIATOR_WORLD_H
#define GLADIATOR_WORLD_H

#include <stdbool.h>
#include <stdint.h>

#include "grid.h"
#include "hex.h"
#include "rng.h"

/*
 * Mundo de una arena: grilla + tabla de entidades + RNG + reloj lógico.
 *
 * Cada celda admite UNA sola entidad "comodín" (Cell.occupant = EntityId).
 * El tipo de entidad define qué es: gladiador, obstáculo, estructura...
 * EntityId = índice en la tabla + 1; 0 significa celda libre.
 */

typedef uint32_t EntityId;

typedef enum {
    ENT_NONE = 0,
    ENT_GLADIATOR,
    ENT_OBSTACLE,
    ENT_STRUCTURE    /* reservado: celdas/plataformas de otro nivel (Fase 4). Hoy solo bloquea. */
} EntityKind;

typedef struct {
    EntityKind kind;
    Hex        pos;
    int8_t     heading;     /* 0..5, índice en HEX_DIRS */
    uint8_t    cooldown;    /* ticks de espera hasta el próximo movimiento */
    char       name[24];
} Entity;

typedef enum {
    MOVE_OK = 0,
    MOVE_NOT_ADJACENT,
    MOVE_OUT_OF_ARENA,
    MOVE_OCCUPIED,
    MOVE_TOO_STEEP_UP,
    MOVE_TOO_STEEP_DOWN
} MoveResult;

typedef struct {
    int max_climb;   /* máximo desnivel que se puede subir en un paso */
    int max_drop;    /* máxima caída permitida en un paso */
} MoveRules;

typedef struct {
    Grid      grid;
    Entity   *entities;        /* índice = id - 1 */
    uint32_t  entity_count;
    uint32_t  entity_cap;
    Rng       rng;
    uint64_t  tick;            /* ticks completados */
    MoveRules rules;
    bool      log_ok_moves;
} World;

bool world_create(World *w, int radius, uint64_t seed);
void world_destroy(World *w);

/* Terreno y población de prueba, 100% determinista según la semilla. */
void world_generate_terrain(World *w);
void world_populate_demo(World *w, int gladiators, int obstacles);

EntityId   world_spawn(World *w, EntityKind kind, const char *name, Hex pos);
MoveResult world_check_move(const World *w, Hex from, Hex to);
MoveResult world_move(World *w, EntityId id, Hex to);

/* Línea de vista solo 2D: ignora la altura (se proyectará en una fase posterior). */
bool world_los_flat(const World *w, Hex a, Hex b, Hex *blocked_at);

/* Avanza la simulación exactamente un tick. */
void world_step(World *w);

const char *entity_kind_name(EntityKind k);

#endif
