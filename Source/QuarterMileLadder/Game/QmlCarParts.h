#pragma once

#include "QmlModels.h"

// Pieces shared by the car, engine and interior builders.
namespace QML {
bool Named(const std::string& text, const char* word);
void Soft(Mesh& m, const Skin& s, const V3& centre, const V3& size, const Xf& turn = Xf(), float square = .35f, int rings = 10, int sides = 18); // square: 0 a box, 1 an egg
void Tube(Mesh& m, const Skin& s, const std::vector<V3>& path, float r, int sides = 8);
void Append(Mesh& to, const Mesh& from, const Xf& at, float scale);

void Letters(Mesh& m, const Skin& s, const std::string& text, const Xf& face, float tall); // a line of block capitals, centred, read from the x side

struct Bay { float x0 = 0, x1 = 0, half = .4f, top = .8f, nose = 0, noseTop = .6f; bool rear = false; }; // room for the engine
V3 AddEngine(Mesh& out, const CarState& s, const Bay& bay);  // returns the top of the engine
void AddBlower(Mesh& out, int style, const V3& at, float engineTop, const Skin& paint); // stands on the engine, out through the bonnet

struct Cockpit { float floor = .24f, dash = 0, back = 0, half = .7f, belt = .9f, roof = 1.3f, scale = 1; V3 hip; bool old = false, race = false, truck = false, bench = false; };
void AddInterior(Mesh& out, const CarState& s, const Cockpit& c);
MeshPtr MakeHelm(const Cockpit& c);
MeshPtr MakeLever(const CarState& s, const Cockpit& c);
}
