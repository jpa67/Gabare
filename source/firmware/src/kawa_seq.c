/* SPDX-License-Identifier: GPL-3.0-only */
/* KAWA: the sequencer and the audio interrupt's entry (app_audio).
 *
 * Rows are 16ths. A row's phase is a 32-bit counter that wraps once per row (swing: even rows longer; the
 * groove: each row its ticks, 6 a straight 16th). In a row, per track and for each of its cell's two
 * tricks: DELAY starts the note later, ROLL plays it again 2..32 times, CUT stops it, CHANCE may skip it;
 * HOP goes on to another row, END to the next pattern. The LIVE lane of the pattern adds its effect on its
 * rows, as if its key were held. Loop mode plays the pattern on the screen (a new one starts at the end of
 * the one playing); song mode plays the song's list, each entry its number of times. The MIDI clock in
 * (OPTIONS) can lead: its ticks set the tempo, and the rows wait for them or catch up. Then the mix: each
 * track panned, its echo and reverb sends; the live effects' track (or the whole mix) through the live bus;
 * the master. */

static uint32_t s_phase, s_inc_even = 1117000u, s_inc_odd = 1117000u, s_len_even = 3845u, s_len_odd = 3845u;
static uint32_t s_len_k[13], s_inc_k[13];       /* a row of k ticks: its frames, its phase step */
static uint32_t s_inc = 1117000u, s_len = 3845u;   /* the row playing */
static uint8_t s_pat, s_row, s_pos, s_rep, s_again_row;
static uint8_t s_head = 0xFF;                   /* the first half of a 64-step pattern, while its second half plays */
static uint16_t s_bpm;
static uint8_t s_swing, s_trip, s_again, s_tick6;
static uint8_t s_kt = 6;                        /* the ticks of the row playing (6: a straight 16th) */
static uint8_t s_gi;                            /* the groove's step */
static uint8_t s_kt_even = 6, s_kt_odd = 6;     /* the swing in ticks (the clock in counts them) */
static uint32_t s_tick_in;                      /* clk_in_tick as last applied (0: the project's tempo) */
static uint32_t s_inc_p;                        /* the clock in: the row's phase step, nudged to the ticks (s_pll) */
static int32_t s_pll;                           /* +-1/64 (Q16): the next tick comes a little sooner / later */
static uint32_t s_tickbase, s_tick0;            /* the clock in: ticks of the rows before this one; ticks before PLAY */
static int32_t s_adj;                           /* sq_adj as last applied */
static uint32_t s_step;                         /* rows played since PLAY (the swing's long and short rows) */
static uint8_t s_lane_skip;                     /* this beat is a RETRIG's repeat: the LIVE lane's RETRIG waits */
static struct {
    uint8_t note, vol, pending, roll_n, roll_k, cut;
    uint16_t delay16;
    tricks_t k;
} st[NTRK];
/* the metronome (OPTIONS): a click on every beat while it plays: 0 off, 1 always, 2 only while REC is on; its volume 0..2 */
static volatile uint8_t met_mode, met_vol, met_rec, met_play;   /* main: the setting, the volume, REC on */
static volatile uint8_t met_trig;               /* ISR: a beat came (2: the first of the bar); main: a click to hear (volume) */
static uint32_t met_ph, met_inc;
static int32_t met_env, met_dec;
static uint8_t last_note[NTRK];                 /* the note each track played last (ROLL on an empty cell) */
static volatile uint8_t sq_suppress[NTRK];      /* main: the note of the next row is already sounding (live take) */
static volatile uint32_t sq_tick0;              /* main: the clock in's ticks before a start (kept from PLAY) */
static volatile uint8_t sq_gstep;               /* ISR: the groove's step playing (GROOVE) */

static void seq_row_len(void)                   /* the row's ticks and length: the groove's, the swing's */
{
    uint32_t tick_mode = prj.grv.on || clk_in;
    if (s_trip && tick_mode)
        s_kt = (uint8_t)(s_step & 1u ? 4u : 8u);   /* 6/8 over the groove: triplet pairs */
    else if (prj.grv.on)
        s_kt = (uint8_t)clampi(prj.grv.tick[s_gi % 16u], 1, 12);
    else if (clk_in)
        s_kt = s_step & 1u ? s_kt_odd : s_kt_even;
    else
        s_kt = 6;
    if (tick_mode) {
        s_inc = s_inc_k[s_kt];
        s_len = s_len_k[s_kt];
    } else {                                    /* (the swing: every other row played, whatever the pattern's */
        s_inc = s_step & 1u ? s_inc_odd : s_inc_even;   /* length: an odd one keeps the tempo) */
        s_len = s_step & 1u ? s_len_odd : s_len_even;
    }
    s_inc_p = s_inc + (uint32_t)(((int64_t)s_inc * s_pll) >> 16);
}

static void seq_tempo(void)                     /* row lengths from the tempo and the swing; the LFO's rates */
{
    static const uint8_t HALF_ROWS[8] = {128, 64, 32, 16, 8, 4, 2, 1};   /* 4 bars .. 1/32 */
    static const uint32_t FREE[3] = {467000u, 3116000u, 12465000u};      /* 0.3, 2, 8 Hz, per chunk */
    uint32_t base, sw, k;
    s_bpm = prj.bpm < 40u ? 40u : prj.bpm > 300u ? 300u : prj.bpm;
    s_swing = prj.swing;
    s_tick_in = clk_in ? clk_in_tick : 0u;
    sw = s_swing < 50u ? 50u : s_swing > 75u ? 75u : s_swing;
    if (s_trip && sw < 67u)
        sw = 67u;                               /* 6/8: the second 16th of each pair comes late, as a triplet */
    base = s_tick_in ? (uint32_t)clampi((int32_t)((s_tick_in * 6u) >> 4), 2205, 16537) : 661500u / s_bpm;   /* 44100*60/4 */
    s_len_even = 2u * base * sw / 100u;
    s_len_odd = 2u * base - s_len_even;
    s_inc_even = 0xFFFFFFFFu / s_len_even;
    s_inc_odd = 0xFFFFFFFFu / s_len_odd;
    s_kt_even = (uint8_t)((12u * sw + 50u) / 100u);
    s_kt_odd = (uint8_t)(12u - s_kt_even);
    for (k = 1; k <= 12u; k++) {
        if (s_tick_in) {                        /* the clock in's tick, to a 16th of a frame (no drift) */
            s_len_k[k] = (s_tick_in * k) >> 4;
            s_inc_k[k] = (0xFFFFFFFFu / (s_tick_in * k)) << 4;
        } else {
            s_len_k[k] = base * k / 6u;
            s_inc_k[k] = 0xFFFFFFFFu / s_len_k[k];
        }
    }
    g_rowlen = base;
    g_ticklen = base / 6u;
    vsl_k = (65536u * CHUNK) / base;
    for (k = 0; k < 8u; k++)
        lfo_inc[k] = (0xFFFFFFFFu / (HALF_ROWS[k] * (base >> 1) + 1u)) * CHUNK;
    for (k = 0; k < 3u; k++)
        lfo_inc[8u + k] = FREE[k];
    seq_row_len();
}

static void seq_play_cell(uint32_t t, uint32_t note, uint32_t vol, const tricks_t *k)
{
    if (note != NOTE_OFF)
        last_note[t] = (uint8_t)note;
    voice_on(t, note, vol, k, g_rowlen / 6u);
}

#include "kawa_arp.c"                           /* (Gabare) the arpeggiator */

static void seq_row_start(void)
{
    const pat_t *pt = &prj.pat[s_pat];
    uint32_t t;
    if ((s_row & 3u) == 0u && (met_mode == 1u || (met_mode == 2u && met_rec)))
        met_trig = (s_row & 15u) == 0u ? 2u : 1u;   /* (a beat is four rows) */
    for (t = 0; t < NTRK; t++) {
        const cell_t *c = &pt->c[s_row][t];
        uint32_t sup = sq_suppress[t];          /* (taken at every row: it is about this row only) */
        tricks_t k;
        int32_t v;
        sq_suppress[t] = 0;
        k.fx = (uint8_t)c->fx;
        k.fx2 = (uint8_t)c->fx2;
        k.v = (int8_t)c->fxv;
        k.v2 = (int8_t)c->fxv2;
        st[t].note = c->note;
        st[t].vol = (uint8_t)c->vol;
        st[t].k = k;
        st[t].pending = 0;
        st[t].roll_n = 0;
        st[t].cut = 0;
        tk[t].vslide = 0;                       /* VSL lasts its row */
        if (c->note == NOTE_NONE && trick(&k, FX_VSL, &v))
            tk[t].vslide = (int8_t)v;           /* (an empty cell: the note playing slides) */
        if (trick(&k, FX_CUT, &v))
            st[t].cut = (uint8_t)(((uint32_t)clampi(v, 1, 23) * 256u) / 24u);
        if (c->note == NOTE_NONE) {
            if (trick(&k, FX_ROLL, &v) && last_note[t]) {    /* a roll on an empty cell: the last note again */
                st[t].note = last_note[t];
                st[t].vol = c->vol ? (uint8_t)c->vol : 12u;
                st[t].roll_n = ROLL_N[clampi(v, 0, 8)];
                st[t].roll_k = 1;
                seq_play_cell(t, st[t].note, st[t].vol, &NO_TRICKS);
            }
            continue;
        }
        if (sup || arp_owns(t))                 /* played live a moment ago: do not play it twice; (Gabare) the */
            continue;                           /* arpeggiator plays this track */
        if (trick(&k, FX_CHANCE, &v) && (xr(&rnd_isr) >> 8) % 10u >= (uint32_t)clampi(v, 0, 9))
            continue;
        if (trick(&k, FX_DELAY, &v)) {
            st[t].pending = 1;
            st[t].delay16 = (uint16_t)(((uint32_t)clampi(v, 1, 23) * 65536u) / 24u);
            continue;
        }
        if (trick(&k, FX_ROLL, &v) && c->note != NOTE_OFF) {
            st[t].roll_n = ROLL_N[clampi(v, 0, 8)];
            st[t].roll_k = 1;
        }
        seq_play_cell(t, c->note, c->vol, &k);
    }
}

static uint32_t song_rep(uint32_t pos) { return prj.song[pos].rep ? prj.song[pos].rep : 1u; }

static void seq_start(void)
{
    s_pat = sq_start_pat < NPAT ? sq_start_pat : 0u;
    s_pos = sq_start_pos;
    s_rep = 0;
    sq_song = (uint8_t)(prj.mode && !sq_pattern_only);
    if (sq_song && prj.song_len) {
        if (s_pos >= prj.song_len)
            s_pos = 0;
        s_pat = prj.song[s_pos].pat < NPAT ? prj.song[s_pos].pat : 0u;
    }
    s_row = 0;
    s_head = 0xFF;
    sq_head = 0xFF;
    s_step = 0;
    s_gi = 0;
    sq_gstep = 0;
    s_tickbase = 0;
    s_tick0 = sq_tick0;
    s_pll = 0;
    s_lane_skip = 0;
    s_phase = 0;
    s_again = 0;
    s_adj = sq_adj;                             /* (a fresh start: earlier song edits are already in place) */
    sq_goto = 0xFF;
    seq_tempo();
    sq_pat = s_pat;
    sq_row = 0;
    sq_songpos = s_pos;
    sq_rep = 0;
    s_tick6 = 0;
    clk_start = 1;
    sq_play = 1;
    seq_row_start();
    sq_rowtick++;
}

static void seq_next_row(void)
{
    const cell_t *cr = prj.pat[s_pat].c[s_row < NROW ? s_row : 0u];
    uint32_t len = prj.pat[s_pat].len, t, hop = NROW, end = 0, glen = (uint32_t)clampi(prj.grv.len, 1, 16);
    if (!len || len > NROW)
        len = 16u;
    for (t = 0; t < NTRK; t++) {                /* the row just played: HOP, END (on any track) */
        if (cr[t].fx == FX_HOP) hop = cr[t].fxv;
        if (cr[t].fx2 == FX_HOP) hop = cr[t].fxv2;
        if (cr[t].fx == FX_END || cr[t].fx2 == FX_END) end = 1;
    }
    s_tickbase += s_kt;
    s_step++;
    if (++s_gi >= glen)
        s_gi = 0;
    sq_gstep = s_gi;
    if (end)
        s_row = (uint8_t)len;                   /* END: the pattern ends here */
    else if (hop < len)
        s_row = (uint8_t)hop;                   /* HOP: on to its row */
    else
        s_row++;
    if (s_again && (s_row & 3u) == 0u) {        /* RETRIG: the same beat again */
        s_row = s_again_row;
        s_lane_skip = 1;                        /* (a RETRIG of the LIVE lane: once, not for ever) */
    } else if ((s_row & 3u) == 0u)
        s_lane_skip = 0;
    if (s_row >= len) {                         /* the end of the pattern */
        s_row = 0;
        if (pat_linked(s_pat)) {                /* 64 steps: on into the next pattern (then back to this one) */
            s_head = s_pat;
            s_pat++;
        } else {
            uint32_t head = s_head;             /* (the first half of the pair that just ended, if it did) */
            s_head = 0xFF;
            if (sq_song && prj.song_len) {
                if (sq_goto < NSONG) {          /* the entry playing was deleted: the one after it */
                    s_pos = sq_goto < prj.song_len ? sq_goto : song_loop();
                    s_rep = 0;
                    sq_goto = 0xFF;
                } else if (s_pos >= prj.song_len)
                    s_pos = song_loop(), s_rep = 0;
                else if (++s_rep >= song_rep(s_pos)) {   /* played its times: the next entry */
                    s_rep = 0;
                    if (++s_pos >= prj.song_len)
                        s_pos = song_loop();    /* (Gabare 0.9) back to the chain's loop */
                }
                s_pat = prj.song[s_pos].pat < NPAT ? prj.song[s_pos].pat : 0u;
            } else if (sq_next < NPAT) {
                s_pat = sq_next;
                sq_next = 0xFF;
            } else if (head < NPAT)
                s_pat = (uint8_t)head;          /* (looping a 64-step pattern: its first half again) */
        }
        sq_songpos = s_pos;
        sq_rep = s_rep;
    }
    sq_head = s_head;
    sq_pat = s_pat;
    sq_row = s_row;
    if (rec_live && kg_hold >= 0)               /* recording the live effects into the LIVE lane (K-GLITCH's first) */
        prj.pat[s_pat].live[s_row] = (uint8_t)(KG_LANE + (uint32_t)kg_hold);
    else if (rec_live && lfx_keys) {
        uint32_t id = 0;
        while (id < LF_N && !(lfx_keys >> id & 1u))
            id++;
        if (id < LF_N)
            prj.pat[s_pat].live[s_row] = (uint8_t)(id + 1u);
    }
    seq_row_len();
    seq_row_start();
    sq_rowtick++;
    s_tick6 = 0;
}

static void seq_chunk(void)
{
    uint32_t t, old, f16, inc = (clk_in ? s_inc_p : s_inc) * CHUNK;
    if (clk_in) {                               /* the MIDI clock in leads: two ticks ahead the row waits for it, */
        uint32_t got = clk_in_ticks - s_tick0, have = s_tickbase + s_tick6;   /* two behind it catches up */
        if (have >= got + 2u)
            inc = 0;
        else if (got >= have + 2u) {
            inc = 0;
            if (s_tick6 >= s_kt) {
                s_phase = 0;
                seq_next_row();
            } else                              /* to the start of the next tick, rounded up (down, it would never get
                                                 * there: the same jump again and again); only when it lags */
                s_phase = ((((uint32_t)s_tick6 << 16) + s_kt - 1u) / s_kt) << 16;
        }
    }
    old = s_phase;
    s_phase += inc;
    if (s_phase < old)
        seq_next_row();
    sq_frac = s_phase;
    f16 = s_phase >> 16;
    while (s_tick6 < ((f16 * s_kt) >> 16) + 1u) {   /* the MIDI clock: the row's ticks (6: 24 a beat) */
        s_tick6++;
        if (!clk_in)
            clk_ticks++;
        else {                                  /* the clock in: its tick already here, the next one sooner; not yet, */
            uint32_t got = clk_in_ticks - s_tick0, j = s_tickbase + s_tick6;   /* later (a 1/64 nudge, tick by tick) */
            s_pll = got >= j ? 1024 : -1024;
            s_inc_p = s_inc + (uint32_t)(((int64_t)s_inc * s_pll) >> 16);
        }
    }
    for (t = 0; t < NTRK; t++) {                /* inside the row: late notes, rolls, cuts */
        if (st[t].pending && f16 >= st[t].delay16) {
            tricks_t k = st[t].k;
            st[t].pending = 0;
            if (k.fx == FX_DELAY) k.fx = FX_NONE;
            if (k.fx2 == FX_DELAY) k.fx2 = FX_NONE;
            seq_play_cell(t, st[t].note, st[t].vol, &k);
        }
        if (st[t].roll_n && st[t].roll_k < st[t].roll_n && f16 >= (st[t].roll_k * 65536u) / st[t].roll_n) {
            st[t].roll_k++;
            seq_play_cell(t, st[t].note, st[t].vol, &NO_TRICKS);
        }
        if (st[t].cut && (f16 >> 8) >= st[t].cut) {
            st[t].cut = 0;
            voice_cut(t);
        }
    }
    g_beatpos = (s_row & 3u) * g_rowlen + ((f16 * s_len) >> 16);
    if (g_beatpos >= g_rowlen * 4u)             /* (a groove's long row, a HOP: the beat stays in range) */
        g_beatpos %= g_rowlen * 4u;
}

/* ---- the load governor (after Felucca's audio.c shed_check): two blocks in a row over 70 % of the 5.8 ms
 * and the work drops a step: 1 the reverb and the FM release voice, 2 the tracks' own effects and the echo,
 * 3 the second voice of the kits and samples. Two seconds under 45 % and it comes back a step. The sound
 * thins out instead of crackling, and the watchdog never sees a block that does not end */
#define BLOCK_US (HALF_FRAMES * 1000000u / FS)
static uint8_t shed_hist;
static uint32_t calm_n;
static void governor(uint32_t us)
{
    uint32_t pct = us * 100u / BLOCK_US;
    cpu_pct = (uint8_t)(pct > 255u ? 255u : pct);
    if (cpu_pct > cpu_max) cpu_max = cpu_pct;
    shed_hist = (uint8_t)(shed_hist << 1 | (pct > 70u));
    if ((shed_hist & 3u) == 3u && cpu_shed < 3u) {
        cpu_shed++;
        shed_hist = 0;
        calm_n = 0;
        if (cpu_shed == 1u) fmn[fm_cur ^ 1u].live = 0;   /* the FM voice releasing goes now */
    }
    if (pct < 45u) {
        if (++calm_n > 344u && cpu_shed) { cpu_shed--; calm_n = 0; }   /* 344 blocks: 2 s */
    } else
        calm_n = 0;
}

/* ---- (Gabare 0.10) the second core (hal/fm1_cpu1.h, platform.c; after Felucca 1.8.1's fx.c mix_block) renders some
 * of the tracks of each chunk into its own sums while this core renders the others; then this core adds them in and
 * goes on (the live effects, the master, the metronome) as with one core. The sums are integers, so the order they add
 * up in changes nothing: the output is bit for bit one core's. A track's render touches its own state only (tk[t], its
 * engine's memory and voices, its effect, its S&H generator, its peak and cost), the FM's on the one FM track, and what
 * nobody writes meanwhile (prj, the tables, the governor's step); what tracks share is done before the split (the keys,
 * the sequencer, the arpeggiator, the tables: the notes start there). tests/dualcore_test.c checks it. Without a
 * second core (the computer, the browser, OPTIONS > 2 COEURS NON, one that did not answer or stopped) C1_RUN takes
 * nothing and this core renders them all */
#ifndef C1_RUN
#define C1_ON() 0                               /* a second core is answering */
#define C1_RUN(fn, arg) 0                       /* hand it fn(arg): 1 = taken */
#define C1_WAIT() 0                             /* wait for it: 0 = done */
#endif
#ifndef C1_GAVE_UP
#define C1_GAVE_UP() 0                          /* it stopped (a misread, a fault, no answer), 0 = it did not */
#endif
static volatile uint8_t c1_off;                 /* OPTIONS > 1 COEUR: nothing handed over from now on (main loop) */
#ifndef C1_SPLIT
#define C1_SPLIT() trk_split()
#endif
typedef struct { int32_t l[CHUNK], r[CHUNK], bl[CHUNK], br[CHUNK], e[CHUNK], v[CHUNK]; } tsum_t;
static tsum_t tsum[2] __attribute__((aligned(32)));   /* this core's sums, the second core's (a cache line apart) */
static uint16_t tpeak[NTRK];                    /* each track's loudest this block */
static uint32_t tcost[NTRK], tcost_n[NTRK];     /* each track's render, the last block and this one (ticks) */
static uint8_t c1_mask;                         /* the tracks the second core takes this block */
static uint32_t c1_blocks;                      /* blocks it took tracks of (OPTIONS) */

static void render_tracks(uint32_t mask, tsum_t *s)   /* the tracks in mask, one chunk, into s */
{
    uint32_t i, t;
    for (i = 0; i < CHUNK; i++)
        s->l[i] = s->r[i] = s->bl[i] = s->br[i] = s->e[i] = s->v[i] = 0;
    for (t = 0; t < NTRK; t++) {
        const int8_t *p = prj.snd[t].p;
        int32_t pan = p[P_PAN], gl, gr, es = clampi(p[P_ECHO], 0, 15) * 1300, vs = clampi(p[P_VERB], 0, 15) * 1700;
        int32_t *dl = lv_target == t + 1u || !lv_target ? s->bl : s->l, *dr = lv_target == t + 1u || !lv_target ? s->br : s->r;
        int32_t mono[CHUNK];
        uint32_t pk, t1;
        if (!(mask >> t & 1u))
            continue;
        t1 = fm1_ticks();
        pk = tpeak[t];
        if (p[P_LFOD] == LFD_PAN)
            pan += (tk[t].lfo * 7) >> 15;
        pan += tk[t].npan;                      /* PAN: this note's */
        pan = clampi(pan, -7, 7) + 7;
        gl = PAN_G[pan][0];
        gr = PAN_G[pan][1];
        for (i = 0; i < CHUNK; i++)
            mono[i] = 0;
        track_chunk(t, mono);
        if (prj.snd[t].sat)
            sat_chunk(mono, prj.snd[t].sat & 15u);
        for (i = 0; i < CHUNK; i++) {
            int32_t m = mono[i], a = m < 0 ? -m : m;
            if ((uint32_t)a > pk)
                pk = (uint32_t)a;
            dl[i] += (int32_t)(((int64_t)m * (gl * 5)) >> 16);   /* x 0.707 at the centre, x 5/8: six */
            dr[i] += (int32_t)(((int64_t)m * (gr * 5)) >> 16);   /* tracks keep headroom (64-bit products: */
            s->e[i] += (int32_t)(((int64_t)m * es) >> 15);       /* the FM track goes past 100000) */
            s->v[i] += (int32_t)(((int64_t)m * vs) >> 15);
        }
        tpeak[t] = (uint16_t)(pk > 65535u ? 65535u : pk);
        tcost_n[t] += fm1_ticks() - t1;
    }
}
static void c1_tracks(uint32_t mask) { render_tracks(mask, &tsum[1]); }   /* (the second core's job) */

/* which tracks go to the second core: the split of the last block's costs that leaves the busier core the least; none
 * when that saves less than handing them over 16 times costs (C1_HAND) */
#define C1_HAND (16u * 3u * FM1_TICKS_PER_US)
static uint32_t trk_split(void)
{
    uint32_t m, t, best = 0, all = 0, lo;
    for (t = 0; t < NTRK; t++)
        all += tcost[t];
    lo = all;
    for (m = 1; m < (1u << NTRK) - 1u; m++) {
        uint32_t a = 0, w;
        for (t = 0; t < NTRK; t++)
            if (m >> t & 1u)
                a += tcost[t];
        w = (a > all - a ? a : all - a) + C1_HAND;
        if (w < lo) {
            lo = w;
            best = m;
        }
    }
    return best;
}

/* ---- the audio interrupt: 256 frames, stereo, Q15, out is zero */
static void app_audio(int32_t *out, uint32_t n)
{
    uint32_t c, i, t, t0 = fm1_ticks(), on, mpk = 0, all = (1u << NTRK) - 1u;
    audio_blocks++;
    if (audio_hold)                             /* the flash is being written (kawa_sysex.c): silence */
        return;
    if (sq_adj != s_adj) {                      /* song entries inserted or deleted before the one playing */
        int32_t p = (int32_t)s_pos + (sq_adj - s_adj);
        s_adj = sq_adj;
        s_pos = (uint8_t)(p < 0 ? 0 : p);
        sq_songpos = s_pos;
    }
    while (evq_r != evq_w) {                    /* the keys */
        const ev_t *e = &evq[evq_r % EVQ];
        if (e->type == EV_ON) {
            tricks_t k;
            k.fx = e->fx;
            k.fx2 = e->fx2;
            k.v = (int8_t)e->fxv;
            k.v2 = (int8_t)e->fxv2;
            if (e->trk < NTRK)
                seq_play_cell(e->trk, e->note, e->vol, &k);
        }
        else if (e->type == EV_OFF) {
            if (e->trk < NTRK && tk[e->trk].note == e->note && note_mode(e->trk) == NM_NOTE)
                voice_off(e->trk);
        } else if (e->type == EV_ALLOFF) {
            voices_silence();
            arp_event(EV_ARP_CLR, 0, 0, 0);     /* (Gabare) */
        } else if (e->type >= EV_ARP_ADD && e->type <= EV_ARP_CLR)
            arp_event(e->type, e->trk, e->note, e->vol);
        else if (e->type == EV_KILL)
            voice_kill(e->trk);
        evq_r++;
    }
    if (sq_req == 1u) {
        sq_req = 0;
        seq_start();
    } else if (sq_req == 2u) {
        sq_req = 0;
        sq_play = 0;
        clk_stop = 1;
        voices_silence();
        s_again = 0;
    }
    if (prj.bpm != s_bpm || prj.swing != s_swing || s_trip != (uint8_t)(lfx_on >> LF_TRIP & 1u) ||
        (clk_in ? clk_in_tick : 0u) != s_tick_in) {
        s_trip = (uint8_t)(lfx_on >> LF_TRIP & 1u);
        seq_tempo();
    }
    on = lfx_keys;
    if (sq_play && prj.pat[s_pat].live[s_row] && prj.pat[s_pat].live[s_row] <= LF_N &&
        !(s_lane_skip && prj.pat[s_pat].live[s_row] == LF_AGAIN + 1u))
        on |= 1u << (prj.pat[s_pat].live[s_row] - 1u);
    if ((on >> LF_AGAIN & 1u) && !s_again && sq_play) {
        s_again = 1;
        s_again_row = (uint8_t)(s_row & ~3u);
    } else if (!(on >> LF_AGAIN & 1u))
        s_again = 0;
    fx_block(on);
    {                                           /* K-GLITCH: the pad held, else the LIVE lane, else POCKET's scratches */
        int32_t kw = kg_hold;
        uint32_t lv = sq_play ? prj.pat[s_pat].live[s_row] : 0u;
        kg_sint_blk = 0;
        if (kw < 0 && lv >= KG_LANE && lv < KG_LANE + DD_N)
            kw = (int32_t)(lv - KG_LANE);
        if (kw < 0 && (on >> LF_SCRF & 1u)) { kw = DD_SCRATCH; kg_sint_blk = 81; }
        else if (kw < 0 && (on >> LF_SCR & 1u)) { kw = DD_SCRATCH; kg_sint_blk = 21; }
        kg_want_blk = (int8_t)kw;
    }
    for (t = 0; t < NTRK; t++)
        tpeak[t] = 0, tcost_n[t] = 0;
    c1_mask = (uint8_t)(C1_ON() && !c1_off ? C1_SPLIT() & all : 0u);
    c1_blocks += c1_mask != 0;
    for (c = 0; c < n; c += CHUNK) {
        int32_t *L = tsum[0].l, *R = tsum[0].r, *BL = tsum[0].bl, *BR = tsum[0].br, *E = tsum[0].e, *V = tsum[0].v;
        uint32_t m = c1_mask;
        if (c && fm1_ticks() - t0 > BLOCK_US * FM1_TICKS_PER_US * 9u / 10u) {
            audio_late++;                       /* past 90 % of the block: the rest stays silent (never a block */
            break;                              /* that does not end: the watchdog) */
        }
        if (sq_play)
            seq_chunk();
        else
            g_beatpos = (g_beatpos + CHUNK) % (g_rowlen * 4u);
        arp_chunk();                            /* (Gabare) */
        for (t = 0; t < NTRK; t++)              /* the tables step on */
            tb_chunk(t);
        if (m && !C1_RUN(c1_tracks, m))
            m = 0;                              /* (it is off, or still busy: all here) */
        render_tracks(all & ~m, &tsum[0]);
        if (m) {
            const tsum_t *k = &tsum[1];
            if (C1_WAIT()) {                    /* it stopped answering (held from now on): its tracks here */
                c1_mask = 0;
                c1_tracks(m);
            }
            for (i = 0; i < CHUNK; i++) {
                L[i] += k->l[i];
                R[i] += k->r[i];
                BL[i] += k->bl[i];
                BR[i] += k->br[i];
                E[i] += k->e[i];
                V[i] += k->v[i];
            }
        }
        fx_live(BL, BR, E);
        for (i = 0; i < CHUNK; i++) {
            L[i] += BL[i];
            R[i] += BR[i];
        }
        fx_master(L, R, E, V);
        if (met_trig) {                         /* the metronome: a 20 ms sine, higher on the first beat of a bar */
            static const int32_t MET_AMP[3] = {2400, 6000, 13000}, MET_DEC[3] = {3, 7, 15};   /* (a click that fades out in 880 frames) */
            uint32_t mv = met_vol < 3u ? met_vol : 1u;
            met_inc = met_trig == 2u ? 175305600u : 116870400u;   /* 1800 / 1200 Hz at 44100 Hz */
            met_ph = 0;
            met_env = MET_AMP[mv];
            met_dec = MET_DEC[mv];
            met_trig = 0;
        }
        if (met_env > 0)
            for (i = 0; i < CHUNK; i++) {
                int32_t v = (int32_t)(((int64_t)sine(met_ph) * met_env) >> 15);
                met_ph += met_inc;
                met_env = met_env > met_dec ? met_env - met_dec : 0;
                L[i] = clampi(L[i] + v, -32767, 32767);   /* (after the limiter: kept in Q15) */
                R[i] = clampi(R[i] + v, -32767, 32767);
            }
        for (i = 0; i < CHUNK; i++) {
            int32_t a = L[i] < 0 ? -L[i] : L[i];
            if ((uint32_t)a > mpk)
                mpk = (uint32_t)a;
            out[2u * (c + i)] += L[i];
            out[2u * (c + i) + 1u] += R[i];
        }
    }
    for (t = 0; t < NTRK; t++) {
        level[t] = tpeak[t];
        tcost[t] = tcost_n[t];
    }
    level[NTRK] = (uint16_t)(mpk > 65535u ? 65535u : mpk);
    audio_us = (fm1_ticks() - t0) / FM1_TICKS_PER_US;
    governor(audio_us);
}
