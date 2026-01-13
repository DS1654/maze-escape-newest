#include "klient.h"
#include "protokol.h"
#include "siet_win.h"

#include <stdio.h>
#include <string.h>

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>


#define SSH_HOST "frios2.fri.uniza.sk"
#define SSH_USER "slamka7"
#define SSH_PORT 10022


#define REMOTE_CMD "bash -lc \"cd ~/semestralka/maze-escape-server && ./build/server\""



static PROCESS_INFORMATION g_ssh_pi;
static int ssh_bezi = 0;

static int ssh_stale_bezi(void) {
    if (!ssh_bezi) return 0;

    DWORD rc = WaitForSingleObject(g_ssh_pi.hProcess, 0);
    if (rc == WAIT_TIMEOUT) return 1;

    CloseHandle(g_ssh_pi.hThread);
    CloseHandle(g_ssh_pi.hProcess);
    ZeroMemory(&g_ssh_pi, sizeof(g_ssh_pi));
    ssh_bezi = 0;
    return 0;
}
/* NEFUNGUJE */
static int spusti_ssh_tunel_a_server(void) {
    if (ssh_stale_bezi()) {
        fprintf(stderr, "Klient: SSH tunel uz bezi\n");
        return 0;
    }

    char cmd[1300];
    snprintf(
        cmd, sizeof(cmd),
        "cmd.exe /c \"ssh -p %d "
        "-o ExitOnForwardFailure=yes "
        "-o ServerAliveInterval=30 "
        "-L 30000:127.0.0.1:30000 "
        "%s@%s %s\"",
        SSH_PORT, SSH_USER, SSH_HOST, REMOTE_CMD
    );

    STARTUPINFOA si;
    ZeroMemory(&si, sizeof(si));
    si.cb = sizeof(si);

    ZeroMemory(&g_ssh_pi, sizeof(g_ssh_pi));

    char cmdline[1300];
    strncpy(cmdline, cmd, sizeof(cmdline) - 1);
    cmdline[sizeof(cmdline) - 1] = '\0';

    BOOL ok = CreateProcessA(
        NULL,
        cmdline,
        NULL, NULL,
        FALSE,
        CREATE_NEW_CONSOLE,
        NULL,
        NULL,
        &si,
        &g_ssh_pi
    );

    if (!ok) {
        DWORD err = GetLastError();
        fprintf(stderr, "Klient: nepodarilo sa spustit ssh (err=%lu)\n", (unsigned long)err);
        return -1;
    }

    ssh_bezi = 1;
    fprintf(stderr, "Klient: spustam SSH tunel + server (ak pyta heslo, zadaj ho v novom okne)\n");
    return 0;
}

static int retry_pripojenie(const char* ip, uint16_t port) {
    for (int i = 0; i < 40; i++) {
        int s = siet_win_pripoj(ip, port);
        if (s >= 0) return s;
        Sleep(200);
    }
    return -1;
}

int klient_startuj(Klient* k, const char* meno, const char* ip, uint16_t port) {
    memset(k, 0, sizeof(*k));
    k->sock = -1;

    snprintf(k->meno, sizeof(k->meno), "%s", (meno && *meno) ? meno : "Hrac");
    snprintf(k->ip, sizeof(k->ip), "%s", (ip && *ip) ? ip : "127.0.0.1");
    k->port = (port != 0) ? port : 30000;

    if (siet_win_startuj() != 0) return -1;

    fprintf(stderr, "Klient: pripajam sa na %s:%u\n", k->ip, (unsigned)k->port);
    k->sock = siet_win_pripoj(k->ip, k->port);

    if (k->sock < 0) {
        if (strcmp(k->ip, "127.0.0.1") == 0 && k->port == 30000) {
            fprintf(stderr, "Klient: server nedostupny -> spustam ho cez SSH\n");

            if (spusti_ssh_tunel_a_server() == 0) {
                fprintf(stderr, "Klient: skusam sa znovu pripojit...\n");
                k->sock = retry_pripojenie(k->ip, k->port);
            }
        }

        if (k->sock < 0) {
            fprintf(stderr, "Klient: pripojenie zlyhalo\n");
            siet_win_zastav();
            return -1;
        }
    }

    fprintf(stderr, "Klient: pripojene\n");
    return 0;
}

void klient_zastav(Klient* k) {
    if (!k) return;

    if (k->sock >= 0) {
        siet_win_zavri(k->sock);
        k->sock = -1;
    }

    siet_win_zastav();
}

int klient_posli_hello(Klient* k) {
    PayloadHello h;
    memset(&h, 0, sizeof(h));
    strncpy(h.meno, k->meno, sizeof(h.meno) - 1);

    fprintf(stderr, "Klient: HELLO odoslane\n");
    return siet_win_posli_spravu(k->sock, SPRAVA_HELLO, &h, (uint16_t)sizeof(h));
}


int klient_posli_input_stav(Klient* k, int8_t smer_x, int8_t smer_y, uint8_t tlacidla, uint16_t dt_ms) {
    PayloadInput in;
    memset(&in, 0, sizeof(in));

    in.smer_x = smer_x;
    in.smer_y = smer_y;
    in.tlacidla = tlacidla;
    in.dt_ms = dt_ms;

    return siet_win_posli_spravu(k->sock, SPRAVA_INPUT, &in, (uint16_t)sizeof(in));
}


int klient_posli_input(Klient* k, char klaves) {
    int8_t sx = 0, sy = 0;
    uint8_t tl = 0;

    switch (klaves) {
        case 'W': case 'w': sy = -1; break;
        case 'S': case 's': sy = +1; break;
        case 'A': case 'a': sx = -1; break;
        case 'D': case 'd': sx = +1; break;
        case 'P': case 'p': tl |= INPUT_TLACIDLO_PAUZA; break;
        default: break;
    }

    if ((unsigned char)klaves == 27) {
        tl |= INPUT_TLACIDLO_DISCONNECT;
    }

    return klient_posli_input_stav(k, sx, sy, tl, 16);
}

int klient_posli_disconnect(Klient* k) {
    fprintf(stderr, "Klient: DISCONNECT odoslane\n");
    return siet_win_posli_spravu(k->sock, SPRAVA_DISCONNECT, NULL, 0);
}
