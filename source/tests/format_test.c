/* SPDX-License-Identifier: GPL-3.0-only */
/* KAWA's project format on this computer (tests/run_format_test.sh): projects saved by KAWA 0.2 (format 4,
 * tests/fixtures/, written by the 0.2 firmware's own prj_save) load into format 5 as they were, a damaged one
 * is refused, and a format-6 project with every new field comes back from its slot byte for byte; (Gabare 0.11) a
 * format-5 song (0.10's) loads with no column shared and its mutes in every scene, and broken scenes are mended;
 * (Gabare 0.12) eight slots, and the factory sounds kept as a rank among their engine's. */
#define main kawa_host_main
#include "../firmware/src/kawa.c"
#undef main

static int fails;
#define CHECK(c, ...) do { if (!(c)) { printf("FAIL  " __VA_ARGS__); printf("\n"); fails++; } } while (0)

static int slot_from(uint32_t k, const char *path)
{
    FILE *f = fopen(path, "rb");
    size_t n;
    if (!f) { printf("FAIL  cannot open %s\n", path); fails++; return -1; }
    memset(host_flash[k], 0xFF, SLOT_SIZE);
    n = fread(host_flash[k], 1, SLOT_SIZE, f);
    fclose(f);
    return (int)n;
}

static void v6_defaults_check(const char *what, uint32_t mute)   /* (Gabare 0.11) a song from before the scenes */
{
    uint32_t p, t;
    for (p = 0; p < NPAT; p++) {
        for (t = 0; t < NTRK; t++)
            CHECK(prj.scn_src[p][t] == p, "%s: pattern %u track %u shares a column", what, p + 1u, t + 1u);
        CHECK(prj.scn_mute[p] == mute, "%s: pattern %u's mutes %02X, want %02X", what, p + 1u, prj.scn_mute[p], mute);
    }
    CHECK(!prj.mute, "%s: the song-wide mute stays", what);
}

static void v5_defaults_check(const char *what)
{
    uint32_t t, i;
    v6_defaults_check(what, 0);
    for (t = 0; t < NTRK; t++) {
        CHECK(!prj.tbl[t].on && prj.tbl[t].speed == 6u && prj.tbl[t].len == 4u, "%s: track %u's table not off", what, t + 1u);
        CHECK(prj.sed[t].start == 0u && prj.sed[t].end == 65535u && prj.sed[t].gain == 256u && !prj.sed[t].manual &&
              !prj.sed[t].rev && !prj.sed[t].norm, "%s: track %u's sample edit not whole", what, t + 1u);
        for (i = 0; i < 16u; i++)
            CHECK(prj.sed[t].sl[i] == i * 4096u, "%s: track %u's slice %u not even", what, t + 1u, i + 1u);
    }
    CHECK(!prj.grv.on, "%s: the groove is on", what);
}

int main(void)
{
    static project_t want;
    uint32_t p, r, t, k;
    int n;
    /* 1. the demo, saved by 0.2 */
    n = slot_from(1, "tests/fixtures/demo-v4.kawa");
    CHECK(n == 26248, "demo-v4: %d bytes, not 26248", n);
    CHECK(slot_valid(1, 0) == 4, "demo-v4: not seen as format 4");
    prj_demo();
    want = prj;
    want.bpm = 160;                             /* (the demo saved by 0.2 ran at 160; the demo now opens at 120) */
    prj_new();
    CHECK(prj_load(1) == 0, "demo-v4: refused");
    CHECK(prj.version == PRJ_VERSION, "demo-v4: still format %u", prj.version);
    CHECK(!memcmp(prj.name, want.name, 16), "demo-v4: the name");
    CHECK(prj.bpm == want.bpm && prj.song_len == want.song_len &&
          !memcmp(prj.song, want.song, want.song_len * sizeof prj.song[0]), "demo-v4: the song");
    CHECK(!memcmp(prj.snd, want.snd, sizeof prj.snd) && !memcmp(prj.fmp, want.fmp, sizeof prj.fmp), "demo-v4: the sounds");
    CHECK(!memcmp(prj.pat, want.pat, sizeof prj.pat), "demo-v4: the patterns are not the demo's");
    v5_defaults_check("demo-v4");
    printf("1. the demo saved by KAWA 0.2 loads as it was: %s\n", fails ? "NO" : "ok");
    /* 2. every trick and value of 0.2, on every track */
    n = slot_from(2, "tests/fixtures/tricks-v4.kawa");
    CHECK(prj_load(2) == 0, "tricks-v4: refused");
    for (r = 0, k = 0; r < NROW; r++)
        for (t = 0; t < NTRK; t++, k++) {
            const cell_t *c = &prj.pat[r % NPAT].c[r][t];
            uint32_t fx = k % 16u, note = k % 3u ? 40u + k % 60u : (k % 2u ? NOTE_OFF : 0u);
            int32_t fxv = clampi((int32_t)(k % 31u) - 15, FXD[fx].lo, FXD[fx].hi);
            CHECK(c->note == note && c->vol == 1u + k % 15u && c->fx == fx && (int8_t)c->fxv == fxv && !c->fx2 && !c->fxv2,
                  "tricks-v4: pattern %u row %u track %u: %u %u %u %d %u, want %u %u %u %d", r % NPAT + 1u, r + 1u, t + 1u,
                  c->note, c->vol, c->fx, (int8_t)c->fxv, c->fx2, note, 1u + k % 15u, fx, fxv);
        }
    for (p = 0; p < NPAT; p++)
        CHECK(prj.pat[p].len == 1u + p % 32u && prj.pat[p].live[p % NROW] == 1u + p, "tricks-v4: pattern %u's length, LIVE",
              p + 1u);
    v5_defaults_check("tricks-v4");
    printf("2. every 0.2 trick and value, every track, the LIVE lanes and lengths: %s\n", fails ? "NO" : "ok");
    /* 3. a damaged 0.2 project is refused (the CRC) */
    host_flash[2][700] ^= 0x10u;
    CHECK(slot_valid(2, 0) == 0 && prj_load(2) != 0, "tricks-v4 damaged: loaded");
    printf("3. a damaged 0.2 project is refused: %s\n", fails ? "NO" : "ok");
    /* 4. format 6 round trip: the second column, the tables, the sample edits, the groove, (0.11) the scenes */
    prj_demo();
    scn_link(2, 4, 0);                          /* (pattern 3 plays pattern 1's drums, pattern 5 too) */
    scn_link(4, 4, 2);
    scn_link(6, 0, 1);
    prj.scn_mute[1] = 0x05;
    prj.scn_mute[6] = 0x20;
    prj.pat[3].c[5][2].fx2 = FX_HOP;
    prj.pat[3].c[5][2].fxv2 = 7;
    prj.pat[4].c[31][5].fx2 = FX_END;
    prj.pat[0].c[0][0].fx2 = FX_VIB;
    prj.pat[0].c[0][0].fxv2 = 9;
    for (t = 0; t < NTRK; t++) {
        prj.tbl[t].on = 1;
        prj.tbl[t].speed = (uint8_t)(1u + t * 3u);
        prj.tbl[t].len = (uint8_t)(3u + t);
        prj.tbl[t].loop = (uint8_t)(t % 3u);
        for (k = 0; k < NTSTEP; k++) {
            prj.tbl[t].s[k].tr = (int8_t)((int32_t)(k * 3u % 25u) - 12);
            prj.tbl[t].s[k].vol = (uint8_t)(k % 16u);
            prj.tbl[t].s[k].fx = (uint8_t)(k % TB_N);
            prj.tbl[t].s[k].fxv = (int8_t)clampi((int32_t)k - 7, TBD[k % TB_N].lo, TBD[k % TB_N].hi);
        }
    }
    prj.sed[5].start = 4000;
    prj.sed[5].end = 60000;
    prj.sed[5].manual = 1;
    for (k = 0; k < 16u; k++) prj.sed[5].sl[k] = (uint16_t)(4000u + k * 3500u);
    prj.sed[5].rev = 1;
    prj.sed[5].norm = 1;
    prj.sed[5].gain = 700;
    prj.grv.on = 1;
    prj.grv.len = 3;
    prj.grv.tick[0] = 8; prj.grv.tick[1] = 4; prj.grv.tick[2] = 6;
    for (t = 0; t < NTRK; t++)                  /* ((Gabare 0.14) each track's P600 panel, all different */
        for (k = 0; k < P6_N; k++)
            prj.p6[t][k] = (int8_t)((k * 37u + t * 11u) % (uint32_t)(P6D[k].hi + 1));
    prj.snd[2].engine = E_P600;
    prj_sanitize();
    CHECK(prj_save(3) == 0, "v5: the save failed");
    want = prj;                                 /* (as saved: its slot, its CRC) */
    CHECK(slot_valid(3, 0) == 7, "v7: not seen as format 7");
    prj_new();
    CHECK(prj_load(3) == 0, "v6: refused");
    for (k = 0; k < sizeof prj && ((uint8_t *)&prj)[k] == ((uint8_t *)&want)[k]; k++)
        ;
    CHECK(k == sizeof prj, "v6: did not come back as it was (byte %u of %u)", k, (unsigned)sizeof prj);
    CHECK(prj.scn_src[2][4] == 0 && prj.scn_src[4][4] == 0 && prj.scn_src[0][4] == 0 && prj.scn_src[6][0] == 1 &&
          prj.scn_src[3][4] == 3 && !memcmp(&prj.pat[4].c[0][4], &prj.pat[0].c[0][4], sizeof(cell_t)),
          "v6: the scenes are not as saved");
    printf("4. format 7 (two columns, tables, sample edits, groove, scenes, P600 panels) comes back byte for byte: %s\n",
           fails ? "NO" : "ok");
    /* 4b. (Gabare 0.14) a format-6 song (0.11 .. 0.13's): as it was, an empty P600 panel on each track */
    {
        uint32_t body = (uint32_t)((uint8_t *)prj.p6 - (uint8_t *)&prj), crc, i;
        static project_t v6;
        prj_demo();
        v6 = prj;
        v6.version = 6;
        crc = ~crc_step(0xFFFFFFFFu, (const uint8_t *)&v6, body);
        memset(host_flash[2], 0xFF, SLOT_SIZE);
        memcpy(host_flash[2], &v6, body);
        memcpy(host_flash[2] + body, &crc, 4);
        want = prj;
        CHECK(slot_valid(2, 0) == 6, "v6: not seen as format 6");
        prj_new();
        for (t = 0; t < NTRK; t++) memset(prj.p6[t], 0x55, P6_N);
        CHECK(prj_load(2) == 0, "v6: refused");
        CHECK(prj.version == PRJ_VERSION, "v6: still format %u", prj.version);
        CHECK(!memcmp(prj.pat, want.pat, sizeof prj.pat) && !memcmp(prj.snd, want.snd, sizeof prj.snd) &&
              !memcmp(prj.scn_src, want.scn_src, sizeof prj.scn_src), "v6: not as it was");
        for (t = 0; t < NTRK; t++)
            for (i = 0; i < P6_N; i++)
                CHECK(prj.p6[t][i] == P6_INIT[i], "v6: track %u's P600 value %u is %d", t + 1u, i, prj.p6[t][i]);
        printf("4b. a format-6 song (0.11 .. 0.13) loads as it was, an empty P600 panel on each track: %s\n", fails ? "NO" : "ok");
    }
    /* 5. (Gabare 0.11) a format-5 song (0.10's, with mutes): every column its own, its mutes in each scene, as it was */
    {
        uint32_t body = (uint32_t)((uint8_t *)prj.scn_src - (uint8_t *)&prj), crc;
        static project_t v5;
        prj_demo();
        prj.mute = 0x12;
        v5 = prj;
        v5.version = 5;
        crc = ~crc_step(0xFFFFFFFFu, (const uint8_t *)&v5, body);
        memset(host_flash[2], 0xFF, SLOT_SIZE);
        memcpy(host_flash[2], &v5, body);
        memcpy(host_flash[2] + body, &crc, 4);
        want = prj;
        CHECK(slot_valid(2, 0) == 5, "v5: not seen as format 5");
        prj_new();
        CHECK(prj_load(2) == 0, "v5: refused");
        CHECK(prj.version == PRJ_VERSION, "v5: still format %u", prj.version);
        CHECK(!memcmp(prj.pat, want.pat, sizeof prj.pat) && !memcmp(prj.snd, want.snd, sizeof prj.snd) &&
              !memcmp(&prj.grv, &want.grv, sizeof prj.grv), "v5: not as it was");
        v6_defaults_check("v5", 0x12);
        printf("5. a format-5 song (0.10) loads with no column shared, its mutes in every scene: %s\n", fails ? "NO" : "ok");
    }
    /* 6. (Gabare 0.11) broken scenes (a group pointing at a pattern that is not its own, a pattern out of range, rows
     * that differ) are mended at load: the column is its own again, or gets its group's rows */
    prj_demo();
    scn_link(3, 1, 0);
    scn_link(4, 2, 1);                          /* (pattern 5 plays pattern 2's: it stands for no group) */
    prj.scn_src[5][2] = 4;                      /* (so 6 gets its own column back) */
    prj.scn_src[6][3] = 200;
    prj.pat[3].c[0][1].note = 99;               /* (differs from pattern 1's: 1's rows win) */
    prj.scn_mute[2] = 0xFF;
    prj_sanitize();
    CHECK(prj.scn_src[5][2] == 5 && prj.scn_src[6][3] == 6 && prj.scn_src[3][1] == 0 && prj.scn_src[4][2] == 1, "mend: the groups");
    CHECK(!memcmp(&prj.pat[3].c[0][1], &prj.pat[0].c[0][1], sizeof(cell_t)), "mend: the shared rows");
    CHECK(prj.scn_mute[2] == 0x3F, "mend: mutes past track 6");
    printf("6. broken scenes are mended at load: %s\n", fails ? "NO" : "ok");
    /* 7. (Gabare 0.12) eight slots, KAWA's sample area taken: the last one (7) keeps a song, the others stay as they were */
    {
        static uint8_t before[NSLOT][SLOT_SIZE];
        char nm[17];
        CHECK(NSLOT == 8u && STORE_LO + NSLOT * SLOT_SIZE == DX_AT, "slots: %u, ending at 0x%X (DX7 bank at 0x%X)", NSLOT,
              (unsigned)(STORE_LO + NSLOT * SLOT_SIZE), (unsigned)DX_AT);
        prj_demo();
        memset(prj.name, 0, sizeof prj.name);
        str_cat(prj.name, "SLOT SEPT");
        prj_sanitize();                         /* (as a load leaves it: the chain's empty entries) */
        memcpy(before, host_flash, sizeof before);
        CHECK(prj_save(7) == 0, "slot 7: the save failed");
        want = prj;
        for (k = 0; k < 7u; k++)
            CHECK(!memcmp(host_flash[k], before[k], SLOT_SIZE), "slot 7: slot %u changed", k);
        nm[0] = 0;
        CHECK(slot_valid(7, nm) == (int)PRJ_VERSION && !strcmp(nm, "SLOT SEPT"), "slot 7: not seen (%s)", nm);
        memset(host_flash[6], 0x5A, SLOT_SIZE);  /* (an old KAWA sample's bytes: an empty slot) */
        CHECK(slot_valid(6, 0) == 0, "slot 6: an old sample reads as a song");
        prj_new();
        CHECK(prj_load(7) == 0, "slot 7: refused");
        for (k = 0; k < sizeof prj && ((uint8_t *)&prj)[k] == ((uint8_t *)&want)[k]; k++)
            ;
        CHECK(k == sizeof prj, "slot 7: did not come back as it was (byte %u of %u)", k, (unsigned)sizeof prj);
    }
    printf("7. eight slots: slot 7 saved and loaded, the others untouched, an old sample is an empty slot: %s\n", fails ? "NO" : "ok");
    /* 8. (Gabare 0.12) a song keeps each sound's rank among its engine's: every factory sound comes back from a slot as
     * itself (no '*'), and a song written before (its byte an index in the whole list) finds its sound by its settings */
    {
        uint32_t bad = 0, old = 0;
        for (k = 0; k < NPRESET; k++) {
            uint32_t tr = PRESETS[k].engine == E_FM ? 1u : 0u;   /* (a new song's FM track) */
            prj_new();
            sound_preset(tr, k);
            if (prj.snd[tr].preset != preset_rank(k) || snd_preset(tr) != k) bad++;
            CHECK(prj_save(5) == 0, "ranks: the save failed");
            prj_new();
            CHECK(prj_load(5) == 0, "ranks: refused");
            if (strcmp(PRESETS[snd_preset(tr)].name[0], PRESETS[k].name[0]) || !sound_is_preset(tr)) {
                printf("  %s (%u): back as %s%s\n", PRESETS[k].name[0], k, PRESETS[snd_preset(tr)].name[0],
                       sound_is_preset(tr) ? "" : "*");
                bad++;
            }
            prj.snd[tr].preset = (uint8_t)(k & 0xFFu);   /* (as an older song: an index in the whole list) */
            prj_sanitize();
            if (strcmp(PRESETS[snd_preset(tr)].name[0], PRESETS[k].name[0]) || !sound_is_preset(tr)) old++;
        }
        CHECK(!bad && !old, "ranks: %u sounds lost, %u from an older song", bad, old);
        printf("8. the %u factory sounds come back from a slot as themselves, and from an older song: %s\n", (unsigned)NPRESET,
               fails ? "NO" : "ok");
    }
    printf("sizes: cell %u B, pattern %u B, project %u B of a %u B slot\n", (unsigned)sizeof(cell_t),
           (unsigned)sizeof(pat_t), (unsigned)sizeof(project_t), SLOT_SIZE);
    if (fails) { printf("format_test: %d failures\n", fails); return 1; }
    printf("format_test: passed\n");
    return 0;
}
