#pragma once

#include <cstddef>
#include <cstdint>
#include <expected>
#include <string>
#include <vector>

#include "qizheng/astro.hpp"

namespace qizheng::detail {

/// 只读的 DAF/SPK 文件视图；当前支持 little-endian SPK Type 2 段。
class SpkKernel {
public:
    SpkKernel(const SpkKernel&) = delete;
    SpkKernel& operator=(const SpkKernel&) = delete;
    SpkKernel(SpkKernel&& other) noexcept;
    SpkKernel& operator=(SpkKernel&& other) noexcept;
    ~SpkKernel();

    [[nodiscard]] static std::expected<SpkKernel, std::string>
    open(std::string_view path);

    /// 返回 target 相对太阳系质心（0）的 TDB 状态。
    [[nodiscard]] std::expected<StateVector, std::string>
    barycentric_state(int target, double jd_tdb) const;

private:
    struct Segment {
        std::int32_t target = 0;
        std::int32_t center = 0;
        std::int32_t frame = 0;
        std::int32_t type = 0;
        std::int64_t start_word = 0;
        std::int64_t end_word = 0;
        double start_second = 0.0;
        double end_second = 0.0;
    };

    SpkKernel() = default;

    [[nodiscard]] std::expected<SpkKernel, std::string>
    initialize(std::string_view path);
    [[nodiscard]] bool read_header();
    [[nodiscard]] bool read_summaries();
    [[nodiscard]] std::expected<StateVector, std::string>
    segment_state(const Segment& segment, double jd_tdb) const;
    [[nodiscard]] std::expected<StateVector, std::string>
    barycentric_state_impl(int target, double jd_tdb, int depth,
                           std::vector<int>& stack) const;

    [[nodiscard]] bool read_u32(std::uint64_t offset,
                                std::uint32_t& out) const;
    [[nodiscard]] bool read_i32(std::uint64_t offset,
                                std::int32_t& out) const;
    [[nodiscard]] bool read_f64(std::uint64_t offset, double& out) const;
    [[nodiscard]] bool read_f64_word(std::int64_t word, double& out) const;

    int fd_ = -1;
    const std::byte* data_ = nullptr;
    std::size_t size_ = 0;
    bool big_endian_ = false;
    std::vector<Segment> segments_;
};

}  // namespace qizheng::detail
