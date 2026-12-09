/* SPDX-License-Identifier: GPL-3.0-only */
/* KAWA: names, parameter descriptions, factory sounds, themes, chords, scales, the live effects and the
 * magic tools. Text on the screen is upper case without accents (the font is ASCII), in three languages:
 * French, English, Spanish (OPTIONS, KNOB 2). Tables hold [3] names in that order. */

enum { LANG_FR, LANG_EN, LANG_ES, LANG_N };
static uint8_t lang = LANG_EN;                  /* the screen's language (the settings sector) */
#define TR(fr, en, es) (lang == LANG_EN ? (en) : lang == LANG_ES ? (es) : (fr))
static int32_t clampi(int32_t v, int32_t lo, int32_t hi) { return v < lo ? lo : v > hi ? hi : v; }
static const char *const LANG_CODE[LANG_N] = {"FR", "EN", "ES"};

/* ---- engines: each of the eight tracks plays one, picked with its sound (SOUND, PRESETS) */

#define DX_NV 32u                               /* (Gabare) a DX7 bank's voices, after the FM sounds (kawa_edit.c) */
/* (Gabare) FM SOUND's value (a signed byte, as every sound setting): 0..11 KAWA's FM sounds, 12..43 the DX7 bank's voices
 * (as in 0.3), -128..-1 the FM-1's original voices 1..128 (kawa_mvave.h, 0.5). The knob goes KAWA, M-VAVE, the bank. */
#define FMPAT_N (FM_NPATCH + MV_N + DX_NV)
static int32_t fmpat_pos(int32_t v)             /* a value -> its place in the knob's order */
{
    return v < 0 ? (int32_t)FM_NPATCH + v + 128 : v < (int32_t)FM_NPATCH ? v : (int32_t)MV_N + v;
}
static int32_t fmpat_val(int32_t pos)           /* a place -> the value */
{
    return pos < (int32_t)FM_NPATCH ? pos : pos < (int32_t)(FM_NPATCH + MV_N) ? pos - (int32_t)FM_NPATCH - 128 : pos - (int32_t)MV_N;
}
static uint8_t dx_ok;                           /* (Gabare) a DX7 bank is in the flash */
static const char *dx_name(uint32_t k);
static const char *mv_name(uint32_t k);
#define NTRK 6u                                /* six tracks: the FM-1's audio interrupt keeps a wide margin */
enum { E_PULSE, E_WAVE, E_XNOISE, E_FM, E_KIT, E_XSAMPLE, E_ANALOG, E_PHASE, E_LOFI, E_VOICE, E_TRIO, E_WHEEL, E_PHYS, E_STRING, E_ADD,
       E_NOISE, E_DIGI, E_ACID, E_JUNO, E_ENSEMBLE, E_VPS, E_MACRO, E_P600, E_N };
/* (Gabare 0.9) E_XNOISE (KAWA's BRUIT) and E_XSAMPLE (SAMPLE) are retired: their numbers stay (they are in the songs),
 * nothing plays them, a song's sound on one becomes NOISE or KIT (prj_sanitize). NOISE and DIGITAL (FM4) are SLOOP's
 * (Felucca's), in Skiff's form like the engines from E_SK0 on (kawa_sk.c); (Gabare 0.13) ACID, JUNO, ENSEMBLE (STRINGS),
 * VPS and MACRO are Clipper's (3dSam), in the same form; (0.14) P600 is Guru-600's (Marc Massé) */
#define E_RETIRED(e) ((e) == E_XNOISE || (e) == E_XSAMPLE)
/* (0.9) the engines as the strip shows them and ARP + PRESETS goes through them: KAWA's first, NOISE by them, FM4 by FM */
static const uint8_t ENG_ORDER[] = {E_PULSE, E_WAVE, E_NOISE, E_FM, E_DIGI, E_KIT, E_ANALOG, E_ACID, E_JUNO, E_P600, E_PHASE, E_VPS,
                                    E_LOFI, E_VOICE, E_TRIO, E_WHEEL, E_ENSEMBLE, E_PHYS, E_STRING, E_ADD, E_MACRO};   /* ((0.13)
                                    * Clipper's by their kin: ACID and JUNO by ANALOG, VPS by PHASE, ENSEMBLE by WHEEL; (0.14) P600 by them) */
#define ENG_NORDER ((uint32_t)(sizeof ENG_ORDER / sizeof ENG_ORDER[0]))
typedef char eng_order_all[ENG_NORDER == E_N - 2u ? 1 : -1];
static uint32_t eng_pos(uint32_t e)             /* where an engine is in ENG_ORDER */
{
    uint32_t k;
    for (k = 0; k < ENG_NORDER; k++)
        if (ENG_ORDER[k] == e) return k;
    return 0;
}   /* (Fm1Studio) from E_SK0 on: Skiff's (kawa_sk.c) */
#define E_SK0 E_ANALOG
static const char *const ENGINE_NAMES[LANG_N][E_N] = {{"CARRE", "ONDE", "-", "FM", "KIT", "-", "ANALOG", "PHASE", "LOFI", "VOIX", "TRIO", "ORGUE", "PHYS", "CORDE", "ADD", "BRUIT", "FM4",
                                                       "ACID", "JUNO", "ENSEMBLE", "VPS", "MACRO", "P600"},
                                                      {"PULSE", "WAVE", "-", "FM", "KIT", "-", "ANALOG", "PHASE", "LOFI", "VOICE", "TRIO", "WHEEL", "PHYS", "STRING", "ADD", "NOISE", "FM4",
                                                       "ACID", "JUNO", "ENSEMBLE", "VPS", "MACRO", "P600"},
                                                      {"PULSO", "ONDA", "-", "FM", "KIT", "-", "ANALOG", "FASE", "LOFI", "VOZ", "TRIO", "ORGANO", "FISICO", "CUERDA", "ADD", "RUIDO", "FM4",
                                                       "ACID", "JUNO", "ENSEMBLE", "VPS", "MACRO", "P600"}};
#define ENGINE_NAME ENGINE_NAMES[lang]
static const uint8_t ENGINE_ICON[E_N] = {ICO_PULSE, ICO_WAVE, ICO_NOISE, ICO_FM, ICO_KIT, ICO_SAMPLE, ICO_LPF, ICO_SHAPE, ICO_PIXEL, ICO_VIB, ICO_TRI3, ICO_DISC, ICO_RING, ICO_BEND, ICO_VOL,
                                        ICO_NOISE, ICO_FM, ICO_BASS, ICO_UNI, ICO_TREM, ICO_BPF, ICO_TARGET, ICO_LPF};

/* ---- themes (OPTIONS, KNOB 1): the screen's colours. KAWA is the look of 0.1 */
typedef struct {
    const char *name;
    uint16_t bg, bg2, beat, rule, faint, mid, txt, gold, rec, go, ink;   /* ink: text on a lit tile */
    uint16_t trk[NTRK];
} theme_t;
static const theme_t THEMES[3] = {
    {"KAWA", RGB(18, 12, 36), RGB(26, 18, 50), RGB(38, 28, 72), RGB(56, 44, 98), RGB(118, 106, 170), RGB(176, 166, 224),
     RGB(240, 236, 255), RGB(255, 222, 110), RGB(255, 64, 96), RGB(96, 255, 150), RGB(18, 12, 36),
     {RGB(255, 95, 180), RGB(255, 176, 58), RGB(62, 216, 255), RGB(232, 240, 96), RGB(98, 242, 154), RGB(169, 139, 255)}},
    {"GAME BOY", RGB(15, 56, 15), RGB(24, 70, 24), RGB(40, 92, 36), RGB(56, 108, 48), RGB(110, 150, 70), RGB(160, 196, 60),
     RGB(214, 236, 150), RGB(236, 250, 170), RGB(250, 120, 90), RGB(200, 248, 120), RGB(15, 56, 15),
     {RGB(200, 240, 110), RGB(170, 220, 90), RGB(220, 248, 150), RGB(150, 200, 70), RGB(230, 250, 170), RGB(180, 230, 100)}},
    {"BONBON", RGB(255, 244, 250), RGB(250, 230, 244), RGB(240, 210, 234), RGB(222, 190, 218), RGB(150, 120, 160),
     RGB(100, 72, 112), RGB(50, 28, 62), RGB(200, 106, 10), RGB(226, 30, 84), RGB(20, 150, 80), RGB(255, 255, 255),
     {RGB(230, 50, 140), RGB(226, 120, 10), RGB(10, 140, 200), RGB(120, 150, 10), RGB(20, 160, 100), RGB(130, 70, 220)}},
};
#define NTHEME 3u
static uint8_t theme;
static uint16_t C_BG, C_BG2, C_BEAT, C_RULE, C_FAINT, C_MID, C_TXT, C_GOLD, C_REC, C_GO, C_INK;
static uint16_t TRK_COL[NTRK];
static void theme_set(uint32_t k)
{
    const theme_t *t = &THEMES[k % NTHEME];
    uint32_t i;
    theme = (uint8_t)(k % NTHEME);
    C_BG = t->bg; C_BG2 = t->bg2; C_BEAT = t->beat; C_RULE = t->rule; C_FAINT = t->faint; C_MID = t->mid;
    C_TXT = t->txt; C_GOLD = t->gold; C_REC = t->rec; C_GO = t->go; C_INK = t->ink;
    for (i = 0; i < NTRK; i++)
        TRK_COL[i] = t->trk[i];
}
/* one knob, one colour: KNOB 1..4 everywhere (the cards, the bottom line, the emulator's rings) */
static const uint16_t KNOB_COL[4] = {RGB(255, 92, 92), RGB(255, 204, 64), RGB(92, 226, 116), RGB(84, 164, 255)};
/* one page, one colour (the page's pill, the emulator's buttons) */
enum { PG_TRACK, PG_GRID, PG_SOUND, PG_ENV, PG_MIX, PG_MAGIC, PG_SCALE, PG_SONG, PG_PROJ, PG_OPT, PG_FX, PG_HELP, PG_BOOT,
       PG_GROOVE, PG_SEND, PG_FILT, PG_FXSEQ, PG_ARP, PG_PC, PG_N };   /* ((Gabare 0.9) PG_PC: the MODE PC page) */   /* (Gabare) PG_ARP: the arpeggiator (kawa_arp.c) */                       /* (GROOVE last: the emulator knows the others by their number) */
static const uint16_t PAGE_COL[PG_N] = {RGB(169, 139, 255), RGB(255, 96, 146), RGB(62, 216, 255), RGB(98, 242, 154),
                                        RGB(255, 160, 60), RGB(255, 210, 90), RGB(200, 240, 90), RGB(255, 160, 60),
                                        RGB(100, 150, 255), RGB(255, 160, 60), RGB(255, 120, 200), RGB(169, 139, 255),
                                        RGB(169, 139, 255), RGB(255, 160, 60), RGB(255, 120, 200), RGB(255, 70, 90), RGB(90, 200, 255),
                                        RGB(150, 235, 200), RGB(62, 216, 255)};

/* ---- the 24 parameters of a track: SOUND 1, SOUND 2 (the engine's), ENVELOPE, MIX, EFFECT, LFO */
#define NPARAM 28u
enum { P_S0, P_S1, P_S2, P_S3, P_S4, P_S5, P_S6, P_S7, P_ATT, P_DEC, P_SUS, P_REL, P_VOL, P_PAN, P_ECHO, P_VERB,
       P_FXT, P_FXA, P_FXB, P_FXM, P_LFOD, P_LFOR, P_LFOA, P_LFOW, P_MENVA, P_MVELA, P_MENVP, P_MLFRT };
/* SOUND for PULSE / WAVE / NOISE */
enum { P_SHAPE = 0, P_SWEEP, P_VIB, P_TON, P_CRUSH, P_DETUNE, P_ARPV, P_GLIDE };
/* FM */
enum { P_FMPAT = 0, P_FMALG, P_FMRAT, P_FMFB, P_FMBRI, P_FMMEG, P_FMDET, P_FMVIB };
/* KIT */
enum { P_KIT = 0, P_TUNE, P_DECAY, P_DRIVE, P_KCRUSH, P_KTON };
/* SAMPLE */
enum { P_SRC = 0, P_SMODE, P_STUNE, P_FIT, P_LEN, P_SDRIVE, P_SCRUSH, P_STON };
enum { K_NUM, K_SIGN, K_LIST, K_NAMES, K_PAN, K_MS, K_SRC };   /* K_LIST: n values x 3 languages, flat */
typedef struct {
    const char *name[LANG_N];
    int8_t lo, hi;
    uint8_t kind;
    const char *const *list;
} pdesc_t;
static const char *const L_DUTY[] = {"12%", "25%", "50%", "75%", "PWM", "12%", "25%", "50%", "75%", "PWM",
                                     "12%", "25%", "50%", "75%", "PWM"};
static const char *const L_WAVE[] = {"TRI", "SCIE", "SINUS", "DOUX", "GB", "ORGUE", "VOIX", "FM",
                                     "TRI", "SAW", "SINE", "SOFT", "GB", "ORGAN", "VOICE", "FM",
                                     "TRI", "SIERRA", "SENO", "SUAVE", "GB", "ORGANO", "VOZ", "FM"};
static const char *const L_DUR[] = {"1/4", "1/2", "3/4", "1", "1.5", "2", "3", "4", "6", "8", "12", "TOUT",
                                    "1/4", "1/2", "3/4", "1", "1.5", "2", "3", "4", "6", "8", "12", "ALL",
                                    "1/4", "1/2", "3/4", "1", "1.5", "2", "3", "4", "6", "8", "12", "TODO"};
static const uint8_t DUR_Q[12] = {1, 2, 3, 4, 6, 8, 12, 16, 24, 32, 48, 0};   /* quarter slices, 0 = to the end */
static const char *const L_ONOFF[] = {"NON", "OUI", "NO", "YES", "NO", "SI"};
static const char *const L_ALG[] = {"SON", "1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "13", "14", "15", "16",
                                    "17", "18", "19", "20", "21", "22", "23", "24", "25", "26", "27", "28", "29", "30", "31", "32",
                                    "SOUND", "1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "13", "14", "15", "16",
                                    "17", "18", "19", "20", "21", "22", "23", "24", "25", "26", "27", "28", "29", "30", "31", "32",
                                    "SONIDO", "1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "13", "14", "15", "16",
                                    "17", "18", "19", "20", "21", "22", "23", "24", "25", "26", "27", "28", "29", "30", "31", "32"};
/* the effect of a track or of the master (EFFECT; MIX on MASTER) */
enum { FXT_OFF, FXT_LPF, FXT_HPF, FXT_BPF, FXT_DIST, FXT_CRUSH, FXT_DECIM, FXT_RING, FXT_TREM, FXT_WAH,
       FXT_SOFT, FXT_HARD, FXT_FOLD, FXT_FUZZ, FXT_PHASER, FXT_FLANGER, FXT_CHORUS, FXT_N };   /* ((Gabare 0.9) SLOOP's INSERT
                                                * types, Felucca 1.4's: kawa_snd.c fx_insert) */
static const char *const L_FXT[] = {"AUCUN", "FILT BAS", "FILT HAU", "PASS BND", "DISTO", "ECRASE", "DECIME", "ANNEAU", "TREMOLO", "WAH",
                                    "DOUCE", "DURE", "PLIE", "FUZZ", "PHASER", "FLANGER", "CHORUS",
                                    "NONE", "LOWPASS", "HIPASS", "BANDPASS", "DRIVE", "CRUSH", "LO-FI", "RING", "TREMOLO", "WAH",
                                    "SOFT", "HARD", "FOLD", "FUZZ", "PHASER", "FLANGER", "CHORUS",
                                    "NADA", "FILT BAJ", "FILT ALT", "PASA BND", "DISTOR", "TRITURA", "DIEZMA", "ANILLO", "TREMOLO", "WAH",
                                    "SUAVE", "DURA", "PLIEGA", "FUZZ", "PHASER", "FLANGER", "CHORUS"};
static const uint8_t FXT_ICON[FXT_N] = {ICO_ERASE, ICO_LPF, ICO_HPF, ICO_BPF, ICO_DIST, ICO_CRUSH, ICO_PIXEL, ICO_RING, ICO_TREM, ICO_WOB,
                                        ICO_DIST, ICO_DIST, ICO_SHAPE, ICO_DIST, ICO_WOB, ICO_WOB, ICO_UNI};
/* what the effect's A and B do, per type */
static const char *const FXA_NAMES[LANG_N][FXT_N] = {
    {"A", "COUPURE", "COUPURE", "CENTRE", "GAIN", "BITS", "TAUX", "FREQ", "VITESSE", "VITESSE", "GAIN", "GAIN", "GAIN", "GAIN",
     "VITESSE", "VITESSE", "VITESSE"},
    {"A", "CUTOFF", "CUTOFF", "CENTER", "GAIN", "BITS", "RATE", "FREQ", "RATE", "RATE", "GAIN", "GAIN", "GAIN", "GAIN", "RATE",
     "RATE", "RATE"},
    {"A", "CORTE", "CORTE", "CENTRO", "GANANC", "BITS", "TASA", "FREC", "VELOC", "VELOC", "GANANC", "GANANC", "GANANC",
     "GANANC", "VELOC", "VELOC", "VELOC"}};
static const char *const FXB_NAMES[LANG_N][FXT_N] = {
    {"B", "RESO", "RESO", "RESO", "TON", "-", "-", "-", "PROFOND", "PROFOND", "TON", "TON", "TON", "TON", "PROFOND",
     "PROFOND", "PROFOND"},
    {"B", "RESO", "RESO", "RESO", "TONE", "-", "-", "-", "DEPTH", "DEPTH", "TONE", "TONE", "TONE", "TONE", "DEPTH", "DEPTH",
     "DEPTH"},
    {"B", "RESO", "RESO", "RESO", "TONO", "-", "-", "-", "PROFUND", "PROFUND", "TONO", "TONO", "TONO", "TONO", "PROFUND",
     "PROFUND", "PROFUND"}};
/* the LFO */
enum { LFD_OFF, LFD_PITCH, LFD_VOL, LFD_FILT, LFD_PAN, LFD_SHAPE, LFD_N };
static const char *const L_LFOD[] = {"AUCUN", "HAUTEUR", "VOLUME", "EFFET A", "PANO", "FORME",
                                     "NONE", "PITCH", "VOLUME", "EFFECT A", "PAN", "SHAPE",
                                     "NADA", "ALTURA", "VOLUMEN", "EFECTO A", "PANEO", "FORMA"};
static const char *const L_LFOR[] = {"4 MES", "2 MES", "1 MES", "1/2", "1/4", "1/8", "1/16", "1/32", "LENT", "MOYEN", "VITE",
                                     "4 BARS", "2 BARS", "1 BAR", "1/2", "1/4", "1/8", "1/16", "1/32", "SLOW", "MEDIUM", "FAST",
                                     "4 COMP", "2 COMP", "1 COMP", "1/2", "1/4", "1/8", "1/16", "1/32", "LENTO", "MEDIO", "RAPIDO"};
static const char *const L_LFOW[] = {"SINUS", "TRIANGLE", "CARRE", "SCIE", "HASARD", "SINE", "TRIANGLE", "SQUARE", "SAW", "RANDOM",
                                     "SENO", "TRIANG", "CUADRADA", "SIERRA", "AZAR"};

/* (Fm1Studio) the value names of Skiff's engines' knobs (their own, in every language) */
static const char *const L_SK_ANALOG_0[] = {"SAW", "SQR", "TRI", "SIN", "PWM", "SYNC", "SUB", "SAW", "SQR", "TRI", "SIN", "PWM", "SYNC", "SUB", "SAW", "SQR", "TRI", "SIN", "PWM", "SYNC", "SUB"};
static const char *const L_SK_PHASE_0[] = {"SAW", "SQR", "PLS", "DSIN", "SPLS", "RSAW", "RTRI", "RTRP", "SAW", "SQR", "PLS", "DSIN", "SPLS", "RSAW", "RTRI", "RTRP", "SAW", "SQR", "PLS", "DSIN", "SPLS", "RSAW", "RTRI", "RTRP"};
static const char *const L_SK_PHASE_1[] = {"-", "SAW", "SQR", "PLS", "DSIN", "SPLS", "RSAW", "RTRI", "RTRP", "-", "SAW", "SQR", "PLS", "DSIN", "SPLS", "RSAW", "RTRI", "RTRP", "-", "SAW", "SQR", "PLS", "DSIN", "SPLS", "RSAW", "RTRI", "RTRP"};
static const char *const L_SK_PHASE_5[] = {"MIX", "RING", "MIX", "RING", "MIX", "RING"};
static const char *const L_SK_LOFI_0[] = {"4BIT", "4B/2", "8BIT", "1BIT", "STEP", "4BIT", "4B/2", "8BIT", "1BIT", "STEP", "4BIT", "4B/2", "8BIT", "1BIT", "STEP"};
static const char *const L_SK_LOFI_1[] = {"PLS", "TRI", "SAW", "NOIS", "WRAM", "PLS", "TRI", "SAW", "NOIS", "WRAM", "PLS", "TRI", "SAW", "NOIS", "WRAM"};
static const char *const L_SK_LOFI_6[] = {"OFF", "OCT", "MAJ", "MIN", "OFF", "OCT", "MAJ", "MIN", "OFF", "OCT", "MAJ", "MIN"};
static const char *const L_SK_TRIO_0[] = {"SAW3", "PLS3", "PPT", "SST", "TRI3", "S&T", "P&S", "P+N", "NOIS", "SYNC", "SYNCP", "SYNC3", "RING", "RING3", "R+S", "R+SP", "SAW3", "PLS3", "PPT", "SST", "TRI3", "S&T", "P&S", "P+N", "NOIS", "SYNC", "SYNCP", "SYNC3", "RING", "RING3", "R+S", "R+SP", "SAW3", "PLS3", "PPT", "SST", "TRI3", "S&T", "P&S", "P+N", "NOIS", "SYNC", "SYNCP", "SYNC3", "RING", "RING3", "R+S", "R+SP"};
static const char *const L_SK_TRIO_4[] = {"LP", "BP", "HP", "NOT", "LP", "BP", "HP", "NOT", "LP", "BP", "HP", "NOT"};
static const char *const L_SK_WHEEL_0[] = {"FLUTE", "MELLOW", "HOLLOW", "SMOOTH", "3BAR", "BLUES", "GOSPEL", "ROCK", "TOPS", "CLARI", "REED", "STRNG", "CHAPL", "BRITE", "BASS", "FULL", "FLUTE", "MELLOW", "HOLLOW", "SMOOTH", "3BAR", "BLUES", "GOSPEL", "ROCK", "TOPS", "CLARI", "REED", "STRNG", "CHAPL", "BRITE", "BASS", "FULL", "FLUTE", "MELLOW", "HOLLOW", "SMOOTH", "3BAR", "BLUES", "GOSPEL", "ROCK", "TOPS", "CLARI", "REED", "STRNG", "CHAPL", "BRITE", "BASS", "FULL"};
static const char *const L_SK_WHEEL_4[] = {"OFF", "2ND", "3RD", "2SOFT", "3SOFT", "2SLOW", "3SLOW", "OFF", "2ND", "3RD", "2SOFT", "3SOFT", "2SLOW", "3SLOW", "OFF", "2ND", "3RD", "2SOFT", "3SOFT", "2SLOW", "3SLOW"};
static const char *const L_SK_WHEEL_7[] = {"OFF", "SLOW", "FAST", "OFF", "SLOW", "FAST", "OFF", "SLOW", "FAST"};
static const char *const L_SK_PHYS_0[] = {"MODAL", "STRNG", "MEMB", "SYMP", "MODAL", "STRNG", "MEMB", "SYMP", "MODAL", "STRNG", "MEMB", "SYMP"};
static const char *const L_SK_STRING_0[] = {"NOISE", "PLUCK", "PICK", "HAMMR", "STICK", "FDBK", "NOISE", "PLUCK", "PICK", "HAMMR", "STICK", "FDBK", "NOISE", "PLUCK", "PICK", "HAMMR", "STICK", "FDBK"};
static const char *const L_SK_ADD_0[] = {"HARM", "ODD", "WIDE", "BELL", "BAR", "DRUM", "PRIME", "FIFTH", "SUB", "PLATE", "HARM", "ODD", "WIDE", "BELL", "BAR", "DRUM", "PRIME", "FIFTH", "SUB", "PLATE", "HARM", "ODD", "WIDE", "BELL", "BAR", "DRUM", "PRIME", "FIFTH", "SUB", "PLATE"};
static const char *const L_SK_NOISE_0[] = {"ANLG", "DUST", "LFSR", "META", "ANLG", "DUST", "LFSR", "META", "ANLG", "DUST", "LFSR", "META"};   /* (Gabare 0.9) */
static const char *const L_SK_DIGI_0[] = {"1", "2", "3", "4", "5", "6", "7", "8", "1", "2", "3", "4", "5", "6", "7", "8", "1", "2", "3", "4", "5", "6", "7", "8"};
static const char *const L_SK_DIGI_1[] = {".5", "1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "14", "16", ".5", "1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "14", "16", ".5", "1", "2", "3", "4", "5", "6", "7", "8", "9", "10", "11", "12", "14", "16"};
/* (Gabare 0.13) Clipper's */
static const char *const L_SK_ACID_0[] = {"SAW", "SQR", "SAW", "SQR", "SAW", "SQR"};
static const char *const L_SK_JUNO_0[] = {"SAW", "PLS", "S+P", "SAW", "PLS", "S+P", "SAW", "PLS", "S+P"};
static const char *const L_SK_JUNO_4[] = {"0", "1", "2", "3", "0", "1", "2", "3", "0", "1", "2", "3"};
static const char *const L_SK_JUNO_7[] = {"OFF", "I", "II", "I+II", "OFF", "I", "II", "I+II", "OFF", "I", "II", "I+II"};
static const char *const L_SK_MACRO_0[] = {"ACCORD", "ESSAIM", "ADDITIF", "PAROLE", "CHORD", "SWARM", "ADDTV", "SPEECH",
                                           "ACORDE", "ENJAMBRE", "ADITIVO", "HABLA"};
/* (Gabare 0.14) P600's (Guru-600's): an oscillator's waves (bit 0 saw, 1 triangle, 2 pulse), POLY MOD's destinations,
 * the keyboard's share of the cutoff */
static const char *const L_SK_P600_0[] = {"OFF", "SCIE", "TRI", "SCIE+T", "PULSE", "SCIE+P", "TRI+P", "TOUT",
                                          "OFF", "SAW", "TRI", "SAW+T", "PULSE", "SAW+P", "TRI+P", "ALL",
                                          "OFF", "SIERRA", "TRI", "SIER+T", "PULSO", "SIER+P", "TRI+P", "TODO"};
static const char *const L_P6_PMD[] = {"OFF", "FRQ A", "FILTRE", "LES 2", "OFF", "FRQ A", "FILTER", "BOTH",
                                       "OFF", "FRC A", "FILTRO", "AMBOS"};
static const char *const L_P6_KBD[] = {"OFF", "DEMI", "PLEIN", "OFF", "HALF", "FULL", "OFF", "MEDIO", "TODO"};
#define PDN(fr, en, es) {fr, en, es}
#define PD_NONE {{0, 0, 0}, 0, 0, 0, 0}
#define PD_ENV {PDN("ATTAQUE", "ATTACK", "ATAQUE"), 0, 15, K_MS, 0}, {PDN("DECLIN", "DECAY", "CAIDA"), 0, 15, K_MS, 0}, \
               {PDN("TENUE", "SUSTAIN", "SOSTEN"), 0, 15, K_NUM, 0}, {PDN("RELACHE", "RELEASE", "SUELTA"), 0, 15, K_MS, 0}
#define PD_MIX {PDN("VOLUME", "VOLUME", "VOLUMEN"), 0, 15, K_NUM, 0}, {PDN("PANO", "PAN", "PANEO"), -7, 7, K_PAN, 0}, \
               {PDN("ECHO", "ECHO", "ECO"), 0, 15, K_NUM, 0}, {PDN("REVERB", "REVERB", "REVERB"), 0, 15, K_NUM, 0}
#define PD_FX {PDN("EFFET", "EFFECT", "EFECTO"), 0, FXT_N - 1, K_LIST, L_FXT}, {PDN("A", "A", "A"), 0, 15, K_NUM, 0}, \
              {PDN("B", "B", "B"), 0, 15, K_NUM, 0}, {PDN("DOSAGE", "MIX", "MEZCLA"), 0, 15, K_NUM, 0}
#define PD_LFO {PDN("CIBLE", "TARGET", "DESTINO"), 0, LFD_N - 1, K_LIST, L_LFOD}, {PDN("VITESSE", "RATE", "VELOC"), 0, 10, K_LIST, L_LFOR}, \
               {PDN("PROFOND", "DEPTH", "PROFUND"), 0, 15, K_NUM, 0}, {PDN("ONDE", "WAVE", "ONDA"), 0, 4, K_LIST, L_LFOW}
#define PD_MOD {PDN("ENV>EFF", "ENV>FX", "ENV>EFE"), -15, 15, K_SIGN, 0}, {PDN("VEL>EFF", "VEL>FX", "VEL>EFE"), 0, 15, K_NUM, 0}, \
               {PDN("ENV>HAUT", "ENV>PIT", "ENV>ALT"), -12, 12, K_SIGN, 0}, {PDN("LFO NOTE", "LFO KEY", "LFO NOTA"), 0, 1, K_LIST, L_ONOFF}
#define PD_TONAL_REST {PDN("BALAYE", "SWEEP", "BARRIDO"), -15, 15, K_SIGN, 0}, {PDN("VIBRATO", "VIBRATO", "VIBRATO"), 0, 15, K_NUM, 0}, \
                      {PDN("TON", "TONE", "TONO"), 0, 15, K_NUM, 0}, {PDN("ECRASE", "CRUSH", "TRITURA"), 0, 7, K_NUM, 0}, \
                      {PDN("DESACC", "DETUNE", "DESAFIN"), 0, 15, K_NUM, 0}, {PDN("ARP VIT", "ARP SPD", "ARP VEL"), 1, 8, K_NUM, 0}, \
                      {PDN("GLISSE", "GLIDE", "GLISA"), 0, 15, K_NUM, 0}
#define PD_SHAPE PDN("FORME", "SHAPE", "FORMA")
static const pdesc_t PDESC[E_N][NPARAM] = {
    {{PD_SHAPE, 0, 4, K_LIST, L_DUTY}, PD_TONAL_REST, PD_ENV, PD_MIX, PD_FX, PD_LFO, PD_MOD},
    {{PD_SHAPE, 0, 7, K_LIST, L_WAVE}, PD_TONAL_REST, PD_ENV, PD_MIX, PD_FX, PD_LFO, PD_MOD},
    {PD_NONE, PD_NONE, PD_NONE, PD_NONE, PD_NONE, PD_NONE, PD_NONE, PD_NONE, PD_ENV, PD_MIX, PD_FX, PD_LFO, PD_MOD},   /* (retired) */
    {{PDN("SON FM", "PATCH", "SONIDO"), -128, FM_NPATCH + DX_NV - 1, K_NAMES, &FM_PATCH_NAME[0][0]},
     {PDN("ALGO", "ALGO", "ALGO"), 0, 32, K_LIST, L_ALG}, {PDN("RATIO", "RATIO", "RATIO"), -8, 8, K_SIGN, 0},
     {PDN("RETOUR", "FEEDBK", "RETORNO"), -7, 7, K_SIGN, 0}, {PDN("BRILLE", "BRIGHT", "BRILLO"), -15, 15, K_SIGN, 0},
     {PDN("MOD ENV", "MOD ENV", "MOD ENV"), -8, 8, K_SIGN, 0}, {PDN("DESACC", "DETUNE", "DESAFIN"), 0, 15, K_NUM, 0},
     {PDN("VIBRATO", "VIBRATO", "VIBRATO"), 0, 15, K_NUM, 0}, PD_ENV, PD_MIX, PD_FX, PD_LFO, PD_MOD},
    {{PDN("KIT", "KIT", "KIT"), 0, NKIT - 1, K_LIST, L_KITS}, {PDN("ACCORD", "TUNE", "AFINA"), -12, 12, K_SIGN, 0},
     {PDN("DECLIN", "DECAY", "CAIDA"), -8, 8, K_SIGN, 0}, {PDN("SATURE", "DRIVE", "SATURA"), 0, 15, K_NUM, 0},
     {PDN("ECRASE", "CRUSH", "TRITURA"), 0, 7, K_NUM, 0}, {PDN("TON", "TONE", "TONO"), 0, 15, K_NUM, 0}, PD_NONE, PD_NONE,
     PD_ENV, PD_MIX, PD_FX, PD_LFO, PD_MOD},
    {PD_NONE, PD_NONE, PD_NONE, PD_NONE, PD_NONE, PD_NONE, PD_NONE, PD_NONE, PD_ENV, PD_MIX, PD_FX, PD_LFO, PD_MOD},   /* (retired) */
    /* (Fm1Studio) ANALOG, Skiff's (eng_analog.c) */
    {{PDN("WAVE", "WAVE", "WAVE"), 0, 6, K_LIST, L_SK_ANALOG_0},
     {PDN("DETUNE", "DETUNE", "DETUNE"), 0, 127, K_NUM, 0},
     {PDN("MIX", "MIX", "MIX"), 0, 127, K_NUM, 0},
     {PDN("NOISE", "NOISE", "NOISE"), 0, 127, K_NUM, 0},
     {PDN("CUTOFF", "CUTOFF", "CUTOFF"), 0, 127, K_NUM, 0},
     {PDN("RES", "RES", "RES"), 0, 127, K_NUM, 0},
     {PDN("DRIVE", "DRIVE", "DRIVE"), 0, 127, K_NUM, 0},
     {PDN("KEYTRK", "KEYTRK", "KEYTRK"), 0, 127, K_NUM, 0},
     PD_ENV, PD_MIX, PD_FX, PD_LFO, PD_MOD},
    /* (Fm1Studio) PHASE, Skiff's (eng_phase.c) */
    {{PDN("WAVE", "WAVE", "WAVE"), 0, 7, K_LIST, L_SK_PHASE_0},
     {PDN("WAVE2", "WAVE2", "WAVE2"), 0, 8, K_LIST, L_SK_PHASE_1},
     {PDN("DCW", "DCW", "DCW"), 0, 127, K_NUM, 0},
     {PDN("ENV", "ENV", "ENV"), 0, 127, K_NUM, 0},
     {PDN("DETUNE", "DETUNE", "DETUNE"), 0, 127, K_NUM, 0},
     {PDN("LINE", "LINE", "LINE"), 0, 1, K_LIST, L_SK_PHASE_5},
     {PDN("SUB", "SUB", "SUB"), 0, 127, K_NUM, 0},
     {PDN("FOLD", "FOLD", "FOLD"), 0, 127, K_NUM, 0},
     PD_ENV, PD_MIX, PD_FX, PD_LFO, PD_MOD},
    /* (Fm1Studio) LOFI, Skiff's (eng_lofi.c) */
    {{PDN("CHIP", "CHIP", "CHIP"), 0, 4, K_LIST, L_SK_LOFI_0},
     {PDN("WAVE", "WAVE", "WAVE"), 0, 4, K_LIST, L_SK_LOFI_1},
     {PDN("DUTY", "DUTY", "DUTY"), 0, 127, K_NUM, 0},
     {PDN("CRUSH", "CRUSH", "CRUSH"), 0, 127, K_NUM, 0},
     {PDN("SWEEP", "SWEEP", "SWEEP"), 0, 127, K_NUM, 0},
     {PDN("VIBRATO", "VIBRATO", "VIBRATO"), 0, 127, K_NUM, 0},
     {PDN("ARP", "ARP", "ARP"), 0, 3, K_LIST, L_SK_LOFI_6},
     {PDN("TONE", "TONE", "TONE"), 0, 127, K_NUM, 0},
     PD_ENV, PD_MIX, PD_FX, PD_LFO, PD_MOD},
    /* (Fm1Studio) VOICE, Skiff's (eng_formant.c) */
    {{PDN("VOWEL", "VOWEL", "VOWEL"), 0, 127, K_NUM, 0},
     {PDN("VOWEL2", "VOWEL2", "VOWEL2"), 0, 127, K_NUM, 0},
     {PDN("TALK", "TALK", "TALK"), 0, 127, K_NUM, 0},
     {PDN("PITCH", "PITCH", "PITCH"), -12, 12, K_SIGN, 0},
     {PDN("BUZZ", "BUZZ", "BUZZ"), 0, 127, K_NUM, 0},
     {PDN("BREATH", "BREATH", "BREATH"), 0, 127, K_NUM, 0},
     {PDN("Q", "Q", "Q"), 0, 127, K_NUM, 0},
     {PDN("RANDOM", "RANDOM", "RANDOM"), 0, 127, K_NUM, 0},
     PD_ENV, PD_MIX, PD_FX, PD_LFO, PD_MOD},
    /* (Fm1Studio) TRIO, Skiff's (eng_trio.c) */
    {{PDN("WAVE", "WAVE", "WAVE"), 0, 15, K_LIST, L_SK_TRIO_0},
     {PDN("PITCH2", "PITCH2", "PITCH2"), -24, 24, K_SIGN, 0},
     {PDN("PITCH3", "PITCH3", "PITCH3"), -24, 24, K_SIGN, 0},
     {PDN("DETUNE", "DETUNE", "DETUNE"), 0, 50, K_NUM, 0},
     {PDN("MODE", "MODE", "MODE"), 0, 3, K_LIST, L_SK_TRIO_4},
     {PDN("CUTOFF", "CUTOFF", "CUTOFF"), 0, 127, K_NUM, 0},
     {PDN("RES", "RES", "RES"), 0, 127, K_NUM, 0},
     {PDN("PW", "PW", "PW"), 0, 127, K_NUM, 0},
     PD_ENV, PD_MIX, PD_FX, PD_LFO, PD_MOD},
    /* (Fm1Studio) WHEEL, Skiff's (eng_wheel.c) */
    {{PDN("REG", "REG", "REG"), 0, 15, K_LIST, L_SK_WHEEL_0},
     {PDN("SUB", "SUB", "SUB"), -8, 8, K_SIGN, 0},
     {PDN("BODY", "BODY", "BODY"), -8, 8, K_SIGN, 0},
     {PDN("TOP", "TOP", "TOP"), -8, 8, K_SIGN, 0},
     {PDN("PERC", "PERC", "PERC"), 0, 6, K_LIST, L_SK_WHEEL_4},
     {PDN("CLICK", "CLICK", "CLICK"), 0, 127, K_NUM, 0},
     {PDN("DRIVE", "DRIVE", "DRIVE"), 0, 127, K_NUM, 0},
     {PDN("ROTOR", "ROTOR", "ROTOR"), 0, 2, K_LIST, L_SK_WHEEL_7},
     PD_ENV, PD_MIX, PD_FX, PD_LFO, PD_MOD},
    /* (Fm1Studio) PHYS, Skiff's (eng_phys.c) */
    {{PDN("MODEL", "MODEL", "MODEL"), 0, 3, K_LIST, L_SK_PHYS_0},
     {PDN("STRUCT", "STRUCT", "STRUCT"), 0, 127, K_NUM, 0},
     {PDN("BRIGHT", "BRIGHT", "BRIGHT"), 0, 127, K_NUM, 0},
     {PDN("DAMP", "DAMP", "DAMP"), 0, 127, K_NUM, 0},
     {PDN("POS", "POS", "POS"), 0, 127, K_NUM, 0},
     {PDN("ACCENT", "ACCENT", "ACCENT"), 0, 127, K_NUM, 0},
     {PDN("BOW", "BOW", "BOW"), 0, 127, K_NUM, 0},
     {PDN("EXCITE", "EXCITE", "EXCITE"), 0, 127, K_NUM, 0},
     PD_ENV, PD_MIX, PD_FX, PD_LFO, PD_MOD},
    /* (Gabare) STRING, JIANT's (skiff/eng_string.c) */
    {{PDN("EXCITE", "EXCITE", "EXCITE"), 0, 5, K_LIST, L_SK_STRING_0},
     {PDN("DECAY", "DECAY", "DECAY"), 0, 127, K_NUM, 0},
     {PDN("BRIGHT", "BRIGHT", "BRIGHT"), 0, 127, K_NUM, 0},
     {PDN("POS", "POS", "POS"), 0, 127, K_NUM, 0},
     {PDN("STRETCH", "STRETCH", "STRETCH"), 0, 127, K_NUM, 0},
     {PDN("BODY", "BODY", "BODY"), 0, 127, K_NUM, 0},
     {PDN("SIZE", "SIZE", "SIZE"), 0, 127, K_NUM, 0},
     {PDN("BOW", "BOW", "BOW"), 0, 127, K_NUM, 0},
     PD_ENV, PD_MIX, PD_FX, PD_LFO, PD_MOD},
    /* (Gabare) ADD, JIANT's (skiff/eng_add.c) */
    {{PDN("MODE", "MODE", "MODE"), 0, 9, K_LIST, L_SK_ADD_0},
     {PDN("MORPH", "MORPH", "MORPH"), 0, 127, K_NUM, 0},
     {PDN("BRIGHT", "BRIGHT", "BRIGHT"), 0, 127, K_NUM, 0},
     {PDN("PARTIAL", "PARTIAL", "PARTIAL"), 0, 127, K_NUM, 0},
     {PDN("SHIFT", "SHIFT", "SHIFT"), -64, 63, K_SIGN, 0},
     {PDN("COMB", "COMB", "COMB"), 0, 127, K_NUM, 0},
     {PDN("DECAY", "DECAY", "DECAY"), 0, 127, K_NUM, 0},
     {PDN("MOTION", "MOTION", "MOTION"), -64, 63, K_SIGN, 0},
     PD_ENV, PD_MIX, PD_FX, PD_LFO, PD_MOD},
    /* (Gabare 0.9) NOISE, SLOOP's (skiff/eng_noise.c) */
    {{PDN("MODE", "MODE", "MODO"), 0, 3, K_LIST, L_SK_NOISE_0},
     {PDN("COULEUR", "COLOR", "COLOR"), 0, 127, K_NUM, 0},
     {PDN("FREQ", "FREQ", "FREC"), 0, 127, K_NUM, 0},
     {PDN("RES", "RES", "RES"), 0, 127, K_NUM, 0},
     {PDN("SUIVI", "KEYTRK", "SEGUIM"), 0, 127, K_NUM, 0},
     {PDN("DENSITE", "DENSITY", "DENSID"), 0, 127, K_NUM, 0},
     {PDN("DERIVE", "DRIFT", "DERIVA"), 0, 127, K_NUM, 0},
     {PDN("ECRASE", "CRUSH", "TRITURA"), 0, 127, K_NUM, 0},
     PD_ENV, PD_MIX, PD_FX, PD_LFO, PD_MOD},
    /* (Gabare 0.9) DIGITAL, FM4: SLOOP's (skiff/eng_digital.c) */
    {{PDN("ALGO", "ALGO", "ALGO"), 0, 7, K_LIST, L_SK_DIGI_0},
     {PDN("RATIO 2", "RATIO 2", "RATIO 2"), 0, 14, K_LIST, L_SK_DIGI_1},
     {PDN("RATIO 3", "RATIO 3", "RATIO 3"), 0, 14, K_LIST, L_SK_DIGI_1},
     {PDN("RATIO 4", "RATIO 4", "RATIO 4"), 0, 14, K_LIST, L_SK_DIGI_1},
     {PDN("INDEX", "INDEX", "INDICE"), 0, 127, K_NUM, 0},
     {PDN("DECL MOD", "MOD DEC", "CAID MOD"), 0, 127, K_NUM, 0},
     {PDN("RETOUR", "FEEDBK", "RETORNO"), 0, 127, K_NUM, 0},
     PD_NONE,
     PD_ENV, PD_MIX, PD_FX, PD_LFO, PD_MOD},
    /* (Gabare 0.13) ACID, Clipper's (skiff/eng_acid.c): the accent is a note at the full volume (F) */
    {{PDN("ONDE", "WAVE", "ONDA"), 0, 1, K_LIST, L_SK_ACID_0},
     {PDN("COUPURE", "CUTOFF", "CORTE"), 0, 127, K_NUM, 0},
     {PDN("RES", "RES", "RES"), 0, 127, K_NUM, 0},
     {PDN("ENV", "ENV", "ENV"), 0, 127, K_NUM, 0},
     {PDN("DECLIN", "DECAY", "CAIDA"), 0, 127, K_NUM, 0},
     {PDN("ACCENT", "ACCENT", "ACENTO"), 0, 127, K_NUM, 0},
     {PDN("DISTO", "DIST", "DISTOR"), 0, 127, K_NUM, 0},
     {PDN("BALAYAGE", "SWEEP", "BARRIDO"), 0, 127, K_NUM, 0},
     PD_ENV, PD_MIX, PD_FX, PD_LFO, PD_MOD},
    /* (Gabare 0.13) JUNO, Clipper's (skiff/eng_juno.c) */
    {{PDN("ONDE", "WAVE", "ONDA"), 0, 2, K_LIST, L_SK_JUNO_0},
     {PDN("LARGEUR", "PW", "ANCHO"), 0, 127, K_NUM, 0},
     {PDN("SUB", "SUB", "SUB"), 0, 127, K_NUM, 0},
     {PDN("BRUIT", "NOISE", "RUIDO"), 0, 127, K_NUM, 0},
     {PDN("PASSE-HT", "HPF", "PASA-AL"), 0, 3, K_LIST, L_SK_JUNO_4},
     {PDN("COUPURE", "CUTOFF", "CORTE"), 0, 127, K_NUM, 0},
     {PDN("RES", "RES", "RES"), 0, 127, K_NUM, 0},
     {PDN("CHORUS", "CHORUS", "CHORUS"), 0, 3, K_LIST, L_SK_JUNO_7},
     PD_ENV, PD_MIX, PD_FX, PD_LFO, PD_MOD},
    /* (Gabare 0.13) ENSEMBLE, Clipper's STRINGS (skiff/eng_ensemble.c) */
    {{PDN("16'", "16'", "16'"), 0, 127, K_NUM, 0},
     {PDN("8'", "8'", "8'"), 0, 127, K_NUM, 0},
     {PDN("4'", "4'", "4'"), 0, 127, K_NUM, 0},
     {PDN("ENSEMBLE", "ENSEMBLE", "ENSEMBLE"), 0, 127, K_NUM, 0},
     {PDN("COUPURE", "CUTOFF", "CORTE"), 0, 127, K_NUM, 0},
     {PDN("VITESSE", "RATE", "VELOC"), 0, 127, K_NUM, 0},
     {PDN("FORME", "SHAPE", "FORMA"), 0, 127, K_NUM, 0},
     {PDN("RES", "RES", "RES"), 0, 127, K_NUM, 0},
     PD_ENV, PD_MIX, PD_FX, PD_LFO, PD_MOD},
    /* (Gabare 0.13) VPS, Clipper's (skiff/eng_vps.c) */
    {{PDN("D", "D", "D"), 0, 127, K_NUM, 0},
     {PDN("V", "V", "V"), 0, 127, K_NUM, 0},
     {PDN("ENV>V", "ENV>V", "ENV>V"), -64, 63, K_SIGN, 0},
     {PDN("OSC 2", "OSC 2", "OSC 2"), 0, 127, K_NUM, 0},
     {PDN("COUPURE", "CUTOFF", "CORTE"), 0, 127, K_NUM, 0},
     {PDN("RES", "RES", "RES"), 0, 127, K_NUM, 0},
     {PDN("DESACC", "DETUNE", "DESAFIN"), 0, 127, K_NUM, 0},
     {PDN("SUB", "SUB", "SUB"), 0, 127, K_NUM, 0},
     PD_ENV, PD_MIX, PD_FX, PD_LFO, PD_MOD},
    /* (Gabare 0.13) MACRO, Clipper's (skiff/eng_macro.c) */
    {{PDN("MODELE", "MODEL", "MODELO"), 0, 3, K_LIST, L_SK_MACRO_0},
     {PDN("HARMO", "HARM", "ARMON"), 0, 127, K_NUM, 0},
     {PDN("TIMBRE", "TIMBRE", "TIMBRE"), 0, 127, K_NUM, 0},
     {PDN("MORPH", "MORPH", "MORPH"), 0, 127, K_NUM, 0},
     {PDN("COUPURE", "CUTOFF", "CORTE"), 0, 127, K_NUM, 0},
     {PDN("RES", "RES", "RES"), 0, 127, K_NUM, 0},
     {PDN("DECLIN", "DECAY", "CAIDA"), 0, 127, K_NUM, 0},
     {PDN("PORTE", "LPG", "PUERTA"), 0, 127, K_NUM, 0},
     PD_ENV, PD_MIX, PD_FX, PD_LFO, PD_MOD},
    /* (Gabare 0.14) P600, Guru-600's (skiff/eng_p600.c): the panel's other twelve are P6D (FILTER ENV, OSC 2, POLY MOD) */
    {{PDN("ONDE A", "A WAVE", "ONDA A"), 0, 7, K_LIST, L_SK_P600_0},
     {PDN("FREQ A", "A FREQ", "FREC A"), 0, 63, K_NUM, 0},
     {PDN("ONDE B", "B WAVE", "ONDA B"), 0, 7, K_LIST, L_SK_P600_0},
     {PDN("FREQ B", "B FREQ", "FREC B"), 0, 63, K_NUM, 0},
     {PDN("COUPURE", "CUTOFF", "CORTE"), 0, 127, K_NUM, 0},
     {PDN("RES", "RES", "RES"), 0, 127, K_NUM, 0},
     {PDN("MELANGE", "MIX", "MEZCLA"), 0, 127, K_NUM, 0},
     {PDN("ENV FLT", "FLT ENV", "ENV FLT"), 0, 127, K_NUM, 0},
     PD_ENV, PD_MIX, PD_FX, PD_LFO, PD_MOD},
};
/* (Gabare 0.14) P600's panel past its SOUND 1-2, kept in the project (prj.p6[t]): FILTER ENV, OSC 2, POLY MOD as the
 * Prophet-600's (Guru-600's eng_p600.c P6_FATK .. P6_KBD) */
#define P6_N 12u
enum { PX_ATT, PX_DEC, PX_SUS, PX_REL, PX_PWA, PX_PWB, PX_BFIN, PX_SYNC, PX_PMENV, PX_PMB, PX_PMDST, PX_KBD };
static const pdesc_t P6D[P6_N] = {
    {PDN("ATTAQUE", "ATTACK", "ATAQUE"), 0, 127, K_NUM, 0}, {PDN("DECLIN", "DECAY", "CAIDA"), 0, 127, K_NUM, 0},
    {PDN("TENUE", "SUSTAIN", "SOSTEN"), 0, 127, K_NUM, 0}, {PDN("RELACHE", "RELEASE", "SUELTA"), 0, 127, K_NUM, 0},
    {PDN("LARG A", "PW A", "ANCHO A"), 0, 127, K_NUM, 0}, {PDN("LARG B", "PW B", "ANCHO B"), 0, 127, K_NUM, 0},
    {PDN("B FIN", "B FINE", "B FINO"), 0, 127, K_NUM, 0}, {PDN("SYNC", "SYNC", "SYNC"), 0, 1, K_LIST, L_ONOFF},
    {PDN("PM ENV", "PM ENV", "PM ENV"), 0, 127, K_NUM, 0}, {PDN("PM B", "PM B", "PM B"), 0, 127, K_NUM, 0},
    {PDN("PM VERS", "PM DEST", "PM DEST"), 0, 3, K_LIST, L_P6_PMD}, {PDN("CLAVIER", "KEYB", "TECLADO"), 0, 2, K_LIST, L_P6_KBD}};
/* an empty panel (Guru-600's P6_EMPTY_EXT): the filter envelope 0 70 64 40, square pulses, no sync, no POLY MOD, FULL */
static const int8_t P6_INIT[P6_N] = {0, 70, 64, 40, 64, 64, 0, 0, 0, 0, 0, 2};
/* the pages of the SOUND page (EDIT again: the next one); the FM track has two more: its operators; a SAMPLE
 * track one: its sample's edit. Every track has its TABLE last */
enum { SP_SON1, SP_SON2, SP_OP, SP_OPENV, SP_SMP, SP_FX, SP_LFO, SP_MOD, SP_TABLE, SP_P6ENV, SP_P6OSC, SP_P6PM, SP_N };
static const uint8_t SP_FIRST[SP_N] = {P_S0, P_S4, 0, 0, 0, P_FXT, P_LFOD, P_MENVA, 0, PX_ATT, PX_PWA, PX_PMENV};   /* (PX_*: in prj.p6) */
static const char *const SP_NAMES[LANG_N][SP_N] = {
    {"SON", "SON 2", "OPERATEUR", "ENV OPERAT", "SAMPLE", "EFFET", "LFO", "MODULATION", "TABLE", "ENV FILTRE", "OSC 2", "POLY MOD"},
    {"SOUND", "SOUND 2", "OPERATOR", "OP ENVELOPE", "SAMPLE EDIT", "EFFECT", "LFO", "MODULATION", "TABLE", "FILTER ENV", "OSC 2", "POLY MOD"},
    {"SONIDO", "SONIDO 2", "OPERADOR", "ENV OPERAD", "EDITAR SAMPLE", "EFECTO", "LFO", "MODULACION", "TABLA", "ENV FILTRO", "OSC 2", "POLY MOD"}};
static const uint8_t SP_LIST_FM[8] = {SP_SON1, SP_SON2, SP_OP, SP_OPENV, SP_FX, SP_LFO, SP_MOD, SP_TABLE};
static const uint8_t SP_LIST_SMP[7] = {SP_SON1, SP_SON2, SP_SMP, SP_FX, SP_LFO, SP_MOD, SP_TABLE};
static const uint8_t SP_LIST[6] = {SP_SON1, SP_SON2, SP_FX, SP_LFO, SP_MOD, SP_TABLE};
static const uint8_t SP_LIST_P6[9] = {SP_SON1, SP_SON2, SP_P6ENV, SP_P6OSC, SP_P6PM, SP_FX, SP_LFO, SP_MOD, SP_TABLE};   /* ((0.14) P600) */
/* an FM operator's knobs (OPERATOR, OP ENV): what they change in the patch is in kawa_edit.c (op_get, op_set) */
enum { OPK_LEVEL, OPK_RATIO, OPK_FINE, OPK_DET, OPK_ATT, OPK_DEC, OPK_SUS, OPK_REL, OPK_N };
static const char *const OPK_NAMES[LANG_N][OPK_N] = {
    {"NIVEAU", "RATIO", "FIN", "DESACC", "ATTAQUE", "DECLIN", "TENUE", "RELACHE"},
    {"LEVEL", "RATIO", "FINE", "DETUNE", "ATTACK", "DECAY", "SUSTAIN", "RELEASE"},
    {"NIVEL", "RATIO", "FINO", "DESAFIN", "ATAQUE", "CAIDA", "SOSTEN", "SUELTA"}};
static const int8_t OPK_LO[OPK_N] = {0, 0, 0, -7, 0, 0, 0, 0}, OPK_HI[OPK_N] = {99, 31, 99, 7, 99, 99, 99, 99};

/* ---- factory sounds: a name, SOUND 1-2 and the envelope (the mix, the effect and the LFO stay) */
typedef struct {
    const char *name[LANG_N];
    uint8_t engine;
    int8_t s[8], env[4];
    int8_t fenv;                                /* (Fm1Studio) Skiff's engines: ENV -> FILTER (-64..63), into ENV>EFF */
} preset_t;
static const preset_t PRESETS[] = {
    {{"LEAD 25", "LEAD 25", "LEAD 25"}, E_PULSE, {1, 0, 3, 15, 0, 0, 3, 0}, {0, 6, 10, 5}},
    {{"BIP 12", "BEEP 12", "BIP 12"}, E_PULSE, {0, 0, 0, 15, 0, 0, 3, 0}, {0, 4, 0, 3}},
    {{"CARRE 50", "SQUARE 50", "CUADRADA 50"}, E_PULSE, {2, 0, 0, 13, 0, 0, 3, 0}, {0, 8, 12, 5}},
    {{"SUPER CARRE", "SUPER PULSE", "SUPER PULSO"}, E_PULSE, {1, 0, 2, 14, 0, 9, 3, 0}, {0, 8, 11, 6}},
    {{"PLUCK", "PLUCK", "PLUCK"}, E_PULSE, {1, 0, 0, 12, 0, 0, 3, 0}, {0, 5, 0, 4}},
    {{"LASER", "LASER", "LASER"}, E_PULSE, {0, 12, 0, 15, 0, 0, 3, 0}, {0, 7, 0, 4}},
    {{"PWM PAD", "PWM PAD", "PWM PAD"}, E_PULSE, {4, 0, 2, 11, 0, 4, 3, 0}, {7, 9, 11, 9}},
    {{"BASSE", "BASS", "BAJO"}, E_PULSE, {2, 0, 0, 9, 0, 0, 3, 0}, {0, 7, 9, 3}},
    {{"SALE", "DIRTY", "SUCIO"}, E_PULSE, {1, 0, 0, 15, 5, 0, 3, 0}, {0, 6, 10, 4}},
    {{"BASSE NES", "NES BASS", "BAJO NES"}, E_WAVE, {0, 0, 0, 15, 0, 0, 3, 0}, {0, 8, 13, 3}},
    {{"BASSE GB", "GB BASS", "BAJO GB"}, E_WAVE, {4, 0, 0, 12, 0, 0, 3, 0}, {0, 6, 10, 3}},
    {{"SCIE", "SAW", "SIERRA"}, E_WAVE, {1, 0, 2, 13, 0, 6, 3, 0}, {0, 7, 9, 5}},
    {{"FLUTE", "FLUTE", "FLAUTA"}, E_WAVE, {2, 0, 4, 12, 0, 0, 3, 3}, {4, 8, 12, 7}},
    {{"ORGUE", "ORGAN", "ORGANO"}, E_WAVE, {5, 0, 0, 13, 0, 0, 3, 0}, {1, 9, 13, 6}},
    {{"VOIX", "VOICE", "VOZ"}, E_WAVE, {6, 0, 5, 12, 0, 3, 3, 0}, {3, 8, 11, 7}},
    {{"KICK TRI", "KICK TRI", "KICK TRI"}, E_WAVE, {0, 15, 0, 15, 0, 0, 3, 0}, {0, 4, 0, 2}},
    {{"PIANO TINE", "TINE EP", "PIANO TINE"}, E_FM, {0, 0, 0, 0, 0, 0, 0, 0}, {0, 15, 15, 5}},
    {{"CLOCHE", "BELL", "CAMPANA"}, E_FM, {1, 0, 0, 0, 0, 0, 0, 0}, {0, 15, 15, 9}},
    {{"BASSE FM", "FM BASS", "BAJO FM"}, E_FM, {2, 0, 0, 0, 0, 0, 0, 0}, {0, 15, 15, 3}},
    {{"CUIVRES", "BRASS", "METALES"}, E_FM, {3, 0, 0, 0, 0, 0, 0, 0}, {0, 15, 15, 5}},
    {{"NAPPE", "PAD", "COLCHON"}, E_FM, {4, 0, 0, 0, 0, 0, 3, 0}, {0, 15, 15, 9}},
    {{"MARIMBA", "MARIMBA", "MARIMBA"}, E_FM, {5, 0, 0, 0, 0, 0, 0, 0}, {0, 15, 15, 5}},
    {{"ORGUE FM", "FM ORGAN", "ORGANO FM"}, E_FM, {6, 0, 0, 0, 0, 0, 0, 0}, {0, 15, 15, 4}},
    {{"GUITARE", "PLUCK", "PUNTEO"}, E_FM, {7, 0, 0, 0, 0, 0, 0, 0}, {0, 15, 15, 4}},
    {{"LEAD CHIP", "CHIP LEAD", "LEAD CHIP"}, E_FM, {8, 0, 0, 0, 0, 0, 0, 4}, {0, 15, 15, 4}},
    {{"BASSE ACIDE", "ACID BASS", "BAJO ACIDO"}, E_FM, {9, 0, 0, 0, 0, 0, 0, 0}, {0, 15, 15, 2}},
    {{"HOOVER", "HOOVER", "HOOVER"}, E_FM, {10, 0, 0, 0, 0, 0, 0, 0}, {0, 15, 15, 6}},
    {{"KALIMBA", "KALIMBA", "KALIMBA"}, E_FM, {11, 0, 0, 0, 0, 0, 0, 0}, {0, 15, 15, 6}},
    {{"KIT ACOUSTIQUE", "ACOUSTIC KIT", "KIT ACUSTICO"}, E_KIT, {0, 0, 0, 0, 0, 15, 0, 0}, {0, 15, 15, 15}},
    {{"KIT HIP HOP", "HIP HOP KIT", "KIT HIP HOP"}, E_KIT, {1, 0, 0, 1, 0, 13, 0, 0}, {0, 15, 15, 15}},
    {{"KIT TECHNO", "TECHNO KIT", "KIT TECHNO"}, E_KIT, {2, 0, 0, 1, 0, 15, 0, 0}, {0, 15, 15, 15}},
    {{"KIT DUB REGGAE", "DUB REGGAE KIT", "KIT DUB REGGAE"}, E_KIT, {3, 0, 0, 0, 0, 13, 0, 0}, {0, 15, 15, 15}},
    {{"KIT LO-FI", "LO-FI KIT", "KIT LO-FI"}, E_KIT, {4, 0, 0, 1, 0, 11, 0, 0}, {0, 15, 15, 15}},
    {{"KIT GAME BOY", "GAME BOY KIT", "KIT GAME BOY"}, E_KIT, {5, 0, 0, 0, 0, 15, 0, 0}, {0, 15, 15, 15}},
    {{"KIT SNES", "SNES KIT", "KIT SNES"}, E_KIT, {6, 0, 0, 0, 0, 15, 0, 0}, {0, 15, 15, 15}},
    {{"KIT PERCUS", "PERCUSSION KIT", "KIT PERCUSION"}, E_KIT, {7, 0, 0, 0, 0, 15, 0, 0}, {0, 15, 15, 15}},
    {{"KIT GABBER", "GABBER KIT", "KIT GABBER"}, E_KIT, {2, 2, 2, 12, 0, 13, 0, 0}, {0, 15, 15, 15}},
    /* (Fm1Studio) Skiff 2.5's engines: their factory sounds (skiff/eng_*.c), the envelope on KAWA's scale */
    {{"SAW LEAD", "SAW LEAD", "SAW LEAD"}, E_ANALOG, {0, 12, 64, 0, 90, 30, 10, 64}, {1, 9, 12, 5}, 20},
    {{"SOFT PAD", "SOFT PAD", "SOFT PAD"}, E_ANALOG, {0, 20, 64, 4, 60, 10, 0, 32}, {11, 13, 13, 14}, 10},
    {{"SQR BASS", "SQR BASS", "SQR BASS"}, E_ANALOG, {1, 0, 0, 0, 50, 70, 40, 64}, {0, 7, 5, 3}, 30},
    {{"PWM STR", "PWM STR", "PWM STR"}, E_ANALOG, {4, 8, 40, 0, 75, 20, 0, 48}, {7, 11, 13, 12}, 8},
    {{"ACID", "ACID", "ACID"}, E_ANALOG, {0, 0, 0, 0, 50, 100, 25, 64}, {0, 6, 2, 3}, 48},
    {{"SINE KEY", "SINE KEY", "SINE KEY"}, E_ANALOG, {3, 6, 50, 0, 127, 0, 0, 0}, {1, 11, 4, 9}, 0},
    {{"RAVE", "RAVE", "RAVE"}, E_ANALOG, {4, 30, 64, 0, 85, 20, 30, 64}, {2, 11, 13, 7}, 10},
    {{"SUB BASS", "SUB BASS", "SUB BASS"}, E_ANALOG, {3, 0, 0, 0, 40, 0, 20, 0}, {0, 7, 12, 2}, 0},
    {{"SYNTH PLUCK", "SYNTH PLUCK", "SYNTH PLUCK"}, E_ANALOG, {0, 8, 50, 0, 30, 40, 0, 64}, {0, 12, 0, 7}, 55},
    {{"SYNTH BRASS", "SYNTH BRASS", "SYNTH BRASS"}, E_ANALOG, {0, 10, 64, 0, 45, 20, 10, 64}, {3, 9, 11, 4}, 40},
    {{"WIND SWEEP", "WIND SWEEP", "WIND SWEEP"}, E_ANALOG, {0, 0, 0, 90, 30, 90, 0, 0}, {7, 13, 7, 11}, 50},
    {{"STRINGS", "STRINGS", "STRINGS"}, E_ANALOG, {4, 6, 64, 0, 92, 8, 0, 48}, {5, 13, 14, 9}, 6},
    {{"BONE FLUTE", "BONE FLUTE", "BONE FLUTE"}, E_ANALOG, {2, 3, 30, 22, 84, 15, 0, 64}, {6, 11, 13, 8}, 6},
    {{"WAR HORN", "WAR HORN", "WAR HORN"}, E_ANALOG, {0, 5, 64, 4, 42, 12, 20, 64}, {9, 11, 13, 11}, 30},
    {{"DARK STRINGS", "DARK STRINGS", "DARK STRINGS"}, E_ANALOG, {1, 4, 64, 6, 40, 34, 22, 40}, {14, 13, 14, 15}, 10},
    {{"NIGHT BASS", "NIGHT BASS", "NIGHT BASS"}, E_ANALOG, {0, 7, 64, 0, 40, 35, 15, 64}, {0, 8, 6, 3}, 45},
    {{"NEON LEAD", "NEON LEAD", "NEON LEAD"}, E_ANALOG, {0, 14, 64, 0, 92, 25, 12, 64}, {1, 9, 13, 6}, 14},
    {{"SUNSET PAD", "SUNSET PAD", "SUNSET PAD"}, E_ANALOG, {4, 9, 55, 0, 74, 15, 0, 48}, {10, 13, 14, 13}, 10},
    {{"HERO BRASS", "HERO BRASS", "HERO BRASS"}, E_ANALOG, {0, 16, 64, 0, 50, 18, 8, 56}, {5, 10, 11, 6}, 44},
    {{"SYN TOM", "SYN TOM", "SYN TOM"}, E_ANALOG, {3, 0, 0, 6, 127, 0, 25, 0}, {0, 10, 0, 7}, 0},
    {{"QUANTA", "QUANTA", "QUANTA"}, E_ANALOG, {3, 0, 0, 0, 127, 0, 0, 0}, {0, 8, 15, 5}, 0},
    {{"REESE", "REESE", "REESE"}, E_ANALOG, {0, 40, 64, 0, 52, 15, 30, 32}, {0, 8, 15, 3}, 10},
    {{"DRIVE BASS", "DRIVE BASS", "DRIVE BASS"}, E_ANALOG, {0, 14, 64, 0, 62, 20, 10, 64}, {0, 8, 8, 2}, 24},
    {{"HARD SYNC", "HARD SYNC", "HARD SYNC"}, E_ANALOG, {5, 36, 96, 0, 88, 24, 12, 64}, {1, 9, 11, 4}, 16},
    {{"SUB SAW", "SUB SAW", "SUB SAW"}, E_ANALOG, {6, 0, 80, 0, 70, 22, 6, 64}, {0, 7, 13, 2}, 20},
    /* ((Gabare 0.12) from SLOOP 2.8.5 (isod89): kept after a render check against the original; the envelope on KAWA's scale) */
    {{"808 BOOM", "808 BOOM", "808 BOOM"}, E_ANALOG, {3, 0, 0, 0, 127, 0, 48, 0}, {0, 15, 0, 6}, 0},
    {{"808 DIRTY", "808 DIRTY", "808 DIRTY"}, E_ANALOG, {3, 0, 0, 0, 96, 12, 118, 30}, {0, 15, 0, 5}, 0},
    {{"808 SLIDE", "808 SLIDE", "808 SLIDE"}, E_ANALOG, {3, 0, 0, 0, 127, 0, 72, 0}, {0, 15, 0, 7}, 0},
    {{"ACID 303", "ACID 303", "ACID 303"}, E_ANALOG, {0, 0, 0, 0, 36, 112, 44, 64}, {0, 6, 3, 2}, 52},
    {{"PLUGG BASS", "PLUGG BASS", "PLUGG BASS"}, E_ANALOG, {2, 0, 0, 0, 92, 0, 30, 0}, {0, 14, 11, 3}, 0},
    {{"FUNK BASS", "FUNK BASS", "FUNK BASS"}, E_ANALOG, {1, 6, 50, 0, 50, 30, 22, 64}, {0, 6, 7, 2}, 30},
    {{"SYN BRASS", "SYN BRASS", "SYN BRASS"}, E_ANALOG, {0, 10, 64, 0, 45, 20, 16, 64}, {1, 9, 11, 3}, 34},
    {{"SUPERSAW", "SUPERSAW", "SUPERSAW"}, E_ANALOG, {0, 14, 64, 0, 96, 12, 10, 64}, {1, 9, 13, 5}, 10},
    {{"DARK STR", "DARK STR", "DARK STR"}, E_ANALOG, {0, 18, 64, 0, 48, 6, 0, 32}, {7, 13, 14, 12}, 0},
    {{"PAN FLUTE", "PAN FLUTE", "PAN FLUTE"}, E_ANALOG, {2, 0, 0, 30, 70, 10, 0, 64}, {1, 9, 13, 4}, 0},
    {{"FAT LEAD", "FAT LEAD", "FAT LEAD"}, E_ANALOG, {0, 8, 64, 0, 70, 30, 30, 64}, {1, 9, 13, 3}, 30},
    {{"MONO BASS", "MONO BASS", "MONO BASS"}, E_ANALOG, {0, 4, 64, 0, 48, 36, 30, 64}, {0, 7, 8, 2}, 44},
    {{"PWM LEAD", "PWM LEAD", "PWM LEAD"}, E_ANALOG, {4, 0, 0, 0, 80, 20, 10, 64}, {1, 9, 13, 3}, 0},
    {{"SAW BASS", "SAW BASS", "SAW BASS"}, E_ANALOG, {0, 6, 64, 0, 52, 30, 40, 64}, {0, 7, 7, 2}, 30},
    {{"PD BRASS", "PD BRASS", "PD BRASS"}, E_PHASE, {0, 0, 30, 90, 0, 0, 0, 0}, {1, 9, 11, 4}, 0},
    {{"PD ORGAN", "PD ORGAN", "PD ORGAN"}, E_PHASE, {3, 0, 40, 0, 0, 0, 0, 0}, {0, 15, 15, 3}, 0},
    {{"PD STRINGS", "PD STRINGS", "PD STRINGS"}, E_PHASE, {0, 4, 50, 40, 12, 0, 0, 0}, {4, 13, 12, 9}, 0},
    {{"RESO", "RESO", "RESO"}, E_PHASE, {5, 0, 60, 60, 0, 0, 0, 0}, {0, 9, 4, 7}, 0},
    {{"PD BELL", "PD BELL", "PD BELL"}, E_PHASE, {6, 0, 80, 50, 0, 0, 0, 0}, {0, 14, 0, 13}, 0},
    {{"WIRE", "WIRE", "WIRE"}, E_PHASE, {4, 7, 70, 40, 7, 0, 0, 0}, {1, 11, 9, 7}, 0},
    {{"NEUTRINO", "NEUTRINO", "NEUTRINO"}, E_PHASE, {3, 0, 20, 70, 0, 0, 0, 0}, {0, 11, 0, 10}, 0},
    {{"PD BASS", "PD BASS", "PD BASS"}, E_PHASE, {0, 0, 50, 80, 4, 0, 60, 0}, {0, 7, 7, 2}, 0},
    {{"SOFT KEYS", "SOFT KEYS", "SOFT KEYS"}, E_PHASE, {3, 0, 30, 60, 6, 0, 0, 0}, {0, 12, 4, 7}, 0},
    /* ((Gabare 0.12) from SLOOP 2.8.5 (isod89): kept after a render check against the original; the envelope on KAWA's scale) */
    {{"CZ BASS", "CZ BASS", "CZ BASS"}, E_PHASE, {5, 0, 36, 70, 0, 0, 72, 0}, {0, 8, 8, 2}, 0},
    {{"CZ LEAD", "CZ LEAD", "CZ LEAD"}, E_PHASE, {0, 0, 70, 60, 6, 0, 0, 0}, {1, 9, 13, 3}, 0},
    {{"CZ PAD", "CZ PAD", "CZ PAD"}, E_PHASE, {1, 4, 45, 30, 14, 0, 0, 0}, {9, 13, 14, 12}, 0},
    {{"CZ RESO", "CZ RESO", "CZ RESO"}, E_PHASE, {6, 0, 80, 90, 0, 0, 0, 0}, {0, 9, 7, 4}, 0},
    /* ((Gabare 0.12) from JIANT a7e8ea1 (Juan Jiant): kept after a render check against the original; the envelope on KAWA's scale) */
    {{"CZ PIANO", "CZ PIANO", "CZ PIANO"}, E_PHASE, {3, 0, 55, 85, 0, 0, 15, 0}, {0, 10, 4, 6}, 0},
    {{"SYN BASS", "SYN BASS", "SYN BASS"}, E_PHASE, {1, 0, 50, 70, 0, 0, 60, 0}, {0, 7, 6, 2}, 0},
    {{"VOX PAD", "VOX PAD", "VOX PAD"}, E_PHASE, {5, 4, 35, 30, 10, 0, 0, 0}, {9, 14, 14, 14}, 0},
    {{"PULSE LD", "PULSE LD", "PULSE LD"}, E_LOFI, {0, 0, 32, 0, 0, 20, 0, 127}, {0, 7, 11, 3}, 0},
    {{"WAVE BASS", "WAVE BASS", "WAVE BASS"}, E_LOFI, {1, 1, 0, 0, 0, 0, 0, 90}, {0, 5, 8, 2}, 0},
    {{"ARP 8BIT", "ARP 8BIT", "ARP 8BIT"}, E_LOFI, {2, 0, 96, 0, 0, 0, 2, 110}, {0, 7, 9, 4}, 0},
    {{"WAVE LEAD", "WAVE LEAD", "WAVE LEAD"}, E_LOFI, {0, 4, 92, 0, 0, 18, 0, 110}, {0, 9, 11, 3}, 0},
    {{"STEP LEAD", "STEP LEAD", "STEP LEAD"}, E_LOFI, {4, 0, 40, 34, 0, 16, 0, 127}, {0, 8, 15, 6}, 0},
    {{"PHOTON", "PHOTON", "PHOTON"}, E_LOFI, {2, 1, 64, 0, 16, 0, 0, 120}, {0, 9, 0, 4}, 0},
    {{"TRI BASS", "TRI BASS", "TRI BASS"}, E_LOFI, {0, 1, 64, 0, 0, 0, 0, 100}, {0, 7, 11, 2}, 0},
    {{"CHIP BELL", "CHIP BELL", "CHIP BELL"}, E_LOFI, {2, 0, 20, 0, 30, 0, 0, 110}, {0, 9, 0, 5}, 0},
    /* ((Gabare 0.12) from SLOOP 2.8.5 (isod89): kept after a render check against the original; the envelope on KAWA's scale) */
    {{"NES BASS", "NES BASS", "NES BASS"}, E_LOFI, {2, 1, 64, 0, 0, 0, 0, 127}, {0, 5, 9, 2}, 0},
    {{"CHIP CHORD", "CHIP CHORD", "CHIP CHORD"}, E_LOFI, {2, 0, 32, 0, 0, 0, 2, 110}, {0, 7, 9, 4}, 0},
    {{"1BIT BEEP", "1BIT BEEP", "1BIT BEEP"}, E_LOFI, {3, 0, 64, 0, 0, 0, 0, 100}, {0, 4, 7, 2}, 0},
    {{"CHOIR AAH", "CHOIR AAH", "CHOIR AAH"}, E_VOICE, {0, 0, 0, 0, 40, 22, 60, 0}, {12, 13, 14, 14}, 0},
    {{"VOX LEAD", "VOX LEAD", "VOX LEAD"}, E_VOICE, {32, 0, 0, 2, 90, 8, 72, 0}, {1, 9, 12, 6}, 0},
    {{"WOW BASS", "WOW BASS", "WOW BASS"}, E_VOICE, {95, 0, 68, 0, 100, 0, 80, 0}, {0, 9, 8, 3}, 0},
    {{"WHISPER", "WHISPER", "WHISPER"}, E_VOICE, {0, 95, 88, 3, 50, 120, 50, 0}, {5, 13, 13, 13}, 0},
    {{"CRYPT CHOIR", "CRYPT CHOIR", "CRYPT CHOIR"}, E_VOICE, {112, 0, 0, -3, 34, 30, 64, 14}, {13, 13, 14, 14}, 0},
    {{"MONK CHANT", "MONK CHANT", "MONK CHANT"}, E_VOICE, {95, 0, 96, -5, 80, 12, 80, 0}, {5, 11, 14, 12}, 0},
    {{"DREAM CHOIR", "DREAM CHOIR", "DREAM CHOIR"}, E_VOICE, {0, 20, 0, 3, 55, 45, 55, 8}, {11, 13, 14, 14}, 0},
    {{"ROBOT TALK", "ROBOT TALK", "ROBOT TALK"}, E_VOICE, {20, 100, 40, -12, 110, 4, 90, 30}, {0, 9, 12, 3}, 0},
    /* ((Gabare 0.12) from SLOOP 2.8.5 (isod89): kept after a render check against the original; the envelope on KAWA's scale) */
    {{"TALKBOX", "TALKBOX", "TALKBOX"}, E_VOICE, {32, 95, 60, 0, 100, 4, 75, 0}, {1, 9, 13, 4}, 0},
    {{"HARMONICA", "HARMONICA", "HARMONICA"}, E_VOICE, {64, 0, 0, 0, 127, 20, 70, 0}, {1, 9, 14, 2}, 0},
    {{"ROBOT", "ROBOT", "ROBOT"}, E_VOICE, {40, 40, 0, 0, 127, 0, 110, 0}, {0, 7, 13, 2}, 0},
    /* ((Gabare 0.12) from JIANT a7e8ea1 (Juan Jiant): kept after a render check against the original; the envelope on KAWA's scale) */
    {{"CHANT", "CHANT", "CHANT"}, E_VOICE, {20, 60, 100, -12, 70, 15, 65, 10}, {3, 13, 13, 11}, 0},
    {{"TALK BOX 2", "TALK BOX 2", "TALK BOX 2"}, E_VOICE, {10, 110, 40, 0, 110, 4, 85, 0}, {1, 8, 11, 4}, 0},
    {{"CANTORA", "CANTORA", "CANTORA"}, E_VOICE, {0, 0, 0, 4, 70, 10, 74, 0}, {2, 9, 13, 9}, 0},
    {{"FAT BASS", "FAT BASS", "FAT BASS"}, E_TRIO, {0, 0, -12, 9, 0, 62, 45, 64}, {0, 7, 7, 2}, 40},
    {{"ARP LEAD", "ARP LEAD", "ARP LEAD"}, E_TRIO, {2, 12, 0, 4, 0, 88, 25, 32}, {0, 7, 11, 3}, 8},
    {{"SYNC LEAD", "SYNC LEAD", "SYNC LEAD"}, E_TRIO, {9, 9, 0, 0, 0, 82, 30, 64}, {1, 9, 12, 4}, 18},
    {{"RING BELL", "RING BELL", "RING BELL"}, E_TRIO, {13, 0, 18, 6, 1, 96, 30, 64}, {0, 13, 0, 11}, 0},
    {{"CHIP CHOIR", "CHIP CHOIR", "CHIP CHOIR"}, E_TRIO, {1, 0, 12, 7, 1, 62, 95, 40}, {9, 13, 13, 12}, 30},
    {{"TURBO SYNC", "TURBO SYNC", "TURBO SYNC"}, E_TRIO, {9, 7, 0, 3, 0, 92, 28, 64}, {1, 9, 12, 4}, 20},
    {{"NEON ARP", "NEON ARP", "NEON ARP"}, E_TRIO, {1, 12, 0, 5, 0, 70, 35, 40}, {0, 8, 0, 4}, 36},
    {{"COLLIDER", "COLLIDER", "COLLIDER"}, E_TRIO, {13, 0, 23, 9, 2, 60, 50, 64}, {0, 9, 0, 6}, 0},
    {{"DIRTY BASS", "DIRTY BASS", "DIRTY BASS"}, E_TRIO, {1, -12, 0, 8, 1, 62, 85, 30}, {0, 5, 6, 2}, 35},
    /* ((Gabare 0.12) from SLOOP 2.8.5 (isod89): kept after a render check against the original; the envelope on KAWA's scale) */
    {{"MIN STAB", "MIN STAB", "MIN STAB"}, E_TRIO, {0, 3, 7, 6, 0, 82, 20, 64}, {0, 8, 3, 3}, 30},
    {{"MIN7 STAB", "MIN7 STAB", "MIN7 STAB"}, E_TRIO, {3, 3, 10, 5, 0, 75, 15, 64}, {0, 8, 3, 4}, 20},
    {{"RAVE STAB", "RAVE STAB", "RAVE STAB"}, E_TRIO, {0, 3, 7, 14, 0, 98, 30, 64}, {0, 8, 4, 3}, 40},
    {{"DUB CHORD", "DUB CHORD", "DUB CHORD"}, E_TRIO, {3, 3, 10, 6, 0, 68, 40, 64}, {0, 8, 3, 5}, 28},
    {{"SAW PAD", "SAW PAD", "SAW PAD"}, E_TRIO, {0, 0, 12, 30, 0, 72, 10, 64}, {6, 13, 14, 12}, 6},
    {{"ACCORDION", "ACCORDION", "ACCORDION"}, E_TRIO, {1, 0, 12, 14, 0, 92, 10, 40}, {1, 9, 14, 2}, 0},
    {{"ENSEMBLE", "ENSEMBLE", "ENSEMBLE"}, E_TRIO, {0, 12, 0, 10, 0, 85, 0, 64}, {5, 13, 14, 11}, 0},
    {{"80S POLY", "80S POLY", "80S POLY"}, E_TRIO, {0, 0, 12, 12, 0, 70, 30, 64}, {1, 9, 8, 5}, 34},
    {{"SQR LEAD", "SQR LEAD", "SQR LEAD"}, E_TRIO, {1, 0, 12, 4, 0, 90, 20, 50}, {1, 9, 13, 3}, 10},
    {{"POWER STAB", "POWER STAB", "POWER STAB"}, E_TRIO, {0, 7, 12, 8, 0, 85, 25, 64}, {0, 9, 6, 3}, 30},
    {{"PULSE PAD", "PULSE PAD", "PULSE PAD"}, E_TRIO, {1, 0, 12, 20, 0, 70, 10, 30}, {7, 13, 14, 12}, 0},
    {{"FULL ORGAN", "FULL ORGAN", "FULL ORGAN"}, E_WHEEL, {15, 0, 0, 0, 0, 30, 20, 1}, {0, 8, 15, 4}, 0},
    {{"JAZZ PERC", "JAZZ PERC", "JAZZ PERC"}, E_WHEEL, {4, 0, 0, 0, 2, 50, 8, 1}, {0, 8, 15, 4}, 0},
    {{"GOSPEL", "GOSPEL", "GOSPEL"}, E_WHEEL, {6, 0, 0, 0, 1, 60, 40, 2}, {0, 8, 15, 4}, 0},
    {{"SOFT FLUTE", "SOFT FLUTE", "SOFT FLUTE"}, E_WHEEL, {1, 0, -2, 0, 0, 10, 0, 1}, {0, 8, 15, 6}, 0},
    {{"ROCK DRIVE", "ROCK DRIVE", "ROCK DRIVE"}, E_WHEEL, {7, 0, 0, 0, 0, 70, 100, 2}, {0, 8, 15, 4}, 0},
    {{"CATHEDRAL", "CATHEDRAL", "CATHEDRAL"}, E_WHEEL, {12, 2, 0, 0, 0, 6, 0, 0}, {5, 8, 15, 9}, 0},
    {{"PEDAL BASS", "PEDAL BASS", "PEDAL BASS"}, E_WHEEL, {14, 4, 0, -4, 0, 20, 10, 0}, {0, 8, 15, 3}, 0},
    {{"CLARINET", "CLARINET", "CLARINET"}, E_WHEEL, {9, 0, 2, -5, 0, 0, 14, 1}, {2, 8, 14, 4}, 0},
    /* ((Gabare 0.12) from SLOOP 2.8.5 (isod89): kept after a render check against the original; the envelope on KAWA's scale) */
    {{"SOUL ORGAN", "SOUL ORGAN", "SOUL ORGAN"}, E_WHEEL, {3, 0, 0, 0, 0, 25, 10, 1}, {0, 8, 15, 4}, 0},
    {{"DIRTY B3", "DIRTY B3", "DIRTY B3"}, E_WHEEL, {5, 0, 0, 0, 0, 60, 90, 2}, {0, 8, 15, 4}, 0},
    {{"HOUSE ORGN", "HOUSE ORGN", "HOUSE ORGN"}, E_WHEEL, {13, 2, 0, 1, 1, 80, 22, 0}, {0, 7, 11, 2}, 0},
    {{"ROCK ORGAN", "ROCK ORGAN", "ROCK ORGAN"}, E_WHEEL, {7, 0, 0, 0, 0, 50, 80, 2}, {0, 8, 15, 4}, 0},
    {{"CHAPEL", "CHAPEL", "CHAPEL"}, E_WHEEL, {12, 0, 0, 0, 0, 10, 0, 1}, {2, 8, 15, 7}, 0},
    /* ((Gabare 0.12) from JIANT a7e8ea1 (Juan Jiant): kept after a render check against the original; the envelope on KAWA's scale) */
    {{"DUB ORGAN", "DUB ORGAN", "DUB ORGAN"}, E_WHEEL, {2, 0, 0, 0, 0, 20, 10, 1}, {0, 8, 15, 4}, 0},
    {{"CHURCH", "CHURCH", "CHURCH"}, E_WHEEL, {12, 0, 0, 0, 0, 0, 0, 0}, {1, 8, 15, 9}, 0},
    {{"WAVE ORGAN", "WAVE ORGAN", "WAVE ORGAN"}, E_WHEEL, {8, 0, 0, 2, 3, 35, 15, 2}, {0, 8, 15, 3}, 0},
    {{"REED BASS", "REED BASS", "REED BASS"}, E_WHEEL, {14, 2, 0, -4, 0, 20, 10, 0}, {0, 8, 15, 3}, 0},
    {{"BELL TREE", "BELL TREE", "BELL TREE"}, E_PHYS, {0, 70, 100, 106, 12, 100, 0, 6}, {0, 14, 15, 14}, 0},
    {{"MARIMBA", "MARIMBA", "MARIMBA"}, E_PHYS, {0, 116, 38, 40, 24, 90, 0, 30}, {0, 13, 15, 6}, 0},
    {{"PLUCK", "PLUCK", "PLUCK"}, E_PHYS, {1, 56, 72, 84, 40, 96, 0, 0}, {0, 14, 15, 7}, 0},
    {{"BOWED METAL", "BOWED METAL", "BOWED METAL"}, E_PHYS, {0, 98, 70, 112, 10, 80, 90, 0}, {7, 13, 15, 13}, 0},
    {{"KALIMBA", "KALIMBA", "KALIMBA"}, E_PHYS, {0, 34, 16, 56, 100, 90, 0, 48}, {0, 14, 15, 7}, 0},
    {{"HAND DRUM", "HAND DRUM", "HAND DRUM"}, E_PHYS, {2, 112, 76, 56, 44, 100, 14, 24}, {0, 14, 15, 8}, 0},
    {{"TOMS", "TOMS", "TOMS"}, E_PHYS, {2, 0, 52, 40, 30, 100, 40, 30}, {0, 14, 15, 9}, 0},
    {{"DRONE STRING", "DRONE STRING", "DRONE STRING"}, E_PHYS, {3, 127, 80, 88, 64, 100, 92, 0}, {0, 14, 15, 13}, 0},
    {{"HARP", "HARP", "HARP"}, E_PHYS, {3, 8, 62, 74, 60, 90, 0, 0}, {0, 14, 15, 11}, 0},
    {{"HARPSICHORD", "HARPSICHORD", "HARPSICHORD"}, E_PHYS, {1, 44, 112, 76, 10, 127, 0, 24}, {0, 14, 15, 5}, 0},
    {{"UPRIGHT", "UPRIGHT", "UPRIGHT"}, E_PHYS, {1, 60, 60, 90, 20, 127, 0, 60}, {0, 14, 15, 4}, 0},
    /* ((Gabare 0.12) from SLOOP 2.8.5 (isod89): kept after a render check against the original; the envelope on KAWA's scale) */
    {{"TANPURA", "TANPURA", "TANPURA"}, E_PHYS, {3, 0, 70, 120, 90, 80, 110, 0}, {0, 14, 15, 14}, 0},
    {{"CHIMES", "CHIMES", "CHIMES"}, E_PHYS, {0, 70, 110, 118, 8, 110, 0, 4}, {0, 14, 15, 14}, 0},
    {{"STEEL PAN", "STEEL PAN", "STEEL PAN"}, E_PHYS, {0, 36, 80, 90, 30, 100, 0, 20}, {0, 14, 15, 7}, 0},
    {{"TABLA", "TABLA", "TABLA"}, E_PHYS, {2, 120, 70, 70, 50, 110, 20, 30}, {0, 14, 15, 5}, 0},
    {{"CONGA", "CONGA", "CONGA"}, E_PHYS, {2, 90, 60, 50, 40, 100, 8, 40}, {0, 14, 15, 4}, 0},
    /* (Gabare) JIANT 0.9.9's STRING and ADD: their factory sounds (in JIANT's browsing order), the envelope on KAWA's scale */
    {{"NYLON", "NYLON", "NYLON"}, E_STRING, {1, 72, 52, 28, 0, 60, 40, 0}, {0, 8, 15, 15}, 0},
    {{"STEEL GTR", "STEEL GTR", "STEEL GTR"}, E_STRING, {2, 86, 88, 24, 6, 40, 52, 0}, {0, 8, 15, 15}, 0},
    {{"HARP", "HARP", "HARP"}, E_STRING, {1, 96, 62, 64, 0, 30, 30, 0}, {0, 8, 15, 15}, 0},
    {{"KOTO", "KOTO", "KOTO"}, E_STRING, {2, 78, 98, 14, 16, 30, 62, 0}, {0, 8, 15, 15}, 0},
    {{"BANJO", "BANJO", "BANJO"}, E_STRING, {2, 52, 112, 10, 4, 90, 92, 0}, {0, 8, 15, 14}, 0},
    {{"PIANO", "PIANO", "PIANO"}, E_STRING, {3, 104, 76, 18, 42, 20, 22, 0}, {0, 8, 15, 13}, 0},
    {{"DULCIMER", "DULCIMER", "DULCIMER"}, E_STRING, {3, 92, 100, 20, 26, 36, 60, 0}, {0, 8, 15, 15}, 0},
    {{"MARIMBA", "MARIMBA", "MARIMBA"}, E_STRING, {4, 56, 40, 64, 72, 80, 70, 0}, {0, 8, 15, 11}, 0},
    {{"PLUCK BASS", "PLUCK BASS", "PLUCK BASS"}, E_STRING, {1, 62, 36, 20, 0, 50, 10, 0}, {0, 8, 15, 11}, 0},
    {{"BOWED", "BOWED", "BOWED"}, E_STRING, {0, 118, 46, 30, 0, 50, 40, 70}, {3, 8, 15, 14}, 0},
    {{"EBOW", "EBOW", "EBOW"}, E_STRING, {5, 127, 44, 40, 50, 20, 64, 90}, {2, 8, 8, 14}, 0},
    {{"FEEDBACK", "FEEDBACK", "FEEDBACK"}, E_STRING, {5, 90, 70, 24, 60, 70, 40, 60}, {0, 8, 15, 13}, 0},
    {{"SHOEGAZE", "SHOEGAZE", "SHOEGAZE"}, E_STRING, {5, 110, 50, 30, 55, 100, 90, 70}, {4, 8, 15, 15}, 0},
    {{"SQUEAL", "SQUEAL", "SQUEAL"}, E_STRING, {5, 80, 96, 16, 70, 110, 12, 30}, {0, 8, 15, 11}, 0},
    {{"METAL STR", "METAL STR", "METAL STR"}, E_STRING, {0, 100, 120, 10, 112, 0, 0, 0}, {0, 8, 15, 15}, 0},
    {{"INIT STRING", "INIT STRING", "INIT STRING"}, E_STRING, {1, 72, 60, 28, 0, 40, 40, 0}, {0, 8, 15, 13}, 0},
    {{"ADD ORGAN", "ADD ORGAN", "ADD ORGAN"}, E_ADD, {0, 0, 76, 127, 0, 0, 127, 0}, {0, 8, 15, 4}, 0},
    {{"PRIME ORG", "PRIME ORG", "PRIME ORG"}, E_ADD, {6, 0, 84, 127, 0, 0, 127, 0}, {1, 8, 15, 4}, 0},
    {{"ADD SAW", "ADD SAW", "ADD SAW"}, E_ADD, {0, 0, 92, 127, 0, 0, 127, 0}, {1, 9, 12, 3}, 30},
    {{"HOLLOW", "HOLLOW", "HOLLOW"}, E_ADD, {1, 0, 84, 127, 0, 30, 127, 0}, {3, 9, 14, 9}, 0},
    {{"AIR PAD", "AIR PAD", "AIR PAD"}, E_ADD, {2, 64, 100, 127, -10, 20, 127, 50}, {8, 8, 15, 11}, 0},
    {{"QUINT", "QUINT", "QUINT"}, E_ADD, {7, 0, 80, 127, 0, 24, 127, 20}, {1, 8, 15, 5}, 0},
    {{"BELL", "BELL", "BELL"}, E_ADD, {3, 0, 100, 127, 0, 0, 74, 0}, {0, 8, 15, 9}, 0},
    {{"VIBES", "VIBES", "VIBES"}, E_ADD, {4, 0, 72, 127, 0, 0, 76, 0}, {0, 8, 15, 6}, 0},
    {{"GLASS", "GLASS", "GLASS"}, E_ADD, {2, 0, 118, 127, -20, 0, 80, 30}, {0, 8, 15, 9}, 0},
    {{"SUB ADD", "SUB ADD", "SUB ADD"}, E_ADD, {1, 0, 20, 40, 0, 0, 127, 0}, {0, 8, 9, 2}, 0},
    {{"SKIN TOM", "SKIN TOM", "SKIN TOM"}, E_ADD, {5, 0, 92, 127, 0, 0, 46, 0}, {0, 8, 15, 3}, 0},
    {{"SWELL", "SWELL", "SWELL"}, E_ADD, {0, 0, 104, 127, 0, 0, 127, -50}, {2, 8, 15, 7}, 0},
    {{"DRONE", "DRONE", "DRONE"}, E_ADD, {8, 50, 70, 127, 0, 30, 127, 40}, {4, 8, 15, 13}, 0},
    {{"GONG", "GONG", "GONG"}, E_ADD, {9, 30, 104, 127, -12, 0, 88, 30}, {0, 8, 15, 13}, 0},
    {{"RADIO", "RADIO", "RADIO"}, E_ADD, {0, 0, 96, 127, 40, 0, 127, 20}, {0, 8, 15, 11}, 0},
    {{"INIT ADD", "INIT ADD", "INIT ADD"}, E_ADD, {0, 0, 70, 127, 0, 0, 127, 0}, {0, 8, 15, 4}, 0},
    /* (Gabare 0.9) NOISE (SLOOP 2.8.5's, Felucca's): BRUIT's six first, then SLOOP's sounds */
    {{"CHARLEY", "HI-HAT", "CHARLES"}, E_NOISE, {0, 0, 118, 10, 0, 0, 0, 0}, {0, 2, 0, 2}, 0},
    {{"CAISSE", "SNARE", "CAJA"}, E_NOISE, {0, 20, 90, 30, 64, 0, 0, 0}, {0, 5, 0, 4}, 0},
    {{"METAL", "METAL", "METAL"}, E_NOISE, {3, 0, 100, 40, 100, 32, 0, 0}, {0, 4, 0, 3}, 0},
    {{"VAPEUR", "STEAM", "VAPOR"}, E_NOISE, {0, 10, 100, 20, 0, 0, 40, 0}, {8, 10, 8, 9}, 0},
    {{"EXPLOSION", "EXPLOSION", "EXPLOSION"}, E_NOISE, {0, 110, 50, 20, 0, 0, 0, 30}, {0, 12, 0, 10}, 0},
    {{"CRASH", "CRASH", "CRASH"}, E_NOISE, {0, 0, 110, 5, 0, 30, 0, 0}, {0, 11, 0, 10}, 0},
    {{"WIND", "WIND", "WIND"}, E_NOISE, {0, 64, 70, 100, 127, 0, 70, 0}, {13, 13, 13, 13}, 0},
    {{"RAIN", "RAIN", "RAIN"}, E_NOISE, {1, 30, 88, 80, 64, 105, 40, 0}, {1, 13, 15, 9}, 0},
    {{"NZ ARCADE", "NZ ARCADE", "NZ ARCADE"}, E_NOISE, {2, 0, 127, 0, 127, 112, 0, 84}, {0, 11, 0, 5}, 0},
    {{"NZ METAL", "NZ METAL", "NZ METAL"}, E_NOISE, {3, 0, 100, 40, 100, 32, 0, 0}, {0, 10, 5, 7}, 10},
    {{"OCEAN", "OCEAN", "OCEAN"}, E_NOISE, {0, 100, 50, 20, 0, 0, 110, 0}, {14, 13, 15, 14}, 0},
    {{"VINYL", "VINYL", "VINYL"}, E_NOISE, {1, 0, 110, 10, 0, 70, 20, 0}, {0, 8, 15, 4}, 0},
    {{"HISS", "HISS", "HISS"}, E_NOISE, {0, 0, 115, 0, 0, 0, 0, 0}, {2, 8, 15, 4}, 0},
    {{"RISER", "RISER", "RISER"}, E_NOISE, {0, 30, 60, 110, 127, 0, 0, 0}, {14, 13, 15, 7}, 0},
    {{"NZ SNARE", "NZ SNARE", "NZ SNARE"}, E_NOISE, {0, 20, 90, 30, 64, 0, 0, 0}, {0, 7, 0, 4}, 0},
    {{"BITCRUSH", "BITCRUSH", "BITCRUSH"}, E_NOISE, {0, 40, 90, 40, 64, 0, 0, 100}, {0, 9, 13, 4}, 0},
    {{"RADIO", "RADIO", "RADIO"}, E_NOISE, {2, 20, 70, 90, 64, 0, 60, 48}, {1, 9, 14, 5}, 0},
    /* (Gabare 0.9) DIGITAL, FM4 on the screen (SLOOP 2.8.5's, Felucca's four-operator FM) */
    {{"RHODES", "RHODES", "RHODES"}, E_DIGI, {4, 1, 1, 14, 26, 35, 0, 0}, {0, 12, 4, 6}, 0},
    {{"DX RHODES", "DX RHODES", "DX RHODES"}, E_DIGI, {4, 1, 1, 14, 85, 45, 0, 0}, {0, 11, 5, 6}, 0},
    {{"WURLI", "WURLI", "WURLI"}, E_DIGI, {4, 1, 2, 3, 62, 35, 8, 0}, {0, 10, 4, 4}, 0},
    {{"CLAV", "CLAV", "CLAV"}, E_DIGI, {3, 1, 3, 5, 90, 25, 20, 0}, {0, 7, 4, 2}, 0},
    {{"M1 PIANO", "M1 PIANO", "M1 PIANO"}, E_DIGI, {4, 1, 2, 13, 74, 30, 12, 0}, {0, 12, 4, 5}, 0},
    {{"AFRO KEYS", "AFRO KEYS", "AFRO KEYS"}, E_DIGI, {4, 1, 1, 7, 40, 50, 0, 0}, {0, 11, 5, 7}, 0},
    {{"TRAP BELL", "TRAP BELL", "TRAP BELL"}, E_DIGI, {4, 8, 1, 4, 80, 70, 0, 0}, {0, 13, 0, 9}, 0},
    {{"MUSIC BOX", "MUSIC BOX", "MUSIC BOX"}, E_DIGI, {4, 4, 3, 9, 45, 75, 0, 0}, {0, 13, 0, 10}, 0},
    {{"MARIMBA", "MARIMBA", "MARIMBA"}, E_DIGI, {4, 4, 1, 1, 60, 30, 0, 0}, {0, 11, 0, 7}, 0},
    {{"KALIMBA", "KALIMBA", "KALIMBA"}, E_DIGI, {4, 4, 1, 6, 52, 24, 0, 0}, {0, 11, 0, 7}, 0},
    {{"PLUGG BELL", "PLUGG BELL", "PLUGG BELL"}, E_DIGI, {4, 3, 1, 4, 56, 60, 0, 0}, {0, 13, 0, 11}, 0},
    {{"GLASS PAD", "GLASS PAD", "GLASS PAD"}, E_DIGI, {4, 2, 1, 5, 34, 100, 0, 0}, {7, 13, 13, 13}, 0},
    {{"FM BASS", "FM BASS", "FM BASS"}, E_DIGI, {0, 1, 1, 1, 34, 40, 8, 0}, {0, 7, 8, 3}, 0},
    {{"STEEL DRUM", "STEEL DRUM", "STEEL DRUM"}, E_DIGI, {4, 2, 2, 2, 45, 45, 0, 0}, {0, 13, 0, 8}, 0},
    {{"GLOCKEN", "GLOCKEN", "GLOCKEN"}, E_DIGI, {4, 5, 1, 8, 40, 60, 0, 0}, {0, 14, 0, 12}, 0},
    {{"CELESTA", "CELESTA", "CELESTA"}, E_DIGI, {4, 2, 1, 4, 30, 50, 0, 0}, {0, 12, 0, 9}, 0},
    {{"XYLOPHONE", "XYLOPHONE", "XYLOPHONE"}, E_DIGI, {4, 4, 3, 3, 70, 18, 0, 0}, {0, 10, 0, 7}, 0},
    {{"HARP", "HARP", "HARP"}, E_DIGI, {4, 1, 1, 2, 45, 30, 10, 0}, {0, 13, 0, 11}, 0},
    {{"BASS GTR", "BASS GTR", "BASS GTR"}, E_DIGI, {4, 1, 1, 2, 40, 30, 6, 0}, {0, 10, 5, 2}, 0},
    {{"TUBE BELL", "TUBE BELL", "TUBE BELL"}, E_DIGI, {4, 6, 1, 13, 50, 90, 0, 0}, {0, 14, 0, 13}, 0},
    {{"FM PLUCK", "FM PLUCK", "FM PLUCK"}, E_DIGI, {4, 2, 1, 3, 70, 15, 0, 0}, {0, 11, 0, 6}, 0},
    {{"FM GRAND", "FM GRAND", "FM GRAND"}, E_DIGI, {4, 1, 2, 12, 60, 40, 10, 0}, {0, 13, 2, 7}, 0},
    /* ((Gabare 0.13) from Clipper 1.3.1 (3dSam): ACID, its sounds; the envelope on KAWA's scale */
    {{"ACID LINE", "ACID LINE", "ACID LINE"}, E_ACID, {0, 30, 100, 70, 60, 90, 20, 60}, {0, 14, 13, 1}, 0},
    {{"SQUELCH", "SQUELCH", "SQUELCH"}, E_ACID, {0, 24, 115, 90, 50, 127, 50, 100}, {0, 14, 13, 1}, 0},
    {{"SQR ACID", "SQR ACID", "SQR ACID"}, E_ACID, {1, 34, 95, 60, 70, 80, 30, 50}, {0, 14, 13, 1}, 0},
    {{"DEEP 303", "DEEP 303", "DEEP 303"}, E_ACID, {0, 20, 70, 40, 90, 60, 10, 30}, {0, 14, 14, 2}, 0},
    {{"RUBBER", "RUBBER", "RUBBER"}, E_ACID, {0, 40, 80, 50, 40, 70, 0, 40}, {0, 11, 11, 1}, 0},
    {{"DIST ACID", "DIST ACID", "DIST ACID"}, E_ACID, {0, 28, 108, 80, 55, 110, 110, 90}, {0, 14, 13, 1}, 0},
    {{"ACID LEAD", "ACID LEAD", "ACID LEAD"}, E_ACID, {0, 50, 90, 60, 70, 70, 40, 60}, {0, 14, 13, 3}, 0},
    {{"BUBBLE", "BUBBLE", "BUBBLE"}, E_ACID, {1, 44, 112, 40, 30, 100, 0, 80}, {0, 9, 7, 1}, 0},
    {{"ACID HOUSE", "ACID HOUSE", "ACID HOUSE"}, E_ACID, {0, 36, 104, 64, 56, 100, 30, 70}, {0, 14, 13, 1}, 0},
    {{"SQR SQUELCH", "SQR SQUELCH", "SQR SQUELCH"}, E_ACID, {1, 26, 118, 90, 46, 127, 40, 110}, {0, 14, 13, 1}, 0},
    {{"SOFT 303", "SOFT 303", "SOFT 303"}, E_ACID, {0, 40, 60, 40, 80, 50, 0, 30}, {0, 14, 14, 2}, 0},
    {{"ACID ARP", "ACID ARP", "ACID ARP"}, E_ACID, {0, 40, 100, 70, 50, 90, 20, 60}, {0, 14, 13, 1}, 0},
    {{"SLIDE BASS", "SLIDE BASS", "SLIDE BASS"}, E_ACID, {0, 30, 90, 50, 70, 70, 10, 40}, {0, 14, 14, 2}, 0},
    {{"FUZZ ACID", "FUZZ ACID", "FUZZ ACID"}, E_ACID, {0, 32, 110, 80, 50, 110, 127, 90}, {0, 14, 13, 1}, 0},
    {{"LOW 303", "LOW 303", "LOW 303"}, E_ACID, {0, 18, 80, 50, 80, 60, 20, 40}, {0, 14, 14, 2}, 0},
    {{"SQR LEAD 2", "SQR LEAD 2", "SQR LEAD 2"}, E_ACID, {1, 56, 80, 50, 70, 60, 30, 40}, {0, 14, 13, 3}, 0},
    /* ((Gabare 0.13) from Clipper 1.3.1 (3dSam): JUNO, its sounds; the envelope on KAWA's scale */
    {{"JUNO 106 PAD", "JUNO 106 PAD", "JUNO 106 PAD"}, E_JUNO, {2, 40, 40, 0, 1, 88, 20, 1}, {9, 14, 14, 14}, 10},
    {{"JUNO BRASS", "JUNO BRASS", "JUNO BRASS"}, E_JUNO, {0, 0, 30, 0, 1, 62, 30, 0}, {1, 11, 12, 5}, 40},
    {{"JUNO BASS", "JUNO BASS", "JUNO BASS"}, E_JUNO, {1, 50, 110, 0, 0, 58, 40, 0}, {0, 9, 8, 2}, 36},
    {{"JUNO STRINGS", "JUNO STRINGS", "JUNO STRINGS"}, E_JUNO, {0, 0, 0, 0, 2, 96, 10, 2}, {11, 14, 14, 14}, 0},
    {{"POLY KEYS", "POLY KEYS", "POLY KEYS"}, E_JUNO, {2, 30, 20, 0, 1, 70, 24, 1}, {0, 12, 7, 7}, 30},
    {{"SYNTHWAVE LD", "SYNTHWAVE LD", "SYNTHWAVE LD"}, E_JUNO, {0, 0, 60, 0, 1, 90, 30, 1}, {1, 11, 13, 5}, 10},
    {{"80S HITS", "80S HITS", "80S HITS"}, E_JUNO, {2, 20, 50, 0, 1, 56, 50, 1}, {0, 8, 0, 4}, 50},
    {{"JUNO PIANO", "JUNO PIANO", "JUNO PIANO"}, E_JUNO, {1, 60, 30, 0, 2, 50, 20, 1}, {0, 13, 0, 9}, 50},
    {{"DREAM PAD", "DREAM PAD", "DREAM PAD"}, E_JUNO, {2, 50, 30, 10, 2, 92, 30, 3}, {13, 14, 14, 15}, 0},
    {{"SUB BASS 106", "SUB BASS 106", "SUB BASS 106"}, E_JUNO, {1, 0, 127, 0, 0, 40, 10, 0}, {0, 11, 13, 2}, 10},
    {{"SYN BRASS 2", "SYN BRASS 2", "SYN BRASS 2"}, E_JUNO, {2, 10, 40, 0, 1, 54, 36, 2}, {2, 12, 11, 6}, 46},
    {{"ARP PLUCK", "ARP PLUCK", "ARP PLUCK"}, E_JUNO, {0, 0, 40, 0, 2, 44, 50, 1}, {0, 7, 0, 4}, 56},
    {{"NOISE SWEEP", "NOISE SWEEP", "NOISE SWEEP"}, E_JUNO, {0, 0, 0, 127, 3, 40, 90, 3}, {7, 15, 12, 14}, 50},
    {{"JUNO ORGAN", "JUNO ORGAN", "JUNO ORGAN"}, E_JUNO, {1, 100, 90, 0, 1, 100, 0, 2}, {0, 3, 15, 2}, 0},
    {{"SAW LEAD 106", "SAW LEAD 106", "SAW LEAD 106"}, E_JUNO, {0, 0, 30, 0, 1, 82, 44, 0}, {0, 11, 12, 4}, 24},
    {{"HOOVER JUNO", "HOOVER JUNO", "HOOVER JUNO"}, E_JUNO, {1, 80, 60, 0, 1, 76, 20, 3}, {0, 13, 13, 5}, 0},
    {{"TURING JUNO", "TURING JUNO", "TURING JUNO"}, E_JUNO, {0, 0, 20, 0, 2, 64, 36, 1}, {0, 7, 3, 4}, 44},
    /* ((Gabare 0.13) from Clipper 1.3.1 (3dSam): ENSEMBLE (STRINGS), its sounds; the envelope on KAWA's scale */
    {{"SOLINA", "SOLINA", "SOLINA"}, E_ENSEMBLE, {40, 127, 70, 100, 92, 50, 0, 10}, {5, 14, 14, 11}, 0},
    {{"VIOLINS", "VIOLINS", "VIOLINS"}, E_ENSEMBLE, {0, 127, 100, 90, 100, 60, 20, 15}, {4, 14, 14, 9}, 0},
    {{"CELLOS", "CELLOS", "CELLOS"}, E_ENSEMBLE, {127, 80, 0, 80, 76, 45, 30, 20}, {5, 14, 14, 11}, 0},
    {{"ENSEMBLE 2", "ENSEMBLE 2", "ENSEMBLE 2"}, E_ENSEMBLE, {90, 110, 90, 127, 96, 55, 10, 10}, {7, 14, 15, 13}, 0},
    {{"STR MACHINE", "STR MACHINE", "STR MACHINE"}, E_ENSEMBLE, {60, 127, 40, 110, 84, 40, 0, 25}, {3, 14, 14, 7}, 0},
    {{"GLASS STR", "GLASS STR", "GLASS STR"}, E_ENSEMBLE, {0, 90, 127, 120, 110, 70, 50, 30}, {9, 14, 14, 14}, 0},
    {{"DARK ENS", "DARK ENS", "DARK ENS"}, E_ENSEMBLE, {127, 100, 20, 100, 64, 35, 0, 15}, {11, 14, 15, 14}, 0},
    {{"PULSE STR", "PULSE STR", "PULSE STR"}, E_ENSEMBLE, {50, 127, 60, 90, 90, 50, 110, 10}, {4, 14, 14, 9}, 0},
    {{"OMNI STR", "OMNI STR", "OMNI STR"}, E_ENSEMBLE, {60, 127, 90, 110, 96, 55, 10, 15}, {5, 14, 14, 11}, 0},
    {{"SLOW STR", "SLOW STR", "SLOW STR"}, E_ENSEMBLE, {40, 127, 60, 100, 84, 40, 0, 10}, {14, 14, 15, 15}, 0},
    {{"STR STAB", "STR STAB", "STR STAB"}, E_ENSEMBLE, {50, 127, 80, 90, 100, 60, 0, 10}, {0, 11, 7, 5}, 20},
    {{"CHOIR STR", "CHOIR STR", "CHOIR STR"}, E_ENSEMBLE, {20, 127, 90, 127, 80, 30, 60, 30}, {9, 14, 14, 13}, 0},
    {{"BRIGHT STR", "BRIGHT STR", "BRIGHT STR"}, E_ENSEMBLE, {0, 127, 127, 100, 112, 60, 0, 20}, {4, 14, 14, 9}, 0},
    {{"LOW STR", "LOW STR", "LOW STR"}, E_ENSEMBLE, {127, 60, 0, 90, 70, 40, 10, 10}, {7, 14, 14, 11}, 0},
    {{"80S STR", "80S STR", "80S STR"}, E_ENSEMBLE, {40, 127, 60, 60, 96, 80, 40, 10}, {4, 14, 14, 9}, 0},
    {{"TAPE STR", "TAPE STR", "TAPE STR"}, E_ENSEMBLE, {60, 127, 50, 127, 80, 20, 0, 10}, {7, 14, 14, 11}, 0},
    /* ((Gabare 0.13) from Clipper 1.3.1 (3dSam): VPS, its sounds; the envelope on KAWA's scale */
    {{"VPS LEAD", "VPS LEAD", "VPS LEAD"}, E_VPS, {40, 40, 0, 0, 112, 10, 0, 0}, {0, 11, 13, 4}, 0},
    {{"FORMANT PAD", "FORMANT PAD", "FORMANT PAD"}, E_VPS, {70, 56, 16, 80, 100, 10, 30, 0}, {9, 14, 14, 13}, 0},
    {{"VPS BASS", "VPS BASS", "VPS BASS"}, E_VPS, {20, 24, 30, 0, 80, 30, 0, 90}, {0, 9, 11, 3}, 10},
    {{"SYNC SWEEP", "SYNC SWEEP", "SYNC SWEEP"}, E_VPS, {50, 64, 40, 0, 120, 0, 0, 0}, {0, 13, 12, 4}, 0},
    {{"VOX PLUCK", "VOX PLUCK", "VOX PLUCK"}, E_VPS, {80, 72, 30, 60, 110, 20, 10, 0}, {0, 10, 3, 6}, 0},
    {{"HOLLOW KEYS", "HOLLOW KEYS", "HOLLOW KEYS"}, E_VPS, {36, 26, 10, 100, 104, 10, 5, 40}, {0, 11, 8, 5}, 0},
    {{"DIGI BRASS", "DIGI BRASS", "DIGI BRASS"}, E_VPS, {60, 40, 40, 50, 105, 15, 20, 30}, {1, 11, 12, 4}, 10},
    {{"VPS BELL", "VPS BELL", "VPS BELL"}, E_VPS, {90, 100, 0, 90, 127, 0, 80, 0}, {0, 13, 0, 13}, 0},
    {{"WOBBLE VPS", "WOBBLE VPS", "WOBBLE VPS"}, E_VPS, {30, 48, 0, 0, 90, 30, 0, 80}, {0, 11, 13, 3}, 0},
    {{"VPS CHOIR", "VPS CHOIR", "VPS CHOIR"}, E_VPS, {64, 80, 10, 100, 96, 10, 40, 0}, {11, 14, 14, 14}, 0},
    /* ((Gabare 0.13) from Clipper 1.3.1 (3dSam): MACRO, its sounds; the envelope on KAWA's scale */
    {{"CHORD STAB", "CHORD STAB", "CHORD STAB"}, E_MACRO, {0, 50, 20, 20, 100, 10, 60, 90}, {0, 13, 12, 4}, 0},
    {{"MAJ7 KEYS", "MAJ7 KEYS", "MAJ7 KEYS"}, E_MACRO, {0, 105, 50, 60, 96, 10, 70, 70}, {0, 13, 12, 5}, 0},
    {{"M9 PAD", "M9 PAD", "M9 PAD"}, E_MACRO, {0, 64, 70, 30, 84, 10, 0, 0}, {11, 14, 14, 13}, 0},
    {{"SWARM", "SWARM", "SWARM"}, E_MACRO, {1, 70, 80, 0, 110, 10, 0, 0}, {4, 14, 14, 11}, 0},
    {{"SWARM SUB", "SWARM SUB", "SWARM SUB"}, E_MACRO, {1, 30, 40, 90, 90, 20, 0, 0}, {1, 13, 14, 5}, 0},
    {{"ADDITIVE", "ADDITIVE", "ADDITIVE"}, E_MACRO, {2, 30, 40, 64, 127, 0, 0, 0}, {1, 13, 13, 7}, 0},
    {{"HARMONIUM", "HARMONIUM", "HARMONIUM"}, E_MACRO, {2, 10, 80, 30, 127, 0, 0, 0}, {2, 13, 14, 4}, 0},
    {{"BELL TONE", "BELL TONE", "BELL TONE"}, E_MACRO, {2, 100, 10, 100, 127, 0, 70, 127}, {0, 15, 0, 14}, 0},
    {{"PING", "PING", "PING"}, E_MACRO, {0, 0, 0, 0, 110, 30, 40, 127}, {0, 13, 0, 7}, 0},
    {{"YEAH", "YEAH", "YEAH"}, E_MACRO, {3, 80, 64, 90, 127, 0, 0, 0}, {1, 13, 13, 4}, 0},
    {{"WOW BASS 2", "WOW BASS 2", "WOW BASS 2"}, E_MACRO, {3, 66, 40, 100, 127, 0, 0, 0}, {0, 13, 13, 3}, 0},
    {{"VOWELS", "VOWELS", "VOWELS"}, E_MACRO, {3, 100, 70, 30, 127, 0, 0, 0}, {2, 13, 14, 7}, 0},
    {{"HOUSE CHRD", "HOUSE CHRD", "HOUSE CHRD"}, E_MACRO, {0, 52, 30, 30, 90, 20, 50, 60}, {0, 13, 12, 4}, 0},
    {{"SUS PAD", "SUS PAD", "SUS PAD"}, E_MACRO, {0, 28, 60, 10, 90, 10, 0, 0}, {11, 14, 14, 13}, 0},
    {{"6/9 KEYS", "6/9 KEYS", "6/9 KEYS"}, E_MACRO, {0, 87, 40, 40, 100, 10, 60, 60}, {0, 13, 12, 5}, 0},
    {{"POWER CHRD", "POWER CHRD", "POWER CHRD"}, E_MACRO, {0, 16, 0, 100, 90, 20, 0, 0}, {0, 11, 13, 4}, 0},
    {{"M11 PAD", "M11 PAD", "M11 PAD"}, E_MACRO, {0, 75, 80, 20, 84, 10, 0, 0}, {11, 14, 14, 13}, 0},
    {{"SWARM PAD", "SWARM PAD", "SWARM PAD"}, E_MACRO, {1, 90, 100, 20, 100, 10, 0, 0}, {13, 14, 14, 14}, 0},
    {{"SWARM LEAD", "SWARM LEAD", "SWARM LEAD"}, E_MACRO, {1, 30, 30, 0, 110, 20, 0, 0}, {1, 11, 13, 4}, 0},
    {{"ORGAN ADD", "ORGAN ADD", "ORGAN ADD"}, E_MACRO, {2, 20, 60, 50, 127, 0, 0, 0}, {0, 8, 15, 3}, 0},
    {{"ADD BELL", "ADD BELL", "ADD BELL"}, E_MACRO, {2, 80, 20, 90, 127, 0, 60, 127}, {0, 15, 0, 14}, 0},
    {{"TALK BASS", "TALK BASS", "TALK BASS"}, E_MACRO, {3, 40, 50, 100, 127, 0, 0, 0}, {0, 13, 13, 3}, 0},
    {{"MAMA", "MAMA", "MAMA"}, E_MACRO, {3, 120, 64, 100, 127, 0, 0, 0}, {1, 13, 13, 4}, 0},
    {{"OI LEAD", "OI LEAD", "OI LEAD"}, E_MACRO, {3, 24, 70, 90, 127, 0, 0, 0}, {1, 13, 13, 4}, 0},
    /* ((Gabare 0.14) from Guru-600 1.7.0 (Marc Massé): P600, its programs (their panels and LFOs in P600_X):
     * 1-100 the Prophet-600's factory programs (Sequential Circuits, 1982, from GliGli's p600fw), 101-200 the v2022
     * Patch Collection 1 (Andy, el-folie, imogen, Jpro600k, Matrix12x), 201-255 Guru-600's own (Surge XT's adapted,
     * Claes Johanson, then Marc's). The envelope on KAWA's scale; the filter's is the panel's */
    {{"ORGAN I", "ORGAN I", "ORGAN I"}, E_P600, {4, 12, 4, 12, 36, 60, 66, 9}, {0, 5, 10, 0}, 0},
    {{"CL. BRASS", "CL. BRASS", "CL. BRASS"}, E_P600, {1, 12, 1, 12, 26, 0, 66, 45}, {0, 13, 14, 8}, 0},
    {{"STRINGS 2", "STRINGS 2", "STRINGS 2"}, E_P600, {4, 12, 4, 12, 72, 6, 64, 0}, {10, 0, 15, 13}, 0},
    {{"P.GLIDE I", "P.GLIDE I", "P.GLIDE I"}, E_P600, {4, 24, 4, 24, 29, 26, 52, 63}, {0, 15, 15, 15}, 0},
    {{"METALLIC I", "METALLIC I", "METALLIC I"}, E_P600, {2, 12, 6, 33, 0, 0, 0, 73}, {0, 10, 15, 13}, 0},
    {{"TRI OCT REL", "TRI OCT REL", "TRI OCT REL"}, E_P600, {2, 12, 2, 24, 51, 26, 56, 0}, {0, 0, 15, 13}, 0},
    {{"POWERSYNTH", "POWERSYNTH", "POWERSYNTH"}, E_P600, {2, 24, 6, 12, 37, 62, 38, 0}, {0, 0, 15, 9}, 0},
    {{"MINI-LEAD", "MINI-LEAD", "MINI-LEAD"}, E_P600, {1, 24, 7, 24, 0, 40, 34, 45}, {0, 0, 15, 12}, 0},
    {{"P.GLIDE II", "P.GLIDE II", "P.GLIDE II"}, E_P600, {5, 24, 5, 36, 67, 20, 60, 0}, {10, 0, 15, 13}, 0},
    {{"VIDEOGAMES", "VIDEOGAMES", "VIDEOGAMES"}, E_P600, {0, 0, 4, 0, 0, 126, 0, 127}, {0, 14, 15, 15}, 0},
    {{"ORGAN II", "ORGAN II", "ORGAN II"}, E_P600, {2, 12, 6, 36, 64, 10, 34, 0}, {0, 0, 15, 0}, 0},
    {{"BRASS I", "BRASS I", "BRASS I"}, E_P600, {1, 12, 0, 12, 0, 0, 0, 118}, {8, 10, 8, 8}, 0},
    {{"MUTED STR", "MUTED STR", "MUTED STR"}, E_P600, {4, 12, 4, 12, 52, 0, 60, 0}, {13, 9, 15, 13}, 0},
    {{"CLAV I", "CLAV I", "CLAV I"}, E_P600, {4, 12, 4, 12, 34, 14, 70, 73}, {0, 15, 0, 0}, 0},
    {{"PERC E.PNO", "PERC E.PNO", "PERC E.PNO"}, E_P600, {4, 19, 6, 24, 22, 22, 48, 27}, {0, 15, 0, 12}, 0},
    {{"FLUTE 2", "FLUTE 2", "FLUTE 2"}, E_P600, {1, 36, 0, 36, 23, 12, 74, 36}, {8, 15, 9, 8}, 0},
    {{"HARPSI I", "HARPSI I", "HARPSI I"}, E_P600, {4, 24, 4, 36, 80, 26, 96, 0}, {0, 14, 0, 0}, 0},
    {{"SYNC I", "SYNC I", "SYNC I"}, E_P600, {1, 15, 1, 12, 51, 6, 20, 18}, {0, 14, 15, 0}, 0},
    {{"CLUB ORGAN", "CLUB ORGAN", "CLUB ORGAN"}, E_P600, {4, 43, 2, 12, 17, 0, 76, 63}, {0, 14, 15, 0}, 0},
    {{"SLEEP ORGS", "SLEEP ORGS", "SLEEP ORGS"}, E_P600, {4, 19, 4, 12, 34, 106, 24, 0}, {0, 12, 15, 8}, 0},
    {{"ORG FLUTE", "ORG FLUTE", "ORG FLUTE"}, E_P600, {2, 12, 2, 12, 37, 62, 66, 0}, {0, 0, 15, 0}, 0},
    {{"BRASS II", "BRASS II", "BRASS II"}, E_P600, {5, 12, 5, 12, 0, 0, 56, 127}, {5, 9, 11, 12}, 0},
    {{"LIGHT STR", "LIGHT STR", "LIGHT STR"}, E_P600, {4, 24, 4, 24, 75, 0, 66, 0}, {15, 0, 15, 13}, 0},
    {{"CLAV II", "CLAV II", "CLAV II"}, E_P600, {4, 12, 4, 12, 0, 0, 50, 109}, {0, 13, 7, 13}, 0},
    {{"ICE CREAM", "ICE CREAM", "ICE CREAM"}, E_P600, {2, 57, 2, 56, 39, 24, 40, 27}, {0, 13, 0, 12}, 0},
    {{"MUTED", "MUTED", "MUTED"}, E_P600, {4, 19, 6, 24, 14, 16, 68, 36}, {0, 13, 0, 10}, 0},
    {{"SYNC II", "SYNC II", "SYNC II"}, E_P600, {4, 20, 4, 12, 54, 12, 68, 27}, {0, 0, 7, 9}, 0},
    {{"FULL BASS", "FULL BASS", "FULL BASS"}, E_P600, {4, 0, 4, 0, 23, 22, 64, 63}, {0, 13, 15, 13}, 0},
    {{"MOVIES", "MOVIES", "MOVIES"}, E_P600, {7, 0, 6, 12, 32, 36, 68, 127}, {14, 10, 15, 14}, 0},
    {{"LEECHES", "LEECHES", "LEECHES"}, E_P600, {0, 63, 6, 63, 55, 106, 64, 0}, {14, 13, 15, 15}, 0},
    {{"ORG CHORUS", "ORG CHORUS", "ORG CHORUS"}, E_P600, {4, 12, 4, 12, 38, 60, 66, 9}, {0, 5, 10, 0}, 0},
    {{"BACH TRPT", "BACH TRPT", "BACH TRPT"}, E_P600, {1, 24, 1, 24, 0, 10, 0, 109}, {5, 10, 8, 5}, 0},
    {{"LOW STR 2", "LOW STR 2", "LOW STR 2"}, E_P600, {4, 12, 4, 12, 61, 20, 64, 0}, {10, 0, 15, 13}, 0},
    {{"HARMONICA 2", "HARMONICA 2", "HARMONICA 2"}, E_P600, {4, 40, 0, 24, 64, 12, 0, 18}, {5, 5, 10, 0}, 0},
    {{"WURLIE", "WURLIE", "WURLIE"}, E_P600, {4, 24, 2, 24, 11, 16, 90, 100}, {0, 15, 0, 13}, 0},
    {{"DINKITY", "DINKITY", "DINKITY"}, E_P600, {6, 54, 2, 24, 39, 0, 26, 82}, {0, 14, 0, 13}, 0},
    {{"BUDDY", "BUDDY", "BUDDY"}, E_P600, {4, 24, 6, 24, 29, 0, 48, 73}, {0, 15, 13, 12}, 0},
    {{"CUT BASS", "CUT BASS", "CUT BASS"}, E_P600, {4, 12, 4, 0, 60, 42, 72, 0}, {0, 0, 15, 13}, 0},
    {{"ECHO-REP", "ECHO-REP", "ECHO-REP"}, E_P600, {1, 36, 1, 36, 23, 8, 0, 63}, {0, 5, 14, 15}, 0},
    {{"SCREAMIN", "SCREAMIN", "SCREAMIN"}, E_P600, {4, 44, 2, 33, 42, 26, 20, 118}, {0, 15, 7, 15}, 0},
    {{"CHIFFY ORG", "CHIFFY ORG", "CHIFFY ORG"}, E_P600, {2, 43, 7, 12, 52, 18, 64, 100}, {0, 0, 15, 0}, 0},
    {{"BRASS III", "BRASS III", "BRASS III"}, E_P600, {5, 12, 5, 12, 0, 0, 62, 127}, {8, 10, 8, 8}, 0},
    {{"ARCO STR", "ARCO STR", "ARCO STR"}, E_P600, {4, 12, 4, 12, 46, 0, 66, 9}, {9, 15, 6, 8}, 0},
    {{"RUNAWAY", "RUNAWAY", "RUNAWAY"}, E_P600, {4, 24, 0, 0, 40, 68, 94, 0}, {5, 0, 15, 8}, 0},
    {{"HONKYTONK", "HONKYTONK", "HONKYTONK"}, E_P600, {4, 21, 1, 12, 74, 0, 66, 73}, {0, 8, 4, 5}, 0},
    {{"WHISTLE", "WHISTLE", "WHISTLE"}, E_P600, {2, 34, 0, 0, 42, 0, 70, 9}, {8, 8, 15, 5}, 0},
    {{"ANGELIC", "ANGELIC", "ANGELIC"}, E_P600, {4, 24, 4, 24, 39, 62, 66, 0}, {14, 0, 15, 13}, 0},
    {{"HARD LEAD", "HARD LEAD", "HARD LEAD"}, E_P600, {7, 29, 3, 0, 40, 26, 70, 36}, {0, 14, 15, 8}, 0},
    {{"HARP 2", "HARP 2", "HARP 2"}, E_P600, {4, 24, 4, 24, 0, 0, 50, 118}, {0, 0, 11, 15}, 0},
    {{"INDIGEST", "INDIGEST", "INDIGEST"}, E_P600, {2, 12, 4, 33, 17, 52, 0, 73}, {0, 10, 15, 13}, 0},
    {{"DIST ORGAN", "DIST ORGAN", "DIST ORGAN"}, E_P600, {4, 24, 0, 0, 70, 0, 24, 9}, {0, 0, 15, 0}, 0},
    {{"DIG BRASS", "DIG BRASS", "DIG BRASS"}, E_P600, {7, 24, 7, 12, 0, 50, 90, 36}, {10, 13, 15, 14}, 0},
    {{"HIGH STR", "HIGH STR", "HIGH STR"}, E_P600, {4, 36, 4, 36, 75, 8, 62, 0}, {13, 0, 15, 12}, 0},
    {{"PULSEMOD I", "PULSEMOD I", "PULSEMOD I"}, E_P600, {4, 31, 4, 24, 1, 26, 70, 63}, {0, 8, 10, 15}, 0},
    {{"HI PLUCKY", "HI PLUCKY", "HI PLUCKY"}, E_P600, {5, 63, 5, 63, 52, 6, 66, 36}, {0, 10, 1, 5}, 0},
    {{"DESC BELLS", "DESC BELLS", "DESC BELLS"}, E_P600, {2, 24, 6, 34, 51, 28, 0, 45}, {0, 15, 0, 15}, 0},
    {{"HARPSISYN", "HARPSISYN", "HARPSISYN"}, E_P600, {4, 63, 5, 24, 80, 0, 52, 0}, {0, 0, 8, 8}, 0},
    {{"NASAL BASS", "NASAL BASS", "NASAL BASS"}, E_P600, {1, 0, 0, 12, 27, 48, 52, 63}, {0, 0, 15, 0}, 0},
    {{"XYLOPHONE 2", "XYLOPHONE 2", "XYLOPHONE 2"}, E_P600, {2, 63, 2, 24, 0, 0, 38, 100}, {0, 13, 5, 13}, 0},
    {{"OBNOXIOUS", "OBNOXIOUS", "OBNOXIOUS"}, E_P600, {4, 12, 7, 0, 0, 58, 0, 127}, {15, 14, 15, 15}, 0},
    {{"CATHEDRAL 2", "CATHEDRAL 2", "CATHEDRAL 2"}, E_P600, {4, 12, 4, 36, 64, 0, 46, 0}, {8, 0, 15, 9}, 0},
    {{"SLOW BRASS", "SLOW BRASS", "SLOW BRASS"}, E_P600, {3, 12, 3, 12, 40, 0, 52, 73}, {10, 12, 8, 10}, 0},
    {{"ARCO BASS", "ARCO BASS", "ARCO BASS"}, E_P600, {6, 12, 4, 12, 64, 0, 54, 18}, {8, 10, 6, 8}, 0},
    {{"FROG CITY", "FROG CITY", "FROG CITY"}, E_P600, {0, 0, 4, 0, 20, 126, 0, 9}, {10, 0, 0, 0}, 0},
    {{"DOG'S BARK", "DOG'S BARK", "DOG'S BARK"}, E_P600, {5, 36, 4, 15, 58, 6, 0, 0}, {5, 5, 0, 0}, 0},
    {{"CAT'S MEOW", "CAT'S MEOW", "CAT'S MEOW"}, E_P600, {4, 34, 0, 0, 49, 38, 88, 54}, {12, 15, 15, 8}, 0},
    {{"SUST SYNC", "SUST SYNC", "SUST SYNC"}, E_P600, {7, 4, 4, 12, 76, 12, 54, 127}, {5, 0, 15, 15}, 0},
    {{"MODOR", "MODOR", "MODOR"}, E_P600, {4, 0, 4, 0, 34, 84, 56, 0}, {0, 12, 15, 15}, 0},
    {{"TACK SYNTH", "TACK SYNTH", "TACK SYNTH"}, E_P600, {6, 24, 6, 24, 64, 0, 90, 45}, {0, 10, 3, 9}, 0},
    {{"STEEL DRUM 2", "STEEL DRUM 2", "STEEL DRUM 2"}, E_P600, {2, 24, 2, 21, 2, 0, 0, 73}, {0, 10, 4, 13}, 0},
    {{"ORG PERC I", "ORG PERC I", "ORG PERC I"}, E_P600, {2, 43, 7, 12, 48, 26, 106, 9}, {0, 0, 15, 0}, 0},
    {{"B.D.L.'S", "B.D.L.'S", "B.D.L.'S"}, E_P600, {4, 12, 4, 12, 36, 0, 66, 36}, {0, 12, 15, 13}, 0},
    {{"R.F.M.", "R.F.M.", "R.F.M."}, E_P600, {5, 20, 4, 24, 10, 0, 50, 118}, {0, 0, 8, 0}, 0},
    {{"HARMONIUM 2", "HARMONIUM 2", "HARMONIUM 2"}, E_P600, {4, 24, 4, 24, 65, 0, 56, 0}, {13, 8, 15, 8}, 0},
    {{"METAL II", "METAL II", "METAL II"}, E_P600, {2, 36, 6, 44, 0, 0, 0, 82}, {0, 13, 0, 13}, 0},
    {{"PM P.GLIDE", "PM P.GLIDE", "PM P.GLIDE"}, E_P600, {4, 22, 6, 24, 40, 68, 80, 0}, {5, 0, 15, 8}, 0},
    {{"SYNC III", "SYNC III", "SYNC III"}, E_P600, {4, 10, 4, 12, 54, 0, 0, 27}, {0, 0, 7, 9}, 0},
    {{"FAT OCTAVE", "FAT OCTAVE", "FAT OCTAVE"}, E_P600, {7, 12, 7, 0, 0, 46, 72, 127}, {0, 0, 15, 15}, 0},
    {{"LO PLUCKY", "LO PLUCKY", "LO PLUCKY"}, E_P600, {4, 12, 6, 12, 29, 2, 76, 54}, {0, 8, 13, 8}, 0},
    {{"SPACE RACE", "SPACE RACE", "SPACE RACE"}, E_P600, {4, 14, 4, 9, 40, 36, 0, 73}, {15, 8, 0, 0}, 0},
    {{"ORG PERC 2", "ORG PERC 2", "ORG PERC 2"}, E_P600, {6, 8, 4, 12, 40, 28, 66, 27}, {0, 5, 15, 0}, 0},
    {{"DETUNED", "DETUNED", "DETUNED"}, E_P600, {4, 12, 5, 12, 16, 0, 70, 100}, {0, 13, 7, 13}, 0},
    {{"VOCAL HARM", "VOCAL HARM", "VOCAL HARM"}, E_P600, {2, 46, 2, 36, 42, 18, 38, 18}, {5, 0, 14, 5}, 0},
    {{"SQ BUBBLES", "SQ BUBBLES", "SQ BUBBLES"}, E_P600, {4, 15, 4, 24, 31, 80, 82, 45}, {0, 15, 5, 15}, 0},
    {{"METAL III", "METAL III", "METAL III"}, E_P600, {2, 12, 4, 33, 17, 0, 0, 45}, {0, 13, 1, 13}, 0},
    {{"JOSEF", "JOSEF", "JOSEF"}, E_P600, {6, 5, 6, 36, 54, 0, 54, 0}, {5, 12, 15, 5}, 0},
    {{"PW MOD II", "PW MOD II", "PW MOD II"}, E_P600, {4, 12, 4, 12, 0, 26, 70, 73}, {0, 8, 10, 15}, 0},
    {{"LUCKY MAN", "LUCKY MAN", "LUCKY MAN"}, E_P600, {2, 12, 2, 12, 48, 58, 66, 63}, {8, 13, 15, 15}, 0},
    {{"SUPERPERC", "SUPERPERC", "SUPERPERC"}, E_P600, {2, 33, 4, 12, 17, 126, 78, 82}, {0, 10, 7, 0}, 0},
    {{"NOISESCRM", "NOISESCRM", "NOISESCRM"}, E_P600, {0, 12, 7, 0, 0, 116, 0, 118}, {8, 14, 15, 15}, 0},
    {{"FULL ORGAN 2", "FULL ORGAN 2", "FULL ORGAN 2"}, E_P600, {4, 12, 4, 12, 40, 28, 66, 9}, {0, 5, 15, 0}, 0},
    {{"FILT FUNK", "FILT FUNK", "FILT FUNK"}, E_P600, {2, 24, 6, 12, 0, 42, 20, 127}, {0, 14, 8, 0}, 0},
    {{"BANJO 2", "BANJO 2", "BANJO 2"}, E_P600, {4, 17, 4, 12, 32, 0, 66, 54}, {0, 8, 0, 5}, 0},
    {{"CLAV III", "CLAV III", "CLAV III"}, E_P600, {4, 12, 4, 12, 11, 0, 42, 127}, {0, 14, 0, 9}, 0},
    {{"PW MOD III", "PW MOD III", "PW MOD III"}, E_P600, {4, 24, 4, 24, 66, 0, 62, 9}, {9, 12, 15, 14}, 0},
    {{"DRUNKEN", "DRUNKEN", "DRUNKEN"}, E_P600, {4, 8, 0, 12, 48, 28, 0, 0}, {9, 15, 0, 9}, 0},
    {{"TEARS", "TEARS", "TEARS"}, E_P600, {6, 12, 7, 48, 43, 0, 28, 0}, {0, 0, 15, 5}, 0},
    {{"FIFTHS LEAD", "FIFTHS LEAD", "FIFTHS LEAD"}, E_P600, {1, 21, 1, 24, 33, 0, 64, 54}, {5, 12, 15, 12}, 0},
    {{"OOPS!", "OOPS!", "OOPS!"}, E_P600, {4, 45, 4, 0, 46, 0, 96, 36}, {0, 15, 0, 8}, 0},
    {{"ALIEN", "ALIEN", "ALIEN"}, E_P600, {0, 2, 2, 21, 34, 104, 0, 0}, {15, 0, 15, 15}, 0},
    {{"GLIGLI CLAV", "GLIGLI CLAV", "GLIGLI CLAV"}, E_P600, {4, 22, 4, 12, 127, 126, 63, 0}, {0, 15, 0, 6}, 0},
    {{"CHORUS EP", "CHORUS EP", "CHORUS EP"}, E_P600, {7, 33, 1, 34, 22, 18, 63, 31}, {0, 15, 7, 15}, 0},
    {{"PIANO 2", "PIANO 2", "PIANO 2"}, E_P600, {1, 23, 6, 34, 21, 0, 51, 125}, {0, 15, 4, 13}, 0},
    {{"TAP ME TWIC", "TAP ME TWIC", "TAP ME TWIC"}, E_P600, {5, 22, 3, 12, 21, 24, 75, 77}, {0, 15, 8, 15}, 0},
    {{"PWM PIANO", "PWM PIANO", "PWM PIANO"}, E_P600, {7, 33, 1, 34, 29, 4, 63, 64}, {0, 15, 5, 15}, 0},
    {{"VOCAL PIANO", "VOCAL PIANO", "VOCAL PIANO"}, E_P600, {3, 39, 1, 29, 0, 14, 63, 28}, {4, 15, 0, 15}, 0},
    {{"EP", "EP", "EP"}, E_P600, {2, 44, 2, 13, 34, 0, 77, 127}, {0, 15, 0, 13}, 0},
    {{"PIANORGANIS", "PIANORGANIS", "PIANORGANIS"}, E_P600, {5, 24, 2, 23, 41, 52, 85, 41}, {2, 15, 0, 10}, 0},
    {{"PLAIN PIANO", "PLAIN PIANO", "PLAIN PIANO"}, E_P600, {5, 12, 1, 26, 58, 0, 63, 67}, {0, 15, 0, 14}, 0},
    {{"PIANET", "PIANET", "PIANET"}, E_P600, {3, 18, 7, 21, 42, 6, 53, 70}, {0, 15, 8, 15}, 0},
    {{"POLY GLIDE", "POLY GLIDE", "POLY GLIDE"}, E_P600, {4, 24, 4, 24, 30, 38, 90, 58}, {2, 15, 10, 15}, 0},
    {{"SOFT POLY", "SOFT POLY", "SOFT POLY"}, E_P600, {4, 11, 4, 10, 37, 0, 63, 38}, {0, 15, 6, 15}, 0},
    {{"KOMETENMELO", "KOMETENMELO", "KOMETENMELO"}, E_P600, {4, 24, 4, 19, 24, 58, 64, 75}, {7, 15, 13, 15}, 0},
    {{"5TH SWEEP", "5TH SWEEP", "5TH SWEEP"}, E_P600, {7, 13, 3, 18, 52, 46, 63, 0}, {0, 0, 15, 2}, 0},
    {{"SLOW ATMO B", "SLOW ATMO B", "SLOW ATMO B"}, E_P600, {3, 13, 3, 20, 7, 0, 57, 75}, {4, 15, 14, 15}, 0},
    {{"FOREVER 80S", "FOREVER 80S", "FOREVER 80S"}, E_P600, {5, 12, 1, 16, 14, 0, 57, 89}, {15, 15, 9, 15}, 0},
    {{"FLY BY", "FLY BY", "FLY BY"}, E_P600, {1, 29, 1, 13, 61, 52, 64, 81}, {0, 0, 15, 15}, 0},
    {{"FALLING ASL", "FALLING ASL", "FALLING ASL"}, E_P600, {7, 23, 6, 34, 0, 30, 63, 82}, {9, 14, 10, 15}, 0},
    {{"NIGHT DRIVE", "NIGHT DRIVE", "NIGHT DRIVE"}, E_P600, {6, 31, 4, 27, 57, 118, 71, 0}, {0, 15, 9, 15}, 0},
    {{"BLADE RUNNE", "BLADE RUNNE", "BLADE RUNNE"}, E_P600, {4, 0, 4, 14, 28, 48, 63, 53}, {9, 15, 15, 14}, 0},
    {{"CENTER STAG", "CENTER STAG", "CENTER STAG"}, E_P600, {1, 13, 4, 0, 3, 78, 48, 97}, {0, 0, 15, 3}, 0},
    {{"COMMON SYNC", "COMMON SYNC", "COMMON SYNC"}, E_P600, {6, 15, 2, 17, 57, 30, 67, 78}, {0, 0, 15, 0}, 0},
    {{"DCO", "DCO", "DCO"}, E_P600, {6, 35, 2, 25, 44, 72, 82, 5}, {0, 0, 15, 0}, 0},
    {{"I TOLD YOU", "I TOLD YOU", "I TOLD YOU"}, E_P600, {1, 12, 6, 0, 42, 40, 65, 64}, {0, 7, 9, 0}, 0},
    {{"FUZZ GUITAR", "FUZZ GUITAR", "FUZZ GUITAR"}, E_P600, {4, 0, 0, 12, 49, 16, 61, 78}, {0, 15, 13, 12}, 0},
    {{"CUT 2", "CUT 2", "CUT 2"}, E_P600, {1, 12, 1, 0, 0, 64, 80, 127}, {0, 9, 15, 12}, 0},
    {{"PW PAD", "PW PAD", "PW PAD"}, E_P600, {5, 0, 1, 14, 75, 18, 63, 94}, {15, 15, 15, 15}, 0},
    {{"MOOGYS", "MOOGYS", "MOOGYS"}, E_P600, {2, 23, 2, 25, 56, 78, 82, 5}, {0, 0, 15, 0}, 0},
    {{"FUSION", "FUSION", "FUSION"}, E_P600, {1, 29, 1, 20, 0, 38, 67, 90}, {0, 15, 8, 6}, 0},
    {{"MELODY", "MELODY", "MELODY"}, E_P600, {4, 30, 0, 0, 22, 0, 0, 60}, {0, 13, 15, 13}, 0},
    {{"BREAD & BUT", "BREAD & BUT", "BREAD & BUT"}, E_P600, {1, 24, 1, 22, 15, 0, 72, 119}, {0, 15, 9, 15}, 0},
    {{"BREAD & MAR", "BREAD & MAR", "BREAD & MAR"}, E_P600, {1, 11, 1, 19, 16, 8, 48, 99}, {0, 15, 4, 15}, 0},
    {{"TROMBONE SE", "TROMBONE SE", "TROMBONE SE"}, E_P600, {2, 14, 1, 26, 0, 24, 86, 86}, {5, 15, 10, 15}, 0},
    {{"ATTACK BRAS", "ATTACK BRAS", "ATTACK BRAS"}, E_P600, {3, 12, 3, 16, 34, 2, 63, 94}, {3, 15, 15, 14}, 0},
    {{"BRIGHT BRAS", "BRIGHT BRAS", "BRIGHT BRAS"}, E_P600, {3, 11, 3, 13, 0, 24, 46, 127}, {0, 15, 9, 15}, 0},
    {{"MILD BRASS", "MILD BRASS", "MILD BRASS"}, E_P600, {1, 12, 1, 15, 8, 2, 63, 48}, {10, 15, 4, 15}, 0},
    {{"ELEGIAC BRA", "ELEGIAC BRA", "ELEGIAC BRA"}, E_P600, {1, 14, 5, 14, 0, 0, 63, 69}, {0, 10, 15, 15}, 0},
    {{"ORCH. 1", "ORCH. 1", "ORCH. 1"}, E_P600, {3, 30, 3, 17, 9, 8, 57, 86}, {4, 0, 14, 14}, 0},
    {{"ORCH. 2", "ORCH. 2", "ORCH. 2"}, E_P600, {4, 12, 4, 14, 26, 0, 96, 70}, {11, 0, 13, 15}, 0},
    {{"ORCH. 3", "ORCH. 3", "ORCH. 3"}, E_P600, {3, 36, 3, 17, 40, 8, 63, 62}, {4, 0, 14, 12}, 0},
    {{"ATTACK BASS", "ATTACK BASS", "ATTACK BASS"}, E_P600, {1, 12, 1, 0, 0, 28, 85, 127}, {0, 9, 15, 11}, 0},
    {{"BASSICALLY", "BASSICALLY", "BASSICALLY"}, E_P600, {5, 9, 2, 12, 0, 26, 73, 112}, {0, 15, 0, 15}, 0},
    {{"DOUBLE BASS", "DOUBLE BASS", "DOUBLE BASS"}, E_P600, {3, 10, 2, 7, 26, 10, 81, 62}, {2, 15, 4, 15}, 0},
    {{"FUNKEY", "FUNKEY", "FUNKEY"}, E_P600, {1, 12, 1, 0, 0, 0, 85, 112}, {0, 9, 15, 11}, 0},
    {{"YAZ BASS", "YAZ BASS", "YAZ BASS"}, E_P600, {5, 14, 6, 2, 25, 0, 63, 127}, {0, 15, 15, 3}, 0},
    {{"INCREASE BA", "INCREASE BA", "INCREASE BA"}, E_P600, {5, 0, 4, 0, 0, 10, 57, 82}, {3, 8, 7, 10}, 0},
    {{"SLAP BASS", "SLAP BASS", "SLAP BASS"}, E_P600, {6, 14, 2, 0, 6, 18, 64, 70}, {0, 7, 10, 14}, 0},
    {{"UNISON FULL", "UNISON FULL", "UNISON FULL"}, E_P600, {4, 0, 4, 0, 23, 22, 63, 63}, {0, 13, 14, 13}, 0},
    {{"DEEP SQUARE", "DEEP SQUARE", "DEEP SQUARE"}, E_P600, {4, 0, 4, 0, 0, 0, 71, 33}, {0, 15, 0, 4}, 0},
    {{"PERFORMANCE", "PERFORMANCE", "PERFORMANCE"}, E_P600, {2, 9, 5, 15, 17, 14, 83, 83}, {0, 15, 13, 5}, 0},
    {{"SPACE OBOE", "SPACE OBOE", "SPACE OBOE"}, E_P600, {3, 44, 3, 16, 11, 28, 63, 0}, {0, 15, 3, 5}, 0},
    {{"WIND ORGAN", "WIND ORGAN", "WIND ORGAN"}, E_P600, {7, 44, 3, 24, 17, 72, 71, 64}, {0, 0, 15, 0}, 0},
    {{"TOTALLY TRU", "TOTALLY TRU", "TOTALLY TRU"}, E_P600, {5, 15, 4, 21, 18, 24, 0, 93}, {0, 0, 15, 0}, 0},
    {{"MY SPINETT", "MY SPINETT", "MY SPINETT"}, E_P600, {4, 23, 2, 25, 32, 18, 45, 127}, {0, 15, 3, 9}, 0},
    {{"WOOD BLOCK", "WOOD BLOCK", "WOOD BLOCK"}, E_P600, {5, 40, 2, 26, 27, 52, 62, 31}, {4, 15, 0, 10}, 0},
    {{"CLUBORGAN 2", "CLUBORGAN 2", "CLUBORGAN 2"}, E_P600, {4, 43, 2, 12, 17, 0, 75, 63}, {0, 14, 14, 0}, 0},
    {{"CHIFFYORG 2", "CHIFFYORG 2", "CHIFFYORG 2"}, E_P600, {2, 43, 7, 12, 52, 18, 63, 100}, {0, 0, 14, 0}, 0},
    {{"HARMONICA 3", "HARMONICA 3", "HARMONICA 3"}, E_P600, {4, 40, 0, 24, 64, 12, 0, 18}, {5, 5, 9, 0}, 0},
    {{"RESO FLUTE", "RESO FLUTE", "RESO FLUTE"}, E_P600, {2, 37, 1, 20, 52, 126, 0, 0}, {0, 15, 0, 12}, 0},
    {{"CAVE", "CAVE", "CAVE"}, E_P600, {2, 48, 6, 49, 39, 124, 44, 0}, {0, 15, 14, 15}, 0},
    {{"PULSAR", "PULSAR", "PULSAR"}, E_P600, {7, 13, 3, 23, 53, 10, 63, 127}, {0, 0, 15, 15}, 0},
    {{"VOX HUMANA", "VOX HUMANA", "VOX HUMANA"}, E_P600, {1, 15, 4, 15, 95, 8, 63, 0}, {0, 0, 15, 14}, 0},
    {{"MOSKITO", "MOSKITO", "MOSKITO"}, E_P600, {4, 18, 4, 21, 25, 72, 45, 0}, {15, 15, 2, 15}, 0},
    {{"VOICE", "VOICE", "VOICE"}, E_P600, {1, 0, 4, 61, 2, 62, 0, 0}, {0, 15, 7, 11}, 0},
    {{"AW LASER HA", "AW LASER HA", "AW LASER HA"}, E_P600, {0, 0, 1, 0, 8, 104, 0, 67}, {0, 15, 0, 15}, 0},
    {{"BEYOND JUPI", "BEYOND JUPI", "BEYOND JUPI"}, E_P600, {6, 43, 4, 30, 104, 112, 69, 0}, {0, 0, 15, 0}, 0},
    {{"COMET STOPO", "COMET STOPO", "COMET STOPO"}, E_P600, {4, 0, 4, 12, 37, 88, 64, 0}, {0, 0, 15, 15}, 0},
    {{"BUBBLE BOBB", "BUBBLE BOBB", "BUBBLE BOBB"}, E_P600, {1, 19, 6, 17, 101, 12, 0, 45}, {0, 0, 15, 15}, 0},
    {{"SIMMONS TOM", "SIMMONS TOM", "SIMMONS TOM"}, E_P600, {6, 0, 4, 42, 34, 0, 49, 70}, {0, 15, 0, 15}, 0},
    {{"FIFTHS", "FIFTHS", "FIFTHS"}, E_P600, {5, 16, 6, 25, 42, 6, 49, 52}, {7, 15, 10, 15}, 0},
    {{"WAKE UP!", "WAKE UP!", "WAKE UP!"}, E_P600, {5, 23, 1, 19, 0, 40, 54, 120}, {0, 15, 5, 7}, 0},
    {{"ONE TWO THR", "ONE TWO THR", "ONE TWO THR"}, E_P600, {4, 20, 1, 24, 101, 4, 63, 34}, {0, 15, 4, 15}, 0},
    {{"PULSIFY", "PULSIFY", "PULSIFY"}, E_P600, {4, 11, 4, 14, 43, 24, 28, 57}, {0, 15, 5, 15}, 0},
    {{"PHASE", "PHASE", "PHASE"}, E_P600, {1, 12, 1, 12, 5, 14, 65, 102}, {0, 0, 15, 15}, 0},
    {{"NOISY STUFF", "NOISY STUFF", "NOISY STUFF"}, E_P600, {4, 45, 5, 15, 0, 28, 95, 81}, {0, 15, 11, 12}, 0},
    {{"HARMONIC RE", "HARMONIC RE", "HARMONIC RE"}, E_P600, {4, 27, 3, 17, 48, 20, 62, 69}, {0, 15, 10, 15}, 0},
    {{"NOISY STAB", "NOISY STAB", "NOISY STAB"}, E_P600, {5, 0, 7, 16, 0, 50, 63, 108}, {0, 15, 0, 15}, 0},
    {{"SOFT STAB", "SOFT STAB", "SOFT STAB"}, E_P600, {1, 11, 7, 12, 25, 44, 63, 121}, {0, 15, 15, 13}, 0},
    {{"CRISPY", "CRISPY", "CRISPY"}, E_P600, {2, 15, 2, 28, 14, 60, 83, 119}, {0, 15, 0, 15}, 0},
    {{"CRYSTAL", "CRYSTAL", "CRYSTAL"}, E_P600, {3, 23, 1, 49, 40, 40, 93, 54}, {0, 15, 1, 15}, 0},
    {{"SNOW BELL", "SNOW BELL", "SNOW BELL"}, E_P600, {3, 48, 2, 32, 23, 52, 63, 16}, {0, 2, 4, 15}, 0},
    {{"GLOCKENSPIE", "GLOCKENSPIE", "GLOCKENSPIE"}, E_P600, {2, 23, 2, 25, 45, 82, 86, 5}, {3, 15, 0, 15}, 0},
    {{"DEW", "DEW", "DEW"}, E_P600, {2, 41, 4, 41, 95, 40, 52, 57}, {6, 15, 13, 15}, 0},
    {{"GONG 2", "GONG 2", "GONG 2"}, E_P600, {6, 29, 5, 21, 0, 24, 66, 80}, {0, 15, 5, 15}, 0},
    {{"CHIME", "CHIME", "CHIME"}, E_P600, {6, 23, 7, 46, 0, 16, 35, 107}, {0, 15, 3, 15}, 0},
    {{"TINKERBELL", "TINKERBELL", "TINKERBELL"}, E_P600, {2, 21, 2, 25, 0, 0, 86, 119}, {3, 15, 0, 15}, 0},
    {{"HIGH BELLS", "HIGH BELLS", "HIGH BELLS"}, E_P600, {4, 54, 2, 39, 14, 18, 63, 82}, {0, 15, 1, 15}, 0},
    {{"FLUTE BELLS", "FLUTE BELLS", "FLUTE BELLS"}, E_P600, {7, 23, 2, 49, 37, 116, 46, 0}, {0, 15, 0, 15}, 0},
    {{"STEEL BARS", "STEEL BARS", "STEEL BARS"}, E_P600, {4, 15, 3, 18, 0, 16, 52, 106}, {0, 15, 2, 15}, 0},
    {{"COLD WIND", "COLD WIND", "COLD WIND"}, E_P600, {2, 19, 4, 25, 64, 38, 54, 48}, {8, 15, 5, 15}, 0},
    {{"PSYCHO CHOI", "PSYCHO CHOI", "PSYCHO CHOI"}, E_P600, {2, 25, 4, 29, 37, 124, 65, 0}, {11, 0, 11, 15}, 0},
    {{"STRINGS I", "STRINGS I", "STRINGS I"}, E_P600, {6, 12, 5, 12, 83, 0, 77, 7}, {9, 14, 15, 13}, 0},
    {{"FOGGY STRIN", "FOGGY STRIN", "FOGGY STRIN"}, E_P600, {3, 16, 3, 11, 66, 0, 63, 0}, {8, 15, 8, 15}, 0},
    {{"RETRO PAD", "RETRO PAD", "RETRO PAD"}, E_P600, {5, 18, 5, 18, 29, 12, 67, 22}, {7, 13, 13, 15}, 0},
    {{"PULSEMODI 2", "PULSEMODI 2", "PULSEMODI 2"}, E_P600, {4, 31, 4, 24, 0, 26, 69, 70}, {0, 8, 9, 15}, 0},
    {{"WOBBLY CHUR", "WOBBLY CHUR", "WOBBLY CHUR"}, E_P600, {7, 22, 6, 31, 78, 56, 0, 0}, {15, 15, 7, 15}, 0},
    {{"ROOM STRING", "ROOM STRING", "ROOM STRING"}, E_P600, {5, 24, 5, 24, 61, 0, 63, 29}, {7, 7, 15, 13}, 0},
    {{"SH PAD", "SH PAD", "SH PAD"}, E_P600, {3, 24, 5, 30, 40, 24, 74, 62}, {0, 15, 8, 15}, 0},
    {{"SHIMMER", "SHIMMER", "SHIMMER"}, E_P600, {1, 11, 7, 12, 81, 18, 63, 35}, {0, 0, 15, 15}, 0},
    {{"BASS TWO", "BASS TWO", "BASS TWO"}, E_P600, {5, 12, 5, 12, 71, 38, 0, 1}, {0, 14, 15, 5}, 0},
    {{"SAW LOFI", "SAW LOFI", "SAW LOFI"}, E_P600, {5, 12, 5, 12, 127, 0, 0, 0}, {0, 14, 15, 5}, 0},
    {{"SQUARED", "SQUARED", "SQUARED"}, E_P600, {4, 26, 4, 24, 22, 88, 0, 18}, {0, 14, 15, 5}, 0},
    {{"SUB 4", "SUB 4", "SUB 4"}, E_P600, {2, 63, 2, 12, 72, 0, 0, 75}, {0, 14, 15, 6}, 0},
    {{"TACKY 2", "TACKY 2", "TACKY 2"}, E_P600, {1, 12, 1, 12, 42, 120, 0, 23}, {0, 12, 0, 5}, 0},
    {{"INHARM STAB", "INHARM STAB", "INHARM STAB"}, E_P600, {4, 12, 4, 28, 30, 35, 61, 36}, {0, 10, 15, 5}, 0},
    {{"MAJMIN STAB", "MAJMIN STAB", "MAJMIN STAB"}, E_P600, {1, 40, 1, 12, 90, 87, 64, 112}, {0, 14, 15, 5}, 0},
    {{"DAMAGE", "DAMAGE", "DAMAGE"}, E_P600, {1, 12, 1, 12, 62, 114, 0, 12}, {0, 14, 15, 5}, 0},
    {{"EVIL SEQ", "EVIL SEQ", "EVIL SEQ"}, E_P600, {1, 0, 1, 0, 58, 120, 0, 19}, {0, 15, 0, 5}, 0},
    {{"SOFTSUIT", "SOFTSUIT", "SOFTSUIT"}, E_P600, {2, 24, 2, 56, 127, 0, 13, 0}, {4, 15, 1, 10}, 0},
    {{"BANTER", "BANTER", "BANTER"}, E_P600, {4, 24, 4, 24, 95, 34, 0, 0}, {0, 14, 15, 4}, 0},
    {{"BITTEN", "BITTEN", "BITTEN"}, E_P600, {4, 12, 1, 24, 123, 53, 64, 0}, {0, 10, 15, 5}, 0},
    {{"CRAY", "CRAY", "CRAY"}, E_P600, {1, 24, 1, 24, 42, 0, 0, 9}, {0, 14, 15, 5}, 0},
    {{"HARSH", "HARSH", "HARSH"}, E_P600, {1, 24, 4, 31, 61, 86, 50, 0}, {5, 14, 15, 4}, 0},
    {{"SMOOTHNESS", "SMOOTHNESS", "SMOOTHNESS"}, E_P600, {1, 36, 1, 36, 30, 103, 0, 0}, {0, 14, 15, 5}, 0},
    {{"SQUARE", "SQUARE", "SQUARE"}, E_P600, {4, 12, 4, 12, 3, 69, 0, 34}, {0, 9, 9, 5}, 0},
    {{"TRIPLE", "TRIPLE", "TRIPLE"}, E_P600, {4, 24, 1, 12, 27, 36, 67, 1}, {0, 14, 15, 5}, 0},
    {{"BURDEN", "BURDEN", "BURDEN"}, E_P600, {1, 12, 1, 12, 71, 120, 0, 0}, {13, 13, 15, 15}, 0},
    {{"HARM SWEEP", "HARM SWEEP", "HARM SWEEP"}, E_P600, {1, 12, 1, 12, 74, 109, 0, 34}, {0, 14, 15, 15}, 0},
    {{"NEWTON EVIL", "NEWTON EVIL", "NEWTON EVIL"}, E_P600, {1, 36, 1, 36, 41, 48, 0, 30}, {15, 14, 15, 15}, 0},
    {{"KICK TECH 1", "KICK TECH 1", "KICK TECH 1"}, E_P600, {2, 63, 2, 0, 127, 0, 0, 0}, {0, 14, 15, 6}, 0},
    {{"BITE", "BITE", "BITE"}, E_P600, {1, 24, 1, 24, 127, 0, 0, 0}, {0, 14, 15, 15}, 0},
    {{"LATE FALL", "LATE FALL", "LATE FALL"}, E_P600, {1, 24, 1, 24, 0, 57, 64, 34}, {3, 15, 15, 14}, 0},
    {{"LIGHTER", "LIGHTER", "LIGHTER"}, E_P600, {4, 36, 4, 63, 37, 54, 46, 21}, {2, 14, 15, 14}, 0},
    {{"DIRTY HOLE", "DIRTY HOLE", "DIRTY HOLE"}, E_P600, {1, 0, 4, 24, 77, 120, 64, 11}, {0, 14, 15, 5}, 0},
    {{"FAILURE", "FAILURE", "FAILURE"}, E_P600, {1, 12, 1, 12, 0, 90, 64, 18}, {0, 15, 8, 12}, 0},
    {{"FILTMOD", "FILTMOD", "FILTMOD"}, E_P600, {1, 36, 1, 36, 47, 50, 0, 0}, {0, 14, 15, 5}, 0},
    {{"JP UNISON", "JP UNISON", "JP UNISON"}, E_P600, {1, 24, 1, 24, 30, 82, 60, 21}, {0, 14, 15, 5}, 0},
    {{"ACID SEQ 1", "ACID SEQ 1", "ACID SEQ 1"}, E_P600, {1, 12, 1, 12, 19, 57, 0, 0}, {0, 14, 15, 5}, 0},
    {{"PHASE 3", "PHASE 3", "PHASE 3"}, E_P600, {4, 24, 4, 24, 62, 120, 0, 33}, {0, 8, 1, 3}, 0},
    {{"GLASS BELLS", "GLASS BELLS", "GLASS BELLS"}, E_P600, {2, 24, 4, 43, 115, 0, 13, 0}, {0, 15, 0, 15}, 0},
    {{"GONG 3", "GONG 3", "GONG 3"}, E_P600, {1, 24, 4, 33, 99, 25, 25, 51}, {0, 15, 0, 15}, 0},
    {{"SYNC SCREAM", "SYNC SCREAM", "SYNC SCREAM"}, E_P600, {1, 36, 1, 24, 117, 0, 0, 38}, {2, 12, 13, 11}, 0},
    {{"WATER DROP", "WATER DROP", "WATER DROP"}, E_P600, {1, 24, 1, 24, 47, 117, 0, 89}, {0, 11, 0, 11}, 0},
    {{"SYNTH TOM", "SYNTH TOM", "SYNTH TOM"}, E_P600, {2, 24, 1, 24, 28, 121, 0, 57}, {0, 12, 0, 11}, 0},
    {{"METAL PLATE", "METAL PLATE", "METAL PLATE"}, E_P600, {4, 24, 4, 30, 96, 64, 51, 25}, {0, 13, 0, 13}, 0},
    {{"LASER ZAP", "LASER ZAP", "LASER ZAP"}, E_P600, {1, 24, 1, 24, 113, 0, 0, 13}, {0, 10, 0, 9}, 0},
    {{"SONAR PING", "SONAR PING", "SONAR PING"}, E_P600, {1, 24, 1, 24, 79, 122, 0, 19}, {0, 15, 0, 15}, 0},
    {{"S&H BLEEPS", "S&H BLEEPS", "S&H BLEEPS"}, E_P600, {4, 24, 1, 36, 66, 102, 51, 0}, {0, 11, 13, 9}, 0},
    {{"DRONE 5THS", "DRONE 5THS", "DRONE 5THS"}, E_P600, {1, 24, 1, 31, 119, 23, 64, 19}, {15, 15, 15, 15}, 0},
    {{"SLOW SWEEP", "SLOW SWEEP", "SLOW SWEEP"}, E_P600, {4, 24, 4, 36, 43, 57, 64, 89}, {14, 15, 15, 15}, 0},
    {{"TRILL LEAD", "TRILL LEAD", "TRILL LEAD"}, E_P600, {1, 24, 4, 36, 116, 0, 38, 0}, {2, 11, 13, 9}, 0},
    {{"WOBBLE BASS", "WOBBLE BASS", "WOBBLE BASS"}, E_P600, {1, 12, 4, 12, 52, 76, 64, 0}, {0, 11, 15, 9}, 0},
    {{"HARP PLUCK", "HARP PLUCK", "HARP PLUCK"}, E_P600, {2, 24, 1, 36, 124, 19, 44, 70}, {0, 14, 0, 13}, 0},
    {{"ROBOT VOICE", "ROBOT VOICE", "ROBOT VOICE"}, E_P600, {1, 24, 2, 19, 69, 108, 13, 0}, {3, 11, 13, 9}, 0},
    {{"SIREN", "SIREN", "SIREN"}, E_P600, {1, 24, 1, 24, 119, 0, 64, 0}, {3, 11, 15, 12}, 0},
    {{"ARP PULSE", "ARP PULSE", "ARP PULSE"}, E_P600, {4, 24, 4, 36, 75, 51, 38, 57}, {0, 10, 0, 9}, 0},
    {{"CLOCK TICK", "CLOCK TICK", "CLOCK TICK"}, E_P600, {1, 24, 1, 24, 103, 119, 0, 25}, {0, 6, 0, 5}, 0},
    {{"BOWED META 2", "BOWED META 2", "BOWED META 2"}, E_P600, {2, 24, 4, 29, 93, 32, 25, 0}, {13, 15, 13, 15}, 0},
    {{"CHIME PAD", "CHIME PAD", "CHIME PAD"}, E_P600, {2, 24, 2, 48, 107, 0, 51, 0}, {12, 15, 9, 15}, 0},
    {{"UNI MONSTER", "UNI MONSTER", "UNI MONSTER"}, E_P600, {1, 12, 1, 12, 123, 8, 64, 32}, {0, 11, 15, 11}, 0},
    {{"RAVE HOOVER", "RAVE HOOVER", "RAVE HOOVER"}, E_P600, {4, 24, 1, 12, 123, 0, 64, 0}, {0, 11, 15, 11}, 0},
    {{"DIGI RAIN", "DIGI RAIN", "DIGI RAIN"}, E_P600, {2, 24, 4, 36, 119, 23, 38, 0}, {0, 9, 0, 11}, 0},
    {{"GATED PAD", "GATED PAD", "GATED PAD"}, E_P600, {1, 24, 1, 36, 79, 25, 57, 0}, {9, 15, 15, 14}, 0},
    {{"RING BASS", "RING BASS", "RING BASS"}, E_P600, {1, 12, 2, 19, 115, 14, 19, 38}, {0, 12, 11, 9}, 0},
};
/* (Gabare 0.14) each P600 program's panel past SOUND 1-2 (prj.p6: FILTER ENV ATT DEC SUS REL, PW A, PW B, B FINE,
 * SYNC, PM ENV, PM B, PM DEST, KEYB) and its LFO (TARGET, RATE, DEPTH, WAVE), by its rank (kawa_edit.c sound_preset) */
#define NP600 254u
static const int8_t P600_X[NP600][16] = {
    {0, 0, 0, 0, 51, 44, 0, 1, 0, 0, 0, 2, 0, 4, 6, 0},   /* 1 ORGAN I */
    {72, 99, 50, 65, 114, 22, 11, 1, 0, 0, 0, 2, 1, 10, 13, 1},   /* 2 CL. BRASS */
    {77, 110, 127, 84, 32, 78, 12, 0, 0, 0, 0, 1, 5, 10, 1, 1},   /* 3 STRINGS */
    {77, 118, 50, 127, 96, 32, 12, 0, 0, 0, 2, 1, 5, 9, 2, 1},   /* 4 P.GLIDE I */
    {0, 72, 50, 96, 12, 52, 51, 0, 0, 44, 2, 1, 0, 4, 6, 0},   /* 5 METALLIC I */
    {0, 0, 101, 0, 40, 55, 6, 0, 67, 0, 1, 2, 3, 10, 1, 1},   /* 6 TRI OCT REL */
    {0, 0, 0, 0, 58, 44, 0, 1, 0, 127, 2, 0, 3, 8, 2, 1},   /* 7 POWERSYNTH */
    {0, 0, 127, 115, 32, 35, 0, 0, 127, 108, 2, 1, 1, 10, 13, 1},   /* 8 MINI-LEAD */
    {77, 110, 127, 84, 43, 67, 0, 0, 0, 0, 0, 1, 5, 10, 8, 1},   /* 9 P.GLIDE II */
    {0, 127, 0, 115, 0, 43, 0, 0, 0, 60, 2, 0, 0, 4, 6, 0},   /* 10 VIDEOGAMES */
    {0, 104, 84, 0, 59, 60, 0, 0, 0, 0, 0, 1, 0, 4, 6, 0},   /* 11 ORGAN II */
    {65, 77, 93, 65, 11, 118, 8, 0, 0, 0, 0, 2, 1, 10, 13, 1},   /* 12 BRASS I */
    {49, 72, 93, 89, 24, 90, 12, 0, 0, 0, 0, 2, 5, 10, 1, 1},   /* 13 MUTED STR */
    {0, 104, 0, 72, 8, 7, 3, 0, 0, 0, 0, 0, 0, 4, 6, 0},   /* 14 CLAV I */
    {0, 89, 0, 99, 63, 64, 0, 1, 101, 0, 1, 2, 5, 10, 5, 1},   /* 15 PERC E.PNO */
    {65, 91, 110, 65, 63, 64, 0, 0, 0, 0, 0, 2, 0, 4, 6, 0},   /* 16 FLUTE */
    {0, 0, 0, 0, 7, 7, 0, 0, 0, 0, 0, 2, 0, 4, 6, 0},   /* 17 HARPSI I */
    {49, 99, 0, 49, 68, 116, 0, 1, 118, 0, 1, 2, 1, 10, 13, 1},   /* 18 SYNC I */
    {0, 84, 50, 49, 60, 66, 0, 0, 0, 0, 0, 2, 1, 10, 13, 1},   /* 19 CLUB ORGAN */
    {0, 77, 33, 65, 64, 0, 0, 0, 0, 127, 3, 2, 5, 8, 15, 1},   /* 20 SLEEP ORGS */
    {0, 0, 0, 0, 62, 60, 4, 0, 0, 0, 0, 2, 1, 10, 13, 1},   /* 21 ORG FLUTE */
    {65, 93, 59, 84, 28, 104, 12, 0, 0, 0, 0, 1, 5, 8, 8, 1},   /* 22 BRASS II */
    {0, 0, 127, 0, 24, 92, 10, 0, 0, 0, 0, 1, 5, 10, 6, 1},   /* 23 LIGHT STR */
    {0, 99, 67, 72, 20, 26, 0, 1, 0, 127, 1, 1, 0, 4, 6, 0},   /* 24 CLAV II */
    {0, 72, 0, 84, 127, 127, 23, 0, 0, 20, 1, 2, 1, 10, 13, 1},   /* 25 ICE CREAM */
    {0, 104, 25, 77, 56, 52, 0, 1, 67, 127, 1, 2, 1, 10, 13, 1},   /* 26 MUTED */
    {0, 96, 0, 77, 63, 72, 0, 1, 84, 0, 1, 2, 5, 8, 15, 1},   /* 27 SYNC II */
    {0, 89, 67, 91, 56, 102, 20, 0, 0, 0, 0, 1, 5, 9, 4, 1},   /* 28 FULL BASS */
    {72, 96, 16, 110, 4, 2, 11, 0, 0, 8, 3, 2, 0, 4, 6, 0},   /* 29 MOVIES */
    {0, 0, 0, 0, 22, 11, 0, 0, 0, 127, 2, 0, 1, 8, 13, 1},   /* 30 LEECHES */
    {0, 0, 0, 0, 51, 44, 4, 0, 0, 0, 0, 2, 5, 10, 1, 1},   /* 31 ORG CHORUS */
    {49, 77, 101, 65, 112, 68, 0, 0, 0, 86, 2, 2, 1, 10, 13, 1},   /* 32 BACH TRPT */
    {0, 0, 0, 0, 32, 78, 12, 0, 0, 0, 0, 1, 5, 10, 1, 1},   /* 33 LOW STR */
    {49, 89, 42, 89, 79, 70, 0, 1, 0, 0, 0, 2, 1, 10, 13, 1},   /* 34 HARMONICA */
    {0, 110, 0, 104, 67, 63, 7, 0, 0, 0, 0, 0, 0, 4, 6, 0},   /* 35 WURLIE */
    {0, 89, 0, 96, 76, 116, 0, 0, 0, 0, 0, 0, 1, 8, 13, 1},   /* 36 DINKITY */
    {0, 115, 110, 115, 63, 64, 0, 0, 101, 0, 0, 0, 5, 9, 13, 1},   /* 37 BUDDY */
    {0, 0, 0, 0, 99, 63, 0, 0, 0, 0, 0, 2, 5, 8, 5, 1},   /* 38 CUT BASS */
    {0, 0, 67, 99, 72, 60, 12, 0, 0, 86, 2, 2, 0, 4, 6, 0},   /* 39 ECHO-REP */
    {89, 115, 93, 127, 56, 63, 0, 1, 110, 127, 1, 1, 1, 10, 15, 2},   /* 40 SCREAMIN */
    {0, 0, 0, 0, 56, 60, 0, 0, 0, 0, 0, 2, 0, 4, 6, 0},   /* 41 CHIFFY ORG */
    {65, 77, 84, 65, 11, 118, 8, 0, 0, 0, 0, 2, 1, 10, 13, 1},   /* 42 BRASS III */
    {65, 89, 16, 0, 96, 36, 16, 0, 0, 24, 2, 2, 5, 9, 6, 1},   /* 43 ARCO STR */
    {0, 0, 0, 0, 70, 63, 0, 0, 0, 0, 0, 2, 1, 10, 13, 1},   /* 44 RUNAWAY */
    {0, 49, 0, 65, 64, 80, 0, 0, 0, 92, 1, 2, 0, 4, 6, 0},   /* 45 HONKYTONK */
    {65, 49, 127, 93, 59, 80, 0, 0, 8, 0, 1, 2, 1, 10, 13, 1},   /* 46 WHISTLE */
    {77, 110, 127, 84, 6, 6, 7, 0, 0, 0, 0, 2, 1, 10, 13, 1},   /* 47 ANGELIC */
    {0, 0, 25, 0, 96, 116, 0, 1, 101, 60, 3, 2, 1, 10, 13, 1},   /* 48 HARD LEAD */
    {0, 89, 67, 99, 46, 76, 0, 1, 0, 0, 0, 1, 0, 4, 6, 0},   /* 49 HARP */
    {96, 91, 50, 99, 63, 52, 0, 0, 0, 71, 2, 0, 0, 4, 6, 0},   /* 50 INDIGEST */
    {0, 96, 127, 0, 8, 14, 0, 1, 0, 0, 0, 1, 0, 4, 6, 0},   /* 51 DIST ORGAN */
    {84, 91, 59, 93, 110, 12, 0, 0, 0, 127, 2, 1, 1, 10, 13, 1},   /* 52 DIG BRASS */
    {0, 0, 127, 0, 100, 30, 10, 0, 0, 0, 0, 1, 5, 10, 3, 1},   /* 53 HIGH STR */
    {84, 96, 84, 127, 20, 91, 2, 0, 0, 51, 2, 2, 5, 9, 7, 1},   /* 54 PULSEMOD I */
    {0, 49, 0, 91, 18, 7, 2, 0, 0, 0, 0, 2, 1, 10, 13, 2},   /* 55 HI PLUCKY */
    {0, 127, 0, 127, 6, 96, 0, 0, 42, 127, 3, 1, 0, 4, 6, 0},   /* 56 DESC BELLS */
    {0, 77, 0, 0, 22, 51, 0, 0, 0, 0, 0, 2, 1, 10, 13, 1},   /* 57 HARPSISYN */
    {49, 65, 67, 77, 24, 92, 10, 0, 0, 0, 0, 1, 0, 4, 6, 0},   /* 58 NASAL BASS */
    {0, 77, 0, 84, 51, 60, 0, 0, 0, 0, 0, 2, 0, 4, 6, 0},   /* 59 XYLOPHONE */
    {0, 127, 0, 115, 14, 110, 0, 0, 127, 127, 3, 0, 5, 10, 15, 1},   /* 60 OBNOXIOUS */
    {0, 96, 127, 0, 4, 8, 0, 0, 0, 32, 3, 2, 0, 4, 6, 0},   /* 61 CATHEDRAL */
    {72, 96, 101, 72, 67, 42, 8, 0, 110, 84, 0, 0, 1, 10, 13, 1},   /* 62 SLOW BRASS */
    {65, 84, 42, 49, 24, 92, 20, 0, 0, 0, 0, 0, 0, 4, 6, 0},   /* 63 ARCO BASS */
    {84, 0, 0, 0, 0, 0, 0, 0, 0, 127, 2, 2, 5, 10, 1, 2},   /* 64 FROG CITY */
    {77, 0, 25, 0, 104, 83, 4, 0, 101, 127, 1, 1, 0, 4, 6, 0},   /* 65 DOG'S BARK */
    {65, 104, 50, 77, 26, 64, 0, 0, 16, 0, 1, 0, 1, 9, 15, 1},   /* 66 CAT'S MEOW */
    {49, 93, 127, 115, 0, 96, 0, 1, 118, 84, 1, 1, 5, 10, 12, 1},   /* 67 SUST SYNC */
    {0, 115, 0, 65, 108, 0, 3, 0, 0, 56, 3, 2, 5, 8, 15, 1},   /* 68 MODOR */
    {0, 0, 0, 72, 110, 6, 0, 0, 8, 0, 1, 2, 1, 10, 13, 1},   /* 69 TACK SYNTH */
    {72, 93, 33, 77, 63, 68, 0, 0, 0, 80, 3, 2, 1, 10, 13, 2},   /* 70 STEEL DRUM */
    {0, 0, 0, 0, 56, 60, 0, 0, 0, 0, 0, 2, 0, 4, 6, 0},   /* 71 ORG PERC I */
    {0, 84, 101, 91, 26, 16, 16, 0, 0, 0, 0, 2, 0, 4, 6, 0},   /* 72 B.D.L.'S */
    {72, 77, 127, 89, 15, 63, 0, 0, 8, 63, 3, 1, 1, 10, 13, 1},   /* 73 R.F.M. */
    {49, 0, 127, 96, 60, 59, 15, 0, 76, 62, 0, 2, 0, 4, 6, 0},   /* 74 HARMONIUM */
    {0, 104, 0, 96, 12, 52, 0, 0, 0, 70, 2, 1, 5, 9, 1, 1},   /* 75 METAL II */
    {72, 0, 127, 93, 70, 71, 0, 0, 8, 0, 1, 2, 1, 10, 13, 1},   /* 76 PM P.GLIDE */
    {0, 96, 0, 77, 63, 72, 0, 1, 110, 0, 1, 2, 1, 10, 13, 1},   /* 77 SYNC III */
    {65, 110, 127, 115, 8, 112, 12, 0, 0, 0, 2, 2, 1, 10, 13, 1},   /* 78 FAT OCTAVE */
    {0, 65, 33, 65, 8, 36, 2, 0, 50, 0, 0, 2, 0, 4, 6, 0},   /* 79 LO PLUCKY */
    {127, 0, 0, 0, 95, 32, 7, 0, 67, 127, 3, 2, 1, 10, 13, 2},   /* 80 SPACE RACE */
    {0, 0, 0, 0, 51, 44, 8, 1, 0, 0, 0, 2, 0, 4, 6, 0},   /* 81 ORG PERC 2 */
    {0, 96, 67, 72, 20, 14, 34, 0, 0, 127, 0, 0, 0, 4, 6, 0},   /* 82 DETUNED */
    {72, 93, 0, 72, 70, 63, 0, 1, 8, 0, 1, 2, 1, 10, 13, 1},   /* 83 VOCAL HARM */
    {99, 115, 59, 115, 31, 22, 0, 1, 127, 0, 1, 1, 5, 10, 2, 2},   /* 84 SQ BUBBLES */
    {0, 49, 50, 99, 12, 52, 51, 0, 0, 71, 2, 2, 5, 9, 15, 1},   /* 85 METAL III */
    {0, 91, 127, 110, 60, 58, 0, 1, 118, 84, 1, 2, 1, 9, 13, 1},   /* 86 JOSEF */
    {84, 104, 84, 127, 12, 7, 0, 0, 0, 71, 2, 2, 5, 10, 11, 1},   /* 87 PW MOD II */
    {0, 104, 25, 118, 59, 63, 19, 0, 0, 0, 0, 2, 1, 10, 13, 1},   /* 88 LUCKY MAN */
    {0, 0, 25, 0, 47, 78, 0, 1, 118, 88, 3, 2, 1, 10, 13, 1},   /* 89 SUPERPERC */
    {0, 115, 0, 115, 71, 110, 0, 0, 127, 127, 3, 0, 5, 9, 15, 1},   /* 90 NOISESCRM */
    {0, 0, 0, 0, 51, 44, 8, 0, 0, 0, 0, 2, 0, 4, 6, 0},   /* 91 FULL ORGAN */
    {49, 72, 67, 49, 59, 48, 0, 0, 0, 106, 2, 1, 1, 10, 13, 1},   /* 92 FILT FUNK */
    {0, 65, 0, 65, 12, 106, 0, 1, 50, 88, 2, 2, 1, 10, 13, 2},   /* 93 BANJO */
    {0, 104, 0, 96, 8, 8, 12, 0, 0, 0, 2, 2, 3, 10, 2, 1},   /* 94 CLAV III */
    {0, 72, 0, 49, 0, 0, 0, 0, 16, 0, 1, 1, 5, 10, 5, 1},   /* 95 PW MOD III */
    {72, 127, 127, 91, 8, 63, 0, 0, 16, 0, 1, 1, 1, 10, 13, 1},   /* 96 DRUNKEN */
    {0, 0, 0, 0, 39, 0, 0, 0, 76, 62, 2, 2, 1, 10, 13, 1},   /* 97 TEARS */
    {49, 77, 127, 96, 6, 8, 3, 0, 42, 0, 1, 2, 1, 10, 13, 1},   /* 98 FIFTHS LEAD */
    {0, 104, 0, 72, 10, 26, 0, 0, 0, 0, 0, 1, 0, 4, 6, 0},   /* 99 OOPS! */
    {0, 0, 0, 0, 68, 72, 0, 0, 0, 72, 2, 0, 0, 4, 6, 0},   /* 100 ALIEN */
    {0, 52, 0, 0, 108, 102, 10, 0, 0, 0, 0, 0, 5, 8, 1, 1},   /* 101 GLIGLI CLAV */
    {0, 105, 16, 109, 31, 117, 95, 0, 0, 44, 2, 2, 5, 8, 1, 3},   /* 102 CHORUS EP */
    {0, 104, 0, 107, 98, 80, 13, 0, 0, 26, 1, 0, 0, 4, 6, 0},   /* 103 PIANO 2 */
    {47, 116, 32, 106, 54, 90, 68, 0, 0, 0, 0, 1, 0, 4, 6, 0},   /* 104 TAP ME TWIC */
    {0, 48, 28, 127, 116, 111, 96, 0, 0, 33, 2, 2, 5, 10, 1, 3},   /* 105 PWM PIANO */
    {33, 95, 0, 109, 122, 127, 126, 0, 0, 76, 2, 2, 0, 4, 6, 0},   /* 106 VOCAL PIANO */
    {0, 113, 36, 117, 112, 44, 50, 0, 0, 0, 0, 1, 0, 4, 6, 0},   /* 107 EP */
    {0, 88, 44, 121, 96, 68, 54, 0, 0, 0, 0, 1, 1, 9, 13, 1},   /* 108 PIANORGANIS */
    {0, 104, 17, 94, 46, 34, 33, 0, 0, 20, 1, 1, 1, 9, 13, 1},   /* 109 PLAIN PIANO */
    {0, 122, 0, 106, 100, 44, 64, 1, 0, 113, 1, 1, 0, 4, 6, 0},   /* 110 PIANET */
    {80, 108, 69, 116, 46, 79, 79, 0, 0, 0, 0, 1, 5, 8, 7, 1},   /* 111 POLY GLIDE */
    {98, 127, 0, 125, 60, 58, 110, 0, 0, 0, 0, 1, 5, 9, 9, 1},   /* 112 SOFT POLY */
    {101, 127, 0, 127, 12, 108, 5, 0, 0, 0, 0, 0, 0, 4, 6, 0},   /* 113 KOMETENMELO */
    {0, 0, 0, 0, 127, 127, 83, 0, 0, 0, 0, 2, 5, 8, 8, 1},   /* 114 5TH SWEEP */
    {93, 110, 67, 106, 107, 104, 74, 0, 0, 23, 2, 1, 5, 8, 9, 1},   /* 115 SLOW ATMO B */
    {101, 126, 51, 118, 47, 75, 36, 0, 0, 28, 1, 0, 1, 9, 13, 1},   /* 116 FOREVER 80S */
    {59, 127, 0, 127, 64, 64, 13, 0, 0, 0, 0, 0, 1, 10, 13, 1},   /* 117 FLY BY */
    {99, 127, 59, 105, 55, 45, 66, 0, 0, 38, 1, 1, 5, 9, 5, 1},   /* 118 FALLING ASL */
    {0, 127, 0, 92, 62, 51, 17, 0, 0, 0, 0, 2, 1, 10, 13, 1},   /* 119 NIGHT DRIVE */
    {102, 127, 44, 127, 52, 77, 31, 0, 0, 22, 2, 1, 5, 8, 12, 1},   /* 120 BLADE RUNNE */
    {51, 109, 27, 30, 60, 60, 0, 0, 0, 0, 0, 2, 0, 4, 6, 0},   /* 121 CENTER STAG */
    {35, 104, 54, 127, 56, 83, 20, 1, 80, 76, 1, 0, 1, 9, 15, 1},   /* 122 COMMON SYNC */
    {31, 110, 0, 105, 23, 31, 117, 0, 1, 33, 3, 2, 1, 8, 13, 1},   /* 123 DCO */
    {0, 93, 48, 0, 38, 38, 109, 0, 0, 0, 0, 0, 0, 4, 6, 0},   /* 124 I TOLD YOU */
    {61, 108, 63, 122, 49, 68, 61, 1, 127, 0, 1, 2, 1, 10, 13, 1},   /* 125 FUZZ GUITAR */
    {0, 114, 43, 95, 110, 60, 29, 0, 0, 0, 0, 2, 0, 4, 6, 0},   /* 126 CUT */
    {102, 82, 44, 100, 58, 63, 15, 0, 0, 0, 0, 0, 1, 10, 13, 1},   /* 127 PW PAD */
    {31, 110, 0, 105, 38, 31, 25, 0, 64, 23, 3, 2, 5, 8, 1, 1},   /* 128 MOOGYS */
    {0, 114, 16, 113, 62, 61, 3, 0, 0, 0, 0, 2, 0, 4, 6, 0},   /* 129 FUSION */
    {67, 101, 67, 110, 51, 64, 0, 0, 0, 0, 0, 2, 1, 10, 13, 1},   /* 130 MELODY */
    {68, 120, 32, 115, 98, 28, 63, 0, 0, 0, 0, 1, 1, 8, 13, 1},   /* 131 BREAD & BUT */
    {59, 127, 11, 99, 54, 50, 72, 0, 0, 41, 1, 0, 1, 10, 13, 1},   /* 132 BREAD & MAR */
    {54, 116, 8, 89, 36, 75, 4, 0, 0, 18, 2, 2, 1, 9, 13, 1},   /* 133 TROMBONE SE */
    {29, 82, 20, 126, 104, 101, 40, 0, 13, 0, 1, 2, 5, 8, 4, 3},   /* 134 ATTACK BRAS */
    {94, 121, 69, 124, 44, 80, 114, 1, 0, 15, 3, 0, 1, 8, 13, 1},   /* 135 BRIGHT BRAS */
    {72, 120, 20, 109, 102, 127, 99, 0, 0, 0, 0, 2, 0, 4, 6, 0},   /* 136 MILD BRASS */
    {112, 127, 12, 127, 62, 60, 126, 0, 0, 127, 2, 0, 1, 9, 13, 1},   /* 137 ELEGIAC BRA */
    {59, 78, 61, 91, 90, 12, 61, 1, 0, 87, 3, 1, 5, 10, 9, 1},   /* 138 ORCH. 1 */
    {73, 116, 57, 101, 68, 70, 18, 0, 0, 35, 2, 1, 5, 9, 5, 1},   /* 139 ORCH. 2 */
    {60, 93, 70, 91, 90, 91, 61, 1, 0, 25, 3, 1, 1, 10, 13, 1},   /* 140 ORCH. 3 */
    {0, 97, 43, 87, 110, 60, 34, 0, 0, 0, 0, 2, 0, 4, 6, 0},   /* 141 ATTACK BASS */
    {0, 117, 0, 106, 85, 86, 35, 1, 127, 48, 1, 1, 1, 9, 15, 1},   /* 142 BASSICALLY */
    {22, 107, 38, 108, 77, 86, 20, 0, 24, 87, 1, 0, 1, 9, 13, 1},   /* 143 DOUBLE BASS */
    {0, 88, 43, 87, 110, 60, 29, 0, 0, 0, 0, 2, 0, 4, 6, 0},   /* 144 FUNKEY */
    {0, 101, 0, 86, 64, 64, 65, 0, 0, 0, 0, 0, 5, 8, 15, 1},   /* 145 YAZ BASS */
    {28, 64, 57, 78, 0, 62, 6, 0, 0, 21, 3, 2, 1, 9, 13, 3},   /* 146 INCREASE BA */
    {0, 91, 59, 64, 76, 106, 27, 1, 0, 34, 1, 2, 5, 8, 1, 2},   /* 147 SLAP BASS */
    {0, 89, 63, 91, 56, 102, 19, 0, 0, 0, 0, 1, 0, 4, 6, 0},   /* 148 UNISON FULL */
    {0, 113, 0, 39, 36, 58, 114, 0, 0, 0, 0, 2, 0, 4, 6, 0},   /* 149 DEEP SQUARE */
    {0, 104, 25, 95, 36, 75, 118, 0, 0, 18, 1, 1, 0, 4, 6, 0},   /* 150 PERFORMANCE */
    {0, 111, 7, 97, 74, 68, 76, 1, 0, 123, 2, 1, 1, 9, 13, 1},   /* 151 SPACE OBOE */
    {0, 39, 57, 119, 83, 19, 125, 1, 0, 28, 1, 1, 1, 10, 15, 1},   /* 152 WIND ORGAN */
    {49, 127, 63, 103, 44, 68, 66, 1, 0, 59, 1, 0, 1, 9, 13, 1},   /* 153 TOTALLY TRU */
    {0, 119, 22, 94, 100, 83, 19, 0, 0, 32, 1, 1, 1, 9, 13, 1},   /* 154 MY SPINETT */
    {0, 78, 21, 121, 96, 68, 10, 0, 0, 19, 1, 1, 0, 4, 6, 0},   /* 156 WOOD BLOCK */
    {0, 84, 47, 49, 60, 66, 0, 0, 0, 0, 0, 2, 1, 8, 13, 1},   /* 157 CLUBORGAN 2 */
    {0, 0, 0, 0, 56, 60, 0, 0, 0, 0, 0, 2, 0, 4, 6, 0},   /* 158 CHIFFYORG 2 */
    {49, 89, 39, 89, 79, 70, 0, 1, 0, 0, 0, 2, 1, 8, 13, 1},   /* 159 HARMONICA 2 */
    {50, 0, 0, 107, 64, 0, 120, 0, 0, 0, 0, 2, 0, 4, 6, 0},   /* 160 RESO FLUTE */
    {0, 127, 0, 127, 88, 40, 93, 0, 0, 24, 3, 2, 5, 8, 10, 1},   /* 161 CAVE */
    {0, 0, 0, 32, 127, 127, 105, 1, 0, 0, 0, 2, 5, 10, 9, 2},   /* 162 PULSAR */
    {90, 121, 0, 114, 64, 24, 16, 0, 0, 0, 0, 1, 1, 9, 15, 1},   /* 163 VOX HUMANA */
    {35, 122, 60, 127, 6, 78, 4, 1, 0, 43, 3, 2, 1, 10, 15, 4},   /* 164 MOSKITO */
    {0, 0, 0, 0, 64, 64, 65, 0, 0, 127, 2, 1, 3, 9, 1, 1},   /* 165 VOICE */
    {50, 127, 11, 126, 64, 0, 99, 0, 0, 127, 2, 2, 1, 9, 13, 2},   /* 166 AW LASER HA */
    {0, 127, 101, 104, 88, 94, 113, 0, 0, 37, 3, 1, 3, 8, 1, 1},   /* 167 BEYOND JUPI */
    {0, 0, 126, 127, 87, 88, 72, 0, 0, 127, 2, 2, 5, 8, 11, 1},   /* 168 COMET STOPO */
    {0, 0, 50, 63, 64, 10, 111, 0, 127, 0, 1, 0, 1, 10, 15, 2},   /* 169 BUBBLE BOBB */
    {0, 104, 0, 118, 96, 109, 81, 0, 40, 52, 1, 1, 1, 10, 15, 4},   /* 170 SIMMONS TOM */
    {0, 95, 77, 121, 108, 112, 104, 0, 0, 24, 1, 1, 1, 8, 13, 1},   /* 171 FIFTHS */
    {61, 98, 65, 108, 33, 63, 5, 0, 0, 36, 3, 0, 5, 8, 11, 1},   /* 172 WAKE UP! */
    {0, 120, 30, 127, 96, 50, 125, 0, 0, 0, 1, 0, 1, 9, 15, 2},   /* 173 ONE TWO THR */
    {0, 114, 45, 127, 50, 86, 12, 1, 0, 42, 1, 1, 1, 9, 15, 2},   /* 174 PULSIFY */
    {64, 113, 11, 127, 60, 60, 39, 0, 0, 11, 1, 2, 1, 9, 13, 1},   /* 175 PHASE */
    {0, 112, 71, 127, 112, 79, 36, 1, 0, 0, 0, 2, 1, 10, 15, 4},   /* 176 NOISY STUFF */
    {0, 122, 82, 127, 84, 10, 37, 0, 0, 0, 1, 0, 0, 4, 6, 0},   /* 177 HARMONIC RE */
    {0, 96, 0, 93, 14, 76, 13, 0, 0, 46, 2, 0, 3, 9, 1, 4},   /* 178 NOISY STAB */
    {0, 101, 0, 85, 61, 60, 60, 0, 0, 24, 1, 0, 0, 4, 6, 0},   /* 179 SOFT STAB */
    {0, 110, 0, 110, 35, 17, 24, 0, 0, 54, 3, 1, 0, 4, 6, 0},   /* 180 CRISPY */
    {0, 127, 9, 127, 64, 114, 89, 0, 0, 48, 1, 1, 0, 4, 6, 0},   /* 181 CRYSTAL */
    {0, 48, 106, 127, 74, 86, 110, 0, 0, 50, 2, 2, 5, 8, 1, 1},   /* 182 SNOW BELL */
    {31, 110, 0, 105, 38, 31, 25, 0, 64, 23, 3, 2, 1, 9, 13, 1},   /* 183 GLOCKENSPIE */
    {56, 127, 6, 119, 56, 73, 55, 0, 0, 22, 1, 0, 5, 8, 3, 1},   /* 184 DEW */
    {0, 127, 17, 119, 44, 77, 11, 0, 0, 127, 1, 1, 0, 4, 6, 0},   /* 185 GONG */
    {0, 116, 54, 125, 96, 74, 49, 0, 0, 22, 3, 1, 1, 10, 13, 1},   /* 186 CHIME */
    {31, 113, 0, 110, 38, 31, 96, 0, 127, 100, 1, 2, 1, 9, 13, 1},   /* 187 TINKERBELL */
    {0, 110, 6, 112, 100, 31, 63, 0, 127, 39, 1, 2, 1, 9, 13, 1},   /* 188 HIGH BELLS */
    {0, 0, 0, 107, 88, 80, 4, 0, 0, 38, 3, 2, 1, 9, 13, 1},   /* 189 FLUTE BELLS */
    {0, 115, 16, 113, 32, 74, 86, 1, 120, 40, 1, 2, 1, 8, 15, 1},   /* 190 STEEL BARS */
    {48, 127, 0, 124, 77, 67, 92, 0, 0, 127, 1, 0, 1, 9, 13, 1},   /* 191 COLD WIND */
    {0, 0, 63, 127, 80, 97, 50, 0, 0, 0, 0, 2, 1, 9, 15, 1},   /* 192 PSYCHO CHOI */
    {64, 112, 8, 107, 45, 25, 86, 0, 0, 0, 0, 1, 5, 10, 3, 1},   /* 193 STRINGS I */
    {0, 0, 0, 87, 108, 104, 105, 0, 0, 0, 0, 1, 0, 4, 6, 0},   /* 194 FOGGY STRIN */
    {41, 23, 110, 86, 16, 15, 117, 0, 0, 35, 2, 1, 5, 9, 13, 1},   /* 195 RETRO PAD */
    {78, 96, 79, 127, 20, 91, 0, 0, 0, 51, 2, 2, 3, 9, 1, 0},   /* 196 PULSEMODI 2 */
    {107, 115, 57, 124, 88, 55, 20, 1, 0, 92, 1, 2, 1, 9, 13, 1},   /* 197 WOBBLY CHUR */
    {24, 0, 121, 65, 22, 0, 33, 0, 0, 0, 0, 1, 0, 4, 6, 0},   /* 198 ROOM STRING */
    {68, 120, 100, 115, 98, 28, 73, 0, 0, 19, 1, 0, 3, 9, 10, 4},   /* 199 SH PAD */
    {0, 107, 0, 120, 61, 60, 60, 0, 0, 24, 1, 0, 0, 4, 6, 0},   /* 200 SHIMMER */
    {0, 99, 0, 76, 38, 38, 0, 0, 0, 0, 0, 2, 0, 4, 6, 0},   /* 201 BASS TWO */
    {0, 76, 0, 76, 55, 55, 0, 0, 0, 0, 0, 2, 0, 4, 6, 0},   /* 202 SAW LOFI */
    {21, 87, 6, 76, 49, 49, 0, 1, 0, 0, 0, 1, 0, 4, 6, 0},   /* 203 SQUARED */
    {0, 78, 0, 76, 14, 14, 0, 1, 0, 0, 0, 0, 0, 4, 6, 0},   /* 204 SUB 4 */
    {0, 61, 0, 76, 59, 59, 0, 0, 0, 0, 0, 2, 0, 4, 6, 0},   /* 205 TACKY 2 */
    {0, 75, 0, 76, 63, 41, 37, 0, 0, 0, 0, 0, 0, 4, 6, 0},   /* 206 INHARM STAB */
    {56, 38, 0, 76, 64, 64, 0, 1, 0, 0, 0, 1, 0, 4, 6, 0},   /* 207 MAJMIN STAB */
    {80, 117, 0, 76, 64, 64, 0, 0, 0, 0, 0, 1, 0, 4, 6, 0},   /* 208 DAMAGE */
    {0, 32, 0, 76, 64, 64, 0, 0, 0, 0, 0, 2, 0, 4, 6, 0},   /* 209 EVIL SEQ */
    {0, 64, 0, 101, 120, 120, 12, 0, 0, 0, 0, 0, 0, 4, 6, 0},   /* 210 SOFTSUIT */
    {0, 76, 0, 76, 50, 50, 0, 0, 0, 0, 0, 2, 0, 4, 6, 0},   /* 211 BANTER */
    {0, 76, 0, 76, 42, 64, 14, 0, 0, 0, 0, 0, 0, 4, 6, 0},   /* 212 BITTEN */
    {0, 99, 0, 76, 59, 59, 0, 0, 0, 0, 0, 0, 0, 4, 6, 0},   /* 213 CRAY */
    {0, 76, 0, 76, 64, 47, 7, 0, 0, 0, 0, 1, 0, 4, 6, 0},   /* 214 HARSH */
    {0, 76, 0, 76, 57, 57, 0, 0, 0, 0, 0, 2, 0, 4, 6, 0},   /* 215 SMOOTHNESS */
    {0, 79, 0, 76, 63, 63, 0, 0, 0, 0, 0, 1, 0, 4, 6, 0},   /* 216 SQUARE */
    {63, 103, 0, 82, 61, 64, 0, 0, 0, 0, 0, 1, 0, 4, 6, 0},   /* 217 TRIPLE */
    {87, 76, 0, 76, 64, 64, 0, 0, 0, 0, 0, 2, 0, 4, 6, 0},   /* 218 BURDEN */
    {0, 118, 0, 114, 64, 64, 0, 0, 0, 0, 0, 2, 0, 4, 6, 0},   /* 219 HARM SWEEP */
    {109, 125, 0, 122, 72, 72, 0, 0, 0, 0, 0, 0, 0, 4, 6, 0},   /* 220 NEWTON EVIL */
    {0, 76, 0, 57, 14, 14, 0, 1, 0, 0, 0, 0, 0, 4, 6, 0},   /* 221 KICK TECH 1 */
    {0, 76, 0, 76, 64, 64, 0, 0, 0, 0, 0, 0, 0, 4, 6, 0},   /* 222 BITE */
    {0, 115, 0, 111, 64, 64, 0, 0, 0, 0, 0, 2, 0, 4, 6, 0},   /* 223 LATE FALL */
    {0, 95, 0, 127, 46, 35, 0, 0, 0, 0, 0, 0, 0, 4, 6, 0},   /* 224 LIGHTER */
    {98, 108, 0, 76, 56, 64, 0, 0, 0, 0, 0, 2, 0, 4, 6, 0},   /* 225 DIRTY HOLE */
    {0, 117, 0, 89, 64, 64, 19, 0, 0, 0, 0, 0, 0, 4, 6, 0},   /* 226 FAILURE */
    {0, 76, 0, 76, 64, 64, 0, 0, 0, 0, 0, 0, 0, 4, 6, 0},   /* 227 FILTMOD */
    {0, 55, 0, 76, 64, 64, 0, 0, 0, 0, 0, 1, 0, 4, 6, 0},   /* 228 JP UNISON */
    {0, 76, 0, 76, 64, 64, 0, 0, 0, 0, 0, 0, 0, 4, 6, 0},   /* 229 ACID SEQ 1 */
    {0, 43, 0, 76, 48, 48, 0, 0, 0, 0, 0, 1, 0, 4, 6, 0},   /* 230 PHASE 3 */
    {0, 79, 0, 79, 64, 64, 40, 0, 0, 70, 1, 2, 0, 4, 6, 0},   /* 231 GLASS BELLS */
    {0, 114, 0, 114, 64, 64, 30, 0, 38, 110, 1, 2, 0, 4, 6, 0},   /* 232 GONG 2 */
    {22, 94, 25, 83, 64, 64, 0, 1, 102, 0, 1, 2, 0, 4, 6, 0},   /* 233 SYNC SCREAM */
    {0, 66, 0, 66, 64, 64, 0, 0, 0, 0, 0, 2, 0, 4, 6, 0},   /* 234 WATER DROP */
    {0, 76, 0, 76, 64, 64, 0, 0, 0, 0, 0, 2, 0, 4, 6, 0},   /* 235 SYNTH TOM */
    {0, 79, 0, 79, 38, 89, 30, 0, 0, 76, 3, 2, 0, 4, 6, 0},   /* 236 METAL PLATE */
    {0, 73, 0, 73, 64, 64, 0, 0, 127, 0, 1, 2, 0, 4, 6, 0},   /* 237 LASER ZAP */
    {0, 56, 0, 56, 64, 64, 0, 0, 0, 0, 0, 2, 1, 8, 15, 0},   /* 238 SONAR PING */
    {0, 79, 0, 79, 64, 64, 0, 0, 0, 0, 0, 2, 3, 10, 15, 4},   /* 239 S&H BLEEPS */
    {117, 117, 76, 117, 64, 64, 10, 0, 0, 0, 0, 2, 5, 8, 7, 1},   /* 240 DRONE 5THS */
    {114, 120, 38, 117, 32, 51, 0, 0, 0, 0, 0, 2, 5, 8, 10, 1},   /* 241 SLOW SWEEP */
    {0, 79, 0, 79, 64, 64, 0, 0, 0, 0, 0, 2, 1, 10, 15, 2},   /* 242 TRILL LEAD */
    {0, 79, 0, 79, 64, 64, 0, 0, 0, 0, 0, 2, 3, 9, 12, 1},   /* 243 WOBBLE BASS */
    {0, 81, 0, 83, 64, 64, 0, 0, 0, 0, 0, 2, 0, 4, 6, 0},   /* 244 HARP PLUCK */
    {0, 79, 0, 79, 64, 64, 20, 0, 0, 70, 2, 2, 0, 4, 6, 0},   /* 245 ROBOT VOICE */
    {0, 79, 0, 79, 64, 64, 15, 0, 0, 0, 0, 2, 1, 8, 15, 1},   /* 246 SIREN */
    {0, 69, 0, 69, 23, 38, 0, 0, 0, 0, 0, 2, 0, 4, 6, 0},   /* 247 ARP PULSE */
    {0, 47, 0, 47, 64, 64, 0, 0, 0, 0, 0, 2, 0, 4, 6, 0},   /* 248 CLOCK TICK */
    {0, 79, 0, 79, 64, 64, 45, 0, 0, 57, 1, 2, 1, 10, 15, 0},   /* 249 BOWED METAL */
    {0, 79, 0, 79, 64, 64, 25, 0, 0, 44, 1, 2, 0, 4, 6, 0},   /* 250 CHIME PAD */
    {0, 86, 38, 79, 64, 64, 15, 0, 0, 0, 0, 2, 0, 4, 6, 0},   /* 251 UNI MONSTER */
    {0, 88, 0, 88, 15, 64, 0, 0, 32, 0, 1, 2, 5, 10, 12, 1},   /* 252 RAVE HOOVER */
    {0, 79, 0, 79, 64, 64, 0, 0, 0, 0, 0, 2, 1, 10, 15, 4},   /* 253 DIGI RAIN */
    {0, 79, 0, 79, 64, 64, 8, 0, 0, 0, 0, 2, 0, 4, 6, 0},   /* 254 GATED PAD */
    {0, 79, 13, 73, 64, 64, 10, 0, 0, 51, 1, 2, 0, 4, 6, 0},   /* 255 RING BASS */
};
typedef char p600_x_all[sizeof P600_X / sizeof P600_X[0] == NP600 ? 1 : -1];
#define KIT_DEMO 6                              /* the demo's kit (its first knob): SNES */
#define NPRESET ((uint16_t)(sizeof(PRESETS) / sizeof(PRESETS[0])))   /* ((Gabare 0.12) past 255: a song keeps a rank (kawa_edit.c) */
/* each track's sound on a new project (an index in PRESETS) */
static const uint8_t TRK_ENGINE0[NTRK] = {E_PULSE, E_FM, E_WAVE, E_NOISE, E_KIT, E_KIT};   /* ((Gabare 0.9) 6: percussion) */   /* a new project: lead, */
static const int8_t TRK_S0[NTRK] = {1, 0, 0, 0, 0, 0};   /* FM, bass, hats, kit, break (each its engine's sound with this */
                                                          /* first knob: LEAD 25, TINE EP, NES BASS, HI-HAT, ACOUSTIC, SOLEIL) */

/* ---- notes */
static const char *const NOTE_NAME[12] = {"C-", "C#", "D-", "D#", "E-", "F-", "F#", "G-", "G#", "A-", "A#", "B-"};
#define NOTE_NONE 0u
#define NOTE_OFF 255u
#define KEY0 53u                                /* key 0 = F3 */
static int is_black(uint32_t note) { return (0x54Au >> (note % 12u)) & 1u; }
static int8_t WHITE_OF_KEY[27], BLACK_OF_KEY[27];    /* key -> its index among the white / black keys, or -1 */
static uint8_t KEY_OF_WHITE[16], KEY_OF_BLACK[11];
static void keys_init(void)
{
    uint32_t k, w = 0, b = 0;
    for (k = 0; k < 27u; k++) {
        WHITE_OF_KEY[k] = BLACK_OF_KEY[k] = -1;
        if (is_black(KEY0 + k)) { BLACK_OF_KEY[k] = (int8_t)b; KEY_OF_BLACK[b++] = (uint8_t)k; }
        else { WHITE_OF_KEY[k] = (int8_t)w; KEY_OF_WHITE[w++] = (uint8_t)k; }
    }
}

/* ---- the cell tricks (FX column): a type and a value */
enum { FX_NONE, FX_ARP, FX_GLIDE, FX_VIB, FX_ROLL, FX_BEND, FX_CHANCE, FX_DELAY, FX_CUT, FX_REV, FX_PITCH, FX_SHAPE,
       FX_CRUSH, FX_VSL, FX_PAN, FX_OFS, FX_HOP, FX_END, FX_CHORD, FX_N };   /* (HOP and END: the sequencer's, format 5;
                                                                                * (Gabare) CHORD: ACC, 0.6) */
typedef struct {
    const char *tag[LANG_N];                    /* three letters */
    uint8_t icon;
    int8_t lo, hi, def;
} fxdesc_t;
static const fxdesc_t FXD[FX_N] = {
    {{"---", "---", "---"}, ICO_ERASE, 0, 0, 0},
    {{"ARP", "ARP", "ARP"}, ICO_ARP, 0, 13, 1},             /* arpeggio */
    {{"GLI", "GLI", "GLI"}, ICO_GLIDE, 1, 15, 6},           /* glide */
    {{"VIB", "VIB", "VIB"}, ICO_VIB, 1, 15, 5},             /* vibrato */
    {{"ROL", "ROL", "RED"}, ICO_ROLL, 0, 8, 2},             /* roll (redoble) */
    {{"BND", "BND", "BND"}, ICO_BEND, -15, 15, -6},         /* bend */
    {{"CHN", "CHN", "AZR"}, ICO_DICE, 1, 9, 5},             /* chance (azar) */
    {{"RET", "DLY", "RET"}, ICO_CLOCK, 1, 23, 12},          /* delay (retard, retraso) */
    {{"CUT", "CUT", "CRT"}, ICO_CUT, 1, 23, 12},            /* cut (coupe, corte) */
    {{"ENV", "REV", "REV"}, ICO_REV, 0, 0, 0},              /* reverse (envers, reves) */
    {{"HAU", "PIT", "ALT"}, ICO_SHARP, -12, 12, 12},        /* pitch (hauteur, altura) */
    {{"FOR", "SHP", "FOR"}, ICO_SHAPE, 0, 7, 0},            /* shape (forme, forma) */
    {{"ECR", "CRU", "TRI"}, ICO_CRUSH, 1, 7, 4},            /* crush (ecrase, tritura) */
    {{"VOL", "VSL", "VOL"}, ICO_VOL, -15, 15, -4},          /* volume slide over the row (an empty cell: the note playing) */
    {{"PAN", "PAN", "PAN"}, ICO_MIRROR, -7, 7, -5},         /* this note's pan */
    {{"DEP", "OFS", "INI"}, ICO_RIGHT, 0, 15, 8},           /* SAMPLE: start further in (n / 16 of the slice; depart, inicio) */
    {{"SAU", "HOP", "SAL"}, ICO_LOOP, 0, 31, 0},            /* after this row, row n + 1 (saut, salto) */
    {{"FIN", "END", "FIN"}, ICO_STOP, 0, 0, 0},             /* the pattern ends after this row */
    {{"ACC", "CHD", "ACO"}, ICO_UNI, 0, 13, 0},             /* (Gabare) a chord, its notes together (CHORDS; accord, acorde) */
};
/* the tricks of a table's steps (TABLE): each acts on the note playing when its step comes */
enum { TB_NONE, TB_HIT, TB_CUT, TB_VIB, TB_BEND, TB_SHAPE, TB_CRUSH, TB_VSL, TB_PAN, TB_HOP, TB_N };
static const fxdesc_t TBD[TB_N] = {
    {{"---", "---", "---"}, ICO_ERASE, 0, 0, 0},
    {{"FRP", "HIT", "GOL"}, ICO_AGAIN, 0, 0, 0},            /* the note again (frappe, golpe), its step's pitch */
    {{"CUT", "CUT", "CRT"}, ICO_CUT, 0, 0, 0},              /* the note stops */
    {{"VIB", "VIB", "VIB"}, ICO_VIB, 0, 15, 5},             /* vibrato from here (0: none) */
    {{"BND", "BND", "BND"}, ICO_BEND, -15, 15, -6},         /* the pitch bends from here (0: no more) */
    {{"FOR", "SHP", "FOR"}, ICO_SHAPE, 0, 7, 0},            /* the wave's shape */
    {{"ECR", "CRU", "TRI"}, ICO_CRUSH, 0, 7, 4},            /* crush (0: none) */
    {{"VOL", "VSL", "VOL"}, ICO_VOL, -15, 15, -4},          /* the volume slides (0: it stops) */
    {{"PAN", "PAN", "PAN"}, ICO_MIRROR, -7, 7, -5},         /* the note's pan */
    {{"SAU", "HOP", "SAL"}, ICO_LOOP, 0, 15, 0},            /* to step n + 1 (after this one plays its time) */
};
static const uint8_t GROOVE_PRESET[6][17] = {   /* the groove's presets (GROOVE, KNOB 3): length, then the ticks */
    {2, 6, 6}, {2, 7, 5}, {2, 8, 4}, {3, 4, 4, 4}, {4, 7, 5, 6, 6}, {4, 9, 3, 8, 4}};
static const char *const GROOVE_NAMES[LANG_N][6] = {
    {"DROIT", "SWING 58", "SWING 67", "TRIOLET", "DECALE", "SHUFFLE"},
    {"STRAIGHT", "SWING 58", "SWING 67", "TRIPLET", "LAZY", "SHUFFLE"},
    {"RECTO", "SWING 58", "SWING 67", "TRESILLO", "PEREZOSO", "SHUFFLE"}};
static const uint8_t ROLL_N[9] = {2, 3, 4, 6, 8, 12, 16, 24, 32};
typedef struct {
    const char *name[LANG_N];
    int8_t n, off[4];
} chord_t;
static const chord_t CHORDS[14] = {
    {{"MAJ", "MAJ", "MAY"}, 3, {0, 4, 7, 0}}, {{"MIN", "MIN", "MEN"}, 3, {0, 3, 7, 0}}, {{"OCT", "OCT", "OCT"}, 2, {0, 12, 0, 0}},
    {{"5TE", "5TH", "5TA"}, 2, {0, 7, 0, 0}}, {{"SUS", "SUS", "SUS"}, 3, {0, 5, 7, 0}}, {{"7", "7", "7"}, 4, {0, 4, 7, 10}},
    {{"MA7", "MA7", "MA7"}, 4, {0, 4, 7, 11}}, {{"MI7", "MI7", "ME7"}, 4, {0, 3, 7, 10}}, {{"DIM", "DIM", "DIS"}, 3, {0, 3, 6, 0}},
    {{"AUG", "AUG", "AUM"}, 3, {0, 4, 8, 0}}, {{"2OC", "2OC", "2OC"}, 3, {0, 12, 24, 0}}, {{"AD9", "AD9", "AD9"}, 4, {0, 4, 7, 14}},
    {{"TRI", "TRL", "TRI"}, 2, {0, 1, 0, 0}}, {{"BAS", "LOW", "BAJ"}, 2, {0, -12, 0, 0}},
};
/* (Gabare) ACC (FX_CHORD): a chord's notes played together on one track, sharing its envelope, volume and effect
 * (kawa_snd.c track_chunk, kawa_sk.c). CHORD_CUSTOM: a chord a computer gives (chord_custom, kawa_bridge.c). The sum of
 * n notes is brought down by 1/sqrt(n) */
#define CHORD_MAX 4u
#define CHORD_CUSTOM 127
static const int32_t CHORD_GAIN[CHORD_MAX] = {32767, 23170, 18919, 16384};

/* ---- scales (bit n: semitone n above the root) */
typedef struct {
    const char *name[LANG_N];
    uint16_t mask;
} scale_t;
static const scale_t SCALES[12] = {
    {{"CHROMA", "CHROMATIC", "CROMATICA"}, 0xFFF}, {{"MAJEUR", "MAJOR", "MAYOR"}, 0xAB5},
    {{"MINEUR", "MINOR", "MENOR"}, 0x5AD}, {{"PENTA", "PENTA", "PENTA"}, 0x295},
    {{"PENTA MIN", "PENTA MIN", "PENTA MEN"}, 0x4A9}, {{"BLUES", "BLUES", "BLUES"}, 0x4E9},
    {{"DORIEN", "DORIAN", "DORICA"}, 0x6AD}, {{"PHRYGIEN", "PHRYGIAN", "FRIGIA"}, 0x5AB},
    {{"HARMONIQ", "HARMONIC", "ARMONICA"}, 0x9AD}, {{"JAPON", "JAPANESE", "JAPONESA"}, 0x1A3},
    {{"ARABE", "ARABIC", "ARABE"}, 0x9B3}, {{"PAR TONS", "WHOLE TONE", "TONOS"}, 0x555},
};

/* ---- live effects: hold FX (or tap it to keep the page open), then the white keys. Two banks of 16:
 * ids 0..31 (bit id of a mask); the LIVE lane of a pattern stores id + 1 (0: none). They play on the
 * master or on one track (FX page, KNOB 4: TARGET) */
enum { LF_LOOP16, LF_LOOP12, LF_LOOP32, LF_LOOP64, LF_UNI, LF_UNILO, LF_OCTUP, LF_OCTDN,
       LF_STUT4, LF_STUT3, LF_SCR, LF_SCRF, LF_TRIP, LF_AGAIN, LF_REV, LF_ROLLUP,
       LF_CRUSH, LF_DECIM, LF_LPF, LF_HPF, LF_TAPE, LF_DIVE, LF_GATE16, LF_GATE32,
       LF_FREEZE, LF_RING, LF_ECHO, LF_DIST, LF_WOB, LF_VINYL, LF_NOMEL, LF_NOBEAT, LF_N };
typedef struct {
    const char *name[LANG_N], *sub[LANG_N];
    uint8_t icon;
} lfx_t;
static const lfx_t LFX[LF_N] = {
    {{"BOUCLE", "LOOP", "BUCLE"}, {"1/16", "1/16", "1/16"}, ICO_LOOP},
    {{"BOUCLE", "LOOP", "BUCLE"}, {"1/12", "1/12", "1/12"}, ICO_LOOP},
    {{"BOUCLE", "LOOP", "BUCLE"}, {"1/32", "1/32", "1/32"}, ICO_LOOP},
    {{"BOUCLE", "LOOP", "BUCLE"}, {"1/64", "1/64", "1/64"}, ICO_LOOP},
    {{"UNISSON", "UNISON", "UNISONO"}, {"", "", ""}, ICO_UNI},
    {{"UNISSON", "UNISON", "UNISONO"}, {"BAS", "LOW", "GRAVE"}, ICO_UNI},
    {{"OCTAVE", "OCTAVE", "OCTAVA"}, {"+1", "+1", "+1"}, ICO_UP},
    {{"OCTAVE", "OCTAVE", "OCTAVA"}, {"-1", "-1", "-1"}, ICO_DOWN},
    {{"BEGAIE", "STUTTER", "TARTAMU"}, {"X4", "X4", "X4"}, ICO_STUT},
    {{"BEGAIE", "STUTTER", "TARTAMU"}, {"X3", "X3", "X3"}, ICO_STUT},
    {{"SCRATCH", "SCRATCH", "SCRATCH"}, {"", "", ""}, ICO_DISC},
    {{"SCRATCH", "SCRATCH", "SCRATCH"}, {"VITE", "FAST", "RAPIDO"}, ICO_DISC},
    {{"6/8", "6/8", "6/8"}, {"TRIOLET", "TRIPLET", "SWING"}, ICO_TRI3},
    {{"RELANCE", "RETRIG", "REPITE"}, {"1 TEMPS", "1 BEAT", "1 PULSO"}, ICO_AGAIN},
    {{"ENVERS", "REVERSE", "REVES"}, {"", "", ""}, ICO_REV},
    {{"ROULEAU", "BUILDUP", "REDOBLE"}, {"ACCEL", "ROLL", "ACELERA"}, ICO_ACCEL},
    {{"ECRASE", "CRUSH", "TRITURA"}, {"4 BITS", "4 BITS", "4 BITS"}, ICO_CRUSH},
    {{"DECIME", "LO-FI", "DIEZMA"}, {"", "RATE", ""}, ICO_PIXEL},
    {{"FILTRE", "LOWPASS", "FILTRO"}, {"BAS", "SWEEP", "GRAVES"}, ICO_LPF},
    {{"FILTRE", "HIPASS", "FILTRO"}, {"HAUT", "SWEEP", "AGUDOS"}, ICO_HPF},
    {{"STOP", "TAPE", "CINTA"}, {"K7", "STOP", "PARADA"}, ICO_TAPE},
    {{"PLONGEE", "DIVE", "PICADO"}, {"", "", ""}, ICO_DIVE},
    {{"HACHE", "GATE", "GATE"}, {"1/16", "1/16", "1/16"}, ICO_GATE},
    {{"HACHE", "GATE", "GATE"}, {"1/32", "1/32", "1/32"}, ICO_GATE},
    {{"GEL", "FREEZE", "CONGELA"}, {"", "", ""}, ICO_SNOW},
    {{"ANNEAU", "RING", "ANILLO"}, {"", "", ""}, ICO_RING},
    {{"ECHO", "ECHO", "ECO"}, {"", "", ""}, ICO_ECHO},
    {{"DISTO", "DISTORT", "DISTOR"}, {"", "", ""}, ICO_DIST},
    {{"WOBBLE", "WOBBLE", "WOBBLE"}, {"", "", ""}, ICO_WOB},
    {{"VINYLE", "VINYL", "VINILO"}, {"", "", ""}, ICO_DISC},
    {{"SANS", "NO", "SIN"}, {"MELO", "MELODY", "MELODIA"}, ICO_NOMEL},
    {{"SANS", "NO", "SIN"}, {"BEAT", "BEAT", "RITMO"}, ICO_NOBEAT},
};
static const char *const LBANK_NAMES[LANG_N][4] = {{"POCHE", "CASSE", "DETRUIT", "BEAT"}, {"POCKET", "WRECK", "DESTROY", "BEAT"},
                                                   {"BOLSA", "ROTO", "DESTRUYE", "BEAT"}};   /* (DESTROY, BEAT: K-GLITCH's, kawa_kg.c) */
#define LBANK_NAME LBANK_NAMES[lang]
static const uint16_t LBANK_COL[4] = {RGB(255, 120, 200), RGB(255, 110, 70), RGB(255, 70, 90), RGB(90, 200, 255)};
#define NLBANK 4u

/* ---- the magic tools: tap LFO (MAGIE), then a white key; one undo each (SAVE held) */
enum { MG_CHOP, MG_BEAT, MG_MELO, MG_BASS, MG_ARP, MG_EUCL, MG_VARY, MG_ROLLS, MG_NUANCE, MG_DOUBLE, MG_SHIFT,
       MG_CLONE, MG_TRANSP, MG_COPY, MG_PASTE, MG_CLEAR, MG_N };
static const lfx_t MAGIC[MG_N] = {
    {{"HACHOIR", "CHOPPER", "PICADOR"}, {"TEMPS", "BEATS", "TIEMPOS"}, ICO_KNIFE},   /* ((Gabare 0.9) the beats shuffled) */
    {{"BEAT", "BEAT", "RITMO"}, {"HASARD", "RANDOM", "AZAR"}, ICO_KIT},
    {{"MELODIE", "MELODY", "MELODIA"}, {"GAMME", "SCALE", "ESCALA"}, ICO_NOTE},
    {{"BASSE", "BASS", "BAJO"}, {"GAMME", "SCALE", "ESCALA"}, ICO_BASS},
    {{"ARPEGE", "ARP", "ARPEGIO"}, {"ACCORDS", "CHORDS", "ACORDES"}, ICO_ARP},
    {{"EUCLIDE", "EUCLID", "EUCLIDE"}, {"N COUPS", "N HITS", "GOLPES"}, ICO_EUCL},
    {{"VARIER", "VARY", "VARIAR"}, {"UN PEU", "A BIT", "UN POCO"}, ICO_DICE},
    {{"ROULES", "ROLLS", "REDOBLE"}, {"FINS", "ENDS", "FINAL"}, ICO_ROLL},
    {{"NUANCES", "ACCENTS", "MATICES"}, {"VOLUMES", "VOLUMES", "VOLUMEN"}, ICO_VOL},
    {{"DOUBLER", "DOUBLE", "DUPLICA"}, {"X2", "X2", "X2"}, ICO_X2},
    {{"DECALER", "SHIFT", "MOVER"}, {"1 PAS", "1 STEP", "1 PASO"}, ICO_RIGHT},
    {{"CLONER", "CLONE", "CLONAR"}, {"MOTIF", "PATTERN", "PATRON"}, ICO_CLONE},
    {{"TRANSPO", "TRANSP", "TRANSP"}, {"+1 NOTE", "+1 NOTE", "+1 NOTA"}, ICO_UPDN},
    {{"COPIER", "COPY", "COPIAR"}, {"", "", ""}, ICO_COPY},
    {{"COLLER", "PASTE", "PEGAR"}, {"", "", ""}, ICO_PASTE},
    {{"EFFACER", "CLEAR", "BORRAR"}, {"", "", ""}, ICO_ERASE},
};
static const char *const L_SCOPES[LANG_N][2] = {{"PISTE", "MOTIF"}, {"TRACK", "PATTERN"}, {"PISTA", "PATRON"}};
#define L_SCOPE L_SCOPES[lang]

/* ---- names for new projects */
static const char *const NAME_A[8] = {"KAWA", "MIETTE", "PIXEL", "BOUM", "ZINZIN", "CHIP", "RAGE", "CANDY"};
static const char *const NAME_B[8] = {"ROSE", "VOLT", "NOIRE", "FOLLE", "MAGIK", "TURBO", "DOUCE", "SALE"};

/* a list's value in the language (K_LIST: n values x 3 languages; K_NAMES: [3][n], here FM_PATCH_NAME) */
static const char *pd_value(const pdesc_t *d, int32_t v)
{
    uint32_t n = (uint32_t)(d->hi - d->lo + 1);
    v = clampi(v, d->lo, d->hi);
    if (d->kind == K_NAMES)                     /* ((Gabare) FM SOUND: KAWA's, the FM-1's original voices, the DX7 bank's) */
        return v < 0 ? mv_name((uint32_t)(v + 128)) : v >= (int32_t)FM_NPATCH ? dx_name((uint32_t)v - FM_NPATCH)
                                                                             : d->list[(uint32_t)lang * FM_NPATCH + (uint32_t)v];
    return d->list[(uint32_t)lang * n + (uint32_t)(v - d->lo)];
}
