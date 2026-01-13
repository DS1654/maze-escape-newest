#ifndef GUI_H
#define GUI_H

#include "typy.h"

/* rezimy GUI */
typedef enum {
    REZIM_MENU = 0,
    REZIM_HRA  = 1
} GuiRezim;

typedef struct {
    int rezim;
    char meno[32];
} GuiStav;

void gui_inicializuj(GuiStav* gs);

/* textúry (volaj po InitWindow) */
void gui_textury_nacitaj(void);
void gui_textury_uvolni(void);

void gui_menu_krok(GuiStav* gs, int* start_stlaceny);
void gui_hra_kresli(const HernyStav* stav, const char* meno);

#endif// GUI_H
