#ifndef MAZE_ESCAPE_SHARED__PROTOKOL_H
#define MAZE_ESCAPE_SHARED__PROTOKOL_H

#include <stdint.h>

/* nechaj, aj keď to priamo nepoužívame v hlavičke socket protokolu */
#define PROTOKOL_MAGIC 0x4D455A45u /* 'MEZE' */

typedef enum {
    SPRAVA_HELLO      = 1,
    SPRAVA_INPUT      = 2,
    SPRAVA_STATE      = 3,
    SPRAVA_DISCONNECT = 4
} TypSpravy;

#define MAX_MENO 32

typedef struct __attribute__((packed)) {
    char meno[MAX_MENO];
} PayloadHello;

/* tlacidla bitmask */
#define INPUT_TLACIDLO_PAUZA      0x01
#define INPUT_TLACIDLO_DISCONNECT 0x02

typedef struct __attribute__((packed)) {
    int8_t smer_x;     /* -1,0,1 */
    int8_t smer_y;     /* -1,0,1 */
    uint8_t tlacidla;  /* INPUT_TLACIDLO_* */
    uint16_t dt_ms;    /* delta time v milisekundach */
} PayloadInput;

#endif /* MAZE_ESCAPE_SHARED__PROTOKOL_H */




