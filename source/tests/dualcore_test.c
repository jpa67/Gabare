/* SPDX-License-Identifier: GPL-3.0-only */
/* (Gabare 0.10) The second core (kawa_seq.c app_audio, hal/fm1_cpu1.h) on the computer, after Felucca 1.8.1's
 * tests/dualcore_test.c. Six tracks of every engine, each with what keeps state of its own while it renders: a track
 * effect, the SAT send, the LFO's S&H (its own generator), ACC chords (the light engines' extra voices, the FM's chord
 * notes), PHASE's FOLD switched on under a sounding note (its crossfade lines), PHYS's MODEL changed under one (its
 * reseed), VOICE's breath; then the demo song through the sequencer. Each scene is rendered on one core, and again
 * with a thread as core 1 (tests/c1_host.h) taking every split of the tracks in turn, the firmware's own choice
 * (trk_split) and fixed splits. The outputs must be bit for bit the same; built with -fsanitize=thread
 * (tests/run_dualcore_test.sh), nothing two tracks share may be touched by both at once.
 *   build/dualcore/dualcore_test          SCENE=text: only the scenes whose name holds it */
#include "c1_host.h"
#define main kawa_host_main
#include "../firmware/src/kawa.c"
#undef main
#include <stdio.h>
#include <sys/wait.h>
#include <unistd.h>

#define BLK 256u
#define SECS 4u

typedef struct { const char *name; uint8_t eng[NTRK]; uint8_t demo; } scen_t;
static const scen_t SCENES[] = {
    {"light: PULSE WAVE FM KIT ANALOG DIGITAL", {E_PULSE, E_WAVE, E_FM, E_KIT, E_ANALOG, E_DIGI}, 0},
    {"skiff: PHASE LOFI VOICE TRIO WHEEL STRING", {E_PHASE, E_LOFI, E_VOICE, E_TRIO, E_WHEEL, E_STRING}, 0},
    {"heavy: PHYS x4 ADD NOISE", {E_PHYS, E_PHYS, E_PHYS, E_PHYS, E_ADD, E_NOISE}, 0},
    {"twins: PHASE x3 VOICE x3", {E_PHASE, E_VOICE, E_PHASE, E_VOICE, E_PHASE, E_VOICE}, 0},
    {"clipper: ACID JUNO ENSEMBLE VPS MACRO x2", {E_ACID, E_JUNO, E_ENSEMBLE, E_VPS, E_MACRO, E_MACRO}, 0},   /* (Gabare 0.13) */
    {"the demo song, sequenced", {0}, 1},
};

static void c1h_costs(void)                         /* (c1_host.h "auto") the heavier engines cost more */
{
    uint32_t t;
    for (t = 0; t < NTRK; t++)
        tcost[t] = 1000u + prj.snd[t].engine * 700u + (prj.snd[t].engine == E_PHYS ? 6000u : 0u);
}

static void scene_setup(const scen_t *sc)
{
    uint32_t t;
    prj_new();
    if (sc->demo) {
        prj_demo();
        sq_req = 1;
        return;
    }
    for (t = 0; t < NTRK; t++) {
        int8_t *p;
        sound_preset(t, preset_first(sc->eng[t]));
        p = prj.snd[t].p;
        p[P_VOL] = 13;
        p[P_PAN] = (int8_t)((int32_t)t * 3 - 7);
        p[P_ECHO] = (int8_t)(4 + t);
        p[P_VERB] = (int8_t)(9 - t);
        p[P_FXT] = (int8_t)((t * 3u + 1u) % FXT_N);  /* a track effect on most (its own state, tk[t].fx) */
        p[P_FXA] = 9;
        p[P_FXB] = 7;
        p[P_FXM] = 12;
        if (t == 0u || t == 4u) {                    /* S&H on the pitch: the LFO's own generator */
            p[P_LFOW] = 4;
            p[P_LFOD] = LFD_PITCH;
            p[P_LFOA] = 8;
            p[P_LFOR] = 9;
        }
        if (t == 3u) {
            p[P_LFOW] = 0;
            p[P_LFOD] = LFD_PAN;
            p[P_LFOA] = 12;
            p[P_LFOR] = 6;
        }
        if (sc->eng[t] == E_PHASE)
            p[P_S7] = 0;                             /* FOLD off: switched on under the note (phase_xfade) */
    }
    prj.snd[2].sat = 9;                              /* the SAT send */
}

static void scene_events(const scen_t *sc, uint32_t ms0, uint32_t ms1)   /* what happens in [ms0, ms1) */
{
    uint32_t t, k;
    if (sc->demo)
        return;
    for (t = 0; t < NTRK; t++) {
        uint32_t on = 100u + 250u * t, base = sc->eng[t] == E_KIT ? 1u : 40u + 4u * t;
        int chord = sc->eng[t] <= E_FM || sc->eng[t] == E_ANALOG || sc->eng[t] == E_DIGI || sc->eng[t] == E_TRIO;
        for (k = 0; k < 3u; k++) {
            uint32_t at = on + 700u * k;
            if (at >= ms0 && at < ms1)
                ev_push(EV_ON, t, base + (sc->eng[t] == E_KIT ? 5u * k : 7u * k), 12u + k,
                        chord && k != 1u ? FX_CHORD : FX_NONE, 1u + k);
        }
        if (on + 2600u >= ms0 && on + 2600u < ms1)
            ev_push(EV_OFF, t, base + (sc->eng[t] == E_KIT ? 10u : 14u), 0, 0, 0);
        if (on + 400u >= ms0 && on + 400u < ms1) {   /* under the sounding note */
            if (sc->eng[t] == E_PHASE)
                prj.snd[t].p[P_S7] = 90;             /* FOLD on: the crossfade lines */
            if (sc->eng[t] == E_PHYS)
                prj.snd[t].p[P_S0] = (int8_t)((prj.snd[t].p[P_S0] + 40) % 128);   /* MODEL: the reseed */
        }
    }
}

typedef struct { uint64_t hash; uint32_t taken, peak; } result_t;

static result_t render(const scen_t *sc, int dual, const char *mask)
{
    result_t r = {0xCBF29CE484222325ull, 0, 0};
    static int32_t o[2u * BLK];
    uint32_t b, i, nb = SECS * FS / BLK;
    c1h_off = !dual;
    if (mask)
        setenv("C1_MASK", mask, 1);
    scene_setup(sc);
    for (b = 0; b < nb; b++) {
        uint32_t ms0 = b * BLK * 1000u / FS, ms1 = (b + 1u) * BLK * 1000u / FS;
        scene_events(sc, ms0, ms1);
        for (i = 0; i < 2u * BLK; i++)
            o[i] = 0;
        app_audio(o, BLK);
        for (i = 0; i < 2u * BLK; i++) {
            uint32_t a = (uint32_t)(o[i] < 0 ? -o[i] : o[i]);
            if (a > r.peak) r.peak = a;
            r.hash = (r.hash ^ (uint32_t)o[i]) * 0x100000001B3ull;
        }
    }
    r.taken = c1h_taken;
    return r;
}

static result_t render_apart(const scen_t *sc, int dual, const char *mask)   /* in a child: every run from the start */
{
    result_t r = {0, 0, 0};
    int fd[2], st;
    pid_t pid;
    if (pipe(fd))
        return r;
    fflush(stdout);
    pid = fork();
    if (pid == 0) {
        close(fd[0]);
        r = render(sc, dual, mask);
        if (write(fd[1], &r, sizeof r) != (ssize_t)sizeof r)
            _exit(2);
        _exit(0);
    }
    close(fd[1]);
    if (read(fd[0], &r, sizeof r) != (ssize_t)sizeof r)
        r.hash = 0;
    close(fd[0]);
    waitpid(pid, &st, 0);
    if (!WIFEXITED(st) || WEXITSTATUS(st))
        r.hash = 0;
    return r;
}

int main(void)
{
    static const char *const MASKS[] = {"rot", "auto", "1", "42", "21", "63"};
    const char *only = getenv("SCENE");
    uint32_t s, m, fails = 0, runs = 0;
    for (s = 0; s < NELEM(SCENES); s++) {
        const scen_t *sc = &SCENES[s];
        result_t ref;
        if (only && !strstr(sc->name, only))
            continue;
        ref = render_apart(sc, 0, 0);
        printf("%s: one core %016llx, peak %u\n", sc->name, (unsigned long long)ref.hash, ref.peak);
        if (!ref.hash || ref.peak < 1000u) {
            printf("  FAIL: the reference did not render (or is silent)\n");
            fails++;
            continue;
        }
        for (m = 0; m < NELEM(MASKS); m++) {
            result_t r = render_apart(sc, 1, MASKS[m]);
            int ok = r.hash == ref.hash && r.taken > 0u;
            runs++;
            printf("  %-5s %016llx, %u chunks on the thread: %s\n", MASKS[m], (unsigned long long)r.hash, r.taken,
                   ok ? "ok" : "FAIL");
            fails += !ok;
        }
    }
    if (fails) {
        printf("dualcore_test: FAILED (%u)\n", fails);
        return 1;
    }
    printf("dualcore_test: passed (%u runs on two cores, bit for bit one core's)\n", runs);
    return 0;
}
