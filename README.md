# Gabare — KAWA's tracker, Skiff's and JIANT's engines

![Gabare: the boot screen](docs/img/gabare/boot.png)

**[Install Gabare](index.html)** · [Send a DX7 bank](dx7.html) · [The manual](manual/index.html)

[Français](README.fr.md) (the full description of what Gabare adds) · **English** · [Español](README.es.md)

Gabare is a free firmware for the **M-VAVE FM-1**: it is [KAWA](https://github.com/Guizmoh/Kawa-Tracker-Fm1) by
Omnipotard (the tracker, its six tracks, its effects, its tools, its installer) with seventeen more synth engines from five
other FM-1 firmwares (Skiff, JIANT, SLOOP, Clipper, Guru-600), an arpeggiator on the keys, and DX7 banks on the FM track. Everything the manual
says of KAWA's tracker holds for Gabare. This first part says what Gabare adds; the second, how to install and use it.

> **Status: 0.15, beta.** 0.1 to 0.8 were tried on a real FM-1 (ANALOG measured against the simulator, PHYS's load
> measured). STRING, ADD, the arpeggiator and DX7 banks (0.3) pass KAWA's tests and the simulator, not yet all of them
> on the FM-1. 0.4 reads the DX7 bank back over USB (SysEx command 19, see `kawa_sysex.c`), 0.5 adds the FM-1's 128
> original voices to the FM track, 0.6 the ACC cell effect (chords on a track; its load on the FM-1 is still to be
> measured), 0.7 reading the song back over USB (SysEx command 20), 0.8 receiving a song from a computer (SysEx commands
> 21 to 23: the song in RAM is autosaved first and comes back if the new one does not arrive whole; SAVE keeps the new one). 0.9 drops SAMPLE, replaces NOISE with SLOOP's and adds its FM4, SLOOP's 15-mode arpeggiator,
> INSERT effects, MIDI by channel and PC MODE (the FM-1 as a keyboard for Fm1Studio). 0.10 renders the sound on both of
> the FM-1's **cores**; tried on an FM-1: a song with two PHYS tracks goes from 74 % to 53 % load, no crackles. 0.11
> adds **scenes**: a pattern's track can play another pattern's column, and each pattern has its own muted tracks. 0.12
> shows the **update on screen** (the step, a bar, "DO NOT UNPLUG") instead of a black screen, has **7 save slots**,
> adds **55 factory sounds** taken from SLOOP and JIANT (241 in all), takes two click fixes of Skiff 2.7 (ANALOG, TRIO)
> and names its sources at boot. 0.13 takes five engines from **Clipper** (ACID, JUNO, ENSEMBLE, VPS, MACRO) and
> their 83 factory sounds (324 in all). 0.14 takes **Guru-600**'s **P600** engine (a Prophet-600: two oscillators,
> sync, Poly-Mod, a filter with its own envelope), its 20 settings and 254 of its sounds (578 in all). 0.15 changes the
> package identity to `FM-1_4227` (`FM-1_947` lay in another firmware's range on The Firmware Hub).

## Gabare compared with KAWA

Gabare starts from KAWA 0.10. Anything not listed here is KAWA as it is; in the code every change is marked
"(Gabare)", and [LICENSING.md](LICENSING.md) says who wrote what.

| | KAWA 0.10 | Gabare | Since |
| --- | --- | --- | --- |
| Engines | 6: PULSE, WAVE, NOISE, FM, KIT, SAMPLE | 21: PULSE, WAVE, FM, KIT (KAWA); ANALOG, PHASE, LOFI, VOICE, TRIO, WHEEL, PHYS (Skiff); STRING, ADD (JIANT); NOISE and FM4 (SLOOP); ACID, JUNO, ENSEMBLE, VPS, MACRO (Clipper); P600 (Guru-600), 578 factory sounds (55 of them from SLOOP and JIANT, 0.12, 83 from Clipper, 0.13, 254 from Guru-600, 0.14) | 0.1 (STRING, ADD: 0.3; NOISE, FM4: 0.9; Clipper: 0.13; P600: 0.14) |
| SAMPLE | the SAMPLE engine, its breaks, 4 slots of your own samples | **removed** (0.9, ~200 KB): an old song opens its SAMPLE tracks on the PERCUS kit, its old NOISE on SLOOP's | 0.9 |
| Save slots | 4, AUTO among them, then room for 4 samples | **8**: AUTO and 1 to 7 (white keys 1 to 7), in KAWA's sample room, free since 0.9 | 0.12 |
| Update | a black screen while it writes | a **progress screen**: the step (in French and English), a bar, "DO NOT UNPLUG"; the same for a song received from Fm1Studio | 0.12 |
| Load | FM on one track | FM on one track, **PHYS, ACID, JUNO and P600 on four at most** (together) | 0.2 (ACID, JUNO: 0.13; P600: 0.14) |
| Arpeggio | the ARP cell effect | also an **arpeggiator on the keys** (ARPEGGIO page, written by REC); SLOOP's 15 modes, swing, chance, keys hold (ARPEGGIO 2, 0.9) | 0.3 |
| Track effect | 9 types | also SLOOP's INSERT types: SOFT, HARD, FOLD, FUZZ, PHASER, FLANGER, CHORUS | 0.9 |
| MIDI in | clock; notes on the cursor's track, over USB | also the TRS MIDI IN, channels 1-6 on tracks 1-6 (OPTIONS), CCs, Program Change, pitch bend, sustain | 0.9 |
| Keys of a new song | locked to the scale (A minor): a black key out of it plays the white key on its left | **free**: every key plays its own note, as a piano; SCL, K3 locks them to the scale | 0.9 |
| An OFF cell | K1 down past the lowest note | also K1 one step left on an empty cell | 0.9 |
| Song chain | after its last entry, back to the first | **REC** on an entry: the chain comes back to it (an intro played once); a red bar marks it | 0.9 |
| PLAY in SONG mode | the song, from any page | the song from the SONG page; from the other pages, the pattern on screen looping (a MIDI START: the song) | 0.9 |
| PC MODE | — | the FM-1 as a **MIDI keyboard** for Fm1Studio: PROJECTS → PC MODE; keys, buttons and encoders go out over USB, Gabare stays silent; **hold HOME 2 s** to come back | 0.9 |
| Processor | one core | **both cores**: the second renders some of the tracks at every moment, the sound bit for bit the same; OPTIONS shows "2 CORES", **ARP + PRESETS** there goes back to one. An FM-1 whose second core misreads memory goes back to one core by itself and says so | 0.10 |
| Scenes | each pattern has its own columns; a muted track is muted in the whole song | a pattern's track can **play another pattern's column** (TRACKS page, cursor on the track: **ARP + PRESETS**, until it is back to "ITS OWN"); changing it changes it in every pattern that plays it. The track's header shows ∞ and the source pattern in gold, ∞ alone on the pattern that lends it. **Mute** (MIX, black keys) is for the pattern shown; when playing, each pattern plays with its own mutes | 0.11 |
| Chords | one note a track | the **ACC** cell effect, up to 4 notes together | 0.6 |
| FM track (**FM SOUND**) | KAWA's 12 FM sounds | also the **FM-1's 128 original voices** (0.5) and a **DX7 bank** of 32 voices (0.3) | 0.3 |
| Song over USB | — | read by a computer (0.7), received from one (0.8) | 0.7 |
| Package | `kawa-X.Y.fwsc`, identity `FM-1_957` | `gabare-X.Y.fwsc`, identity `FM-1_4227` (`FM-1_947` until 0.14), boot screen GABARE and its sources (KAWA, Dinghy, Felucca, Skiff, JIANT, SLOOP, Clipper, Guru-600, Melodee; LOOM-8 for the idea of scenes, 0.12; Clipper, 0.13; Guru-600, 0.14) | 0.1 |
| Flash chip | both of the FM-1's (since KAWA 0.8): the first units' Puya P25Q80, the UC25HQ80 of those sold from late 2026; any other: no save, no update | the same, and on an unknown chip sending a DX7 bank is refused too | 0.9 |

SysEx commands added to KAWA's 1 to 6 (same frame, see the top of `source/firmware/src/kawa_sysex.c`): INFO says
more (`GABARE`, engines, bank, song size and format, whether a song is accepted, whether the flash chip is known); 16 to 18 write a DX7 bank (0.3),
19 reads it back (0.4); 20 reads the song (0.7); 21 to 23 receive a song (0.8); 24 turns PC MODE on or off (0.9). Pages added: [dx7.html](dx7.html)
(send a DX7 bank), [aide.html](aide.html) (the cheat sheet, in French) and [tuto.html](tuto.html) (a tutorial for children, in French); [index.html](index.html) is KAWA's
installer, in French, taking the newest `gabare-*.fwsc`. KAWA's projects, samples and settings load as they are; projects
move to format 6 (0.11, scenes), a format-5 project taking the song's mutes in every pattern, then format 7 (0.14, each track's 12 P600
settings; a format-6 song takes their starting values). Not the other way round: a
song saved by Gabare 0.11 or later no longer loads under KAWA or Gabare 0.10 (keep a copy with Fm1Studio's *Importer le morceau*).
Slots 4 to 7 (0.12) lie in KAWA's sample room: back on KAWA they read as empty, and sending it a sample erases the song there. The [web emulator](emulator/index.html) runs Gabare; the [manual](manual/index.html)
is KAWA's, made Gabare's. The site (GitHub Pages) deploys from the branch `gabare`, and a version tag (`v0.8`)
has The Firmware Hub's workflow build and sign `gabare-0.8.fwsc`.

## What Gabare adds

- **Twenty-one engines.** Four of KAWA's (PULSE, WAVE, FM, KIT; SAMPLE and its NOISE are gone since 0.9), seven of
  [Skiff](https://github.com/illuminus5/skiff)'s (ANALOG, PHASE, LOFI, VOICE, TRIO, WHEEL, PHYS), two of
  [JIANT](https://github.com/juanjiant-bit/JIANT)'s (STRING, ADD) and two of [SLOOP](https://github.com/isod89/sloop-fm1)'s
  (NOISE, FM4 = its DIGITAL) and five of [Clipper](https://github.com/isod89/clipper-fm1)'s (ACID: a 303 bass with
  accent at volume F and slide under GLIDE; JUNO, with its chorus, mono; ENSEMBLE = its STRINGS; VPS; MACRO) and [Guru-600](https://github.com/MarcGoudy/guru-600)'s P600 (a Prophet-600 with its sync, Poly-Mod
  and filter envelope; three more SOUND pages, FILTER ENV, OSC 2 and POLY MOD, for its 12 other settings, kept in the
  song; KAWA's LFO on SHAPE sweeps its pulse widths, on FILTER its filter), with
  their factory sounds. SOUND page: PRESETS goes through the sounds, engine after engine in the strip's order (0.13),
  passing FM while another track has it; ARP held + PRESETS changes the engine, in the same order; their 8 knobs are SOUND 1 and 2. FM plays on one track, **PHYS, ACID and JUNO on four
  at most** together (three PHYS tracks take 68 % of the FM-1's audio time; ACID, JUNO and P600 cost about as much).
  Clipper's five and P600 do not play ACC chords. P600's sounds are brought to KAWA: one voice a note (36 lose their
  unison), one LFO (the deepest target), a vibrato of 0.23 semitone at most (19 had it deeper).
- **An arpeggiator.** SCL goes SCALE → ARPEGGIO → ARPEGGIO 2 → MAGIC. K1 the mode (UP, DOWN, UP+DOWN, RANDOM, AS PLAYED,
  and since 0.9 SLOOP's REPEAT, DOWN+UP, UP+8VA, CONVERGE, DIVERGE, PINKY, THUMB, WALK, CHORD); ARPEGGIO 2: swing, chance,
  keys hold; K2 the
  rate (1/32 .. 1/4 with triplets), K3 the octaves (1..4), K4 the gate; ARP latches the notes. It follows the
  sequencer's rows while playing, and REC writes it into the pattern (one note a row, a DELAY between rows).
- **PC MODE (0.9).** SAVE (PROJECTS), PC MODE: the sequencer stops, Gabare goes silent, and the keys (notes, channel 1),
  buttons (notes, channel 2) and encoders (relative CC 16-22) go out over USB in the format Fm1Studio reads, so the FM-1
  plays and drives it (a track, its firmware sounds, their knobs). Hold HOME 2 s to come back; Fm1Studio's « Continuer
  sur le PC » reads the song first, then turns PC MODE on (SysEx 24).
- **Chords: the ACC cell effect.** A cell's note plays a chord (up to 4 notes, the 14 chords of ARP) that shares the
  track's envelope, volume and effect. On PULSE, WAVE, FM, ANALOG, PHASE, LOFI and TRIO; the other engines play the
  note alone. Each extra note costs about one more track of that engine; KAWA's load governor drops them first.
- **The FM-1's original voices and DX7 banks.** The FM engine is msfa (Dexed's core). On the FM track, SOUND page, K1
  goes through KAWA's 12 FM sounds, then the FM-1's 128 original voices (M-VAVE firmware V15, published by M-VAVE
  under Apache-2.0 in [fm1_open](https://github.com/m-vave/fm1_open); close to the stock firmware's sound, not
  identical), then the 32 voices of a DX7 bank (`.syx`, 4104 bytes) you send from [dx7.html](dx7.html). One bank at a
  time, kept in flash. Gabare carries no Yamaha sounds: you bring your banks.
- Boot screen GABARE, package identity `FM-1_4227` (`FM-1_947` until 0.14); KAWA's projects, samples and settings load as they are.

Credits: Skiff's engines by illuminus5 (copied unchanged in `source/firmware/src/skiff/`), STRING and ADD by Juan
Ignacio Antonucci (JIANT, adapted to one voice a track), all from Felucca (Leo Kuroshita, Hügelton Instruments),
GPL-3.0; PHYS has models ported from DaisySP and Rings (MIT). 55 factory sounds (0.12) come from SLOOP (isod89) and JIANT,
their settings with the envelope on KAWA's scale, kept after a render check against the original. The idea of scenes
comes from LOOM-8; no code does. ACID, JUNO, ENSEMBLE, VPS and MACRO (0.13) are Clipper 1.3.1's (3dSam), with their
83 factory sounds and the helpers of its `dsp.c` (`skiff/cl_dsp.c`: the ladder, after Zavalishin); their rendering
is unchanged, JUNO's chorus is made mono. P600 (0.14) is Guru-600 1.7.0's (Marc Massé), its render unchanged,
without its SysEx import, storage and menus; its sounds are Guru-600's: Sequential's 100 factory programs, the p600fw
project's v2022 collection and Guru-600's own (after Surge XT, and Marc Massé's). See [LICENSING.md](LICENSING.md).

---

## Start here

| | |
| --- | --- |
| **1. Install** | **[Install from your browser](https://jpa67.github.io/Gabare/)** (Chrome or Edge: plug the FM-1 in, click *Installer Gabare*). Or download [`gabare-0.15.fwsc`](install/gabare-0.15.fwsc) and use the [launcher](#install) for your computer. |
| **2. Play** | Switch the FM-1 on and press any key. Press **REC**, play the keys, press **PLAY**. **HOME held** shows the help of the page you are on. |
| **3. Learn** | **[The manual](manual/index.html)** ([FR](manual/fr.html), [ES](manual/es.html)): five short tutorials, from an empty song to a saved one; [above](#what-gabare-adds), what Gabare adds. Or try Gabare right now in the **[web emulator](emulator/index.html)**. |
| **4. More sounds** | 578 factory sounds on 21 engines, and the 32 voices of a DX7 bank you [send to the FM track](dx7.html). |

Installing an unofficial firmware is at your own risk, but you can always [go back to the official one](#go-back-to-the-official-firmware-or-install-another-one).

| | | |
| --- | --- | --- |
| ![The tracks](manual/img/en/02-tracks.png) | ![FM and its operators](manual/img/en/53-fm-operator.png) | ![Live effects](manual/img/en/60-fx.png) |
| ![The chain: each pattern played N times](manual/img/en/34-song-play.png) | ![The envelope](manual/img/en/50-envelope.png) | ![SENDS: drive, echo and reverb for each track](manual/img/en/70-sends.png) |

## What you get

- **A tracker.** Each row is a step, each column a track, each cell a note, a volume and up to two effects (arpeggio,
  glide, roll, chance, delay, reverse, HOP, END, ACC chords…). Patterns of 16, 32 or 64 steps, chained into a song;
  scenes share a column between patterns.
- **Six tracks, each with one of 21 engines:** KAWA's pulse, 4-bit wave, 6-operator FM (one track) and drum kit, and
  the seventeen Gabare adds: analog, phase distortion, lo-fi, voice, trio, organ and physical models (Skiff), strings
  and additive (JIANT), noise and 4-operator FM (SLOOP), a 303, a Juno, a string machine, vector phase and four macro
  models (Clipper), a Prophet-600 (Guru-600). **578 factory sounds**, an ADSR, an effect, an LFO and a modulation
  page on every sound.
- **Made for chiptune and IDM:** 8 synthesised drum kits, a **table** on every track (a little sequence played inside
  each note: chip arpeggios, pitch drops, ratchets), a **groove** (7 5, 8 4…), Euclid, random and chop tools, 64 live
  effects in four banks (stutter, retrig, build-up…, and from K-GLITCH: DESTROY, BEAT and a realistic scratch, each
  with its intensity), an 11-type filter, an FX sequencer, a drive and an insert effect per track.
- **An arpeggiator on the keys** with 15 modes, swing and chance, and **MIDI** by channel over USB or the MIDI IN
  socket.
- **Easy to live with.** The bottom line always says what the four knobs do (KNOB 1 red, 2 yellow, 3 green, 4 blue).
  HOME held opens the help. **Undo / redo cover patterns and sounds** (10 steps). A sound you edited is never replaced
  by mistake. The song is autosaved, plus seven project slots. Three themes, four fonts, MIDI clock in and out, a
  metronome, and both of the FM-1's cores at work.

## Controls at a glance

| Button | What it does |
| --- | --- |
| **HOME** | The tracks. Held: the help of the page you are on. **HOME + PLAY**: panic (everything stops). In PC MODE, held 2 s: back to Gabare |
| **SEQ** | The step grid. **OCT− / OCT+** there: 16, 32 or 64 steps |
| **EDIT** | The sound of the track: SOUND, SOUND 2, (FM: OPERATOR, OP ENV; P600: FILTER ENV, OSC 2, POLY MOD), EFFECT, TABLE. Press again: next page |
| **LFO** | LFO, then MODULATION |
| **ENV** | ENVELOPE, then MIX (levels, pan, sends, master) |
| **FX** | SENDS (drive, echo, reverb per track), then LIVE (64 live effects, 4 banks), FILTER, FX SEQ, then back. Held: LIVE while you hold it |
| **SCL** | SCALE, ARPEGGIO, ARPEGGIO 2, then MAGIC (beats, melodies, chops), then back |
| **GLO** | SONG (the chain), GROOVE, OPTIONS (theme, language, clock and MIDI channels, font, metronome, cores) |
| **SAVE** | PROJECTS (it blinks while there are unsaved changes; PC MODE is there too). Held: the tools (OPTIONS, UNDO, REDO, CLEAR, COPY, PASTE, RANDOM). **OCT− / OCT+** while held: undo / redo |
| **PLAY**, **REC** | Play / stop; record (the keys write at the cursor, or on the beat while playing) |
| **ARP** | Not the arpeggiator (that is on SCL): the **clear / shift** key. A tap on TRACKS clears the cell. Held: + SELECT inserts or deletes a row, + KNOB 3 / 4 edits the cell's second effect, + PRESETS picks the next engine |
| **OCT− / OCT+** | The octave of the keys (other uses on the pages above: bank, add / remove, OK / back) |

| Encoder | What it does |
| --- | --- |
| **SELECT** | Turns the pages of EDIT, LFO, ENV, FX and GLO. Elsewhere: the row, the 16-step page, the menu |
| **ALGORITHM** | The track. On SONG the entry of the chain, on GROOVE the step, on OPTIONS the metronome |
| **PRESETS** | The factory sound (on the first SOUND page), or the page's cursor (operator, table row); the pattern elsewhere |

A **yellow bar** fills at the bottom of the screen when holding a button is about to open something. The 27 keys
play notes on the current track. Everything is explained, with screens, in [the manual](manual/index.html); the
[cheat sheet](aide.html) (in French) fits on one page.

## Install

You need a USB **data** cable (not a charge-only one). Switch the FM-1 on, plug it in, close every other MIDI program
(a DAW, M-UPGRADE), then pick one way:

- **From your browser (Chrome, Edge, Opera):** open [Gabare's site](https://jpa67.github.io/Gabare/) and click
  *Installer Gabare* (the page is in French).
- **Launcher** (needs [Python 3](https://www.python.org/downloads/)): download this repository (green *Code* button,
  *Download ZIP*), unzip it, then **Windows**: double-click `INSTALL-Windows.bat`; **Mac**: double-click
  `INSTALL-Mac.command` (the first time: right click, Open); **Linux**: `./INSTALL-Linux.sh`. They install the newest
  package in `install/`, now [`gabare-0.15.fwsc`](install/gabare-0.15.fwsc).
- **By hand:** `python3 install/fm1_install.py install/gabare-0.15.fwsc` (`--info` says what the FM-1 runs).

Either way the package is checked before anything is erased, you are asked to confirm, and the FM-1 restarts into
Gabare. **Do not unplug it while it writes:** the screen shows the step and a bar. A cut install resumes at the next
power-on. The chip's bootloader is never written. If Gabare ever fails to start twice in a row, the FM-1 opens the USB
rescue by itself (or hold **OCT−** while switching on): then run the installer again. Coming from KAWA, your projects
and settings load as they are.

## Go back to the official firmware (or install another one)

1. Your Gabare projects are lost: the official firmware cannot read them, nor can other firmwares (KAWA reads none
   saved by Gabare 0.11 or later, see [above](#gabare-compared-with-kawa)). Fm1Studio's *Importer le morceau* keeps a
   copy of the song on a computer.
2. Use a stable power supply and a USB data cable. If Gabare misbehaves, open the USB rescue first (OCT− held while switching on).
3. Install M-VAVE's official firmware **V15** with **M-UPGRADE**. Gabare first checks that the tool is M-VAVE's own and
   that its package matches your FM-1; otherwise nothing is written and Gabare keeps running.
4. **Unplug nothing during the transfer** (the official firmware also rewrites the bootloader). If it stops, plug back in and start again.
5. `python3 install/fm1_install.py --info` should then answer `FM-1_015`.

## Something wrong?

- **The installer does not find the FM-1:** a data cable, the FM-1 switched on, no other MIDI program open; for the browser, Chrome or Edge.
- **Stuck on the boot screen:** press any key, Gabare waits for you.
- **Silence:** Gabare starts on an empty song. Write notes (REC, then the keys), or load the demo: SAVE, DEMO, OCT+, PLAY.
- **The screen says PC MODE and the FM-1 is silent:** it is playing Fm1Studio; hold **HOME** 2 s to come back.
- **An engine is greyed out:** PHYS, ACID, JUNO and P600 play on four tracks at most, together; FM on one.
- **PRESETS does not change my sound:** you edited it (`*`): it shows the next one in gold, **OCT+** loads it.
- **I made a mistake:** hold SAVE and press OCT− (undo), or SAVE then UNDO.
- **The click is in my recording:** the metronome is also in the USB audio, turn it off (GLO, third page).
- More answers in the [manual](manual/index.html), under *Help*.

## KAWA

Gabare's tracker is [KAWA](https://github.com/Guizmoh/Kawa-Tracker-Fm1) by Omnipotard: the sequencer, its six tracks,
its effects and tools, the installer, the web emulator and the manual are their work, and most of this page is taken
from KAWA's. KAWA is free and open; if you enjoy it, thank them: **[Buy Omnipotard a beer on Ko-fi](https://ko-fi.com/omnipotard)**.

## Credits and licence

Gabare is GPL-3.0-only: you may use, change and share it, and whoever receives a firmware built from it also receives
its source code. It is [KAWA](https://github.com/Guizmoh/Kawa-Tracker-Fm1) by Omnipotard (with the live effects of
[K-GLITCH](https://github.com/Guizmoh/K-Glitch)), built on [Dinghy](https://github.com/zvenson/dinghy) (zvenson),
[Felucca](https://github.com/hugelton/Felucca) (Leo Kuroshita, Hügelton Instruments) and
[SLOOP](https://github.com/isod89/sloop-fm1) (isod89). Its engines come from [Skiff](https://github.com/illuminus5/skiff)
(illuminus5), [JIANT](https://github.com/juanjiant-bit/JIANT) (Juan Ignacio Antonucci), SLOOP,
[Clipper](https://github.com/isod89/clipper-fm1) (3dSam) and [Guru-600](https://github.com/MarcGoudy/guru-600)
(Marc Massé); PHYS has models of DaisySP and Rings (MIT). The second core comes from felucca-bsp (Kerem Kilic's
[Melodee](https://github.com/keremimo/melodee), Charles Vestal, Leo Kuroshita; MPL-2.0). The FM engine is msfa (Dexed,
Apache-2.0); the FM-1's original voices are M-VAVE's (Apache-2.0). Details in [LICENSING.md](LICENSING.md). "M-VAVE"
and "FM-1" belong to their owners; Gabare is neither made nor endorsed by them, nor by the authors of KAWA, Skiff,
JIANT or Guru-600.

*For developers:* the source, the build, the tests and the file formats are in [`source/`](source/BUILDING.md).
