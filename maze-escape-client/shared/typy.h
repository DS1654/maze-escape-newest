#ifndef TYPY_H
#define TYPY_H

#include <stdint.h>

#define MAPA_SIRKA 32
#define MAPA_VYSKA 32

typedef struct __attribute__((packed)) {
    char polia[MAPA_VYSKA][MAPA_SIRKA];
} Mapa32;

typedef struct __attribute__((packed)) {
    Mapa32 mapa;


    float hrac_x;
    float hrac_y;

    int16_t kluce_zostavaju;
    uint8_t pauza;
    uint8_t vyhra;
} HernyStav;

#endif //TYPY_H

