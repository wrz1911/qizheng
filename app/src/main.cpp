#include <algorithm>
#include <atomic>
#include <cerrno>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <thread>
#include <utility>
#include <vector>

#include <png.h>

#include "libliui/core/application.hpp"
#include "libliui/core/canvas.hpp"
#include "libliui/core/input.hpp"
#include "libliui/core/window.hpp"
#include "libliui/ui/theme.hpp"
#include "libliui/xun.hpp"

#include "qizheng/chart.hpp"
#include "qizheng/ephemeris/jpl.hpp"
#include "qizheng/ganzhi.hpp"

#include "interaction.hpp"
#include "scene.hpp"
#include "time_input.hpp"
#include "view_model.hpp"

#ifndef QIZHENG_DEFAULT_EPHEMERIS
#define QIZHENG_DEFAULT_EPHEMERIS "data/de440s.bsp"
#endif

namespace {

using libliui::core::Application;
using libliui::core::Backend;
using libliui::core::Canvas;
using libliui::core::Window;
using qizheng::EarthlyBranch;

struct Options {
    std::string ephemeris = QIZHENG_DEFAULT_EPHEMERIS;
    double jd_tdb = 2461000.5;
    double jd_ut1 = 2461000.5;
    std::optional<qizheng::CivilDateTime> civil_time;
    qizheng::CivilTimeBasis civil_basis = qizheng::CivilTimeBasis::Utc;
    EarthlyBranch hour_branch = EarthlyBranch::Xu;
    qizheng::HeavenlyStem year_stem = qizheng::HeavenlyStem::Jia;
    EarthlyBranch year_branch = EarthlyBranch::Zi;
    EarthlyBranch month_branch = EarthlyBranch::Yin;
    qizheng::SelfPalaceModel self_palace =
        qizheng::SelfPalaceModel::Moon;
    std::string snapshot;
};

void print_usage(const char* program) {
    std::fprintf(
        stderr,
        "用法：%s [选项]\n"
        "  --ephemeris PATH   JPL DE SPK 文件（默认 %s）\n"
        "  --jd-tdb VALUE     星历 TDB 儒略日（默认 2461000.5）\n"
        "  --jd-ut1 VALUE     紫气 UT1 儒略日（默认 2461000.5）\n"
        "  --utc TIME         UTC 民用时（YYYY-MM-DDTHH:MM:SS），同时得到 TDB/UT1\n"
        "  --ut1 TIME         UT1 民用时（格式同上），同时得到 TDB/UT1\n"
        "  --hour-branch NAME 时支：zi/chou/yin/mao/chen/si/wu/wei/shen/you/xu/hai\n"
        "  --year-stem NAME   显式年干：jia/yi/bing/ding/wu/ji/geng/xin/ren/gui 或 甲/乙/丙/丁/戊/己/庚/辛/壬/癸\n"
        "  --year-branch NAME 显式年支（与 --year-stem 成对使用，默认 jia 与 zi）\n"
        "  --month-branch NAME 显式节气月支（默认 yin）\n"
        "  --self-palace NAME 身宫法：moon（太阴为身，默认）或 hour（生时逆酉）\n"
        "  --snapshot PATH    渲染一帧并保存 PNG 后退出\n"
        "  --help             显示本帮助\n"
        "  交互：←/→ 时支，↑/↓ 身法，[ / ] 年柱，, / . 月支。\n"
        "时间可用 --utc/--ut1 从一个民用时刻得到 TDB/UT1，或用 --jd-tdb/--jd-ut1\n"
        "分别给出；两组不可混用。UTC→UT1 使用 GoodStar ΔT 年表模型，\n"
        "IERS EOP/DUT1、时区与夏令时未实现；年柱、月支与时支为显式输入\n"
        "（可用快捷键调整）。\n",
        program, QIZHENG_DEFAULT_EPHEMERIS);
}

[[nodiscard]] bool parse_double(const char* text, double& out) {
    if (text == nullptr || *text == '\0') {
        return false;
    }
    errno = 0;
    char* end = nullptr;
    const double value = std::strtod(text, &end);
    if (errno != 0 || end == text || *end != '\0' ||
        !std::isfinite(value)) {
        return false;
    }
    out = value;
    return true;
}

[[nodiscard]] bool parse_branch(std::string_view text,
                                EarthlyBranch& out) {
    struct BranchName {
        const char* ascii;
        const char* han;
        EarthlyBranch branch;
    };
    constexpr BranchName names[] = {
        {"zi", "子", EarthlyBranch::Zi},
        {"chou", "丑", EarthlyBranch::Chou},
        {"yin", "寅", EarthlyBranch::Yin},
        {"mao", "卯", EarthlyBranch::Mao},
        {"chen", "辰", EarthlyBranch::Chen},
        {"si", "巳", EarthlyBranch::Si},
        {"wu", "午", EarthlyBranch::Wu},
        {"wei", "未", EarthlyBranch::Wei},
        {"shen", "申", EarthlyBranch::Shen},
        {"you", "酉", EarthlyBranch::You},
        {"xu", "戌", EarthlyBranch::Xu},
        {"hai", "亥", EarthlyBranch::Hai},
    };
    std::string lower{text};
    for (char& character : lower) {
        if (character >= 'A' && character <= 'Z') {
            character = static_cast<char>(character - 'A' + 'a');
        }
    }
    for (const BranchName& name : names) {
        if (lower == name.ascii || text == name.han) {
            out = name.branch;
            return true;
        }
    }
    return false;
}

[[nodiscard]] bool parse_stem(std::string_view text,
                              qizheng::HeavenlyStem& out) {
    struct StemName {
        const char* ascii;
        const char* han;
        qizheng::HeavenlyStem stem;
    };
    constexpr StemName names[] = {
        {"jia", "甲", qizheng::HeavenlyStem::Jia},
        {"yi", "乙", qizheng::HeavenlyStem::Yi},
        {"bing", "丙", qizheng::HeavenlyStem::Bing},
        {"ding", "丁", qizheng::HeavenlyStem::Ding},
        {"wu", "戊", qizheng::HeavenlyStem::Wu},
        {"ji", "己", qizheng::HeavenlyStem::Ji},
        {"geng", "庚", qizheng::HeavenlyStem::Geng},
        {"xin", "辛", qizheng::HeavenlyStem::Xin},
        {"ren", "壬", qizheng::HeavenlyStem::Ren},
        {"gui", "癸", qizheng::HeavenlyStem::Gui},
    };
    std::string lower{text};
    for (char& character : lower) {
        if (character >= 'A' && character <= 'Z') {
            character = static_cast<char>(character - 'A' + 'a');
        }
    }
    for (const StemName& name : names) {
        if (lower == name.ascii || text == name.han) {
            out = name.stem;
            return true;
        }
    }
    return false;
}

[[nodiscard]] bool parse_self_palace(std::string_view text,
                                     qizheng::SelfPalaceModel& out) {
    std::string lower{text};
    for (char& character : lower) {
        if (character >= 'A' && character <= 'Z') {
            character = static_cast<char>(character - 'A' + 'a');
        }
    }
    if (lower == "moon") {
        out = qizheng::SelfPalaceModel::Moon;
        return true;
    }
    if (lower == "hour" || lower == "hour-to-you") {
        out = qizheng::SelfPalaceModel::HourToYou;
        return true;
    }
    return false;
}

[[nodiscard]] bool parse_options(int argc, char** argv,
                                 Options& options) {
    bool year_stem_given = false;
    bool year_branch_given = false;
    bool jd_tdb_given = false;
    bool jd_ut1_given = false;
    bool time_given = false;
    for (int index = 1; index < argc; ++index) {
        const std::string_view argument{argv[index]};
        if (argument == "--help") {
            print_usage(argv[0]);
            std::exit(0);
        }
        if (argument == "--ephemeris") {
            if (++index >= argc) {
                return false;
            }
            options.ephemeris = argv[index];
        } else if (argument == "--jd-tdb") {
            if (++index >= argc ||
                !parse_double(argv[index], options.jd_tdb)) {
                return false;
            }
            jd_tdb_given = true;
        } else if (argument == "--jd-ut1") {
            if (++index >= argc ||
                !parse_double(argv[index], options.jd_ut1)) {
                return false;
            }
            jd_ut1_given = true;
        } else if (argument == "--utc" || argument == "--ut1") {
            if (++index >= argc || time_given) {
                return false;
            }
            auto parsed =
                qizheng::app::parse_civil_time(argv[index]);
            if (!parsed) {
                return false;
            }
            options.civil_time = *parsed;
            options.civil_basis =
                argument == "--utc" ? qizheng::CivilTimeBasis::Utc
                                    : qizheng::CivilTimeBasis::Ut1;
            time_given = true;
        } else if (argument == "--hour-branch") {
            if (++index >= argc ||
                !parse_branch(argv[index], options.hour_branch)) {
                return false;
            }
        } else if (argument == "--year-stem") {
            if (++index >= argc ||
                !parse_stem(argv[index], options.year_stem)) {
                return false;
            }
            year_stem_given = true;
        } else if (argument == "--year-branch") {
            if (++index >= argc ||
                !parse_branch(argv[index], options.year_branch)) {
                return false;
            }
            year_branch_given = true;
        } else if (argument == "--month-branch") {
            if (++index >= argc ||
                !parse_branch(argv[index], options.month_branch)) {
                return false;
            }
        } else if (argument == "--self-palace") {
            if (++index >= argc ||
                !parse_self_palace(argv[index], options.self_palace)) {
                return false;
            }
        } else if (argument == "--snapshot") {
            if (++index >= argc) {
                return false;
            }
            options.snapshot = argv[index];
        } else {
            return false;
        }
    }
    if (year_stem_given != year_branch_given) {
        return false;
    }
    if (time_given && (jd_tdb_given || jd_ut1_given)) {
        return false;
    }
    if (!qizheng::sixty_cycle_index(options.year_stem,
                                    options.year_branch)) {
        return false;
    }
    return true;
}

void print_libliui_error(const char* label,
                         const libliui::core::Error& error) {
    std::fprintf(stderr, "%s: %.*s\n", label,
                 static_cast<int>(error.message.size()),
                 error.message.data());
}

[[nodiscard]] bool save_png_bgra(const std::string& path,
                                 std::uint32_t width,
                                 std::uint32_t height,
                                 std::span<const std::uint8_t> bgra) {
    if (width == 0 || height == 0 ||
        bgra.size() !=
            static_cast<std::size_t>(width) * height * 4u) {
        return false;
    }
    const std::size_t pixels =
        static_cast<std::size_t>(width) * height;
    std::vector<png_byte> rgba(pixels * 4u);
    for (std::size_t index = 0; index < pixels; ++index) {
        const std::uint8_t* source = bgra.data() + index * 4u;
        const unsigned alpha = source[3];
        auto channel = [alpha](std::uint8_t value) {
            if (alpha == 0) {
                return static_cast<png_byte>(0);
            }
            if (alpha == 255) {
                return static_cast<png_byte>(value);
            }
            const unsigned straight =
                (static_cast<unsigned>(value) * 255u + alpha / 2u) /
                alpha;
            return static_cast<png_byte>(std::min(255u, straight));
        };
        png_byte* target = rgba.data() + index * 4u;
        target[0] = channel(source[2]);
        target[1] = channel(source[1]);
        target[2] = channel(source[0]);
        target[3] = static_cast<png_byte>(alpha);
    }

    png_image image{};
    image.version = PNG_IMAGE_VERSION;
    image.width = width;
    image.height = height;
    image.format = PNG_FORMAT_RGBA;
    if (!png_image_write_to_file(&image, path.c_str(), 0, rgba.data(), 0,
                                 nullptr)) {
        std::fprintf(stderr, "PNG 写入失败: %s\n", image.message);
        return false;
    }
    return true;
}

}  // namespace

int main(int argc, char** argv) {
    Options options;
    if (!parse_options(argc, argv, options)) {
        print_usage(argv[0]);
        return 2;
    }

    auto ephemeris =
        qizheng::ephemeris::JplEphemeris::open(options.ephemeris);
    if (!ephemeris) {
        std::fprintf(stderr, "打开星历失败: %s\n",
                     ephemeris.error().c_str());
        return 1;
    }
    qizheng::ChartOptions chart_options;
    chart_options.self_palace_model = options.self_palace;
    double jd_tdb = options.jd_tdb;
    double jd_ut1 = options.jd_ut1;
    std::string time_source;
    if (options.civil_time) {
        const auto resolved = qizheng::app::resolve_civil_time(
            *options.civil_time, options.civil_basis);
        if (!resolved) {
            std::fprintf(stderr, "时间输入失败: %s\n",
                         resolved.error().c_str());
            return 2;
        }
        jd_tdb = resolved->jd_tdb;
        jd_ut1 = resolved->jd_ut1;
        time_source =
            std::string(options.civil_basis ==
                                qizheng::CivilTimeBasis::Utc
                            ? "UTC "
                            : "UT1 ") +
            qizheng::app::format_civil_time(*options.civil_time);
    }
    qizheng::ChartRequest request{
        jd_tdb, jd_ut1, options.hour_branch, chart_options};
    const std::string ephemeris_name =
        std::filesystem::path(options.ephemeris).filename().string();
    const std::string footer_prefix =
        (time_source.empty() ? std::string{} : time_source + " · ") +
        "星历 " + ephemeris_name + " · ";
    qizheng::app::RuleInput rule_input{
        options.year_stem, options.year_branch, options.month_branch};
    auto view = qizheng::app::make_chart_view_model(
        *ephemeris, request, rule_input);
    if (!view) {
        std::fprintf(stderr, "排盘失败: %s\n", view.error().c_str());
        return 1;
    }
    view->footer = footer_prefix + view->footer;
    libliui::xun::Scene scene = qizheng::app::build_scene(*view);

    auto application = Application::create(Backend::Wayland);
    if (!application) {
        print_libliui_error("创建应用失败", application.error());
        return 1;
    }
    auto theme =
        libliui::ui::Theme::create(libliui::ui::ThemeKind::dark);
    if (!theme) {
        print_libliui_error("创建主题失败", theme.error());
        return 1;
    }
    auto engine = libliui::xun::Engine::create();
    if (!engine) {
        print_libliui_error("创建 Xun 引擎失败", engine.error());
        return 1;
    }

    libliui::xun::DrawResources resources;
    if (!qizheng::app::register_chart_leaves(resources, *view, *theme)) {
        std::fprintf(stderr, "注册命盘叶子失败\n");
        return 1;
    }

    auto rebuild_view = [&]() -> bool {
        auto next =
            qizheng::app::make_chart_view_model(
                *ephemeris, request, rule_input);
        if (!next) {
            std::fprintf(stderr, "排盘失败: %s\n",
                         next.error().c_str());
            return false;
        }
        next->footer = footer_prefix + next->footer;
        *view = std::move(*next);
        scene = qizheng::app::build_scene(*view);
        return true;
    };

    const bool snapshot = !options.snapshot.empty();
    std::vector<std::uint8_t> captured;
    std::uint32_t captured_width = 0;
    std::uint32_t captured_height = 0;
    std::atomic<bool> capture_done{false};
    bool capture_requested = false;
    bool draw_ok = true;
    std::optional<Window> window;

    Window::Callbacks callbacks;
    callbacks.frame = [&](Canvas& canvas) {
        if (!draw_ok) {
            return;
        }
        const auto size = canvas.size();
        if (!size) {
            draw_ok = false;
            return;
        }
        const auto background =
            theme->color(libliui::ui::ThemeColor::bg);
        if (!background) {
            draw_ok = false;
            return;
        }
        if (!canvas.fill_rect(
                {0.0f, 0.0f, size->width, size->height}, *background)) {
            draw_ok = false;
            return;
        }
        const auto plan = engine->solve(
            *theme, scene, {size->width, size->height});
        if (!plan) {
            print_libliui_error("布局失败", plan.error());
            draw_ok = false;
            return;
        }
        if (!libliui::xun::draw_plan(canvas.native_handle(), *plan,
                                     resources)) {
            std::fprintf(stderr, "绘制失败\n");
            draw_ok = false;
            return;
        }
        if (snapshot && !capture_requested && window) {
            auto requested = window->capture_next(
                [&](std::uint32_t width, std::uint32_t height,
                    std::span<const std::uint8_t> pixels) {
                    captured.assign(pixels.begin(), pixels.end());
                    captured_width = width;
                    captured_height = height;
                    capture_done.store(true, std::memory_order_release);
                });
            capture_requested = requested.has_value();
            if (!capture_requested) {
                print_libliui_error("请求捕获失败",
                                    requested.error());
                draw_ok = false;
            }
        }
    };
    callbacks.close = [&] {
        (void)application->stop();
    };
    callbacks.key = [&](const libliui::core::KeyEvent& event) {
        const bool chart_changed =
            qizheng::app::apply_chart_key(event, request);
        const bool rule_changed =
            qizheng::app::apply_rule_key(event, rule_input);
        if (!chart_changed && !rule_changed) {
            return;
        }
        if (!rebuild_view()) {
            return;
        }
        if (window) {
            (void)window->request_frame();
        }
    };

    auto created = Window::create(
        *application,
        Window::Options{.width = 1520, .height = 800,
                        .title =
                            "七政四余 · qizheng（←/→ 时支，↑/↓ 身法，[ ] 年柱，, . 月支）"},
        std::move(callbacks));
    if (!created) {
        print_libliui_error("创建窗口失败", created.error());
        return 1;
    }
    window.emplace(std::move(*created));
    (void)window->set_app_id("qizheng");
    (void)window->set_decoration_mode(
        libliui::core::DecorationMode::server_side);
    (void)window->set_min_size(1520, 800);
    (void)window->request_frame();

    std::jthread watchdog;
    if (snapshot) {
        watchdog = std::jthread([&](std::stop_token stop) {
            const auto deadline =
                std::chrono::steady_clock::now() +
                std::chrono::seconds(12);
            while (!stop.stop_requested() &&
                   !capture_done.load(std::memory_order_acquire) &&
                   std::chrono::steady_clock::now() < deadline) {
                std::this_thread::sleep_for(
                    std::chrono::milliseconds(20));
            }
            if (!stop.stop_requested()) {
                (void)application->stop();
            }
        });
    }

    const auto run = application->run();
    if (watchdog.joinable()) {
        watchdog.request_stop();
        watchdog.join();
    }
    if (!run) {
        print_libliui_error("事件循环失败", run.error());
        return 1;
    }
    if (!draw_ok) {
        std::fprintf(stderr, "渲染未成功完成\n");
        return 1;
    }
    if (!snapshot) {
        return 0;
    }
    if (!capture_done.load(std::memory_order_acquire)) {
        std::fprintf(stderr, "窗口捕获超时\n");
        return 1;
    }
    if (!save_png_bgra(options.snapshot, captured_width,
                       captured_height, captured)) {
        std::fprintf(stderr, "保存快照失败\n");
        return 1;
    }
    std::printf("已保存 %s\n", options.snapshot.c_str());
    return 0;
}
