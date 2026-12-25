#pragma once

#include "QmlRules.h"

#include <array>

// Underground street circuits: driving, rivals, ramming and crash damage. Distances are in track units, 10 to a metre.
namespace QML {
constexpr double RoadHalf = 85, TrackStep = 20, Unit2M = .1;
constexpr int Grid = 4;
enum class Meet { Circuit, Elimination, Takedown, Show };              // laps; last one round each lap drops out; wreck them all before time runs out; or a sponsor race against the clock
constexpr double TakedownTime = 150;

struct CircuitDef { std::string n; int lv; double skill, fee; std::vector<std::pair<double, double>> pts; const char* neon; Meet meet = Meet::Circuit; int laps = 3; double worth = 0; }; // worth: how much richer than the first one
extern const std::vector<CircuitDef> Circuits;
extern const char* const StreetNames[3];
extern const char* const StreetPaints[3];

// The centre line, as evenly spaced points.
struct Track {
	std::vector<std::pair<double, double>> p;
	explicit Track(const CircuitDef& def);
	int Size() const { return static_cast<int>(p.size()); }
	int Wrap(int i) const { const int n = Size(); return ((i % n) + n) % n; }
	const std::pair<double, double>& At(int i) const { return p[static_cast<size_t>(Wrap(i))]; }
	double Heading(int i) const;
	double Length() const { return Size() * TrackStep; }
};
struct Racer;
int StreetGear(const Racer& q);
double StreetRevs(const Racer& q); // engine speed for the sound, through five imaginary gears
double TurnTo(double a); // wraps an angle to +/- half a turn

struct Handling { double vmax = 0, acc = 0, lat = 0, nitro = 0; double stop = 1, fill = 0, shot = 1; };
Handling HandlingOf(const Spec& s);

struct Controls { double steer = 0; bool gas = false, brake = false, nos = false; };

struct Racer {
	std::string name, paint; int car = 0; Handling h;
	double x = 0, y = 0, a = 0, v = 0, prog = 0, nos = 0, done = 0, lane = 0, hp = 100, steer = 0;
	int idx = 0, lastHit = -1; bool nosOn = false, wall = false, wrecked = false, cut = false; Dents dent{}; int lost = 0;
};

// Something to show or play: a hit, a wall scrape or a wreck.
struct Crash { int who = 0; double x = 0, y = 0, amount = 0; bool wreck = false, wall = false; };

struct CircuitSim {
	int circuit, tier; CarState* car; Track track; std::array<Racer, Grid> r; // r[0] is you
	double tough = 1; double clock = -3, time = 0, temp = 80, cook = 0; bool blown = false, dry = false; Spec engine; // dry: nitrous ran out, wait for some to come back
	int takedowns = 0; bool over = false;
	std::vector<Crash> crashes; Controls input; bool contact = true;           // contact off is for testing
	bool parts = true; Meet meet; int laps, cuts = 0; std::vector<int> dropped; // dropped: who was just eliminated
	CircuitSim(CarState* c, int i, const Spec& mine);
	void Tick(double dt);
	std::array<int, Grid> Standing() const;
	int Lap() const;
	bool WrongWay() const;
	void Drive(Racer& q, double dt, const Controls& in);
	Controls Think(const Racer& q) const;
private:
	void Collide(); void Heat(double dt); void Hurt(int who, double amount, bool wall, double dx, double dy); // dx, dy point at what was hit
	 void Bump(int a, int b, double nx, double ny);
	double last[Grid][Grid]; double out = 0;
};

constexpr int GrandFirst = 10;                                   // the first of the sponsors' own circuits
extern const char* const ShowNames[3];
int CircuitFee(int i, int cls);
int CircuitPrize(int i, int cls, int place); // place 0 is first
}
