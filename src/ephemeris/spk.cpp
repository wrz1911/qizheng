#include "ephemeris/spk.hpp"

#include <algorithm>
#include <bit>
#include <cerrno>
#include <cmath>
#include <cstring>
#include <fcntl.h>
#include <limits>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

namespace qizheng::detail {
namespace {

constexpr double kJ2000 = 2451545.0;
constexpr double kSecondsPerDay = 86400.0;
constexpr std::uint64_t kRecordSize = 1024;
constexpr int kMaxDepth = 16;

[[nodiscard]] std::string errno_message(const char* operation,
                                        std::string_view path) {
    return std::string(operation) + " failed for '" + std::string(path) +
           "': " + std::strerror(errno);
}

[[nodiscard]] bool near_integer(double value) noexcept {
    return std::isfinite(value) &&
           std::abs(value - std::round(value)) <= 1e-9;
}

[[nodiscard]] StateVector add(const StateVector& left,
                              const StateVector& right) noexcept {
    StateVector result;
    result.position.x = left.position.x + right.position.x;
    result.position.y = left.position.y + right.position.y;
    result.position.z = left.position.z + right.position.z;
    result.velocity.x = left.velocity.x + right.velocity.x;
    result.velocity.y = left.velocity.y + right.velocity.y;
    result.velocity.z = left.velocity.z + right.velocity.z;
    return result;
}

}  // namespace

SpkKernel::SpkKernel(SpkKernel&& other) noexcept
    : fd_(other.fd_),
      data_(other.data_),
      size_(other.size_),
      big_endian_(other.big_endian_),
      segments_(std::move(other.segments_)) {
    other.fd_ = -1;
    other.data_ = nullptr;
    other.size_ = 0;
}

SpkKernel& SpkKernel::operator=(SpkKernel&& other) noexcept {
    if (this == &other) {
        return *this;
    }
    if (data_ != nullptr) {
        ::munmap(const_cast<std::byte*>(data_), size_);
    }
    if (fd_ >= 0) {
        ::close(fd_);
    }
    fd_ = other.fd_;
    data_ = other.data_;
    size_ = other.size_;
    big_endian_ = other.big_endian_;
    segments_ = std::move(other.segments_);
    other.fd_ = -1;
    other.data_ = nullptr;
    other.size_ = 0;
    return *this;
}

SpkKernel::~SpkKernel() {
    if (data_ != nullptr) {
        ::munmap(const_cast<std::byte*>(data_), size_);
    }
    if (fd_ >= 0) {
        ::close(fd_);
    }
}

std::expected<SpkKernel, std::string>
SpkKernel::open(std::string_view path) {
    SpkKernel kernel;
    return kernel.initialize(path);
}

std::expected<SpkKernel, std::string>
SpkKernel::initialize(std::string_view path) {
    const std::string file_path(path);
    fd_ = ::open(file_path.c_str(), O_RDONLY | O_CLOEXEC);
    if (fd_ < 0) {
        return std::unexpected(errno_message("open", path));
    }
    struct stat status {};
    if (::fstat(fd_, &status) != 0) {
        const std::string message = errno_message("fstat", path);
        ::close(fd_);
        fd_ = -1;
        return std::unexpected(message);
    }
    if (status.st_size <= 0) {
        ::close(fd_);
        fd_ = -1;
        return std::unexpected("SPK file is empty: '" + file_path + "'");
    }
    size_ = static_cast<std::size_t>(status.st_size);
    void* mapping = ::mmap(nullptr, size_, PROT_READ, MAP_PRIVATE, fd_, 0);
    if (mapping == MAP_FAILED) {
        const std::string message = errno_message("mmap", path);
        ::close(fd_);
        fd_ = -1;
        size_ = 0;
        return std::unexpected(message);
    }
    data_ = static_cast<const std::byte*>(mapping);
    if (!read_header() || !read_summaries()) {
        return std::unexpected("invalid DAF/SPK file: '" + file_path + "'");
    }
    return std::move(*this);
}

bool SpkKernel::read_u32(std::uint64_t offset, std::uint32_t& out) const {
    if (offset > size_ || size_ - offset < sizeof(out)) {
        return false;
    }
    std::memcpy(&out, data_ + offset, sizeof(out));
    if (big_endian_) {
        out = std::byteswap(out);
    }
    return true;
}

bool SpkKernel::read_i32(std::uint64_t offset, std::int32_t& out) const {
    std::uint32_t value = 0;
    if (!read_u32(offset, value)) {
        return false;
    }
    out = static_cast<std::int32_t>(value);
    return true;
}

bool SpkKernel::read_f64(std::uint64_t offset, double& out) const {
    if (offset > size_ || size_ - offset < sizeof(out)) {
        return false;
    }
    std::uint64_t bits = 0;
    std::memcpy(&bits, data_ + offset, sizeof(bits));
    if (big_endian_) {
        bits = std::byteswap(bits);
    }
    std::memcpy(&out, &bits, sizeof(out));
    return true;
}

bool SpkKernel::read_f64_word(std::int64_t word, double& out) const {
    if (word <= 0) {
        return false;
    }
    return read_f64(static_cast<std::uint64_t>(word - 1) * 8, out);
}

bool SpkKernel::read_header() {
    if (size_ < kRecordSize) {
        return false;
    }
    const std::string_view id(reinterpret_cast<const char*>(data_), 8);
    if (!id.starts_with("DAF/SPK")) {
        return false;
    }
    std::uint32_t nd = 0;
    std::uint32_t ni = 0;
    if (!read_u32(8, nd) || !read_u32(12, ni) || nd != 2 || ni != 6) {
        return false;
    }
    const std::string_view format(
        reinterpret_cast<const char*>(data_ + 88), 8);
    if (format.starts_with("LTL-IEEE")) {
        big_endian_ = false;
    } else if (format.starts_with("BIG-IEEE")) {
        big_endian_ = true;
    } else {
        return false;
    }
    return true;
}

bool SpkKernel::read_summaries() {
    std::uint32_t first_record = 0;
    if (!read_u32(76, first_record) || first_record == 0) {
        return false;
    }

    segments_.clear();
    std::uint32_t record = first_record;
    int record_count = 0;
    while (record != 0) {
        if (++record_count > 1'000'000) {
            return false;
        }
        const std::uint64_t base =
            static_cast<std::uint64_t>(record - 1) * kRecordSize;
        if (base + kRecordSize > size_) {
            return false;
        }
        double next = 0.0;
        double previous = 0.0;
        double count = 0.0;
        if (!read_f64(base, next) || !read_f64(base + 8, previous) ||
            !read_f64(base + 16, count)) {
            return false;
        }
        (void)previous;
        if (!near_integer(next) || !near_integer(count) || count < 0.0 ||
            count > 25.0) {
            return false;
        }
        const int summary_count = static_cast<int>(std::llround(count));
        for (int i = 0; i < summary_count; ++i) {
            const std::uint64_t offset =
                base + 24 + static_cast<std::uint64_t>(i) * 40;
            Segment segment;
            std::uint32_t start_word = 0;
            std::uint32_t end_word = 0;
            std::uint32_t target = 0;
            std::uint32_t center = 0;
            std::uint32_t frame = 0;
            std::uint32_t type = 0;
            if (!read_f64(offset, segment.start_second) ||
                !read_f64(offset + 8, segment.end_second) ||
                !read_u32(offset + 16, target) ||
                !read_u32(offset + 20, center) ||
                !read_u32(offset + 24, frame) ||
                !read_u32(offset + 28, type) ||
                !read_u32(offset + 32, start_word) ||
                !read_u32(offset + 36, end_word)) {
                return false;
            }
            if (target > static_cast<std::uint32_t>(
                             std::numeric_limits<std::int32_t>::max()) ||
                center > static_cast<std::uint32_t>(
                             std::numeric_limits<std::int32_t>::max()) ||
                frame > static_cast<std::uint32_t>(
                            std::numeric_limits<std::int32_t>::max()) ||
                type > static_cast<std::uint32_t>(
                           std::numeric_limits<std::int32_t>::max())) {
                return false;
            }
            segment.target = static_cast<std::int32_t>(target);
            segment.center = static_cast<std::int32_t>(center);
            segment.frame = static_cast<std::int32_t>(frame);
            segment.type = static_cast<std::int32_t>(type);
            segment.start_word = static_cast<std::int64_t>(start_word);
            segment.end_word = static_cast<std::int64_t>(end_word);
            if (segment.start_word <= 0 ||
                segment.end_word < segment.start_word) {
                return false;
            }
            if (!std::isfinite(segment.start_second) ||
                !std::isfinite(segment.end_second) ||
                segment.end_second < segment.start_second) {
                return false;
            }
            segments_.push_back(segment);
        }
        if (!std::isfinite(next) || next < 0.0 ||
            next > static_cast<double>(
                       std::numeric_limits<std::uint32_t>::max())) {
            return false;
        }
        record = static_cast<std::uint32_t>(std::llround(next));
    }
    return !segments_.empty();
}

std::expected<StateVector, std::string>
SpkKernel::segment_state(const Segment& segment, double jd_tdb) const {
    if (segment.type != 2) {
        return std::unexpected("unsupported SPK data type " +
                               std::to_string(segment.type));
    }

    double init = 0.0;
    double interval_length = 0.0;
    double record_size_double = 0.0;
    double interval_count_double = 0.0;
    if (!read_f64_word(segment.end_word - 3, init) ||
        !read_f64_word(segment.end_word - 2, interval_length) ||
        !read_f64_word(segment.end_word - 1, record_size_double) ||
        !read_f64_word(segment.end_word, interval_count_double)) {
        return std::unexpected("truncated SPK segment");
    }
    if (!std::isfinite(init) || !std::isfinite(interval_length) ||
        !(interval_length > 0.0) ||
        !near_integer(record_size_double) ||
        !near_integer(interval_count_double) ||
        record_size_double < 5.0 || interval_count_double < 1.0) {
        return std::unexpected("invalid SPK Type 2 metadata");
    }

    const double seconds = (jd_tdb - kJ2000) * kSecondsPerDay;
    if (seconds < segment.start_second || seconds > segment.end_second) {
        return std::unexpected("requested TDB epoch is outside SPK segment");
    }

    const auto coefficient_count =
        static_cast<std::uint64_t>(std::llround((record_size_double - 2.0) /
                                                3.0));
    if (!near_integer((record_size_double - 2.0) / 3.0) ||
        coefficient_count < 2) {
        return std::unexpected("invalid SPK Type 2 coefficient count");
    }
    const auto interval_count =
        static_cast<std::uint64_t>(std::llround(interval_count_double));
    const auto record_words = static_cast<std::uint64_t>(
        std::llround(record_size_double));
    if (interval_count == 0 ||
        interval_count >
            std::numeric_limits<std::uint64_t>::max() / record_words) {
        return std::unexpected("invalid SPK Type 2 interval count");
    }
    if (segment.end_word - segment.start_word + 1 < 4) {
        return std::unexpected("SPK Type 2 segment has no metadata");
    }
    const std::uint64_t data_words = interval_count * record_words;
    const auto available_words = static_cast<std::uint64_t>(
        segment.end_word - segment.start_word + 1 - 4);
    if (data_words != available_words) {
        return std::unexpected("SPK Type 2 segment length mismatch");
    }

    const double offset = seconds - init;
    const double span = interval_length * static_cast<double>(interval_count);
    if (!std::isfinite(offset) || !std::isfinite(span) || offset < 0.0 ||
        offset > span) {
        return std::unexpected("SPK Type 2 epoch is outside coefficient span");
    }
    std::uint64_t index =
        static_cast<std::uint64_t>(std::floor(offset / interval_length));
    double local_offset = offset - static_cast<double>(index) * interval_length;
    if (index >= interval_count) {
        index = interval_count - 1;
        local_offset = interval_length;
    }
    const double s = 2.0 * local_offset / interval_length - 1.0;
    const double two_s = 2.0 * s;
    const std::uint64_t interval_word =
        static_cast<std::uint64_t>(segment.start_word) + index * record_words;
    const std::uint64_t first_coefficient_word = interval_word + 2;

    StateVector result;
    double* values[3] = {&result.position.x, &result.position.y,
                         &result.position.z};
    double* rates[3] = {&result.velocity.x, &result.velocity.y,
                        &result.velocity.z};
    for (std::uint64_t component = 0; component < 3; ++component) {
        const std::uint64_t base =
            first_coefficient_word + component * coefficient_count;
        double w0 = 0.0;
        double w1 = 0.0;
        std::vector<double> wlist;
        wlist.reserve(coefficient_count);
        for (std::uint64_t k = coefficient_count; k-- > 1;) {
            double coefficient = 0.0;
            if (!read_f64_word(
                    static_cast<std::int64_t>(base + k), coefficient)) {
                return std::unexpected("truncated SPK Type 2 coefficients");
            }
            const double w2 = w1;
            w1 = w0;
            w0 = coefficient + (two_s * w1 - w2);
            wlist.push_back(w1);
        }
        double constant = 0.0;
        if (!read_f64_word(static_cast<std::int64_t>(base), constant)) {
            return std::unexpected("truncated SPK Type 2 constant term");
        }
        *values[component] = constant + (s * w0 - w1);

        double dw0 = 0.0;
        double dw1 = 0.0;
        for (const double w : wlist) {
            const double dw2 = dw1;
            dw1 = dw0;
            dw0 = 2.0 * w + dw1 * two_s - dw2;
        }
        *rates[component] =
            (w0 + s * dw0 - dw1) * 2.0 / interval_length * kSecondsPerDay;
    }
    return result;
}

std::expected<StateVector, std::string>
SpkKernel::barycentric_state(int target, double jd_tdb) const {
    std::vector<int> stack;
    return barycentric_state_impl(target, jd_tdb, 0, stack);
}

std::expected<StateVector, std::string>
SpkKernel::barycentric_state_impl(int target, double jd_tdb, int depth,
                                  std::vector<int>& stack) const {
    if (target == 0) {
        return StateVector{};
    }
    if (depth > kMaxDepth) {
        return std::unexpected("SPK center chain is too deep");
    }
    if (std::find(stack.begin(), stack.end(), target) != stack.end()) {
        return std::unexpected("SPK center chain contains a cycle");
    }
    stack.push_back(target);

    const double seconds = (jd_tdb - kJ2000) * kSecondsPerDay;
    std::string last_error;
    for (const Segment& segment : segments_) {
        if (segment.target != target) {
            continue;
        }
        if (seconds < segment.start_second ||
            seconds > segment.end_second) {
            continue;
        }
        const auto center =
            barycentric_state_impl(segment.center, jd_tdb, depth + 1, stack);
        if (!center) {
            last_error = center.error();
            continue;
        }
        const auto relative = segment_state(segment, jd_tdb);
        if (!relative) {
            last_error = relative.error();
            continue;
        }
        stack.pop_back();
        return add(*center, *relative);
    }
    stack.pop_back();
    if (!last_error.empty()) {
        return std::unexpected(last_error);
    }
    return std::unexpected("no SPK segment covers target " +
                           std::to_string(target) + " at the requested epoch");
}

}  // namespace qizheng::detail
