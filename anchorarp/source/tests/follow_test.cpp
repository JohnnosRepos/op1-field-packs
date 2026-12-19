// follow.h's readout for the page: the section and the chord's name from a link.
// c++ -std=gnu++11 -O2 -Wall -Werror -I. -o /tmp/follow_test tests/follow_test.cpp && /tmp/follow_test
#include <cstdio>
#include <cstring>
#include "../follow.h"
using namespace aa;
static int fails;
#define CHECK(c) do { if (!(c)) { std::printf("FAIL %d %s\n", __LINE__, #c); ++fails; } } while (0)
static SwLink L;
int main() {
    std::memset(&L, 0, sizeof L); L.bytes = sizeof L; L.version = 2; L.ready = 1;
    L.n = 3;
    L.chord[0] = {0, 45, 3, {57, 60, 64, 0}, {0, 0}};          // A minor
    L.chord[1] = {384, 43, 4, {55, 59, 62, 65}, {0, 0}};       // G7
    L.chord[2] = {768, 41, 4, {57, 60, 64, 65}, {0, 0}};       // Fmaj7 (A C E F)
    L.n_sec = 2; L.sec[0].at = 0; std::strcpy(L.sec[0].name, "verse"); L.sec[1].at = 768; std::strcpy(L.sec[1].name, "chorus");
    char s[8], c[12];
    CHECK(song_section(L, 10, s) && !std::strcmp(s, "verse"));
    CHECK(song_section(L, 800, s) && !std::strcmp(s, "chorus"));
    CHECK(song_chord_name(L, 10, c, sizeof c) && !std::strcmp(c, "Am"));
    CHECK(song_chord_name(L, 400, c, sizeof c) && !std::strcmp(c, "G7"));
    CHECK(song_chord_name(L, 900, c, sizeof c) && !std::strcmp(c, "Fmaj7"));
    L.bytes = SW_LINK_V1_BYTES; CHECK(!song_section(L, 10, s));   // a version 1 writer: no sections, the chord still named
    CHECK(song_chord_name(L, 10, c, sizeof c));
    L.ready = 0; CHECK(!song_chord_name(L, 10, c, sizeof c));
    std::printf(fails ? "FAILED\n" : "all good\n");
    return fails;
}
