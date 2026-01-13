#include "../include/server.h"
#include "../include/hra.h"
#include "../include/konzola.h"
#include "../shared/protokol.h"
#include "../shared/siet_posix.h"

#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <sys/select.h>
#include <time.h>
#include <unistd.h>
#include <stdint.h>

/* =========================
   NATVRDO ZOZNAM MAP
   =========================
   (server bezí z build/ -> mapy sú ../maps/)
*/
static const char* levelPaths[] = {
    "../maps/map01.txt",
    //"../maps/map02.txt",
    //"../maps/map03.txt",
   // "../maps/map04.txt",
//    "../maps/map05.txt",
 //   "../maps/map06.txt",
//    "../maps/map07.txt",
 //   "../maps/map08.txt",
//    "../maps/map09.txt",
 //   "../maps/map10.txt",
//    "../maps/map11.txt",
 //   "../maps/map12.txt",
//    "../maps/map13.txt",
//    "../maps/map14.txt",
 //   "../maps/map15.txt",
 //   "../maps/map16.txt",
//    "../maps/map17.txt",
//    "../maps/map18.txt",
//    "../maps/map19.txt",

//    "../maps/map20.txt"
};

#define LEVEL_COUNT ((int)(sizeof(levelPaths) / sizeof(levelPaths[0])))

/* aktualny level drzime ako index do pola */
static int g_level_idx = 0;

static void nastav_level_do_ctx(ServerContext* ctx, int idx) {
    if (idx < 0) idx = 0;
    if (idx >= LEVEL_COUNT) idx = LEVEL_COUNT - 1;
    snprintf(ctx->mapa_subor, sizeof(ctx->mapa_subor), "%s", levelPaths[idx]);
}

static void zatvor_klienta(ServerContext* ctx) {
    if (ctx->klient_fd >= 0) {
        close(ctx->klient_fd);
        ctx->klient_fd = -1;
    }
    memset(ctx->meno_hraca, 0, sizeof(ctx->meno_hraca));
}

static int posli_stav(ServerContext* ctx) {
    return siet_posli_spravu(ctx->klient_fd, SPRAVA_STATE, &ctx->stav, (uint16_t)sizeof(ctx->stav));
}

/* po vyhre nacitaj dalsi level */
static int prejdi_na_dalsi_level(ServerContext* ctx) {
    int dalsi = g_level_idx + 1;

    if (dalsi >= LEVEL_COUNT) {
        fprintf(stderr, "Server: dokoncil si posledny level (%d/%d).\n", g_level_idx + 1, LEVEL_COUNT); 
        return 0;
    }

    g_level_idx = dalsi;
    nastav_level_do_ctx(ctx, g_level_idx);

    if (hra_resetuj(&ctx->stav, ctx->mapa_subor) != 0) {
        fprintf(stderr, "Server: chyba nacitania mapy '%s' (errno=%d)\n", ctx->mapa_subor, errno);
        return -1;
    }

    fprintf(stderr, "Server: LEVEL UP -> %s\n", ctx->mapa_subor);

    if (posli_stav(ctx) != 0) return -1;
    return 0;
}

/* --- spravy --- */

static int prijmi_hello(ServerContext* ctx, uint16_t dlzka) {
    PayloadHello hello;
    memset(&hello, 0, sizeof(hello));

    if (dlzka != (uint16_t)sizeof(hello)) {
        fprintf(stderr, "Server: HELLO zla dlzka (%u)\n", dlzka);
        return -1;
    }

    /* siet_recv_all: 0=OK, -1=EOF/chyba */
    if (siet_recv_all(ctx->klient_fd, &hello, sizeof(hello)) != 0) return -1;

    strncpy(ctx->meno_hraca, hello.meno, sizeof(ctx->meno_hraca) - 1);
    ctx->meno_hraca[sizeof(ctx->meno_hraca) - 1] = '\0';

    fprintf(stderr, "Server: pripojil sa %s\n", ctx->meno_hraca[0] ? ctx->meno_hraca : "(nezname meno)");

    /* po HELLO posli stav */
    if (posli_stav(ctx) != 0) return -1;
    return 0;
}

/*
  INPUT tolerantny:
  - dlzka==1 -> stary klient (1 bajt klaves)
  - dlzka>=5 -> novy klient (sx, sy, tl, dt_ms) = 5 bajtov
*/
static int prijmi_input(ServerContext* ctx, uint16_t dlzka) {
    uint8_t buf[64];

    if (dlzka > sizeof(buf)) {
        /* preskoc obrovsky payload */
        uint16_t left = dlzka;
        char tmp[256];
        while (left > 0) {
            uint16_t n = (left > sizeof(tmp)) ? (uint16_t)sizeof(tmp) : left;
            if (siet_recv_all(ctx->klient_fd, tmp, n) != 0) return -1;
            left -= n;
        }
        return -1;
    }

    if (dlzka > 0) {
        if (siet_recv_all(ctx->klient_fd, buf, dlzka) != 0) return -1;
    }

    
    if (dlzka == 1) {
        char kl = (char)buf[0];

        int8_t sx = 0, sy = 0;
        uint8_t tl = 0;
        uint16_t dt = 64;

        if (kl == 'W' || kl == 'w') sy = -1;
        else if (kl == 'S' || kl == 's') sy = +1;
        else if (kl == 'A' || kl == 'a') sx = -1;
        else if (kl == 'D' || kl == 'd') sx = +1;
        else if (kl == 'P' || kl == 'p') tl = 1; /* pauza - ak mas inu masku, uprav */
        else if ((unsigned char)kl == 27) return 1; /* ESC -> disconnect */

        hra_spracuj_input(&ctx->stav, sx, sy, tl, dt);

        if (posli_stav(ctx) != 0) return -1;

        if (ctx->stav.vyhra) {
            if (prejdi_na_dalsi_level(ctx) != 0) return -1;
        }

        return 0;
    }
    
    if (dlzka >= 5) {
        int8_t sx = (int8_t)buf[0];
        int8_t sy = (int8_t)buf[1];
        uint8_t tl = (uint8_t)buf[2];
        uint16_t dt = (uint16_t)((uint16_t)buf[3] | ((uint16_t)buf[4] << 8));

        hra_spracuj_input(&ctx->stav, sx, sy, tl, dt);

        if (posli_stav(ctx) != 0) return -1;

        if (ctx->stav.vyhra) {
            if (prejdi_na_dalsi_level(ctx) != 0) return -1;
        }

        return 0;
    }

    return 0;
}

static int prijmi_disconnect(ServerContext* ctx, uint16_t dlzka) {
    /* bez payloadu, ale ak by niekto poslal, preskoc */
    if (dlzka > 0) {
        char tmp[256];
        uint16_t left = dlzka;
        while (left > 0) {
            uint16_t n = (left > sizeof(tmp)) ? (uint16_t)sizeof(tmp) : left;
            if (siet_recv_all(ctx->klient_fd, tmp, n) != 0) return -1;
            left -= n;
        }
    }

    fprintf(stderr, "Server: klient poslal DISCONNECT\n");
    return 1;
}


int server_spusti(ServerContext* ctx) { 
    g_level_idx = 0;
    nastav_level_do_ctx(ctx, g_level_idx);

    if (hra_inicializuj(&ctx->stav, ctx->mapa_subor) != 0) {
        fprintf(stderr, "Server: chyba nacitania mapy '%s' (errno=%d)\n", ctx->mapa_subor, errno);
        return -1;
    }

    ctx->listen_fd = siet_vytvor_listen_socket(ctx->port);
    if (ctx->listen_fd < 0) {
        fprintf(stderr, "Server: nepodarilo sa vytvorit listen socket (errno=%d)\n", errno);
        return -1;
    }

    if (konzola_spusti(ctx) != 0) {
        fprintf(stderr, "Server: nepodarilo sa spustit konzolu\n");
        close(ctx->listen_fd);
        return -1;
    }

    fprintf(stderr, "Server: startujem na mape: %s\n", ctx->mapa_subor);
    fprintf(stderr, "Server: cakam na klienta... (port %u)\n", ctx->port);

    time_t cas_odpojenia = 0;

    while (!ctx->koniec) {
        if (ctx->klient_fd < 0 && cas_odpojenia != 0) {
            time_t teraz = time(NULL);
            if (teraz - cas_odpojenia >= 15) {
                fprintf(stderr, "Server: 15s bez klienta -> koncim\n");
                ctx->koniec = 1;
                break;
            }
        }

        fd_set rfds;
        FD_ZERO(&rfds);

        int maxfd = ctx->listen_fd;
        FD_SET(ctx->listen_fd, &rfds);

        if (ctx->klient_fd >= 0) {
            FD_SET(ctx->klient_fd, &rfds);
            if (ctx->klient_fd > maxfd) maxfd = ctx->klient_fd;
        }

        struct timeval tv;
        tv.tv_sec = 0;
        tv.tv_usec = 200 * 1000;

        int sel = select(maxfd + 1, &rfds, NULL, NULL, &tv);
        if (sel < 0) {
            if (errno == EINTR) continue;
            fprintf(stderr, "Server: select chyba (errno=%d)\n", errno);
            break;
        }

        /* novy klient */
        if (FD_ISSET(ctx->listen_fd, &rfds)) {
            int cfd = siet_accept_klienta(ctx->listen_fd);
            if (cfd >= 0) {
                if (ctx->klient_fd >= 0) {
                    fprintf(stderr, "Server: pokus o 2. klienta -> odmietam\n");
                    close(cfd);
                } else {
                    ctx->klient_fd = cfd;
                    cas_odpojenia = 0;
                    fprintf(stderr, "Server: klient pripojeny\n");
                }
            }
        }

        /* spravy od klienta */
        if (ctx->klient_fd >= 0 && FD_ISSET(ctx->klient_fd, &rfds)) {
            uint16_t typ = 0, dlzka = 0;

            /* siet_precitaj_hlavicku: 0=OK, -1=EOF/chyba */
            int hr = siet_precitaj_hlavicku(ctx->klient_fd, &typ, &dlzka);
            if (hr != 0) {
                fprintf(stderr, "Server: klient sa odpojil (EOF/chyba) (errno=%d)\n", errno);
                zatvor_klienta(ctx);
                cas_odpojenia = time(NULL);
                continue;
            }

            int spr_rc = 0;

            if (typ == SPRAVA_HELLO) spr_rc = prijmi_hello(ctx, dlzka);
            else if (typ == SPRAVA_INPUT) spr_rc = prijmi_input(ctx, dlzka);
            else if (typ == SPRAVA_DISCONNECT) spr_rc = prijmi_disconnect(ctx, dlzka);
            else {
                fprintf(stderr, "Server: neznama sprava typ=%u, preskakujem payload\n", typ);
                char tmp[256];
                uint16_t left = dlzka;
                while (left > 0) {
                    uint16_t n = (left > sizeof(tmp)) ? (uint16_t)sizeof(tmp) : left;
                    if (siet_recv_all(ctx->klient_fd, tmp, n) != 0) { spr_rc = -1; break; }
                    left -= n;
                }
            }

            if (spr_rc == 1) {
                fprintf(stderr, "Server: klient odpojeny (na poziadanie)\n");
                zatvor_klienta(ctx);
                cas_odpojenia = time(NULL);
            } else if (spr_rc < 0) {
                fprintf(stderr, "Server: chyba spracovania spravy -> odpojim klienta\n");
                zatvor_klienta(ctx);
                cas_odpojenia = time(NULL);
            }
        }
    }

    fprintf(stderr, "Server: vypinam...\n");
    zatvor_klienta(ctx);
    close(ctx->listen_fd);
    ctx->listen_fd = -1;
    konzola_zastav();
    return 0;
}
