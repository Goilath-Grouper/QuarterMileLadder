#pragma once

#include "QmlCircuit.h"
#include "QmlGrounds.h"
#include "QmlIsland.h"
#include "QmlScenes.h"

#include <random>

// The town you can drive around: streets, shops, traffic and people on foot. Distances are in metres.
namespace QML {
struct Rect { float x0 = 0, y0 = 0, x1 = 0, y1 = 0; bool Has(float x, float y, float r) const { return x > x0 - r && x < x1 + r && y > y0 - r && y < y1 + r; } };
struct Stop { std::string id; V3 door, park; float yaw = 0; };    // a shop: its front, and the kerb outside with the way traffic runs there
constexpr float StreetHalf = 6.5f, Pavement = 4;

struct World {
	std::vector<float> rows, cols;                                // where the streets run: rows along y at this x, columns along x at this y
	std::vector<Rect> solid; std::vector<Stop> stops; std::vector<Xf> posts;
	static constexpr int Tiles = 6, Pieces = Tiles * Tiles + 3; static constexpr float LittleSize = 1.05f; std::vector<MeshPtr> tiles, details; std::vector<Rect> detailAt; // the town, cut into Tiles x Tiles squares; then the speedway, the airport and the park
	World();
	const Stop* At(const std::string& id) const { for (const Stop& s : stops) if (s.id == id) return &s; return nullptr; }
	std::vector<Loop> loops;                                      // where the streets end: a turning circle round a palm
	bool LoopAt(int row, int col, int dr, int dc) const;          // whether the street out of this crossing, away from town, ends in one
	std::vector<Dock> docks;                                      // 0 west, 1 east, each with a ferry waiting
	bool OnStreet(float x, float y) const;
	float Floor(float x, float y) const;                          // how high the ground is: kerbs and the banking
	bool Open(float x, float y) const;                            // dry land, a pier or a ferry's deck
};
const World& TheWorld();

struct Mover { V3 p; float yaw = 0, v = 0, rolled = 0; int row = 0, col = 0, dr = 0, dc = 0, nr = 0, nc = 0; float s = 0; bool turning = false; float hp = 100, dead = 0, spin = 0; V3 kick; bool cop = false, chasing = false, hitByYou = false; float stuck = 0, back = 0; bool loop = false; bool ringer = false; float lane = 0; };  // traffic: which crossing it left, which way it goes, and what comes next
struct Walker { V3 p; float yaw = 0, v = 1.3f, dodge = 0, side = 0; bool along = false; float line = 0, lo = 0, hi = 0; int way = 1; };

struct Roam {
	static constexpr int Civil = 14, Cops = 4, Ringers = 4, Traffic = Civil + Cops + Ringers, People = 24; // Ringers: racers who never leave the speedway
	struct Knock { V3 at; float hard = 0; bool you = false, wreck = false; };
	V3 pos; float yaw = 0, v = 0, steer = 0, nos = 0, rolled = 0; bool nosOn = false; Handling h; std::vector<Mover> cars; std::vector<Walker> walkers; float bump = 0; std::string target;
	float tough = 1; float hp = 100, wrecked = 0, busted = 0, calm = 0; int wanted = 0, wrecks = 0; bool jailed = false, parts = true; Dents dent{}; int lost = 0; std::vector<Knock> knocks; std::vector<std::string> news; // wrecked: seconds since your car died; busted: how long they have had you boxed in, 1 is caught; calm: seconds out of sight
	struct Pass { int stage = 0; float t = 0, still = 0, react = 0; bool red = false, half = false; } strip; float stripBest = 0; float chute = 0; struct Lap { int part = 0; float t = 0; bool on = false, half = false; } lap; float ovalBest = 0; // chute: how much parachute is out
	 // a run on the island's drag strip. stage: 0 nobody, 1 staged, 2 green, 3 running, 4 finished
	Roam(const Spec& mine, const std::string& from, unsigned seed);
	void Tick(float dt, const Controls& in);
	const Stop* Near() const;                                     // the shop you are stopped outside, if any
	double Revs() const; int Gear() const;
	int sailTo = -1, sailFrom = -1; float sailed = 0, atSea[2] = {0, 0}; bool Sailing() const { return sailTo >= 0; } int Berth() const; // atSea: how far each ferry is from its dock; sailFrom is -1 when you come over from the mainland
	bool Aboard() const { return !Sailing() && Berth() >= 0; } void Board(int to); void Land(int at); void Skip(); // Aboard: stopped on a ferry's deck
private:
	void Dragway(float dt); void Speedway(float dt); void Circle(Mover& m, float dt); void Bump(const V3& out, float deep, const V3& f, float speed); void Voyage(float dt); void Drive(Mover& m, float dt); void Next(Mover& m); void Chase(Mover& m, float dt); void Hurt(float hard, const V3& from, bool wall); void Ram(Mover& m, float hard, const V3& push, bool you); void Heat(int by, const char* why); void Law(float dt); void Rejoin(Mover& m); std::mt19937 rng; float reported = 0;
};
constexpr int CopKind = 8;
MeshPtr MakeTraffic(int kind, bool crushed = false);             // 0-7: cars, taxi, van, pickup, bus; 8 police
MeshPtr LoadedFerry();                                           // a ferry with cars parked down its sides
V3 RoofOf(int kind);                                             // the middle of the roof, for the light bar
int TrafficKind(int i);                                          // which of those the town's car number i is
}
