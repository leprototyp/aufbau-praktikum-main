#include "exampleInterrupts.h"
#include "main.h"
#include "stm32f4xx_hal.h"
#include "stm32f446xx.h"
#include "qProduktion.h"
#include <stdint.h>
#include <stdbool.h>
#include "arm_math.h"
#include "float.h"


uint8_t emergency_stop_triggered = false;
float32_t emgergency_stop = 0.0f;
q15_t emergency_stop_fixed = 0;

/**
 * @file exampleInterrupts.c
 * @brief Einfaches Interrupt-Beispiel für Button (B1) und LED (LD2) auf dem Nucleo-F446RE Board
 * 
 * Funktionsweise:
 * - Der Taster B1 (PC13) ist mit einem externen Interrupt konfiguriert
 * - Bei jedem Tastendruck wird ein Interrupt ausgelöst (fallende Flanke = Taste wird gedrückt)
 * - Die LED (PA5) wird bei jedem Tastendruck umgeschaltet (togglet)
 * - Es wird ein Zähler inkrementiert, um die Anzahl der Tastendrücke zu speichern
 */

/* Globale Variable: Zähler für die Anzahl der Tastendrücke
   'volatile' ist wichtig, damit der Compiler diesen Wert nicht optimiert,
   da er von der ISR (Interrupt Service Routine) verändert wird */
static volatile uint32_t button_press_count = 0U;

/* Globale Variable: LED-Status (0 = aus, 1 = an)
   Diese Variable wird verwendet, um den aktuellen LED-Zustand zu speichern
   und schnell zwischen aus und an zu wechseln (toggling) */
static volatile uint8_t led_state = 0U;

/**
 * @brief Initialisiert die GPIO-Pins und den externen Interrupt
 * 
 * Diese Funktion muss einmal am Anfang des Programms aufgerufen werden,
 * um die Hardware vorzubereiten:
 * 1. Aktiviert die Taktung für die GPIO-Ports GPIOA und GPIOC
 * 2. Konfiguriert PA5 (LED) als digitalen Ausgang
 * 3. Konfiguriert PC13 (Taster B1) als Eingang mit externem Interrupt
 * 4. Aktiviert und konfiguriert die EXTI-Interrupt-Leitung
 */
void ExampleInterrupts_Init(void)
{
    /* Schritt 1: Taktung für die GPIO-Ports aktivieren
       RCC = Reset and Clock Control (Taktquelle für Peripherie)
       AHB1ENR = AHB1 Enable Register
       Ohne diese Zeilen würde der GPIO-Port nicht funktionieren! */
    __HAL_RCC_GPIOA_CLK_ENABLE();  /* Port A für LED aktivieren */
    __HAL_RCC_GPIOC_CLK_ENABLE();  /* Port C für Taster aktivieren */

    /* Struktur für GPIO-Konfiguration erstellen und mit Nullen initialisieren */
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    /* ========== Schritt 2: PA5 (LED) als Ausgang konfigurieren ========== */
    /* B1_Pin ist in main.h als GPIO_PIN_5 definiert */
    GPIO_InitStruct.Pin = LD2_Pin;
    
    /* GPIO_MODE_OUTPUT_PP = Push-Pull Ausgangsmodus
       Push-Pull bedeutet: Der Pin kann aktiv auf HIGH (3,3V) oder LOW (0V) gesetzt werden
       Dies ist notwendig, um die LED zu steuern */
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    
    /* GPIO_NOPULL = Kein interner Pull-Up oder Pull-Down Widerstand
       Da wir einen Ausgang haben, ist das nicht relevant */
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    
    /* GPIO_SPEED_FREQ_LOW = Langsame Schaltfrequenz (spart Energie)
       Für LED-Steuerung ausreichend */
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    
    /* Wende die Konfiguration auf GPIOA an */
    HAL_GPIO_Init(LD2_GPIO_Port, &GPIO_InitStruct);

    /* LED zu Beginn ausschalten (RESET = LOW = 0V) */
    HAL_GPIO_WritePin(LD2_GPIO_Port, LD2_Pin, GPIO_PIN_RESET);
    
    /* Interne Variable auch auf 0 setzen (LED ist aus) */
    led_state = 0U;

    /* ========== Schritt 3: PC13 (Taster B1) mit Interrupt konfigurieren ========== */
    /* B1_Pin ist in main.h als GPIO_PIN_13 definiert */
    GPIO_InitStruct.Pin = B1_Pin;
    
    /* GPIO_MODE_IT_FALLING = Interrupt Mode mit fallender Flanke
       "Fallende Flanke" bedeutet: Der Interrupt wird ausgelöst, wenn der Pin
       von HIGH (3,3V) auf LOW (0V) wechselt
       Das ist genau dann, wenn der Benutzer den Taster drückt!
       (Der Taster hat einen internen Pull-Up, daher ist er normalerweise HIGH) */
    GPIO_InitStruct.Mode = GPIO_MODE_IT_FALLING;
    
    /* GPIO_NOPULL = Der Taster hat einen internen Pull-Up, daher:
       - Taster nicht gedrückt: PC13 = HIGH (3,3V)
       - Taster gedrückt: PC13 = LOW (0V) → fallende Flanke → Interrupt! */
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    
    /* Wende die Konfiguration auf GPIOC an */
    HAL_GPIO_Init(B1_GPIO_Port, &GPIO_InitStruct);

    /* ========== Schritt 4: EXTI Interrupt aktivieren und konfigurieren ========== */
    /* EXTI15_10_IRQn = External Interrupt Lines 15 bis 10
       PC13 ist Line 13, die in dieser Gruppe enthalten ist
       Priorität 2 bedeutet: mittlere Priorität (kann von Priorität 0-1 unterbrochen werden)
       Sub-Priorität 0 ist sekundär und wird bei gleicher Priorität verwendet */
    HAL_NVIC_SetPriority(EXTI15_10_IRQn, 0U, 0U);
    
    /* NVIC_EnableIRQ = Nested Vectored Interrupt Controller - IRQ aktivieren
       Dies aktiviert den Interrupt, sodass die ISR aufgerufen wird, wenn PC13 fällt */
    HAL_NVIC_EnableIRQ(EXTI15_10_IRQn);
}

/**
 * @brief Gibt die aktuelle Anzahl der Tastendrücke zurück
 * @return Anzahl der erfassten Tastendrücke
 * 
 * Diese Funktion kann vom Hauptprogramm aufgerufen werden, um zu sehen,
 * wie oft der Taster bereits gedrückt wurde.
 */
uint32_t ExampleInterrupts_GetButtonCount(void)
{
    return button_press_count;
}

/**
 * @brief Callback-Funktion für GPIO-Interrupts
 * @param GPIO_Pin: Die Pin-Nummer, die den Interrupt ausgelöst hat
 * 
 * Diese Funktion wird AUTOMATISCH von der HAL aufgerufen, wenn ein
 * GPIO-Interrupt auftritt. Das ist die ISR (Interrupt Service Routine).
 * 
 * Ablauf:
 * 1. EXTI15_10_IRQHandler() wird aufgerufen (in stm32f4xx_it.c)
 * 2. Diese ruft HAL_GPIO_EXTI_IRQHandler(GPIO_PIN_13) auf
 * 3. HAL_GPIO_EXTI_IRQHandler() aufräumen und diese Callback-Funktion aufrufen
 * 4. Diese Funktion wird ausgeführt
 * 
 * WICHTIG: Diese Funktion soll schnell sein! ISRs sollten nicht zu lange dauern!
 */
void HAL_GPIO_EXTI_Callback(uint16_t GPIO_Pin)
{
    /* Überprüfe, ob es wirklich der Taster B1 war, der den Interrupt ausgelöst hat
       (Sicherheitsmaßnahme: Es gibt andere GPIO-Pins, die auch Interrupts auslösen könnten) */
    if (GPIO_Pin == B1_Pin)
    {

         stop_robot();

        /* Inkrementiere den Zähler: button_press_count + 1
           Dies zählt mit, wie oft der Taster gedrückt wurde */
        button_press_count++;

        /* Toggel die LED (Umschaltlogik):
           Wenn led_state == 0 (falsch), setze es auf 1
           Wenn led_state != 0 (wahr), setze es auf 0
           Ternärer Operator: Bedingung ? Wert_wenn_wahr : Wert_wenn_falsch */
        led_state = led_state ? 0U : 1U;
        
        /* Schreibe den neuen LED-Status in den GPIO-Pin:
           - Wenn led_state == 1: GPIO_PIN_SET (HIGH = 3,3V) → LED leuchtet
           - Wenn led_state == 0: GPIO_PIN_RESET (LOW = 0V) → LED aus
           
           Ternärer Operator mit Bedingung: 
           led_state ? GPIO_PIN_SET : GPIO_PIN_RESET */
        HAL_GPIO_WritePin(LD2_GPIO_Port, LD2_Pin, led_state ? GPIO_PIN_SET : GPIO_PIN_RESET);
    }
}

