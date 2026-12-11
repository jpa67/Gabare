#!/usr/bin/env node
// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Omnipotard
/* Test of install/websamples.js as Gabare's dx7.html uses it: a DX7 bank (a 32-voice .syx) read in the browser and sent
 * to the FM-1 over Web MIDI (DX BEGIN, DX WRITE x 16, DX END of firmware/src/kawa_sysex.c). KAWA's sample importer
 * (samples.html) is gone: Gabare has no sample slots since 0.9, and its firmware refuses KAWA's sample commands.
 * No hardware, no browser, no package to install: plain Node (18+).
 *
 *   node source/tests/websamples_test.js [part of a test's name]
 *
 * What it runs (the page's own code, with the delays shortened):
 *   1. the wire and the file: pack7 / unpack7 / CRC-32 against the firmware's own ways (ported in kawa_sysex_mock.js),
 *      frames and replies, parseDx7 on bulk dumps and raw banks (and every way a file is refused), parseInfo on
 *      Gabare's INFO and on KAWA's;
 *   2. against a simulated FM-1 (MockFm1) on a simulated Web MIDI (MockMidi), both in tests/kawa_sysex_mock.js. MockFm1
 *      is a port of Gabare's kawa_sysex.c written from the C code, not from the page: the USB-MIDI SysEx intake (usb.c),
 *      the frame decoder, the session, the NOR flash of the bank's sector, the bank checked at DX END (whole, its CRC-32,
 *      7-bit bytes, a name). It records every refusal it gives; the good paths must have none. Success, a second bank,
 *      a KAWA FM-1 (refused before anything is sent), the FM-1 playing, an unknown flash chip, a flash error, a corrupted
 *      byte, lost replies and late duplicates, a cable cut, a device gone mute, a cancel, split SysEx and clock noise,
 *      and every way the connection itself fails;
 *   3. dx7.html itself, as text: it loads install/websamples.js and uses what this file tests;
 *   4. with a C compiler on the PATH: the REAL firmware code (firmware/src/kawa.c built as the host simulator,
 *      tests/host.c) receives the page's frames, and its replies are read back, and compared with MockFm1's.
 * Exit code 0 when everything passed. SKIPPED lines say what could not run here (KAWA_REQUIRE_ALL=1 makes them fail).
 * What this is not: a real browser (Chrome's Web MIDI, the file picker) and a real FM-1. */
"use strict";
const assert = require("node:assert/strict");
const fs = require("node:fs");
const os = require("node:os");
const path = require("node:path");
const cp = require("node:child_process");

const ROOT = path.join(__dirname, "..", "..");
const K = require(path.join(ROOT, "install", "websamples.js"));

// the page's delays, shortened (what the page uses is the table in `REAL`)
const REAL = Object.assign({}, K.DELAY);
Object.assign(K.DELAY, { open: 2, portopen: 250, tries: 2, info: 120, list: 120, begin: 250, write: 120, end: 250, erase: 250 });

const tests = [];
const test = (name, fn, needs) => tests.push({ name, fn, needs });
const hex = u8 => Buffer.from(u8).toString("hex");
const sleep = ms => new Promise(r => setTimeout(r, ms));

const {
    MockFm1, MockMidi, DX_SIZE, DX_CHUNK, CMD, OK, EARGS, EBUSY, EFLASH, ECRC, ESTATE, cPack7, cUnpack7, cCrc, dxValid,
} = require("./kawa_sysex_mock.js");

// ------------------------------------------------------------------------------------------ banks ---

function rng(seed) {                                   // mulberry32
    let a = seed >>> 0;
    return () => {
        a = (a + 0x6D2B79F5) >>> 0;
        let t = a;
        t = Math.imul(t ^ (t >>> 15), t | 1);
        t ^= t + Math.imul(t ^ (t >>> 7), t | 61);
        return ((t ^ (t >>> 14)) >>> 0) / 4294967296;
    };
}
/* 4096 bytes in the DX7's packed 32-voice format: 7-bit bytes, each voice's name in its last 10 bytes */
function makeBank(seed, name = k => `VOICE ${String(k + 1).padStart(2, "0")}`) {
    const r = rng(seed), b = new Uint8Array(DX_SIZE);
    for (let i = 0; i < DX_SIZE; i++) b[i] = Math.floor(r() * 128);
    for (let k = 0; k < 32; k++) {
        const n = (name(k) + " ".repeat(10)).slice(0, 10);
        for (let i = 0; i < 10; i++) b[k * 128 + 118 + i] = n.charCodeAt(i) & 0x7F;
    }
    return b;
}
const checksum = data => (128 - (data.reduce((s, x) => s + x, 0) & 0x7F)) & 0x7F;
/* the bulk dump a DX7 (or Dexed) sends: F0 43 0n 09 20 00, the 4096 bytes, the checksum, F7 (4104 bytes) */
const syx = (data, ch = 0) => Uint8Array.from([0xF0, 0x43, ch & 0x0F, 0x09, 0x20, 0x00, ...data, checksum(data), 0xF7]);
const BANK = makeBank(1), BANK2 = makeBank(2, k => `OTHER ${k}`);
const rawFrame = (cmd, payload = []) => Uint8Array.from([0xF0, 0x7D, 0x4B, 0x57, cmd, ...K.pack7(payload), 0xF7]);   // (any command byte)
const dxRead = off => rawFrame(CMD.DXREAD, [0, off & 255, (off >> 8) & 255, 0]);
/* the frames sendDx7 must send for a bank, built here from kawa_sysex.c's description, not from the page */
function dxFrames(data) {
    const out = [K.frame("DXBEGIN", [0])];
    for (let off = 0; off < DX_SIZE; off += 256) out.push(K.frame("DXWRITE", [0, off & 255, off >> 8, 0, ...data.subarray(off, off + 256)]));
    const c = cCrc(data);
    out.push(K.frame("DXEND", [0, c & 255, (c >>> 8) & 255, (c >>> 16) & 255, c >>> 24]));
    return out;
}

// ------------------------------------------------------------------------------------------ the simulators ---

async function bench(devOpts = {}, midiOpts = {}, name = "FM-1") {
    const midi = new MockMidi(midiOpts), dev = new MockFm1(devOpts);
    midi.add(dev, name);
    const nav = { requestMIDIAccess: o => midi.request(o) };
    return { midi, dev, nav, connect: o => K.connect(Object.assign({ nav }, o)) };
}
async function withFm1(devOpts, fn, midiOpts) {
    const b = await bench(devOpts, midiOpts);
    const fm1 = await b.connect();
    try { return await fn(fm1, b); } finally { await fm1.close().catch(() => {}); }
}
async function rejects(p, code, props) {
    let err = null;
    try { await p; } catch (e) { err = e; }
    assert.ok(err, "expected an error " + code + ", got success");
    assert.ok(err instanceof K.KawaError, "not a KawaError: " + (err && err.stack));
    assert.equal(err.code, code, `expected ${code}, got ${err.code}: ${err.message}`);
    for (const [k, v] of Object.entries(props || {})) assert.deepEqual(err[k], v, `${code}.${k}`);
    return err;
}
const noBad = dev => { assert.deepEqual(dev.violations, [], "the mock saw a protocol violation"); assert.deepEqual(dev.refusals, [], "the mock refused a frame"); };
const dxSeen = dev => dev.seen.filter(s => s.cmd >= 16 && s.cmd <= 19);
const sameBank = (got, want, what) => assert.ok(got && Buffer.from(got).equals(Buffer.from(want)), what || "the FM-1 does not hold the bank");

// ====================================================================================================================
// 1. the wire and the file
// ====================================================================================================================

test("pack7 / unpack7 / CRC-32 are the firmware's (kw_pack7, kw_unpack7, crc_step); frames and replies", () => {
    const r = rng(7);
    for (const n of [0, 1, 2, 6, 7, 8, 13, 36, 64, 69, 100, 255, 256, 260, 300, 4096]) {
        const b = Uint8Array.from({ length: n }, () => Math.floor(r() * 256));
        const p = K.pack7(b);
        assert.deepEqual(Array.from(p), cPack7(b, n), "pack7 " + n);
        assert.ok(p.every(x => x < 0x80));
        const u = cUnpack7(p, 300);
        assert.deepEqual(Array.from(K.unpack7(p)).slice(0, 300), Array.from(u.buf.subarray(0, Math.min(n, 300))), "unpack7 " + n);
        assert.equal(K.crc32(b), cCrc(b), "crc32 " + n);
    }
    assert.equal(K.crc32(new TextEncoder().encode("123456789")), 0xCBF43926);   // CRC-32 (zlib) check value
    assert.deepEqual([K.CMD.DXBEGIN, K.CMD.DXWRITE, K.CMD.DXEND], [16, 17, 18]);
    // a DX WRITE is the biggest frame: 260 bytes, under the decoder's 300 and usb.c's 640
    const big = K.frame("DXWRITE", [0, 0, 0x0F, 0, ...new Array(256).fill(0x7F)]);
    assert.ok(big.length <= 6 + Math.ceil(300 * 8 / 7) && big.length < 640);
    for (const c of ["INFO", "DXBEGIN", "DXWRITE", "DXEND"]) {
        const f = K.frame(c, [0, 1, 2]);
        assert.deepEqual(Array.from(f.subarray(0, 5)), [0xF0, 0x7D, 0x4B, 0x57, K.CMD[c]], c);   // never the bootloader's or updater's keys
        assert.equal(f[f.length - 1], 0xF7);
        assert.deepEqual(K.parseReply(f), { cmd: K.CMD[c], body: Uint8Array.of(0, 1, 2) });
    }
    assert.equal(K.parseReply(Uint8Array.of(0xF0, 0x7D, 0x4B, 0x57, 1, 0xF7)), null, "an empty reply");
    assert.equal(K.parseReply(Uint8Array.of(0xF0, 0x7E, 0x4B, 0x57, 1, 0, 0xF7)), null, "not KAWA's id");
    assert.throws(() => K.frame(19, []), e => e.code === "badargs");          // the page never reads the bank back
});

test("parseDx7: a bulk dump (anywhere in the file, any channel) or the 4096 bytes alone; 32 names", () => {
    const want = Array.from({ length: 32 }, (_, k) => `VOICE ${String(k + 1).padStart(2, "0")}`);
    let b = K.parseDx7(syx(BANK));
    sameBank(b.data, BANK, "the data of a bulk dump");
    assert.deepEqual(b.names, want);
    assert.equal(b.data.length, K.DX_SIZE);
    for (const ch of [0, 5, 15]) sameBank(K.parseDx7(syx(BANK, ch)).data, BANK, "channel " + ch);
    // other SysEx before it (a single voice, an F0 43 that is not a bank), junk after: the first bank is taken
    const before = Uint8Array.from([0xF0, 0x43, 0x00, 0x00, 0x01, 0x1B, ...new Array(155).fill(1), 0, 0xF7, 0xF0, 0x43, 0x10, 0x09, 0x20, 0x00, 0xF7]);
    b = K.parseDx7(Uint8Array.from([...before, ...syx(BANK), ...syx(BANK2), 1, 2, 3]));
    sameBank(b.data, BANK, "the first bank of the file");
    b = K.parseDx7(BANK.buffer.slice(0));                                      // an ArrayBuffer, the raw 4096 bytes
    sameBank(b.data, BANK, "a raw bank");
    assert.notEqual(b.data.buffer, BANK.buffer, "a copy, not the file's buffer");
    // names: trailing spaces gone, a byte the FM-1 cannot show is a space, an empty name is "DX7"
    const odd = makeBank(3, k => (k === 0 ? "E.PIANO 1 " : k === 1 ? "A\x01B" : k === 2 ? "          " : "X"));
    b = K.parseDx7(syx(odd));
    assert.deepEqual(b.names.slice(0, 4), ["E.PIANO 1", "A B", "DX7", "X"]);
});

test("parseDx7 refuses what is not a 32-voice bank, in French, before anything is sent", () => {
    const why = (bytes, re) => {
        const e = (() => { try { K.parseDx7(bytes); } catch (x) { return x; } return null; })();
        assert.ok(e instanceof K.KawaError && e.code === "dx7", "not refused: " + re);
        assert.match(e.message, /^Ce fichier n'est pas une banque DX7 de 32 voix \(un \.syx de 4104 octets : F0 43 \.\. 09 20 00, 4096 octets, la somme, F7\)/);
        assert.match(e.message, re);
    };
    const bad = syx(BANK); bad[4102] ^= 1;
    why(bad, / : la somme de contrôle ne correspond pas\.$/);
    why(new Uint8Array(100), / : 100 octets, pas d'en-tête de banque\.$/);
    why(syx(BANK).subarray(0, 4000), / : 4000 octets, pas d'en-tête de banque\.$/);
    why(new Uint8Array(0), / : 0 octets/);
    const single = Uint8Array.from([0xF0, 0x43, 0x00, 0x00, 0x01, 0x1B, ...new Array(155).fill(1), 0, 0xF7]);   // one voice, not a bank
    why(single, /pas d'en-tête de banque/);
    const high = Uint8Array.from(BANK); high[1000] = 0x80;
    why(high, / : un octet de plus de 7 bits\.$/);
    const noName = Uint8Array.from(BANK); noName[118] = 0x10;
    why(noName, / : la première voix n'a pas de nom\.$/);
    // what the page accepts, the firmware accepts too (dx_valid)
    assert.ok(dxValid(K.parseDx7(syx(BANK)).data));
});

test("parseInfo: Gabare's INFO (GABARE, engines, the bank) and KAWA's (no GABARE: no bank can go there)", () => {
    const got = [];
    const g = new MockFm1();
    g.out = u => got.push(K.parseReply(u));
    g.receive(K.frame("INFO"));
    let i = K.parseInfo(got[0].body);
    assert.deepEqual(i, { version: "0.15", slots: 0, cap: 0, gabare: true, engines: 21, dx7: false });
    const withBank = new MockFm1({ bank: BANK });
    withBank.out = u => got.push(K.parseReply(u));
    withBank.receive(K.frame("INFO"));
    assert.equal(K.parseInfo(got[1].body).dx7, true);
    const kawa = new MockFm1({ kawa: true, version: "0.10" });
    kawa.out = u => got.push(K.parseReply(u));
    kawa.receive(K.frame("INFO"));
    i = K.parseInfo(got[2].body);
    assert.deepEqual(i, { version: "0.10", slots: 4, cap: 0x9000 - 0x100, gabare: false, engines: 0, dx7: false });
    assert.equal(K.parseInfo(Uint8Array.of(0, 0x41, 0x42, 0x43, 0x44, 0x30)), null, "not KAWA's magic");
    assert.equal(K.parseInfo(Uint8Array.of(1, 0x4B, 0x41, 0x57, 0x41)), null, "an error code");
    assert.equal(K.parseInfo(Uint8Array.of(0, 0x4B)), null, "too short");
});

// ====================================================================================================================
// 2. against the simulated FM-1
// ====================================================================================================================

test("MockFm1 is Gabare's kawa_sysex.c: hand-made bad DX frames are refused as the C refuses them", () => {
    const d = new MockFm1(), got = [];
    d.out = u => got.push(K.parseReply(u));
    const send = f => { d.receive(f); return got[got.length - 1].body; };
    const w = (off, n = 256, k = 0) => K.frame("DXWRITE", [k, off & 255, off >> 8, 0, ...BANK.subarray(off, off + n)]);
    assert.equal(send(w(0))[0], ESTATE, "DX WRITE without a session");
    assert.equal(send(K.frame("DXEND", [0, 1, 2, 3, 4]))[0], ESTATE, "DX END without a session");
    assert.equal(send(dxRead(0))[0], ESTATE, "DX READ without a bank");
    for (const c of [2, 3, 4, 5, 6]) assert.equal(send(rawFrame(c, [0]))[0], EARGS, "KAWA's sample command " + c);
    assert.equal(send(rawFrame(9, []))[0], EARGS, "an unknown command");
    assert.equal(send(K.frame("DXBEGIN", [1]))[0], EARGS, "bank 1: there is only bank 0");
    assert.equal(send(K.frame("DXBEGIN", []))[0], EARGS);
    assert.equal(send(K.frame("DXBEGIN", [0]))[0], OK);
    assert.equal(send(w(0, 256, 1))[0], EARGS, "DX WRITE bank 1");
    assert.equal(send(w(0x80))[0], EARGS, "DX WRITE not on 256");
    assert.equal(send(K.frame("DXWRITE", [0, 0, 0x10, 0, 1]))[0], EARGS, "DX WRITE past 4096");
    assert.equal(send(K.frame("DXWRITE", [0, 0, 0, 0]))[0], EARGS, "DX WRITE without data");
    assert.equal(send(w(256))[0], ESTATE, "DX WRITE out of order");
    assert.deepEqual(Array.from(send(w(0))), [OK, 0, 0, 0, 0]);
    assert.deepEqual(Array.from(send(w(0))), [OK, 0, 0, 0, 0], "the same frame again (its reply was lost): answered again");
    assert.equal(send(K.frame("DXEND", [0, 1, 2, 3]))[0], EARGS, "DX END without its CRC");
    assert.equal(send(K.frame("DXEND", [0, 1, 2, 3, 4]))[0], ECRC, "DX END before 4096 bytes");
    assert.equal(d.bank(), null);
    assert.ok(d.flash.every(x => x === 0xFF), "a bank that did not arrive whole is erased");
    // a whole bank with a wrong CRC, then one with a byte over 7 bits (and its right CRC), then the right one
    dxFrames(BANK).slice(0, -1).forEach(f => d.receive(f));
    assert.equal(send(K.frame("DXEND", [0, 1, 2, 3, 4]))[0], ECRC, "wrong CRC");
    const high = Uint8Array.from(BANK); high[7] = 0x90;
    dxFrames(high).forEach(f => d.receive(f));
    assert.equal(got[got.length - 1].body[0], ECRC, "not a bank (8-bit byte)");
    dxFrames(BANK).forEach(f => d.receive(f));
    assert.equal(got[got.length - 1].body[0], OK);
    sameBank(d.bank(), BANK);
    const rd = send(dxRead(64));
    assert.deepEqual(Array.from(rd.subarray(0, 5)), [OK, 0, 64, 0, 0]);
    assert.deepEqual(Array.from(rd.subarray(5)), Array.from(BANK.subarray(64, 128)));
    assert.equal(send(dxRead(32))[0], EARGS, "DX READ not on 64");
    assert.equal(send(dxRead(4096))[0], EARGS, "DX READ past the bank");
    // playing: DX BEGIN refused, the bank stays; an unknown flash chip: refused, the bank stays
    d.sqPlay = 1;
    assert.equal(send(K.frame("DXBEGIN", [0]))[0], EBUSY);
    sameBank(d.bank(), BANK, "a refused DX BEGIN keeps the bank");
    const u = new MockFm1({ flashKnown: false, bank: BANK });
    u.out = x => got.push(K.parseReply(x));
    u.receive(K.frame("DXBEGIN", [0]));
    assert.equal(got[got.length - 1].body[0], EFLASH);
    sameBank(u.bank(), BANK);
    // 10 s without a frame: the session is given up
    d.sqPlay = 0;
    d.receive(K.frame("DXBEGIN", [0]));
    d.tick(10001);
    assert.equal(send(w(0))[0], ESTATE);
    assert.deepEqual(d.violations, []);
});

test("MockFm1 is a flash: a program over unerased bytes is caught", () => {
    const d = new MockFm1({ bank: BANK });
    d.slot = 0xDD; d.next = 0;                          // a session the client never opened with DX BEGIN (no erase)
    d.receive(K.frame("DXWRITE", [0, 0, 0, 0, ...BANK2.subarray(0, 256)]));
    assert.ok(d.violations.length > 0, "programming over the old bank was not seen");
});

test("success: INFO, DX BEGIN, 16 DX WRITEs, DX END; the FM-1 holds the bank, the frames are the page's", async () => {
    await withFm1({}, async (fm1, b) => {
        assert.equal(fm1.info.gabare, true);
        assert.equal(fm1.info.dx7, false);
        assert.equal(fm1.info.version, "0.15");
        const seen = [];
        const r = await fm1.sendDx7(K.parseDx7(syx(BANK)).data, { onProgress: (s, t) => seen.push([s, t]) });
        assert.deepEqual(r, { voices: 32 });
        assert.deepEqual(seen, Array.from({ length: 17 }, (_, i) => [i * 256, 4096]));
        assert.equal(fm1.info.dx7, true);
        sameBank(b.dev.bank(), BANK);
        assert.equal(b.dev.toasts, 1, "BANQUE DX7 RECUE !");
        assert.equal(b.dev.erased, 1, "the sector is erased once, at DX BEGIN");
        assert.deepEqual(dxSeen(b.dev).map(s => hex(s.frame)), dxFrames(BANK).map(hex), "the frames on the wire");
        assert.equal(b.dev.seen.filter(s => s.cmd >= 2 && s.cmd <= 6).length, 0, "not one of KAWA's sample commands");
        noBad(b.dev);
    });
});

test("a second bank replaces the first; a FM-1 that already holds one takes the new one", async () => {
    await withFm1({ bank: BANK }, async (fm1, b) => {
        assert.equal(fm1.info.dx7, true);
        await fm1.sendDx7(BANK2);
        sameBank(b.dev.bank(), BANK2);
        await fm1.sendDx7(BANK);
        sameBank(b.dev.bank(), BANK);
        assert.equal(b.dev.toasts, 2);
        noBad(b.dev);
    });
});

test("a KAWA FM-1: 'nogabare', in French, and not one DX frame is sent", async () => {
    const b = await bench({ kawa: true });
    const fm1 = await b.connect();
    assert.equal(fm1.info.gabare, false);
    const e = await rejects(fm1.sendDx7(BANK), "nogabare");
    assert.equal(e.message, "Ce FM-1 fait tourner KAWA, pas Gabare : les banques DX7 ne vont qu'à Gabare 0.3 ou plus récent.");
    assert.deepEqual(b.dev.seen.map(s => s.cmd), [1], "only INFO went out");
    await fm1.close();
});

test("nothing is sent that is not a bank: the size and the type are checked first; one request at a time", async () => {
    await withFm1({}, async (fm1, b) => {
        const base = b.dev.seen.length;
        await rejects(fm1.sendDx7(new Uint8Array(100)), "dx7", { why: "pas 4096 octets" });
        await rejects(fm1.sendDx7(Array.from(BANK)), "dx7");
        await rejects(fm1.sendDx7(syx(BANK)), "dx7");                     // the file, not parseDx7's data
        assert.equal(b.dev.seen.length, base, "not one frame went out");
        const a = fm1.sendDx7(BANK);
        await assert.rejects(fm1.sendDx7(BANK2), /busy with another request/);
        await a;
        sameBank(b.dev.bank(), BANK);
    });
});

test("refused by the FM-1: playing and an unknown flash chip keep the old bank; a flash error leaves none", async () => {
    await withFm1({ playing: true, bank: BANK2 }, async (fm1, b) => {
        await rejects(fm1.sendDx7(BANK), "busy", { rc: 2, step: "DXBEGIN" });
        sameBank(b.dev.bank(), BANK2, "the bank that was there stays");
        assert.equal(dxSeen(b.dev).length, 1, "no try again after a refusal");
        b.dev.sqPlay = 0;                                                  // the user presses PLAY: it goes through
        await fm1.sendDx7(BANK);
        sameBank(b.dev.bank(), BANK);
    });
    await withFm1({ flashKnown: false, bank: BANK2 }, async (fm1, b) => {
        await rejects(fm1.sendDx7(BANK), "flash", { rc: 3, step: "DXBEGIN" });
        sameBank(b.dev.bank(), BANK2);
    });
    await withFm1({ faults: { failErase: 1 }, bank: BANK2 }, async (fm1, b) => {
        await rejects(fm1.sendDx7(BANK), "flash", { rc: 3, step: "DXBEGIN" });
        assert.equal(b.dev.bank(), null);
    });
    await withFm1({ faults: { failProg: 5 } }, async (fm1, b) => {
        const seen = [];
        await rejects(fm1.sendDx7(BANK, { onProgress: s => seen.push(s) }), "flash", { rc: 3, step: "DXWRITE" });
        assert.deepEqual(seen, [0, 256, 512, 768, 1024]);
        assert.equal(b.dev.bank(), null, "a bank half written is not kept");
        await fm1.sendDx7(BANK);                                           // again: it goes through
        sameBank(b.dev.bank(), BANK);
    });
});

test("a corrupted byte on the way: the CRC at DX END says so, no bank is kept, a second try works", async () => {
    await withFm1({ faults: { corrupt: { cmd: 17, nth: 7, index: 40 } }, bank: BANK2 }, async (fm1, b) => {
        await rejects(fm1.sendDx7(BANK), "crc", { rc: 4, step: "DXEND" });
        assert.equal(b.dev.bank(), null);
        assert.ok(b.dev.flash.every(x => x === 0xFF), "erased");
        await fm1.sendDx7(BANK);
        sameBank(b.dev.bank(), BANK);
    });
});

test("lost replies: DX BEGIN and DX WRITE answered late or not at all are sent again; a late duplicate is not the next answer", async () => {
    await withFm1({ faults: { dropReply: [{ cmd: 16, nth: 1 }, { cmd: 17, nth: 3 }, { cmd: 17, nth: 9 }] } }, async (fm1, b) => {
        await fm1.sendDx7(BANK);
        sameBank(b.dev.bank(), BANK);
        assert.equal(b.dev.framesOf(16).length, 2);
        assert.equal(b.dev.framesOf(17).length, 18, "two DX WRITEs sent twice");
        noBad(b.dev);
    });
    await withFm1({ faults: { dropRequest: [{ cmd: 17, nth: 4 }] } }, async (fm1, b) => {
        await fm1.sendDx7(BANK);
        sameBank(b.dev.bank(), BANK);
    });
    // the answer to DX WRITE 3 comes twice; DX WRITE 4 is then refused by the flash. The page must report the refusal
    // while it waits for DX WRITE 4 (progress stops at 3 x 256), not take the duplicate for DX WRITE 4's answer.
    await withFm1({ faults: { dupReply: [{ cmd: 17, nth: 3 }], failProg: 4 } }, async (fm1, b) => {
        const seen = [];
        await rejects(fm1.sendDx7(BANK, { onProgress: s => seen.push(s) }), "flash", { step: "DXWRITE" });
        assert.deepEqual(seen, [0, 256, 512, 768]);
        assert.equal(b.dev.framesOf(17).length, 4);
    });
});

test("the cable cut mid-way: 'lost'; the FM-1 goes mute: two tries, then 'timeout'; no bank is left half written", async () => {
    await withFm1({ faults: { disconnectAfter: { cmd: 17, count: 5 } }, bank: BANK2 }, async (fm1, b) => {
        const e = await rejects(fm1.sendDx7(BANK), "lost", { step: "DXWRITE" });
        assert.match(e.message, /disconnected/);
        assert.equal(b.dev.bank(), null);
        assert.equal(fm1.gone, true);
    });
    await withFm1({ faults: { muteAfter: { cmd: 17, count: 5 } } }, async (fm1, b) => {
        const t0 = Date.now();
        await rejects(fm1.sendDx7(BANK), "timeout", { step: "DXWRITE" });
        assert.ok(Date.now() - t0 >= 2 * K.DELAY.write - 20, "two tries");
        assert.equal(b.dev.framesOf(17).length, 5, "a mute FM-1 takes nothing in after the 5th (the 6th went out twice: the time says so)");
        assert.equal(b.dev.framesOf(18).length, 0, "no DX END after a timeout");
        assert.equal(b.dev.bank(), null);
    });
});

test("the user cancels: 'cancelled', nothing more is sent; the FM-1 gives up the session after 10 s", async () => {
    await withFm1({}, async (fm1, b) => {
        const ac = new AbortController();
        await rejects(fm1.sendDx7(BANK, { signal: ac.signal, onProgress: s => { if (s === 1024) ac.abort(); } }), "cancelled");
        assert.equal(b.dev.framesOf(17).length, 4);
        assert.equal(b.dev.framesOf(18).length, 0);
        assert.equal(b.dev.bank(), null);
        b.dev.tick(10001);
        assert.equal(b.dev.slot, 0xFF);
        assert.equal(fm1.busy, false);
    });
});

test("closing the link (the page does it when the cable is pulled) fails a waiting request at once: it never hangs", async () => {
    const b = await bench({ faults: { muteAfter: { cmd: 17, count: 5 } } });
    const fm1 = await b.connect();
    const t0 = Date.now();
    const seen = rejects(fm1.sendDx7(BANK), "lost", { step: "DXWRITE" });
    await sleep(40);                                       // the FM-1 has gone mute: the 6th DX WRITE waits for its answer
    await fm1.close();
    await Promise.race([seen, sleep(1000).then(() => { throw new Error("the request is still waiting 1 s after close(): it hangs"); })]);
    assert.ok(Date.now() - t0 < K.DELAY.write, "failed at once, not after the timeouts (" + (Date.now() - t0) + " ms)");
    assert.equal(fm1.busy, false);
});

test("SysEx cut in pieces, a lone F7, clock and active sensing between the pieces: put back together", async () => {
    for (const chunk of [1, 3, 7, 64]) {
        await withFm1({ chunk, noise: true }, async (fm1, b) => {
            await fm1.sendDx7(BANK);
            noBad(b.dev);
            sameBank(b.dev.bank(), BANK, "chunk " + chunk);
        });
    }
});

test("the connection fails clearly: no Web MIDI, refused, no device, no FM-1 port, port busy, silent, not KAWA's protocol, rescue mode, unplugged", async () => {
    // no Web MIDI
    await rejects(K.connect({ nav: {} }), "nomidi");
    await rejects(K.connect({ nav: null }), "nomidi");
    // the permission is refused
    let e = await rejects(bench({}, { reject: true }).then(b => b.connect()), "denied");
    assert.match(e.message, /SysEx/);
    // no device at all
    {
        const midi = new MockMidi();
        e = await rejects(K.connect({ nav: { requestMIDIAccess: o => midi.request(o) } }), "noports");
        assert.match(e.message, /USB data cable/);
    }
    // another device only: no FM-1 by name, nothing sent to it; choosing the ports works
    {
        const b = await bench({}, {}, "Some Synth");
        e = await rejects(b.connect(), "noFm1");
        assert.deepEqual(e.ports.outs.map(p => p.name), ["Some Synth"]);
        assert.equal(b.dev.seen.length, 0, "not a byte was sent to a device that is not named FM-1");
        const fm1 = await b.connect({ outId: "out1", inId: "in1" });
        assert.equal(fm1.info.gabare, true);
        await fm1.close();
    }
    // the names that count
    for (const n of ["FM-1", "M-VAVE FM-1 MIDI", "Felucca", "KAWA", "MIDIIN2 (FM-1)", "usb fm-1"]) assert.ok(K.PORT_RE.test(n), n);
    for (const n of ["Launchkey", "IAC Driver Bus 1", "Midi Through", ""]) assert.ok(!K.PORT_RE.test(n), n);
    // the port cannot be opened (another program holds it)
    e = await rejects(bench({}, { hang: true }).then(b => b.connect()), "portbusy");
    assert.match(e.message, /another program/i);
    // the device is there but silent: two tries of INFO, then 'noanswer'
    {
        const b = await bench({ faults: { dropRequest: [{ cmd: 1, nth: 1 }, { cmd: 1, nth: 2 }, { cmd: 1, nth: 3 }] } });
        const t0 = Date.now();
        await rejects(b.connect(), "noanswer");
        assert.ok(Date.now() - t0 >= 2 * K.DELAY.info - 20);
        assert.equal(b.dev.framesOf(1).length, 2, "two tries");
    }
    // the first INFO is lost, the second answered: fine
    {
        const b = await bench({ faults: { dropRequest: [{ cmd: 1, nth: 1 }] } });
        const fm1 = await b.connect();
        assert.equal(b.dev.framesOf(1).length, 2);
        await fm1.close();
    }
    // the USB rescue / the stock firmware: a port that answers nothing to these frames
    await rejects(bench({ silentToKawa: true }).then(b => b.connect()), "noanswer");
    // something answers INFO but not with KAWA's magic (Gabare keeps it)
    await rejects(bench({ infoMagic: "ABCD" }).then(b => b.connect()), "notkawa");
    // unplugged after connecting: sending the bank says so
    {
        const b = await bench();
        const fm1 = await b.connect();
        b.midi.unplug(b.dev);
        b.dev.unplugged = true;
        e = await rejects(fm1.sendDx7(BANK), "lost", { step: "DXBEGIN" });
        assert.match(e.message, /disconnected/);
        assert.equal(fm1.gone, true);
        await fm1.close();
    }
    // the page asked for SysEx permission (a send without it would throw in the browser)
    {
        const b = await bench();
        const fm1 = await b.connect();
        assert.equal(b.midi.sysexAllowed, true);
        await fm1.close();
    }
});

test("the delays (INFO 2 s, DX BEGIN / DX END 3 s, DX WRITE 1.5 s, two tries) and the sizes", () => {
    assert.deepEqual({ info: REAL.info, begin: REAL.begin, write: REAL.write, end: REAL.end, tries: REAL.tries },
                     { info: 2000, begin: 3000, write: 1500, end: 3000, tries: 2 });
    assert.equal(K.PACKET, 256);
    assert.equal(K.DX_SIZE, DX_SIZE);
    assert.equal(K.DX_VOICES, 32);
});

// ====================================================================================================================
// 3. dx7.html, the page that uses all this
// ====================================================================================================================

test("dx7.html: loads install/websamples.js, uses parseDx7 / connect / sendDx7 / info.gabare, links exist, nothing from the network", () => {
    const html = fs.readFileSync(path.join(ROOT, "dx7.html"), "utf8");
    assert.match(html, /<html lang="fr">/);
    assert.match(html, /<title>Gabare — banque DX7<\/title>/);
    assert.match(html, /<script src="install\/websamples\.js"><\/script>/);
    assert.match(html, /const K = window\.KawaSamples/);
    for (const use of ["K.parseDx7(", "K.connect(", "fm1.sendDx7(", "fm1.info.gabare", 'new K.KawaError("nogabare")', "fm1.close()"])
        assert.ok(html.includes(use), "dx7.html no longer uses " + use);
    for (const id of ["file", "pick", "go", "bank", "voices", "bar", "status", "error", "done"]) assert.match(html, new RegExp(`id="${id}"`), "#" + id);
    const rel = [...html.matchAll(/(?:href|src)="([^"#?]+)(?:[?#][^"]*)?"/g)].map(m => m[1]).filter(u => !/^(https?:|mailto:|data:)/.test(u));
    assert.ok(rel.includes("index.html"));
    for (const u of rel) assert.ok(fs.existsSync(path.join(ROOT, u)), "broken link: " + u);
    assert.doesNotMatch(html, /samples\.html/, "the sample page is gone");
    const ext = [...html.matchAll(/<(?:script|link|img|iframe|source)\b[^>]*(?:src|href)="(https?:[^"]+)"/g)].map(m => m[1]);
    assert.deepEqual(ext, [], "a resource loaded from the network");
    assert.ok(!/@import|url\(\s*["']?https?:/.test(html), "a stylesheet loads from the network");
    // the home page sends people here
    assert.match(fs.readFileSync(path.join(ROOT, "index.html"), "utf8"), /<a href="dx7\.html">/);
});

// ====================================================================================================================
// 4. the real firmware code (the host simulator of tests/host.c)
// ====================================================================================================================

const haveCC = cp.spawnSync("cc", ["--version"], { encoding: "utf8" }).status === 0;
let hostBin = null, hostDir = null;
function buildHost() {
    if (hostBin) return hostBin;
    hostDir = fs.mkdtempSync(path.join(os.tmpdir(), "gabare-host-"));
    const bin = path.join(hostDir, "kawa");
    const r = cp.spawnSync("cc", ["-O1", "-w", "-DDINGHY_HOST", '-DAPP_VER="0.15"', "-I" + path.join(ROOT, "source", "firmware", "src"),
                                  "-I" + path.join(ROOT, "source", "firmware", "gen"), "-o", bin, path.join(ROOT, "source", "firmware", "src", "kawa.c")],
                           { encoding: "utf8" });
    if (r.status !== 0) throw new Error("cannot build the host simulator:\n" + r.stderr);
    return (hostBin = bin);
}
/* frames: [{t, frame}], runs the firmware, returns its replies in order: [{t, cmd, body}] */
function runHost(frames, end) {
    const bin = buildHost(), script = path.join(hostDir, "s.txt");
    fs.writeFileSync(script, frames.map(f => `${f.t} sysex ${hex(f.frame).toUpperCase()}`).join("\n") + `\n${end} end\n`);
    const r = cp.spawnSync(bin, [path.join(hostDir, "out"), script], { encoding: "utf8", maxBuffer: 1 << 28 });
    assert.equal(r.status, 0, "the simulator failed: " + r.stderr);
    const out = [];
    for (const line of r.stdout.split("\n")) {
        const m = /^\s*(\d+) ms\s+sysex < ((?:[0-9A-F]{2} ?)+)$/.exec(line);
        if (!m) continue;
        const rep = K.parseReply(Uint8Array.from(m[2].trim().split(" "), h => parseInt(h, 16)));
        out.push({ t: +m[1], cmd: rep.cmd, body: rep.body });
    }
    return out;
}
const sched = (list, t0 = 200) => list.map((f, i) => ({ t: t0 + 3 * i, frame: f }));
const readAll = () => Array.from({ length: DX_SIZE / DX_CHUNK }, (_, i) => dxRead(i * DX_CHUNK));
const bankOf = reps => Uint8Array.from(reps.flatMap(r => Array.from(r.body.subarray(5))));

test("the REAL firmware (kawa.c on the host): Gabare's INFO; the page's frames are accepted; DX READ gives the bank back", async () => {
    // the frames the page really sends (taken off the simulated wire)
    const b = await bench();
    const fm1 = await b.connect();
    await fm1.sendDx7(K.parseDx7(syx(BANK)).data);
    await fm1.close();
    const page = dxSeen(b.dev).map(s => s.frame);
    assert.equal(page.length, 18);
    const rep = runHost([{ t: 100, frame: K.frame("INFO") }, ...sched(page), { t: 400, frame: K.frame("INFO") }, ...sched(readAll(), 500)], 1200);
    assert.equal(rep.length, 1 + 18 + 1 + 64, "one reply per request");
    const info = K.parseInfo(rep[0].body);
    assert.deepEqual({ version: info.version, slots: info.slots, cap: info.cap, gabare: info.gabare, dx7: info.dx7 },
                     { version: "0.15", slots: 0, cap: 0, gabare: true, dx7: false });
    assert.ok(info.engines >= 15, "engines: " + info.engines);
    rep.slice(1, 19).forEach((r, i) => {
        assert.equal(r.cmd, page[i][4], "reply " + i);
        assert.equal(r.body[0], 0, `frame ${i} (command ${r.cmd}): the firmware answered ${r.body[0]}`);
    });
    assert.equal(K.parseInfo(rep[19].body).dx7, true, "INFO says a bank is there");
    sameBank(bankOf(rep.slice(20)), BANK, "DX READ does not give the bank back");
}, "cc");

test("the REAL firmware: a damaged byte -> CRC mismatch and no bank; out of order -> refused; KAWA's sample commands -> refused", () => {
    // the bank with a flipped bit in the 4th DX WRITE's data
    const fr = dxFrames(BANK).map(f => Uint8Array.from(f));
    fr[4][30] ^= 1;
    let rep = runHost(sched(fr).concat([{ t: 400, frame: K.frame("INFO") }, { t: 403, frame: dxRead(0) }]), 600);
    const codes = rep.slice(0, 18).map(r => r.body[0]);
    assert.deepEqual(codes.slice(0, 17), new Array(17).fill(0), "every frame but DX END is accepted");
    assert.equal(codes[17], 4, "DX END: CRC mismatch");
    assert.equal(K.parseInfo(rep[18].body).dx7, false, "the damaged bank was not kept");
    assert.equal(rep[19].body[0], 5, "DX READ: no bank");
    // DX WRITE 256 before DX WRITE 0: out of order (5); then the right order goes through
    const ok = dxFrames(BANK);
    rep = runHost(sched([ok[0], ok[2], ...ok.slice(1)]).concat([{ t: 400, frame: K.frame("INFO") }]), 600);
    assert.deepEqual(rep.map(r => r.body[0]).slice(0, 3), [0, 5, 0]);
    assert.equal(rep[rep.length - 2].body[0], 0, "DX END accepted");
    assert.equal(K.parseInfo(rep[rep.length - 1].body).dx7, true);
    // KAWA's sample commands (BEGIN, WRITE, END, ERASE, LIST), bank 1, an unknown command
    rep = runHost(sched([rawFrame(2, [0]), rawFrame(3, [0, 0, 0, 0, 1]), rawFrame(4, [0]), rawFrame(5, [0]), rawFrame(6, []),
                         K.frame("DXBEGIN", [1]), rawFrame(9, [])]), 600);
    assert.deepEqual(rep.map(r => r.body[0]), [1, 1, 1, 1, 1, 1, 1]);
}, "cc");

test("the REAL firmware and MockFm1 answer alike: the same frames give the same replies, byte for byte", () => {
    const bad = dxFrames(BANK2).map(f => Uint8Array.from(f));
    bad[9][100] ^= 2;
    const all = [K.frame("INFO"), dxRead(0), ...dxFrames(BANK), K.frame("INFO"), dxRead(0), dxRead(1984), dxRead(4032),
                 dxRead(32), dxRead(4096), K.frame("DXWRITE", [0, 0, 0, 0, 1, 2, 3]), K.frame("DXEND", [0, 1, 2, 3, 4]),
                 K.frame("DXBEGIN", []), K.frame("DXBEGIN", [1]), rawFrame(2, [0]), rawFrame(6, []), rawFrame(9, []),
                 K.frame("DXBEGIN", [0]), K.frame("DXWRITE", [0, 0, 1, 0, 5]), K.frame("DXWRITE", [0, 0x80, 0, 0, 5]),
                 K.frame("DXEND", [0, 1, 2, 3]), ...bad, K.frame("INFO"), dxRead(0)];
    const real = runHost(sched(all, 100), 100 + 3 * all.length + 300);
    // INFO's fields the mock cannot know (the engines, the song's size and format): the firmware's own
    const i0 = real[0].body;
    const mock = new MockFm1({ engines: i0[19], prjSize: i0[21] | i0[22] << 8 | i0[23] << 16, prjVersion: i0[24] }), got = [];
    mock.out = u => got.push(K.parseReply(u));
    all.forEach(f => mock.receive(f));
    assert.equal(real.length, all.length, "one reply per frame");
    assert.equal(real.length, got.length, "the same number of replies");
    real.forEach((r, i) => assert.equal(r.cmd + "/" + hex(r.body), got[i].cmd + "/" + hex(got[i].body), "reply " + i));
}, "cc");

// ====================================================================================================================

(async () => {
    const only = process.argv[2];
    let pass = 0, fail = 0, skip = 0;
    const require_all = process.env.KAWA_REQUIRE_ALL === "1";
    for (const t of tests) {
        if (only && !t.name.includes(only)) continue;
        if (t.needs === "cc" && !haveCC) {
            skip++;
            console.log(`SKIPPED  ${t.name}\n         (needs a C compiler (cc))`);
            continue;
        }
        const t0 = Date.now();
        try {
            await t.fn();
            pass++;
            console.log(`ok       ${t.name}  (${Date.now() - t0} ms)`);
        } catch (e) {
            fail++;
            console.log(`FAILED   ${t.name}\n${String(e && e.stack || e).split("\n").map(l => "         " + l).join("\n")}`);
        }
    }
    if (hostDir) fs.rmSync(hostDir, { recursive: true, force: true });
    console.log(`\n${pass} passed, ${fail} failed, ${skip} skipped`);
    if (fail || (skip && require_all)) process.exitCode = 1;
})();
