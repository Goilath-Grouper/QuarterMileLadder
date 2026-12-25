#pragma once

#include "QmlModels.h"

#include <vector>

// Everything round the town: the beach, the sea, the two docks and the ferries. Distances are in metres.
namespace QML {
constexpr float FerryHalf = 26, FerryGap = 4, PierHalf = 10, DeckHalf = 6.2f; // half a ferry's length, the gap its ramp covers, and how far from the middle you can drive
constexpr float IslandX = 32, IslandY = 4;                        // the middle of the island
constexpr float LoopOut = 43, LoopRoad = 13, LoopIsle = 5.2f, LoopLane = 9.2f; // a street's end: how far out its loop is, the loop's outer edge, the palm island in it, and where cars drive
constexpr float DragX = 282, DragStart = -208, DragFinish = DragStart + 402.336f, DragFrom = -256.5f, DragTo = 326.5f, DragHalf = 6.5f; // the island's own drag strip, run towards +y
float ShoreAt(float angle);                                       // from the middle of the island to the water that way
float Inland(float x, float y);                                   // metres of land between here and the water; below 0 is sea
struct Dock { std::string name; float x = 0, out = 1, street = 0, shore = 0, end = 0; V3 Berth() const { return V3(x, end + out * (FerryGap + FerryHalf), 0); } }; // out: +1 or -1, which way along y the sea is; end: the last of the pier
std::vector<Dock> TheDocks(float x, float west, float east);      // x: the street they carry on from; west and east: where it leaves town
struct Blocker { V3 at, size; };                                    // something you can't drive through
struct Loop { V3 at, out; };                                      // out: away from town
void AddLoop(Mesh& m, const Loop& l, std::vector<Blocker>& blocks, std::vector<Xf>& posts);
void AddDragway(Mesh& m, std::vector<Blocker>& blocks, std::vector<Xf>& posts);
MeshPtr MakeTreeBulb(int i);                                      // the start lights: 0-2 amber, 3 green, 4 red
V3 TreeBulb(int i, int side);                                     // and where they hang
void AddIsland(Mesh& m, const std::vector<Dock>& docks, const std::vector<Loop>& loops, std::vector<Blocker>& blocks, std::vector<Xf>& posts);
void AddShore(Mesh& m, float x0, float x1, float end);            // beside the race strip: promenade, beach and sea on its +y side, and past its far end
MeshPtr MakeSea();
MeshPtr MakeSurf();                                               // the line of foam on the beach
MeshPtr MakeFerry();                                              // x points out to sea, the deck is at 0
MeshPtr MakeRamp();                                               // hinged at 0, lies towards -x
MeshPtr MakeWake();
MeshPtr MakeSailboat(int i);
MeshPtr MakeGull(int pose);                                       // 0-2: wings up, level, down
extern const float FerryCars[4][2];                               // where the parked cars stand on deck
}
