// Mixer Levels on a pretend unit: the four level words, the tape's member as the base keeps it, the unit told that
// the tape changed. Walks a start on an older tape, a new tape, knob turns, a copy, a copy of a tape without the
// member, a load, the base saying not now, the disk mode and other firmware.
// c++ -std=gnu++11 -O1 -w -I. -I../../module -o /tmp/mlflow tests/flow_test.cpp && /tmp/mlflow
#include <cstdio>
#include <cstring>
#include <string>
#define ML_HOST_TEST 1
#define static_assert(...) typedef int ml_no_assert_on_the_host  // the card is laid out for the unit's 4-byte words
#include "../mixerlevels.cpp"
#undef static_assert

static int fails;
#define CHECK(c) do { if (!(c)) { std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #c); ++fails; } } while (0)

const Op1fCard op1f_card_mixerlevels = {};

static u32 levels[4];
static u32 made_byte = 1;
static int tells;
static bool bad_code;
static std::string member;      // the loaded tape's member, "" for none
static int not_now;             // answer OP1F_NOT_NOW this many times
static const u32 FULL = 0x7fffffffu, START = 0x5a820000u;

u32 ml_host_word(u32 a) { return levels[(a - LEVELS) / 4]; }
void ml_host_word_set(u32 a, u32 v) { levels[(a - LEVELS) / 4] = v; }
void ml_host_tell(u32 o) { if (o == TAPE_CHANGED) ++tells; }
// The code the pack checks: give back bytes whose CRC is the expected one by computing it the other way round is not
// practical, so the test patches the table's sums to those of the pretend bytes (all 0x5a) unless bad_code.
u32 ml_host_byte(u32 a) { return a == TAPE_CHANGED_MADE ? made_byte : 0x5au; }

extern "C" void op1f_log(int, const char*, int, const char* f, ...) {}
extern "C" int op1f_value_get(const Op1fCard*, unsigned where, unsigned, const char* key, char* out, unsigned room) {
    if (not_now) { --not_now; return OP1F_NOT_NOW; }
    if (where != OP1F_KEEP_TAPE || std::strcmp(key, KEPT)) return OP1F_BAD_NAME;
    if (member.empty()) return OP1F_NO_FILE;
    if (member.size() + 1 > room) return OP1F_TOO_LARGE;
    std::strcpy(out, member.c_str());
    return (int)member.size();
}
extern "C" int op1f_value_set(const Op1fCard*, unsigned where, unsigned, const char* key, const char* text) {
    if (not_now) { --not_now; return OP1F_NOT_NOW; }
    if (where != OP1F_KEEP_TAPE || std::strcmp(key, KEPT)) return OP1F_BAD_NAME;
    member = text ? text : "";
    return 0;
}

static Op1fFrame f;
static void frame(u32 ms_step = 20) { f.ms += ms_step; mixerlevels_frame(&f); }
static void frames(u32 n) { for (u32 i = 0; i < n; ++i) frame(); }
static void set_all(u32 v) { for (int t = 0; t < 4; ++t) levels[t] = v; }
static bool all(u32 v) { for (int t = 0; t < 4; ++t) if (levels[t] != v) return false; return true; }

int main() {
    // fix the table's sums to the pretend bytes
    for (u32 i = 0; i < (u32)CODE_PIECES; ++i) CODE[i].crc = crc32_at(CODE[i].at, CODE[i].bytes);
    f.bytes = 40;

    // format and parse
    { char t[64]; u32 w[4] = {0, 1, START, FULL}, r[4];
      text_of(t, w); CHECK(!std::strcmp(t, "[0,1,1518469120,2147483647]"));
      CHECK(parse_levels(t, r) && r[0] == 0 && r[1] == 1 && r[2] == START && r[3] == FULL);
      CHECK(parse_levels(" [ 5 , 6,7 ,8 ] ", r) && r[3] == 8);
      CHECK(!parse_levels("[1,2,3]", r)); CHECK(!parse_levels("[1,2,3,4,5]", r)); CHECK(!parse_levels("[1,2,3,2147483648]", r));
      CHECK(!parse_levels("[1,2,-3,4]", r)); CHECK(!parse_levels("null", r)); CHECK(!parse_levels("", r));
      CHECK(shown(FULL) == 99 && shown(START) == 70 && shown(0) == 0 && shown(0x40000000u) == 49); }

    // the start on an older tape: full levels, no member. Nothing moves; the member is set and the unit told once.
    set_all(FULL); member = "";
    mixerlevels_changed(OP1F_KEEP_TAPE, 0, OP1F_KEPT_LOADED);
    frame();
    CHECK(all(FULL)); CHECK(member == "[2147483647,2147483647,2147483647,2147483647]"); CHECK(tells == 0);
    frames(30); CHECK(tells == 1);
    frames(30); CHECK(tells == 1);

    // a new tape: the unit sets 99, the base has no member. 70 on all four, told at once.
    set_all(FULL); member = ""; tells = 0;
    mixerlevels_changed(OP1F_KEEP_TAPE, 0, OP1F_KEPT_MADE);
    frame();
    CHECK(all(START)); CHECK(member == "[1518469120,1518469120,1518469120,1518469120]"); CHECK(tells == 1);
    frames(30); CHECK(tells == 1);

    // knob turns: the member follows every frame, the unit told once after they stand still
    tells = 0;
    for (u32 v = 0x5a820000u; v < 0x60000000u; v += 0x01000000u) { levels[2] = v; frame(); }
    CHECK(tells == 0);
    { u32 r[4]; CHECK(parse_levels(member.c_str(), r) && r[2] == levels[2] && r[0] == START); }
    frames(30); CHECK(tells == 1);
    levels[0] = 0x20000000u; levels[1] = 0; levels[3] = FULL; frames(30); CHECK(tells == 2);
    const std::string original = member;

    // a copy (shift and T3): the unit puts 99 back, the base carries the member: the original's levels again
    set_all(FULL); tells = 0;
    mixerlevels_changed(OP1F_KEEP_TAPE, 0, OP1F_KEPT_MADE);
    frame();
    CHECK(levels[0] == 0x20000000u && levels[1] == 0 && levels[3] == FULL && levels[2] != FULL); CHECK(member == original); CHECK(tells == 1);

    // switching to an older tape: its own levels stay; the member set to them
    levels[0] = 0x11110000u; levels[1] = 0x22220000u; levels[2] = 0x33330000u; levels[3] = 0x44440000u; member = ""; tells = 0;
    mixerlevels_changed(OP1F_KEEP_TAPE, 0, OP1F_KEPT_LOADED);
    frames(40);
    CHECK(levels[0] == 0x11110000u && levels[3] == 0x44440000u); CHECK(member == "[286326784,572653568,858980352,1145307136]"); CHECK(tells == 1);

    // switching to a tape whose member holds its levels: nothing set, nothing told
    tells = 0;
    mixerlevels_changed(OP1F_KEEP_TAPE, 0, OP1F_KEPT_LOADED);
    frames(40); CHECK(tells == 0);

    // a tape whose member disagrees with its levels (turned while the pack was away): the levels win
    member = "[1,2,3,4]"; tells = 0;
    mixerlevels_changed(OP1F_KEEP_TAPE, 0, OP1F_KEPT_LOADED);
    frames(40);
    CHECK(levels[0] == 0x11110000u); CHECK(member == "[286326784,572653568,858980352,1145307136]"); CHECK(tells == 1);

    // a copy of a tape saved before the pack: no member: 70
    set_all(FULL); member = ""; tells = 0;
    mixerlevels_changed(OP1F_KEEP_TAPE, 0, OP1F_KEPT_MADE);
    frame(); CHECK(all(START)); CHECK(tells == 1);

    // a member that cannot be read: 70
    set_all(FULL); member = "[1,2]";
    mixerlevels_changed(OP1F_KEEP_TAPE, 0, OP1F_KEPT_MADE);
    frame(); CHECK(all(START));

    // not now: nothing written until the base answers
    set_all(FULL); member = "[5,6,7,8]"; not_now = 2; tells = 0;
    mixerlevels_changed(OP1F_KEEP_TAPE, 0, OP1F_KEPT_MADE);
    frame(); CHECK(all(FULL)); frame(); CHECK(all(FULL));
    frame(); CHECK(levels[0] == 5 && levels[3] == 8); CHECK(tells == 1);

    // a load and a made in one frame: the later counts
    set_all(FULL); member = "";
    mixerlevels_changed(OP1F_KEEP_TAPE, 0, OP1F_KEPT_LOADED);
    mixerlevels_changed(OP1F_KEEP_TAPE, 0, OP1F_KEPT_MADE);
    frame(); CHECK(all(START));

    // the disk mode: waits, then takes it
    set_all(FULL); member = ""; f.disk = 1; tells = 0;
    mixerlevels_changed(OP1F_KEEP_TAPE, 0, OP1F_KEPT_MADE);
    frames(5); CHECK(all(FULL)); CHECK(tells == 0);
    f.disk = 0; frame(); CHECK(all(START)); CHECK(tells == 1);

    // the tape's object not made: the words still set, nothing told
    set_all(FULL); member = ""; made_byte = 0; tells = 0;
    mixerlevels_changed(OP1F_KEEP_TAPE, 0, OP1F_KEPT_MADE);
    frames(40); CHECK(all(START)); CHECK(tells == 0); made_byte = 1;

    // other slots and kinds of news are not the tape's
    set_all(FULL); member = "";
    mixerlevels_changed(OP1F_KEEP_SYNTH, 0, OP1F_KEPT_LOADED);
    mixerlevels_changed(OP1F_KEEP_TAPE, 0, OP1F_KEPT_SAVED);
    frames(3); CHECK(all(FULL));

    // other firmware: nothing at all
    st = decltype(st)(); set_all(FULL); member = ""; tells = 0;
    CODE[1].crc ^= 1u;
    mixerlevels_changed(OP1F_KEEP_TAPE, 0, OP1F_KEPT_MADE);
    frames(40); CHECK(all(FULL)); CHECK(member.empty()); CHECK(tells == 0);

    std::printf(fails ? "%d failure(s)\n" : "all passed\n", fails);
    return fails != 0;
}
