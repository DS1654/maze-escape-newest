#ifndef MAZE_ESCAPE_SERVER__INCLUDE_MAPY_H
#define MAZE_ESCAPE_SERVER__INCLUDE_MAPY_H

#include "../shared/typy.h"

/* Načíta 32x32 znakov z textového súboru do mapa->polia. */
int mapy_nacitaj(Mapa32* mapa, const char* subor);

/* Nájde znak v mape. Vracia 0 ak nájde, -1 ak nie. */
int mapy_najdi(const Mapa32* mapa, char znak, int* x, int* y);

/* Spočíta výskyt znaku v mape. */
int mapy_spocitaj(const Mapa32* mapa, char znak);

#endif /* MAZE_ESCAPE_SERVER__INCLUDE_MAPY_H */

