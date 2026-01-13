#ifndef MAZE_ESCAPE_SERVER__SHARED_TYPY_H
#define MAZE_ESCAPE_SERVER__SHARED_TYPY_H

#include <stdint.h>

#define MAPA_SIRKA 32
#define MAPA_VYSKA 32

typedef struct __attribute__((packed)) {
    char polia[MAPA_VYSKA][MAPA_SIRKA]; /* znaky mapy */
} Mapa32;

typedef struct __attribute__((packed)) {
    Mapa32 mapa;

    /* PLYNULÁ pozícia hráča v "tile jednotkách"
       napr. x=1.5 znamená stred políčka (1,1) */
    float hrac_x;
    float hrac_y;

    int16_t kluce_zostavaju; /* koľko '$' zostáva */
    uint8_t pauza;           /* 0/1 */
    uint8_t vyhra;           /* 0/1 */
} HernyStav;

#endif /* MAZE_ESCAPE_SERVER__SHARED_TYPY_H */







