#ifndef READANALOGIN_H
#define READANALOGIN_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/**
 * @brief Initialize ADC1 and PA0 as analog input.
 *
 * Call once before using readAnalogInput().
 */
void AnalogIn_Init(void);

/**
 * @brief Read a single ADC conversion from ADC1 channel 0 (PA0).
 *
 * @return 12-bit ADC value (0..4095)
 */
uint16_t readAnalogInput(void);

#ifdef __cplusplus
}
#endif

#endif /* READANALOGIN_H */
