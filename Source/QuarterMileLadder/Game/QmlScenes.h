#pragma once

#include "QmlLife.h"
#include "QmlModels.h"

// People you can meet and the places behind them.
namespace QML {
struct Look { int skin = 1; std::string hair = "crop", hairHex = "#3a2718", top = "tee", topHex = "#22b8cc", pantsHex = "#2c3550", shoesHex = "#dddddd", hat = "none", hatHex = "#2f7bff"; bool fem = false, sad = false; float wide = 1, tall = 1; int pose = 0; std::string pants = "jeans", shoes = "sneaks"; float age = 0; int face = 0; bool glad = false, masked = false, mean = false; std::vector<int> body; }; // body: the creator's dials (Traits); empty for everyone else // pose: 0 easy, 1 arms folded, 2 waving, 3 trophy overhead, 4 working; age: 0 young to 1 old, -1 a child; face: which of the face shapes; masked: no head showing
Look LookOf(const LifeState& p); Look LookOf(const GirlDef& g, double mood);
MeshPtr MakeFigure(const Look& l);
float EyeHeight(const Look& l); // how high this person's eyes sit, for the close-up camera

enum class Set { Showroom, Dealer, Shop, UsedLot, Alley, Home, Wardrobe, Jail, Town, Date, Mood, JobOffice, Cartel, Meet, Bookie, Under, Arena, Hospital, Gala };
MeshPtr MakeSet(Set s, const LifeState& p, const std::string& with = "");  // built around the origin; the camera looks along +x
MeshPtr MakeRain();

// The moving things on the town map. kind: 0 car, 1 police car (red), 2 police car (blue), 3 walker, 4 blimp,
// 5 helicopter, 6 its rotor, 7 bird, 8 fountain spray, 9 "you are here" marker. All face +x.
MeshPtr MakeTownMover(int kind, int colour = 0);
constexpr float TownScale = .06f;            // map units to metres
// the island on the map: its roads stop short of the beach, and a pier carries on from the middle one at each end
constexpr float MapMid = .8f, MapRing = 1.25f, MapStrip = 19.4f, MapWest = -24.6f, MapEast = 25.2f, MapNear = -18, MapFar = 15.6f, MapPier = 31.5f;
inline V3 MapShore(float a) { // with a point on one side for the speedway and new ground to the south for the airport
	const float cs = std::cos(a), sn = std::sin(a), c = std::abs(cs) / 22.8f, s = std::abs(sn) / 28.6f; float r = std::pow(std::pow(c, 5.f) + std::pow(s, 5.f), -.2f);
	if (cs < 0) { const float far_ = std::pow(std::pow(-cs / 34.6f, 4.f) + std::pow(std::abs(sn) / 18.5f, 4.f), -.25f), h = std::max(0.f, 3 - std::abs(far_ - r)); r = std::max(far_, r) + h * h / 12; }
	if (sn < 0) { const float deg = std::atan2(sn, cs) * 57.29578f; const float in = std::min(std::max(0.f, std::min(1.f, (deg + 92.5f) / 4.5f)), std::max(0.f, std::min(1.f, (-24 - deg) / 18))); if (in > 0) r += std::max(0.f, std::pow(std::pow(-sn / 47.5f, 9.f) + std::pow(std::max(0.f, cs) / 33.f, 9.f), -1.f / 9) - r) * in * in * (3 - 2 * in); }
	r += .35f * std::sin(a * 9 + 1) + .2f * std::sin(a * 17); return V3(cs * r, sn * r, 0);
}
inline float MapInside(const V3& p) { const float x = p.x - MapMid; const V3 s = MapShore(std::atan2(p.y, x)); return std::sqrt(Dot(s, s)) - std::sqrt(x * x + p.y * p.y); }
inline V3 TownSpot(const PlaceDef& p) { return V3(static_cast<float>(200 - p.y) * TownScale * 1.35f, static_cast<float>(p.x - 400) * TownScale, 0); }
}
