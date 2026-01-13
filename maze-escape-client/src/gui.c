#include "gui.h"

#include <stdio.h>
#include <string.h>

#include "raylib.h"

/* =========================
   NATVRDO ABSOLUTNE CESTY
   ========================= */
#define PICS_DIR "C:/Users/david/CLionProjects/maze-escape-client/pics/"

#define PATH_STENA        PICS_DIR "stena.png"
#define PATH_PODLAHA      PICS_DIR "podlaha.png"
#define PATH_KLUC         PICS_DIR "kluc.png"
#define PATH_DVERE_VCHOD  PICS_DIR "dvere_vchod.png"
#define PATH_DVERE_VYCHOD PICS_DIR "dvere_vychod.png"
#define PATH_POZADIE      PICS_DIR "pozadie.jpg"

/* Globálne textúry */
static Texture2D g_stena;
static Texture2D g_podlaha;
static Texture2D g_kluc;
static Texture2D g_start;
static Texture2D g_vychod;
static Texture2D g_pozadie;
static int g_textury_nacitane = 0;



void gui_textury_nacitaj(void) {
    if (g_textury_nacitane) return;

    fprintf(stderr, "GUI: nacitavam textury z: %s\n", PICS_DIR);

    g_stena   = LoadTexture(PATH_STENA);
    g_podlaha = LoadTexture(PATH_PODLAHA);
    g_kluc    = LoadTexture(PATH_KLUC);
    g_start   = LoadTexture(PATH_DVERE_VCHOD);
    g_vychod  = LoadTexture(PATH_DVERE_VYCHOD);
    g_pozadie = LoadTexture(PATH_POZADIE);

    g_textury_nacitane = 1;
}

void gui_textury_uvolni(void) {
    if (!g_textury_nacitane) return;

    UnloadTexture(g_stena);
    UnloadTexture(g_podlaha);
    UnloadTexture(g_kluc);
    UnloadTexture(g_start);
    UnloadTexture(g_vychod);
    UnloadTexture(g_pozadie);

    g_textury_nacitane = 0;
}

static void kresli_texture_scaled(Texture2D tex, Rectangle dst, Color tint) {
    Rectangle src = (Rectangle){0, 0, (float)tex.width, (float)tex.height};
    DrawTexturePro(tex, src, dst, (Vector2){0, 0}, 0.0f, tint);
}

/* ====== GUI ====== */
static int je_klik_v_rect(Rectangle r) {
    Vector2 m = GetMousePosition();
    return CheckCollisionPointRec(m, r) && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

void gui_inicializuj(GuiStav* gs) {
    memset(gs, 0, sizeof(*gs));
    gs->rezim = REZIM_MENU;
    snprintf(gs->meno, sizeof(gs->meno), "Meno");
}

void gui_menu_krok(GuiStav* gs, int* start_stlaceny) {
    *start_stlaceny = 0;

    if (!g_textury_nacitane) {
        gui_textury_nacitaj();
    }

    const int sw = GetScreenWidth();
    const int sh = GetScreenHeight();

    /* panel - vycentrovat */
    const int panel_w = 520;
    const int panel_h = 320;
    const int px = (sw - panel_w) / 2;
    const int py = (sh - panel_h) / 2;

    BeginDrawing();

    /* pozadie menu */
    kresli_texture_scaled(g_pozadie, (Rectangle){0, 0, (float)sw, (float)sh}, WHITE);

    /* panel pozadie (aby bolo citatelne) */
    DrawRectangle(px, py, panel_w, panel_h, Fade(BLACK, 0.55f));
    DrawRectangleLinesEx((Rectangle){(float)px, (float)py, (float)panel_w, (float)panel_h}, 2, Fade(WHITE, 0.35f));

    /* texty a prvky relativne k panelu */
    DrawText("MAZE ESCAPE", px + 30, py + 25, 34, WHITE);
    DrawText("Zadaj meno hraca:", px + 30, py + 85, 20, WHITE);

    Rectangle input = (Rectangle){ (float)(px + 30), (float)(py + 115), (float)(panel_w - 60), 44 };
    DrawRectangleLinesEx(input, 2, Fade(WHITE, 0.8f));
    DrawText(gs->meno, (int)input.x + 12, (int)input.y + 12, 20, WHITE);

    /* text input */
    int key = GetCharPressed();
    while (key > 0) {
        if (key >= 32 && key <= 126) {
            size_t n = strlen(gs->meno);
            if (n + 1 < sizeof(gs->meno)) {
                gs->meno[n] = (char)key;
                gs->meno[n + 1] = '\0';
            }
        }
        key = GetCharPressed();
    }
    if (IsKeyPressed(KEY_BACKSPACE)) {
        size_t n = strlen(gs->meno);
        if (n > 0) gs->meno[n - 1] = '\0';
    }

    Rectangle btn = (Rectangle){ (float)(px + 30), (float)(py + 175), 200, 52 };
    DrawRectangleRec(btn, Fade(WHITE, 0.18f));
    DrawRectangleLinesEx(btn, 2, Fade(WHITE, 0.7f));
    DrawText("START", (int)btn.x + 65, (int)btn.y + 16, 22, WHITE);

    DrawText("Server bezi cez SSH tunel na 127.0.0.1:3000", px + 30, py + 250, 16, Fade(WHITE, 0.85f));
    DrawText("ENTER = start", px + 30, py + 275, 16, Fade(WHITE, 0.85f));

    if (je_klik_v_rect(btn) || IsKeyPressed(KEY_ENTER)) {
        *start_stlaceny = 1;
    }

    EndDrawing();
}


static void hud_kresli(const HernyStav* stav, const char* meno) {
    const int x = 20;
    int y = 20;

    const int fs = 26;          /* 🔥 vacsie pismo (bolo 18) */
    const int riadok = fs + 8;  /* vacsie rozostupy */

    DrawText(TextFormat("Hrac: %s", meno), x, y, fs, WHITE); y += riadok;
    DrawText(TextFormat("Kluce: %d", (int)stav->kluce_zostavaju), x, y, fs, WHITE); y += riadok;

    if (stav->pauza) { DrawText("PAUZA", x, y, fs, WHITE); y += riadok; }
    if (stav->vyhra) { DrawText("VYHRA!", x, y, fs, GREEN); y += riadok; }

    DrawText("WASD pohyb", x, y, fs, WHITE); y += riadok;
    DrawText("P pauza", x, y, fs, WHITE); y += riadok;
    DrawText("ESC odpojit", x, y, fs, WHITE); y += riadok;
}


void gui_hra_kresli(const HernyStav* stav, const char* meno) {
    const int tile = 32;

    if (!g_textury_nacitane) {
        gui_textury_nacitaj();
    }

    const int sw = GetScreenWidth();
    const int sh = GetScreenHeight();

    const int maze_w = MAPA_SIRKA * tile;
    const int maze_h = MAPA_VYSKA * tile;

    int ox = (sw - maze_w) / 2;
    int oy = (sh - maze_h) / 2;

    BeginDrawing();

    /* pozadie na celu obrazovku */
    kresli_texture_scaled(g_pozadie, (Rectangle){0, 0, (float)sw, (float)sh}, WHITE);

    /* HUD v lavom hornom rohu */
    hud_kresli(stav, meno);

    /* mapa */
    for (int y = 0; y < MAPA_VYSKA; y++) {
        for (int x = 0; x < MAPA_SIRKA; x++) {
            char c = stav->mapa.polia[y][x];

            Rectangle dst = (Rectangle){
                (float)(ox + x * tile),
                (float)(oy + y * tile),
                (float)tile,
                (float)tile
            };

            /* vzdy podlaha */
            kresli_texture_scaled(g_podlaha, dst, WHITE);

            if (c == '#') {
                kresli_texture_scaled(g_stena, dst, WHITE);
            } else if (c == '$') {
                kresli_texture_scaled(g_kluc, dst, WHITE);
            } else if (c == 'S') {
                kresli_texture_scaled(g_start, dst, WHITE);
            } else if (c == 'E') {
                Color tint = (stav->kluce_zostavaju == 0) ? WHITE : (Color){220, 90, 90, 255};
                kresli_texture_scaled(g_vychod, dst, tint);
            }
        }
    }

    /* hrac */
    float hx = (float)ox + stav->hrac_x * (float)tile;
    float hy = (float)oy + stav->hrac_y * (float)tile;
    DrawCircle((int)hx, (int)hy, (float)(tile * 0.28f), BLUE);

    EndDrawing();
}
