#include "stm32f4xx_hal.h"

// Funktion zur Initialisierung des Zykluszählers
void DWT_Init(void) {
    // 1. Core Debug Register: Trace-Einheit aktivieren (DEMCR = Debug Exception and Monitor Control Register)
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    
    // 2. DWT Register: Zykluszähler zurücksetzen
    DWT->CYCCNT = 0;
    
    // 3. DWT Control Register: Zykluszähler aktivieren
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
}

