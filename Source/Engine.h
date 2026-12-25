#pragma once
#include <array>
#include <cstdint>
#include <string>

namespace engine {
// Grados 0-6. M(x) sube la tercera (V mayor en tonalidad menor).
constexpr int M(int d) { return d | 0x80; }
// [género][0=mayor, 1=menor][opción][acorde]
const int table[7][2][2][4] = {
 {{{0,4,5,3},{5,3,0,4}}, {{0,5,2,6},{0,3,5,4}}},          // Reguetón
 {{{0,3,5,4},{3,4,5,0}}, {{0,3,6,2},{0,6,3,4}}},          // Afrobeats
 {{{0,3,4,3},{0,5,3,4}}, {{0,6,5,6},{0,3,0,6}}},          // Dancehall
 {{{0,4,4,0},{0,3,4,0}}, {{0,M(4),M(4),0},{0,3,M(4),0}}}, // Merengue
 {{{0,3,4,3},{1,4,0,5}}, {{0,3,M(4),3},{0,6,5,M(4)}}},    // Salsa
 {{{1,4,0,5},{3,2,1,0}}, {{0,3,6,2},{5,4,0,0}}},          // Hip Hop
 {{{5,3,0,4},{0,2,3,3}}, {{0,5,6,0},{0,0,5,4}}}           // Rap
};

inline uint32_t pack(int genre, bool minor, int option) {
    uint32_t p = 0;
    for (int i = 0; i < 4; ++i) p |= (uint32_t) table[genre][minor ? 1 : 0][option][i] << (8 * i);
    return p;
}

// Devuelve bajo + tríada como notas MIDI
inline std::array<int, 4> notes(uint32_t prog, int chord, int key, bool minor) {
    static const int maj[7] = {0,2,4,5,7,9,11}, min[7] = {0,2,3,5,7,8,10};
    const int* s = minor ? min : maj;
    const int byte = (prog >> (8 * chord)) & 0xff, d = byte & 0x7f;
    auto tone = [&](int step) { return 60 + key + s[step % 7] + 12 * (step / 7); };
    const int root = tone(d);
    return { root - 24, root, tone(d + 2) + ((byte & 0x80) ? 1 : 0), tone(d + 4) };
}

inline std::string name(const std::array<int, 4>& n) {
    static const char* names[12] = {"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};
    const int third = n[2] - n[1], fifth = n[3] - n[1];
    return std::string(names[n[1] % 12]) + (third == 4 ? "" : fifth == 6 ? "dim" : "m");
}
}
