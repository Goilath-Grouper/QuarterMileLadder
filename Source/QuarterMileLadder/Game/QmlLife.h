#pragma once

#include "QmlRules.h"

// Everything in town: food, homes, jobs, people, dealers and the police. The Career functions that use it are in QmlLife.cpp.
namespace QML {
// The character creator's dials. group: 0 face, 1 body, 2 height. Each has 'count' settings; 'stock' is where it starts.
struct TraitDef { const char* n; int group, count, stock; const char *low, *high; };
enum Trait { FaceShape, JawWidth, ChinLength, Cheekbones, NoseSize, NoseWidth, LipSize, EyeSize, EyeSpacing, EyeColour, BrowSize, EarSize, AgeLook, FacialHair, ShoulderWidth, ChestSize, WaistSize, HipWidth, ArmSize, LegSize, HeightTrait, TraitCount };
extern const std::vector<TraitDef> Traits;
extern const char* const EyeNames[4];
extern const char* const BeardNames[11];
std::vector<int> StockBody();
// What the hospital sells. kind: 0 heals, 1 loses weight, 2 opens the editor for one trait group.
struct CareDef { const char *id, *n, *note; int kind, cost, days; double hours; int amount; };
extern const std::vector<CareDef> Care;
struct FoodDef { const char *id, *n; int cost; double food, water, kg; };
struct HomeDef { const char *id, *n; int cost, comfort, lv, room; };
struct FurnDef { const char *id, *n; int cost, comfort; const char* note; };
struct WearDef { const char *slot, *id, *n; int cost; const char* hex; int style; };
struct HairDef { const char *id, *n; int cost; };
struct DyeDef { const char *n, *hex; int cost; };
struct PlaceDef { const char *id, *n; double x, y; const char *hex, *kind, *list; }; // on an 800 by 400 map; list: a page to open, or what is sold
struct GirlDef { const char *id, *n; int age; const char* bar; int need; const char *date, *gift, *line; int skin; const char* hair; int dye; const char *top, *pants, *shoes; bool man = false; int beard = 0; }; // a woman dates the men, a man dates the women
struct DateDef { const char *id, *n; int cost; double hours; int up; bool drive; };
struct GiftDef { const char *id, *n; int cost, up; };
struct WeddingDef { const char *id, *n; int cost, up; };
struct RankDef { const char* n; int pay; double risk; };
struct JobDef { const char *id, *n; bool bad; double hours; int lv, style; bool drive; RankDef rank[5]; };
struct GigDef { const char *id, *n, *note; bool bad; double hours; int lv, style; bool drive; int pay; double risk; };
struct SpotDef { const char *id, *n; int lv, pins, best, worst; double risk, speed; };

extern const std::vector<FoodDef> Foods;
extern const std::vector<HomeDef> Homes;
extern const std::vector<FurnDef> Furns;
extern const std::vector<WearDef> Clothes;
extern const std::vector<HairDef> Hairs;
extern const std::vector<DyeDef> Dyes;
extern const std::vector<PlaceDef> Places;
extern const std::vector<GirlDef> Girls;
extern const std::vector<DateDef> Dates;
extern const std::vector<GiftDef> Gifts;
extern const std::vector<WeddingDef> Weddings;
extern const std::vector<JobDef> Jobs;
extern const std::vector<GigDef> Gigs;
extern const std::vector<SpotDef> Spots;
extern const char* const Skins[5];
extern const char* const Sharks[5];
extern const char* const Rounds[3];
std::vector<std::string> RacerNames();                // everyone the announcer may have to name
extern const double RaceHours[5];
extern const int Promotions[5];
constexpr double TripHours = .5, CircuitHours = 2;
constexpr int StashRoom = 3, ClonerCost = 15000, ClonerLevel = 6, BabyCost = 1500, KidCost = 60, SupportCost = 100, HotCars = 28; // cars from HotCars on are black market only

template <class T> const T* Find(const std::vector<T>& l, const std::string& id) { for (const T& x : l) if (id == x.id) return &x; return nullptr; }
const WearDef* FindWear(const std::string& slot, const std::string& id);
const char* MoodName(double mood);
std::string ClockText(double hour);
int RankOf(int shifts);

// The lock: stop each pin while it is in the green.
struct Lock {
	struct Pin { double x = 0, zone = 0, wide = 0, speed = 0; int way = 1; double drift = 0, lo = 0, hi = 1; }; // drift: later pins creep about
	int spot = 0, car = 0, done = 0, picks = 3; double time = 0; std::vector<Pin> pins; std::string says; int over = 0; // over: 1 open, -1 alarm
	void Tick(double dt); void Set();
};
}
