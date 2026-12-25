#include "lap_frame.hpp"

#include <cstdlib>
#include <cstring>
#include <string>
#include <utility>

#include <nlohmann/json.hpp>

namespace qizheng::app {
namespace {

[[nodiscard]] std::string base64_encode(const std::uint8_t* data,
                                        std::size_t size) {
    static constexpr char kAlphabet[] =
        "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";
    std::string encoded;
    encoded.reserve((size + 2u) / 3u * 4u);
    std::size_t index = 0;
    while (index + 2u < size) {
        const std::uint32_t value =
            (static_cast<std::uint32_t>(data[index]) << 16) |
            (static_cast<std::uint32_t>(data[index + 1]) << 8) |
            static_cast<std::uint32_t>(data[index + 2]);
        encoded.push_back(kAlphabet[(value >> 18) & 63u]);
        encoded.push_back(kAlphabet[(value >> 12) & 63u]);
        encoded.push_back(kAlphabet[(value >> 6) & 63u]);
        encoded.push_back(kAlphabet[value & 63u]);
        index += 3u;
    }
    const std::size_t remaining = size - index;
    if (remaining == 0u) {
        return encoded;
    }
    std::uint32_t value = static_cast<std::uint32_t>(data[index]) << 16;
    if (remaining == 2u) {
        value |= static_cast<std::uint32_t>(data[index + 1]) << 8;
    }
    encoded.push_back(kAlphabet[(value >> 18) & 63u]);
    encoded.push_back(kAlphabet[(value >> 12) & 63u]);
    encoded.push_back(remaining == 2u ? kAlphabet[(value >> 6) & 63u] : '=');
    encoded.push_back('=');
    return encoded;
}

[[nodiscard]] bool write_json(char** out_json,
                              const nlohmann::json& value) {
    const std::string text = value.dump();
    char* copy = static_cast<char*>(std::malloc(text.size() + 1u));
    if (copy == nullptr) {
        return false;
    }
    std::memcpy(copy, text.data(), text.size() + 1u);
    *out_json = copy;
    return true;
}

}  // namespace

LapFrameSnapshot::~LapFrameSnapshot() {
    detach();
}

bool LapFrameSnapshot::attach(libliui_agency_world* world) {
    if (world == nullptr) {
        return false;
    }
    if (world_ != nullptr) {
        detach();
    }
    if (libliui_agency_world_set_render_handler_ex(
            world, &LapFrameSnapshot::on_render, this) !=
        LIBLIUI_RESULT_OK) {
        return false;
    }
    world_ = world;
    wanted_ = false;
    return true;
}

void LapFrameSnapshot::detach() noexcept {
    if (world_ != nullptr) {
        (void)libliui_agency_world_set_render_handler_ex(world_, nullptr,
                                                         nullptr);
        world_ = nullptr;
    }
    wanted_ = false;
}

void LapFrameSnapshot::set_refresh(std::function<void()> refresh) {
    refresh_ = std::move(refresh);
}

bool LapFrameSnapshot::attached() const noexcept {
    return world_ != nullptr;
}

void LapFrameSnapshot::mark() noexcept {
    wanted_ = true;
}

bool LapFrameSnapshot::take_want() noexcept {
    if (!wanted_) {
        return false;
    }
    wanted_ = false;
    return true;
}

bool LapFrameSnapshot::has_frame() const noexcept {
    return width_ != 0 && height_ != 0 &&
           bgra_.size() ==
               static_cast<std::size_t>(width_) * height_ * 4u;
}

std::uint64_t LapFrameSnapshot::frame_generation() const noexcept {
    return frame_generation_;
}

void LapFrameSnapshot::set_frame(const std::uint8_t* pixels,
                                 std::uint32_t width,
                                 std::uint32_t height) {
    if (pixels == nullptr || width == 0 || height == 0) {
        return;
    }
    const std::size_t bytes =
        static_cast<std::size_t>(width) * height * 4u;
    bgra_.assign(pixels, pixels + bytes);
    width_ = width;
    height_ = height;
    ++frame_generation_;
}

libliui_result LIBLIUI_CALL LapFrameSnapshot::on_render(
    void* userdata, const char* params_json, char** out_json) {
    auto* self = static_cast<LapFrameSnapshot*>(userdata);
    if (self == nullptr || out_json == nullptr || self->world_ == nullptr) {
        return LIBLIUI_RESULT_INVALID_STATE;
    }
    *out_json = nullptr;
    self->wanted_ = true;
    if (self->refresh_) {
        self->refresh_();
    }
    if (!self->has_frame()) {
        return LIBLIUI_RESULT_INVALID_STATE;
    }

    std::string format = "bgra8";
    std::string transport = "auto";
    try {
        const nlohmann::json params =
            nlohmann::json::parse(params_json != nullptr ? params_json
                                                         : "{}");
        if (!params.is_object()) {
            return LIBLIUI_RESULT_INVALID_ARGUMENT;
        }
        if (params.contains("format")) {
            if (!params["format"].is_string()) {
                return LIBLIUI_RESULT_INVALID_ARGUMENT;
            }
            format = params["format"].get<std::string>();
        }
        if (params.contains("transport")) {
            if (!params["transport"].is_string()) {
                return LIBLIUI_RESULT_INVALID_ARGUMENT;
            }
            transport = params["transport"].get<std::string>();
        }
    } catch (...) {
        return LIBLIUI_RESULT_INVALID_ARGUMENT;
    }
    if (format != "bgra8") {
        return LIBLIUI_RESULT_UNSUPPORTED;
    }
    if (transport != "auto" && transport != "inline" &&
        transport != "artifact") {
        return LIBLIUI_RESULT_INVALID_ARGUMENT;
    }
    return self->emit(out_json, format, transport, self->bgra_);
}

libliui_result LapFrameSnapshot::emit(
    char** out_json, std::string_view format, std::string_view transport,
    const std::vector<std::uint8_t>& bytes) const {
    if (out_json == nullptr || world_ == nullptr) {
        return LIBLIUI_RESULT_INVALID_ARGUMENT;
    }
    *out_json = nullptr;
    const std::size_t encoded_size = (bytes.size() + 2u) / 3u * 4u;
    const bool use_artifact =
        transport == "artifact" ||
        (transport == "auto" && encoded_size > (2u << 20));

    nlohmann::json result{
        {"width", width_},
        {"height", height_},
        {"encoding", format},
        {"frame_generation", frame_generation_},
    };
    if (use_artifact) {
        char* id = nullptr;
        const libliui_result stored = libliui_agency_world_put_blob(
            world_, bytes.data(), bytes.size(), "image/bgra8", &id);
        if (stored != LIBLIUI_RESULT_OK || id == nullptr) {
            if (id != nullptr) {
                libliui_agency_string_free(id);
            }
            return stored != LIBLIUI_RESULT_OK ? stored
                                               : LIBLIUI_RESULT_INTERNAL;
        }
        const std::string id_string(id);
        libliui_agency_string_free(id);
        result["transport"] = "artifact";
        result["artifact"] = {{"id", id_string},
                              {"size", bytes.size()},
                              {"media_type", "image/bgra8"}};
        result["artifact_id"] = id_string;
    } else {
        result["transport"] = "inline";
        result["image_base64"] = base64_encode(bytes.data(), bytes.size());
    }
    return write_json(out_json, result) ? LIBLIUI_RESULT_OK
                                        : LIBLIUI_RESULT_OUT_OF_MEMORY;
}

}  // namespace qizheng::app
