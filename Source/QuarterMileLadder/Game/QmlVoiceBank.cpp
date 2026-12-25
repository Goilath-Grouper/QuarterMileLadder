#include "QmlVoiceBank.h"

#include <algorithm>
#include <cstring>

namespace QML {
namespace {
const int AdpcmIndexStep[16] = {-1, -1, -1, -1, 2, 4, 6, 8, -1, -1, -1, -1, 2, 4, 6, 8};
const int AdpcmStepSize[89] = {7, 8, 9, 10, 11, 12, 13, 14, 16, 17, 19, 21, 23, 25, 28, 31, 34, 37, 41, 45, 50, 55, 60, 66, 73, 80, 88, 97, 107, 118, 130, 143, 157, 173, 190, 209, 230, 253, 279, 307, 337, 371, 408, 449, 494, 544, 598, 658, 724, 796, 876, 963, 1060, 1166, 1282, 1411, 1552, 1707, 1878, 2066, 2272, 2499, 2749, 3024, 3327, 3660, 4026, 4428, 4871, 5358, 5894, 6484, 7132, 7845, 8630, 9493, 10442, 11487, 12635, 13899, 15289, 16818, 18500, 20350, 22385, 24623, 27086, 29794, 32767};
uint32_t ReadWord(const std::vector<uint8_t>& f, size_t at) { return static_cast<uint32_t>(f[at]) | static_cast<uint32_t>(f[at + 1]) << 8 | static_cast<uint32_t>(f[at + 2]) << 16 | static_cast<uint32_t>(f[at + 3]) << 24; }
}
bool VoiceBank::Load(std::vector<uint8_t> file) {
	index.clear(); data.clear(); base = 0;
	if (file.size() < 12 || std::memcmp(file.data(), "QMLV", 4) != 0) return false;
	hz = ReadWord(file, 4);
	const uint32_t count = ReadWord(file, 8);
	size_t at = 12;
	for (uint32_t i = 0; i < count; i++) {
		if (at + 2 > file.size()) { index.clear(); return false; }
		const size_t len = static_cast<size_t>(file[at]) | static_cast<size_t>(file[at + 1]) << 8;
		at += 2;
		if (at + len + 12 > file.size()) { index.clear(); return false; }
		const std::string key(reinterpret_cast<const char*>(file.data() + at), len);
		at += len;
		index[key] = {ReadWord(file, at), ReadWord(file, at + 4), ReadWord(file, at + 8)};
		at += 12;
	}
	base = at; data = std::move(file);
	return hz > 0 && !index.empty();
}
bool VoiceBank::Speak(const std::vector<std::string>& clips, std::vector<float>& out, float& rate) const {
	out.clear(); rate = static_cast<float>(hz);
	if (clips.empty()) return false;
	for (const std::string& key : clips) {
		const auto found = index.find(key);
		if (found == index.end()) { out.clear(); return false; }
		const Clip& c = found->second;
		if (base + c.at + c.bytes > data.size() || c.samples > c.bytes * 2) { out.clear(); return false; }
		int value = 0, step = 0;
		for (uint32_t i = 0; i < c.samples; i++) {
			const uint8_t byte = data[base + c.at + i / 2];
			const int code = i % 2 ? byte & 15 : byte >> 4, size = AdpcmStepSize[step];
			int move = size >> 3;
			if (code & 4) move += size;
			if (code & 2) move += size >> 1;
			if (code & 1) move += size >> 2;
			value = std::max(-32768, std::min(32767, code & 8 ? value - move : value + move));
			step = std::max(0, std::min(88, step + AdpcmIndexStep[code]));
			out.push_back(static_cast<float>(value) / 32768.f);
		}
		const char last = key.empty() ? ' ' : key.back();
		const float pause = last == '.' ? .34f : last == '!' ? .4f : .16f; // time for a breath
		out.insert(out.end(), static_cast<size_t>(pause * static_cast<float>(hz)), 0.f);
	}
	return true;
}
}
