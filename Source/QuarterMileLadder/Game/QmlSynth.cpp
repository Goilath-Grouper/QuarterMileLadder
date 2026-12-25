#include "QmlSynth.h"

#include <algorithm>
#include <cmath>

namespace QML {
void Voice(const CarState& c, Tone& t) {
	const EngineKind k = KindOf(c); const auto up = [&](const char* id) { const int i = PartIndex(id); return i < 0 ? 0.f : static_cast<float>(c.up[static_cast<size_t>(i)]); }; const float litres = static_cast<float>(Litres(c)), cam = up("cam"), pipe = up("exhaust"), old = Cars[static_cast<size_t>(c.id)].n.find('\'') != std::string::npos ? 1.f : 0.f;
	t.cyl = k.twostroke ? 2 : k.cyl; t.size = litres; t.limit = static_cast<float>(Revs[static_cast<size_t>(c.rev)].rpm) * (k.diesel ? .62f : 1); t.idle = (k.diesel ? 650.f : 780.f) + cam * 45 + (k.cyl <= 4 ? 120.f : 0.f);
	t.burble = k.twostroke ? 0.f : k.cyl == 2 ? 1.f : k.flat && k.cyl == 4 ? .8f : k.cyl == 8 && !k.plane ? 1.f : k.cyl == 10 ? .35f : k.cyl == 6 && k.vee ? .25f : 0.f; t.lope = cam * .17f * (k.cyl == 8 ? 1.f : .6f);
	const float side = c.kit.size() > 3 && c.kit[3] == 3 ? .12f : 0.f; t.loud = std::min(1.f, .26f + .125f * pipe + .06f * old + side); t.open = std::min(1.f, .2f + .14f * pipe + .06f * old + side - (k.turbo ? .1f : 0.f));
	{ // what has been done to the pipes
		const auto at = [&](size_t i) { return i < c.pipes.size() ? std::max(0, std::min(static_cast<int>(PipeDials[i].names.size()) - 1, c.pipes[i])) : 0; };
		const float quiet[5] = {0, .06f, .2f, .26f, .46f}, raw[5] = {0, .08f, .27f, .42f, .7f}, rough[5] = {0, 0, .15f, 1, .55f}, wide[4] = {1, 1.08f, 1.24f, 1.55f}, joined[4] = {0, -.45f, 1, -1}, crackle[4] = {1, 0, 2.2f, 5};
		t.loud = std::min(1.f, t.loud + quiet[at(0)]); t.open = std::min(1.f, t.open + raw[at(0)]); t.rasp = std::min(1.f, rough[at(0)] + (k.twostroke ? .55f : 0.f)); t.bore = wide[at(1)]; t.cross = k.vee && k.cyl >= 6 ? joined[at(2)] : 0.f; t.pops = crackle[at(3)];
	}
	const float boost = up("turbo"); t.blower = k.blown ? .45f + .09f * boost + (c.kit.size() > 5 && c.kit[5] ? .12f : 0.f) : 0.f; t.turbo = k.turbo ? .4f + .11f * boost : 0.f; t.rattle = k.diesel ? 1.f : 0.f;
}

// Cylinders fire in turn into one or two pipes. The pipes ring, the muffler takes the edge off, and the rest is added on top.
constexpr float Deep = .7f; // the bangs come slower than they really would, for a lower, heavier note
float Engine_::Next(float share, float load, float dt, float rate) {
	const int cyl = std::max(1, tone.cyl.load()); const float bore = tone.bore.load(), cross = tone.cross.load(), crackle = tone.pops.load(), rasp = tone.rasp.load(); const float limit = tone.limit.load(), cam = tone.lope.load(), open = tone.open.load(), burble = tone.burble.load() * (cross > 0 ? 1 - .7f * cross : 1 - .35f * cross), size = tone.size.load();
	const float was = work; revs += (std::max(share, 0.f) - revs) * std::min(1.f, dt * 16); work += (load - work) * std::min(1.f, dt * 12); const float rpm = std::max(tone.idle.load() * (1 + (.05f * std::sin(flat * 5.1f) + .035f * std::sin(flat * 13.7f)) * cam), revs * limit), slow = std::max(0.f, 1 - (rpm - 700) / 2400); flat += dt; if (flat > 1000) flat -= 1000;
	turn += rpm / 120 * Deep * dt; if (turn >= 1) { turn -= 1; sway = cam * slow * Noise(); } // one turn is a whole four-stroke cycle
	const float place = turn * static_cast<float>(cyl); int now = static_cast<int>(place); const float inside = place - static_cast<float>(now);
	const float late = skew * .5f; if (now != fired && inside > late) { // a bang
		fired = now; static const int bank8[8] = {0, 1, 1, 0, 0, 1, 0, 1}; const int bank = cyl == 8 && burble > .5f ? bank8[now % 8] : now % 2; const float miss = cam * slow; // a big cam breathes badly down low, so some bangs are weak and some are strong
		const float hit = (.55f + .45f * work) * (1 + miss * .9f * Noise()) * (1 + sway * 1.1f) * (1 + .1f * burble * (bank ? 1.f : -1.f)); pulse[bank] += std::max(.05f, hit) * (bank ? 1.f : 1 - .25f * burble); skew = std::max(0.f, burble * .22f * (now % 2 ? 1.f : 0.f) + miss * .3f * (Noise() * .5f + .5f)); if (skew > .9f) skew = .9f;
	}
	// lifting off with an open pipe makes it pop
	if (was > .5f && work <= .5f) crack = std::min(1.6f, (.7f * open + (crackle > 1 ? .12f * crackle : 0)) * crackle); crack *= 1 - dt * (crackle > 3 ? .9f : 1.6f); if (crack > .05f && Noise() > 1 - crack * 26 * dt) { pulse[seed >> 9 & 1] += 1.6f + Noise() + (crackle > 1 ? .8f : 0); tone.bangs.fetch_add(1); }
	const float decay = std::exp(-dt * (170 + 1100 * revs + 260 / std::max(1.f, size))); float gas = 0;
	for (int b = 0; b < 2; b++) {
		pulse[b] *= decay; const float hiss = 1 + (.22f + .3f * open) * Noise(), in = pulse[b] * hiss; const float metres = ((b ? 2.75f : 2.75f - .7f * burble) + size * .06f) * 1.38f * bore * (b && cross < 0 ? 1 - .08f * cross : 1); const unsigned back = std::min(4000u, static_cast<unsigned>(metres * 2 / 480 * rate)); auto& p = pipe[b]; const float echo = p[(at - back) & 4095u]; const float keep = .5f + .2f * open; hum[b] += (echo - hum[b]) * (.16f + .4f * open); const float v = in - hum[b] * keep; p[at & 4095u] = v; gas += v; }
	at++;
	if (cross > 0) { merge += (gas - merge) * .5f; gas += (gas - merge) * .9f * cross; } // the joined pipe sharpens the note
	const float cut = std::min(.9f, (.06f + .23f * open + .22f * revs * (.4f + open)) * 48000 / rate / bore); low[0] += (gas - low[0]) * cut; low[1] += (low[0] - low[1]) * cut; low[2] += (low[1] - low[2]) * .0016f; const float body = low[1] - low[2]; low[3] += (body - low[3]) * .02f; // muffled, with the slow drift taken out
	float s = body * (1.1f - .35f * open) + low[3] * (.95f + .11f * size + 1.6f * (bore - 1)) + (body - low[3]) * open * .6f + (gas - low[0]) * (.1f + .3f * open); s = std::tanh(s * (1.1f + open * 1.5f)) * (.35f + .75f * tone.loud.load()) * (.5f + .5f * work + .15f * revs);
	if (rasp > 0) s += std::tanh((gas - low[0]) * 6) * .16f * rasp * (.3f + .7f * work) * (.3f + .7f * tone.loud.load());
	if (tone.rattle.load() > 0) s += Noise() * std::exp(-inside * 7) * .11f * tone.rattle.load() * (1 - revs * .5f);
	const float blow = tone.blower.load(); if (blow > 0) { const float hz = rpm / 60 * 1.7f * 6; whine += hz * dt; if (whine > 1024) whine -= 1024; const float w = std::sin(Tau * whine) + .5f * std::sin(Tau * whine * 2 + .4f) + .25f * std::sin(Tau * whine * 3); s += w * blow * (.06f + .3f * revs) * (.35f + .65f * work); }
	const float wind = tone.turbo.load(); if (wind > 0) { const float to = work * std::min(1.f, revs * 1.35f); spool += (to - spool) * dt * (to > spool ? 2.4f : 5); whistle += (900 + 6200 * spool) * dt; if (whistle > 1024) whistle -= 1024; s += (std::sin(Tau * whistle) * .075f + Noise() * .06f) * wind * spool; if (was > .5f && work <= .5f) puff = spool; puff *= 1 - dt * 5; s += Noise() * puff * wind * .32f * (.6f + .4f * std::sin(flat * 190)); }
	return s;
}

/* ---- music ---- */
namespace {
// how each place sounds: speed, swing, key and chords, then what plays
struct Style { float bpm, swing; int key; int chords[4][4]; int scale[7]; int keys, bass, lead, drums; float dust, dark, lively; }; // keys 0 electric piano 1 pad 2 organ 3 guitar 4 banjo; bass 0 round 1 picked 2 growl 3 walking; lead 0 bell 1 saw 2 guitar 3 none 4 nylon guitar; drums 0 hip hop 1 dance 2 rock 3 train 4 trap 5 brushes
const Style Styles[] = {
	{78, .18f, 57, {{0, 3, 7, 10}, {5, 8, 12, 15}, {-2, 2, 5, 9}, {3, 7, 10, 14}}, {0, 3, 5, 7, 10, 12, 15}, 0, 0, 0, 0, 1, .16f, .35f},     // garage: lo-fi
	{66, .12f, 60, {{0, 4, 7, 11}, {-3, 0, 4, 7}, {5, 9, 12, 16}, {-5, -1, 2, 5}}, {0, 2, 4, 7, 9, 12, 14}, 0, 0, 0, 5, .8f, .13f, .3f},    // home: slow and warm
	{104, 0, 57, {{0, 3, 7, 12}, {-4, 0, 3, 8}, {3, 7, 10, 15}, {-2, 2, 5, 10}}, {0, 3, 5, 7, 10, 12, 14}, 1, 2, 1, 1, 0, .4f, .6f},         // Novaro: neon synths
	{92, .1f, 55, {{0, 4, 7, 12}, {5, 9, 12, 17}, {0, 4, 7, 12}, {7, 11, 14, 17}}, {0, 2, 4, 7, 9, 12, 14}, 3, 1, 2, 3, .2f, .3f, .6f},      // Ridgewell: open road country
	{100, .22f, 52, {{0, 4, 7, 10}, {0, 4, 7, 10}, {5, 9, 12, 15}, {7, 11, 14, 17}}, {0, 3, 5, 6, 7, 10, 12}, 2, 1, 2, 2, .2f, .32f, .6f},   // Harlan: blues with an organ
	{128, 0, 52, {{0, 7, 12, 19}, {0, 7, 12, 19}, {3, 10, 15, 22}, {-2, 5, 10, 17}}, {0, 3, 5, 6, 7, 10, 12}, 3, 2, 2, 2, 0, .42f, .75f},    // Brackmoor: heavy rock
	{112, .06f, 55, {{0, 4, 7, 12}, {0, 4, 7, 12}, {5, 9, 12, 17}, {7, 11, 14, 19}}, {0, 2, 4, 7, 9, 12, 16}, 4, 1, 2, 3, .5f, .3f, .85f},   // Honest Earl: banjo
	{70, 0, 50, {{0, 3, 7, 12}, {1, 5, 8, 13}, {0, 3, 7, 12}, {-2, 1, 5, 10}}, {0, 1, 3, 7, 8, 12, 13}, 1, 2, 0, 4, .2f, .2f, .35f},         // the Broker: dark trap
	{88, .16f, 53, {{0, 4, 7, 11}, {-3, 0, 4, 7}, {2, 5, 9, 12}, {-5, 2, 5, 11}}, {0, 2, 4, 7, 9, 11, 14}, 0, 1, 1, 0, .4f, .26f, .45f},     // town: easy cruising
	{120, 0, 52, {{0, 7, 12, 15}, {-4, 3, 8, 12}, {3, 10, 15, 19}, {-2, 5, 10, 14}}, {0, 3, 5, 7, 10, 12, 15}, 1, 2, 1, 1, 0, .38f, .5f},      // racing
	{118, .04f, 58, {{0, 4, 7, 11}, {2, 5, 9, 12}, {-5, -1, 2, 5}, {0, 4, 7, 9}}, {0, 2, 4, 7, 9, 11, 14}, 0, 1, 0, 3, .25f, .42f, .8f},      // the job center: cheerful waiting-room bossa
	{94, 0, 52, {{0, 3, 7, 12}, {5, 8, 12, 17}, {7, 11, 14, 19}, {0, 3, 7, 12}}, {0, 2, 3, 5, 7, 8, 11}, 3, 1, 4, 5, .35f, .3f, .7f},       // the cartel: slow Spanish guitar
	{112, .14f, 50, {{0, 3, 7, 10}, {0, 3, 6, 10}, {-2, 1, 5, 8}, {0, 3, 7, 10}}, {0, 3, 5, 6, 7, 10, 12}, 2, 3, 0, 5, .3f, .28f, .55f}};   // car theft: tiptoeing bass
float Hz(int note) { return 440 * std::pow(2.f, static_cast<float>(note - 69) / 12); }
}
void Band::Add(int kind, float hz, float len, float vol) { Note& n = notes[next++ % notes.size()]; n = Note(); n.kind = kind; n.hz = hz; n.t = 0; n.len = len; n.vol = vol; }
void Band::Step() { // sixteen steps to a bar, four bars of chords, and a melody that keeps coming back to the same phrase
	const Style& q = Styles[static_cast<int>(song) - 1]; const int s = step % 16; const int* chord = q.chords[bar % 4]; const float beat = 60 / q.bpm; const bool fill = bar % 8 == 7;
	if (s == 0) { if (q.keys <= 2) for (int i = 0; i < 4; i++) Add(q.keys, Hz(q.key + chord[i]), beat * (q.keys == 1 ? 4.2f : 3.6f), q.keys == 1 ? .055f : .085f); if (bar % 4 == 0) tune = Roll(4096); }
	if (q.keys == 0 && s == 10) for (int i = 1; i < 4; i++) Add(0, Hz(q.key + chord[i]), beat * 1.4f, .05f); if (q.keys == 2 && s % 8 == 6) for (int i = 1; i < 4; i++) Add(2, Hz(q.key + chord[i]), beat * .5f, .06f);
	if (q.keys == 3) { const bool heavy = song == Song::Brackmoor; if (heavy ? s == 0 || s == 3 || s == 6 || s == 8 || s == 11 || s == 14 : s % 4 == 0 || s == 6 || s == 14) for (int i = 0; i < 3; i++) Add(heavy ? 6 : 3, Hz(q.key + chord[i]), beat * (heavy ? .45f : 1.1f), heavy ? .06f : .055f); }
	if (q.keys == 4) { const int roll[8] = {0, 2, 3, 1, 2, 3, 0, 3}; Add(4, Hz(q.key + 12 + chord[roll[s % 8]]), beat * .8f, .1f); }
	if (q.bass == 3) { if (s % 4 == 0 || (s == 14 && bar % 2)) Add(7, Hz(q.key - 12 + chord[(s / 4 + bar) % 4] - (s == 14 ? 1 : 0)), beat * .8f, .2f); } const bool low = q.bass == 3 ? false : q.bass == 0 ? s == 0 || s == 7 || s == 10 : q.bass == 1 ? s % 8 == 0 || s == 12 : song == Song::Alley ? s == 0 || s == 11 : s % 2 == 0; if (low) Add(q.bass == 2 ? 8 : 7, Hz(q.key - 24 + (q.bass == 1 && s == 8 ? chord[2] : chord[0])), beat * (q.bass == 2 && song != Song::Alley ? .45f : 1.3f), song == Song::Alley ? .3f : .2f);
	if (q.lead != 3 && bar % 8 >= 2) { const int bits = tune ^ ((bar % 4) == 3 ? 0x5a5 : 0); const bool on = s % 2 == 0 && ((bits >> (s / 2)) & 1) && static_cast<float>((bits >> 3 ^ s * 5) % 10) < q.lively * 13; if (on) { const int pick = (bits >> (s / 4) ^ s / 2) & 7; Add(q.lead == 0 ? 5 : q.lead == 1 ? 9 : q.lead == 4 ? 3 : 6, Hz(q.key + 12 + q.scale[pick % 7]), beat * (q.lead == 0 ? 1.4f : .7f), q.lead == 0 ? .06f : .045f); } }
	const auto K = [&] { kick = 0; kph = 0; }; switch (q.drums) {
	case 0: if (s == 0 || s == 10 || (s == 7 && bar % 2)) K(); if (s == 4 || s == 12) snare = 0; if (s % 2 == 0) hat = 0; if (fill && s == 14) open_ = 0; break;
	case 1: if (s % 4 == 0) K(); if (s == 4 || s == 12) snare = 0; if (s % 4 == 2) open_ = 0; else if (s % 2 == 0) hat = 0; break;
	case 2: if (s == 0 || s == 8 || s == 10) K(); if (s == 4 || s == 12 || (fill && s >= 13)) snare = 0; if (s % 2 == 0) hat = 0; break;
	case 3: if (s % 8 == 0) K(); if (s % 2 == 1 || s % 8 == 4) hat = 0; if (s % 8 == 4) snare = 0; break;
	case 4: if (s == 0 || s == 7 || s == 11) K(); if (s == 8) snare = 0; if (s % 2 == 0 || (bar % 2 && s > 11)) hat = 0; break;
	default: if (s == 0 || s == 9) K(); if (s % 4 == 0 || s % 8 == 6) hat = 0; if (s == 12) snare = 0; }
	if (++step % 16 == 0) bar++;
}
float Band::Play(Note& n, float dt) {
	const float t = n.t; n.t += dt; if (t > n.len + .25f) { n.t = -1; return 0; } n.ph += n.hz * dt; if (n.ph > 1) n.ph -= 1; n.ph2 += n.hz * 1.004f * dt; if (n.ph2 > 1) n.ph2 -= 1; const float a = Tau * n.ph, rel = t > n.len ? std::max(0.f, 1 - (t - n.len) * 4) : 1; const auto saw = [](float p) { return p * 2 - 1; };
	switch (n.kind) {
	case 0: return std::sin(a + std::sin(a * 1) * 1.1f * std::exp(-t * 2.5f) + std::sin(a * 14) * .12f * std::exp(-t * 9)) * std::exp(-t * 1.1f) * std::min(1.f, t * 160) * rel * n.vol;
	case 1: n.low += ((saw(n.ph) + saw(n.ph2)) * .5f - n.low) * .09f; return n.low * std::min(1.f, t * 2.2f) * rel * n.vol * 1.6f;
	case 2: return (std::sin(a) + .6f * std::sin(a * 2) + .4f * std::sin(a * 3) + .2f * std::sin(a * 4)) * .5f * std::min(1.f, t * 90) * rel * n.vol * (1 + .15f * std::sin(t * 40));
	case 3: case 4: { const float bright = std::exp(-t * (n.kind == 4 ? 14 : 7)); float v = std::sin(a); for (int h = 2; h < 8; h++) v += std::sin(a * static_cast<float>(h)) * bright / static_cast<float>(h); return v * std::exp(-t * (n.kind == 4 ? 7.f : 2.8f)) * std::min(1.f, t * 500) * rel * n.vol; }
	case 5: return (std::sin(a) + .35f * std::sin(a * 3.01f) * std::exp(-t * 5)) * std::exp(-t * 2.2f) * std::min(1.f, t * 200) * n.vol;
	case 6: { const float v = std::tanh((saw(n.ph) + saw(n.ph2)) * 2.4f); n.low += (v - n.low) * .22f; return n.low * std::exp(-t * 1.6f) * std::min(1.f, t * 300) * rel * n.vol; }
	case 7: return (std::sin(a) + .25f * std::sin(a * 2) * std::exp(-t * 6)) * std::min(1.f, t * 120) * std::exp(-t * .9f) * rel * n.vol;
	case 8: n.low += (saw(n.ph) - n.low) * (.03f + .16f * std::exp(-t * 7)); return (n.low * .9f + std::sin(a) * .55f) * std::min(1.f, t * 250) * rel * n.vol;
	default: n.low += ((saw(n.ph) + saw(n.ph2)) * .5f - n.low) * .17f; return n.low * std::min(1.f, t * 60) * std::exp(-t * 1.3f) * rel * n.vol; }
}
float Band::Drums(float dt) {
	float o = 0; const int kit = Styles[static_cast<int>(song) - 1].drums; const float soft = kit == 5 ? .45f : kit == 0 ? .8f : 1;
	if (kick >= 0) { kph += (46 + 110 * std::exp(-kick * 34)) * dt; o += std::sin(Tau * kph) * std::exp(-kick * (kit == 4 ? 4.f : 9.f)) * .42f * soft; pump = std::min(pump, .55f + kick * 3); kick += dt; if (kick > .8f) kick = -1; }
	if (snare >= 0) { const float n = Noise(); o += (n * std::exp(-snare * (kit == 1 ? 12.f : 18.f)) * .2f + std::sin(Tau * 185 * snare) * std::exp(-snare * 24) * .16f) * soft; snare += dt; if (snare > .4f) snare = -1; }
	if (hat >= 0 || open_ >= 0) { const float n = Noise(), h = n - hp; hp = n; if (hat >= 0) { o += h * std::exp(-hat * 75) * .05f * soft; hat += dt; if (hat > .1f) hat = -1; } if (open_ >= 0) { o += h * std::exp(-open_ * 14) * .05f * soft; open_ += dt; if (open_ > .35f) open_ = -1; } }
	pump = std::min(1.f, pump + dt * 4); return o;
}
float Band::Next(Song want, float dt) {
	if (want != song) { fade -= dt * 1.6f; if (fade <= 0) { fade = 0; song = want; step = bar = 0; clock = 0; kick = snare = hat = open_ = -1; for (Note& n : notes) n.t = -1; } } else fade = std::min(1.f, fade + dt * .9f);
	if (song == Song::None) return 0;
	const Style& q = Styles[static_cast<int>(song) - 1]; clock -= dt; if (clock <= 0) { const float s = 15 / q.bpm; clock += s * (step % 2 ? 1 - q.swing : 1 + q.swing); Step(); }
	wob += dt; if (wob > 1000) wob -= 1000; const float bend = 1 + q.dust * .0035f * std::sin(wob * 2.1f); float o = 0; for (Note& n : notes) if (n.t >= 0) o += Play(n, dt * bend); if (q.drums == 1 || q.drums == 0) o *= pump; o += Drums(dt);
	lp += (o - lp) * q.dark; lp2 += (lp - lp2) * std::min(1.f, q.dark * 1.6f); o = lp2; if (q.dust > 0) { crackle *= 1 - dt * 900; if (Noise() > 1 - 14 * dt * q.dust) crackle = Noise() * .09f; o += crackle + Noise() * .0035f * q.dust; } return std::tanh(o * 1.7f) * fade;
}

float Synth::Shot(Shot_& v, float dt) {
	const float t = v.t; v.t += dt; const auto tone = [&](float hz) { return std::sin(Tau * hz * t); }; const auto sweep = [&](float hz) { v.ph += hz * dt; return std::sin(Tau * v.ph); }; const auto end = [&](float len) { if (t >= len) { v.t = -1; return 0.f; } return std::min(1.f, t / .004f) * (1 - t / len); };
	switch (v.s) {
	case Sound::Click: return Noise() * .18f * end(.03f); case Sound::Beep: return tone(440) * .4f * end(.22f); case Sound::Go: return (tone(880) + tone(1320) * .4f) * .35f * end(.5f);
	case Sound::Shift: return (sweep(880 + 3600 * t) * .4f + Noise() * .15f) * end(.14f); case Sound::Bad: return (tone(95) + Noise() * .5f) * .45f * end(.18f); case Sound::Nitro: return Noise() * .35f * end(.8f);
	case Sound::Crash: return (Noise() * std::exp(-t * 9) + tone(62) * .8f * std::exp(-t * 7) + tone(1870) * .12f * std::exp(-t * 14)) * .8f * end(.6f);
	case Sound::Horn: return (tone(110) + tone(138.6f) * .8f + tone(220) * .4f + tone(331) * .22f) * .3f * std::min(1.f, t * 9) * std::min(1.f, std::max(0.f, (1.9f - t) * 4)) * end(2);
	case Sound::Lose: return sweep(std::max(40.f, 260 - 170 * t)) * .35f * end(.7f);
	case Sound::Win: { float o = 0; const float hz[4] = {523, 659, 784, 1047}; for (int i = 0; i < 4; i++) { const float s = t - static_cast<float>(i) * .13f; if (s > 0) o += std::sin(Tau * hz[i] * s) * std::exp(-s * 4.5f) * .26f; } return o * std::min(1.f, end(1.3f) * 3); }
	}
	return 0;
}
// A voice through horn loudspeakers, with the far ones and the grandstands answering late.
float Synth::Tower(bool open, float dt) {
	float in = 0; bool on = false;
	if (open && speechAt + 1 < static_cast<double>(speech.size())) { const size_t i = static_cast<size_t>(speechAt); const float f = static_cast<float>(speechAt - static_cast<double>(i)); in = speech[i] + (speech[i + 1] - speech[i]) * f; speechAt += static_cast<double>(speechRate * dt); on = true; }
	hush += ((on ? 1.f : 0.f) - hush) * dt * (on ? 14.f : 3.f);
	const float top = 1 - std::exp(-Tau * 7200 * dt), floor_ = 1 - std::exp(-Tau * 95 * dt); lo1 += (in - lo1) * top; lo2 += (lo1 - lo2) * top; hi1 += (lo2 - hi1) * floor_; const float a = lo2 - hi1; hi2 += (a - hi2) * floor_; const float horn = std::tanh((a - hi2) * 1.7f) * 1.02f; // a clear PA: a little short of bass and treble
	const auto Late = [&](float seconds) { const size_t n = std::min(yard.size() - 1, static_cast<size_t>(seconds / dt)); return yard[(yardAt + yard.size() - n) % yard.size()]; };
	const float back = Late(.11f) * .13f + Late(.23f) * .09f + Late(.37f) * .07f; damp += (back - damp) * (1 - std::exp(-Tau * 1900 * dt)); yard[yardAt] = horn + damp * .55f; yardAt = (yardAt + 1) % yard.size();
	return horn + damp;
}
void Synth::Render(float* out, int count, float rate) {
	const std::unique_lock<std::mutex> hold(door, std::try_to_lock); const bool open = hold.owns_lock(); const float voice = announcer.load(); // never wait on the audio thread
	const unsigned w = write.load(); if (w - read > queue.size()) read = w - static_cast<unsigned>(queue.size()); while (read != w) { Shot_& v = voices[next++ % voices.size()]; v.s = queue[read++ % queue.size()]; v.t = 0; v.ph = 0; }
	const float dt = 1 / rate, go = racing.load() ? 1.f : 0.f, mine = rpm.load(), other = rival.load(), far_ = 1 / (1 + gap.load() * .08f), vol = volume.load(), slip = racing.load() ? skid.load() : 0, work = load.load(), eng = engines.load(), mus = music.load(), fx = effects.load(), cheer = crowd.load(), police = siren.load(); const Song want = static_cast<Song>(std::max(0, std::min(static_cast<int>(Song::Count) - 1, song.load()))); const bool rivals = other > .001f;
	for (int i = 0; i < count; i++) {
		const float pa = Tower(open, dt) * voice, dip = 1 - .6f * hush * std::min(1.f, voice * 1.5f); // the rest drops back while he talks
		level += (go - level) * dt * 5;
		float s = 0; if (level > .001f) { float e = me.Next(mine, work, dt, rate) * .5f; if (rivals) e += them.Next(other, 1, dt, rate) * .28f * far_; people += (Noise() - people) * .07f; swell += dt; if (swell > 100 * Tau) swell -= 100 * Tau; s = level * (e * eng + people * cheer * fx * (.3f + .1f * std::sin(swell * .7f))); }
		sk += (slip - sk) * dt * 12;
		if (sk > .002f) { const float y = 1.9502f * y1 - .9702f * y2 + Noise() * .05f; y2 = y1; y1 = y; squeal += (760 + 160 * sk) * dt; if (squeal > 4096) squeal -= 4096; s += fx * sk * (y * .35f + std::sin(Tau * squeal + y * 1.5f) * .07f); } // tires: a hiss ringing near 1 kHz, with a squeal on top
		howl += (police - howl) * dt * 4; if (howl > .002f) { wailAt += dt / 4.2f; if (wailAt > 1) wailAt -= 1; const float up = wailAt < .45f ? wailAt / .45f : (1 - wailAt) / .55f; wail += (620 + 760 * up) * dt; if (wail > 4096) wail -= 4096; s += fx * howl * std::tanh(std::sin(Tau * wail) * 1.8f) * .16f; } // up and down again
		for (Shot_& v : voices) if (v.t >= 0) s += Shot(v, dt) * fx;
		if (mus > .001f) s += band.Next(want, dt) * mus * .8f;
		out[i] = std::tanh(s * dip + pa) * vol;
	}
}
}
