#include "exampleFloatVsFixed.h"
#include "cmsis_gcc.h"
#include <stdint.h>
#include "exampleZeit.h"
#include <math.h>
#include "arm_math.h"

void benchmark_float_fixed(void){

    float float_adder = 0.12345f;       // Abildung über IEEE 754 - Ungenauigkeit! 
    volatile float float_result = 0.0f;
    volatile int32_t fixed_result = 0;


    // Definitionen für Festkomma (Q16.16 Format: 16 Bit Ganzzahl, 16 Bit Nachkomma)
    #define FIXED_SHIFT 16
    #define TO_FIXED(x) ((int32_t)lroundf((x) * (1 << FIXED_SHIFT))) // x enthält die Ungenauigkeit aus der IEEE 754 Darstellung
    #define FROM_FIXED(x) ((float)(x) / (1 << FIXED_SHIFT))

  
    // Variablen für die Messung
    uint32_t start_cycles = 0;
    uint32_t stop_cycles = 0;
    uint32_t elapsed_cycles_float = 0;
    uint32_t elapsed_cycles_fixed = 0;


    // --- MESSUNG STARTEN ---
    start_cycles = DWT->CYCCNT;
    // ZU MESSENDER CODE-BLOCK (Beispiel: Eine kleine Schleife)
   
    for(int i = 0; i < 10000; i++) {
        float_result += float_adder; 
    }

    // --- MESSUNG STOPPEN ---
    stop_cycles = DWT->CYCCNT;
    // Differenz berechnen (Überläufe nach 2^32 Takten fängt die unsigned-Subtraktion automatisch ab!)
    elapsed_cycles_float = stop_cycles - start_cycles;




    int32_t fixed_adder = TO_FIXED(0.12345f); // Vorab in Festkomma wandeln
    fixed_result = TO_FIXED(0.0f);
    

    // --- MESSUNG STARTEN ---
    start_cycles = DWT->CYCCNT;
    // ZU MESSENDER CODE-BLOCK (Beispiel: Eine kleine Schleife)

    for(int i = 0; i < 10000; i++) {
        fixed_result += fixed_adder; 
    }

    // --- MESSUNG STOPPEN ---
    stop_cycles = DWT->CYCCNT;
    // Differenz berechnen (Überläufe nach 2^32 Takten fängt die unsigned-Subtraktion automatisch ab!)
    elapsed_cycles_fixed = stop_cycles - start_cycles;

    __NOP();
    
    q15_t A[3] = { 16384, 16384, 32767 }; // ~0.5, 0.5, ~1.0
    q15_t B[3] = { 16384, 32767, 16384 }; // ~0.5, 1.0, 0.5
    q15_t C[3];
    
    arm_mult_q15(A, B, C,3);

}

int16_t q_add (int16_t a, int16_t b){
    return a + b; 
}


int16_t q_add_sat(int16_t a, int16_t b)
{
    int16_t result;
    int32_t tmp;

    tmp = (int32_t)a + (int32_t)b;
    if (tmp > 0x7FFF)
        tmp = 0x7FFF;
    if (tmp < -1 * 0x8000)
        tmp = -1 * 0x8000;
    result = (int16_t)tmp;

    return result;
}



#define NUM_TAPS 4
#define BLOCK_SIZE 16

void fir_cmsis_q15(void){

    // Variablen für die Messung
    uint32_t start_cycles = 0;
    uint32_t stop_cycles = 0;
    uint32_t elapsed_cycles_fixed = 0;

 

    q15_t firCoeffs[NUM_TAPS] = {
    8192, 8192, 8192, 8192 };  // = 0.25 in Q15 → Summe = 1.0

    q15_t firState[BLOCK_SIZE + NUM_TAPS - 1];


    q15_t input[BLOCK_SIZE] = {
    0, 0, 0, 0,
    32767, 32767, 32767, 32767, 32767, 32767, 32767, 32767,
    0, 0, 0, 0};

    q15_t output[BLOCK_SIZE];

    arm_fir_instance_q15 S;


    arm_fir_init_q15(&S, NUM_TAPS, firCoeffs, firState, BLOCK_SIZE);

    // --- MESSUNG STARTEN ---
    start_cycles = DWT->CYCCNT;
    // ZU MESSENDER CODE-BLOCK 
    arm_fir_q15(&S, input, output, BLOCK_SIZE);
    // --- MESSUNG STOPPEN ---
    stop_cycles = DWT->CYCCNT;
    // Differenz berechnen (Überläufe nach 2^32 Takten fängt die unsigned-Subtraktion automatisch ab!)
    elapsed_cycles_fixed = stop_cycles - start_cycles;
    (void)elapsed_cycles_fixed; // Verhindere "unused variable"-Warnung
    __NOP();
    
}

void fir_q15(void)
{
    // Variablen für die Messung
    uint32_t start_cycles = 0;
    uint32_t stop_cycles = 0;
    uint32_t elapsed_cycles_fixed = 0;

    // Q15-Koeffizienten (0.25)
    int16_t h_q15[NUM_TAPS] = {
   8192, 8192, 8192, 8192 };  // = 0.25 in Q15 → Summe = 1.0


    // Eingangssignal
    int16_t x_q15[BLOCK_SIZE] = {
    0, 0, 0, 0,
    32767, 32767, 32767, 32767, 32767, 32767, 32767, 32767,
    0, 0, 0, 0};


    int16_t y_q15[BLOCK_SIZE];
    (void)y_q15; // Verhindere "unused variable"-Warnung

    // --- MESSUNG STARTEN ---
    start_cycles = DWT->CYCCNT;

    for (int n = 0; n < BLOCK_SIZE; n++)
    {
        int32_t acc = 0;

        for (int k = 0; k < NUM_TAPS; k++)
        {
            if (n >= k)
            {
                acc += (int32_t)x_q15[n - k] * h_q15[k];
            }
        }

        // Von Q47 zurück nach Q15
        acc >>= 15;

        // Sättigung
        if (acc > INT16_MAX)
            acc = INT16_MAX;
        else if (acc < INT16_MIN)
            acc = INT16_MIN;

        y_q15[n] = (int16_t)acc;
    }

    // --- MESSUNG STOPPEN ---
    stop_cycles = DWT->CYCCNT;

    elapsed_cycles_fixed = stop_cycles - start_cycles;
    (void)elapsed_cycles_fixed;
}

void fir_cmsis_q31(void){

    // Variablen für die Messung
    uint32_t start_cycles = 0;
    uint32_t stop_cycles = 0;
    uint32_t elapsed_cycles_fixed = 0;

    #define BLOCK_SIZE 16

q31_t firCoeffs[NUM_TAPS] = {
    536870912,
    536870912,
    536870912,
    536870912
};
    q31_t firState[BLOCK_SIZE + NUM_TAPS - 1];


q31_t input[BLOCK_SIZE] =
{
    0,0,0,0,
    2147483647,2147483647,2147483647,2147483647,
    2147483647,2147483647,2147483647,2147483647,
    0,0,0,0
};

    q31_t output[BLOCK_SIZE];

    arm_fir_instance_q31 S;


    arm_fir_init_q31(&S, NUM_TAPS, firCoeffs, firState, BLOCK_SIZE);

    // --- MESSUNG STARTEN ---
    start_cycles = DWT->CYCCNT;
    // ZU MESSENDER CODE-BLOCK 
    arm_fir_q31(&S, input, output, BLOCK_SIZE);
    // --- MESSUNG STOPPEN ---
    stop_cycles = DWT->CYCCNT;
    // Differenz berechnen (Überläufe nach 2^32 Takten fängt die unsigned-Subtraktion automatisch ab!)
    elapsed_cycles_fixed = stop_cycles - start_cycles;
    (void)elapsed_cycles_fixed; // Verhindere "unused variable"-Warnung
    __NOP();
}

void fir_q31(void)
{
    // Variablen für die Messung
    uint32_t start_cycles = 0;
    uint32_t stop_cycles = 0;
    uint32_t elapsed_cycles_fixed = 0;

    // Q31-Koeffizienten (0.25)
    int32_t h_q31[NUM_TAPS] = {
        536870912,
        536870912,
        536870912,
        536870912
    };

    // Eingangssignal
    int32_t x_q31[BLOCK_SIZE] = {
        0, 0, 0, 0,
        2147483647, 2147483647, 2147483647, 2147483647,
        2147483647, 2147483647, 2147483647, 2147483647,
        0, 0, 0, 0
    };

    int32_t y_q31[BLOCK_SIZE];
    (void)y_q31; // Verhindere "unused variable"-Warnung

    // --- MESSUNG STARTEN ---
    start_cycles = DWT->CYCCNT;

    for (int n = 0; n < BLOCK_SIZE; n++)
    {
        int64_t acc = 0;

        for (int k = 0; k < NUM_TAPS; k++)
        {
            if (n >= k)
            {
                acc += (int64_t)x_q31[n - k] * h_q31[k];
            }
        }

        // Von Q62 zurück nach Q31
        acc >>= 31;

        // Sättigung
        if (acc > INT32_MAX)
            acc = INT32_MAX;
        else if (acc < INT32_MIN)
            acc = INT32_MIN;

        y_q31[n] = (int32_t)acc;
    }

    // --- MESSUNG STOPPEN ---
    stop_cycles = DWT->CYCCNT;

    elapsed_cycles_fixed = stop_cycles - start_cycles;
    (void)elapsed_cycles_fixed;
}

void fir_cmsis_f32(void)
{
    uint32_t start_cycles = 0;
    uint32_t stop_cycles  = 0;
    uint32_t elapsed_cycles_float = 0;

    #define BLOCK_SIZE 16

    // ---------------------------
    // Koeffizienten (b_k)
    // ---------------------------
    float32_t firCoeffs[NUM_TAPS] =
    {
        0.1f, 0.1f, 0.1f, 0.1f
    };

    // ---------------------------
    // Eingangssignal
    // ---------------------------
    float32_t input[BLOCK_SIZE] =
    {
        0.0f,0.0f,0.0f,0.0f,
        1.0f,1.0f,1.0f,1.0f,
        1.0f,1.0f,1.0f,1.0f,
        0.0f,0.0f,0.0f,0.0f
    };

    volatile float32_t output[BLOCK_SIZE];

    // ---------------------------
    // State Buffer
    // ---------------------------
    float32_t firState[BLOCK_SIZE + NUM_TAPS - 1];

    // ---------------------------
    // CMSIS FIR Instance
    // ---------------------------
    arm_fir_instance_f32 S;

    arm_fir_init_f32(&S, NUM_TAPS, firCoeffs, firState, BLOCK_SIZE);

    // =========================================================
    // MESSUNG START
    // =========================================================
    start_cycles = DWT->CYCCNT;

    arm_fir_f32(&S, input, output, BLOCK_SIZE);

    // =========================================================
    // MESSUNG STOP
    // =========================================================
    stop_cycles = DWT->CYCCNT;

    elapsed_cycles_float = stop_cycles - start_cycles;

    (void)elapsed_cycles_float;
}

void fir_f32(void)
{

    float32_t h[NUM_TAPS] = {0.25f, 0.25f, 0.25f, 0.25f};

    float32_t x[BLOCK_SIZE] = {
    0, 0, 0, 0, 
    1, 1, 1, 1, 1, 1, 1, 1,
    0, 0, 0, 0};

    float32_t y[BLOCK_SIZE];

    // Variablen für die Messung
    uint32_t start_cycles = 0;
    uint32_t stop_cycles = 0;
    uint32_t elapsed_cycles_float = 0;

    // --- MESSUNG STARTEN ---
    start_cycles = DWT->CYCCNT;
    // ZU MESSENDER CODE-BLOCK (Beispiel: Eine kleine Schleife)

    for (int n = 0; n < BLOCK_SIZE; n++)
    {
        float32_t acc = 0.0f;

        for (int k = 0; k < NUM_TAPS; k++)
        {
            if (n - k >= 0)
                acc += h[k] * x[n - k];
        }

        y[n] = acc;
    }

    // --- MESSUNG STOPPEN ---
    stop_cycles = DWT->CYCCNT;
    // Differenz berechnen (Überläufe nach 2^32 Takten fängt die unsigned-Subtraktion automatisch ab!)
    elapsed_cycles_float = stop_cycles - start_cycles;
    (void)elapsed_cycles_float; // Verhindere "unused variable"-Warnung

}

