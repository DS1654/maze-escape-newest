#include "siet_win.h"

#include <stdio.h>
#include <string.h>

#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <winsock2.h>
#include <ws2tcpip.h>

#pragma comment(lib, "ws2_32.lib")

int siet_win_startuj(void) {
    WSADATA wsa;
    if (WSAStartup(MAKEWORD(2, 2), &wsa) != 0) {
        fprintf(stderr, "Klient: WSAStartup zlyhalo (WSA=%d)\n", WSAGetLastError());
        return -1;
    }
    return 0;
}

void siet_win_zastav(void) {
    WSACleanup();
}

void siet_win_zavri(int sock) {
    if (sock >= 0) {
        closesocket((SOCKET)sock);
    }
}

/* return: 0 OK, 1 = spojenie nezive, -1 = chyba */
int siet_win_send_all(int sock, const void* data, int dlzka) {
    const char* p = (const char*)data;
    int left = dlzka;

    while (left > 0) {
        int n = send((SOCKET)sock, p, left, 0);

        if (n == SOCKET_ERROR) {
            int e = WSAGetLastError();
            if (e == WSAECONNRESET || e == WSAECONNABORTED || e == WSAENOTCONN || e == WSAENOTSOCK) {
                return 1;
            }
            fprintf(stderr, "Klient: send chyba (WSA=%d)\n", e);
            return -1;
        }

        if (n == 0) return 1;

        p += n;
        left -= n;
    }

    return 0;
}

/* return: 0 OK, 1 = EOF/reset, -1 = chyba */
int siet_win_recv_all(int sock, void* data, int dlzka) {
    char* p = (char*)data;
    int left = dlzka;

    while (left > 0) {
        int n = recv((SOCKET)sock, p, left, 0);

        if (n == 0) return 1;

        if (n == SOCKET_ERROR) {
            int e = WSAGetLastError();
            if (e == WSAEINTR) continue;

            if (e == WSAECONNRESET || e == WSAECONNABORTED || e == WSAENOTSOCK) {
                return 1;
            }

            fprintf(stderr, "Klient: recv chyba (WSA=%d)\n", e);
            return -1;
        }

        p += n;
        left -= n;
    }

    return 0;
}

int siet_win_pripoj(const char* ip, uint16_t port) {
    char port_str[16];
    snprintf(port_str, sizeof(port_str), "%u", (unsigned)port);

    struct addrinfo hints;
    memset(&hints, 0, sizeof(hints));
    hints.ai_family = AF_INET;
    hints.ai_socktype = SOCK_STREAM;

    struct addrinfo* res = NULL;
    if (getaddrinfo(ip, port_str, &hints, &res) != 0) {
        fprintf(stderr, "Klient: getaddrinfo zlyhalo\n");
        return -1;
    }

    SOCKET s = socket(res->ai_family, res->ai_socktype, res->ai_protocol);
    if (s == INVALID_SOCKET) {
        fprintf(stderr, "Klient: socket zlyhal (WSA=%d)\n", WSAGetLastError());
        freeaddrinfo(res);
        return -1;
    }

    if (connect(s, res->ai_addr, (int)res->ai_addrlen) != 0) {
        fprintf(stderr, "Klient: connect zlyhal (WSA=%d)\n", WSAGetLastError());
        closesocket(s);
        freeaddrinfo(res);
        return -1;
    }

    freeaddrinfo(res);
    return (int)s;
}

int siet_win_posli_spravu(int sock, uint16_t typ, const void* data, uint16_t dlzka) {
    /* spravna hlavička: do bufferu skopíruj network-order 16-bit hodnoty */
    unsigned char hdr[4];
    uint16_t typ_net = htons(typ);
    uint16_t dlzka_net = htons(dlzka);

    memcpy(hdr + 0, &typ_net, 2);
    memcpy(hdr + 2, &dlzka_net, 2);

    int rc = siet_win_send_all(sock, hdr, 4);
    if (rc != 0) return rc;

    if (dlzka > 0 && data != NULL) {
        rc = siet_win_send_all(sock, data, (int)dlzka);
        if (rc != 0) return rc;
    }

    return 0;
}

/* return: 0 OK, 1 = EOF/reset, -1 = chyba */
int siet_win_prijmi_hlavicku(int sock, uint16_t* typ, uint16_t* dlzka) {
    unsigned char hdr[4];

    int rc = siet_win_recv_all(sock, hdr, 4);
    if (rc != 0) return rc;

    uint16_t typ_net = 0;
    uint16_t dlzka_net = 0;

    memcpy(&typ_net, hdr + 0, 2);
    memcpy(&dlzka_net, hdr + 2, 2);

    *typ = ntohs(typ_net);
    *dlzka = ntohs(dlzka_net);
    return 0;
}

int siet_win_precitaj_hlavicku(int sock, uint16_t* typ, uint16_t* dlzka) {
    return siet_win_prijmi_hlavicku(sock, typ, dlzka);
}
