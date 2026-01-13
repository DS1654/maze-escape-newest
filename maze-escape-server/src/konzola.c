#include "../include/konzola.h"

#include <stdio.h>
#include <string.h>
#include <unistd.h>
#include <sys/select.h>
#include <pthread.h>

static pthread_t g_vlakno;
static int g_bezi = 0;
static ServerContext* g_ctx = NULL;

static void orez_koniec(char* s) {
    size_t n = strlen(s);
    while (n > 0 && (s[n - 1] == '\n' || s[n - 1] == '\r')) {
        s[n - 1] = '\0';
        n--;
    }
}

static void* konzola_proc(void* param) {
    (void)param;

    fprintf(stderr, "Server: konzola aktivna (napis 'quit' pre ukoncenie)\n");

    char riadok[128];

    while (g_ctx != NULL && !g_ctx->koniec) {
        fd_set rfds;
        FD_ZERO(&rfds);
        FD_SET(STDIN_FILENO, &rfds);

        struct timeval tv;
        tv.tv_sec = 0;
        tv.tv_usec = 200 * 1000; /* 200 ms */

        int rc = select(STDIN_FILENO + 1, &rfds, NULL, NULL, &tv);
        if (rc < 0) {
            break;
        }

        if (rc == 0) {
            continue; /* timeout -> skontrolujeme koniec a ideme dalej */
        }

        if (FD_ISSET(STDIN_FILENO, &rfds)) {
            if (fgets(riadok, sizeof(riadok), stdin) == NULL) {
                break; /* EOF */
            }

            orez_koniec(riadok);

            if (strcmp(riadok, "quit") == 0) {
                fprintf(stderr, "Server: prijaty prikaz 'quit' -> ukoncujem\n");
                g_ctx->koniec = 1;
                break;
            }
        }
    }

    return NULL;
}

int konzola_spusti(ServerContext* ctx) {
    if (g_bezi) return 0;

    g_ctx = ctx;
    g_bezi = 1;

    if (pthread_create(&g_vlakno, NULL, konzola_proc, NULL) != 0) {
        fprintf(stderr, "Server: nepodarilo sa spustit konzola vlakno\n");
        g_bezi = 0;
        g_ctx = NULL;
        return -1;
    }

    return 0;
}

void konzola_zastav(void) {
    if (!g_bezi) return;

    
    pthread_join(g_vlakno, NULL);

    g_bezi = 0;
    g_ctx = NULL;
}




