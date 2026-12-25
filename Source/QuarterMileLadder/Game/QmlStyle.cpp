#include "QmlStyle.h"

#include <algorithm>
#include <cmath>

namespace QML {
const std::vector<BrandDef> Brands = {
	{"original", "Novaro", "Modern sports cars with sharp manners.", "#22e5ff"},
	{"ridgewell", "Ridgewell", "Weekend cruisers and long-bed trucks.", "#ffb020"},
	{"harlan", "Harlan", "Ponies, pickups and a big-block temper.", "#4d8dff"},
	{"brackmoor", "Brackmoor", "Loud, wide and not sorry about it.", "#ff5468"},
	{"bikes", "Bikes and Quads", "Three motorcycles and two four wheelers.", "#3dff9a"}};
const char* const KitTitles[KitSlots] = {"Front bumper", "Rear bumper", "Hood", "Side skirts", "Fenders", "Blower"};
const std::vector<KitDef> Kits[KitSlots] = {
	{{"Stock", "", 0, 1}, {"Street splitter", "A low lip across the chin", .8, 2}, {"Race front", "Deep splitter with canards on the corners", 2, 5}, {"Bull bar", "Steel hoops and a skid plate", 1.2, 2}, {"Intercooler front", "Cut open to show the cooler", 2.4, 6}},
	{{"Stock", "", 0, 1}, {"Street diffuser", "Three fins under the tail", .8, 2}, {"Race diffuser", "Tall fins that reach out behind", 2, 5}, {"Quad pipes", "Four fat tips", 1.4, 3}, {"Tube bumper", "Bare tubes, drag strip style", 1.6, 4}},
	{{"Stock", "", 0, 1}, {"Cowl induction", "A long raised center", 1, 2}, {"Twin scoops", "Two open nostrils", 1, 2}, {"Ram air scoop", "One big mouth facing the wind", 1.5, 4}, {"Vented race hood", "Louvres to let the heat out", 2, 5}, {"Carbon hood", "Bare black weave with vents", 2.6, 7}},
	{{"Stock", "", 0, 1}, {"Street skirts", "A clean lower edge", .8, 2}, {"Race skirts", "Flat blades with end fins", 1.6, 5}, {"Side pipes", "Chrome exhausts along the sills", 1.8, 4}},
	{{"Stock", "", 0, 1}, {"Street flares", "Rolled lips over the tires", 1.4, 3}, {"Bolt-on widebody", "Big riveted arches", 3, 6}},
	{{"Under the hood", "Hidden away", 0, 1}, {"Polished blower", "Ribbed case with twin carb hats", 2, 3}, {"Bug catcher", "Tall blower with a big scoop on top", 3.2, 5}, {"Outlaw stack", "Bigger still, with eight velocity stacks", 4.5, 8}}};
const std::vector<KitDef> Finishes = {{"Gloss", "Deep lacquer", 0, 1}, {"Satin", "A soft, low sheen", .5, 2}, {"Flat", "No shine at all", .5, 2}, {"Candy", "Dark, wet and metallic", 1, 4}, {"Pearl", "Pale glow along the edges", 1.2, 5}, {"Color shift", "Changes color as you walk around it", 2, 7}, {"Chrome", "A mirror on wheels", 3, 9}};
const std::vector<KitDef> RimStyles = {{"Stock", "", 0, 1}, {"Multi-spoke", "", 0, 1}, {"Split spoke", "", 0, 1}, {"Deep dish", "", 0, 1}, {"Star", "", 0, 1}, {"Turbofan", "", 0, 1}, {"Fine mesh", "", .8, 2}, {"Steelie", "", .3, 1}, {"Wire wheel", "", .8, 3}, {"Three spoke", "", .8, 3}, {"Concave ten", "", 1.2, 5}, {"Swirl blade", "", 1.4, 6}, {"Drag star", "", 1.4, 6}, {"Solid disc", "", 1.6, 7}};
const std::vector<KitDef> Tints = {{"Factory glass", "Barely any color", 0, 1}, {"Light smoke, 50%", "Half the light gets in", .15, 1}, {"Street tint, 35%", "The classic look", .25, 1}, {"Dark tint, 20%", "Hard to see who is driving", .4, 2}, {"Limo black, 5%", "Nobody sees in", .6, 3}, {"Blue ice", "A cold blue film", .8, 4}, {"Ruby", "Red glass all round", .8, 4}, {"Gold mirror", "Throws the sun straight back", 1.2, 6}, {"Purple haze", "Deep violet film", 1, 5}};
const std::vector<Film> Films = {{"#0d151d", .3f}, {"#0b0f14", .5f}, {"#090c10", .65f}, {"#07090c", .8f}, {"#040506", .95f}, {"#0f4a7a", .62f}, {"#6a0d18", .66f}, {"#b08a3a", .78f}, {"#3a1466", .68f}};
const std::vector<KitDef> Wings = {{"None", "", 0, 1}, {"Lip", "", 0, 1}, {"Big wing", "", 0, 1}, {"Ducktail", "", 0, 1}, {"GT wing", "", 0, 1}, {"Twin deck", "", 0, 1}, {"Neon blade", "", 0, 1}};
const char* const VinylPlaces[6] = {"Both sides", "Left side", "Right side", "Hood", "Roof", "Trunk"};
const std::vector<VinylDef> Vinyls = {{"Flames", false, 2.0f}, {"Lightning", false, 1.1f}, {"Race number", true, 1.0f}, {"Checkers", false, 2.2f}, {"Rocker stripe", false, 5.0f}, {"Hockey stripe", false, 4.6f}, {"Twin stripes", false, 5.0f}, {"Scallops", false, 2.2f}, {"Tribal", false, 2.0f}, {"Star", false, 1.0f}, {"Skull", false, 1.0f}, {"Shark mouth", false, 1.5f}, {"Chevrons", false, 1.6f}, {"Paint splat", false, 1.0f}, {"Crown", false, 1.0f}, {"Spade", false, 1.0f}, {"Heart", false, 1.0f}, {"Target", false, 1.0f}, {"Dot fade", false, 2.0f}, {"Wings", false, 1.7f}, {"Claw marks", false, 1.1f}, {"Barbed wire", false, 4.0f}, {"Compass", false, 1.0f}, {"Sunrise", false, 1.3f}};

namespace {
constexpr float Turn = 6.2831853f;
struct Sketch {
	std::vector<Blob> l;
	void Poly(std::vector<std::pair<float, float>> p, int tone = 0) { l.push_back({std::move(p), tone}); }
	void Bar(float x0, float y0, float x1, float y1, float w0, float w1, int tone = 0) { const float dx = x1 - x0, dy = y1 - y0, m = std::max(1e-4f, std::sqrt(dx * dx + dy * dy)), px = -dy / m / 2, py = dx / m / 2; Poly({{x0 + px * w0, y0 + py * w0}, {x0 - px * w0, y0 - py * w0}, {x1 - px * w1, y1 - py * w1}, {x1 + px * w1, y1 + py * w1}}, tone); }
	void Disc(float x, float y, float r, int tone = 0, float tall = 1) { std::vector<std::pair<float, float>> p; for (int i = 0; i < 22; i++) { const float a = Turn * static_cast<float>(i) / 22; p.push_back({x + std::cos(a) * r, y + std::sin(a) * r * tall}); } Poly(p, tone); }
	void Path(const std::vector<std::pair<float, float>>& p, float w0, float w1, int tone = 0) { // a curved stroke that tapers
		const int n = static_cast<int>(p.size()) - 1, cuts = 5; const auto at = [&](float u) { const int k = std::min(n - 1, static_cast<int>(u)); const float t = u - static_cast<float>(k); const auto& a = p[static_cast<size_t>(std::max(0, k - 1))]; const auto& b = p[static_cast<size_t>(k)]; const auto& c = p[static_cast<size_t>(k + 1)]; const auto& d = p[static_cast<size_t>(std::min(n, k + 2))]; const auto f = [&](float q, float r, float s, float v) { return .5f * (2 * r + (s - q) * t + (2 * q - 5 * r + 4 * s - v) * t * t + (3 * r - q - 3 * s + v) * t * t * t); }; return std::make_pair(f(a.first, b.first, c.first, d.first), f(a.second, b.second, c.second, d.second)); };
		const auto side = [&](int i, float s) { const float u = static_cast<float>(i) / cuts, w = (w0 + (w1 - w0) * u / static_cast<float>(n)) / 2; const auto a = at(std::max(0.f, u - .05f)), b = at(std::min(static_cast<float>(n), u + .05f)), c = at(u); const float dx = b.first - a.first, dy = b.second - a.second, m = std::max(1e-4f, std::sqrt(dx * dx + dy * dy)); return std::make_pair(c.first - dy / m * w * s, c.second + dx / m * w * s); };
		for (int i = 0; i < n * cuts; i++) Poly({side(i, 1), side(i, -1), side(i + 1, -1), side(i + 1, 1)}, tone);
	}
	void Star(float x, float y, float r, float in, int points, int tone, float turn = Turn / 4) { for (int i = 0; i < points; i++) { const float a = turn + Turn * static_cast<float>(i) / static_cast<float>(points), h = Turn / static_cast<float>(points) / 2; Poly({{x, y}, {x + std::cos(a - h) * in, y + std::sin(a - h) * in}, {x + std::cos(a) * r, y + std::sin(a) * r}, {x + std::cos(a + h) * in, y + std::sin(a + h) * in}}, tone); } }
	void Digit(int d, float x, float y, float w, float h, float t, int tone) { // heavy block digits
		const bool on[10][7] = {{1, 1, 1, 0, 1, 1, 1}, {0, 0, 1, 0, 0, 1, 0}, {1, 0, 1, 1, 1, 0, 1}, {1, 0, 1, 1, 0, 1, 1}, {0, 1, 1, 1, 0, 1, 0}, {1, 1, 0, 1, 0, 1, 1}, {1, 1, 0, 1, 1, 1, 1}, {1, 0, 1, 0, 0, 1, 0}, {1, 1, 1, 1, 1, 1, 1}, {1, 1, 1, 1, 0, 1, 1}}; const bool* s = on[d]; const float left = x - w / 2, r = x + w / 2, b = y - h / 2, u = y + h / 2, slant = .12f; const auto Box = [&](float x0, float y0, float x1, float y1) { Poly({{x0 + y0 * slant, y0}, {x1 + y0 * slant, y0}, {x1 + y1 * slant, y1}, {x0 + y1 * slant, y1}}, tone); };
		if (s[0]) Box(left, u - t, r, u); if (s[3]) Box(left, y - t / 2, r, y + t / 2); if (s[6]) Box(left, b, r, b + t); if (s[1]) Box(left, y, left + t, u); if (s[2]) Box(r - t, y, r, u); if (s[4]) Box(left, b, left + t, y); if (s[5]) Box(r - t, b, r, y); }
};
}
// drawn facing right; the left side of the car gets a mirror image so everything points forward
std::vector<Blob> VinylArt(int art, int number) {
	Sketch s; const auto F = [](int i) { return static_cast<float>(i); };
	switch (art) {
	case 0: for (int k = 0; k < 2; k++) { const float w = k ? .55f : 1; for (int i = 0; i < 5; i++) { const float y = -.62f + .31f * F(i), len = i % 2 ? 1.f : .62f; s.Path({{1, y}, {.55f, y + .06f}, {.1f, y - .07f}, {-.4f * len, y + .1f}, {-.95f * len, y + .03f}}, .34f * w, .01f, k ? 2 : 0); } if (!k) s.Poly({{.62f, -.78f}, {1, -.8f}, {1, .8f}, {.62f, .76f}}, 0); } break;
	case 1: s.Poly({{-.1f, 1}, {.45f, 1}, {.12f, .18f}, {-.38f, .02f}}); s.Poly({{-.38f, .02f}, {.12f, .18f}, {.5f, .22f}, {.38f, .12f}, {-.36f, -.06f}}, 0); s.Poly({{.5f, .22f}, {.02f, .02f}, {-.36f, -1}}); s.Poly({{.02f, .86f}, {.24f, .86f}, {.02f, .3f}, {-.16f, .22f}}, 2); break;
	case 2: { s.Disc(0, 0, 1, 2); s.Disc(0, 0, .9f, 0); s.Disc(0, 0, .82f, 2); const int n = std::max(0, std::min(99, number)); if (n < 10) s.Digit(n, 0, 0, .56f, 1.05f, .19f, 3); else { s.Digit(n / 10, -.34f, 0, .5f, .92f, .17f, 3); s.Digit(n % 10, .34f, 0, .5f, .92f, .17f, 3); } break; }
	case 3: for (int i = 0; i < 12; i++) for (int j = 0; j < 4; j++) { const float cut = 1 - F(i) / 14; if ((i + j) % 2 == 0) { const float x = 1 - F(i + 1) / 6, y = -.33f + F(j) / 6, h = 1 / 6.f, g = (1 - cut) * h * .45f; s.Poly({{x + g, y + g}, {x + h - g, y + g}, {x + h - g, y + h - g}, {x + g, y + h - g}}, 0); } } break;
	case 4: s.Poly({{-1, -.1f}, {1, -.1f}, {1, .02f}, {-1, .02f}}); s.Poly({{-1, .05f}, {1, .05f}, {1, .09f}, {-1, .09f}}); break;
	case 5: s.Poly({{1, -.02f}, {1, .1f}, {-.55f, .16f}, {-.55f, -.02f}}); s.Poly({{-.55f, -.02f}, {-.55f, .16f}, {-.78f, .5f}, {-1, .5f}}); s.Poly({{1, -.1f}, {1, -.06f}, {-.52f, -.07f}, {-.56f, -.11f}}, 2); break;
	case 6: for (float y : {-.34f, .1f}) s.Poly({{-1, y}, {1, y}, {1, y + .24f}, {-1, y + .24f}}); break;
	case 7: for (int i = 0; i < 4; i++) { const float y = -.6f + .4f * F(i), l = 1 - .22f * std::abs(F(i) - 1.5f); s.Poly({{1, y - .19f}, {1, y + .19f}, {.2f, y + .13f}, {-l, y}, {.2f, y - .13f}}); s.Poly({{1, y - .13f}, {1, y + .13f}, {.24f, y + .08f}, {-l * .8f, y}, {.24f, y - .08f}}, 1); } break;
	case 8: s.Path({{1, .1f}, {.4f, .3f}, {-.1f, 0}, {-.5f, -.2f}, {-1, .1f}}, .3f, .01f); s.Path({{.6f, .24f}, {.3f, -.2f}, {-.1f, -.45f}, {-.6f, -.5f}}, .24f, .01f); s.Path({{.2f, .2f}, {-.05f, .5f}, {-.4f, .55f}, {-.8f, .4f}}, .2f, .01f); s.Path({{-.2f, -.05f}, {-.4f, .15f}, {-.65f, .2f}}, .14f, .01f); s.Path({{.75f, .2f}, {.85f, -.2f}, {.6f, -.45f}}, .16f, .01f); break;
	case 9: s.Star(0, 0, 1, .4f, 5, 0); s.Star(0, 0, .72f, .29f, 5, 2); break;
	case 10: s.Disc(0, .22f, .74f, 0, .92f); s.Poly({{-.42f, -.3f}, {.42f, -.3f}, {.36f, -.85f}, {-.36f, -.85f}}); for (float f : {-1.f, 1.f}) { s.Disc(f * .3f, .12f, .21f, 3, 1.05f); s.Disc(f * .3f, .12f, .06f, 2); } s.Poly({{-.1f, -.22f}, {.1f, -.22f}, {0, .02f}}, 3); for (int i = -2; i <= 2; i++) s.Bar(F(i) * .14f, -.42f, F(i) * .14f, -.8f, .035f, .035f, 3); break;
	case 11: s.Path({{-1, .1f}, {-.3f, -.28f}, {.4f, -.22f}, {1, .2f}}, .06f, .7f, 3); for (int i = 0; i < 8; i++) { const float x = -.6f + .2f * F(i), k = .1f + .045f * F(i), y = -.24f + .3f * (x > .2f ? (x - .2f) * .7f : 0); s.Poly({{x, y + k}, {x + .17f, y + k + .02f}, {x + .09f, y - .02f}}, 2); s.Poly({{x + .08f, y - k * .95f}, {x + .25f, y - k * .95f}, {x + .15f, y - .04f}}, 2); } s.Disc(.55f, .72f, .16f, 0); s.Disc(.58f, .72f, .07f, 3); break;
	case 12: for (int i = 0; i < 4; i++) { const float x = .9f - .5f * F(i); for (float f : {-1.f, 1.f}) s.Poly({{x, 0}, {x - .22f, 0}, {x - .62f, f * .6f}, {x - .4f, f * .6f}}, i % 2 ? 1 : 0); } break;
	case 13: { s.Disc(0, 0, .5f); const float r[11] = {.95f, .6f, .8f, .55f, 1, .62f, .85f, .58f, .9f, .66f, .74f}; for (int i = 0; i < 11; i++) { const float a = Turn * F(i) / 11, c = std::cos(a), q = std::sin(a); s.Bar(c * .4f, q * .4f, c * r[i], q * r[i], .24f, .07f); s.Disc(c * r[i], q * r[i], .05f + .025f * F(i % 3)); if (i % 3 == 0) s.Disc(c * (r[i] + .1f), q * (r[i] + .1f) * .9f, .03f); } break; }
	case 14: s.Poly({{-.8f, -.6f}, {.8f, -.6f}, {.8f, -.32f}, {-.8f, -.32f}}); for (int i = 0; i < 5; i++) { const float x = -.8f + .4f * F(i), h = i == 2 ? .8f : i % 2 ? .4f : .55f; s.Poly({{std::max(-.8f, x - .22f), -.34f}, {std::min(.8f, x + .22f), -.34f}, {x * 1.1f, h}}); s.Disc(x * 1.1f, h, .09f, 2); } for (int i = -1; i <= 1; i++) s.Disc(F(i) * .45f, -.46f, .08f, 2); break;
	case 15: s.Poly({{0, 1}, {-.8f, -.1f}, {.8f, -.1f}}); for (float f : {-1.f, 1.f}) s.Disc(f * .42f, -.18f, .42f); s.Poly({{-.1f, -.2f}, {.1f, -.2f}, {.36f, -.95f}, {-.36f, -.95f}}); break;
	case 16: for (float f : {-1.f, 1.f}) s.Disc(f * .42f, .32f, .47f); s.Poly({{-.84f, .12f}, {.84f, .12f}, {0, -.95f}}); s.Disc(-.45f, .5f, .13f, 2); break;
	case 17: for (int i = 0; i < 5; i++) s.Disc(0, 0, 1 - .2f * F(i), i % 2 ? 2 : 0); break;
	case 18: for (int i = 0; i < 11; i++) for (int j = 0; j < 5; j++) { const float r = .095f * (1 - F(i) / 12); s.Disc(1 - .19f * F(i) - (j % 2 ? .095f : 0), -.36f + .18f * F(j), r); } break;
	case 19: for (float f : {-1.f, 1.f}) for (int i = 0; i < 5; i++) { const float y = .38f - .17f * F(i), l = 1 - .16f * F(i); s.Path({{f * .12f, y - .1f}, {f * .5f * l, y + .12f}, {f * l, y + .06f}}, .17f, .03f, i % 2); } s.Disc(0, .02f, .24f); s.Star(0, .02f, .18f, .08f, 5, 2); break;
	case 20: for (int i = 0; i < 4; i++) { const float x = -.6f + .4f * F(i); s.Path({{x + .35f, .9f - .12f * std::abs(F(i) - 1.5f)}, {x + .1f, .2f}, {x - .1f, -.35f}, {x - .4f, -.9f + .1f * F(i % 2)}}, .04f, .03f); s.Path({{x + .22f, .55f}, {x + .02f, .02f}, {x - .22f, -.5f}}, .17f, .06f); } break;
	case 21: s.Path({{-1, 0}, {-.6f, .06f}, {-.2f, -.06f}, {.2f, .06f}, {.6f, -.06f}, {1, 0}}, .035f, .035f); s.Path({{-1, .02f}, {-.6f, -.06f}, {-.2f, .06f}, {.2f, -.06f}, {.6f, .06f}, {1, -.02f}}, .035f, .035f, 1); for (int i = 0; i < 6; i++) { const float x = -.84f + .34f * F(i); s.Bar(x - .1f, -.13f, x + .1f, .13f, .01f, .035f); s.Bar(x + .1f, -.13f, x - .1f, .13f, .01f, .035f); s.Disc(x, 0, .045f); } break;
	case 22: s.Star(0, 0, .62f, .16f, 4, 1, Turn / 8); s.Star(0, 0, 1, .2f, 4, 0); s.Disc(0, 0, .1f, 2); break;
	default: s.Disc(0, -.2f, .42f); s.Poly({{-1, -.62f}, {1, -.62f}, {1, -.5f}, {-1, -.5f}}); for (int i = 0; i < 9; i++) { const float a = Turn / 2 * (F(i) + .5f) / 9, c = std::cos(a), q = std::sin(a); s.Bar(c * .52f, -.2f + q * .52f, c * 1.05f, -.2f + q * 1.05f, .07f, .19f, i % 2); } break;
	}
	return s.l;
}
}
