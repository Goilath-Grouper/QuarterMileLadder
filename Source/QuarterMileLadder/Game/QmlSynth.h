#pragma once

#include "QmlDirector.h"

#include <array>
#include <atomic>
#include <mutex>

// All sound is made here, sample by sample, on the audio thread. The game thread only sets the atomics.
namespace QML {
// What an engine sounds like. Every field follows something fitted to the car.
struct Tone {
	std::atomic<int> bangs{0};                                    // pops so far, so the picture can show each one
	std::atomic<int> cyl{8};                                      // cylinders
	std::atomic<float> size{5}, limit{8000}, idle{800};           // litres, rev limit, tick-over
	std::atomic<float> burble{1}, lope{0}, loud{.3f}, open{.3f};  // uneven V8 firing; camshaft; exhaust loudness and how little it muffles
	std::atomic<float> blower{0}, turbo{0}, rattle{0};            // supercharger whine, turbo whistle, diesel knock
	std::atomic<float> bore{1}, rasp{0}, cross{0}, pops{1};       // pipe size, glasspack rasp, crossover (-1 apart, 1 joined), how much it crackles
};
void Voice(const CarState& c, Tone& t);                           // works the engine sound out from the car

enum class Song { None, Garage, Home, Novaro, Ridgewell, Harlan, Brackmoor, Used, Alley, Town, Race, Office, Cartel, Heist, Count };

class Engine_ {                                                   // one running engine
public:
	Tone tone;
	float Next(float share, float load, float dt, float rate);    // share of the rev limit, how hard it is working
private:
	float turn = 0, revs = .1f, work = 0, pulse[2] = {0, 0}, crack = 0, spool = 0, whine = 0, whistle = 0, puff = 0, hum[2] = {0, 0}, low[4] = {0, 0, 0, 0}, merge = 0, flat = 0, skew = 0, sway = 0; int fired = -1; unsigned at = 0, seed = 77; std::array<float, 4096> pipe[2]{};
	float Noise() { seed = seed * 1664525u + 1013904223u; return static_cast<float>(seed >> 8) / 8388608.f - 1; }
};

class Band {                                                      // plays the music, written as it goes
public:
	float Next(Song want, float dt);
private:
	struct Note { float hz = 0, t = -1, len = 0, vol = 0, ph = 0, ph2 = 0, low = 0; int kind = 0; };
	void Step(); void Add(int kind, float hz, float len, float vol); float Play(Note& n, float dt); float Drums(float dt);
	std::array<Note, 24> notes; size_t next = 0; Song song = Song::None; float fade = 0, clock = 0, kick = -1, snare = -1, hat = -1, open_ = -1, kph = 0, crackle = 0, lp = 0, lp2 = 0, wob = 0, hp = 0, pump = 1; int step = 0, bar = 0, tune = 0; unsigned seed = 9;
	float Noise() { seed = seed * 1664525u + 1013904223u; return static_cast<float>(seed >> 8) / 8388608.f - 1; } int Roll(int n) { Noise(); return static_cast<int>((seed >> 12) % static_cast<unsigned>(n)); }
};

class Synth {
public:
	std::atomic<float> rpm{0}, rival{0}, gap{0}, load{1}, volume{1}, engines{1}, music{.6f}, effects{1}, skid{0}, crowd{1}, siren{0}; std::atomic<float> announcer{1}; std::atomic<bool> racing{false}; std::atomic<int> song{0};
	Tone& Mine() { return me.tone; } Tone& Theirs() { return them.tone; }
	void Play(Sound s) { const unsigned w = write.load(); queue[w % queue.size()] = s; write.store(w + 1); }
	void Speak(std::vector<float> words, float rate) { const std::lock_guard<std::mutex> hold(door); if (speechAt + 1 < static_cast<double>(speech.size())) { // finish what he was saying by fading it, never by cutting it dead
			const size_t from = static_cast<size_t>(speechAt), tail = std::min(speech.size() - from, static_cast<size_t>(speechRate * .16f)); std::vector<float> end(tail); for (size_t i = 0; i < tail; i++) end[i] = speech[from + i] * (1 - static_cast<float>(i) / static_cast<float>(tail)); if (words.empty()) rate = speechRate; else end.resize(tail + static_cast<size_t>(speechRate * .12f), 0.f); end.insert(end.end(), words.begin(), words.end()); words = std::move(end); }
		speech = std::move(words); speechRate = rate; speechAt = 0; } // somebody talking, for the loudspeakers
	void Hush() { Speak({}, 22050); }
	void Render(float* out, int count, float rate);
private:
	std::array<Sound, 32> queue{}; std::atomic<unsigned> write{0}; unsigned read = 0;
	struct Shot_ { Sound s = Sound::Click; float t = -1, ph = 0; }; std::array<Shot_, 6> voices; size_t next = 0;
	std::mutex door; std::vector<float> speech; double speechAt = 0; float speechRate = 22050; std::array<float, 65536> yard{}; size_t yardAt = 0; float hush = 0, lo1 = 0, lo2 = 0, hi1 = 0, hi2 = 0, damp = 0; // yard: the sound still crossing the track
	float Tower(bool open, float dt);
	Engine_ me, them; Band band; float level = 0, people = 0, swell = 0, sk = 0, y1 = 0, y2 = 0, squeal = 0, wail = 0, wailAt = 0, howl = 0; unsigned seed = 12345;
	float Noise() { seed = seed * 1664525u + 1013904223u; return static_cast<float>(seed >> 8) / 8388608.f - 1; }
	float Shot(Shot_& v, float dt);
};
}
