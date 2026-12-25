#pragma once

#include <cstddef>
#include <cstdint>
#include <map>
#include <string>
#include <vector>

// The announcer's recorded voice: short clips (Content/Voice/Announcer.bin) strung together into a line.
namespace QML {
class VoiceBank {
public:
	bool Load(std::vector<uint8_t> file); // false if it isn't a voice file
	bool Has(const std::string& clip) const { return index.count(clip) > 0; }
	size_t Size() const { return index.size(); }
	// joins the clips with the pauses a speaker would leave; false if any piece is missing
	bool Speak(const std::vector<std::string>& clips, std::vector<float>& out, float& rate) const;
private:
	struct Clip { uint32_t samples = 0, at = 0, bytes = 0; };
	std::map<std::string, Clip> index;
	std::vector<uint8_t> data;
	size_t base = 0;
	uint32_t hz = 16000;
};
}
