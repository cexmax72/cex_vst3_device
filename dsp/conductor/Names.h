// I nomi di note, scale e accordi (UTF-8)
#pragma once
#include "Composer.h"
#include <string>

namespace cexcd {
inline constexpr const char* kNote[12] { "C", "D♭", "D", "E♭", "E", "F", "G♭", "G", "A♭", "A", "B♭", "B" };
inline constexpr const char* kScaleName[kScales] { "Hirajoshi", "Miyako", "Ryukyu", "Maj7", "Iwato", "In Sen", "Yo", "Pelog", "Dorian", "Phrygian", "Lydian", "Mixolydian", "Aeolian", "Harm Minor", "Whole Tone" };
inline const char* chordSuffix(uint32_t mask)      // bit = semitoni sopra la fondamentale
{
	static constexpr struct { uint32_t m; const char* s; } k[] { { 0x81, "5" }, { 0x881, "maj7" }, { 0x481, "7" }, { 0x809, "m(maj7)" }, { 0x409, "m7" }, { 0x811, "maj7" }, { 0x511, "7♯5" }, { 0x515, "9♯5" }, { 0x891, "maj7" }, { 0x4ad, "m11" }, { 0x45, "sus2♭5" }, { 0x61, "sus4♭5" }, { 0x41, "(♭5)" }, { 0x423, "7sus4♭9" }, { 0x189, "m♭6" }, { 0x911, "maj7♯5" }, { 0x211, "6" }, { 0x291, "6" }, { 0x249, "dim7" }, { 0x289, "m6" }, { 0x89, "m" }, { 0x91, "" }, { 0x8d, "m add9" }, { 0x95, " add9" }, { 0x895, "maj9" }, { 0x489, "m7" }, { 0x48d, "m9" }, { 0x491, "7" }, { 0x695, "13" }, { 0x495, "9" }, { 0x411, "7" }, { 0xa1, "sus4" }, { 0x85, "sus2" }, { 0xa3, "sus4♭9" }, { 0x885, "maj7sus2" }, { 0x18d, "m9♭6" }, { 0x49, "dim" }, { 0x449, "m7♭5" }, { 0x111, "aug" }, { 0x8d1, "maj7♯11" }, { 0x48b, "m7♭9" }, { 0x44b, "m7♭5♭9" }, { 0x889, "m(maj7)" }, { 0x421, "7sus4" }, { 0x295, "6/9" }, { 0x215, "6/9" }, { 0x109, "m♭6" }, { 0x4a9, "m11" }, { 0x4a5, "9sus4" }, { 0xa5, "sus2/4" }, { 0x4a1, "7sus4" } };
	for (const auto& e : k) if (e.m == mask) return e.s; return nullptr;
}
inline std::string nameOf(const ChordInfo& c)
{
	static constexpr const char* tag[] { "+", "+", "7", "sus", " 4ths", "5", " clus", " drone" }; uint32_t b = 0; for (int v : c.shape.b) b |= 1u << mod(v - c.shape.r, 12); uint32_t all = b; for (int i = 0; i < c.shown; ++i) all |= 1u << mod(c.shape.x[i] - c.shape.r, 12);
	std::string o = kNote[mod(c.shape.r + c.key, 12)]; const char* full = chordSuffix(all); if (c.type == Drone) o += tag[Drone];
	else if (full) o += full; else { const char* base = c.type > Seventh ? nullptr : chordSuffix(b); if (base) o += base; o += c.type == Seventh && base && std::string(base).find('7') != std::string::npos ? "+" : tag[c.type]; }
	if (c.pedal && mod(c.shape.r, 12)) o += std::string("/") + kNote[c.key]; return o;
}
inline std::string keyName(int key, int scale) { return std::string(kNote[key]) + " " + kScaleName[scale]; }
}
