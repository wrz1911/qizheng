#include "qizheng/ayanamsa.hpp"

#include <cmath>
#include <numbers>
#include <string>

#include "tyme/core/nutation2000b.h"

namespace qizheng {
namespace {

constexpr double kJ2000 = 2451545.0;
constexpr double kDaysPerCentury = 36525.0;
constexpr double kPi = std::numbers::pi;

/// Besselian epoch B1950.0，Fagan/Bradley 的 SVP 参考历元。
constexpr double kJdB1950 = 2433282.42345905;

/// B1950.0 的 SVP 335°57′28″.64 等价于 ayanamsa 24°02′31″.36。
constexpr double kFaganBradleyB1950Deg =
    24.0 + 2.0 / 60.0 + 31.36 / 3600.0;

/// Lahiri/Chitrapaksha 在 J2000.0 的官方锚定值 23°51′25″.53。
constexpr double kLahiriJ2000Deg =
    23.0 + 51.0 / 60.0 + 25.53 / 3600.0;

/// Krishnamurti（KP）在 J1900.0 的公开锚定值 22°21′50″。
constexpr double kJ1900 = 2415020.0;
constexpr double kKrishnamurtiJ1900Deg =
    22.0 + 21.0 / 60.0 + 50.0 / 3600.0;

/// Raman 在 J1912.0 的公开锚定值 21°11′29″。
constexpr double kJ1912 = 2419403.0;
constexpr double kRamanJ1912Deg =
    21.0 + 11.0 / 60.0 + 29.0 / 3600.0;

/// Yukteshwar 在 1894 年春分（1894-03-20 14:59 TT，Meeus 春分公式与
/// 历史天文历一致）的公开锚定值 20°54′36″；部分版本记作 1893 年。
constexpr double kYukteshwarEquinox1894 = 2412908.124575;
constexpr double kYukteshwarDeg =
    20.0 + 54.0 / 60.0 + 36.0 / 3600.0;

/// Usha/Shashi 在 J1900.0（JD 2415020.0 TT）的公开锚定值 18°39′39″.46；
/// 来源：Usha & Shashi《Hindu Astrological Calculations》(1978)，经
/// Swiss Ephemeris 公开文档转述为 18°39'39.46 于 1900-01-01。
constexpr double kUshaShashiJ1900Deg =
    18.0 + 39.0 / 60.0 + 39.46 / 3600.0;

/// DeLuce 的零 ayanamsa 锚点：1 Jan 1 BCE（儒略历，天文年 0）0h，
/// JD 1721057.5 TT，锚点值 0°；Robert DeLuce《Constellational
/// Astrology》1963 p.5；Swiss Ephemeris 2.09 后按该历元零值 + 标准岁差。
constexpr double kDeLuceZeroEpoch = 1721057.5;

/// Hipparchos 的公开锚点：JD 1674484.0 TT（约公元前 128 年）的
/// ayanamsa −9°20′（−9.33333°）；Swiss Ephemeris 公开 ayanamsa 表的
/// `Hipparchos` 行。按 P03 传播，负值经 `[0, 360)` 归一化。
constexpr double kHipparchosEpoch = 1674484.0;
constexpr double kHipparchosDeg = -9.33333;

/// Sassanian 的零 ayanamsa 锚点：JD 1927135.8747793 TT（约公元 564 年
/// 3 月 18 日）的 0°；Swiss Ephemeris 公开 ayanamsa 表的 `Sassanian`
/// 行。按 P03 传播。
constexpr double kSassanianZeroEpoch = 1927135.8747793;

/// Babylonian/Britton 的公开锚点：1 Jan 1 BCE（儒略历，天文年 0；
/// JD 1721057.5 TT）的 ayanamsa −3.2°（John P. Britton 2010 论文；
/// Swiss Ephemeris 公开 ayanamsa 表的 `Babylonian/Britton` 行），按 P03
/// 传播；负值经归一化到 `[0, 360)`。
constexpr double kBabylonianBrittonEpoch = 1721057.5;
constexpr double kBabylonianBrittonDeg = -3.2;

/// Vettius Valens 的公开锚点：1 Jan 150 CE（儒略历；JD 1775845.5 TT）的
/// ayanamsa −2.9422°（Swiss Ephemeris 公开 ayanamsa 表的
/// `Vettius Valens` 行，注明由 Holden 1995 p.12 的 Valens 历元导出），
/// 按 P03 传播；负值经归一化到 `[0, 360)`。
constexpr double kVettiusValensEpoch = 1775845.5;
constexpr double kVettiusValensDeg = -2.9422;

/// 499 CE 印度零 ayanamsa 体系的公开锚点：21 Mar 499 CE（mean equinox of
/// date，Ujjain 近正午；JD 1903396.8128654 TT）的 0°（Swiss Ephemeris 公开
/// ayanamsa 表的 `Suryasiddhanta` 行），按 P03 传播。
constexpr double kSuryasiddhantaEpoch = 1903396.8128654;
/// 同一历元的 mean Sun 锚点（−0.21463395°；Swiss 表
/// `Suryasiddhanta, mean Sun` 行）。
constexpr double kSuryasiddhantaMeanSunDeg = -0.21463395;

/// Aryabhata 的公开锚点：21 Mar 499 CE（UT 6:56:55.57，JD 1903396.7895321
/// TT）的 0°（Swiss Ephemeris 公开 ayanamsa 表的 `Aryabhata` 行）。
constexpr double kAryabhataEpoch = 1903396.7895321;
/// 同一历元的 mean Sun 锚点（−0.23763238°；Swiss 表 `Aryabhata, mean Sun`
/// 行）。
constexpr double kAryabhataMeanSunDeg = -0.23763238;

/// SS Revati 的公开锚点：同 Suryasiddhanta 历元的 −0.79167046°（Revati/
/// ζ Psc 极黄经 359°50′；Swiss 表 `SS Revati` 行）。
constexpr double kSuryasiddhantaRevatiDeg = -0.79167046;
/// SS Citra 的公开锚点：同 Suryasiddhanta 历元的 2.11070444°（Citra/Spica
/// 极黄经 180°；Swiss 表 `SS Citra` 行）。
constexpr double kSuryasiddhantaCitraDeg = 2.11070444;

/// 巴比伦黄道零点重建的公开锚点：JD 1684532.5 TT（约公元前 530 年；Swiss
/// Ephemeris 公开 ayanamsa 表的 `Babylonian/Kugler 1`、`...Kugler 2`、
/// `...Kugler 3`、`...Huber` 与 `...Aldebaran = 15 Tau` 行），按 P03 传播。
constexpr double kBabylonianKuglerEpoch = 1684532.5;
constexpr double kBabylonianKugler1Deg = -5.66667;
constexpr double kBabylonianKugler2Deg = -4.26667;
constexpr double kBabylonianKugler3Deg = -3.41667;
/// P. Huber, "Über den Nullpunkt der babylonischen Ekliptik", Centaurus 5
/// (1958) p.192–208；Swiss Ephemeris 公开 ayanamsa 表 `Babylonian/Huber` 行。
constexpr double kBabylonianHuberDeg = -4.46667;
/// `Babylonian/Eta Piscium` 的公开锚点：JD 1673941 TT 的 −5.079167°（η Psc
/// 上中天时为黄道零点；Swiss 表同名行）。
constexpr double kBabylonianEtaPisciumEpoch = 1673941.0;
constexpr double kBabylonianEtaPisciumDeg = -5.079167;
/// `Babylonian/Aldebaran = 15 Tau` 的公开锚点：JD 1684532.5 TT 的
/// −4.44138598°（公元前 100 年 Aldebaran 位于金牛 15°；Swiss 表同名行）。
constexpr double kBabylonianAldebaranDeg = -4.44138598;

/// J2000/J1900/B1950 的零 ayanamsa 锚点（Swiss Ephemeris 公开 ayanamsa 表
/// 的同名行），按 P03 传播。
constexpr double kB1950Epoch = 2433282.42345905;

/// Aryabhata 522 的零 ayanamsa 锚点：JD 1911797.740782065 TT（Kali 3623 =
/// 522 CE，Ujjain，Kali 午夜与 Suryasiddhanta 年长；Swiss 表
/// `Aryabhata 522` 行），按 P03 传播。
constexpr double kAryabhata522Epoch = 1911797.740782065;

/// Lahiri 1940 的公开锚点：J1900.0（JD 2415020.0 TT）的 22.44597222°
/// （《Panchanga Darpan》；Swiss 表 `Lahiri 1940` 行），按 P03 传播；不使用
/// 其 Newcomb 多项式。
constexpr double kLahiri1940Deg = 22.44597222;

/// Lahiri VP285 的零 ayanamsa 锚点：JD 1825235.2458513028 TT（285 CE mean
/// sun 入白羊；Swiss 表 `Lahiri VP285` 行），按 P03 传播。
constexpr double kLahiriVP285Epoch = 1825235.2458513028;

/// Krishnamurti-Senthilathiban 的零 ayanamsa 锚点：JD 1827424.752255678 TT
/// （mean equinox 291；D. Senthilathiban 2019；Swiss 表
/// `Krishnamurti-Senthilathiban` 行），按 P03 传播。
constexpr double kKrishnamurtiVP291Epoch = 1827424.752255678;

/// Lahiri ICRC 的公开锚点：JD 2435553.5 TT（1956）的 23.25° −
/// 0.00464207°（Swiss 表 `Lahiri ICRC` 行），按 P03 传播；不使用其 Newcomb
/// 多项式。
constexpr double kLahiriICRCEpoch = 2435553.5;
constexpr double kLahiriICRCDeg = 23.25 - 0.00464207;

/// Skydram (Mardyks) 的公开锚点：JD 2451079.734892 TT 的 30°（秋分与银道
/// 赤道/极对齐；Swiss 表 `Skydram (Mardyks)` 行），按 P03 传播。
constexpr double kSkydramEpoch = 2451079.734892;
constexpr double kSkydramDeg = 30.0;

/// Galactic Equator (Fiorenza) 的公开锚点：JD 2451544.5 TT 的 25°（Swiss 表
/// `Galactic Equator (Fiorenza)` 行），按 P03 传播。
constexpr double kFiorenzaEpoch = 2451544.5;
constexpr double kFiorenzaDeg = 25.0;

/// Djwhal Khul 的公开锚点：J1900.0（JD 2415020.0 TT）的 360° −
/// 333.0369024° = 26.9630976°（Graham Dawson 的 Djwhal Khool 口径：
/// 宝瓶座岁差进入 2117-07-01；Swiss Ephemeris 公开 ayanamsa 表
/// `Djwhal Khul` 行），按 P03 传播。
constexpr double kDjwhalKhulDeg = 360.0 - 333.0369024;

/// J.N. Bhasin 的公开锚点：J1900.0（JD 2415020.0 TT）的 360° − 338.634444°
/// = 21.365556°（Swiss Ephemeris 公开 ayanamsa 表 `J.N. Bhasin` 行），按
/// P03 传播。
constexpr double kJNBhasinDeg = 360.0 - 338.634444;

[[nodiscard]] double normalize_degrees(double degrees) noexcept {
    double normalized = std::fmod(degrees, 360.0);
    if (normalized < 0.0) {
        normalized += 360.0;
    }
    return normalized;
}

/// IAU 2006（P03）总进动黄经 p_A（度），T 为 J2000 起的儒略世纪（TT）。
/// 系数取自 Capitaine, Wallace & Chapront (2003), A&A 412, 567, eq. 39。
[[nodiscard]] double general_precession_deg(double jd_tt) noexcept {
    const double t = (jd_tt - kJ2000) / kDaysPerCentury;
    const double arcsec =
        t * (5028.796195 +
             t * (1.1054348 +
                  t * (0.00007964 +
                       t * (-0.000023857 + t * (-3.83e-8)))));
    return arcsec / 3600.0;
}

struct Anchor {
    double jd_tt = kJ2000;
    double degrees = 0.0;
};

[[nodiscard]] bool anchor_for(AyanamsaSystem system,
                              Anchor& anchor) noexcept {
    switch (system) {
        case AyanamsaSystem::FaganBradley:
            anchor = Anchor{kJdB1950, kFaganBradleyB1950Deg};
            return true;
        case AyanamsaSystem::Lahiri:
            anchor = Anchor{kJ2000, kLahiriJ2000Deg};
            return true;
        case AyanamsaSystem::Krishnamurti:
            anchor = Anchor{kJ1900, kKrishnamurtiJ1900Deg};
            return true;
        case AyanamsaSystem::Raman:
            anchor = Anchor{kJ1912, kRamanJ1912Deg};
            return true;
        case AyanamsaSystem::Yukteshwar:
            anchor = Anchor{kYukteshwarEquinox1894,
                            kYukteshwarDeg};
            return true;
        case AyanamsaSystem::UshaShashi:
            anchor = Anchor{kJ1900, kUshaShashiJ1900Deg};
            return true;
        case AyanamsaSystem::DeLuce:
            anchor = Anchor{kDeLuceZeroEpoch, 0.0};
            return true;
        case AyanamsaSystem::Hipparchos:
            anchor = Anchor{kHipparchosEpoch, kHipparchosDeg};
            return true;
        case AyanamsaSystem::Sassanian:
            anchor = Anchor{kSassanianZeroEpoch, 0.0};
            return true;
        case AyanamsaSystem::BabylonianBritton:
            anchor = Anchor{kBabylonianBrittonEpoch,
                            kBabylonianBrittonDeg};
            return true;
        case AyanamsaSystem::VettiusValens:
            anchor = Anchor{kVettiusValensEpoch,
                            kVettiusValensDeg};
            return true;
        case AyanamsaSystem::Suryasiddhanta:
            anchor = Anchor{kSuryasiddhantaEpoch, 0.0};
            return true;
        case AyanamsaSystem::SuryasiddhantaMeanSun:
            anchor = Anchor{kSuryasiddhantaEpoch,
                            kSuryasiddhantaMeanSunDeg};
            return true;
        case AyanamsaSystem::Aryabhata:
            anchor = Anchor{kAryabhataEpoch, 0.0};
            return true;
        case AyanamsaSystem::AryabhataMeanSun:
            anchor = Anchor{kAryabhataEpoch,
                            kAryabhataMeanSunDeg};
            return true;
        case AyanamsaSystem::SSRevati:
            anchor = Anchor{kSuryasiddhantaEpoch,
                            kSuryasiddhantaRevatiDeg};
            return true;
        case AyanamsaSystem::SSCitra:
            anchor = Anchor{kSuryasiddhantaEpoch,
                            kSuryasiddhantaCitraDeg};
            return true;
        case AyanamsaSystem::BabylonianKugler1:
            anchor = Anchor{kBabylonianKuglerEpoch,
                            kBabylonianKugler1Deg};
            return true;
        case AyanamsaSystem::BabylonianKugler2:
            anchor = Anchor{kBabylonianKuglerEpoch,
                            kBabylonianKugler2Deg};
            return true;
        case AyanamsaSystem::BabylonianKugler3:
            anchor = Anchor{kBabylonianKuglerEpoch,
                            kBabylonianKugler3Deg};
            return true;
        case AyanamsaSystem::BabylonianHuber:
            anchor = Anchor{kBabylonianKuglerEpoch,
                            kBabylonianHuberDeg};
            return true;
        case AyanamsaSystem::BabylonianEtaPiscium:
            anchor = Anchor{kBabylonianEtaPisciumEpoch,
                            kBabylonianEtaPisciumDeg};
            return true;
        case AyanamsaSystem::BabylonianAldebaran:
            anchor = Anchor{kBabylonianKuglerEpoch,
                            kBabylonianAldebaranDeg};
            return true;
        case AyanamsaSystem::J2000:
            anchor = Anchor{kJ2000, 0.0};
            return true;
        case AyanamsaSystem::J1900:
            anchor = Anchor{kJ1900, 0.0};
            return true;
        case AyanamsaSystem::B1950:
            anchor = Anchor{kB1950Epoch, 0.0};
            return true;
        case AyanamsaSystem::Aryabhata522:
            anchor = Anchor{kAryabhata522Epoch, 0.0};
            return true;
        case AyanamsaSystem::Lahiri1940:
            anchor = Anchor{kJ1900, kLahiri1940Deg};
            return true;
        case AyanamsaSystem::LahiriVP285:
            anchor = Anchor{kLahiriVP285Epoch, 0.0};
            return true;
        case AyanamsaSystem::KrishnamurtiVP291:
            anchor = Anchor{kKrishnamurtiVP291Epoch, 0.0};
            return true;
        case AyanamsaSystem::LahiriICRC:
            anchor = Anchor{kLahiriICRCEpoch,
                            kLahiriICRCDeg};
            return true;
        case AyanamsaSystem::SkydramMardyks:
            anchor = Anchor{kSkydramEpoch, kSkydramDeg};
            return true;
        case AyanamsaSystem::GalacticEquatorFiorenza:
            anchor = Anchor{kFiorenzaEpoch, kFiorenzaDeg};
            return true;
        case AyanamsaSystem::DjwhalKhul:
            anchor = Anchor{kJ1900, kDjwhalKhulDeg};
            return true;
        case AyanamsaSystem::JNBhasin:
            anchor = Anchor{kJ1900, kJNBhasinDeg};
            return true;
    }
    return false;
}

[[nodiscard]] bool valid_kind(AyanamsaKind kind) noexcept {
    switch (kind) {
        case AyanamsaKind::Mean:
        case AyanamsaKind::True:
            return true;
    }
    return false;
}

/// IAU 2000B 黄经章动 Δψ（度）。与星历和时间转换使用同一章动模型。
[[nodiscard]] double nutation_longitude_deg(double jd_tt) noexcept {
    const double t = (jd_tt - kJ2000) / kDaysPerCentury;
    double dpsi = 0.0;
    double deps = 0.0;
    tyme::nutation2000b::compute(t, dpsi, deps);
    return dpsi * 180.0 / kPi;
}

/// 以任意锚点（参考 TT、平 ayanamsa 度）计算目标 ayanamsa；
/// 传播与章动模型与系统重载相同。
[[nodiscard]] std::expected<double, std::string>
from_anchor(double jd_tt, double anchor_jd_tt,
            double anchor_degrees, AyanamsaKind kind) {
    if (!std::isfinite(jd_tt)) {
        return std::unexpected("ayanamsa jd_tt must be finite");
    }
    if (!std::isfinite(anchor_jd_tt)) {
        return std::unexpected(
            "ayanamsa anchor jd_tt must be finite");
    }
    if (!std::isfinite(anchor_degrees)) {
        return std::unexpected(
            "ayanamsa anchor ayanamsa_deg must be finite");
    }
    if (!valid_kind(kind)) {
        return std::unexpected("ayanamsa kind is invalid");
    }
    double value =
        anchor_degrees + general_precession_deg(jd_tt) -
        general_precession_deg(anchor_jd_tt);
    if (kind == AyanamsaKind::True) {
        value += nutation_longitude_deg(jd_tt);
    }
    return normalize_degrees(value);
}

}  // namespace

std::string_view ayanamsa_system_name(AyanamsaSystem system) noexcept {
    switch (system) {
        case AyanamsaSystem::FaganBradley:
            return "Fagan/Bradley";
        case AyanamsaSystem::Lahiri:
            return "Lahiri";
        case AyanamsaSystem::Krishnamurti:
            return "Krishnamurti";
        case AyanamsaSystem::Raman:
            return "Raman";
        case AyanamsaSystem::Yukteshwar:
            return "Yukteshwar";
        case AyanamsaSystem::UshaShashi:
            return "Usha/Shashi";
        case AyanamsaSystem::DeLuce:
            return "De Luce";
        case AyanamsaSystem::Hipparchos:
            return "Hipparchos";
        case AyanamsaSystem::Sassanian:
            return "Sassanian";
        case AyanamsaSystem::BabylonianBritton:
            return "Babylonian/Britton";
        case AyanamsaSystem::VettiusValens:
            return "Vettius Valens";
        case AyanamsaSystem::Suryasiddhanta:
            return "Suryasiddhanta";
        case AyanamsaSystem::SuryasiddhantaMeanSun:
            return "Suryasiddhanta, mean Sun";
        case AyanamsaSystem::Aryabhata:
            return "Aryabhata";
        case AyanamsaSystem::AryabhataMeanSun:
            return "Aryabhata, mean Sun";
        case AyanamsaSystem::SSRevati:
            return "SS Revati";
        case AyanamsaSystem::SSCitra:
            return "SS Citra";
        case AyanamsaSystem::BabylonianKugler1:
            return "Babylonian/Kugler 1";
        case AyanamsaSystem::BabylonianKugler2:
            return "Babylonian/Kugler 2";
        case AyanamsaSystem::BabylonianKugler3:
            return "Babylonian/Kugler 3";
        case AyanamsaSystem::BabylonianHuber:
            return "Babylonian/Huber";
        case AyanamsaSystem::BabylonianEtaPiscium:
            return "Babylonian/Eta Piscium";
        case AyanamsaSystem::BabylonianAldebaran:
            return "Babylonian/Aldebaran = 15 Tau";
        case AyanamsaSystem::J2000:
            return "J2000";
        case AyanamsaSystem::J1900:
            return "J1900";
        case AyanamsaSystem::B1950:
            return "B1950";
        case AyanamsaSystem::Aryabhata522:
            return "Aryabhata 522";
        case AyanamsaSystem::Lahiri1940:
            return "Lahiri 1940";
        case AyanamsaSystem::LahiriVP285:
            return "Lahiri VP285";
        case AyanamsaSystem::KrishnamurtiVP291:
            return "Krishnamurti-Senthilathiban";
        case AyanamsaSystem::LahiriICRC:
            return "Lahiri ICRC";
        case AyanamsaSystem::SkydramMardyks:
            return "Skydram (Mardyks)";
        case AyanamsaSystem::GalacticEquatorFiorenza:
            return "Galactic Equator (Fiorenza)";
        case AyanamsaSystem::DjwhalKhul:
            return "Djwhal Khul";
        case AyanamsaSystem::JNBhasin:
            return "J.N. Bhasin";
    }
    return {};
}

std::string_view ayanamsa_kind_name(AyanamsaKind kind) noexcept {
    switch (kind) {
        case AyanamsaKind::Mean:
            return "平";
        case AyanamsaKind::True:
            return "真";
    }
    return {};
}

std::expected<double, std::string>
ayanamsa_deg(double jd_tt, AyanamsaSystem system,
             AyanamsaKind kind) {
    if (!std::isfinite(jd_tt)) {
        return std::unexpected(
            "ayanamsa jd_tt must be finite");
    }
    Anchor anchor;
    if (!anchor_for(system, anchor)) {
        return std::unexpected("ayanamsa system is invalid");
    }
    return from_anchor(jd_tt, anchor.jd_tt, anchor.degrees,
                       kind);
}

std::expected<double, std::string>
ayanamsa_deg(double jd_tt, const AyanamsaAnchor& anchor,
             AyanamsaKind kind) {
    return from_anchor(jd_tt, anchor.jd_tt,
                       anchor.ayanamsa_deg, kind);
}

std::expected<double, std::string>
sidereal_longitude_deg(double tropical_longitude_deg, double jd_tt,
                       AyanamsaSystem system, AyanamsaKind kind) {
    if (!std::isfinite(tropical_longitude_deg)) {
        return std::unexpected(
            "sidereal longitude requires a finite tropical "
            "longitude");
    }
    const auto offset = ayanamsa_deg(jd_tt, system, kind);
    if (!offset) {
        return std::unexpected("sidereal longitude: " +
                               offset.error());
    }
    return normalize_degrees(tropical_longitude_deg - *offset);
}

std::expected<double, std::string>
tropical_longitude_deg(double sidereal_longitude_deg, double jd_tt,
                       AyanamsaSystem system, AyanamsaKind kind) {
    if (!std::isfinite(sidereal_longitude_deg)) {
        return std::unexpected(
            "tropical longitude requires a finite sidereal "
            "longitude");
    }
    const auto offset = ayanamsa_deg(jd_tt, system, kind);
    if (!offset) {
        return std::unexpected("tropical longitude: " +
                               offset.error());
    }
    return normalize_degrees(sidereal_longitude_deg + *offset);
}

std::expected<double, std::string>
sidereal_longitude_deg(double tropical_longitude_deg, double jd_tt,
                       const AyanamsaAnchor& anchor,
                       AyanamsaKind kind) {
    if (!std::isfinite(tropical_longitude_deg)) {
        return std::unexpected(
            "sidereal longitude requires a finite tropical "
            "longitude");
    }
    const auto offset = ayanamsa_deg(jd_tt, anchor, kind);
    if (!offset) {
        return std::unexpected("sidereal longitude: " +
                               offset.error());
    }
    return normalize_degrees(tropical_longitude_deg - *offset);
}

std::expected<double, std::string>
tropical_longitude_deg(double sidereal_longitude_deg, double jd_tt,
                       const AyanamsaAnchor& anchor,
                       AyanamsaKind kind) {
    if (!std::isfinite(sidereal_longitude_deg)) {
        return std::unexpected(
            "tropical longitude requires a finite sidereal "
            "longitude");
    }
    const auto offset = ayanamsa_deg(jd_tt, anchor, kind);
    if (!offset) {
        return std::unexpected("tropical longitude: " +
                               offset.error());
    }
    return normalize_degrees(sidereal_longitude_deg + *offset);
}

}  // namespace qizheng

namespace qizheng::western {

std::expected<SiderealChart, std::string>
sidereal_chart(const Chart& chart, AyanamsaSystem system,
               AyanamsaKind kind) {
    if (!std::isfinite(chart.request.jd_tt)) {
        return std::unexpected(
            "sidereal chart: jd_tt must be finite");
    }
    if (chart.request.options.sidereal.enabled) {
        return std::unexpected(
            "sidereal chart: input Chart is already marked "
            "sidereal");
    }
    const auto offset =
        ayanamsa_deg(chart.request.jd_tt, system, kind);
    if (!offset) {
        return std::unexpected(
            "sidereal chart: " + offset.error());
    }
    const auto before = ayanamsa_deg(
        chart.request.jd_tt - 0.5, system, kind);
    if (!before) {
        return std::unexpected(
            "sidereal chart: " + before.error());
    }
    const auto after = ayanamsa_deg(
        chart.request.jd_tt + 0.5, system, kind);
    if (!after) {
        return std::unexpected(
            "sidereal chart: " + after.error());
    }
    const double ayanamsa_speed =
        std::remainder(*after - *before, 360.0);
    const auto normalize = [](double value) {
        double result = std::fmod(value, 360.0);
        if (result < 0.0) {
            result += 360.0;
        }
        return result;
    };
    SiderealChart result{
        chart, system, kind, *offset, ayanamsa_speed};
    for (auto& body : result.chart.bodies) {
        if (!std::isfinite(
                body.ecliptic.longitude_deg)) {
            return std::unexpected(
                "sidereal chart: body longitude must be "
                "finite");
        }
        if (!std::isfinite(
                body.longitude_speed_deg_per_day)) {
            return std::unexpected(
                "sidereal chart: body speed must be finite");
        }
        body.ecliptic.longitude_deg = normalize(
            body.ecliptic.longitude_deg - *offset);
        const auto zodiac =
            zodiac_position(body.ecliptic.longitude_deg);
        if (!zodiac) {
            return std::unexpected(
                "sidereal chart: " + zodiac.error());
        }
        body.zodiac = *zodiac;
        body.longitude_speed_deg_per_day -=
            ayanamsa_speed;
        body.retrograde =
            body.longitude_speed_deg_per_day < 0.0;
    }
    if (!std::isfinite(
            result.chart.angles.ascendant_deg) ||
        !std::isfinite(
            result.chart.angles.midheaven_deg)) {
        return std::unexpected(
            "sidereal chart: angles must be finite");
    }
    result.chart.angles.ascendant_deg = normalize(
        result.chart.angles.ascendant_deg - *offset);
    result.chart.angles.midheaven_deg = normalize(
        result.chart.angles.midheaven_deg - *offset);
    for (double& cusp :
         result.chart.houses.cusp_longitudes_deg) {
        if (!std::isfinite(cusp)) {
            return std::unexpected(
                "sidereal chart: house cusps must be finite");
        }
        cusp = normalize(cusp - *offset);
    }
    result.chart.request.options.sidereal.enabled = true;
    result.chart.request.options.sidereal.system = system;
    result.chart.request.options.sidereal.kind = kind;
    return result;
}

std::expected<AnchoredSiderealChart, std::string>
sidereal_chart(const Chart& chart, const AyanamsaAnchor& anchor,
               AyanamsaKind kind) {
    if (!std::isfinite(chart.request.jd_tt)) {
        return std::unexpected(
            "sidereal chart: jd_tt must be finite");
    }
    if (chart.request.options.sidereal.enabled) {
        return std::unexpected(
            "sidereal chart: input Chart is already marked "
            "sidereal");
    }
    const auto offset =
        ayanamsa_deg(chart.request.jd_tt, anchor, kind);
    if (!offset) {
        return std::unexpected(
            "sidereal chart: " + offset.error());
    }
    const auto before = ayanamsa_deg(
        chart.request.jd_tt - 0.5, anchor, kind);
    if (!before) {
        return std::unexpected(
            "sidereal chart: " + before.error());
    }
    const auto after = ayanamsa_deg(
        chart.request.jd_tt + 0.5, anchor, kind);
    if (!after) {
        return std::unexpected(
            "sidereal chart: " + after.error());
    }
    const double ayanamsa_speed =
        std::remainder(*after - *before, 360.0);
    AnchoredSiderealChart result{
        chart, anchor, kind, *offset, ayanamsa_speed};
    for (auto& body : result.chart.bodies) {
        if (!std::isfinite(
                body.ecliptic.longitude_deg)) {
            return std::unexpected(
                "sidereal chart: body longitude must be "
                "finite");
        }
        if (!std::isfinite(
                body.longitude_speed_deg_per_day)) {
            return std::unexpected(
                "sidereal chart: body speed must be finite");
        }
        body.ecliptic.longitude_deg = normalize_degrees(
            body.ecliptic.longitude_deg - *offset);
        const auto zodiac =
            zodiac_position(body.ecliptic.longitude_deg);
        if (!zodiac) {
            return std::unexpected(
                "sidereal chart: " + zodiac.error());
        }
        body.zodiac = *zodiac;
        body.longitude_speed_deg_per_day -=
            ayanamsa_speed;
        body.retrograde =
            body.longitude_speed_deg_per_day < 0.0;
    }
    if (!std::isfinite(
            result.chart.angles.ascendant_deg) ||
        !std::isfinite(
            result.chart.angles.midheaven_deg)) {
        return std::unexpected(
            "sidereal chart: angles must be finite");
    }
    result.chart.angles.ascendant_deg = normalize_degrees(
        result.chart.angles.ascendant_deg - *offset);
    result.chart.angles.midheaven_deg = normalize_degrees(
        result.chart.angles.midheaven_deg - *offset);
    for (double& cusp :
         result.chart.houses.cusp_longitudes_deg) {
        if (!std::isfinite(cusp)) {
            return std::unexpected(
                "sidereal chart: house cusps must be finite");
        }
        cusp = normalize_degrees(cusp - *offset);
    }
    result.chart.request.options.sidereal.enabled = true;
    result.chart.request.options.sidereal.anchor = anchor;
    result.chart.request.options.sidereal.kind = kind;
    return result;
}

}  // namespace qizheng::western
