#ifndef KLIENT_VLAKNO_H
#define KLIENT_VLAKNO_H

#include "typy.h"

/*
 * DÔLEŽITÉ:
 * <windows.h> NESMIE byť v .h, lebo koliduje s raylib.h (Rectangle, CloseWindow, ...).
 * Windows typy preto držíme ako "opaque" ukazovatele a windows.h dáme až do .c.
 */
typedef void* HANDLE;

typedef struct {
    int sock;

    /* stop flag pre vlakno (mení sa cez Interlocked* v .c) */
    volatile long stop;

    /* CRITICAL_SECTION* (alokovaný v .c) */
    void* mutex;

    HernyStav stav;
    int ma_stav;

    HANDLE handle_vlakna; /* HANDLE z CreateThread */
} KlientVlakno;

int klient_vlakno_spusti(KlientVlakno* kv, int sock);
void klient_vlakno_zastav(KlientVlakno* kv);

int klient_vlakno_ma_stav(KlientVlakno* kv);
void klient_vlakno_kopia_stavu(KlientVlakno* kv, HernyStav* out);

#endif// KLIENT_VLAKNO_H
