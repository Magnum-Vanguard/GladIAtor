/*
 * gladIAtor - Fase 1: núcleo espacial en consola.
 *
 * Servidor headless de prueba: grilla hexagonal 2.5D, bucle de tiempo fijo
 * (metrónomo), elevaciones y validación de colisiones, todo por salida textual.
 * Corre indefinidamente hasta Ctrl+C (o hasta --ticks N).
 */

#include <inttypes.h>
#include <signal.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef _WIN32
#include <windows.h>
#endif

#include "metronome.h"
#include "world.h"

typedef struct {
    uint64_t seed;
    int      hz;
    uint64_t max_ticks;   /* 0 = indefinido */
    int      radius;
    int      gladiators;
    int      obstacles;
    bool     quiet;       /* oculta los movimientos exitosos */
} Options;

static volatile sig_atomic_t g_stop = 0;

static void on_signal(int sig)
{
    (void)sig;
    g_stop = 1;
}

static void usage(const char *prog)
{
    printf("Uso: %s [opciones]\n"
           "  --seed N         semilla del mundo (defecto 1)\n"
           "  --hz N           ticks por segundo (defecto 10)\n"
           "  --ticks N        detenerse tras N ticks (defecto 0 = indefinido)\n"
           "  --radius N       radio de la arena en celdas (defecto 30)\n"
           "  --gladiators N   cantidad de gladiadores (defecto 8)\n"
           "  --obstacles N    cantidad de obstaculos (defecto 60)\n"
           "  --quiet          solo muestra bloqueos, no movimientos exitosos\n"
           "  -h, --help       esta ayuda\n", prog);
}

static bool parse_args(int argc, char **argv, Options *o)
{
    o->seed = 1;
    o->hz = 10;
    o->max_ticks = 0;
    o->radius = 30;
    o->gladiators = 8;
    o->obstacles = 60;
    o->quiet = false;

    for (int i = 1; i < argc; i++) {
        const char *a = argv[i];
        bool has_val = (i + 1 < argc);

        if (!strcmp(a, "--seed") && has_val)            o->seed = strtoull(argv[++i], NULL, 0);
        else if (!strcmp(a, "--hz") && has_val)         o->hz = atoi(argv[++i]);
        else if (!strcmp(a, "--ticks") && has_val)      o->max_ticks = strtoull(argv[++i], NULL, 0);
        else if (!strcmp(a, "--radius") && has_val)     o->radius = atoi(argv[++i]);
        else if (!strcmp(a, "--gladiators") && has_val) o->gladiators = atoi(argv[++i]);
        else if (!strcmp(a, "--obstacles") && has_val)  o->obstacles = atoi(argv[++i]);
        else if (!strcmp(a, "--quiet"))                 o->quiet = true;
        else {
            usage(argv[0]);
            return false;
        }
    }

    if (o->hz < 1 || o->hz > 1000 || o->radius < 1 || o->radius > GRID_MAX_RADIUS ||
        o->gladiators < 0 || o->obstacles < 0) {
        fprintf(stderr, "Valores fuera de rango.\n");
        usage(argv[0]);
        return false;
    }
    return true;
}

static void print_banner(const Options *o, const World *w)
{
    const Grid *g = &w->grid;
    printf("=== gladIAtor - Fase 1: nucleo espacial ===\n");
    printf("arena: radio %d, %d celdas (%zu B por celda, %zu KB), hexagonos pointy-top\n",
           g->radius, g->cell_count, sizeof(Cell), (size_t)g->cell_count * sizeof(Cell) / 1024);
    printf("macro: L1=%d  L2=%d  L3=%d sectores\n",
           g->macro[0].count, g->macro[1].count, g->macro[2].count);
    printf("reglas: ascenso max %d, caida max %d\n", w->rules.max_climb, w->rules.max_drop);
    printf("semilla=%" PRIu64 "  tick=%d Hz (%d ms)\n", o->seed, o->hz, 1000 / o->hz);
    printf("Ctrl+C para detener.\n\n");
}

static void print_stats(const Metronome *m, const World *w)
{
    int maxd[GRID_MACRO_LEVELS];
    for (int l = 0; l < GRID_MACRO_LEVELS; l++) {
        maxd[l] = 0;
        const MacroLevel *L = &w->grid.macro[l];
        for (int s = 0; s < L->count; s++)
            if (L->sectors[s].density > maxd[l]) maxd[l] = L->sectors[s].density;
    }
    printf("[metro] tick=%" PRIu64 " uptime=%.1fs retraso_max=%lldus trabajo_max=%lldus "
           "sobrecargas=%" PRIu64 " resync=%" PRIu64
           " | gladiadores/sector max L1=%d L2=%d L3=%d\n",
           w->tick, (double)metro_uptime_ns(m) / 1e9,
           (long long)(m->max_late_ns / 1000), (long long)(m->max_work_ns / 1000),
           m->overruns, m->resyncs, maxd[0], maxd[1], maxd[2]);
}

int main(int argc, char **argv)
{
    Options opt;
    if (!parse_args(argc, argv, &opt)) return 1;

#ifdef _WIN32
    SetConsoleOutputCP(CP_UTF8);
#endif
    signal(SIGINT, on_signal);
    signal(SIGTERM, on_signal);

    World world;
    if (!world_create(&world, opt.radius, opt.seed)) {
        fprintf(stderr, "No se pudo crear el mundo (memoria o radio invalido).\n");
        return 1;
    }
    world.log_ok_moves = !opt.quiet;

    world_generate_terrain(&world);
    print_banner(&opt, &world);
    world_populate_demo(&world, opt.gladiators, opt.obstacles);
    printf("\n");
    fflush(stdout);

    mono_init();
    Metronome metro;
    metro_init(&metro, opt.hz);
    uint64_t stats_every = (uint64_t)opt.hz * 5u;

    while (!g_stop) {
        int64_t t0 = mono_now_ns();

        /* 1. Lectura de entradas de red        (Fase 2) */
        /* 2. Avance de simulación fisica/logica */
        world_step(&world);
        /* 3. Despacho de cambios de estado     (Fase 2) */

        if (world.tick % stats_every == 0) print_stats(&metro, &world);
        fflush(stdout);

        int64_t work = mono_now_ns() - t0;
        if (opt.max_ticks && world.tick >= opt.max_ticks) break;

        /* 4. Espera hasta el siguiente tick (deadline absoluto) */
        metro_end_tick(&metro, work);
    }

    printf("\n[fin] %" PRIu64 " ticks en %.2fs | retraso_max=%lldus trabajo_max=%lldus "
           "sobrecargas=%" PRIu64 " resync=%" PRIu64 "\n",
           world.tick, (double)metro_uptime_ns(&metro) / 1e9,
           (long long)(metro.max_late_ns / 1000), (long long)(metro.max_work_ns / 1000),
           metro.overruns, metro.resyncs);

    mono_shutdown();
    world_destroy(&world);
    return 0;
}
