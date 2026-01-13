#ifndef MAZE_ESCAPE_SERVER__INCLUDE_KONZOLA_H
#define MAZE_ESCAPE_SERVER__INCLUDE_KONZOLA_H

#include "server.h"

/* Spustí vlákno, ktoré číta stdin a pri "quit" nastaví ctx->koniec=1. */
int konzola_spusti(ServerContext* ctx);
void konzola_zastav(void);

#endif /* MAZE_ESCAPE_SERVER__INCLUDE_KONZOLA_H */


