#ifndef KLIENT_H
#define KLIENT_H

#include <stdint.h>

typedef struct {
    int sock;
    char meno[32];
    char ip[64];
    uint16_t port;
} Klient;

int klient_startuj(Klient* k, const char* meno, const char* ip, uint16_t port);
void klient_zastav(Klient* k);

int klient_posli_hello(Klient* k);

/* NOVÉ: plynulý input (posielaj každý frame podľa IsKeyDown) */
int klient_posli_input_stav(Klient* k, int8_t smer_x, int8_t smer_y, uint8_t tlacidla, uint16_t dt_ms);

/* staré API nechávam kvôli kompatibilite (ak ho niekde ešte voláš) */
int klient_posli_input(Klient* k, char klaves);

int klient_posli_disconnect(Klient* k);

#endif// KLIENT_H
