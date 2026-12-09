#include "qProduktion.h"
#include "stm32f4xx_hal.h"
#include "arm_math.h"
#include <stdio.h>
#include <string.h>

/*----------------------------------------------------------
 * ADC-Konstanten
 *---------------------------------------------------------*/
#define ADC_MAX_VALUE           4095.0f 
#define ADC_REFERENCE           3.3f

#define LIMIT_VOLTAGE_LOWEST    0.10f
#define LIMIT_VOLTAGE_LOW       0.50f
#define LIMIT_VOLTAGE_HIGH      2.00f
#define LIMIT_VOLTAGE_HIGHEST   2.50f

#define LIMIT_SLOPE_HIGH        0.5f

#define SAMPLE_TIME_MS          0.1f

#define BLOCK_SIZE              1
#define NUM_TAPS                4

extern ADC_HandleTypeDef hadc1;

/*----------------------------------------------------------
 * Zustände
 *---------------------------------------------------------*/
typedef enum
{
    STATE_INIT = 0,
    STATE_READY = 1,
    STATE_WELDING_OK = 2,
    STATE_WARNING = 3,
    STATE_ERROR = 4,
    STATE_EMERGENCY_STOP = 5    

}SystemState_t;

/*----------------------------------------------------------
 * Ereignisse
 *---------------------------------------------------------*/
typedef enum
{
    EVENT_NONE = 0,

    EVENT_CURRENT_OK = 1,
    EVENT_CURRENT_WARNING = 2,
    EVENT_CURRENT_TOO_LOW = 3,
    EVENT_CURRENT_TOO_HIGH = 4,
    EVENT_CURRENT_RISING_FAST = 5,

    EVENT_EMERGENCY = 6

}Event_t;


/*----------------------------------------------------------
 * Globale Variablen
 *---------------------------------------------------------*/

static uint32_t sampleCounter = 0;
static float32_t last_filtered = 0.0f;
static uint8_t first_slope_calculation = 1;

volatile SystemState_t currentState = STATE_INIT;
volatile Event_t currentEvent = EVENT_NONE;

float32_t firState[BLOCK_SIZE + NUM_TAPS - 1];

float32_t firCoeffs[NUM_TAPS] =
{
    0.25f,
    0.25f,
    0.25f,
    0.25f
};

arm_fir_instance_f32 S;


/*----------------------------------------------------------
 * Initialisierung
 *---------------------------------------------------------*/

void init_current_meas(void)
{
    memset(firState,0,sizeof(firState));

    arm_fir_init_f32(
            &S,
            NUM_TAPS,
            firCoeffs,
            firState,
            BLOCK_SIZE);
}


/*----------------------------------------------------------
 * FIR
 *---------------------------------------------------------*/

float32_t filter_meas_values(float32_t value)
{
    float32_t output;

    arm_fir_f32(
            &S,
            &value,
            &output,
            BLOCK_SIZE);

    return output;
}


/*----------------------------------------------------------
 * ADC Callback
 *---------------------------------------------------------*/
volatile float32_t voltage;
volatile float32_t filtered;
volatile float32_t slope;


void HAL_ADC_ConvCpltCallback(ADC_HandleTypeDef *hadc)
{
    // Variablen für die Messung
    uint32_t start_cycles = 0;
    uint32_t stop_cycles = 0;
    uint32_t elapsed_cycles_float = 0;

    // --- MESSUNG STARTEN ---
    start_cycles = DWT->CYCCNT;
    // ZU MESSENDER CODE-BLOCK (Beispiel: Eine kleine Schleife)
   

    if(hadc->Instance != ADC1)
        return;



    voltage =
        ((float32_t)HAL_ADC_GetValue(hadc))
        * ADC_REFERENCE
        / ADC_MAX_VALUE;

    filtered = filter_meas_values(voltage);

    if(sampleCounter < NUM_TAPS)
    {
        sampleCounter++;
    }

    if(sampleCounter < NUM_TAPS)
    {
        return; //Filtered value is not valid yet, because the FIR filter needs NUM_TAPS samples to be valid.
    }

    if(first_slope_calculation)
    {
        slope = 0.0f; 
        first_slope_calculation = 0;
        last_filtered = filtered;

    }else {
        slope = (filtered - last_filtered) / SAMPLE_TIME_MS;
        last_filtered = filtered;
    }


    

    if(filtered < LIMIT_VOLTAGE_LOWEST)
    {
        currentEvent = EVENT_CURRENT_TOO_LOW;
    }
    else if(slope > LIMIT_SLOPE_HIGH)
    {
        currentEvent = EVENT_CURRENT_RISING_FAST;
    }
    else if(filtered < LIMIT_VOLTAGE_LOW)
    {
        currentEvent = EVENT_CURRENT_WARNING;
    }
    else if(filtered < LIMIT_VOLTAGE_HIGH)
    {
        currentEvent = EVENT_CURRENT_OK;
    }
    else if(filtered < LIMIT_VOLTAGE_HIGHEST)
    {
        currentEvent = EVENT_CURRENT_TOO_HIGH;
    }
    else
    {
        currentEvent = EVENT_EMERGENCY;
        stop_robot();
    }

    // --- MESSUNG STOPPEN ---
    stop_cycles = DWT->CYCCNT;
    // Differenz berechnen (Überläufe nach 2^32 Takten fängt die unsigned-Subtraktion automatisch ab!)
    elapsed_cycles_float = stop_cycles - start_cycles;

}


/*----------------------------------------------------------
 * State Machine
 *---------------------------------------------------------*/

void StateMachine_Run(void)
{

    switch(currentState)
    {

    case STATE_INIT:

        currentState = STATE_READY;

        break;


    case STATE_READY:

        if(currentEvent == EVENT_CURRENT_OK)
        {
            currentState = STATE_WELDING_OK;
        
        }

        if(currentEvent == EVENT_EMERGENCY)
        {
            currentState = STATE_EMERGENCY_STOP;
        }

        break;


    case STATE_WELDING_OK:

        if(currentEvent == EVENT_CURRENT_WARNING)
        {
            currentState = STATE_WARNING;
        }
        else if(currentEvent == EVENT_CURRENT_TOO_LOW)
        {
            currentState = STATE_ERROR;
        }
        else if(currentEvent == EVENT_CURRENT_TOO_HIGH)
        {
            currentState = STATE_ERROR;
        }
        else if(currentEvent == EVENT_EMERGENCY)
        {
            currentState = STATE_EMERGENCY_STOP;
        }
        else if(currentEvent == EVENT_CURRENT_RISING_FAST)
        {
            currentState = STATE_EMERGENCY_STOP;
        }

        break;


    case STATE_WARNING:

        if(currentEvent == EVENT_CURRENT_OK)
        {
            currentState = STATE_WELDING_OK;
        }
        else if(currentEvent == EVENT_CURRENT_TOO_LOW)
        {
            currentState = STATE_ERROR;
        }
        else if(currentEvent == EVENT_CURRENT_TOO_HIGH)
        {
            currentState = STATE_ERROR;
        }
        else if(currentEvent == EVENT_EMERGENCY)
        {
            currentState = STATE_EMERGENCY_STOP;
        }

        break;


    case STATE_ERROR:

        stop_robot();

        break;


    case STATE_EMERGENCY_STOP:

        //while(1)
        //{
         __NOP();    // Endlosschleife
        //}

        break;

    }

    /*
     * Ereignis als verarbeitet markieren.
     */
    //currentEvent = EVENT_NONE;
}


/*----------------------------------------------------------
 * Roboter stoppen
 *---------------------------------------------------------*/

void stop_robot(void)
{
    HAL_GPIO_WritePin(GPIOA, GPIO_PIN_5, GPIO_PIN_SET);
}