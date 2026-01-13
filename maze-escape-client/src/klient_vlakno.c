#include "klient_vlakno.h"
#include "protokol.h"
#include "siet_win.h"

#define WIN32_LEAN_AND_MEAN
#include <windows.h>

#include <stdio.h>
#include <string.h>
#include <stdlib.h>

/* pomocné makrá: stop je v .h ako long, ale Interlocked používa LONG */
#define STOP_PTR(kv) ((volatile LONG*)&((kv)->stop))
#define MUTEX_PTR(kv) ((CRITICAL_SECTION*)((kv)->mutex))

static int preskoc_payload(int sock, uint16_t dlzka) {
    char buf[256];
    uint16_t left = dlzka;

    while (left > 0) {
        uint16_t n = (left > (uint16_t)sizeof(buf)) ? (uint16_t)sizeof(buf) : left;
        int rr = siet_win_recv_all(sock, buf, (int)n);
        if (rr != 0) {
            return rr; /* 1 = EOF/reset, -1 = chyba */
        }
        left = (uint16_t)(left - n);
    }

    return 0;
}

static DWORD WINAPI klient_vlakno_proc(LPVOID param) {
    KlientVlakno* k = (KlientVlakno*)param;

    while (InterlockedCompareExchange(STOP_PTR(k), 0, 0) == 0) {
        uint16_t typ = 0, dlzka = 0;
        int rc = siet_win_prijmi_hlavicku(k->sock, &typ, &dlzka);

        if (rc == 1) {
            fprintf(stderr, "Klient: spojenie ukoncene (EOF/reset)\n");
            siet_win_zavri(k->sock);
            k->sock = -1;
            InterlockedExchange(STOP_PTR(k), 1);
            return 0;
        }

        if (rc != 0) {
            fprintf(stderr, "Klient: chyba citania hlavicky\n");
            siet_win_zavri(k->sock);
            k->sock = -1;
            InterlockedExchange(STOP_PTR(k), 1);
            return 0;
        }

        if (typ == SPRAVA_STATE) {
            if (dlzka != (uint16_t)sizeof(HernyStav)) {
                fprintf(stderr, "Klient: zla dlzka (%u), ocakavane %u\n",
                        (unsigned)dlzka, (unsigned)sizeof(HernyStav));

                int rr = preskoc_payload(k->sock, dlzka);
                if (rr != 0) {
                    fprintf(stderr, "Klient: spojenie/problem pri preskakovani payloadu\n");
                    siet_win_zavri(k->sock);
                    k->sock = -1;
                    InterlockedExchange(STOP_PTR(k), 1);
                    return 0;
                }
                continue;
            }

            HernyStav tmp;
            int rr = siet_win_recv_all(k->sock, &tmp, (int)sizeof(tmp));
            if (rr != 0) {
                fprintf(stderr, "Klient: chyba pri citani STATE\n");
                siet_win_zavri(k->sock);
                k->sock = -1;
                InterlockedExchange(STOP_PTR(k), 1);
                return 0;
            }

            EnterCriticalSection(MUTEX_PTR(k));
            k->stav = tmp;
            k->ma_stav = 1;
            LeaveCriticalSection(MUTEX_PTR(k));
        } else {
            int rr = preskoc_payload(k->sock, dlzka);
            if (rr != 0) {
                fprintf(stderr, "Klient: chyba pri preskakovani neznamej spravy\n");
                siet_win_zavri(k->sock);
                k->sock = -1;
                InterlockedExchange(STOP_PTR(k), 1);
                return 0;
            }
        }
    }

    return 0;
}

int klient_vlakno_spusti(KlientVlakno* kv, int sock) {
    memset(kv, 0, sizeof(*kv));
    kv->sock = sock;
    kv->stop = 0;
    kv->ma_stav = 0;

    kv->mutex = malloc(sizeof(CRITICAL_SECTION));
    if (!kv->mutex) {
        fprintf(stderr, "Klient: malloc pre mutex zlyhal\n");
        return -1;
    }
    InitializeCriticalSection(MUTEX_PTR(kv));

    kv->handle_vlakna = (HANDLE)CreateThread(NULL, 0, klient_vlakno_proc, kv, 0, NULL);
    if (kv->handle_vlakna == NULL) {
        fprintf(stderr, "Klient: CreateThread zlyhalo\n");
        DeleteCriticalSection(MUTEX_PTR(kv));
        free(kv->mutex);
        kv->mutex = NULL;
        return -1;
    }

    return 0;
}

void klient_vlakno_zastav(KlientVlakno* kv) {
    if (!kv) return;

    InterlockedExchange(STOP_PTR(kv), 1);

    /* odblokuj recv() zavretim socketu */
    if (kv->sock >= 0) {
        siet_win_zavri(kv->sock);
        kv->sock = -1;
    }

    if (kv->handle_vlakna) {
        WaitForSingleObject((HANDLE)kv->handle_vlakna, INFINITE);
        CloseHandle((HANDLE)kv->handle_vlakna);
        kv->handle_vlakna = NULL;
    }

    if (kv->mutex) {
        DeleteCriticalSection(MUTEX_PTR(kv));
        free(kv->mutex);
        kv->mutex = NULL;
    }
}

int klient_vlakno_ma_stav(KlientVlakno* kv) {
    int ms;
    EnterCriticalSection(MUTEX_PTR(kv));
    ms = kv->ma_stav;
    LeaveCriticalSection(MUTEX_PTR(kv));
    return ms;
}

void klient_vlakno_kopia_stavu(KlientVlakno* kv, HernyStav* out) {
    EnterCriticalSection(MUTEX_PTR(kv));
    *out = kv->stav;
    LeaveCriticalSection(MUTEX_PTR(kv));
}
