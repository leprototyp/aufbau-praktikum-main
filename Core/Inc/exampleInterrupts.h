#ifndef EXAMPLEINTERRUPTS_H
#define EXAMPLEINTERRUPTS_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @file exampleInterrupts.h
 * @brief Header-Datei für das Button/LED Interrupt-Beispiel
 * 
 * Dieses Modul demonstriert die Verwendung von externen Interrupts (EXTI)
 * auf dem STM32F446RE Mikrokontroller:
 * - Button B1 (PC13) löst einen Interrupt aus
 * - LED LD2 (PA5) wird mit jedem Tastendruck umgeschaltet
 */

/**
 * @brief Initialisiert die Interrupt-Hardware (GPIO und EXTI)
 * 
 * Diese Funktion MUSS einmal am Anfang des Programms (in main.c) aufgerufen werden.
 * Sie konfiguriert:
 * - PA5 als digitalen Ausgang für die LED
 * - PC13 als Interrupt-Eingang für den Taster B1
 * - Den EXTI-Interrupt-Controller
 */
void ExampleInterrupts_Init(void);

/**
 * @brief Gibt die Anzahl der Tastendrücke zurück
 * @return Die Anzahl der erfassten Tastendrücke (uint32_t)
 * 
 * Diese Funktion kann verwendet werden, um im Hauptprogramm zu überprüfen,
 * wie oft der Taster bereits gedrückt wurde.
 * 
 * Beispiel:
 *   uint32_t count = ExampleInterrupts_GetButtonCount();
 *   printf("Button gedrückt: %d mal\n", count);
 */
uint32_t ExampleInterrupts_GetButtonCount(void);

#ifdef __cplusplus
}
#endif

#endif /* EXAMPLEINTERRUPTS_H */
