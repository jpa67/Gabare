/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 3dSam (Clipper), after Leo Kuroshita (@kurogedelic), Hügelton Instruments (Felucca) */
/* (Gabare 0.13) What Clipper 1.3.1's ACID, JUNO, STRINGS (ENSEMBLE), VPS and MACRO need beyond Skiff's dsp.c, copied
 * unchanged from Clipper (github.com/isod89/clipper-fm1): its ladder (dsp.c), its band-limited saw and its
 * state-variable filter (eng_hybrid.c). Built inside kawa_sk.c's block, after dsp.c and skiff_tables.h (SVF_G). */

/* Clipper: a four-pole transistor ladder (the Moog type), after V. Zavalishin's TPT ladder ("The Art of VA
 * Filter Design", ch. 5): four one-pole trapezoidal low-passes, the feedback solved in the same sample (zero-delay
 * feedback: the cutoff and the resonance stay right up to the top), and a tanh at the ladder's input (its
 * differential pair): a hot signal drives it warm, the resonance saturates softly, and from k = 4 it sings on its
 * own. The passband is partly kept at high resonance (the input x (1 + k / 2)), as on the later Moogs.
 * Inside: signals Q12 (no dead band even at 30 Hz, where G is 1/500), coefficients Q16, products and sums in
 * 64 bits (as FM6, PHYS), rounded; G <= 0.75 (g <= 3, 17.6 kHz): the states stay within 3 times the tanh's
 * ceiling (65536), 8e8 in Q12. */
typedef struct { int32_t G, H, G4, inv, k; } ladder_t;   /* G, 1 - G, G^4, 1 / (1 + k G^4): Q16; k: Q12 */
static inline int32_t mul_sh(int32_t a, int32_t b, int sh) { return (int32_t)(((int64_t)a * b) >> sh); }
static inline void ladder_coef(ladder_t *c, int32_t cut, int32_t res)   /* cut 0..127 << 8, res 0..127 */
{
    int32_t i, g, G, G2;
    cut = clamp(cut, 0, 127 << 8);
    i = cut >> 8;
    g = SVF_G[i];
    if (i < 127)
        g += ((SVF_G[i + 1] - g) * (cut & 255)) >> 8;
    g = clamp(g, 1, 3 * 4096);
    G = (int32_t)(((uint32_t)g << 16) / (uint32_t)(4096 + g));   /* g / (1 + g) */
    G2 = mul_sh(G, G, 16);
    c->G = G;
    c->H = 65536 - G;
    c->G4 = mul_sh(G2, G2, 16);
    c->k = clamp(res, 0, 127) * 16900 / 127;                     /* 0 .. 4.13 */
    c->inv = (int32_t)(0xFFFFFFFFu / (uint32_t)(65536 + mul_sh(c->k, c->G4, 12)));   /* (32 bits: the FM-1 has
                                                                                      * no 64-bit divide) */
}
/* one sample: x (clamped to +-131072); s[4] the stages (Q12) */
static inline int32_t ladder_tick(const ladder_t *c, int32_t x, int32_t *s)
{
    int64_t in = (int64_t)clamp(x, -131072, 131072) << 12, S, y, u;
    int32_t G = c->G, uq, v, j;
    in += (in * c->k) >> 13;                                     /* x (1 + k / 2) */
    S = ((int64_t)G * s[0] >> 16) + s[1];
    S = ((G * S) >> 16) + s[2];
    S = ((G * S) >> 16) + s[3];
    S = (c->H * S) >> 16;
    y = ((((int64_t)c->G4 * in) >> 16) + S) * c->inv >> 16;    /* the ladder's output, solved */
    u = in - ((c->k * y) >> 12);                                 /* the ladder's input (Q12) */
    {                                                            /* tanh at 65536: on u / 2 (softclip's range), the
                                                                  * bits below a unit added back (its slope ~1 there) */
        int64_t h = u >> 13;
        if (h <= -65536 || h >= 65536)
            uq = softclip(h < 0 ? -65536 : 65536) << 13;
        else
            uq = (softclip((int32_t)h) << 13) + (int32_t)(u - (h << 13));
    }
    for (j = 0; j < 4; j++) {
        v = (int32_t)(((int64_t)G * (uq - s[j]) + 32768) >> 16);
        uq = v + s[j];
        s[j] = uq + v;
    }
    return (uq + 2048) >> 12;
}

/* (eng_hybrid.c) a band-limited saw (polyBLEP) */
static inline int32_t hy_saw(uint32_t ph, uint32_t inc)
{
    int32_t s = (int32_t)(ph >> 16) - 32768;
    if (ph + inc < (inc << 1))
        s -= blep(ph, inc);
    return s;
}

/* (eng_hybrid.c) a state-variable filter that also gives the band and the high-pass (Simper; tsvf_coef's scaling) */
typedef struct { int32_t a1, a2, a3, k; } hsvf_t;
static inline void hsvf_coef(hsvf_t *c, int32_t cut, int32_t k)   /* cut 0..127 << 8; k damping, Q12 */
{
    int32_t i, g, den;
    cut = clamp(cut, 0, 127 << 8);
    i = cut >> 8;
    g = SVF_G[i];
    if (i < 127)
        g += ((SVF_G[i + 1] - g) * (cut & 255)) >> 8;
    den = 4096 + ((g * (g + k)) >> 12);
    c->a1 = (int32_t)((4096u << 13) / (uint32_t)den);
    c->a2 = (c->a1 * g) >> 12;
    c->a3 = (c->a2 * g) >> 12;
    c->k = k;
}
static inline int32_t hy_damp(int32_t res) { return 8192 - clamp(res, 0, 127) * 7600 / 127; }   /* 2.0 .. 0.145 */

/* one SVF stage over a buffer: one loop per output (the choice made once a block, not per sample). Inputs within
 * +-60000 (the mix is, by construction; hybrid_render bounds a filter's output going into another): with the states
 * clamped at +-150000 every product fits in 32 bits at any cutoff and resonance (checked over the whole table) */
/* Clipper 0.2: the states saturate softly above 96000 (a tanh knee towards 150000) instead of being cut there:
 * a screaming resonance rounds off like an analog one instead of clipping */
static inline int32_t hsvf_sat(int32_t x)
{
    int32_t a = x < 0 ? -x : x;
    if (a <= 96000)
        return x;
    a = 96000 + ((softclip(((a - 96000) * 155) >> 8) * 54000) >> 15);   /* tanh((a - 96000) / 54000) */
    return x < 0 ? -a : a;
}
#define HSVF_LOOP(OUT)                                                                                         \
    for (i = 0; i < n; i++) {                                                                                  \
        int32_t in = x[i], v3 = in - ic2;                                                                      \
        int32_t v1 = (a1 * ic1 + a2 * v3) >> 13;                                                               \
        int32_t v2 = ic2 + ((a2 * ic1 + a3 * v3) >> 13);                                                       \
        ic1 = hsvf_sat(2 * v1 - ic1);                                                                          \
        ic2 = hsvf_sat(2 * v2 - ic2);                                                                          \
        x[i] = (OUT);                                                                                          \
    }
static void hsvf_run(const hsvf_t *c, int32_t *x, uint32_t n, int32_t *st, uint32_t mode)   /* 0 LP .. 4 PEAK */
{
    int32_t ic1 = st[0], ic2 = st[1], a1 = c->a1, a2 = c->a2, a3 = c->a3, k = c->k;
    uint32_t i;
    switch (mode) {
    case 0: HSVF_LOOP(v2) break;
    case 1: HSVF_LOOP(v1) break;
    case 2: HSVF_LOOP(in - ((k * v1) >> 12) - v2) break;
    case 3: HSVF_LOOP(in - ((k * v1) >> 12)) break;
    default: HSVF_LOOP(2 * v2 - in + ((k * v1) >> 12)) break;             /* LP - HP */
    }
    st[0] = ic1;
    st[1] = ic2;
}
#undef HSVF_LOOP
