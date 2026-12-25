#pragma once

#include "QmlRules.h"

// Everything that changes how a car looks: brands, body kits, finishes, wheels and vinyls.
namespace QML {
struct BrandDef { const char *id, *n, *line, *hex; };
extern const std::vector<BrandDef> Brands;

enum KitSlot { FrontKit, RearKit, HoodKit, SkirtKit, FlareKit, BlowerKit, KitSlots };
struct KitDef { const char *n, *note; double mult; int lv; }; // the first of each list is stock
extern const char* const KitTitles[KitSlots];
extern const std::vector<KitDef> Kits[KitSlots];
extern const std::vector<KitDef> Finishes, RimStyles, Wings, Tints;
struct Film { const char* hex; float block; };                    // block: how much of the light it stops
extern const std::vector<Film> Films;                             // one for each of Tints

constexpr int MostDecals = 10, DecalCost = 150;
struct VinylDef { const char* n; bool number; float wide; }; // number: shows the digits picked for it; wide: how much longer than tall
extern const std::vector<VinylDef> Vinyls;
extern const char* const VinylPlaces[6];         // both sides, left, right, hood, roof, trunk
struct Blob { std::vector<std::pair<float, float>> p; int tone; }; // a convex shape between -1 and 1; tone 0 is the chosen colour, 1 a darker shade, 2 white, 3 black
std::vector<Blob> VinylArt(int art, int number);
}
