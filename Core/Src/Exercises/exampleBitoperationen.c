#include <stdint.h>

volatile uint16_t ADCON = 0;     // Beispielregister
volatile uint16_t P4OUT = 0;     // Beispiel-Portregister

#define BIT0  (1U << 0)
#define BIT1  (1U << 1)
#define BIT2  (1U << 2)
#define BIT3  (1U << 3)
#define BIT4  (1U << 4)
#define BIT5  (1U << 5)
#define BIT6  (1U << 6)
#define BIT7  (1U << 7)
#define BIT8  (1U << 8)
#define BIT9  (1U << 9)
#define BIT10 (1U << 10)
#define BIT11 (1U << 11)
#define BIT12 (1U << 12)
#define BIT13 (1U << 13)
#define BIT14 (1U << 14)
#define BIT15 (1U << 15)


void bitoperationen(void){
    /*-------------------------------------------------
      Aufgabe 1:
      Bits 0,2,3-7,13 und 15 setzen
    -------------------------------------------------*/
    ADCON = BIT0 | BIT2 | BIT3 | BIT4 | BIT5 |
             BIT6 | BIT7 | BIT13 | BIT15;

    /*-------------------------------------------------
      Aufgabe 2:
      Zusätzlich Bit 11 setzen
    -------------------------------------------------*/
    ADCON |= BIT11;

    /*-------------------------------------------------
      Aufgabe 3:
      Bit 5 löschen
    -------------------------------------------------*/
    ADCON &= ~BIT5;

    /*-------------------------------------------------
      Aufgabe 4:
      Bit 10 umschalten
    -------------------------------------------------*/
    ADCON ^= BIT10;

    /*-------------------------------------------------
      Aufgabe 5:
      Prüfen, ob Bit 4 gesetzt ist
    -------------------------------------------------*/
    ADCON = 1072;

    if (ADCON & BIT4)
    {
        // Bit 4 ist gesetzt
    }
    else
    {
        // Bit 4 ist nicht gesetzt
    }

    /*-------------------------------------------------
      Aufgabe 6:
      Nachweis: a + b == a | b
    -------------------------------------------------*/
    uint16_t a = BIT0;
    uint16_t b = BIT3;

    uint16_t summe = a + b;
    uint16_t oder = a | b;

    if (summe == oder)
    {
        // Gilt nur, wenn sich die Bits nicht überlappen.
    }

    /*-------------------------------------------------
      Aufgabe 7:
      Nur Bit 0 und Bit 4 im Port setzen
    -------------------------------------------------*/
    P4OUT |= BIT0 | BIT4;
}

