#pragma once

#include "QmlModels.h"

#include <cstdint>

// The sculpted human body: growing a person from baked shapes, bending the skeleton, and tools for cutting cloth to fit.
// Figures stand at the origin facing -x, so their left is +y. Distances are in metres.
namespace QML {
struct BodyFile { int verts; int quads[4]; int bones; int at[33]; }; // quads: skin, body suit, eyelashes, hair cap
extern const BodyFile BodyInfo; extern const std::uint64_t BodyWords[];

enum BodyBone { PelvisBone, ThighL, CalfL, FootL, BallL, ThighR, CalfR, FootR, BallR, Spine1, Spine2, Spine3, ClavicleL, ClavicleR, UpperArmL, LowerArmL, HandL, UpperArmR, LowerArmR, HandR, NeckBone, HeadBone, FirstFinger };
enum BodyMorph { MaleAfrican, MaleAsian, MaleEuropean, MaleHeavy, MaleOld, MaleFace, FemaleAfrican = 8, FemaleAsian, FemaleEuropean, FemaleHeavy, FemaleOld, FemaleFace, Smile = 16, Frown, Blink };

struct Grown { std::vector<V3> v, head, tail; V3 eye[2]; };       // a person at rest, arms held out; bones run head to tail
Grown Grow(int base, const std::vector<std::pair<int, float>>& mix); // base: 0 man, 1 woman, 2 child

// How somebody stands. Index 0 is the left side. Directions are unit-ish vectors in the figure's own frame, angles are radians.
struct Stance {
	float turn = 0, lean = 0, side = 0, twist = 0, nod = 0, look = 0, tip = 0, sink = 0; bool floor = true; // lean: forward; nod: chin down; look: towards the left; floor: put the lowest foot on the ground
	V3 upper[2] = {V3(.03f, .17f, -1), V3(.03f, -.17f, -1)}, lower[2] = {V3(-.2f, .01f, -1), V3(-.2f, -.01f, -1)}, hand[2] = {V3(-.16f, -.1f, -1), V3(-.16f, .1f, -1)}; float grip[2] = {.3f, .3f}, spread = .15f; // spread: how far apart the fingers are held
	V3 palm[2] = {V3(.25f, -1, 0), V3(.25f, 1, 0)}; // which way each palm faces; at rest, the thighs
	V3 thigh[2] = {V3(-.03f, .07f, -1), V3(-.03f, -.07f, -1)}, shin[2] = {V3(.02f, .015f, -1), V3(.02f, -.015f, -1)}; float toes[2] = {.16f, .16f}, heel[2] = {0, 0}; // toes: turned out; heel: lifted
};
std::vector<Xf> Bend(const Grown& g, const Stance& s);            // where each bone carries the points of the resting body

// A piece of surface on the way to becoming a mesh. rest is the matching place on the standard body, so patterns stay put whatever the pose.
struct Cloth {
	std::vector<V3> v, rest, n; std::vector<float> arm, leg; std::vector<int> code; std::vector<Skin> c; std::vector<int> quad, tri; // arm: 0 shoulder, 1 elbow, 2 wrist, 3 fingertip, below zero elsewhere; leg: 0 hip, 1 knee, 2 ankle
	void Finer();                                                 // one step of smooth subdivision
	void Triangles();
	void Cut(const std::function<float(size_t)>& keep);           // trims along the line where keep crosses zero
	void Normals();
	void Sew(Mesh& m) const;
};
std::vector<int> SkinQuads();                                     // the skin, as points of a Grown
std::vector<size_t> BodyPoints();                                 // which points of a Grown make up the skin and the body suit
V3 Weigh(size_t point, const V3& at, const std::vector<Xf>& bones); // where the skeleton carries that point
void BonePull(size_t point, float share, float sum[64]);             // adds the pull of each bone on that point
const Grown& Standard();                                          // the resting body that patterns are drawn on
Cloth TakeBody(int which, const Grown& g, const std::vector<Xf>& bones, int detail, const std::function<float(const V3&, float, float)>& thick = nullptr); // which: as in BodyFile; detail 0 is the light version for crowds
float Bumps(const V3& p);                                         // smooth noise, about -1 to 1
}
