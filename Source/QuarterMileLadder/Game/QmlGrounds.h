#pragma once

#include "QmlIsland.h"

// The big places on the island: the speedway, the airport and Central Park. Distances are in metres.
namespace QML {
// ---- the speedway: two straights along y joined by two banked half circles
constexpr float OvalX = -350, OvalR = 58, OvalL = 62, OvalHalf = 8, OvalGate = 7.5f; // OvalR: to the middle of the track; OvalL: half a straight; OvalGate: half the way in, on the side facing town
struct OvalSpot { float off = 0; V3 out; float bank = 0; };       // off: from the middle of the track, plus is outwards; out: which way that is; bank: how steep
OvalSpot OnOval(float x, float y);
float OvalLift(float off, float bank);                            // how high the banking is there
V3 OvalAt(float along, float off, V3* way = nullptr);             // along: metres round it, anticlockwise from the gate
constexpr float OvalLap = 4 * OvalL + 6.2831853f * OvalR;
bool AtOval(float x, float y, float room);
void AddOval(Mesh& m, std::vector<Blocker>& blocks, std::vector<Xf>& posts);
// ---- the airport
constexpr float AirX0 = 48, AirX1 = 430, AirY0 = -468, AirY1 = -806, RunwayY = -760, RunwayHalf = 19, AirRoad = 192; // AirRoad: the street that carries on to it
bool AtAirport(float x, float y, float room);
constexpr float WestRoad = 90, EastRoad = 282, CrossRoad = -382; // two more streets down to the airport: one from town and one from the end of the drag strip, and the street that joins them
bool OnAirRoad(float x, float y, float room); // on any of the streets between the town and the airport
bool Paved(float x, float y);                                     // tarmac you can drive on there
void AddAirport(Mesh& m, std::vector<Blocker>& blocks, std::vector<Xf>& posts);
MeshPtr MakeAirliner(int livery);
Xf Flight(float time);                                            // where the airliner that comes and goes is
// ---- the park
struct Garden { float x0 = 0, y0 = 0, x1 = 0, y1 = 0; bool Has(float x, float y, float in) const { return x > x0 + in && x < x1 - in && y > y0 + in && y < y1 - in; } };
constexpr Garden ParkLand{-28.5f, 146.5f, 83.5f, 313.5f};
std::vector<V3> ParkGates();
bool OnParkRoad(float x, float y, float room);
void AddPark(Mesh& m, std::vector<Blocker>& blocks, std::vector<Xf>& posts);
}
