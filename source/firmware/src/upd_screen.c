/* SPDX-License-Identifier: GPL-3.0-only */
/* (Gabare 0.12) the screen of an update, instead of a black one: GABARE, the step (in French, then in English: the
 * loader does not know the language chosen), a bar and its percentage, "do not unplug". Drawn straight to the panel
 * (lcd.c, gfx.c's draw_text_box with FONT_S): by platform.c's ota_show (the app's part, a few seconds) and by the
 * update loader (loader/loader.c: the long part, the firmware read, checked, then written). */
#define UPD_GOLD RGB(255, 222, 110)
#define UPD_SOFT RGB(150, 166, 196)
#define UPD_BAR_X 20u
#define UPD_BAR_Y 140u
#define UPD_BAR_W 200u
#define UPD_BAR_H 12u

static void upd_step(const char *fr, const char *en)   /* the step's two lines */
{
    draw_text_box(0, 92, 240, &FONT_S, fr, C_WHITE, 1);
    draw_text_box(0, 110, 240, &FONT_S, en, UPD_SOFT, 1);
}

static void upd_frame(const char *fr, const char *en)  /* the whole screen, no bar yet */
{
    lcd_fill(0, 0, 240, 240, C_BLACK);
    draw_text_box(0, 26, 240, &FONT_S, "GABARE", UPD_GOLD, 1);
    draw_text_box(0, 50, 240, &FONT_S, "MISE A JOUR / UPDATE", C_WHITE, 1);
    upd_step(fr, en);
    draw_text_box(0, 192, 240, &FONT_S, "NE DEBRANCHE PAS", UPD_GOLD, 1);
    draw_text_box(0, 210, 240, &FONT_S, "DO NOT UNPLUG", UPD_SOFT, 1);
}

static void upd_bar(uint32_t pct)                       /* the bar and its percentage */
{
    char s[8];
    uint32_t w, n = 0;
    if (pct > 100u)
        pct = 100u;
    w = UPD_BAR_W * pct / 100u;
    lcd_fill(UPD_BAR_X - 2u, UPD_BAR_Y - 2u, UPD_BAR_W + 4u, UPD_BAR_H + 4u, UPD_SOFT);
    lcd_fill(UPD_BAR_X - 1u, UPD_BAR_Y - 1u, UPD_BAR_W + 2u, UPD_BAR_H + 2u, C_BLACK);
    if (w)
        lcd_fill(UPD_BAR_X, UPD_BAR_Y, w, UPD_BAR_H, UPD_GOLD);
    if (pct >= 100u) s[n++] = '1';
    if (pct >= 10u) s[n++] = (char)('0' + pct / 10u % 10u);
    s[n++] = (char)('0' + pct % 10u);
    s[n++] = ' ';
    s[n++] = '%';
    s[n] = 0;
    draw_text_box(0, 162, 240, &FONT_S, s, C_WHITE, 1);
}

static void upd_nobar(void)                             /* the bar's place, cleared */
{
    lcd_fill(0, UPD_BAR_Y - 2u, 240, 40, C_BLACK);
}
