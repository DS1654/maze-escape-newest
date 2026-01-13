#include "../include/server.h"

#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint16_t nacitaj_port(void) {
    char* p = getenv("PORT");
    if (!p || !*p) return 30000;
    long v = strtol(p, NULL, 10);
    if (v < 1 || v > 65535) return 30000;
    return (uint16_t)v;
}

static void nacitaj_mapu(char* out, size_t cap) {
    const char* m = getenv("MAP");
    if (m && *m) {
        snprintf(out, cap, "%s", m);
    } else {
        snprintf(out, cap, "../maps/map01.txt");
    }
}

int main(void) {
    /* nech SIGPIPE nezabije server */
    signal(SIGPIPE, SIG_IGN);

    ServerContext ctx;
    memset(&ctx, 0, sizeof(ctx));
    ctx.klient_fd = -1;

    ctx.port = nacitaj_port();
    nacitaj_mapu(ctx.mapa_subor, sizeof(ctx.mapa_subor));

    fprintf(stderr, "Server: start (port=%u, mapa=%s)\n", (unsigned)ctx.port, ctx.mapa_subor);

    int rc = server_spusti(&ctx);

    fprintf(stderr, "Server: koniec (rc=%d)\n", rc);
    return (rc == 0) ? 0 : 1;
}




