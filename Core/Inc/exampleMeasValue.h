/* Header für Beispielmesswert - Deklarationen und MCU-Registerzugriff */
#ifndef EXAMPLEMEASVALUE_H
#define EXAMPLEMEASVALUE_H

#include <stdint.h>
#include "stm32f446xx.h"

extern volatile uint16_t sensor_value;
extern volatile uint8_t output_state;

void process_measurement(void);

#endif /* EXAMPLEMEASVALUE_H */

