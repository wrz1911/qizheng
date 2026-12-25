#pragma once

#include <cstdint>
#include <functional>
#include <string_view>
#include <vector>

#include "libliui/agency/agency.h"

namespace qizheng::app {

/// LAP render.snapshot 提供器：缓存最近一帧 BGRA8，支持 inline 与 blob artifact。
class LapFrameSnapshot {
public:
    LapFrameSnapshot() = default;
    ~LapFrameSnapshot();

    LapFrameSnapshot(const LapFrameSnapshot&) = delete;
    LapFrameSnapshot& operator=(const LapFrameSnapshot&) = delete;

    [[nodiscard]] bool attach(libliui_agency_world* world);
    void detach() noexcept;
    void set_refresh(std::function<void()> refresh);

    [[nodiscard]] bool attached() const noexcept;
    void mark() noexcept;
    [[nodiscard]] bool take_want() noexcept;
    [[nodiscard]] bool has_frame() const noexcept;
    [[nodiscard]] std::uint64_t frame_generation() const noexcept;
    void set_frame(const std::uint8_t* pixels, std::uint32_t width,
                   std::uint32_t height);

private:
    static libliui_result LIBLIUI_CALL on_render(void* userdata,
                                                 const char* params_json,
                                                 char** out_json);
    [[nodiscard]] libliui_result emit(
        char** out_json, std::string_view format, std::string_view transport,
        const std::vector<std::uint8_t>& bytes) const;

    libliui_agency_world* world_ = nullptr;
    std::function<void()> refresh_;
    bool wanted_ = false;
    std::vector<std::uint8_t> bgra_;
    std::uint32_t width_ = 0;
    std::uint32_t height_ = 0;
    std::uint64_t frame_generation_ = 0;
};

}  // namespace qizheng::app
