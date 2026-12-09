/* =====================================================================
 * Statemachine (Switch-Case) fuer eine Controller-Target I2C-Kommunikation
 * Beispielanwendung: Erfassen von Umweltdaten (Sensor <-> Evaluation Unit)
 *
 * Ablauf:
 *  SLEEP --(Tastendruck)--> WAKEUP --> SEND_START --> ACTIVE_COMM
 *        --(Kommunikation Ende)--> WAIT_TIMEOUT (15s) --> RETURN_TO_SLEEP
 *        --> SLEEP
 * ===================================================================== */

#include <stdio.h>
#include <stdint.h>
#include <stdbool.h>

/* ---------------------------------------------------------------------
 * Zustaende des Controllers
 * --------------------------------------------------------------------- */
typedef enum {
    STATE_SLEEP = 0,
    STATE_WAKEUP,
    STATE_SEND_START,
    STATE_ACTIVE_COMM,
    STATE_WAIT_TIMEOUT,
    STATE_RETURN_TO_SLEEP
} ControllerState_t;

/* Ereignisse, die Zustandsuebergaenge ausloesen */
typedef enum {
    EVENT_NONE = 0,
    EVENT_BUTTON_PRESSED,        /* Taste gedrueckt -> Aufwachen              */
    EVENT_TARGET_ACK,            /* Target hat Start-Bedingung bestaetigt     */
    EVENT_TARGET_NACK,           /* Target antwortet nicht (kein ACK)         */
    EVENT_DATA_EXCHANGE_DONE,    /* Datenaustausch abgeschlossen              */
    EVENT_TIMEOUT_ELAPSED        /* Wartezeit (15s) abgelaufen                */
} Event_t;

/* ---------------------------------------------------------------------
 * Hardware-Platzhalter (auf realer HW durch Treiberfunktionen ersetzen)
 * --------------------------------------------------------------------- */
#define TIMEOUT_MS   15000UL   /* 15 Sekunden Wartezeit vor Sleep */

static void i2c_send_start_condition(void)
{
    printf("[I2C]   Start-Bedingung wird gesendet -> Target (Sensor) wird geweckt\n");
}

static bool i2c_wait_for_target_ack(void)
{
    printf("[I2C]   Warte auf ACK vom Target...\n");
    /* Auf echter Hardware: Statusregister/Interrupt-Flag abfragen */
    return true; /* Simulation: Target antwortet immer */
}

static void i2c_exchange_data(void)
{
    printf("[I2C]   Sende/Empfange Umweltdaten (z.B. Temperatur, Feuchte)\n");
}

static void controller_enter_sleep_mode(void)
{
    printf("[MCU]   Controller & Target wechseln in den Sleep Mode (Energiesparmodus)\n");
}

static void controller_wakeup_peripherals(void)
{
    printf("[MCU]   Controller aktiviert Takt/Peripherie nach Tastendruck\n");
}

/* ---------------------------------------------------------------------
 * State Machine
 * --------------------------------------------------------------------- */
typedef struct {
    ControllerState_t state;
    uint32_t          timer_ms;   /* einfacher Software-Timer fuer WAIT_TIMEOUT */
} StateMachine_t;

static void sm_init(StateMachine_t *sm)
{
    sm->state    = STATE_SLEEP;
    sm->timer_ms = 0;
}

/*
 * sm_run() wird zyklisch aufgerufen (z.B. in der Main-Loop oder per
 * Timer-Tick). 'event' liefert das aktuell anstehende Ereignis,
 * 'dt_ms' die seit dem letzten Aufruf vergangene Zeit in Millisekunden.
 */
static void sm_run(StateMachine_t *sm, Event_t event, uint32_t dt_ms)
{
    switch (sm->state)
    {
        /* ---------------- SLEEP ---------------- */
        case STATE_SLEEP:
            /* Controller & Target inaktiv, keine I2C-Kommunikation */
            if (event == EVENT_BUTTON_PRESSED) {
                printf("\n[EVENT] Tastendruck erkannt\n");
                sm->state = STATE_WAKEUP;
            }
            break;

        /* ---------------- WAKEUP ---------------- */
        case STATE_WAKEUP:
            controller_wakeup_peripherals();
            sm->state = STATE_SEND_START;
            break;

        /* ---------------- SEND_START ---------------- */
        case STATE_SEND_START:
            i2c_send_start_condition();
            if (i2c_wait_for_target_ack()) {
                printf("[STATE] Target hat mit ACK geantwortet\n");
                sm->state = STATE_ACTIVE_COMM;
            } else {
                printf("[STATE] Kein ACK vom Target -> zurueck in Sleep\n");
                sm->state = STATE_RETURN_TO_SLEEP;
            }
            break;

        /* ---------------- ACTIVE_COMM ---------------- */
        case STATE_ACTIVE_COMM:
            i2c_exchange_data();
            if (event == EVENT_DATA_EXCHANGE_DONE) {
                printf("[STATE] Kommunikation beendet -> 15s Wartezeit startet\n");
                sm->timer_ms = 0;
                sm->state    = STATE_WAIT_TIMEOUT;
            }
            break;

        /* ---------------- WAIT_TIMEOUT ---------------- */
        case STATE_WAIT_TIMEOUT:
            sm->timer_ms += dt_ms;
            if (sm->timer_ms >= TIMEOUT_MS) {
                printf("[STATE] Timeout (15s) abgelaufen\n");
                sm->state = STATE_RETURN_TO_SLEEP;
            }
            /* Trifft waehrend der Wartezeit ein neues Kommunikations-
               Ereignis ein, koennte hier optional zurueck nach
               STATE_ACTIVE_COMM verzweigt werden. */
            break;

        /* ---------------- RETURN_TO_SLEEP ---------------- */
        case STATE_RETURN_TO_SLEEP:
            controller_enter_sleep_mode();
            sm->state = STATE_SLEEP;
            break;

        /* ---------------- Sicherheits-Default ---------------- */
        default:
            sm->state = STATE_SLEEP;
            break;
    }
}

/* ---------------------------------------------------------------------
 * Hilfsfunktion nur fuer die Demo-Ausgabe
 * --------------------------------------------------------------------- */
static const char *state_name(ControllerState_t s)
{
    switch (s) {
        case STATE_SLEEP:          return "SLEEP";
        case STATE_WAKEUP:         return "WAKEUP";
        case STATE_SEND_START:     return "SEND_START";
        case STATE_ACTIVE_COMM:    return "ACTIVE_COMM";
        case STATE_WAIT_TIMEOUT:   return "WAIT_TIMEOUT";
        case STATE_RETURN_TO_SLEEP:return "RETURN_TO_SLEEP";
        default:                   return "UNKNOWN";
    }
}