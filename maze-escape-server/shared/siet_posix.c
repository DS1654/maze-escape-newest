#include "../shared/siet_posix.h"

#include <arpa/inet.h>
#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

#include <netinet/in.h>
#include <sys/socket.h>

int siet_vytvor_listen_socket(uint16_t port) {
    int fd = socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) {
        perror("socket");
        return -1;
    }

    int yes = 1;
    if (setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &yes, sizeof(yes)) != 0) {
        perror("setsockopt(SO_REUSEADDR)");
        close(fd);
        return -1;
    }

    struct sockaddr_in addr;
    memset(&addr, 0, sizeof(addr));
    addr.sin_family = AF_INET;
    addr.sin_addr.s_addr = htonl(INADDR_ANY);
    addr.sin_port = htons(port);

    if (bind(fd, (struct sockaddr*)&addr, sizeof(addr)) != 0) {
        perror("bind");
        close(fd);
        return -1;
    }

    if (listen(fd, 16) != 0) {
        perror("listen");
        close(fd);
        return -1;
    }

    return fd;
}

int siet_accept_klienta(int listen_fd) {
    struct sockaddr_in caddr;
    socklen_t clen = sizeof(caddr);

    int cfd = accept(listen_fd, (struct sockaddr*)&caddr, &clen);
    if (cfd < 0) {
        perror("accept");
        return -1;
    }

    return cfd;
}

/* return: 0 OK, 1 = spojenie nezive, -1 = chyba */
int siet_send_all(int fd, const void* data, size_t len) {
    const unsigned char* p = (const unsigned char*)data;
    size_t left = len;

    while (left > 0) {
        /* MSG_NOSIGNAL aby server nezomrel na SIGPIPE */
        ssize_t n = send(fd, p, left, MSG_NOSIGNAL);
        if (n < 0) {
            if (errno == EINTR) continue;
            perror("send");
            return -1;
        }
        if (n == 0) return 1;

        p += (size_t)n;
        left -= (size_t)n;
    }

    return 0;
}

/* return: 0 OK, 1 = EOF, -1 = chyba */
int siet_recv_all(int fd, void* data, size_t len) {
    unsigned char* p = (unsigned char*)data;
    size_t left = len;

    while (left > 0) {
        ssize_t n = recv(fd, p, left, 0);
        if (n < 0) {
            if (errno == EINTR) continue;
            perror("recv");
            return -1;
        }
        if (n == 0) return 1;

        p += (size_t)n;
        left -= (size_t)n;
    }

    return 0;
}

int siet_posli_spravu(int fd, uint16_t typ, const void* payload, uint16_t dlzka) {
    unsigned char hdr[4];
    uint16_t typ_net = htons(typ);
    uint16_t dlzka_net = htons(dlzka);

    memcpy(hdr + 0, &typ_net, 2);
    memcpy(hdr + 2, &dlzka_net, 2);

    int rc = siet_send_all(fd, hdr, sizeof(hdr));
    if (rc != 0) return rc;

    if (dlzka > 0 && payload != NULL) {
        rc = siet_send_all(fd, payload, (size_t)dlzka);
        if (rc != 0) return rc;
    }

    return 0;
}

/* return: 0 OK, 1 = EOF/reset, -1 = chyba */
int siet_precitaj_hlavicku(int fd, uint16_t* typ, uint16_t* dlzka) {
    if (!typ || !dlzka) return -1;

    unsigned char hdr[4];
    int rc = siet_recv_all(fd, hdr, sizeof(hdr));
    if (rc != 0) return rc;

    uint16_t typ_net = 0;
    uint16_t dlzka_net = 0;

    memcpy(&typ_net, hdr + 0, 2);
    memcpy(&dlzka_net, hdr + 2, 2);

    *typ = ntohs(typ_net);
    *dlzka = ntohs(dlzka_net);
    return 0;
}









