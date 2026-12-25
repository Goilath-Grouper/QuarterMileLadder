#pragma once

#include <string>
#include <utility>
#include <vector>

// Data tables for cars, engines, parts and tuning. No Unreal code in the Core folder.
namespace QML {
struct CarDef { std::string n, brand, engName, dt; int tier, hp, price, lv; double kg, grip, engL, engKg; std::vector<std::pair<float, float>> body; bool fins, tall; };
struct EngineDef { std::string id, n, group; double l, hp, kg; int lv, price; };
struct NamePair { std::string id, n; };
struct PartDef { std::string id, n, note; int lv; };
struct MatDef { std::string n; double pow, kg, wear, heat, mult; int lv; };
struct FuelDef { std::string n; double pow, low, high, heat, zone, mult; int lv; };
struct DriveDef { std::string id, n, note; double grip, kg, eff, lift, mult; int lv; };
struct Mod { std::string k; double v; };
struct TuneOpt { std::string n; std::vector<Mod> mods; };
struct TuneDef { std::string id, part, title, note; int def; std::vector<TuneOpt> opts; };
struct RevDef { int rpm; double pow, win; };
struct ShiftDef { std::string n; double time, pow; };

extern const std::vector<CarDef> Cars;
extern const std::vector<EngineDef> Engines; std::string NowCalled(const std::string& id); // engine ids changed in 1.3.0
extern const std::vector<NamePair> Groups;
extern const std::vector<PartDef> Parts;
extern const std::vector<std::string> MatKeys, Paints, Rims;
extern const std::vector<std::vector<MatDef>> Mats;
extern const std::vector<FuelDef> Fuels;
extern const std::vector<DriveDef> Drives;
extern const std::vector<TuneDef> Tunes;
extern const std::vector<RevDef> Revs;
extern const std::vector<ShiftDef> Shifts;
extern const std::vector<std::vector<std::string>> Rivals;
}
