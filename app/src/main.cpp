#include <algorithm>
#include <atomic>
#include <cerrno>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include <deque>
#include <filesystem>
#include <functional>
#include <memory>
#include <optional>
#include <span>
#include <string>
#include <string_view>
#include <thread>
#include <utility>
#include <vector>

#include <nlohmann/json.hpp>
#include <png.h>
#include <xkbcommon/xkbcommon.h>

#include "libliui/agency/agency.h"
#include "libliui/agency_host/host.h"
#include "libliui/canvas_agency/projection.h"
#include "libliui/core/application.hpp"
#include "libliui/core/canvas.hpp"
#include "libliui/core/input.hpp"
#include "libliui/core/window.hpp"
#include "libliui/ui/menu.hpp"
#include "libliui/ui/theme.hpp"
#include "libliui/xun.hpp"

#include "qizheng/chart.hpp"
#include "qizheng/ephemeris/jpl.hpp"
#include "qizheng/ganzhi.hpp"
#include "qizheng/geo.hpp"
#include "qizheng/mansion_star.hpp"
#include "qizheng/time.hpp"
#include "qizheng/western.hpp"
#include "qizheng/western_stars.hpp"

#include "interaction.hpp"
#include "lap_frame.hpp"
#include "lap_input.hpp"
#include "chart_input.hpp"
#include "scene.hpp"
#include "shell.hpp"
#include "time_input.hpp"
#include "transit_search.hpp"
#include "view_model.hpp"
#include "western_view_model.hpp"

#ifndef QIZHENG_DEFAULT_EPHEMERIS
#define QIZHENG_DEFAULT_EPHEMERIS "data/de440s.bsp"
#endif

namespace {

using libliui::core::Application;
using libliui::core::Backend;
using libliui::core::Canvas;
using libliui::core::Window;
using qizheng::EarthlyBranch;

struct PartnerSettings {
    std::optional<qizheng::CivilDateTime> civil_time;
    qizheng::CivilTimeBasis civil_basis = qizheng::CivilTimeBasis::Utc;
    std::optional<double> jd_tdb;
    std::optional<double> jd_ut1;
    std::optional<double> latitude_deg;
    std::optional<double> longitude_deg;
};

struct CompositeSettings {
    bool use_reference_place = false;
    std::optional<qizheng::GeoLocation> reference_location;
};

[[nodiscard]] qizheng::western::CompositeOptions build_composite_options(
    const CompositeSettings& settings,
    qizheng::western::HouseSystem house_system) {
    qizheng::western::CompositeOptions options;
    if (settings.use_reference_place && settings.reference_location) {
        options.reference_place =
            qizheng::western::CompositeReferencePlace{
                *settings.reference_location, house_system};
    }
    return options;
}

[[nodiscard]] qizheng::GeoLocation build_relocation_location(
    const qizheng::GeoLocation& base_location,
    const std::optional<double>& latitude_deg,
    const std::optional<double>& longitude_deg) {
    qizheng::GeoLocation location = base_location;
    if (latitude_deg) {
        location.latitude_deg = *latitude_deg;
    }
    if (longitude_deg) {
        location.longitude_deg = *longitude_deg;
    }
    return location;
}

void fill_composite_input_current(
    const CompositeSettings& settings,
    const qizheng::GeoLocation& first_location,
    const qizheng::GeoLocation& second_location,
    qizheng::app::CompositeInputCurrent& current) {
    current = {};
    current.use_reference_place = settings.use_reference_place;
    if (settings.reference_location) {
        current.has_reference_location = true;
        current.reference_location = *settings.reference_location;
    }
    current.first_location = first_location;
    current.second_location = second_location;
}

[[nodiscard]] bool build_partner_request(
    const qizheng::western::ChartRequest& base,
    const PartnerSettings& settings,
    qizheng::western::ChartRequest& out, std::string& error) {
    double tdb = base.jd_tdb;
    double ut1 = base.jd_ut1;
    double tt = base.jd_tt;
    if (settings.civil_time) {
        const auto resolved = qizheng::app::resolve_civil_time(
            *settings.civil_time, settings.civil_basis);
        if (!resolved) {
            error = "第二盘时间输入失败：" + resolved.error();
            return false;
        }
        tdb = resolved->jd_tdb;
        ut1 = resolved->jd_ut1;
        const auto derived = qizheng::tt_jd_from_tdb(tdb);
        if (!derived) {
            error = "第二盘 TT 计算失败：" + derived.error();
            return false;
        }
        tt = *derived;
    } else if (settings.jd_tdb) {
        tdb = *settings.jd_tdb;
        ut1 = *settings.jd_ut1;
        const auto derived = qizheng::tt_jd_from_tdb(tdb);
        if (!derived) {
            error = "第二盘 TT 计算失败：" + derived.error();
            return false;
        }
        tt = *derived;
    }
    if (!std::isfinite(tdb) || !std::isfinite(ut1) ||
        !std::isfinite(tt)) {
        error = "第二盘时间无效";
        return false;
    }
    const qizheng::GeoLocation location{
        settings.latitude_deg.value_or(base.location.latitude_deg),
        settings.longitude_deg.value_or(base.location.longitude_deg)};
    out = qizheng::western::ChartRequest{tdb, ut1, tt, location,
                                         base.options};
    return true;
}

void fill_partner_input_current(
    const PartnerSettings& settings,
    qizheng::app::PartnerInputCurrent& current) {
    current = {};
    current.time_basis = settings.civil_basis;
    if (settings.civil_time) {
        current.time_text =
            qizheng::app::format_civil_time(*settings.civil_time);
    } else if (settings.jd_tdb) {
        current.time_jd_override = true;
    }
    if (settings.latitude_deg) {
        current.latitude_text =
            qizheng::app::format_coordinate(*settings.latitude_deg);
    }
    if (settings.longitude_deg) {
        current.longitude_text =
            qizheng::app::format_coordinate(*settings.longitude_deg);
    }
}

struct StarDefinedAyanamsaOption {
    qizheng::western::FixedStar star =
        qizheng::western::FixedStar::Spica;
    double longitude_deg = 0.0;
};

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
    qizheng::app::ChartKind chart_kind = qizheng::app::ChartKind::Qizheng;
    qizheng::western::HouseSystem house_system =
        qizheng::western::HouseSystem::Placidus;
    qizheng::AyanamsaSystem ayanamsa_system =
        qizheng::AyanamsaSystem::FaganBradley;
    qizheng::AyanamsaKind ayanamsa_kind =
        qizheng::AyanamsaKind::True;
    std::optional<StarDefinedAyanamsaOption>
        star_defined_ayanamsa;
    std::optional<qizheng::western::NamedDynamicAyanamsa>
        dynamic_ayanamsa;
    std::optional<qizheng::AyanamsaAnchor>
        ayanamsa_anchor;
    qizheng::western::PrimaryDirectionTimeKey
        primary_direction_time_key =
            qizheng::western::PrimaryDirectionTimeKey::Ptolemy;
    std::vector<std::string> time_zones =
        qizheng::app::default_time_zone_astro_names();
    qizheng::FourPillarsTimeBasis pillar_basis =
        qizheng::FourPillarsTimeBasis::BeijingStandard;
    qizheng::LateZiRule pillar_late_zi = qizheng::LateZiRule::NextDay;
    std::string pillar_zone = "Asia/Shanghai";
    std::string solar_term_zone = "Asia/Shanghai";
    qizheng::LongLifeRule long_life_rule = qizheng::LongLifeRule::YinYangSeparate;
    int suyao_natal_mansion = -1;  // -1 未显式指定，0..26 指定本命宿
    qizheng::Body sun_elongation_body = qizheng::Body::Mercury;
    qizheng::SunElongationFrame sun_elongation_frame = qizheng::SunElongationFrame::EclipticLongitude;
    qizheng::ElongationMeasure elongation_measure = qizheng::ElongationMeasure::LongitudeDifference;
    double greatest_elongation_half_days = 120.0;
    qizheng::TianYiVariant ziping_ty_variant = qizheng::TianYiVariant::ClassicJiaWuGeng;
    qizheng::TianYiDayNight ziping_ty_mode = qizheng::TianYiDayNight::Both;
    qizheng::TiandeRule ziping_td_rule = qizheng::TiandeRule::YuanHaiZiping;
    bool ziping_sanhe_by_day = false;
    qizheng::DaYunGender dayun_gender = qizheng::DaYunGender::Male;
    double dayun_year_days = 365.2422;
    std::size_t dayun_steps = 8;
    double topo_elevation_m = 0.0;
    bool obs_aberration = true;
    bool obs_refraction = false;
    double obs_pressure_hpa = 1010.0;
    double obs_temperature_c = 10.0;
    qizheng::GeoLocation location{};
    std::optional<qizheng::CivilDateTime> partner_civil_time;
    qizheng::CivilTimeBasis partner_civil_basis =
        qizheng::CivilTimeBasis::Utc;
    std::optional<double> partner_jd_tdb;
    std::optional<double> partner_jd_ut1;
    std::optional<double> partner_latitude_deg;
    std::optional<double> partner_longitude_deg;
    std::optional<double> relocation_latitude_deg;
    std::optional<double> relocation_longitude_deg;
    std::string snapshot;
    std::string agency_socket;
};

void print_usage(const char* program) {
    std::fprintf(
        stderr,
        "用法：%s [选项]\n"
        "  --ephemeris PATH   JPL DE SPK 文件（默认 %s）\n"
        "  --jd-tdb VALUE     七政与西洋星体 TDB 儒略日（默认 2461000.5）\n"
        "  --jd-ut1 VALUE     恒星时与紫气 UT1 儒略日（默认 2461000.5）\n"
        "  --utc TIME         UTC 民用时（YYYY-MM-DDTHH:MM:SS），同时得到 TDB/UT1\n"
        "  --ut1 TIME         UT1 民用时（格式同上），同时得到 TDB/UT1\n"
        "  --hour-branch NAME 时支：zi/chou/yin/mao/chen/si/wu/wei/shen/you/xu/hai\n"
        "  --year-stem NAME   显式年干：jia/yi/bing/ding/wu/ji/geng/xin/ren/gui 或 甲/乙/丙/丁/戊/己/庚/辛/壬/癸\n"
        "  --year-branch NAME 显式年支（与 --year-stem 成对使用，默认 jia 与 zi）\n"
        "  --month-branch NAME 显式节气月支（默认 yin）\n"
        "  --self-palace NAME 七政四余身宫法：moon（默认）或 hour（生时逆酉）\n"
        "  --chart-kind NAME  盘种：qizheng（七政四余，默认）、western（西洋占星）、\n"
        "                     solar-return（太阳返照）、lunar-return（太阴返照）、\n"
        "                     transit（流年）、progression（推运）、composite（组合盘）、\n"
        "                     relationship（关系盘）、solar-arc（太阳弧角）或\n"
        "                     comparison（比较盘）\n"
        "  --latitude DEG     西洋本命盘纬度（北纬为正，默认 0；南纬为负）\n"
        "  --longitude DEG    西洋本命盘经度（东经为正，默认 0；西经为负）\n"
        "  --house-system NAME 西洋宫制：placidus（默认）、whole-sign、porphyry、equal、alcabitius、campanus、regiomontanus、koch、equal-mc、morinus、topocentric、vehlow、meridian、pullen-sd、pullen-sr、sripati、krusinski、savard-a、carter、apc、natural-gradient、horizontal、sunshine-treindl 或 sunshine-makransky\n"
        "  --ayanamsa-system NAME 恒星黄道体系：fagan-bradley（默认）、lahiri、krishnamurti（KP）、raman、yukteshwar、usha-shashi、de-luce、hipparchos、sassanian、babylonian-britton、vettius-valens、suryasiddhanta、suryasiddhanta-mean-sun、aryabhata、aryabhata-mean-sun、ss-revati、ss-citra、babylonian-kugler-1、babylonian-kugler-2、babylonian-kugler-3、babylonian-huber、babylonian-eta-piscium、babylonian-aldebaran、j2000、j1900、b1950、aryabhata-522、lahiri-1940、lahiri-vp285、krishnamurti-vp291、lahiri-icrc、skydram、galactic-equator-fiorenza、djwhal-khul 或 jn-bhasin\n"
        "  --ayanamsa-kind NAME   恒星黄道种类：true（默认）或 mean\n"
        "  --star-defined-ayanamsa STAR:DEG 通用恒星定义 ayanamsa（星名如 spica、regulus；默认关闭）\n"
        "  --dynamic-ayanamsa NAME 命名动态 ayanamsa：true-citra、true-revati、true-pushya、true-mula、true-sheoran、gc-0-sag、gc-0-cap、gil-brand、dhruva、gal-equ-iau1958、gal-equ 或 gal-equ-mula（默认关闭）\n"
        "  --ayanamsa-anchor JD:DEG 自定义 ayanamsa 锚点（默认关闭；配合 --ayanamsa-kind）\n"
        "  --primary-direction-time-key NAME 主限时间键：ptolemy（默认，1°/年）、naibod（太阳平均日运动，约 0.9856°/年）或 cardan（59′12″/年，约 0.9867°/年）\n"
        "  --time-zones LIST  只读 IANA 时区对照列表（逗号分隔名称，如 Asia/Shanghai,UTC；默认 8 个常用时区）\n"
        "  --pillar-basis NAME 星盘同刻四柱时间基准：beijing（默认）、zone（当地民用时）、mean-solar（地方平太阳时）或 apparent-solar（地方真太阳时）\n"
        "  --pillar-zone NAME  zone 基准使用的 IANA 时区名（默认 Asia/Shanghai）\n"
        "  --pillar-late-zi R  晚子时换日规则：next-day（默认 23 点换日）或 same-day（0 点换日，时干按次日起）\n"
        "  --solar-term-zone N 二十四节气表的显示 IANA 时区名（默认 Asia/Shanghai）\n"
        "  --dayun-gender G    八字大运性别：male（默认）或 female（决定阳男阴女顺逆）\n"
        "  --dayun-year-days D 八字大运交运比例映射年长天数（默认 365.2422，须 > 0）\n"
        "  --dayun-steps N     八字大运展示步数（0..36，默认 8）\n"
        "  --topo-elevation M  地面 Topocentric 视位置对照的观测者海拔高程（米，-2000..100000，默认 0）\n"
        "  --obs-aberration on|off  地面观测位置的周日光行差开关（默认 on）\n"
        "  --obs-refraction on|off  地面观测位置的大气折射开关（默认 off）\n"
        "  --obs-pressure HPA       大气折射气压（默认 1010 hPa，0..1200）\n"
        "  --obs-temp C             大气折射温度（默认 10 °C）\n"
        "  --long-life-rule R   十干十二长生规则：yin-yang（默认阳生阴死）或 wuxing（五行同生顺行）\n"
        "  --suyao-natal M     宿曜三九本命宿：27 宿名汉字（如氐、毕）或 1..27 序号（默认按农历生日）\n"
        "  --sun-elongation-body B 行星合冲星体：mercury(默认)/venus/moon/mars/jupiter/saturn/uranus/neptune/pluto 或中文名\n"
        "  --sun-elongation-frame F 行星合冲口径：ecliptic（默认黄经）或 ra（赤道赤经）\n"
        "  --elongation-measure M 内行星大距极值口径：lon（默认黄经距角）或 ang（球面角距）\n"
        "  --greatest-elongation-days N 内行星大距搜索半窗宽天数：(0,500]，默认 120（即前后各 120 天）\n"
        "  --shensha-tianyi-rule R 子平天乙口诀：classic（默认甲戊庚牛羊）或 jian（甲戊兼牛羊）\n"
        "  --shensha-tianyi-daynight M 子平天乙昼夜：both（默认通查两支）/day（昼贵）/night（夜贵）\n"
        "  --shensha-tiande-rule R 天德卦位口径：yuanhai（默认渊海子平申亥寅巳）或 kaoyuan（考原墓库）\n"
        "  --shensha-ref R 三合系神煞命中起查参考支：year（默认传统年支）或 day（今法日支）\n"
        "  --partner-utc TIME 第二盘 UTC 民用时（组合盘；未给出时取第一盘时刻）\n"
        "  --partner-ut1 TIME 第二盘 UT1 民用时（与 --partner-utc 互斥）\n"
        "  --partner-jd-tdb VALUE 第二盘 TDB 儒略日（须与 --partner-jd-ut1 成对）\n"
        "  --partner-jd-ut1 VALUE 第二盘 UT1 儒略日（须与 --partner-jd-tdb 成对）\n"
        "  --partner-latitude DEG 第二盘纬度（未给出时取第一盘）\n"
        "  --partner-longitude DEG 第二盘经度（未给出时取第一盘）\n"
        "  --relocation-latitude DEG 重置盘迁移地点纬度（未给出时取第一盘）\n"
        "  --relocation-longitude DEG 重置盘迁移地点经度（未给出时取第一盘）\n"
        "  --agency SOCKET    LAP/Agency Unix socket（供 scripts/lap 观察与操作）\n"
        "  --snapshot PATH    渲染一帧并保存 PNG 后退出\n"
        "  --help             显示本帮助\n"
        "  顶部“盘种”菜单切换七政四余/西洋占星/太阳返照/太阴返照/流年/推运/组合盘/关系盘/太阳弧角/比较盘，Esc 关闭菜单。\n"
        "  七政四余页面：←/→ 时支，↑/↓ 身法，[ / ] 年柱，, / . 月支。\n"
        "  在“时间/地点”面板填写“四柱用时”（北京时间口径）后，由该时刻\n"
        "  推算四柱并驱动七政年/月/时柱；年/月/时柱的方向键与规则键暂不生效。\n"
        "  四柱用时留空时沿用显式年/月/时柱；四柱不做真太阳时/时区换算。\n"
        "  西洋本命、返照、流年、推运、组合盘与关系盘页面使用 --utc/--ut1/--latitude/--longitude 与\n"
        "  --house-system 指定的本命时刻、地点和宫制；返照目标与流年/推运目标\n"
        "  时刻在时间/地点面板填写，留空时分别取下一返照与星盘时刻。\n"
        "  组合盘与关系盘的第一盘沿用上述输入，第二盘由顶部“第二盘”面板或\n"
        "  --partner-* 选项给出；未覆盖的第二盘时间/坐标沿用第一盘。\n"
        "  重置盘的迁移地点由 --relocation-latitude/--relocation-longitude 给出，\n"
        "  未给出时沿用第一盘地点；仅用于只读语义视图与 LAP 状态。\n"
        "时间可用 --utc/--ut1 从一个民用时刻得到 TDB/UT1，或用 --jd-tdb/--jd-ut1\n"
        "分别给出；两组不可混用。UTC→UT1 使用 GoodStar ΔT 年表模型，\n"
        "IERS EOP/DUT1、时区与夏令时未实现。四柱默认为显式年柱、节气月支\n"
        "与时支（快捷键可调整）；也可在应用面板填写四柱用时推算。\n",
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

[[nodiscard]] std::string lower_ascii(std::string_view text) {
    std::string lower{text};
    for (char& character : lower) {
        if (character >= 'A' && character <= 'Z') {
            character = static_cast<char>(character - 'A' + 'a');
        }
    }
    return lower;
}

[[nodiscard]] bool parse_chart_kind(std::string_view text,
                                    qizheng::app::ChartKind& out) {
    const std::string lower = lower_ascii(text);
    if (lower == "qizheng" || text == "七政四余") {
        out = qizheng::app::ChartKind::Qizheng;
        return true;
    }
    if (lower == "western" || lower == "astro" || text == "西洋占星") {
        out = qizheng::app::ChartKind::Western;
        return true;
    }
    if (lower == "solar-return" || lower == "solar_return" ||
        lower == "solarreturn" || text == "太阳返照") {
        out = qizheng::app::ChartKind::WesternSolarReturn;
        return true;
    }
    if (lower == "lunar-return" || lower == "lunar_return" ||
        lower == "lunarreturn" || text == "太阴返照") {
        out = qizheng::app::ChartKind::WesternLunarReturn;
        return true;
    }
    if (lower == "transit" || lower == "western-transit" ||
        lower == "western_transit" || text == "流年") {
        out = qizheng::app::ChartKind::WesternTransit;
        return true;
    }
    if (lower == "progression" || lower == "progressions" ||
        lower == "secondary-progression" ||
        lower == "secondary_progression" || text == "推运") {
        out = qizheng::app::ChartKind::WesternProgression;
        return true;
    }
    if (lower == "composite" || lower == "composite-chart" ||
        lower == "composite_chart" || text == "组合盘" ||
        text == "组合") {
        out = qizheng::app::ChartKind::WesternComposite;
        return true;
    }
    if (lower == "relationship" || lower == "relationship-chart" ||
        lower == "relationship_chart" || lower == "synastry" ||
        text == "关系盘" || text == "合盘") {
        out = qizheng::app::ChartKind::WesternRelationship;
        return true;
    }
    if (lower == "solar-arc" || lower == "solar_arc" ||
        lower == "solararc" || text == "太阳弧" ||
        text == "太阳弧角") {
        out = qizheng::app::ChartKind::WesternSolarArc;
        return true;
    }
    if (lower == "comparison" || lower == "comparison-chart" ||
        lower == "comparison_chart" || text == "比较盘" ||
        text == "比较") {
        out = qizheng::app::ChartKind::WesternComparison;
        return true;
    }
    return false;
}

[[nodiscard]] std::string house_system_token(
    std::string_view text) {
    const std::string lower = lower_ascii(text);
    std::string token;
    token.reserve(lower.size());
    for (const char c : lower) {
        if (c == '-' || c == '_' || c == ' ' ||
            c == '(' || c == ')') {
            continue;
        }
        token.push_back(c);
    }
    return token;
}

[[nodiscard]] bool parse_house_system(
    std::string_view text, qizheng::western::HouseSystem& out) {
    const std::string token = house_system_token(text);
    using qizheng::western::HouseSystem;
    if (token == "placidus" || text == "普拉西德") {
        out = HouseSystem::Placidus;
        return true;
    }
    if (token == "wholesign" || text == "整宫制") {
        out = HouseSystem::WholeSign;
        return true;
    }
    if (token == "porphyry") {
        out = HouseSystem::Porphyry;
        return true;
    }
    if (token == "equal") {
        out = HouseSystem::Equal;
        return true;
    }
    if (token == "alcabitius") {
        out = HouseSystem::Alcabitius;
        return true;
    }
    if (token == "campanus") {
        out = HouseSystem::Campanus;
        return true;
    }
    if (token == "regiomontanus") {
        out = HouseSystem::Regiomontanus;
        return true;
    }
    if (token == "koch") {
        out = HouseSystem::Koch;
        return true;
    }
    if (token == "equalmc") {
        out = HouseSystem::EqualMC;
        return true;
    }
    if (token == "morinus") {
        out = HouseSystem::Morinus;
        return true;
    }
    if (token == "topocentric") {
        out = HouseSystem::Topocentric;
        return true;
    }
    if (token == "vehlow") {
        out = HouseSystem::Vehlow;
        return true;
    }
    if (token == "meridian") {
        out = HouseSystem::Meridian;
        return true;
    }
    if (token == "pullensd") {
        out = HouseSystem::PullenSD;
        return true;
    }
    if (token == "pullensr") {
        out = HouseSystem::PullenSR;
        return true;
    }
    if (token == "sripati") {
        out = HouseSystem::Sripati;
        return true;
    }
    if (token == "krusinski") {
        out = HouseSystem::Krusinski;
        return true;
    }
    if (token == "savarda" || token == "savard") {
        out = HouseSystem::SavardA;
        return true;
    }
    if (token == "carter" || token == "carterpoliequatorial") {
        out = HouseSystem::Carter;
        return true;
    }
    if (token == "apc") {
        out = HouseSystem::Apc;
        return true;
    }
    if (token == "naturalgradient") {
        out = HouseSystem::NaturalGradient;
        return true;
    }
    if (token == "horizontal") {
        out = HouseSystem::Horizontal;
        return true;
    }
    if (token == "sunshinetreindl") {
        out = HouseSystem::SunshineTreindl;
        return true;
    }
    if (token == "sunshinemakransky" || token == "sunshinealt") {
        out = HouseSystem::SunshineMakransky;
        return true;
    }
    return false;
}

[[nodiscard]] std::string_view house_system_id(
    qizheng::western::HouseSystem system) noexcept {
    using qizheng::western::HouseSystem;
    switch (system) {
        case HouseSystem::Placidus: return "placidus";
        case HouseSystem::WholeSign: return "whole_sign";
        case HouseSystem::Porphyry: return "porphyry";
        case HouseSystem::Equal: return "equal";
        case HouseSystem::Alcabitius: return "alcabitius";
        case HouseSystem::Campanus: return "campanus";
        case HouseSystem::Regiomontanus: return "regiomontanus";
        case HouseSystem::Koch: return "koch";
        case HouseSystem::EqualMC: return "equal_mc";
        case HouseSystem::Morinus: return "morinus";
        case HouseSystem::Topocentric: return "topocentric";
        case HouseSystem::Vehlow: return "vehlow";
        case HouseSystem::Meridian: return "meridian";
        case HouseSystem::PullenSD: return "pullen_sd";
        case HouseSystem::PullenSR: return "pullen_sr";
        case HouseSystem::Sripati: return "sripati";
        case HouseSystem::Krusinski: return "krusinski";
        case HouseSystem::SavardA: return "savard_a";
        case HouseSystem::Carter: return "carter";
        case HouseSystem::Apc: return "apc";
        case HouseSystem::NaturalGradient:
            return "natural_gradient";
        case HouseSystem::Horizontal: return "horizontal";
        case HouseSystem::SunshineTreindl:
            return "sunshine_treindl";
        case HouseSystem::SunshineMakransky:
            return "sunshine_makransky";
    }
    return "unknown";
}

[[nodiscard]] bool parse_ayanamsa_system(
    std::string_view text, qizheng::AyanamsaSystem& out) {
    const std::string lower = lower_ascii(text);
    if (lower == "fagan-bradley" ||
        lower == "fagan_bradley" ||
        lower == "fagan" || text == "Fagan/Bradley") {
        out = qizheng::AyanamsaSystem::FaganBradley;
        return true;
    }
    if (lower == "lahiri") {
        out = qizheng::AyanamsaSystem::Lahiri;
        return true;
    }
    if (lower == "krishnamurti" || lower == "kp" ||
        text == "Krishnamurti") {
        out = qizheng::AyanamsaSystem::Krishnamurti;
        return true;
    }
    if (lower == "raman" || text == "Raman") {
        out = qizheng::AyanamsaSystem::Raman;
        return true;
    }
    if (lower == "yukteshwar" || text == "Yukteshwar") {
        out = qizheng::AyanamsaSystem::Yukteshwar;
        return true;
    }
    if (lower == "usha-shashi" || lower == "ushashashi" ||
        text == "Usha/Shashi") {
        out = qizheng::AyanamsaSystem::UshaShashi;
        return true;
    }
    if (lower == "de-luce" || lower == "deluce" ||
        text == "De Luce" || text == "DeLuce") {
        out = qizheng::AyanamsaSystem::DeLuce;
        return true;
    }
    if (lower == "hipparchos" || lower == "hipparchus" ||
        text == "Hipparchos" || text == "Hipparchus") {
        out = qizheng::AyanamsaSystem::Hipparchos;
        return true;
    }
    if (lower == "sassanian" || text == "Sassanian") {
        out = qizheng::AyanamsaSystem::Sassanian;
        return true;
    }
    if (lower == "babylonian-britton" ||
        lower == "babylonian_britton" ||
        lower == "britton" ||
        text == "Babylonian/Britton" ||
        text == "BabylonianBritton") {
        out = qizheng::AyanamsaSystem::BabylonianBritton;
        return true;
    }
    if (lower == "vettius-valens" ||
        lower == "vettius_valens" || lower == "valens" ||
        text == "Vettius Valens" ||
        text == "VettiusValens") {
        out = qizheng::AyanamsaSystem::VettiusValens;
        return true;
    }
    if (lower == "suryasiddhanta" ||
        text == "Suryasiddhanta") {
        out = qizheng::AyanamsaSystem::Suryasiddhanta;
        return true;
    }
    if (lower == "suryasiddhanta-mean-sun" ||
        lower == "suryasiddhanta_mean_sun" ||
        text == "Suryasiddhanta, mean Sun" ||
        text == "SuryasiddhantaMeanSun") {
        out = qizheng::AyanamsaSystem::SuryasiddhantaMeanSun;
        return true;
    }
    if (lower == "aryabhata" || text == "Aryabhata") {
        out = qizheng::AyanamsaSystem::Aryabhata;
        return true;
    }
    if (lower == "aryabhata-mean-sun" ||
        lower == "aryabhata_mean_sun" ||
        text == "Aryabhata, mean Sun" ||
        text == "AryabhataMeanSun") {
        out = qizheng::AyanamsaSystem::AryabhataMeanSun;
        return true;
    }
    if (lower == "ss-revati" || lower == "ss_revati" ||
        lower == "revati" || text == "SS Revati" ||
        text == "SSRevati") {
        out = qizheng::AyanamsaSystem::SSRevati;
        return true;
    }
    if (lower == "ss-citra" || lower == "ss_citra" ||
        lower == "citra" || text == "SS Citra" ||
        text == "SSCitra") {
        out = qizheng::AyanamsaSystem::SSCitra;
        return true;
    }
    if (lower == "babylonian-kugler-1" ||
        lower == "babylonian_kugler_1" ||
        lower == "babylonian-kugler1" ||
        lower == "kugler-1" || lower == "kugler1" ||
        text == "Babylonian/Kugler 1" ||
        text == "BabylonianKugler1") {
        out = qizheng::AyanamsaSystem::BabylonianKugler1;
        return true;
    }
    if (lower == "babylonian-kugler-2" ||
        lower == "babylonian_kugler_2" ||
        lower == "babylonian-kugler2" ||
        lower == "kugler-2" || lower == "kugler2" ||
        text == "Babylonian/Kugler 2" ||
        text == "BabylonianKugler2") {
        out = qizheng::AyanamsaSystem::BabylonianKugler2;
        return true;
    }
    if (lower == "babylonian-kugler-3" ||
        lower == "babylonian_kugler_3" ||
        lower == "babylonian-kugler3" ||
        lower == "kugler-3" || lower == "kugler3" ||
        text == "Babylonian/Kugler 3" ||
        text == "BabylonianKugler3") {
        out = qizheng::AyanamsaSystem::BabylonianKugler3;
        return true;
    }
    if (lower == "babylonian-huber" ||
        lower == "babylonian_huber" || lower == "huber" ||
        text == "Babylonian/Huber" ||
        text == "BabylonianHuber") {
        out = qizheng::AyanamsaSystem::BabylonianHuber;
        return true;
    }
    if (lower == "babylonian-eta-piscium" ||
        lower == "babylonian_eta_piscium" ||
        lower == "eta-piscium" ||
        lower == "mercier" ||
        text == "Babylonian/Eta Piscium" ||
        text == "BabylonianEtaPiscium") {
        out = qizheng::AyanamsaSystem::BabylonianEtaPiscium;
        return true;
    }
    if (lower == "babylonian-aldebaran" ||
        lower == "babylonian_aldebaran" ||
        lower == "aldebaran" ||
        text == "Babylonian/Aldebaran = 15 Tau" ||
        text == "BabylonianAldebaran") {
        out = qizheng::AyanamsaSystem::BabylonianAldebaran;
        return true;
    }
    if (lower == "j2000" || text == "J2000") {
        out = qizheng::AyanamsaSystem::J2000;
        return true;
    }
    if (lower == "j1900" || text == "J1900") {
        out = qizheng::AyanamsaSystem::J1900;
        return true;
    }
    if (lower == "b1950" || text == "B1950") {
        out = qizheng::AyanamsaSystem::B1950;
        return true;
    }
    if (lower == "aryabhata-522" ||
        lower == "aryabhata_522" ||
        text == "Aryabhata 522" ||
        text == "Aryabhata522") {
        out = qizheng::AyanamsaSystem::Aryabhata522;
        return true;
    }
    if (lower == "lahiri-1940" ||
        lower == "lahiri_1940" ||
        text == "Lahiri 1940" ||
        text == "Lahiri1940") {
        out = qizheng::AyanamsaSystem::Lahiri1940;
        return true;
    }
    if (lower == "lahiri-vp285" ||
        lower == "lahiri_vp285" ||
        text == "Lahiri VP285" ||
        text == "LahiriVP285") {
        out = qizheng::AyanamsaSystem::LahiriVP285;
        return true;
    }
    if (lower == "krishnamurti-vp291" ||
        lower == "krishnamurti_vp291" ||
        lower == "krishnamurti-senthilathiban" ||
        text == "Krishnamurti VP291" ||
        text == "Krishnamurti-Senthilathiban" ||
        text == "KrishnamurtiVP291") {
        out = qizheng::AyanamsaSystem::KrishnamurtiVP291;
        return true;
    }
    if (lower == "lahiri-icrc" ||
        lower == "lahiri_icrc" ||
        text == "Lahiri ICRC" ||
        text == "LahiriICRC") {
        out = qizheng::AyanamsaSystem::LahiriICRC;
        return true;
    }
    if (lower == "skydram" || lower == "skydram-mardyks" ||
        lower == "skydram_mardyks" || lower == "mardyks" ||
        text == "Skydram (Mardyks)" ||
        text == "SkydramMardyks") {
        out = qizheng::AyanamsaSystem::SkydramMardyks;
        return true;
    }
    if (lower == "galactic-equator-fiorenza" ||
        lower == "galactic_equator_fiorenza" ||
        lower == "fiorenza" ||
        text == "Galactic Equator (Fiorenza)" ||
        text == "GalacticEquatorFiorenza") {
        out = qizheng::AyanamsaSystem::GalacticEquatorFiorenza;
        return true;
    }
    if (lower == "djwhal-khul" ||
        lower == "djwhal_khul" ||
        lower == "djwhalkhul" ||
        text == "Djwhal Khul" ||
        text == "DjwhalKhul" ||
        text == "Djwhal Khool" ||
        text == "DjwhalKhool") {
        out = qizheng::AyanamsaSystem::DjwhalKhul;
        return true;
    }
    if (lower == "jn-bhasin" ||
        lower == "jn_bhasin" ||
        lower == "j.n.-bhasin" ||
        lower == "bhasin" ||
        text == "J.N. Bhasin" ||
        text == "JNBhasin") {
        out = qizheng::AyanamsaSystem::JNBhasin;
        return true;
    }
    return false;
}

[[nodiscard]] bool parse_ayanamsa_kind(
    std::string_view text, qizheng::AyanamsaKind& out) {
    const std::string lower = lower_ascii(text);
    if (lower == "mean" || text == "平") {
        out = qizheng::AyanamsaKind::Mean;
        return true;
    }
    if (lower == "true" || text == "真") {
        out = qizheng::AyanamsaKind::True;
        return true;
    }
    return false;
}

[[nodiscard]] bool parse_primary_direction_time_key(
    std::string_view text,
    qizheng::western::PrimaryDirectionTimeKey& out) {
    const std::string lower = lower_ascii(text);
    if (lower == "ptolemy" || text == "Ptolemy 键") {
        out = qizheng::western::PrimaryDirectionTimeKey::Ptolemy;
        return true;
    }
    if (lower == "naibod" || text == "Naibod 键") {
        out = qizheng::western::PrimaryDirectionTimeKey::Naibod;
        return true;
    }
    if (lower == "cardan" || text == "Cardan 键") {
        out = qizheng::western::PrimaryDirectionTimeKey::Cardan;
        return true;
    }
    return false;
}

[[nodiscard]] std::string normalized_star_name(
    std::string_view text) {
    std::string result;
    for (const char character : text) {
        if (character == ' ' || character == '-' ||
            character == '_') {
            continue;
        }
        if (character >= 'A' && character <= 'Z') {
            result += static_cast<char>(
                character - 'A' + 'a');
        } else {
            result += character;
        }
    }
    return result;
}

[[nodiscard]] bool parse_fixed_star(
    std::string_view text,
    qizheng::western::FixedStar& out) {
    const std::string wanted =
        normalized_star_name(text);
    if (wanted.empty()) {
        return false;
    }
    for (const auto& entry :
         qizheng::western::fixed_star_catalog()) {
        if (normalized_star_name(entry.name) ==
            wanted) {
            out = entry.star;
            return true;
        }
    }
    return false;
}

[[nodiscard]] bool parse_named_dynamic_ayanamsa(
    std::string_view text,
    qizheng::western::NamedDynamicAyanamsa& out) {
    const std::string lower = lower_ascii(text);
    using qizheng::western::NamedDynamicAyanamsa;
    if (lower == "true-citra" || lower == "true_citra" ||
        lower == "citra" || text == "True Citra" ||
        text == "TrueCitra") {
        out = NamedDynamicAyanamsa::TrueCitra;
        return true;
    }
    if (lower == "true-revati" || lower == "true_revati" ||
        lower == "revati" || text == "True Revati" ||
        text == "TrueRevati") {
        out = NamedDynamicAyanamsa::TrueRevati;
        return true;
    }
    if (lower == "true-pushya" || lower == "true_pushya" ||
        lower == "pushya" || text == "True Pushya" ||
        text == "True Pushya (PVRN Rao)" ||
        text == "TruePushya") {
        out = NamedDynamicAyanamsa::TruePushya;
        return true;
    }
    if (lower == "true-mula" || lower == "true_mula" ||
        lower == "mula" || text == "True Mula" ||
        text == "True Mula (Chandra Hari)" ||
        text == "TrueMula") {
        out = NamedDynamicAyanamsa::TrueMula;
        return true;
    }
    if (lower == "true-sheoran" || lower == "true_sheoran" ||
        lower == "sheoran" || lower == "vedic" ||
        text == "True Sheoran" || text == "Vedic/Sheoran" ||
        text == "TrueSheoran") {
        out = NamedDynamicAyanamsa::TrueSheoran;
        return true;
    }
    if (lower == "gc-0-sag" || lower == "gc_0_sag" ||
        lower == "galactic-center-0-sag" ||
        lower == "galactic-center-0-sagittarius" ||
        text == "Galactic Center 0 Sagittarius" ||
        text == "GalacticCenter0Sagittarius") {
        out = NamedDynamicAyanamsa::GalacticCenter0Sagittarius;
        return true;
    }
    if (lower == "gc-0-cap" || lower == "gc_0_cap" ||
        lower == "galactic-center-0-cap" ||
        lower == "galactic-center-0-capricorn" ||
        text == "Galactic Center 0 Capricorn" ||
        text == "GalacticCenter0Capricorn") {
        out = NamedDynamicAyanamsa::GalacticCenter0Capricorn;
        return true;
    }
    if (lower == "gil-brand" || lower == "gil_brand" ||
        lower == "gc-gil-brand" ||
        lower == "galactic-center-gil-brand" ||
        text == "Galactic Center (Gil Brand)" ||
        text == "GalacticCenterGilBrand") {
        out = NamedDynamicAyanamsa::GalacticCenterGilBrand;
        return true;
    }
    if (lower == "dhruva" || lower == "gc-dhruva" ||
        lower == "dhruva-galactic-center" ||
        text == "Dhruva Galactic Center" ||
        text == "Dhruva Galactic Center (Wilhelm)" ||
        text == "DhruvaGalacticCenter") {
        out = NamedDynamicAyanamsa::DhruvaGalacticCenter;
        return true;
    }
    if (lower == "gal-equ-iau1958" ||
        lower == "gal_equ_iau1958" ||
        lower == "galactic-equator-iau1958" ||
        lower == "ge-iau1958" ||
        text == "Galactic Equator (IAU 1958)" ||
        text == "GalacticEquatorIAU1958") {
        out = NamedDynamicAyanamsa::GalacticEquatorIAU1958;
        return true;
    }
    if (lower == "gal-equ" || lower == "gal_equ" ||
        lower == "galactic-equator" ||
        text == "Galactic Equator" ||
        text == "GalacticEquator") {
        out = NamedDynamicAyanamsa::GalacticEquator;
        return true;
    }
    if (lower == "gal-equ-mula" || lower == "gal_equ_mula" ||
        lower == "galactic-equator-mula" ||
        lower == "galactic-equator-mid-mula" ||
        lower == "ardra" ||
        text == "Galactic Equator mid-Mula" ||
        text == "GalacticEquatorMula") {
        out = NamedDynamicAyanamsa::GalacticEquatorMula;
        return true;
    }
    return false;
}

[[nodiscard]] std::string window_title(qizheng::app::ChartKind kind) {
    return std::string{qizheng::app::chart_kind_label(kind)} + " · qizheng";
}

[[nodiscard]] const char* chart_kind_id_literal(
    qizheng::app::ChartKind kind) noexcept {
    switch (kind) {
        case qizheng::app::ChartKind::Qizheng: return "qizheng";
        case qizheng::app::ChartKind::Western: return "western";
        case qizheng::app::ChartKind::WesternSolarReturn:
            return "solar-return";
        case qizheng::app::ChartKind::WesternLunarReturn:
            return "lunar-return";
        case qizheng::app::ChartKind::WesternTransit:
            return "transit";
        case qizheng::app::ChartKind::WesternProgression:
            return "progression";
        case qizheng::app::ChartKind::WesternComposite:
            return "composite";
        case qizheng::app::ChartKind::WesternRelationship:
            return "relationship";
        case qizheng::app::ChartKind::WesternSolarArc:
            return "solar-arc";
        case qizheng::app::ChartKind::WesternComparison:
            return "comparison";
    }
    return "unknown";
}

[[nodiscard]] const char* chart_menu_node_id(
    qizheng::app::ChartKind kind) noexcept {
    switch (kind) {
        case qizheng::app::ChartKind::Qizheng: return "chart_menu.qizheng";
        case qizheng::app::ChartKind::Western: return "chart_menu.western";
        case qizheng::app::ChartKind::WesternSolarReturn:
            return "chart_menu.solar_return";
        case qizheng::app::ChartKind::WesternLunarReturn:
            return "chart_menu.lunar_return";
        case qizheng::app::ChartKind::WesternTransit:
            return "chart_menu.transit";
        case qizheng::app::ChartKind::WesternProgression:
            return "chart_menu.progression";
        case qizheng::app::ChartKind::WesternComposite:
            return "chart_menu.composite";
        case qizheng::app::ChartKind::WesternRelationship:
            return "chart_menu.relationship";
        case qizheng::app::ChartKind::WesternSolarArc:
            return "chart_menu.solar_arc";
        case qizheng::app::ChartKind::WesternComparison:
            return "chart_menu.comparison";
    }
    return "";
}

[[nodiscard]] bool parse_options(int argc, char** argv,
                                 Options& options) {
    bool year_stem_given = false;
    bool year_branch_given = false;
    bool jd_tdb_given = false;
    bool jd_ut1_given = false;
    bool time_given = false;
    bool partner_time_given = false;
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
        } else if (argument == "--chart-kind") {
            if (++index >= argc ||
                !parse_chart_kind(argv[index], options.chart_kind)) {
                return false;
            }
        } else if (argument == "--latitude") {
            if (++index >= argc ||
                !parse_double(argv[index],
                              options.location.latitude_deg)) {
                return false;
            }
        } else if (argument == "--longitude") {
            if (++index >= argc ||
                !parse_double(argv[index],
                              options.location.longitude_deg)) {
                return false;
            }
        } else if (argument == "--partner-utc" ||
                   argument == "--partner-ut1") {
            if (++index >= argc || partner_time_given) {
                return false;
            }
            auto parsed = qizheng::app::parse_civil_time(argv[index]);
            if (!parsed) {
                return false;
            }
            options.partner_civil_time = *parsed;
            options.partner_civil_basis =
                argument == "--partner-utc"
                    ? qizheng::CivilTimeBasis::Utc
                    : qizheng::CivilTimeBasis::Ut1;
            partner_time_given = true;
        } else if (argument == "--partner-jd-tdb") {
            if (++index >= argc) {
                return false;
            }
            double value = 0.0;
            if (!parse_double(argv[index], value)) {
                return false;
            }
            options.partner_jd_tdb = value;
        } else if (argument == "--partner-jd-ut1") {
            if (++index >= argc) {
                return false;
            }
            double value = 0.0;
            if (!parse_double(argv[index], value)) {
                return false;
            }
            options.partner_jd_ut1 = value;
        } else if (argument == "--partner-latitude") {
            if (++index >= argc) {
                return false;
            }
            double value = 0.0;
            if (!parse_double(argv[index], value)) {
                return false;
            }
            options.partner_latitude_deg = value;
        } else if (argument == "--partner-longitude") {
            if (++index >= argc) {
                return false;
            }
            double value = 0.0;
            if (!parse_double(argv[index], value)) {
                return false;
            }
            options.partner_longitude_deg = value;
        } else if (argument == "--relocation-latitude") {
            if (++index >= argc) {
                return false;
            }
            double value = 0.0;
            if (!parse_double(argv[index], value)) {
                return false;
            }
            options.relocation_latitude_deg = value;
        } else if (argument == "--relocation-longitude") {
            if (++index >= argc) {
                return false;
            }
            double value = 0.0;
            if (!parse_double(argv[index], value)) {
                return false;
            }
            options.relocation_longitude_deg = value;
        } else if (argument == "--house-system") {
            if (++index >= argc ||
                !parse_house_system(argv[index], options.house_system)) {
                return false;
            }
        } else if (argument == "--ayanamsa-system") {
            if (++index >= argc ||
                !parse_ayanamsa_system(argv[index],
                                       options.ayanamsa_system)) {
                return false;
            }
        } else if (argument == "--ayanamsa-kind") {
            if (++index >= argc ||
                !parse_ayanamsa_kind(argv[index],
                                     options.ayanamsa_kind)) {
                return false;
            }
        } else if (argument == "--long-life-rule") {
            if (++index >= argc) {
                return false;
            }
            const std::string_view value{argv[index]};
            if (value == "yin-yang") {
                options.long_life_rule = qizheng::LongLifeRule::YinYangSeparate;
            } else if (value == "wuxing") {
                options.long_life_rule = qizheng::LongLifeRule::WuXingShared;
            } else {
                return false;
            }
        } else if (argument == "--sun-elongation-body") {
            if (++index >= argc) {
                return false;
            }
            const std::string lower = lower_ascii(argv[index]);
            const std::string_view raw{argv[index]};
            using qizheng::Body;
            if (lower == "mercury" || raw == "水星") options.sun_elongation_body = Body::Mercury;
            else if (lower == "venus" || raw == "金星") options.sun_elongation_body = Body::Venus;
            else if (lower == "moon" || raw == "月亮" || raw == "月球") options.sun_elongation_body = Body::Moon;
            else if (lower == "mars" || raw == "火星") options.sun_elongation_body = Body::Mars;
            else if (lower == "jupiter" || raw == "木星") options.sun_elongation_body = Body::Jupiter;
            else if (lower == "saturn" || raw == "土星") options.sun_elongation_body = Body::Saturn;
            else if (lower == "uranus" || raw == "天王星") options.sun_elongation_body = Body::Uranus;
            else if (lower == "neptune" || raw == "海王星") options.sun_elongation_body = Body::Neptune;
            else if (lower == "pluto" || raw == "冥王星") options.sun_elongation_body = Body::Pluto;
            else return false;
        } else if (argument == "--shensha-tianyi-rule") {
            if (++index >= argc) return false;
            const std::string lower = lower_ascii(argv[index]);
            if (lower == "classic") options.ziping_ty_variant = qizheng::TianYiVariant::ClassicJiaWuGeng;
            else if (lower == "jian") options.ziping_ty_variant = qizheng::TianYiVariant::JiaWuJian;
            else return false;
        } else if (argument == "--shensha-tianyi-daynight") {
            if (++index >= argc) return false;
            const std::string lower = lower_ascii(argv[index]);
            if (lower == "both") options.ziping_ty_mode = qizheng::TianYiDayNight::Both;
            else if (lower == "day") options.ziping_ty_mode = qizheng::TianYiDayNight::Day;
            else if (lower == "night") options.ziping_ty_mode = qizheng::TianYiDayNight::Night;
            else return false;
        } else if (argument == "--shensha-tiande-rule") {
            if (++index >= argc) return false;
            const std::string lower = lower_ascii(argv[index]);
            if (lower == "yuanhai") options.ziping_td_rule = qizheng::TiandeRule::YuanHaiZiping;
            else if (lower == "kaoyuan") options.ziping_td_rule = qizheng::TiandeRule::KaoYuanTombs;
            else return false;
        } else if (argument == "--shensha-ref") {
            if (++index >= argc) return false;
            const std::string lower = lower_ascii(argv[index]);
            if (lower == "year") options.ziping_sanhe_by_day = false;
            else if (lower == "day") options.ziping_sanhe_by_day = true;
            else return false;
        } else if (argument == "--elongation-measure") {
            if (++index >= argc) {
                return false;
            }
            const std::string lower = lower_ascii(argv[index]);
            if (lower == "lon") options.elongation_measure = qizheng::ElongationMeasure::LongitudeDifference;
            else if (lower == "ang") options.elongation_measure = qizheng::ElongationMeasure::AngularSeparation;
            else return false;
        } else if (argument == "--greatest-elongation-days") {
            if (++index >= argc) {
                return false;
            }
            double days = 0.0;
            if (!parse_double(argv[index], days) || !std::isfinite(days) ||
                days <= 0.0 || days > 500.0) {
                return false;
            }
            options.greatest_elongation_half_days = days;
        } else if (argument == "--sun-elongation-frame") {
            if (++index >= argc) {
                return false;
            }
            const std::string lower = lower_ascii(argv[index]);
            if (lower == "ecliptic") options.sun_elongation_frame = qizheng::SunElongationFrame::EclipticLongitude;
            else if (lower == "ra") options.sun_elongation_frame = qizheng::SunElongationFrame::RightAscension;
            else return false;
        } else if (argument == "--suyao-natal") {
            if (++index >= argc) {
                return false;
            }
            const std::string_view value{argv[index]};
            const int by_name = qizheng::suyao_mansion_index_from_name(value);
            if (by_name >= 0) {
                options.suyao_natal_mansion = by_name;
            } else {
                int number = 0;
                try {
                    std::size_t consumed = 0;
                    number = std::stoi(std::string(value), &consumed);
                    if (consumed != value.size()) return false;
                } catch (...) {
                    return false;
                }
                if (number < 1 || number > 27) return false;
                options.suyao_natal_mansion = number - 1;
            }
        } else if (argument == "--obs-aberration" ||
                   argument == "--obs-refraction") {
            if (++index >= argc) {
                return false;
            }
            const std::string_view flag{argv[index]};
            bool on = false;
            if (flag == "on") on = true;
            else if (flag == "off") on = false;
            else return false;
            if (argument == "--obs-aberration") options.obs_aberration = on;
            else options.obs_refraction = on;
        } else if (argument == "--obs-pressure") {
            if (++index >= argc ||
                !parse_double(argv[index], options.obs_pressure_hpa) ||
                options.obs_pressure_hpa < 0.0 || options.obs_pressure_hpa > 1200.0) {
                return false;
            }
        } else if (argument == "--obs-temp") {
            if (++index >= argc ||
                !parse_double(argv[index], options.obs_temperature_c) ||
                options.obs_temperature_c <= -100.0 || options.obs_temperature_c >= 80.0) {
                return false;
            }
        } else if (argument == "--topo-elevation") {
            if (++index >= argc ||
                !parse_double(argv[index], options.topo_elevation_m) ||
                options.topo_elevation_m < -2000.0 ||
                options.topo_elevation_m > 100000.0) {
                return false;
            }
        } else if (argument == "--dayun-gender") {
            if (++index >= argc) {
                return false;
            }
            const std::string_view value{argv[index]};
            if (value == "male") {
                options.dayun_gender = qizheng::DaYunGender::Male;
            } else if (value == "female") {
                options.dayun_gender = qizheng::DaYunGender::Female;
            } else {
                return false;
            }
        } else if (argument == "--dayun-year-days") {
            if (++index >= argc ||
                !parse_double(argv[index], options.dayun_year_days) ||
                !(options.dayun_year_days > 0.0)) {
                return false;
            }
        } else if (argument == "--dayun-steps") {
            if (++index >= argc) {
                return false;
            }
            const std::string_view raw_steps{argv[index]};
            if (raw_steps.empty()) {
                return false;
            }
            std::size_t consumed = 0;
            long long parsed = 0;
            try {
                parsed = std::stoll(std::string(raw_steps), &consumed);
            } catch (...) {
                return false;
            }
            if (consumed != raw_steps.size() || parsed < 0 || parsed > 36) {
                return false;
            }
            options.dayun_steps = static_cast<std::size_t>(parsed);
        } else if (argument == "--solar-term-zone") {
            if (++index >= argc ||
                !qizheng::validate_iana_time_zone_name(argv[index])) {
                return false;
            }
            options.solar_term_zone = argv[index];
        } else if (argument == "--pillar-basis") {
            if (++index >= argc) {
                return false;
            }
            const std::string_view value{argv[index]};
            if (value == "beijing") {
                options.pillar_basis = qizheng::FourPillarsTimeBasis::BeijingStandard;
            } else if (value == "zone") {
                options.pillar_basis = qizheng::FourPillarsTimeBasis::LocalZoneCivil;
            } else if (value == "mean-solar") {
                options.pillar_basis = qizheng::FourPillarsTimeBasis::LocalMeanSolar;
            } else if (value == "apparent-solar") {
                options.pillar_basis = qizheng::FourPillarsTimeBasis::ApparentSolar;
            } else {
                return false;
            }
        } else if (argument == "--pillar-zone") {
            if (++index >= argc ||
                !qizheng::validate_iana_time_zone_name(argv[index])) {
                return false;
            }
            options.pillar_zone = argv[index];
        } else if (argument == "--pillar-late-zi") {
            if (++index >= argc) {
                return false;
            }
            const std::string_view value{argv[index]};
            if (value == "next-day") {
                options.pillar_late_zi = qizheng::LateZiRule::NextDay;
            } else if (value == "same-day") {
                options.pillar_late_zi = qizheng::LateZiRule::SameDay;
            } else {
                return false;
            }
        } else if (argument == "--time-zones") {
            if (++index >= argc) {
                return false;
            }
            const std::string_view raw{argv[index]};
            std::vector<std::string> zones;
            std::size_t pos = 0;
            while (pos <= raw.size()) {
                const std::size_t comma = raw.find(',', pos);
                const std::size_t end = comma == std::string_view::npos
                                            ? raw.size()
                                            : comma;
                std::string_view item = raw.substr(pos, end - pos);
                while (!item.empty() && item.front() == ' ') {
                    item.remove_prefix(1);
                }
                while (!item.empty() && item.back() == ' ') {
                    item.remove_suffix(1);
                }
                if (item.empty() ||
                    !qizheng::validate_iana_time_zone_name(item)) {
                    return false;
                }
                zones.emplace_back(item);
                if (comma == std::string_view::npos) {
                    break;
                }
                pos = comma + 1;
            }
            if (zones.empty()) {
                return false;
            }
            options.time_zones = std::move(zones);
        } else if (argument == "--primary-direction-time-key") {
            if (++index >= argc ||
                !parse_primary_direction_time_key(
                    argv[index],
                    options.primary_direction_time_key)) {
                return false;
            }
        } else if (argument == "--ayanamsa-anchor") {
            if (++index >= argc) {
                return false;
            }
            const std::string_view value{argv[index]};
            const auto colon = value.find(':');
            if (colon == std::string_view::npos) {
                return false;
            }
            const std::string jd_text{
                value.substr(0, colon)};
            const std::string deg_text{
                value.substr(colon + 1)};
            double jd_tt = 0.0;
            double ayanamsa_deg = 0.0;
            if (!parse_double(jd_text.c_str(), jd_tt) ||
                !parse_double(deg_text.c_str(),
                              ayanamsa_deg)) {
                return false;
            }
            options.ayanamsa_anchor =
                qizheng::AyanamsaAnchor{jd_tt,
                                        ayanamsa_deg};
        } else if (argument == "--star-defined-ayanamsa") {
            if (++index >= argc) {
                return false;
            }
            const std::string_view value{argv[index]};
            const auto colon = value.find(':');
            if (colon == std::string_view::npos) {
                return false;
            }
            qizheng::western::FixedStar star;
            if (!parse_fixed_star(
                    value.substr(0, colon), star)) {
                return false;
            }
            const std::string degrees{
                value.substr(colon + 1)};
            double longitude_deg = 0.0;
            if (!parse_double(degrees.c_str(),
                              longitude_deg)) {
                return false;
            }
            options.star_defined_ayanamsa =
                StarDefinedAyanamsaOption{
                    star, longitude_deg};
        } else if (argument == "--dynamic-ayanamsa") {
            if (++index >= argc) {
                return false;
            }
            qizheng::western::NamedDynamicAyanamsa ayanamsa;
            if (!parse_named_dynamic_ayanamsa(
                    argv[index], ayanamsa)) {
                return false;
            }
            options.dynamic_ayanamsa = ayanamsa;
        } else if (argument == "--snapshot") {
            if (++index >= argc) {
                return false;
            }
            options.snapshot = argv[index];
        } else if (argument == "--agency") {
            if (++index >= argc) {
                return false;
            }
            options.agency_socket = argv[index];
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
    if (partner_time_given &&
        (options.partner_jd_tdb.has_value() ||
         options.partner_jd_ut1.has_value())) {
        return false;
    }
    if (options.partner_jd_tdb.has_value() !=
        options.partner_jd_ut1.has_value()) {
        return false;
    }
    if (options.partner_latitude_deg &&
        !(*options.partner_latitude_deg > -90.0 &&
          *options.partner_latitude_deg < 90.0)) {
        return false;
    }
    if (options.partner_longitude_deg &&
        !(*options.partner_longitude_deg >= -180.0 &&
          *options.partner_longitude_deg <= 180.0)) {
        return false;
    }
    if (!qizheng::sixty_cycle_index(options.year_stem,
                                    options.year_branch)) {
        return false;
    }
    if (!(options.location.latitude_deg > -90.0 &&
          options.location.latitude_deg < 90.0)) {
        return false;
    }
    if (!(options.location.longitude_deg >= -180.0 &&
          options.location.longitude_deg <= 180.0)) {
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

struct LapRuntime {
    libliui_agency_host* host = nullptr;
    libliui_agency_world* world = nullptr;
    libliui_canvas_agency* bridge = nullptr;
    qizheng::app::LapFrameSnapshot frame_snapshot;
    std::optional<Window>* window = nullptr;
    qizheng::app::ShellState* shell = nullptr;
    qizheng::app::ShellViews* views = nullptr;
    std::function<void()> apply_input;
    std::function<void()> apply_partner_input;
    std::function<void()> apply_partner_clear_jd;
    std::function<void()> apply_composite_input;
    std::function<void()> apply_transit_search;
    std::function<void()> apply_relationship_filter;
    std::uint64_t command_token = 0;

    ~LapRuntime() {
        frame_snapshot.detach();
        if (world != nullptr) {
            (void)libliui_agency_world_set_action_handler(world, nullptr,
                                                         nullptr);
            (void)libliui_agency_world_set_input_handler(world, nullptr,
                                                        nullptr);
            if (command_token != 0) {
                (void)libliui_agency_world_remove_command_handler(
                    world, command_token);
                command_token = 0;
            }
        }
        if (bridge != nullptr) {
            libliui_canvas_agency_destroy(bridge);
            bridge = nullptr;
        }
        if (host != nullptr) {
            libliui_agency_host_destroy(host);
            host = nullptr;
            world = nullptr;
        }
    }
};

struct LapPump {
    std::jthread thread;

    static void LIBLIUI_CALL tick(void* userdata) {
        auto* runtime = static_cast<LapRuntime*>(userdata);
        if (runtime != nullptr && runtime->host != nullptr) {
            (void)libliui_agency_host_tick(runtime->host);
        }
    }

    void start(Application& application, LapRuntime* runtime) {
        thread = std::jthread([&application, runtime](std::stop_token stop) {
            while (!stop.stop_requested()) {
                (void)application.post(&LapPump::tick, runtime);
                std::this_thread::sleep_for(
                    std::chrono::milliseconds(16));
            }
        });
    }
};

[[nodiscard]] bool ends_with(std::string_view text,
                             std::string_view suffix) noexcept {
    return text.size() >= suffix.size() &&
           text.substr(text.size() - suffix.size()) == suffix;
}

void fill_observed_positions_view(
    qizheng::app::ChartViewModel& target,
    const qizheng::EphemerisProvider& provider,
    double latitude_deg, double longitude_deg, double elevation_m,
    bool aberration, bool refraction, double pressure_hpa, double temperature_c) {
    qizheng::ObservedPositionOptions obs;
    obs.include_parallax = true;
    obs.include_diurnal_aberration = aberration;
    obs.include_refraction = refraction;
    obs.refraction.pressure_hpa = pressure_hpa;
    obs.refraction.temperature_c = temperature_c;
    const auto vm = qizheng::app::make_observed_positions_view_model(
        provider, target.chart.request.jd_tdb, latitude_deg, longitude_deg,
        elevation_m, obs);
    if (!vm) {
        std::fprintf(stderr, "地面观测位置视图失败: %s\n", vm.error().c_str());
        target.observed_positions.reset();
        return;
    }
    target.observed_positions = *vm;
}

void fill_topocentric_positions_view(
    qizheng::app::ChartViewModel& target,
    const qizheng::EphemerisProvider& provider,
    double latitude_deg, double longitude_deg, double elevation_m) {
    const auto vm = qizheng::app::make_topocentric_positions_view_model(
        provider, target.chart.request.jd_tdb, latitude_deg, longitude_deg,
        elevation_m);
    if (!vm) {
        std::fprintf(stderr, "地面视位置对照视图失败: %s\n", vm.error().c_str());
        target.topocentric_positions.reset();
        return;
    }
    target.topocentric_positions = *vm;
}

void fill_dayun_view(
    qizheng::app::ChartViewModel& target,
    const qizheng::EphemerisProvider& provider, const Options& options) {
    qizheng::app::DayunViewOptions dy_opts;
    dy_opts.pillar_basis = options.pillar_basis;
    dy_opts.longitude_deg = options.location.longitude_deg;
    dy_opts.pillar_zone_name = options.pillar_zone;
    dy_opts.four_pillars.late_zi = options.pillar_late_zi;
    dy_opts.gender = options.dayun_gender;
    dy_opts.year_days = options.dayun_year_days;
    dy_opts.step_count = options.dayun_steps;
    dy_opts.display_zone_name = options.solar_term_zone;
    const auto vm = qizheng::app::make_dayun_view_model(
        provider, target.chart.request.jd_tdb, dy_opts);
    if (!vm) {
        std::fprintf(stderr, "八字大运视图失败: %s\n", vm.error().c_str());
        target.dayun.reset();
        return;
    }
    target.dayun = *vm;
}

void fill_solar_terms_view(
    qizheng::app::ChartViewModel& target,
    const qizheng::EphemerisProvider& provider,
    const std::string& zone_name) {
    const auto vm = qizheng::app::make_solar_terms_view_model(
        provider, target.chart.request.jd_tdb, zone_name);
    if (!vm) {
        std::fprintf(stderr, "二十四节气视图失败: %s\n",
                     vm.error().c_str());
        target.solar_terms.reset();
        return;
    }
    target.solar_terms = *vm;
}

void fill_stem_longevity_view(
    qizheng::app::ChartViewModel& target,
    qizheng::LongLifeRule rule) {
    if (!target.four_pillars_basis.has_value()) {
        target.stem_longevity.reset();
        return;
    }
    const auto vm = qizheng::app::make_stem_longevity_view_model(
        target.four_pillars_basis->pillars, rule);
    if (!vm) {
        std::fprintf(stderr, "十干十二长生视图失败: %s\n", vm.error().c_str());
        target.stem_longevity.reset();
        return;
    }
    target.stem_longevity = *vm;
}

void fill_stem_roots_exposure_view(
    qizheng::app::ChartViewModel& target) {
    if (!target.four_pillars_basis.has_value()) {
        target.stem_roots_exposure.reset();
        return;
    }
    const auto vm = qizheng::app::make_stem_roots_exposure_view_model(
        target.four_pillars_basis->pillars);
    if (!vm) {
        std::fprintf(stderr, "通根透出视图失败: %s\n", vm.error().c_str());
        target.stem_roots_exposure.reset();
        return;
    }
    target.stem_roots_exposure = *vm;
}

void fill_ziping_shensha_view(
    qizheng::app::ChartViewModel& target,
    const Options& options) {
    if (!target.four_pillars_basis.has_value()) {
        target.ziping_shensha.reset();
        return;
    }
    qizheng::app::ZipingShenshaViewOptions sopts;
    sopts.shensha.tian_yi_variant = options.ziping_ty_variant;
    sopts.shensha.tian_yi_mode = options.ziping_ty_mode;
    sopts.shensha.tiande_rule = options.ziping_td_rule;
    sopts.shensha.sanhe_ref_by_day_branch = options.ziping_sanhe_by_day;
    const auto vm = qizheng::app::make_ziping_shensha_view_model(
        target.four_pillars_basis->pillars, sopts);
    if (!vm) {
        std::fprintf(stderr, "子平神煞视图失败: %s\n", vm.error().c_str());
        target.ziping_shensha.reset();
        return;
    }
    target.ziping_shensha = *vm;
}

void fill_planetary_phase_view(
    qizheng::app::ChartViewModel& target,
    const qizheng::EphemerisProvider& provider,
    qizheng::ElongationMeasure measure,
    double half_days) {
    qizheng::app::PlanetaryPhaseViewOptions popts;
    popts.measure = measure;
    popts.half_window_days = half_days;
    const auto vm = qizheng::app::make_planetary_phase_view_model(
        provider, target.chart.request.jd_tdb, popts);
    if (!vm) {
        std::fprintf(stderr, "行星距角相位视图失败: %s\n", vm.error().c_str());
        target.planet_disk_phase.reset();
        return;
    }
    target.planet_disk_phase = *vm;
}

void fill_sun_elongation_view(
    qizheng::app::ChartViewModel& target,
    const qizheng::EphemerisProvider& provider,
    qizheng::Body body,
    qizheng::SunElongationFrame frame) {
    qizheng::app::SunElongationViewOptions sopts;
    sopts.body = body;
    sopts.frame = frame;
    const auto vm = qizheng::app::make_sun_elongation_view_model(
        provider, target.chart.request.jd_tdb, sopts);
    if (!vm) {
        std::fprintf(stderr, "行星合冲视图失败: %s\n", vm.error().c_str());
        target.sun_elongation.reset();
        return;
    }
    target.sun_elongation = *vm;
}

void fill_suyao_view(
    qizheng::app::ChartViewModel& target,
    int suyao_natal_mansion) {
    // 统一由星盘 jd_tdb 推导 UT1（ChartRequest 中 jd_ut1 在仅传 --jd-tdb 时保留构造默认值），
    // 保证农历生日与当前星盘时刻严格一致。
    const auto ut1 = qizheng::ut1_jd_from_tdb(target.chart.request.jd_tdb);
    if (!ut1) {
        target.suyao.reset();
        return;
    }
    const auto civil = qizheng::civil_from_ut1_jd(*ut1);
    if (!civil) {
        target.suyao.reset();
        return;
    }
    qizheng::app::SuyaoViewOptions soptions;
    if (suyao_natal_mansion >= 0) {
        soptions.natal_mansion = suyao_natal_mansion;
    }
    const auto vm = qizheng::app::make_suyao_view_model(*civil, soptions);
    if (!vm) {
        std::fprintf(stderr, "宿曜三九视图失败: %s\n", vm.error().c_str());
        target.suyao.reset();
        return;
    }
    target.suyao = *vm;
}

void fill_ganzhi_relations_view(
    qizheng::app::ChartViewModel& target) {
    if (!target.four_pillars_basis.has_value()) {
        target.ganzhi_relations.reset();
        return;
    }
    const auto vm = qizheng::app::make_ganzhi_relations_view_model(
        target.four_pillars_basis->pillars);
    if (!vm) {
        std::fprintf(stderr, "干支纳音关系视图失败: %s\n", vm.error().c_str());
        target.ganzhi_relations.reset();
        return;
    }
    target.ganzhi_relations = *vm;
}

void fill_ten_gods_view(
    qizheng::app::ChartViewModel& target) {
    if (!target.four_pillars_basis.has_value()) {
        target.ten_gods.reset();
        return;
    }
    const auto vm = qizheng::app::make_ten_gods_view_model(
        target.four_pillars_basis->pillars);
    if (!vm) {
        std::fprintf(stderr, "十神视图失败: %s\n", vm.error().c_str());
        target.ten_gods.reset();
        return;
    }
    target.ten_gods = *vm;
}

void fill_four_pillars_basis_view(
    qizheng::app::ChartViewModel& target,
    qizheng::FourPillarsTimeBasis basis, qizheng::LateZiRule late_zi,
    double longitude_deg, const std::string& zone_name) {
    qizheng::FourPillarsOptions fp_opts;
    fp_opts.late_zi = late_zi;
    const auto vm = qizheng::app::make_four_pillars_basis_view_model(
        target.chart.request.jd_tdb, basis,
        longitude_deg, zone_name, fp_opts);
    if (!vm) {
        std::fprintf(stderr, "四柱时间基准对照视图失败: %s\n",
                     vm.error().c_str());
        target.four_pillars_basis.reset();
        return;
    }
    target.four_pillars_basis = *vm;
}

void fill_time_zone_astro_view(
    qizheng::app::ChartViewModel& target,
    const std::vector<std::string>& names) {
    const auto vm = qizheng::app::make_time_zone_astro_view_model(
        target.chart.request.jd_tdb, names);
    if (!vm) {
        std::fprintf(stderr, "IANA 时区对照视图失败: %s\n",
                     vm.error().c_str());
        target.time_zone_astro.reset();
        return;
    }
    target.time_zone_astro = *vm;
}

void publish_lap_objects(libliui_canvas_agency* bridge,
                         const qizheng::app::ShellState& state,
                         const qizheng::app::ShellViews& views) {
    if (bridge == nullptr) {
        return;
    }
    std::deque<std::string> storage;
    const auto store = [&storage](std::string value) -> const char* {
        storage.push_back(std::move(value));
        return storage.back().c_str();
    };
    static const char* const kClickActions[] = {"click"};
    std::vector<libliui_canvas_agency_object> objects;
    objects.reserve(32);

    libliui_canvas_agency_object chart_button{};
    chart_button.struct_size = sizeof(chart_button);
    chart_button.id = "topbar.chart_kind";
    chart_button.role = "button";
    chart_button.name = store(
        "盘种：" +
        std::string{qizheng::app::chart_kind_label(state.kind)});
    chart_button.value = chart_kind_id_literal(state.kind);
    chart_button.description = "展开或收起盘种菜单";
    chart_button.bounds = libliui_rect{state.button_rect.x,
                                       state.button_rect.y,
                                       state.button_rect.width,
                                       state.button_rect.height};
    chart_button.flags = LIBLIUI_AGENCY_NODE_FOCUSABLE;
    chart_button.actions = kClickActions;
    chart_button.action_count = 1;
    objects.push_back(chart_button);

    libliui_canvas_agency_object input_button{};
    input_button.struct_size = sizeof(input_button);
    input_button.id = "topbar.time_location";
    input_button.role = "button";
    input_button.name = "时间/地点";
    input_button.description = "打开或关闭时间/地点输入面板";
    input_button.bounds = libliui_rect{state.input_button_rect.x,
                                       state.input_button_rect.y,
                                       state.input_button_rect.width,
                                       state.input_button_rect.height};
    input_button.flags = LIBLIUI_AGENCY_NODE_FOCUSABLE;
    input_button.actions = kClickActions;
    input_button.action_count = 1;
    objects.push_back(input_button);

    libliui_canvas_agency_object partner_button{};
    partner_button.struct_size = sizeof(partner_button);
    partner_button.id = "topbar.partner";
    partner_button.role = "button";
    partner_button.name = "第二盘";
    partner_button.description = "打开或关闭第二盘输入面板";
    partner_button.bounds = libliui_rect{
        state.partner_button_rect.x, state.partner_button_rect.y,
        state.partner_button_rect.width,
        state.partner_button_rect.height};
    partner_button.flags = LIBLIUI_AGENCY_NODE_FOCUSABLE;
    partner_button.actions = kClickActions;
    partner_button.action_count = 1;
    objects.push_back(partner_button);

    libliui_canvas_agency_object composite_button{};
    composite_button.struct_size = sizeof(composite_button);
    composite_button.id = "topbar.composite_reference";
    composite_button.role = "button";
    composite_button.name = "参考地点";
    composite_button.description =
        "打开或关闭组合盘宫头/参考地点面板";
    composite_button.bounds = libliui_rect{
        state.composite_button_rect.x,
        state.composite_button_rect.y,
        state.composite_button_rect.width,
        state.composite_button_rect.height};
    composite_button.flags = LIBLIUI_AGENCY_NODE_FOCUSABLE;
    composite_button.actions = kClickActions;
    composite_button.action_count = 1;
    objects.push_back(composite_button);

    if (qizheng::app::chart_has_search_panel(state.kind)) {
    libliui_canvas_agency_object transit_search_button{};
    transit_search_button.struct_size = sizeof(transit_search_button);
    transit_search_button.id = "topbar.transit_search";
    transit_search_button.role = "button";
    transit_search_button.name =
        state.kind == qizheng::app::ChartKind::WesternProgression
            ? "推运搜索"
            : (state.kind ==
                       qizheng::app::ChartKind::WesternSolarArc
                   ? "太阳弧搜索" : "流年搜索");
    transit_search_button.description =
        state.kind == qizheng::app::ChartKind::WesternProgression
            ? "打开或关闭推运日期范围搜索面板"
            : (state.kind ==
                       qizheng::app::ChartKind::WesternSolarArc
                   ? "打开或关闭太阳弧日期范围搜索面板"
                   : "打开或关闭流年日期范围搜索面板");
    transit_search_button.bounds = libliui_rect{
        state.transit_search_button_rect.x,
        state.transit_search_button_rect.y,
        state.transit_search_button_rect.width,
        state.transit_search_button_rect.height};
    transit_search_button.flags = LIBLIUI_AGENCY_NODE_FOCUSABLE;
    transit_search_button.actions = kClickActions;
    transit_search_button.action_count = 1;
    objects.push_back(transit_search_button);
    }

    if (state.kind == qizheng::app::ChartKind::WesternRelationship) {
        libliui_canvas_agency_object filter_button{};
        filter_button.struct_size = sizeof(filter_button);
        filter_button.id = "topbar.relationship_filter";
        filter_button.role = "button";
        filter_button.name = "相位筛选";
        filter_button.description =
            "打开或关闭关系盘跨盘相位筛选面板";
        filter_button.bounds = libliui_rect{
            state.relationship_filter_button_rect.x,
            state.relationship_filter_button_rect.y,
            state.relationship_filter_button_rect.width,
            state.relationship_filter_button_rect.height};
        filter_button.flags = LIBLIUI_AGENCY_NODE_FOCUSABLE;
        filter_button.actions = kClickActions;
        filter_button.action_count = 1;
        objects.push_back(filter_button);
    }

    if (state.menu_open) {
        const auto items = qizheng::app::chart_menu_items(state.kind);
        const libliui::ui::MenuDesc desc{items, -1, -1};
        for (std::uint32_t index = 0;
             index < qizheng::app::kChartKindCount; ++index) {
            const auto item_rect = libliui::ui::menu_item_rect(
                desc, state.menu_rect, index);
            if (!item_rect) {
                continue;
            }
            const qizheng::app::ChartKind kind =
                qizheng::app::chart_kind_at(index);
            libliui_canvas_agency_object item{};
            item.struct_size = sizeof(item);
            item.id = chart_menu_node_id(kind);
            item.role = "menu_item";
            item.name = store(std::string{
                qizheng::app::chart_kind_label(kind)});
            item.value = chart_kind_id_literal(kind);
            item.description = "切换盘种";
            item.bounds = libliui_rect{item_rect->x, item_rect->y,
                                       item_rect->width,
                                       item_rect->height};
            item.flags = LIBLIUI_AGENCY_NODE_FOCUSABLE;
            if (state.kind == kind) {
                item.flags |= LIBLIUI_AGENCY_NODE_CHECKED;
            }
            item.actions = kClickActions;
            item.action_count = 1;
            objects.push_back(item);
        }
    }

    if (state.input_open) {
        const qizheng::app::ShellInputLayout layout =
            qizheng::app::shell_input_layout(state.input_panel_rect);
        const auto add_field =
            [&](const char* id, const char* name, std::size_t index,
                const libliui::core::Rect& rect) {
                const auto& edit = state.input_edits[index];
                libliui_canvas_agency_object object{};
                object.struct_size = sizeof(object);
                object.id = id;
                object.role = "text_field";
                object.name = name;
                object.value =
                    store(edit ? std::string{edit->text()}
                               : std::string{});
                object.description =
                    "点击聚焦后用 input.inject 输入文本";
                object.bounds = libliui_rect{
                    rect.x, rect.y, rect.width, rect.height};
                object.flags =
                    static_cast<std::uint32_t>(
                        LIBLIUI_AGENCY_NODE_FOCUSABLE) |
                    static_cast<std::uint32_t>(
                        LIBLIUI_AGENCY_NODE_HAS_TEXT) |
                    static_cast<std::uint32_t>(
                        LIBLIUI_AGENCY_NODE_EDITABLE);
                if (state.input_focus == static_cast<int>(index)) {
                    object.flags |=
                        static_cast<std::uint32_t>(
                            LIBLIUI_AGENCY_NODE_FOCUSED);
                }
                object.actions = kClickActions;
                object.action_count = 1;
                objects.push_back(object);
            };
        add_field("input.time", "星盘时刻", 0, layout.time_field);
        add_field("input.local_time", "四柱用时", 1,
                  layout.local_time_field);
        add_field("input.year_pillar", "显式年柱", 2,
                  layout.year_pillar_field);
        add_field("input.month_branch", "月支", 3,
                  layout.month_branch_field);
        add_field("input.hour_branch", "时支", 4,
                  layout.hour_branch_field);
        add_field("input.latitude", "纬度", 5,
                  layout.latitude_field);
        add_field("input.longitude", "经度", 6,
                  layout.longitude_field);
        add_field("input.flow_age", "流年虚岁", 7,
                  layout.flow_age_field);
        add_field("input.return_target", "返照目标时刻", 8,
                  layout.return_target_field);
        add_field("input.target_time", "目标时刻", 9,
                  layout.target_time_field);

        const auto add_option =
            [&](const char* id, const char* name,
                const libliui::core::Rect& rect, bool checked) {
                libliui_canvas_agency_object object{};
                object.struct_size = sizeof(object);
                object.id = id;
                object.role = "radio_button";
                object.name = name;
                object.bounds = libliui_rect{
                    rect.x, rect.y, rect.width, rect.height};
                object.flags =
                    static_cast<std::uint32_t>(
                        LIBLIUI_AGENCY_NODE_FOCUSABLE);
                if (checked) {
                    object.flags |=
                        static_cast<std::uint32_t>(
                            LIBLIUI_AGENCY_NODE_CHECKED);
                }
                object.actions = kClickActions;
                object.action_count = 1;
                objects.push_back(object);
            };
        const libliui::core::Rect basis_rect = layout.basis_control;
        const float basis_half = basis_rect.width * 0.5f;
        add_option("input.basis.utc", "输入基准 UTC",
                   libliui::core::Rect{basis_rect.x, basis_rect.y,
                                       basis_half, basis_rect.height},
                   state.input_time_basis ==
                       qizheng::CivilTimeBasis::Utc);
        add_option("input.basis.ut1", "输入基准 UT1",
                   libliui::core::Rect{basis_rect.x + basis_half,
                                       basis_rect.y, basis_half,
                                       basis_rect.height},
                   state.input_time_basis ==
                       qizheng::CivilTimeBasis::Ut1);
        const libliui::core::Rect house_rect = layout.house_control;
        const float house_half = house_rect.width * 0.5f;
        add_option("input.house.placidus", "输入宫制 Placidus",
                   libliui::core::Rect{house_rect.x, house_rect.y,
                                       house_half, house_rect.height},
                   state.input_house_system ==
                       qizheng::western::HouseSystem::Placidus);
        add_option("input.house.whole_sign", "输入宫制 整宫制",
                   libliui::core::Rect{house_rect.x + house_half,
                                       house_rect.y, house_half,
                                       house_rect.height},
                   state.input_house_system ==
                       qizheng::western::HouseSystem::WholeSign);
        const libliui::core::Rect day_rect = layout.day_control;
        const float day_half = day_rect.width * 0.5f;
        add_option("input.day.day", "输入昼生",
                   libliui::core::Rect{day_rect.x, day_rect.y, day_half,
                                       day_rect.height},
                   state.input_day_birth);
        add_option("input.day.night", "输入夜生",
                   libliui::core::Rect{day_rect.x + day_half, day_rect.y,
                                       day_half, day_rect.height},
                   !state.input_day_birth);

        const auto add_button =
            [&](const char* id, const char* name,
                const libliui::core::Rect& rect) {
                libliui_canvas_agency_object object{};
                object.struct_size = sizeof(object);
                object.id = id;
                object.role = "button";
                object.name = name;
                object.bounds = libliui_rect{
                    rect.x, rect.y, rect.width, rect.height};
                object.flags =
                    static_cast<std::uint32_t>(
                        LIBLIUI_AGENCY_NODE_FOCUSABLE);
                object.actions = kClickActions;
                object.action_count = 1;
                objects.push_back(object);
            };
        add_button("input.apply", "应用", layout.apply_button);
        add_button("input.close", "取消", layout.close_button);
        add_button("input.flow_now", "填入当前虚岁",
                   layout.flow_age_now_button);
        const bool steps_enabled =
            !state.input_edits[1] ||
            state.input_edits[1]->text().empty();
        const auto add_step_button =
            [&](const char* id, const char* name,
                const libliui::core::Rect& rect) {
                libliui_canvas_agency_object object{};
                object.struct_size = sizeof(object);
                object.id = id;
                object.role = "button";
                object.name = name;
                object.description =
                    "步进年柱/月支/时支草稿；需点“应用”提交";
                object.bounds = libliui_rect{
                    rect.x, rect.y, rect.width, rect.height};
                object.flags =
                    static_cast<std::uint32_t>(
                        LIBLIUI_AGENCY_NODE_FOCUSABLE);
                if (!steps_enabled) {
                    object.flags |= static_cast<std::uint32_t>(
                        LIBLIUI_AGENCY_NODE_DISABLED);
                }
                object.actions = kClickActions;
                object.action_count = 1;
                objects.push_back(object);
            };
        add_step_button("input.year_pillar.prev", "年柱上一项",
                        layout.year_pillar_prev);
        add_step_button("input.year_pillar.next", "年柱下一项",
                        layout.year_pillar_next);
        add_step_button("input.month_branch.prev", "月支上一项",
                        layout.month_branch_prev);
        add_step_button("input.month_branch.next", "月支下一项",
                        layout.month_branch_next);
        add_step_button("input.hour_branch.prev", "时支上一项",
                        layout.hour_branch_prev);
        add_step_button("input.hour_branch.next", "时支下一项",
                        layout.hour_branch_next);
        const auto add_pick_button =
            [&](const char* id, const char* name,
                const libliui::core::Rect& rect) {
                libliui_canvas_agency_object object{};
                object.struct_size = sizeof(object);
                object.id = id;
                object.role = "button";
                object.name = name;
                object.description =
                    "打开干支选择菜单；仅改草稿，需点“应用”提交";
                object.bounds = libliui_rect{
                    rect.x, rect.y, rect.width, rect.height};
                object.flags =
                    static_cast<std::uint32_t>(
                        LIBLIUI_AGENCY_NODE_FOCUSABLE);
                if (!steps_enabled) {
                    object.flags |= static_cast<std::uint32_t>(
                        LIBLIUI_AGENCY_NODE_DISABLED);
                }
                object.actions = kClickActions;
                object.action_count = 1;
                objects.push_back(object);
            };
        add_pick_button("input.year_pillar.pick", "选择年柱",
                        layout.year_pillar_pick);
        add_pick_button("input.month_branch.pick", "选择月支",
                        layout.month_branch_pick);
        add_pick_button("input.hour_branch.pick", "选择时支",
                        layout.hour_branch_pick);

        if (state.input_picker_field >= 0) {
            const auto choices =
                qizheng::app::input_picker_choices(state);
            std::vector<libliui::ui::MenuItem> items;
            items.reserve(choices.size());
            for (const qizheng::app::InputPickerChoice& choice :
                 choices) {
                items.push_back(libliui::ui::MenuItem{
                    choice.label, {},
                    choice.checked
                        ? libliui::ui::MenuItemFlag::checked
                        : libliui::ui::MenuItemFlag::none});
            }
            const libliui::ui::MenuDesc desc{items, -1, -1};
            for (std::size_t index = 0; index < choices.size();
                 ++index) {
                const auto item_rect = libliui::ui::menu_item_rect(
                    desc, state.input_picker_rect,
                    static_cast<std::uint32_t>(index));
                if (!item_rect) {
                    continue;
                }
                libliui_canvas_agency_object object{};
                object.struct_size = sizeof(object);
                object.id = store(
                    "input.picker." + std::to_string(index));
                object.role = "menu_item";
                object.name = store(choices[index].label);
                object.value = store(choices[index].label);
                object.description = "写入年柱/月支/时支草稿";
                object.bounds = libliui_rect{
                    item_rect->x, item_rect->y, item_rect->width,
                    item_rect->height};
                object.flags =
                    static_cast<std::uint32_t>(
                        LIBLIUI_AGENCY_NODE_FOCUSABLE);
                if (choices[index].checked) {
                    object.flags |= static_cast<std::uint32_t>(
                        LIBLIUI_AGENCY_NODE_CHECKED);
                }
                object.actions = kClickActions;
                object.action_count = 1;
                objects.push_back(object);
            }
        }
    }

    if (state.partner_open) {
        const qizheng::app::ShellPartnerLayout layout =
            qizheng::app::shell_partner_layout(state.partner_panel_rect);
        const auto add_partner_field =
            [&](const char* id, const char* name, std::size_t index,
                const libliui::core::Rect& rect) {
                const auto& edit = state.partner_edits[index];
                libliui_canvas_agency_object object{};
                object.struct_size = sizeof(object);
                object.id = id;
                object.role = "text_field";
                object.name = name;
                object.value =
                    store(edit ? std::string{edit->text()}
                               : std::string{});
                object.description =
                    "点击聚焦后用 input.inject 输入文本";
                object.bounds = libliui_rect{
                    rect.x, rect.y, rect.width, rect.height};
                object.flags =
                    static_cast<std::uint32_t>(
                        LIBLIUI_AGENCY_NODE_FOCUSABLE) |
                    static_cast<std::uint32_t>(
                        LIBLIUI_AGENCY_NODE_HAS_TEXT) |
                    static_cast<std::uint32_t>(
                        LIBLIUI_AGENCY_NODE_EDITABLE);
                if (state.partner_focus == static_cast<int>(index)) {
                    object.flags |=
                        static_cast<std::uint32_t>(
                            LIBLIUI_AGENCY_NODE_FOCUSED);
                }
                object.actions = kClickActions;
                object.action_count = 1;
                objects.push_back(object);
            };
        add_partner_field("partner_input.time", "第二盘时刻", 0,
                          layout.time_field);
        add_partner_field("partner_input.latitude", "第二盘纬度", 1,
                          layout.latitude_field);
        add_partner_field("partner_input.longitude", "第二盘经度", 2,
                          layout.longitude_field);

        const auto add_partner_option =
            [&](const char* id, const char* name,
                const libliui::core::Rect& rect, bool checked) {
                libliui_canvas_agency_object object{};
                object.struct_size = sizeof(object);
                object.id = id;
                object.role = "radio_button";
                object.name = name;
                object.bounds = libliui_rect{
                    rect.x, rect.y, rect.width, rect.height};
                object.flags =
                    static_cast<std::uint32_t>(
                        LIBLIUI_AGENCY_NODE_FOCUSABLE);
                if (checked) {
                    object.flags |=
                        static_cast<std::uint32_t>(
                            LIBLIUI_AGENCY_NODE_CHECKED);
                }
                object.actions = kClickActions;
                object.action_count = 1;
                objects.push_back(object);
            };
        const libliui::core::Rect basis_rect = layout.basis_control;
        const float basis_half = basis_rect.width * 0.5f;
        add_partner_option(
            "partner_input.basis.utc", "第二盘时间基准 UTC",
            libliui::core::Rect{basis_rect.x, basis_rect.y, basis_half,
                                basis_rect.height},
            state.partner_time_basis == qizheng::CivilTimeBasis::Utc);
        add_partner_option(
            "partner_input.basis.ut1", "第二盘时间基准 UT1",
            libliui::core::Rect{basis_rect.x + basis_half,
                                basis_rect.y, basis_half,
                                basis_rect.height},
            state.partner_time_basis == qizheng::CivilTimeBasis::Ut1);

        const auto add_partner_button =
            [&](const char* id, const char* name,
                const libliui::core::Rect& rect) {
                libliui_canvas_agency_object object{};
                object.struct_size = sizeof(object);
                object.id = id;
                object.role = "button";
                object.name = name;
                object.bounds = libliui_rect{
                    rect.x, rect.y, rect.width, rect.height};
                object.flags =
                    static_cast<std::uint32_t>(
                        LIBLIUI_AGENCY_NODE_FOCUSABLE);
                object.actions = kClickActions;
                object.action_count = 1;
                objects.push_back(object);
            };
        add_partner_button("partner_input.apply", "应用",
                           layout.apply_button);
        add_partner_button("partner_input.close", "取消",
                           layout.close_button);
        if (state.partner_time_jd_override) {
            add_partner_button("partner_input.clear_jd",
                               "沿用第一盘时刻",
                               layout.clear_button);
        }
    }

    if (state.composite_open) {
        const qizheng::app::ShellCompositeLayout layout =
            qizheng::app::shell_composite_layout(
                state.composite_panel_rect);
        const auto add_composite_field =
            [&](const char* id, const char* name, std::size_t index,
                const libliui::core::Rect& rect) {
                const auto& edit = state.composite_edits[index];
                libliui_canvas_agency_object object{};
                object.struct_size = sizeof(object);
                object.id = id;
                object.role = "text_field";
                object.name = name;
                object.value =
                    store(edit ? std::string{edit->text()}
                               : std::string{});
                object.description =
                    "点击聚焦后用 input.inject 输入文本";
                object.bounds = libliui_rect{
                    rect.x, rect.y, rect.width, rect.height};
                object.flags =
                    static_cast<std::uint32_t>(
                        LIBLIUI_AGENCY_NODE_FOCUSABLE) |
                    static_cast<std::uint32_t>(
                        LIBLIUI_AGENCY_NODE_HAS_TEXT) |
                    static_cast<std::uint32_t>(
                        LIBLIUI_AGENCY_NODE_EDITABLE);
                if (state.composite_focus ==
                    static_cast<int>(index)) {
                    object.flags |=
                        static_cast<std::uint32_t>(
                            LIBLIUI_AGENCY_NODE_FOCUSED);
                }
                object.actions = kClickActions;
                object.action_count = 1;
                objects.push_back(object);
            };
        add_composite_field(
            "composite_input.latitude", "参考地点纬度", 0,
            layout.latitude_field);
        add_composite_field(
            "composite_input.longitude", "参考地点经度", 1,
            layout.longitude_field);

        const auto add_composite_option =
            [&](const char* id, const char* name,
                const libliui::core::Rect& rect, bool checked) {
                libliui_canvas_agency_object object{};
                object.struct_size = sizeof(object);
                object.id = id;
                object.role = "radio_button";
                object.name = name;
                object.bounds = libliui_rect{
                    rect.x, rect.y, rect.width, rect.height};
                object.flags =
                    static_cast<std::uint32_t>(
                        LIBLIUI_AGENCY_NODE_FOCUSABLE);
                if (checked) {
                    object.flags |=
                        static_cast<std::uint32_t>(
                            LIBLIUI_AGENCY_NODE_CHECKED);
                }
                object.actions = kClickActions;
                object.action_count = 1;
                objects.push_back(object);
            };
        const libliui::core::Rect method_rect =
            layout.method_control;
        const float method_half = method_rect.width * 0.5f;
        add_composite_option(
            "composite_input.method.midpoint", "中点宫头法",
            libliui::core::Rect{method_rect.x, method_rect.y,
                                method_half, method_rect.height},
            !state.composite_use_reference);
        add_composite_option(
            "composite_input.method.reference_place",
            "参考地点宫头法",
            libliui::core::Rect{method_rect.x + method_half,
                                method_rect.y, method_half,
                                method_rect.height},
            state.composite_use_reference);

        const auto add_composite_button =
            [&](const char* id, const char* name,
                const libliui::core::Rect& rect) {
                libliui_canvas_agency_object object{};
                object.struct_size = sizeof(object);
                object.id = id;
                object.role = "button";
                object.name = name;
                object.bounds = libliui_rect{
                    rect.x, rect.y, rect.width, rect.height};
                object.flags =
                    static_cast<std::uint32_t>(
                        LIBLIUI_AGENCY_NODE_FOCUSABLE);
                object.actions = kClickActions;
                object.action_count = 1;
                objects.push_back(object);
            };
        add_composite_button("composite_input.apply", "应用",
                             layout.apply_button);
        add_composite_button("composite_input.close", "取消",
                             layout.close_button);
        add_composite_button("composite_input.preset.first",
                             "取第一盘地点",
                             layout.first_preset_button);
        add_composite_button("composite_input.preset.second",
                             "取第二盘地点",
                             layout.second_preset_button);
    }

    if (state.transit_search_open) {
        const qizheng::app::ShellTransitSearchLayout layout =
            qizheng::app::shell_transit_search_layout(
                state.transit_search_panel_rect);
        const auto add_search_field =
            [&](const char* id, const char* name, std::size_t index,
                const libliui::core::Rect& rect) {
                const auto& edit = state.transit_search_edits[index];
                libliui_canvas_agency_object object{};
                object.struct_size = sizeof(object);
                object.id = id;
                object.role = "text_field";
                object.name = name;
                object.value =
                    store(edit ? std::string{edit->text()}
                               : std::string{});
                object.description =
                    "点击聚焦后用 input.inject 输入文本";
                object.bounds = libliui_rect{
                    rect.x, rect.y, rect.width, rect.height};
                object.flags =
                    static_cast<std::uint32_t>(
                        LIBLIUI_AGENCY_NODE_FOCUSABLE) |
                    static_cast<std::uint32_t>(
                        LIBLIUI_AGENCY_NODE_HAS_TEXT) |
                    static_cast<std::uint32_t>(
                        LIBLIUI_AGENCY_NODE_EDITABLE);
                if (state.transit_search_focus ==
                    static_cast<int>(index)) {
                    object.flags |=
                        static_cast<std::uint32_t>(
                            LIBLIUI_AGENCY_NODE_FOCUSED);
                }
                object.actions = kClickActions;
                object.action_count = 1;
                objects.push_back(object);
            };
        add_search_field("transit_search.start",
                         "搜索起始时刻", 0,
                         layout.start_field);
        add_search_field("transit_search.end",
                         "搜索结束时刻", 1,
                         layout.end_field);

        constexpr std::array<const char*, qizheng::western::kBodyCount>
            kBodyIds = {"transit_search.body.sun",
                        "transit_search.body.moon",
                        "transit_search.body.mercury",
                        "transit_search.body.venus",
                        "transit_search.body.mars",
                        "transit_search.body.jupiter",
                        "transit_search.body.saturn",
                        "transit_search.body.uranus",
                        "transit_search.body.neptune",
                        "transit_search.body.pluto"};
        constexpr std::array<const char*, qizheng::western::kBodyCount>
            kBodyNames = {"太阳", "月亮", "水星", "金星", "火星",
                          "木星", "土星", "天王星", "海王星",
                          "冥王星"};
        const float body_width =
            layout.body_control.width /
            static_cast<float>(qizheng::western::kBodyCount);
        for (std::size_t index = 0;
             index < qizheng::western::kBodyCount; ++index) {
            libliui_canvas_agency_object object{};
            object.struct_size = sizeof(object);
            object.id = kBodyIds[index];
            object.role = "radio_button";
            object.name = store(
                std::string{"流年星体 "} + kBodyNames[index]);
            object.bounds = libliui_rect{
                layout.body_control.x +
                    body_width *
                        static_cast<float>(index),
                layout.body_control.y, body_width,
                layout.body_control.height};
            object.flags =
                static_cast<std::uint32_t>(
                    LIBLIUI_AGENCY_NODE_FOCUSABLE);
            if (state.transit_search_body ==
                static_cast<int>(index)) {
                object.flags |=
                    static_cast<std::uint32_t>(
                        LIBLIUI_AGENCY_NODE_CHECKED);
            }
            object.actions = kClickActions;
            object.action_count = 1;
            objects.push_back(object);
        }

        const qizheng::app::TransitSearchMode search_mode =
            qizheng::app::chart_search_mode(state.kind);
        const qizheng::app::TransitSearchCurrent* search_current =
            views.transit_search != nullptr &&
                    views.transit_search->has_result &&
                    views.transit_search->mode == search_mode
                ? views.transit_search : nullptr;
        const std::size_t total =
            search_current != nullptr
                ? search_current->rows.size()
                : 0;
        const std::size_t pages =
            total == 0
                ? 1
                : (total + qizheng::app::kTransitSearchPageSize - 1) /
                      qizheng::app::kTransitSearchPageSize;
        const std::size_t page =
            std::min(state.transit_search_page, pages - 1);
        const auto add_search_button =
            [&](const char* id, const char* name,
                const libliui::core::Rect& rect, bool disabled) {
                libliui_canvas_agency_object object{};
                object.struct_size = sizeof(object);
                object.id = id;
                object.role = "button";
                object.name = name;
                object.bounds = libliui_rect{
                    rect.x, rect.y, rect.width, rect.height};
                object.flags =
                    static_cast<std::uint32_t>(
                        LIBLIUI_AGENCY_NODE_FOCUSABLE);
                if (disabled) {
                    object.flags |=
                        static_cast<std::uint32_t>(
                            LIBLIUI_AGENCY_NODE_DISABLED);
                }
                object.actions = kClickActions;
                object.action_count = 1;
                objects.push_back(object);
            };
        add_search_button("transit_search.apply", "搜索",
                          layout.apply_button, false);
        add_search_button("transit_search.prev", "上一页",
                          layout.prev_button, page == 0);
        add_search_button("transit_search.next", "下一页",
                          layout.next_button, page + 1 >= pages);
        add_search_button("transit_search.close", "取消",
                          layout.close_button, false);
    }

    if (state.relationship_filter_open) {
        const qizheng::app::ShellRelationshipFilterLayout layout =
            qizheng::app::shell_relationship_filter_layout(
                state.relationship_filter_panel_rect);
        const auto add_filter_option =
            [&](const char* id, const char* name,
                const libliui::core::Rect& rect,
                bool checked) {
                libliui_canvas_agency_object object{};
                object.struct_size = sizeof(object);
                object.id = id;
                object.role = "radio_button";
                object.name = name;
                object.bounds = libliui_rect{
                    rect.x, rect.y, rect.width, rect.height};
                object.flags =
                    static_cast<std::uint32_t>(
                        LIBLIUI_AGENCY_NODE_FOCUSABLE);
                if (checked) {
                    object.flags |=
                        static_cast<std::uint32_t>(
                            LIBLIUI_AGENCY_NODE_CHECKED);
                }
                object.actions = kClickActions;
                object.action_count = 1;
                objects.push_back(object);
            };
        constexpr std::array<const char*, 3> kAspectIds = {
            "relationship_filter.aspect.all",
            "relationship_filter.aspect.hard",
            "relationship_filter.aspect.soft"};
        constexpr std::array<const char*, 3> kAspectNames = {
            "相位分组 全部", "相位分组 合冲刑",
            "相位分组 六合拱"};
        const float aspect_width =
            layout.aspect_control.width / 3.0f;
        for (std::size_t index = 0; index < 3; ++index) {
            add_filter_option(
                kAspectIds[index], kAspectNames[index],
                libliui::core::Rect{
                    layout.aspect_control.x +
                        aspect_width *
                            static_cast<float>(index),
                    layout.aspect_control.y, aspect_width,
                    layout.aspect_control.height},
                state.relationship_filter_aspect ==
                    static_cast<int>(index));
        }
        constexpr std::array<const char*, 11> kBodyIds = {
            "relationship_filter.body.all",
            "relationship_filter.body.sun",
            "relationship_filter.body.moon",
            "relationship_filter.body.mercury",
            "relationship_filter.body.venus",
            "relationship_filter.body.mars",
            "relationship_filter.body.jupiter",
            "relationship_filter.body.saturn",
            "relationship_filter.body.uranus",
            "relationship_filter.body.neptune",
            "relationship_filter.body.pluto"};
        constexpr std::array<const char*, 11> kBodyNames = {
            "任一侧星体 全部", "任一侧星体 太阳",
            "任一侧星体 月亮", "任一侧星体 水星",
            "任一侧星体 金星", "任一侧星体 火星",
            "任一侧星体 木星", "任一侧星体 土星",
            "任一侧星体 天王星", "任一侧星体 海王星",
            "任一侧星体 冥王星"};
        const float body_width =
            layout.body_control.width / 11.0f;
        for (std::size_t index = 0; index < 11; ++index) {
            add_filter_option(
                kBodyIds[index], kBodyNames[index],
                libliui::core::Rect{
                    layout.body_control.x +
                        body_width * static_cast<float>(index),
                    layout.body_control.y, body_width,
                    layout.body_control.height},
                state.relationship_filter_body ==
                    static_cast<int>(index));
        }
        const auto add_filter_button =
            [&](const char* id, const char* name,
                const libliui::core::Rect& rect) {
                libliui_canvas_agency_object object{};
                object.struct_size = sizeof(object);
                object.id = id;
                object.role = "button";
                object.name = name;
                object.bounds = libliui_rect{
                    rect.x, rect.y, rect.width, rect.height};
                object.flags =
                    static_cast<std::uint32_t>(
                        LIBLIUI_AGENCY_NODE_FOCUSABLE);
                object.actions = kClickActions;
                object.action_count = 1;
                objects.push_back(object);
            };
        add_filter_button("relationship_filter.apply", "应用",
                          layout.apply_button);
        add_filter_button("relationship_filter.close", "取消",
                          layout.close_button);
    }

    const auto add_state = [&objects](const char* id, const char* name,
                                      const char* value) {
        libliui_canvas_agency_object object{};
        object.struct_size = sizeof(object);
        object.id = id;
        object.role = "label";
        object.name = name;
        object.value = value;
        object.bounds = libliui_rect{0.0f, 0.0f, 0.0f, 0.0f};
        objects.push_back(object);
    };
    add_state("state.chart_kind", "盘种",
              chart_kind_id_literal(state.kind));
    add_state("state.chart_kind_label", "盘种名称",
              store(std::string{
                  qizheng::app::chart_kind_label(state.kind)}));
    add_state("state.menu_open", "盘种菜单展开",
              state.menu_open ? "true" : "false");
    add_state("state.wheel_tip", "七政星曜点选提示",
              store(state.wheel_tip));
    add_state("state.input_open", "时间/地点面板展开",
              state.input_open ? "true" : "false");
    const char* input_picker_state = "none";
    if (state.input_picker_field == 2) {
        input_picker_state = state.input_picker_stem < 0
                                 ? "year_stem"
                                 : "year_branch";
    } else if (state.input_picker_field == 3) {
        input_picker_state = "month_branch";
    } else if (state.input_picker_field == 4) {
        input_picker_state = "hour_branch";
    }
    add_state("state.input_picker", "输入面板干支选择菜单",
              input_picker_state);
    add_state("state.input_error", "时间/地点输入错误",
              store(state.input_error));
    add_state("state.input_focus", "时间/地点输入焦点",
              state.input_focus < 0
                  ? "none"
                  : state.input_focus == 0
                        ? "time"
                        : state.input_focus == 1
                              ? "local_time"
                              : state.input_focus == 2
                                    ? "year_pillar"
                                    : state.input_focus == 3
                                          ? "month_branch"
                                          : state.input_focus == 4
                                                ? "hour_branch"
                                                : state.input_focus == 5
                                                      ? "latitude"
                                                      : state.input_focus == 6
                                                            ? "longitude"
                                                            : state.input_focus == 7
                                                                  ? "flow_age"
                                                                  : state.input_focus == 8
                                                                        ? "return_target"
                                                                        : "target_time");
    add_state("state.input_time_basis", "输入时间基准",
              state.input_time_basis ==
                      qizheng::CivilTimeBasis::Utc
                  ? "utc"
                  : "ut1");
    add_state("state.input_house_system", "输入宫制",
              store(std::string{house_system_id(
                  state.input_house_system)}));
    add_state("state.input_day_birth", "输入昼夜（卦气）",
              state.input_day_birth ? "day" : "night");
    add_state("state.partner_open", "第二盘面板展开",
              state.partner_open ? "true" : "false");
    add_state("state.partner_input_error", "第二盘输入错误",
              store(state.partner_error));
    add_state("state.partner_input_focus", "第二盘输入焦点",
              state.partner_focus < 0
                  ? "none"
                  : state.partner_focus == 0
                        ? "time"
                        : state.partner_focus == 1 ? "latitude"
                                                   : "longitude");
    add_state("state.partner_time_basis", "第二盘输入时间基准",
              state.partner_time_basis ==
                      qizheng::CivilTimeBasis::Utc
                  ? "utc"
                  : "ut1");
    add_state("state.partner_time_jd_override",
              "第二盘时刻为 JD 覆盖值",
              state.partner_time_jd_override ? "true" : "false");
    const qizheng::app::PartnerInputCurrent partner_fallback;
    const qizheng::app::PartnerInputCurrent& partner_current =
        views.partner != nullptr ? *views.partner : partner_fallback;
    add_state("state.partner_time_text", "当前第二盘覆盖时刻文本",
              store(partner_current.time_text));
    add_state("state.partner_latitude", "当前第二盘覆盖纬度",
              store(partner_current.latitude_text));
    add_state("state.partner_longitude", "当前第二盘覆盖经度",
              store(partner_current.longitude_text));
    add_state("state.composite_panel_open", "组合盘宫头面板展开",
              state.composite_open ? "true" : "false");
    add_state("state.composite_input_error", "组合盘宫头输入错误",
              store(state.composite_error));
    add_state("state.composite_input_focus", "组合盘宫头输入焦点",
              state.composite_focus < 0
                  ? "none"
                  : state.composite_focus == 0 ? "latitude"
                                              : "longitude");
    add_state("state.composite_input_method", "组合盘宫头草稿方法",
              state.composite_use_reference ? "reference_place"
                                            : "midpoint");
    const qizheng::app::CompositeInputCurrent composite_fallback;
    const qizheng::app::CompositeInputCurrent& composite_current =
        views.composite_input != nullptr
            ? *views.composite_input
            : composite_fallback;
    add_state("state.composite_house_method", "组合盘宫头已提交方法",
              composite_current.use_reference_place
                  ? "reference_place"
                  : "midpoint");
    add_state("state.composite_reference_latitude",
              "组合盘参考地点已提交纬度",
              store(composite_current.has_reference_location
                        ? qizheng::app::format_coordinate(
                              composite_current.reference_location
                                  .latitude_deg)
                        : std::string{}));
    add_state("state.composite_reference_longitude",
              "组合盘参考地点已提交经度",
              store(composite_current.has_reference_location
                        ? qizheng::app::format_coordinate(
                              composite_current.reference_location
                                  .longitude_deg)
                        : std::string{}));
    add_state("state.transit_search_open",
              "搜索面板展开（流年/推运/太阳弧）",
              state.transit_search_open ? "true" : "false");
    add_state("state.transit_search_mode", "当前搜索模式",
              state.kind == qizheng::app::ChartKind::WesternProgression
                  ? "progression"
                  : (state.kind ==
                             qizheng::app::ChartKind::WesternSolarArc
                         ? "solar_arc"
                         : (state.kind ==
                                    qizheng::app::ChartKind::WesternTransit
                                ? "transit" : "none")));
    add_state("state.transit_search_error", "搜索输入错误",
              store(state.transit_search_error));
    add_state("state.transit_search_focus", "搜索输入焦点",
              state.transit_search_focus < 0
                  ? "none"
                  : state.transit_search_focus == 0 ? "start" : "end");
    const qizheng::app::TransitSearchCurrent search_fallback;
    const qizheng::app::TransitSearchMode search_mode =
        qizheng::app::chart_search_mode(state.kind);
    const qizheng::app::TransitSearchCurrent& search_current =
        views.transit_search != nullptr &&
                views.transit_search->has_result &&
                views.transit_search->mode == search_mode
            ? *views.transit_search : search_fallback;
    add_state("state.transit_search_body", "当前搜索星体序号",
              store(std::to_string(static_cast<std::size_t>(
                  std::clamp(state.transit_search_body, 0,
                             static_cast<int>(
                                 qizheng::western::kBodyCount) -
                                 1)))));
    std::string search_text;
    if (search_current.has_result) {
        search_text = search_current.summary;
        for (const std::string& row : search_current.rows) {
            search_text += "；";
            search_text += row;
        }
    }
    add_state("state.transit_search", "当前页搜索结果的摘要与事件行",
              store(std::move(search_text)));
    std::string search_page;
    if (search_current.has_result &&
        !search_current.rows.empty()) {
        const std::size_t total = search_current.rows.size();
        const std::size_t pages =
            (total + qizheng::app::kTransitSearchPageSize - 1) /
            qizheng::app::kTransitSearchPageSize;
        const std::size_t page =
            std::min(state.transit_search_page, pages - 1);
        search_page = std::to_string(page + 1) + "/" +
                      std::to_string(pages);
    }
    add_state("state.transit_search_page", "当前页搜索页码",
              store(std::move(search_page)));
    const qizheng::app::ChartInputCurrent fallback;
    const qizheng::app::ChartInputCurrent& current =
        views.input != nullptr ? *views.input : fallback;
    add_state("state.has_civil_time", "当前时刻有民用文本",
              current.has_civil_time ? "true" : "false");
    add_state("state.time_text", "当前时刻文本",
              store(current.civil_time_text));
    add_state("state.time_basis", "当前时间基准",
              current.time_basis == qizheng::CivilTimeBasis::Utc
                  ? "utc"
                  : "ut1");
    add_state("state.latitude", "当前纬度",
              store(qizheng::app::format_coordinate(
                  current.location.latitude_deg)));
    add_state("state.longitude", "当前经度",
              store(qizheng::app::format_coordinate(
                  current.location.longitude_deg)));
    add_state("state.house_system", "当前宫制",
              store(std::string{house_system_id(
                  current.house_system)}));
    add_state("state.day_birth", "当前昼夜（卦气）",
              current.day_birth ? "day" : "night");
    add_state("state.return_target_text", "已提交返照目标时刻",
              store(current.return_target_text));
    add_state("state.target_time_text", "已提交目标时刻",
              store(current.target_time_text));
    const auto return_info = [](const qizheng::app::WesternViewModel*
                                    view) {
        std::string text;
        if (view == nullptr) {
            return text;
        }
        for (const auto& row : view->return_rows) {
            if (!text.empty()) {
                text += " · ";
            }
            text += row.label;
            text += " ";
            text += row.value;
        }
        return text;
    };
    add_state("state.solar_return", "太阳返照信息",
              store(return_info(views.western_solar_return)));
    add_state("state.lunar_return", "太阴返照信息",
              store(return_info(views.western_lunar_return)));
    const auto transit_info = [](const qizheng::app::WesternViewModel*
                                     view) {
        std::string text;
        if (view == nullptr) {
            return text;
        }
        for (const auto& row : view->transit_rows) {
            if (!text.empty()) {
                text += " · ";
            }
            text += row.label;
            text += " ";
            text += row.value;
        }
        return text;
    };
    add_state("state.transit", "流年信息",
              store(transit_info(views.western_transit)));
    const auto mundane_info =
        [](const qizheng::app::WesternViewModel* view) {
            std::string text;
            if (view == nullptr) {
                return text;
            }
            const auto civil = qizheng::civil_from_ut1_jd(
                view->chart.request.jd_ut1);
            if (!civil) {
                return text;
            }
            text = view->subtitle;
            text += " · UT1 " +
                    qizheng::app::format_civil_time(*civil);
            text += " · " + view->location_subtitle;
            return text;
        };
    add_state("state.mundane_chart", "天象单盘信息",
              store(mundane_info(views.western_mundane_chart)));
    const auto mundane_bodies =
        [](const qizheng::app::WesternViewModel* view) {
            std::string text;
            if (view == nullptr) {
                return text;
            }
            for (const auto& row : view->bodies) {
                if (!text.empty()) {
                    text += " · ";
                }
                text += row.name;
                text += " ";
                text += row.sign_degree;
                text += " ";
                text += row.house;
            }
            return text;
        };
    add_state("state.mundane_chart_bodies", "天象单盘十曜",
              store(mundane_bodies(views.western_mundane_chart)));
    const auto mundane_aspects =
        [](const qizheng::app::WesternViewModel* view) {
            std::string text;
            if (view == nullptr) {
                return text;
            }
            for (const auto& row : view->aspects) {
                if (!text.empty()) {
                    text += " · ";
                }
                text += row.text;
            }
            return text;
        };
    add_state("state.mundane_chart_aspects", "天象单盘相位",
              store(mundane_aspects(views.western_mundane_chart)));
    const auto progression_info =
        [](const qizheng::app::WesternViewModel* view) {
            std::string text;
            if (view == nullptr) {
                return text;
            }
            for (const auto& row : view->progression_rows) {
                if (!text.empty()) {
                    text += " · ";
                }
                text += row.label;
                text += " ";
                text += row.value;
            }
            return text;
        };
    add_state("state.progression", "推运信息",
              store(progression_info(views.western_progression)));
    add_state("state.tertiary_progression", "三限推运信息",
              store(progression_info(views.western_tertiary)));
    const auto tertiary_progression_aspects =
        [](const qizheng::app::WesternViewModel* view) {
            std::string text;
            if (view == nullptr) {
                return text;
            }
            for (const auto& row :
                 view->progression_cross_aspects) {
                if (!text.empty()) {
                    text += " · ";
                }
                text += row.text;
            }
            return text;
        };
    add_state("state.tertiary_progression_aspects",
              "三限推运相位",
              store(tertiary_progression_aspects(
                  views.western_tertiary)));
    add_state("state.tertiary_ii_progression",
              "三限 T II 推运信息",
              store(progression_info(
                  views.western_tertiary_ii)));
    add_state("state.tertiary_ii_progression_aspects",
              "三限 T II 推运相位",
              store(tertiary_progression_aspects(
                  views.western_tertiary_ii)));
    const auto primary_directions_summary =
        [](const qizheng::app::WesternViewModel* view) {
            std::string text;
            if (view == nullptr || !view->primary_directions) {
                return text;
            }
            for (const auto& row :
                 view->primary_directions->rows) {
                if (!text.empty()) {
                    text += " · ";
                }
                text += row.label;
                text += " ";
                text += row.value;
            }
            return text;
        };
    add_state("state.primary_directions", "主限方向汇总",
              store(primary_directions_summary(
                  views.western)));
    add_state("state.primary_angle_directions", "主限四角方向",
              store(views.western != nullptr &&
                            views.western->primary_directions
                        ? views.western->primary_directions
                              ->angle_directions
                        : std::string{}));
    add_state("state.primary_angle_years", "主限四角方向年数",
              store(views.western != nullptr &&
                            views.western->primary_directions
                        ? views.western->primary_directions
                              ->angle_years
                        : std::string{}));
    const auto primary_direction_options_text =
        [](const qizheng::app::WesternViewModel* view) {
            std::string text;
            if (view == nullptr || !view->primary_directions) {
                return text;
            }
            const auto& applied = *view->primary_directions;
            if (applied.arc_deg_per_year ==
                qizheng::western::primary_direction_arc_deg_per_year(
                    qizheng::western::PrimaryDirectionTimeKey::Ptolemy)) {
                text = "Ptolemy 键";
            } else if (applied.arc_deg_per_year ==
                       qizheng::western::
                           primary_direction_arc_deg_per_year(
                               qizheng::western::
                                   PrimaryDirectionTimeKey::Naibod)) {
                text = "Naibod 键";
            } else if (applied.arc_deg_per_year ==
                       qizheng::western::
                           primary_direction_arc_deg_per_year(
                               qizheng::western::
                                   PrimaryDirectionTimeKey::Cardan)) {
                text = "Cardan 键";
            } else {
                text = "自定义速率";
            }
            char buffer[128];
            std::snprintf(
                buffer, sizeof buffer,
                " · %.6f°/年 · %.4f 天/年 · %s",
                applied.arc_deg_per_year, applied.year_days,
                std::string{qizheng::western::
                                primary_direction_frame_name(
                                    applied.frame)}
                    .c_str());
            text += buffer;
            return text;
        };
    add_state("state.primary_direction_options", "主限选项",
              store(primary_direction_options_text(views.western)));
    add_state("state.regiomontanus_directions",
              "Regiomontanus 星体主限",
              store(views.western != nullptr &&
                            views.western->regiomontanus_directions
                        ? views.western->regiomontanus_directions
                              ->summary
                        : std::string{}));
    add_state("state.regiomontanus_directions_list",
              "Regiomontanus 星体主限列表",
              store(views.western != nullptr &&
                            views.western->regiomontanus_directions
                        ? views.western->regiomontanus_directions
                              ->entries_text
                        : std::string{}));
    add_state("state.regiomontanus_cusp_directions",
              "Regiomontanus 宫头主限",
              store(views.western != nullptr &&
                            views.western
                                ->regiomontanus_cusp_directions
                        ? views.western
                              ->regiomontanus_cusp_directions
                              ->summary
                        : std::string{}));
    add_state("state.regiomontanus_cusp_directions_list",
              "Regiomontanus 宫头主限列表",
              store(views.western != nullptr &&
                            views.western
                                ->regiomontanus_cusp_directions
                        ? views.western
                              ->regiomontanus_cusp_directions
                              ->entries_text
                        : std::string{}));
    add_state("state.regiomontanus_lunar_point_directions",
              "Regiomontanus 月球虚点主限",
              store(views.western != nullptr &&
                            views.western
                                ->regiomontanus_lunar_point_directions
                        ? views.western
                              ->regiomontanus_lunar_point_directions
                              ->summary
                        : std::string{}));
    add_state("state.regiomontanus_lunar_point_directions_list",
              "Regiomontanus 月球虚点主限列表",
              store(views.western != nullptr &&
                            views.western
                                ->regiomontanus_lunar_point_directions
                        ? views.western
                              ->regiomontanus_lunar_point_directions
                              ->entries_text
                        : std::string{}));
    add_state("state.regiomontanus_antiscion_directions",
              "Regiomontanus 映点与对映点主限",
              store(views.western != nullptr &&
                            views.western
                                ->regiomontanus_antiscion_directions
                        ? views.western
                              ->regiomontanus_antiscion_directions
                              ->summary
                        : std::string{}));
    add_state("state.regiomontanus_antiscion_directions_list",
              "Regiomontanus 映点与对映点主限列表",
              store(views.western != nullptr &&
                            views.western
                                ->regiomontanus_antiscion_directions
                        ? views.western
                              ->regiomontanus_antiscion_directions
                              ->entries_text
                        : std::string{}));
    add_state("state.regiomontanus_house_cusp_antiscion_directions",
              "Regiomontanus 宫头映点与对映点主限",
              store(views.western != nullptr &&
                            views.western
                                ->regiomontanus_house_cusp_antiscion_directions
                        ? views.western
                              ->regiomontanus_house_cusp_antiscion_directions
                              ->summary
                        : std::string{}));
    add_state(
        "state.regiomontanus_house_cusp_antiscion_directions_list",
        "Regiomontanus 宫头映点与对映点主限列表",
        store(views.western != nullptr &&
                      views.western
                          ->regiomontanus_house_cusp_antiscion_directions
                  ? views.western
                        ->regiomontanus_house_cusp_antiscion_directions
                        ->entries_text
                  : std::string{}));
    add_state("state.regiomontanus_lot_directions",
              "Regiomontanus 七赫尔墨斯点主限",
              store(views.western != nullptr &&
                            views.western->regiomontanus_lot_directions
                        ? views.western->regiomontanus_lot_directions
                              ->summary
                        : std::string{}));
    add_state("state.regiomontanus_lot_directions_list",
              "Regiomontanus 七赫尔墨斯点主限列表",
              store(views.western != nullptr &&
                            views.western->regiomontanus_lot_directions
                        ? views.western->regiomontanus_lot_directions
                              ->entries_text
                        : std::string{}));
    add_state("state.regiomontanus_auxiliary_point_directions",
              "Regiomontanus 四辅助点主限",
              store(views.western != nullptr &&
                            views.western
                                ->regiomontanus_auxiliary_point_directions
                        ? views.western
                              ->regiomontanus_auxiliary_point_directions
                              ->summary
                        : std::string{}));
    add_state("state.regiomontanus_auxiliary_point_directions_list",
              "Regiomontanus 四辅助点主限列表",
              store(views.western != nullptr &&
                            views.western
                                ->regiomontanus_auxiliary_point_directions
                        ? views.western
                              ->regiomontanus_auxiliary_point_directions
                              ->entries_text
                        : std::string{}));
    add_state("state.regiomontanus_midpoint_directions",
              "Regiomontanus 本命中点主限",
              store(views.western != nullptr &&
                            views.western
                                ->regiomontanus_midpoint_directions
                        ? views.western
                              ->regiomontanus_midpoint_directions
                              ->summary
                        : std::string{}));
    add_state("state.regiomontanus_midpoint_directions_list",
              "Regiomontanus 本命中点主限列表",
              store(views.western != nullptr &&
                            views.western
                                ->regiomontanus_midpoint_directions
                        ? views.western
                              ->regiomontanus_midpoint_directions
                              ->entries_text
                        : std::string{}));
    add_state("state.regiomontanus_extended_midpoint_directions",
              "Regiomontanus 扩展中点主限",
              store(views.western != nullptr &&
                            views.western
                                ->regiomontanus_extended_midpoint_directions
                        ? views.western
                              ->regiomontanus_extended_midpoint_directions
                              ->summary
                        : std::string{}));
    add_state(
        "state.regiomontanus_extended_midpoint_directions_list",
        "Regiomontanus 扩展中点主限列表",
        store(views.western != nullptr &&
                      views.western
                          ->regiomontanus_extended_midpoint_directions
                  ? views.western
                        ->regiomontanus_extended_midpoint_directions
                        ->entries_text
                  : std::string{}));
    add_state("state.regiomontanus_fixed_star_directions",
              "Regiomontanus 固定恒星主限",
              store(views.western != nullptr &&
                            views.western
                                ->regiomontanus_fixed_star_directions
                        ? views.western
                              ->regiomontanus_fixed_star_directions
                              ->summary
                        : std::string{}));
    add_state("state.regiomontanus_fixed_star_directions_list",
              "Regiomontanus 固定恒星主限列表",
              store(views.western != nullptr &&
                            views.western
                                ->regiomontanus_fixed_star_directions
                        ? views.western
                              ->regiomontanus_fixed_star_directions
                              ->entries_text
                        : std::string{}));
    add_state("state.meridian_fixed_star_directions",
              "Meridian 固定恒星主限",
              store(views.western != nullptr &&
                            views.western->meridian_fixed_star_directions
                        ? views.western->meridian_fixed_star_directions->summary
                        : std::string{}));
    add_state("state.meridian_fixed_star_directions_list",
              "Meridian 固定恒星主限列表",
              store(views.western != nullptr &&
                            views.western->meridian_fixed_star_directions
                        ? views.western->meridian_fixed_star_directions->entries_text
                        : std::string{}));
    add_state("state.topocentric_fixed_star_directions",
              "Topocentric 固定恒星主限",
              store(views.western != nullptr &&
                            views.western->topocentric_fixed_star_directions
                        ? views.western->topocentric_fixed_star_directions->summary
                        : std::string{}));
    add_state("state.topocentric_fixed_star_directions_list",
              "Topocentric 固定恒星主限列表",
              store(views.western != nullptr &&
                            views.western->topocentric_fixed_star_directions
                        ? views.western->topocentric_fixed_star_directions->entries_text
                        : std::string{}));
    add_state("state.koch_fixed_star_directions",
              "Koch 固定恒星主限",
              store(views.western != nullptr &&
                            views.western->koch_fixed_star_directions
                        ? views.western->koch_fixed_star_directions->summary
                        : std::string{}));
    add_state("state.koch_fixed_star_directions_list",
              "Koch 固定恒星主限列表",
              store(views.western != nullptr &&
                            views.western->koch_fixed_star_directions
                        ? views.western->koch_fixed_star_directions->entries_text
                        : std::string{}));
    add_state(
        "state.regiomontanus_fixed_star_lot_directions",
        "Regiomontanus 固定恒星至七点主限",
        store(views.western != nullptr &&
                      views.western
                          ->regiomontanus_fixed_star_lot_directions
                  ? views.western
                        ->regiomontanus_fixed_star_lot_directions
                        ->summary
                  : std::string{}));
    add_state(
        "state.regiomontanus_fixed_star_lot_directions_list",
        "Regiomontanus 固定恒星至七点主限列表",
        store(views.western != nullptr &&
                      views.western
                          ->regiomontanus_fixed_star_lot_directions
                  ? views.western
                        ->regiomontanus_fixed_star_lot_directions
                        ->entries_text
                  : std::string{}));
    add_state(
        "state.regiomontanus_fixed_star_auxiliary_point_directions",
        "Regiomontanus 固定恒星至辅助点主限",
        store(views.western != nullptr &&
                      views.western
                          ->regiomontanus_fixed_star_auxiliary_point_directions
                  ? views.western
                        ->regiomontanus_fixed_star_auxiliary_point_directions
                        ->summary
                  : std::string{}));
    add_state(
        "state.regiomontanus_fixed_star_auxiliary_point_directions_list",
        "Regiomontanus 固定恒星至辅助点主限列表",
        store(views.western != nullptr &&
                      views.western
                          ->regiomontanus_fixed_star_auxiliary_point_directions
                  ? views.western
                        ->regiomontanus_fixed_star_auxiliary_point_directions
                        ->entries_text
                  : std::string{}));
    add_state("state.meridian_directions", "Meridian 主限",
              store(views.western != nullptr &&
                            views.western->meridian_directions
                        ? views.western->meridian_directions->summary
                        : std::string{}));
    add_state("state.meridian_directions_list", "Meridian 主限列表",
              store(views.western != nullptr &&
                            views.western->meridian_directions
                        ? views.western->meridian_directions->entries_text
                        : std::string{}));
    add_state("state.topocentric_directions", "Topocentric 主限",
              store(views.western != nullptr &&
                            views.western->topocentric_directions
                        ? views.western->topocentric_directions->summary
                        : std::string{}));
    add_state("state.topocentric_directions_list",
              "Topocentric 主限列表",
              store(views.western != nullptr &&
                            views.western->topocentric_directions
                        ? views.western->topocentric_directions
                              ->entries_text
                        : std::string{}));
    add_state("state.koch_directions", "Koch 主限",
              store(views.western != nullptr &&
                            views.western->koch_directions
                        ? views.western->koch_directions->summary
                        : std::string{}));
    add_state("state.koch_directions_list", "Koch 主限列表",
              store(views.western != nullptr &&
                            views.western->koch_directions
                        ? views.western->koch_directions->entries_text
                        : std::string{}));
    add_state("state.true_solar_arc_directions", "真太阳弧主限",
              store(views.western != nullptr &&
                            views.western->true_solar_arc_directions
                        ? views.western->true_solar_arc_directions->summary
                        : std::string{}));
    add_state("state.true_solar_arc_directions_list", "真太阳弧主限列表",
              store(views.western != nullptr &&
                            views.western->true_solar_arc_directions
                        ? views.western->true_solar_arc_directions
                              ->entries_text
                        : std::string{}));
    add_state("state.mercury_motion_events", "水星入座与留",
              store(views.western != nullptr &&
                            views.western->mercury_motion_events
                        ? views.western->mercury_motion_events->summary
                        : std::string{}));
    add_state("state.mercury_motion_events_list", "水星入座与留列表",
              store(views.western != nullptr &&
                            views.western->mercury_motion_events
                        ? views.western->mercury_motion_events->entries_text
                        : std::string{}));
    add_state("state.term_distribution", "界限分布",
              store(views.western != nullptr &&
                            views.western->term_distribution
                        ? views.western->term_distribution->summary
                        : std::string{}));
    add_state("state.term_distribution_list", "界限分布列表",
              store(views.western != nullptr &&
                            views.western->term_distribution
                        ? views.western->term_distribution->entries_text
                        : std::string{}));
    add_state("state.circumambulations", "界限绕行",
              store(views.western != nullptr &&
                            views.western->circumambulations
                        ? views.western->circumambulations->summary
                        : std::string{}));
    add_state("state.circumambulations_list", "界限绕行列表",
              store(views.western != nullptr &&
                            views.western->circumambulations
                        ? views.western->circumambulations->entries_text
                        : std::string{}));
    add_state("state.meridian_cusp_directions", "Meridian 宫头主限",
              store(views.western != nullptr &&
                            views.western->meridian_cusp_directions
                        ? views.western->meridian_cusp_directions->summary
                        : std::string{}));
    add_state("state.meridian_cusp_directions_list", "Meridian 宫头主限列表",
              store(views.western != nullptr &&
                            views.western->meridian_cusp_directions
                        ? views.western->meridian_cusp_directions->entries_text
                        : std::string{}));
    add_state("state.topocentric_cusp_directions", "Topocentric 宫头主限",
              store(views.western != nullptr &&
                            views.western->topocentric_cusp_directions
                        ? views.western->topocentric_cusp_directions->summary
                        : std::string{}));
    add_state("state.topocentric_cusp_directions_list", "Topocentric 宫头主限列表",
              store(views.western != nullptr &&
                            views.western->topocentric_cusp_directions
                        ? views.western->topocentric_cusp_directions->entries_text
                        : std::string{}));
    add_state("state.koch_cusp_directions", "Koch 宫头主限",
              store(views.western != nullptr &&
                            views.western->koch_cusp_directions
                        ? views.western->koch_cusp_directions->summary
                        : std::string{}));
    add_state("state.koch_cusp_directions_list", "Koch 宫头主限列表",
              store(views.western != nullptr &&
                            views.western->koch_cusp_directions
                        ? views.western->koch_cusp_directions->entries_text
                        : std::string{}));
    add_state("state.meridian_lot_directions", "Meridian 赫尔墨斯点主限",
              store(views.western != nullptr && views.western->meridian_lot_directions
                        ? views.western->meridian_lot_directions->summary
                        : std::string{}));
    add_state("state.meridian_lot_directions_list", "Meridian 赫尔墨斯点主限列表",
              store(views.western != nullptr && views.western->meridian_lot_directions
                        ? views.western->meridian_lot_directions->entries_text
                        : std::string{}));
    add_state("state.topocentric_lot_directions", "Topocentric 赫尔墨斯点主限",
              store(views.western != nullptr && views.western->topocentric_lot_directions
                        ? views.western->topocentric_lot_directions->summary
                        : std::string{}));
    add_state("state.topocentric_lot_directions_list", "Topocentric 赫尔墨斯点主限列表",
              store(views.western != nullptr && views.western->topocentric_lot_directions
                        ? views.western->topocentric_lot_directions->entries_text
                        : std::string{}));
    add_state("state.koch_lot_directions", "Koch 赫尔墨斯点主限",
              store(views.western != nullptr && views.western->koch_lot_directions
                        ? views.western->koch_lot_directions->summary
                        : std::string{}));
    add_state("state.koch_lot_directions_list", "Koch 赫尔墨斯点主限列表",
              store(views.western != nullptr && views.western->koch_lot_directions
                        ? views.western->koch_lot_directions->entries_text
                        : std::string{}));
    add_state("state.meridian_auxiliary_point_directions", "Meridian 四辅助点主限",
              store(views.western != nullptr && views.western->meridian_auxiliary_point_directions
                        ? views.western->meridian_auxiliary_point_directions->summary
                        : std::string{}));
    add_state("state.meridian_auxiliary_point_directions_list", "Meridian 四辅助点主限列表",
              store(views.western != nullptr && views.western->meridian_auxiliary_point_directions
                        ? views.western->meridian_auxiliary_point_directions->entries_text
                        : std::string{}));
    add_state("state.topocentric_auxiliary_point_directions", "Topocentric 四辅助点主限",
              store(views.western != nullptr && views.western->topocentric_auxiliary_point_directions
                        ? views.western->topocentric_auxiliary_point_directions->summary
                        : std::string{}));
    add_state("state.topocentric_auxiliary_point_directions_list", "Topocentric 四辅助点主限列表",
              store(views.western != nullptr && views.western->topocentric_auxiliary_point_directions
                        ? views.western->topocentric_auxiliary_point_directions->entries_text
                        : std::string{}));
    add_state("state.koch_auxiliary_point_directions", "Koch 四辅助点主限",
              store(views.western != nullptr && views.western->koch_auxiliary_point_directions
                        ? views.western->koch_auxiliary_point_directions->summary
                        : std::string{}));
    add_state("state.koch_auxiliary_point_directions_list", "Koch 四辅助点主限列表",
              store(views.western != nullptr && views.western->koch_auxiliary_point_directions
                        ? views.western->koch_auxiliary_point_directions->entries_text
                        : std::string{}));
    add_state("state.meridian_antiscion_directions", "Meridian 映点主限",
              store(views.western != nullptr && views.western->meridian_antiscion_directions
                        ? views.western->meridian_antiscion_directions->summary
                        : std::string{}));
    add_state("state.meridian_antiscion_directions_list", "Meridian 映点主限列表",
              store(views.western != nullptr && views.western->meridian_antiscion_directions
                        ? views.western->meridian_antiscion_directions->entries_text
                        : std::string{}));
    add_state("state.topocentric_antiscion_directions", "Topocentric 映点主限",
              store(views.western != nullptr && views.western->topocentric_antiscion_directions
                        ? views.western->topocentric_antiscion_directions->summary
                        : std::string{}));
    add_state("state.topocentric_antiscion_directions_list", "Topocentric 映点主限列表",
              store(views.western != nullptr && views.western->topocentric_antiscion_directions
                        ? views.western->topocentric_antiscion_directions->entries_text
                        : std::string{}));
    add_state("state.koch_antiscion_directions", "Koch 映点主限",
              store(views.western != nullptr && views.western->koch_antiscion_directions
                        ? views.western->koch_antiscion_directions->summary
                        : std::string{}));
    add_state("state.koch_antiscion_directions_list", "Koch 映点主限列表",
              store(views.western != nullptr && views.western->koch_antiscion_directions
                        ? views.western->koch_antiscion_directions->entries_text
                        : std::string{}));
    add_state("state.meridian_midpoint_directions", "Meridian 中点主限",
              store(views.western != nullptr && views.western->meridian_midpoint_directions
                        ? views.western->meridian_midpoint_directions->summary
                        : std::string{}));
    add_state("state.meridian_midpoint_directions_list", "Meridian 中点主限列表",
              store(views.western != nullptr && views.western->meridian_midpoint_directions
                        ? views.western->meridian_midpoint_directions->entries_text
                        : std::string{}));
    add_state("state.topocentric_midpoint_directions", "Topocentric 中点主限",
              store(views.western != nullptr && views.western->topocentric_midpoint_directions
                        ? views.western->topocentric_midpoint_directions->summary
                        : std::string{}));
    add_state("state.topocentric_midpoint_directions_list", "Topocentric 中点主限列表",
              store(views.western != nullptr && views.western->topocentric_midpoint_directions
                        ? views.western->topocentric_midpoint_directions->entries_text
                        : std::string{}));
    add_state("state.koch_midpoint_directions", "Koch 中点主限",
              store(views.western != nullptr && views.western->koch_midpoint_directions
                        ? views.western->koch_midpoint_directions->summary
                        : std::string{}));
    add_state("state.koch_midpoint_directions_list", "Koch 中点主限列表",
              store(views.western != nullptr && views.western->koch_midpoint_directions
                        ? views.western->koch_midpoint_directions->entries_text
                        : std::string{}));
    add_state("state.meridian_house_cusp_antiscion_directions", "Meridian 宫头映点主限",
              store(views.western != nullptr && views.western->meridian_house_cusp_antiscion_directions
                        ? views.western->meridian_house_cusp_antiscion_directions->summary
                        : std::string{}));
    add_state("state.meridian_house_cusp_antiscion_directions_list", "Meridian 宫头映点主限列表",
              store(views.western != nullptr && views.western->meridian_house_cusp_antiscion_directions
                        ? views.western->meridian_house_cusp_antiscion_directions->entries_text
                        : std::string{}));
    add_state("state.topocentric_house_cusp_antiscion_directions", "Topocentric 宫头映点主限",
              store(views.western != nullptr && views.western->topocentric_house_cusp_antiscion_directions
                        ? views.western->topocentric_house_cusp_antiscion_directions->summary
                        : std::string{}));
    add_state("state.topocentric_house_cusp_antiscion_directions_list", "Topocentric 宫头映点主限列表",
              store(views.western != nullptr && views.western->topocentric_house_cusp_antiscion_directions
                        ? views.western->topocentric_house_cusp_antiscion_directions->entries_text
                        : std::string{}));
    add_state("state.koch_house_cusp_antiscion_directions", "Koch 宫头映点主限",
              store(views.western != nullptr && views.western->koch_house_cusp_antiscion_directions
                        ? views.western->koch_house_cusp_antiscion_directions->summary
                        : std::string{}));
    add_state("state.koch_house_cusp_antiscion_directions_list", "Koch 宫头映点主限列表",
              store(views.western != nullptr && views.western->koch_house_cusp_antiscion_directions
                        ? views.western->koch_house_cusp_antiscion_directions->entries_text
                        : std::string{}));
    add_state("state.meridian_extended_midpoint_directions", "Meridian 扩展中点主限",
              store(views.western != nullptr && views.western->meridian_extended_midpoint_directions
                        ? views.western->meridian_extended_midpoint_directions->summary
                        : std::string{}));
    add_state("state.meridian_extended_midpoint_directions_list", "Meridian 扩展中点主限列表",
              store(views.western != nullptr && views.western->meridian_extended_midpoint_directions
                        ? views.western->meridian_extended_midpoint_directions->entries_text
                        : std::string{}));
    add_state("state.topocentric_extended_midpoint_directions", "Topocentric 扩展中点主限",
              store(views.western != nullptr && views.western->topocentric_extended_midpoint_directions
                        ? views.western->topocentric_extended_midpoint_directions->summary
                        : std::string{}));
    add_state("state.topocentric_extended_midpoint_directions_list", "Topocentric 扩展中点主限列表",
              store(views.western != nullptr && views.western->topocentric_extended_midpoint_directions
                        ? views.western->topocentric_extended_midpoint_directions->entries_text
                        : std::string{}));
    add_state("state.koch_extended_midpoint_directions", "Koch 扩展中点主限",
              store(views.western != nullptr && views.western->koch_extended_midpoint_directions
                        ? views.western->koch_extended_midpoint_directions->summary
                        : std::string{}));
    add_state("state.koch_extended_midpoint_directions_list", "Koch 扩展中点主限列表",
              store(views.western != nullptr && views.western->koch_extended_midpoint_directions
                        ? views.western->koch_extended_midpoint_directions->entries_text
                        : std::string{}));
    add_state("state.meridian_lunar_point_directions", "Meridian 月球虚点主限",
              store(views.western != nullptr && views.western->meridian_lunar_point_directions
                        ? views.western->meridian_lunar_point_directions->summary
                        : std::string{}));
    add_state("state.meridian_lunar_point_directions_list", "Meridian 月球虚点主限列表",
              store(views.western != nullptr && views.western->meridian_lunar_point_directions
                        ? views.western->meridian_lunar_point_directions->entries_text
                        : std::string{}));
    add_state("state.topocentric_lunar_point_directions", "Topocentric 月球虚点主限",
              store(views.western != nullptr && views.western->topocentric_lunar_point_directions
                        ? views.western->topocentric_lunar_point_directions->summary
                        : std::string{}));
    add_state("state.topocentric_lunar_point_directions_list", "Topocentric 月球虚点主限列表",
              store(views.western != nullptr && views.western->topocentric_lunar_point_directions
                        ? views.western->topocentric_lunar_point_directions->entries_text
                        : std::string{}));
    add_state("state.koch_lunar_point_directions", "Koch 月球虚点主限",
              store(views.western != nullptr && views.western->koch_lunar_point_directions
                        ? views.western->koch_lunar_point_directions->summary
                        : std::string{}));
    add_state("state.koch_lunar_point_directions_list", "Koch 月球虚点主限列表",
              store(views.western != nullptr && views.western->koch_lunar_point_directions
                        ? views.western->koch_lunar_point_directions->entries_text
                        : std::string{}));
    add_state("state.aspect_patterns", "相位格局",
              store(views.western != nullptr &&
                            views.western->aspect_patterns
                        ? views.western->aspect_patterns
                              ->summary
                        : std::string{}));
    add_state("state.house_cusp_aspect_patterns", "宫头参与相位格局",
              store(views.western != nullptr &&
                            views.western
                                ->house_cusp_aspect_patterns
                        ? views.western
                              ->house_cusp_aspect_patterns
                              ->summary
                        : std::string{}));
    add_state("state.hermetic_lot_aspect_patterns",
              "赫尔墨斯点参与相位格局",
              store(views.western != nullptr &&
                            views.western
                                ->hermetic_lot_aspect_patterns
                        ? views.western
                              ->hermetic_lot_aspect_patterns
                              ->summary
                        : std::string{}));
    add_state("state.auxiliary_point_aspect_patterns",
              "辅助点参与相位格局",
              store(views.western != nullptr &&
                            views.western
                                ->auxiliary_point_aspect_patterns
                        ? views.western
                              ->auxiliary_point_aspect_patterns
                              ->summary
                        : std::string{}));
    add_state("state.acg_lines", "ACG 地理线",
              store(views.western != nullptr &&
                            views.western->acg
                        ? views.western->acg->lines_text
                        : std::string{}));
    add_state("state.acg_proximities", "ACG 地点最近线",
              store(views.western != nullptr &&
                            views.western->acg
                        ? views.western->acg
                              ->proximities_text
                        : std::string{}));
    add_state("state.gauquelin", "高奎林 36 扇区",
              store(views.western != nullptr &&
                            views.western->gauquelin
                        ? views.western->gauquelin->summary
                        : std::string{}));
    add_state("state.gauquelin_bodies", "高奎林扇区星体",
              store(views.western != nullptr &&
                            views.western->gauquelin
                        ? views.western->gauquelin
                              ->bodies_text
                        : std::string{}));
    add_state("state.gauquelin_sectors", "高奎林扇区计数",
              store(views.western != nullptr &&
                            views.western->gauquelin
                        ? views.western->gauquelin
                              ->sectors_text
                        : std::string{}));
    add_state("state.lunar_points", "交点与莉莉丝",
              store(views.western != nullptr &&
                            views.western->lunar_points
                        ? views.western->lunar_points->summary
                        : std::string{}));
    add_state("state.lunar_points_list", "交点与莉莉丝列表",
              store(views.western != nullptr &&
                            views.western->lunar_points
                        ? views.western->lunar_points
                              ->points_text
                        : std::string{}));
    add_state("state.auxiliary_points", "辅助点",
              store(views.western != nullptr &&
                            views.western->auxiliary_points
                        ? views.western->auxiliary_points
                              ->summary
                        : std::string{}));
    add_state("state.auxiliary_points_list", "辅助点列表",
              store(views.western != nullptr &&
                            views.western->auxiliary_points
                        ? views.western->auxiliary_points
                              ->points_text
                        : std::string{}));
    add_state("state.hermetic_lots", "赫尔墨斯点",
              store(views.western != nullptr &&
                            views.western->hermetic_lots
                        ? views.western->hermetic_lots
                              ->summary
                        : std::string{}));
    add_state("state.hermetic_lots_list", "赫尔墨斯点列表",
              store(views.western != nullptr &&
                            views.western->hermetic_lots
                        ? views.western->hermetic_lots
                              ->positions_text
                        : std::string{}));
    add_state("state.custom_lot", "自定义阿拉伯点",
              store(views.western != nullptr &&
                            views.western->custom_lot
                        ? views.western->custom_lot->summary
                        : std::string{}));
    add_state("state.traditional_lots", "传统阿拉伯点",
              store(views.western != nullptr &&
                            views.western->traditional_lots
                        ? views.western->traditional_lots->summary
                        : std::string{}));
    add_state("state.traditional_lots_list", "传统阿拉伯点列表",
              store(views.western != nullptr &&
                            views.western->traditional_lots
                        ? views.western->traditional_lots->entries_text
                        : std::string{}));
    add_state("state.receptions", "古典行星接纳",
              store(views.western != nullptr &&
                            views.western->receptions
                        ? views.western->receptions->summary
                        : std::string{}));
    add_state("state.receptions_list", "接纳列表",
              store(views.western != nullptr &&
                            views.western->receptions
                        ? views.western->receptions
                              ->receptions_text
                        : std::string{}));
    add_state("state.mutual_receptions", "互惠接纳",
              store(views.western != nullptr &&
                            views.western->receptions
                        ? views.western->receptions
                              ->mutual_text
                        : std::string{}));
    add_state("state.solar_proximity", "太阳附近状态",
              store(views.western != nullptr &&
                            views.western->solar_proximity
                        ? views.western->solar_proximity->summary
                        : std::string{}));
    add_state("state.solar_proximity_bodies", "太阳附近状态列表",
              store(views.western != nullptr &&
                            views.western->solar_proximity
                        ? views.western->solar_proximity
                              ->bodies_text
                        : std::string{}));
    add_state("state.void_of_course", "月空亡",
              store(views.western != nullptr &&
                            views.western->void_of_course
                        ? views.western->void_of_course->summary
                        : std::string{}));
    add_state("state.void_of_course_details", "月空亡详情",
              store(views.western != nullptr &&
                            views.western->void_of_course
                        ? views.western->void_of_course
                              ->details_text
                        : std::string{}));
    add_state("state.house_almutens", "十二宫宫头宫神星",
              store(views.western != nullptr &&
                            views.western->house_almutens
                        ? views.western->house_almutens
                              ->summary
                        : std::string{}));
    add_state("state.house_almutens_list", "宫神星列表",
              store(views.western != nullptr &&
                            views.western->house_almutens
                        ? views.western->house_almutens
                              ->houses_text
                        : std::string{}));
    add_state("state.degree_almutens", "度数宫神星",
              store(views.western != nullptr &&
                            views.western->degree_almutens
                        ? views.western->degree_almutens
                              ->summary
                        : std::string{}));
    add_state("state.degree_almutens_list", "度数宫神星列表",
              store(views.western != nullptr &&
                            views.western->degree_almutens
                        ? views.western->degree_almutens
                              ->entries_text
                        : std::string{}));
    add_state("state.planetary_joys", "喜乐宫",
              store(views.western != nullptr &&
                            views.western->planetary_joys
                        ? views.western->planetary_joys
                              ->summary
                        : std::string{}));
    add_state("state.planetary_joys_list", "喜乐宫列表",
              store(views.western != nullptr &&
                            views.western->planetary_joys
                        ? views.western->planetary_joys
                              ->bodies_text
                        : std::string{}));
    add_state("state.dignity_scores", "必然尊贵评分",
              store(views.western != nullptr &&
                            views.western->dignity_scores
                        ? views.western->dignity_scores->summary
                        : std::string{}));
    add_state("state.dignity_scores_list", "尊贵评分列表",
              store(views.western != nullptr &&
                            views.western->dignity_scores
                        ? views.western->dignity_scores
                              ->bodies_text
                        : std::string{}));
    add_state("state.dispositors", "定位星链",
              store(views.western != nullptr &&
                            views.western->dispositors
                        ? views.western->dispositors->summary
                        : std::string{}));
    add_state("state.dispositors_list", "定位星链列表",
              store(views.western != nullptr &&
                            views.western->dispositors
                        ? views.western->dispositors
                              ->chains_text
                        : std::string{}));
    add_state("state.light_translations", "光线传递与收集",
              store(views.western != nullptr &&
                            views.western->light_transfer
                        ? views.western->light_transfer
                              ->summary
                        : std::string{}));
    add_state("state.light_translations_list", "传递光线列表",
              store(views.western != nullptr &&
                            views.western->light_transfer
                        ? views.western->light_transfer
                              ->translations_text
                        : std::string{}));
    add_state("state.light_collections", "收集光线列表",
              store(views.western != nullptr &&
                            views.western->light_transfer
                        ? views.western->light_transfer
                              ->collections_text
                        : std::string{}));
    add_state("state.hayz", "宗派半球与hayz",
              store(views.western != nullptr &&
                            views.western->hayz
                        ? views.western->hayz->summary
                        : std::string{}));
    add_state("state.hayz_list", "宗派半球与hayz列表",
              store(views.western != nullptr &&
                            views.western->hayz
                        ? views.western->hayz
                              ->bodies_text
                        : std::string{}));
    add_state("state.planetary_phases", "行星黄经相位",
              store(views.western != nullptr &&
                            views.western->planetary_phases
                        ? views.western->planetary_phases
                              ->summary
                        : std::string{}));
    add_state("state.planetary_phases_list", "行星黄经相位列表",
              store(views.western != nullptr &&
                            views.western->planetary_phases
                        ? views.western->planetary_phases
                              ->bodies_text
                        : std::string{}));
    add_state("state.accidental_dignities", "偶然尊贵",
              store(views.western != nullptr &&
                            views.western->accidental_dignities
                        ? views.western->accidental_dignities
                              ->summary
                        : std::string{}));
    add_state("state.accidental_dignities_list", "偶然尊贵列表",
              store(views.western != nullptr &&
                            views.western->accidental_dignities
                        ? views.western->accidental_dignities
                              ->bodies_text
                        : std::string{}));
    add_state("state.ephemeris_accidental_dignities",
              "星历层偶然尊贵",
              store(views.western != nullptr &&
                            views.western
                                ->ephemeris_accidental_dignities
                        ? views.western
                              ->ephemeris_accidental_dignities
                              ->summary
                        : std::string{}));
    add_state("state.ephemeris_accidental_dignities_list",
              "星历层偶然尊贵列表",
              store(views.western != nullptr &&
                            views.western
                                ->ephemeris_accidental_dignities
                        ? views.western
                              ->ephemeris_accidental_dignities
                              ->bodies_text
                        : std::string{}));
    add_state("state.ephemeris_accidental_points",
              "星历层偶然尊贵星历点",
              store(views.western != nullptr &&
                            views.western
                                ->ephemeris_accidental_dignities
                        ? views.western
                              ->ephemeris_accidental_dignities
                              ->points_text
                        : std::string{}));
    add_state("state.dignity_totals", "尊贵合计",
              store(views.western != nullptr &&
                            views.western->dignity_totals
                        ? views.western->dignity_totals
                              ->summary
                        : std::string{}));
    add_state("state.dignity_totals_list", "尊贵合计列表",
              store(views.western != nullptr &&
                            views.western->dignity_totals
                        ? views.western->dignity_totals
                              ->bodies_text
                        : std::string{}));
    add_state("state.ephemeris_dignity_totals", "星历层尊贵合计",
              store(views.western != nullptr &&
                            views.western
                                ->ephemeris_dignity_totals
                        ? views.western
                              ->ephemeris_dignity_totals
                              ->summary
                        : std::string{}));
    add_state("state.ephemeris_dignity_totals_list",
              "星历层尊贵合计列表",
              store(views.western != nullptr &&
                            views.western
                                ->ephemeris_dignity_totals
                        ? views.western
                              ->ephemeris_dignity_totals
                              ->bodies_text
                        : std::string{}));
    add_state("state.besiegements", "夹宫与吉星围合",
              store(views.western != nullptr &&
                            views.western->besiegements
                        ? views.western->besiegements->summary
                        : std::string{}));
    add_state("state.besiegements_list", "凶星夹宫列表",
              store(views.western != nullptr &&
                            views.western->besiegements
                        ? views.western->besiegements
                              ->besiegements_text
                        : std::string{}));
    add_state("state.benefic_besiegements", "吉星围合列表",
              store(views.western != nullptr &&
                            views.western->besiegements
                        ? views.western->besiegements
                              ->benefic_besiegements_text
                        : std::string{}));
    add_state("state.ray_besiegements", "凶星光线围攻",
              store(views.western != nullptr &&
                            views.western->ray_besiegements
                        ? views.western->ray_besiegements
                              ->summary
                        : std::string{}));
    add_state("state.ray_besiegements_list", "凶星光线围攻列表",
              store(views.western != nullptr &&
                            views.western->ray_besiegements
                        ? views.western->ray_besiegements
                              ->ray_besiegements_text
                        : std::string{}));
    add_state("state.al_biruni_besiegements", "al-Biruni 围合",
              store(views.western != nullptr &&
                            views.western->al_biruni_besiegements
                        ? views.western->al_biruni_besiegements
                              ->summary
                        : std::string{}));
    add_state("state.al_biruni_besiegements_list",
              "al-Biruni 围合列表",
              store(views.western != nullptr &&
                            views.western->al_biruni_besiegements
                        ? views.western->al_biruni_besiegements
                              ->entries_text
                        : std::string{}));
    add_state("state.al_biruni_ray_besiegements",
              "al-Biruni 光线围困",
              store(views.western != nullptr &&
                            views.western
                                ->al_biruni_ray_besiegements
                        ? views.western
                              ->al_biruni_ray_besiegements
                              ->summary
                        : std::string{}));
    add_state("state.al_biruni_ray_besiegements_list",
              "al-Biruni 光线围困列表",
              store(views.western != nullptr &&
                            views.western
                                ->al_biruni_ray_besiegements
                        ? views.western
                              ->al_biruni_ray_besiegements
                              ->entries_text
                        : std::string{}));
    add_state("state.enclosure_interventions", "围困干预",
              store(views.western != nullptr &&
                            views.western
                                ->enclosure_interventions
                        ? views.western
                              ->enclosure_interventions
                              ->summary
                        : std::string{}));
    add_state("state.enclosure_interventions_list",
              "围困干预列表",
              store(views.western != nullptr &&
                            views.western
                                ->enclosure_interventions
                        ? views.western
                              ->enclosure_interventions
                              ->entries_text
                        : std::string{}));
    add_state("state.containments", "遏制",
              store(views.western != nullptr &&
                            views.western->containments
                        ? views.western->containments
                              ->summary
                        : std::string{}));
    add_state("state.containments_list", "遏制列表",
              store(views.western != nullptr &&
                            views.western->containments
                        ? views.western->containments
                              ->entries_text
                        : std::string{}));
    add_state("state.unmitigated_besiegements",
              "围攻虐待",
              store(views.western != nullptr &&
                            views.western
                                ->unmitigated_besiegements
                        ? views.western
                              ->unmitigated_besiegements
                              ->summary
                        : std::string{}));
    add_state("state.unmitigated_besiegements_list",
              "围攻虐待列表",
              store(views.western != nullptr &&
                            views.western
                                ->unmitigated_besiegements
                        ? views.western
                              ->unmitigated_besiegements
                              ->entries_text
                        : std::string{}));
    add_state("state.antiscion_positions", "映点位置",
              store(views.western != nullptr &&
                            views.western
                                ->antiscion_positions
                        ? views.western
                              ->antiscion_positions
                              ->summary
                        : std::string{}));
    add_state("state.antiscion_positions_list",
              "映点位置列表",
              store(views.western != nullptr &&
                            views.western
                                ->antiscion_positions
                        ? views.western
                              ->antiscion_positions
                              ->entries_text
                        : std::string{}));
    add_state("state.antiscion_contacts", "映点接触",
              store(views.western != nullptr &&
                            views.western
                                ->antiscion_contacts
                        ? views.western
                              ->antiscion_contacts
                              ->summary
                        : std::string{}));
    add_state("state.antiscion_contacts_list",
              "映点接触列表",
              store(views.western != nullptr &&
                            views.western
                                ->antiscion_contacts
                        ? views.western
                              ->antiscion_contacts
                              ->entries_text
                        : std::string{}));
    add_state("state.declination_positions",
              "赤纬位置",
              store(views.western != nullptr &&
                            views.western
                                ->declination_positions
                        ? views.western
                              ->declination_positions
                              ->summary
                        : std::string{}));
    add_state("state.declination_positions_list",
              "赤纬位置列表",
              store(views.western != nullptr &&
                            views.western
                                ->declination_positions
                        ? views.western
                              ->declination_positions
                              ->entries_text
                        : std::string{}));
    add_state("state.declination_aspects", "赤纬相位",
              store(views.western != nullptr &&
                            views.western
                                ->declination_aspects
                        ? views.western
                              ->declination_aspects
                              ->summary
                        : std::string{}));
    add_state("state.declination_aspects_list",
              "赤纬相位列表",
              store(views.western != nullptr &&
                            views.western
                                ->declination_aspects
                        ? views.western
                              ->declination_aspects
                              ->entries_text
                        : std::string{}));
    add_state("state.house_cusp_antiscia", "宫头映点",
              store(views.western != nullptr &&
                            views.western
                                ->house_cusp_antiscia
                        ? views.western
                              ->house_cusp_antiscia
                              ->summary
                        : std::string{}));
    add_state("state.house_cusp_antiscia_list",
              "宫头映点列表",
              store(views.western != nullptr &&
                            views.western
                                ->house_cusp_antiscia
                        ? views.western
                              ->house_cusp_antiscia
                              ->entries_text
                        : std::string{}));
    add_state("state.house_cusp_declinations",
              "宫头赤纬",
              store(views.western != nullptr &&
                            views.western
                                ->house_cusp_declinations
                        ? views.western
                              ->house_cusp_declinations
                              ->summary
                        : std::string{}));
    add_state("state.house_cusp_declinations_list",
              "宫头赤纬列表",
              store(views.western != nullptr &&
                            views.western
                                ->house_cusp_declinations
                        ? views.western
                              ->house_cusp_declinations
                              ->entries_text
                        : std::string{}));
    add_state("state.house_cusp_declination_aspects",
              "宫头赤纬相位",
              store(views.western != nullptr &&
                            views.western
                                ->house_cusp_declination_aspects
                        ? views.western
                              ->house_cusp_declination_aspects
                              ->summary
                        : std::string{}));
    add_state("state.house_cusp_declination_aspects_list",
              "宫头赤纬相位列表",
              store(views.western != nullptr &&
                            views.western
                                ->house_cusp_declination_aspects
                        ? views.western
                              ->house_cusp_declination_aspects
                              ->entries_text
                        : std::string{}));
    add_state("state.antiscion_aspects",
              "映点相位",
              store(views.western != nullptr &&
                            views.western->antiscion_aspects
                        ? views.western->antiscion_aspects
                              ->summary
                        : std::string{}));
    add_state("state.antiscion_aspects_list",
              "映点相位列表",
              store(views.western != nullptr &&
                            views.western->antiscion_aspects
                        ? views.western->antiscion_aspects
                              ->entries_text
                        : std::string{}));
    add_state("state.house_cusp_antiscion_aspects",
              "宫头映点相位",
              store(views.western != nullptr &&
                            views.western
                                ->house_cusp_antiscion_aspects
                        ? views.western
                              ->house_cusp_antiscion_aspects
                              ->summary
                        : std::string{}));
    add_state("state.house_cusp_antiscion_aspects_list",
              "宫头映点相位列表",
              store(views.western != nullptr &&
                            views.western
                                ->house_cusp_antiscion_aspects
                        ? views.western
                              ->house_cusp_antiscion_aspects
                              ->entries_text
                        : std::string{}));
    add_state("state.special_degrees", "特殊度数",
              store(views.western != nullptr &&
                            views.western->special_degrees
                        ? views.western->special_degrees
                              ->summary
                        : std::string{}));
    add_state("state.special_degrees_list", "特殊度数列表",
              store(views.western != nullptr &&
                            views.western->special_degrees
                        ? views.western->special_degrees
                              ->entries_text
                        : std::string{}));
    add_state("state.medieval_profection_angle_aspects",
              "中世纪小限角点相位",
              store(views.western != nullptr &&
                            views.western
                                ->medieval_profection_angle_aspects
                        ? views.western
                              ->medieval_profection_angle_aspects
                              ->summary
                        : std::string{}));
    add_state("state.medieval_profection_angle_aspects_list",
              "中世纪小限角点相位列表",
              store(views.western != nullptr &&
                            views.western
                                ->medieval_profection_angle_aspects
                        ? views.western
                              ->medieval_profection_angle_aspects
                              ->entries_text
                        : std::string{}));
    add_state("state.medieval_profection_aspects",
              "中世纪小限行星相位",
              store(views.western != nullptr &&
                            views.western
                                ->medieval_profection_aspects
                        ? views.western
                              ->medieval_profection_aspects
                              ->summary
                        : std::string{}));
    add_state("state.medieval_profection_aspects_list",
              "中世纪小限行星相位列表",
              store(views.western != nullptr &&
                            views.western
                                ->medieval_profection_aspects
                        ? views.western
                              ->medieval_profection_aspects
                              ->entries_text
                        : std::string{}));
    add_state("state.medieval_profection_lot_aspects",
              "中世纪小限福点相位",
              store(views.western != nullptr &&
                            views.western
                                ->medieval_profection_lot_aspects
                        ? views.western
                              ->medieval_profection_lot_aspects
                              ->summary
                        : std::string{}));
    add_state("state.medieval_profection_lot_aspects_list",
              "中世纪小限福点相位列表",
              store(views.western != nullptr &&
                            views.western
                                ->medieval_profection_lot_aspects
                        ? views.western
                              ->medieval_profection_lot_aspects
                              ->entries_text
                        : std::string{}));
    add_state("state.medieval_profection_hermetic_lot_aspects",
              "中世纪小限赫尔墨斯点相位",
              store(views.western != nullptr &&
                            views.western
                                ->medieval_profection_hermetic_lot_aspects
                        ? views.western
                              ->medieval_profection_hermetic_lot_aspects
                              ->summary
                        : std::string{}));
    add_state("state.medieval_profection_hermetic_lot_aspects_list",
              "中世纪小限赫尔墨斯点相位列表",
              store(views.western != nullptr &&
                            views.western
                                ->medieval_profection_hermetic_lot_aspects
                        ? views.western
                              ->medieval_profection_hermetic_lot_aspects
                              ->entries_text
                        : std::string{}));
    add_state("state.draconic_chart", "龙首盘",
              store(views.western != nullptr &&
                            views.western->draconic_chart
                        ? views.western->draconic_chart
                              ->summary
                        : std::string{}));
    add_state("state.draconic_chart_list", "龙首盘列表",
              store(views.western != nullptr &&
                            views.western->draconic_chart
                        ? views.western->draconic_chart
                              ->entries_text
                        : std::string{}));
    add_state("state.sidereal_chart", "恒星黄道盘",
              store(views.western != nullptr &&
                            views.western->sidereal_chart
                        ? views.western->sidereal_chart->summary
                        : std::string{}));
    add_state("state.sidereal_chart_list", "恒星黄道盘列表",
              store(views.western != nullptr &&
                            views.western->sidereal_chart
                        ? views.western->sidereal_chart
                              ->entries_text
                        : std::string{}));
    add_state("state.spica_sidereal_chart", "Spica 恒星黄道盘",
              store(views.western != nullptr &&
                            views.western->spica_sidereal_chart
                        ? views.western->spica_sidereal_chart
                              ->summary
                        : std::string{}));
    add_state("state.spica_sidereal_chart_list",
              "Spica 恒星黄道盘列表",
              store(views.western != nullptr &&
                            views.western->spica_sidereal_chart
                        ? views.western->spica_sidereal_chart
                              ->entries_text
                        : std::string{}));
    add_state("state.star_defined_sidereal_chart",
              "通用恒星定义恒星黄道盘",
              store(views.western != nullptr &&
                            views.western
                                ->star_defined_sidereal_chart
                        ? views.western
                              ->star_defined_sidereal_chart
                              ->summary
                        : std::string{}));
    add_state("state.star_defined_sidereal_chart_list",
              "通用恒星定义恒星黄道盘列表",
              store(views.western != nullptr &&
                            views.western
                                ->star_defined_sidereal_chart
                        ? views.western
                              ->star_defined_sidereal_chart
                              ->entries_text
                        : std::string{}));
    add_state("state.named_dynamic_sidereal_chart",
              "命名动态 ayanamsa 恒星黄道盘",
              store(views.western != nullptr &&
                            views.western
                                ->named_dynamic_sidereal_chart
                        ? views.western
                              ->named_dynamic_sidereal_chart
                              ->summary
                        : std::string{}));
    add_state("state.named_dynamic_sidereal_chart_list",
              "命名动态 ayanamsa 恒星黄道盘列表",
              store(views.western != nullptr &&
                            views.western
                                ->named_dynamic_sidereal_chart
                        ? views.western
                              ->named_dynamic_sidereal_chart
                              ->entries_text
                        : std::string{}));
    add_state("state.anchored_sidereal_chart",
              "自定义锚点恒星黄道盘",
              store(views.western != nullptr &&
                            views.western
                                ->anchored_sidereal_chart
                        ? views.western
                              ->anchored_sidereal_chart
                              ->summary
                        : std::string{}));
    add_state("state.anchored_sidereal_chart_list",
              "自定义锚点恒星黄道盘列表",
              store(views.western != nullptr &&
                            views.western
                                ->anchored_sidereal_chart
                        ? views.western
                              ->anchored_sidereal_chart
                              ->entries_text
                        : std::string{}));
    add_state("state.harmonic_chart", "泛音盘",
              store(views.western != nullptr &&
                            views.western->harmonic_chart
                        ? views.western->harmonic_chart
                              ->summary
                        : std::string{}));
    add_state("state.harmonic_chart_list", "泛音盘锚点列表",
              store(views.western != nullptr &&
                            views.western->harmonic_chart
                        ? views.western->harmonic_chart
                              ->entries_text
                        : std::string{}));
    add_state("state.harmonic_chart_aspects", "泛音盘相位列表",
              store(views.western != nullptr &&
                            views.western->harmonic_chart
                        ? views.western->harmonic_chart
                              ->aspects_text
                        : std::string{}));
    add_state("state.midpoints", "中点表",
              store(views.western != nullptr &&
                            views.western->midpoints
                        ? views.western->midpoints->summary
                        : std::string{}));
    add_state("state.midpoints_list", "中点表列表",
              store(views.western != nullptr &&
                            views.western->midpoints
                        ? views.western->midpoints
                              ->entries_text
                        : std::string{}));
    add_state("state.midpoint_aspects", "中点相位",
              store(views.western != nullptr &&
                            views.western->midpoint_aspects
                        ? views.western->midpoint_aspects
                              ->summary
                        : std::string{}));
    add_state("state.midpoint_aspects_list", "中点相位列表",
              store(views.western != nullptr &&
                            views.western->midpoint_aspects
                        ? views.western->midpoint_aspects
                              ->entries_text
                        : std::string{}));
    add_state("state.extended_midpoints", "扩展中点表",
              store(views.western != nullptr &&
                            views.western->extended_midpoints
                        ? views.western->extended_midpoints
                              ->summary
                        : std::string{}));
    add_state("state.extended_midpoints_list", "扩展中点表列表",
              store(views.western != nullptr &&
                            views.western->extended_midpoints
                        ? views.western->extended_midpoints
                              ->entries_text
                        : std::string{}));
    add_state("state.extended_midpoint_aspects", "扩展中点相位",
              store(views.western != nullptr &&
                            views.western
                                ->extended_midpoint_aspects
                        ? views.western
                              ->extended_midpoint_aspects
                              ->summary
                        : std::string{}));
    add_state("state.extended_midpoint_aspects_list",
              "扩展中点相位列表",
              store(views.western != nullptr &&
                            views.western
                                ->extended_midpoint_aspects
                        ? views.western
                              ->extended_midpoint_aspects
                              ->entries_text
                        : std::string{}));
    add_state("state.midpoint_to_midpoint_aspects",
              "中点与中点相位",
              store(views.western != nullptr &&
                            views.western
                                ->midpoint_to_midpoint_aspects
                        ? views.western
                              ->midpoint_to_midpoint_aspects
                              ->summary
                        : std::string{}));
    add_state("state.midpoint_to_midpoint_aspects_list",
              "中点与中点相位列表",
              store(views.western != nullptr &&
                            views.western
                                ->midpoint_to_midpoint_aspects
                        ? views.western
                              ->midpoint_to_midpoint_aspects
                              ->entries_text
                        : std::string{}));
    add_state("state.extended_midpoint_to_midpoint_aspects",
              "扩展中点与中点相位",
              store(views.western != nullptr &&
                            views.western
                                ->extended_midpoint_to_midpoint_aspects
                        ? views.western
                              ->extended_midpoint_to_midpoint_aspects
                              ->summary
                        : std::string{}));
    add_state("state.extended_midpoint_to_midpoint_aspects_list",
              "扩展中点与中点相位列表",
              store(views.western != nullptr &&
                            views.western
                                ->extended_midpoint_to_midpoint_aspects
                        ? views.western
                              ->extended_midpoint_to_midpoint_aspects
                              ->entries_text
                        : std::string{}));
    add_state("state.dial90", "90°盘",
              store(views.western != nullptr &&
                            views.western->dial90
                        ? views.western->dial90->summary
                        : std::string{}));
    add_state("state.dial90_list", "90°盘锚点位置",
              store(views.western != nullptr &&
                            views.western->dial90
                        ? views.western->dial90->entries_text
                        : std::string{}));
    add_state("state.dial90_contacts", "90°盘接触",
              store(views.western != nullptr &&
                            views.western->dial90
                        ? views.western->dial90
                              ->contacts_text
                        : std::string{}));
    add_state("state.dial90_midpoint_tree", "90°盘中点树",
              store(views.western != nullptr &&
                            views.western->dial90
                        ? views.western->dial90
                              ->midpoint_tree_text
                        : std::string{}));
    add_state("state.folded_dial", "45°折叠盘",
              store(views.western != nullptr &&
                            views.western->folded_dial
                        ? views.western->folded_dial->summary
                        : std::string{}));
    add_state("state.folded_dial_list", "45°折叠盘锚点位置",
              store(views.western != nullptr &&
                            views.western->folded_dial
                        ? views.western->folded_dial
                              ->entries_text
                        : std::string{}));
    add_state("state.folded_dial_contacts", "45°折叠盘接触",
              store(views.western != nullptr &&
                            views.western->folded_dial
                        ? views.western->folded_dial
                              ->contacts_text
                        : std::string{}));
    add_state("state.folded_dial_midpoint_tree",
              "45°折叠盘中点树",
              store(views.western != nullptr &&
                            views.western->folded_dial
                        ? views.western->folded_dial
                              ->midpoint_tree_text
                        : std::string{}));
    add_state("state.extended_dial90", "扩展 90°盘",
              store(views.western != nullptr &&
                            views.western->extended_dial90
                        ? views.western->extended_dial90
                              ->summary
                        : std::string{}));
    add_state("state.extended_dial90_list", "扩展 90°盘锚点位置",
              store(views.western != nullptr &&
                            views.western->extended_dial90
                        ? views.western->extended_dial90
                              ->entries_text
                        : std::string{}));
    add_state("state.extended_dial90_contacts", "扩展 90°盘接触",
              store(views.western != nullptr &&
                            views.western->extended_dial90
                        ? views.western->extended_dial90
                              ->contacts_text
                        : std::string{}));
    add_state("state.extended_dial90_midpoint_tree",
              "扩展 90°盘中点树",
              store(views.western != nullptr &&
                            views.western->extended_dial90
                        ? views.western->extended_dial90
                              ->midpoint_tree_text
                        : std::string{}));
    add_state("state.extended_folded_dial", "扩展折叠盘",
              store(views.western != nullptr &&
                            views.western->extended_folded_dial
                        ? views.western
                              ->extended_folded_dial->summary
                        : std::string{}));
    add_state("state.extended_folded_dial_list",
              "扩展折叠盘锚点位置",
              store(views.western != nullptr &&
                            views.western->extended_folded_dial
                        ? views.western
                              ->extended_folded_dial
                              ->entries_text
                        : std::string{}));
    add_state("state.extended_folded_dial_contacts",
              "扩展折叠盘接触",
              store(views.western != nullptr &&
                            views.western->extended_folded_dial
                        ? views.western
                              ->extended_folded_dial
                              ->contacts_text
                        : std::string{}));
    add_state("state.extended_folded_dial_midpoint_tree",
              "扩展折叠盘中点树",
              store(views.western != nullptr &&
                            views.western->extended_folded_dial
                        ? views.western
                              ->extended_folded_dial
                              ->midpoint_tree_text
                        : std::string{}));
    add_state("state.fixed_stars", "固定恒星视位置",
              store(views.western != nullptr &&
                            views.western->fixed_stars
                        ? views.western->fixed_stars
                              ->summary
                        : std::string{}));
    add_state("state.fixed_star_aspects", "固定恒星黄经相位",
              store(views.western != nullptr &&
                            views.western->fixed_star_aspects
                        ? views.western->fixed_star_aspects
                              ->summary
                        : std::string{}));
    add_state("state.fixed_star_aspects_list", "固定恒星黄经相位列表",
              store(views.western != nullptr &&
                            views.western->fixed_star_aspects
                        ? views.western->fixed_star_aspects
                              ->aspects_text
                        : std::string{}));
    add_state("state.phased_aspects", "星体容许度入相出相",
              store(views.western != nullptr &&
                            views.western->phased_aspects
                        ? views.western->phased_aspects
                              ->summary
                        : std::string{}));
    add_state("state.phased_aspects_list", "星体容许度入相出相列表",
              store(views.western != nullptr &&
                            views.western->phased_aspects
                        ? views.western->phased_aspects
                              ->aspects_text
                        : std::string{}));
    add_state("state.chart_point_aspects", "角度参与相位",
              store(views.western != nullptr &&
                            views.western
                                ->chart_point_aspects
                        ? views.western
                              ->chart_point_aspects
                              ->summary
                        : std::string{}));
    add_state("state.chart_point_aspects_list",
              "角度参与相位列表",
              store(views.western != nullptr &&
                            views.western
                                ->chart_point_aspects
                        ? views.western
                              ->chart_point_aspects
                              ->aspects_text
                        : std::string{}));
    add_state("state.house_cusp_aspects", "宫头参与相位",
              store(views.western != nullptr &&
                            views.western
                                ->house_cusp_aspects
                        ? views.western
                              ->house_cusp_aspects
                              ->summary
                        : std::string{}));
    add_state("state.house_cusp_aspects_list",
              "宫头参与相位列表",
              store(views.western != nullptr &&
                            views.western
                                ->house_cusp_aspects
                        ? views.western
                              ->house_cusp_aspects
                              ->aspects_text
                        : std::string{}));
    add_state("state.lunar_point_aspects",
              "月球虚点相位",
              store(views.western != nullptr &&
                            views.western
                                ->lunar_point_aspects
                        ? views.western
                              ->lunar_point_aspects
                              ->summary
                        : std::string{}));
    add_state("state.lunar_point_aspects_list",
              "月球虚点相位列表",
              store(views.western != nullptr &&
                            views.western
                                ->lunar_point_aspects
                        ? views.western
                              ->lunar_point_aspects
                              ->aspects_text
                        : std::string{}));
    add_state("state.hermetic_lot_aspects",
              "赫尔墨斯点相位",
              store(views.western != nullptr &&
                            views.western
                                ->hermetic_lot_aspects
                        ? views.western
                              ->hermetic_lot_aspects
                              ->summary
                        : std::string{}));
    add_state("state.hermetic_lot_aspects_list",
              "赫尔墨斯点相位列表",
              store(views.western != nullptr &&
                            views.western
                                ->hermetic_lot_aspects
                        ? views.western
                              ->hermetic_lot_aspects
                              ->aspects_text
                        : std::string{}));
    add_state("state.auxiliary_point_aspects",
              "辅助点相位",
              store(views.western != nullptr &&
                            views.western
                                ->auxiliary_point_aspects
                        ? views.western
                              ->auxiliary_point_aspects
                              ->summary
                        : std::string{}));
    add_state("state.auxiliary_point_aspects_list",
              "辅助点相位列表",
              store(views.western != nullptr &&
                            views.western
                                ->auxiliary_point_aspects
                        ? views.western
                              ->auxiliary_point_aspects
                              ->aspects_text
                        : std::string{}));
    add_state("state.transit_angle_aspects",
              "流年角度相位",
              store(views.western != nullptr &&
                            views.western
                                ->transit_angle_aspects
                        ? views.western
                              ->transit_angle_aspects
                              ->summary
                        : std::string{}));
    add_state("state.transit_angle_aspects_list",
              "流年角度相位列表",
              store(views.western != nullptr &&
                            views.western
                                ->transit_angle_aspects
                        ? views.western
                              ->transit_angle_aspects
                              ->aspects_text
                        : std::string{}));
    add_state("state.transit_house_cusp_aspects",
              "流年宫头相位",
              store(views.western != nullptr &&
                            views.western
                                ->transit_house_cusp_aspects
                        ? views.western
                              ->transit_house_cusp_aspects
                              ->summary
                        : std::string{}));
    add_state("state.transit_house_cusp_aspects_list",
              "流年宫头相位列表",
              store(views.western != nullptr &&
                            views.western
                                ->transit_house_cusp_aspects
                        ? views.western
                              ->transit_house_cusp_aspects
                              ->aspects_text
                        : std::string{}));
    add_state("state.transit_pair_aspects",
              "流年星体间相位",
              store(views.western != nullptr &&
                            views.western
                                ->transit_pair_aspects
                        ? views.western
                              ->transit_pair_aspects
                              ->summary
                        : std::string{}));
    add_state("state.transit_pair_aspects_list",
              "流年星体间相位列表",
              store(views.western != nullptr &&
                            views.western
                                ->transit_pair_aspects
                        ? views.western
                              ->transit_pair_aspects
                              ->aspects_text
                        : std::string{}));
    add_state("state.house_cusp_phased_aspects",
              "宫头之间入相出相",
              store(views.western != nullptr &&
                            views.western
                                ->house_cusp_phased_aspects
                        ? views.western
                              ->house_cusp_phased_aspects
                              ->summary
                        : std::string{}));
    add_state("state.house_cusp_phased_aspects_list",
              "宫头之间入相出相列表",
              store(views.western != nullptr &&
                            views.western
                                ->house_cusp_phased_aspects
                        ? views.western
                              ->house_cusp_phased_aspects
                              ->aspects_text
                        : std::string{}));
    add_state("state.solar_time", "太阳时摘要",
              store(views.western != nullptr &&
                            views.western->solar_time
                        ? views.western->solar_time->summary
                        : std::string{}));
    add_state("state.solar_time_list", "太阳时列表",
              store(views.western != nullptr &&
                            views.western->solar_time
                        ? views.western->solar_time
                              ->rows_text
                        : std::string{}));
    add_state("state.time_zone_astro", "IANA 时区对照",
              store(views.qizheng != nullptr &&
                            views.qizheng->time_zone_astro
                        ? views.qizheng->time_zone_astro->summary
                        : std::string{}));
    add_state("state.time_zone_astro_list", "IANA 时区对照列表",
              store(views.qizheng != nullptr &&
                            views.qizheng->time_zone_astro
                        ? views.qizheng->time_zone_astro->entries_text
                        : std::string{}));
    add_state("state.four_pillars_basis", "四柱地方时间基准",
              store(views.qizheng != nullptr &&
                            views.qizheng->four_pillars_basis
                        ? views.qizheng->four_pillars_basis->summary
                        : std::string{}));
    add_state("state.four_pillars_basis_list", "四柱地方时间基准列表",
              store(views.qizheng != nullptr &&
                            views.qizheng->four_pillars_basis
                        ? views.qizheng->four_pillars_basis->entries_text
                        : std::string{}));
    add_state("state.ten_gods", "四柱十神",
              store(views.qizheng != nullptr && views.qizheng->ten_gods
                        ? views.qizheng->ten_gods->summary
                        : std::string{}));
    add_state("state.ten_gods_list", "四柱十神与藏干列表",
              store(views.qizheng != nullptr && views.qizheng->ten_gods
                        ? views.qizheng->ten_gods->entries_text
                        : std::string{}));
    add_state("state.ganzhi_relations", "干支纳音与关系",
              store(views.qizheng != nullptr && views.qizheng->ganzhi_relations
                        ? views.qizheng->ganzhi_relations->summary
                        : std::string{}));
    add_state("state.ganzhi_relations_list", "干支纳音与关系列表",
              store(views.qizheng != nullptr && views.qizheng->ganzhi_relations
                        ? views.qizheng->ganzhi_relations->entries_text
                        : std::string{}));
    add_state("state.stem_longevity", "十干十二长生",
              store(views.qizheng != nullptr && views.qizheng->stem_longevity
                        ? views.qizheng->stem_longevity->summary
                        : std::string{}));
    add_state("state.stem_longevity_list", "十干十二长生表",
              store(views.qizheng != nullptr && views.qizheng->stem_longevity
                        ? views.qizheng->stem_longevity->entries_text
                        : std::string{}));

    add_state("state.suyao", "宿曜三九",
              store(views.qizheng != nullptr && views.qizheng->suyao
                        ? views.qizheng->suyao->summary
                        : ""));
    add_state("state.suyao_list", "宿曜三九列表",
              store(views.qizheng != nullptr && views.qizheng->suyao
                        ? views.qizheng->suyao->entries_text
                        : ""));

    add_state("state.sun_elongation", "行星合冲",
              store(views.qizheng != nullptr && views.qizheng->sun_elongation
                        ? views.qizheng->sun_elongation->summary
                        : ""));
    add_state("state.sun_elongation_list", "行星合冲列表",
              store(views.qizheng != nullptr && views.qizheng->sun_elongation
                        ? views.qizheng->sun_elongation->entries_text
                        : ""));

    add_state("state.planet_disk_phase", "行星圆面相位",
              store(views.qizheng != nullptr && views.qizheng->planet_disk_phase
                        ? views.qizheng->planet_disk_phase->summary
                        : ""));
    add_state("state.planet_disk_phase_list", "行星圆面相位列表",
              store(views.qizheng != nullptr && views.qizheng->planet_disk_phase
                        ? views.qizheng->planet_disk_phase->entries_text
                        : ""));
    add_state("state.greatest_elongation", "内行星大距",
              store(views.qizheng != nullptr && views.qizheng->planet_disk_phase
                        ? views.qizheng->planet_disk_phase->elongation_summary
                        : ""));
    add_state("state.greatest_elongation_list", "内行星大距列表",
              store(views.qizheng != nullptr && views.qizheng->planet_disk_phase
                        ? views.qizheng->planet_disk_phase->elongation_events_text
                        : ""));

    add_state("state.ziping_shensha", "子平神煞",
              store(views.qizheng != nullptr && views.qizheng->ziping_shensha
                        ? views.qizheng->ziping_shensha->summary
                        : ""));
    add_state("state.ziping_shensha_list", "子平神煞列表",
              store(views.qizheng != nullptr && views.qizheng->ziping_shensha
                        ? views.qizheng->ziping_shensha->entries_text
                        : ""));

    add_state("state.stem_roots_exposure", "天干通根与藏干透出",
              store(views.qizheng != nullptr && views.qizheng->stem_roots_exposure
                        ? views.qizheng->stem_roots_exposure->summary
                        : ""));
    add_state("state.stem_roots_exposure_list", "通根透出列表",
              store(views.qizheng != nullptr && views.qizheng->stem_roots_exposure
                        ? views.qizheng->stem_roots_exposure->entries_text
                        : ""));
    add_state("state.solar_terms", "二十四节气表",
              store(views.qizheng != nullptr && views.qizheng->solar_terms
                        ? views.qizheng->solar_terms->summary
                        : std::string{}));
    add_state("state.solar_terms_list", "二十四节气列表",
              store(views.qizheng != nullptr && views.qizheng->solar_terms
                        ? views.qizheng->solar_terms->entries_text
                        : std::string{}));
    add_state("state.dayun", "八字大运",
              store(views.qizheng != nullptr && views.qizheng->dayun
                        ? views.qizheng->dayun->summary
                        : std::string{}));
    add_state("state.dayun_list", "八字大运列表",
              store(views.qizheng != nullptr && views.qizheng->dayun
                        ? views.qizheng->dayun->entries_text
                        : std::string{}));
    add_state("state.topocentric_positions", "地面视位置视差对照",
              store(views.qizheng != nullptr &&
                            views.qizheng->topocentric_positions
                        ? views.qizheng->topocentric_positions->summary
                        : std::string{}));
    add_state("state.topocentric_positions_list", "地面视位置视差对照列表",
              store(views.qizheng != nullptr &&
                            views.qizheng->topocentric_positions
                        ? views.qizheng->topocentric_positions->entries_text
                        : std::string{}));
    add_state("state.observed_positions", "地面观测位置",
              store(views.qizheng != nullptr && views.qizheng->observed_positions
                        ? views.qizheng->observed_positions->summary
                        : std::string{}));
    add_state("state.observed_positions_list", "地面观测位置列表",
              store(views.qizheng != nullptr && views.qizheng->observed_positions
                        ? views.qizheng->observed_positions->entries_text
                        : std::string{}));
    add_state("state.fixed_star_declination_aspects", "固定恒星赤纬相位",
              store(views.western != nullptr &&
                            views.western->fixed_star_declination_aspects
                        ? views.western->fixed_star_declination_aspects
                              ->summary
                        : std::string{}));
    add_state("state.fixed_star_declination_aspects_list",
              "固定恒星赤纬相位列表",
              store(views.western != nullptr &&
                            views.western->fixed_star_declination_aspects
                        ? views.western->fixed_star_declination_aspects
                              ->aspects_text
                        : std::string{}));
    add_state("state.fixed_star_latitude_aspects", "固定恒星黄纬相位",
              store(views.western != nullptr &&
                            views.western->fixed_star_latitude_aspects
                        ? views.western->fixed_star_latitude_aspects
                              ->summary
                        : std::string{}));
    add_state("state.fixed_star_latitude_aspects_list",
              "固定恒星黄纬相位列表",
              store(views.western != nullptr &&
                            views.western->fixed_star_latitude_aspects
                        ? views.western->fixed_star_latitude_aspects
                              ->aspects_text
                        : std::string{}));
    add_state("state.fixed_star_pair_declination_aspects",
              "固定恒星之间赤纬相位",
              store(views.western != nullptr &&
                            views.western
                                ->fixed_star_pair_declination_aspects
                        ? views.western
                              ->fixed_star_pair_declination_aspects
                              ->summary
                        : std::string{}));
    add_state("state.fixed_star_pair_declination_aspects_list",
              "固定恒星之间赤纬相位列表",
              store(views.western != nullptr &&
                            views.western
                                ->fixed_star_pair_declination_aspects
                        ? views.western
                              ->fixed_star_pair_declination_aspects
                              ->aspects_text
                        : std::string{}));
    add_state("state.fixed_star_pair_latitude_aspects",
              "固定恒星之间黄纬相位",
              store(views.western != nullptr &&
                            views.western
                                ->fixed_star_pair_latitude_aspects
                        ? views.western
                              ->fixed_star_pair_latitude_aspects
                              ->summary
                        : std::string{}));
    add_state("state.fixed_star_pair_latitude_aspects_list",
              "固定恒星之间黄纬相位列表",
              store(views.western != nullptr &&
                            views.western
                                ->fixed_star_pair_latitude_aspects
                        ? views.western
                              ->fixed_star_pair_latitude_aspects
                              ->aspects_text
                        : std::string{}));
    add_state("state.fixed_star_phased_aspects", "固定恒星入相出相",
              store(views.western != nullptr &&
                            views.western->fixed_star_phased_aspects
                        ? views.western->fixed_star_phased_aspects
                              ->summary
                        : std::string{}));
    add_state("state.fixed_star_phased_aspects_list", "固定恒星入相出相列表",
              store(views.western != nullptr &&
                            views.western->fixed_star_phased_aspects
                        ? views.western->fixed_star_phased_aspects
                              ->aspects_text
                        : std::string{}));
    add_state("state.fixed_star_angle_directions",
              "固定恒星四角主限",
              store(views.western != nullptr &&
                            views.western
                                ->fixed_star_angle_directions
                        ? views.western
                              ->fixed_star_angle_directions->summary
                        : std::string{}));
    add_state("state.fixed_star_angle_directions_list",
              "固定恒星四角主限列表",
              store(views.western != nullptr &&
                            views.western
                                ->fixed_star_angle_directions
                        ? views.western
                              ->fixed_star_angle_directions
                              ->entries_text
                        : std::string{}));
    add_state("state.fixed_star_pair_directions",
              "固定恒星之间主限",
              store(views.western != nullptr &&
                            views.western
                                ->fixed_star_pair_directions
                        ? views.western
                              ->fixed_star_pair_directions->summary
                        : std::string{}));
    add_state("state.fixed_star_pair_directions_list",
              "固定恒星之间主限列表",
              store(views.western != nullptr &&
                            views.western
                                ->fixed_star_pair_directions
                        ? views.western
                              ->fixed_star_pair_directions
                              ->entries_text
                        : std::string{}));
    add_state("state.fixed_star_cusp_directions",
              "固定恒星宫头主限",
              store(views.western != nullptr &&
                            views.western
                                ->fixed_star_cusp_directions
                        ? views.western
                              ->fixed_star_cusp_directions->summary
                        : std::string{}));
    add_state("state.fixed_star_cusp_directions_list",
              "固定恒星宫头主限列表",
              store(views.western != nullptr &&
                            views.western
                                ->fixed_star_cusp_directions
                        ? views.western
                              ->fixed_star_cusp_directions
                              ->entries_text
                        : std::string{}));
    add_state("state.fixed_star_lot_directions",
              "固定恒星七点主限",
              store(views.western != nullptr &&
                            views.western
                                ->fixed_star_lot_directions
                        ? views.western
                              ->fixed_star_lot_directions->summary
                        : std::string{}));
    add_state("state.fixed_star_lot_directions_list",
              "固定恒星七点主限列表",
              store(views.western != nullptr &&
                            views.western
                                ->fixed_star_lot_directions
                        ? views.western
                              ->fixed_star_lot_directions
                              ->entries_text
                        : std::string{}));
    add_state("state.fixed_star_auxiliary_point_directions",
              "固定恒星辅助点主限",
              store(views.western != nullptr &&
                            views.western
                                ->fixed_star_auxiliary_point_directions
                        ? views.western
                              ->fixed_star_auxiliary_point_directions
                              ->summary
                        : std::string{}));
    add_state("state.fixed_star_auxiliary_point_directions_list",
              "固定恒星辅助点主限列表",
              store(views.western != nullptr &&
                            views.western
                                ->fixed_star_auxiliary_point_directions
                        ? views.western
                              ->fixed_star_auxiliary_point_directions
                              ->entries_text
                        : std::string{}));
    add_state("state.fixed_star_midpoint_directions",
              "固定恒星中点主限",
              store(views.western != nullptr &&
                            views.western
                                ->fixed_star_midpoint_directions
                        ? views.western
                              ->fixed_star_midpoint_directions
                              ->summary
                        : std::string{}));
    add_state("state.fixed_star_midpoint_directions_list",
              "固定恒星中点主限列表",
              store(views.western != nullptr &&
                            views.western
                                ->fixed_star_midpoint_directions
                        ? views.western
                              ->fixed_star_midpoint_directions
                              ->entries_text
                        : std::string{}));
    add_state("state.fixed_star_antiscion_directions",
              "固定恒星映点主限",
              store(views.western != nullptr &&
                            views.western
                                ->fixed_star_antiscion_directions
                        ? views.western
                              ->fixed_star_antiscion_directions
                              ->summary
                        : std::string{}));
    add_state("state.fixed_star_antiscion_directions_list",
              "固定恒星映点主限列表",
              store(views.western != nullptr &&
                            views.western
                                ->fixed_star_antiscion_directions
                        ? views.western
                              ->fixed_star_antiscion_directions
                              ->entries_text
                        : std::string{}));
    add_state("state.fixed_star_house_cusp_antiscion_directions",
              "固定恒星宫头映点主限",
              store(views.western != nullptr &&
                            views.western
                                ->fixed_star_house_cusp_antiscion_directions
                        ? views.western
                              ->fixed_star_house_cusp_antiscion_directions
                              ->summary
                        : std::string{}));
    add_state("state.fixed_star_house_cusp_antiscion_directions_list",
              "固定恒星宫头映点主限列表",
              store(views.western != nullptr &&
                            views.western
                                ->fixed_star_house_cusp_antiscion_directions
                        ? views.western
                              ->fixed_star_house_cusp_antiscion_directions
                              ->entries_text
                        : std::string{}));
    add_state("state.fixed_star_lunar_point_directions",
              "固定恒星月球虚点主限",
              store(views.western != nullptr &&
                            views.western
                                ->fixed_star_lunar_point_directions
                        ? views.western
                              ->fixed_star_lunar_point_directions
                              ->summary
                        : std::string{}));
    add_state("state.fixed_star_lunar_point_directions_list",
              "固定恒星月球虚点主限列表",
              store(views.western != nullptr &&
                            views.western
                                ->fixed_star_lunar_point_directions
                        ? views.western
                              ->fixed_star_lunar_point_directions
                              ->entries_text
                        : std::string{}));
    add_state("state.fixed_star_contacts", "固定恒星合相接触",
              store(views.western != nullptr &&
                            views.western->fixed_star_contacts
                        ? views.western->fixed_star_contacts
                              ->summary
                        : std::string{}));
    add_state("state.fixed_star_contacts_list", "固定恒星合相接触列表",
              store(views.western != nullptr &&
                            views.western->fixed_star_contacts
                        ? views.western->fixed_star_contacts
                              ->contacts_text
                        : std::string{}));
    add_state("state.fixed_star_angle_phased_aspects", "固定恒星角点入相出相",
              store(views.western != nullptr &&
                            views.western->fixed_star_angle_phased_aspects
                        ? views.western->fixed_star_angle_phased_aspects
                              ->summary
                        : std::string{}));
    add_state("state.fixed_star_angle_phased_aspects_list",
              "固定恒星角点入相出相列表",
              store(views.western != nullptr &&
                            views.western->fixed_star_angle_phased_aspects
                        ? views.western->fixed_star_angle_phased_aspects
                              ->aspects_text
                        : std::string{}));
    add_state("state.fixed_star_pair_phased_aspects",
              "固定恒星之间入相出相",
              store(views.western != nullptr &&
                            views.western->fixed_star_pair_phased_aspects
                        ? views.western->fixed_star_pair_phased_aspects
                              ->summary
                        : std::string{}));
    add_state("state.fixed_star_pair_phased_aspects_list",
              "固定恒星之间入相出相列表",
              store(views.western != nullptr &&
                            views.western->fixed_star_pair_phased_aspects
                        ? views.western->fixed_star_pair_phased_aspects
                              ->aspects_text
                        : std::string{}));
    add_state("state.fixed_star_cusp_phased_aspects",
              "固定恒星宫头入相出相",
              store(views.western != nullptr &&
                            views.western->fixed_star_cusp_phased_aspects
                        ? views.western->fixed_star_cusp_phased_aspects
                              ->summary
                        : std::string{}));
    add_state("state.fixed_star_cusp_phased_aspects_list",
              "固定恒星宫头入相出相列表",
              store(views.western != nullptr &&
                            views.western->fixed_star_cusp_phased_aspects
                        ? views.western->fixed_star_cusp_phased_aspects
                              ->aspects_text
                        : std::string{}));
    add_state("state.fixed_star_rise_set", "固定恒星升落与中天",
              store(views.western != nullptr &&
                            views.western->fixed_star_rise_set
                        ? views.western->fixed_star_rise_set
                              ->summary
                        : std::string{}));
    add_state("state.fixed_star_rise_set_list", "固定恒星升落与中天事件",
              store(views.western != nullptr &&
                            views.western->fixed_star_rise_set
                        ? views.western->fixed_star_rise_set
                              ->events_text
                        : std::string{}));
    add_state("state.heliacal_conjunctions", "固定恒星偕日合",
              store(views.western != nullptr &&
                            views.western->heliacal_conjunctions
                        ? views.western->heliacal_conjunctions
                              ->summary
                        : std::string{}));
    add_state("state.heliacal_conjunctions_list", "固定恒星偕日合事件",
              store(views.western != nullptr &&
                            views.western->heliacal_conjunctions
                        ? views.western->heliacal_conjunctions
                              ->events_text
                        : std::string{}));
    add_state("state.heliacal_events", "固定恒星偕日升落",
              store(views.western != nullptr &&
                            views.western->heliacal_events
                        ? views.western->heliacal_events
                              ->summary
                        : std::string{}));
    add_state("state.heliacal_events_list", "固定恒星偕日升落事件",
              store(views.western != nullptr &&
                            views.western->heliacal_events
                        ? views.western->heliacal_events
                              ->events_text
                        : std::string{}));
    add_state("state.local_space_lines", "地方空间线",
              store(views.western != nullptr &&
                            views.western->local_space
                        ? views.western->local_space
                              ->lines_text
                        : std::string{}));
    add_state("state.parans", "Parans 同时成角",
              store(views.western != nullptr &&
                            views.western->parans
                        ? views.western->parans
                              ->parans_text
                        : std::string{}));
    add_state("state.paran_latitude_bands", "Parans 纬度带",
              store(views.western != nullptr &&
                            views.western->paran_latitude
                        ? views.western->paran_latitude
                              ->bands_text
                        : std::string{}));
    add_state("state.paran_latitude_proximities",
              "Parans 纬度带出生地筛选",
              store(views.western != nullptr &&
                            views.western->paran_latitude
                        ? views.western->paran_latitude
                              ->proximities_text
                        : std::string{}));
    add_state("state.acg_map", "ACG 地图投影",
              store(views.western != nullptr &&
                            views.western->acg_map
                        ? views.western->acg_map->summary
                        : std::string{}));
    add_state("state.acg_map_lines", "ACG 地图投影线",
              store(views.western != nullptr &&
                            views.western->acg_map
                        ? views.western->acg_map->lines_text
                        : std::string{}));
    add_state("state.acg_map_locations", "ACG 地图投影地点",
              store(views.western != nullptr &&
                            views.western->acg_map
                        ? views.western->acg_map->locations_text
                        : std::string{}));
    add_state("state.acg_timing", "ACG 本地成角时间窗",
              store(views.western != nullptr &&
                            views.western->acg_timing
                        ? views.western->acg_timing->summary
                        : std::string{}));
    add_state("state.acg_timing_windows", "ACG 时间窗列表",
              store(views.western != nullptr &&
                            views.western->acg_timing
                        ? views.western->acg_timing
                              ->windows_text
                        : std::string{}));
    add_state("state.acg_crossings", "ACG 线交点",
              store(views.western != nullptr && views.western->acg_crossings
                        ? views.western->acg_crossings->summary
                        : std::string{}));
    add_state("state.acg_crossings_list", "ACG 线交点列表",
              store(views.western != nullptr && views.western->acg_crossings
                        ? views.western->acg_crossings->entries_text
                        : std::string{}));
    add_state("state.planetary_hours", "太阳出没与行星时",
              store(views.western != nullptr &&
                            views.western->planetary_hours
                        ? views.western->planetary_hours
                              ->summary
                        : std::string{}));
    add_state("state.planetary_hours_list", "24 行星时",
              store(views.western != nullptr &&
                            views.western->planetary_hours
                        ? views.western->planetary_hours
                              ->hours_text
                        : std::string{}));
    add_state("state.lunar_phases", "月相时刻",
              store(views.western != nullptr &&
                            views.western->lunar_phases
                        ? views.western->lunar_phases
                              ->summary
                        : std::string{}));
    add_state("state.lunar_phases_list", "月相时刻列表",
              store(views.western != nullptr &&
                            views.western->lunar_phases
                        ? views.western->lunar_phases
                              ->phases_text
                        : std::string{}));
    add_state("state.moon_illumination", "月相照明",
              store(views.western != nullptr &&
                            views.western->moon_illumination
                        ? views.western->moon_illumination
                              ->summary
                        : std::string{}));
    add_state("state.moon_illumination_list",
              "月相照明列表",
              store(views.western != nullptr &&
                            views.western->moon_illumination
                        ? views.western->moon_illumination
                              ->rows_text
                        : std::string{}));
    add_state("state.lunar_eclipse", "月食",
              store(views.western != nullptr &&
                            views.western->lunar_eclipse
                        ? views.western->lunar_eclipse
                              ->summary
                        : std::string{}));
    add_state("state.lunar_eclipse_list", "月食状态",
              store(views.western != nullptr &&
                            views.western->lunar_eclipse
                        ? views.western->lunar_eclipse
                              ->rows_text
                        : std::string{}));
    add_state("state.lunar_eclipse_events",
              "月食事件",
              store(views.western != nullptr &&
                            views.western->lunar_eclipse
                        ? views.western->lunar_eclipse
                              ->events_text
                        : std::string{}));
    add_state("state.lunar_eclipse_contacts",
              "月食接触",
              store(views.western != nullptr &&
                            views.western->lunar_eclipse
                        ? views.western->lunar_eclipse
                              ->contact_events_text
                        : std::string{}));
    add_state("state.solar_eclipse", "日食",
              store(views.western != nullptr &&
                            views.western->solar_eclipse
                        ? views.western->solar_eclipse
                              ->summary
                        : std::string{}));
    add_state("state.solar_eclipse_list", "日食状态",
              store(views.western != nullptr &&
                            views.western->solar_eclipse
                        ? views.western->solar_eclipse
                              ->rows_text
                        : std::string{}));
    add_state("state.solar_eclipse_events", "日食事件",
              store(views.western != nullptr &&
                            views.western->solar_eclipse
                        ? views.western->solar_eclipse
                              ->events_text
                        : std::string{}));
    add_state("state.solar_eclipse_contacts", "日食全局接触",
              store(views.western != nullptr &&
                            views.western->solar_eclipse
                        ? views.western->solar_eclipse
                              ->contact_events_text
                        : std::string{}));
    add_state("state.lunar_eclipse_visibility",
              "月食地点可见性",
              store(views.western != nullptr &&
                            views.western->lunar_eclipse
                        ? views.western->lunar_eclipse
                              ->visibility_events_text
                        : std::string{}));
    add_state("state.lunar_eclipse_danjon", "月食 Danjon",
              store(views.western != nullptr &&
                            views.western->lunar_eclipse_danjon
                        ? views.western->lunar_eclipse_danjon
                              ->summary
                        : std::string{}));
    add_state("state.lunar_eclipse_danjon_list",
              "月食 Danjon 状态",
              store(views.western != nullptr &&
                            views.western->lunar_eclipse_danjon
                        ? views.western->lunar_eclipse_danjon
                              ->rows_text
                        : std::string{}));
    add_state("state.lunar_eclipse_danjon_events",
              "月食 Danjon 事件",
              store(views.western != nullptr &&
                            views.western->lunar_eclipse_danjon
                        ? views.western->lunar_eclipse_danjon
                              ->events_text
                        : std::string{}));
    add_state("state.lunar_eclipse_danjon_contacts",
              "月食 Danjon 接触",
              store(views.western != nullptr &&
                            views.western->lunar_eclipse_danjon
                        ? views.western->lunar_eclipse_danjon
                              ->contact_events_text
                        : std::string{}));
    add_state("state.lunar_eclipse_danjon_visibility",
              "月食 Danjon 地点可见性",
              store(views.western != nullptr &&
                            views.western->lunar_eclipse_danjon
                        ? views.western->lunar_eclipse_danjon
                              ->visibility_events_text
                        : std::string{}));
    add_state("state.solar_eclipse_local", "日食本地见食",
              store(views.western != nullptr &&
                            views.western->solar_eclipse
                        ? views.western->solar_eclipse
                              ->local_events_text
                        : std::string{}));
    add_state("state.rise_set", "星体升落与中天",
              store(views.western != nullptr &&
                            views.western->rise_set
                        ? views.western->rise_set->summary
                        : std::string{}));
    add_state("state.rise_set_list", "星体升落与中天事件",
              store(views.western != nullptr &&
                            views.western->rise_set
                        ? views.western->rise_set->events_text
                        : std::string{}));
    add_state("state.firdaria", "法达当前周期",
              store(views.firdaria != nullptr
                        ? views.firdaria->summary
                        : std::string{}));
    add_state("state.firdaria_periods", "法达主周期表",
              store(views.firdaria != nullptr
                        ? views.firdaria->periods
                        : std::string{}));
    add_state("state.profection", "小限当前周期",
              store(views.profection != nullptr
                        ? views.profection->summary
                        : std::string{}));
    add_state("state.profection_years", "小限 12 年表",
              store(views.profection != nullptr
                        ? views.profection->years
                        : std::string{}));
    add_state("state.medieval_profection",
              "中世纪连续度数小限",
              store(views.medieval_profection != nullptr
                        ? views.medieval_profection->summary
                        : std::string{}));
    add_state("state.medieval_profection_points",
              "中世纪小限旋转点",
              store(views.medieval_profection_points != nullptr
                        ? views.medieval_profection_points->summary
                        : std::string{}));
    add_state("state.medieval_profection_points_list",
              "中世纪小限旋转点列表",
              store(views.medieval_profection_points != nullptr
                        ? views.medieval_profection_points
                              ->points_text
                        : std::string{}));
    add_state("state.zodiacal_releasing",
              "黄道释放当前周期",
              store(views.zodiacal_releasing != nullptr
                        ? views.zodiacal_releasing->summary
                        : std::string{}));
    add_state("state.zodiacal_releasing_periods",
              "黄道释放 L1 主周期表",
              store(views.zodiacal_releasing != nullptr
                        ? views.zodiacal_releasing->periods
                        : std::string{}));
    add_state("state.decennials", "希腊十年当前周期",
              store(views.decennials != nullptr
                        ? views.decennials->summary
                        : std::string{}));
    add_state("state.decennials_periods",
              "希腊十年 L1 主周期表",
              store(views.decennials != nullptr
                        ? views.decennials->periods
                        : std::string{}));
    const auto composite_info =
        [](const qizheng::app::WesternViewModel* view) {
            std::string text;
            if (view == nullptr) {
                return text;
            }
            for (const auto& row : view->composite_rows) {
                if (!text.empty()) {
                    text += " · ";
                }
                text += row.label;
                text += " ";
                text += row.value;
            }
            return text;
        };
    add_state("state.composite", "组合信息",
              store(composite_info(views.western_composite)));
    const auto davison_info =
        [](const qizheng::app::WesternViewModel* view) {
            std::string text;
            if (view == nullptr) {
                return text;
            }
            for (const auto& row : view->davison_rows) {
                if (!text.empty()) {
                    text += " · ";
                }
                text += row.label;
                text += " ";
                text += row.value;
            }
            return text;
        };
    add_state("state.davison", "戴维森信息",
              store(davison_info(views.western_davison)));
    const auto marks_info =
        [](const qizheng::app::WesternMarksViewModel* view) {
            std::string text;
            if (view == nullptr) {
                return text;
            }
            for (const auto& row : view->rows) {
                if (!text.empty()) {
                    text += " · ";
                }
                text += row.label;
                text += " ";
                text += row.value;
            }
            return text;
        };
    add_state("state.marks", "马盘信息",
              store(marks_info(views.western_marks)));
    const auto relocation_info =
        [](const qizheng::app::WesternViewModel* view) {
            std::string text;
            if (view == nullptr) {
                return text;
            }
            for (const auto& row : view->relocation_rows) {
                if (!text.empty()) {
                    text += " · ";
                }
                text += row.label;
                text += " ";
                text += row.value;
            }
            return text;
        };
    add_state("state.relocation", "重置盘信息",
              store(relocation_info(views.western_relocation)));
    const auto relationship_info =
        [](const qizheng::app::WesternViewModel* view) {
            std::string text;
            if (view == nullptr) {
                return text;
            }
            for (const auto& row : view->relationship_rows) {
                if (!text.empty()) {
                    text += " · ";
                }
                text += row.label;
                text += " ";
                text += row.value;
            }
            return text;
        };
    add_state("state.relationship", "关系信息",
              store(relationship_info(views.western_relationship)));
    const auto relationship_partner_angle =
        [](const qizheng::app::WesternViewModel* view,
           bool ascendant) -> std::string {
        if (view == nullptr) {
            return {};
        }
        return ascendant
                   ? view->relationship_partner_ascendant
                   : view->relationship_partner_midheaven;
    };
    add_state("state.relationship_partner_ascendant",
              "关系盘第二盘上升",
              store(relationship_partner_angle(
                  views.western_relationship, true)));
    add_state("state.relationship_partner_midheaven",
              "关系盘第二盘中天",
              store(relationship_partner_angle(
                  views.western_relationship, false)));
    const auto relationship_partner_houses =
        [](const qizheng::app::WesternViewModel* view) {
            std::string text;
            if (view == nullptr) {
                return text;
            }
            for (const auto& row :
                 view->relationship_partner_houses) {
                if (!text.empty()) {
                    text += " · ";
                }
                text += row.label;
                text += " ";
                text += row.value;
            }
            return text;
        };
    add_state("state.relationship_partner_houses",
              "关系盘第二盘十二宫宫头",
              store(relationship_partner_houses(
                  views.western_relationship)));
    const auto relationship_aspects_text =
        [](const qizheng::app::WesternViewModel* view) {
            std::string text;
            if (view == nullptr) {
                return text;
            }
            for (const auto& row : view->relationship_aspects) {
                if (!text.empty()) {
                    text += " · ";
                }
                text += row.text;
            }
            return text;
        };
    add_state("state.relationship_aspect_count",
              "关系盘当前跨盘相位条数",
              store(std::to_string(
                  views.western_relationship != nullptr
                      ? views.western_relationship
                            ->relationship_aspects.size()
                      : 0)));
    add_state("state.relationship_aspects", "关系盘跨盘相位",
              store(relationship_aspects_text(
                  views.western_relationship)));
    add_state("state.relationship_filter_label",
              "关系盘当前相位筛选",
              store(views.western_relationship != nullptr
                        ? views.western_relationship
                              ->relationship_filter_label
                        : std::string{}));
    add_state("state.relationship_filter_open",
              "关系盘相位筛选面板展开",
              state.relationship_filter_open ? "true" : "false");
    add_state("state.relationship_filter_aspect",
              "关系盘相位筛选草稿分组",
              store(std::to_string(state.relationship_filter_aspect)));
    add_state("state.relationship_filter_body",
              "关系盘相位筛选草稿星体",
              store(std::to_string(state.relationship_filter_body)));
    const auto comparison_info =
        [](const qizheng::app::WesternComparisonViewModel* view) {
            std::string text;
            if (view == nullptr) {
                return text;
            }
            for (const auto& row : view->rows) {
                if (!text.empty()) {
                    text += " · ";
                }
                text += row.label;
                text += " ";
                text += row.value;
            }
            return text;
        };
    add_state("state.comparison", "比较盘信息",
              store(comparison_info(views.western_comparison)));
    const auto comparison_aspects_info =
        [](const qizheng::app::WesternComparisonViewModel* view) {
            std::string text;
            if (view == nullptr) {
                return text;
            }
            const auto append =
                [&](const char* label,
                    const qizheng::app::WesternViewModel& chart) {
                    if (!text.empty()) {
                        text += " | ";
                    }
                    text += label;
                    text += "：";
                    for (std::size_t index = 0;
                         index < chart.aspects.size(); ++index) {
                        if (index > 0) {
                            text += " · ";
                        }
                        text += chart.aspects[index].text;
                    }
                };
            append("第一盘", view->first);
            append("第二盘", view->second);
            return text;
        };
    add_state("state.comparison_aspects", "比较盘盘内相位",
              store(comparison_aspects_info(views.western_comparison)));
    const auto solar_arc_info =
        [](const qizheng::app::WesternViewModel* view) {
            std::string text;
            if (view == nullptr) {
                return text;
            }
            for (const auto& row : view->solar_arc_rows) {
                if (!text.empty()) {
                    text += " · ";
                }
                text += row.label;
                text += " ";
                text += row.value;
            }
            return text;
        };
    add_state("state.solar_arc", "太阳弧信息",
              store(solar_arc_info(views.western_solar_arc)));
    add_state("state.local_time_text", "当前四柱用时文本",
              store(current.local_time_text));
    add_state("state.four_pillars_active", "四柱用时已启用",
              current.four_pillars ? "true" : "false");
    if (current.four_pillars) {
        add_state("state.four_pillars", "当前四柱",
                  store(qizheng::pillar_name(
                            current.four_pillars->year) +
                        " " +
                        qizheng::pillar_name(
                            current.four_pillars->month) +
                        " " +
                        qizheng::pillar_name(
                            current.four_pillars->day) +
                        " " +
                        qizheng::pillar_name(
                            current.four_pillars->hour)));
    } else {
        add_state("state.four_pillars", "当前四柱", "");
    }
    add_state("state.rule_subtitle", "七政规则摘要",
              store(views.qizheng != nullptr
                        ? views.qizheng->rule_subtitle
                        : std::string{}));
    add_state("state.guaqi", "七政卦气摘要",
              store(views.qizheng != nullptr ? views.qizheng->guaqi
                                              : std::string{}));
    add_state("state.life_self", "命宫身宫摘要",
              store(views.qizheng != nullptr
                        ? views.qizheng->life_self_summary
                        : std::string{}));
    add_state("state.life_self_list", "命宫身宫列表",
              store(views.qizheng != nullptr
                        ? views.qizheng->life_self_text
                        : std::string{}));
    add_state("state.wuxing_relations", "五行恩用仇难",
              store(views.qizheng != nullptr
                        ? views.qizheng->wuxing_summary
                        : std::string{}));
    add_state("state.wuxing_relations_list", "五行恩用仇难列表",
              store(views.qizheng != nullptr
                        ? views.qizheng->wuxing_text
                        : std::string{}));
    add_state("state.house_lords", "十二宫主",
              store(views.qizheng != nullptr
                        ? views.qizheng->house_lords_summary
                        : std::string{}));
    add_state("state.house_lords_list", "十二宫主列表",
              store(views.qizheng != nullptr
                        ? views.qizheng->house_lords_text
                        : std::string{}));
    add_state("state.equatorial_mansions", "古赤道宿度",
              store(views.qizheng != nullptr
                        ? views.qizheng->equatorial_mansions_summary
                        : std::string{}));
    add_state("state.equatorial_mansions_list", "古赤道宿度列表",
              store(views.qizheng != nullptr
                        ? views.qizheng->equatorial_mansions_text
                        : std::string{}));
    add_state("state.pillars_shensha_bridge", "四柱神煞桥接",
              store(views.qizheng != nullptr
                        ? views.qizheng->pillars_shensha_summary
                        : std::string{}));
    add_state("state.pillars_shensha_bridge_list", "四柱神煞桥接列表",
              store(views.qizheng != nullptr
                        ? views.qizheng->pillars_shensha_text
                        : std::string{}));
    add_state("state.pillars_huayao_bridge", "四柱化曜桥接",
              store(views.qizheng != nullptr
                        ? views.qizheng->pillars_huayao_summary
                        : std::string{}));
    add_state("state.pillars_huayao_bridge_list", "四柱化曜桥接列表",
              store(views.qizheng != nullptr
                        ? views.qizheng->pillars_huayao_text
                        : std::string{}));
    add_state("state.dian", "七政升殿",
              store(views.qizheng != nullptr
                        ? views.qizheng->dian_summary
                        : std::string{}));
    add_state("state.dian_list", "七政升殿列表",
              store(views.qizheng != nullptr
                        ? views.qizheng->dian_text
                        : std::string{}));
    const auto star_pattern_state =
        [](const qizheng::app::ChartViewModel* view) {
            std::string text;
            if (view == nullptr) {
                return text;
            }
            for (const std::string& name : view->star_pattern_names) {
                if (!text.empty()) {
                    text += "、";
                }
                text += name;
            }
            return text;
        };
    add_state("state.star_patterns", "七政星格命中",
              store(star_pattern_state(views.qizheng)));
    const auto star_pattern_nature_state =
        [](const qizheng::app::ChartViewModel* view) {
            std::string text;
            if (view == nullptr) {
                return text;
            }
            for (const qizheng::StarPatternNature nature :
                 view->star_pattern_natures) {
                if (!text.empty()) {
                    text += "、";
                }
                text += qizheng::star_pattern_nature_name(nature);
            }
            return text;
        };
    add_state("state.star_pattern_natures", "七政星格吉忌",
              store(star_pattern_nature_state(views.qizheng)));
    const auto star_pattern_summary_state =
        [](const qizheng::app::ChartViewModel* view) {
            std::string text;
            if (view == nullptr) {
                return text;
            }
            for (const std::string& line : view->star_pattern_lines) {
                if (line.empty()) {
                    continue;
                }
                if (!text.empty()) {
                    text += "\n";
                }
                text += line;
            }
            return text;
        };
    add_state("state.star_pattern_summary", "七政星格分组摘要",
              store(star_pattern_summary_state(views.qizheng)));
    const auto modern_mansion_starts_state =
        [](const qizheng::app::ChartViewModel* view) {
            std::string text;
            if (view == nullptr ||
                !view->modern_mansions_available) {
                return text;
            }
            for (std::size_t index = 0;
                 index <
                     view->modern_mansion_start_longitudes_deg
                         .size();
                 ++index) {
                if (index != 0) {
                    text += ", ";
                }
                char buffer[32];
                std::snprintf(
                    buffer, sizeof(buffer), "%.3f",
                    view->modern_mansion_start_longitudes_deg
                        [index]);
                text += buffer;
            }
            return text;
        };
    add_state(
        "state.modern_mansion_starts",
        "七政现代360°宿度起点（标准今距星）",
        store(modern_mansion_starts_state(views.qizheng)));
    const auto modern_mansions_state =
        [](const qizheng::app::ChartViewModel* view) {
            std::string text;
            if (view == nullptr ||
                !view->modern_mansions_available) {
                return text;
            }
            for (std::size_t index = 0;
                 index < view->modern_mansion_degrees.size();
                 ++index) {
                if (index != 0) {
                    text += "\n";
                }
                text += qizheng::chart_body_name(
                    view->chart.bodies[index].body);
                text += " ";
                if (view->modern_mansion_degrees[index].empty()) {
                    text += "—";
                } else {
                    text += view->modern_mansion_degrees[index];
                }
            }
            return text;
        };
    add_state("state.modern_mansions",
              "七政现代360°宿度（标准今距星）",
              store(modern_mansions_state(views.qizheng)));
    add_state("state.flow_age", "当前流年虚岁",
              store(current.flow_age
                        ? std::to_string(*current.flow_age)
                        : std::string{}));
    add_state("state.current_date", "当前公历日期（本机本地日期）",
              store(views.qizheng != nullptr
                        ? views.qizheng->current_date_text
                        : std::string{}));
    add_state("state.current_lunar", "当前农历日期（本机本地日期）",
              store(views.qizheng != nullptr
                        ? views.qizheng->current_lunar_text
                        : std::string{}));
    add_state("state.current_year_pillar", "当前年柱（按当前本地日期）",
              store(views.qizheng != nullptr
                        ? views.qizheng->current_year_pillar
                        : std::string{}));
    add_state("state.current_lunar_month_day", "当前农历月日（本机本地日期）",
              store(views.qizheng != nullptr
                        ? views.qizheng->current_lunar_month_day_text
                        : std::string{}));
    add_state("state.current_age", "当前虚岁",
              store(views.qizheng != nullptr &&
                            views.qizheng->current_age
                        ? std::to_string(*views.qizheng->current_age)
                        : std::string{}));
    add_state("state.current_limits", "当前虚岁的限",
              store(views.qizheng != nullptr
                        ? qizheng::app::current_limits_line(
                              *views.qizheng)
                        : std::string{}));
    add_state("state.flow_year", "当前流年年柱",
              store(views.qizheng != nullptr
                        ? views.qizheng->flow_year
                        : std::string{}));
    add_state("state.flow_limit_house", "当前流年所在大限宫",
              store(views.qizheng != nullptr
                        ? views.qizheng->flow_limit_house
                        : std::string{}));
    add_state("state.flow_child_limit", "当前流年童限宫",
              store(views.qizheng != nullptr
                        ? views.qizheng->flow_child_limit
                        : std::string{}));
    add_state("state.flow_small_limit", "当前流年小限宫",
              store(views.qizheng != nullptr
                        ? views.qizheng->flow_small_limit
                        : std::string{}));
    add_state("state.flow_month_limit", "当前流年月限宫",
              store(views.qizheng != nullptr
                        ? views.qizheng->flow_month_limit
                        : std::string{}));
    add_state("state.flow_fly_limit", "当前流年飞限宫",
              store(views.qizheng != nullptr
                        ? views.qizheng->flow_fly_limit
                        : std::string{}));
    const auto flow_shensha_state =
        [](const qizheng::app::ChartViewModel* view) {
            std::string text;
            if (view == nullptr || !view->flow_age) {
                return text;
            }
            for (std::size_t index = 0;
                 index < view->flow_shensha_labels.size(); ++index) {
                const std::string& label =
                    view->flow_shensha_labels[index];
                if (label.empty()) {
                    continue;
                }
                if (!text.empty()) {
                    text += " · ";
                }
                text += label;
                text += " ";
                text += qizheng::branch_name(
                    static_cast<EarthlyBranch>(index));
            }
            return text;
        };
    add_state("state.flow_shensha", "当前流年十二神煞",
              store(flow_shensha_state(views.qizheng)));
    const auto flow_after_shensha_state =
        [](const qizheng::app::ChartViewModel* view) {
            std::string text;
            if (view == nullptr || !view->flow_age) {
                return text;
            }
            for (std::size_t index = 0;
                 index < view->flow_after_shensha_labels.size();
                 ++index) {
                const std::vector<std::string>& labels =
                    view->flow_after_shensha_labels[index];
                if (labels.empty()) {
                    continue;
                }
                if (!text.empty()) {
                    text += " · ";
                }
                text += qizheng::branch_name(
                    static_cast<EarthlyBranch>(index));
                text += " ";
                for (std::size_t label_index = 0;
                     label_index < labels.size(); ++label_index) {
                    if (label_index != 0) {
                        text += "、";
                    }
                    text += labels[label_index];
                }
            }
            return text;
        };
    add_state("state.flow_after_shensha", "当前流年驾后神煞",
              store(flow_after_shensha_state(views.qizheng)));
    const auto flow_extra_shensha_state =
        [](const qizheng::app::ChartViewModel* view) {
            std::string text;
            if (view == nullptr || !view->flow_age) {
                return text;
            }
            for (std::size_t index = 0;
                 index < view->flow_extra_shensha_labels.size();
                 ++index) {
                const std::vector<std::string>& labels =
                    view->flow_extra_shensha_labels[index];
                if (labels.empty()) {
                    continue;
                }
                if (!text.empty()) {
                    text += " · ";
                }
                text += qizheng::branch_name(
                    static_cast<EarthlyBranch>(index));
                text += " ";
                for (std::size_t label_index = 0;
                     label_index < labels.size(); ++label_index) {
                    if (label_index != 0) {
                        text += "、";
                    }
                    text += labels[label_index];
                }
            }
            return text;
        };
    add_state("state.flow_extra_shensha", "当前流年补全年支神煞",
              store(flow_extra_shensha_state(views.qizheng)));
    const auto flow_aux_shensha_state =
        [](const qizheng::app::ChartViewModel* view) {
            std::string text;
            if (view == nullptr || !view->flow_age) {
                return text;
            }
            for (std::size_t index = 0;
                 index < view->flow_aux_shensha_labels.size();
                 ++index) {
                const std::vector<std::string>& labels =
                    view->flow_aux_shensha_labels[index];
                if (labels.empty()) {
                    continue;
                }
                if (!text.empty()) {
                    text += " · ";
                }
                text += qizheng::branch_name(
                    static_cast<EarthlyBranch>(index));
                text += " ";
                for (std::size_t label_index = 0;
                     label_index < labels.size(); ++label_index) {
                    if (label_index != 0) {
                        text += "、";
                    }
                    text += labels[label_index];
                }
            }
            return text;
        };
    add_state("state.flow_aux_shensha", "当前流年年干/甲子神煞",
              store(flow_aux_shensha_state(views.qizheng)));
    (void)libliui_canvas_agency_set_objects(
        bridge, objects.data(), static_cast<std::uint32_t>(objects.size()));
}

libliui_result LIBLIUI_CALL lap_control_action(
    void* userdata, const char* node, const char* action,
    const char* args_json) {
    auto* runtime = static_cast<LapRuntime*>(userdata);
    if (runtime == nullptr || runtime->shell == nullptr ||
        runtime->views == nullptr ||
        runtime->window == nullptr || !runtime->window->has_value() ||
        node == nullptr || action == nullptr) {
        return LIBLIUI_RESULT_INVALID_STATE;
    }
    (void)args_json;
    if (std::strcmp(action, "click") != 0) {
        return LIBLIUI_RESULT_UNSUPPORTED;
    }
    libliui::core::Rect rect{};
    const bool input_open = runtime->shell->input_open;
    const bool partner_open = runtime->shell->partner_open;
    const bool composite_open = runtime->shell->composite_open;
    const bool transit_search_open =
        runtime->shell->transit_search_open;
    const bool relationship_filter_open =
        runtime->shell->relationship_filter_open;
    const qizheng::app::ShellInputLayout input_layout =
        qizheng::app::shell_input_layout(
            runtime->shell->input_panel_rect);
    const qizheng::app::ShellPartnerLayout partner_layout =
        qizheng::app::shell_partner_layout(
            runtime->shell->partner_panel_rect);
    const qizheng::app::ShellCompositeLayout composite_layout =
        qizheng::app::shell_composite_layout(
            runtime->shell->composite_panel_rect);
    const qizheng::app::ShellTransitSearchLayout search_layout =
        qizheng::app::shell_transit_search_layout(
            runtime->shell->transit_search_panel_rect);
    const qizheng::app::ShellRelationshipFilterLayout
        relationship_filter_layout =
            qizheng::app::shell_relationship_filter_layout(
                runtime->shell->relationship_filter_panel_rect);
    int search_body_index = -1;
    if (transit_search_open) {
        constexpr std::array<const char*,
                             qizheng::western::kBodyCount>
            kBodyIds = {"transit_search.body.sun",
                        "transit_search.body.moon",
                        "transit_search.body.mercury",
                        "transit_search.body.venus",
                        "transit_search.body.mars",
                        "transit_search.body.jupiter",
                        "transit_search.body.saturn",
                        "transit_search.body.uranus",
                        "transit_search.body.neptune",
                        "transit_search.body.pluto"};
        for (std::size_t index = 0;
             index < kBodyIds.size(); ++index) {
            if (ends_with(node, kBodyIds[index])) {
                search_body_index = static_cast<int>(index);
                break;
            }
        }
    }
    int filter_body_index = -1;
    if (relationship_filter_open) {
        constexpr std::array<const char*, 11> kBodyIds = {
            "relationship_filter.body.all",
            "relationship_filter.body.sun",
            "relationship_filter.body.moon",
            "relationship_filter.body.mercury",
            "relationship_filter.body.venus",
            "relationship_filter.body.mars",
            "relationship_filter.body.jupiter",
            "relationship_filter.body.saturn",
            "relationship_filter.body.uranus",
            "relationship_filter.body.neptune",
            "relationship_filter.body.pluto"};
        for (std::size_t index = 0; index < kBodyIds.size();
             ++index) {
            if (ends_with(node, kBodyIds[index])) {
                filter_body_index = static_cast<int>(index);
                break;
            }
        }
    }
    const auto half_rect =
        [](const libliui::core::Rect& control,
           int index) -> libliui::core::Rect {
        const float half = control.width * 0.5f;
        return libliui::core::Rect{
            control.x + (index == 0 ? 0.0f : half), control.y, half,
            control.height};
    };
    const auto segment_rect =
        [](const libliui::core::Rect& control, int count,
           int index) -> libliui::core::Rect {
        const float width = control.width / static_cast<float>(count);
        return libliui::core::Rect{
            control.x + width * static_cast<float>(index), control.y,
            width, control.height};
    };
    if (ends_with(node, "topbar.chart_kind")) {
        rect = runtime->shell->button_rect;
    } else if (ends_with(node, "topbar.time_location")) {
        rect = runtime->shell->input_button_rect;
    } else if (ends_with(node, "topbar.partner")) {
        rect = runtime->shell->partner_button_rect;
    } else if (ends_with(node, "topbar.composite_reference")) {
        rect = runtime->shell->composite_button_rect;
    } else if (qizheng::app::chart_has_search_panel(
                   runtime->shell->kind) &&
               ends_with(node, "topbar.transit_search")) {
        rect = runtime->shell->transit_search_button_rect;
    } else if (runtime->shell->kind ==
                   qizheng::app::ChartKind::WesternRelationship &&
               ends_with(node, "topbar.relationship_filter")) {
        rect = runtime->shell->relationship_filter_button_rect;
    } else if (relationship_filter_open &&
               ends_with(node, "relationship_filter.aspect.all")) {
        rect = segment_rect(relationship_filter_layout.aspect_control,
                            3, 0);
    } else if (relationship_filter_open &&
               ends_with(node, "relationship_filter.aspect.hard")) {
        rect = segment_rect(relationship_filter_layout.aspect_control,
                            3, 1);
    } else if (relationship_filter_open &&
               ends_with(node, "relationship_filter.aspect.soft")) {
        rect = segment_rect(relationship_filter_layout.aspect_control,
                            3, 2);
    } else if (relationship_filter_open && filter_body_index >= 0) {
        rect = segment_rect(relationship_filter_layout.body_control,
                            11, filter_body_index);
    } else if (relationship_filter_open &&
               ends_with(node, "relationship_filter.apply")) {
        rect = relationship_filter_layout.apply_button;
    } else if (relationship_filter_open &&
               ends_with(node, "relationship_filter.close")) {
        rect = relationship_filter_layout.close_button;
    } else if (transit_search_open &&
               ends_with(node, "transit_search.start")) {
        rect = search_layout.start_field;
    } else if (transit_search_open &&
               ends_with(node, "transit_search.end")) {
        rect = search_layout.end_field;
    } else if (transit_search_open && search_body_index >= 0) {
        const float width =
            search_layout.body_control.width /
            static_cast<float>(qizheng::western::kBodyCount);
        rect = libliui::core::Rect{
            search_layout.body_control.x +
                width * static_cast<float>(search_body_index),
            search_layout.body_control.y, width,
            search_layout.body_control.height};
    } else if (transit_search_open &&
               ends_with(node, "transit_search.apply")) {
        rect = search_layout.apply_button;
    } else if (transit_search_open &&
               ends_with(node, "transit_search.prev")) {
        rect = search_layout.prev_button;
    } else if (transit_search_open &&
               ends_with(node, "transit_search.next")) {
        rect = search_layout.next_button;
    } else if (transit_search_open &&
               ends_with(node, "transit_search.close")) {
        rect = search_layout.close_button;
    } else if (partner_open &&
               ends_with(node, "partner_input.time")) {
        rect = partner_layout.time_field;
    } else if (partner_open &&
               ends_with(node, "partner_input.latitude")) {
        rect = partner_layout.latitude_field;
    } else if (partner_open &&
               ends_with(node, "partner_input.longitude")) {
        rect = partner_layout.longitude_field;
    } else if (partner_open &&
               ends_with(node, "partner_input.basis.utc")) {
        rect = half_rect(partner_layout.basis_control, 0);
    } else if (partner_open &&
               ends_with(node, "partner_input.basis.ut1")) {
        rect = half_rect(partner_layout.basis_control, 1);
    } else if (partner_open &&
               ends_with(node, "partner_input.apply")) {
        rect = partner_layout.apply_button;
    } else if (partner_open &&
               ends_with(node, "partner_input.close")) {
        rect = partner_layout.close_button;
    } else if (partner_open &&
               runtime->shell->partner_time_jd_override &&
               ends_with(node, "partner_input.clear_jd")) {
        rect = partner_layout.clear_button;
    } else if (composite_open &&
               ends_with(node, "composite_input.latitude")) {
        rect = composite_layout.latitude_field;
    } else if (composite_open &&
               ends_with(node, "composite_input.longitude")) {
        rect = composite_layout.longitude_field;
    } else if (composite_open &&
               ends_with(node,
                         "composite_input.method.midpoint")) {
        rect = half_rect(composite_layout.method_control, 0);
    } else if (composite_open &&
               ends_with(node,
                         "composite_input.method.reference_place")) {
        rect = half_rect(composite_layout.method_control, 1);
    } else if (composite_open &&
               ends_with(node, "composite_input.preset.first")) {
        rect = composite_layout.first_preset_button;
    } else if (composite_open &&
               ends_with(node, "composite_input.preset.second")) {
        rect = composite_layout.second_preset_button;
    } else if (composite_open &&
               ends_with(node, "composite_input.apply")) {
        rect = composite_layout.apply_button;
    } else if (composite_open &&
               ends_with(node, "composite_input.close")) {
        rect = composite_layout.close_button;
    } else if (input_open &&
               runtime->shell->input_picker_field >= 0 &&
               std::string_view{node}.find("input.picker.") !=
                   std::string_view::npos) {
        const auto choices =
            qizheng::app::input_picker_choices(*runtime->shell);
        std::vector<libliui::ui::MenuItem> items;
        items.reserve(choices.size());
        for (const qizheng::app::InputPickerChoice& choice :
             choices) {
            items.push_back(libliui::ui::MenuItem{
                choice.label, {},
                choice.checked
                    ? libliui::ui::MenuItemFlag::checked
                    : libliui::ui::MenuItemFlag::none});
        }
        const libliui::ui::MenuDesc desc{items, -1, -1};
        bool found = false;
        for (std::size_t index = 0; index < choices.size();
             ++index) {
            if (!ends_with(
                    node,
                    "input.picker." + std::to_string(index))) {
                continue;
            }
            const auto item_rect = libliui::ui::menu_item_rect(
                desc, runtime->shell->input_picker_rect,
                static_cast<std::uint32_t>(index));
            if (!item_rect) {
                return item_rect.error().code;
            }
            rect = *item_rect;
            found = true;
            break;
        }
        if (!found) {
            return LIBLIUI_RESULT_UNSUPPORTED;
        }
    } else if (ends_with(node, "chart_menu.qizheng") ||
               ends_with(node, "chart_menu.western") ||
               ends_with(node, "chart_menu.solar_return") ||
               ends_with(node, "chart_menu.lunar_return") ||
               ends_with(node, "chart_menu.transit") ||
               ends_with(node, "chart_menu.progression") ||
               ends_with(node, "chart_menu.composite") ||
               ends_with(node, "chart_menu.relationship") ||
               ends_with(node, "chart_menu.solar_arc") ||
               ends_with(node, "chart_menu.comparison")) {
        if (!runtime->shell->menu_open) {
            return LIBLIUI_RESULT_UNSUPPORTED;
        }
        std::uint32_t index = 0;
        if (ends_with(node, "chart_menu.western")) {
            index = 1;
        } else if (ends_with(node, "chart_menu.solar_return")) {
            index = 2;
        } else if (ends_with(node, "chart_menu.lunar_return")) {
            index = 3;
        } else if (ends_with(node, "chart_menu.transit")) {
            index = 4;
        } else if (ends_with(node, "chart_menu.progression")) {
            index = 5;
        } else if (ends_with(node, "chart_menu.composite")) {
            index = 6;
        } else if (ends_with(node, "chart_menu.relationship")) {
            index = 7;
        } else if (ends_with(node, "chart_menu.solar_arc")) {
            index = 8;
        } else if (ends_with(node, "chart_menu.comparison")) {
            index = 9;
        }
        const auto items = qizheng::app::chart_menu_items(
            runtime->shell->kind);
        const libliui::ui::MenuDesc desc{items, -1, -1};
        const auto item_rect = libliui::ui::menu_item_rect(
            desc, runtime->shell->menu_rect, index);
        if (!item_rect) {
            return item_rect.error().code;
        }
        rect = *item_rect;
    } else if (input_open && ends_with(node, "input.time")) {
        rect = input_layout.time_field;
    } else if (input_open && ends_with(node, "input.local_time")) {
        rect = input_layout.local_time_field;
    } else if (input_open &&
               ends_with(node, "input.year_pillar")) {
        rect = input_layout.year_pillar_field;
    } else if (input_open &&
               ends_with(node, "input.month_branch")) {
        rect = input_layout.month_branch_field;
    } else if (input_open &&
               ends_with(node, "input.hour_branch")) {
        rect = input_layout.hour_branch_field;
    } else if (input_open &&
               ends_with(node, "input.year_pillar.prev")) {
        rect = input_layout.year_pillar_prev;
    } else if (input_open &&
               ends_with(node, "input.year_pillar.next")) {
        rect = input_layout.year_pillar_next;
    } else if (input_open &&
               ends_with(node, "input.month_branch.prev")) {
        rect = input_layout.month_branch_prev;
    } else if (input_open &&
               ends_with(node, "input.month_branch.next")) {
        rect = input_layout.month_branch_next;
    } else if (input_open &&
               ends_with(node, "input.hour_branch.prev")) {
        rect = input_layout.hour_branch_prev;
    } else if (input_open &&
               ends_with(node, "input.hour_branch.next")) {
        rect = input_layout.hour_branch_next;
    } else if (input_open &&
               ends_with(node, "input.year_pillar.pick")) {
        rect = input_layout.year_pillar_pick;
    } else if (input_open &&
               ends_with(node, "input.month_branch.pick")) {
        rect = input_layout.month_branch_pick;
    } else if (input_open &&
               ends_with(node, "input.hour_branch.pick")) {
        rect = input_layout.hour_branch_pick;
    } else if (input_open && ends_with(node, "input.latitude")) {
        rect = input_layout.latitude_field;
    } else if (input_open && ends_with(node, "input.longitude")) {
        rect = input_layout.longitude_field;
    } else if (input_open && ends_with(node, "input.flow_age")) {
        rect = input_layout.flow_age_field;
    } else if (input_open && ends_with(node, "input.flow_now")) {
        rect = input_layout.flow_age_now_button;
    } else if (input_open &&
               ends_with(node, "input.return_target")) {
        rect = input_layout.return_target_field;
    } else if (input_open &&
               ends_with(node, "input.target_time")) {
        rect = input_layout.target_time_field;
    } else if (input_open && ends_with(node, "input.basis.utc")) {
        rect = half_rect(input_layout.basis_control, 0);
    } else if (input_open && ends_with(node, "input.basis.ut1")) {
        rect = half_rect(input_layout.basis_control, 1);
    } else if (input_open &&
               ends_with(node, "input.house.placidus")) {
        rect = half_rect(input_layout.house_control, 0);
    } else if (input_open &&
               ends_with(node, "input.house.whole_sign")) {
        rect = half_rect(input_layout.house_control, 1);
    } else if (input_open && ends_with(node, "input.day.day")) {
        rect = half_rect(input_layout.day_control, 0);
    } else if (input_open && ends_with(node, "input.day.night")) {
        rect = half_rect(input_layout.day_control, 1);
    } else if (input_open && ends_with(node, "input.apply")) {
        rect = input_layout.apply_button;
    } else if (input_open && ends_with(node, "input.close")) {
        rect = input_layout.close_button;
    } else {
        return LIBLIUI_RESULT_UNSUPPORTED;
    }

    const qizheng::app::ChartKind previous_kind = runtime->shell->kind;
    libliui::core::PointerEvent press;
    press.type = libliui::core::PointerEventType::press;
    press.button = libliui::core::PointerButton::left;
    press.x = rect.x + rect.width * 0.5f;
    press.y = rect.y + rect.height * 0.5f;
    (void)qizheng::app::handle_shell_pointer(*runtime->shell,
                                             *runtime->views, press);
    if (runtime->shell->input_apply_requested &&
        runtime->apply_input) {
        runtime->apply_input();
    }
    if (runtime->shell->partner_apply_requested &&
        runtime->apply_partner_input) {
        runtime->apply_partner_input();
    }
    if (runtime->shell->partner_clear_jd_requested &&
        runtime->apply_partner_clear_jd) {
        runtime->apply_partner_clear_jd();
    }
    if (runtime->shell->composite_apply_requested &&
        runtime->apply_composite_input) {
        runtime->apply_composite_input();
    }
    if (runtime->shell->transit_search_apply_requested &&
        runtime->apply_transit_search) {
        runtime->apply_transit_search();
    }
    if (runtime->shell->relationship_filter_apply_requested &&
        runtime->apply_relationship_filter) {
        runtime->apply_relationship_filter();
    }
    if (runtime->shell->kind != previous_kind) {
        (void)(*runtime->window)->set_title(
            window_title(runtime->shell->kind));
    }
    (void)(*runtime->window)->request_frame();
    return LIBLIUI_RESULT_OK;
}

libliui_result LIBLIUI_CALL lap_world_action(
    void* userdata, const char* node, const char* action,
    const char* args_json) {
    auto* runtime = static_cast<LapRuntime*>(userdata);
    if (runtime == nullptr || runtime->bridge == nullptr ||
        node == nullptr || action == nullptr) {
        return LIBLIUI_RESULT_UNSUPPORTED;
    }
    return libliui_canvas_agency_dispatch_action_args(
        runtime->bridge, node, action, args_json, lap_control_action,
        runtime);
}

libliui_result LIBLIUI_CALL lap_world_input(void* userdata,
                                            const char* event_json) {
    auto* runtime = static_cast<LapRuntime*>(userdata);
    if (runtime == nullptr || runtime->window == nullptr ||
        !runtime->window->has_value() || event_json == nullptr) {
        return LIBLIUI_RESULT_INVALID_ARGUMENT;
    }
    return qizheng::app::inject_lap_input(**runtime->window, event_json);
}

libliui_result LIBLIUI_CALL lap_command_result(
    void* userdata, const char* name, const char* args_json,
    char** out_result_json, char** out_error_message) {
    if (out_error_message != nullptr) {
        *out_error_message = nullptr;
    }
    auto* runtime = static_cast<LapRuntime*>(userdata);
    if (runtime == nullptr || runtime->shell == nullptr ||
        runtime->window == nullptr || !runtime->window->has_value() ||
        name == nullptr || out_result_json == nullptr) {
        return LIBLIUI_RESULT_INVALID_ARGUMENT;
    }
    *out_result_json = nullptr;
    if (std::strcmp(name, "chart.set_kind") != 0) {
        return LIBLIUI_RESULT_UNSUPPORTED;
    }
    try {
        const nlohmann::json args = nlohmann::json::parse(
            args_json != nullptr && *args_json != '\0' ? args_json
                                                       : "{}");
        if (!args.is_object() || !args.contains("kind") ||
            !args["kind"].is_string()) {
            return LIBLIUI_RESULT_INVALID_ARGUMENT;
        }
        const std::string kind = args["kind"].get<std::string>();
        qizheng::app::ChartKind selected;
        if (!parse_chart_kind(kind, selected)) {
            return LIBLIUI_RESULT_INVALID_ARGUMENT;
        }
        (void)qizheng::app::select_chart_kind(*runtime->shell, selected);
        (void)(*runtime->window)->set_title(window_title(selected));
        (void)(*runtime->window)->request_frame();
        nlohmann::json result{{"kind", chart_kind_id_literal(selected)}};
        const std::string text = result.dump();
        char* copy = static_cast<char*>(std::malloc(text.size() + 1u));
        if (copy == nullptr) {
            return LIBLIUI_RESULT_OUT_OF_MEMORY;
        }
        std::memcpy(copy, text.data(), text.size() + 1u);
        *out_result_json = copy;
        return LIBLIUI_RESULT_OK;
    } catch (...) {
        return LIBLIUI_RESULT_INVALID_ARGUMENT;
    }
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
    std::string footer_prefix =
        (time_source.empty() ? std::string{} : time_source + " · ") +
        "星历 " + ephemeris_name + " · ";
    qizheng::app::ChartInputCurrent input_current;
    input_current.has_civil_time = options.civil_time.has_value();
    if (options.civil_time) {
        input_current.civil_time_text =
            qizheng::app::format_civil_time(*options.civil_time);
    }
    input_current.time_basis = options.civil_basis;
    input_current.location = options.location;
    input_current.house_system = options.house_system;
    input_current.day_birth = true;
    qizheng::app::RuleInput rule_input{
        options.year_stem, options.year_branch, options.month_branch};
    const auto sync_input_current = [&] {
        input_current.current_year_pillar_text =
            qizheng::pillar_name(qizheng::Pillar{
                rule_input.year_stem, rule_input.year_branch});
        input_current.current_month_branch_text =
            std::string{qizheng::branch_name(rule_input.month_branch)};
        input_current.current_hour_branch_text =
            std::string{qizheng::branch_name(request.hour_branch)};
    };
    sync_input_current();
    auto view = qizheng::app::make_chart_view_model(
        *ephemeris, request, rule_input, input_current.day_birth,
        input_current.flow_age,
        qizheng::app::current_local_civil());
    if (!view) {
        std::fprintf(stderr, "排盘失败: %s\n", view.error().c_str());
        return 1;
    }
    view->footer = footer_prefix + view->footer;
    qizheng::app::fill_pillars_bridge_fields(
        *view, input_current.four_pillars);
    fill_time_zone_astro_view(*view, options.time_zones);
    fill_four_pillars_basis_view(*view, options.pillar_basis, options.pillar_late_zi, options.location.longitude_deg, options.pillar_zone);
    fill_ten_gods_view(*view);
    fill_ganzhi_relations_view(*view);
    fill_stem_longevity_view(*view, options.long_life_rule);
    fill_suyao_view(*view, options.suyao_natal_mansion);
    fill_sun_elongation_view(*view, *ephemeris, options.sun_elongation_body, options.sun_elongation_frame);
    fill_planetary_phase_view(*view, *ephemeris, options.elongation_measure, options.greatest_elongation_half_days);
    fill_ziping_shensha_view(*view, options);
    fill_stem_roots_exposure_view(*view);
    fill_solar_terms_view(*view, *ephemeris, options.solar_term_zone);
    fill_dayun_view(*view, *ephemeris, options);
    fill_topocentric_positions_view(*view, *ephemeris, options.location.latitude_deg, options.location.longitude_deg, options.topo_elevation_m);
    fill_observed_positions_view(*view, *ephemeris, options.location.latitude_deg, options.location.longitude_deg, options.topo_elevation_m, options.obs_aberration, options.obs_refraction, options.obs_pressure_hpa, options.obs_temperature_c);

    const auto jd_tt = qizheng::tt_jd_from_tdb(jd_tdb);
    if (!jd_tt) {
        std::fprintf(stderr, "TT 计算失败: %s\n", jd_tt.error().c_str());
        return 1;
    }
    qizheng::western::ChartOptions western_options;
    western_options.house_system = options.house_system;
    qizheng::western::ChartRequest western_request{
        jd_tdb, jd_ut1, *jd_tt, options.location, western_options};
    qizheng::app::PartnerInputCurrent partner_input_current;
    PartnerSettings partner_settings{
        options.partner_civil_time, options.partner_civil_basis,
        options.partner_jd_tdb, options.partner_jd_ut1,
        options.partner_latitude_deg, options.partner_longitude_deg};
    fill_partner_input_current(partner_settings, partner_input_current);
    CompositeSettings composite_settings;
    qizheng::app::CompositeInputCurrent composite_input_current;
    qizheng::app::TransitSearchCurrent transit_search_current;
    qizheng::western::ChartRequest partner_request = western_request;
    std::string partner_request_error;
    if (!build_partner_request(western_request, partner_settings,
                               partner_request,
                               partner_request_error)) {
        std::fprintf(stderr, "%s\n", partner_request_error.c_str());
        return 2;
    }
    fill_composite_input_current(
        composite_settings, western_request.location,
        partner_request.location, composite_input_current);
    std::optional<qizheng::app::WesternViewModel> western_view;
    auto western_result = qizheng::app::make_western_view_model(
        *ephemeris, western_request);
    if (!western_result) {
        std::fprintf(stderr, "西洋排盘失败: %s\n",
                     western_result.error().c_str());
    } else {
        western_result->footer = footer_prefix + western_result->footer;
        const auto primary_directions =
            qizheng::app::
                make_western_primary_directions_view_model(
                    *ephemeris, western_result->chart,
                    qizheng::western::
                        primary_direction_options_for_time_key(
                            options.primary_direction_time_key));
        if (!primary_directions) {
            std::fprintf(stderr, "主限方向汇总失败: %s\n",
                         primary_directions.error().c_str());
        } else {
            western_result->primary_directions =
                std::move(*primary_directions);
        }
        const auto regiomontanus_directions =
            qizheng::app::
                make_western_regiomontanus_directions_view_model(
                    western_result->chart,
                    qizheng::western::
                        primary_direction_options_for_time_key(
                            options.primary_direction_time_key));
        if (!regiomontanus_directions) {
            std::fprintf(
                stderr,
                "Regiomontanus 星体主限视图失败: %s\n",
                regiomontanus_directions.error().c_str());
        } else {
            western_result->regiomontanus_directions =
                std::move(*regiomontanus_directions);
        }
        const auto regiomontanus_cusp_directions =
            qizheng::app::
                make_western_regiomontanus_cusp_directions_view_model(
                    western_result->chart,
                    qizheng::western::
                        primary_direction_options_for_time_key(
                            options.primary_direction_time_key));
        if (!regiomontanus_cusp_directions) {
            std::fprintf(
                stderr,
                "Regiomontanus 宫头主限视图失败: %s\n",
                regiomontanus_cusp_directions.error().c_str());
        } else {
            western_result->regiomontanus_cusp_directions =
                std::move(*regiomontanus_cusp_directions);
        }
        const auto regiomontanus_lunar_points =
            qizheng::app::
                make_western_regiomontanus_lunar_point_directions_view_model(
                    *ephemeris, western_result->chart,
                    qizheng::western::
                        primary_direction_options_for_time_key(
                            options.primary_direction_time_key));
        if (!regiomontanus_lunar_points) {
            std::fprintf(
                stderr,
                "Regiomontanus 月球虚点主限视图失败: %s\n",
                regiomontanus_lunar_points.error().c_str());
        } else {
            western_result->regiomontanus_lunar_point_directions =
                std::move(*regiomontanus_lunar_points);
        }
        const auto regiomontanus_antiscion_directions =
            qizheng::app::
                make_western_regiomontanus_antiscion_directions_view_model(
                    western_result->chart,
                    qizheng::western::
                        primary_direction_options_for_time_key(
                            options.primary_direction_time_key));
        if (!regiomontanus_antiscion_directions) {
            std::fprintf(
                stderr,
                "Regiomontanus 映点与对映点主限视图失败: %s\n",
                regiomontanus_antiscion_directions.error().c_str());
        } else {
            western_result->regiomontanus_antiscion_directions =
                std::move(*regiomontanus_antiscion_directions);
        }
        const auto regiomontanus_house_cusp_antiscion_directions =
            qizheng::app::
                make_western_regiomontanus_house_cusp_antiscion_directions_view_model(
                    western_result->chart,
                    qizheng::western::
                        primary_direction_options_for_time_key(
                            options.primary_direction_time_key));
        if (!regiomontanus_house_cusp_antiscion_directions) {
            std::fprintf(
                stderr,
                "Regiomontanus 宫头映点与对映点主限视图失败: %s\n",
                regiomontanus_house_cusp_antiscion_directions
                    .error().c_str());
        } else {
            western_result
                ->regiomontanus_house_cusp_antiscion_directions =
                std::move(
                    *regiomontanus_house_cusp_antiscion_directions);
        }
        const auto regiomontanus_lot_directions =
            qizheng::app::
                make_western_regiomontanus_lot_directions_view_model(
                    western_result->chart,
                    qizheng::western::
                        primary_direction_options_for_time_key(
                            options.primary_direction_time_key));
        if (!regiomontanus_lot_directions) {
            std::fprintf(
                stderr,
                "Regiomontanus 七赫尔墨斯点主限视图失败: %s\n",
                regiomontanus_lot_directions.error().c_str());
        } else {
            western_result->regiomontanus_lot_directions =
                std::move(*regiomontanus_lot_directions);
        }
        const auto regiomontanus_auxiliary_point_directions =
            qizheng::app::
                make_western_regiomontanus_auxiliary_point_directions_view_model(
                    western_result->chart,
                    qizheng::western::
                        primary_direction_options_for_time_key(
                            options.primary_direction_time_key));
        if (!regiomontanus_auxiliary_point_directions) {
            std::fprintf(
                stderr,
                "Regiomontanus 四辅助点主限视图失败: %s\n",
                regiomontanus_auxiliary_point_directions
                    .error().c_str());
        } else {
            western_result
                ->regiomontanus_auxiliary_point_directions =
                std::move(
                    *regiomontanus_auxiliary_point_directions);
        }
        const auto regiomontanus_midpoint_directions =
            qizheng::app::
                make_western_regiomontanus_midpoint_directions_view_model(
                    western_result->chart,
                    qizheng::western::
                        primary_direction_options_for_time_key(
                            options.primary_direction_time_key));
        if (!regiomontanus_midpoint_directions) {
            std::fprintf(
                stderr,
                "Regiomontanus 本命中点主限视图失败: %s\n",
                regiomontanus_midpoint_directions.error().c_str());
        } else {
            western_result->regiomontanus_midpoint_directions =
                std::move(*regiomontanus_midpoint_directions);
        }
        const auto regiomontanus_extended_midpoint_directions =
            qizheng::app::
                make_western_regiomontanus_extended_midpoint_directions_view_model(
                    western_result->chart,
                    qizheng::western::
                        primary_direction_options_for_time_key(
                            options.primary_direction_time_key));
        if (!regiomontanus_extended_midpoint_directions) {
            std::fprintf(
                stderr,
                "Regiomontanus 扩展中点主限视图失败: %s\n",
                regiomontanus_extended_midpoint_directions
                    .error().c_str());
        } else {
            western_result
                ->regiomontanus_extended_midpoint_directions =
                std::move(
                    *regiomontanus_extended_midpoint_directions);
        }
        const auto regiomontanus_fixed_star_directions =
            qizheng::app::
                make_western_regiomontanus_fixed_star_directions_view_model(
                    *ephemeris, western_result->chart,
                    qizheng::western::
                        primary_direction_options_for_time_key(
                            options.primary_direction_time_key));
        if (!regiomontanus_fixed_star_directions) {
            std::fprintf(
                stderr,
                "Regiomontanus 固定恒星主限视图失败: %s\n",
                regiomontanus_fixed_star_directions.error().c_str());
        } else {
            western_result->regiomontanus_fixed_star_directions =
                std::move(*regiomontanus_fixed_star_directions);
        }
        const auto meridian_fixed_star_directions =
            qizheng::app::
                make_western_meridian_fixed_star_directions_view_model(
                    *ephemeris, western_result->chart,
                    qizheng::western::
                        primary_direction_options_for_time_key(
                            options.primary_direction_time_key));
        if (!meridian_fixed_star_directions) {
            std::fprintf(
                stderr,
                "Meridian 固定恒星主限视图失败: %s\n",
                meridian_fixed_star_directions.error().c_str());
        } else {
            western_result->meridian_fixed_star_directions =
                std::move(*meridian_fixed_star_directions);
        }
        const auto topocentric_fixed_star_directions =
            qizheng::app::
                make_western_topocentric_fixed_star_directions_view_model(
                    *ephemeris, western_result->chart,
                    qizheng::western::
                        primary_direction_options_for_time_key(
                            options.primary_direction_time_key));
        if (!topocentric_fixed_star_directions) {
            std::fprintf(
                stderr,
                "Topocentric 固定恒星主限视图失败: %s\n",
                topocentric_fixed_star_directions.error().c_str());
        } else {
            western_result->topocentric_fixed_star_directions =
                std::move(*topocentric_fixed_star_directions);
        }
        const auto koch_fixed_star_directions =
            qizheng::app::
                make_western_koch_fixed_star_directions_view_model(
                    *ephemeris, western_result->chart,
                    qizheng::western::
                        primary_direction_options_for_time_key(
                            options.primary_direction_time_key));
        if (!koch_fixed_star_directions) {
            std::fprintf(
                stderr,
                "Koch 固定恒星主限视图失败: %s\n",
                koch_fixed_star_directions.error().c_str());
        } else {
            western_result->koch_fixed_star_directions =
                std::move(*koch_fixed_star_directions);
        }
        const auto regiomontanus_fixed_star_lot_directions =
            qizheng::app::
                make_western_regiomontanus_fixed_star_lot_directions_view_model(
                    *ephemeris, western_result->chart,
                    qizheng::western::
                        primary_direction_options_for_time_key(
                            options.primary_direction_time_key));
        if (!regiomontanus_fixed_star_lot_directions) {
            std::fprintf(
                stderr,
                "Regiomontanus 固定恒星至七点主限视图失败: %s\n",
                regiomontanus_fixed_star_lot_directions
                    .error().c_str());
        } else {
            western_result
                ->regiomontanus_fixed_star_lot_directions =
                std::move(
                    *regiomontanus_fixed_star_lot_directions);
        }
        const auto regiomontanus_fixed_star_auxiliary_point_directions =
            qizheng::app::
                make_western_regiomontanus_fixed_star_auxiliary_point_directions_view_model(
                    *ephemeris, western_result->chart,
                    qizheng::western::
                        primary_direction_options_for_time_key(
                            options.primary_direction_time_key));
        if (!regiomontanus_fixed_star_auxiliary_point_directions) {
            std::fprintf(
                stderr,
                "Regiomontanus 固定恒星至辅助点主限视图失败: %s\n",
                regiomontanus_fixed_star_auxiliary_point_directions
                    .error().c_str());
        } else {
            western_result
                ->regiomontanus_fixed_star_auxiliary_point_directions =
                std::move(
                    *regiomontanus_fixed_star_auxiliary_point_directions);
        }
        const auto meridian_directions =
            qizheng::app::make_western_meridian_directions_view_model(
                western_result->chart,
                qizheng::western::primary_direction_options_for_time_key(
                    options.primary_direction_time_key));
        if (!meridian_directions) {
            std::fprintf(stderr, "Meridian 主限视图失败: %s\n",
                         meridian_directions.error().c_str());
        } else {
            western_result->meridian_directions =
                std::move(*meridian_directions);
        }
        const auto topocentric_directions =
            qizheng::app::make_western_topocentric_directions_view_model(
                western_result->chart,
                qizheng::western::primary_direction_options_for_time_key(
                    options.primary_direction_time_key));
        if (!topocentric_directions) {
            std::fprintf(stderr, "Topocentric 主限视图失败: %s\n",
                         topocentric_directions.error().c_str());
        } else {
            western_result->topocentric_directions =
                std::move(*topocentric_directions);
        }
        const auto koch_directions =
            qizheng::app::make_western_koch_directions_view_model(
                western_result->chart,
                qizheng::western::primary_direction_options_for_time_key(
                    options.primary_direction_time_key));
        if (!koch_directions) {
            std::fprintf(stderr, "Koch 主限视图失败: %s\n",
                         koch_directions.error().c_str());
        } else {
            western_result->koch_directions =
                std::move(*koch_directions);
        }
        const auto true_solar_arc_directions =
            qizheng::app::make_western_true_solar_arc_directions_view_model(
                *ephemeris, western_result->chart);
        if (!true_solar_arc_directions) {
            std::fprintf(stderr, "真太阳弧主限视图失败: %s\n",
                         true_solar_arc_directions.error().c_str());
        } else {
            western_result->true_solar_arc_directions =
                std::move(*true_solar_arc_directions);
        }
        const auto mercury_motion_events =
            qizheng::app::make_western_planetary_motion_events_view_model(
                *ephemeris, qizheng::Body::Mercury,
                western_result->chart.request.jd_tdb,
                western_result->chart.request.jd_tdb + 400.0);
        if (!mercury_motion_events) {
            std::fprintf(stderr, "水星入座与留视图失败: %s\n",
                         mercury_motion_events.error().c_str());
        } else {
            western_result->mercury_motion_events =
                std::move(*mercury_motion_events);
        }
        qizheng::western::TermDistributionOptions term_options;
        term_options.max_years = 80.0;
        const auto term_distribution_view =
            qizheng::app::make_western_term_distribution_view_model(
                western_result->chart, term_options);
        if (!term_distribution_view) {
            std::fprintf(stderr, "界限分布视图失败: %s\n",
                         term_distribution_view.error().c_str());
        } else {
            western_result->term_distribution =
                std::move(*term_distribution_view);
        }
        qizheng::western::CircumambulationOptions circum_options;
        circum_options.max_years = 80.0;
        circum_options.time_key = options.primary_direction_time_key;
        const auto circumambulations_view =
            qizheng::app::make_western_circumambulations_view_model(
                western_result->chart, circum_options);
        if (!circumambulations_view) {
            std::fprintf(stderr, "界限绕行视图失败: %s\n",
                         circumambulations_view.error().c_str());
        } else {
            western_result->circumambulations =
                std::move(*circumambulations_view);
        }
        const auto meridian_cusp_directions =
            qizheng::app::make_western_meridian_cusp_directions_view_model(
                western_result->chart,
                qizheng::western::primary_direction_options_for_time_key(
                    options.primary_direction_time_key));
        if (!meridian_cusp_directions) {
            std::fprintf(stderr, "Meridian 宫头主限视图失败: %s\n",
                         meridian_cusp_directions.error().c_str());
        } else {
            western_result->meridian_cusp_directions =
                std::move(*meridian_cusp_directions);
        }
        const auto topocentric_cusp_directions =
            qizheng::app::make_western_topocentric_cusp_directions_view_model(
                western_result->chart,
                qizheng::western::primary_direction_options_for_time_key(
                    options.primary_direction_time_key));
        if (!topocentric_cusp_directions) {
            std::fprintf(stderr, "Topocentric 宫头主限视图失败: %s\n",
                         topocentric_cusp_directions.error().c_str());
        } else {
            western_result->topocentric_cusp_directions =
                std::move(*topocentric_cusp_directions);
        }
        const auto koch_cusp_directions =
            qizheng::app::make_western_koch_cusp_directions_view_model(
                western_result->chart,
                qizheng::western::primary_direction_options_for_time_key(
                    options.primary_direction_time_key));
        if (!koch_cusp_directions) {
            std::fprintf(stderr, "Koch 宫头主限视图失败: %s\n",
                         koch_cusp_directions.error().c_str());
        } else {
            western_result->koch_cusp_directions =
                std::move(*koch_cusp_directions);
        }
        const auto meridian_lot_directions =
            qizheng::app::make_western_meridian_lot_directions_view_model(
                western_result->chart,
                qizheng::western::primary_direction_options_for_time_key(
                    options.primary_direction_time_key));
        if (!meridian_lot_directions) {
            std::fprintf(stderr, "Meridian 赫尔墨斯点主限视图失败: %s\n",
                         meridian_lot_directions.error().c_str());
        } else {
            western_result->meridian_lot_directions =
                std::move(*meridian_lot_directions);
        }
        const auto topocentric_lot_directions =
            qizheng::app::make_western_topocentric_lot_directions_view_model(
                western_result->chart,
                qizheng::western::primary_direction_options_for_time_key(
                    options.primary_direction_time_key));
        if (!topocentric_lot_directions) {
            std::fprintf(stderr, "Topocentric 赫尔墨斯点主限视图失败: %s\n",
                         topocentric_lot_directions.error().c_str());
        } else {
            western_result->topocentric_lot_directions =
                std::move(*topocentric_lot_directions);
        }
        const auto koch_lot_directions =
            qizheng::app::make_western_koch_lot_directions_view_model(
                western_result->chart,
                qizheng::western::primary_direction_options_for_time_key(
                    options.primary_direction_time_key));
        if (!koch_lot_directions) {
            std::fprintf(stderr, "Koch 赫尔墨斯点主限视图失败: %s\n",
                         koch_lot_directions.error().c_str());
        } else {
            western_result->koch_lot_directions =
                std::move(*koch_lot_directions);
        }
        const auto meridian_aux_directions =
            qizheng::app::make_western_meridian_auxiliary_point_directions_view_model(
                western_result->chart,
                qizheng::western::primary_direction_options_for_time_key(
                    options.primary_direction_time_key));
        if (!meridian_aux_directions) {
            std::fprintf(stderr, "Meridian 四辅助点主限视图失败: %s\n",
                         meridian_aux_directions.error().c_str());
        } else {
            western_result->meridian_auxiliary_point_directions =
                std::move(*meridian_aux_directions);
        }
        const auto topocentric_aux_directions =
            qizheng::app::make_western_topocentric_auxiliary_point_directions_view_model(
                western_result->chart,
                qizheng::western::primary_direction_options_for_time_key(
                    options.primary_direction_time_key));
        if (!topocentric_aux_directions) {
            std::fprintf(stderr, "Topocentric 四辅助点主限视图失败: %s\n",
                         topocentric_aux_directions.error().c_str());
        } else {
            western_result->topocentric_auxiliary_point_directions =
                std::move(*topocentric_aux_directions);
        }
        const auto koch_aux_directions =
            qizheng::app::make_western_koch_auxiliary_point_directions_view_model(
                western_result->chart,
                qizheng::western::primary_direction_options_for_time_key(
                    options.primary_direction_time_key));
        if (!koch_aux_directions) {
            std::fprintf(stderr, "Koch 四辅助点主限视图失败: %s\n",
                         koch_aux_directions.error().c_str());
        } else {
            western_result->koch_auxiliary_point_directions =
                std::move(*koch_aux_directions);
        }
        const auto meridian_antiscion_view =
            qizheng::app::make_western_meridian_antiscion_directions_view_model(
                western_result->chart,
                qizheng::western::primary_direction_options_for_time_key(
                    options.primary_direction_time_key));
        if (!meridian_antiscion_view) {
            std::fprintf(stderr, "Meridian 映点主限视图失败: %s\n",
                         meridian_antiscion_view.error().c_str());
        } else {
            western_result->meridian_antiscion_directions =
                std::move(*meridian_antiscion_view);
        }
        const auto topocentric_antiscion_view =
            qizheng::app::make_western_topocentric_antiscion_directions_view_model(
                western_result->chart,
                qizheng::western::primary_direction_options_for_time_key(
                    options.primary_direction_time_key));
        if (!topocentric_antiscion_view) {
            std::fprintf(stderr, "Topocentric 映点主限视图失败: %s\n",
                         topocentric_antiscion_view.error().c_str());
        } else {
            western_result->topocentric_antiscion_directions =
                std::move(*topocentric_antiscion_view);
        }
        const auto koch_antiscion_view =
            qizheng::app::make_western_koch_antiscion_directions_view_model(
                western_result->chart,
                qizheng::western::primary_direction_options_for_time_key(
                    options.primary_direction_time_key));
        if (!koch_antiscion_view) {
            std::fprintf(stderr, "Koch 映点主限视图失败: %s\n",
                         koch_antiscion_view.error().c_str());
        } else {
            western_result->koch_antiscion_directions =
                std::move(*koch_antiscion_view);
        }
        const auto meridian_midpoint_view =
            qizheng::app::make_western_meridian_midpoint_directions_view_model(
                western_result->chart,
                qizheng::western::primary_direction_options_for_time_key(
                    options.primary_direction_time_key));
        if (!meridian_midpoint_view) {
            std::fprintf(stderr, "Meridian 中点主限视图失败: %s\n",
                         meridian_midpoint_view.error().c_str());
        } else {
            western_result->meridian_midpoint_directions =
                std::move(*meridian_midpoint_view);
        }
        const auto topocentric_midpoint_view =
            qizheng::app::make_western_topocentric_midpoint_directions_view_model(
                western_result->chart,
                qizheng::western::primary_direction_options_for_time_key(
                    options.primary_direction_time_key));
        if (!topocentric_midpoint_view) {
            std::fprintf(stderr, "Topocentric 中点主限视图失败: %s\n",
                         topocentric_midpoint_view.error().c_str());
        } else {
            western_result->topocentric_midpoint_directions =
                std::move(*topocentric_midpoint_view);
        }
        const auto koch_midpoint_view =
            qizheng::app::make_western_koch_midpoint_directions_view_model(
                western_result->chart,
                qizheng::western::primary_direction_options_for_time_key(
                    options.primary_direction_time_key));
        if (!koch_midpoint_view) {
            std::fprintf(stderr, "Koch 中点主限视图失败: %s\n",
                         koch_midpoint_view.error().c_str());
        } else {
            western_result->koch_midpoint_directions =
                std::move(*koch_midpoint_view);
        }
        const auto meridian_hca_view =
            qizheng::app::make_western_meridian_house_cusp_antiscion_directions_view_model(
                western_result->chart,
                qizheng::western::primary_direction_options_for_time_key(
                    options.primary_direction_time_key));
        if (!meridian_hca_view) {
            std::fprintf(stderr, "Meridian 宫头映点主限视图失败: %s\n",
                         meridian_hca_view.error().c_str());
        } else {
            western_result->meridian_house_cusp_antiscion_directions =
                std::move(*meridian_hca_view);
        }
        const auto topocentric_hca_view =
            qizheng::app::make_western_topocentric_house_cusp_antiscion_directions_view_model(
                western_result->chart,
                qizheng::western::primary_direction_options_for_time_key(
                    options.primary_direction_time_key));
        if (!topocentric_hca_view) {
            std::fprintf(stderr, "Topocentric 宫头映点主限视图失败: %s\n",
                         topocentric_hca_view.error().c_str());
        } else {
            western_result->topocentric_house_cusp_antiscion_directions =
                std::move(*topocentric_hca_view);
        }
        const auto koch_hca_view =
            qizheng::app::make_western_koch_house_cusp_antiscion_directions_view_model(
                western_result->chart,
                qizheng::western::primary_direction_options_for_time_key(
                    options.primary_direction_time_key));
        if (!koch_hca_view) {
            std::fprintf(stderr, "Koch 宫头映点主限视图失败: %s\n",
                         koch_hca_view.error().c_str());
        } else {
            western_result->koch_house_cusp_antiscion_directions =
                std::move(*koch_hca_view);
        }
        const auto meridian_em_view =
            qizheng::app::make_western_meridian_extended_midpoint_directions_view_model(
                western_result->chart,
                qizheng::western::primary_direction_options_for_time_key(
                    options.primary_direction_time_key));
        if (!meridian_em_view) {
            std::fprintf(stderr, "Meridian 扩展中点主限视图失败: %s\n",
                         meridian_em_view.error().c_str());
        } else {
            western_result->meridian_extended_midpoint_directions =
                std::move(*meridian_em_view);
        }
        const auto topocentric_em_view =
            qizheng::app::make_western_topocentric_extended_midpoint_directions_view_model(
                western_result->chart,
                qizheng::western::primary_direction_options_for_time_key(
                    options.primary_direction_time_key));
        if (!topocentric_em_view) {
            std::fprintf(stderr, "Topocentric 扩展中点主限视图失败: %s\n",
                         topocentric_em_view.error().c_str());
        } else {
            western_result->topocentric_extended_midpoint_directions =
                std::move(*topocentric_em_view);
        }
        const auto koch_em_view =
            qizheng::app::make_western_koch_extended_midpoint_directions_view_model(
                western_result->chart,
                qizheng::western::primary_direction_options_for_time_key(
                    options.primary_direction_time_key));
        if (!koch_em_view) {
            std::fprintf(stderr, "Koch 扩展中点主限视图失败: %s\n",
                         koch_em_view.error().c_str());
        } else {
            western_result->koch_extended_midpoint_directions =
                std::move(*koch_em_view);
        }
        const auto meridian_lp_view =
            qizheng::app::make_western_meridian_lunar_point_directions_view_model(
                *ephemeris, western_result->chart,
                qizheng::western::primary_direction_options_for_time_key(
                    options.primary_direction_time_key));
        if (!meridian_lp_view) {
            std::fprintf(stderr, "Meridian 月球虚点主限视图失败: %s\n",
                         meridian_lp_view.error().c_str());
        } else {
            western_result->meridian_lunar_point_directions =
                std::move(*meridian_lp_view);
        }
        const auto topocentric_lp_view =
            qizheng::app::make_western_topocentric_lunar_point_directions_view_model(
                *ephemeris, western_result->chart,
                qizheng::western::primary_direction_options_for_time_key(
                    options.primary_direction_time_key));
        if (!topocentric_lp_view) {
            std::fprintf(stderr, "Topocentric 月球虚点主限视图失败: %s\n",
                         topocentric_lp_view.error().c_str());
        } else {
            western_result->topocentric_lunar_point_directions =
                std::move(*topocentric_lp_view);
        }
        const auto koch_lp_view =
            qizheng::app::make_western_koch_lunar_point_directions_view_model(
                *ephemeris, western_result->chart,
                qizheng::western::primary_direction_options_for_time_key(
                    options.primary_direction_time_key));
        if (!koch_lp_view) {
            std::fprintf(stderr, "Koch 月球虚点主限视图失败: %s\n",
                         koch_lp_view.error().c_str());
        } else {
            western_result->koch_lunar_point_directions =
                std::move(*koch_lp_view);
        }
        const auto aspect_patterns =
            qizheng::app::
                make_western_aspect_pattern_view_model(
                    western_result->chart);
        if (!aspect_patterns) {
            std::fprintf(stderr, "相位格局视图失败: %s\n",
                         aspect_patterns.error().c_str());
        } else {
            western_result->aspect_patterns =
                std::move(*aspect_patterns);
        }
        const auto house_cusp_aspect_patterns =
            qizheng::app::
                make_western_house_cusp_aspect_pattern_view_model(
                    western_result->chart);
        if (!house_cusp_aspect_patterns) {
            std::fprintf(
                stderr,
                "宫头参与相位格局视图失败: %s\n",
                house_cusp_aspect_patterns.error().c_str());
        } else {
            western_result->house_cusp_aspect_patterns =
                std::move(*house_cusp_aspect_patterns);
        }
        const auto hermetic_lot_aspect_patterns =
            qizheng::app::
                make_western_hermetic_lot_aspect_pattern_view_model(
                    western_result->chart);
        if (!hermetic_lot_aspect_patterns) {
            std::fprintf(
                stderr,
                "赫尔墨斯点参与相位格局视图失败: %s\n",
                hermetic_lot_aspect_patterns.error().c_str());
        } else {
            western_result->hermetic_lot_aspect_patterns =
                std::move(*hermetic_lot_aspect_patterns);
        }
        const auto auxiliary_point_aspect_patterns =
            qizheng::app::
                make_western_auxiliary_point_aspect_pattern_view_model(
                    western_result->chart);
        if (!auxiliary_point_aspect_patterns) {
            std::fprintf(
                stderr,
                "辅助点参与相位格局视图失败: %s\n",
                auxiliary_point_aspect_patterns.error().c_str());
        } else {
            western_result->auxiliary_point_aspect_patterns =
                std::move(*auxiliary_point_aspect_patterns);
        }
        const auto acg =
            qizheng::app::make_western_acg_view_model(
                western_result->chart,
                {western_result->chart.request.location});
        if (!acg) {
            std::fprintf(stderr, "ACG 视图失败: %s\n",
                         acg.error().c_str());
        } else {
            western_result->acg = std::move(*acg);
        }
        const auto gauquelin =
            qizheng::app::make_western_gauquelin_view_model(
                western_result->chart);
        if (!gauquelin) {
            std::fprintf(stderr, "高奎林视图失败: %s\n",
                         gauquelin.error().c_str());
        } else {
            western_result->gauquelin =
                std::move(*gauquelin);
        }
        const auto lunar_points =
            qizheng::app::make_western_lunar_point_view_model(
                *ephemeris, western_result->chart);
        if (!lunar_points) {
            std::fprintf(stderr, "交点与莉莉丝视图失败: %s\n",
                         lunar_points.error().c_str());
        } else {
            western_result->lunar_points =
                std::move(*lunar_points);
        }
        const auto auxiliary_points =
            qizheng::app::
                make_western_auxiliary_point_view_model(
                    western_result->chart);
        if (!auxiliary_points) {
            std::fprintf(stderr, "辅助点视图失败: %s\n",
                         auxiliary_points.error().c_str());
        } else {
            western_result->auxiliary_points =
                std::move(*auxiliary_points);
        }
        const auto hermetic_lots =
            qizheng::app::
                make_western_hermetic_lot_view_model(
                    western_result->chart);
        if (!hermetic_lots) {
            std::fprintf(
                stderr, "赫尔墨斯点视图失败: %s\n",
                hermetic_lots.error().c_str());
        } else {
            western_result->hermetic_lots =
                std::move(*hermetic_lots);
        }
        qizheng::western::CustomLotFormula fortune_formula;
        fortune_formula.first.point =
            qizheng::western::ChartPoint::Ascendant;
        fortune_formula.second.point =
            qizheng::western::ChartPoint::Moon;
        fortune_formula.third.point =
            qizheng::western::ChartPoint::Sun;
        const auto custom_lot =
            qizheng::app::
                make_western_custom_lot_view_model(
                    western_result->chart, fortune_formula);
        if (!custom_lot) {
            std::fprintf(
                stderr, "自定义阿拉伯点视图失败: %s\n",
                custom_lot.error().c_str());
        } else {
            western_result->custom_lot =
                std::move(*custom_lot);
        }
        const auto traditional_lots_view =
            qizheng::app::make_western_traditional_lots_view_model(
                western_result->chart);
        if (!traditional_lots_view) {
            std::fprintf(stderr, "传统阿拉伯点视图失败: %s\n",
                         traditional_lots_view.error().c_str());
        } else {
            western_result->traditional_lots =
                std::move(*traditional_lots_view);
        }
        const auto receptions =
            qizheng::app::make_western_reception_view_model(
                western_result->chart);
        if (!receptions) {
            std::fprintf(stderr, "接纳视图失败: %s\n",
                         receptions.error().c_str());
        } else {
            western_result->receptions =
                std::move(*receptions);
        }
        const auto solar_proximity =
            qizheng::app::
                make_western_solar_proximity_view_model(
                    western_result->chart);
        if (!solar_proximity) {
            std::fprintf(stderr,
                         "太阳附近状态视图失败: %s\n",
                         solar_proximity.error().c_str());
        } else {
            western_result->solar_proximity =
                std::move(*solar_proximity);
        }
        const auto void_of_course =
            qizheng::app::
                make_western_void_of_course_view_model(
                    western_result->chart);
        if (!void_of_course) {
            std::fprintf(stderr,
                         "月空亡视图失败: %s\n",
                         void_of_course.error().c_str());
        } else {
            western_result->void_of_course =
                std::move(*void_of_course);
        }
        const auto house_almutens =
            qizheng::app::
                make_western_house_almuten_view_model(
                    western_result->chart);
        if (!house_almutens) {
            std::fprintf(stderr,
                         "宫神星视图失败: %s\n",
                         house_almutens.error().c_str());
        } else {
            western_result->house_almutens =
                std::move(*house_almutens);
        }
        const auto degree_almutens =
            qizheng::app::
                make_western_degree_almuten_view_model(
                    western_result->chart);
        if (!degree_almutens) {
            std::fprintf(
                stderr,
                "度数宫神星视图失败: %s\n",
                degree_almutens.error().c_str());
        } else {
            western_result->degree_almutens =
                std::move(*degree_almutens);
        }
        const auto planetary_joys =
            qizheng::app::
                make_western_planetary_joy_view_model(
                    western_result->chart);
        if (!planetary_joys) {
            std::fprintf(stderr,
                         "喜乐宫视图失败: %s\n",
                         planetary_joys.error().c_str());
        } else {
            western_result->planetary_joys =
                std::move(*planetary_joys);
        }
        const auto dignity_scores =
            qizheng::app::
                make_western_dignity_score_view_model(
                    western_result->chart);
        if (!dignity_scores) {
            std::fprintf(stderr,
                         "尊贵评分视图失败: %s\n",
                         dignity_scores.error().c_str());
        } else {
            western_result->dignity_scores =
                std::move(*dignity_scores);
        }
        const auto dispositors =
            qizheng::app::
                make_western_dispositor_view_model(
                    western_result->chart);
        if (!dispositors) {
            std::fprintf(stderr,
                         "定位星链视图失败: %s\n",
                         dispositors.error().c_str());
        } else {
            western_result->dispositors =
                std::move(*dispositors);
        }
        const auto light_transfer =
            qizheng::app::
                make_western_light_transfer_view_model(
                    western_result->chart);
        if (!light_transfer) {
            std::fprintf(stderr,
                         "光线传递视图失败: %s\n",
                         light_transfer.error().c_str());
        } else {
            western_result->light_transfer =
                std::move(*light_transfer);
        }
        const auto hayz =
            qizheng::app::make_western_hayz_view_model(
                western_result->chart);
        if (!hayz) {
            std::fprintf(stderr, "宗派半球视图失败: %s\n",
                         hayz.error().c_str());
        } else {
            western_result->hayz = std::move(*hayz);
        }
        const auto planetary_phases =
            qizheng::app::
                make_western_planetary_phase_view_model(
                    western_result->chart);
        if (!planetary_phases) {
            std::fprintf(stderr,
                         "行星黄经相位视图失败: %s\n",
                         planetary_phases.error().c_str());
        } else {
            western_result->planetary_phases =
                std::move(*planetary_phases);
        }
        const auto accidental_dignities =
            qizheng::app::
                make_western_accidental_dignity_view_model(
                    western_result->chart);
        if (!accidental_dignities) {
            std::fprintf(stderr,
                         "偶然尊贵视图失败: %s\n",
                         accidental_dignities.error().c_str());
        } else {
            western_result->accidental_dignities =
                std::move(*accidental_dignities);
        }
        const auto ephemeris_accidental_dignities =
            qizheng::app::
                make_western_ephemeris_accidental_dignity_view_model(
                    *ephemeris, western_result->chart);
        if (!ephemeris_accidental_dignities) {
            std::fprintf(
                stderr,
                "星历层偶然尊贵视图失败: %s\n",
                ephemeris_accidental_dignities
                    .error().c_str());
        } else {
            western_result->
                ephemeris_accidental_dignities =
                    std::move(
                        *ephemeris_accidental_dignities);
        }
        const auto dignity_totals =
            qizheng::app::
                make_western_dignity_total_view_model(
                    western_result->chart);
        if (!dignity_totals) {
            std::fprintf(stderr,
                         "尊贵合计视图失败: %s\n",
                         dignity_totals.error().c_str());
        } else {
            western_result->dignity_totals =
                std::move(*dignity_totals);
        }
        const auto ephemeris_dignity_totals =
            qizheng::app::
                make_western_ephemeris_dignity_total_view_model(
                    *ephemeris, western_result->chart);
        if (!ephemeris_dignity_totals) {
            std::fprintf(
                stderr,
                "星历层尊贵合计视图失败: %s\n",
                ephemeris_dignity_totals
                    .error().c_str());
        } else {
            western_result->ephemeris_dignity_totals =
                std::move(*ephemeris_dignity_totals);
        }
        const auto besiegements =
            qizheng::app::
                make_western_besiegement_view_model(
                    western_result->chart);
        if (!besiegements) {
            std::fprintf(stderr,
                         "夹宫视图失败: %s\n",
                         besiegements.error().c_str());
        } else {
            western_result->besiegements =
                std::move(*besiegements);
        }
        const auto ray_besiegements =
            qizheng::app::
                make_western_ray_besiegement_view_model(
                    western_result->chart);
        if (!ray_besiegements) {
            std::fprintf(stderr,
                         "光线围攻视图失败: %s\n",
                         ray_besiegements.error().c_str());
        } else {
            western_result->ray_besiegements =
                std::move(*ray_besiegements);
        }
        const auto al_biruni_besiegements =
            qizheng::app::
                make_western_al_biruni_besiegement_view_model(
                    western_result->chart);
        if (!al_biruni_besiegements) {
            std::fprintf(stderr,
                         "al-Biruni 围合视图失败: %s\n",
                         al_biruni_besiegements
                             .error().c_str());
        } else {
            western_result->al_biruni_besiegements =
                std::move(*al_biruni_besiegements);
        }
        const auto al_biruni_ray_besiegements =
            qizheng::app::
                make_western_al_biruni_ray_besiegement_view_model(
                    western_result->chart);
        if (!al_biruni_ray_besiegements) {
            std::fprintf(
                stderr,
                "al-Biruni 光线围困视图失败: %s\n",
                al_biruni_ray_besiegements
                    .error().c_str());
        } else {
            western_result->al_biruni_ray_besiegements =
                std::move(*al_biruni_ray_besiegements);
        }
        const auto enclosure_interventions =
            qizheng::app::
                make_western_enclosure_intervention_view_model(
                    western_result->chart);
        if (!enclosure_interventions) {
            std::fprintf(
                stderr,
                "围困干预视图失败: %s\n",
                enclosure_interventions
                    .error().c_str());
        } else {
            western_result->enclosure_interventions =
                std::move(*enclosure_interventions);
        }
        const auto containments =
            qizheng::app::
                make_western_containment_view_model(
                    western_result->chart);
        if (!containments) {
            std::fprintf(stderr,
                         "遏制视图失败: %s\n",
                         containments.error().c_str());
        } else {
            western_result->containments =
                std::move(*containments);
        }
        const auto unmitigated_besiegements =
            qizheng::app::
                make_western_unmitigated_besiegement_view_model(
                    western_result->chart);
        if (!unmitigated_besiegements) {
            std::fprintf(
                stderr,
                "围攻虐待视图失败: %s\n",
                unmitigated_besiegements
                    .error().c_str());
        } else {
            western_result->unmitigated_besiegements =
                std::move(*unmitigated_besiegements);
        }
        const auto antiscion_positions =
            qizheng::app::
                make_western_antiscion_position_view_model(
                    western_result->chart);
        if (!antiscion_positions) {
            std::fprintf(
                stderr,
                "映点位置视图失败: %s\n",
                antiscion_positions.error().c_str());
        } else {
            western_result->antiscion_positions =
                std::move(*antiscion_positions);
        }
        const auto antiscion_contacts =
            qizheng::app::
                make_western_antiscion_contact_view_model(
                    western_result->chart);
        if (!antiscion_contacts) {
            std::fprintf(
                stderr,
                "映点接触视图失败: %s\n",
                antiscion_contacts.error().c_str());
        } else {
            western_result->antiscion_contacts =
                std::move(*antiscion_contacts);
        }
        const auto declination_positions =
            qizheng::app::
                make_western_declination_position_view_model(
                    western_result->chart);
        if (!declination_positions) {
            std::fprintf(
                stderr,
                "赤纬位置视图失败: %s\n",
                declination_positions.error().c_str());
        } else {
            western_result->declination_positions =
                std::move(*declination_positions);
        }
        const auto declination_aspects =
            qizheng::app::
                make_western_declination_aspect_view_model(
                    western_result->chart);
        if (!declination_aspects) {
            std::fprintf(
                stderr,
                "赤纬相位视图失败: %s\n",
                declination_aspects.error().c_str());
        } else {
            western_result->declination_aspects =
                std::move(*declination_aspects);
        }
        const auto house_cusp_antiscia =
            qizheng::app::
                make_western_house_cusp_antiscion_view_model(
                    western_result->chart);
        if (!house_cusp_antiscia) {
            std::fprintf(
                stderr,
                "宫头映点视图失败: %s\n",
                house_cusp_antiscia.error().c_str());
        } else {
            western_result->house_cusp_antiscia =
                std::move(*house_cusp_antiscia);
        }
        const auto house_cusp_declinations =
            qizheng::app::
                make_western_house_cusp_declination_view_model(
                    western_result->chart);
        if (!house_cusp_declinations) {
            std::fprintf(
                stderr,
                "宫头赤纬视图失败: %s\n",
                house_cusp_declinations
                    .error().c_str());
        } else {
            western_result->house_cusp_declinations =
                std::move(*house_cusp_declinations);
        }
        const auto house_cusp_declination_aspects =
            qizheng::app::
                make_western_house_cusp_declination_aspect_view_model(
                    western_result->chart);
        if (!house_cusp_declination_aspects) {
            std::fprintf(
                stderr,
                "宫头赤纬相位视图失败: %s\n",
                house_cusp_declination_aspects
                    .error().c_str());
        } else {
            western_result->
                house_cusp_declination_aspects =
                    std::move(
                        *house_cusp_declination_aspects);
        }
        const auto antiscion_aspects =
            qizheng::app::
                make_western_antiscion_aspect_view_model(
                    western_result->chart);
        if (!antiscion_aspects) {
            std::fprintf(
                stderr,
                "映点相位视图失败: %s\n",
                antiscion_aspects.error().c_str());
        } else {
            western_result->antiscion_aspects =
                std::move(*antiscion_aspects);
        }
        const auto house_cusp_antiscion_aspects =
            qizheng::app::
                make_western_house_cusp_antiscion_aspect_view_model(
                    western_result->chart);
        if (!house_cusp_antiscion_aspects) {
            std::fprintf(
                stderr,
                "宫头映点相位视图失败: %s\n",
                house_cusp_antiscion_aspects
                    .error().c_str());
        } else {
            western_result->
                house_cusp_antiscion_aspects =
                    std::move(
                        *house_cusp_antiscion_aspects);
        }
        const auto special_degrees =
            qizheng::app::
                make_western_special_degree_view_model(
                    western_result->chart);
        if (!special_degrees) {
            std::fprintf(
                stderr,
                "特殊度数视图失败: %s\n",
                special_degrees.error().c_str());
        } else {
            western_result->special_degrees =
                std::move(*special_degrees);
        }
        const auto medieval_profection_angle_aspects =
            qizheng::app::
                make_western_medieval_profection_angle_aspect_view_model(
                    western_result->chart);
        if (!medieval_profection_angle_aspects) {
            std::fprintf(
                stderr,
                "小限角点相位视图失败: %s\n",
                medieval_profection_angle_aspects
                    .error().c_str());
        } else {
            western_result->
                medieval_profection_angle_aspects =
                    std::move(
                        *medieval_profection_angle_aspects);
        }
        const auto medieval_profection_aspects =
            qizheng::app::
                make_western_medieval_profection_aspect_view_model(
                    western_result->chart);
        if (!medieval_profection_aspects) {
            std::fprintf(
                stderr,
                "小限行星相位视图失败: %s\n",
                medieval_profection_aspects
                    .error().c_str());
        } else {
            western_result->medieval_profection_aspects =
                std::move(*medieval_profection_aspects);
        }
        const auto medieval_profection_lot_aspects =
            qizheng::app::
                make_western_medieval_profection_lot_aspect_view_model(
                    western_result->chart);
        if (!medieval_profection_lot_aspects) {
            std::fprintf(
                stderr,
                "小限福点相位视图失败: %s\n",
                medieval_profection_lot_aspects
                    .error().c_str());
        } else {
            western_result->
                medieval_profection_lot_aspects =
                    std::move(
                        *medieval_profection_lot_aspects);
        }
        const auto medieval_profection_hermetic_lot_aspects =
            qizheng::app::
                make_western_medieval_profection_hermetic_lot_aspect_view_model(
                    western_result->chart);
        if (!medieval_profection_hermetic_lot_aspects) {
            std::fprintf(
                stderr,
                "小限赫尔墨斯点相位视图失败: %s\n",
                medieval_profection_hermetic_lot_aspects
                    .error().c_str());
        } else {
            western_result->
                medieval_profection_hermetic_lot_aspects =
                    std::move(
                        *medieval_profection_hermetic_lot_aspects);
        }
        const auto draconic_chart =
            qizheng::app::
                make_western_draconic_chart_view_model(
                    *ephemeris, western_result->chart);
        if (!draconic_chart) {
            std::fprintf(
                stderr,
                "龙首盘视图失败: %s\n",
                draconic_chart.error().c_str());
        } else {
            western_result->draconic_chart =
                std::move(*draconic_chart);
        }
        auto sidereal_chart =
            qizheng::app::make_western_sidereal_chart_view_model(
                western_result->chart,
                options.ayanamsa_system,
                options.ayanamsa_kind);
        if (!sidereal_chart) {
            std::fprintf(stderr, "恒星黄道视图失败: %s\n",
                         sidereal_chart.error().c_str());
        } else {
            western_result->sidereal_chart =
                std::move(*sidereal_chart);
        }
        const auto spica_sidereal_chart =
            qizheng::app::
                make_western_spica_sidereal_chart_view_model(
                    *ephemeris, western_result->chart);
        if (!spica_sidereal_chart) {
            std::fprintf(
                stderr, "Spica 恒星黄道视图失败: %s\n",
                spica_sidereal_chart.error().c_str());
        } else {
            western_result->spica_sidereal_chart =
                std::move(*spica_sidereal_chart);
        }
        if (options.star_defined_ayanamsa) {
            const auto star_defined_sidereal_chart =
                qizheng::app::
                    make_western_star_defined_sidereal_chart_view_model(
                        *ephemeris,
                        western_result->chart,
                        options.star_defined_ayanamsa->star,
                        options.star_defined_ayanamsa
                            ->longitude_deg);
            if (!star_defined_sidereal_chart) {
                std::fprintf(
                    stderr,
                    "通用恒星定义视图失败: %s\n",
                    star_defined_sidereal_chart.error()
                        .c_str());
            } else {
                western_result
                    ->star_defined_sidereal_chart =
                    std::move(
                        *star_defined_sidereal_chart);
            }
        }
        if (options.dynamic_ayanamsa) {
            const auto named_dynamic_sidereal_chart =
                qizheng::app::
                    make_western_named_dynamic_sidereal_chart_view_model(
                        *ephemeris,
                        western_result->chart,
                        *options.dynamic_ayanamsa);
            if (!named_dynamic_sidereal_chart) {
                std::fprintf(
                    stderr,
                    "命名动态 ayanamsa 视图失败: %s\n",
                    named_dynamic_sidereal_chart
                        .error()
                        .c_str());
            } else {
                western_result
                    ->named_dynamic_sidereal_chart =
                    std::move(
                        *named_dynamic_sidereal_chart);
            }
        }
        if (options.ayanamsa_anchor) {
            const auto anchored_sidereal_chart =
                qizheng::app::
                    make_western_anchored_sidereal_chart_view_model(
                        western_result->chart,
                        *options.ayanamsa_anchor,
                        options.ayanamsa_kind);
            if (!anchored_sidereal_chart) {
                std::fprintf(
                    stderr,
                    "自定义锚点恒星黄道视图失败: %s\n",
                    anchored_sidereal_chart.error()
                        .c_str());
            } else {
                western_result->anchored_sidereal_chart =
                    std::move(*anchored_sidereal_chart);
            }
        }
        const auto harmonic_chart =
            qizheng::app::
                make_western_harmonic_chart_view_model(
                    western_result->chart, 5);
        if (!harmonic_chart) {
            std::fprintf(
                stderr,
                "泛音盘视图失败: %s\n",
                harmonic_chart.error().c_str());
        } else {
            western_result->harmonic_chart =
                std::move(*harmonic_chart);
        }
        const auto midpoint_table =
            qizheng::app::make_western_midpoint_view_model(
                western_result->chart);
        if (!midpoint_table) {
            std::fprintf(
                stderr,
                "中点表视图失败: %s\n",
                midpoint_table.error().c_str());
        } else {
            western_result->midpoints =
                std::move(*midpoint_table);
        }
        const auto midpoint_aspect_view =
            qizheng::app::
                make_western_midpoint_aspect_view_model(
                    western_result->chart);
        if (!midpoint_aspect_view) {
            std::fprintf(
                stderr,
                "中点相位视图失败: %s\n",
                midpoint_aspect_view.error().c_str());
        } else {
            western_result->midpoint_aspects =
                std::move(*midpoint_aspect_view);
        }
        const auto extended_midpoint_view =
            qizheng::app::
                make_western_extended_midpoint_view_model(
                    western_result->chart);
        if (!extended_midpoint_view) {
            std::fprintf(
                stderr,
                "扩展中点表视图失败: %s\n",
                extended_midpoint_view.error().c_str());
        } else {
            western_result->extended_midpoints =
                std::move(*extended_midpoint_view);
        }
        const auto extended_midpoint_aspect_view =
            qizheng::app::
                make_western_extended_midpoint_aspect_view_model(
                    western_result->chart);
        if (!extended_midpoint_aspect_view) {
            std::fprintf(
                stderr,
                "扩展中点相位视图失败: %s\n",
                extended_midpoint_aspect_view
                    .error().c_str());
        } else {
            western_result->extended_midpoint_aspects =
                std::move(
                    *extended_midpoint_aspect_view);
        }
        const auto midpoint_to_midpoint_view =
            qizheng::app::
                make_western_midpoint_to_midpoint_aspect_view_model(
                    western_result->chart);
        if (!midpoint_to_midpoint_view) {
            std::fprintf(
                stderr,
                "中点与中点相位视图失败: %s\n",
                midpoint_to_midpoint_view
                    .error().c_str());
        } else {
            western_result->midpoint_to_midpoint_aspects =
                std::move(*midpoint_to_midpoint_view);
        }
        const auto extended_midpoint_to_midpoint_view =
            qizheng::app::
                make_western_extended_midpoint_to_midpoint_aspect_view_model(
                    western_result->chart);
        if (!extended_midpoint_to_midpoint_view) {
            std::fprintf(
                stderr,
                "扩展中点与中点相位视图失败: %s\n",
                extended_midpoint_to_midpoint_view
                    .error().c_str());
        } else {
            western_result->extended_midpoint_to_midpoint_aspects =
                std::move(
                    *extended_midpoint_to_midpoint_view);
        }
        const auto dial90_view =
            qizheng::app::make_western_dial90_view_model(
                western_result->chart);
        if (!dial90_view) {
            std::fprintf(
                stderr,
                "90°盘视图失败: %s\n",
                dial90_view.error().c_str());
        } else {
            western_result->dial90 =
                std::move(*dial90_view);
        }
        const auto folded_dial_view =
            qizheng::app::
                make_western_folded_dial_view_model(
                    western_result->chart);
        if (!folded_dial_view) {
            std::fprintf(
                stderr,
                "45°折叠盘视图失败: %s\n",
                folded_dial_view.error().c_str());
        } else {
            western_result->folded_dial =
                std::move(*folded_dial_view);
        }
        const auto extended_dial90_view =
            qizheng::app::
                make_western_extended_dial90_view_model(
                    western_result->chart);
        if (!extended_dial90_view) {
            std::fprintf(
                stderr,
                "扩展 90°盘视图失败: %s\n",
                extended_dial90_view.error().c_str());
        } else {
            western_result->extended_dial90 =
                std::move(*extended_dial90_view);
        }
        const auto extended_folded_dial_view =
            qizheng::app::
                make_western_extended_folded_dial_view_model(
                    western_result->chart);
        if (!extended_folded_dial_view) {
            std::fprintf(
                stderr,
                "扩展折叠盘视图失败: %s\n",
                extended_folded_dial_view
                    .error().c_str());
        } else {
            western_result->extended_folded_dial =
                std::move(
                    *extended_folded_dial_view);
        }
        const auto fixed_stars =
            qizheng::app::make_western_fixed_star_view_model(
                *ephemeris, western_result->chart);
        if (!fixed_stars) {
            std::fprintf(stderr, "固定恒星视图失败: %s\n",
                         fixed_stars.error().c_str());
        } else {
            western_result->fixed_stars =
                std::move(*fixed_stars);
        }
        const auto fixed_star_aspects =
            qizheng::app::
                make_western_fixed_star_aspect_view_model(
                    *ephemeris, western_result->chart);
        if (!fixed_star_aspects) {
            std::fprintf(stderr,
                         "固定恒星相位视图失败: %s\n",
                         fixed_star_aspects.error().c_str());
        } else {
            western_result->fixed_star_aspects =
                std::move(*fixed_star_aspects);
        }
        auto fixed_star_declination_aspects =
            qizheng::app::
                make_western_fixed_star_declination_aspect_view_model(
                    *ephemeris, western_result->chart);
        if (!fixed_star_declination_aspects) {
            std::fprintf(
                stderr,
                "固定恒星赤纬相位视图失败: %s\n",
                fixed_star_declination_aspects.error().c_str());
        } else {
            western_result->fixed_star_declination_aspects =
                std::move(*fixed_star_declination_aspects);
        }
        auto fixed_star_latitude_aspects =
            qizheng::app::
                make_western_fixed_star_latitude_aspect_view_model(
                    *ephemeris, western_result->chart);
        if (!fixed_star_latitude_aspects) {
            std::fprintf(
                stderr,
                "固定恒星黄纬相位视图失败: %s\n",
                fixed_star_latitude_aspects.error().c_str());
        } else {
            western_result->fixed_star_latitude_aspects =
                std::move(*fixed_star_latitude_aspects);
        }
        auto fixed_star_pair_declination_aspects =
            qizheng::app::
                make_western_fixed_star_pair_declination_aspect_view_model(
                    *ephemeris, western_result->chart.request.jd_tdb);
        if (!fixed_star_pair_declination_aspects) {
            std::fprintf(
                stderr,
                "固定恒星之间赤纬相位视图失败: %s\n",
                fixed_star_pair_declination_aspects
                    .error().c_str());
        } else {
            western_result->fixed_star_pair_declination_aspects =
                std::move(*fixed_star_pair_declination_aspects);
        }
        auto fixed_star_pair_latitude_aspects =
            qizheng::app::
                make_western_fixed_star_pair_latitude_aspect_view_model(
                    *ephemeris, western_result->chart.request.jd_tdb);
        if (!fixed_star_pair_latitude_aspects) {
            std::fprintf(
                stderr,
                "固定恒星之间黄纬相位视图失败: %s\n",
                fixed_star_pair_latitude_aspects
                    .error().c_str());
        } else {
            western_result->fixed_star_pair_latitude_aspects =
                std::move(*fixed_star_pair_latitude_aspects);
        }
        const auto fixed_star_phased_aspects =
            qizheng::app::
                make_western_fixed_star_phased_aspect_view_model(
                    *ephemeris, western_result->chart);
        if (!fixed_star_phased_aspects) {
            std::fprintf(
                stderr,
                "固定恒星入相出相视图失败: %s\n",
                fixed_star_phased_aspects.error().c_str());
        } else {
            western_result->fixed_star_phased_aspects =
                std::move(*fixed_star_phased_aspects);
        }
        const auto fixed_star_angle_directions =
            qizheng::app::
                make_western_fixed_star_angle_directions_view_model(
                    *ephemeris, western_result->chart);
        if (!fixed_star_angle_directions) {
            std::fprintf(
                stderr,
                "固定恒星四角主限视图失败: %s\n",
                fixed_star_angle_directions.error().c_str());
        } else {
            western_result->fixed_star_angle_directions =
                std::move(*fixed_star_angle_directions);
        }
        const auto fixed_star_pair_directions =
            qizheng::app::
                make_western_fixed_star_pair_directions_view_model(
                    *ephemeris, western_result->chart);
        if (!fixed_star_pair_directions) {
            std::fprintf(
                stderr,
                "固定恒星之间主限视图失败: %s\n",
                fixed_star_pair_directions.error().c_str());
        } else {
            western_result->fixed_star_pair_directions =
                std::move(*fixed_star_pair_directions);
        }
        const auto fixed_star_cusp_directions =
            qizheng::app::
                make_western_fixed_star_cusp_directions_view_model(
                    *ephemeris, western_result->chart);
        if (!fixed_star_cusp_directions) {
            std::fprintf(
                stderr,
                "固定恒星宫头主限视图失败: %s\n",
                fixed_star_cusp_directions.error().c_str());
        } else {
            western_result->fixed_star_cusp_directions =
                std::move(*fixed_star_cusp_directions);
        }
        const auto fixed_star_lot_directions =
            qizheng::app::
                make_western_fixed_star_lot_directions_view_model(
                    *ephemeris, western_result->chart);
        if (!fixed_star_lot_directions) {
            std::fprintf(
                stderr,
                "固定恒星七点主限视图失败: %s\n",
                fixed_star_lot_directions.error().c_str());
        } else {
            western_result->fixed_star_lot_directions =
                std::move(*fixed_star_lot_directions);
        }
        const auto fixed_star_auxiliary_point_directions =
            qizheng::app::
                make_western_fixed_star_auxiliary_point_directions_view_model(
                    *ephemeris, western_result->chart);
        if (!fixed_star_auxiliary_point_directions) {
            std::fprintf(
                stderr,
                "固定恒星辅助点主限视图失败: %s\n",
                fixed_star_auxiliary_point_directions
                    .error().c_str());
        } else {
            western_result->fixed_star_auxiliary_point_directions =
                std::move(*fixed_star_auxiliary_point_directions);
        }
        const auto fixed_star_midpoint_directions =
            qizheng::app::
                make_western_fixed_star_midpoint_directions_view_model(
                    *ephemeris, western_result->chart);
        if (!fixed_star_midpoint_directions) {
            std::fprintf(
                stderr,
                "固定恒星中点主限视图失败: %s\n",
                fixed_star_midpoint_directions.error().c_str());
        } else {
            western_result->fixed_star_midpoint_directions =
                std::move(*fixed_star_midpoint_directions);
        }
        const auto fixed_star_antiscion_directions =
            qizheng::app::
                make_western_fixed_star_antiscion_directions_view_model(
                    *ephemeris, western_result->chart);
        if (!fixed_star_antiscion_directions) {
            std::fprintf(
                stderr,
                "固定恒星映点主限视图失败: %s\n",
                fixed_star_antiscion_directions.error().c_str());
        } else {
            western_result->fixed_star_antiscion_directions =
                std::move(*fixed_star_antiscion_directions);
        }
        const auto fixed_star_house_cusp_antiscion_directions =
            qizheng::app::
                make_western_fixed_star_house_cusp_antiscion_directions_view_model(
                    *ephemeris, western_result->chart);
        if (!fixed_star_house_cusp_antiscion_directions) {
            std::fprintf(
                stderr,
                "固定恒星宫头映点主限视图失败: %s\n",
                fixed_star_house_cusp_antiscion_directions
                    .error().c_str());
        } else {
            western_result
                ->fixed_star_house_cusp_antiscion_directions =
                std::move(
                    *fixed_star_house_cusp_antiscion_directions);
        }
        const auto fixed_star_lunar_point_directions =
            qizheng::app::
                make_western_fixed_star_lunar_point_directions_view_model(
                    *ephemeris, western_result->chart,
                    qizheng::western::NodeModel::TrueNode);
        if (!fixed_star_lunar_point_directions) {
            std::fprintf(
                stderr,
                "固定恒星月球虚点主限视图失败: %s\n",
                fixed_star_lunar_point_directions
                    .error().c_str());
        } else {
            western_result
                ->fixed_star_lunar_point_directions =
                std::move(
                    *fixed_star_lunar_point_directions);
        }
        auto phased_aspects =
            qizheng::app::
                make_western_phased_aspect_view_model(
                    western_result->chart);
        if (!phased_aspects) {
            std::fprintf(
                stderr,
                "星体容许度相位视图失败: %s\n",
                phased_aspects.error().c_str());
        } else {
            western_result->phased_aspects =
                std::move(*phased_aspects);
        }
        const auto chart_point_aspect_view =
            qizheng::app::
                make_western_chart_point_aspect_view_model(
                    western_result->chart);
        if (!chart_point_aspect_view) {
            std::fprintf(
                stderr,
                "角度参与相位视图失败: %s\n",
                chart_point_aspect_view.error().c_str());
        } else {
            western_result->chart_point_aspects =
                std::move(*chart_point_aspect_view);
        }
        const auto house_cusp_aspect_view =
            qizheng::app::
                make_western_house_cusp_aspect_view_model(
                    western_result->chart);
        if (!house_cusp_aspect_view) {
            std::fprintf(
                stderr,
                "宫头参与相位视图失败: %s\n",
                house_cusp_aspect_view.error().c_str());
        } else {
            western_result->house_cusp_aspects =
                std::move(*house_cusp_aspect_view);
        }
        const auto lunar_point_aspect_view =
            qizheng::app::
                make_western_lunar_point_aspect_view_model(
                    *ephemeris, western_result->chart,
                    qizheng::western::NodeModel::TrueNode);
        if (!lunar_point_aspect_view) {
            std::fprintf(
                stderr,
                "月球虚点相位视图失败: %s\n",
                lunar_point_aspect_view.error().c_str());
        } else {
            western_result->lunar_point_aspects =
                std::move(*lunar_point_aspect_view);
        }
        const auto hermetic_lot_aspect_view =
            qizheng::app::
                make_western_hermetic_lot_aspect_view_model(
                    western_result->chart);
        if (!hermetic_lot_aspect_view) {
            std::fprintf(
                stderr,
                "赫尔墨斯点相位视图失败: %s\n",
                hermetic_lot_aspect_view.error().c_str());
        } else {
            western_result->hermetic_lot_aspects =
                std::move(*hermetic_lot_aspect_view);
        }
        const auto auxiliary_point_aspect_view =
            qizheng::app::
                make_western_auxiliary_point_aspect_view_model(
                    western_result->chart);
        if (!auxiliary_point_aspect_view) {
            std::fprintf(
                stderr,
                "辅助点相位视图失败: %s\n",
                auxiliary_point_aspect_view.error().c_str());
        } else {
            western_result->auxiliary_point_aspects =
                std::move(*auxiliary_point_aspect_view);
        }
        const auto transit_angle_aspect_view =
            qizheng::app::
                make_western_transit_angle_aspect_view_model(
                    *ephemeris, western_result->chart,
                    qizheng::Body::Sun,
                    western_result->chart.request.jd_tdb,
                    western_result->chart.request.jd_tdb +
                        365.2422);
        if (!transit_angle_aspect_view) {
            std::fprintf(
                stderr,
                "流年角度相位视图失败: %s\n",
                transit_angle_aspect_view.error().c_str());
        } else {
            western_result->transit_angle_aspects =
                std::move(*transit_angle_aspect_view);
        }
        const auto transit_house_cusp_aspect_view =
            qizheng::app::
                make_western_transit_house_cusp_aspect_view_model(
                    *ephemeris, western_result->chart,
                    qizheng::Body::Sun,
                    western_result->chart.request.jd_tdb,
                    western_result->chart.request.jd_tdb +
                        365.2422);
        if (!transit_house_cusp_aspect_view) {
            std::fprintf(
                stderr,
                "流年宫头相位视图失败: %s\n",
                transit_house_cusp_aspect_view.error().c_str());
        } else {
            western_result->transit_house_cusp_aspects =
                std::move(*transit_house_cusp_aspect_view);
        }
        const auto transit_pair_aspect_view =
            qizheng::app::
                make_western_transit_pair_aspect_view_model(
                    *ephemeris, qizheng::Body::Sun,
                    qizheng::Body::Moon,
                    western_result->chart.request.jd_tdb,
                    western_result->chart.request.jd_tdb +
                        365.2422);
        if (!transit_pair_aspect_view) {
            std::fprintf(
                stderr,
                "流年星体间相位视图失败: %s\n",
                transit_pair_aspect_view.error().c_str());
        } else {
            western_result->transit_pair_aspects =
                std::move(*transit_pair_aspect_view);
        }
        const auto house_cusp_phased_view =
            qizheng::app::
                make_western_house_cusp_phased_aspect_view_model(
                    *ephemeris, western_result->chart);
        if (!house_cusp_phased_view) {
            std::fprintf(
                stderr,
                "宫头之间入相出相视图失败: %s\n",
                house_cusp_phased_view.error().c_str());
        } else {
            western_result->house_cusp_phased_aspects =
                std::move(*house_cusp_phased_view);
        }
        auto solar_time =
            qizheng::app::make_western_solar_time_view_model(
                western_result->chart);
        if (!solar_time) {
            std::fprintf(stderr, "太阳时视图失败: %s\n",
                         solar_time.error().c_str());
        } else {
            western_result->solar_time =
                std::move(*solar_time);
        }
        const auto fixed_star_contacts =
            qizheng::app::
                make_western_fixed_star_contact_view_model(
                    *ephemeris, western_result->chart);
        if (!fixed_star_contacts) {
            std::fprintf(
                stderr,
                "固定恒星合相接触视图失败: %s\n",
                fixed_star_contacts.error().c_str());
        } else {
            western_result->fixed_star_contacts =
                std::move(*fixed_star_contacts);
        }
        const auto fixed_star_angle_phased_aspects =
            qizheng::app::
                make_western_fixed_star_angle_phased_aspect_view_model(
                    *ephemeris, western_result->chart);
        if (!fixed_star_angle_phased_aspects) {
            std::fprintf(
                stderr,
                "固定恒星角点入相出相视图失败: %s\n",
                fixed_star_angle_phased_aspects.error().c_str());
        } else {
            western_result->fixed_star_angle_phased_aspects =
                std::move(*fixed_star_angle_phased_aspects);
        }
        const auto fixed_star_pair_phased_aspects =
            qizheng::app::
                make_western_fixed_star_pair_phased_aspect_view_model(
                    *ephemeris,
                    western_result->chart.request.jd_tdb);
        if (!fixed_star_pair_phased_aspects) {
            std::fprintf(
                stderr,
                "固定恒星之间入相出相视图失败: %s\n",
                fixed_star_pair_phased_aspects.error().c_str());
        } else {
            western_result->fixed_star_pair_phased_aspects =
                std::move(*fixed_star_pair_phased_aspects);
        }
        const auto fixed_star_cusp_phased_aspects =
            qizheng::app::
                make_western_fixed_star_cusp_phased_aspect_view_model(
                    *ephemeris, western_result->chart);
        if (!fixed_star_cusp_phased_aspects) {
            std::fprintf(
                stderr,
                "固定恒星宫头入相出相视图失败: %s\n",
                fixed_star_cusp_phased_aspects.error().c_str());
        } else {
            western_result->fixed_star_cusp_phased_aspects =
                std::move(*fixed_star_cusp_phased_aspects);
        }
        const auto fixed_star_rise_set =
            qizheng::app::
                make_western_fixed_star_rise_set_view_model(
                    *ephemeris,
                    western_result->chart.request.jd_tdb -
                        0.5,
                    western_result->chart.request.jd_tdb +
                        0.5,
                    western_result->chart.request.location);
        if (!fixed_star_rise_set) {
            std::fprintf(stderr,
                         "固定恒星升落视图失败: %s\n",
                         fixed_star_rise_set.error().c_str());
        } else {
            western_result->fixed_star_rise_set =
                std::move(*fixed_star_rise_set);
        }
        const auto heliacal_conjunctions =
            qizheng::app::
                make_western_heliacal_conjunction_view_model(
                    *ephemeris,
                    western_result->chart.request.jd_tdb -
                        15.0,
                    western_result->chart.request.jd_tdb +
                        15.0);
        if (!heliacal_conjunctions) {
            std::fprintf(stderr,
                         "偕日合视图失败: %s\n",
                         heliacal_conjunctions.error().c_str());
        } else {
            western_result->heliacal_conjunctions =
                std::move(*heliacal_conjunctions);
        }
        const auto heliacal_events =
            qizheng::app::
                make_western_heliacal_event_view_model(
                    *ephemeris,
                    western_result->chart.request.jd_tdb -
                        15.0,
                    western_result->chart.request.jd_tdb +
                        15.0,
                    western_result->chart.request.location);
        if (!heliacal_events) {
            std::fprintf(stderr,
                         "偕日升落视图失败: %s\n",
                         heliacal_events.error().c_str());
        } else {
            western_result->heliacal_events =
                std::move(*heliacal_events);
        }
        const auto local_space =
            qizheng::app::
                make_western_local_space_view_model(
                    western_result->chart);
        if (!local_space) {
            std::fprintf(stderr,
                         "地方空间线视图失败: %s\n",
                         local_space.error().c_str());
        } else {
            western_result->local_space =
                std::move(*local_space);
        }
        const auto parans =
            qizheng::app::make_western_paran_view_model(
                western_result->chart);
        if (!parans) {
            std::fprintf(stderr, "Parans 视图失败: %s\n",
                         parans.error().c_str());
        } else {
            western_result->parans = std::move(*parans);
        }
        const auto paran_latitude =
            qizheng::app::
                make_western_paran_latitude_view_model(
                    western_result->chart,
                    {western_result->chart.request.location});
        if (!paran_latitude) {
            std::fprintf(stderr,
                         "Parans 纬度带视图失败: %s\n",
                         paran_latitude.error().c_str());
        } else {
            western_result->paran_latitude =
                std::move(*paran_latitude);
        }
        const auto acg_map =
            qizheng::app::make_western_acg_map_view_model(
                western_result->chart,
                {western_result->chart.request.location});
        if (!acg_map) {
            std::fprintf(stderr,
                         "ACG 地图投影视图失败: %s\n",
                         acg_map.error().c_str());
        } else {
            western_result->acg_map =
                std::move(*acg_map);
        }
        const auto acg_timing =
            qizheng::app::
                make_western_acg_timing_view_model(
                    *ephemeris,
                    western_result->chart.request.location,
                    western_result->chart.request.jd_tdb - 0.5,
                    western_result->chart.request.jd_tdb + 0.5);
        if (!acg_timing) {
            std::fprintf(stderr,
                         "ACG 时间窗视图失败: %s\n",
                         acg_timing.error().c_str());
        } else {
            western_result->acg_timing =
                std::move(*acg_timing);
        const auto acg_crossings =
            qizheng::app::make_western_acg_crossings_view_model(
                western_result->chart);
        if (!acg_crossings) {
            std::fprintf(stderr, "ACG 线交点视图失败: %s\n",
                         acg_crossings.error().c_str());
        } else {
            western_result->acg_crossings =
                std::move(*acg_crossings);
        }
        }
        const auto planetary_hours =
            qizheng::app::
                make_western_planetary_hours_view_model(
                    *ephemeris,
                    western_result->chart.request.jd_tdb,
                    western_result->chart.request.location);
        if (!planetary_hours) {
            std::fprintf(stderr,
                         "行星时视图失败: %s\n",
                         planetary_hours.error().c_str());
        } else {
            western_result->planetary_hours =
                std::move(*planetary_hours);
        }
        const auto lunar_phases =
            qizheng::app::
                make_western_lunar_phase_view_model(
                    *ephemeris,
                    western_result->chart.request.jd_tdb - 15.0,
                    western_result->chart.request.jd_tdb + 15.0);
        if (!lunar_phases) {
            std::fprintf(stderr, "月相视图失败: %s\n",
                         lunar_phases.error().c_str());
        } else {
            western_result->lunar_phases =
                std::move(*lunar_phases);
        }
        const auto moon_illumination =
            qizheng::app::
                make_western_moon_illumination_view_model(
                    *ephemeris,
                    western_result->chart.request.jd_tdb);
        if (!moon_illumination) {
            std::fprintf(stderr,
                         "月相照明视图失败: %s\n",
                         moon_illumination.error().c_str());
        } else {
            western_result->moon_illumination =
                std::move(*moon_illumination);
        }
        const auto lunar_eclipse =
            qizheng::app::
                make_western_lunar_eclipse_view_model(
                    *ephemeris,
                    western_result->chart.request.jd_tdb,
                    western_result->chart.request.location);
        if (!lunar_eclipse) {
            std::fprintf(stderr, "月食视图失败: %s\n",
                         lunar_eclipse.error().c_str());
        } else {
            western_result->lunar_eclipse =
                std::move(*lunar_eclipse);
        }
        const auto lunar_eclipse_danjon =
            qizheng::app::
                make_western_lunar_eclipse_view_model(
                    *ephemeris,
                    western_result->chart.request.jd_tdb,
                    western_result->chart.request.location,
                    qizheng::western::LunarEclipseOptions{
                        qizheng::western::LunarEclipseShadowModel::
                            Danjon});
        if (!lunar_eclipse_danjon) {
            std::fprintf(stderr,
                         "月食 Danjon 视图失败: %s\n",
                         lunar_eclipse_danjon.error().c_str());
        } else {
            western_result->lunar_eclipse_danjon =
                std::move(*lunar_eclipse_danjon);
        }
        const auto solar_eclipse =
            qizheng::app::
                make_western_solar_eclipse_view_model(
                    *ephemeris,
                    western_result->chart.request.jd_tdb,
                    western_result->chart.request.location);
        if (!solar_eclipse) {
            std::fprintf(stderr, "日食视图失败: %s\n",
                         solar_eclipse.error().c_str());
        } else {
            western_result->solar_eclipse =
                std::move(*solar_eclipse);
        }
        const auto rise_set =
            qizheng::app::make_western_rise_set_view_model(
                *ephemeris,
                western_result->chart.request.jd_tdb - 0.5,
                western_result->chart.request.jd_tdb + 0.5,
                western_result->chart.request.location);
        if (!rise_set) {
            std::fprintf(stderr, "升落视图失败: %s\n",
                         rise_set.error().c_str());
        } else {
            western_result->rise_set = std::move(*rise_set);
        }
        western_view = std::move(*western_result);
    }
    std::optional<qizheng::app::WesternViewModel>
        western_relocation_view;
    if (western_view) {
        auto relocation =
            qizheng::app::make_western_relocation_view_model(
                *ephemeris, western_view->chart,
                build_relocation_location(
                    western_view->chart.request.location,
                    options.relocation_latitude_deg,
                    options.relocation_longitude_deg));
        if (!relocation) {
            std::fprintf(stderr, "重置盘排盘失败: %s\n",
                         relocation.error().c_str());
        } else {
            auto view = std::move(*relocation);
            view.footer = footer_prefix + view.footer;
            western_relocation_view = std::move(view);
        }
    }
    std::optional<qizheng::app::WesternFirdariaViewModel>
        western_firdaria_view;
    if (western_view) {
        qizheng::western::FirdariaOptions firdaria_options;
        firdaria_options.max_level = 6;
        const auto firdaria =
            qizheng::app::make_western_firdaria_view_model(
                western_view->chart,
                western_view->chart.request.jd_tdb,
                firdaria_options);
        if (!firdaria) {
            std::fprintf(stderr, "法达视图失败: %s\n",
                         firdaria.error().c_str());
        } else {
            western_firdaria_view = std::move(*firdaria);
        }
    }
    std::optional<qizheng::app::WesternProfectionViewModel>
        western_profection_view;
    if (western_view) {
        const auto profection =
            qizheng::app::
                make_western_profection_view_model(
                    western_view->chart,
                    western_view->chart.request.jd_tdb);
        if (!profection) {
            std::fprintf(stderr, "小限视图失败: %s\n",
                         profection.error().c_str());
        } else {
            western_profection_view = std::move(*profection);
        }
    }
    std::optional<
        qizheng::app::WesternMedievalProfectionViewModel>
        western_medieval_profection_view;
    if (western_view) {
        const auto medieval =
            qizheng::app::
                make_western_medieval_profection_view_model(
                    western_view->chart,
                    western_view->chart.request.jd_tdb);
        if (!medieval) {
            std::fprintf(stderr,
                         "中世纪小限视图失败: %s\n",
                         medieval.error().c_str());
        } else {
            western_medieval_profection_view =
                std::move(*medieval);
        }
    }
    std::optional<
        qizheng::app::WesternMedievalProfectionPointsViewModel>
        western_medieval_profection_points_view;
    if (western_view) {
        const auto medieval_points =
            qizheng::app::
                make_western_medieval_profection_points_view_model(
                    western_view->chart,
                    western_view->chart.request.jd_tdb);
        if (!medieval_points) {
            std::fprintf(
                stderr,
                "小限旋转点视图失败: %s\n",
                medieval_points.error().c_str());
        } else {
            western_medieval_profection_points_view =
                std::move(*medieval_points);
        }
    }
    std::optional<
        qizheng::app::WesternZodiacalReleasingViewModel>
        western_zodiacal_releasing_view;
    if (western_view) {
        const auto zodiacal_releasing =
            qizheng::app::
                make_western_zodiacal_releasing_view_model(
                    western_view->chart,
                    western_view->chart.request.jd_tdb);
        if (!zodiacal_releasing) {
            std::fprintf(stderr, "黄道释放视图失败: %s\n",
                         zodiacal_releasing.error().c_str());
        } else {
            western_zodiacal_releasing_view =
                std::move(*zodiacal_releasing);
        }
    }
    std::optional<qizheng::app::WesternDecennialsViewModel>
        western_decennials_view;
    if (western_view) {
        const auto decennials =
            qizheng::app::
                make_western_decennials_view_model(
                    western_view->chart,
                    western_view->chart.request.jd_tdb);
        if (!decennials) {
            std::fprintf(stderr, "希腊十年视图失败: %s\n",
                         decennials.error().c_str());
        } else {
            western_decennials_view =
                std::move(*decennials);
        }
    }
    const auto build_return_view =
        [&](const qizheng::western::ChartRequest& natal_request,
            qizheng::western::ReturnBody body,
            std::optional<double> target_jd_tdb,
            const std::string& prefix)
        -> std::optional<qizheng::app::WesternViewModel> {
        auto result = qizheng::app::make_western_return_view_model(
            *ephemeris, natal_request, body, target_jd_tdb);
        if (!result) {
            std::fprintf(stderr, "返照排盘失败: %s\n",
                         result.error().c_str());
            return std::nullopt;
        }
        result->footer = prefix + result->footer;
        return std::move(*result);
    };
    std::optional<qizheng::app::WesternViewModel>
        western_solar_return_view = build_return_view(
            western_request, qizheng::western::ReturnBody::Sun,
            std::nullopt, footer_prefix);
    std::optional<qizheng::app::WesternViewModel>
        western_lunar_return_view = build_return_view(
            western_request, qizheng::western::ReturnBody::Moon,
            std::nullopt, footer_prefix);
    const auto build_transit_view =
        [&](const qizheng::western::ChartRequest& natal_request,
            std::optional<qizheng::app::WesternTargetMoment> moment,
            const std::string& prefix)
        -> std::optional<qizheng::app::WesternViewModel> {
        auto result = qizheng::app::make_western_transit_view_model(
            *ephemeris, natal_request, moment);
        if (!result) {
            std::fprintf(stderr, "流年排盘失败: %s\n",
                         result.error().c_str());
            return std::nullopt;
        }
        result->footer = prefix + result->footer;
        return std::move(*result);
    };
    std::optional<qizheng::app::WesternViewModel>
        western_transit_view = build_transit_view(
            western_request, std::nullopt, footer_prefix);
    const auto build_mundane_chart_view =
        [&](const qizheng::western::ChartRequest& base_request,
            std::optional<qizheng::app::WesternTargetMoment> target,
            const std::string& prefix)
        -> std::optional<qizheng::app::WesternViewModel> {
        auto result =
            qizheng::app::
                make_western_mundane_chart_view_model(
                    *ephemeris, base_request, target);
        if (!result) {
            std::fprintf(stderr, "天象单盘排盘失败: %s\n",
                         result.error().c_str());
            return std::nullopt;
        }
        result->footer = prefix + result->footer;
        return std::move(*result);
    };
    std::optional<qizheng::app::WesternViewModel>
        western_mundane_chart_view = build_mundane_chart_view(
            western_request, std::nullopt, footer_prefix);
    const auto build_progression_view =
        [&](const qizheng::western::ChartRequest& natal_request,
            std::optional<qizheng::app::WesternTargetMoment> target,
            const std::string& prefix)
        -> std::optional<qizheng::app::WesternViewModel> {
        auto result = qizheng::app::make_western_progression_view_model(
            *ephemeris, natal_request, target, true);
        if (!result) {
            std::fprintf(stderr, "推运排盘失败: %s\n",
                         result.error().c_str());
            return std::nullopt;
        }
        result->footer = prefix + result->footer;
        return std::move(*result);
    };
    std::optional<qizheng::app::WesternViewModel>
        western_progression_view = build_progression_view(
            western_request, std::nullopt, footer_prefix);
    const auto build_tertiary_view =
        [&](const qizheng::western::ChartRequest& natal_request,
            std::optional<qizheng::app::WesternTargetMoment> target,
            const std::string& prefix)
        -> std::optional<qizheng::app::WesternViewModel> {
        auto result =
            qizheng::app::
                make_western_tertiary_progression_view_model(
                    *ephemeris, natal_request, target, true);
        if (!result) {
            std::fprintf(stderr, "三限推运排盘失败: %s\n",
                         result.error().c_str());
            return std::nullopt;
        }
        result->footer = prefix + result->footer;
        return std::move(*result);
    };
    std::optional<qizheng::app::WesternViewModel>
        western_tertiary_view = build_tertiary_view(
            western_request, std::nullopt, footer_prefix);
    const auto build_tertiary_ii_view =
        [&](const qizheng::western::ChartRequest& natal_request,
            std::optional<qizheng::app::WesternTargetMoment> target,
            const std::string& prefix)
        -> std::optional<qizheng::app::WesternViewModel> {
        auto result =
            qizheng::app::
                make_western_tertiary_ii_progression_view_model(
                    *ephemeris, natal_request, target, true);
        if (!result) {
            std::fprintf(stderr, "三限 T II 推运排盘失败: %s\n",
                         result.error().c_str());
            return std::nullopt;
        }
        result->footer = prefix + result->footer;
        return std::move(*result);
    };
    std::optional<qizheng::app::WesternViewModel>
        western_tertiary_ii_view = build_tertiary_ii_view(
            western_request, std::nullopt, footer_prefix);
    const auto build_composite_view =
        [&](const qizheng::western::ChartRequest& base_chart,
            const qizheng::western::ChartRequest& partner_chart,
            const std::string& prefix,
            const qizheng::western::CompositeOptions& composite_options)
        -> std::optional<qizheng::app::WesternViewModel> {
        auto result =
            qizheng::app::make_western_composite_view_model(
                *ephemeris, base_chart, partner_chart,
                composite_options);
        if (!result) {
            std::fprintf(stderr, "组合盘排盘失败: %s\n",
                         result.error().c_str());
            return std::nullopt;
        }
        result->footer = prefix + result->footer;
        return std::move(*result);
    };
    std::optional<qizheng::app::WesternViewModel>
        western_composite_view = build_composite_view(
            western_request, partner_request, footer_prefix,
            build_composite_options(
                composite_settings,
                western_request.options.house_system));
    const auto build_davison_view =
        [&](const qizheng::western::ChartRequest& base_chart,
            const qizheng::western::ChartRequest& partner_chart,
            const std::string& prefix)
        -> std::optional<qizheng::app::WesternViewModel> {
        auto result =
            qizheng::app::make_western_davison_view_model(
                *ephemeris, base_chart, partner_chart);
        if (!result) {
            std::fprintf(stderr, "戴维森盘排盘失败: %s\n",
                         result.error().c_str());
            return std::nullopt;
        }
        result->footer = prefix + result->footer;
        return std::move(*result);
    };
    std::optional<qizheng::app::WesternViewModel>
        western_davison_view = build_davison_view(
            western_request, partner_request, footer_prefix);
    const auto build_marks_view =
        [&](const qizheng::western::ChartRequest& base_chart,
            const qizheng::western::ChartRequest& partner_chart,
            const std::string& prefix)
        -> std::optional<qizheng::app::WesternMarksViewModel> {
        auto result =
            qizheng::app::make_western_marks_view_model(
                *ephemeris, base_chart, partner_chart);
        if (!result) {
            std::fprintf(stderr, "马盘排盘失败: %s\n",
                         result.error().c_str());
            return std::nullopt;
        }
        result->footer = prefix + result->footer;
        return std::move(*result);
    };
    std::optional<qizheng::app::WesternMarksViewModel>
        western_marks_view = build_marks_view(
            western_request, partner_request, footer_prefix);
    qizheng::app::RelationshipFilter relationship_filter;
    const auto build_relationship_view =
        [&](const qizheng::western::ChartRequest& base_chart,
            const qizheng::western::ChartRequest& partner_chart,
            const std::string& prefix)
        -> std::optional<qizheng::app::WesternViewModel> {
        auto result =
            qizheng::app::make_western_relationship_view_model(
                *ephemeris, base_chart, partner_chart,
                relationship_filter);
        if (!result) {
            std::fprintf(stderr, "关系盘排盘失败: %s\n",
                         result.error().c_str());
            return std::nullopt;
        }
        result->footer = prefix + result->footer;
        return std::move(*result);
    };
    std::optional<qizheng::app::WesternViewModel>
        western_relationship_view = build_relationship_view(
            western_request, partner_request, footer_prefix);
    const auto build_solar_arc_view =
        [&](const qizheng::western::ChartRequest& natal_chart,
            std::optional<qizheng::app::WesternTargetMoment> moment,
            const std::string& prefix)
        -> std::optional<qizheng::app::WesternViewModel> {
        auto result =
            qizheng::app::make_western_solar_arc_view_model(
                *ephemeris, natal_chart, moment);
        if (!result) {
            std::fprintf(stderr, "太阳弧排盘失败: %s\n",
                         result.error().c_str());
            return std::nullopt;
        }
        result->footer = prefix + result->footer;
        return std::move(*result);
    };
    std::optional<qizheng::app::WesternViewModel>
        western_solar_arc_view = build_solar_arc_view(
            western_request, std::nullopt, footer_prefix);
    const auto build_comparison_view =
        [&](const qizheng::western::ChartRequest& first_chart,
            const qizheng::western::ChartRequest& second_chart,
            const std::string& prefix)
        -> std::optional<qizheng::app::WesternComparisonViewModel> {
        auto result = qizheng::app::make_western_comparison_view_model(
            *ephemeris, first_chart, second_chart);
        if (!result) {
            std::fprintf(stderr, "比较盘排盘失败: %s\n",
                         result.error().c_str());
            return std::nullopt;
        }
        result->footer = prefix + result->footer;
        return std::move(*result);
    };
    std::optional<qizheng::app::WesternComparisonViewModel>
        western_comparison_view = build_comparison_view(
            western_request, partner_request, footer_prefix);

    libliui::xun::Scene scene = qizheng::app::build_scene();

    auto application = Application::create(Backend::Wayland);
    if (!application) {
        print_libliui_error("创建应用失败", application.error());
        return 1;
    }
    auto theme =
        libliui::ui::Theme::create(libliui::ui::ThemeKind::light);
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
    qizheng::app::ShellState shell_state;
    shell_state.kind = options.chart_kind;
    qizheng::app::ShellViews shell_views{
        &*view,
        western_view ? &*western_view : nullptr,
        &input_current,
        western_solar_return_view ? &*western_solar_return_view : nullptr,
        western_lunar_return_view ? &*western_lunar_return_view : nullptr,
        western_transit_view ? &*western_transit_view : nullptr,
        western_mundane_chart_view ? &*western_mundane_chart_view : nullptr,
        western_progression_view ? &*western_progression_view : nullptr,
        western_tertiary_view ? &*western_tertiary_view : nullptr,
        western_tertiary_ii_view ? &*western_tertiary_ii_view : nullptr,
        western_composite_view ? &*western_composite_view : nullptr,
        western_davison_view ? &*western_davison_view : nullptr,
        western_marks_view ? &*western_marks_view : nullptr,
        western_relocation_view ? &*western_relocation_view : nullptr,
        western_relationship_view ? &*western_relationship_view : nullptr,
        western_solar_arc_view ? &*western_solar_arc_view : nullptr,
        western_comparison_view ? &*western_comparison_view : nullptr,
        &partner_input_current, &composite_input_current,
        &transit_search_current, &relationship_filter,
        western_firdaria_view ? &*western_firdaria_view : nullptr,
        western_profection_view ? &*western_profection_view
                                : nullptr,
        western_zodiacal_releasing_view
            ? &*western_zodiacal_releasing_view
            : nullptr,
        western_decennials_view
            ? &*western_decennials_view
            : nullptr,
        western_medieval_profection_view
            ? &*western_medieval_profection_view
            : nullptr,
        western_medieval_profection_points_view
            ? &*western_medieval_profection_points_view
            : nullptr};
    if (!qizheng::app::register_shell_leaf(resources, shell_views,
                                           shell_state, *theme)) {
        std::fprintf(stderr, "注册盘面外壳失败\n");
        return 1;
    }

    auto rebuild_view = [&]() -> bool {
        auto next =
            qizheng::app::make_chart_view_model(
                *ephemeris, request, rule_input,
                input_current.day_birth, input_current.flow_age,
                qizheng::app::current_local_civil());
        if (!next) {
            std::fprintf(stderr, "排盘失败: %s\n",
                         next.error().c_str());
            return false;
        }
        next->footer = footer_prefix + next->footer;
        if (input_current.four_pillars) {
            next->rule_subtitle = qizheng::app::four_pillars_subtitle(
                *input_current.four_pillars);
        }
        next->four_pillars_active =
            input_current.four_pillars.has_value();
        qizheng::app::fill_pillars_bridge_fields(
            *next, input_current.four_pillars);
        fill_time_zone_astro_view(*next, options.time_zones);
        fill_four_pillars_basis_view(*next, options.pillar_basis, options.pillar_late_zi, options.location.longitude_deg, options.pillar_zone);
        fill_ten_gods_view(*next);
        fill_ganzhi_relations_view(*next);
        fill_stem_longevity_view(*next, options.long_life_rule);
        fill_suyao_view(*next, options.suyao_natal_mansion);
        fill_sun_elongation_view(*next, *ephemeris, options.sun_elongation_body, options.sun_elongation_frame);
        fill_planetary_phase_view(*next, *ephemeris, options.elongation_measure, options.greatest_elongation_half_days);
        fill_ziping_shensha_view(*next, options);
        fill_stem_roots_exposure_view(*next);
        fill_solar_terms_view(*next, *ephemeris, options.solar_term_zone);
        fill_dayun_view(*next, *ephemeris, options);
        fill_topocentric_positions_view(*next, *ephemeris, options.location.latitude_deg, options.location.longitude_deg, options.topo_elevation_m);
        fill_observed_positions_view(*next, *ephemeris, options.location.latitude_deg, options.location.longitude_deg, options.topo_elevation_m, options.obs_aberration, options.obs_refraction, options.obs_pressure_hpa, options.obs_temperature_c);
        *view = std::move(*next);
        scene = qizheng::app::build_scene();
        return true;
    };

    auto apply_input = [&]() {
        shell_state.input_apply_requested = false;
        const qizheng::app::ChartInputDraft draft =
            qizheng::app::shell_input_draft(shell_state);
        const auto parsed = qizheng::app::parse_chart_input(draft);
        if (!parsed) {
            shell_state.input_error = parsed.error();
            return;
        }
        qizheng::ChartRequest next_request = request;
        qizheng::western::ChartRequest next_western = western_request;
        qizheng::app::RuleInput next_rule = rule_input;
        std::string next_time_source = time_source;
        std::string next_footer_prefix = footer_prefix;
        if (parsed->time_given) {
            const auto next_tt =
                qizheng::tt_jd_from_tdb(parsed->time_jd.jd_tdb);
            if (!next_tt) {
                shell_state.input_error =
                    "TT 计算失败：" + next_tt.error();
                return;
            }
            next_request.jd_tdb = parsed->time_jd.jd_tdb;
            next_request.jd_ut1 = parsed->time_jd.jd_ut1;
            next_western.jd_tdb = parsed->time_jd.jd_tdb;
            next_western.jd_ut1 = parsed->time_jd.jd_ut1;
            next_western.jd_tt = *next_tt;
            next_time_source =
                std::string{parsed->time_basis ==
                                    qizheng::CivilTimeBasis::Utc
                                ? "UTC "
                                : "UT1 "} +
                qizheng::app::format_civil_time(parsed->civil_time);
            next_footer_prefix = next_time_source + " · 星历 " +
                                 ephemeris_name + " · ";
        }
        if (parsed->local_time_given) {
            next_rule.year_stem = parsed->four_pillars.year.stem;
            next_rule.year_branch = parsed->four_pillars.year.branch;
            next_rule.month_branch = parsed->four_pillars.month.branch;
            next_request.hour_branch =
                parsed->four_pillars.hour.branch;
        } else {
            if (parsed->year_pillar) {
                next_rule.year_stem = parsed->year_pillar->stem;
                next_rule.year_branch = parsed->year_pillar->branch;
            }
            if (parsed->month_branch) {
                next_rule.month_branch = *parsed->month_branch;
            }
            if (parsed->hour_branch) {
                next_request.hour_branch = *parsed->hour_branch;
            }
        }
        next_western.location = parsed->location;
        next_western.options.house_system = parsed->house_system;
        qizheng::western::ChartRequest next_partner_western = next_western;
        std::string next_partner_error;
        if (!build_partner_request(next_western, partner_settings,
                                   next_partner_western,
                                   next_partner_error)) {
            shell_state.input_error = next_partner_error;
            return;
        }
        auto next_view = qizheng::app::make_chart_view_model(
            *ephemeris, next_request, next_rule, parsed->day_birth,
            parsed->flow_age,
            qizheng::app::current_local_civil());
        if (!next_view) {
            if (next_view.error().starts_with("流年虚岁")) {
                shell_state.input_error = next_view.error();
            } else {
                shell_state.input_error =
                    "排盘失败：" + next_view.error();
            }
            return;
        }
        next_view->footer = next_footer_prefix + next_view->footer;
        if (parsed->local_time_given) {
            next_view->rule_subtitle =
                qizheng::app::four_pillars_subtitle(
                    parsed->four_pillars);
        }
        next_view->four_pillars_active =
            parsed->local_time_given;
        qizheng::app::fill_pillars_bridge_fields(
            *next_view,
            parsed->local_time_given
                ? std::optional<qizheng::FourPillars>(parsed->four_pillars)
                : std::nullopt);
        std::optional<qizheng::app::WesternViewModel> next_western_view;
        auto next_western_result =
            qizheng::app::make_western_view_model(*ephemeris,
                                                   next_western);
        if (next_western_result) {
            next_western_result->footer =
                next_footer_prefix + next_western_result->footer;
            const auto primary_directions =
                qizheng::app::
                    make_western_primary_directions_view_model(
                        *ephemeris,
                        next_western_result->chart,
                        qizheng::western::
                            primary_direction_options_for_time_key(
                                options.primary_direction_time_key));
            if (!primary_directions) {
                std::fprintf(stderr, "主限方向汇总失败: %s\n",
                             primary_directions.error().c_str());
            } else {
                next_western_result->primary_directions =
                    std::move(*primary_directions);
            }
            const auto regiomontanus_directions =
                qizheng::app::
                    make_western_regiomontanus_directions_view_model(
                        next_western_result->chart,
                        qizheng::western::
                            primary_direction_options_for_time_key(
                                options.primary_direction_time_key));
            if (!regiomontanus_directions) {
                std::fprintf(
                    stderr,
                    "Regiomontanus 星体主限视图失败: %s\n",
                    regiomontanus_directions.error().c_str());
            } else {
                next_western_result->regiomontanus_directions =
                    std::move(*regiomontanus_directions);
            }
            const auto regiomontanus_cusp_directions =
                qizheng::app::
                    make_western_regiomontanus_cusp_directions_view_model(
                        next_western_result->chart,
                        qizheng::western::
                            primary_direction_options_for_time_key(
                                options.primary_direction_time_key));
            if (!regiomontanus_cusp_directions) {
                std::fprintf(
                    stderr,
                    "Regiomontanus 宫头主限视图失败: %s\n",
                    regiomontanus_cusp_directions.error().c_str());
            } else {
                next_western_result
                    ->regiomontanus_cusp_directions =
                    std::move(*regiomontanus_cusp_directions);
            }
            const auto regiomontanus_lunar_points =
                qizheng::app::
                    make_western_regiomontanus_lunar_point_directions_view_model(
                        *ephemeris, next_western_result->chart,
                        qizheng::western::
                            primary_direction_options_for_time_key(
                                options.primary_direction_time_key));
            if (!regiomontanus_lunar_points) {
                std::fprintf(
                    stderr,
                    "Regiomontanus 月球虚点主限视图失败: %s\n",
                    regiomontanus_lunar_points.error().c_str());
            } else {
                next_western_result
                    ->regiomontanus_lunar_point_directions =
                    std::move(*regiomontanus_lunar_points);
            }
            const auto regiomontanus_antiscion_directions =
                qizheng::app::
                    make_western_regiomontanus_antiscion_directions_view_model(
                        next_western_result->chart,
                        qizheng::western::
                            primary_direction_options_for_time_key(
                                options.primary_direction_time_key));
            if (!regiomontanus_antiscion_directions) {
                std::fprintf(
                    stderr,
                    "Regiomontanus 映点与对映点主限视图失败: %s\n",
                    regiomontanus_antiscion_directions.error().c_str());
            } else {
                next_western_result
                    ->regiomontanus_antiscion_directions =
                    std::move(*regiomontanus_antiscion_directions);
            }
            const auto regiomontanus_house_cusp_antiscion_directions =
                qizheng::app::
                    make_western_regiomontanus_house_cusp_antiscion_directions_view_model(
                        next_western_result->chart,
                        qizheng::western::
                            primary_direction_options_for_time_key(
                                options.primary_direction_time_key));
            if (!regiomontanus_house_cusp_antiscion_directions) {
                std::fprintf(
                    stderr,
                    "Regiomontanus 宫头映点与对映点主限视图失败: %s\n",
                    regiomontanus_house_cusp_antiscion_directions
                        .error().c_str());
            } else {
                next_western_result
                    ->regiomontanus_house_cusp_antiscion_directions =
                    std::move(
                        *regiomontanus_house_cusp_antiscion_directions);
            }
            const auto regiomontanus_lot_directions =
                qizheng::app::
                    make_western_regiomontanus_lot_directions_view_model(
                        next_western_result->chart,
                        qizheng::western::
                            primary_direction_options_for_time_key(
                                options.primary_direction_time_key));
            if (!regiomontanus_lot_directions) {
                std::fprintf(
                    stderr,
                    "Regiomontanus 七赫尔墨斯点主限视图失败: %s\n",
                    regiomontanus_lot_directions.error().c_str());
            } else {
                next_western_result->regiomontanus_lot_directions =
                    std::move(*regiomontanus_lot_directions);
            }
            const auto regiomontanus_auxiliary_point_directions =
                qizheng::app::
                    make_western_regiomontanus_auxiliary_point_directions_view_model(
                        next_western_result->chart,
                        qizheng::western::
                            primary_direction_options_for_time_key(
                                options.primary_direction_time_key));
            if (!regiomontanus_auxiliary_point_directions) {
                std::fprintf(
                    stderr,
                    "Regiomontanus 四辅助点主限视图失败: %s\n",
                    regiomontanus_auxiliary_point_directions
                        .error().c_str());
            } else {
                next_western_result
                    ->regiomontanus_auxiliary_point_directions =
                    std::move(
                        *regiomontanus_auxiliary_point_directions);
            }
            const auto regiomontanus_midpoint_directions =
                qizheng::app::
                    make_western_regiomontanus_midpoint_directions_view_model(
                        next_western_result->chart,
                        qizheng::western::
                            primary_direction_options_for_time_key(
                                options.primary_direction_time_key));
            if (!regiomontanus_midpoint_directions) {
                std::fprintf(
                    stderr,
                    "Regiomontanus 本命中点主限视图失败: %s\n",
                    regiomontanus_midpoint_directions.error().c_str());
            } else {
                next_western_result
                    ->regiomontanus_midpoint_directions =
                    std::move(*regiomontanus_midpoint_directions);
            }
            const auto regiomontanus_extended_midpoint_directions =
                qizheng::app::
                    make_western_regiomontanus_extended_midpoint_directions_view_model(
                        next_western_result->chart,
                        qizheng::western::
                            primary_direction_options_for_time_key(
                                options.primary_direction_time_key));
            if (!regiomontanus_extended_midpoint_directions) {
                std::fprintf(
                    stderr,
                    "Regiomontanus 扩展中点主限视图失败: %s\n",
                    regiomontanus_extended_midpoint_directions
                        .error().c_str());
            } else {
                next_western_result
                    ->regiomontanus_extended_midpoint_directions =
                    std::move(
                        *regiomontanus_extended_midpoint_directions);
            }
            const auto regiomontanus_fixed_star_directions =
                qizheng::app::
                    make_western_regiomontanus_fixed_star_directions_view_model(
                        *ephemeris, next_western_result->chart,
                        qizheng::western::
                            primary_direction_options_for_time_key(
                                options.primary_direction_time_key));
            if (!regiomontanus_fixed_star_directions) {
                std::fprintf(
                    stderr,
                    "Regiomontanus 固定恒星主限视图失败: %s\n",
                    regiomontanus_fixed_star_directions
                        .error().c_str());
            } else {
                next_western_result
                    ->regiomontanus_fixed_star_directions =
                    std::move(*regiomontanus_fixed_star_directions);
            }
            const auto meridian_fixed_star_directions =
                qizheng::app::
                    make_western_meridian_fixed_star_directions_view_model(
                        *ephemeris, next_western_result->chart,
                        qizheng::western::
                            primary_direction_options_for_time_key(
                                options.primary_direction_time_key));
            if (!meridian_fixed_star_directions) {
                std::fprintf(
                    stderr,
                    "Meridian 固定恒星主限视图失败: %s\n",
                    meridian_fixed_star_directions.error().c_str());
            } else {
                next_western_result->meridian_fixed_star_directions =
                    std::move(*meridian_fixed_star_directions);
            }
            const auto topocentric_fixed_star_directions =
                qizheng::app::
                    make_western_topocentric_fixed_star_directions_view_model(
                        *ephemeris, next_western_result->chart,
                        qizheng::western::
                            primary_direction_options_for_time_key(
                                options.primary_direction_time_key));
            if (!topocentric_fixed_star_directions) {
                std::fprintf(
                    stderr,
                    "Topocentric 固定恒星主限视图失败: %s\n",
                    topocentric_fixed_star_directions.error().c_str());
            } else {
                next_western_result->topocentric_fixed_star_directions =
                    std::move(*topocentric_fixed_star_directions);
            }
            const auto koch_fixed_star_directions =
                qizheng::app::
                    make_western_koch_fixed_star_directions_view_model(
                        *ephemeris, next_western_result->chart,
                        qizheng::western::
                            primary_direction_options_for_time_key(
                                options.primary_direction_time_key));
            if (!koch_fixed_star_directions) {
                std::fprintf(
                    stderr,
                    "Koch 固定恒星主限视图失败: %s\n",
                    koch_fixed_star_directions.error().c_str());
            } else {
                next_western_result->koch_fixed_star_directions =
                    std::move(*koch_fixed_star_directions);
            }
            const auto regiomontanus_fixed_star_lot_directions =
                qizheng::app::
                    make_western_regiomontanus_fixed_star_lot_directions_view_model(
                        *ephemeris, next_western_result->chart,
                        qizheng::western::
                            primary_direction_options_for_time_key(
                                options.primary_direction_time_key));
            if (!regiomontanus_fixed_star_lot_directions) {
                std::fprintf(
                    stderr,
                    "Regiomontanus 固定恒星至七点主限视图失败: %s\n",
                    regiomontanus_fixed_star_lot_directions
                        .error().c_str());
            } else {
                next_western_result
                    ->regiomontanus_fixed_star_lot_directions =
                    std::move(
                        *regiomontanus_fixed_star_lot_directions);
            }
            const auto regiomontanus_fixed_star_auxiliary_point_directions =
                qizheng::app::
                    make_western_regiomontanus_fixed_star_auxiliary_point_directions_view_model(
                        *ephemeris, next_western_result->chart,
                        qizheng::western::
                            primary_direction_options_for_time_key(
                                options.primary_direction_time_key));
            if (!regiomontanus_fixed_star_auxiliary_point_directions) {
                std::fprintf(
                    stderr,
                    "Regiomontanus 固定恒星至辅助点主限视图失败: %s\n",
                    regiomontanus_fixed_star_auxiliary_point_directions
                        .error().c_str());
            } else {
                next_western_result
                    ->regiomontanus_fixed_star_auxiliary_point_directions =
                    std::move(
                        *regiomontanus_fixed_star_auxiliary_point_directions);
            }
            const auto meridian_directions =
                qizheng::app::make_western_meridian_directions_view_model(
                    next_western_result->chart,
                    qizheng::western::
                        primary_direction_options_for_time_key(
                            options.primary_direction_time_key));
            if (!meridian_directions) {
                std::fprintf(stderr, "Meridian 主限视图失败: %s\n",
                             meridian_directions.error().c_str());
            } else {
                next_western_result->meridian_directions =
                    std::move(*meridian_directions);
            }
            const auto topocentric_directions =
                qizheng::app::make_western_topocentric_directions_view_model(
                    next_western_result->chart,
                    qizheng::western::
                        primary_direction_options_for_time_key(
                            options.primary_direction_time_key));
            if (!topocentric_directions) {
                std::fprintf(stderr, "Topocentric 主限视图失败: %s\n",
                             topocentric_directions.error().c_str());
            } else {
                next_western_result->topocentric_directions =
                    std::move(*topocentric_directions);
            }
            const auto koch_directions =
                qizheng::app::make_western_koch_directions_view_model(
                    next_western_result->chart,
                    qizheng::western::
                        primary_direction_options_for_time_key(
                            options.primary_direction_time_key));
            if (!koch_directions) {
                std::fprintf(stderr, "Koch 主限视图失败: %s\n",
                             koch_directions.error().c_str());
            } else {
                next_western_result->koch_directions =
                    std::move(*koch_directions);
            }
            const auto true_solar_arc_directions =
                qizheng::app::make_western_true_solar_arc_directions_view_model(
                    *ephemeris, next_western_result->chart);
            if (!true_solar_arc_directions) {
                std::fprintf(stderr, "真太阳弧主限视图失败: %s\n",
                             true_solar_arc_directions.error().c_str());
            } else {
                next_western_result->true_solar_arc_directions =
                    std::move(*true_solar_arc_directions);
            }
            const auto mercury_motion_events =
                qizheng::app::make_western_planetary_motion_events_view_model(
                    *ephemeris, qizheng::Body::Mercury,
                    next_western_result->chart.request.jd_tdb,
                    next_western_result->chart.request.jd_tdb + 400.0);
            if (!mercury_motion_events) {
                std::fprintf(stderr, "水星入座与留视图失败: %s\n",
                             mercury_motion_events.error().c_str());
            } else {
                next_western_result->mercury_motion_events =
                    std::move(*mercury_motion_events);
            }
            qizheng::western::TermDistributionOptions term_options;
            term_options.max_years = 80.0;
            const auto term_distribution_view =
                qizheng::app::make_western_term_distribution_view_model(
                    next_western_result->chart, term_options);
            if (!term_distribution_view) {
                std::fprintf(stderr, "界限分布视图失败: %s\n",
                             term_distribution_view.error().c_str());
            } else {
                next_western_result->term_distribution =
                    std::move(*term_distribution_view);
            }
            qizheng::western::CircumambulationOptions circum_options;
            circum_options.max_years = 80.0;
            circum_options.time_key = options.primary_direction_time_key;
            const auto circumambulations_view =
                qizheng::app::make_western_circumambulations_view_model(
                    next_western_result->chart, circum_options);
            if (!circumambulations_view) {
                std::fprintf(stderr, "界限绕行视图失败: %s\n",
                             circumambulations_view.error().c_str());
            } else {
                next_western_result->circumambulations =
                    std::move(*circumambulations_view);
            }
            const auto meridian_cusp_directions =
                qizheng::app::make_western_meridian_cusp_directions_view_model(
                    next_western_result->chart,
                    qizheng::western::primary_direction_options_for_time_key(
                        options.primary_direction_time_key));
            if (!meridian_cusp_directions) {
                std::fprintf(stderr, "Meridian 宫头主限视图失败: %s\n",
                             meridian_cusp_directions.error().c_str());
            } else {
                next_western_result->meridian_cusp_directions =
                    std::move(*meridian_cusp_directions);
            }
            const auto topocentric_cusp_directions =
                qizheng::app::make_western_topocentric_cusp_directions_view_model(
                    next_western_result->chart,
                    qizheng::western::primary_direction_options_for_time_key(
                        options.primary_direction_time_key));
            if (!topocentric_cusp_directions) {
                std::fprintf(stderr, "Topocentric 宫头主限视图失败: %s\n",
                             topocentric_cusp_directions.error().c_str());
            } else {
                next_western_result->topocentric_cusp_directions =
                    std::move(*topocentric_cusp_directions);
            }
            const auto koch_cusp_directions =
                qizheng::app::make_western_koch_cusp_directions_view_model(
                    next_western_result->chart,
                    qizheng::western::primary_direction_options_for_time_key(
                        options.primary_direction_time_key));
            if (!koch_cusp_directions) {
                std::fprintf(stderr, "Koch 宫头主限视图失败: %s\n",
                             koch_cusp_directions.error().c_str());
            } else {
                next_western_result->koch_cusp_directions =
                    std::move(*koch_cusp_directions);
            }
            const auto meridian_lot_directions =
                qizheng::app::make_western_meridian_lot_directions_view_model(
                    next_western_result->chart,
                    qizheng::western::primary_direction_options_for_time_key(
                        options.primary_direction_time_key));
            if (!meridian_lot_directions) {
                std::fprintf(stderr, "Meridian 赫尔墨斯点主限视图失败: %s\n",
                             meridian_lot_directions.error().c_str());
            } else {
                next_western_result->meridian_lot_directions =
                    std::move(*meridian_lot_directions);
            }
            const auto topocentric_lot_directions =
                qizheng::app::make_western_topocentric_lot_directions_view_model(
                    next_western_result->chart,
                    qizheng::western::primary_direction_options_for_time_key(
                        options.primary_direction_time_key));
            if (!topocentric_lot_directions) {
                std::fprintf(stderr, "Topocentric 赫尔墨斯点主限视图失败: %s\n",
                             topocentric_lot_directions.error().c_str());
            } else {
                next_western_result->topocentric_lot_directions =
                    std::move(*topocentric_lot_directions);
            }
            const auto koch_lot_directions =
                qizheng::app::make_western_koch_lot_directions_view_model(
                    next_western_result->chart,
                    qizheng::western::primary_direction_options_for_time_key(
                        options.primary_direction_time_key));
            if (!koch_lot_directions) {
                std::fprintf(stderr, "Koch 赫尔墨斯点主限视图失败: %s\n",
                             koch_lot_directions.error().c_str());
            } else {
                next_western_result->koch_lot_directions =
                    std::move(*koch_lot_directions);
            }
            const auto meridian_aux_directions =
                qizheng::app::make_western_meridian_auxiliary_point_directions_view_model(
                    next_western_result->chart,
                    qizheng::western::primary_direction_options_for_time_key(
                        options.primary_direction_time_key));
            if (!meridian_aux_directions) {
                std::fprintf(stderr, "Meridian 四辅助点主限视图失败: %s\n",
                             meridian_aux_directions.error().c_str());
            } else {
                next_western_result->meridian_auxiliary_point_directions =
                    std::move(*meridian_aux_directions);
            }
            const auto topocentric_aux_directions =
                qizheng::app::make_western_topocentric_auxiliary_point_directions_view_model(
                    next_western_result->chart,
                    qizheng::western::primary_direction_options_for_time_key(
                        options.primary_direction_time_key));
            if (!topocentric_aux_directions) {
                std::fprintf(stderr, "Topocentric 四辅助点主限视图失败: %s\n",
                             topocentric_aux_directions.error().c_str());
            } else {
                next_western_result->topocentric_auxiliary_point_directions =
                    std::move(*topocentric_aux_directions);
            }
            const auto koch_aux_directions =
                qizheng::app::make_western_koch_auxiliary_point_directions_view_model(
                    next_western_result->chart,
                    qizheng::western::primary_direction_options_for_time_key(
                        options.primary_direction_time_key));
            if (!koch_aux_directions) {
                std::fprintf(stderr, "Koch 四辅助点主限视图失败: %s\n",
                             koch_aux_directions.error().c_str());
            } else {
                next_western_result->koch_auxiliary_point_directions =
                    std::move(*koch_aux_directions);
            }
            const auto meridian_antiscion_view =
                qizheng::app::make_western_meridian_antiscion_directions_view_model(
                    next_western_result->chart,
                    qizheng::western::primary_direction_options_for_time_key(
                        options.primary_direction_time_key));
            if (!meridian_antiscion_view) {
                std::fprintf(stderr, "Meridian 映点主限视图失败: %s\n",
                             meridian_antiscion_view.error().c_str());
            } else {
                next_western_result->meridian_antiscion_directions =
                    std::move(*meridian_antiscion_view);
            }
            const auto topocentric_antiscion_view =
                qizheng::app::make_western_topocentric_antiscion_directions_view_model(
                    next_western_result->chart,
                    qizheng::western::primary_direction_options_for_time_key(
                        options.primary_direction_time_key));
            if (!topocentric_antiscion_view) {
                std::fprintf(stderr, "Topocentric 映点主限视图失败: %s\n",
                             topocentric_antiscion_view.error().c_str());
            } else {
                next_western_result->topocentric_antiscion_directions =
                    std::move(*topocentric_antiscion_view);
            }
            const auto koch_antiscion_view =
                qizheng::app::make_western_koch_antiscion_directions_view_model(
                    next_western_result->chart,
                    qizheng::western::primary_direction_options_for_time_key(
                        options.primary_direction_time_key));
            if (!koch_antiscion_view) {
                std::fprintf(stderr, "Koch 映点主限视图失败: %s\n",
                             koch_antiscion_view.error().c_str());
            } else {
                next_western_result->koch_antiscion_directions =
                    std::move(*koch_antiscion_view);
            }
            const auto meridian_midpoint_view =
                qizheng::app::make_western_meridian_midpoint_directions_view_model(
                    next_western_result->chart,
                    qizheng::western::primary_direction_options_for_time_key(
                        options.primary_direction_time_key));
            if (!meridian_midpoint_view) {
                std::fprintf(stderr, "Meridian 中点主限视图失败: %s\n",
                             meridian_midpoint_view.error().c_str());
            } else {
                next_western_result->meridian_midpoint_directions =
                    std::move(*meridian_midpoint_view);
            }
            const auto topocentric_midpoint_view =
                qizheng::app::make_western_topocentric_midpoint_directions_view_model(
                    next_western_result->chart,
                    qizheng::western::primary_direction_options_for_time_key(
                        options.primary_direction_time_key));
            if (!topocentric_midpoint_view) {
                std::fprintf(stderr, "Topocentric 中点主限视图失败: %s\n",
                             topocentric_midpoint_view.error().c_str());
            } else {
                next_western_result->topocentric_midpoint_directions =
                    std::move(*topocentric_midpoint_view);
            }
            const auto koch_midpoint_view =
                qizheng::app::make_western_koch_midpoint_directions_view_model(
                    next_western_result->chart,
                    qizheng::western::primary_direction_options_for_time_key(
                        options.primary_direction_time_key));
            if (!koch_midpoint_view) {
                std::fprintf(stderr, "Koch 中点主限视图失败: %s\n",
                             koch_midpoint_view.error().c_str());
            } else {
                next_western_result->koch_midpoint_directions =
                    std::move(*koch_midpoint_view);
            }
            const auto meridian_hca_view =
                qizheng::app::make_western_meridian_house_cusp_antiscion_directions_view_model(
                    next_western_result->chart,
                    qizheng::western::primary_direction_options_for_time_key(
                        options.primary_direction_time_key));
            if (!meridian_hca_view) {
                std::fprintf(stderr, "Meridian 宫头映点主限视图失败: %s\n",
                             meridian_hca_view.error().c_str());
            } else {
                next_western_result->meridian_house_cusp_antiscion_directions =
                    std::move(*meridian_hca_view);
            }
            const auto topocentric_hca_view =
                qizheng::app::make_western_topocentric_house_cusp_antiscion_directions_view_model(
                    next_western_result->chart,
                    qizheng::western::primary_direction_options_for_time_key(
                        options.primary_direction_time_key));
            if (!topocentric_hca_view) {
                std::fprintf(stderr, "Topocentric 宫头映点主限视图失败: %s\n",
                             topocentric_hca_view.error().c_str());
            } else {
                next_western_result->topocentric_house_cusp_antiscion_directions =
                    std::move(*topocentric_hca_view);
            }
            const auto koch_hca_view =
                qizheng::app::make_western_koch_house_cusp_antiscion_directions_view_model(
                    next_western_result->chart,
                    qizheng::western::primary_direction_options_for_time_key(
                        options.primary_direction_time_key));
            if (!koch_hca_view) {
                std::fprintf(stderr, "Koch 宫头映点主限视图失败: %s\n",
                             koch_hca_view.error().c_str());
            } else {
                next_western_result->koch_house_cusp_antiscion_directions =
                    std::move(*koch_hca_view);
            }
            const auto meridian_em_view =
                qizheng::app::make_western_meridian_extended_midpoint_directions_view_model(
                    next_western_result->chart,
                    qizheng::western::primary_direction_options_for_time_key(
                        options.primary_direction_time_key));
            if (!meridian_em_view) {
                std::fprintf(stderr, "Meridian 扩展中点主限视图失败: %s\n",
                             meridian_em_view.error().c_str());
            } else {
                next_western_result->meridian_extended_midpoint_directions =
                    std::move(*meridian_em_view);
            }
            const auto topocentric_em_view =
                qizheng::app::make_western_topocentric_extended_midpoint_directions_view_model(
                    next_western_result->chart,
                    qizheng::western::primary_direction_options_for_time_key(
                        options.primary_direction_time_key));
            if (!topocentric_em_view) {
                std::fprintf(stderr, "Topocentric 扩展中点主限视图失败: %s\n",
                             topocentric_em_view.error().c_str());
            } else {
                next_western_result->topocentric_extended_midpoint_directions =
                    std::move(*topocentric_em_view);
            }
            const auto koch_em_view =
                qizheng::app::make_western_koch_extended_midpoint_directions_view_model(
                    next_western_result->chart,
                    qizheng::western::primary_direction_options_for_time_key(
                        options.primary_direction_time_key));
            if (!koch_em_view) {
                std::fprintf(stderr, "Koch 扩展中点主限视图失败: %s\n",
                             koch_em_view.error().c_str());
            } else {
                next_western_result->koch_extended_midpoint_directions =
                    std::move(*koch_em_view);
            }
            const auto meridian_lp_view =
                qizheng::app::make_western_meridian_lunar_point_directions_view_model(
                    *ephemeris, next_western_result->chart,
                    qizheng::western::primary_direction_options_for_time_key(
                        options.primary_direction_time_key));
            if (!meridian_lp_view) {
                std::fprintf(stderr, "Meridian 月球虚点主限视图失败: %s\n",
                             meridian_lp_view.error().c_str());
            } else {
                next_western_result->meridian_lunar_point_directions =
                    std::move(*meridian_lp_view);
            }
            const auto topocentric_lp_view =
                qizheng::app::make_western_topocentric_lunar_point_directions_view_model(
                    *ephemeris, next_western_result->chart,
                    qizheng::western::primary_direction_options_for_time_key(
                        options.primary_direction_time_key));
            if (!topocentric_lp_view) {
                std::fprintf(stderr, "Topocentric 月球虚点主限视图失败: %s\n",
                             topocentric_lp_view.error().c_str());
            } else {
                next_western_result->topocentric_lunar_point_directions =
                    std::move(*topocentric_lp_view);
            }
            const auto koch_lp_view =
                qizheng::app::make_western_koch_lunar_point_directions_view_model(
                    *ephemeris, next_western_result->chart,
                    qizheng::western::primary_direction_options_for_time_key(
                        options.primary_direction_time_key));
            if (!koch_lp_view) {
                std::fprintf(stderr, "Koch 月球虚点主限视图失败: %s\n",
                             koch_lp_view.error().c_str());
            } else {
                next_western_result->koch_lunar_point_directions =
                    std::move(*koch_lp_view);
            }
            const auto aspect_patterns =
                qizheng::app::
                    make_western_aspect_pattern_view_model(
                        next_western_result->chart);
            if (!aspect_patterns) {
                std::fprintf(
                    stderr, "相位格局视图失败: %s\n",
                    aspect_patterns.error().c_str());
            } else {
                next_western_result->aspect_patterns =
                    std::move(*aspect_patterns);
            }
            const auto house_cusp_aspect_patterns =
                qizheng::app::
                    make_western_house_cusp_aspect_pattern_view_model(
                        next_western_result->chart);
            if (!house_cusp_aspect_patterns) {
                std::fprintf(
                    stderr,
                    "宫头参与相位格局视图失败: %s\n",
                    house_cusp_aspect_patterns.error().c_str());
            } else {
                next_western_result
                    ->house_cusp_aspect_patterns =
                    std::move(*house_cusp_aspect_patterns);
            }
            const auto hermetic_lot_aspect_patterns =
                qizheng::app::
                    make_western_hermetic_lot_aspect_pattern_view_model(
                        next_western_result->chart);
            if (!hermetic_lot_aspect_patterns) {
                std::fprintf(
                    stderr,
                    "赫尔墨斯点参与相位格局视图失败: %s\n",
                    hermetic_lot_aspect_patterns.error().c_str());
            } else {
                next_western_result
                    ->hermetic_lot_aspect_patterns =
                    std::move(*hermetic_lot_aspect_patterns);
            }
            const auto auxiliary_point_aspect_patterns =
                qizheng::app::
                    make_western_auxiliary_point_aspect_pattern_view_model(
                        next_western_result->chart);
            if (!auxiliary_point_aspect_patterns) {
                std::fprintf(
                    stderr,
                    "辅助点参与相位格局视图失败: %s\n",
                    auxiliary_point_aspect_patterns.error().c_str());
            } else {
                next_western_result
                    ->auxiliary_point_aspect_patterns =
                    std::move(*auxiliary_point_aspect_patterns);
            }
            const auto acg =
                qizheng::app::make_western_acg_view_model(
                    next_western_result->chart,
                    {next_western_result->chart.request
                         .location});
            if (!acg) {
                std::fprintf(stderr, "ACG 视图失败: %s\n",
                             acg.error().c_str());
            } else {
                next_western_result->acg =
                    std::move(*acg);
            }
            const auto gauquelin =
                qizheng::app::
                    make_western_gauquelin_view_model(
                        next_western_result->chart);
            if (!gauquelin) {
                std::fprintf(
                    stderr, "高奎林视图失败: %s\n",
                    gauquelin.error().c_str());
            } else {
                next_western_result->gauquelin =
                    std::move(*gauquelin);
            }
            const auto lunar_points =
                qizheng::app::
                    make_western_lunar_point_view_model(
                        *ephemeris,
                        next_western_result->chart);
            if (!lunar_points) {
                std::fprintf(
                    stderr, "交点与莉莉丝视图失败: %s\n",
                    lunar_points.error().c_str());
            } else {
                next_western_result->lunar_points =
                    std::move(*lunar_points);
            }
            const auto auxiliary_points =
                qizheng::app::
                    make_western_auxiliary_point_view_model(
                        next_western_result->chart);
            if (!auxiliary_points) {
                std::fprintf(
                    stderr, "辅助点视图失败: %s\n",
                    auxiliary_points.error().c_str());
            } else {
                next_western_result->auxiliary_points =
                    std::move(*auxiliary_points);
            }
            const auto hermetic_lots =
                qizheng::app::
                    make_western_hermetic_lot_view_model(
                        next_western_result->chart);
            if (!hermetic_lots) {
                std::fprintf(
                    stderr, "赫尔墨斯点视图失败: %s\n",
                    hermetic_lots.error().c_str());
            } else {
                next_western_result->hermetic_lots =
                    std::move(*hermetic_lots);
            }
            qizheng::western::CustomLotFormula fortune_formula;
            fortune_formula.first.point =
                qizheng::western::ChartPoint::Ascendant;
            fortune_formula.second.point =
                qizheng::western::ChartPoint::Moon;
            fortune_formula.third.point =
                qizheng::western::ChartPoint::Sun;
            const auto custom_lot =
                qizheng::app::
                    make_western_custom_lot_view_model(
                        next_western_result->chart,
                        fortune_formula);
            if (!custom_lot) {
                std::fprintf(
                    stderr,
                    "自定义阿拉伯点视图失败: %s\n",
                    custom_lot.error().c_str());
            } else {
                next_western_result->custom_lot =
                    std::move(*custom_lot);
            }
            const auto traditional_lots_view =
                qizheng::app::make_western_traditional_lots_view_model(
                    next_western_result->chart);
            if (!traditional_lots_view) {
                std::fprintf(stderr, "传统阿拉伯点视图失败: %s\n",
                             traditional_lots_view.error().c_str());
            } else {
                next_western_result->traditional_lots =
                    std::move(*traditional_lots_view);
            }
            const auto receptions =
                qizheng::app::
                    make_western_reception_view_model(
                        next_western_result->chart);
            if (!receptions) {
                std::fprintf(stderr,
                             "接纳视图失败: %s\n",
                             receptions.error().c_str());
            } else {
                next_western_result->receptions =
                    std::move(*receptions);
            }
            const auto solar_proximity =
                qizheng::app::
                    make_western_solar_proximity_view_model(
                        next_western_result->chart);
            if (!solar_proximity) {
                std::fprintf(
                    stderr,
                    "太阳附近状态视图失败: %s\n",
                    solar_proximity.error().c_str());
            } else {
                next_western_result->solar_proximity =
                    std::move(*solar_proximity);
            }
            const auto void_of_course =
                qizheng::app::
                    make_western_void_of_course_view_model(
                        next_western_result->chart);
            if (!void_of_course) {
                std::fprintf(
                    stderr, "月空亡视图失败: %s\n",
                    void_of_course.error().c_str());
            } else {
                next_western_result->void_of_course =
                    std::move(*void_of_course);
            }
            const auto house_almutens =
                qizheng::app::
                    make_western_house_almuten_view_model(
                        next_western_result->chart);
            if (!house_almutens) {
                std::fprintf(
                    stderr, "宫神星视图失败: %s\n",
                    house_almutens.error().c_str());
            } else {
                next_western_result->house_almutens =
                    std::move(*house_almutens);
            }
            const auto degree_almutens =
                qizheng::app::
                    make_western_degree_almuten_view_model(
                        next_western_result->chart);
            if (!degree_almutens) {
                std::fprintf(
                    stderr,
                    "度数宫神星视图失败: %s\n",
                    degree_almutens.error().c_str());
            } else {
                next_western_result->degree_almutens =
                    std::move(*degree_almutens);
            }
            const auto planetary_joys =
                qizheng::app::
                    make_western_planetary_joy_view_model(
                        next_western_result->chart);
            if (!planetary_joys) {
                std::fprintf(
                    stderr, "喜乐宫视图失败: %s\n",
                    planetary_joys.error().c_str());
            } else {
                next_western_result->planetary_joys =
                    std::move(*planetary_joys);
            }
            const auto dignity_scores =
                qizheng::app::
                    make_western_dignity_score_view_model(
                        next_western_result->chart);
            if (!dignity_scores) {
                std::fprintf(
                    stderr, "尊贵评分视图失败: %s\n",
                    dignity_scores.error().c_str());
            } else {
                next_western_result->dignity_scores =
                    std::move(*dignity_scores);
            }
            const auto dispositors =
                qizheng::app::
                    make_western_dispositor_view_model(
                        next_western_result->chart);
            if (!dispositors) {
                std::fprintf(
                    stderr, "定位星链视图失败: %s\n",
                    dispositors.error().c_str());
            } else {
                next_western_result->dispositors =
                    std::move(*dispositors);
            }
            const auto light_transfer =
                qizheng::app::
                    make_western_light_transfer_view_model(
                        next_western_result->chart);
            if (!light_transfer) {
                std::fprintf(
                    stderr, "光线传递视图失败: %s\n",
                    light_transfer.error().c_str());
            } else {
                next_western_result->light_transfer =
                    std::move(*light_transfer);
            }
            const auto hayz =
                qizheng::app::make_western_hayz_view_model(
                    next_western_result->chart);
            if (!hayz) {
                std::fprintf(
                    stderr, "宗派半球视图失败: %s\n",
                    hayz.error().c_str());
            } else {
                next_western_result->hayz =
                    std::move(*hayz);
            }
            const auto planetary_phases =
                qizheng::app::
                    make_western_planetary_phase_view_model(
                        next_western_result->chart);
            if (!planetary_phases) {
                std::fprintf(
                    stderr,
                    "行星黄经相位视图失败: %s\n",
                    planetary_phases.error().c_str());
            } else {
                next_western_result->planetary_phases =
                    std::move(*planetary_phases);
            }
            const auto accidental_dignities =
                qizheng::app::
                    make_western_accidental_dignity_view_model(
                        next_western_result->chart);
            if (!accidental_dignities) {
                std::fprintf(
                    stderr, "偶然尊贵视图失败: %s\n",
                    accidental_dignities.error().c_str());
            } else {
                next_western_result->accidental_dignities =
                    std::move(*accidental_dignities);
            }
            const auto ephemeris_accidental_dignities =
                qizheng::app::
                    make_western_ephemeris_accidental_dignity_view_model(
                        *ephemeris,
                        next_western_result->chart);
            if (!ephemeris_accidental_dignities) {
                std::fprintf(
                    stderr,
                    "星历层偶然尊贵视图失败: %s\n",
                    ephemeris_accidental_dignities
                        .error().c_str());
            } else {
                next_western_result->
                    ephemeris_accidental_dignities =
                        std::move(
                            *ephemeris_accidental_dignities);
            }
            const auto dignity_totals =
                qizheng::app::
                    make_western_dignity_total_view_model(
                        next_western_result->chart);
            if (!dignity_totals) {
                std::fprintf(
                    stderr, "尊贵合计视图失败: %s\n",
                    dignity_totals.error().c_str());
            } else {
                next_western_result->dignity_totals =
                    std::move(*dignity_totals);
            }
            const auto ephemeris_dignity_totals =
                qizheng::app::
                    make_western_ephemeris_dignity_total_view_model(
                        *ephemeris,
                        next_western_result->chart);
            if (!ephemeris_dignity_totals) {
                std::fprintf(
                    stderr,
                    "星历层尊贵合计视图失败: %s\n",
                    ephemeris_dignity_totals
                        .error().c_str());
            } else {
                next_western_result->
                    ephemeris_dignity_totals =
                        std::move(
                            *ephemeris_dignity_totals);
            }
            const auto besiegements =
                qizheng::app::
                    make_western_besiegement_view_model(
                        next_western_result->chart);
            if (!besiegements) {
                std::fprintf(
                    stderr, "夹宫视图失败: %s\n",
                    besiegements.error().c_str());
            } else {
                next_western_result->besiegements =
                    std::move(*besiegements);
            }
            const auto ray_besiegements =
                qizheng::app::
                    make_western_ray_besiegement_view_model(
                        next_western_result->chart);
            if (!ray_besiegements) {
                std::fprintf(
                    stderr, "光线围攻视图失败: %s\n",
                    ray_besiegements.error().c_str());
            } else {
                next_western_result->ray_besiegements =
                    std::move(*ray_besiegements);
            }
            const auto al_biruni_besiegements =
                qizheng::app::
                    make_western_al_biruni_besiegement_view_model(
                        next_western_result->chart);
            if (!al_biruni_besiegements) {
                std::fprintf(
                    stderr,
                    "al-Biruni 围合视图失败: %s\n",
                    al_biruni_besiegements
                        .error().c_str());
            } else {
                next_western_result->
                    al_biruni_besiegements =
                        std::move(*al_biruni_besiegements);
            }
            const auto al_biruni_ray_besiegements =
                qizheng::app::
                    make_western_al_biruni_ray_besiegement_view_model(
                        next_western_result->chart);
            if (!al_biruni_ray_besiegements) {
                std::fprintf(
                    stderr,
                    "al-Biruni 光线围困视图失败: %s\n",
                    al_biruni_ray_besiegements
                        .error().c_str());
            } else {
                next_western_result->
                    al_biruni_ray_besiegements =
                        std::move(*al_biruni_ray_besiegements);
            }
            const auto enclosure_interventions =
                qizheng::app::
                    make_western_enclosure_intervention_view_model(
                        next_western_result->chart);
            if (!enclosure_interventions) {
                std::fprintf(
                    stderr,
                    "围困干预视图失败: %s\n",
                    enclosure_interventions
                        .error().c_str());
            } else {
                next_western_result->
                    enclosure_interventions =
                        std::move(*enclosure_interventions);
            }
            const auto containments =
                qizheng::app::
                    make_western_containment_view_model(
                        next_western_result->chart);
            if (!containments) {
                std::fprintf(stderr,
                             "遏制视图失败: %s\n",
                             containments
                                 .error().c_str());
            } else {
                next_western_result->containments =
                    std::move(*containments);
            }
            const auto unmitigated_besiegements =
                qizheng::app::
                    make_western_unmitigated_besiegement_view_model(
                        next_western_result->chart);
            if (!unmitigated_besiegements) {
                std::fprintf(
                    stderr,
                    "围攻虐待视图失败: %s\n",
                    unmitigated_besiegements
                        .error().c_str());
            } else {
                next_western_result->
                    unmitigated_besiegements =
                        std::move(
                            *unmitigated_besiegements);
            }
            const auto antiscion_positions =
                qizheng::app::
                    make_western_antiscion_position_view_model(
                        next_western_result->chart);
            if (!antiscion_positions) {
                std::fprintf(
                    stderr,
                    "映点位置视图失败: %s\n",
                    antiscion_positions
                        .error().c_str());
            } else {
                next_western_result->
                    antiscion_positions =
                        std::move(
                            *antiscion_positions);
            }
            const auto antiscion_contacts =
                qizheng::app::
                    make_western_antiscion_contact_view_model(
                        next_western_result->chart);
            if (!antiscion_contacts) {
                std::fprintf(
                    stderr,
                    "映点接触视图失败: %s\n",
                    antiscion_contacts
                        .error().c_str());
            } else {
                next_western_result->
                    antiscion_contacts =
                        std::move(
                            *antiscion_contacts);
            }
            const auto declination_positions =
                qizheng::app::
                    make_western_declination_position_view_model(
                        next_western_result->chart);
            if (!declination_positions) {
                std::fprintf(
                    stderr,
                    "赤纬位置视图失败: %s\n",
                    declination_positions
                        .error().c_str());
            } else {
                next_western_result->
                    declination_positions =
                        std::move(
                            *declination_positions);
            }
            const auto declination_aspects =
                qizheng::app::
                    make_western_declination_aspect_view_model(
                        next_western_result->chart);
            if (!declination_aspects) {
                std::fprintf(
                    stderr,
                    "赤纬相位视图失败: %s\n",
                    declination_aspects
                        .error().c_str());
            } else {
                next_western_result->
                    declination_aspects =
                        std::move(
                            *declination_aspects);
            }
            const auto house_cusp_antiscia =
                qizheng::app::
                    make_western_house_cusp_antiscion_view_model(
                        next_western_result->chart);
            if (!house_cusp_antiscia) {
                std::fprintf(
                    stderr,
                    "宫头映点视图失败: %s\n",
                    house_cusp_antiscia
                        .error().c_str());
            } else {
                next_western_result->
                    house_cusp_antiscia =
                        std::move(
                            *house_cusp_antiscia);
            }
            const auto house_cusp_declinations =
                qizheng::app::
                    make_western_house_cusp_declination_view_model(
                        next_western_result->chart);
            if (!house_cusp_declinations) {
                std::fprintf(
                    stderr,
                    "宫头赤纬视图失败: %s\n",
                    house_cusp_declinations
                        .error().c_str());
            } else {
                next_western_result->
                    house_cusp_declinations =
                        std::move(
                            *house_cusp_declinations);
            }
            const auto house_cusp_declination_aspects =
                qizheng::app::
                    make_western_house_cusp_declination_aspect_view_model(
                        next_western_result->chart);
            if (!house_cusp_declination_aspects) {
                std::fprintf(
                    stderr,
                    "宫头赤纬相位视图失败: %s\n",
                    house_cusp_declination_aspects
                        .error().c_str());
            } else {
                next_western_result->
                    house_cusp_declination_aspects =
                        std::move(
                            *house_cusp_declination_aspects);
            }
            const auto antiscion_aspects =
                qizheng::app::
                    make_western_antiscion_aspect_view_model(
                        next_western_result->chart);
            if (!antiscion_aspects) {
                std::fprintf(
                    stderr,
                    "映点相位视图失败: %s\n",
                    antiscion_aspects.error().c_str());
            } else {
                next_western_result->antiscion_aspects =
                    std::move(*antiscion_aspects);
            }
            const auto house_cusp_antiscion_aspects =
                qizheng::app::
                    make_western_house_cusp_antiscion_aspect_view_model(
                        next_western_result->chart);
            if (!house_cusp_antiscion_aspects) {
                std::fprintf(
                    stderr,
                    "宫头映点相位视图失败: %s\n",
                    house_cusp_antiscion_aspects
                        .error().c_str());
            } else {
                next_western_result->
                    house_cusp_antiscion_aspects =
                        std::move(
                            *house_cusp_antiscion_aspects);
            }
            const auto special_degrees =
                qizheng::app::
                    make_western_special_degree_view_model(
                        next_western_result->chart);
            if (!special_degrees) {
                std::fprintf(
                    stderr,
                    "特殊度数视图失败: %s\n",
                    special_degrees.error().c_str());
            } else {
                next_western_result->special_degrees =
                    std::move(*special_degrees);
            }
            const auto medieval_profection_angle_aspects =
                qizheng::app::
                    make_western_medieval_profection_angle_aspect_view_model(
                        next_western_result->chart);
            if (!medieval_profection_angle_aspects) {
                std::fprintf(
                    stderr,
                    "小限角点相位视图失败: %s\n",
                    medieval_profection_angle_aspects
                        .error().c_str());
            } else {
                next_western_result->
                    medieval_profection_angle_aspects =
                        std::move(
                            *medieval_profection_angle_aspects);
            }
            const auto medieval_profection_aspects =
                qizheng::app::
                    make_western_medieval_profection_aspect_view_model(
                        next_western_result->chart);
            if (!medieval_profection_aspects) {
                std::fprintf(
                    stderr,
                    "小限行星相位视图失败: %s\n",
                    medieval_profection_aspects
                        .error().c_str());
            } else {
                next_western_result->medieval_profection_aspects =
                    std::move(*medieval_profection_aspects);
            }
            const auto medieval_profection_lot_aspects =
                qizheng::app::
                    make_western_medieval_profection_lot_aspect_view_model(
                        next_western_result->chart);
            if (!medieval_profection_lot_aspects) {
                std::fprintf(
                    stderr,
                    "小限福点相位视图失败: %s\n",
                    medieval_profection_lot_aspects
                        .error().c_str());
            } else {
                next_western_result->
                    medieval_profection_lot_aspects =
                        std::move(
                            *medieval_profection_lot_aspects);
            }
            const auto medieval_profection_hermetic_lot_aspects =
                qizheng::app::
                    make_western_medieval_profection_hermetic_lot_aspect_view_model(
                        next_western_result->chart);
            if (!medieval_profection_hermetic_lot_aspects) {
                std::fprintf(
                    stderr,
                    "小限赫尔墨斯点相位视图失败: %s\n",
                    medieval_profection_hermetic_lot_aspects
                        .error().c_str());
            } else {
                next_western_result->
                    medieval_profection_hermetic_lot_aspects =
                        std::move(
                            *medieval_profection_hermetic_lot_aspects);
            }
            const auto draconic_chart =
                qizheng::app::
                    make_western_draconic_chart_view_model(
                        *ephemeris,
                        next_western_result->chart);
            if (!draconic_chart) {
                std::fprintf(
                    stderr,
                    "龙首盘视图失败: %s\n",
                    draconic_chart.error().c_str());
            } else {
                next_western_result->draconic_chart =
                    std::move(*draconic_chart);
            }
            auto sidereal_chart =
                qizheng::app::
                    make_western_sidereal_chart_view_model(
                        next_western_result->chart,
                        options.ayanamsa_system,
                        options.ayanamsa_kind);
            if (!sidereal_chart) {
                std::fprintf(stderr,
                             "恒星黄道视图失败: %s\n",
                             sidereal_chart.error().c_str());
            } else {
                next_western_result->sidereal_chart =
                    std::move(*sidereal_chart);
            }
            const auto spica_sidereal_chart =
                qizheng::app::
                    make_western_spica_sidereal_chart_view_model(
                        *ephemeris,
                        next_western_result->chart);
            if (!spica_sidereal_chart) {
                std::fprintf(
                    stderr,
                    "Spica 恒星黄道视图失败: %s\n",
                    spica_sidereal_chart.error().c_str());
            } else {
                next_western_result->spica_sidereal_chart =
                    std::move(*spica_sidereal_chart);
            }
            if (options.star_defined_ayanamsa) {
                const auto star_defined_sidereal_chart =
                    qizheng::app::
                        make_western_star_defined_sidereal_chart_view_model(
                            *ephemeris,
                            next_western_result->chart,
                            options.star_defined_ayanamsa->star,
                            options.star_defined_ayanamsa
                                ->longitude_deg);
                if (!star_defined_sidereal_chart) {
                    std::fprintf(
                        stderr,
                        "通用恒星定义视图失败: %s\n",
                        star_defined_sidereal_chart.error()
                            .c_str());
                } else {
                    next_western_result
                        ->star_defined_sidereal_chart =
                        std::move(
                            *star_defined_sidereal_chart);
                }
            }
            if (options.dynamic_ayanamsa) {
                const auto named_dynamic_sidereal_chart =
                    qizheng::app::
                        make_western_named_dynamic_sidereal_chart_view_model(
                            *ephemeris,
                            next_western_result->chart,
                            *options.dynamic_ayanamsa);
                if (!named_dynamic_sidereal_chart) {
                    std::fprintf(
                        stderr,
                        "命名动态 ayanamsa 视图失败: %s\n",
                        named_dynamic_sidereal_chart
                            .error()
                            .c_str());
                } else {
                    next_western_result
                        ->named_dynamic_sidereal_chart =
                        std::move(
                            *named_dynamic_sidereal_chart);
                }
            }
            if (options.ayanamsa_anchor) {
                const auto anchored_sidereal_chart =
                    qizheng::app::
                        make_western_anchored_sidereal_chart_view_model(
                            next_western_result->chart,
                            *options.ayanamsa_anchor,
                            options.ayanamsa_kind);
                if (!anchored_sidereal_chart) {
                    std::fprintf(
                        stderr,
                        "自定义锚点恒星黄道视图失败: %s\n",
                        anchored_sidereal_chart.error()
                            .c_str());
                } else {
                    next_western_result
                        ->anchored_sidereal_chart =
                        std::move(
                            *anchored_sidereal_chart);
                }
            }
            const auto harmonic_chart =
                qizheng::app::
                    make_western_harmonic_chart_view_model(
                        next_western_result->chart, 5);
            if (!harmonic_chart) {
                std::fprintf(
                    stderr,
                    "泛音盘视图失败: %s\n",
                    harmonic_chart.error().c_str());
            } else {
                next_western_result->harmonic_chart =
                    std::move(*harmonic_chart);
            }
            const auto midpoint_table =
                qizheng::app::make_western_midpoint_view_model(
                    next_western_result->chart);
            if (!midpoint_table) {
                std::fprintf(
                    stderr,
                    "中点表视图失败: %s\n",
                    midpoint_table.error().c_str());
            } else {
                next_western_result->midpoints =
                    std::move(*midpoint_table);
            }
            const auto midpoint_aspect_view =
                qizheng::app::
                    make_western_midpoint_aspect_view_model(
                        next_western_result->chart);
            if (!midpoint_aspect_view) {
                std::fprintf(
                    stderr,
                    "中点相位视图失败: %s\n",
                    midpoint_aspect_view.error().c_str());
            } else {
                next_western_result->midpoint_aspects =
                    std::move(*midpoint_aspect_view);
            }
            const auto extended_midpoint_view =
                qizheng::app::
                    make_western_extended_midpoint_view_model(
                        next_western_result->chart);
            if (!extended_midpoint_view) {
                std::fprintf(
                    stderr,
                    "扩展中点表视图失败: %s\n",
                    extended_midpoint_view.error().c_str());
            } else {
                next_western_result->extended_midpoints =
                    std::move(*extended_midpoint_view);
            }
            const auto extended_midpoint_aspect_view =
                qizheng::app::
                    make_western_extended_midpoint_aspect_view_model(
                        next_western_result->chart);
            if (!extended_midpoint_aspect_view) {
                std::fprintf(
                    stderr,
                    "扩展中点相位视图失败: %s\n",
                    extended_midpoint_aspect_view
                        .error().c_str());
            } else {
                next_western_result->extended_midpoint_aspects =
                    std::move(
                        *extended_midpoint_aspect_view);
            }
            const auto midpoint_to_midpoint_view =
                qizheng::app::
                    make_western_midpoint_to_midpoint_aspect_view_model(
                        next_western_result->chart);
            if (!midpoint_to_midpoint_view) {
                std::fprintf(
                    stderr,
                    "中点与中点相位视图失败: %s\n",
                    midpoint_to_midpoint_view
                        .error().c_str());
            } else {
                next_western_result->midpoint_to_midpoint_aspects =
                    std::move(
                        *midpoint_to_midpoint_view);
            }
            const auto extended_midpoint_to_midpoint_view =
                qizheng::app::
                    make_western_extended_midpoint_to_midpoint_aspect_view_model(
                        next_western_result->chart);
            if (!extended_midpoint_to_midpoint_view) {
                std::fprintf(
                    stderr,
                    "扩展中点与中点相位视图失败: %s\n",
                    extended_midpoint_to_midpoint_view
                        .error().c_str());
            } else {
                next_western_result
                    ->extended_midpoint_to_midpoint_aspects =
                    std::move(
                        *extended_midpoint_to_midpoint_view);
            }
            const auto dial90_view =
                qizheng::app::
                    make_western_dial90_view_model(
                        next_western_result->chart);
            if (!dial90_view) {
                std::fprintf(
                    stderr,
                    "90°盘视图失败: %s\n",
                    dial90_view.error().c_str());
            } else {
                next_western_result->dial90 =
                    std::move(*dial90_view);
            }
            const auto folded_dial_view =
                qizheng::app::
                    make_western_folded_dial_view_model(
                        next_western_result->chart);
            if (!folded_dial_view) {
                std::fprintf(
                    stderr,
                    "45°折叠盘视图失败: %s\n",
                    folded_dial_view.error().c_str());
            } else {
                next_western_result->folded_dial =
                    std::move(*folded_dial_view);
            }
            const auto extended_dial90_view =
                qizheng::app::
                    make_western_extended_dial90_view_model(
                        next_western_result->chart);
            if (!extended_dial90_view) {
                std::fprintf(
                    stderr,
                    "扩展 90°盘视图失败: %s\n",
                    extended_dial90_view.error().c_str());
            } else {
                next_western_result->extended_dial90 =
                    std::move(*extended_dial90_view);
            }
            const auto extended_folded_dial_view =
                qizheng::app::
                    make_western_extended_folded_dial_view_model(
                        next_western_result->chart);
            if (!extended_folded_dial_view) {
                std::fprintf(
                    stderr,
                    "扩展折叠盘视图失败: %s\n",
                    extended_folded_dial_view
                        .error().c_str());
            } else {
                next_western_result->extended_folded_dial =
                    std::move(
                        *extended_folded_dial_view);
            }
            const auto fixed_stars =
                qizheng::app::
                    make_western_fixed_star_view_model(
                        *ephemeris,
                        next_western_result->chart);
            if (!fixed_stars) {
                std::fprintf(stderr,
                             "固定恒星视图失败: %s\n",
                             fixed_stars.error().c_str());
            } else {
                next_western_result->fixed_stars =
                    std::move(*fixed_stars);
            }
            const auto fixed_star_aspects =
                qizheng::app::
                    make_western_fixed_star_aspect_view_model(
                        *ephemeris,
                        next_western_result->chart);
            if (!fixed_star_aspects) {
                std::fprintf(
                    stderr,
                    "固定恒星相位视图失败: %s\n",
                    fixed_star_aspects.error().c_str());
            } else {
                next_western_result->fixed_star_aspects =
                    std::move(*fixed_star_aspects);
            }
            auto fixed_star_declination_aspects =
                qizheng::app::
                    make_western_fixed_star_declination_aspect_view_model(
                        *ephemeris, next_western_result->chart);
            if (!fixed_star_declination_aspects) {
                std::fprintf(
                    stderr,
                    "固定恒星赤纬相位视图失败: %s\n",
                    fixed_star_declination_aspects.error().c_str());
            } else {
                next_western_result->fixed_star_declination_aspects =
                    std::move(*fixed_star_declination_aspects);
            }
            auto fixed_star_latitude_aspects =
                qizheng::app::
                    make_western_fixed_star_latitude_aspect_view_model(
                        *ephemeris, next_western_result->chart);
            if (!fixed_star_latitude_aspects) {
                std::fprintf(
                    stderr,
                    "固定恒星黄纬相位视图失败: %s\n",
                    fixed_star_latitude_aspects.error().c_str());
            } else {
                next_western_result->fixed_star_latitude_aspects =
                    std::move(*fixed_star_latitude_aspects);
            }
            auto fixed_star_pair_declination_aspects =
                qizheng::app::
                    make_western_fixed_star_pair_declination_aspect_view_model(
                        *ephemeris, next_western_result->chart.request.jd_tdb);
            if (!fixed_star_pair_declination_aspects) {
                std::fprintf(
                    stderr,
                    "固定恒星之间赤纬相位视图失败: %s\n",
                    fixed_star_pair_declination_aspects
                        .error().c_str());
            } else {
                next_western_result->fixed_star_pair_declination_aspects =
                    std::move(*fixed_star_pair_declination_aspects);
            }
            auto fixed_star_pair_latitude_aspects =
                qizheng::app::
                    make_western_fixed_star_pair_latitude_aspect_view_model(
                        *ephemeris, next_western_result->chart.request.jd_tdb);
            if (!fixed_star_pair_latitude_aspects) {
                std::fprintf(
                    stderr,
                    "固定恒星之间黄纬相位视图失败: %s\n",
                    fixed_star_pair_latitude_aspects
                        .error().c_str());
            } else {
                next_western_result->fixed_star_pair_latitude_aspects =
                    std::move(*fixed_star_pair_latitude_aspects);
            }
            const auto fixed_star_phased_aspects =
                qizheng::app::
                    make_western_fixed_star_phased_aspect_view_model(
                        *ephemeris,
                        next_western_result->chart);
            if (!fixed_star_phased_aspects) {
                std::fprintf(
                    stderr,
                    "固定恒星入相出相视图失败: %s\n",
                    fixed_star_phased_aspects.error().c_str());
            } else {
                next_western_result->fixed_star_phased_aspects =
                    std::move(*fixed_star_phased_aspects);
            }
            const auto fixed_star_angle_directions =
                qizheng::app::
                    make_western_fixed_star_angle_directions_view_model(
                        *ephemeris,
                        next_western_result->chart);
            if (!fixed_star_angle_directions) {
                std::fprintf(
                    stderr,
                    "固定恒星四角主限视图失败: %s\n",
                    fixed_star_angle_directions.error().c_str());
            } else {
                next_western_result->fixed_star_angle_directions =
                    std::move(*fixed_star_angle_directions);
            }
            const auto fixed_star_pair_directions =
                qizheng::app::
                    make_western_fixed_star_pair_directions_view_model(
                        *ephemeris,
                        next_western_result->chart);
            if (!fixed_star_pair_directions) {
                std::fprintf(
                    stderr,
                    "固定恒星之间主限视图失败: %s\n",
                    fixed_star_pair_directions.error().c_str());
            } else {
                next_western_result->fixed_star_pair_directions =
                    std::move(*fixed_star_pair_directions);
            }
            const auto fixed_star_cusp_directions =
                qizheng::app::
                    make_western_fixed_star_cusp_directions_view_model(
                        *ephemeris,
                        next_western_result->chart);
            if (!fixed_star_cusp_directions) {
                std::fprintf(
                    stderr,
                    "固定恒星宫头主限视图失败: %s\n",
                    fixed_star_cusp_directions.error().c_str());
            } else {
                next_western_result->fixed_star_cusp_directions =
                    std::move(*fixed_star_cusp_directions);
            }
            const auto fixed_star_lot_directions =
                qizheng::app::
                    make_western_fixed_star_lot_directions_view_model(
                        *ephemeris,
                        next_western_result->chart);
            if (!fixed_star_lot_directions) {
                std::fprintf(
                    stderr,
                    "固定恒星七点主限视图失败: %s\n",
                    fixed_star_lot_directions.error().c_str());
            } else {
                next_western_result->fixed_star_lot_directions =
                    std::move(*fixed_star_lot_directions);
            }
            const auto fixed_star_auxiliary_point_directions =
                qizheng::app::
                    make_western_fixed_star_auxiliary_point_directions_view_model(
                        *ephemeris,
                        next_western_result->chart);
            if (!fixed_star_auxiliary_point_directions) {
                std::fprintf(
                    stderr,
                    "固定恒星辅助点主限视图失败: %s\n",
                    fixed_star_auxiliary_point_directions
                        .error().c_str());
            } else {
                next_western_result
                    ->fixed_star_auxiliary_point_directions =
                    std::move(
                        *fixed_star_auxiliary_point_directions);
            }
            const auto fixed_star_midpoint_directions =
                qizheng::app::
                    make_western_fixed_star_midpoint_directions_view_model(
                        *ephemeris,
                        next_western_result->chart);
            if (!fixed_star_midpoint_directions) {
                std::fprintf(
                    stderr,
                    "固定恒星中点主限视图失败: %s\n",
                    fixed_star_midpoint_directions
                        .error().c_str());
            } else {
                next_western_result
                    ->fixed_star_midpoint_directions =
                    std::move(
                        *fixed_star_midpoint_directions);
            }
            const auto fixed_star_antiscion_directions =
                qizheng::app::
                    make_western_fixed_star_antiscion_directions_view_model(
                        *ephemeris,
                        next_western_result->chart);
            if (!fixed_star_antiscion_directions) {
                std::fprintf(
                    stderr,
                    "固定恒星映点主限视图失败: %s\n",
                    fixed_star_antiscion_directions
                        .error().c_str());
            } else {
                next_western_result
                    ->fixed_star_antiscion_directions =
                    std::move(
                        *fixed_star_antiscion_directions);
            }
            const auto fixed_star_house_cusp_antiscion_directions =
                qizheng::app::
                    make_western_fixed_star_house_cusp_antiscion_directions_view_model(
                        *ephemeris,
                        next_western_result->chart);
            if (!fixed_star_house_cusp_antiscion_directions) {
                std::fprintf(
                    stderr,
                    "固定恒星宫头映点主限视图失败: %s\n",
                    fixed_star_house_cusp_antiscion_directions
                        .error().c_str());
            } else {
                next_western_result
                    ->fixed_star_house_cusp_antiscion_directions =
                    std::move(
                        *fixed_star_house_cusp_antiscion_directions);
            }
            const auto fixed_star_lunar_point_directions =
                qizheng::app::
                    make_western_fixed_star_lunar_point_directions_view_model(
                        *ephemeris,
                        next_western_result->chart,
                        qizheng::western::NodeModel::TrueNode);
            if (!fixed_star_lunar_point_directions) {
                std::fprintf(
                    stderr,
                    "固定恒星月球虚点主限视图失败: %s\n",
                    fixed_star_lunar_point_directions
                        .error().c_str());
            } else {
                next_western_result
                    ->fixed_star_lunar_point_directions =
                    std::move(
                        *fixed_star_lunar_point_directions);
            }
            auto phased_aspects =
                qizheng::app::
                    make_western_phased_aspect_view_model(
                        next_western_result->chart);
            if (!phased_aspects) {
                std::fprintf(
                    stderr,
                    "星体容许度相位视图失败: %s\n",
                    phased_aspects.error().c_str());
            } else {
                next_western_result->phased_aspects =
                    std::move(*phased_aspects);
            }
            const auto chart_point_aspect_view =
                qizheng::app::
                    make_western_chart_point_aspect_view_model(
                        next_western_result->chart);
            if (!chart_point_aspect_view) {
                std::fprintf(
                    stderr,
                    "角度参与相位视图失败: %s\n",
                    chart_point_aspect_view.error().c_str());
            } else {
                next_western_result->chart_point_aspects =
                    std::move(*chart_point_aspect_view);
            }
            const auto house_cusp_aspect_view =
                qizheng::app::
                    make_western_house_cusp_aspect_view_model(
                        next_western_result->chart);
            if (!house_cusp_aspect_view) {
                std::fprintf(
                    stderr,
                    "宫头参与相位视图失败: %s\n",
                    house_cusp_aspect_view.error().c_str());
            } else {
                next_western_result->house_cusp_aspects =
                    std::move(*house_cusp_aspect_view);
            }
            const auto lunar_point_aspect_view =
                qizheng::app::
                    make_western_lunar_point_aspect_view_model(
                        *ephemeris,
                        next_western_result->chart,
                        qizheng::western::NodeModel::TrueNode);
            if (!lunar_point_aspect_view) {
                std::fprintf(
                    stderr,
                    "月球虚点相位视图失败: %s\n",
                    lunar_point_aspect_view.error().c_str());
            } else {
                next_western_result->lunar_point_aspects =
                    std::move(*lunar_point_aspect_view);
            }
            const auto hermetic_lot_aspect_view =
                qizheng::app::
                    make_western_hermetic_lot_aspect_view_model(
                        next_western_result->chart);
            if (!hermetic_lot_aspect_view) {
                std::fprintf(
                    stderr,
                    "赫尔墨斯点相位视图失败: %s\n",
                    hermetic_lot_aspect_view.error().c_str());
            } else {
                next_western_result->hermetic_lot_aspects =
                    std::move(*hermetic_lot_aspect_view);
            }
            const auto auxiliary_point_aspect_view =
                qizheng::app::
                    make_western_auxiliary_point_aspect_view_model(
                        next_western_result->chart);
            if (!auxiliary_point_aspect_view) {
                std::fprintf(
                    stderr,
                    "辅助点相位视图失败: %s\n",
                    auxiliary_point_aspect_view.error().c_str());
            } else {
                next_western_result->auxiliary_point_aspects =
                    std::move(*auxiliary_point_aspect_view);
            }
            const auto transit_angle_aspect_view =
                qizheng::app::
                    make_western_transit_angle_aspect_view_model(
                        *ephemeris,
                        next_western_result->chart,
                        qizheng::Body::Sun,
                        next_western_result->chart.request
                            .jd_tdb,
                        next_western_result->chart.request
                                .jd_tdb +
                            365.2422);
            if (!transit_angle_aspect_view) {
                std::fprintf(
                    stderr,
                    "流年角度相位视图失败: %s\n",
                    transit_angle_aspect_view.error().c_str());
            } else {
                next_western_result->transit_angle_aspects =
                    std::move(*transit_angle_aspect_view);
            }
            const auto transit_house_cusp_aspect_view =
                qizheng::app::
                    make_western_transit_house_cusp_aspect_view_model(
                        *ephemeris,
                        next_western_result->chart,
                        qizheng::Body::Sun,
                        next_western_result->chart.request
                            .jd_tdb,
                        next_western_result->chart.request
                                .jd_tdb +
                            365.2422);
            if (!transit_house_cusp_aspect_view) {
                std::fprintf(
                    stderr,
                    "流年宫头相位视图失败: %s\n",
                    transit_house_cusp_aspect_view.error().c_str());
            } else {
                next_western_result->transit_house_cusp_aspects =
                    std::move(*transit_house_cusp_aspect_view);
            }
            const auto transit_pair_aspect_view =
                qizheng::app::
                    make_western_transit_pair_aspect_view_model(
                        *ephemeris, qizheng::Body::Sun,
                        qizheng::Body::Moon,
                        next_western_result->chart.request
                            .jd_tdb,
                        next_western_result->chart.request
                                .jd_tdb +
                            365.2422);
            if (!transit_pair_aspect_view) {
                std::fprintf(
                    stderr,
                    "流年星体间相位视图失败: %s\n",
                    transit_pair_aspect_view.error().c_str());
            } else {
                next_western_result->transit_pair_aspects =
                    std::move(*transit_pair_aspect_view);
            }
            const auto house_cusp_phased_view =
                qizheng::app::
                    make_western_house_cusp_phased_aspect_view_model(
                        *ephemeris,
                        next_western_result->chart);
            if (!house_cusp_phased_view) {
                std::fprintf(
                    stderr,
                    "宫头之间入相出相视图失败: %s\n",
                    house_cusp_phased_view.error().c_str());
            } else {
                next_western_result
                    ->house_cusp_phased_aspects =
                    std::move(*house_cusp_phased_view);
            }
            auto solar_time =
                qizheng::app::make_western_solar_time_view_model(
                    next_western_result->chart);
            if (!solar_time) {
                std::fprintf(stderr, "太阳时视图失败: %s\n",
                             solar_time.error().c_str());
            } else {
                next_western_result->solar_time =
                    std::move(*solar_time);
            }
            const auto fixed_star_contacts =
                qizheng::app::
                    make_western_fixed_star_contact_view_model(
                        *ephemeris,
                        next_western_result->chart);
            if (!fixed_star_contacts) {
                std::fprintf(
                    stderr,
                    "固定恒星合相接触视图失败: %s\n",
                    fixed_star_contacts.error().c_str());
            } else {
                next_western_result->fixed_star_contacts =
                    std::move(*fixed_star_contacts);
            }
            const auto fixed_star_angle_phased_aspects =
                qizheng::app::
                    make_western_fixed_star_angle_phased_aspect_view_model(
                        *ephemeris,
                        next_western_result->chart);
            if (!fixed_star_angle_phased_aspects) {
                std::fprintf(
                    stderr,
                    "固定恒星角点入相出相视图失败: %s\n",
                    fixed_star_angle_phased_aspects.error().c_str());
            } else {
                next_western_result->fixed_star_angle_phased_aspects =
                    std::move(*fixed_star_angle_phased_aspects);
            }
            const auto fixed_star_pair_phased_aspects =
                qizheng::app::
                    make_western_fixed_star_pair_phased_aspect_view_model(
                        *ephemeris,
                        next_western_result->chart.request
                            .jd_tdb);
            if (!fixed_star_pair_phased_aspects) {
                std::fprintf(
                    stderr,
                    "固定恒星之间入相出相视图失败: %s\n",
                    fixed_star_pair_phased_aspects.error().c_str());
            } else {
                next_western_result->fixed_star_pair_phased_aspects =
                    std::move(*fixed_star_pair_phased_aspects);
            }
            const auto fixed_star_cusp_phased_aspects =
                qizheng::app::
                    make_western_fixed_star_cusp_phased_aspect_view_model(
                        *ephemeris,
                        next_western_result->chart);
            if (!fixed_star_cusp_phased_aspects) {
                std::fprintf(
                    stderr,
                    "固定恒星宫头入相出相视图失败: %s\n",
                    fixed_star_cusp_phased_aspects.error().c_str());
            } else {
                next_western_result->fixed_star_cusp_phased_aspects =
                    std::move(*fixed_star_cusp_phased_aspects);
            }
            const auto fixed_star_rise_set =
                qizheng::app::
                    make_western_fixed_star_rise_set_view_model(
                        *ephemeris,
                        next_western_result->chart.request
                                .jd_tdb -
                            0.5,
                        next_western_result->chart.request
                                .jd_tdb +
                            0.5,
                        next_western_result->chart.request
                            .location);
            if (!fixed_star_rise_set) {
                std::fprintf(
                    stderr,
                    "固定恒星升落视图失败: %s\n",
                    fixed_star_rise_set.error().c_str());
            } else {
                next_western_result->fixed_star_rise_set =
                    std::move(*fixed_star_rise_set);
            }
            const auto heliacal_conjunctions =
                qizheng::app::
                    make_western_heliacal_conjunction_view_model(
                        *ephemeris,
                        next_western_result->chart.request
                                .jd_tdb -
                            15.0,
                        next_western_result->chart.request
                                .jd_tdb +
                            15.0);
            if (!heliacal_conjunctions) {
                std::fprintf(
                    stderr, "偕日合视图失败: %s\n",
                    heliacal_conjunctions.error().c_str());
            } else {
                next_western_result->heliacal_conjunctions =
                    std::move(*heliacal_conjunctions);
            }
            const auto heliacal_events =
                qizheng::app::
                    make_western_heliacal_event_view_model(
                        *ephemeris,
                        next_western_result->chart.request
                                .jd_tdb -
                            15.0,
                        next_western_result->chart.request
                                .jd_tdb +
                            15.0,
                        next_western_result->chart.request
                            .location);
            if (!heliacal_events) {
                std::fprintf(
                    stderr, "偕日升落视图失败: %s\n",
                    heliacal_events.error().c_str());
            } else {
                next_western_result->heliacal_events =
                    std::move(*heliacal_events);
            }
            const auto local_space =
                qizheng::app::
                    make_western_local_space_view_model(
                        next_western_result->chart);
            if (!local_space) {
                std::fprintf(stderr,
                             "地方空间线视图失败: %s\n",
                             local_space.error().c_str());
            } else {
                next_western_result->local_space =
                    std::move(*local_space);
            }
            const auto parans =
                qizheng::app::
                    make_western_paran_view_model(
                        next_western_result->chart);
            if (!parans) {
                std::fprintf(stderr,
                             "Parans 视图失败: %s\n",
                             parans.error().c_str());
            } else {
                next_western_result->parans =
                    std::move(*parans);
            }
            const auto paran_latitude =
                qizheng::app::
                    make_western_paran_latitude_view_model(
                        next_western_result->chart,
                        {next_western_result->chart.request
                             .location});
            if (!paran_latitude) {
                std::fprintf(stderr,
                             "Parans 纬度带视图失败: %s\n",
                             paran_latitude.error().c_str());
            } else {
                next_western_result->paran_latitude =
                    std::move(*paran_latitude);
            }
            const auto acg_map =
                qizheng::app::
                    make_western_acg_map_view_model(
                        next_western_result->chart,
                        {next_western_result->chart.request
                             .location});
            if (!acg_map) {
                std::fprintf(stderr,
                             "ACG 地图投影视图失败: %s\n",
                             acg_map.error().c_str());
            } else {
                next_western_result->acg_map =
                    std::move(*acg_map);
            }
            const auto acg_timing =
                qizheng::app::
                    make_western_acg_timing_view_model(
                        *ephemeris,
                        next_western_result->chart.request
                            .location,
                        next_western_result->chart.request
                                .jd_tdb -
                            0.5,
                        next_western_result->chart.request
                                .jd_tdb +
                            0.5);
            if (!acg_timing) {
                std::fprintf(stderr,
                             "ACG 时间窗视图失败: %s\n",
                             acg_timing.error().c_str());
            } else {
                next_western_result->acg_timing =
                    std::move(*acg_timing);
                const auto acg_crossings =
                    qizheng::app::make_western_acg_crossings_view_model(
                        next_western_result->chart);
                if (!acg_crossings) {
                    std::fprintf(stderr, "ACG 线交点视图失败: %s\n",
                                 acg_crossings.error().c_str());
                } else {
                    next_western_result->acg_crossings =
                        std::move(*acg_crossings);
                }
            }
            const auto planetary_hours =
                qizheng::app::
                    make_western_planetary_hours_view_model(
                        *ephemeris,
                        next_western_result->chart.request
                            .jd_tdb,
                        next_western_result->chart.request
                            .location);
            if (!planetary_hours) {
                std::fprintf(stderr,
                             "行星时视图失败: %s\n",
                             planetary_hours.error().c_str());
            } else {
                next_western_result->planetary_hours =
                    std::move(*planetary_hours);
            }
            const auto lunar_phases =
                qizheng::app::
                    make_western_lunar_phase_view_model(
                        *ephemeris,
                        next_western_result->chart.request
                                .jd_tdb -
                            15.0,
                        next_western_result->chart.request
                                .jd_tdb +
                            15.0);
            if (!lunar_phases) {
                std::fprintf(stderr, "月相视图失败: %s\n",
                             lunar_phases.error().c_str());
            } else {
                next_western_result->lunar_phases =
                    std::move(*lunar_phases);
            }
            const auto moon_illumination =
                qizheng::app::
                    make_western_moon_illumination_view_model(
                        *ephemeris,
                        next_western_result->chart
                            .request.jd_tdb);
            if (!moon_illumination) {
                std::fprintf(stderr,
                             "月相照明视图失败: %s\n",
                             moon_illumination.error().c_str());
            } else {
                next_western_result->moon_illumination =
                    std::move(*moon_illumination);
            }
            const auto lunar_eclipse =
                qizheng::app::
                    make_western_lunar_eclipse_view_model(
                        *ephemeris,
                        next_western_result->chart
                            .request.jd_tdb,
                        next_western_result->chart.request
                            .location);
            if (!lunar_eclipse) {
                std::fprintf(stderr,
                             "月食视图失败: %s\n",
                             lunar_eclipse.error().c_str());
            } else {
                next_western_result->lunar_eclipse =
                    std::move(*lunar_eclipse);
            }
            const auto lunar_eclipse_danjon =
                qizheng::app::
                    make_western_lunar_eclipse_view_model(
                        *ephemeris,
                        next_western_result->chart
                            .request.jd_tdb,
                        next_western_result->chart.request
                            .location,
                        qizheng::western::LunarEclipseOptions{
                            qizheng::western::
                                LunarEclipseShadowModel::Danjon});
            if (!lunar_eclipse_danjon) {
                std::fprintf(stderr,
                             "月食 Danjon 视图失败: %s\n",
                             lunar_eclipse_danjon
                                 .error()
                                 .c_str());
            } else {
                next_western_result->lunar_eclipse_danjon =
                    std::move(*lunar_eclipse_danjon);
            }
            const auto solar_eclipse =
                qizheng::app::
                    make_western_solar_eclipse_view_model(
                        *ephemeris,
                        next_western_result->chart
                            .request.jd_tdb,
                        next_western_result->chart.request
                            .location);
            if (!solar_eclipse) {
                std::fprintf(stderr,
                             "日食视图失败: %s\n",
                             solar_eclipse.error().c_str());
            } else {
                next_western_result->solar_eclipse =
                    std::move(*solar_eclipse);
            }
            const auto rise_set =
                qizheng::app::make_western_rise_set_view_model(
                    *ephemeris,
                    next_western_result->chart.request.jd_tdb -
                        0.5,
                    next_western_result->chart.request.jd_tdb +
                        0.5,
                    next_western_result->chart.request.location);
            if (!rise_set) {
                std::fprintf(stderr, "升落视图失败: %s\n",
                             rise_set.error().c_str());
            } else {
                next_western_result->rise_set =
                    std::move(*rise_set);
            }
            next_western_view = std::move(*next_western_result);
        } else {
            std::fprintf(stderr, "西洋排盘失败: %s\n",
                         next_western_result.error().c_str());
        }
        std::optional<qizheng::app::WesternViewModel>
            next_relocation_view;
        if (next_western_view) {
            auto relocation =
                qizheng::app::make_western_relocation_view_model(
                    *ephemeris, next_western_view->chart,
                    build_relocation_location(
                        next_western_view->chart.request
                            .location,
                        options.relocation_latitude_deg,
                        options.relocation_longitude_deg));
            if (!relocation) {
                std::fprintf(stderr, "重置盘排盘失败: %s\n",
                             relocation.error().c_str());
            } else {
                auto view = std::move(*relocation);
                view.footer =
                    next_footer_prefix + view.footer;
                next_relocation_view = std::move(view);
            }
        }
        const std::optional<double> return_target_jd =
            parsed->return_target_given
                ? std::optional<double>{
                      parsed->return_target_jd.jd_tdb}
                : std::nullopt;
        std::optional<qizheng::app::WesternTargetMoment>
            next_target_moment;
        if (parsed->target_time_given) {
            const auto target_tt = qizheng::tt_jd_from_tdb(
                parsed->target_time_jd.jd_tdb);
            if (!target_tt) {
                shell_state.input_error =
                    "目标时刻 TT 计算失败：" + target_tt.error();
                return;
            }
            next_target_moment =
                qizheng::app::WesternTargetMoment{
                    parsed->target_time_jd.jd_tdb,
                    parsed->target_time_jd.jd_ut1, *target_tt};
        }
        std::optional<qizheng::app::WesternFirdariaViewModel>
            next_firdaria_view;
        if (next_western_view) {
            const double firdaria_target_jd =
                next_target_moment
                    ? next_target_moment->jd_tdb
                    : next_western_view->chart.request
                          .jd_tdb;
            qizheng::western::FirdariaOptions firdaria_options;
            firdaria_options.max_level = 6;
            const auto firdaria =
                qizheng::app::
                    make_western_firdaria_view_model(
                        next_western_view->chart,
                        firdaria_target_jd,
                        firdaria_options);
            if (!firdaria) {
                std::fprintf(stderr, "法达视图失败: %s\n",
                             firdaria.error().c_str());
            } else {
                next_firdaria_view = std::move(*firdaria);
            }
        }
        std::optional<qizheng::app::WesternProfectionViewModel>
            next_profection_view;
        if (next_western_view) {
            const double profection_target_jd =
                next_target_moment
                    ? next_target_moment->jd_tdb
                    : next_western_view->chart.request
                          .jd_tdb;
            const auto profection =
                qizheng::app::
                    make_western_profection_view_model(
                        next_western_view->chart,
                        profection_target_jd);
            if (!profection) {
                std::fprintf(stderr, "小限视图失败: %s\n",
                             profection.error().c_str());
            } else {
                next_profection_view =
                    std::move(*profection);
            }
        }
        std::optional<qizheng::app::
                          WesternMedievalProfectionViewModel>
            next_medieval_profection_view;
        if (next_western_view) {
            const double medieval_target_jd =
                next_target_moment
                    ? next_target_moment->jd_tdb
                    : next_western_view->chart.request
                          .jd_tdb;
            const auto medieval =
                qizheng::app::
                    make_western_medieval_profection_view_model(
                        next_western_view->chart,
                        medieval_target_jd);
            if (!medieval) {
                std::fprintf(
                    stderr, "中世纪小限视图失败: %s\n",
                    medieval.error().c_str());
            } else {
                next_medieval_profection_view =
                    std::move(*medieval);
            }
        }
        std::optional<
            qizheng::app::WesternMedievalProfectionPointsViewModel>
            next_medieval_profection_points_view;
        if (next_western_view) {
            const double medieval_points_target_jd =
                next_target_moment
                    ? next_target_moment->jd_tdb
                    : next_western_view->chart.request
                          .jd_tdb;
            const auto medieval_points =
                qizheng::app::
                    make_western_medieval_profection_points_view_model(
                        next_western_view->chart,
                        medieval_points_target_jd);
            if (!medieval_points) {
                std::fprintf(
                    stderr,
                    "小限旋转点视图失败: %s\n",
                    medieval_points.error().c_str());
            } else {
                next_medieval_profection_points_view =
                    std::move(*medieval_points);
            }
        }
        std::optional<
            qizheng::app::WesternZodiacalReleasingViewModel>
            next_zodiacal_releasing_view;
        if (next_western_view) {
            const double zr_target_jd =
                next_target_moment
                    ? next_target_moment->jd_tdb
                    : next_western_view->chart.request
                          .jd_tdb;
            const auto zodiacal_releasing =
                qizheng::app::
                    make_western_zodiacal_releasing_view_model(
                        next_western_view->chart,
                        zr_target_jd);
            if (!zodiacal_releasing) {
                std::fprintf(
                    stderr, "黄道释放视图失败: %s\n",
                    zodiacal_releasing.error().c_str());
            } else {
                next_zodiacal_releasing_view =
                    std::move(*zodiacal_releasing);
            }
        }
        std::optional<qizheng::app::WesternDecennialsViewModel>
            next_decennials_view;
        if (next_western_view) {
            const double decennials_target_jd =
                next_target_moment
                    ? next_target_moment->jd_tdb
                    : next_western_view->chart.request
                          .jd_tdb;
            const auto decennials =
                qizheng::app::
                    make_western_decennials_view_model(
                        next_western_view->chart,
                        decennials_target_jd);
            if (!decennials) {
                std::fprintf(
                    stderr, "希腊十年视图失败: %s\n",
                    decennials.error().c_str());
            } else {
                next_decennials_view =
                    std::move(*decennials);
            }
        }
        std::optional<qizheng::app::WesternViewModel>
            next_solar_return_view = build_return_view(
                next_western, qizheng::western::ReturnBody::Sun,
                return_target_jd, next_footer_prefix);
        std::optional<qizheng::app::WesternViewModel>
            next_lunar_return_view = build_return_view(
                next_western, qizheng::western::ReturnBody::Moon,
                return_target_jd, next_footer_prefix);
        std::optional<qizheng::app::WesternViewModel>
            next_transit_view = build_transit_view(
                next_western, next_target_moment,
                next_footer_prefix);
        std::optional<qizheng::app::WesternViewModel>
            next_mundane_chart_view =
                build_mundane_chart_view(
                    next_western, next_target_moment,
                    next_footer_prefix);
        std::optional<qizheng::app::WesternViewModel>
            next_progression_view = build_progression_view(
                next_western, next_target_moment,
                next_footer_prefix);
        std::optional<qizheng::app::WesternViewModel>
            next_tertiary_view = build_tertiary_view(
                next_western, next_target_moment,
                next_footer_prefix);
        std::optional<qizheng::app::WesternViewModel>
            next_tertiary_ii_view = build_tertiary_ii_view(
                next_western, next_target_moment,
                next_footer_prefix);
        std::optional<qizheng::app::WesternViewModel>
            next_composite_view = build_composite_view(
                next_western, next_partner_western,
                next_footer_prefix,
                build_composite_options(
                    composite_settings,
                    next_western.options.house_system));
        std::optional<qizheng::app::WesternViewModel>
            next_davison_view = build_davison_view(
                next_western, next_partner_western,
                next_footer_prefix);
        std::optional<qizheng::app::WesternMarksViewModel>
            next_marks_view = build_marks_view(
                next_western, next_partner_western,
                next_footer_prefix);
        std::optional<qizheng::app::WesternViewModel>
            next_relationship_view = build_relationship_view(
                next_western, next_partner_western,
                next_footer_prefix);
        std::optional<qizheng::app::WesternViewModel>
            next_solar_arc_view = build_solar_arc_view(
                next_western, next_target_moment,
                next_footer_prefix);
        std::optional<qizheng::app::WesternComparisonViewModel>
            next_comparison_view = build_comparison_view(
                next_western, next_partner_western,
                next_footer_prefix);

        request = std::move(next_request);
        rule_input = next_rule;
        sync_input_current();
        western_request = std::move(next_western);
        partner_request = std::move(next_partner_western);
        fill_composite_input_current(
            composite_settings, western_request.location,
            partner_request.location, composite_input_current);
        jd_tdb = request.jd_tdb;
        jd_ut1 = request.jd_ut1;
        time_source = std::move(next_time_source);
        footer_prefix = std::move(next_footer_prefix);
        fill_time_zone_astro_view(*next_view, options.time_zones);
        fill_four_pillars_basis_view(*next_view, options.pillar_basis, options.pillar_late_zi, options.location.longitude_deg, options.pillar_zone);
        fill_ten_gods_view(*next_view);
        fill_ganzhi_relations_view(*next_view);
        fill_stem_longevity_view(*next_view, options.long_life_rule);
        fill_suyao_view(*next_view, options.suyao_natal_mansion);
        fill_sun_elongation_view(*next_view, *ephemeris, options.sun_elongation_body, options.sun_elongation_frame);
        fill_planetary_phase_view(*next_view, *ephemeris, options.elongation_measure, options.greatest_elongation_half_days);
        fill_ziping_shensha_view(*next_view, options);
        fill_stem_roots_exposure_view(*next_view);
        fill_solar_terms_view(*next_view, *ephemeris, options.solar_term_zone);
        fill_dayun_view(*next_view, *ephemeris, options);
        fill_topocentric_positions_view(*next_view, *ephemeris, options.location.latitude_deg, options.location.longitude_deg, options.topo_elevation_m);
        fill_observed_positions_view(*next_view, *ephemeris, options.location.latitude_deg, options.location.longitude_deg, options.topo_elevation_m, options.obs_aberration, options.obs_refraction, options.obs_pressure_hpa, options.obs_temperature_c);
        *view = std::move(*next_view);
        western_view = std::move(next_western_view);
        western_relocation_view = std::move(next_relocation_view);
        western_solar_return_view = std::move(next_solar_return_view);
        western_lunar_return_view = std::move(next_lunar_return_view);
        western_transit_view = std::move(next_transit_view);
        western_mundane_chart_view =
            std::move(next_mundane_chart_view);
        western_progression_view = std::move(next_progression_view);
        western_tertiary_view = std::move(next_tertiary_view);
        western_tertiary_ii_view = std::move(next_tertiary_ii_view);
        western_composite_view = std::move(next_composite_view);
        western_davison_view = std::move(next_davison_view);
        western_marks_view = std::move(next_marks_view);
        western_relationship_view = std::move(next_relationship_view);
        western_solar_arc_view = std::move(next_solar_arc_view);
        western_comparison_view = std::move(next_comparison_view);
        western_firdaria_view = std::move(next_firdaria_view);
        western_profection_view =
            std::move(next_profection_view);
        western_medieval_profection_view =
            std::move(next_medieval_profection_view);
        western_medieval_profection_points_view =
            std::move(next_medieval_profection_points_view);
        western_zodiacal_releasing_view =
            std::move(next_zodiacal_releasing_view);
        western_decennials_view =
            std::move(next_decennials_view);
        if (parsed->time_given) {
            input_current.has_civil_time = true;
            input_current.civil_time_text =
                qizheng::app::format_civil_time(parsed->civil_time);
            input_current.time_basis = parsed->time_basis;
        } else if (!input_current.has_civil_time) {
            input_current.time_basis = parsed->time_basis;
        }
        if (parsed->local_time_given) {
            input_current.local_time_text =
                qizheng::app::format_civil_time(parsed->local_time);
            input_current.four_pillars = parsed->four_pillars;
        } else {
            input_current.local_time_text.clear();
            input_current.four_pillars.reset();
        }
        input_current.location = parsed->location;
        input_current.house_system = parsed->house_system;
        input_current.day_birth = parsed->day_birth;
        input_current.flow_age = parsed->flow_age;
        input_current.return_target_text =
            parsed->return_target_given
                ? qizheng::app::format_civil_time(
                      parsed->return_target)
                : std::string{};
        input_current.target_time_text =
            parsed->target_time_given
                ? qizheng::app::format_civil_time(
                      parsed->target_time)
                : std::string{};
        shell_views.qizheng = &*view;
        shell_views.western =
            western_view ? &*western_view : nullptr;
        shell_views.western_relocation =
            western_relocation_view
                ? &*western_relocation_view
                : nullptr;
        shell_views.input = &input_current;
        transit_search_current = {};
        shell_views.western_solar_return =
            western_solar_return_view
                ? &*western_solar_return_view
                : nullptr;
        shell_views.western_lunar_return =
            western_lunar_return_view
                ? &*western_lunar_return_view
                : nullptr;
        shell_views.western_transit =
            western_transit_view
                ? &*western_transit_view
                : nullptr;
        shell_views.western_mundane_chart =
            western_mundane_chart_view
                ? &*western_mundane_chart_view
                : nullptr;
        shell_views.western_progression =
            western_progression_view
                ? &*western_progression_view
                : nullptr;
        shell_views.western_tertiary =
            western_tertiary_view
                ? &*western_tertiary_view
                : nullptr;
        shell_views.western_tertiary_ii =
            western_tertiary_ii_view
                ? &*western_tertiary_ii_view
                : nullptr;
        shell_views.western_composite =
            western_composite_view
                ? &*western_composite_view
                : nullptr;
        shell_views.western_davison =
            western_davison_view
                ? &*western_davison_view
                : nullptr;
        shell_views.western_marks =
            western_marks_view
                ? &*western_marks_view
                : nullptr;
        shell_views.western_relationship =
            western_relationship_view
                ? &*western_relationship_view
                : nullptr;
        shell_views.western_solar_arc =
            western_solar_arc_view
                ? &*western_solar_arc_view
                : nullptr;
        shell_views.western_comparison =
            western_comparison_view
                ? &*western_comparison_view
                : nullptr;
        shell_views.firdaria =
            western_firdaria_view
                ? &*western_firdaria_view
                : nullptr;
        shell_views.profection =
            western_profection_view
                ? &*western_profection_view
                : nullptr;
        shell_views.medieval_profection =
            western_medieval_profection_view
                ? &*western_medieval_profection_view
                : nullptr;
        shell_views.medieval_profection_points =
            western_medieval_profection_points_view
                ? &*western_medieval_profection_points_view
                : nullptr;
        shell_views.zodiacal_releasing =
            western_zodiacal_releasing_view
                ? &*western_zodiacal_releasing_view
                : nullptr;
        shell_views.decennials =
            western_decennials_view
                ? &*western_decennials_view
                : nullptr;
        shell_state.input_error.clear();
        shell_state.input_open = false;
        shell_state.input_focus = -1;
        shell_state.input_apply_requested = false;
        shell_state.input_hovered_field = -1;
        shell_state.input_basis_hover = -1;
        shell_state.input_house_hover = -1;
        shell_state.input_day_hover = -1;
        shell_state.input_apply_hovered = false;
        shell_state.input_close_hovered = false;
    };

    auto apply_partner_input = [&]() {
        shell_state.partner_apply_requested = false;
        const qizheng::app::PartnerInputDraft draft =
            qizheng::app::shell_partner_input_draft(shell_state);
        const auto parsed =
            qizheng::app::parse_partner_input(draft);
        if (!parsed) {
            shell_state.partner_error = parsed.error();
            return;
        }
        PartnerSettings next_settings = partner_settings;
        next_settings.civil_basis = draft.time_basis;
        if (parsed->time_given) {
            next_settings.civil_time = parsed->time;
            next_settings.jd_tdb.reset();
            next_settings.jd_ut1.reset();
        } else if (!partner_input_current.time_jd_override) {
            next_settings.civil_time.reset();
            next_settings.jd_tdb.reset();
            next_settings.jd_ut1.reset();
        }
        next_settings.latitude_deg = parsed->latitude_deg;
        next_settings.longitude_deg = parsed->longitude_deg;
        qizheng::western::ChartRequest next_partner_request =
            partner_request;
        std::string error;
        if (!build_partner_request(western_request, next_settings,
                                   next_partner_request, error)) {
            shell_state.partner_error = error;
            return;
        }
        auto next_composite = build_composite_view(
            western_request, next_partner_request, footer_prefix,
            build_composite_options(
                composite_settings,
                western_request.options.house_system));
        auto next_davison = build_davison_view(
            western_request, next_partner_request, footer_prefix);
        auto next_marks = build_marks_view(
            western_request, next_partner_request, footer_prefix);
        auto next_relationship = build_relationship_view(
            western_request, next_partner_request, footer_prefix);
        auto next_comparison = build_comparison_view(
            western_request, next_partner_request, footer_prefix);
        partner_settings = std::move(next_settings);
        partner_request = std::move(next_partner_request);
        fill_partner_input_current(partner_settings,
                                   partner_input_current);
        fill_composite_input_current(
            composite_settings, western_request.location,
            partner_request.location, composite_input_current);
        western_composite_view = std::move(next_composite);
        western_davison_view = std::move(next_davison);
        western_marks_view = std::move(next_marks);
        western_relationship_view = std::move(next_relationship);
        western_comparison_view = std::move(next_comparison);
        shell_views.western_composite =
            western_composite_view ? &*western_composite_view : nullptr;
        shell_views.western_davison =
            western_davison_view ? &*western_davison_view : nullptr;
        shell_views.western_marks =
            western_marks_view ? &*western_marks_view : nullptr;
        shell_views.western_relationship =
            western_relationship_view
                ? &*western_relationship_view
                : nullptr;
        shell_views.western_comparison =
            western_comparison_view
                ? &*western_comparison_view
                : nullptr;
        qizheng::app::close_partner_panel(shell_state);
    };

    auto apply_partner_clear_jd = [&]() {
        shell_state.partner_clear_jd_requested = false;
        PartnerSettings next_settings = partner_settings;
        next_settings.civil_time.reset();
        next_settings.jd_tdb.reset();
        next_settings.jd_ut1.reset();
        qizheng::western::ChartRequest next_partner_request =
            partner_request;
        std::string error;
        if (!build_partner_request(western_request, next_settings,
                                   next_partner_request, error)) {
            shell_state.partner_error = error;
            return;
        }
        auto next_composite = build_composite_view(
            western_request, next_partner_request, footer_prefix,
            build_composite_options(
                composite_settings,
                western_request.options.house_system));
        auto next_davison = build_davison_view(
            western_request, next_partner_request, footer_prefix);
        auto next_marks = build_marks_view(
            western_request, next_partner_request, footer_prefix);
        auto next_relationship = build_relationship_view(
            western_request, next_partner_request, footer_prefix);
        auto next_comparison = build_comparison_view(
            western_request, next_partner_request, footer_prefix);
        partner_settings = std::move(next_settings);
        partner_request = std::move(next_partner_request);
        fill_partner_input_current(partner_settings,
                                   partner_input_current);
        fill_composite_input_current(
            composite_settings, western_request.location,
            partner_request.location, composite_input_current);
        western_composite_view = std::move(next_composite);
        western_davison_view = std::move(next_davison);
        western_marks_view = std::move(next_marks);
        western_relationship_view = std::move(next_relationship);
        western_comparison_view = std::move(next_comparison);
        shell_views.western_composite =
            western_composite_view ? &*western_composite_view : nullptr;
        shell_views.western_davison =
            western_davison_view ? &*western_davison_view : nullptr;
        shell_views.western_marks =
            western_marks_view ? &*western_marks_view : nullptr;
        shell_views.western_relationship =
            western_relationship_view
                ? &*western_relationship_view
                : nullptr;
        shell_views.western_comparison =
            western_comparison_view
                ? &*western_comparison_view
                : nullptr;
        shell_state.partner_time_jd_override = false;
        shell_state.partner_error.clear();
        if (!shell_state.partner_edits.empty() &&
            shell_state.partner_edits[0]) {
            (void)shell_state.partner_edits[0]->set_text("");
            (void)shell_state.partner_edits[0]->set_selection(0, 0);
        }
    };

    auto apply_composite_input = [&]() {
        shell_state.composite_apply_requested = false;
        const qizheng::app::CompositeInputDraft draft =
            qizheng::app::shell_composite_input_draft(shell_state);
        const auto parsed =
            qizheng::app::parse_composite_input(draft);
        if (!parsed) {
            shell_state.composite_error = parsed.error();
            return;
        }
        CompositeSettings next_settings = composite_settings;
        next_settings.use_reference_place =
            parsed->use_reference_place;
        next_settings.reference_location =
            parsed->reference_location;
        auto next_composite_view = build_composite_view(
            western_request, partner_request, footer_prefix,
            build_composite_options(
                next_settings,
                western_request.options.house_system));
        composite_settings = std::move(next_settings);
        fill_composite_input_current(
            composite_settings, western_request.location,
            partner_request.location, composite_input_current);
        western_composite_view = std::move(next_composite_view);
        shell_views.western_composite =
            western_composite_view ? &*western_composite_view : nullptr;
        qizheng::app::close_composite_panel(shell_state);
    };

    auto apply_transit_search = [&]() {
        shell_state.transit_search_apply_requested = false;
        const qizheng::app::ChartKind kind = shell_state.kind;
        const bool solar_arc =
            kind == qizheng::app::ChartKind::WesternSolarArc;
        const bool progression =
            kind == qizheng::app::ChartKind::WesternProgression;
        const qizheng::app::TransitSearchMode search_mode =
            qizheng::app::chart_search_mode(kind);
        const qizheng::app::TransitSearchDraft draft =
            qizheng::app::shell_transit_search_draft(shell_state);
        const auto parsed =
            qizheng::app::parse_transit_search_input(
                draft, input_current.time_basis);
        if (!parsed) {
            shell_state.transit_search_error = parsed.error();
            return;
        }
        if (shell_views.western == nullptr) {
            shell_state.transit_search_error =
                solar_arc
                    ? "本命盘当前不可用，无法搜索太阳弧相位"
                    : (progression
                           ? "本命盘当前不可用，无法搜索推运相位"
                           : "本命盘当前不可用，无法搜索流年相位");
            return;
        }
        const auto result =
            solar_arc
                ? qizheng::app::make_solar_arc_search_result(
                      *ephemeris, shell_views.western->chart, *parsed)
                : (progression
                       ? qizheng::app::make_progression_search_result(
                             *ephemeris, shell_views.western->chart,
                             *parsed)
                       : qizheng::app::make_transit_search_result(
                             *ephemeris, shell_views.western->chart,
                             *parsed));
        if (!result) {
            shell_state.transit_search_error =
                (solar_arc
                     ? "太阳弧搜索失败："
                     : (progression ? "推运搜索失败："
                                    : "流年搜索失败：")) +
                result.error();
            return;
        }
        transit_search_current.has_result = true;
        transit_search_current.mode = search_mode;
        transit_search_current.start_text =
            qizheng::app::format_civil_time(parsed->start);
        transit_search_current.end_text =
            qizheng::app::format_civil_time(parsed->end);
        transit_search_current.time_basis = parsed->time_basis;
        transit_search_current.body_index = parsed->body_index;
        transit_search_current.summary = result->summary;
        transit_search_current.rows = result->rows;
        shell_state.transit_search_error.clear();
        shell_state.transit_search_page = 0;
    };

    auto apply_relationship_filter = [&]() {
        shell_state.relationship_filter_apply_requested = false;
        const qizheng::app::RelationshipFilter draft =
            qizheng::app::shell_relationship_filter_draft(shell_state);
        auto result =
            qizheng::app::make_western_relationship_view_model(
                *ephemeris, western_request, partner_request, draft);
        if (!result) {
            shell_state.relationship_filter_error =
                "关系盘筛选失败：" + result.error();
            return;
        }
        relationship_filter = draft;
        auto next_view = std::move(*result);
        next_view.footer = footer_prefix + next_view.footer;
        western_relationship_view = std::move(next_view);
        shell_views.western_relationship =
            &*western_relationship_view;
        qizheng::app::close_relationship_filter_panel(shell_state);
    };

    const bool snapshot = !options.snapshot.empty();
    std::vector<std::uint8_t> captured;
    std::uint32_t captured_width = 0;
    std::uint32_t captured_height = 0;
    std::atomic<bool> capture_done{false};
    bool capture_requested = false;
    bool capture_in_flight = false;
    bool draw_ok = true;
    std::unique_ptr<LapRuntime> lap_runtime;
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
        if (lap_runtime && lap_runtime->bridge != nullptr) {
            publish_lap_objects(lap_runtime->bridge, shell_state,
                                shell_views);
            (void)libliui_canvas_agency_sync(
                lap_runtime->bridge, canvas.native_handle());
        }
        if (window && !capture_in_flight) {
            bool requested = false;
            if (lap_runtime &&
                lap_runtime->frame_snapshot.take_want()) {
                auto maybe = window->capture_next(
                    [&lap_runtime, &capture_in_flight](
                        std::uint32_t width, std::uint32_t height,
                        std::span<const std::uint8_t> pixels) {
                        if (lap_runtime) {
                            lap_runtime->frame_snapshot.set_frame(
                                pixels.data(), width, height);
                        }
                        capture_in_flight = false;
                    });
                if (maybe) {
                    capture_in_flight = true;
                    requested = true;
                } else if (lap_runtime) {
                    lap_runtime->frame_snapshot.mark();
                }
            }
            if (!requested && snapshot && !capture_requested) {
                auto maybe = window->capture_next(
                    [&](std::uint32_t width, std::uint32_t height,
                        std::span<const std::uint8_t> pixels) {
                        captured.assign(pixels.begin(), pixels.end());
                        captured_width = width;
                        captured_height = height;
                        capture_done.store(true,
                                           std::memory_order_release);
                        capture_in_flight = false;
                    });
                capture_requested = maybe.has_value();
                if (capture_requested) {
                    capture_in_flight = true;
                } else {
                    print_libliui_error("请求捕获失败", maybe.error());
                    draw_ok = false;
                }
            }
        }
    };
    callbacks.close = [&] {
        (void)application->stop();
    };
    callbacks.key = [&](const libliui::core::KeyEvent& event) {
        const bool shell_consumed =
            qizheng::app::handle_shell_key(shell_state, event);
        if (shell_state.input_apply_requested) {
            apply_input();
        }
        if (shell_state.partner_apply_requested) {
            apply_partner_input();
        }
        if (shell_state.partner_clear_jd_requested) {
            apply_partner_clear_jd();
        }
        if (shell_state.composite_apply_requested) {
            apply_composite_input();
        }
        if (shell_state.transit_search_apply_requested) {
            apply_transit_search();
        }
        if (shell_state.relationship_filter_apply_requested) {
            apply_relationship_filter();
        }
        bool view_changed = false;
        if (!shell_consumed &&
            shell_state.kind == qizheng::app::ChartKind::Qizheng &&
            !shell_state.menu_open) {
            const bool four_pillars_active =
                input_current.four_pillars.has_value();
            const auto previous_hour =
                request.hour_branch;
            const bool chart_changed =
                qizheng::app::apply_chart_key(
                    event, request, !four_pillars_active);
            if (chart_changed &&
                request.hour_branch != previous_hour) {
                input_current.flow_age.reset();
            }
            bool rule_changed = false;
            if (!four_pillars_active) {
                rule_changed =
                    qizheng::app::apply_rule_key(event, rule_input);
            }
            view_changed = chart_changed || rule_changed;
            if (view_changed) {
                sync_input_current();
                if (!rebuild_view()) {
                    return;
                }
            }
        }
        if (!shell_consumed && !view_changed) {
            return;
        }
        if (window) {
            (void)window->request_frame();
        }
    };
    callbacks.pointer = [&](const libliui::core::PointerEvent& event) {
        const qizheng::app::ChartKind previous = shell_state.kind;
        if (!qizheng::app::handle_shell_pointer(shell_state, shell_views,
                                                event)) {
            return;
        }
        if (shell_state.input_apply_requested) {
            apply_input();
        }
        if (shell_state.partner_apply_requested) {
            apply_partner_input();
        }
        if (shell_state.partner_clear_jd_requested) {
            apply_partner_clear_jd();
        }
        if (shell_state.composite_apply_requested) {
            apply_composite_input();
        }
        if (shell_state.transit_search_apply_requested) {
            apply_transit_search();
        }
        if (shell_state.relationship_filter_apply_requested) {
            apply_relationship_filter();
        }
        if (window && shell_state.kind != previous) {
            (void)window->set_title(window_title(shell_state.kind));
        }
        if (window) {
            (void)window->request_frame();
        }
    };
    callbacks.text_input = [&](const libliui::core::TextInputEvent& event) {
        if (shell_state.composite_open &&
            shell_state.composite_focus >= 0 &&
            shell_state.composite_focus <
                static_cast<int>(shell_state.composite_edits.size())) {
            auto& edit = shell_state.composite_edits[
                static_cast<std::size_t>(
                    shell_state.composite_focus)];
            if (!edit) {
                return;
            }
            auto result = edit->apply_text_input(event);
            if (!result) {
                shell_state.composite_error =
                    "写入组合盘宫头文本失败";
            } else if (*result) {
                shell_state.composite_error.clear();
            }
            if (window) {
                (void)window->request_frame();
            }
            return;
        }
        if (shell_state.transit_search_open &&
            shell_state.transit_search_focus >= 0 &&
            shell_state.transit_search_focus <
                static_cast<int>(
                    shell_state.transit_search_edits.size())) {
            auto& edit = shell_state.transit_search_edits[
                static_cast<std::size_t>(
                    shell_state.transit_search_focus)];
            if (!edit) {
                return;
            }
            auto result = edit->apply_text_input(event);
            if (!result) {
                shell_state.transit_search_error =
                    "写入搜索文本失败";
            } else if (*result) {
                shell_state.transit_search_error.clear();
            }
            if (window) {
                (void)window->request_frame();
            }
            return;
        }
        if (shell_state.partner_open &&
            shell_state.partner_focus >= 0 &&
            shell_state.partner_focus <
                static_cast<int>(shell_state.partner_edits.size())) {
            auto& edit = shell_state.partner_edits[
                static_cast<std::size_t>(shell_state.partner_focus)];
            if (!edit) {
                return;
            }
            auto result = edit->apply_text_input(event);
            if (!result) {
                shell_state.partner_error = "写入第二盘文本失败";
            } else if (*result) {
                shell_state.partner_error.clear();
            }
            if (window) {
                (void)window->request_frame();
            }
            return;
        }
        if (!shell_state.input_open || shell_state.input_focus < 0 ||
            shell_state.input_focus >=
                static_cast<int>(shell_state.input_edits.size())) {
            return;
        }
        auto& edit = shell_state.input_edits[
            static_cast<std::size_t>(shell_state.input_focus)];
        if (!edit) {
            return;
        }
        auto result = edit->apply_text_input(event);
        if (!result) {
            shell_state.input_error = "写入输入文本失败";
        } else if (*result) {
            shell_state.input_error.clear();
        }
        if (window) {
            (void)window->request_frame();
        }
    };

    auto created = Window::create(
        *application,
        Window::Options{.width = 1620, .height = 880,
                        .title = window_title(shell_state.kind)},
        std::move(callbacks));
    if (!created) {
        print_libliui_error("创建窗口失败", created.error());
        return 1;
    }
    window.emplace(std::move(*created));
    (void)window->set_app_id("qizheng");
    (void)window->set_decoration_mode(
        libliui::core::DecorationMode::server_side);
    (void)window->set_min_size(1280, 720);
    (void)window->request_frame();

    std::optional<LapPump> lap_pump;
    if (!options.agency_socket.empty()) {
        auto runtime = std::make_unique<LapRuntime>();
        runtime->window = &window;
        runtime->shell = &shell_state;
        runtime->views = &shell_views;
        runtime->apply_input = apply_input;
        runtime->apply_partner_input = apply_partner_input;
        runtime->apply_partner_clear_jd = apply_partner_clear_jd;
        runtime->apply_composite_input = apply_composite_input;
        runtime->apply_transit_search = apply_transit_search;
        runtime->apply_relationship_filter = apply_relationship_filter;

        libliui_agency_grant grant{};
        grant.struct_size = static_cast<std::uint32_t>(sizeof(grant));
        grant.profiles = LIBLIUI_AGENCY_PROFILE_AGENT;
        grant.capabilities =
            LIBLIUI_AGENCY_CAPABILITY_OBSERVE |
            LIBLIUI_AGENCY_CAPABILITY_ACT |
            LIBLIUI_AGENCY_CAPABILITY_INPUT |
            LIBLIUI_AGENCY_CAPABILITY_COMMAND |
            LIBLIUI_AGENCY_CAPABILITY_RENDER;
        libliui_agency_server_desc server_desc{};
        server_desc.struct_size =
            static_cast<std::uint32_t>(sizeof(server_desc));
        server_desc.socket_path = options.agency_socket.c_str();
        server_desc.grant = &grant;
        server_desc.max_clients = 4;
        libliui_agency_host_desc host_desc{};
        host_desc.struct_size =
            static_cast<std::uint32_t>(sizeof(host_desc));
        host_desc.app_name = "qizheng";
        host_desc.app_version = "0.1";
        host_desc.mode = LIBLIUI_AGENCY_MODE_LIVE;
        host_desc.server = &server_desc;
        host_desc.atspi_application_name = nullptr;
        if (libliui_agency_host_create(&host_desc, &runtime->host) !=
                LIBLIUI_RESULT_OK ||
            runtime->host == nullptr) {
            std::fprintf(stderr, "LAP host 创建失败\n");
            return 1;
        }
        libliui_agency_world* world =
            libliui_agency_host_world(runtime->host);
        if (world == nullptr) {
            std::fprintf(stderr, "LAP World 不可用\n");
            return 1;
        }
        runtime->world = world;
        libliui_canvas_agency_desc bridge_desc{};
        bridge_desc.struct_size =
            static_cast<std::uint32_t>(sizeof(bridge_desc));
        bridge_desc.id_prefix = "qizheng";
        if (libliui_canvas_agency_create(world, &bridge_desc,
                                         &runtime->bridge) !=
                LIBLIUI_RESULT_OK ||
            runtime->bridge == nullptr) {
            std::fprintf(stderr, "LAP Canvas 投影创建失败\n");
            return 1;
        }
        (void)libliui_agency_world_set_action_handler(
            world, lap_world_action, runtime.get());
        (void)libliui_agency_world_set_input_handler(
            world, lap_world_input, runtime.get());
        libliui_agency_command_desc command{};
        command.struct_size =
            static_cast<std::uint32_t>(sizeof(command));
        command.name = "chart.set_kind";
        command.description = "Set the active chart kind";
        command.arguments_json =
            R"({"type":"object","properties":{"kind":{"type":"string","enum":["qizheng","western"]}},"required":["kind"]})";
        command.example_json = R"({"kind":"western"})";
        if (libliui_agency_world_add_command(world, &command) !=
            LIBLIUI_RESULT_OK) {
            std::fprintf(stderr, "LAP 命令注册失败\n");
            return 1;
        }
        if (libliui_agency_world_add_command_result_handler(
                world, lap_command_result, runtime.get(),
                &runtime->command_token) != LIBLIUI_RESULT_OK) {
            std::fprintf(stderr, "LAP 命令回调注册失败\n");
            return 1;
        }
        if (!runtime->frame_snapshot.attach(world)) {
            std::fprintf(stderr, "LAP 渲染回调注册失败\n");
            return 1;
        }
        runtime->frame_snapshot.set_refresh([&window] {
            if (window) {
                (void)window->request_frame();
            }
        });
        lap_runtime = std::move(runtime);
        lap_pump.emplace();
        lap_pump->start(*application, lap_runtime.get());
    }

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
    if (lap_pump) {
        lap_pump.reset();
    }
    if (lap_runtime) {
        lap_runtime.reset();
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
