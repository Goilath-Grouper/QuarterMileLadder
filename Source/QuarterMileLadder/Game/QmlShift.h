#pragma once

#include <random>
#include <string>
#include <vector>

// The small games behind every career shift. No Unreal code: the menus only draw the marks and pass on the pointer and keys.
namespace QML {
struct ShiftGame { const char *task, *how; int kind; const char *hex, *words; }; // words: see Duty::Start
struct ShiftJob { const char* id; ShiftGame rank[5]; };
extern const std::vector<ShiftJob> ShiftJobs;

struct Duty {
	enum Kind { Stop, Catch, Repeat, Sort, Fill, Drive, Spot, Order, Wipe, Pairs, Count, Kinds };
	enum Chime { Quiet, Nice, Wrong, Tick_ };
	static constexpr float Wide = 1000, Tall = 460;                 // the playing area
	struct Bit { float x = 0, y = 0, w = 0, h = 0, v = 0; int what = 0; bool good = true, done = false; float life = 0; std::string name; };
	struct Mark { enum Type { Box, Round, Words } type = Box; float x = 0, y = 0, w = 0, h = 0; std::string hex, text; float alpha = 1; int size = 16; }; // x and y are the top left corner; words are centred on x, y

	std::string job; int rank = 0; const ShiftGame* game = nullptr; int kind = Stop, over = 0; // over: 1 when the shift is done
	double left = 0, full = 0; int good = 0, bad = 0, goal = 1; Chime chime = Quiet; std::string says;
	bool Start(const std::string& id, int rank_, unsigned seed);
	void Tick(double dt); void Point(float x, float y); void Down(float x, float y); void Up(); // the pointer
	void Lean(float to) { lean = to; } void Hit(bool on); void Choice(int i);                  // the keys: left and right held, the action key, and a step through the choices
	double Score() const;                                                                       // 0 to 1
	void Draw(std::vector<Mark>& out) const;

private:
	std::mt19937 dice; std::vector<std::string> a, b; std::vector<std::vector<std::string>> bins; std::vector<Bit> bits; std::vector<int> code; std::vector<char> grid;
	float px = 500, py = 230, lean = 0, x = 0, way = 1, zone = 0, width = 0, speed = 1, level = 0, wait = 0, road = 0, flash = 0; bool held = false, bright = false; int at = 0, step = 0, lane = 1, pick = -1, last = 0, answer = 0, choices = 3; std::string ask;
	float Luck(float lo, float hi) { return std::uniform_real_distribution<float>(lo, hi)(dice); } int Any(size_t n) { return n ? static_cast<int>(dice() % n) : 0; }
	void Win(const std::string& word = ""); void Miss(const std::string& word = ""); void Next(); void Press(int i); Bit Slot(int i, int n) const; void Finish();
};
}
