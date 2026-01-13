#ifndef MAZE_ESCAPE_SERVER__SHARED_SIET_POSIX_H
#define MAZE_ESCAPE_SERVER__SHARED_SIET_POSIX_H

#include <stdint.h>
#include <stddef.h>

/*
  Návratové kódy:
  0  = OK
  1  = spojenie ukončené (EOF/reset)
  -1 = chyba
*/

int siet_vytvor_listen_socket(uint16_t port);
int siet_accept_klienta(int listen_fd);

int siet_send_all(int fd, const void* data, size_t len);
int siet_recv_all(int fd, void* data, size_t len);

int siet_posli_spravu(int fd, uint16_t typ, const void* payload, uint16_t dlzka);
int siet_precitaj_hlavicku(int fd, uint16_t* typ, uint16_t* dlzka);

#endif /* MAZE_ESCAPE_SERVER__SHARED_SIET_POSIX_H */











