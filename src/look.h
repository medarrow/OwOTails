// A tail's look: the code it is shared as, and the fur texture made from it. No client code in here.
//
// Code: "T1:" + hex digits: shape 1, pattern 1, three colours of 6, then length, thickness, height, depth, tilt and
// floppiness of 2 each (00-FF across the ranges in kRange), and what it does when sitting or lying down, 1: 0 nothing,
// 1 curls around the right side, 2 the left; then when it shows, 1: 0 always, 1 in combat, 2 never (only the ears). 37 characters; without the
// last one it always shows. Two more, 39, if the bushiness is not the usual 80. One more, 40, if it wags other than now and
// then: 1 often, 2 only when somebody uses an emote, 3 never. Six more, 46, with ears: shape 1 (0 none), markings 1 (+4: the character's
// own ears are hidden), size 2, spread 2. Eight more, 54, if the ears were moved: height, position (back to front), turn and tilt, 2 each.
// With a collar there are always 83 or more: its style 1, bell 1, tag 1, the colours of band, bell and tag 6 each, then height, width,
// size of what hangs on it and how freely that swings, 2 each. After that the words on the plate, 2 a letter, 0A for a new line; none: the wearer's name.
// A cone (collar 4) is written as a plain collar with a bit of the cowbells, see kConeBit: versions before 0.9.0 would refuse the whole code.
// Right before the words, only if not both 0: 80 + font * 8 + finish. The size of the collar is with the sounds: see kSizeKind.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "auto_table.h"

namespace look {

struct Shape { const char* file; float radius, tuft; };
// tuft: how much of the way from the middle to the edge of a collar is its standing out (0: no collars)
constexpr Shape kShapes[] = {{"BigCat", .088f, .21f}, {"Cat", .042f, .25f}, {"Fox", .115f, .35f}, {"Wolf", .09f, .37f}, {"Curl", .08f, .33f},
                             {"Squirrel", .125f, .30f}, {"Rat", .026f, 0}, {"Lizard", .088f, 0}, {"Bunny", .078f, .20f}, {"Deer", .048f, .30f}, {"Scorpion", .09f, 0}, {"Worgen", .076f, .34f}, {"Bone", .056f, 0}, {"Zombie", .067f, .37f}};
// Ears: where on the head (degrees from the top), which way they point, and how far they open sideways.
struct Ear { const char* file; float place, point, yaw; };
constexpr Ear kEars[] = {{"", 0, 0, 0}, {"Cat", 38, 24, 18}, {"Fox", 34, 20, 15}, {"Wolf", 38, 27, 20}, {"Bunny", 20, 8, 12}, {"Mouse", 46, 38, 8}, {"Floppy", 50, 42, 35}, {"Deer", 55, 62, 30}, {"SnowLeopard", 48, 36, 14}, {"Mishi", 48, 36, 14}};
constexpr int kMishiEar = 9;     // has cuffs, whose colours are at the bottom of its texture
constexpr int kEarCount = sizeof kEars / sizeof *kEars, kMarks = 5;
constexpr int kRests = 3;
// How each shape wags: beats per second, degrees to each side, how much of it only the tip does.
constexpr double kWag[][3] = {{.9, 26, .8}, {1.2, 26, .8}, {2.2, 28, .4}, {2.6, 30, .3}, {2.8, 22, .3}, {2.4, 12, .7}, {1.2, 24, .7}, {.8, 22, .6}, {5, 14, 0}, {4.5, 20, 0}, {.5, 12, .8}, {2.2, 26, .5}, {1.6, 22, .5}, {1.1, 20, .4}};

// Shapes and patterns made for one character. Nobody else can wear them.
inline bool allowed(int shape, int pattern, const char* name) { return (shape != 10 && pattern != 8) || (name && !strcmp(name, "Notivy")); }
// Does this model have tufts of fur that can stand out? All furry low-poly ones, and of the smooth ones only the worgen's and the zombie's.
inline bool tufted(int shape, bool hd) { return kShapes[shape].tuft > 0 && (!hd || shape == 11 || shape == 13); }
inline bool bare(int shape) { return shape == 6 || shape == 7 || shape == 12; }   // rat, lizard, bone: skin instead of fur
constexpr int kShapeCount = sizeof kShapes / sizeof *kShapes, kPatterns = 11;
constexpr float kRange[6][2] = {{.5f, 1.6f}, {.5f, 1.6f}, {-.2f, .2f}, {-.15f, .15f}, {-45, 45}, {0, 1}};

// The sounds to choose from. The ones with the same name are variations of one sound. The game's own are played from the player's own game files; a
// name without a folder is one in this DLL. Codes hold one bit for each place in these lists: only ever add at the end, 24 at most.
// by: who recorded it (freesound.org); empty for the game's, "-" for generated ones.
struct Voice { const char *name, *file, *by; };
constexpr int kKinds = 8, kVoiceCount = 24;
constexpr const char* kKindNames[kKinds] = {"purr", "meow", "bark", "pant", "howl", "cat", "sleigh", "cow"};      // the last three are bells
constexpr Voice kVoices[kKinds][kVoiceCount] = {
  {{"Buddha purr", "purr_buddha", "Department64"}, {"Cat purr", "purr_cat", "Richard1052"}, {"Quiet cat", "Creature\\Cat\\CatStepA.wav", ""}, {"Quiet cat", "Creature\\Cat\\CatStepB.wav", ""}, {"Quiet cat", "Creature\\Cat\\CatStepC.wav", ""}, {"Tiger", "Creature\\Tiger\\mTigerStand2A.wav", ""}, {"Tiger", "Creature\\Tiger\\mTigerWoundA.wav", ""}, {"Generated", "made_purr1", "-"}, {"Generated", "made_purr2", "-"}},
  {{"Begging meow", "meow_begging", "Lukey1028"}, {"Cat meow", "meow_cat", "Countrygirls13"}, {"Short meow", "meow_short", "skymary"}, {"Cat", "Creature\\Cat\\CatAggro.wav", ""}, {"Cat", "Creature\\Cat\\CatDeath.wav", ""}, {"Quiet cat", "Creature\\Cat\\CatStepA.wav", ""}, {"Quiet cat", "Creature\\Cat\\CatStepB.wav", ""}, {"Quiet cat", "Creature\\Cat\\CatStepC.wav", ""}, {"Tiger", "Creature\\Tiger\\mTigerAggroA.wav", ""}, {"Tiger", "Creature\\Tiger\\mTigerAttackA.wav", ""}, {"Generated", "made_meow1", "-"}, {"Generated", "made_meow2", "-"}},
  {{"Single bark", "bark_single", "kwahmah_02"}, {"Short bark", "bark_short", "qubodup"}, {"Bark and growl", "bark_growl1", "abhisheky948"}, {"Bark and growl", "bark_growl2", "abhisheky948"}, {"Wolf", "Creature\\Wolf\\mWolfAttack1.wav", ""}, {"Wolf", "Creature\\Wolf\\mWolfAttack2.wav", ""}, {"Wolf", "Creature\\Wolf\\mWolfAttack3.wav", ""}, {"Wolf", "Creature\\Wolf\\mWolfAttack4.wav", ""}, {"Wolf", "Creature\\Wolf\\mWolfAttack6.wav", ""}, {"Hyena", "Creature\\Hyena\\HyenaAttackA.wav", ""}, {"Dark hound", "Creature\\DarkHound\\mDarkHoundAttackB.wav", ""}, {"Felhound", "Creature\\FelHound\\FelHoundAttackC.wav", ""}, {"Worgen", "Creature\\Worgen\\mWorgenAttackA.wav", ""}, {"Generated", "made_bark1", "-"}, {"Generated", "made_bark2", "-"}},
  {{"Rapid panting", "pant_dog1", "aisselles"}, {"Rapid panting", "pant_dog2", "aisselles"}, {"Rapid panting", "pant_dog3", "aisselles"}, {"Rapid panting", "pant_dog4", "aisselles"}, {"Wolf", "Creature\\Wolf\\mWolfFidget2a.wav", ""}, {"Wolf", "Creature\\Wolf\\mWolfFidget2b.wav", ""}, {"Wolf", "Creature\\Wolf\\mWolfFidget2c.wav", ""}, {"Dark hound", "Creature\\DarkHound\\mDarkHoundStandA.wav", ""}, {"Felhound", "Creature\\FelHound\\FelHoundPreAggroA.wav", ""}, {"Worgen", "Creature\\Worgen\\mWorgenFidget2a.wav", ""}, {"Generated", "made_pant1", "-"}, {"Generated", "made_pant2", "-"}},
  {{"Lobo aullando", "howl_lobo", "JoseAgudelo"}, {"Wolf", "howl_wolf", "genel"}, {"Howling wolves", "howl_wolves", "Kingcornz"}, {"Dog howl", "howl_dog", "schots"}, {"Dog howl, long", "howl_dog2", "CT.QM_5"}, {"Single howl", "howl_single", "Jace"}, {"Wolf howl", "Creature\\Wolf\\WolfStandVar4b.wav", ""}, {"Wolf howl", "Creature\\Wolf\\WolfStandVar4.wav", ""}, {"Wolf, alert", "Creature\\Wolf\\mWolfPreAggro1.wav", ""}, {"Furious howl", "Spells\\FuriousHowl1.wav", ""}, {"Furious howl", "Spells\\FuriousHowl2.wav", ""}, {"Furious howl", "Spells\\FuriousHowl3.wav", ""}, {"Ghost wolf", "Creature\\Wolf_Ghost\\GhostWolfPreAggro1.wav", ""}, {"Spirit wolf", "Spells\\SpiritWolf.wav", ""}, {"Dark hound", "Creature\\DarkHound\\mDarkHoundAggroA.wav", ""}, {"Worgen", "Creature\\Worgen\\mWorgenFidget3a.wav", ""}, {"Generated", "made_howl1", "-"}, {"Generated", "made_howl2", "-"}},
  {{"Collar bell shakes", "cat_shake1", "loganzsound"}, {"Collar bell shakes", "cat_shake2", "loganzsound"}, {"Collar bell shakes", "cat_shake3", "loganzsound"}, {"Collar with bell", "cat_collar1", "EerieLime"}, {"Collar with bell", "cat_collar2", "EerieLime"}, {"Tiny bell", "cat_tiny1", "Reitanna"}, {"Tiny bell", "cat_tiny2", "Reitanna"}, {"Pet toy", "cat_toy1", "Abir19"}, {"Pet toy", "cat_toy2", "Abir19"}, {"Generated", "made_cat1", "-"}, {"Generated", "made_cat2", "-"}, {"Generated", "made_cat3", "-"}},
  {{"Sleigh bells hit", "sleigh_hit", "Selector"}, {"Generated", "made_sleigh1", "-"}, {"Generated", "made_sleigh2", "-"}, {"Generated", "made_sleigh3", "-"}},
  {{"Cow and goat bell", "cow_goat1", "fmiramar_"}, {"Cow and goat bell", "cow_goat2", "fmiramar_"}, {"Cow and goat bell", "cow_goat3", "fmiramar_"}, {"Cow and goat bell", "cow_goat4", "fmiramar_"}, {"Sheep bells", "cow_sheep1", "aerror"}, {"Sheep bells", "cow_sheep2", "aerror"}, {"Sheep bells", "cow_sheep3", "aerror"}, {"Mountain pasture", "cow_alps1", "nawerwohl02"}, {"Mountain pasture", "cow_alps2", "nawerwohl02"}, {"Generated", "made_cow1", "-"}, {"Generated", "made_cow2", "-"}, {"Generated", "made_cow3", "-"}}};
constexpr int kSoundCode = 1 + kKinds * 6;
constexpr int kSizeKind = 6;     // the top 8 of its 24 bits are the size of the collar, 0 as it fits: so there can be only 16 of these sounds. Versions before 0.6.3 ignore them.
constexpr uint32_t kBeastBit = 0x8000;   // of the sleigh bells too: the tail also on druid forms. So there can be only 15 of them
constexpr uint32_t kConeBit = 0x8000;    // of the cowbells: the collar is a cone of shame. So there can be only 15 of them as well
constexpr int kWeightKind = 7;   // the same place in the cowbells: how heavy the tail is, 0 as usual
// Ears with colours of their own: three of 16 bits (5 red, 6 green, 5 blue, as fine as the textures are) in the top 8 bits of purr, meow, bark, pant and cat, and in
// bits 7-14 of the sleigh bells. All 0: the ears have the tail's colours, so three times black is kept as almost black. Versions before 0.7.0 ignore them.
static_assert(!kVoices[0][16].name && !kVoices[1][16].name && !kVoices[2][16].name && !kVoices[3][16].name && !kVoices[5][16].name && !kVoices[kSizeKind][7].name && !kVoices[kWeightKind][15].name, "a sound where something else is kept");
constexpr uint32_t kStandard[kKinds] = {0x3, 0x7, 0xF, 0x7, 0x3F, 0x1FF, 0x1, 0x1FF};      // the recordings, but not the panting as it came, with its noise
inline uint32_t known(int kind) { uint32_t m = 0; for (int i = 0; i < kVoiceCount; ++i) if (kVoices[kind][i].name) m |= 1u << i; return m; }
// Everybody's client has to choose the same one, without telling each other: who makes the sound, its kind, the half minute (by the computers' clocks: GetGameTime flips its minute up to a minute late, differently at each login)
// and how many of them they made in it are the same everywhere. In one half minute it goes through the ticked ones in a mixed order, so none comes
// twice in a row. -1: none ticked.
inline int choose(uint32_t ticked, uint64_t who, int kind, uint32_t halfMinute, int nth) {
  int on[kVoiceCount], n = 0; for (int i = 0; i < kVoiceCount; ++i) if (ticked >> i & 1) on[n++] = i;
  if (n < 2) return n ? on[0] : -1;
  uint64_t h = who * 0x9E3779B97F4A7C15ull ^ (uint64_t(halfMinute) << 8 | (uint32_t)kind) * 0xC2B2AE3D27D4EB4Full; h ^= h >> 31; h *= 0xBF58476D1CE4E5B9ull; h ^= h >> 29; h *= 0x94D049BB133111EBull; h ^= h >> 32;
  for (int i = n - 1; i > 0; --i) { h ^= h << 13; h ^= h >> 7; h ^= h << 17; std::swap(on[i], on[(h >> 16) % (i + 1)]); }
  return on[nth % n];
}
struct Look {
  int shape = 0, pattern = 4;
  uint32_t colour[3] = {0xCEC8BE, 0xEEEBE4, 0x343032};   // main, second, markings
  int ear = 0, mark = 0, earSize = 128, earSpread = 128, earMove[4] = {128, 128, 128, 128}; // earMove: height, position, turn, tilt; ear: 0 none; mark: 0 plain, 1 tipped, 2 edged, 3 spotted, 4 fur inside
  bool earOwn = false; uint32_t earColour[3] = {};       // the ears' own colours, not the tail's
  int collar = 0, bell = 0, tag = 0, neck[5] = {128, 128, 128, 128, 128};      // collar: 0 none, 1 plain, 2 studs, 3 spikes, 4 the cone of shame; bell: a round one that sounds like 1 cat bell, 2 sleigh bells, 3 cow bell, 4 not at all, or a cowbell with 5-8 the same sounds; tag: 1 plate, 2 round, 3 heart, 4 bone; neck: height, width, size of bell and tag, swing, size of the whole collar
  uint32_t neckColour[3] = {0x514756, 0xEAD84A, 0xB7B3B3}; std::string words; int font = 0, ink = 0, voice = 0;      // voice: 0 as the tail and ears, 1 cat, 2 dog, 3 none
  uint32_t sounds[kKinds];                              // which of kVoices, one bit each
  Look() { for (int i = 0; i < kKinds; ++i) sounds[i] = kStandard[i]; }
  //     // font: see letters() in OwOTails.cpp; ink: 0 engraved, 1 raised, 2 black, 3 white, 4 gold, 5 colour of the band, 6 of the bell, 7 rainbow
  bool bare = false;                                     // without the character's own ears
  int weight = 128;                                      // 0 rises, 64 weightless, 128 as usual, 255 heavy: see gravity()
  bool beast = false;                                    // also on druid forms, in place of their own
  int rest = 1, when = 0, bushy = 128, wag = 0;          // bushy: 0 no tufts, 1-255 flat to wide open, 128 as drawn
  float v[6] = {1, 1, 0, 0, 0, .5f};                     // length, thickness, height, depth (yards), tilt (degrees), floppiness
};

inline uint32_t fine(uint32_t c) { return ((c >> 16) * 31 + 127) / 255 << 11 | ((c >> 8 & 255) * 63 + 127) / 255 << 5 | ((c & 255) * 31 + 127) / 255; }      // 24 bits to 16, and back
inline uint32_t wide(uint32_t v) { uint32_t r = v >> 11 & 31, g = v >> 5 & 63, b = v & 31; return (r << 3 | r >> 2) << 16 | (g << 2 | g >> 4) << 8 | (b << 3 | b >> 2); }
inline void fineEars(const Look& l, uint32_t (&e)[3]) { for (int i = 0; i < 3; ++i) e[i] = l.earOwn && l.ear ? fine(l.earColour[i]) : 0; if (l.earOwn && l.ear && !(e[0] | e[1] | e[2])) e[2] = 1; }
inline void wideEars(const uint32_t (&e)[3], Look& l) { l.earOwn = e[0] | e[1] | e[2]; for (int i = 0; i < 3; ++i) l.earColour[i] = l.earOwn ? wide(e[i]) : 0; }
inline uint32_t earColour(const Look& l, int i) { return (l.earOwn ? l.earColour : l.colour)[i]; }
constexpr int kWords = 24, kCollars = 4, kCone = 4, kTags = 5;      // kCollars: those that have a digit
inline bool parse(const char* s, Look& o) {
  size_t n = s ? strlen(s) : 0; int around = 128; bool cone = false; Look l; auto hex = [](char c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1; };
  if (n >= 36 + kSoundCode && s[n - kSoundCode] == 'S') {      // chosen sounds, at the very end: 6 digits for each kind
    uint32_t all[kKinds] = {};
    for (int k = 0; k < kKinds; ++k) { uint32_t m = 0; for (int i = 0; i < 6; ++i) { int v = hex(s[n - kSoundCode + 1 + k * 6 + i]); if (v < 0) return false; m = m << 4 | v; } all[k] = m; l.sounds[k] = m & known(k); if (k == kSizeKind) around = (m >> 16) + 128 & 255, l.beast = m & kBeastBit; if (k == kWeightKind) l.weight = (m >> 16) + 128 & 255, cone = m & kConeBit; }      // sounds from a newer version are left out
    const uint32_t e[3] = {all[0] >> 16 << 8 | all[1] >> 16, all[2] >> 16 << 8 | all[3] >> 16, all[5] >> 16 << 8 | (all[kSizeKind] >> 7 & 255)}; wideEars(e, l);
    n -= kSoundCode;
  }
  if ((n != 36 && n != 37 && n != 39 && n != 40 && n != 46 && n != 54 && (n < 83 || n > 85 + 2 * kWords || n % 2 == 0)) || strncmp(s, "T1:", 3)) return false;
  uint8_t d[82 + 2 * kWords] = {};
  for (int i = 0; i < (int)n - 3; ++i) {
    char c = s[3 + i];
    if (c >= '0' && c <= '9') d[i] = c - '0'; else if (c >= 'A' && c <= 'F') d[i] = c - 'A' + 10; else if (c >= 'a' && c <= 'f') d[i] = c - 'a' + 10; else return false;
  }
  l.shape = d[0]; l.pattern = d[1];
  if (l.shape >= kShapeCount || l.pattern >= kPatterns || (l.rest = d[32]) >= kRests || (l.when = d[33]) > 2) return false;
  for (int c = 0; c < 3; ++c) { l.colour[c] = 0; for (int i = 0; i < 6; ++i) l.colour[c] = l.colour[c] << 4 | d[2 + c * 6 + i]; }
  for (int i = 0; i < 6; ++i) l.v[i] = kRange[i][0] + (kRange[i][1] - kRange[i][0]) * (d[20 + i * 2] * 16 + d[21 + i * 2]) / 255;
  if (n >= 39) l.bushy = d[34] * 16 + d[35];
  l.wag = d[36] & 3; l.voice = d[36] >> 2;      // the voice shares a digit with the wagging
  if (n >= 46) {
    if ((l.ear = d[37]) >= kEarCount || (d[38] > 8 && d[38] != 12)) return false;
    l.mark = d[38] & 8 ? 4 : d[38] & 3;
    l.bare = d[38] & 4;
    l.earSize = d[39] * 16 + d[40]; l.earSpread = d[41] * 16 + d[42];
    if (n >= 54) for (int i = 0; i < 4; ++i) l.earMove[i] = d[43 + i * 2] * 16 + d[44 + i * 2];
  }
  if (n >= 83) {
    if ((l.collar = d[51]) >= kCollars || !l.collar || (l.bell = d[52]) > 8 || (l.tag = d[53]) >= kTags) return false;
    for (int c = 0; c < 3; ++c) { l.neckColour[c] = 0; for (int i = 0; i < 6; ++i) l.neckColour[c] = l.neckColour[c] << 4 | d[54 + c * 6 + i]; }
    for (int i = 0; i < 4; ++i) l.neck[i] = d[72 + i * 2] * 16 + d[73 + i * 2];
    for (int i = 80; i < (int)n - 3; i += 2) { int c = d[i] * 16 + d[i + 1]; if (i == 80 && c >= 128 && c < 192) { l.font = c >> 3 & 7; l.ink = c & 7; continue; } if (c != 10 && (c < 32 || c > 126)) return false; l.words += (char)c; }
    if (l.words.size() > kWords) return false;
    l.neck[4] = around; if (cone) l.collar = kCone;
  }
  o = l; return true;
}
// The sounds a character can make. What somebody's emote makes them say: /purr and /bark; a /pat makes a cat purr and a dog pant.
enum Sound { kSilent, kPurr, kMeow, kBark, kPant, kHowl };
inline int voiceOf(const Look* l) {      // 1 cat, 2 dog, 3 quiet, 0 neither
  if (!l || l->voice) return l ? l->voice : 0;
  for (int cat : {0, 1}) if (l->shape == cat) return 1;
  for (int dog : {2, 3, 4, 11}) if (l->shape == dog) return 2;
  return l->ear == 1 || l->ear == 8 || l->ear == kMishiEar ? 1 : l->ear == 2 || l->ear == 3 || l->ear == 6 ? 2 : 0;
}
inline Sound says(int emote, bool mine, const Look* l) {
  int v = voiceOf(l); if (v == 3) return kSilent;
  if (mine) return emote == 123 ? kPurr : emote == 205 ? kBark : kSilent;
  return emote != 364 ? kSilent : v == 1 ? kPurr : v == 2 ? kPant : kSilent;
}
inline double gravity(const Look& l) { return (l.weight - 64) / 64.; }
// How far out the edges of the collars go, 1 as drawn.
inline float tuftReach(const Look& l) {
  float open = l.bushy < 128 ? .15f + .85f * (l.bushy - 1) / 127 : 1 + 1.2f * (l.bushy - 128) / 127;
  return 1 + (open - 1) * kShapes[l.shape].tuft;
}

inline std::string textureKey(const Look& l) {
  // the 2 is the version of the drawing: count it up when coats.bin changes, or old files keep being used
  char b[48]; snprintf(b, sizeof b, "%s2_%d_%06X_%06X_%06X", l.shape == 12 ? "bone" : l.shape == 13 ? "rot" : bare(l.shape) ? "skin" : "fur", l.pattern, l.colour[0], l.colour[1], l.colour[2]); return b;
}

inline std::string encode(const Look& l) {
  char b[240]; int n = snprintf(b, sizeof b, "T1:%X%X%06X%06X%06X", l.shape, l.pattern, l.colour[0], l.colour[1], l.colour[2]);
  for (int i = 0; i < 6; ++i) n += snprintf(b + n, sizeof b - n, "%02X", (int)std::lround(std::clamp((l.v[i] - kRange[i][0]) / (kRange[i][1] - kRange[i][0]), 0.f, 1.f) * 255));
  n += snprintf(b + n, sizeof b - n, "%d%d", l.rest, l.when); const bool more = l.ear || l.collar; if (l.bushy != 128 || l.wag || l.voice || more) n += snprintf(b + n, sizeof b - n, "%02X", l.bushy);
  if (l.wag || l.voice || more) n += snprintf(b + n, sizeof b - n, "%X", l.wag + l.voice * 4);
  if (more) n += snprintf(b + n, sizeof b - n, "%X%X%02X%02X", l.ear, (l.mark == 4 ? 8 : l.mark) + (l.bare ? 4 : 0), l.earSize, l.earSpread);
  bool moved = false; for (int m : l.earMove) moved |= m != 128;
  if ((l.ear && moved) || l.collar) for (int m : l.earMove) n += snprintf(b + n, sizeof b - n, "%02X", m);
  if (l.collar) {
    n += snprintf(b + n, sizeof b - n, "%X%X%X%06X%06X%06X%02X%02X%02X%02X", l.collar == kCone ? 1 : l.collar, l.bell, l.tag, l.neckColour[0], l.neckColour[1], l.neckColour[2], l.neck[0], l.neck[1], l.neck[2], l.neck[3]);
    if (l.font || l.ink) n += snprintf(b + n, sizeof b - n, "%02X", 128 + l.font * 8 + l.ink);
    for (size_t i = 0; i < l.words.size() && i < kWords; ++i) n += snprintf(b + n, sizeof b - n, "%02X", (unsigned char)l.words[i]);
  }
  const uint32_t around = l.collar ? (uint32_t)(l.neck[4] + 128 & 255) << 16 : 0, weight = (uint32_t)(l.weight + 128 & 255) << 16;
  uint32_t e[3]; fineEars(l, e); const bool own = e[0] | e[1] | e[2]; const uint32_t extra[kKinds] = {e[0] >> 8 << 16, (e[0] & 255) << 16, e[1] >> 8 << 16, (e[1] & 255) << 16, 0, e[2] >> 8 << 16, around | (l.beast ? kBeastBit : 0) | (e[2] & 255) << 7, weight | (l.collar == kCone ? kConeBit : 0)};
  if (around || weight || l.beast || own || l.collar == kCone || memcmp(l.sounds, kStandard, sizeof kStandard)) { n += snprintf(b + n, sizeof b - n, "S"); for (int k = 0; k < kKinds; ++k) n += snprintf(b + n, sizeof b - n, "%06X", l.sounds[k] | extra[k]); }
  return b;
}

// ---- automatic look: from race and sex ("HumanMale"), class, skin, hair colour and name. All of that is known to every
// client that sees the character, so everybody works out the same tail and nothing has to be sent. That only holds while
// everybody has the same tables and rules: any change here, or to the species' codes, gives people another tail until all have updated.
inline uint32_t mix(uint32_t a, uint32_t b, double t) {
  uint32_t o = 0; for (int s = 16; s >= 0; s -= 8) o |= (uint32_t)((a >> s & 255) * (1 - t) + (b >> s & 255) * t + .5) << s; return o;
}
inline double light(uint32_t c) { return ((c >> 16) * .3 + (c >> 8 & 255) * .59 + (c & 255) * .11) / 255; }
inline const AutoBody* autoBody(const char* model) { for (const AutoBody& b : kAuto) if (!_stricmp(b.model, model)) return &b; return nullptr; }
// Gives a tail the character's own colours: fur follows the hair, bare tails and tauren the skin. False: nothing known.
inline bool match(const char* model, int skin, int hair, Look& l) {
  const AutoBody* b = autoBody(model); if (!b) return false;
  uint32_t s = skin >= 0 && skin < b->skins ? b->skin[skin] : 0xFFFFFFFF, h = hair >= 0 && hair < b->hairs ? b->hair[hair] : 0xFFFFFFFF;
  bool skinny = bare(l.shape) || !_strnicmp(model, "Tauren", 6);
  uint32_t c = skinny ? s : h; if (c == 0xFFFFFFFF) c = skinny ? h : s; if (c == 0xFFFFFFFF) return false;
  l.colour[0] = c; l.colour[1] = mix(c, 0xF6F0E6, light(c) > .75 ? .85 : .65);
  l.colour[2] = light(c) < .16 ? mix(c, 0xB0A8A0, .45) : mix(c, 0x0C0A0C, .68);   // black fur gets paler markings, or they'd vanish
  return true;
}
inline bool automatic(const char* model, int cls, int skin, int hair, const char* name, Look& l) {
  const AutoBody* b = autoBody(model); if (!b) return false;
  const char* pool[8]; int n = 0; for (const char* c : b->species) if (c) pool[n++] = c;
  if (n > 1 && cls > 0 && cls < 12) for (const char* c : kClassTails[cls]) if (c) pool[n++] = c;   // tauren keep the tail they have
  uint32_t k = 2166136261u; for (const char* p = name ? name : ""; *p; ++p) k = (k ^ (uint8_t)*p) * 16777619u;
  Look o; if (!n || !parse(pool[(k >> 8) % n], o) || !match(model, skin, hair, o)) return false;
  // a little longer or shorter, thinner or fuller than the next one
  o.v[0] *= .92f + .16f * (k >> 12 & 15) / 15; o.v[1] *= .92f + .16f * (k >> 18 & 15) / 15;
  parse(encode(o).c_str(), l); return true;   // exactly what its code says
}

// ---- texture: the pattern (second colour, marking, shade per pixel) mixed with the colours, as a DXT1 BLP. Fur also has
// cut-outs (DXT3): the collars of a low-poly tail use them for their ragged edge, the solid parts ignore them.
constexpr int kW = 128, kH = 256;

inline void dxt(const std::vector<uint8_t>& px, const std::vector<uint8_t>& alpha, int w, int h, std::string& out) {
  for (int by = 0; by < h; by += 4)
    for (int bx = 0; bx < w; bx += 4) {
      if (!alpha.empty()) {      // whole or gone: averaged edges would thin the locks out in the distance
        uint8_t a[8] = {};
        for (int i = 0; i < 16; ++i) if (alpha[std::min(by + i / 4, h - 1) * w + std::min(bx + i % 4, w - 1)] >= 128) a[i / 2] |= i & 1 ? 0xF0 : 0x0F;
        out.append(reinterpret_cast<char*>(a), 8);
      }
      uint8_t c[16][3]; int lo = 0, hi = 0, best[2] = {1 << 30, -1};
      for (int i = 0; i < 16; ++i) {
        int x = std::min(bx + i % 4, w - 1), y = std::min(by + i / 4, h - 1);
        memcpy(c[i], &px[(y * w + x) * 3], 3);
        int l = c[i][0] * 3 + c[i][1] * 6 + c[i][2];
        if (l < best[0]) best[0] = l, lo = i;
        if (l > best[1]) best[1] = l, hi = i;
      }
      auto pack = [](const uint8_t* p) { return (uint16_t)((p[0] * 31 + 127) / 255 << 11 | (p[1] * 63 + 127) / 255 << 5 | (p[2] * 31 + 127) / 255); };
      uint16_t a = pack(c[hi]), b = pack(c[lo]);
      if (a < b) std::swap(a, b);
      uint32_t bits = 0;
      if (a != b) {
        int e[4][3]; auto open = [](uint16_t v, int* o) { o[0] = (v >> 11) * 255 / 31; o[1] = (v >> 5 & 63) * 255 / 63; o[2] = (v & 31) * 255 / 31; };
        open(a, e[0]); open(b, e[1]);
        for (int k = 0; k < 3; ++k) e[2][k] = (2 * e[0][k] + e[1][k]) / 3, e[3][k] = (e[0][k] + 2 * e[1][k]) / 3;
        for (int i = 0; i < 16; ++i) {
          int bi = 0, bd = 1 << 30;
          for (int j = 0; j < 4; ++j) { int d = 0; for (int k = 0; k < 3; ++k) d += (c[i][k] - e[j][k]) * (c[i][k] - e[j][k]); if (d < bd) bd = d, bi = j; }
          bits |= bi << (i * 2);
        }
      }
      out.append(reinterpret_cast<char*>(&a), 2); out.append(reinterpret_cast<char*>(&b), 2); out.append(reinterpret_cast<char*>(&bits), 4);
    }
}

inline std::string packBlp(std::vector<uint8_t> px, int width, int height, std::vector<uint8_t> alpha = {});
// The light textures of a storm tail, in the colour of the markings: glow = the cracks alone, else a bolt's glow and core.
inline std::string lightBlp(const uint8_t* mask, uint32_t colour, bool glow) {
  int W = glow ? kW : 16, H = glow ? kH : 16; std::vector<uint8_t> px(W * H * 3);
  for (int i = 0; i < W * H; ++i) {
    double x = std::fabs((i % W + .5) / W * 2 - 1), core = std::max(0., 1 - x * 3.2), halo = std::max(0., 1 - x * 1.08); halo *= halo;
    if (glow) halo = mask[i * 3 + 1] / 255. * .85, core = halo * halo * .12;
    for (int c = 0; c < 3; ++c) { double k = colour >> (16 - c * 8) & 255; k *= c == 2 ? 1 : glow ? (c ? .5 : .24) : c ? .72 : .55; px[i * 3 + c] = (uint8_t)std::min(255., k * halo + 255 * core); }
  }
  return packBlp(px, W, H);
}

// Bone: dirt, in the second colour, where the vertebrae meet. Zombie: dead skin (second colour), bone (markings) and raw flesh have places of
// their own that the fur doesn't use. The same as paint() in dev/tools/make_tail.py.
inline void undead(std::vector<uint8_t>& px, const uint8_t* coat, const Look& l) {
  auto part = [&](int k, int c) { return double(l.colour[k] >> (16 - c * 8) & 255); };
  for (int y = 0; y < kH; ++y) {
    int place = l.shape == 12 ? 0 : y >= 213 ? 1 : y >= 107 && y < 128 ? 3 : y >= 85 && y < 107 ? 2 : -1; if (place < 0) continue;
    double d = std::fabs(std::fmod((y + .5) / kH * 10, 1.) - .5) * 2, dirt = std::clamp((d - .70) / .30, 0., 1.);
    for (int x = 0; x < kW; ++x) {
      int i = y * kW + x; double skin = 1 + (coat[i * 3 + 2] / 128. - 1) * 2.4, low = .35 * std::clamp((.97 - skin) * 5, 0., 1.); static const double bruise[3] = {74, 44, 70}, raw[3] = {122, 36, 32};
      for (int c = 0; c < 3; ++c) {
        double v = place == 0 ? (px[i * 3 + c] * (1 - .55 * dirt) + part(1, c) * .55 * dirt) * (1 - .45 * dirt) * (.90 + .10 * std::min(1., d / .5)) : (place == 1 ? part(1, c) * (1 - low) + bruise[c] * low : place == 2 ? part(2, c) : raw[c]) * skin;
        px[i * 3 + c] = (uint8_t)std::clamp(v, 0., 255.);
      }
    }
  }
}
// coat: the Coat layers of coats.bin (solid, painted fur, skin); a bone tail has its own drawing and uses none.
inline std::string makeBlp(const uint8_t* mask, const uint8_t* coat, const Look& l) {
  bool bone = l.pattern == 8, skin = bare(l.shape); std::vector<uint8_t> px(kW * kH * 3), alpha;
  if (!bone && !skin) for (int i = 0; i < kW * kH; ++i) alpha.push_back(coat[i * 3]);
  for (int i = 0; i < kW * kH; ++i) {
    int a = mask[i * 3], k = mask[i * 3 + 1], sh = mask[i * 3 + 2]; if (!bone) sh = sh * coat[i * 3 + (skin ? 2 : 1)] / 128;
    for (int c = 0; c < 3; ++c) {
      int s = 16 - c * 8, m0 = l.colour[0] >> s & 255, m1 = l.colour[1] >> s & 255, m2 = l.colour[2] >> s & 255;
      int v = (m0 * (255 - a) + m1 * a) / 255; v = (v * (255 - k) + m2 * k) / 255;
      px[i * 3 + c] = (uint8_t)std::min(255, v * sh / 128);
    }
  }
  if (l.shape == 12 || l.shape == 13) undead(px, coat, l);
  return packBlp(px, kW, kH, alpha);
}
// The ears' texture: left half the outside, right half the inside, from the base (top) to the tip.
// How far the tips of the ears reach from the middle of a head of this radius: up, and to the side. foot: how far out they stand.
constexpr float kEarTall[] = {0, .105f, .150f, .122f, .286f, .125f, .104f, .164f, .078f, .080f};      // the models, made for a head of .08
static_assert(sizeof kEarTall / sizeof *kEarTall == sizeof kEars / sizeof *kEars);
inline void earReach(const Look& l, double r, double foot, double& top, double& side) {
  const Ear& k = kEars[l.ear]; const double spread = (l.earSpread - 128) / 127., place = std::clamp(k.place + spread * 16, 4., 85.) * .0174533, lean = (k.point + spread * 28) * .0174533, tall = kEarTall[l.ear] * r / .08 * (.4 + 1.2 * l.earSize / 255.);
  top = foot * std::cos(place) + tall * std::cos(lean) + .5 * (l.earMove[0] - 128) / 127. * r; side = foot * std::sin(place) + tall * std::sin(lean);
}
inline std::string earKey(const Look& l) { char b[48]; snprintf(b, sizeof b, "ear2_%s%d_%06X_%06X_%06X", l.ear == kMishiEar ? "m" : "", l.mark, earColour(l, 0), earColour(l, 1), l.mark ? earColour(l, 2) : 0); return b; }
inline std::string earBlp(const uint8_t* coat, const Look& l) {
  std::vector<uint8_t> px(kW * kH * 3); const uint32_t col[3] = {earColour(l, 0), earColour(l, 1), earColour(l, 2)}, inner = l.mark == 4 ? col[1] : mix(col[1], 0xF0A8A0, .42);      // skin shows through, unless there is fur inside
  auto soft = [](double a, double b, double x) { x = std::clamp((x - a) / (b - a), 0., 1.); return x * x * (3 - 2 * x); };
  for (int y = 0; y < kH; ++y) for (int x = 0; x < kW; ++x) {
    int i = y * kW + x, h = kW / 2; bool inside = x >= h; double u = std::fabs((x % h + .5) / h * 2 - 1), t = (y + .5) / kH;
    if (l.ear == kMishiEar && (t /= .85) > 1.01) {     // silver, red, blue, green
      static const int k[4][3] = {{196, 198, 206}, {214, 58, 52}, {44, 124, 214}, {70, 176, 62}}; for (int c = 0; c < 3; ++c) px[i * 3 + c] = (uint8_t)k[x * 4 / kW][c]; continue;
    }
    double fur = coat[i * 3 + 1] / 128., rough = (fur - .85) * .35, in = inside ? 1 - soft(.62, .80, u + rough) : 0; in *= 1 - soft(.80, .95, t + rough);
    double mark = l.mark == 1 ? soft(.60, .72, t + rough) : l.mark == 2 ? soft(.80, .92, std::max(u, t) + rough) : 0;
    double rim = 0; if (l.mark == 3) {      // pale edges, and spots on the back
      double s = (x % h + .5) / h * 2 - 1; auto spot = [&](double a, double b, double r) { return 1 - soft(r * .8, r * 1.2, std::hypot(s - a, (t - b) * 1.1) + rough * .4); };
      rim = inside ? 1 : soft(.66, .80, std::max(u, t) + rough); if (!inside) mark = std::max({spot(.1, .24, .26), spot(-.22, .48, .12), spot(.2, .55, .09), spot(-.05, .64, .07)});
    }
    double shade = fur * (1 - in) + (.92 + .12 * t) * (.86 + .2 * u) * in; if (!inside) shade *= .92 + .1 * t;
    for (int c = 0; c < 3; ++c) {
      int s = 16 - c * 8; double v = ((col[0] >> s & 255) * (1 - rim) + (col[1] >> s & 255) * rim) * (1 - in) + (inner >> s & 255) * in; v = v * (1 - mark) + (col[2] >> s & 255) * mark;
      px[i * 3 + c] = (uint8_t)std::clamp(v * shade, 0., 255.);
    }
  }
  return packBlp(px, kW, kH);
}

// The collar's texture, 256 x 128, laid out as dev/tools/make_collar.py says. plate (160 x 64) and face (64 x 64): how much ink the letters have.
inline std::string collarBlp(const Look& l, const std::vector<uint8_t>& plate, const std::vector<uint8_t>& face) {
  constexpr int W = 256, H = 128; std::vector<uint8_t> px(W * H * 3); auto soft = [](double a, double b, double x) { x = std::clamp((x - a) / (b - a), 0., 1.); return x * x * (3 - 2 * x); };
  auto grain = [](int x, int y) { uint32_t h = x * 374761393u + y * 668265263u; h = (h ^ h >> 13) * 1274126177u; return ((h ^ h >> 16) & 255) / 255. - .5; };
  for (int y = 0; y < H; ++y) for (int x = 0; x < W; ++x) {
    uint32_t c, paint = 0; double k = 1, white = 0, cover = 0;
    if (y < 32) {            // leather, with a seam along both edges
      c = l.neckColour[0]; double v = std::fabs((y - 15.5) / 13); k = 1.06 - .22 * v * v + .10 * grain(x / 2, y); if (std::fabs(v - .74) < .05) white = x % 8 < 5 ? .22 : -.0, k *= x % 8 < 5 ? 1 : .8;
    } else if (y < 96 && x < 224) {
      c = l.neckColour[2]; bool p = x < 160; double w = p ? 160 : 64, u = p ? x : x - 160, v = y - 32; double edge = std::min(std::min(u, w - 1 - u), std::min(v, 63 - v));
      k = 1.04 - .16 * v / 63 + .05 * grain(p ? x / 6 : x, y); if (p) k *= .72 + .28 * soft(0, 4, edge);
      if (p) for (double a : {10., 149.}) for (double b : {10., 53.}) k *= 1 - .75 * (1 - soft(3, 5, std::hypot(u - a, v - b)));
      auto at = [&](int du, int dv) { int a = std::clamp((int)u + du, 0, (int)w - 1), b = std::clamp((int)v + dv, 0, 63); return (p ? plate[b * 160 + a] : face[b * 64 + a]) / 255.; }; const double ink = at(0, 0);
      if (l.ink == 0) k *= 1 - .58 * ink;
      else if (l.ink == 1) { double lit = ink - at(-1, -1), dark = std::max(at(-1, -1), at(-2, -2)) - ink; k *= 1 + .17 * ink - .62 * std::max(0., dark) - .3 * std::max(0., ink - at(1, 1)); white = .75 * std::max(0., lit); }
      else {
        static const uint32_t flat[] = {0, 0, 0x17161A, 0xF6F4EE, 0xF4BE2C}; cover = ink; paint = l.ink < 5 ? flat[l.ink] : l.neckColour[l.ink == 5 ? 0 : 1];
        if (l.ink == 7) { double hue = u / w * 5.2; auto ch = [&](double o) { return (uint32_t)(255 * std::clamp(std::fabs(std::fmod(hue + o, 6.) - 3) - 1, 0., 1.) * .85 + 20); }; paint = ch(0) << 16 | ch(4) << 8 | ch(2); }
        if (l.ink > 2) k *= 1 - .55 * (1 - ink) * std::max({at(-1, 0), at(1, 0), at(0, -1), at(0, 1)});      // a thin dark edge keeps light paint readable
      }
    } else if (y >= 96 && x < 128 && l.bell > 4) {      // the cowbell: hammered sheet, a seam with two rivets on each side, a bright lip and the dark inside
      c = l.neckColour[1]; double u = (x - 64) / 64., t = (y - 96 + .5) / 32, side = std::fabs(std::fabs(u) - .5);
      k = 1.04 - .34 * t + .12 * std::cos(u * 3.14159 + .6) + .09 * grain(x / 3, y / 3); white = .38 * std::exp(-(std::pow((u + .13) / .09, 2) + std::pow((t - .30) / .22, 2)));
      if (t < .76) { if (std::fabs(side - .05) < .012) k *= .72; for (double r : {.22, .56}) { double q = std::hypot(side * 64, (t - r) * 32); if (q < 2) k *= 1.25; else if (q < 3.2) k *= .7; } }
      if (std::fabs(t - .765) < .025) k *= .6; else if (t > .78) k = 1.12 + .1 * std::cos(u * 3.14159 + .6);
      if (t > .88) k = .16, white = 0;
    } else if (y >= 96 && x < 128) {     // the bell: light from the upper left, the rim round the middle, and the slit in front with its hole
      c = l.neckColour[1]; double u = (x - 64) / 64., t = (y - 96 + .5) / 32, a = u * 3.14159;
      k = 1.0 + .16 * std::cos(a + .8) - .30 * t; white = .6 * std::exp(-(std::pow((a + .7) / .45, 2) + std::pow((t - .26) / .12, 2)));
      if (std::fabs(t - .455) < .03 || std::fabs(t - .60) < .03) k *= .68; else if (t > .46 && t < .6) k *= 1.12;
      double slit = std::max(1 - soft(.05, .09, std::fabs(u)), 1 - soft(.08, .13, std::hypot(u, (t - .72) * .9))); if (t > .66) k *= 1 - .8 * slit;
    } else if (y < 96 && l.collar == kCone) {      // the cone's plastic: milky, with streaks of light from the neck to the rim; a border in the band's colour at both ends
      const double t = (y - 32) / 63., u = (x - 224) / 31.; c = 0xDDE8F0; k = .93 + .05 * grain(x, y / 5) + .05 * t; white = .75 * std::exp(-std::pow((u - .30) / .07, 2)) + .4 * std::exp(-std::pow((u - .72) / .04, 2));
      if (t > .945 || t < .05) c = l.neckColour[0], white *= .3; else if (t > .925 || t < .07) k *= .8;
    } else { c = l.neckColour[2]; double t = (y - 96 + .5) / 32; k = y < 96 ? .9 : 1.12 - .42 * t; if (y >= 96) white = .25 * std::exp(-std::pow((t - .2) / .1, 2)); }
    for (int i = 0; i < 3; ++i) { double v = ((c >> (16 - i * 8) & 255) * (1 - cover) + (paint >> (16 - i * 8) & 255) * cover) * (y >= 96 && x < 128 && k < 1 ? std::pow(k, .55 + .55 * i) : k); px[(y * W + x) * 3 + i] = (uint8_t)std::clamp(v + (255 - v) * white, 0., 255.); }      // gold gets warmer in the shade, not green
  }
  return packBlp(px, W, H);
}

inline std::string packBlp(std::vector<uint8_t> px, int width, int height, std::vector<uint8_t> alpha) {
  std::string data; uint32_t ofs[16] = {}, size[16] = {}; int w = width, h = height;
  for (int m = 0; m < 16; ++m) {
    ofs[m] = 1172 + (uint32_t)data.size(); dxt(px, alpha, w, h, data); size[m] = 1172 + (uint32_t)data.size() - ofs[m];
    if (w == 1 && h == 1) break;
    int nw = std::max(1, w / 2), nh = std::max(1, h / 2); std::vector<uint8_t> q(nw * nh * 3);
    for (int y = 0; y < nh; ++y) for (int x = 0; x < nw; ++x) for (int c = 0; c < 3; ++c) {
      int x2 = std::min(x * 2 + 1, w - 1), y2 = std::min(y * 2 + 1, h - 1);
      q[(y * nw + x) * 3 + c] = (uint8_t)((px[(y * 2 * w + x * 2) * 3 + c] + px[(y * 2 * w + x2) * 3 + c] + px[(y2 * w + x * 2) * 3 + c] + px[(y2 * w + x2) * 3 + c]) / 4);
    }
    if (!alpha.empty()) {
      std::vector<uint8_t> n(nw * nh);
      for (int y = 0; y < nh; ++y) for (int x = 0; x < nw; ++x) {
        int x2 = std::min(x * 2 + 1, w - 1), y2 = std::min(y * 2 + 1, h - 1);
        n[y * nw + x] = (uint8_t)((alpha[y * 2 * w + x * 2] + alpha[y * 2 * w + x2] + alpha[y2 * w + x * 2] + alpha[y2 * w + x2] + 2) / 4);
      }
      alpha.swap(n);
    }
    px.swap(q); w = nw; h = nh;
  }
  uint32_t head[37] = {}; memcpy(head, "BLP2", 4);
  head[1] = 1; head[2] = alpha.empty() ? 0x01000002 : 0x01010802;   // DXT1 without alpha, or DXT3; with mipmaps
  head[3] = width; head[4] = height; memcpy(head + 5, ofs, 64); memcpy(head + 21, size, 64);
  return std::string(reinterpret_cast<char*>(head), 148) + std::string(1024, '\0') + data;
}

}  // namespace look
