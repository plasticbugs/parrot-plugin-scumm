// Runs a SCUMM game from the vendored frank-quest/ScummVM core on the Mac,
// headless and on a virtual clock, for previewing pictures and testing an
// encoder. See run.sh for how it is built and driven.
//
//   scumm_host <game dir> <out dir>
//
// Environment (all optional):
//   SCUMM_INPUT      the input script, or @file to read it from a file
//   SCUMM_RUN_MS     virtual ms to run before quitting (default 120000)
//   SCUMM_SHOTS      PNGs at these virtual ms, e.g. "1000,5000,20000"
//   SCUMM_SHOT_EVERY a PNG every N virtual ms as well
//   SCUMM_FRAMELOG   frame log file name in <out dir> (default frames.bin;
//                    a name ending in .gz is gzip-compressed; "" = none)
//   SCUMM_FRAMELOG_MS  only log frames in this window of virtual ms,
//                    "FROM-TO" (default: all); the first record in it is
//                    a full one (every flag set)
//   SCUMM_MUSIC      adlib (default) | mt32 | gm | pcjr | pcspk | cms | none |
//                    psg (the console's: psgmix.cpp; psg.wav, psg.txt, and opl.txt:
//                    the AdLib driver's OPL writes in a SCUMM v5 game)
//   SCUMM_PSG        1 = psgmix and psg.txt with any SCUMM_MUSIC, as the cart
//                    (with mt32: MIDI out, and the PSG all speech)
//   SCUMM_SPEECH     0 = no speech on the PSG (speechdac.h); 1 (default) = as
//                    the cart, with MIDI only (mt32, gm); 2 = without MIDI
//                    too. Without it psg.txt is 0.2.10's. With it, psg.wav has the DAC too (the
//                    console's lists' timing: 5,962 samples a second, lists
//                    back to back), dac.wav the DAC alone, and speech.bin each
//                    list's sound
//   SCUMM_PSG_PHASE  0-1: the TV frames that far on
//   SCUMM_LEAD_MS    the speech this far behind the mixer (default 200, as
//                    the cart; 0: 0.2.11's, a list's worth and 6 ms)
//   SCUMM_GAPS       FROM,EVERY,LEN[,COUNT]: the engine away LEN virtual ms
//                    (no mixer, no timers, no lists) every EVERY
//                    from FROM, COUNT times (default: on to the end); the
//                    cart's timer builds the speech's lists meanwhile
//   SCUMM_TICK       0 = not that: the console runs the last list again
//                    (0.2.11; the menu's L counts those with samples)
//   SCUMM_MUSIC_LEAD_MS  the PSG's music from the AdLib driver without MIDI
//                    made in the mixer's time and played this far behind
//                    (psgq.h; default 150, as the cart; 0: as 0.2.10, psgmix
//                    called at each list)
//   SCUMM_VOICELOG   1 = voices.txt: each TV frame, each tone playing an OPL
//                    channel (psgmix_voice_log)
//   SCUMM_STRETCH    1 = stretch.txt: the engine's stretches (Mac time, and
//                    its thread's CPU time) between the calls the cart's
//                    service() runs in
//   SCUMM_CART_X     the engine's time as the cart's: each stretch's Mac CPU
//                    time this many times over is a gap (the engine away, as
//                    SCUMM_GAPS), from SCUMM_CART_FROM ms on (default 0)
//   SCUMM_MIDI_LEAD_MS  with SCUMM_MUSIC=mt32 or gm: each MIDI message's
//                    timing, as 0.2.20 sent it (as made, USB's work only while
//                    the engine calls) and as 0.2.21 does (this long after the
//                    time it was meant for, from the cart's tick; default 150,
//                    as the cart): midistamp.txt, midi-0.2.20.txt and
//                    midi-0.2.21.txt (midi.txt's form, at those times, for
//                    midi2wav), and the jitter of each, over
//   SCUMM_MIDI_WINDOW  FROM-TO virtual ms (default: all)
//   SCUMM_WAV        1 = also write the mixer output to <out dir>/audio.wav
//   SCUMM_RATE       mixer rate (default 22050)
//   SCUMM_WALL_S     wall-clock limit in seconds (default 600)
//   SCUMM_STACK_KB   stack for the engine thread (default 1024), whose
//                    high-water mark is reported at the end
//   SCUMM_DEBUG      ScummVM debug level (default 0)
//   SCUMM_STATELOG   1 = print the pointer's visibility, the cutscene flag and
//                    an actor's message (where it is) as they change
//
// Input script: entries separated by ';' or newlines, '#' starts a comment.
// Each entry is "<time> <command> [args]"; <time> is virtual ms, "12s" or
// "12.5s" for seconds, or "+N"/"+Ns" relative to the previous entry.
//   move X Y        mouse to X,Y (game coordinates, 320x200)
//   click X Y       move, left button down, up 80 ms later
//   rclick X Y      same with the right button
//   ldown / lup / rdown / rup
//   key NAME        key down, up 80 ms later. NAME: esc, enter, space, tab,
//                   backspace, f1..f12, period (or "."), a single character
//   keydown NAME / keyup NAME
//   type TEXT       each character of TEXT as a key, 150 ms apart
//   shot NAME       PNG named <ms>_NAME.png
//   objects         list the room's objects and actors in rooms.txt
//   save SLOT [DESC] / load SLOT   ScummVM save/load through the engine
//   saves           each slot 0-9 as the cart's save screen reads it
//   quit
//
// Output in <out dir>: PNGs (320x200 picture, palette applied, cursor
// composited, shake applied), the frame log (format below), midi.txt (every
// message the music driver gets, with virtual ms), pcjr.txt (SN76489-style
// channel changes, SCUMM_MUSIC=pcjr), rooms.txt (each room entered: its
// objects and actors, where they are on screen, a point to click), saves/,
// audio.wav if asked for.
//
// Frame log: a 16-byte header, "SCUMMFL1", u16 width, u16 height, u16 16,
// u16 0, then one record per updateScreen() after which anything shown
// (picture, palette, cursor, shake) differs from the last record. All
// numbers little endian. A record:
//    0 u32  "SFRM"
//    4 u32  virtual time, ms
//    8 u32  number of updateScreen() calls so far
//   12 u16  flags: 1 cursor visible, 2 cursor has a palette,
//                  4 picture changed, 8 palette changed, 16 cursor changed,
//                  32 overlay shown, 64 a cutscene (or the player's input
//                  off: ScummEngine::movieCartCutscene())
//   14 i16  mouse x  16 i16 mouse y  (where the cursor hotspot is)
//   18 i16  shake offset (picture moved down by this many lines)
//   20 u16  cursor width  22 u16 cursor height
//   24 i16  cursor hotspot x  26 i16 hotspot y
//   28 u8   cursor transparent colour  29 u8 0  30 u16 0
//   32      width*height picture bytes (palette indices)
//           768 palette bytes (R,G,B for 256 colours, 0-255)
//           cursor width*height bytes (indices; the transparent one = clear)
//           768 cursor palette bytes, only when flag 2 is set

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <errno.h>
#include <time.h>
#include <pthread.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <malloc/malloc.h>
#include <zlib.h>

#include <deque>
#include <map>
#include <string>
#include <vector>
#include <algorithm>

#include "common/scummsys.h"
#include "common/system.h"
#include "common/events.h"
#include "common/config-manager.h"
#include "common/fs.h"
#include "common/archive.h"
#include "common/debug.h"
#include "common/textconsole.h"
#include "graphics/surface.h"
#include "graphics/palette.h"
#include "backends/events/default/default-events.h"
#include "backends/timer/default/default-timer.h"
#include "backends/saves/default/default-saves.h"
#include "backends/fs/posix/posix-fs-factory.h"
#include "backends/fs/rp2350/rp2350-fs-factory.h"
#include "frank_quest_fs.h"
#include "backends/audiocd/rp2350/rp2350-audiocd.h"
#include "audio/mixer_intern.h"
#include "audio/mididrv.h"
#include "audio/mpu401.h"
#include "audio/musicplugin.h"
#include "base/plugins.h"
#include "engines/engine.h"
#include "engines/metaengine.h"
#include "scumm/scumm.h"
namespace Scumm { extern Common::Rect g_movieCartMsgRect; }   // string.cpp (MovieCart): where an actor's message is
#include "scumm/resource.h"
#include "scumm/music.h"
#include "scumm/sound.h"
#include "scumm/object.h"
#include "scumm/actor.h"
#include "scumm/gfx.h"
#ifndef NO_PCJR_TAP
#include "scumm/players/player_v2.h"
#endif

// ---- two functions frank-quest never compiled ---------------------------
// audio/audiostream.cpp (openStreamFile) and graphics/wincursor.cpp (NE
// cursor groups) refer to them from code nothing calls; the device's GCC
// link with --gc-sections drops those callers, the Mac's linker wants a
// definition anyway.
#include "audio/decoders/quicktime.h"
#include "common/winexe_ne.h"

namespace Audio {
SeekableAudioStream *makeQuickTimeStream(Common::SeekableReadStream *stream, DisposeAfterUse::Flag dispose) {
	warning("host: QuickTime audio isn't built");
	if (dispose == DisposeAfterUse::YES)
		delete stream;
	return 0;
}
}

namespace Common {
SeekableReadStream *NEResources::getResource(const WinResourceID &, const WinResourceID &) {
	warning("host: NE resources aren't built");
	return 0;
}
}

// ---- settings -----------------------------------------------------------

static std::string g_gameDir, g_outDir;
static uint32 g_runMs = 120000;
static uint32 g_logFrom = 0, g_logTo = 0xFFFFFFFF;
static uint32 g_shotEvery = 0;
static int g_rate = 22050;
static int g_wallLimit = 600;
static std::string g_music = "adlib";

static const char *env(const char *name, const char *def) {
	const char *v = getenv(name);
	return v ? v : def;
}

// ---- virtual clock ------------------------------------------------------

static uint32 g_now = 0;          // virtual ms
static double g_wallStart;
static uint64_t g_busyAdvances = 0;  // ms added because nothing ever slept

static double wallSeconds() {
	struct timeval tv;
	gettimeofday(&tv, 0);
	return tv.tv_sec + tv.tv_usec / 1e6;
}

static uint32 hostNow() { return g_now; }

// ---- SCUMM_MUSIC=psg: the console's PSG (psgmix.cpp), modelled -----------------
#include "../src/psgmix.h"
#include "../src/speechdac.h"
#include "../src/psgq.h"
#include "../src/scummconf.h"
#include "../src/midiq.h"
#include "../src/midistamp.h"

// An SN76489 as the ColecoVision has it: three square tones and a noise
// channel (15-bit shift register, white noise from bits 0 and 1), 2 dB
// attenuation steps; the bytes as the console writes them.
struct Sn76489 {
	int period[3] = {1, 1, 1}, att[4] = {15, 15, 15, 15}, noise = 0, latch = 0;
	double phase[4] = {0, 0, 0, 0};
	int out[4] = {1, 1, 1, 1};
	uint16_t lfsr = 0x4000;
	// while speech plays: the tones from dacFirst on (1: tones 1 and 2; 0:
	// all three) at a period of 1 are the DAC, a level each by the measured
	// ladder (speechdac.h), not a tone
	bool dac = false;
	int dacFirst = 1;
	double dacHp = 0, dacLast = 0;      // the DAC through a 20 Hz high-pass (the TV's coupling)
	// the DAC's level now (0 when it isn't up)
	double dacLevel() const {
		if (!dac) return 0;
		double v = 0;
		for (int c = dacFirst; c < 3; c++)
			if (period[c] == 1) v += sdac_tone_level(c, att[c]);
		return v;
	}
	bool dacParked() const {
		for (int c = dacFirst; c < 3; c++)
			if (period[c] != 1) return false;
		return true;
	}
	void write(uint8_t b) {
		if (b & 0x80) {
			latch = (b >> 4) & 7;
			int ch = latch >> 1;
			if (latch & 1) att[ch] = b & 15;
			else if (ch < 3) period[ch] = (period[ch] & 0x3F0) | (b & 15);
			else { noise = b & 7; lfsr = 0x4000; }
		} else if (!(latch & 1) && (latch >> 1) < 3) {
			int ch = latch >> 1;
			period[ch] = (period[ch] & 15) | (b & 0x3F) << 4;
		}
	}
	// n samples at rate, mono; the DAC's level over them dacAvg (the
	// levels its writes made, each for its time) or, < 0, as it is now
	void render(int16_t *buf, int n, int rate, double dacAvg = -1) {
		const double tick = 3579545.0 / 16 / rate;     // the chip's /16 clock, per sample
		for (int i = 0; i < n; i++) {
			double mix = 0;
			for (int c = 0; c < 4; c++) {
				int p = c < 3 ? (period[c] ? period[c] : 1) : ((noise & 3) == 3 ? (period[2] ? period[2] : 1) : 16 << (noise & 3));
				phase[c] += tick;
				while (phase[c] >= p) {
					phase[c] -= p;
					if (c < 3) out[c] ^= 1;
					else {
						// the noise steps on each rising edge of its rate
						out[3] ^= 2;
						if (out[3] & 2) {
							int fb = (noise & 4) ? ((lfsr ^ (lfsr >> 1)) & 1) : (lfsr & 1);
							lfsr = (uint16_t)((lfsr >> 1) | (fb << 14));
						}
					}
				}
				int level = c < 3 ? (out[c] & 1) : (lfsr & 1);
				if (dac && c >= dacFirst && c < 3 && period[c] == 1) continue;
				if (att[c] < 15) mix += (level ? 1.0 : -1.0) * pow(10.0, -att[c] * 2 / 20.0);
			}
			if (dac || dacHp != 0) {
				// a tone swings 2 between its two levels here, a channel of the
				// DAC from 0 to 1 of its ladder: twice that
				const double x = 2 * (dacAvg >= 0 && dac ? dacAvg : dacLevel());
				dacHp = 0.9943 * (dacHp + x - dacLast);
				dacLast = x;
				if (!dac && fabs(dacHp) < 1e-4) dacHp = dacLast = 0;
				mix += dacHp;
			}
			int v = (int)(mix * 6000);
			buf[i] = (int16_t)(v > 32767 ? 32767 : v < -32768 ? -32768 : v);
		}
	}
};

static bool g_psg = false;
static Sn76489 g_sn;
static FILE *g_psgWav = 0, *g_psgLog = 0;
static uint64_t g_psgSamples = 0, g_psgFrames = 0;
static double g_psgFrameOwed = 0;
static uint32 g_psgSampleOwed = 0;
// SCUMM_STRETCH=1: the engine's stretches (Mac time) between the calls the cart's
// service() runs in (getMillis, delayMillis, updateScreen, pollEvent)
#include <chrono>
static bool g_stretchOn = false;
static double g_markEnd = 0, g_markCpu = 0;
static std::vector<std::pair<float, uint32>> g_stretches;   // (us, virtual ms)
static std::vector<float> g_stretchCpu;                      // (the engine thread's CPU us)
// with SCUMM_FATFS: the card's sectors each stretch read (and the FAT's), and
// the most one OSystem call read (the mixer's: the speech's file)
extern "C" unsigned long diskio_image_sectors, diskio_image_fat_sectors;
static unsigned long g_markSec = 0, g_markFat = 0, g_callSecMax = 0;
static std::vector<std::pair<uint32, uint32>> g_stretchSec;   // (sectors, FAT sectors)
static inline double macUs() {
	return std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now().time_since_epoch()).count();
}
// SCUMM_CART_X: the engine's CPU time (the Mac's) since the last OSystem
// call, so many times over, owed as a gap (OSystem_Host::away())
static double g_cartX = 0, g_cartOwedUs = 0, g_cartCpuOut = 0, g_cartMaxUs = 0;
static uint32 g_cartFrom = 0, g_cartGaps = 0, g_cartGapMs = 0;
static int g_cartDepth = 0;                 // inside an OSystem call (nested ones aren't the engine's stretches)
static inline double cpuUs() { return clock_gettime_nsec_np(CLOCK_THREAD_CPUTIME_ID) / 1000.0; }
static void cartIn();
static void cartOut() {
	if (g_cartX > 0 && --g_cartDepth == 0) g_cartCpuOut = cpuUs();
}
static inline void markIn() {
	cartIn();
	if (!g_stretchOn) return;
	const double t = macUs();
	if (g_markEnd) {
		g_stretches.push_back({(float)(t - g_markEnd), g_now});
		g_stretchCpu.push_back((float)(cpuUs() - g_markCpu));
		g_stretchSec.push_back({(uint32)(diskio_image_sectors - g_markSec), (uint32)(diskio_image_fat_sectors - g_markFat)});
		g_markSec = diskio_image_sectors;    // (the call's from here)
	}
}
static inline void markOut() {
	cartOut();
	if (!g_stretchOn) return;
	g_markEnd = macUs();
	g_markCpu = cpuUs();
	if (diskio_image_sectors - g_markSec > g_callSecMax) g_callSecMax = diskio_image_sectors - g_markSec;
	g_markSec = diskio_image_sectors;
	g_markFat = diskio_image_fat_sectors;
}

// the speech (speechdac.h), as the cart sends it: SCUMM_SPEECH, a computer's
// MIDI (SCUMM_MUSIC=mt32 or gm: the PSG all speech) or not
static bool g_speech = false, g_midi = false, g_lastPcm = false;
static sdac_t g_dac;
static uint8_t g_samples[SDAC_N * SDAC_MAX_B], g_lastSamples[SDAC_N * SDAC_MAX_B];
static FILE *g_dacWav = 0, *g_speechLog = 0;
static uint64_t g_pcmLists = 0, g_dacSamples = 0;
// SCUMM_GAPS: the engine away (OSystem_Host::pump), the mixer's samples it
// owes meanwhile; SCUMM_TICK: the cart's timer builds the speech's lists
static bool g_away = false, g_tick = true;
static uint32_t g_mixDebt = 0, g_gapFrom = 0, g_gapEvery = 0, g_gapLen = 0, g_gapCount = 0xFFFFFFFF;
static uint32_t g_gaps = 0, g_tickLists = 0, g_lateRuns = 0, g_latePcm = 0, g_heldLists = 0;
// SCUMM_MUSIC_LEAD_MS: psgq (as the cart's service())
static psgq_t g_mq;
static bool g_mqOn = false;
static uint32_t g_musicLead = 150;
static uint64_t g_mqBase = 0, g_mqFrames = 0, g_mixMade = 0;
static FILE *g_mqLog = 0;                   // mq.txt: each frame pushed, at its time in the mixer's (ms)
static uint64_t mqEnd(uint64_t f) { return g_mqBase + (f * 59736 * (uint64_t)g_rate + 3579544) / 3579545; }
// PSG bytes at their times in a list, in psg.wav's samples (a list with
// samples has 100 of them, spread through it, each byte 52 T after the last)
struct TimedWrite { double at; uint8_t n, b[16]; };
static std::deque<TimedWrite> g_writes;
// the lists' timing (gbkernel.asm's costs: nescv.c's sample lists): the
// first sample's PSG bytes this long after the list's start, then every
// PCM_STEP; a list with samples NESCV_PCM_T long
#define HOST_PCM_FIRST (357 + 46)
#define HOST_PCM_STEP(nb) ((((nb) == 3 ? 60336.0 : 60036.0) - 357 - (75 + (nb) * 52) - 65) / 99)

static void psgWrite(const uint8_t *b, int n) {
	for (int i = 0; i < n; i++) g_sn.write(b[i]);
}

// one virtual ms of the console's PSG: its TV frames' bytes, its samples
static void psgPump() {
	// lists with samples come every NESCV_PCM_T (the console runs them back
	// to back); without, a TV frame apart
	const double rate = g_lastPcm ? 3579545.0 / g_dac.list_t : 59.9227;
	g_psgFrameOwed += rate / 1000;
	while (g_psgFrameOwed >= 1) {
		g_psgFrameOwed -= 1;
		const int nb = g_dac.tones;
		// the engine away: the cart's timer builds the list while the speech
		// plays (cart.cpp's tick(): no psgmix bytes but with MIDI); or the
		// console runs the last again, its samples too
		if (g_away && !(g_tick && (g_lastPcm || g_mqOn))) {
			g_heldLists++;
			if (g_lastPcm) {
				g_lateRuns++;
				const double t0 = g_psgSamples + (1 - g_psgFrameOwed / (rate / 1000)) * g_rate / 1000.0 + g_rate / 1000.0;
				for (int k = 0; k < SDAC_N; k++)
					for (int i = 0; i < nb; i++) {
						TimedWrite w;
						w.at = t0 + (HOST_PCM_FIRST + k * HOST_PCM_STEP(nb) + i * 52) * g_rate / 3579545.0;
						w.n = 1;
						w.b[0] = g_lastSamples[k * nb + i];
						g_writes.push_back(w);
					}
			}
			continue;
		}
		if (g_lateRuns) {                   // as the cart's new_frame() after them
			sdac_late(&g_dac, (int)g_lateRuns);
			g_latePcm += g_lateRuns;
			g_lateRuns = 0;
		}
		if (g_away) g_tickLists++;
		uint8_t b[16];
		const bool pcm = g_speech && sdac_list(&g_dac, g_samples, g_away ? g_mixDebt : 0);
		int n = 0;
		if (g_mqOn) n = psgq_pop(&g_mq, b);
		else if (!g_away || g_midi) {
			if (g_speech) psgmix_tones(!pcm ? 3 : g_midi ? 0 : 1);
			n = psgmix_frame(b);
		}
		if (pcm) memcpy(g_lastSamples, g_samples, sizeof g_samples);
		g_psgFrames++;
		if (n && g_psgLog) {
			fprintf(g_psgLog, "%8u", g_now);
			for (int i = 0; i < n; i++) fprintf(g_psgLog, " %02x", b[i]);
			fputc('\n', g_psgLog);
		}
		if (g_speechLog) {
			// (pcm: the bytes a sample, 2 or 3; 0 none)
			uint8_t h[6] = {(uint8_t)g_now, (uint8_t)(g_now >> 8), (uint8_t)(g_now >> 16), (uint8_t)(g_now >> 24), (uint8_t)(pcm ? nb : 0), (uint8_t)n};
			fwrite(h, 1, 6, g_speechLog);
			fwrite(b, 1, n, g_speechLog);
			if (pcm) fwrite(g_samples, 1, SDAC_N * nb, g_speechLog);
		}
		// when it started, in psg.wav's samples: the crossing in this ms,
		// a ms on (a fixed lateness, so that all of it is still to come)
		const double t0 = g_psgSamples + (1 - g_psgFrameOwed / (rate / 1000)) * g_rate / 1000.0 + g_rate / 1000.0;
		if (pcm) {
			g_pcmLists++;
			TimedWrite w;
			w.at = t0;
			w.n = (uint8_t)n;
			memcpy(w.b, b, n);
			g_writes.push_back(w);
			for (int k = 0; k < SDAC_N; k++)
				for (int i = 0; i < nb; i++) {
					w.at = t0 + (HOST_PCM_FIRST + k * HOST_PCM_STEP(nb) + i * 52) * g_rate / 3579545.0;
					w.n = 1;
					w.b[0] = g_samples[k * nb + i];
					g_writes.push_back(w);
				}
		} else if (!g_writes.empty()) {     // after samples still to play: in turn
			TimedWrite w;
			w.at = std::max(t0, g_writes.back().at);
			w.n = (uint8_t)n;
			memcpy(w.b, b, n);
			g_writes.push_back(w);
		} else {
			psgWrite(b, n);
		}
		g_lastPcm = pcm;
	}
	g_psgSampleOwed += g_rate;
	int n = g_psgSampleOwed / 1000;
	g_psgSampleOwed %= 1000;
	if (n && g_psgWav) {
		int16_t buf[64], dac[64];
		// the DAC's level over each sample: its writes' levels, each for its
		// share of the sample (the states between a sample's writes too)
		const double half = g_dac.tones == 3 ? 1.05 : 0.70;
		for (int i = 0; i < n; i++) {
			const double s0 = (double)g_psgSamples;
			double acc = 0, t = s0;
			while (!g_writes.empty() && g_writes.front().at < s0 + 1) {
				const double at = std::max(g_writes.front().at, s0);
				acc += g_sn.dacLevel() * (at - t);
				t = at;
				psgWrite(g_writes.front().b, g_writes.front().n);
				g_writes.pop_front();
				g_sn.dac = g_speech && (g_lastPcm || !g_writes.empty()) && g_sn.dacParked();
			}
			g_sn.dac = g_speech && (g_lastPcm || !g_writes.empty()) && g_sn.dacParked();
			acc += g_sn.dacLevel() * (s0 + 1 - t);
			g_sn.render(buf + i, 1, g_rate, acc);
			double lv = g_sn.dac ? acc - sdac_mid(&g_dac) : 0;
			dac[i] = (int16_t)lrint(lv / half * 14000);
			g_psgSamples++;
		}
		fwrite(buf, 2, n, g_psgWav);
		if (g_dacWav) {
			fwrite(dac, 2, n, g_dacWav);
			g_dacSamples += n;
		}
	}
}

// SCUMM_MUSIC=psg: opl.txt, the AdLib driver's OPL writes (virtual ms, register, value)
static FILE *g_oplLog = 0;
static void oplLog(int reg, int val) {
	if (g_oplLog) fprintf(g_oplLog, "%u %02x %02x\n", g_now, reg, val);
}
// SCUMM_VOICELOG=1: voices.txt, each TV frame's tone channels playing OPL channels
// (virtual ms, tone, OPL channel, pitch as a period before the bass's octaves up, period, attenuation)
static FILE *g_voiceLog = 0;
static void voiceLog(int ch, int voice, float pitch, int period, int att) {
	if (g_voiceLog) fprintf(g_voiceLog, "%u %d %d %.2f %d %d\n", g_now, ch, voice, pitch, period, att);
}

static void monoWavClose(FILE *&f, uint64_t samples) {
	if (!f) return;
	uint8_t h[44];
	auto le32 = [](uint8_t *p, uint32_t v) { p[0] = v; p[1] = v >> 8; p[2] = v >> 16; p[3] = v >> 24; };
	uint32_t data = (uint32_t)(samples * 2);
	memcpy(h, "RIFF", 4); le32(h + 4, 36 + data); memcpy(h + 8, "WAVEfmt ", 8);
	le32(h + 16, 16); h[20] = 1; h[21] = 0; h[22] = 1; h[23] = 0;
	le32(h + 24, g_rate); le32(h + 28, g_rate * 2); h[32] = 2; h[33] = 0; h[34] = 16; h[35] = 0;
	memcpy(h + 36, "data", 4); le32(h + 40, data);
	fseek(f, 0, SEEK_SET);
	fwrite(h, 1, 44, f);
	fclose(f);
	f = 0;
}

static void psgFinish() {
	if (g_oplLog) fclose(g_oplLog);
	if (g_psgLog) fclose(g_psgLog);
	if (g_mqLog) fclose(g_mqLog);
	if (g_speechLog) fclose(g_speechLog);
	monoWavClose(g_psgWav, g_psgSamples);
	monoWavClose(g_dacWav, g_dacSamples);
}

// ---- PNG ------------------------------------------------------------

static void put32(uint8_t *p, uint32_t v) {
	p[0] = v >> 24; p[1] = v >> 16; p[2] = v >> 8; p[3] = v;
}

static void pngChunk(FILE *f, const char *type, const uint8_t *data, uint32_t len) {
	uint8_t b[8];
	put32(b, len);
	memcpy(b + 4, type, 4);
	fwrite(b, 1, 8, f);
	if (len)
		fwrite(data, 1, len, f);
	uLong c = crc32(0, (const Bytef *)type, 4);
	c = crc32(c, data, len);
	put32(b, (uint32_t)c);
	fwrite(b, 1, 4, f);
}

static void writePngRgb(const std::string &path, const uint8_t *rgb, int w, int h) {
	std::vector<uint8_t> raw((size_t)h * (w * 3 + 1));
	for (int y = 0; y < h; y++) {
		raw[(size_t)y * (w * 3 + 1)] = 0;
		memcpy(&raw[(size_t)y * (w * 3 + 1) + 1], rgb + (size_t)y * w * 3, (size_t)w * 3);
	}
	uLongf zlen = compressBound(raw.size());
	std::vector<uint8_t> z(zlen);
	compress2(z.data(), &zlen, raw.data(), raw.size(), 9);
	FILE *f = fopen(path.c_str(), "wb");
	if (!f) {
		perror(path.c_str());
		return;
	}
	static const uint8_t sig[8] = {0x89, 'P', 'N', 'G', 13, 10, 26, 10};
	fwrite(sig, 1, 8, f);
	uint8_t ihdr[13];
	put32(ihdr, w);
	put32(ihdr + 4, h);
	ihdr[8] = 8; ihdr[9] = 2; ihdr[10] = ihdr[11] = ihdr[12] = 0;
	pngChunk(f, "IHDR", ihdr, 13);
	pngChunk(f, "IDAT", z.data(), (uint32_t)zlen);
	pngChunk(f, "IEND", nullptr, 0);
	fclose(f);
}

// ---- what is on the screen ----------------------------------------------

struct Shown {
	int w = 0, h = 0;
	std::vector<uint8_t> pixels;
	uint8_t palette[768];
	bool cursorVisible = false;
	bool cursorPalOn = false;
	uint8_t cursorPal[768];
	int mouseX = 0, mouseY = 0;
	int shake = 0;
	int cw = 0, ch = 0, hotX = 0, hotY = 0;
	uint8_t key = 0;
	std::vector<uint8_t> cursor;
	bool overlay = false;
	Shown() { memset(palette, 0, sizeof palette); memset(cursorPal, 0, sizeof cursorPal); }
};

static void composite(const Shown &s, std::vector<uint8_t> &rgb) {
	rgb.assign((size_t)s.w * s.h * 3, 0);
	for (int y = 0; y < s.h; y++) {
		int sy = y - s.shake;
		if (sy < 0 || sy >= s.h)
			continue;
		const uint8_t *src = &s.pixels[(size_t)sy * s.w];
		uint8_t *dst = &rgb[(size_t)y * s.w * 3];
		for (int x = 0; x < s.w; x++) {
			const uint8_t *c = &s.palette[src[x] * 3];
			dst[x * 3] = c[0]; dst[x * 3 + 1] = c[1]; dst[x * 3 + 2] = c[2];
		}
	}
	if (!s.cursorVisible || s.cursor.empty())
		return;
	const uint8_t *pal = s.cursorPalOn ? s.cursorPal : s.palette;
	for (int cy = 0; cy < s.ch; cy++) {
		int y = s.mouseY - s.hotY + cy;
		if (y < 0 || y >= s.h)
			continue;
		for (int cx = 0; cx < s.cw; cx++) {
			int x = s.mouseX - s.hotX + cx;
			if (x < 0 || x >= s.w)
				continue;
			uint8_t p = s.cursor[(size_t)cy * s.cw + cx];
			if (p == s.key)
				continue;
			const uint8_t *c = &pal[p * 3];
			uint8_t *d = &rgb[((size_t)y * s.w + x) * 3];
			d[0] = c[0]; d[1] = c[1]; d[2] = c[2];
		}
	}
}

static int g_pngCount = 0;
static bool g_stateLog = false;

static void savePng(const Shown &s, const std::string &name) {
	if (s.w == 0)
		return;
	std::vector<uint8_t> rgb;
	composite(s, rgb);
	writePngRgb(g_outDir + "/" + name, rgb.data(), s.w, s.h);
	g_pngCount++;
}

// ---- frame log ----------------------------------------------------------

class FrameLog {
public:
	bool open(const std::string &path) {
		_gz = path.size() > 3 && path.compare(path.size() - 3, 3, ".gz") == 0;
		if (_gz)
			_gzf = gzopen(path.c_str(), "wb6");
		else
			_f = fopen(path.c_str(), "wb");
		return _gz ? _gzf != 0 : _f != 0;
	}
	bool isOpen() const { return _f || _gzf; }
	void header(int w, int h) {
		if (_wroteHeader)
			return;
		uint8_t b[16];
		memcpy(b, "SCUMMFL1", 8);
		le16(b + 8, w); le16(b + 10, h); le16(b + 12, 16); le16(b + 14, 0);
		out(b, 16);
		_wroteHeader = true;
		_w = w; _h = h;
	}
	void record(const Shown &s, uint32 t, uint32 updates, uint16 flags) {
		if (!isOpen())
			return;
		if (s.w != _w || s.h != _h) {
			if (_wroteHeader) {
				fprintf(stderr, "framelog: screen size changed to %dx%d; not logged\n", s.w, s.h);
				return;
			}
			header(s.w, s.h);
		}
		uint8_t b[32];
		memset(b, 0, sizeof b);
		memcpy(b, "SFRM", 4);
		le32(b + 4, t);
		le32(b + 8, updates);
		le16(b + 12, flags);
		le16(b + 14, (uint16)s.mouseX);
		le16(b + 16, (uint16)s.mouseY);
		le16(b + 18, (uint16)s.shake);
		le16(b + 20, s.cw);
		le16(b + 22, s.ch);
		le16(b + 24, (uint16)s.hotX);
		le16(b + 26, (uint16)s.hotY);
		b[28] = s.key;
		out(b, 32);
		out(s.pixels.data(), s.pixels.size());
		out(s.palette, 768);
		if (!s.cursor.empty())
			out(s.cursor.data(), s.cursor.size());
		if (flags & 2)
			out(s.cursorPal, 768);
		_records++;
	}
	void close() {
		if (_f) fclose(_f);
		if (_gzf) gzclose(_gzf);
		_f = 0; _gzf = 0;
	}
	uint64_t bytes() const { return _bytes; }
	uint32 records() const { return _records; }
private:
	static void le16(uint8_t *p, uint32 v) { p[0] = v; p[1] = v >> 8; }
	static void le32(uint8_t *p, uint32 v) { p[0] = v; p[1] = v >> 8; p[2] = v >> 16; p[3] = v >> 24; }
	void out(const void *d, size_t n) {
		if (_gz) gzwrite(_gzf, d, (unsigned)n);
		else fwrite(d, 1, n, _f);
		_bytes += n;
	}
	FILE *_f = 0;
	gzFile _gzf = 0;
	bool _gz = false, _wroteHeader = false;
	int _w = 0, _h = 0;
	uint64_t _bytes = 0;
	uint32 _records = 0;
};

static FrameLog g_frameLog;

// ---- input script -------------------------------------------------------

enum ActKind { A_EVENT, A_SHOT, A_SAVE, A_LOAD, A_QUIT, A_OBJECTS, A_SAVES };

struct Action {
	uint32 time;
	int seq;
	ActKind kind;
	Common::Event ev;
	std::string name;
	int slot = 0;
};

static std::vector<Action> g_actions;
static size_t g_nextAction = 0;
static int g_actionSeq = 0;

static bool keyFromName(const std::string &n0, Common::KeyState &k) {
	std::string n = n0;
	std::string lower = n;
	for (auto &c : lower) c = tolower((unsigned char)c);
	k.flags = 0;
	if (lower == "esc" || lower == "escape") { k.keycode = Common::KEYCODE_ESCAPE; k.ascii = 27; return true; }
	if (lower == "enter" || lower == "return") { k.keycode = Common::KEYCODE_RETURN; k.ascii = 13; return true; }
	if (lower == "space") { k.keycode = Common::KEYCODE_SPACE; k.ascii = ' '; return true; }
	if (lower == "tab") { k.keycode = Common::KEYCODE_TAB; k.ascii = 9; return true; }
	if (lower == "backspace") { k.keycode = Common::KEYCODE_BACKSPACE; k.ascii = 8; return true; }
	if (lower == "period" || n == ".") { k.keycode = Common::KEYCODE_PERIOD; k.ascii = '.'; return true; }
	if (lower.size() >= 2 && lower[0] == 'f' && isdigit((unsigned char)lower[1])) {
		int f = atoi(lower.c_str() + 1);
		if (f >= 1 && f <= 12) {
			k.keycode = (Common::KeyCode)(Common::KEYCODE_F1 + f - 1);
			k.ascii = Common::ASCII_F1 + f - 1;
			return true;
		}
	}
	if (n.size() == 1) {
		unsigned char c = n[0];
		if (isupper(c)) {
			k.keycode = (Common::KeyCode)tolower(c);
			k.ascii = c;
			k.flags = Common::KBD_SHIFT;
		} else {
			k.keycode = (Common::KeyCode)c;
			k.ascii = c;
		}
		return true;
	}
	return false;
}

static void addEvent(uint32 t, Common::EventType type, int x = -1, int y = -1, const Common::KeyState *k = 0) {
	Action a;
	a.time = t;
	a.seq = g_actionSeq++;
	a.kind = A_EVENT;
	a.ev.type = type;
	a.ev.mouse.x = x;
	a.ev.mouse.y = y;
	if (k)
		a.ev.kbd = *k;
	g_actions.push_back(a);
}

static uint32 parseTime(const std::string &s, uint32 prev, bool &ok) {
	ok = true;
	bool rel = !s.empty() && s[0] == '+';
	std::string v = rel ? s.substr(1) : s;
	double ms;
	if (!v.empty() && v.back() == 's')
		ms = atof(v.substr(0, v.size() - 1).c_str()) * 1000.0;
	else
		ms = atof(v.c_str());
	if (v.empty() || !(isdigit((unsigned char)v[0]) || v[0] == '.'))
		ok = false;
	return (uint32)(rel ? prev + ms : ms);
}

static void parseScript(const std::string &text) {
	std::vector<std::string> entries;
	std::string cur;
	bool comment = false;
	for (char c : text) {
		if (c == '\n' || (c == ';' && !comment)) {
			entries.push_back(cur);
			cur.clear();
			comment = false;
		} else if (c == '#') {
			comment = true;
		} else if (!comment) {
			cur += c;
		}
	}
	entries.push_back(cur);

	uint32 prev = 0;
	for (auto &e : entries) {
		std::vector<std::string> tok;
		size_t i = 0;
		while (i < e.size()) {
			while (i < e.size() && isspace((unsigned char)e[i])) i++;
			if (i >= e.size()) break;
			size_t j = i;
			while (j < e.size() && !isspace((unsigned char)e[j])) j++;
			tok.push_back(e.substr(i, j - i));
			i = j;
		}
		if (tok.empty())
			continue;
		bool ok;
		uint32 t = parseTime(tok[0], prev, ok);
		if (!ok || tok.size() < 2) {
			fprintf(stderr, "input: can't read entry \"%s\"\n", e.c_str());
			exit(2);
		}
		prev = t;
		const std::string &cmd = tok[1];
		auto num = [&](size_t n) { return n < tok.size() ? atoi(tok[n].c_str()) : 0; };
		Common::KeyState k;
		if (cmd == "move") {
			addEvent(t, Common::EVENT_MOUSEMOVE, num(2), num(3));
		} else if (cmd == "click" || cmd == "rclick") {
			bool r = cmd == "rclick";
			addEvent(t, Common::EVENT_MOUSEMOVE, num(2), num(3));
			addEvent(t, r ? Common::EVENT_RBUTTONDOWN : Common::EVENT_LBUTTONDOWN, num(2), num(3));
			addEvent(t + 80, r ? Common::EVENT_RBUTTONUP : Common::EVENT_LBUTTONUP, num(2), num(3));
		} else if (cmd == "ldown" || cmd == "lup" || cmd == "rdown" || cmd == "rup") {
			Common::EventType ty = cmd == "ldown" ? Common::EVENT_LBUTTONDOWN :
				cmd == "lup" ? Common::EVENT_LBUTTONUP :
				cmd == "rdown" ? Common::EVENT_RBUTTONDOWN : Common::EVENT_RBUTTONUP;
			addEvent(t, ty);
		} else if (cmd == "key" || cmd == "keydown" || cmd == "keyup") {
			if (tok.size() < 3 || !keyFromName(tok[2], k)) {
				fprintf(stderr, "input: unknown key in \"%s\"\n", e.c_str());
				exit(2);
			}
			if (cmd != "keyup")
				addEvent(t, Common::EVENT_KEYDOWN, -1, -1, &k);
			if (cmd != "keydown")
				addEvent(cmd == "key" ? t + 80 : t, Common::EVENT_KEYUP, -1, -1, &k);
		} else if (cmd == "type") {
			size_t p = e.find("type");
			std::string text2 = e.substr(p + 4);
			while (!text2.empty() && isspace((unsigned char)text2[0])) text2.erase(0, 1);
			uint32 tt = t;
			for (char c : text2) {
				std::string one(1, c);
				if (c == ' ') one = "space";
				if (!keyFromName(one, k)) continue;
				addEvent(tt, Common::EVENT_KEYDOWN, -1, -1, &k);
				addEvent(tt + 80, Common::EVENT_KEYUP, -1, -1, &k);
				tt += 150;
			}
		} else if (cmd == "shot" || cmd == "save" || cmd == "load" || cmd == "quit" || cmd == "objects" || cmd == "saves") {
			Action a;
			a.time = t;
			a.seq = g_actionSeq++;
			a.kind = cmd == "shot" ? A_SHOT : cmd == "save" ? A_SAVE : cmd == "load" ? A_LOAD :
				cmd == "objects" ? A_OBJECTS : cmd == "saves" ? A_SAVES : A_QUIT;
			if (a.kind == A_SHOT)
				a.name = tok.size() > 2 ? tok[2] : "shot";
			else if (a.kind == A_SAVE || a.kind == A_LOAD) {
				a.slot = num(2);
				a.name = tok.size() > 3 ? tok[3] : "host save";
			}
			g_actions.push_back(a);
		} else {
			fprintf(stderr, "input: unknown command in \"%s\"\n", e.c_str());
			exit(2);
		}
	}
	std::stable_sort(g_actions.begin(), g_actions.end(), [](const Action &a, const Action &b) {
		return a.time != b.time ? a.time < b.time : a.seq < b.seq;
	});
}

// ---- the MIDI's timing: 0.2.20's and 0.2.21's ---------------------------------
// Each MIDI message the driver sends (LogMidiDriver, a StampedMpu401 as the
// cart's): the time it was meant for (its stamp, midistamp.h), when the
// engine made it, and when its last USB packet went out, two ways:
//   A, 0.2.20: into TinyUSB's FIFO as it's made, the FIFO sent on only
//      while the engine calls the OSystem (USB's work was in service())
//   B, 0.2.21: midiq.c, as the cart's usbmidi_dev.c, each message
//      MIDI_LEAD_MS after its stamp, from the tick (every ms, the engine
//      away or not)
// USB as TinyUSB's MIDI device has it: a FIFO of 1024 bytes (256 USB-MIDI
// packets of 4 bytes: a channel message each, a SysEx's 3 bytes each), and
// a transfer each time its task runs: 0.2.20 ran it at every service(), many
// times a ms while the engine calls (taken here as all the FIFO has), none
// while it's away; 0.2.21 runs it once a ms, 256 bytes (64 packets) at a
// time (tusb_config.h's CFG_TUD_MIDI_TX_EPSIZE).
struct MidiRec {
	uint32 stamp, made;             // us
	uint32 outA = 0, outB = 0;      // us: when its last packet went
	uint16 len, packets;
	std::string who, what;          // as midi.txt has it
};
static std::vector<MidiRec> g_mrec;
static bool g_midiModel = false;
static uint32 g_midiLead = 150000;  // us
static uint32 g_winFrom = 0, g_winTo = 0xFFFFFFFF;
static midiq_t g_midiq;
static uint8_t g_midiqBuf[16384];   // as the cart's (usbmidi_dev.c)
#define USB_FIFO_PACKETS 256
#define USB_PACKETS_MS 64           // (0.2.21)
struct UsbModel {
	std::deque<size_t> waiting;     // (A) made, the FIFO full
	std::deque<std::pair<size_t, int>> fifo;   // records, packets of each still to go
	int used = 0;
	void drain(uint32 now_us, bool b) {
		int budget = b ? USB_PACKETS_MS : USB_FIFO_PACKETS;
		while (budget && !fifo.empty()) {
			auto &f = fifo.front();
			const int k = std::min(budget, f.second);
			f.second -= k;
			used -= k;
			budget -= k;
			if (!f.second) {
				(b ? g_mrec[f.first].outB : g_mrec[f.first].outA) = now_us;
				fifo.pop_front();
			}
		}
	}
	void enter() {                  // (A)
		while (!waiting.empty() && used + g_mrec[waiting.front()].packets <= USB_FIFO_PACKETS) {
			fifo.push_back({waiting.front(), g_mrec[waiting.front()].packets});
			used += g_mrec[waiting.front()].packets;
			waiting.pop_front();
		}
	}
};
static UsbModel g_usbA, g_usbB;
static size_t g_bNext = 0;          // (B) the next record into the FIFO
static uint32 g_bLeft = 0;          // and its bytes still to come

static uint32 usbB_write(const uint8_t *b, uint32 n, void *) {
	(void)b;
	uint32 took = 0;
	while (took < n) {
		if (!g_bLeft) {
			const MidiRec &r = g_mrec[g_bNext];
			if (g_usbB.used + r.packets > USB_FIFO_PACKETS) break;
			g_usbB.fifo.push_back({g_bNext, r.packets});
			g_usbB.used += r.packets;
			g_bLeft = r.len;
		}
		const uint32 k = std::min(n - took, g_bLeft);
		took += k;
		g_bLeft -= k;
		if (!g_bLeft) g_bNext++;
	}
	return took;
}

static void midiMade(uint32 stamp, const uint8_t *m, uint32 n, bool sysex, const char *who, const std::string &what) {
	if (!g_midiModel) return;
	MidiRec r;
	r.stamp = stamp;
	r.made = hostNow() * 1000u;
	r.len = (uint16)(n + (sysex ? 2 : 0));
	r.packets = (uint16)(sysex ? (r.len + 2) / 3 : 1);
	r.who = who;
	r.what = what;
	g_mrec.push_back(r);
	g_usbA.waiting.push_back(g_mrec.size() - 1);
	g_usbA.enter();
	if (sysex) midiq_push_sysex(&g_midiq, stamp, m, n);
	else midiq_push(&g_midiq, stamp, m, n);
}

// each virtual ms (the cart's tick); away: the engine is (no service())
static void midiTick(bool away) {
	if (!g_midiModel) return;
	const uint32 now = hostNow() * 1000u;
	if (!away) {
		g_usbA.drain(now, false);
		g_usbA.enter();
	}
	g_usbB.drain(now, true);
	midiq_send(&g_midiq, now, g_midiLead, usbB_write, nullptr);
}

static void jitter(const char *name, std::vector<double> v, FILE *out) {
	if (v.empty()) return;
	std::vector<double> s = v;
	std::sort(s.begin(), s.end());
	const double med = s[s.size() / 2];
	std::vector<double> d;
	for (double x : v) d.push_back(fabs(x - med));
	std::sort(d.begin(), d.end());
	const double p99 = d[std::min(d.size() - 1, (size_t)(d.size() * 0.99))];
	const double p999 = d[std::min(d.size() - 1, (size_t)(d.size() * 0.999))];
	fprintf(out, "%-7s %6zu messages: after their time by %.1f ms (median), the jitter from that: worst %.1f ms, "
	        "99th percentile %.1f ms, 99.9th %.1f ms; worst late %.1f ms, early %.1f ms\n",
	        name, v.size(), med / 1000, d.back() / 1000, p99 / 1000, p999 / 1000, (s.back() - med) / 1000, (med - s.front()) / 1000);
}

static void midiFinish(const std::string &dir) {
	if (!g_midiModel || g_mrec.empty()) return;
	// what's still queued goes out (as the cart would, the engine gone)
	for (uint32 i = 0; i < 2000 && (g_usbA.used || !g_usbA.waiting.empty() || g_usbB.used || midiq_used(&g_midiq)); i++) {
		g_now++;
		midiTick(false);
	}
	FILE *f = fopen((dir + "/midistamp.txt").c_str(), "w");
	FILE *fa = fopen((dir + "/midi-0.2.20.txt").c_str(), "w");
	FILE *fb = fopen((dir + "/midi-0.2.21.txt").c_str(), "w");
	if (f) fprintf(f, "# stamp_ms made_ms out_0.2.20_ms out_0.2.21_ms bytes  (out_0.2.21 less the lead is when it was meant to be heard)\n");
	std::vector<double> a, b, made;
	for (const MidiRec &r : g_mrec) {
		if (f) fprintf(f, "%.3f %.3f %.3f %.3f %u %s %s\n", r.stamp / 1000.0, r.made / 1000.0, r.outA / 1000.0, r.outB / 1000.0,
		               r.len, r.who.c_str(), r.what.c_str());
		if (fa) fprintf(fa, "%8u %-5s %s\n", r.outA / 1000, r.who.c_str(), r.what.c_str());
		if (fb) fprintf(fb, "%8u %-5s %s\n", r.outB / 1000, r.who.c_str(), r.what.c_str());
		if (r.made / 1000 < g_winFrom || r.made / 1000 > g_winTo) continue;
		a.push_back((double)(int32)(r.outA - r.stamp));
		b.push_back((double)(int32)(r.outB - r.stamp - g_midiLead));
		made.push_back((double)(int32)(r.made - r.stamp));
	}
	for (FILE *x : {f, fa, fb})
		if (x) fclose(x);
	FILE *j = fopen((dir + "/jitter.txt").c_str(), "w");
	for (FILE *out : {stdout, j}) {
		if (!out) continue;
		fprintf(out, "MIDI timing, messages made %u-%u ms, against the time each was meant for (its timer period):\n", g_winFrom,
		        g_winTo == 0xFFFFFFFF ? g_now : g_winTo);
		jitter("made", made, out);
		jitter("0.2.20", a, out);
		jitter("0.2.21", b, out);
		fprintf(out, "0.2.21's queue: dropped %u, late (more than %u ms after the time and the lead) %u, the most late %.1f ms, "
		        "the most queued %u bytes; lead %u ms\n", g_midiq.dropped, MIDIQ_LATE_US / 1000, g_midiq.late, g_midiq.late_max / 1000.0,
		        g_midiq.used_max, g_midiLead / 1000);
		fprintf(out, "check: dropped %u late %u late_max_us %u\n", g_midiq.dropped, g_midiq.late, g_midiq.late_max);
	}
	if (j) fclose(j);
}

// ---- music logging ------------------------------------------------------

static FILE *g_midiLog = 0;
static uint64_t g_midiLines = 0;
static std::map<std::string, uint64_t> g_midiCounts;

static void midiLog(const char *who, const char *fmt, ...) GCC_PRINTF(2, 3);
static void midiLog(const char *who, const char *fmt, ...) {
	if (!g_midiLog)
		return;
	char buf[1024];
	va_list va;
	va_start(va, fmt);
	vsnprintf(buf, sizeof buf, fmt, va);
	va_end(va);
	fprintf(g_midiLog, "%8u %-5s %s\n", hostNow(), who, buf);
	g_midiLines++;
	std::string kind(buf, strcspn(buf, " "));
	g_midiCounts[kind]++;
}

// a channel message as midi.txt has it: who (ch<N>) and what
static void rawText(const char *who, uint32 b, char *ch, size_t chn, char *what, size_t wn) {
	byte st = b & 0xFF, d1 = (b >> 8) & 0x7F, d2 = (b >> 16) & 0x7F;
	snprintf(ch, chn, "%s%d", who, st & 0x0F);
	switch (st & 0xF0) {
	case 0x80: snprintf(what, wn, "off n=%d v=%d", d1, d2); break;
	case 0x90:
		if (d2) snprintf(what, wn, "on n=%d v=%d", d1, d2);
		else snprintf(what, wn, "off n=%d v=0", d1);
		break;
	case 0xA0: snprintf(what, wn, "aftertouch n=%d v=%d", d1, d2); break;
	case 0xB0: snprintf(what, wn, "cc %d=%d", d1, d2); break;
	case 0xC0: snprintf(what, wn, "prog %d", d1); break;
	case 0xD0: snprintf(what, wn, "pressure %d", d1); break;
	case 0xE0: snprintf(what, wn, "bend %+d", (int)((d2 << 7) | d1) - 8192); break;
	default: snprintf(ch, chn, "%s", who); snprintf(what, wn, "status %02x %02x %02x", st, d1, d2); break;
	}
}

static void midiLogRaw(const char *who, uint32 b) {
	char ch[16], what[64];
	rawText(who, b, ch, sizeof ch, what, sizeof what);
	midiLog(ch, "%s", what);
}

static std::string hexBytes(const byte *p, int n) {
	std::string s;
	char b[4];
	for (int i = 0; i < n; i++) {
		snprintf(b, sizeof b, "%s%02x", i ? " " : "", p[i]);
		s += b;
	}
	return s;
}

static void logCustomInstrument(const char *who, uint32 type, const byte *instr) {
	char tag[5] = { (char)(type >> 24), (char)(type >> 16), (char)(type >> 8), (char)type, 0 };
	if (type == MKTAG('A', 'D', 'L', ' '))
		midiLog(who, "instr ADL %s", hexBytes(instr, 30).c_str());
	else
		midiLog(who, "instr '%s'", tag);
}

// A MidiChannel that logs every call and passes it on to a real one (the
// AdLib emulator's), if there is one.
class LogChannel : public MidiChannel {
public:
	LogChannel(MidiDriver *owner, MidiChannel *inner, int id) : _owner(owner), _inner(inner), _id(id) {
		snprintf(_name, sizeof _name, "p%d", id);
	}
	MidiDriver *device() override { return _owner; }
	byte getNumber() override { return _inner ? _inner->getNumber() : _id; }
	void release() override { midiLog(_name, "release"); if (_inner) _inner->release(); }
	void send(uint32 b) override { midiLogRaw(_name, b); if (_inner) _inner->send(b); }
	void noteOff(byte note) override { midiLog(_name, "off n=%d", note); if (_inner) _inner->noteOff(note); }
	void noteOn(byte note, byte vel) override { midiLog(_name, "on n=%d v=%d", note, vel); if (_inner) _inner->noteOn(note, vel); }
	void programChange(byte p) override { midiLog(_name, "prog %d", p); if (_inner) _inner->programChange(p); }
	void pitchBend(int16 bend) override { midiLog(_name, "bend %+d", bend); if (_inner) _inner->pitchBend(bend); }
	void controlChange(byte c, byte v) override { midiLog(_name, "cc %d=%d", c, v); if (_inner) _inner->controlChange(c, v); }
	void modulationWheel(byte v) override { midiLog(_name, "cc 1=%d mod", v); if (_inner) _inner->modulationWheel(v); }
	void volume(byte v) override { midiLog(_name, "cc 7=%d vol", v); if (_inner) _inner->volume(v); }
	void panPosition(byte v) override { midiLog(_name, "cc 10=%d pan", v); if (_inner) _inner->panPosition(v); }
	void pitchBendFactor(byte v) override { midiLog(_name, "bendrange %d", v); if (_inner) _inner->pitchBendFactor(v); }
	void detune(byte v) override { midiLog(_name, "cc 17=%d detune", v); if (_inner) _inner->detune(v); }
	void priority(byte v) override { midiLog(_name, "priority %d", v); if (_inner) _inner->priority(v); }
	void sustain(bool v) override { midiLog(_name, "cc 64=%d sustain", v ? 1 : 0); if (_inner) _inner->sustain(v); }
	void effectLevel(byte v) override { midiLog(_name, "cc 91=%d effect", v); if (_inner) _inner->effectLevel(v); }
	void chorusLevel(byte v) override { midiLog(_name, "cc 93=%d chorus", v); if (_inner) _inner->chorusLevel(v); }
	void allNotesOff() override { midiLog(_name, "cc 123=0 allnotesoff"); if (_inner) _inner->allNotesOff(); }
	void sysEx_customInstrument(uint32 type, const byte *instr) override {
		logCustomInstrument(_name, type, instr);
		if (_inner) _inner->sysEx_customInstrument(type, instr);
	}
	char _name[12];
private:
	MidiDriver *_owner;
	MidiChannel *_inner;
	int _id;
};

// Wraps ScummVM's AdLib driver: iMUSE talks to this exactly as it would to
// the AdLib driver (same channels, same timer, same sound), and every call
// is logged on the way through.
class LogAdLibDriver : public MidiDriver {
public:
	explicit LogAdLibDriver(MidiDriver *inner) : _inner(inner) {}
	~LogAdLibDriver() {
		for (auto &p : _proxies) delete p.second;
		delete _inner;
	}
	int open() override { midiLog("drv", "open adlib"); return _inner->open(); }
	bool isOpen() const override { return _inner->isOpen(); }
	void close() override { midiLog("drv", "close"); _inner->close(); }
	uint32 property(int prop, uint32 param) override {
		midiLog("drv", "property %d=%u", prop, param);
		return _inner->property(prop, param);
	}
	void send(uint32 b) override { midiLogRaw("ch", b); _inner->send(b); }
	void sysEx(const byte *msg, uint16 len) override {
		midiLog("drv", "sysex %s", hexBytes(msg, len).c_str());
		_inner->sysEx(msg, len);
	}
	void metaEvent(byte type, byte *data, uint16 len) override {
		midiLog("drv", "meta %02x %s", type, hexBytes(data, len).c_str());
		_inner->metaEvent(type, data, len);
	}
	void setPitchBendRange(byte channel, uint range) override {
		midiLog("drv", "bendrange ch%d %u", channel, range);
		_inner->setPitchBendRange(channel, range);
	}
	void sysEx_customInstrument(byte channel, uint32 type, const byte *instr) override {
		char who[12];
		snprintf(who, sizeof who, "ch%d", channel);
		logCustomInstrument(who, type, instr);
		_inner->sysEx_customInstrument(channel, type, instr);
	}
	void setTimerCallback(void *param, Common::TimerManager::TimerProc proc) override {
		midiLog("drv", "timer callback %s, base tempo %u us", proc ? "set" : "cleared", _inner->getBaseTempo());
		_inner->setTimerCallback(param, proc);
	}
	uint32 getBaseTempo() const override { return _inner->getBaseTempo(); }
	MidiChannel *allocateChannel() override {
		MidiChannel *mc = _inner->allocateChannel();
		if (!mc) {
			midiLog("drv", "allocate: none free");
			return 0;
		}
		LogChannel *p = proxy(mc);
		midiLog(p->_name, "allocate (adlib part %d)", mc->getNumber());
		return p;
	}
	MidiChannel *getPercussionChannel() override {
		MidiChannel *mc = _inner->getPercussionChannel();
		return mc ? proxy(mc) : 0;
	}
private:
	LogChannel *proxy(MidiChannel *mc) {
		auto it = _proxies.find(mc);
		if (it != _proxies.end())
			return it->second;
		LogChannel *p = new LogChannel(this, mc, (int)_proxies.size());
		_proxies[mc] = p;
		return p;
	}
	MidiDriver *_inner;
	std::map<MidiChannel *, LogChannel *> _proxies;
};

// A MIDI port that goes nowhere: an MPU-401 as ScummVM drives one (16
// channels, a 10 ms timer from the timer manager), logging the bytes; as the
// cart's (midistamp.h), each message with the time it was meant for, for
// the timing model above.
class LogMidiDriver : public StampedMpu401 {
public:
	explicit LogMidiDriver(const char *kind) : _kind(kind) {}
	~LogMidiDriver() { close(); }
	int open() override { midiLog("drv", "open %s (no synth; log only)", _kind); _open = true; return 0; }
	bool isOpen() const override { return _open; }
	void close() override { if (_open) { midiLog("drv", "close"); StampedMpu401::close(); } _open = false; }
	uint32 property(int prop, uint32 param) override {
		midiLog("drv", "property %d=%u", prop, param);
		return MidiDriver_MPU401::property(prop, param);
	}
	void send(uint32 b) override {
		midiLogRaw("ch", b);
		const uint8_t m[3] = {(uint8_t)b, (uint8_t)(b >> 8), (uint8_t)(b >> 16)};
		const uint8_t st = m[0] & 0xF0;
		if (m[0] < 0x80 || m[0] >= 0xF0) return;     // (as the cart's)
		char ch[16], what[64];
		rawText("ch", b, ch, sizeof ch, what, sizeof what);
		midiMade(stamp(), m, st == 0xC0 || st == 0xD0 ? 2 : 3, false, ch, what);
	}
	void sysEx(const byte *msg, uint16 len) override {
		midiLog("drv", "sysex %s", hexBytes(msg, len).c_str());
		midiMade(stamp(), msg, len, true, "drv", "sysex " + hexBytes(msg, len));
	}
protected:
	uint32 nowUs() override { return hostNow() * 1000u; }
public:
	void sysEx_customInstrument(byte channel, uint32 type, const byte *instr) override {
		char who[12];
		snprintf(who, sizeof who, "ch%d", channel);
		logCustomInstrument(who, type, instr);
	}
private:
	const char *_kind;
	bool _open = false;
};

class LogMusicPlugin : public MusicPluginObject {
public:
	const char *getName() const override { return "MovieCart music logger"; }
	const char *getId() const override { return "mclog"; }
	MusicDevices getDevices() const override {
		MusicDevices d;
		d.push_back(MusicDevice(this, "adlib", MT_ADLIB));
		d.push_back(MusicDevice(this, "mt32", MT_MT32));
		d.push_back(MusicDevice(this, "gm", MT_GM));
		return d;
	}
	Common::Error createInstance(MidiDriver **md, MidiDriver::DeviceHandle h) const override {
		MusicType t = MidiDriver::getMusicType(h);
		if (t == MT_ADLIB) {
			MidiDriver *inner = MidiDriver::createMidi(MidiDriver::getDeviceHandle("adlib"));
			if (!inner)
				return Common::kUnknownError;
			*md = new LogAdLibDriver(inner);
		} else {
			*md = new LogMidiDriver(t == MT_MT32 ? "mt32" : "gm");
		}
		midiLog("drv", "created for device type %s", t == MT_ADLIB ? "MT_ADLIB" : t == MT_MT32 ? "MT_MT32" : "MT_GM");
		return Common::kNoError;
	}
};

class HostPlugin : public Plugin {
public:
	HostPlugin(PluginObject *o, PluginType t) { _pluginObject = o; _type = t; }
	~HostPlugin() { delete _pluginObject; }
	bool loadPlugin() override { return true; }
	void unloadPlugin() override {}
};

class HostPluginProvider : public PluginProvider {
public:
	PluginList getPlugins() override {
		PluginList pl;
		pl.push_back(new HostPlugin(new LogMusicPlugin(), PLUGIN_TYPE_MUSIC));
		return pl;
	}
};

// Logs which sound resources the game starts and stops (all go through
// ScummEngine::_musicEngine) and passes them on.
class LogMusicEngine : public Scumm::MusicEngine {
public:
	explicit LogMusicEngine(Scumm::MusicEngine *inner) : _inner(inner) {}
	~LogMusicEngine() { delete _inner; }
	void setMusicVolume(int vol) override { midiLog("snd", "music-volume %d", vol); _inner->setMusicVolume(vol); }
	void startSound(int s) override {
		// SCUMM_MUSIC=psg: an AD track (as psgmix.cpp's MusicMix tells it) plays on the CMS player
		const byte *d = static_cast<Scumm::ScummEngine *>(g_engine)->getResourceAddress(Scumm::rtSound, s);
		const bool ad = d && d[2] == 'A' && d[3] == 'D' && d[6] == 0x80;
		const int size = (int)static_cast<Scumm::ScummEngine *>(g_engine)->_res->_types[Scumm::rtSound][s]._size;
		midiLog("snd", "start-sound %d%s (%d bytes, priority %d, restartable %d)", s, ad ? " (AD)" : "", size, d && size > 7 ? d[6] : -1,
		        d && size > 7 ? d[7] : -1);
		_inner->startSound(s);
	}
	void stopSound(int s) override { midiLog("snd", "stop-sound %d", s); _inner->stopSound(s); }
	void stopAllSounds() override { midiLog("snd", "stop-all-sounds"); _inner->stopAllSounds(); }
	int getSoundStatus(int s) const override { return _inner->getSoundStatus(s); }
	int getMusicTimer() override { return _inner->getMusicTimer(); }
	void saveLoadWithSerializer(Scumm::Serializer *ser) override { _inner->saveLoadWithSerializer(ser); }
private:
	Scumm::MusicEngine *_inner;
};

static void wrapMusicEngine() {
	static bool done = false;
	if (done || !g_engine)
		return;
	Scumm::ScummEngine *se = static_cast<Scumm::ScummEngine *>(g_engine);
	if (!se->_musicEngine)
		return;
	midiLog("snd", "music engine %s (imuse %s), music type %d",
		se->_musicEngine == (Scumm::MusicEngine *)se->_imuse ? "iMUSE" : "player",
		se->_imuse ? "yes" : "no", (int)se->_sound->_musicType);
	se->_musicEngine = new LogMusicEngine(se->_musicEngine);
	done = true;
}

// ---- rooms and objects --------------------------------------------------
// rooms.txt: on every room change (and on the "objects" script command) the
// room's objects with their names and where they are on the screen right
// now, and the actors in the room. That's what input scripts click on.

static FILE *g_roomLog = 0;

struct ScummPeek : Scumm::ScummEngine {
	// Member pointers taken here reach the engine's protected parts legally.
	static int numLocal(Scumm::ScummEngine *e) {
		int Scumm::ScummEngine::*p = &ScummPeek::_numLocalObjects;
		return e->*p;
	}
	static int numActors(Scumm::ScummEngine *e) {
		byte Scumm::ScummEngine::*p = &ScummPeek::_numActors;
		return e->*p;
	}
	static Scumm::Actor *actor(Scumm::ScummEngine *e, int i) {
		Scumm::Actor **Scumm::ScummEngine::*p = &ScummPeek::_actors;
		return (e->*p)[i];
	}
	static const byte *name(Scumm::ScummEngine *e, int obj) {
		const byte *(Scumm::ScummEngine::*f)(int) = &ScummPeek::getObjOrActorName;
		return (e->*f)(obj);
	}
	static int find(Scumm::ScummEngine *e, int x, int y) {
		int (Scumm::ScummEngine::*f)(int, int) = &ScummPeek::findObject;
		return (e->*f)(x, y);
	}
};

static void dumpRoom(const char *why) {
	if (!g_roomLog || !g_engine)
		return;
	Scumm::ScummEngine *se = static_cast<Scumm::ScummEngine *>(g_engine);
	if (se->_currentRoom == 0)
		return;  // between rooms
	int x0 = se->_screenStartStrip * 8;
	int top = se->_virtscr[Scumm::kMainVirtScreen].topline;
	fprintf(g_roomLog, "%8u room %d (%s): view x %d..%d of the room, room y 0 = screen y %d\n",
		hostNow(), se->_currentRoom, why, x0, x0 + 319, top);
	int n = ScummPeek::numLocal(se);
	for (int i = 1; i < n; i++) {
		const Scumm::ObjectData &o = se->_objs[i];
		if (o.obj_nr < 1)
			continue;
		const byte *nm = ScummPeek::name(se, o.obj_nr);
		bool untouch = se->getClass(o.obj_nr, Scumm::kObjectClassUntouchable);
		int sx = o.x_pos - x0, sy = o.y_pos + top;
		int cx = sx + o.width / 2, cy = sy + o.height / 2;
		bool hit = !untouch && cx >= 0 && cx < 320 && ScummPeek::find(se, o.x_pos + o.width / 2, o.y_pos + o.height / 2) == o.obj_nr;
		fprintf(g_roomLog, "  obj %4d %-22s screen x %4d..%-4d y %4d..%-4d state %d%s%s\n",
			o.obj_nr, nm ? (const char *)nm : "-", sx, sx + o.width - 1, sy, sy + o.height - 1, o.state,
			untouch ? " untouchable" : "", hit ? Common::String::format("  click %d %d", cx, cy).c_str() : "");
	}
	for (int i = 1; i < ScummPeek::numActors(se); i++) {
		Scumm::Actor *a = ScummPeek::actor(se, i);
		if (!a || !a->isInCurrentRoom())
			continue;
		const byte *nm = ScummPeek::name(se, i);
		Common::Point p = a->getRealPos();
		fprintf(g_roomLog, "  actor %2d %-21s screen x %4d y %4d (feet)\n", i, nm ? (const char *)nm : "-",
			p.x - x0, p.y + top);
	}
	fflush(g_roomLog);
}

static void watchRoom() {
	static int last = -1;
	if (!g_engine)
		return;
	Scumm::ScummEngine *se = static_cast<Scumm::ScummEngine *>(g_engine);
	if (se->_currentRoom != last) {
		last = se->_currentRoom;
		dumpRoom("entered");
	}
}

// SN76489-style channel state from the PCjr player (Player_V2), through the
// MovieCart tap in player_v2.cpp. Logged when a channel changes.
static FILE *g_pcjrLog = 0;
static uint64_t g_pcjrLines = 0;
static int g_pcjrLast[4][3];

static void pcjrTap(int channel, int freqReg, int atten, bool on) {
	if (!g_pcjrLog || channel < 0 || channel > 3)
		return;
	int *l = g_pcjrLast[channel];
	if (l[0] == freqReg && l[1] == atten && l[2] == (int)on)
		return;
	l[0] = freqReg; l[1] = atten; l[2] = on;
	if (channel < 3)
		fprintf(g_pcjrLog, "%8u tone%d %s period=%d att=%d (%.1f Hz)\n", hostNow(), channel,
			on ? "on " : "off", freqReg, atten, freqReg ? 3579545.0 / 32.0 / freqReg : 0.0);
	else
		fprintf(g_pcjrLog, "%8u noise %s ctl=%d (%s, rate %d) att=%d\n", hostNow(), on ? "on " : "off",
			freqReg & 7, (freqReg & 4) ? "white" : "periodic", freqReg & 3, atten);
	g_pcjrLines++;
}

// ---- the OSystem --------------------------------------------------------

class OSystem_Host : public OSystem, public Common::EventSource, public PaletteManager {
public:
	OSystem_Host() {
		// SCUMM_FATFS=image: the cart's file layer on a disk image (test/diskio_image.c),
		// the game folder a path in it
		if (getenv("SCUMM_FATFS")) {
			if (cabal_fs_init() != CABAL_FS_OK) {
				fprintf(stderr, "host: can't mount %s\n", getenv("SCUMM_FATFS"));
				exit(1);
			}
			_fsFactory = &RP2350FilesystemFactory::instance();
		} else {
			_fsFactory = new POSIXFilesystemFactory();
		}
		memset(_palette, 0, sizeof _palette);
		memset(_cursorPal, 0, sizeof _cursorPal);
	}
	~OSystem_Host() {
		// As in OSystem_RP2350: these use our mutex methods, so they go while
		// this class is still whole.
		delete _timerManager; _timerManager = 0;
		delete _eventManager; _eventManager = 0;
		delete _savefileManager; _savefileManager = 0;
		delete _audiocdManager; _audiocdManager = 0;
		delete _mixer; _mixer = 0;
	}

	void initBackend() override {
		_eventManager = new DefaultEventManager(this);
		_timerManager = new DefaultTimerManager();
		_mixer = new Audio::MixerImpl(this, g_rate);
		_mixer->setReady(true);
		_audiocdManager = new RP2350AudioCDManager();
		std::string saves = g_outDir + "/saves";
		mkdir(saves.c_str(), 0755);
		_savefileManager = new DefaultSaveFileManager(saves.c_str());
		OSystem::initBackend();
	}

	// The engine writes its settings back at times; into <out dir>, not the
	// current directory.
	Common::String getDefaultConfigFileName() override {
		return Common::String((g_outDir + "/scummvm.ini").c_str());
	}

	bool hasFeature(Feature f) override { return f == kFeatureCursorPalette; }
	void setFeatureState(Feature f, bool enable) override {
		if (f == kFeatureCursorPalette) { _cursorPalOn = enable; _cursorDirty = true; }
	}
	bool getFeatureState(Feature f) override { return f == kFeatureCursorPalette && _cursorPalOn; }

	const GraphicsMode *getSupportedGraphicsModes() const override {
		static const GraphicsMode modes[] = { {"1x", "Normal", 1}, {0, 0, 0} };
		return modes;
	}
	int getDefaultGraphicsMode() const override { return 1; }
	bool setGraphicsMode(int mode) override { return true; }
	int getGraphicsMode() const override { return 1; }

	void initSize(uint w, uint h, const Graphics::PixelFormat *format) override {
		if (format && format->bytesPerPixel != 1)
			warning("host: initSize asked for a %d-byte format; using CLUT8", format->bytesPerPixel);
		printf("host: initSize(%u, %u) at %u ms\n", w, h, g_now);
		_screen.reset();
		_screen.create(w, h, Graphics::PixelFormat::createFormatCLUT8());
		memset(_screen.getPixels(), 0, w * h);
		_overlay.reset();
		_overlay.create(w, h, Graphics::PixelFormat::createFormatCLUT8());
		memset(_overlay.getPixels(), 0, w * h);
		_screenDirty = true;
	}
	int16 getHeight() override { return _screen.getHeight(); }
	int16 getWidth() override { return _screen.getWidth(); }
	PaletteManager *getPaletteManager() override { return this; }

	void setPalette(const byte *colors, uint start, uint num) override {
		if (start + num > 256) num = 256 - start;
		memcpy(_palette + start * 3, colors, num * 3);
		_palDirty = true;
	}
	void grabPalette(byte *colors, uint start, uint num) override {
		if (start + num > 256) num = 256 - start;
		memcpy(colors, _palette + start * 3, num * 3);
	}
	void setCursorPalette(const byte *colors, uint start, uint num) override {
		if (start + num > 256) num = 256 - start;
		memcpy(_cursorPal + start * 3, colors, num * 3);
		_cursorPalOn = true;
		_cursorDirty = true;
	}

	void copyRectToScreen(const void *buf, int pitch, int x, int y, int w, int h) override {
		if (!_screen.getPixels())
			return;
		// Clip, though SCUMM keeps inside the screen.
		const byte *src = (const byte *)buf;
		if (x < 0) { src -= x; w += x; x = 0; }
		if (y < 0) { src -= y * pitch; h += y; y = 0; }
		if (x + w > _screen.getWidth()) w = _screen.getWidth() - x;
		if (y + h > _screen.getHeight()) h = _screen.getHeight() - y;
		if (w <= 0 || h <= 0)
			return;
		for (int r = 0; r < h; r++)
			memcpy((byte *)_screen.getBasePtr(x, y + r), src + r * pitch, w);
		_screenDirty = true;
	}
	Graphics::Surface *lockScreen() override { _screenDirty = true; return &_screen; }
	void unlockScreen() override {}
	void fillScreen(uint32 col) override {
		if (_screen.getPixels())
			memset(_screen.getPixels(), col, _screen.getWidth() * _screen.getHeight());
		_screenDirty = true;
	}
	void setShakePos(int off) override { _shake = off; }

	void updateScreen() override;

	void showOverlay() override {
		if (!_overlayVisible) printf("host: showOverlay at %u ms\n", g_now);
		_overlayVisible = true;
	}
	void hideOverlay() override { _overlayVisible = false; }
	Graphics::PixelFormat getOverlayFormat() const override { return Graphics::PixelFormat::createFormatCLUT8(); }
	void clearOverlay() override {
		if (_overlay.getPixels() && _screen.getPixels())
			memcpy(_overlay.getPixels(), _screen.getPixels(), _screen.getWidth() * _screen.getHeight());
	}
	void grabOverlay(void *buf, int pitch) override {
		for (int y = 0; y < _overlay.getHeight(); y++)
			memcpy((byte *)buf + y * pitch, _overlay.getBasePtr(0, y), _overlay.getWidth());
	}
	void copyRectToOverlay(const void *buf, int pitch, int x, int y, int w, int h) override {
		const byte *src = (const byte *)buf;
		for (int r = 0; r < h; r++)
			if (y + r >= 0 && y + r < _overlay.getHeight() && x >= 0 && x + w <= _overlay.getWidth())
				memcpy(_overlay.getBasePtr(x, y + r), src + r * pitch, w);
	}
	int16 getOverlayHeight() override { return _overlay.getHeight(); }
	int16 getOverlayWidth() override { return _overlay.getWidth(); }

	bool showMouse(bool visible) override {
		bool prev = _mouseVisible;
		_mouseVisible = visible;
		return prev;
	}
	void warpMouse(int x, int y) override {
		// Like a desktop backend: the pointer moves and a motion event follows.
		_mouseX = x; _mouseY = y;
		Common::Event e;
		e.type = Common::EVENT_MOUSEMOVE;
		e.mouse.x = x; e.mouse.y = y;
		_warps.push_back(e);
	}
	void setMouseCursor(const void *buf, uint w, uint h, int hotX, int hotY, uint32 key,
	                    bool dontScale, const Graphics::PixelFormat *format) override {
		if (format && format->bytesPerPixel != 1)
			warning("host: %d-byte cursor; shown as CLUT8", format->bytesPerPixel);
		_cursor.assign((const byte *)buf, (const byte *)buf + w * h);
		_cw = w; _ch = h; _hotX = hotX; _hotY = hotY; _key = (uint8)key;
		_cursorDirty = true;
	}

	uint32 getMillis() override {
		markIn();
		// A virtual clock only moves when something sleeps. Anything that
		// spins on the clock instead gets a millisecond every 100000 asks.
		if (++_spins >= 100000) {
			_spins = 0;
			g_busyAdvances++;
			advance(1);
		}
		markOut();
		return g_now;
	}
	void delayMillis(uint ms) override {
		markIn();
		_spins = 0;
		advance(ms);
		markOut();
	}
	void getTimeAndDate(TimeDate &t) const override {
		uint32 s = g_now / 1000;
		t.tm_sec = s % 60; t.tm_min = (s / 60) % 60; t.tm_hour = 12 + (s / 3600) % 12;
		t.tm_mday = 1; t.tm_mon = 0; t.tm_year = 126; t.tm_wday = 4;
	}

	MutexRef createMutex() override { return (MutexRef)new int(0); }
	void lockMutex(MutexRef) override {}
	void unlockMutex(MutexRef) override {}
	void deleteMutex(MutexRef m) override { delete (int *)m; }

	Audio::Mixer *getMixer() override { return _mixer; }

	void quit() override { _quitting = true; }
	void displayMessageOnOSD(const char *msg) override { printf("host: OSD: %s\n", msg); }
	void logMessage(LogMessageType::Type type, const char *message) override {
		FILE *o = (type == LogMessageType::kInfo || type == LogMessageType::kDebug) ? stdout : stderr;
		fputs(message, o);
		fflush(o);
	}

	bool pollEvent(Common::Event &event) override;

	// Host side
	void advance(uint ms);
	void away(uint32 ms);       // the engine away ms (SCUMM_GAPS, SCUMM_CART_X)
	void finish();
	void openWav(const std::string &path);
	uint32 updates() const { return _updates; }
	uint64_t sfxMs() const { return _sfxMs; }
	uint64_t soundMs() const { return _soundMs; }
	size_t peakHeap() const { return _peakHeap; }

protected:
	Common::EventSource *getDefaultEventSource() { return this; }

private:
	void pump();
	void mixPart(uint32 n);   // the mixer, n samples, and speechdac
	void takeShown();
	void runAction(const Action &a);

	Graphics::Surface _screen, _overlay;
	byte _palette[768], _cursorPal[768];
	bool _palDirty = true, _screenDirty = true, _cursorDirty = true;
	bool _cursorPalOn = false, _overlayVisible = false;
	std::vector<byte> _cursor;
	int _cw = 0, _ch = 0, _hotX = 0, _hotY = 0;
	uint8 _key = 0;
	int _mouseX = 160, _mouseY = 100;
	bool _mouseVisible = false;
	int _shake = 0;
	std::vector<Common::Event> _warps;

	Audio::MixerImpl *_mixer = 0;
	uint32 _mixOwed = 0;
	std::vector<int16> _mixBuf;
	FILE *_wav = 0;
	uint64_t _wavSamples = 0;
	uint64_t _sfxMs = 0, _soundMs = 0;
	bool _sfxActive = false;

	uint32 _spins = 0;
	uint32 _updates = 0;
	uint32 _nextShot = 0;
	bool _quitting = false, _quitSent = false;
	size_t _peakHeap = 0;

	Shown _shown;      // the last picture presented
	Shown _logged;     // the last one put in the frame log
	bool _haveLogged = false, _loggedCutscene = false;
};

static OSystem_Host *g_host = 0;

void OSystem_Host::takeShown() {
	Shown &s = _shown;
	s.w = _screen.getWidth(); s.h = _screen.getHeight();
	const Graphics::Surface &src = _overlayVisible ? _overlay : _screen;
	s.pixels.assign((const byte *)src.getPixels(), (const byte *)src.getPixels() + src.getWidth() * src.getHeight());
	memcpy(s.palette, _palette, 768);
	s.cursorVisible = _mouseVisible;
	s.cursorPalOn = _cursorPalOn;
	memcpy(s.cursorPal, _cursorPal, 768);
	s.mouseX = _mouseX; s.mouseY = _mouseY;
	s.shake = _shake;
	s.cw = _cw; s.ch = _ch; s.hotX = _hotX; s.hotY = _hotY; s.key = _key;
	s.cursor = _cursor;
	s.overlay = _overlayVisible;
}

struct MarkScope {
	MarkScope() { markIn(); }
	~MarkScope() { markOut(); }
};

void OSystem_Host::updateScreen() {
	MarkScope mark;
	_updates++;
	if (!_screen.getPixels())
		return;
	takeShown();
	_screenDirty = _palDirty = _cursorDirty = false;
	if (g_stateLog && g_engine) {
		const Scumm::ScummEngine *se = static_cast<const Scumm::ScummEngine *>(g_engine);
		const bool cutscene = se->movieCartCutscene();
		const Shown &s = _shown;
		// what the cart's window (plugin/cart.cpp choose_view) goes by, on each change
		const Common::Rect &m = Scumm::g_movieCartMsgRect;
		char now[200];
		snprintf(now, sizeof now, "cursor %d cutscene %d (stack %d userput %d) verbs %d+%d msg %d [%d,%d - %d,%d] mouse %d,%d",
		         s.cursorVisible ? 1 : 0, cutscene ? 1 : 0, se->movieCartCutsceneDepth(), se->movieCartUserPut(),
		         se->movieCartVerbTop(), se->movieCartVerbHeight(), se->_haveMsg ? 1 : 0,
		         m.left, m.top, m.right, m.bottom, s.mouseX, s.mouseY);
		static std::string last;
		// the mouse alone doesn't count as a change
		std::string key(now, strstr(now, " mouse") - now);
		if (key != last) {
			printf("state %7u ms: %s\n", g_now, now);
			last = key;
		}
	}
	if (!g_frameLog.isOpen() || g_now < g_logFrom || g_now > g_logTo)
		return;
	const Shown &s = _shown, &l = _logged;
	bool pic = !_haveLogged || s.pixels != l.pixels;
	bool pal = !_haveLogged || memcmp(s.palette, l.palette, 768) != 0;
	bool cur = !_haveLogged || s.cursorVisible != l.cursorVisible || s.mouseX != l.mouseX ||
		s.mouseY != l.mouseY || s.cw != l.cw || s.ch != l.ch || s.hotX != l.hotX ||
		s.hotY != l.hotY || s.key != l.key || s.cursor != l.cursor ||
		s.cursorPalOn != l.cursorPalOn ||
		(s.cursorPalOn && memcmp(s.cursorPal, l.cursorPal, 768) != 0);
	const Scumm::ScummEngine *se = static_cast<const Scumm::ScummEngine *>(g_engine);
	const bool cutscene = se && se->movieCartCutscene();
	bool other = !_haveLogged || s.shake != l.shake || s.overlay != l.overlay || cutscene != _loggedCutscene;
	if (!(pic || pal || cur || other))
		return;
	_loggedCutscene = cutscene;
	uint16 flags = (s.cursorVisible ? 1 : 0) | (s.cursorPalOn ? 2 : 0) | (pic ? 4 : 0) |
		(pal ? 8 : 0) | (cur ? 16 : 0) | (s.overlay ? 32 : 0) | (cutscene ? 64 : 0);
	g_frameLog.record(s, g_now, _updates, flags);
	_logged = s;
	_haveLogged = true;
}

bool OSystem_Host::pollEvent(Common::Event &event) {
	MarkScope mark;
	wrapMusicEngine();
	watchRoom();
	if (!_warps.empty()) {
		event = _warps.front();
		_warps.erase(_warps.begin());
		return true;
	}
	if ((_quitting || g_now >= g_runMs) && !_quitSent) {
		_quitSent = true;
		printf("host: quitting at %u ms\n", g_now);
		event.type = Common::EVENT_QUIT;
		return true;
	}
	while (g_nextAction < g_actions.size() && g_actions[g_nextAction].time <= g_now) {
		const Action &a = g_actions[g_nextAction++];
		if (a.kind != A_EVENT) {
			runAction(a);
			continue;
		}
		event = a.ev;
		if (event.type == Common::EVENT_MOUSEMOVE || event.type == Common::EVENT_LBUTTONDOWN ||
		    event.type == Common::EVENT_LBUTTONUP || event.type == Common::EVENT_RBUTTONDOWN ||
		    event.type == Common::EVENT_RBUTTONUP) {
			if (event.mouse.x < 0) { event.mouse.x = _mouseX; event.mouse.y = _mouseY; }
			_mouseX = event.mouse.x; _mouseY = event.mouse.y;
		}
		return true;
	}
	return false;
}

void OSystem_Host::runAction(const Action &a) {
	char name[256];
	switch (a.kind) {
	case A_SHOT:
		snprintf(name, sizeof name, "%07u_%s.png", g_now, a.name.c_str());
		savePng(_shown, name);
		printf("host: %s\n", name);
		break;
	case A_SAVE:
		if (g_engine) {
			Common::Error e = g_engine->saveGameState(a.slot, a.name.c_str());
			printf("host: save slot %d at %u ms: %s\n", a.slot, g_now, e.getDesc().c_str());
		}
		break;
	case A_LOAD:
		if (g_engine) {
			Common::Error e = g_engine->loadGameState(a.slot);
			printf("host: load slot %d at %u ms: %s\n", a.slot, g_now, e.getDesc().c_str());
		}
		break;
	case A_QUIT:
		_quitting = true;
		break;
	case A_SAVES:
		// as plugin/cart.cpp's slot_info()
		for (int slot = 0; slot < 10 && g_engine; slot++) {
			const Scumm::ScummEngine *se = static_cast<const Scumm::ScummEngine *>(g_engine);
			Common::String desc;
			Graphics::Surface *t = nullptr;
			Scumm::SaveStateMetaInfos info = {};
			Scumm::SaveStateMetaInfos *ip = &info;
			const bool there = Scumm::ScummEngine::querySaveMetaInfos(ConfMan.getActiveDomainName().c_str(), slot, se->_game.heversion, desc, t, ip);
			if (there)
				printf("host: slot %d \"%s\" played %u s, thumbnail %s%dx%d %d bpp\n", slot, desc.c_str(),
				       ip ? (unsigned)info.playtime : 0, t ? "" : "none ", t ? t->getWidth() : 0, t ? t->getHeight() : 0,
				       t ? t->getFormat().bytesPerPixel : 0);
			delete t;
		}
		break;
	case A_OBJECTS:
		dumpRoom("asked");
		break;
	default:
		break;
	}
}

void OSystem_Host::openWav(const std::string &path) {
	_wav = fopen(path.c_str(), "wb");
	if (_wav) {
		uint8_t hdr[44] = {0};
		fwrite(hdr, 1, 44, _wav);
	}
}

static void wle32(uint8_t *p, uint32 v) { p[0] = v; p[1] = v >> 8; p[2] = v >> 16; p[3] = v >> 24; }

void OSystem_Host::finish() {
	if (_wav) {
		uint8_t h[44];
		uint32 data = (uint32)(_wavSamples * 4);
		memcpy(h, "RIFF", 4); wle32(h + 4, 36 + data); memcpy(h + 8, "WAVEfmt ", 8);
		wle32(h + 16, 16); h[20] = 1; h[21] = 0; h[22] = 2; h[23] = 0;
		wle32(h + 24, g_rate); wle32(h + 28, g_rate * 4); h[32] = 4; h[33] = 0; h[34] = 16; h[35] = 0;
		memcpy(h + 36, "data", 4); wle32(h + 40, data);
		fseek(_wav, 0, SEEK_SET);
		fwrite(h, 1, 44, _wav);
		fclose(_wav);
		_wav = 0;
	}
}

// One virtual millisecond: timers, mixer, scheduled pictures.
// The engine away ms (as on the cart, where it runs that long without a
// call to the OSystem): the console's lists go on, and the cart's tick
// (the MIDI with 0.2.21); the mixer and the timers wait, then catch up
void OSystem_Host::away(uint32 ms) {
	g_away = true;
	for (uint32_t i = 0; i < ms; i++) {
		if (g_psg) psgPump();
		_mixOwed += g_rate;
		g_mixDebt += _mixOwed / 1000;
		_mixOwed %= 1000;
		g_now++;
		midiTick(true);
	}
	g_away = false;
}

static void cartIn() {
	if (g_cartX <= 0 || g_cartDepth++ > 0) return;      // (nested: not the engine's)
	if (!g_cartCpuOut || hostNow() < g_cartFrom) return;
	const double us = (cpuUs() - g_cartCpuOut) * g_cartX;
	if (us > g_cartMaxUs) g_cartMaxUs = us;
	g_cartOwedUs += us;
	if (g_cartOwedUs >= 1000 && g_host) {
		const uint32 ms = (uint32)(g_cartOwedUs / 1000);
		g_cartOwedUs -= ms * 1000.0;
		g_cartGaps++;
		g_cartGapMs = std::max(g_cartGapMs, ms);
		g_host->away(ms);
	}
}

void OSystem_Host::pump() {
	g_now++;
	// SCUMM_GAPS: the engine away LEN ms here
	if (g_gapLen && g_now >= g_gapFrom && g_gapCount) {
		g_gapFrom += g_gapEvery;
		g_gapCount--;
		g_gaps++;
		away(g_gapLen);
	}
	if (g_psg) psgPump();
	if (_timerManager)
		static_cast<DefaultTimerManager *>(_timerManager)->handler();
	midiTick(false);

	_mixOwed += g_rate;
	uint32 n = _mixOwed / 1000 + g_mixDebt;
	_mixOwed %= 1000;
	g_mixDebt = 0;
	// the music without MIDI: psgmix at the end of each TV frame's samples (psgq.h)
	if (!g_mqOn && g_musicLead && g_psg && !g_midi && !g_speech && psgmix_opl()) {
		g_mqOn = true;
		g_mqLog = fopen((g_outDir + "/mq.txt").c_str(), "w");
		psgq_init(&g_mq, (int)((g_musicLead * 3579545ull / 59736 + 500) / 1000));   // (TV frames)
		g_mqBase = g_mixMade;
		g_mqFrames = 0;
	}
	while (n && _mixer) {               // (after a gap, in the cart's pieces)
		uint32 part = n > 256 ? 256 : n;
		if (g_mqOn) part = (uint32)std::min<uint64_t>(part, mqEnd(g_mqFrames + 1) - g_mixMade);
		mixPart(part);
		n -= part;
		g_mixMade += part;
		if (g_mqOn && g_mixMade == mqEnd(g_mqFrames + 1)) {
			uint8_t b[16];
			const int k = psgmix_frame(b);
			psgq_push(&g_mq, b, k);
			g_mqFrames++;
			if (g_mqLog && k) {
				fprintf(g_mqLog, "%8llu", (unsigned long long)(g_mixMade * 1000 / g_rate));
				for (int i = 0; i < k; i++) fprintf(g_mqLog, " %02x", b[i]);
				fputc('\n', g_mqLog);
			}
		}
	}

	if (g_shotEvery && g_now >= _nextShot) {
		char name[64];
		snprintf(name, sizeof name, "%07u.png", g_now);
		savePng(_shown, name);
		_nextShot = g_now + g_shotEvery;
	}
	// Host actions (pictures, saves) whose time has come, even while the
	// engine isn't polling for events.
	while (g_nextAction < g_actions.size() && g_actions[g_nextAction].time <= g_now &&
	       g_actions[g_nextAction].kind != A_EVENT) {
		runAction(g_actions[g_nextAction++]);
	}

	if ((g_now & 1023) == 0) {
		malloc_statistics_t st;
		malloc_zone_statistics(NULL, &st);
		_peakHeap = std::max(_peakHeap, (size_t)st.size_in_use);
		double w = wallSeconds();
		if (w - g_wallStart > g_wallLimit) {
			fprintf(stderr, "host: wall-clock limit (%d s) reached at %u virtual ms\n", g_wallLimit, g_now);
			_quitting = true;
			if (w - g_wallStart > g_wallLimit + 30) {
				fprintf(stderr, "host: engine did not quit; exiting\n");
				finish();
				g_frameLog.close();
				fflush(0);
				_exit(3);
			}
		}
	}
}

void OSystem_Host::mixPart(uint32 n) {
	{
		_mixBuf.resize(n * 2);
		_mixer->mixCallback((byte *)_mixBuf.data(), n * 4);
		bool loud = false;
		for (uint32 i = 0; i < n * 2; i++)
			if (_mixBuf[i] > 64 || _mixBuf[i] < -64) { loud = true; break; }
		if (loud) _soundMs++;
		if (_wav) {
			fwrite(_mixBuf.data(), 4, n, _wav);
			_wavSamples += n;
		}
		bool sfx = _mixer->hasActiveChannelOfType(Audio::Mixer::kSFXSoundType) ||
			_mixer->hasActiveChannelOfType(Audio::Mixer::kSpeechSoundType);
		if (g_speech) sdac_in(&g_dac, _mixBuf.data(), (int)n, sfx);   // as the cart's service()
		if (sfx) _sfxMs++;
		if (sfx != _sfxActive) {
			midiLog("mix", "digital sfx/speech channel %s", sfx ? "playing" : "idle");
			_sfxActive = sfx;
		}
	}
}

void OSystem_Host::advance(uint ms) {
	for (uint i = 0; i < ms; i++)
		pump();
}

// ---- main ---------------------------------------------------------------

static std::vector<uint32> parseList(const char *s) {
	std::vector<uint32> v;
	while (s && *s) {
		v.push_back((uint32)strtoul(s, (char **)&s, 10));
		while (*s == ',' || *s == ' ') s++;
	}
	return v;
}

static int g_exitCode = 0;
static uint8_t *g_stack = 0;
static size_t g_stackSize = 0;

static void *engineThread(void *) {
	g_system = g_host = new OSystem_Host();
	g_host->initBackend();
	if (*env("SCUMM_WAV", "") == '1')
		g_host->openWav(g_outDir + "/audio.wav");

	gDebugLevel = atoi(env("SCUMM_DEBUG", "0"));
	g_stateLog = atoi(env("SCUMM_STATELOG", "0")) != 0;

	// what the cart sets (../scummconf.h)
	std::string drv = g_music == "adlib" ? "mclog_adlib" : g_music == "mt32" ? "mclog_mt32" :
		g_music == "gm" ? "mclog_gm" : g_music == "pcjr" || g_music == "psg" ? "pcjr" : g_music == "pcspk" ? "pcspk" :
		g_music == "cms" ? "cms" : "null";
	scummconf_setup("scumm-host", g_gameDir.c_str(), drv.c_str());
	if (g_music == "mt32") ConfMan.set("mt32_device", "mclog_mt32");
	if (g_music == "gm") ConfMan.set("gm_device", "mclog_gm");
	midiLog("host", "SCUMM_MUSIC=%s, music_driver=%s", g_music.c_str(), drv.c_str());
	// SCUMM_PSG=1: psgmix with any music driver, as the cart has it (with MIDI
	// out, mt32: then nothing should reach the PSG)
	if (g_music == "psg" || *env("SCUMM_PSG", "") == '1') {
		psgmix_install();
		g_psg = true;
		g_psgWav = fopen((g_outDir + "/psg.wav").c_str(), "wb");
		if (g_psgWav) {
			uint8_t hdr[44] = {0};
			fwrite(hdr, 1, 44, g_psgWav);
		}
		g_psgLog = fopen((g_outDir + "/psg.txt").c_str(), "w");
		g_oplLog = fopen((g_outDir + "/opl.txt").c_str(), "w");
		psgmix_opl_log = oplLog;
		if (atoi(env("SCUMM_VOICELOG", "0"))) {
			g_voiceLog = fopen((g_outDir + "/voices.txt").c_str(), "w");
			psgmix_voice_log = voiceLog;
		}
		g_psgFrameOwed = atof(env("SCUMM_PSG_PHASE", "0"));   // (a TV frame's fraction)
		g_midi = g_music == "mt32" || g_music == "gm";
		// as the cart: the speech with MIDI only (2: without too, as the
		// cart built with SCUMM_SPEECH_WITHOUT_MIDI=ON)
		g_speech = *env("SCUMM_SPEECH", "1") != '0' && (g_midi || *env("SCUMM_SPEECH", "1") == '2');
		if (const char *gp = getenv("SCUMM_GAPS")) {
			unsigned a = 0, b = 0, c = 0, d = 0xFFFFFFFF;
			if (sscanf(gp, "%u,%u,%u,%u", &a, &b, &c, &d) >= 3) {
				g_gapFrom = a;
				g_gapEvery = b;
				g_gapLen = c;
				g_gapCount = d;
			}
		}
		g_tick = *env("SCUMM_TICK", "1") != '0';
		g_musicLead = (uint32_t)atoi(env("SCUMM_MUSIC_LEAD_MS", "150"));
		if (g_speech) {
			// as the cart: all three tones the DAC with MIDI, two without
			sdac_init(&g_dac, g_rate, g_midi ? 3 : 2, atoi(env("SCUMM_LEAD_MS", "200")));
			g_sn.dacFirst = 3 - g_dac.tones;
			if (g_dac.target * 1000 / g_rate + 1 < (uint32_t)atoi(env("SCUMM_LEAD_MS", "200")))
				fprintf(stderr, "host: the speech's lead cut to %u ms (the ring, at %d a second)\n", g_dac.target * 1000 / g_rate, g_rate);
			g_dacWav = fopen((g_outDir + "/dac.wav").c_str(), "wb");
			if (g_dacWav) {
				uint8_t hdr[44] = {0};
				fwrite(hdr, 1, 44, g_dacWav);
			}
			g_speechLog = fopen((g_outDir + "/speech.bin").c_str(), "wb");
		}
	}
#ifndef NO_PCJR_TAP
	if (g_music == "pcjr") {
		memset(g_pcjrLast, 0xFF, sizeof g_pcjrLast);
		g_pcjrLog = fopen((g_outDir + "/pcjr.txt").c_str(), "w");
		Scumm::g_movieCartPCjrTap = pcjrTap;
	}
#endif

	PluginManager::instance().addPluginProvider(new HostPluginProvider());
	PluginManager::instance().loadAllPlugins();

	Common::FSNode dir(g_gameDir.c_str());
	Common::FSList files;
	if (!dir.isDirectory() || !dir.getChildren(files, Common::FSNode::kListAll)) {
		fprintf(stderr, "host: can't list %s\n", g_gameDir.c_str());
		g_exitCode = 2;
		return 0;
	}
	const EnginePlugin *plugin = 0;
	const EnginePlugin::List &plugins = EngineMan.getPlugins();
	for (EnginePlugin::List::const_iterator p = plugins.begin(); p != plugins.end(); ++p)
		if (!strcmp((**p)->getEngineID(), "scumm"))
			plugin = *p;
	if (!plugin) {
		fprintf(stderr, "host: no SCUMM engine plugin\n");
		g_exitCode = 2;
		return 0;
	}
	GameList games = (*plugin)->detectGames(files);
	if (games.empty()) {
		fprintf(stderr, "host: no SCUMM game found in %s\n", g_gameDir.c_str());
		g_exitCode = 2;
		return 0;
	}
	for (uint i = 0; i < games.size(); i++)
		printf("host: detected %s: %s\n", games[i].getGameID().c_str(), games[i].getDescription().c_str());
	ConfMan.set("gameid", games[0].getGameID());
	SearchMan.addDirectory(dir.getPath(), dir, 0, 4);

	Engine *engine = 0;
	Common::Error err = (*plugin)->createInstance(g_system, &engine);
	if (err.getCode() != Common::kNoError || !engine) {
		fprintf(stderr, "host: createInstance failed: %s\n", err.getDesc().c_str());
		g_exitCode = 2;
		return 0;
	}
	printf("host: running\n");
	err = engine->run();
	printf("host: engine returned at %u ms: %s\n", g_now, err.getDesc().c_str());
	if (err.getCode() != Common::kNoError)
		g_exitCode = 1;
	delete engine;
	g_host->finish();
	return 0;
}

int main(int argc, char **argv) {
	if (argc < 3) {
		fprintf(stderr, "usage: %s <game dir> <out dir>\n", argv[0]);
		return 2;
	}
	setvbuf(stdout, 0, _IOLBF, 0);
	g_gameDir = argv[1];
	g_outDir = argv[2];
	mkdir(g_outDir.c_str(), 0755);
	g_runMs = (uint32)atol(env("SCUMM_RUN_MS", "120000"));
	if (const char *w = getenv("SCUMM_FRAMELOG_MS")) {
		const char *dash = strchr(w, '-');
		g_logFrom = (uint32)atol(w);
		if (dash && dash[1])
			g_logTo = (uint32)atol(dash + 1);
	}
	g_shotEvery = (uint32)atol(env("SCUMM_SHOT_EVERY", "0"));
	g_rate = atoi(env("SCUMM_RATE", "22050"));
	g_stretchOn = atoi(env("SCUMM_STRETCH", "0")) != 0;
	g_wallLimit = atoi(env("SCUMM_WALL_S", "600"));
	g_music = env("SCUMM_MUSIC", "adlib");
	g_cartX = atof(env("SCUMM_CART_X", "0"));
	g_cartFrom = (uint32)atol(env("SCUMM_CART_FROM", "0"));
	g_midiModel = g_music == "mt32" || g_music == "gm";
	g_midiLead = (uint32)atoi(env("SCUMM_MIDI_LEAD_MS", "150")) * 1000u;
	midiq_init(&g_midiq, g_midiqBuf, sizeof g_midiqBuf);
	if (const char *w = getenv("SCUMM_MIDI_WINDOW")) {
		const char *dash = strchr(w, '-');
		g_winFrom = (uint32)atol(w);
		if (dash && dash[1]) g_winTo = (uint32)atol(dash + 1);
	}

	std::string script = env("SCUMM_INPUT", "");
	if (!script.empty() && script[0] == '@') {
		FILE *f = fopen(script.c_str() + 1, "r");
		if (!f) { perror(script.c_str() + 1); return 2; }
		script.clear();
		char buf[4096];
		size_t n;
		while ((n = fread(buf, 1, sizeof buf, f)) > 0) script.append(buf, n);
		fclose(f);
	}
	parseScript(script);
	for (uint32 t : parseList(getenv("SCUMM_SHOTS"))) {
		Action a;
		a.time = t;
		a.seq = g_actionSeq++;
		a.kind = A_SHOT;
		a.name = "t";
		g_actions.push_back(a);
	}
	std::stable_sort(g_actions.begin(), g_actions.end(), [](const Action &a, const Action &b) {
		return a.time != b.time ? a.time < b.time : a.seq < b.seq;
	});

	std::string fl = env("SCUMM_FRAMELOG", "frames.bin");
	if (!fl.empty() && !g_frameLog.open(g_outDir + "/" + fl)) {
		perror(fl.c_str());
		return 2;
	}
	g_midiLog = fopen((g_outDir + "/midi.txt").c_str(), "w");
	g_roomLog = fopen((g_outDir + "/rooms.txt").c_str(), "w");

	g_wallStart = wallSeconds();

	// The engine runs on a thread with a painted stack, so its high-water
	// mark can be read afterwards.
	g_stackSize = (size_t)atoi(env("SCUMM_STACK_KB", "1024")) * 1024;
	g_stack = (uint8_t *)malloc(g_stackSize);
	memset(g_stack, 0xA5, g_stackSize);
	pthread_attr_t attr;
	pthread_attr_init(&attr);
	pthread_attr_setstack(&attr, g_stack, g_stackSize);
	pthread_t th;
	if (pthread_create(&th, &attr, engineThread, 0)) {
		perror("pthread_create");
		return 2;
	}
	pthread_join(th, 0);
	size_t untouched = 0;
	while (untouched < g_stackSize && g_stack[untouched] == 0xA5) untouched++;

	double wall = wallSeconds() - g_wallStart;
	g_frameLog.close();
	if (g_midiLog) fclose(g_midiLog);
	midiFinish(g_outDir);
	if (g_pcjrLog) fclose(g_pcjrLog);
	psgFinish();
	if (g_psg)
		printf("psg.wav           %.1f s; TV frames %u, with CMS voices %u, CMS voices left out %u, bass notes raised %u\n",
		       g_psgSamples / (double)g_rate, psgmix_stats.frames, psgmix_stats.cms_frames,
		       psgmix_stats.cms_voices_dropped, psgmix_stats.bass_raised);
	if (g_stretchOn && !g_stretches.empty()) {
		FILE *f = fopen((g_outDir + "/stretch.txt").c_str(), "w");
		for (size_t i = 0; i < g_stretches.size(); i++)
			if (f) fprintf(f, "%u %.1f %u %u %.1f\n", g_stretches[i].second, g_stretches[i].first, g_stretchSec[i].first, g_stretchSec[i].second,
			               g_stretchCpu[i]);
		if (f) fclose(f);
		printf("SCUMM_STRETCH     %zu stretches in stretch.txt (virtual ms, Mac us, the card's sectors, the FAT's, CPU us); "
		       "the most sectors one OSystem call read %lu\n", g_stretches.size(), g_callSecMax);
	}
	if (g_psg && psgmix_stats.opl_frames)
		printf("psg from the OPL  TV frames with OPL voices %u, OPL voices left out %u, with a noisy one on the noise %u\n",
		       psgmix_stats.opl_frames, psgmix_stats.opl_voices_dropped, psgmix_stats.opl_noise_frames);
	if (g_mqOn)
		printf("music in the mixer's time  lead %u frames; frames %u, as they were %u; lists before the lead %u, the queue empty %u; "
		       "jumps %u (%u frames), run in when full %u; clocks: merged %u, held %u; the fewest frames queued %u\n",
		       g_mq.lead, g_mq.stats.pushed, g_mq.stats.popped, g_mq.stats.waited, g_mq.stats.empty, g_mq.stats.jumps,
		       g_mq.stats.jumped, g_mq.stats.full, g_mq.stats.merged, g_mq.stats.held, g_mq.stats.depth_min);
	if (g_psg && g_gapLen)
		printf("the engine away   gaps %u of %u ms; lists built by the timer %u; lists the console ran again %u\n",
		       g_gaps, g_gapLen, g_tickLists, g_heldLists);
	if (g_cartX > 0)
		printf("the cart's time   SCUMM_CART_X %.0f from %u ms: gaps %u, the longest %u ms (one stretch at most %.1f ms)\n",
		       g_cartX, g_cartFrom, g_cartGaps, g_cartGapMs, g_cartMaxUs / 1000);
	if (g_speech) {
		printf("speech on the PSG lists with samples %u (%.1f s; a voice in %u), %d tones, lead %u ms; mixer samples short %u, skipped %u, rounded off %u\n",
		       g_dac.stats.lists, g_dac.stats.lists * (double)g_dac.list_t / 3579545.0, g_dac.stats.speaking_lists, g_dac.tones,
		       g_dac.target * 1000 / g_rate, g_dac.stats.short_in, g_dac.stats.skipped, g_dac.stats.clipped);
		printf("speech, the engine away: gaps %u of %u ms; lists built by the timer %u; lists with samples run twice (L) %u; "
		       "the least made ahead of a list %d samples (%.1f ms)\n",
		       g_gaps, g_gapLen, g_tickLists, g_latePcm, g_dac.stats.ahead_min == 0x7FFFFFFF ? -1 : g_dac.stats.ahead_min,
		       g_dac.stats.ahead_min == 0x7FFFFFFF ? -1.0 : g_dac.stats.ahead_min * 1000.0 / g_rate);
	}

	printf("\n== summary ==\n");
	printf("virtual time      %u ms (%.1f s), wall %.1f s (%.0fx)\n", g_now, g_now / 1000.0, wall,
		wall > 0 ? g_now / 1000.0 / wall : 0.0);
	if (g_host) {
		printf("updateScreen      %u calls\n", g_host->updates());
		printf("mixer             %llu ms audible, %llu ms with a digital sfx/speech channel\n",
			(unsigned long long)g_host->soundMs(), (unsigned long long)g_host->sfxMs());
		printf("heap peak (Mac)   %.2f MB in use (64-bit pointers)\n", g_host->peakHeap() / 1048576.0);
	}
	printf("frame log         %u records, %.1f MB\n", g_frameLog.records(), g_frameLog.bytes() / 1048576.0);
	printf("PNGs              %d\n", g_pngCount);
	printf("midi.txt          %llu lines\n", (unsigned long long)g_midiLines);
	for (auto &c : g_midiCounts)
		printf("                    %-14s %llu\n", c.first.c_str(), (unsigned long long)c.second);
	if (g_pcjrLines)
		printf("pcjr.txt          %llu lines\n", (unsigned long long)g_pcjrLines);
	printf("clock spins       %llu ms added for busy-waiting\n", (unsigned long long)g_busyAdvances);
	printf("engine stack      %zu bytes used of %zu (arm64 frames)\n", g_stackSize - untouched, g_stackSize);
	return g_exitCode;
}
