#include "lap_input.hpp"

#include <cmath>
#include <cstdint>
#include <string>

#include <nlohmann/json.hpp>
#include <xkbcommon/xkbcommon.h>

#include "libliui/core/input.hpp"

namespace qizheng::app {

libliui_result inject_lap_input(libliui::core::Window& window,
                                std::string_view event_json) {
    try {
        const nlohmann::json event = nlohmann::json::parse(event_json);
        if (!event.is_object() || !event.contains("type") ||
            !event["type"].is_string()) {
            return LIBLIUI_RESULT_INVALID_ARGUMENT;
        }
        const std::string type = event["type"].get<std::string>();

        if (type == "pointer") {
            libliui::core::PointerEvent pointer;
            const std::string phase =
                event.value("phase", std::string("move"));
            if (phase == "enter") {
                pointer.type = libliui::core::PointerEventType::enter;
            } else if (phase == "leave") {
                pointer.type = libliui::core::PointerEventType::leave;
            } else if (phase == "move" || phase == "motion") {
                pointer.type = libliui::core::PointerEventType::move;
            } else if (phase == "press") {
                pointer.type = libliui::core::PointerEventType::press;
            } else if (phase == "release") {
                pointer.type = libliui::core::PointerEventType::release;
            } else if (phase == "scroll") {
                pointer.type = libliui::core::PointerEventType::scroll;
            } else if (phase == "relative_motion") {
                pointer.type =
                    libliui::core::PointerEventType::relative_motion;
            } else {
                return LIBLIUI_RESULT_INVALID_ARGUMENT;
            }
            const double x = event.value("x", 0.0);
            const double y = event.value("y", 0.0);
            const double scroll_x = event.value("scroll_x", 0.0);
            const double scroll_y = event.value("scroll_y", 0.0);
            if (!std::isfinite(x) || !std::isfinite(y) ||
                !std::isfinite(scroll_x) || !std::isfinite(scroll_y)) {
                return LIBLIUI_RESULT_INVALID_ARGUMENT;
            }
            pointer.x = static_cast<float>(x);
            pointer.y = static_cast<float>(y);
            pointer.scroll_x = static_cast<float>(scroll_x);
            pointer.scroll_y = static_cast<float>(scroll_y);
            pointer.time = event.value("time", 0u);
            pointer.wheel = event.value("wheel", false);
            pointer.stop = event.value("stop", false);
            pointer.cancelled = event.value("cancelled", false);
            pointer.mods = event.value("mods", 0u);
            pointer.click_count = event.value("click_count", 0u);
            pointer.double_click = event.value("double_click", false);
            const double relative_x = event.value("relative_x", 0.0);
            const double relative_y = event.value("relative_y", 0.0);
            if (!std::isfinite(relative_x) ||
                !std::isfinite(relative_y)) {
                return LIBLIUI_RESULT_INVALID_ARGUMENT;
            }
            pointer.relative_x = static_cast<float>(relative_x);
            pointer.relative_y = static_cast<float>(relative_y);
            if (event.contains("button")) {
                if (!event["button"].is_string()) {
                    return LIBLIUI_RESULT_INVALID_ARGUMENT;
                }
                const std::string button =
                    event["button"].get<std::string>();
                if (button == "left") {
                    pointer.button =
                        libliui::core::PointerButton::left;
                } else if (button == "right") {
                    pointer.button =
                        libliui::core::PointerButton::right;
                } else if (button == "middle") {
                    pointer.button =
                        libliui::core::PointerButton::middle;
                } else {
                    return LIBLIUI_RESULT_INVALID_ARGUMENT;
                }
            }
            const auto result = window.inject_pointer(pointer);
            return result ? LIBLIUI_RESULT_OK : result.error().code;
        }

        if (type == "key") {
            libliui::core::KeyEvent key;
            const std::string phase =
                event.value("phase", std::string("press"));
            if (phase != "press" && phase != "release") {
                return LIBLIUI_RESULT_INVALID_ARGUMENT;
            }
            key.pressed = phase == "press";
            std::uint32_t keysym = event.value("keysym", 0u);
            if (keysym == 0u && event.contains("key")) {
                if (!event["key"].is_string()) {
                    return LIBLIUI_RESULT_INVALID_ARGUMENT;
                }
                const std::string name = event["key"].get<std::string>();
                keysym = xkb_keysym_from_name(
                    name.c_str(), XKB_KEYSYM_CASE_INSENSITIVE);
                if (keysym == XKB_KEY_NoSymbol) {
                    return LIBLIUI_RESULT_INVALID_ARGUMENT;
                }
            }
            key.keysym = keysym;
            key.mods = event.value("mods", 0u);
            key.serial = event.value("serial", 0u);
            key.repeat = event.value("repeat", false);
            const std::string text =
                event.value("text", std::string());
            key.text = text;
            const auto result = window.inject_key(key);
            return result ? LIBLIUI_RESULT_OK : result.error().code;
        }

        if (type == "text" || type == "ime") {
            libliui::core::TextInputEvent input;
            const std::string fallback =
                type == "text"
                    ? event.value("text", std::string())
                    : std::string();
            const std::string commit =
                event.value("commit", fallback);
            const std::string preedit =
                event.value("preedit", std::string());
            input.preedit = preedit;
            input.preedit_cursor = event.value("preedit_cursor", -1);
            input.preedit_cursor_end =
                event.value("preedit_cursor_end", -1);
            input.commit = commit;
            input.delete_before = event.value("delete_before", 0u);
            input.delete_after = event.value("delete_after", 0u);
            input.action = event.value("action", 0u);
            input.action_serial = event.value("action_serial", 0u);
            const auto result = window.inject_text_input(input);
            return result ? LIBLIUI_RESULT_OK : result.error().code;
        }

        if (type == "touch") {
            libliui::core::TouchEvent touch;
            const std::string phase =
                event.value("phase", std::string("move"));
            if (phase == "down") {
                touch.type = libliui::core::TouchEventType::down;
            } else if (phase == "move") {
                touch.type = libliui::core::TouchEventType::move;
            } else if (phase == "up") {
                touch.type = libliui::core::TouchEventType::up;
            } else if (phase == "cancel") {
                touch.type = libliui::core::TouchEventType::cancel;
            } else {
                return LIBLIUI_RESULT_INVALID_ARGUMENT;
            }
            if (event.contains("id")) {
                if (!event["id"].is_number_integer()) {
                    return LIBLIUI_RESULT_INVALID_ARGUMENT;
                }
                const std::int64_t id = event["id"].get<std::int64_t>();
                if (id < 0 || id > 4294967295LL) {
                    return LIBLIUI_RESULT_INVALID_ARGUMENT;
                }
                touch.id = static_cast<std::uint32_t>(id);
            }
            const double x = event.value("x", 0.0);
            const double y = event.value("y", 0.0);
            if (!std::isfinite(x) || !std::isfinite(y)) {
                return LIBLIUI_RESULT_INVALID_ARGUMENT;
            }
            touch.x = static_cast<float>(x);
            touch.y = static_cast<float>(y);
            touch.serial = event.value("serial", 0u);
            touch.time = event.value("time", 0u);
            const auto result = window.inject_touch(touch);
            return result ? LIBLIUI_RESULT_OK : result.error().code;
        }
        return LIBLIUI_RESULT_UNSUPPORTED;
    } catch (...) {
        return LIBLIUI_RESULT_INVALID_ARGUMENT;
    }
}

}  // namespace qizheng::app
