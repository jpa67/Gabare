#!/usr/bin/env node
// SPDX-License-Identifier: GPL-3.0-only
// Copyright (C) 2026 Omnipotard
/* Gabare's DX7 bank page (dx7.html + install/websamples.js) in a real Chromium, with the simulated FM-1 of
 * tests/kawa_sysex_mock.js standing in for Web MIDI (headless Chromium has no MIDI device): the file picker, the 32 voice
 * names, the button, the progress, the messages (in French), a KAWA FM-1, a FM-1 that plays, no FM-1, a browser without
 * Web MIDI, a phone width, file://. KAWA's sample page (samples.html) is gone with Gabare's sample slots (0.9).
 * Needs Playwright and a Chromium:
 *
 *   NODE_PATH=$(npm root -g) PLAYWRIGHT_BROWSERS_PATH=/opt/pw-browsers node source/tests/websamples_ui_test.js
 *
 * Without Playwright it says so and exits 0. KAWA_SHOTS=DIR also saves screenshots (desktop and phone width).
 * It does not prove Chrome's real Web MIDI (permission prompt, USB, port names): only a real FM-1 does. */
"use strict";
const assert = require("node:assert/strict");
const fs = require("node:fs");
const http = require("node:http");
const path = require("node:path");

let chromium;
try { ({ chromium } = require("playwright")); } catch (e) {
    console.log("websamples_ui_test: SKIPPED, no Playwright (NODE_PATH=$(npm root -g) node source/tests/websamples_ui_test.js)");
    process.exit(0);
}
const ROOT = path.join(__dirname, "..", "..");
const MOCK = fs.readFileSync(path.join(__dirname, "kawa_sysex_mock.js"), "utf8");
const SHOTS = process.env.KAWA_SHOTS;
const TYPES = { ".html": "text/html; charset=utf-8", ".js": "text/javascript", ".png": "image/png" };
const FAST = { open: 2, portopen: 300, info: 150, begin: 300, write: 150, end: 300 };

const server = http.createServer((req, res) => {                     // a static server of the repository root
    const u = new URL(req.url, "http://x");
    let f = path.join(ROOT, decodeURIComponent(u.pathname));
    if (u.pathname.endsWith("/")) f = path.join(f, "index.html");
    if (!f.startsWith(ROOT) || !fs.existsSync(f) || fs.statSync(f).isDirectory()) { res.writeHead(404); return res.end("not found"); }
    res.writeHead(200, { "content-type": TYPES[path.extname(f)] || "text/plain" });
    res.end(fs.readFileSync(f));
});

// ---- banks: 4096 bytes of 7-bit data, each voice's name in its last 10 bytes; the .syx is the DX7's bulk dump
function makeBank(seed, name) {
    let a = seed >>> 0;
    const r = () => { a = (Math.imul(a, 1103515245) + 12345) >>> 0; return a >>> 16; };
    const b = Buffer.alloc(4096);
    for (let i = 0; i < 4096; i++) b[i] = r() & 0x7F;
    for (let k = 0; k < 32; k++) b.write((name(k) + " ".repeat(10)).slice(0, 10), k * 128 + 118, "latin1");
    return b;
}
const syx = data => Buffer.concat([Buffer.from([0xF0, 0x43, 0x00, 0x09, 0x20, 0x00]), data,
                                   Buffer.from([(128 - (data.reduce((s, x) => s + x, 0) & 0x7F)) & 0x7F, 0xF7])]);
const BANK = makeBank(1, k => `BRASS ${k + 1}`), BANK2 = makeBank(2, k => `PIANO ${k + 1}`);
const NAMES = Array.from({ length: 32 }, (_, k) => `BRASS ${k + 1}`);

const mockInit = o => MOCK + `;(function () {
    var M = window.KawaSysexMock, midi = new M.MockMidi(${JSON.stringify(o.midi || {})});
    window.__midi = midi;
    ${o.noDevice ? "" : `window.__dev = midi.add(new M.MockFm1(${JSON.stringify(o.dev || {})}), ${JSON.stringify(o.name || "FM-1")});`}
    ${o.noWebMidi ? `Object.defineProperty(Navigator.prototype, "requestMIDIAccess", { value: undefined, configurable: true });` :
      `Object.defineProperty(navigator, "requestMIDIAccess", { value: function (o) { return midi.request(o); }, configurable: true });`}
})();`;

let browser, base;
const tests = [];
const test = (name, fn) => tests.push([name, fn]);
const seenAll = [];

async function open(o = {}, url) {
    const ctx = await browser.newContext({ viewport: o.viewport || { width: 1100, height: 900 }, acceptDownloads: false });
    await ctx.addInitScript({ content: mockInit(o) });
    const page = await ctx.newPage();
    const seen = { external: [], errors: [], requests: [] };
    page.on("request", r => { seen.requests.push(r.url()); if (!/^(http:\/\/127\.0\.0\.1|file:|data:|blob:|about:)/.test(r.url())) seen.external.push(r.url()); });
    page.on("pageerror", e => seen.errors.push("pageerror: " + e.message));
    page.on("console", m => { if (m.type() === "error") seen.errors.push("console: " + m.text()); });
    await page.goto(url || base + "/dx7.html");
    await page.evaluate(d => { if (window.KawaSamples) Object.assign(window.KawaSamples.DELAY, d); }, FAST);
    seenAll.push(seen);
    return { ctx, page, seen };
}
const text = (page, sel) => page.$eval(sel, e => e.textContent);
const shown = (page, sel) => page.$eval(sel, e => !e.hidden);
const choose = (page, name, buffer) => page.setInputFiles("#file", { name, mimeType: "application/octet-stream", buffer });
const devBank = page => page.evaluate(() => { const b = window.__dev.bank(); return b ? Array.from(b) : null; });
const devBad = page => page.evaluate(() => ({ violations: window.__dev.violations, refusals: window.__dev.refusals }));
const ended = page => page.waitForFunction(() => /^(Terminé|Pas envoyée)\.$/.test(document.getElementById("status").textContent), null, { timeout: 20000 });
const noOverflow = page => page.evaluate(() => document.documentElement.scrollWidth <= document.documentElement.clientWidth + 1);
async function shot(page, name) { if (SHOTS) { fs.mkdirSync(SHOTS, { recursive: true }); await page.screenshot({ path: path.join(SHOTS, name + ".png"), fullPage: true }); } }

// ------------------------------------------------------------------------------------------------------------

test("the page loads alone: French, nothing from the network, no error, the button waits for a bank; works from file://", async () => {
    const { ctx, page, seen } = await open();
    assert.equal(await page.title(), "Gabare — banque DX7");
    assert.equal(await page.$eval("html", h => h.lang), "fr");
    assert.equal(await text(page, "h1"), "Tes sons de DX7 sur la piste FM");
    assert.equal(await text(page, "#status"), "Choisis une banque.");
    assert.equal(await page.locator("#go").isDisabled(), true);
    assert.equal(await text(page, "#go"), "Envoyer au FM-1");
    assert.equal((await text(page, "#pick")).trim(), "Choisir une banque .syx…");
    assert.equal(await page.$eval("#file", f => f.accept), ".syx,.SYX");
    for (const id of ["#error", "#done", "#bank", "#voices", "#bar"]) assert.equal(await shown(page, id), false, id);
    assert.match((await text(page, ".warn")).replace(/\s+/g, " "), /une nouvelle remplace l'ancienne/);
    assert.equal(await page.$eval(".tagline a", a => a.getAttribute("href")), "index.html");
    assert.deepEqual(seen.external, []);
    assert.deepEqual(seen.errors, []);
    assert.ok(seen.requests.some(u => u.endsWith("/install/websamples.js")), "the script is the repository's own");
    await shot(page, "dx7-empty");
    await ctx.close();
    const f = await open({}, "file://" + path.join(ROOT, "dx7.html"));
    assert.equal(await f.page.evaluate(() => typeof window.KawaSamples), "object", "install/websamples.js loads from file://");
    assert.deepEqual(f.seen.errors, []);
    await f.ctx.close();
});

test("a bank is chosen: its 32 names, the button on; a file that is not a bank: the reason, the button off", async () => {
    const { ctx, page, seen } = await open();
    await choose(page, "brass.syx", syx(BANK));
    await page.waitForFunction(() => !document.getElementById("voices").hidden);
    assert.equal(await text(page, "#bank"), "Banque : brass.syx — 32 voix, SON FM 13 à 44 sur le FM-1 :");
    assert.deepEqual(await page.$$eval("#voices li", l => l.map(x => x.textContent)), NAMES);
    assert.equal(await page.locator("#go").isDisabled(), false);
    assert.equal(await text(page, "#status"), "Prête à partir.");
    await shot(page, "dx7-bank");
    // a damaged file: the French reason, the old bank forgotten, the button off
    const bad = syx(BANK); bad[4102] ^= 1;
    await choose(page, "damaged.syx", bad);
    await page.waitForFunction(() => !document.getElementById("error").hidden);
    assert.equal(await text(page, "#error"), "Ce fichier n'est pas une banque DX7 de 32 voix (un .syx de 4104 octets : F0 43 .. 09 20 00, 4096 octets, la somme, F7) : la somme de contrôle ne correspond pas.");
    assert.equal(await shown(page, "#bank"), false);
    assert.equal(await shown(page, "#voices"), false);
    assert.equal(await page.locator("#go").isDisabled(), true);
    assert.equal(await text(page, "#status"), "Choisis une banque.");
    await choose(page, "voice.wav", Buffer.from("RIFF....WAVEfmt "));
    await page.waitForFunction(() => /16 octets, pas d'en-tête de banque/.test(document.getElementById("error").textContent));
    // the raw 4096 bytes are a bank too; choosing again clears the error
    await choose(page, "raw.bin", BANK);
    await page.waitForFunction(() => !document.getElementById("voices").hidden);
    assert.equal(await shown(page, "#error"), false);
    assert.equal(await page.locator("#go").isDisabled(), false);
    assert.equal(await page.evaluate(() => window.__midi.devices[0].seen.length), 0, "nothing went to the FM-1 before the button");
    assert.deepEqual(seen.errors, []);
    await ctx.close();
});

test("send: the progress, 'Terminé.', the FM-1 holds the bank; a second bank replaces it", async () => {
    const { ctx, page, seen } = await open();
    await choose(page, "brass.syx", syx(BANK));
    await page.waitForFunction(() => !document.getElementById("go").disabled);
    await page.locator("#go").click();
    await ended(page);
    assert.equal(await text(page, "#status"), "Terminé.");
    assert.equal(await text(page, "#done"), "La banque est sur le FM-1 : ses 32 voix sont dans SON FM (13 à 44), sur la page SON de la piste FM.");
    assert.equal(await shown(page, "#error"), false);
    assert.equal(await page.$eval("#bar", b => b.getAttribute("aria-valuenow")), "100");
    assert.deepEqual(await devBank(page), Array.from(BANK));
    assert.deepEqual(await devBad(page), { violations: [], refusals: [] });
    assert.equal(await page.evaluate(() => window.__dev.ports.inp.connection + "/" + window.__dev.ports.out.connection), "closed/closed", "the ports are closed after");
    assert.equal(await page.locator("#go").isDisabled(), false, "the button is back for another try");
    await shot(page, "dx7-done");
    await choose(page, "piano.syx", syx(BANK2));
    await page.waitForFunction(() => !document.getElementById("go").disabled && /^Prête/.test(document.getElementById("status").textContent));
    assert.equal(await shown(page, "#done"), false, "the old 'done' is gone");
    await page.locator("#go").click();
    await ended(page);
    assert.equal(await text(page, "#status"), "Terminé.");
    assert.deepEqual(await devBank(page), Array.from(BANK2));
    assert.deepEqual(seen.errors, []);
    await ctx.close();
});

test("refused: a KAWA FM-1, a FM-1 that plays, no FM-1 at all; the message, 'Pas envoyée.', the bank there stays", async () => {
    let t = await open({ dev: { kawa: true } });
    await choose(t.page, "brass.syx", syx(BANK));
    await t.page.waitForFunction(() => !document.getElementById("go").disabled);
    await t.page.locator("#go").click();
    await t.page.waitForFunction(() => !document.getElementById("error").hidden);
    assert.equal(await text(t.page, "#error"), "Ce FM-1 fait tourner KAWA, pas Gabare : les banques DX7 ne vont qu'à Gabare 0.3 ou plus récent.");
    assert.equal(await text(t.page, "#status"), "Pas envoyée.");
    assert.equal(await shown(t.page, "#bar"), false);
    assert.deepEqual(await t.page.evaluate(() => window.__dev.seen.map(s => s.cmd)), [1], "only INFO went out");
    await t.ctx.close();
    t = await open({ dev: { playing: true, bank: Array.from(BANK2) } });
    await choose(t.page, "brass.syx", syx(BANK));
    await t.page.waitForFunction(() => !document.getElementById("go").disabled);
    await t.page.locator("#go").click();
    await t.page.waitForFunction(() => !document.getElementById("error").hidden);
    assert.match(await text(t.page, "#error"), /PLAY/);
    assert.equal(await text(t.page, "#status"), "Pas envoyée.");
    assert.deepEqual(await devBank(t.page), Array.from(BANK2), "the bank that was there stays");
    // the user stops it and sends again
    await t.page.evaluate(() => { window.__dev.sqPlay = 0; });
    await t.page.locator("#go").click();
    await t.page.waitForFunction(() => /^Terminé/.test(document.getElementById("status").textContent), null, { timeout: 20000 });
    assert.deepEqual(await devBank(t.page), Array.from(BANK));
    assert.equal(await shown(t.page, "#error"), false, "the old error is gone");
    await t.ctx.close();
    t = await open({ noDevice: true });
    await choose(t.page, "brass.syx", syx(BANK));
    await t.page.waitForFunction(() => !document.getElementById("go").disabled);
    await t.page.locator("#go").click();
    await t.page.waitForFunction(() => !document.getElementById("error").hidden);
    assert.match(await text(t.page, "#error"), /USB data cable/);
    assert.equal(await text(t.page, "#status"), "Pas envoyée.");
    await t.ctx.close();
});

test("the cable pulled during the send: the message, 'Pas envoyée.', no bank half kept", async () => {
    const { ctx, page } = await open({ dev: { faults: { disconnectAfter: { cmd: 17, count: 5 } }, bank: Array.from(BANK2) } });
    await choose(page, "brass.syx", syx(BANK));
    await page.waitForFunction(() => !document.getElementById("go").disabled);
    await page.locator("#go").click();
    await page.waitForFunction(() => !document.getElementById("error").hidden, null, { timeout: 20000 });
    assert.match(await text(page, "#error"), /disconnected/);
    assert.equal(await text(page, "#status"), "Pas envoyée.");
    assert.equal(await shown(page, "#bar"), false);
    assert.equal(await devBank(page), null);
    await ctx.close();
});

test("a browser without Web MIDI: the message at once, the button stays off even with a bank", async () => {
    const { ctx, page, seen } = await open({ noWebMidi: true });
    assert.equal(await shown(page, "#error"), true);
    assert.equal(await text(page, "#error"), "Ce navigateur n'a pas Web MIDI : utilise Chrome, Edge ou Opera sur un ordinateur.");
    await choose(page, "brass.syx", syx(BANK));
    await page.waitForFunction(() => !document.getElementById("voices").hidden);
    assert.equal(await page.locator("#go").isDisabled(), true);
    assert.deepEqual(seen.errors, []);
    await ctx.close();
});

test("a phone width: no horizontal scroll, the names in two columns, the buttons big enough", async () => {
    const { ctx, page } = await open({ viewport: { width: 390, height: 800 } });
    await choose(page, "brass.syx", syx(BANK));
    await page.waitForFunction(() => !document.getElementById("voices").hidden);
    assert.equal(await noOverflow(page), true, "no horizontal scroll at 390 px");
    assert.equal(await page.$eval("#voices", e => getComputedStyle(e).columnCount), "2");
    for (const sel of ["#pick", "#go"]) {
        const h = await page.locator(sel).evaluate(e => e.getBoundingClientRect().height);
        assert.ok(h >= 44, `${sel} is ${h}px high`);
    }
    await shot(page, "dx7-phone");
    await ctx.close();
    const small = await open({ viewport: { width: 320, height: 700 } });
    await choose(small.page, "brass.syx", syx(BANK));
    await small.page.waitForFunction(() => !document.getElementById("voices").hidden);
    assert.equal(await noOverflow(small.page), true, "no horizontal scroll at 320 px");
    await small.ctx.close();
    assert.deepEqual(seenAll.flatMap(s => s.external), [], "no external request, ever");
});

(async () => {
    await new Promise(r => server.listen(0, "127.0.0.1", r));
    base = "http://127.0.0.1:" + server.address().port;
    browser = await chromium.launch();
    console.log(`websamples_ui_test (dx7.html): ${await browser.version()} (Chromium), ${base}`);
    let pass = 0, fail = 0;
    const only = process.argv[2];
    for (const [name, fn] of tests) {
        if (only && !name.includes(only)) continue;
        const t0 = Date.now();
        try { await fn(); pass++; console.log(`ok       ${name}  (${Date.now() - t0} ms)`); }
        catch (e) { fail++; console.log(`FAILED   ${name}\n${String(e && e.stack || e).split("\n").slice(0, 14).map(l => "         " + l).join("\n")}`); }
    }
    await browser.close();
    server.close();
    console.log(`\n${pass} passed, ${fail} failed`);
    process.exitCode = fail ? 1 : 0;
})();
