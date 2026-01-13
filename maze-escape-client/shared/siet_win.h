#ifndef SIET_WIN_H
#define SIET_WIN_H

#include <stdint.h>

/* Winsock init/cleanup */
int siet_win_startuj(void);
void siet_win_zastav(void);

/* TCP connect/close */
int siet_win_pripoj(const char* ip, uint16_t port);
void siet_win_zavri(int sock);


int siet_win_send_all(int sock, const void* data, int dlzka);
int siet_win_recv_all(int sock, void* data, int dlzka);

/* sprava = [4B header][payload...] ; header = typ(2B big-endian) + dlzka(2B big-endian) */
int siet_win_posli_spravu(int sock, uint16_t typ, const void* data, uint16_t dlzka);


int siet_win_prijmi_hlavicku(int sock, uint16_t* typ, uint16_t* dlzka);
int siet_win_precitaj_hlavicku(int sock, uint16_t* typ, uint16_t* dlzka);

#endif //SIET_WIN_H
