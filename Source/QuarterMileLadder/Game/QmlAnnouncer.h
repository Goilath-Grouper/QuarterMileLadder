#pragma once

#include "QmlRules.h"

#include <deque>
#include <random>
#include <string>
#include <vector>

// The man in the tower: decides what the loudspeakers at the strip say, and when.
namespace QML {
struct Announcer {
	struct Line { std::string text; bool cut = false; std::vector<std::string> clips; }; // cut: talk over whatever is playing; clips: the recorded pieces, in order
	std::string now; float left = 0;                              // the words on screen, and how long they stay
	std::vector<Line> spoken;                                     // new lines for the voice, emptied by whoever speaks them
	Announcer();
	std::string driver; // the player's name, shown in the captions; the recorded voice can't say it
	void Hush();                                                  // stop talking
	void Follow(const RaceSim* race, float intro, bool done, float dt); // call every frame; null when nobody is at the strip
	static Line Introduce(const CarState& c, const Spec& s, const std::string& name, bool you, int pick);
	static std::vector<std::string> Script();                     // every piece he can say, for recording
	static int Ads(); static std::string Ad(int i);
private:
	void Say(const std::string& text, bool cut = false); void Put(Line line, bool cut = false); void Read(); void Result(const RaceSim& R); int Pick(int n) { return static_cast<int>(rng() % static_cast<unsigned>(n)); }
	std::deque<Line> queue; std::vector<int> deck; std::mt19937 rng; int seen = 0, races = 0; bool half = false, lead = false, burnt = false;
};
}
