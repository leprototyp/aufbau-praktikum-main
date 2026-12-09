#include "exampleHal.h"

void setRegister(){
    //GPIOA->ODR |= (1 << 5); // Setze Bit 5 im Output Data Register von GPIOA
   // HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, GPIO_PIN_SET); // Alternative Methode mit HAL-Funktion
}

void toggle1sLed(void) {
    // Lässt die LED im Sekundentakt blinken
    HAL_GPIO_TogglePin(GPIOA, GPIO_PIN_5);
    HAL_Delay(1000); // Wartet exakt 1000 Millisekunden
}


void rms_filter(void){
float32_t buffer[100]; // Enthält Ihre ADC-Messwerte
float32_t sum = 0.0f;
float32_t rms_result;

for(int i = 0; i < 100; i++) {
    sum += buffer[i] * buffer[i];
}
rms_result = sqrtf(sum / 100.0f);

}


