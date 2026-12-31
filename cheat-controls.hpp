#pragma once

#include <algorithm>
#include <array>
#include <chrono>
#include <deque>
#include <mutex>
#include <string>

#include "openrac/mod.hpp"

namespace cheat_controls {

// Both games store 0 for Ratchet and 1 for playable Clank in the hero's vehicle byte.
inline bool onFootCharacter(openrac::Memory memory, openrac::gaddr vehicle) {
    return memory.read<std::uint8_t>(vehicle) <= 1;
}

inline constexpr std::array shortcutKeys{
    "toggle_all", "toggle_jump", "toggle_run", "toggle_ammo", "toggle_shield", "toggle_bolts",
    "toggle_slow_fall", "toggle_swim", "toggle_fly", "toggle_noclip",
    "toggle_board_speed", "toggle_board_boost", "toggle_board_jump",
};

inline constexpr std::array shortcutNames{
    "Cheat Pack", "Infinite Jumps", "Run Speed", "Infinite Ammo", "Damage Protection",
    "Bolt Multiplier", "Slow Fall", "Swim Speed", "Flight Mode", "Wall-Only Noclip",
    "Hoverboard Speed", "Unlimited Hoverboard Boost", "Infinite Hoverboard Jumps",
};

template <typename Number>
bool toggleMultiplier(Number& current, Number configured, Number fallback) {
    if (current > 1) {
        current = 1;
        return false;
    }
    current = configured > 1 ? configured : fallback;
    return true;
}

template <std::size_t Count = 10, const auto& Keys = shortcutKeys, const auto& Names = shortcutNames>
class Shortcuts {
public:
    void readSettings(const openrac::Mod& mod) {
        for (std::size_t index = 0; index < bindings.size(); ++index) {
            bindings[index] = openrac::bind_from_name(mod.setting<std::string>(Keys[index]));
        }
    }

    void install(const openrac::Mod& mod) {
        if (!mod.on_overlay([](void* self, const openrac_overlay* overlay) {
                static_cast<Shortcuts*>(self)->draw(*overlay);
            }, this)) {
            throw openrac::Error("Cannot register cheat notifications");
        }
    }

    // With `line`, for where OpenRAC draws no overlay of a mod (a match, which it calls a loading): the
    // notice goes on the line it shows over any picture instead.
    template <class Toggle>
    void update(const openrac::Mod& mod, Toggle toggle, bool line = false) {
        if (lineShown && (!line || Clock::now() >= lineEnds)) {
            lineShown = false;
            mod.api().play_notice(mod.handle(), nullptr);
        }
        const auto input = mod.input();
        if (!input.focused() || input.overlay()) return;
        for (std::size_t index = 0; index < bindings.size(); ++index) {
            if (input.pressed(bindings[index])) {
                const bool active = toggle(index);
                if (!line) show(index, active);
                else say(mod, std::string(Names[index]) + (index == 0 ? active ? " RESUMED" : " PAUSED" : active ? " ON" : " OFF"));
            }
        }
    }

    void say(const openrac::Mod& mod, const std::string& text, int milliseconds = 2500) {
        lineShown = mod.api().play_notice(mod.handle(), text.c_str()) == OPENRAC_HOOK_OK;
        lineEnds = Clock::now() + std::chrono::milliseconds(milliseconds);
    }

private:
    using Clock = std::chrono::steady_clock;

    struct Notice {
        std::size_t index;
        bool active;
        Clock::time_point expires;
    };

    void show(std::size_t index, bool active) {
        const std::lock_guard<std::mutex> lock(noticeMutex);
        const auto existing = std::find_if(notices.begin(), notices.end(), [index](const Notice& notice) {
            return notice.index == index;
        });
        if (existing != notices.end()) notices.erase(existing);
        notices.push_front({index, active, Clock::now() + std::chrono::milliseconds(2500)});
        if (notices.size() > 3) notices.pop_back();
    }

    void draw(const openrac_overlay& overlay) {
        const std::lock_guard<std::mutex> lock(noticeMutex);
        const auto now = Clock::now();
        while (!notices.empty() && notices.back().expires <= now) notices.pop_back();

        constexpr float height = 11.0f;
        float y = 25.0f;
        for (const auto& notice : notices) {
            const char* name = Names[notice.index];
            const char* status = notice.index == 0
                ? (notice.active ? "RESUMED" : "PAUSED")
                : (notice.active ? "ON" : "OFF");
            const auto color = notice.active ? 0x76E0AEFFu : 0xFFBC78FFu;
            const auto nameWidth = overlay.text_width(overlay.context, height, name);
            const auto statusWidth = overlay.text_width(overlay.context, height, status);
            const auto width = nameWidth + statusWidth + 30.0f;
            const auto x = (512.0f - width) * 0.5f;
            overlay.rect(overlay.context, x, y, width, 24.0f, 0x121A26ECu);
            overlay.rect(overlay.context, x, y, 3.0f, 24.0f, color);
            overlay.text(overlay.context, x + 10.0f, y + 7.0f, height, 0xF7FAFFFFu, name);
            overlay.text(overlay.context, x + 21.0f + nameWidth, y + 7.0f, height, color, status);
            y += 28.0f;
        }
    }

    std::array<int, Count> bindings{};
    bool lineShown = false;
    Clock::time_point lineEnds{};
    std::mutex noticeMutex;
    std::deque<Notice> notices;
};

class JumpInput {
public:
    void sample(bool down, bool canBuffer, int bufferTicks) {
        if (down && !held) {
            repeatTicks = 0;
            if (canBuffer) bufferedTicks = bufferTicks;
        }
        held = down;
    }

    bool wantsBoost() {
        if (repeatTicks > 0) --repeatTicks;
        if (bufferedTicks > 0) --bufferedTicks;
        return repeatTicks == 0 && (held || bufferedTicks > 0);
    }

    void boosted(int ticks) {
        repeatTicks = ticks;
        bufferedTicks = 0;
    }

    void resetBoost() {
        repeatTicks = 0;
        bufferedTicks = 0;
    }

    bool held = false;

private:
    int repeatTicks = 0;
    int bufferedTicks = 0;
};

} // namespace cheat_controls
