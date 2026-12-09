
#ifndef EXAMPLE_FPU_H
#define EXAMPLE_FPU_H

#include "stm32f4xx_hal.h"
#include <stdint.h>

float calculateFloat(float x, float y);
void float_to_ieee754(float value, uint32_t *ieee754);
uint8_t Check_FPU_Errors(void);

// Struktur für ein sicheres Rechenergebnis
typedef struct {
    float value;
    int success;
} SafeResult;

SafeResult calculate_sensor_slope(float delta_y, float delta_x);

void rounding_error(void); 

void FPU_EnableFlushToZero(void);
void FPU_DisableFlushToZero(void);
void zeige_genauigkeit(float zahl);

#endif // EXAMPLE_FPU_H