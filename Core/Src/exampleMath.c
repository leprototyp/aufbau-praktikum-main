#include "exampleMath.h"
#include <stdint.h>

/* @satisfies Additionsfunktion_009*/
void addTwoValues (uint32_t a, uint32_t b) {
    uint32_t c = a + b;
    (void)c; // Verhindert "unused variable" Warnung
}