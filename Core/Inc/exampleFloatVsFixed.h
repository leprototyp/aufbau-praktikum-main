#ifndef EXAMPLE_FLOAT_VS_FIXED
#define EXAMPLE_FLOAT_VS_FIXED

#include "stm32f4xx_hal.h"
#include <stdint.h>

void benchmark_float_fixed(void);
int16_t q_add_sat(int16_t a, int16_t b);
void fir_cmsis_q15(void);
void fir_q15(void);
void fir_cmsis_q31(void);
void fir_f32(void);
void fir_q31(void);
void fir_cmsis_f32(void);
#endif