#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include "openrac/games/rac2.hpp"
#include "cheat-controls.hpp"
#include "boss-rematch.hpp"

namespace {

using openrac::gaddr;
using namespace openrac::rac2;
using cheat_controls::toggleMultiplier;

struct SpaceMission {
    int level;
    gaddr state;
    gaddr weapons;
    gaddr missedRings;
};

struct Layout {
    gaddr hero, pressed, ammo, owned, equippedSlot, weaponTable, collisionLine, collisionNormal;
    float ticksPerSecond;
    gaddr followCamera, fallSpeed, mobyBase, progress;
    std::array<gaddr, 2> giantActions;
    std::array<SpaceMission, 4> spaceMissions;
};

// The shared game records for the three supported discs (rac2_addresses.h).
Layout layoutFor(std::string_view version) {
    if (version == "pal") return {0x189EA0, 0x1383C4, 0x139708, 0x1A7B80, 0x1395E8, 0x239BA0, 0x276098, 0x1BAFC0, 50, 0x1B8E50, 0x1A7E40, 0x1B1B5C, 0x1A7A80, {0x2C99C8, 0x2CE0A8}, {{
        {5, 0x221D40, 0x2A1580, 0x1B13E0}, {10, 0x221D00, 0x2A39F0, 0x1B142C},
        {15, 0x221E80, 0x29FB80, 0x1B15B4}, {25, 0x221880, 0x29C0A0, 0},
    }}};
    if (version == "ntsc2") return {0x189E20, 0x138344, 0x139688, 0x1A7B00, 0x139568, 0x239B20, 0x276208, 0x1BAF40, 60, 0x1B8D90, 0x1A7DC0, 0x1B1ADC, 0x1A7A00, {0x2C9B20, 0x2CE200}, {{
        {5, 0x221CC0, 0x2A17E0, 0x1B1370}, {10, 0x221C80, 0x2A3C50, 0x1B13BC},
        {15, 0x221DC0, 0x29FD60, 0x1B1554}, {25, 0x221800, 0x29C300, 0},
    }}};
    if (version == "ntsc") return {0x189E20, 0x138344, 0x139688, 0x1A7AF8, 0x139568, 0x239BA0, 0x2761F8, 0x1BAFC0, 60, 0x1B8E10, 0x1A7DC0, 0x1B1B5C, 0x1A79F8, {0x2C9898, 0x2CDF78}, {{
        {5, 0x221D10, 0x2A1800, 0x1B13D0}, {10, 0x221CD0, 0x2A3C70, 0x1B141C},
        {15, 0x221E10, 0x29FD80, 0x1B15A4}, {25, 0x221850, 0x29C320, 0},
    }}};
    throw openrac::Error("Unsupported Going Commando disc");
}

constexpr gaddr kVelocity = 0xF0;
constexpr gaddr kPunchVelocity = 0x120;
constexpr gaddr kThrowVelocity = 0x130;
constexpr gaddr kPosition = 0x80;
constexpr gaddr kHeroUp = 0x20;
constexpr gaddr kMoveVector = 0x190;
constexpr gaddr kMoveYaw = 0x1A0;
constexpr gaddr kStickMagnitude = 0x24B8;
constexpr gaddr kTargetSpeed = 0x1B0;
constexpr gaddr kStateTimer = 0x1B8;
constexpr gaddr kCapsuleRadius = 0x264;
constexpr gaddr kAirFrames = 0x34C;
constexpr gaddr kJumpSteeringSpeed = 0x4A4;
constexpr gaddr kTakeoffFrame = 0x4AC;
constexpr gaddr kGroundContact = 0x340;
constexpr gaddr kHeldMoby = 0x1220;
constexpr gaddr kHeldInput = 0x1230;
constexpr gaddr kHeldAge = 0x1240;
constexpr gaddr kHeldMode = 0x1244;
constexpr gaddr kHeldItem = 0x1248;
constexpr gaddr kMobyUpdate = 0x64;
constexpr gaddr kState = 0x2294;
constexpr gaddr kActionGroup = 0x229C;
constexpr gaddr kVehicle = 0x22B4;
constexpr gaddr kGravityMode = 0x22C3;
constexpr gaddr kHealth = 0x24CC;
constexpr gaddr kGiantHealth = 0x1874;
constexpr gaddr kGiantAmmo = 0x1888;
constexpr gaddr kDamageRecovery = 0x1DC;
constexpr gaddr kCameraState = 0x70;
constexpr gaddr kCameraId = 0x86;
constexpr gaddr kCameraFocusMode = 0x124;
constexpr gaddr kCameraVerticalSpring = 0x144;
constexpr std::uint8_t kFollowHeroFocus = 4;
constexpr int kL3Held = 0x200;
constexpr int kFall = 0x06;
constexpr int kGlide = 0x08; // Shared with the landing state.
constexpr int kWalloperPunch = 0x1F;
constexpr int kVisibomb = 14;
constexpr int kSheepinator = 16;
constexpr int kChopper = 22;
constexpr int kSpiderbot = 32;
constexpr int kWalloper = 53;
constexpr int kClankIdle = 0x3F;
constexpr int kClankRun = 0x40;
constexpr int kClankFall = 0x41;
constexpr int kClankJump = 0x45;
constexpr int kClankGlide = 0x4B;
constexpr int kGiantIdle = 0x56;
constexpr int kGiantRun = 0x57;
constexpr int kGiantFall = 0x58;
constexpr int kGiantJump = 0x5B;
constexpr int kBoltCap = 99'999'999;
constexpr gaddr kTaboraCrystals = 0x22;
constexpr gaddr kGrelbinMoonstones = 0x24;
constexpr int kNoCountEdit = -1;
constexpr int kCollectibleCap = 9999;

bool running(int state) {
    return state == 2 || state == 3 || state == 0x2E || state == 0x62
        || state == 0x63 || state == 0x70;
}

bool ordinaryAirState(int state) {
    switch (state) {
        case kFall: case 0x07: case 0x09: case 0x0A: case 0x0B:
        case 0x0C: case 0x0D: case 0x0E: case 0x0F: case 0x10:
            return true;
        default:
            return false;
    }
}

bool weaponAction(int state) {
    switch (state) {
        case 0x11: case 0x13: case 0x14: case 0x15: // Wrench attacks.
        case 0x1C: case 0x1D: case 0x1E: case kWalloperPunch: // Remote aim and Walloper.
        case 0x22: case 0x83: // Throwing attacks.
            return true;
        default:
            return false;
    }
}

bool swimming(int state) {
    return state == 0x32 || state == 0x34 || state == 0x35; // Swim, Hydro-Pack, surface.
}

struct Vec3 {
    float x, y, z;

    Vec3 operator+(Vec3 v) const { return {x + v.x, y + v.y, z + v.z}; }
    Vec3 operator-(Vec3 v) const { return {x - v.x, y - v.y, z - v.z}; }
    Vec3 operator*(float scale) const { return {x * scale, y * scale, z * scale}; }
    float dot(Vec3 v) const { return x * v.x + y * v.y + z * v.z; }
    float length() const { return std::hypot(x, y, z); }
    Vec3 planar(Vec3 up) const { return *this - up * dot(up); }
    Vec3 unit() const {
        const float size = length();
        return size > 0.0001f && std::isfinite(size) ? *this * (1.0f / size) : Vec3{};
    }
};

bool sideContact(Vec3 normal, Vec3 direction, Vec3 up) {
    const float length = normal.planar(up).length();
    return length > 0.0001f && std::abs(normal.dot(up)) <= 0.15f * length
        && normal.dot(direction) < -0.25f * length;
}

bool spaceCombat(int level) {
    return level == 5 || level == 10 || level == 15 || level == 25;
}

bool gamePointer(gaddr address) {
    return address >= 0x100000 && address <= 0x1FFF000 && (address & 3) == 0;
}

// The "Cheats" tab of OpenRAC's menu (the overlay opened over the game).
enum MenuAction : std::uint32_t {
    kMenuAll = 1, kMenuJump, kMenuAirBoost, kMenuRun, kMenuSwim, kMenuSlowFall, kMenuFly, kMenuFlySpeed,
    kMenuNoclip, kMenuAmmo, kMenuShield, kMenuBolts, kMenuRaceBoost, kMenuRings, kMenuCrystals,
    kMenuMoonstones, kMenuRematch, kMenuNextBoss, kMenuActionCount
};

struct MenuNumber {
    std::uint32_t action;
    const char* key;
    double min, max, step;
    const char* prefix;
};

constexpr std::array kMenuNumbers{
    MenuNumber{kMenuAirBoost, "air_boost", 7.0, 18.0, 0.5, ""},
    MenuNumber{kMenuRun, "run_speed", 1.0, 2.5, 0.1, "x"},
    MenuNumber{kMenuSwim, "swim_speed", 1.0, 3.0, 0.1, "x"},
    MenuNumber{kMenuFlySpeed, "fly_speed", 0.25, 5.0, 0.25, "x"},
    MenuNumber{kMenuBolts, "bolt_multiplier", 1.0, 20.0, 1.0, "x"},
};

// Collectible totals the menu can set once; the first entry leaves the counter as it is.
constexpr std::array kMenuCounts{-1, 0, 10, 25, 50, 100, 250, 500, 1000, 9999};

struct Cheats {
    openrac::Mod& mod;
    const Layout layout;
    bool enabled = true;
    bool infiniteJump = false;
    bool infiniteAmmo = false;
    bool infiniteRaceBoost = false;
    bool ignoreMissedRings = false;
    bool damageShield = false;
    bool slowFall = false;
    bool fly = false;
    bool assistedJump = false;
    bool giantTakeoff = false;
    bool noclip = false;
    bool collectHook = false;
    bool racePrizeHook = false;
    float airBoost = 0.0f;
    float runSpeed = 1.0f;
    float swimSpeed = 1.0f;
    float baseRunSpeed = 1.0f;
    float baseSwimSpeed = 1.0f;
    int boltMultiplier = 1;
    int baseBoltMultiplier = 1;
    int flyDown = 0;
    float flySpeed = 1.0f;
    int pendingCrystals = kNoCountEdit;
    int pendingMoonstones = kNoCountEdit;
    cheat_controls::Shortcuts<> shortcuts;
    cheat_controls::JumpInput jumpInput;
    std::optional<int> previousBolts;
    std::uint32_t previousLoad = 0;
    int previousLevel = -1;
    gaddr raceController = 0;
    int raceLookupTimer = 0;
    int raceWins = -1;
    int raceBalance = 0;
    int collectedBolts = 0;
    struct RacePrizes {
        int slot = -1;
        gaddr table = 0;
        std::array<int, 15> original{};
    } racePrizes;
    struct CameraSpring {
        gaddr state;
        std::uint32_t load;
        std::array<float, 2> original;
    };
    std::optional<CameraSpring> cameraSpring;
    struct AirSpeedOverride {
        struct Field {
            gaddr address = 0;
            float base = 0.0f;
            float scaled = 0.0f;
        };
        std::uint32_t load;
        int level;
        std::array<Field, 2> fields{};
        std::optional<std::array<float, 2>> capsule{};
    };
    std::optional<AirSpeedOverride> airSpeedOverride;

    Cheats(openrac::Mod& owner, Layout disc) : mod(owner), layout(disc) {}

    void readSettings() {
        infiniteJump = mod.setting<bool>("infinite_jump");
        infiniteAmmo = mod.setting<bool>("infinite_ammo");
        infiniteRaceBoost = mod.setting<bool>("infinite_race_boost");
        ignoreMissedRings = mod.setting<bool>("ignore_missed_space_rings");
        damageShield = mod.setting<bool>("damage_shield");
        slowFall = mod.setting<bool>("slow_fall");
        fly = mod.setting<bool>("fly");
        noclip = mod.setting<bool>("noclip");
        airBoost = static_cast<float>(mod.setting<double>("air_boost")) / layout.ticksPerSecond;
        runSpeed = baseRunSpeed = static_cast<float>(mod.setting<double>("run_speed"));
        swimSpeed = baseSwimSpeed = static_cast<float>(mod.setting<double>("swim_speed"));
        boltMultiplier = baseBoltMultiplier = mod.setting<int>("bolt_multiplier");
        flyDown = openrac::bind_from_name(mod.setting<std::string>("fly_down"));
        flySpeed = static_cast<float>(mod.setting<double>("fly_speed"));
        pendingCrystals = mod.setting<int>("tabora_crystals");
        pendingMoonstones = mod.setting<int>("grelbin_moonstones");
        shortcuts.readSettings(mod);
        rematchKey = openrac::bind_from_name(mod.setting<std::string>("rematch_boss"));
        nextBossKey = openrac::bind_from_name(mod.setting<std::string>("next_boss"));
        previousBolts.reset();
    }

    bool toggle(std::size_t shortcut) {
        switch (shortcut) {
            case 0: return enabled = !enabled;
            case 1: return infiniteJump = !infiniteJump;
            case 2: return toggleMultiplier(runSpeed, baseRunSpeed, 1.5f);
            case 3: return infiniteAmmo = !infiniteAmmo;
            case 4: return damageShield = !damageShield;
            case 5:
                previousBolts.reset();
                return toggleMultiplier(boltMultiplier, baseBoltMultiplier, 5);
            case 6: return slowFall = !slowFall;
            case 7: return toggleMultiplier(swimSpeed, baseSwimSpeed, 2.0f);
            case 8: return fly = !fly;
            case 9: return noclip = !noclip;
            default: return false;
        }
    }

    // --- The "Cheats" tab ---------------------------------------------------------------------
    std::array<int, kMenuActionCount> menuShown{};

    bool* menuFlag(std::uint32_t action) {
        switch (action) {
            case kMenuAll: return &enabled;
            case kMenuJump: return &infiniteJump;
            case kMenuSlowFall: return &slowFall;
            case kMenuFly: return &fly;
            case kMenuNoclip: return &noclip;
            case kMenuAmmo: return &infiniteAmmo;
            case kMenuShield: return &damageShield;
            case kMenuRaceBoost: return &infiniteRaceBoost;
            case kMenuRings: return &ignoreMissedRings;
            default: return nullptr;
        }
    }

    static const char* menuFlagKey(std::uint32_t action) {
        switch (action) {
            case kMenuJump: return "infinite_jump";
            case kMenuSlowFall: return "slow_fall";
            case kMenuFly: return "fly";
            case kMenuNoclip: return "noclip";
            case kMenuAmmo: return "infinite_ammo";
            case kMenuShield: return "damage_shield";
            case kMenuRaceBoost: return "infinite_race_boost";
            case kMenuRings: return "ignore_missed_space_rings";
            default: return nullptr;  // kMenuAll pauses the pack for this run only.
        }
    }

    double menuNumberValue(std::uint32_t action) const {
        switch (action) {
            case kMenuAirBoost: return airBoost * layout.ticksPerSecond;
            case kMenuRun: return runSpeed;
            case kMenuSwim: return swimSpeed;
            case kMenuFlySpeed: return flySpeed;
            case kMenuBolts: return boltMultiplier;
            default: return 0.0;
        }
    }

    void setMenuNumber(const MenuNumber& row, double value) {
        switch (row.action) {
            case kMenuAirBoost: airBoost = static_cast<float>(value) / layout.ticksPerSecond; break;
            case kMenuRun: runSpeed = baseRunSpeed = static_cast<float>(value); break;
            case kMenuSwim: swimSpeed = baseSwimSpeed = static_cast<float>(value); break;
            case kMenuFlySpeed: flySpeed = static_cast<float>(value); break;
            case kMenuBolts:
                boltMultiplier = baseBoltMultiplier = static_cast<int>(std::lround(value));
                previousBolts.reset();
                mod.set_setting(row.key, boltMultiplier);
                return;
            default: return;
        }
        mod.set_setting(row.key, value);
    }

    static int menuSteps(const MenuNumber& row) {
        return static_cast<int>(std::lround((row.max - row.min) / row.step)) + 1;
    }

    static int menuIndex(const MenuNumber& row, double value) {
        return std::clamp(static_cast<int>(std::lround((value - row.min) / row.step)), 0, menuSteps(row) - 1);
    }

    void showMenuChoice(const MenuNumber& row, int index) {
        std::vector<std::string> text;
        for (int i = 0; i < menuSteps(row); ++i) {
            char value[32];
            std::snprintf(value, sizeof value, "%s%g", row.prefix, row.min + i * row.step);
            text.emplace_back(value);
        }
        std::vector<const char*> values;
        for (const auto& entry : text) values.push_back(entry.c_str());
        mod.menu_choice(row.action, values.data(), static_cast<std::uint32_t>(values.size()),
                        static_cast<std::uint32_t>(index));
    }

    void showCountChoice(std::uint32_t action, int pending) {
        std::vector<std::string> text{"Unchanged"};
        for (std::size_t i = 1; i < kMenuCounts.size(); ++i) text.push_back(std::to_string(kMenuCounts[i]));
        std::vector<const char*> values;
        for (const auto& entry : text) values.push_back(entry.c_str());
        const auto found = std::find(kMenuCounts.begin(), kMenuCounts.end(), pending);
        const auto index = found == kMenuCounts.end() ? 0 : static_cast<std::uint32_t>(found - kMenuCounts.begin());
        mod.menu_choice(action, values.data(), static_cast<std::uint32_t>(values.size()), index);
    }

    // Makes the rows show the cheats as they are now: a hotkey or the launcher may have changed them.
    void syncMenu() {
        for (std::uint32_t action = 1; action < kMenuActionCount; ++action) {
            if (const bool* flag = menuFlag(action)) {
                const int on = *flag ? 1 : 0;
                if (menuShown[action] != on) mod.menu_switch(action, on != 0);
                menuShown[action] = on;
            }
        }
        for (const auto& row : kMenuNumbers) {
            const int index = menuIndex(row, menuNumberValue(row.action));
            if (menuShown[row.action] != index) showMenuChoice(row, index);
            menuShown[row.action] = index;
        }
        const std::array<std::pair<std::uint32_t, int>, 2> counts{
            std::pair{static_cast<std::uint32_t>(kMenuCrystals), pendingCrystals},
            std::pair{static_cast<std::uint32_t>(kMenuMoonstones), pendingMoonstones}};
        for (const auto& [action, pending] : counts) {
            const auto found = std::find(kMenuCounts.begin(), kMenuCounts.end(), pending);
            const int index = found == kMenuCounts.end() ? 0 : static_cast<int>(found - kMenuCounts.begin());
            if (menuShown[action] != index) showCountChoice(action, pending);
            menuShown[action] = index;
        }
    }

    // Takes what the player changed in the tab, at the tick boundary after the menu closed.
    void menuTick() {
        const auto& api = mod.api();
        std::uint32_t action;
        while ((action = api.take_developer_menu_action(mod.handle())) != 0) {
            if (action == kMenuRematch) { rematch.requestRematch(); continue; }
            if (action == kMenuNextBoss) { rematch.requestNextBoss(); continue; }
            const int value = mod.menu_value(action);
            if (value < 0) continue;
            menuShown[action] = value;
            if (bool* flag = menuFlag(action)) {
                *flag = value != 0;
                if (const char* key = menuFlagKey(action)) mod.set_setting(key, *flag);
                continue;
            }
            for (const auto& row : kMenuNumbers) {
                if (row.action == action) setMenuNumber(row, row.min + value * row.step);
            }
            if ((action == kMenuCrystals || action == kMenuMoonstones)
                && value >= 0 && value < static_cast<int>(kMenuCounts.size())) {
                const int count = kMenuCounts[value];
                if (action == kMenuCrystals) {
                    pendingCrystals = count;
                    mod.set_setting("tabora_crystals", count);
                } else {
                    pendingMoonstones = count;
                    mod.set_setting("grelbin_moonstones", count);
                }
            }
        }
        syncMenu();
    }

    // Boss rematches (adapted from Encore): the menu rows above, and two keys.
    boss_rematch::Rematch rematch;
    int rematchKey = 0;
    int nextBossKey = 0;

    void rematchKeys() {
        const auto input = mod.input();
        if (!input.focused() || input.overlay()) return;
        if (rematchKey && input.pressed(rematchKey)) rematch.requestRematch();
        if (nextBossKey && input.pressed(nextBossKey)) rematch.requestNextBoss();
    }

    void installMenu() {
        if (!mod.has_menu_switches() || mod.api().developer_menu == nullptr) return;
        static const openrac_developer_menu_item items[] = {
            {"All Cheats", nullptr, kMenuAll, "General"},
            {"Infinite Jumps", nullptr, kMenuJump, "Movement"},
            {"Air Jump Strength", nullptr, kMenuAirBoost, "Movement"},
            {"Run Speed", nullptr, kMenuRun, "Movement"},
            {"Swim Speed", nullptr, kMenuSwim, "Movement"},
            {"Slow Fall", nullptr, kMenuSlowFall, "Movement"},
            {"Flight Mode", nullptr, kMenuFly, "Movement"},
            {"Flight Speed", nullptr, kMenuFlySpeed, "Movement"},
            {"Wall-Only Noclip", nullptr, kMenuNoclip, "Movement"},
            {"Infinite Ammo", nullptr, kMenuAmmo, "Combat"},
            {"Damage Protection", nullptr, kMenuShield, "Combat"},
            {"Bolt Multiplier", nullptr, kMenuBolts, "Combat"},
            {"Unlimited Hoverbike Boost", nullptr, kMenuRaceBoost, "Missions"},
            {"Ignore Missed Space Rings", nullptr, kMenuRings, "Missions"},
            {"Set Tabora Crystals", nullptr, kMenuCrystals, "Collectibles"},
            {"Set Grelbin Moonstones", nullptr, kMenuMoonstones, "Collectibles"},
            {"Rematch Boss Now", nullptr, kMenuRematch, "Boss Rematch"},
            {"Next Boss on This Planet", nullptr, kMenuNextBoss, "Boss Rematch"},
        };
        if (mod.api().developer_menu(mod.handle(), "Cheats", items,
                                     static_cast<std::uint32_t>(std::size(items))) != OPENRAC_HOOK_OK) {
            mod.info("The Cheats tab could not be added to OpenRAC's menu.");
            return;
        }
        menuShown.fill(-2);
        syncMenu();
        mod.on_tick_boundary([this](std::uint32_t) { menuTick(); });
    }

    bool giantClank(openrac::Memory memory) const {
        const int level = mod.loaded_level();
        return (level == 22 || level == 23)
            && memory.read<std::uint8_t>(layout.hero + kVehicle) == 2;
    }

    bool playableCharacter(openrac::Memory memory) const {
        return cheat_controls::onFootCharacter(memory, layout.hero + kVehicle) || giantClank(memory);
    }

    bool smallClank(openrac::Memory memory) const {
        return memory.read<std::uint8_t>(layout.hero + kVehicle) == 1;
    }

    bool localGravity(openrac::Memory memory) const {
        return memory.read<std::uint8_t>(layout.hero + kGravityMode) == 2;
    }

    bool supportedGravity(openrac::Memory memory) const {
        return memory.read<std::uint8_t>(layout.hero + kGravityMode) == 0 || localGravity(memory);
    }

    Vec3 upAxis(openrac::Memory memory) const {
        if (localGravity(memory)) {
            const auto up = memory.read<Vec3>(layout.hero + kHeroUp).unit();
            if (up.length() > 0.0f) return up;
        }
        return {0.0f, 0.0f, 1.0f};
    }

    bool alive(openrac::Memory memory) const {
        return memory.read<int>(layout.hero + (giantClank(memory) ? kGiantHealth : kHealth)) > 0;
    }

    bool inAir(openrac::Memory memory, int state) const {
        const auto hero = layout.hero;
        const bool airState = giantClank(memory) ? state == kGiantFall || state == kGiantJump
            : ordinaryAirState(state) || state == kGlide
                || (smallClank(memory) && (state == kClankFall || state == kClankJump || state == kClankGlide));
        return airState
            && memory.read<std::int16_t>(hero + kAirFrames) > 0
            && supportedGravity(memory) && playableCharacter(memory) && alive(memory);
    }

    bool inFlight(openrac::Memory memory, int state) const {
        return fly && (inAir(memory, state) || ((weaponAction(state) || state == 0)
            && memory.read<std::int16_t>(layout.hero + kAirFrames) > 0
            && memory.read<int>(layout.hero + kGroundContact) == 0
            && memory.read<std::uint8_t>(layout.hero + kVehicle) == 0
            && supportedGravity(memory) && alive(memory)));
    }

    void updateHero(openrac::Original<void()> original) {
        const auto play = mod.play_status();
        const auto memory = mod.memory();
        const auto hero = layout.hero;
        const int state = memory.read<int>(hero + kState);
        if (!enabled || play.phase != OPENRAC_PLAY_PLAYING || spaceCombat(play.level)
            || memory.read<std::uint8_t>(hero + kVehicle) != 0 || !inFlight(memory, state)) {
            original();
            return;
        }

        const int item = memory.read<int>(hero + kHeldItem);
        const bool fire = (memory.read<int>(layout.pressed - 4) & memory.read<int>(hero + kHeldInput)) != 0;
        const int group = memory.read<int>(hero + kActionGroup);
        const bool groundedAttack = fire && inAir(memory, state) && (item == kChopper || item == kWalloper);
        if (groundedAttack) memory.write<int>(hero + kActionGroup, 0);

        // These items check the player's stance inside the held moby's callback.
        // Defer just that callback, so movement still uses the actual airborne state.
        const auto hand = memory.read<gaddr>(hero + kHeldMoby);
        const bool defer = fire && (item == kSheepinator || item == kVisibomb || item == kSpiderbot)
            && gamePointer(hand) && memory.read<int>(hero + kHeldMode) == 2
            && memory.read<int>(hero + kHeldAge) >= 23 && memory.read<std::uint8_t>(hand + 0x20) < 253;
        const auto callback = defer ? memory.read<gaddr>(hand + kMobyUpdate) : 0u;
        const auto useItem = callback ? mod.function_at<void (*)(gaddr)>(callback) : nullptr;
        const auto handClass = useItem ? memory.read<std::uint16_t>(hand + 0xAA) : 0;
        if (useItem) memory.write<gaddr>(hand + kMobyUpdate, 0);

        original();

        const int next = memory.read<int>(hero + kState);
        if (groundedAttack && next == state && memory.read<int>(hero + kActionGroup) == 0)
            memory.write(hero + kActionGroup, group);
        const bool sameHand = useItem && memory.read<std::uint16_t>(hand + 0xAA) == handClass
            && memory.read<gaddr>(hand + kMobyUpdate) == 0
            && memory.read<std::uint8_t>(hand + 0x20) < 253;
        if (sameHand) memory.write(hand + kMobyUpdate, callback);
        if (sameHand && memory.read<gaddr>(hero + kHeldMoby) == hand
            && memory.read<int>(hero + kHeldMode) == 2 && memory.read<int>(hero + kHeldItem) == item) {
            const int nextGroup = memory.read<int>(hero + kActionGroup);
            const int contact = memory.read<int>(hero + kGroundContact);
            const bool remote = item == kVisibomb || item == kSpiderbot;
            const bool air = inAir(memory, next);
            if (remote && air) {
                memory.write<int>(hero + kState, 0);
                memory.write<int>(hero + kGroundContact, 1);
            }
            if (air) memory.write<int>(hero + kActionGroup, 0);
            useItem(hand);
            if (remote && air) {
                if (memory.read<int>(hero + kState) == 0) memory.write(hero + kState, next);
                if (memory.read<int>(hero + kGroundContact) == 1) memory.write(hero + kGroundContact, contact);
            }
            if (memory.read<int>(hero + kState) == next && memory.read<int>(hero + kActionGroup) == 0)
                memory.write(hero + kActionGroup, nextGroup);
        }
    }

    void scaleAirSpeed(const openrac_play_status& play, openrac::Memory memory) {
        if (flySpeed == 1.0f || airSpeedOverride) return;

        // Jump steering reads the hero's limit. Free-fall uses a separate level constant.
        const std::array addresses{
            layout.hero + kJumpSteeringSpeed, mod.relocate_level(0, layout.fallSpeed)
        };
        auto& speed = airSpeedOverride.emplace(AirSpeedOverride{play.loads, play.level});
        for (std::size_t index = 0; index < addresses.size(); ++index) {
            const auto address = addresses[index];
            if (address == 0) continue;
            const float base = memory.read<float>(address);
            if (base <= 0.0f || !std::isfinite(base)) continue;
            speed.fields[index] = {address, base, base * flySpeed};
            memory.write(address, speed.fields[index].scaled);
        }

        // The game limits each step by the capsule radius. Grow it for steps
        // that would otherwise be clipped, so fast flight still hits surfaces.
        const auto address = layout.hero + kCapsuleRadius;
        const auto capsule = memory.read<std::array<float, 2>>(address);
        const auto velocity = memory.read<std::array<float, 3>>(layout.hero + kVelocity);
        const float step = std::hypot(velocity[0], velocity[1], velocity[2]);
        if (step > capsule[0] - 0.02f) {
            speed.capsule = capsule;
            memory.write(address, std::array{step + 0.06f, 0.0f});
        }
    }

    void restoreAirSpeed(const openrac_play_status& play) {
        if (!airSpeedOverride) return;
        const auto& speed = *airSpeedOverride;
        if (speed.load == play.loads && speed.level == play.level && play.phase != OPENRAC_PLAY_LOADING) {
            const auto memory = mod.memory();
            for (const auto& field : speed.fields) {
                if (field.address != 0 && memory.read<float>(field.address) == field.scaled) {
                    memory.write(field.address, field.base);
                }
            }
            if (speed.capsule) memory.write(layout.hero + kCapsuleRadius, *speed.capsule);
        }
        airSpeedOverride.reset();
    }

    void pad(int port, std::uint8_t* report, int size) {
        if (port != 0 || size < 13) return;
        const auto crossBit = static_cast<std::uint8_t>(OPENRAC_PAD_CROSS >> 8);
        const bool held = (report[1] & crossBit) == 0;
        if (!held) giantTakeoff = false;
        const auto play = mod.play_status();
        const auto memory = mod.memory();
        const int state = memory.read<int>(layout.hero + kState);
        const bool airborne = enabled && (fly || infiniteJump) && play.phase == OPENRAC_PLAY_PLAYING
            && !spaceCombat(play.level) && (inFlight(memory, state) || inAir(memory, state));
        if (airborne && fly) scaleAirSpeed(play, memory);
        jumpInput.sample(held, airborne && infiniteJump && !fly, static_cast<int>(layout.ticksPerSecond / 4));

        // Keep the grounded jump. In the air, Cross belongs to the active movement cheat.
        if (held && airborne) {
            report[1] |= crossBit;
            report[12] = 0;
        }
    }

    void refillEmptyWeapons(openrac::Memory memory) const {
        const auto table = mod.relocate(layout.weaponTable);
        if (table == 0) return;

        for (gaddr item = 0; item < 56; ++item) {
            const auto count = layout.ammo + 4 * item;
            if (!memory.read<std::uint8_t>(layout.owned + item) || memory.read<int>(count) != 0) continue;

            const auto slot = memory.read<std::uint8_t>(layout.equippedSlot + item);
            if (slot == 0xFF) continue;
            const auto record = table + 0xE0 * slot;
            if (memory.read<int>(record) != 0 && memory.read<std::uint16_t>(record + 0x8E) != 0) {
                memory.write<int>(count, 1);
            }
        }
    }

    void replenishGiantClank(openrac::Memory memory) const {
        const auto hero = layout.hero;
        const auto health = hero + kGiantHealth;
        constexpr int fullHealth = 1200;
        if (damageShield) {
            const int remaining = memory.read<int>(health);
            if (remaining > 0 && remaining < fullHealth) memory.write(health, fullHealth);
            // The giant's hazard handler checks its native recovery timer before applying a hit.
            const auto recovery = hero + kDamageRecovery;
            if (memory.read<std::int16_t>(recovery) < 2) memory.write<std::int16_t>(recovery, 2);
        }
        if (!infiniteAmmo) return;
        const auto supplies = memory.read<gaddr>(hero + kGiantAmmo);
        if (!gamePointer(supplies)) return;
        constexpr std::array<std::pair<gaddr, int>, 2> startingAmmo{{{0x8, 100}, {0xC, 2}}};
        for (const auto& [offset, reserve] : startingAmmo) {
            if (memory.read<int>(supplies + offset) < reserve) memory.write<int>(supplies + offset, reserve);
        }
    }

    void replenishShip(openrac::Memory memory, int level) const {
        const auto mission = std::find_if(layout.spaceMissions.begin(), layout.spaceMissions.end(),
            [level](const SpaceMission& item) { return item.level == level; });
        if (mission == layout.spaceMissions.end() || mod.loaded_level() != level) return;
        if (ignoreMissedRings && mission->missedRings) {
            const auto missed = mod.relocate_level(level, mission->missedRings);
            if (missed && memory.read<int>(missed) != 0) memory.write<int>(missed, 0);
        }
        if (damageShield) {
            const auto state = mod.relocate_level(level, mission->state);
            if (state) {
                const int health = memory.read<int>(state + 0x28);
                if (health > 0 && health < 100) memory.write<int>(state + 0x28, 100);
            }
        }
        if (!infiniteAmmo && !damageShield) return;
        const auto table = mod.relocate_level(level, mission->weapons);
        if (!table) return;
        for (const int kind : {1, 2, 3, 4, 6, 7}) {
            if (kind == 6 ? !damageShield : !infiniteAmmo) continue;
            int index = kind;
            for (int hops = 0; hops < 32 && index >= 0 && index < 32; ++hops) {
                const auto entry = table + 40 * index;
                if (memory.read<int>(entry) != 0) {
                    const int maximum = memory.read<int>(entry + 0x10);
                    if (maximum > 0 && memory.read<int>(entry + 0x14) < maximum) {
                        memory.write<int>(entry + 0x14, maximum);
                    }
                    break;
                }
                index = memory.read<int>(entry + 0x04);
            }
        }
    }

    void startGiantJump(int state, int level) {
        if (giantTakeoff || !jumpInput.held || (!fly && !infiniteJump)
            || (state != kGiantIdle && state != kGiantRun)) return;
        giantTakeoff = true;
        // Both orbit fights have their own instance of the native action dispatcher.
        const auto enter = mod.function_at<int (*)(int, int)>(layout.giantActions[level - 22]);
        if (enter) enter(kGiantJump, 1);
    }

    void updateRace(openrac::Memory memory, int level) {
        if (level != 4 && level != 11) return;
        constexpr std::int16_t raceClass = 3004;
        if (!raceController) {
            if (raceLookupTimer > 0) {
                --raceLookupTimer;
                return;
            }
            raceLookupTimer = 30;
            const auto base = memory.read<gaddr>(mod.relocate(layout.mobyBase));
            if (!gamePointer(base)) return;
            for (const auto& moby : mod.moby_list()) {
                if (moby.oclass != raceClass) continue;
                raceController = base + static_cast<gaddr>(moby.slot) * 0x100;
                break;
            }
            if (!raceController) return;
        }
        if (memory.read<std::int16_t>(raceController + 0xAA) != raceClass
            || memory.read<std::uint8_t>(raceController + 0x20) >= 0x80) {
            raceController = 0;
            raceWins = -1;
            return;
        }
        const auto racer = memory.read<gaddr>(raceController + 0x68);
        if (!gamePointer(racer)) return;
        const auto state = memory.read<std::uint8_t>(raceController + 0x20);
        const auto stage = memory.read<std::uint8_t>(raceController + 0xBC);
        const int wins = memory.read<int>(racer + 0x344);
        int balance = mod.bolts();
        if (!racePrizeHook && collectHook && raceWins >= 0 && wins == raceWins + 1 && state == 3 && boltMultiplier > 1) {
            // The native race controller credits the prize directly, without a coin.
            balance = addBonus(raceBalance + collectedBolts, balance);
        }
        raceWins = wins;
        raceBalance = balance;
        // The player's controller enters this stage after the countdown.
        if (state != 2 || stage != 5) return;
        if (noclip && !racePrizeHook) bikeThroughWall(memory, racer);
        if (infiniteRaceBoost && memory.read<int>(racer + 0x33C) < 3) memory.write<int>(racer + 0x33C, 3);

        if (!infiniteAmmo) return;
        const int weapon = memory.read<int>(racer + 0x360);
        if (weapon >= 1 && weapon <= 3 && memory.read<int>(racer + 0x364) == 1)
            memory.write<int>(racer + 0x364, 2);
    }

    int addBonus(int before, int after) const {
        if (before < 0 || after <= before || after >= kBoltCap) return after;
        const auto bonus = static_cast<std::int64_t>(after - before) * (boltMultiplier - 1);
        return mod.bolts(static_cast<int>(std::min<std::int64_t>(bonus, kBoltCap - after)));
    }

    static gaddr racePrizeOffset(int index) {
        return 0x08 + (index / 3) * 0x40 + (index % 3) * 4;
    }

    int racePrizeUpdate(int slot, int phase) {
        if (phase == OPENRAC_MOBY_AFTER) {
            if (slot != racePrizes.slot) return 0;
            const auto memory = mod.memory();
            for (int i = 0; i < static_cast<int>(racePrizes.original.size()); ++i)
                memory.write(racePrizes.table + racePrizeOffset(i), racePrizes.original[i]);
            racePrizes.slot = -1;
            return 0;
        }
        if (!enabled || (!noclip && boltMultiplier <= 1) || !raceController
            || (previousLevel != 4 && previousLevel != 11))
            return 0;
        const auto memory = mod.memory();
        const auto pool = memory.read<gaddr>(mod.relocate(layout.mobyBase));
        if (!gamePointer(pool) || raceController != pool + slot * 0x100u
            || memory.read<std::uint8_t>(raceController + 0x20) != 2
            || memory.read<std::uint8_t>(raceController + 0xBC) != 5) return 0;
        const auto racer = memory.read<gaddr>(raceController + 0x68);
        if (noclip && gamePointer(racer)) bikeThroughWall(memory, racer);
        if (boltMultiplier <= 1) return 0;
        constexpr std::array ntsc{0x002C63C0u, 0x002B6D40u};
        constexpr std::array ntsc2{0x002C64C0u, 0x002B6E40u};
        constexpr std::array pal{0x002C6240u, 0x002B6BC0u};
        const auto& tables = mod.version() == "ntsc2" ? ntsc2 : mod.version() == "pal" ? pal : ntsc;
        const auto table = mod.relocate_level(previousLevel, tables[previousLevel == 11]);
        if (!gamePointer(table)) return 0;
        // The race awards the prize and may save in the same update. Limit the
        // override to that update so NG++ still reads its own reward values.
        racePrizes.slot = slot;
        racePrizes.table = table;
        for (int i = 0; i < static_cast<int>(racePrizes.original.size()); ++i) {
            const auto address = table + racePrizeOffset(i);
            const auto amount = memory.read<int>(address);
            racePrizes.original[i] = amount;
            if (amount > 0)
                memory.write(address, static_cast<int>(std::min<std::int64_t>(
                    static_cast<std::int64_t>(amount) * boltMultiplier, kBoltCap / 10)));
        }
        return 0;
    }

    std::optional<float> wallDistance(openrac::Memory memory, Vec3 from, Vec3 direction,
                                     Vec3 up, float reach, gaddr subject) const {
        using CollLine = int (*)(gaddr, gaddr, unsigned, gaddr, gaddr);
        const auto cast = mod.function_at<CollLine>(layout.collisionLine);
        const auto normal = mod.relocate(layout.collisionNormal);
        if (!cast || normal < 0x40) return {};
        openrac::StackFrame stack(mod, 32);
        const auto scratch = stack.address();
        if (scratch == 0) return {};
        const auto to = from + direction * reach;
        memory.write(scratch, std::array{from.x, from.y, from.z, 0.0f});
        memory.write(scratch + 16, std::array{to.x, to.y, to.z, 0.0f});
        const auto resultBlock = normal - 0x40;
        const auto saved = memory.read<std::array<std::uint8_t, 0x80>>(resultBlock);
        const bool hit = cast(scratch, scratch + 16, 2, subject, 0) != 0;
        const auto face = memory.read<Vec3>(normal);
        const auto point = memory.read<Vec3>(normal - 0x20);
        memory.write(resultBlock, saved);
        const float distance = (point - from).dot(direction);
        if (!hit || !sideContact(face, direction, up) || distance < 0.0f || distance > reach) return {};
        return distance;
    }

    void bikeThroughWall(openrac::Memory memory, gaddr racer) const {
        const auto velocity = memory.read<Vec3>(racer + 0x290);
        auto direction = Vec3{velocity.x, velocity.y, 0.0f}.unit();
        if (direction.length() < 0.001f) {
            if (memory.read<float>(racer + 0x27C) <= 0.02f) return;
            const float heading = memory.read<float>(raceController + 0xF8);
            direction = {std::cos(heading), std::sin(heading), 0.0f};
        }
        const auto position = raceController + 0x10;
        const auto from = memory.read<Vec3>(position);
        const auto wall = wallDistance(memory, from + Vec3{0, 0, 0.36f}, direction,
            {0, 0, 1}, 1.35f, raceController);
        if (wall) memory.write(position, from + direction * (*wall + 0.9f));
    }

    void moveThroughWall(openrac::Memory memory, int state) const {
        const auto hero = layout.hero;
        const bool giant = giantClank(memory);
        const bool canMove = giant ? state == kGiantIdle || state == kGiantRun
                || state == kGiantJump || state == kGiantFall
            : state == 0 || running(state) || ordinaryAirState(state) || swimming(state)
                || (smallClank(memory) && (state == kClankIdle || state == kClankRun
                    || state == kClankFall || state == kClankJump || state == kClankGlide));
        if (!canMove || !supportedGravity(memory) || memory.read<float>(hero + kStickMagnitude) < 0.2f) return;

        const auto up = upAxis(memory);
        const float yaw = memory.read<float>(hero + kMoveYaw);
        auto direction = localGravity(memory) ? memory.read<Vec3>(hero + kMoveVector).planar(up).unit()
            : Vec3{std::cos(yaw), std::sin(yaw), 0.0f};
        if (direction.length() < 0.001f) return;
        const float radius = memory.read<float>(hero + kCapsuleRadius);
        const float maxStep = giant ? 8.0f : 1.6f;
        float step = std::clamp(2 * radius + 0.12f, 0.3f, maxStep);
        const auto position = hero + kPosition;
        const auto contact = memory.read<Vec3>(hero + 0x230);
        if (memory.read<std::uint8_t>(hero + 0x287) != 0 && sideContact(contact, direction, up)) {
            direction = contact.planar(up).unit() * -1.0f;
        } else {
            // Some movement states slide along a wall before the capsule ever touches it.
            if (memory.read<float>(hero + 0x174) > 0.04f) return;
            const auto from = memory.read<Vec3>(position) + up * (giant ? 3.0f : 0.45f);
            const float reach = std::clamp(radius + 0.5f, 0.5f, giant ? 4.5f : 1.1f);
            const auto wall = wallDistance(memory, from, direction, up, reach, memory.read<gaddr>(hero + 0x2290));
            if (!wall) return;
            step = std::clamp(*wall + radius + 0.12f, 0.3f, maxStep);
        }

        memory.write(position, memory.read<Vec3>(position) + direction * step);
    }

    void followAirborneHero(const openrac_play_status& play, bool active) {
        if (!active && !cameraSpring) return;
        if (cameraSpring && (cameraSpring->load != play.loads || play.level < 0)) cameraSpring.reset();
        if (play.level < 0 || play.phase == OPENRAC_PLAY_LOADING) return;

        const auto memory = mod.memory();
        const auto pointer = mod.relocate_level(0, layout.followCamera);
        if (!gamePointer(pointer)) return;
        const auto camera = memory.read<gaddr>(pointer);
        if (!gamePointer(camera) || memory.read<std::uint16_t>(camera + kCameraId) != 0) return;
        const auto state = memory.read<gaddr>(camera + kCameraState);
        if (!gamePointer(state)) return;

        const auto mode = memory.read<std::uint8_t>(state + kCameraFocusMode);
        const auto address = state + kCameraVerticalSpring;
        constexpr std::array spring{0.18f, 0.55f};
        const auto current = memory.read<std::array<float, 2>>(address);
        if (cameraSpring && cameraSpring->state != state) cameraSpring.reset();
        if (!active || mode >= 9) {
            if (cameraSpring && current == spring) memory.write(address, cameraSpring->original);
            cameraSpring.reset();
            return;
        }
        if (!cameraSpring || current != spring) cameraSpring = CameraSpring{state, play.loads, current};
        // Ground focus is used during normal jumps. Long assisted jumps need the hero-height focus.
        if (mode != 1 && mode != kFollowHeroFocus) {
            memory.write<std::uint8_t>(state + kCameraFocusMode, kFollowHeroFocus);
        }
        memory.write(address, spring);
    }

    void applyCollectibleCounts(openrac::Memory memory) {
        if (pendingCrystals < 0 && pendingMoonstones < 0) return;
        const auto progress = mod.relocate(layout.progress);
        if (!gamePointer(progress)) return;

        std::string notice;
        if (pendingCrystals >= 0) {
            const int count = std::min(pendingCrystals, kCollectibleCap);
            memory.write<std::int16_t>(progress + kTaboraCrystals, static_cast<std::int16_t>(count));
            pendingCrystals = kNoCountEdit;
            mod.set_setting("tabora_crystals", kNoCountEdit);
            notice = "Tabora crystals: " + std::to_string(count);
        }
        if (pendingMoonstones >= 0) {
            const int count = std::min(pendingMoonstones, kCollectibleCap);
            memory.write<std::int32_t>(progress + kGrelbinMoonstones, count);
            pendingMoonstones = kNoCountEdit;
            mod.set_setting("grelbin_moonstones", kNoCountEdit);
            if (!notice.empty()) notice += " | ";
            notice += "Grelbin moonstones: " + std::to_string(count);
        }
        mod.play_notice(notice);
    }

    void tick() {
        shortcuts.update(mod, [this](std::size_t index) { return toggle(index); });
        rematchKeys();
        rematch.frame();
        const auto play = mod.play_status();
        const bool sameLevel = previousLevel == play.level && previousLoad == play.loads;
        if (!sameLevel) {
            raceController = 0;
            raceLookupTimer = 0;
            raceWins = -1;
            giantTakeoff = false;
        }
        previousLevel = play.level;
        previousLoad = play.loads;
        const bool playing = play.phase == OPENRAC_PLAY_PLAYING;
        if (enabled && (playing || raceWins >= 0) && play.phase != OPENRAC_PLAY_LOADING)
            updateRace(mod.memory(), play.level);
        else raceWins = -1;
        collectedBolts = 0;
        restoreAirSpeed(play);
        if (enabled && playing) {
            auto memory = mod.memory();
            if (play.level >= 0) applyCollectibleCounts(memory);
            if (spaceCombat(play.level)) replenishShip(memory, play.level);
        }
        if (!enabled || play.phase != OPENRAC_PLAY_PLAYING || spaceCombat(play.level)) {
            previousBolts.reset();
            jumpInput.resetBoost();
            followAirborneHero(play, false);
            if (!enabled || play.phase == OPENRAC_PLAY_LOADING || spaceCombat(play.level)) assistedJump = false;
            return;
        }

        if (!collectHook && boltMultiplier > 1) {
            const int balance = mod.bolts();
            previousBolts = sameLevel && previousBolts ? addBonus(*previousBolts, balance) : balance;
        }

        auto memory = mod.memory();
        const auto hero = layout.hero;
        if (!playableCharacter(memory) || !alive(memory)) {
            jumpInput.resetBoost();
            assistedJump = false;
            followAirborneHero(play, false);
            return;
        }
        const bool giant = giantClank(memory);
        if (giant) replenishGiantClank(memory);
        if (infiniteAmmo && memory.read<std::uint8_t>(hero + kVehicle) == 0) refillEmptyWeapons(memory);

        const int state = memory.read<int>(hero + kState);
        if (giant) startGiantJump(state, mod.loaded_level());
        if (noclip) moveThroughWall(memory, state);
        if (!inAir(memory, state) && !inFlight(memory, state)) {
            jumpInput.resetBoost();
            assistedJump = false;
            followAirborneHero(play, false);
            return;
        }
        if (!infiniteJump || !sameLevel) assistedJump = false;
        if (fly || !infiniteJump || !sameLevel) jumpInput.resetBoost();
        const bool boost = infiniteJump && !fly && jumpInput.wantsBoost();
        assistedJump = assistedJump || boost;
        followAirborneHero(play, fly || assistedJump);
        if (state == kGlide || state == kClankGlide) {
            if (fly || boost) {
                memory.write<int>(hero + kStateTimer, std::max(31, memory.read<int>(hero + kStateTimer)));
            }
            return;
        }
        if (!fly && !boost && !slowFall) return;
        const bool falling = state == kFall || state == kClankFall || state == kGiantFall;
        const bool flyingAttack = fly && !inAir(memory, state);
        if (!falling && !flyingAttack
            && memory.read<int>(hero + kStateTimer) <= memory.read<std::int16_t>(hero + kTakeoffFrame)) return;

        const auto address = hero + kVelocity;
        const auto up = upAxis(memory);
        const auto velocity = memory.read<Vec3>(address);
        const float vertical = velocity.dot(up);
        auto planar = velocity.planar(up);
        if (fly) {
            const auto held = memory.read<int>(layout.pressed - 4);
            const auto input = mod.input();
            const bool down = (held & kL3Held) != 0
                || (input.focused() && !input.overlay() && input.held(flyDown));
            const int direction = static_cast<int>(jumpInput.held) - static_cast<int>(down);
            float gravity = memory.read<float>(hero + (falling ? 0xA80 : 0x520));
            if (flyingAttack && !falling) gravity = state == kWalloperPunch ? 0.0061111115f : 0.0069444445f;
            if (state == kGiantFall)
                gravity = 37.0f / (layout.ticksPerSecond * layout.ticksPerSecond);
            if (state == kClankFall)
                gravity = 12.0f / (layout.ticksPerSecond * layout.ticksPerSecond);
            if ((giant || state == kClankFall) && flySpeed != 1.0f) {
                // Clank's fall states use embedded speeds instead of the shared tuning fields.
                const float yaw = memory.read<float>(hero + kMoveYaw);
                const auto movement = localGravity(memory) ? memory.read<Vec3>(hero + kMoveVector).planar(up).unit()
                    : Vec3{std::cos(yaw), std::sin(yaw), 0.0f};
                const auto stick = std::clamp(memory.read<float>(hero + kStickMagnitude), 0.0f, 1.0f);
                const float baseSpeed = giant ? 13.0f : 3.0f;
                const auto target = movement * (stick * baseSpeed * flySpeed / layout.ticksPerSecond);
                planar = planar + (target - planar) * 0.15f;
            }
            const float climb = direction * 10.0f * flySpeed / layout.ticksPerSecond + gravity;
            if (flyingAttack && weaponAction(state)) {
                const auto carry = hero + (state == kWalloperPunch ? kPunchVelocity : kThrowVelocity);
                const auto attackVelocity = memory.read<Vec3>(carry);
                memory.write(carry, attackVelocity.planar(up) + up * climb);
            }
            memory.write(address, planar + up * climb);
        } else if (boost) {
            // Update the carried velocity. The next tick still resolves the game's collisions.
            if (vertical < airBoost) {
                memory.write(address, planar + up * airBoost);
                jumpInput.boosted(static_cast<int>(layout.ticksPerSecond / 6));
            }
        } else if (slowFall && vertical < -6.0f / layout.ticksPerSecond) {
            memory.write(address, planar - up * (6.0f / layout.ticksPerSecond));
        }
    }
};

void load(openrac::Mod& mod) {
    if (mod.game() != "rac2" || !mod.has_play()) throw openrac::Error("Going Commando play API required");

    auto cheats = std::make_shared<Cheats>(mod, layoutFor(mod.version()));
    cheats->readSettings();
    mod.on_settings([cheats] { cheats->readSettings(); });
    mod.on_frame([cheats] { cheats->tick(); });
    cheats->shortcuts.install(mod);
    cheats->installMenu();
    if (!cheats->rematch.install(mod)) mod.info("Boss rematch: this disc version is not supported");
    mod.on_pad([cheats](int port, std::uint8_t* report, int size) { cheats->pad(port, report, size); });
    mod.hook<Hero_Update>([cheats](auto original) { cheats->updateHero(original); });
    if (mod.api().api_minor >= 29 && mod.api().on_moby_update != nullptr) {
        cheats->racePrizeHook = mod.api().on_moby_update(mod.handle(), [](void* user, int slot, int phase) {
            auto* self = static_cast<Cheats*>(user);
            self->rematch.mobyGate(slot, phase);
            return self->racePrizeUpdate(slot, phase);
        }, cheats.get()) == OPENRAC_HOOK_OK;
    }

    mod.hook<Hero_ApproachSpeed>([cheats](auto original, float up, float down) {
        auto memory = cheats->mod.memory();
        const auto hero = cheats->layout.hero;
        const int state = memory.read<int>(hero + kState);
        float multiplier = 1.0f;
        if (swimming(state)) {
            multiplier = cheats->swimSpeed;
        } else if ((state == kGlide || state == kClankGlide) && cheats->fly && cheats->inAir(memory, state)
                   && cheats->mod.play_status().phase == OPENRAC_PLAY_PLAYING
                   && !spaceCombat(cheats->mod.loaded_level())) {
            multiplier = cheats->flySpeed;
        } else if ((running(state) || (state == kClankRun && cheats->smallClank(memory))
                    || (state == kGiantRun && cheats->giantClank(memory)))
                   && cheats->supportedGravity(memory)) {
            multiplier = cheats->runSpeed;
        }

        if (!cheats->enabled || multiplier == 1.0f || !cheats->playableCharacter(memory)) {
            original(up, down);
            return;
        }
        const auto address = hero + kTargetSpeed;
        const auto target = memory.read<float>(address);
        memory.write<float>(address, target * multiplier);
        original(up * multiplier, down * multiplier);
        memory.write<float>(address, target);
    });

    mod.hook<Weapon_TakeAmmo>([cheats](auto original, int item, int amount) {
        if (cheats->enabled && cheats->infiniteAmmo && amount > 0 && !spaceCombat(cheats->mod.loaded_level())) {
            amount = 0;
        }
        return original(item, amount);
    });

    mod.hook<Hero_TakeDamage>([cheats](auto original, int amount) {
        if (cheats->enabled && cheats->damageShield && amount > 0 && !spaceCombat(cheats->mod.loaded_level())
            && cheat_controls::onFootCharacter(cheats->mod.memory(), cheats->layout.hero + kVehicle)) {
            return;
        }
        original(amount);
    });

    if (mod.hook_entry<Arena_Prize>()) {
        mod.hook<Arena_Prize>([cheats](auto original, int challenge) {
            const int prize = original(challenge);
            if (!cheats->enabled || cheats->boltMultiplier == 1 || prize <= 0) return prize;
            return static_cast<int>(std::min<std::int64_t>(
                static_cast<std::int64_t>(prize) * cheats->boltMultiplier, kBoltCap));
        });
    }

    // OpenRAC 1.1.0 lacks this hook. Its fallback samples gains within the same active level.
    if (mod.hook_entry<Bolt_Collect>() != nullptr) {
        mod.hook<Bolt_Collect>([cheats](auto original, gaddr bolt) {
            if (!cheats->enabled || cheats->boltMultiplier == 1) {
                original(bolt);
                return;
            }
            const auto before = cheats->mod.bolts();
            original(bolt);
            const int after = cheats->addBonus(before, cheats->mod.bolts());
            if (cheats->raceWins >= 0 && after > before) cheats->collectedBolts += after - before;
        });
        cheats->collectHook = true;
    }
}

} // namespace

OPENRAC_MOD_CPP("going-commando-cheats", "1.3.5", load)
