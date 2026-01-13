#ifndef MAZE_ESCAPE_SERVER__INCLUDE_SERVER_H
#define MAZE_ESCAPE_SERVER__INCLUDE_SERVER_H

#include <stdint.h>
#include "../shared/typy.h"

typedef struct {
    int listen_fd;
    int klient_fd;          /* -1 ak nie je klient */
    char meno_hraca[32];

    HernyStav stav;

    uint16_t port;
    char mapa_subor[256];

    int koniec;             /* nastavuje konzola alebo logika */
} ServerContext;

int server_spusti(ServerContext* ctx);

#endif /* MAZE_ESCAPE_SERVER__INCLUDE_SERVER_H */


