/*
 * Monitor demo: a simulated bus voltage ramps up and down while a max
 * check (with a real trip time) and a band check watch it through a check
 * group; a two-state machine reports trips and recoveries. Everything runs
 * on the cooperative scheduler over the posix millisecond tick.
 *
 * Expected output: several TRIPPED / recovered cycles within three
 * seconds, then a clean exit.
 */
#include "paradime/monitoring/band_check.h"
#include "paradime/monitoring/check_group.h"
#include "paradime/monitoring/max_check.h"
#include "paradime/state_machine/state_machine.h"
#include "paradime/utility/scheduler.h"
#include "paradime/utility/timer.h"
#include "paradime_posix/tick.h"

#include <stdio.h>
#include <time.h>

typedef struct {
    paradime_tick_t tick;
    int32_t bus_millivolts;
    int32_t step_millivolts;
    paradime_check_group_t group;
    paradime_check_t group_check;
    paradime_state_machine_t machine;
} demo_t;

static demo_t demo;

/* Prototypes first, then the const state descriptors, then the bodies —
 * the two run hooks reference each other's states. */
static void normal_run(void *context);
static void tripped_run(void *context);

static const paradime_state_t state_normal = {NULL, &normal_run, NULL, "normal"};
static const paradime_state_t state_tripped = {NULL, &tripped_run, NULL, "tripped"};

static void simulate_bus_voltage(void *context)
{
    demo_t *me = (demo_t *)context;
    me->bus_millivolts += me->step_millivolts;
    if (me->bus_millivolts >= 5000) {
        me->step_millivolts = -100;
    } else if (me->bus_millivolts <= 3000) {
        me->step_millivolts = 100;
    }
}

static void run_monitoring(void *context)
{
    demo_t *me = (demo_t *)context;
    paradime_check_run(&me->group_check);
    paradime_state_machine_run(&me->machine);
}

static void normal_run(void *context)
{
    demo_t *me = (demo_t *)context;
    if (paradime_check_is_tripped(&me->group_check)) {
        printf("[%10u] TRIPPED at %d millivolts\n",
               (unsigned int)paradime_tick_get_count(&me->tick), (int)me->bus_millivolts);
        paradime_state_machine_transition(&me->machine, &state_tripped);
    }
}

static void tripped_run(void *context)
{
    demo_t *me = (demo_t *)context;
    if (me->bus_millivolts <= 3500) {
        paradime_check_reset(&me->group_check);
        printf("[%10u] recovered at %d millivolts\n",
               (unsigned int)paradime_tick_get_count(&me->tick), (int)me->bus_millivolts);
        paradime_state_machine_transition(&me->machine, &state_normal);
    }
}

int main(void)
{
    if (paradime_posix_tick_init(&demo.tick) != PARADIME_OK) {
        return 1;
    }
    demo.bus_millivolts = 3000;
    demo.step_millivolts = 100;

    static paradime_max_check_t over_voltage;
    paradime_max_check_config_t max_configuration = {0};
    max_configuration.trip_level = 4200;
    max_configuration.trip_time_ticks = 50U;
    max_configuration.target = &demo.bus_millivolts;
    max_configuration.tick_source = &demo.tick;
    if (paradime_max_check_init(&over_voltage, &max_configuration) != PARADIME_OK) {
        return 1;
    }

    static paradime_band_check_t sanity_band;
    paradime_band_check_config_t band_configuration = {0};
    band_configuration.low_level = 0;
    band_configuration.high_level = 6000;
    band_configuration.trip_time_ticks = 0U;
    band_configuration.target = &demo.bus_millivolts;
    band_configuration.tick_source = &demo.tick;
    if (paradime_band_check_init(&sanity_band, &band_configuration) != PARADIME_OK) {
        return 1;
    }

    static paradime_check_t members[2];
    members[0] = paradime_max_check_as_check(&over_voltage);
    members[1] = paradime_band_check_as_check(&sanity_band);
    if (paradime_check_group_init(&demo.group, members, 2U) != PARADIME_OK) {
        return 1;
    }
    demo.group_check = paradime_check_group_as_check(&demo.group);

    if (paradime_state_machine_init(&demo.machine, &demo) != PARADIME_OK) {
        return 1;
    }
    paradime_state_machine_start(&demo.machine, &state_normal);

    static paradime_scheduler_slot_t slots[2];
    paradime_scheduler_t scheduler;
    if (paradime_scheduler_init(&scheduler, &demo.tick, slots, 2U) != PARADIME_OK) {
        return 1;
    }
    paradime_runnable_t simulate = {&demo, &simulate_bus_voltage};
    paradime_runnable_t monitor = {&demo, &run_monitoring};
    if (paradime_scheduler_add(&scheduler, simulate, 10U) != PARADIME_OK) {
        return 1;
    }
    if (paradime_scheduler_add(&scheduler, monitor, 10U) != PARADIME_OK) {
        return 1;
    }

    printf("monitor demo: three seconds of simulated bus voltage\n");
    paradime_elapsed_timer_t runtime;
    if (paradime_elapsed_timer_init(&runtime, &demo.tick) != PARADIME_OK) {
        return 1;
    }
    while (paradime_elapsed_timer_elapsed_ticks(&runtime) < 3000U) {
        paradime_scheduler_run_pending(&scheduler);
        struct timespec pause = {0, 1000000L}; /* one millisecond */
        (void)nanosleep(&pause, NULL);
    }
    printf("monitor demo: done\n");
    return 0;
}
