#include "../include/mapy.h"

#include <errno.h>
#include <stdio.h>
#include <string.h>

int mapy_nacitaj(Mapa32* mapa, const char* subor) {
    FILE* f = fopen(subor, "rb");
    if (!f) return -1;

    char line[256];
    for (int y = 0; y < MAPA_VYSKA; y++) {
        if (!fgets(line, sizeof(line), f)) {
            fclose(f);
            errno = EINVAL;
            return -1;
        }
        /* očakávame aspoň 32 znakov */
        if ((int)strlen(line) < MAPA_SIRKA) {
            fclose(f);
            errno = EINVAL;
            return -1;
        }
        for (int x = 0; x < MAPA_SIRKA; x++) {
            mapa->polia[y][x] = line[x];
        }
    }

    fclose(f);
    return 0;
}

int mapy_najdi(const Mapa32* mapa, char znak, int* x, int* y) {
    for (int yy = 0; yy < MAPA_VYSKA; yy++) {
        for (int xx = 0; xx < MAPA_SIRKA; xx++) {
            if (mapa->polia[yy][xx] == znak) {
                if (x) *x = xx;
                if (y) *y = yy;
                return 0;
            }
        }
    }
    return -1;
}

int mapy_spocitaj(const Mapa32* mapa, char znak) {
    int c = 0;
    for (int yy = 0; yy < MAPA_VYSKA; yy++) {
        for (int xx = 0; xx < MAPA_SIRKA; xx++) {
            if (mapa->polia[yy][xx] == znak) c++;
        }
    }
    return c;
}



