#include "exampleFpu.h"
#include <stdio.h>
#include <string.h>
#include <stdint.h>
#include "cmsis_compiler.h" // Enthält hardwarenahe FPU-Zugriffe für ARM
#include <math.h>
#include "core_cm4.h" // Für direkten Zugriff auf die FPU-Register (FPSCR)
#include "float.h"

// Masken für die FPSCR-Statusbits (ARM Architektur) 
#define FPSCR_IOC (1 << 0) // Invalid Operation (z.B. 0/0 -> NaN)
#define FPSCR_DZC (1 << 1) // Division by Zero (z.B. x/0 -> Inf)
#define FPSCR_OFC (1 << 2) // Overflow (Zahl zu groß)
#define FPSCR_UFC (1 << 3) // Underflow (Zahl zu klein)
#define FPSCR_IDC (1 << 7) // Input Denormalized (Denormale Zahl als Input)

#define FPSCR_FZ_BIT   (1UL << 24) // Bit 24: Flush-to-Zero Mode Control


void FPU_EnableFlushToZero(void) {
    uint32_t fpscr = __get_FPSCR();
    fpscr |= FPSCR_FZ_BIT; // Setze FTZ-Bit
    __set_FPSCR(fpscr);
}


void FPU_DisableFlushToZero(void) {
    uint32_t fpscr = __get_FPSCR();
    fpscr &= ~FPSCR_FZ_BIT; // Lösche FTZ-Bit
    __set_FPSCR(fpscr);
}

/* @satisfies Float_to_IEEE754_004*/
void float_to_ieee754(float value, uint32_t *ieee754) {
    // Kopiert die 4 Bytes des Floats direkt in die 32-Bit-Variable
    memcpy(ieee754, &value, sizeof(value));

    uint32_t *floatAsInt = (uint32_t *)&value;
    (void) floatAsInt; // Verhindert "unused variable" Warnung
    // Vorzeichen: (*floatAsInt >> 31) & 0x1
    // Exponent:   (*floatAsInt >> 23) & 0xFF
    // Mantisse:   (*floatAsInt & 0x7FFFFF)
}

/* @satisfies Ungenauigkeit_008 */
void zeige_genauigkeit(float zahl) {
    // floatnext (C11) liefert die nächstgrößere darstellbare Zahl
    // Alternativ simulieren wir den kleinstmöglichen Schritt via Bit-Muster
    volatile float naechste = zahl;
    (*((unsigned int*)&naechste))++; 

    float absoluter_fehler = naechste - zahl;
    float relativer_fehler = absoluter_fehler / zahl;

    printf("Zahl: %e | Abs. Fehler: %e | Rel. Fehler: %e\n", 
           zahl, absoluter_fehler, relativer_fehler);
}

/* @satisfies IEEE754_Sonderfaelle_006 */
SafeResult calculate_sensor_slope(float delta_y, float delta_x) {
    SafeResult result;
    
    // 1. FPSCR vorher explizit zurücksetzen, um alte Fehler zu löschen
    uint32_t fpscr_clear = __get_FPSCR() & ~(FPSCR_IOC | FPSCR_DZC | FPSCR_OFC);
    __set_FPSCR(fpscr_clear);

    // 2. Die FPU-Operation ausführen
    result.value = delta_y / delta_x;

    // 3. FPSCR nach der Operation auslesen
    uint32_t fpscr_status = __get_FPSCR();

    // 4. Sonderfälle hart in der Software abfangen
    if (fpscr_status & FPSCR_IOC) {
        // Fall: 0.0 / 0.0 -> NaN ist entstanden
        printf("[FPU WARNUNG] Ungültige Operation! NaN erkannt.\n");
        result.value = 0.0f; // Sicherer Ersatzwert (Safe-State)
        result.success = 0;   // Fehler-Flag für das System setzen
    } 
    else if (fpscr_status & FPSCR_DZC) {
        // Fall: x / 0.0 -> Unendlich (Infinity) ist entstanden
        printf("[FPU WARNUNG] Division durch Null! Unendlich abgefangen.\n");
        result.value = (delta_y > 0) ? 99999.0f : -99999.0f; // Sättigungsgrenze
        result.success = 1; // Eventuell tolerierbar, je nach Systemanforderung
    } 
    else if (fpscr_status & FPSCR_OFC) {
        // Fall: Exponent ist übergelaufen
        printf("[FPU WARNUNG] Numerischer Überlauf!\n");
        result.value = (result.value > 0) ? 99999.0f : -99999.0f;
        result.success = 0;
    } 
     else if (fpscr_status & FPSCR_IDC) {
        printf("[FPU WARNUNG] Denormale Zahl als Input erkannt!\n");
        
        // Veranschaulichung des FTZ-Effekts:
        // Ist FTZ aktiv (Bit 24 gesetzt), wurde der Input intern als exakte 0.0 behandelt!
        if (fpscr_status & (1UL << 24)) {
            printf("  -> FTZ ist AKTIV: Input wurde intern hart als 0.0 gewertet.\n");
        } else {
            printf("  -> FTZ ist INAKTIV: Berechnung läuft langsam in Software-Emulation.\n");
        }
        
        result.success = 1; // Wert ist mathematisch noch gültig
    }
    // Underflow (Wenn das ERGEBNIS denormal wird)
    else if (fpscr_status & FPSCR_UFC) {
        printf("[FPU WARNUNG] Underflow! Ergebnis ist extrem nah an Null.\n");
        if (result.value == 0.0f) {
            printf("  -> FTZ hat das Ergebnis auf exakt 0.0 geplusht.\n");
        }
        result.success = 1;
    }
    else {
        // Alles in Ordnung (Normaler IEEE 754 Wert)
        result.success = 1;
    }

    return result;
}


float calculateFloat(float x, float y) {
    
    return x / y;
}

/* @satisfies IEEE754_Sonderfaelle_006*/
uint8_t Check_FPU_Errors(void)
{ 
    // 1. FPSCR-Register auslesen
    uint32_t fpscr_val = __get_FPSCR();
    
    // 2. Bit 1 prüfen (DZC - Division by Zero Cumulative Flag)
    if (fpscr_val & (1UL << 1)) 
    {
        // Flag in der Hardware zurücksetzen
        __set_FPSCR(fpscr_val & ~(1UL << 1)); 
        
        return 1; // Fehler signalisieren
    }
     
    return 0; // Kein Fehler
}

/* @satisfies Ungenauigkeit_008 */
void rounding_error(void){ 
    float sum_float = 0.0f;
    double sum_double = 0.0;
    float addend = 0.1f;

    for (int i = 0; i < 10000; i++) {
        sum_float += addend;
        sum_double += addend;
    }

    __NOP(); // Platzhalter für Debugging oder Breakpoint
}



