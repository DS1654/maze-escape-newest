#include "../include/hra.h"
#include "../include/mapy.h"

#include <string.h>
#include <math.h>

/* polomer hraca v "tile" jednotkach */
static const float HRAC_R = 0.30f;

static int je_stena(char c) { return c == '#'; }

static void nastav_start(HernyStav* stav) {
    int sx = 0, sy = 0;
    if (mapy_najdi(&stav->mapa, 'S', &sx, &sy) == 0) {
        stav->hrac_x = (float)sx + 0.5f;
        stav->hrac_y = (float)sy + 0.5f;
    }
}

int hra_inicializuj(HernyStav* stav, const char* mapa_subor) {
    memset(stav, 0, sizeof(*stav));
    if (mapy_nacitaj(&stav->mapa, mapa_subor) != 0) return -1;

    stav->kluce_zostavaju = (int16_t)mapy_spocitaj(&stav->mapa, '$');
    stav->pauza = 0;
    stav->vyhra = 0;

    nastav_start(stav);
    return 0;
}

int hra_resetuj(HernyStav* stav, const char* mapa_subor) {
    return hra_inicializuj(stav, mapa_subor);
}

/* mimo mapy berieme ako stenu */
static char tile_na(const HernyStav* stav, int tx, int ty) {
    if (tx < 0 || tx >= MAPA_SIRKA || ty < 0 || ty >= MAPA_VYSKA) return '#';
    return stav->mapa.polia[ty][tx];
}

/* kolizia kruhu so stenami */
static int koliduje_so_stenou(const HernyStav* stav, float x, float y, float r) {
    float minx = x - r;
    float maxx = x + r;
    float miny = y - r;
    float maxy = y + r;

    int tx0 = (int)floorf(minx);
    int tx1 = (int)floorf(maxx);
    int ty0 = (int)floorf(miny);
    int ty1 = (int)floorf(maxy);

    for (int ty = ty0; ty <= ty1; ty++) {
        for (int tx = tx0; tx <= tx1; tx++) {
            if (je_stena(tile_na(stav, tx, ty))) return 1;
        }
    }
    return 0;
}

/* interakcie podľa tile pod stredom */
static void spracuj_interakciu(HernyStav* stav) {
    int tx = (int)floorf(stav->hrac_x);
    int ty = (int)floorf(stav->hrac_y);
    if (tx < 0 || tx >= MAPA_SIRKA || ty < 0 || ty >= MAPA_VYSKA) return;

    char c = stav->mapa.polia[ty][tx];

    if (c == '$') {
        stav->mapa.polia[ty][tx] = '.';
        if (stav->kluce_zostavaju > 0) stav->kluce_zostavaju--;
    } else if (c == 'E') {
        if (stav->kluce_zostavaju == 0) {
            stav->vyhra = 1;
        }
    }
    
}

void hra_spracuj_input(HernyStav* stav, int8_t smer_x, int8_t smer_y, uint8_t tlacidla, uint16_t dt_ms) {
    if (stav->vyhra) return;

    if (tlacidla & INPUT_TLACIDLO_PAUZA) {
        stav->pauza = (uint8_t)(!stav->pauza);
    }
    if (stav->pauza) return;

    float dt = (float)dt_ms / 1000.0f;
    if (dt < 0.0f) dt = 0.0f;
    if (dt > 0.10f) dt = 0.10f;

    if (smer_x == 0 && smer_y == 0) {
        spracuj_interakciu(stav);
        return;
    }

    float vx = (float)smer_x;
    float vy = (float)smer_y;
    float len = sqrtf(vx * vx + vy * vy);
    if (len > 0.0001f) {
        vx /= len;
        vy /= len;
    }

    const float rychlost = 4.0f;

    float nx = stav->hrac_x + vx * rychlost * dt;
    float ny = stav->hrac_y + vy * rychlost * dt;

    /* sliding: X potom Y */
    float try_x = nx;
    float try_y = stav->hrac_y;

    if (!koliduje_so_stenou(stav, try_x, try_y, HRAC_R)) {
        stav->hrac_x = try_x;
    }

    try_x = stav->hrac_x;
    try_y = ny;

    if (!koliduje_so_stenou(stav, try_x, try_y, HRAC_R)) {
        stav->hrac_y = try_y;
    }

    spracuj_interakciu(stav);
}



