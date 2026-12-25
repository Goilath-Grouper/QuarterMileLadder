#pragma once

#include "QmlRules.h"

#include <cmath>
#include <functional>
#include <memory>

// 3D shapes built in code. Units are metres: X runs down the strip, Y is right, Z is up.
namespace QML {
constexpr float Tau = 6.2831853f;

struct V3 {
	float x = 0, y = 0, z = 0;
	V3() = default; V3(float a, float b, float c) : x(a), y(b), z(c) {}
	V3 operator+(const V3& o) const { return V3(x + o.x, y + o.y, z + o.z); }
	V3 operator-(const V3& o) const { return V3(x - o.x, y - o.y, z - o.z); }
	V3 operator*(float f) const { return V3(x * f, y * f, z * f); }
};
inline float Dot(const V3& a, const V3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline V3 Cross(const V3& a, const V3& b) { return V3(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x); }
inline V3 Unit(const V3& a) { const float m = std::sqrt(Dot(a, a)); return m > 1e-9f ? a * (1 / m) : V3(0, 0, 1); }

// A position plus three axes.
struct Xf {
	V3 x = V3(1, 0, 0), y = V3(0, 1, 0), z = V3(0, 0, 1), p;
	V3 Turn(const V3& v) const { return x * v.x + y * v.y + z * v.z; }
	Xf operator*(const Xf& c) const { Xf r; r.x = Turn(c.x); r.y = Turn(c.y); r.z = Turn(c.z); r.p = p + Turn(c.p); return r; }
	static Xf At(const V3& p) { Xf r; r.p = p; return r; }
	static Xf Yaw(float a) { Xf r; r.x = V3(std::cos(a), std::sin(a), 0); r.y = V3(-std::sin(a), std::cos(a), 0); return r; }
	static Xf Pitch(float a) { Xf r; r.x = V3(std::cos(a), 0, std::sin(a)); r.z = V3(-std::sin(a), 0, std::cos(a)); return r; } // nose up
	static Xf Roll(float a) { Xf r; r.y = V3(0, std::cos(a), std::sin(a)); r.z = V3(0, -std::sin(a), std::cos(a)); return r; }
};

// Each surface kind is one Unreal material; the colour comes from the vertices.
enum Surface { Paint, Matte, Metal, Glass, Glow, Road, Smoke, Clear, SatinPaint, FlatPaint, CandyPaint, PearlPaint, FlipPaint, ChromePaint, Flesh, Fabric, Leather, Hair_, Eye, Water, Street, Slabs, Lawn, Sand, Wall, Dome, Billow, SurfaceCount };
inline bool IsPaint(int k) { return k == Paint || (k >= SatinPaint && k <= ChromePaint); }
struct Skin { Surface kind; unsigned char r, g, b, a; };
Skin Make(Surface kind, const std::string& hex, float glow = 0); // glow 0-10

struct Part { std::vector<V3> v, n; std::vector<Skin> c; std::vector<int> t; std::vector<V3> grain; std::vector<V3> shift[4], turn[4]; };
// shift and turn: how each point and its normal move for a full blink, yawn, smile and lift of the brows (see Expression); empty on anything without a face // grain: where each point sits on the material, so its texture follows the shape; may be short or empty

struct Live { std::vector<V3> v[SurfaceCount], n[SurfaceCount]; int stamp = 0; }; // the points of a mesh that bends; stamp goes up with every change

class Mesh {
public:
	Part part[SurfaceCount];
	void Tri(const Skin& s, V3 a, V3 b, V3 c, const V3& outward);
	void Quad(const Skin& s, const V3& a, const V3& b, const V3& c, const V3& d, const V3& outward) { Tri(s, a, b, c, outward); Tri(s, a, c, d, outward); }
	void Box(const Skin& s, const V3& centre, const V3& size, const Xf& turn = Xf());
	void Ball(const Skin& s, const V3& centre, const V3& radius, int rings = 8, int sides = 12);
	void Rod(const Skin& s, const V3& a, const V3& b, float ra, float rb, int sides = 10); // tapered cylinder with ends
	// spin a profile of (radius, offset) points around the Y axis
	void Lathe(const Skin& s, const V3& centre, const std::vector<std::pair<float, float>>& profile, int sides = 32);
	// smooth surface through rows of points; pick chooses the skin of each cell, "middle" is a point inside the shape
	void Sheet(const std::vector<std::vector<V3>>& g, const std::vector<V3>& middle, const std::function<Skin(int, int)>& pick, const std::function<Mesh*(int, int)>& into = nullptr, bool inward = false); // into sends a cell to another mesh, or nowhere
	int Triangles() const { size_t n = 0; for (const Part& p : part) n += p.t.size() / 3; return static_cast<int>(n); }
};
using MeshPtr = std::shared_ptr<Mesh>;
MeshPtr Simplify(const Mesh& m, float cell);                     // a light copy for the distance: points closer than cell are merged

// The panels are modelled in place, shut; each one swings about its hinge.
struct CarModel {
	MeshPtr body, wheel[2][2], flame, inside, door[2], lid, trunk, helm, lever; float length = 0, rear = 0; V3 axle[2][2], hood; float camber[2] = {0, 0}, toe[2] = {0, 0}; // rear, then front, in radians
	static constexpr int Links = 18; MeshPtr cross[2], arm[2], coil[2], shaft[2], brake[2]; float calm = .32f; int hold[2] = {0, 0}; float hubIn[2] = {.6f, .6f}, hubZ = .34f, soft = 1, up = 0; // the suspension, see QmlSuspension.h; up: how far the body has been raised
	V3 doorHinge[2], lidHinge, trunkHinge, hip, wheelAt, knobAt, pipe; float person = 1; bool scissor = false, hatch = false, tonneau = false, autoBox = false; int bike = 0; bool quad = false; float rake = 0, sit = 0; V3 grip, front; // tonneau: a load bed, whose trunk panel is a tailgate // bike: see BikeKind; rake, how far the steering head leans back; grip and front, the right handlebar grip and the axle from there; sit, how the rider leans
};
struct DriverModel { static constexpr float Upper = .3f, Lower = .3f; MeshPtr legs, torso, head, upper[2], lower[2]; }; // left, then right
CarModel MakeCar(const CarState& s);
CarModel MakeBike(const CarState& s);
MeshPtr MakeLite(const CarState& s, bool parked = false);                              // the same car in one light piece, for traffic and car parks
MeshPtr Batter(const CarModel& m, const MeshPtr& clean, const Dents& d); // the same body after the crashes

MeshPtr MakeStrip(int venue = 0, float End = static_cast<float>(Finish)); // End: where the finish line is // 0 city, 1 docks, 2 desert, 3 mountain
MeshPtr MakeBulb(const char* hex, float glow);
MeshPtr MakePuff(); // a card for smoke or dust, drawn by its material
MeshPtr MakeChute();                                                                // trailing towards -x from where it is tied
MeshPtr MakeBurst();                                                                // a backfire, pointing back from 0
MeshPtr MakeConfetti(int i);
MeshPtr MakeRoom();
MeshPtr MakeTurntable();
MeshPtr MakeSky(int phase = 2);
MeshPtr MakePodium();
MeshPtr MakeFlame(int i);
MeshPtr MakeShard(int i, const std::string& paint);
MeshPtr MakeScrape();
MeshPtr MakeSpark(int i);

struct Track;
MeshPtr MakeCity(const Track& t, const char* theme);
MeshPtr MakeGrand(const Track& t, int which);        // the sponsors' circuits
void AddGala(Mesh& m, float End);                    // and what stands along their strip
Xf TrackSpot(const Track& t, int i, float side);      // a place beside the centre line, facing down the road
std::vector<Xf> CityLamps(const Track& t);

constexpr float Lane = 2.6f, StripEnd = static_cast<float>(Finish);
}
