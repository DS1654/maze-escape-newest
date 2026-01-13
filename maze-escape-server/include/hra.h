#ifndef MAZE_ESCAPE_SERVER__INCLUDE_HRA_H
#define MAZE_ESCAPE_SERVER__INCLUDE_HRA_H

#include "../shared/typy.h"
#include "../shared/protokol.h"
#include <stdint.h>

int hra_inicializuj(HernyStav* stav, const char* mapa_subor);
int hra_resetuj(HernyStav* stav, const char* mapa_subor);

void hra_spracuj_input(HernyStav* stav, int8_t smer_x, int8_t smer_y, uint8_t tlacidla, uint16_t dt_ms);

#endif /* MAZE_ESCAPE_SERVER__INCLUDE_HRA_H */


