#pragma once

#include <cstdint>

namespace qizheng {

/// 恒星黄道（sidereal zodiac）使用的 ayanamsa 体系。
///
/// 三十五个体系都以公开定义的参考历元与 ayanamsa 值作为锚点，再用 IAU 2006
/// （P03）总进动黄经从锚点传播到目标日期：
/// - `FaganBradley`：B1950.0 的 SVP 335°57′28″.64（等价 ayanamsa
///   24°02′31″.36），取字面 1950 年定义；
/// - `Lahiri`：J2000.0 的官方值 23°51′25″.53；
/// - `Krishnamurti`（KP）：J1900.0（JD 2415020.0 TT）的公开锚点
///   22°21′50″，按 P03 传播；不使用 KP 文献的 Newcomb 线性年率，故与
///   部分 KP 软件在 2000 年附近可能有约 20″ 的差异。
/// - `Raman`：J1912.0（JD 2419403.0 TT）的公开锚点 21°11′29″，按 P03
///   传播；不使用 Raman 文献的自身线性年率，部分软件在 2000 年附近可能
///   有约 0.3′ 的差异。
/// - `Yukteshwar`：1894 年春分（JD 2412908.124575 TT）的公开锚点
///   20°54′36″（《The Holy Science》1920/1977 版；1949 年等部分版本与
///   研究文献记作 1893 年），按 P03 传播；不使用 Yukteshwar 文献自身的
///   54″/年线性岁差，故与按该年率或不同历元实现 Yukteshwar 的软件
///   在 2000 年附近可能有数角分的差异。
/// - `UshaShashi`：J1900.0（JD 2415020.0 TT；1900-01-01）的公开锚点
///   18°39′39″.46（Usha & Shashi《Hindu Astrological Calculations》1978，
///   经 Swiss Ephemeris 公开文档转述），按 P03 传播；部分实现以其他岁差
///   模型或历元计算，结果可能有小幅差异。
/// - `DeLuce`：1 Jan 1 BCE（儒略历，天文年 0；JD 1721057.5 TT）的零
///   ayanamsa 锚点（Robert DeLuce《Constellational Astrology》1963 p.5；
///   Swiss Ephemeris 公开文档说明其 2.09 版校正为从该历元零值用标准岁差
///   计算），按 P03 传播。
/// - `Hipparchos`：JD 1674484.0 TT 的公开锚点 −9°20′（−9.33333°；Swiss
///   Ephemeris 公开 ayanamsa 表的 `Hipparchos` 行），按 P03 传播；该锚点
///   为负 ayanamsa，按本库约定归一化到 `[0, 360)`（锚点 Mean 为
///   350°40′00″）。
/// - `Sassanian`：JD 1927135.8747793 TT（约公元 564 年 3 月 18 日）的零
///   ayanamsa 锚点（0°；Swiss Ephemeris 公开 ayanamsa 表的 `Sassanian`
///   行），按 P03 传播。
/// - `BabylonianBritton`：1 Jan 1 BCE（儒略历，天文年 0；JD 1721057.5 TT）
///   的公开锚点 −3.2°（John P. Britton, "Studies in Babylonian lunar theory:
///   part III. The introduction of the uniform zodiac", Arch. Hist. Exact Sci.
///   (2010) 64:617–663, p.630；Swiss Ephemeris 公开 ayanamsa 表的
///   `Babylonian/Britton` 行），按 P03 传播；负值按本库约定归一化到
///   `[0, 360)`（锚点 Mean 为 356°48′）。
/// - `VettiusValens`：1 Jan 150 CE（儒略历；JD 1775845.5 TT）的公开锚点
///   −2.9422°（Swiss Ephemeris 公开 ayanamsa 表的 `Vettius Valens` 行，
///   注明由 Holden 1995 p.12 的 Valens 历元导出，取月交点口径），按 P03
///  传播；负值按本库约定归一化到 `[0, 360)`（锚点 Mean 为 357°03′28″）。
/// - `Suryasiddhanta`：21 Mar 499 CE（mean equinox of date，Ujjain 近
///   正午；JD 1903396.8128654 TT）的零 ayanamsa 锚点（0°；Swiss
///   Ephemeris 公开 ayanamsa 表的 `Suryasiddhanta` 行），按 P03 传播。
/// - `SuryasiddhantaMeanSun`：同一历元（JD 1903396.8128654 TT）的公开
///   锚点 −0.21463395°（mean Sun 在该历元的真位置；Swiss Ephemeris 公开
///   ayanamsa 表的 `Suryasiddhanta, mean Sun` 行），按 P03 传播；负值
///   按本库约定归一化到 `[0, 360)`。
/// - `Aryabhata`：21 Mar 499 CE（UT 6:56:55.57，JD 1903396.7895321 TT）
///   的零 ayanamsa 锚点（0°；Swiss Ephemeris 公开 ayanamsa 表的
///   `Aryabhata` 行），按 P03 传播。
/// - `AryabhataMeanSun`：同一历元（JD 1903396.7895321 TT）的公开锚点
///   −0.23763238°（Swiss Ephemeris 公开 ayanamsa 表的 `Aryabhata,
///   mean Sun` 行），按 P03 传播；负值归一化到 `[0, 360)`。
/// - `SSRevati`：21 Mar 499 CE（JD 1903396.8128654 TT）的公开锚点
///   −0.79167046°（Revati/ζ Psc 极黄经 359°50′；Swiss Ephemeris 公开
///   ayanamsa 表的 `SS Revati` 行），按 P03 传播；负值归一化。
/// - `SSCitra`：21 Mar 499 CE（JD 1903396.8128654 TT）的公开锚点
///   2.11070444°（Citra/Spica 极黄经 180°；Swiss Ephemeris 公开 ayanamsa
///   表的 `SS Citra` 行），按 P03 传播。
/// - `BabylonianKugler1`：JD 1684532.5 TT（约公元前 530 年）的公开锚点
///   −5.66667°（Swiss Ephemeris 公开 ayanamsa 表的 `Babylonian/Kugler 1`
///   行），按 P03 传播；负值归一化到 `[0, 360)`。
/// - `BabylonianKugler2`：同历元的公开锚点 −4.26667°（Swiss Ephemeris
///   公开 ayanamsa 表的 `Babylonian/Kugler 2` 行），按 P03 传播；负值
///   归一化。
/// - `BabylonianKugler3`：同历元的公开锚点 −3.41667°（Swiss Ephemeris
///   公开 ayanamsa 表的 `Babylonian/Kugler 3` 行），按 P03 传播；负值
///   归一化。
/// - `BabylonianHuber`：JD 1684532.5 TT 的公开锚点 −4.46667°（P. Huber,
///   "Über den Nullpunkt der babylonischen Ekliptik", Centaurus 5 (1958)
///   p.192–208；Swiss Ephemeris 公开 ayanamsa 表的 `Babylonian/Huber`
///   行），按 P03 传播；负值归一化。
/// - `BabylonianEtaPiscium`：JD 1673941 TT 的公开锚点 −5.079167°（η Psc
///   上中天时为黄道零点；Swiss Ephemeris 公开 ayanamsa 表的
///   `Babylonian/Eta Piscium` 行），按 P03 传播；负值归一化。
/// - `BabylonianAldebaran`：JD 1684532.5 TT（公元前 100 年 Aldebaran 位于
///   金牛 15°）的公开锚点 −4.44138598°（Swiss Ephemeris 公开 ayanamsa 表
///   的 `Babylonian/Aldebaran = 15 Tau` 行），按 P03 传播；负值归一化。
/// - `J2000`：J2000.0（JD 2451545.0 TT）的零 ayanamsa 锚点（0°；Swiss
///   Ephemeris 公开 ayanamsa 表的 `J2000` 行），按 P03 传播。
/// - `J1900`：J1900.0（JD 2415020.0 TT）的零 ayanamsa 锚点（0°；Swiss
///   Ephemeris 公开 ayanamsa 表的 `J1900` 行），按 P03 传播。
/// - `B1950`：B1950.0（JD 2433282.42345905 TT）的零 ayanamsa 锚点（0°；
///   Swiss Ephemeris 公开 ayanamsa 表的 `B1950` 行），按 P03 传播。
/// - `Aryabhata522`：JD 1911797.740782065 TT（Kali 3623 = 522 CE，Ujjain，
///   Kali 午夜与 Suryasiddhanta 年长；Swiss Ephemeris 公开 ayanamsa 表的
///   `Aryabhata 522` 行）的零 ayanamsa 锚点（0°），按 P03 传播。
/// - `Lahiri1940`：J1900.0（JD 2415020.0 TT）的公开锚点 22.44597222°
///   （《Panchanga Darpan》；Swiss Ephemeris 公开 ayanamsa 表的
///   `Lahiri 1940` 行），按 P03 传播；不使用其 Newcomb 线性多项式。
/// - `LahiriVP285`：JD 1825235.2458513028 TT（285 CE mean sun 入白羊；
///   Swiss Ephemeris 公开 ayanamsa 表的 `Lahiri VP285` 行）的零 ayanamsa
///   锚点（0°），按 P03 传播。
/// - `KrishnamurtiVP291`：JD 1827424.752255678 TT（mean equinox 291；
///   D. Senthilathiban 2019；Swiss Ephemeris 公开 ayanamsa 表的
///   `Krishnamurti-Senthilathiban` 行）的零 ayanamsa 锚点（0°），按 P03
///   传播。
/// - `LahiriICRC`：JD 2435553.5 TT（1956，Calendar Reform Committee）的
///   公开锚点 23.25° − 0.00464207°（Swiss Ephemeris 公开 ayanamsa 表的
///   `Lahiri ICRC` 行），按 P03 传播；不使用其 Newcomb 多项式。
/// - `SkydramMardyks`：JD 2451079.734892 TT（秋分与银道赤道/极对齐；
///   R. Mardyks；Swiss Ephemeris 公开 ayanamsa 表的 `Skydram (Mardyks)`
///   行）的公开锚点 30°，按 P03 传播。
/// - `GalacticEquatorFiorenza`：JD 2451544.5 TT 的公开锚点 25°（N.A.
///   Fiorenza；Swiss Ephemeris 公开 ayanamsa 表的
///   `Galactic Equator (Fiorenza)` 行），按 P03 传播。
/// - `DjwhalKhul`：J1900.0（JD 2415020.0 TT）的公开锚点
///   `26.9630976°`（= 360° − 333.0369024°；Graham Dawson 的 “Djwhal Khool”
///   口径：宝瓶座岁差进入 2117-07-01；Swiss Ephemeris 公开 ayanamsa 表的
///   `Djwhal Khul` 行），按 P03 传播。
/// - `JNBhasin`：J1900.0（JD 2415020.0 TT）的公开锚点 `21.365556°`
///   （= 360° − 338.634444°；J.N. Bhasin；Swiss Ephemeris 公开 ayanamsa
///   表的 `J.N. Bhasin` 行），按 P03 传播。
enum class AyanamsaSystem : std::uint8_t {
    FaganBradley,
    Lahiri,
    Krishnamurti,
    Raman,
    Yukteshwar,
    UshaShashi,
    DeLuce,
    Hipparchos,
    Sassanian,
    BabylonianBritton,
    VettiusValens,
    Suryasiddhanta,
    SuryasiddhantaMeanSun,
    Aryabhata,
    AryabhataMeanSun,
    SSRevati,
    SSCitra,
    BabylonianKugler1,
    BabylonianKugler2,
    BabylonianKugler3,
    BabylonianHuber,
    BabylonianEtaPiscium,
    BabylonianAldebaran,
    J2000,
    J1900,
    B1950,
    Aryabhata522,
    Lahiri1940,
    LahiriVP285,
    KrishnamurtiVP291,
    LahiriICRC,
    SkydramMardyks,
    GalacticEquatorFiorenza,
    DjwhalKhul,
    JNBhasin,
};

/// ayanamsa 所对应的春分点：平春分点（不含章动）或真春分点。
///
/// `True` 在平值上加当前日期的 IAU 2000B 黄经章动 Δψ。若热带黄经来自
/// `apparent_geocentric_ecliptic` 等真位置，应使用 `True`；若输入是平
/// 黄经，则使用 `Mean`。这里只加黄经章动，不加方程差里除 Δψ 外的小项。
enum class AyanamsaKind : std::uint8_t {
    Mean,
    True,
};

/// 用户自定义 ayanamsa 锚点：参考 TT 儒略日与平 ayanamsa 值（度）。
///
/// `ayanamsa_deg` 视为参考时刻的平 ayanamsa（不含章动），由 IAU 2006
/// （P03）总进动黄经从锚点传播到目标日期；`AyanamsaKind::True` 时再在
/// 目标日期加 IAU 2000B 黄经章动。两项都须有限；`ayanamsa_deg` 不限制
/// 到 [0,360)，结果按 [0,360) 归一。
struct AyanamsaAnchor {
    double jd_tt = 2451545.0;
    double ayanamsa_deg = 0.0;
};

}  // namespace qizheng
