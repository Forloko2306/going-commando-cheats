// SPDX-License-Identifier: GPL-3.0-or-later
// Boss rematches, adapted from Encore 0.5.19 by glawks (https://github.com/glawks/Encore),
// GPL-3.0-or-later. encore-recipes.hpp is Encore's src/recipes.hpp, unchanged.
//
// Kept from Encore: the built-in recipes (story bytes, object groups, moby counts put back as the
// level starts loading), the bosses' group "done" bit cleared at their first update, Siberius's
// Tabora trick, the Box Breaker pickup for Swamp Monster II, and Rematch now (the planet reloaded).
// Left out on purpose: the rematch start and point (Ratchet lands where the planet puts him), the
// prompt by the arena, the learning of new bosses and the quick rematch.
#pragma once

#include <cstdint>
#include <cstring>
#include <map>
#include <set>
#include <string>

#include "openrac/games/rac2.hpp"
#include "openrac/mod.hpp"
#include "encore-recipes.hpp"

namespace boss_rematch {

using openrac::gaddr;

struct Disc {
    const char* version;
    gaddr story;       // g_game_flag_table, 256 bytes
    gaddr map;         // g_current_map_index
    gaddr groups;      // g_moby_group_flags, 16 bytes a level
    gaddr counts;      // g_moby_nibble_table, 0x400 bytes a level
    gaddr mobys;       // the moby table: first moby, +4 first dynamic, +8 end
    gaddr hero;        // g_heroPos (unused here)
    gaddr killed;      // g_bolt_collection_table (+0x464: a byte per moby uid once killed)
    gaddr checkpoint;  // g_bolt_collection_checkpoint
    gaddr owned;       // g_item_owned_flags
    gaddr available;   // g_abLevelAvailableFlags (+0x20: visited markers)
};

constexpr Disc kDiscs[] = {
    {"ntsc", 0x001395B8u, 0x001A79F0u, 0x0019B2E8u, 0x0019B4A8u, 0x001B1B5Cu, 0x00189EA0u, 0x00210D40u, 0x002119B0u, 0x001A7AF8u, 0x001A7BC8u},
    {"pal", 0x00139638u, 0x001A7A78u, 0x0019B368u, 0x0019B528u, 0x001B1B5Cu, 0x00189F20u, 0x00210D70u, 0x002119E0u, 0x001A7B80u, 0x001A7C50u},
    {"ntsc2", 0x001395B8u, 0x001A79F8u, 0x0019B2E8u, 0x0019B4A8u, 0x001B1ADCu, 0x00189EA0u, 0x00210CF0u, 0x00211960u, 0x001A7B00u, 0x001A7BD0u},
};

constexpr gaddr kMobySize = 0x100;
constexpr gaddr kMobyState = 0x20;
constexpr gaddr kMobyGroup = 0xB0;
constexpr gaddr kMobyClass = 0xAA;
constexpr gaddr kKilled = 0x464;
constexpr int kKilledCount = 0x7FF;
constexpr gaddr kRamSize = 0x02000000u;

// Encore's built-in recipes, without their rematch start ("p") and point ("r") entries.
constexpr const char* kBuiltinRecipes =
    "1:s7b=00,s9e=01,sa8=00,g8=00,ga=00,gc=3f,ne4,ne5,nfd;"
    "1.2:s9e=00,g0=00,g3=00,n1,n5c,n22c,n22d,n22e,n22f,n230;"
    "3:s0a=00,s0b=00,s0d=00,g4=00,g5=00,g8=00,gb=00,n6,n4f,ncb,ncc,nce,n105,n10b,n10c,n10d,n10e,n10f,n110,n111,n112,n115,n116,n11b,n11c,n11d,n11e,n11f,n120,n121,n122,n123,n124,n125,n126,n127,n165,n1bf,n1c0,n1c2,n1c3,n1c4,n1c5,n1c6,n1c7,n1c8,n1c9,n1ca,n1cb,n1cc,n1cd,n1ce,n1cf,n1d5,n207,n20a,n20b,n20c,n20d,n215,n216,n217,n218,n219,n21a,n21b,n21c,n21d,n21e,n21f,n220,n22a,n22b,n22c,n22d,n22e,n22f,n230,n231,n232,n233,n234,n235,n4f7,n4fc,n4fd,n5a4,n5a5,n620;"
    "7:s72=00,s9c=04,g0=00,g1=00,g3=00,g4=00,n52;"
    "16:s83=00,s99=04,n86,n9b,n9c,n9d,n9e,n9f,na0,na1,na2,na3,na4";

struct Boss {
    int level;
    int number;  // which of the planet's bosses, from 1
    int oclass;
    const char* name;
    bool gate;   // removes itself at its first update while its group's "done" bit is set
};

constexpr Boss kBosses[] = {
    {1, 1, 2701, "Swamp Monster I", true},
    {1, 1, 2702, "Swamp Monster I", false},
    {1, 2, 2644, "Swamp Monster II", true},
    {3, 1, 3210, "Endako boss", true},
    {7, 1, 3679, "the Thief", false},
    {16, 1, 3961, "Thug Leader", false},
};

constexpr int kOozla = 1;
constexpr int kSiberius = 7;
constexpr int kTabora = 8;
constexpr int kSwampMonsterII = 2;
constexpr int kBoxBreaker = 50;
constexpr gaddr kVisited = 0x20;
constexpr long kNoticeTicks = 4 * 60;

inline const char* levelName(int level) {
    static const char* const names[encore::kLevels] = {
        "Aranos", "Oozla", "Maktar Nebula", "Endako", "Barlow", "Feltzin System", "Notak", "Siberius",
        "Tabora", "Dobbo", "Hrugis Cloud", "Joba", "Todano", "Boldan", "Aranos Prison", "Gorn",
        "Snivelak", "Smolg", "Damosel", "Grelbin", "Yeedil", nullptr, "Dobbo Orbit", "Damosel Orbit",
        "Ship Shack", "Wupash Nebula", "Jamming Array", nullptr, nullptr, nullptr, "Insomniac Museum",
    };
    return level >= 0 && level < encore::kLevels && names[level] != nullptr ? names[level] : "this level";
}

class Rematch {
public:
    // False on a disc Encore has no addresses for: the rematch then stays off.
    bool install(openrac::Mod& mod) {
        for (const Disc& d : kDiscs) {
            if (mod.version() == d.version) disc = &d;
        }
        if (disc == nullptr) return false;
        this->mod = &mod;
        builtin = encore::parse(kBuiltinRecipes);

        mod.hook<openrac::rac2::Level_Load>([this](auto original, std::int32_t load, std::int32_t resume) {
            beforeLevelLoad(resume);
            return original(load, resume);
        });
        mod.hook<openrac::rac2::Planet_Unlock>([this](auto original, std::int32_t level) {
            if (level == kTabora && taboraHidden) {
                showTabora("the thief beaten");
                return;
            }
            original(level);
        });
        // Swamp Monster II holds the Box Breaker pickup through his fight; while he is back, the
        // pickup sees the Box Breaker as not owned (what it gives stays given).
        mod.hook<openrac::rac2::Moby_BoxBreakerPickup_Update>([this](auto original, std::uint32_t moby) {
            const gaddr item = G(disc->owned) + kBoxBreaker;
            if (!swampMonsterIIBack() || !inRam(item)) return original(moby);
            const std::uint8_t had = r8(item);
            w8(item, 0);
            original(moby);
            if (had != 0) w8(item, had);
        });
        return true;
    }

    bool ready() const { return disc != nullptr; }
    void requestRematch() { wantRematch = true; }
    void requestNextBoss() { wantNextBoss = true; }

    void frame() {
        if (disc == nullptr) return;
        ++tick;
        if (noticeUntil >= 0 && tick >= noticeUntil) {
            mod->play_notice("");
            noticeUntil = -1;
        }
        if (wantNextBoss) {
            wantNextBoss = false;
            nextBoss();
        }
        if (wantRematch) {
            wantRematch = false;
            rematchNow();
        }
    }

    // Before a moby's first update: a boss of the armed level gets its group's "done" bit cleared.
    int mobyGate(int slot, int phase) {
        if (disc == nullptr || phase != OPENRAC_MOBY_BEFORE || armedLevel < 0 || slot < 0) return 0;
        const gaddr table = G(disc->mobys);
        if (!inRam(table, 12)) return 0;
        const gaddr base = mem().read<std::uint32_t>(table);
        const gaddr end = mem().read<std::uint32_t>(table + 8);
        if (base == 0 || end <= base || !inRam(base, end - base) || (end - base) % kMobySize != 0) return 0;
        const gaddr m = base + static_cast<gaddr>(slot) * kMobySize;
        if (m >= end || r8(m + kMobyState) != 0) return 0;
        const int level = currentLevel();
        if (level != armedLevel) return 0;
        const Boss* boss = bossOf(level, mem().read<std::uint16_t>(m + kMobyClass));
        if (boss == nullptr || !boss->gate || (armedBoss > 0 && boss->number != armedBoss)
            || !gated.insert(m).second) {
            return 0;
        }
        const std::uint8_t group = r8(m + kMobyGroup);
        if (group == 0xFF) return 0;
        const gaddr a = G(disc->groups) + static_cast<gaddr>(level * encore::kGroupsPerLevel + (group & 0x7F));
        const std::uint8_t was = r8(a);
        if (was & 0x80) {
            w8(a, static_cast<std::uint8_t>(was & 0x7F));
            notice(std::string(boss->name) + " is back for a rematch");
        }
        return 0;
    }

private:
    openrac::Mod* mod = nullptr;
    const Disc* disc = nullptr;
    encore::Recipes builtin;
    long tick = 0;
    long noticeUntil = -1;
    int lastLevel = -1;
    int armedLevel = -1;
    int armedBoss = 0;
    int forceLevel = -1;
    int forceBoss = 0;
    std::map<int, int> chosen;
    std::set<gaddr> gated;
    bool wantRematch = false;
    bool wantNextBoss = false;
    bool taboraHidden = false;
    std::uint8_t taboraAvailable = 0, taboraVisited = 0;

    openrac::Memory mem() const { return mod->memory(); }
    static bool inRam(gaddr a, gaddr size = 1) { return a < kRamSize && size <= kRamSize - a; }
    gaddr G(gaddr symbol) const { return mod->relocate(symbol); }
    std::uint8_t r8(gaddr a) const { return inRam(a) ? mem().read<std::uint8_t>(a) : 0; }
    void w8(gaddr a, std::uint8_t v) const {
        if (inRam(a)) mem().write<std::uint8_t>(a, v);
    }
    void log(const std::string& text) const {
        mod->info(text.rfind("Boss rematch", 0) == 0 ? text : "Boss rematch: " + text);
    }
    void notice(const std::string& text) {
        log(text);
        if (mod->play_notice(text)) noticeUntil = tick + kNoticeTicks;
    }

    int currentLevel() const {
        const gaddr a = G(disc->map);
        return inRam(a, 4) ? mem().read<std::int32_t>(a) : -1;
    }

    static const Boss* bossOf(int level, int oclass) {
        for (const Boss& b : kBosses) {
            if (b.level == level && b.oclass == oclass) return &b;
        }
        return nullptr;
    }
    static int bossesOn(int level) {
        int n = 0;
        for (const Boss& b : kBosses) {
            if (b.level == level && b.number > n) n = b.number;
        }
        return n;
    }
    static const char* bossName(int level, int number) {
        for (const Boss& b : kBosses) {
            if (b.level == level && b.number == number) return b.name;
        }
        return "the boss";
    }
    int chosenBoss(int level) const {
        auto it = chosen.find(level);
        return it == chosen.end() || it->second < 1 || it->second > bossesOn(level) ? 1 : it->second;
    }
    int chosenKey(int level) const { return encore::key(level, chosenBoss(level) - 1); }

    int apply(const encore::Recipe& recipe, int level) {
        int n = 0;
        for (const auto& [off, value] : recipe.story) {
            const gaddr a = G(disc->story) + static_cast<gaddr>(off);
            if (r8(a) == value) continue;
            w8(a, value);
            ++n;
        }
        for (const auto& [group, value] : recipe.groups) {
            const gaddr a = G(disc->groups) + static_cast<gaddr>(level * encore::kGroupsPerLevel + group);
            if (r8(a) == value) continue;
            w8(a, value);
            ++n;
        }
        for (const int uid : recipe.counts) {
            const gaddr a = G(disc->counts) + static_cast<gaddr>(level * encore::kCountsPerLevel + (uid >> 1));
            const std::uint8_t was = r8(a);
            const std::uint8_t now = encore::clear_count(was, (uid & 1) != 0);
            if (was == now) continue;
            w8(a, now);
            ++n;
        }
        return n;
    }

    // The thief's chase on Siberius only starts while Tabora is neither on the ship's map nor
    // visited: hidden for the rematch, put back when she unlocks it again or Ratchet leaves.
    void hideTabora() {
        if (taboraHidden) return;
        const gaddr a = G(disc->available) + kTabora;
        if (!inRam(a, kVisited + 1)) return;
        taboraAvailable = r8(a);
        taboraVisited = r8(a + kVisited);
        if (taboraAvailable == 0 && taboraVisited == 0) return;
        taboraHidden = true;
        w8(a, 0);
        w8(a + kVisited, 0);
        log("Tabora off the ship's map for the thief's rematch");
    }
    void showTabora(const char* why) {
        if (!taboraHidden) return;
        const gaddr a = G(disc->available) + kTabora;
        w8(a, taboraAvailable);
        w8(a + kVisited, taboraVisited);
        taboraHidden = false;
        log(std::string("Tabora back on the ship's map (") + why + ")");
    }

    void resetLevel(int level, int boss) {
        if (level == kSiberius && boss <= 1) hideTabora();
        int n = 0;
        for (const auto& [k, recipe] : builtin) {
            if (encore::key_level(k) != level || (boss > 0 && encore::key_boss(k) != boss - 1)) continue;
            n += apply(recipe, level);
        }
        log(std::string(levelName(level)) + ": " + bossName(level, boss) + " reset (" + std::to_string(n)
            + " flags put back)");
    }

    // A reload of the planet keeps this visit's killed lists, and the level skips what they name:
    // the boss's mobys and his groups' come off them first.
    int unkillBosses(int k) {
        std::set<int> groups, uids;
        if (auto it = builtin.find(k); it != builtin.end()) {
            for (const auto& [group, value] : it->second.groups) groups.insert(group);
            uids.insert(it->second.counts.begin(), it->second.counts.end());
        }
        int n = 0;
        for (const gaddr table : {G(disc->killed), G(disc->checkpoint)}) {
            const gaddr list = table + kKilled;
            if (!inRam(list, kKilledCount)) continue;
            for (int uid = 0; uid < kKilledCount; ++uid) {
                const std::uint8_t v = r8(list + uid);
                if (v == 0) continue;
                if (uids.count(uid) != 0 || (v >= 2 && groups.count(v - 2) != 0)) {
                    w8(list + uid, 0);
                    ++n;
                }
            }
        }
        return n;
    }

    void rematchNow() {
        const openrac_play_status status = mod->play_status();
        if (status.phase != OPENRAC_PLAY_PLAYING && status.phase != OPENRAC_PLAY_MENU
            && status.phase != OPENRAC_PLAY_SCENE) {
            notice("Boss rematch: not while the level is loading");
            return;
        }
        const int level = currentLevel();
        if (level < 0 || level >= encore::kLevels) return;
        if (bossesOn(level) == 0) {
            notice(std::string("Boss rematch: no known boss on ") + levelName(level));
            return;
        }
        forceLevel = level;
        forceBoss = chosenBoss(level);
        const int result = mod->play_travel(level);
        if (result != OPENRAC_HOOK_OK) {
            forceLevel = -1;
            notice(result == OPENRAC_HOOK_TAKEN ? "Boss rematch: a level change is already on its way"
                                                : "Boss rematch: OpenRAC refused to reload the level here");
            return;
        }
        const int unkilled = unkillBosses(chosenKey(level));
        log(std::string(levelName(level)) + ": rematch of " + bossName(level, forceBoss) + ", reloading ("
            + std::to_string(unkilled) + " mobys off the killed lists)");
    }

    void nextBoss() {
        const int level = currentLevel();
        if (level < 0 || level >= encore::kLevels) return;
        const int count = bossesOn(level);
        if (count == 0) {
            notice(std::string("Boss rematch: no known boss on ") + levelName(level));
            return;
        }
        if (count < 2) {
            notice(std::string(levelName(level)) + " has one boss: " + bossName(level, 1));
            return;
        }
        const int next = chosenBoss(level) % count + 1;
        chosen[level] = next;
        notice(std::string("Boss rematch: ") + bossName(level, next) + " (" + std::to_string(next) + " of "
               + std::to_string(count) + ")");
    }

    void beforeLevelLoad(int resume) {
        const int level = currentLevel();
        if (level < 0 || level >= encore::kLevels) return;
        if (level != kSiberius) showTabora("left Siberius");
        const bool forced = forceLevel == level;
        const int forcedBoss = forceBoss;
        forceLevel = -1;
        forceBoss = 0;
        // A reload after a death on the same planet is not a new landing: keep the boss as he is.
        const bool fresh = forced || !(resume != 0 && lastLevel == level);
        lastLevel = level;
        if (!fresh) return;
        armedLevel = -1;
        armedBoss = 0;
        gated.clear();
        if (forced) {
            armedBoss = forcedBoss;
            resetLevel(level, armedBoss);
            armedLevel = level;
        }
    }

    bool swampMonsterIIBack() const {
        return armedLevel == kOozla && currentLevel() == kOozla && (armedBoss == 0 || armedBoss == kSwampMonsterII);
    }
};

}  // namespace boss_rematch
