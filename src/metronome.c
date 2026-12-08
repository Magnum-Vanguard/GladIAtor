#define _POSIX_C_SOURCE 200809L   /* clock_nanosleep con -std=c17 */

#include "metronome.h"

#include <stdint.h>

#ifdef _WIN32
/* ---- Windows ---------------------------------------------------------------------
 * QueryPerformanceCounter + Sleep de 1 ms de resolución + espera activa final. */
#include <windows.h>
#include <mmsystem.h>

static int64_t g_freq = 0;

void mono_init(void)
{
    LARGE_INTEGER f;
    QueryPerformanceFrequency(&f);
    g_freq = f.QuadPart;
    timeBeginPeriod(1);
}

void mono_shutdown(void)
{
    timeEndPeriod(1);
}

int64_t mono_now_ns(void)
{
    LARGE_INTEGER c;
    QueryPerformanceCounter(&c);
    int64_t ticks = c.QuadPart;
    /* Evita desbordar int64 al multiplicar por 1e9. */
    return (ticks / g_freq) * 1000000000LL + (ticks % g_freq) * 1000000000LL / g_freq;
}

bool mono_sleep_until_ns(int64_t deadline_ns)
{
    for (;;) {
        int64_t rem = deadline_ns - mono_now_ns();
        if (rem <= 0) return true;
        if (rem > 3000000LL) Sleep((DWORD)((rem - 2000000LL) / 1000000LL));
        /* si quedan <= 3 ms: espera activa para clavar el deadline */
    }
}

#else
/* ---- POSIX (Linux) -------------------------------------------------------------- */
#include <errno.h>
#include <time.h>

void mono_init(void) {}
void mono_shutdown(void) {}

int64_t mono_now_ns(void)
{
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (int64_t)ts.tv_sec * 1000000000LL + ts.tv_nsec;
}

bool mono_sleep_until_ns(int64_t deadline_ns)
{
    struct timespec ts;
    ts.tv_sec = (time_t)(deadline_ns / 1000000000LL);
    ts.tv_nsec = (long)(deadline_ns % 1000000000LL);
    return clock_nanosleep(CLOCK_MONOTONIC, TIMER_ABSTIME, &ts, NULL) != EINTR;
}
#endif

/* ---- Metrónomo ------------------------------------------------------------------- */

void metro_init(Metronome *m, int hz)
{
    m->period_ns = 1000000000LL / hz;
    m->start_ns = mono_now_ns();
    m->next_ns = m->start_ns;      /* el primer tick corre de inmediato */
    m->ticks = 0;
    m->overruns = 0;
    m->resyncs = 0;
    m->max_late_ns = 0;
    m->max_work_ns = 0;
}

bool metro_end_tick(Metronome *m, int64_t work_ns)
{
    m->ticks++;
    if (work_ns > m->max_work_ns) m->max_work_ns = work_ns;
    if (work_ns > m->period_ns) m->overruns++;

    m->next_ns += m->period_ns;

    int64_t now = mono_now_ns();
    if (now > m->next_ns + (int64_t)METRO_MAX_CATCHUP * m->period_ns) {
        m->resyncs++;
        m->next_ns = now;
    }

    bool slept = true;
    if (now < m->next_ns) slept = mono_sleep_until_ns(m->next_ns);

    int64_t late = mono_now_ns() - m->next_ns;
    if (late > m->max_late_ns) m->max_late_ns = late;
    return slept;
}

int64_t metro_uptime_ns(const Metronome *m)
{
    return mono_now_ns() - m->start_ns;
}
