#include "gui.h"
#include "klient.h"
#include "klient_vlakno.h"
#include "protokol.h"

#include "raylib.h"

#include <stdio.h>
#include <string.h>

static uint16_t dt_ms_z_frame(void) {
    float dt = GetFrameTime();
    int ms = (int)(dt * 1000.0f + 0.5f);
    if (ms < 1) ms = 1;
    if (ms > 100) ms = 100;
    return (uint16_t)ms;
}

int main(void) {
    SetConfigFlags(FLAG_VSYNC_HINT | FLAG_WINDOW_UNDECORATED);

    InitWindow(900, 720, "maze-escape-client");

    int mon = GetCurrentMonitor();
    int mw = GetMonitorWidth(mon);
    int mh = GetMonitorHeight(mon);

    SetWindowSize(mw, mh);
    SetWindowPosition(0, 0);

    gui_textury_nacitaj();

    SetTargetFPS(60);

    GuiStav gs;
    gui_inicializuj(&gs);

    Klient k;
    memset(&k, 0, sizeof(k));
    k.sock = -1;

    KlientVlakno kv;
    memset(&kv, 0, sizeof(kv));

    HernyStav posledny_stav;
    memset(&posledny_stav, 0, sizeof(posledny_stav));
    int ma_stav = 0;

    while (!WindowShouldClose()) {
        if (gs.rezim == REZIM_MENU) {
            int start = 0;
            gui_menu_krok(&gs, &start);

            if (start) {
                if (klient_startuj(&k, gs.meno, "127.0.0.1", 30000) != 0) {
                    fprintf(stderr, "Klient: start zlyhal\n");
                    continue;
                }
                if (klient_posli_hello(&k) != 0) {
                    fprintf(stderr, "Klient: HELLO zlyhalo\n");
                    klient_zastav(&k);
                    continue;
                }

                if (klient_vlakno_spusti(&kv, k.sock) != 0) {
                    fprintf(stderr, "Klient: vlakno sa nepodarilo spustit\n");
                    klient_zastav(&k);
                    continue;
                }

                gs.rezim = REZIM_HRA;
            }

            continue;
        }

        if (klient_vlakno_ma_stav(&kv)) {
            klient_vlakno_kopia_stavu(&kv, &posledny_stav);
            ma_stav = 1;
        }

        int8_t sx = 0, sy = 0;
        if (IsKeyDown(KEY_A)) sx -= 1;
        if (IsKeyDown(KEY_D)) sx += 1;
        if (IsKeyDown(KEY_W)) sy -= 1;
        if (IsKeyDown(KEY_S)) sy += 1;

        uint8_t tl = 0;
        if (IsKeyPressed(KEY_P)) tl |= INPUT_TLACIDLO_PAUZA;
        if (IsKeyPressed(KEY_ESCAPE)) tl |= INPUT_TLACIDLO_DISCONNECT;

        uint16_t dtms = dt_ms_z_frame();

        if (k.sock >= 0 && (sx != 0 || sy != 0 || tl != 0)) {
            klient_posli_input_stav(&k, sx, sy, tl, dtms);
        }

        if (tl & INPUT_TLACIDLO_DISCONNECT) {
            klient_vlakno_zastav(&kv);
            klient_zastav(&k);
            gs.rezim = REZIM_MENU;
            continue;
        }

        if (ma_stav) {
            gui_hra_kresli(&posledny_stav, gs.meno);
        } else {
            BeginDrawing();
            ClearBackground(RAYWHITE);
            DrawText("Cakam na stav zo servera...", 30, 30, 20, DARKGRAY);
            EndDrawing();
        }
    }

    if (gs.rezim == REZIM_HRA) {
        klient_vlakno_zastav(&kv);
        klient_zastav(&k);
    }

    gui_textury_uvolni();
    CloseWindow();
    return 0;
}
