#include "exampleMeasValue.h"
#include "exampleZeit.h"


#define THRESHOLD  2000U

volatile uint16_t sensor_value = 2001U;
volatile uint8_t  output_state;

// Variablen für die Messung
uint32_t start_cycles = 0;
uint32_t stop_cycles = 0;
uint32_t elapsed_cycles = 0;

void process_measurement(void)
{

    // --- MESSUNG STARTEN ---
    start_cycles = DWT->CYCCNT;
    // ZU MESSENDER CODE-BLOCK (Beispiel: Eine kleine Schleife)

    // Messwert einlesen (z. B. ADC-Datenregister simuliert)
    uint16_t value = sensor_value;

    // Vergleich mit Schwellwert
    if (value > THRESHOLD){
    
        output_state = 1U;   // Ausgang EIN
        GPIOA->BSRR = GPIO_BSRR_BS5; // Beispiel: Pin PA5 setzen
    }
    else
    {
        output_state = 0U;   // Ausgang AUS
        GPIOA->BSRR = GPIO_BSRR_BR5; // Beispiel: Pin PA5 löschen
    }


    // --- MESSUNG STOPPEN ---
    stop_cycles = DWT->CYCCNT;
    // Differenz berechnen (Überläufe nach 2^32 Takten fängt die unsigned-Subtraktion automatisch ab!)
    elapsed_cycles = stop_cycles - start_cycles;

}