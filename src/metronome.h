#ifndef GLADIATOR_METRONOME_H
#define GLADIATOR_METRONOME_H

#include <stdbool.h>
#include <stdint.h>

/* ---- Reloj monotónico (Linux / Windows) ----------------------------------------- */

void    mono_init(void);                          /* Windows: pide timer de 1 ms */
void    mono_shutdown(void);
int64_t mono_now_ns(void);
/* Duerme hasta un instante absoluto. false si lo interrumpió una señal. */
bool    mono_sleep_until_ns(int64_t deadline_ns);

/* ---- Metrónomo de paso fijo -------------------------------------------------------
 * Usa deadlines ABSOLUTOS (next += periodo), así el error no se acumula.
 * Si el proceso se atrasa más de METRO_MAX_CATCHUP ticks, resincroniza el reloj
 * de pared en lugar de ráfagas infinitas; la simulación sigue avanzando de a un
 * tick lógico, por lo que el determinismo no se ve afectado. */

#define METRO_MAX_CATCHUP 5

typedef struct {
    int64_t  period_ns;
    int64_t  start_ns;
    int64_t  next_ns;
    uint64_t ticks;
    uint64_t overruns;      /* ticks cuyo trabajo superó el periodo */
    uint64_t resyncs;
    int64_t  max_late_ns;   /* mayor retraso al despertar respecto al deadline */
    int64_t  max_work_ns;
} Metronome;

void    metro_init(Metronome *m, int hz);
/* Cierra el tick actual y espera al siguiente. false si fue interrumpido. */
bool    metro_end_tick(Metronome *m, int64_t work_ns);
int64_t metro_uptime_ns(const Metronome *m);

#endif
