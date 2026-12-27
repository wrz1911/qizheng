#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <iterator>
#include <numbers>
#include <optional>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include "qizheng/ayanamsa.hpp"
#include "qizheng/geo.hpp"
#include "qizheng/sidereal.hpp"
#include "qizheng/western.hpp"

namespace {

double normalize_degrees(double degrees) {
    double normalized = std::fmod(degrees, 360.0);
    if (normalized < 0.0) {
        normalized += 360.0;
    }
    return normalized;
}

bool near_abs(double actual, double expected, double tolerance) {
    return std::abs(actual - expected) <= tolerance;
}

bool near_angle(double actual, double expected, double tolerance) {
    return near_abs(std::remainder(actual - expected, 360.0), 0.0,
                    tolerance);
}

struct OrientationReference {
    const char* label;
    double jd_ut1;
    double jd_tt;
    double gmst_deg;
    double gast_deg;
    double true_obliquity_deg;
};

// ERFA 2.0.1 gmst06/gst06a (IAU 2006/2000A) for sidereal time and
// obl06 + nut00b for true obliquity at the stated TT. qizheng uses IAU
// 2000B nutation; the GAST allowance covers the model difference and the
// omitted sub-milliarcsecond equation-of-equinoxes terms.
constexpr OrientationReference kOrientationReference[] = {
    {"J2000", 2451545.0000041095, 2451545.0007428704,
     280.462105886786333, 280.458555816781654, 23.437676824085482},
    {"2025", 2460889.0000007767, 2460889.0008007409,
     130.349899096039195, 130.350869892797391, 23.438422495570826},
};

struct HouseReference {
    const char* label;
    double jd_ut1;
    double jd_tt;
    double latitude_deg;
    double longitude_deg;
    double ascendant_deg;
    double midheaven_deg;
    std::array<double, qizheng::western::kHouseCount>
        placidus_cusps_deg;
};

// Swiss Ephemeris 2.10.03 houses_ex(..., b"P") at the stated UT1; only a
// development oracle, not a runtime dependency. The additional systems are
// kept in kAdditionalHouseReference below.
constexpr HouseReference kHouseReference[] = {
    {"J2000 51.5N 0E", 2451545.0000041095, 2451545.0007428704,
     51.5, 0.0, 24.290548683510, 279.612455993013,
     {24.290548683510, 61.163600965515, 82.031424032322,
      99.612455993013, 119.054962086002, 147.689668130548,
      204.290548683510, 241.163600965515, 262.031424032322,
      279.612455993013, 299.054962086002, 327.689668130548}},
    {"2025 Beijing", 2460889.0000007767, 2460889.0008007409,
     39.9042, 116.4074, 322.290970588487, 248.494214103037,
     {322.290970588487, 9.688494589898, 43.838170786767,
      68.494214103036, 89.699847025869, 112.076424987884,
      142.290970588487, 189.688494589898, 223.838170786767,
      248.494214103037, 269.699847025869, 292.076424987884}},
    {"2025 equator", 2460889.0000007767, 2460889.0008007409,
     0.0, 0.0, 222.799526854726, 127.935987094760,
     {222.799526854726, 251.861743836723, 279.513089599264,
      307.935987094760, 338.735958330358, 11.258913648270,
      42.799526854726, 71.861743836723, 99.513089599264,
      127.935987094760, 158.735958330358, 191.258913648270}},
    {"2025 60N 10W", 2460889.0000007767, 2460889.0008007409,
     60.0, -10.0, 198.842502692303, 118.246028856055,
     {198.842502692303, 223.226060914320, 256.063248943420,
      298.246028856055, 334.351723969871, 0.254846969853,
      18.842502692303, 43.226060914320, 76.063248943420,
      118.246028856055, 154.351723969871, 180.254846969853}},
    {"2025 Sydney", 2460889.0000007767, 2460889.0008007409,
     -33.8688, 151.2093, 9.753224409090, 280.628990884313,
     {9.753224409090, 37.487198161252, 68.161857264143,
      100.628990884313, 133.018576057777, 163.212050268278,
      189.753224409090, 217.487198161252, 248.161857264143,
      280.628990884313, 313.018576057777, 343.212050268278}},
    {"2025 65N 0E", 2460889.0000007767, 2460889.0008007409,
     65.0, 0.0, 202.642165597240, 127.935987094760,
     {202.642165597240, 226.170803418386, 259.400102882177,
      307.935987094760, 343.713234382999, 6.960192195192,
      22.642165597240, 46.170803418386, 79.400102882177,
      127.935987094760, 163.713234382999, 186.960192195192}},
};

struct AdditionalHouseReference {
    qizheng::western::HouseSystem system;
    const char* label;
    std::array<
        std::array<double, qizheng::western::kHouseCount>,
        std::size(kHouseReference)>
        cusps_deg;
};

// Development-time cusps from the same public house-system definitions at
// the six HouseReference cases above; only used to verify the independent
// spherical-geometry implementation, not a runtime dependency.
constexpr AdditionalHouseReference kAdditionalHouseReference[] = {
    {qizheng::western::HouseSystem::Porphyry, "Porphyry",
     {{
         {24.290548683510, 49.397851120011, 74.505153556512,
          99.612455993013, 134.505153556512, 169.397851120011,
          204.290548683510, 229.397851120011, 254.505153556512,
          279.612455993013, 314.505153556512, 349.397851120011},
         {322.290970588487, 357.692051760004, 33.093132931520,
          68.494214103036, 93.093132931520, 117.692051760004,
          142.290970588487, 177.692051760004, 213.093132931520,
          248.494214103037, 273.093132931520, 297.692051760004},
         {222.799526854726, 251.178346934737, 279.557167014749,
          307.935987094760, 339.557167014749, 11.178346934737,
          42.799526854726, 71.178346934737, 99.557167014749,
          127.935987094760, 159.557167014749, 191.178346934737},
         {198.842502692303, 231.977011413553, 265.111520134804,
          298.246028856055, 325.111520134804, 351.977011413553,
          18.842502692303, 51.977011413553, 85.111520134804,
          118.246028856055, 145.111520134804, 171.977011413553},
         {9.753224409090, 40.045146567497, 70.337068725905,
          100.628990884313, 130.337068725905, 160.045146567497,
          189.753224409090, 220.045146567497, 250.337068725905,
          280.628990884313, 310.337068725905, 340.045146567497},
         {202.642165597240, 237.740106096413, 272.838046595587,
          307.935987094760, 332.838046595587, 357.740106096413,
          22.642165597240, 57.740106096413, 92.838046595587,
          127.935987094760, 152.838046595587, 177.740106096413},
     }}},
    {qizheng::western::HouseSystem::Equal, "Equal",
     {{
         {24.290548683510, 54.290548683510, 84.290548683510,
          114.290548683510, 144.290548683510, 174.290548683510,
          204.290548683510, 234.290548683510, 264.290548683510,
          294.290548683510, 324.290548683510, 354.290548683510},
         {322.290970588487, 352.290970588487, 22.290970588487,
          52.290970588487, 82.290970588487, 112.290970588487,
          142.290970588487, 172.290970588487, 202.290970588487,
          232.290970588487, 262.290970588487, 292.290970588487},
         {222.799526854726, 252.799526854726, 282.799526854726,
          312.799526854726, 342.799526854726, 12.799526854726,
          42.799526854726, 72.799526854726, 102.799526854726,
          132.799526854726, 162.799526854726, 192.799526854726},
         {198.842502692303, 228.842502692303, 258.842502692303,
          288.842502692303, 318.842502692303, 348.842502692303,
          18.842502692303, 48.842502692303, 78.842502692303,
          108.842502692303, 138.842502692303, 168.842502692303},
         {9.753224409090, 39.753224409090, 69.753224409090,
          99.753224409090, 129.753224409090, 159.753224409090,
          189.753224409090, 219.753224409090, 249.753224409090,
          279.753224409090, 309.753224409090, 339.753224409090},
         {202.642165597240, 232.642165597240, 262.642165597240,
          292.642165597240, 322.642165597240, 352.642165597240,
          22.642165597240, 52.642165597240, 82.642165597240,
          112.642165597240, 142.642165597240, 172.642165597240},
     }}},
    {qizheng::western::HouseSystem::Alcabitius, "Alcabitius",
     {{
         {24.290548683510, 50.914889771324, 75.696763961276,
          99.612455993013, 132.008773347784, 167.477498052892,
          204.290548683510, 230.914889771324, 255.696763961276,
          279.612455993013, 312.008773347784, 347.477498052892},
         {322.290970588487, 358.568086328988, 35.004381946195,
          68.494214103036, 92.497912182107, 116.657691331990,
          142.290970588487, 178.568086328988, 215.004381946195,
          248.494214103037, 272.497912182107, 296.657691331990},
         {222.799526854726, 251.861743836723, 279.513089599264,
          307.935987094760, 338.735958330358, 11.258913648270,
          42.799526854726, 71.861743836723, 99.513089599264,
          127.935987094760, 158.735958330358, 191.258913648270},
         {198.842502692303, 234.080298849269, 266.355725731892,
          298.246028856055, 323.707686362220, 350.973102721461,
          18.842502692303, 54.080298849269, 86.355725731892,
          118.246028856055, 143.707686362220, 170.973102721461},
         {9.753224409090, 42.270968187953, 72.182335749046,
          100.628990884313, 128.273482244780, 158.178355345256,
          189.753224409090, 222.270968187953, 252.182335749046,
          280.628990884313, 308.273482244780, 338.178355345256},
         {202.642165597240, 239.608642938636, 273.561902359007,
          307.935987094760, 331.880234110578, 357.179308038309,
          22.642165597240, 59.608642938636, 93.561902359007,
          127.935987094760, 151.880234110578, 177.179308038309},
     }}},
    {qizheng::western::HouseSystem::Campanus, "Campanus",
     {{
         {24.290548683510, 77.235241785159, 91.201326596157,
          99.612455993013, 108.718457965815, 127.308360157007,
          204.290548683510, 257.235241785159, 271.201326596157,
          279.612455993013, 288.718457965815, 307.308360157007},
         {322.290970588487, 20.770760345848, 51.677745869664,
          68.494214103036, 82.911398720486, 102.355015655352,
          142.290970588487, 200.770760345848, 231.677745869664,
          248.494214103037, 262.911398720486, 282.355015655352},
         {222.799526854726, 251.861743836723, 279.513089599264,
          307.935987094760, 338.735958330358, 11.258913648270,
          42.799526854726, 71.861743836723, 99.513089599264,
          127.935987094760, 158.735958330358, 191.258913648270},
         {198.842502692303, 237.808921081506, 272.052997724878,
          298.246028856055, 321.173950977532, 346.308013657387,
          18.842502692303, 57.808921081506, 92.052997724878,
          118.246028856055, 141.173950977532, 166.308013657387},
         {9.753224409090, 40.343000450248, 70.781034813391,
          100.628990884313, 130.048708761062, 159.611068491844,
          189.753224409090, 220.343000450248, 250.781034813391,
          280.628990884313, 310.048708761062, 339.611068491844},
         {202.642165597240, 246.315836115207, 283.170605351494,
          307.935987094760, 328.159083493927, 350.544966397078,
          22.642165597240, 66.315836115207, 103.170605351494,
          127.935987094760, 148.159083493927, 170.544966397078},
     }}},
    {qizheng::western::HouseSystem::Regiomontanus, "Regiomontanus",
     {{
         {24.290548683510, 67.781921993674, 86.546614536992,
          99.612455993013, 114.411864592276, 142.224202575305,
          204.290548683510, 247.781921993674, 266.546614536992,
          279.612455993013, 294.411864592276, 322.224202575305},
         {322.290970588487, 10.696004772995, 46.457342112977,
          68.494214103036, 86.637555163877, 108.043950539521,
          142.290970588487, 190.696004772995, 226.457342112977,
          248.494214103037, 266.637555163877, 288.043950539521},
         {222.799526854726, 251.861743836723, 279.513089599264,
          307.935987094760, 338.735958330358, 11.258913648270,
          42.799526854726, 71.861743836723, 99.513089599264,
          127.935987094760, 158.735958330358, 191.258913648270},
         {198.842502692303, 219.600319114443, 251.280488806816,
          298.246028856055, 336.575873694283, 0.231729797483,
          18.842502692303, 39.600319114443, 71.280488806816,
          118.246028856055, 156.575873694283, 180.231729797483},
         {9.753224409090, 35.862513045800, 65.933192487462,
          100.628990884313, 134.765253830494, 163.979136020250,
          189.753224409090, 215.862513045800, 245.933192487462,
          280.628990884313, 314.765253830494, 343.979136020250},
         {202.642165597240, 221.964672872560, 255.105249461600,
          307.935987094760, 345.396168185942, 6.247450902625,
          22.642165597240, 41.964672872560, 75.105249461600,
          127.935987094760, 165.396168185942, 186.247450902625},
     }}},
    {qizheng::western::HouseSystem::Koch, "Koch",
     {{
         {24.290548683510, 59.002093627895, 82.161626408806,
          99.612455993013, 123.539057134749, 159.521085001321,
          204.290548683510, 239.002093627895, 262.161626408806,
          279.612455993013, 303.539057134749, 339.521085001321},
         {322.290970588487, 0.465232405626, 38.506554876397,
          68.494214103036, 88.607045202194, 112.111033365225,
          142.290970588487, 180.465232405626, 218.506554876397,
          248.494214103037, 268.607045202194, 292.111033365225},
         {222.799526854726, 251.861743836723, 279.513089599264,
          307.935987094760, 338.735958330358, 11.258913648270,
          42.799526854726, 71.861743836723, 99.513089599264,
          127.935987094760, 158.735958330358, 191.258913648270},
         {198.842502692303, 225.471159266466, 253.193253442379,
          298.246028856055, 325.053440534490, 351.841803949537,
          18.842502692303, 45.471159266466, 73.193253442379,
          118.246028856055, 145.053440534490, 171.841803949537},
         {9.753224409090, 39.393661112081, 68.777213503993,
          100.628990884313, 130.388742804589, 159.826957298029,
          189.753224409090, 219.393661112081, 248.777213503993,
          280.628990884313, 310.388742804589, 339.826957298029},
         {202.642165597240, 227.084396906207, 251.275477504968,
          307.935987094760, 332.183921275919, 357.352572575515,
          22.642165597240, 47.084396906207, 71.275477504968,
          127.935987094760, 152.183921275919, 177.352572575515},
     }}},
    {qizheng::western::HouseSystem::EqualMC, "Equal(MC)",
     {{
         {9.612455993013, 39.612455993013, 69.612455993013,
          99.612455993013, 129.612455993013, 159.612455993014,
          189.612455993013, 219.612455993013, 249.612455993013,
          279.612455993013, 309.612455993013, 339.612455993013},
         {338.494214103036, 8.494214103036, 38.494214103036,
          68.494214103036, 98.494214103036, 128.494214103036,
          158.494214103036, 188.494214103036, 218.494214103036,
          248.494214103037, 278.494214103036, 308.494214103036},
         {217.935987094760, 247.935987094760, 277.935987094760,
          307.935987094760, 337.935987094760, 7.935987094760,
          37.935987094760, 67.935987094760, 97.935987094760,
          127.935987094760, 157.935987094760, 187.935987094760},
         {208.246028856055, 238.246028856055, 268.246028856055,
          298.246028856055, 328.246028856055, 358.246028856055,
          28.246028856055, 58.246028856055, 88.246028856055,
          118.246028856055, 148.246028856055, 178.246028856055},
         {10.628990884313, 40.628990884313, 70.628990884313,
          100.628990884313, 130.628990884313, 160.628990884313,
          190.628990884313, 220.628990884313, 250.628990884313,
          280.628990884313, 310.628990884313, 340.628990884313},
         {217.935987094760, 247.935987094760, 277.935987094760,
          307.935987094760, 337.935987094760, 7.935987094760,
          37.935987094760, 67.935987094760, 97.935987094760,
          127.935987094760, 157.935987094760, 187.935987094760},
     }}},
    {qizheng::western::HouseSystem::Morinus, "Morinus",
     {{
         {9.612455993014, 38.041979862973, 68.851007760787,
          101.375506512813, 132.908146147346, 161.962239385628,
          189.612455993014, 218.041979862973, 248.851007760787,
          281.375506512813, 312.908146147346, 341.962239385628},
         {338.494214103036, 6.205175220665, 34.423899249509,
          64.916384141097, 97.359664324448, 129.150282383905,
          158.494214103036, 186.205175220665, 214.423899249509,
          244.916384141097, 277.359664324448, 309.150282383905},
         {217.935987094760, 248.735958330358, 281.258913648270,
          312.799526854726, 341.861743836723, 9.513089599264,
          37.935987094760, 68.735958330358, 101.258913648270,
          132.799526854726, 161.861743836723, 189.513089599264},
         {208.246028856055, 238.184345626202, 270.382423512814,
          302.546176671041, 332.424324883209, 0.321919540659,
          28.246028856055, 58.184345626202, 90.382423512814,
          122.546176671041, 152.424324883209, 180.321919540659},
         {10.628990884313, 39.126429720370, 70.028147960925,
          102.568073512200, 134.019098456880, 162.990278768568,
          190.628990884313, 219.126429720370, 250.028147960925,
          282.568073512200, 314.019098456880, 342.990278768568},
         {217.935987094760, 248.735958330358, 281.258913648270,
          312.799526854726, 341.861743836723, 9.513089599264,
          37.935987094760, 68.735958330358, 101.258913648270,
          132.799526854726, 161.861743836723, 189.513089599264},
     }}},
    {qizheng::western::HouseSystem::Topocentric, "Topocentric",
     {{
         {24.290548683510, 60.660234823127, 81.537598880867,
          99.612455993013, 119.396995714952, 147.806092179044,
          204.290548683510, 240.660234823127, 261.537598880867,
          279.612455993013, 299.396995714952, 327.806092179044},
         {322.290970588487, 9.687602238795, 43.793726465958,
          68.494214103036, 89.832310253266, 112.221898614455,
          142.290970588487, 189.687602238795, 223.793726465957,
          248.494214103037, 269.832310253266, 292.221898614455},
         {222.799526854726, 251.861743836723, 279.513089599264,
          307.935987094760, 338.735958330358, 11.258913648270,
          42.799526854726, 71.861743836723, 99.513089599264,
          127.935987094760, 158.735958330358, 191.258913648270},
         {198.842502692303, 223.582680012616, 257.372285912844,
          298.246028856055, 334.280968562162, 0.254847043774,
          18.842502692303, 43.582680012616, 77.372285912844,
          118.246028856055, 154.280968562162, 180.254847043774},
         {9.753224409090, 37.502165453796, 68.212268117021,
          100.628990884313, 132.995681939096, 163.210545764091,
          189.753224409090, 217.502165453796, 248.212268117021,
          280.628990884313, 312.995681939096, 343.210545764091},
         {202.642165597240, 227.033525601271, 263.074679191275,
          307.935987094760, 343.679582153092, 6.962845986857,
          22.642165597240, 47.033525601271, 83.074679191275,
          127.935987094760, 163.679582153092, 186.962845986857},
     }}},
    {qizheng::western::HouseSystem::Vehlow, "Vehlow",
     {{
         {9.290548683510, 39.290548683510, 69.290548683510,
          99.290548683510, 129.290548683510, 159.290548683510,
          189.290548683510, 219.290548683510, 249.290548683510,
          279.290548683510, 309.290548683510, 339.290548683510},
         {307.290970588487, 337.290970588487, 7.290970588487,
          37.290970588487, 67.290970588487, 97.290970588487,
          127.290970588487, 157.290970588487, 187.290970588487,
          217.290970588487, 247.290970588487, 277.290970588487},
         {207.799526854726, 237.799526854726, 267.799526854726,
          297.799526854726, 327.799526854726, 357.799526854726,
          27.799526854726, 57.799526854726, 87.799526854726,
          117.799526854726, 147.799526854726, 177.799526854726},
         {183.842502692303, 213.842502692303, 243.842502692303,
          273.842502692303, 303.842502692303, 333.842502692303,
          3.842502692303, 33.842502692303, 63.842502692303,
          93.842502692303, 123.842502692303, 153.842502692303},
         {354.753224409090, 24.753224409090, 54.753224409090,
          84.753224409090, 114.753224409090, 144.753224409090,
          174.753224409090, 204.753224409090, 234.753224409090,
          264.753224409090, 294.753224409090, 324.753224409090},
         {187.642165597240, 217.642165597240, 247.642165597240,
          277.642165597240, 307.642165597240, 337.642165597240,
          7.642165597240, 37.642165597240, 67.642165597240,
          97.642165597240, 127.642165597240, 157.642165597240},
     }}},
    {qizheng::western::HouseSystem::Meridian, "Meridian",
     {{
         {11.375506437769, 42.908146092288, 71.962239326901,
          99.612455913693, 128.041979763919, 158.851007662144,
          191.375506437769, 222.908146092288, 251.962239326901,
          279.612455913693, 308.041979763919, 338.851007662144},
         {334.916384175171, 7.359664383493, 39.150282456467,
          68.494214164800, 96.205175260684, 124.423899275557,
          154.916384175171, 187.359664383493, 219.150282456467,
          248.494214164800, 276.205175260684, 304.423899275557},
         {222.799526927168, 251.861743896082, 279.513089636851,
          307.935987120443, 338.735958366962, 11.258913710108,
          42.799526927168, 71.861743896082, 99.513089636851,
          127.935987120443, 158.735958366962, 191.258913710108},
         {212.546176742856, 242.424324948845, 270.321919585282,
          298.246028883577, 328.184345656492, 0.382423566440,
          32.546176742856, 62.424324948845, 90.321919585282,
          118.246028883577, 148.184345656492, 180.382423566440},
         {12.568073574924, 44.019098529196, 72.990278827088,
          100.628990921112, 129.126429746009, 160.028147998438,
          192.568073574924, 224.019098529196, 252.990278827088,
          280.628990921112, 309.126429746009, 340.028147998437},
         {222.799526927168, 251.861743896082, 279.513089636851,
          307.935987120443, 338.735958366962, 11.258913710108,
          42.799526927168, 71.861743896082, 99.513089636851,
          127.935987120443, 158.735958366962, 191.258913710108},
     }}},
};

constexpr double kStubBaseJd = 2460889.0008007325;
constexpr std::array<double, qizheng::western::kBodyCount>
    kStubLongitudes = {42.0, 193.0, 161.0, 94.0, 83.0,
                       14.0, 81.0,  4.0,   113.0, 300.0};
constexpr std::array<double, qizheng::western::kBodyCount>
    kStubSpeeds = {0.95, 13.2, -0.6, 1.1, 0.3,
                   0.1, -0.08, -0.03, -0.02, -0.01};
constexpr std::array<qizheng::western::ZodiacSign,
                     qizheng::western::kBodyCount>
    kStubSigns = {
        qizheng::western::ZodiacSign::Taurus,
        qizheng::western::ZodiacSign::Libra,
        qizheng::western::ZodiacSign::Virgo,
        qizheng::western::ZodiacSign::Cancer,
        qizheng::western::ZodiacSign::Gemini,
        qizheng::western::ZodiacSign::Aries,
        qizheng::western::ZodiacSign::Gemini,
        qizheng::western::ZodiacSign::Aries,
        qizheng::western::ZodiacSign::Cancer,
        qizheng::western::ZodiacSign::Aquarius,
    };
constexpr std::array<double, qizheng::western::kBodyCount>
    kStubDegrees = {12.0, 13.0, 11.0, 4.0, 23.0,
                    14.0, 21.0, 4.0, 23.0, 0.0};
constexpr std::array<std::uint8_t, qizheng::western::kBodyCount>
    kStubHouses = {2, 8, 7, 5, 4, 2, 4, 1, 6, 12};
constexpr std::array<bool, qizheng::western::kBodyCount> kStubRetrograde =
    {false, false, true, false, false, false, true, true, true, true};

struct ExpectedAspect {
    qizheng::Body first;
    qizheng::Body second;
    qizheng::western::AspectKind kind;
    double exact_angle_deg;
    double separation_deg;
    double orb_deg;
};

constexpr std::array<ExpectedAspect, 6> kStubAspects = {{
    {qizheng::Body::Sun, qizheng::Body::Mercury,
     qizheng::western::AspectKind::Trine, 120.0, 119.0, 1.0},
    {qizheng::Body::Moon, qizheng::Body::Jupiter,
     qizheng::western::AspectKind::Opposition, 180.0, 179.0, 1.0},
    {qizheng::Body::Venus, qizheng::Body::Uranus,
     qizheng::western::AspectKind::Square, 90.0, 90.0, 0.0},
    {qizheng::Body::Mars, qizheng::Body::Saturn,
     qizheng::western::AspectKind::Conjunction, 0.0, 2.0, 2.0},
    {qizheng::Body::Uranus, qizheng::Body::Pluto,
     qizheng::western::AspectKind::Sextile, 60.0, 64.0, 4.0},
    {qizheng::Body::Neptune, qizheng::Body::Pluto,
     qizheng::western::AspectKind::Opposition, 180.0, 173.0, 7.0},
}};

// Same stub chart with all six optional minor aspect orbs set to 2.0°.
constexpr std::array<ExpectedAspect, 14> kStubExtendedAspects = {{
    {qizheng::Body::Sun, qizheng::Body::Moon,
     qizheng::western::AspectKind::Quincunx, 150.0, 151.0, 1.0},
    {qizheng::Body::Sun, qizheng::Body::Mercury,
     qizheng::western::AspectKind::Trine, 120.0, 119.0, 1.0},
    {qizheng::Body::Sun, qizheng::Body::Jupiter,
     qizheng::western::AspectKind::SemiSextile, 30.0, 28.0, 2.0},
    {qizheng::Body::Sun, qizheng::Body::Neptune,
     qizheng::western::AspectKind::Quintile, 72.0, 71.0, 1.0},
    {qizheng::Body::Moon, qizheng::Body::Mercury,
     qizheng::western::AspectKind::SemiSextile, 30.0, 32.0, 2.0},
    {qizheng::Body::Moon, qizheng::Body::Jupiter,
     qizheng::western::AspectKind::Opposition, 180.0, 179.0, 1.0},
    {qizheng::Body::Venus, qizheng::Body::Uranus,
     qizheng::western::AspectKind::Square, 90.0, 90.0, 0.0},
    {qizheng::Body::Mars, qizheng::Body::Saturn,
     qizheng::western::AspectKind::Conjunction, 0.0, 2.0, 2.0},
    {qizheng::Body::Mars, qizheng::Body::Neptune,
     qizheng::western::AspectKind::SemiSextile, 30.0, 30.0, 0.0},
    {qizheng::Body::Mars, qizheng::Body::Pluto,
     qizheng::western::AspectKind::Biquintile, 144.0, 143.0, 1.0},
    {qizheng::Body::Jupiter, qizheng::Body::Pluto,
     qizheng::western::AspectKind::Quintile, 72.0, 74.0, 2.0},
    {qizheng::Body::Saturn, qizheng::Body::Neptune,
     qizheng::western::AspectKind::SemiSextile, 30.0, 32.0, 2.0},
    {qizheng::Body::Uranus, qizheng::Body::Pluto,
     qizheng::western::AspectKind::Sextile, 60.0, 64.0, 4.0},
    {qizheng::Body::Neptune, qizheng::Body::Pluto,
     qizheng::western::AspectKind::Opposition, 180.0, 173.0, 7.0},
}};

class StubProvider final : public qizheng::EphemerisProvider {
public:
    bool fail_pluto = false;
    bool fail_sun = false;
    std::array<double, qizheng::western::kBodyCount> longitudes =
        kStubLongitudes;
    std::array<double, qizheng::western::kBodyCount> speeds =
        kStubSpeeds;
    std::array<double, 3> lunar_longitudes = {
        345.2702251557569, 344.34121337076607, 236.662567000886};
    std::array<double, 3> lunar_speeds = {-0.05, -0.04, 0.11};
    double lunar_true_apogee = 250.0;
    double lunar_true_apogee_speed = 0.2;
    bool fail_lunar_points = false;
    bool fail_lunar_points_before = false;
    bool fail_lunar_points_after = false;
    bool non_finite_true_apogee = false;

    std::expected<qizheng::StateVector, std::string>
    barycentric_state(qizheng::Body, double) const override {
        return std::unexpected("stub barycentric state is not used");
    }

    std::expected<qizheng::EclipticPosition, std::string>
    apparent_geocentric_ecliptic(qizheng::Body body,
                                 double jd_tdb) const override {
        if (fail_pluto && body == qizheng::Body::Pluto) {
            return std::unexpected("stub Pluto failure");
        }
        if (fail_sun && body == qizheng::Body::Sun) {
            return std::unexpected("stub Sun failure");
        }
        const std::size_t index = static_cast<std::size_t>(body);
        if (index >= kStubLongitudes.size()) {
            return std::unexpected("stub body is not supported");
        }
        const double longitude = normalize_degrees(
            longitudes[index] +
            speeds[index] * (jd_tdb - kStubBaseJd));
        return qizheng::EclipticPosition{longitude, 0.0, 1.0};
    }

    std::expected<qizheng::LunarPoints, std::string>
    lunar_points(double jd_tdb) const override {
        if (fail_lunar_points) {
            return std::unexpected("stub lunar points failure");
        }
        if (fail_lunar_points_before && jd_tdb < kStubBaseJd) {
            return std::unexpected("stub lunar before failure");
        }
        if (fail_lunar_points_after && jd_tdb > kStubBaseJd) {
            return std::unexpected("stub lunar after failure");
        }
        std::array<double, 3> result{};
        for (std::size_t index = 0; index < result.size(); ++index) {
            result[index] = normalize_degrees(
                lunar_longitudes[index] +
                lunar_speeds[index] * (jd_tdb - kStubBaseJd));
        }
        const double true_apogee = normalize_degrees(
            lunar_true_apogee +
            lunar_true_apogee_speed *
                (jd_tdb - kStubBaseJd));
        return qizheng::LunarPoints{
            result[0], result[1], result[2],
            non_finite_true_apogee ? std::nan("")
                                   : true_apogee};
    }
};

template <typename T>
int expect_error(const char* label,
                 const std::expected<T, std::string>& result) {
    if (result) {
        std::fprintf(stderr, "%s: expected an error\n", label);
        return 1;
    }
    return 0;
}

}  // namespace

int main() {
    int failures = 0;

    {
        const qizheng::western::ChartRequest fortune_request{
            2451545.0, 2451545.0, 2451545.0,
            qizheng::GeoLocation{0.0, 0.0}};
        qizheng::western::Chart fortune_chart{
            fortune_request,
            qizheng::EarthOrientation{0.0, 0.0, 23.4392911},
            qizheng::western::Angles{100.0, 10.0},
            qizheng::western::HouseCusps{},
            {},
            {}};
        fortune_chart.bodies[0].body = qizheng::Body::Sun;
        fortune_chart.bodies[0].ecliptic.longitude_deg = 0.0;
        fortune_chart.bodies[0].ecliptic.latitude_deg = 0.0;
        fortune_chart.bodies[1].body = qizheng::Body::Moon;
        fortune_chart.bodies[1].ecliptic.longitude_deg = 90.0;
        const auto day_fortune =
            qizheng::western::part_of_fortune(fortune_chart);
        if (!day_fortune ||
            !near_angle(*day_fortune, 190.0, 1e-10)) {
            std::puts("day part of fortune mismatch");
            ++failures;
        }
        fortune_chart.orientation.gast_deg = 180.0;
        const auto night_fortune =
            qizheng::western::part_of_fortune(fortune_chart);
        if (!night_fortune ||
            !near_angle(*night_fortune, 10.0, 1e-10)) {
            std::puts("night part of fortune mismatch");
            ++failures;
        }
        fortune_chart.orientation.true_obliquity_deg = 0.0;
        if (qizheng::western::part_of_fortune(fortune_chart)) {
            std::puts("part of fortune accepted invalid obliquity");
            ++failures;
        }
    }

    {
        const qizheng::western::ChartRequest lot_request{
            2451545.0, 2451545.0, 2451545.0,
            qizheng::GeoLocation{0.0, 0.0}};
        qizheng::western::Chart lot_chart{
            lot_request,
            qizheng::EarthOrientation{0.0, 0.0, 23.4392911},
            qizheng::western::Angles{100.0, 10.0},
            qizheng::western::HouseCusps{},
            {},
            {}};
        constexpr std::array<qizheng::Body, 10> kLotBodies = {
            qizheng::Body::Sun,     qizheng::Body::Moon,
            qizheng::Body::Mercury, qizheng::Body::Venus,
            qizheng::Body::Mars,    qizheng::Body::Jupiter,
            qizheng::Body::Saturn,  qizheng::Body::Uranus,
            qizheng::Body::Neptune, qizheng::Body::Pluto,
        };
        constexpr std::array<double, 10> kLotLongitudes = {
            0.0, 90.0, 10.0, 20.0, 30.0,
            40.0, 50.0, 60.0, 70.0, 80.0,
        };
        for (std::size_t index = 0; index < kLotBodies.size();
             ++index) {
            lot_chart.bodies[index].body = kLotBodies[index];
            lot_chart.bodies[index].ecliptic.longitude_deg =
                kLotLongitudes[index];
        }
        for (std::size_t index = 0; index < 12; ++index) {
            lot_chart.houses.cusp_longitudes_deg[index] =
                normalize_degrees(100.0 + 30.0 *
                                            static_cast<double>(index));
        }

        constexpr std::array<std::string_view, 7> kLotNames = {
            "福点", "精神点", "爱欲点", "必然点",
            "勇气点", "胜利点", "复仇点",
        };
        for (std::size_t index = 0; index < kLotNames.size(); ++index) {
            const auto kind = static_cast<qizheng::western::LotKind>(
                index);
            if (qizheng::western::lot_name(kind) != kLotNames[index]) {
                std::fprintf(stderr, "lot %zu name mismatch\n", index);
                ++failures;
            }
        }
        if (!qizheng::western::lot_name(
                 static_cast<qizheng::western::LotKind>(99))
                 .empty()) {
            std::puts("unknown lot name should be empty");
            ++failures;
        }

        struct ExpectedLot {
            qizheng::western::LotKind kind;
            double longitude_deg;
            std::uint8_t house;
        };
        constexpr std::array<ExpectedLot, 7> kDayLots = {{
            {qizheng::western::LotKind::Fortune, 190.0, 4},
            {qizheng::western::LotKind::Spirit, 10.0, 10},
            {qizheng::western::LotKind::Eros, 110.0, 1},
            {qizheng::western::LotKind::Necessity, 280.0, 7},
            {qizheng::western::LotKind::Courage, 260.0, 6},
            {qizheng::western::LotKind::Victory, 130.0, 2},
            {qizheng::western::LotKind::Nemesis, 240.0, 5},
        }};
        constexpr std::array<ExpectedLot, 7> kNightLots = {{
            {qizheng::western::LotKind::Fortune, 10.0, 10},
            {qizheng::western::LotKind::Spirit, 190.0, 4},
            {qizheng::western::LotKind::Eros, 270.0, 6},
            {qizheng::western::LotKind::Necessity, 100.0, 1},
            {qizheng::western::LotKind::Courage, 120.0, 1},
            {qizheng::western::LotKind::Victory, 250.0, 6},
            {qizheng::western::LotKind::Nemesis, 140.0, 2},
        }};
        const auto check_lots =
            [&](const qizheng::western::LotSet& lots,
                const std::array<ExpectedLot, 7>& expected,
                bool day_chart, const char* label) {
                if (lots.day_chart != day_chart) {
                    std::fprintf(stderr, "%s lot day/night flag mismatch\n",
                                 label);
                    ++failures;
                }
                for (std::size_t index = 0; index < expected.size();
                     ++index) {
                    const auto& actual = lots.positions[index];
                    const auto& want = expected[index];
                    const auto zodiac =
                        qizheng::western::zodiac_position(
                            want.longitude_deg);
                    if (actual.kind != want.kind ||
                        !near_angle(actual.longitude_deg,
                                    want.longitude_deg, 1e-10) ||
                        actual.house != want.house || !zodiac ||
                        actual.zodiac.sign != zodiac->sign ||
                        !near_abs(actual.zodiac.degree_in_sign,
                                  zodiac->degree_in_sign, 1e-9)) {
                        std::fprintf(stderr,
                                     "%s lot %zu mismatch\n", label,
                                     index);
                        ++failures;
                    }
                }
            };

        const auto day_lots = qizheng::western::hermetic_lots(lot_chart);
        if (!day_lots) {
            std::fprintf(stderr, "day hermetic lots: %s\n",
                         day_lots.error().c_str());
            ++failures;
        } else {
            check_lots(*day_lots, kDayLots, true, "day");
        }
        const auto day_fortune =
            qizheng::western::part_of_fortune(lot_chart);
        if (!day_fortune || !day_lots ||
            !near_angle(day_lots->positions[0].longitude_deg,
                        *day_fortune, 1e-10)) {
            std::puts("day fortune lot and part_of_fortune mismatch");
            ++failures;
        }

        lot_chart.orientation.gast_deg = 180.0;
        const auto night_lots =
            qizheng::western::hermetic_lots(lot_chart);
        if (!night_lots) {
            std::fprintf(stderr, "night hermetic lots: %s\n",
                         night_lots.error().c_str());
            ++failures;
        } else {
            check_lots(*night_lots, kNightLots, false, "night");
        }
        const auto night_fortune =
            qizheng::western::part_of_fortune(lot_chart);
        if (!night_fortune || !night_lots ||
            !near_angle(night_lots->positions[0].longitude_deg,
                        *night_fortune, 1e-10)) {
            std::puts("night fortune lot and part_of_fortune mismatch");
            ++failures;
        }

        auto missing_lot_body = lot_chart;
        missing_lot_body.bodies[2].body = qizheng::Body::Earth;
        failures += expect_error(
            "hermetic lots missing body",
            qizheng::western::hermetic_lots(missing_lot_body));
        auto non_finite_lot_body = lot_chart;
        non_finite_lot_body.bodies[2].ecliptic.longitude_deg =
            std::nan("");
        failures += expect_error(
            "hermetic lots non-finite body",
            qizheng::western::hermetic_lots(non_finite_lot_body));
        auto non_finite_lot_sun = lot_chart;
        non_finite_lot_sun.bodies[0].ecliptic.latitude_deg =
            std::nan("");
        failures += expect_error(
            "hermetic lots non-finite Sun latitude",
            qizheng::western::hermetic_lots(non_finite_lot_sun));
        auto invalid_lot_orientation = lot_chart;
        invalid_lot_orientation.orientation.true_obliquity_deg = 0.0;
        failures += expect_error(
            "hermetic lots invalid orientation",
            qizheng::western::hermetic_lots(invalid_lot_orientation));
        auto invalid_lot_location = lot_chart;
        invalid_lot_location.request.location.longitude_deg =
            std::nan("");
        failures += expect_error(
            "hermetic lots invalid location",
            qizheng::western::hermetic_lots(invalid_lot_location));
        auto non_finite_lot_ascendant = lot_chart;
        non_finite_lot_ascendant.angles.ascendant_deg = std::nan("");
        failures += expect_error(
            "hermetic lots non-finite ascendant",
            qizheng::western::hermetic_lots(non_finite_lot_ascendant));
        auto non_finite_lot_cusps = lot_chart;
        non_finite_lot_cusps.houses.cusp_longitudes_deg[3] =
            std::nan("");
        failures += expect_error(
            "hermetic lots non-finite house cusp",
            qizheng::western::hermetic_lots(non_finite_lot_cusps));
        auto uncovered_lot_cusps = lot_chart;
        uncovered_lot_cusps.houses.cusp_longitudes_deg.fill(0.0);
        failures += expect_error(
            "hermetic lots house coverage",
            qizheng::western::hermetic_lots(uncovered_lot_cusps));
    }

    {
        const qizheng::western::ChartRequest midpoint_request{
            2451545.0, 2451545.0, 2451545.0,
            qizheng::GeoLocation{0.0, 0.0}};
        qizheng::western::Chart midpoint_chart{
            midpoint_request, qizheng::EarthOrientation{},
            qizheng::western::Angles{100.0, 15.0},
            qizheng::western::HouseCusps{}, {}, {}};
        constexpr std::array<qizheng::Body, 10> kMidpointBodies = {
            qizheng::Body::Sun,     qizheng::Body::Moon,
            qizheng::Body::Mercury, qizheng::Body::Venus,
            qizheng::Body::Mars,    qizheng::Body::Jupiter,
            qizheng::Body::Saturn,  qizheng::Body::Uranus,
            qizheng::Body::Neptune, qizheng::Body::Pluto,
        };
        constexpr std::array<double, 10> kMidpointLongitudes = {
            0.0, 190.0, 10.0, 20.0, 30.0,
            40.0, 50.0, 180.0, 70.0, 350.0,
        };
        for (std::size_t index = 0; index < kMidpointBodies.size();
             ++index) {
            midpoint_chart.bodies[index].body =
                kMidpointBodies[index];
            midpoint_chart.bodies[index].ecliptic.longitude_deg =
                kMidpointLongitudes[index];
        }
        for (std::size_t index = 0; index < 12; ++index) {
            midpoint_chart.houses.cusp_longitudes_deg[index] =
                normalize_degrees(100.0 + 30.0 *
                                            static_cast<double>(index));
        }

        constexpr std::array<std::string_view, 12>
            kMidpointAnchorNames = {
                "太阳",   "月亮",   "水星", "金星",   "火星",   "木星",
                "土星",   "天王星", "海王星", "冥王星", "上升", "中天",
            };
        for (std::size_t index = 0;
             index < kMidpointAnchorNames.size(); ++index) {
            const auto anchor =
                static_cast<qizheng::western::MidpointAnchor>(index);
            if (qizheng::western::midpoint_anchor_name(anchor) !=
                kMidpointAnchorNames[index]) {
                std::fprintf(stderr,
                             "midpoint anchor %zu name mismatch\n",
                             index);
                ++failures;
            }
        }
        if (!qizheng::western::midpoint_anchor_name(
                 static_cast<qizheng::western::MidpointAnchor>(99))
                 .empty()) {
            std::puts("unknown midpoint anchor name should be empty");
            ++failures;
        }

        struct ExpectedMidpoint {
            qizheng::western::MidpointAnchor first;
            qizheng::western::MidpointAnchor second;
            double direct_longitude_deg;
            double opposite_longitude_deg;
            std::uint8_t direct_house;
            std::uint8_t opposite_house;
        };
        constexpr std::array<ExpectedMidpoint, 8>
            kExpectedMidpoints = {{
                {qizheng::western::MidpointAnchor::Sun,
                 qizheng::western::MidpointAnchor::Moon, 275.0, 95.0,
                 6, 12},
                {qizheng::western::MidpointAnchor::Sun,
                 qizheng::western::MidpointAnchor::Mercury, 5.0,
                 185.0, 9, 3},
                {qizheng::western::MidpointAnchor::Sun,
                 qizheng::western::MidpointAnchor::Uranus, 90.0,
                 270.0, 12, 6},
                {qizheng::western::MidpointAnchor::Sun,
                 qizheng::western::MidpointAnchor::Pluto, 355.0,
                 175.0, 9, 3},
                {qizheng::western::MidpointAnchor::Mercury,
                 qizheng::western::MidpointAnchor::Midheaven, 12.5,
                 192.5, 10, 4},
                {qizheng::western::MidpointAnchor::Moon,
                 qizheng::western::MidpointAnchor::Midheaven, 102.5,
                 282.5, 1, 7},
                {qizheng::western::MidpointAnchor::Ascendant,
                 qizheng::western::MidpointAnchor::Midheaven, 57.5,
                 237.5, 11, 5},
                {qizheng::western::MidpointAnchor::Pluto,
                 qizheng::western::MidpointAnchor::Ascendant, 45.0,
                 225.0, 11, 5},
            }};

        const auto midpoints =
            qizheng::western::chart_midpoints(midpoint_chart);
        if (!midpoints) {
            std::fprintf(stderr, "chart midpoints: %s\n",
                         midpoints.error().c_str());
            ++failures;
        } else {
            if (midpoints->positions.size() != 66 ||
                midpoints->positions.front().first !=
                    qizheng::western::MidpointAnchor::Sun ||
                midpoints->positions.front().second !=
                    qizheng::western::MidpointAnchor::Moon ||
                midpoints->positions.back().first !=
                    qizheng::western::MidpointAnchor::Ascendant ||
                midpoints->positions.back().second !=
                    qizheng::western::MidpointAnchor::Midheaven) {
                std::puts("midpoint count or order mismatch");
                ++failures;
            }
            for (const auto& row : midpoints->positions) {
                if (!near_angle(
                        row.opposite_longitude_deg,
                        normalize_degrees(
                            row.direct_longitude_deg + 180.0),
                        1e-9)) {
                    std::puts("midpoint opposite pole mismatch");
                    ++failures;
                }
            }
            const auto find_midpoint =
                [&](qizheng::western::MidpointAnchor first,
                    qizheng::western::MidpointAnchor second)
                -> const qizheng::western::MidpointPosition* {
                for (const auto& row : midpoints->positions) {
                    if (row.first == first &&
                        row.second == second) {
                        return &row;
                    }
                }
                return nullptr;
            };
            for (const auto& expected : kExpectedMidpoints) {
                const auto* row = find_midpoint(
                    expected.first, expected.second);
                const auto direct_zodiac =
                    qizheng::western::zodiac_position(
                        expected.direct_longitude_deg);
                const auto opposite_zodiac =
                    qizheng::western::zodiac_position(
                        expected.opposite_longitude_deg);
                if (row == nullptr ||
                    !near_angle(row->direct_longitude_deg,
                                expected.direct_longitude_deg,
                                1e-9) ||
                    !near_angle(row->opposite_longitude_deg,
                                expected.opposite_longitude_deg,
                                1e-9) ||
                    row->direct_house != expected.direct_house ||
                    row->opposite_house !=
                        expected.opposite_house ||
                    !direct_zodiac || !opposite_zodiac ||
                    row->direct_zodiac.sign !=
                        direct_zodiac->sign ||
                    !near_abs(row->direct_zodiac.degree_in_sign,
                              direct_zodiac->degree_in_sign,
                              1e-9) ||
                    row->opposite_zodiac.sign !=
                        opposite_zodiac->sign ||
                    !near_abs(row->opposite_zodiac.degree_in_sign,
                              opposite_zodiac->degree_in_sign,
                              1e-9)) {
                    std::fprintf(stderr,
                                 "midpoint %d/%d mismatch\n",
                                 static_cast<int>(expected.first),
                                 static_cast<int>(expected.second));
                    ++failures;
                }
            }
        }

        auto missing_midpoint_body = midpoint_chart;
        missing_midpoint_body.bodies[9].body = qizheng::Body::Earth;
        failures += expect_error(
            "midpoints missing body",
            qizheng::western::chart_midpoints(missing_midpoint_body));
        auto non_finite_midpoint_body = midpoint_chart;
        non_finite_midpoint_body.bodies[8].ecliptic.longitude_deg =
            std::nan("");
        failures += expect_error(
            "midpoints non-finite body",
            qizheng::western::chart_midpoints(
                non_finite_midpoint_body));
        auto non_finite_midpoint_ascendant = midpoint_chart;
        non_finite_midpoint_ascendant.angles.ascendant_deg =
            std::nan("");
        failures += expect_error(
            "midpoints non-finite ascendant",
            qizheng::western::chart_midpoints(
                non_finite_midpoint_ascendant));
        auto non_finite_midpoint_midheaven = midpoint_chart;
        non_finite_midpoint_midheaven.angles.midheaven_deg =
            std::nan("");
        failures += expect_error(
            "midpoints non-finite midheaven",
            qizheng::western::chart_midpoints(
                non_finite_midpoint_midheaven));
        auto non_finite_midpoint_cusps = midpoint_chart;
        non_finite_midpoint_cusps.houses.cusp_longitudes_deg[3] =
            std::nan("");
        failures += expect_error(
            "midpoints non-finite house cusp",
            qizheng::western::chart_midpoints(
                non_finite_midpoint_cusps));
        auto uncovered_midpoint_cusps = midpoint_chart;
        uncovered_midpoint_cusps.houses.cusp_longitudes_deg.fill(0.0);
        failures += expect_error(
            "midpoints house coverage",
            qizheng::western::chart_midpoints(
                uncovered_midpoint_cusps));
    }

    {
        using FirdariaNodePlacement =
            qizheng::western::FirdariaNodePlacement;
        using FirdariaRuler =
            qizheng::western::FirdariaRuler;
        const qizheng::western::ChartRequest firdaria_request{
            2451545.0, 2451545.0, 2451545.0,
            qizheng::GeoLocation{0.0, 0.0}};
        constexpr std::array<qizheng::Body, 10> kFirdariaBodies = {
            qizheng::Body::Sun,     qizheng::Body::Moon,
            qizheng::Body::Mercury, qizheng::Body::Venus,
            qizheng::Body::Mars,    qizheng::Body::Jupiter,
            qizheng::Body::Saturn,  qizheng::Body::Uranus,
            qizheng::Body::Neptune, qizheng::Body::Pluto,
        };
        const auto make_firdaria_chart =
            [&](double gast_deg) {
        qizheng::western::Chart chart{
            firdaria_request,
            qizheng::EarthOrientation{
                0.0, gast_deg, 23.4392911},
            qizheng::western::Angles{},
            qizheng::western::HouseCusps{}, {}, {}};
        for (std::size_t index = 0;
             index < kFirdariaBodies.size(); ++index) {
            chart.bodies[index].body =
                kFirdariaBodies[index];
        }
        chart.bodies[0].ecliptic.longitude_deg = 0.0;
        chart.bodies[0].ecliptic.latitude_deg = 0.0;
        return chart;
    };
        const auto day_chart = make_firdaria_chart(0.0);
        const auto night_chart =
            make_firdaria_chart(180.0);

        constexpr std::array<qizheng::western::FirdariaRuler, 7>
            kChaldeanCycle = {
                FirdariaRuler::Sun, FirdariaRuler::Venus,
                FirdariaRuler::Mercury, FirdariaRuler::Moon,
                FirdariaRuler::Saturn,
                FirdariaRuler::Jupiter,
                FirdariaRuler::Mars,
            };
        const auto major_years =
            [](FirdariaRuler ruler) -> double {
            switch (ruler) {
                case FirdariaRuler::Sun: return 10.0;
                case FirdariaRuler::Venus: return 8.0;
                case FirdariaRuler::Mercury: return 13.0;
                case FirdariaRuler::Moon: return 9.0;
                case FirdariaRuler::Saturn: return 11.0;
                case FirdariaRuler::Jupiter: return 12.0;
                case FirdariaRuler::Mars: return 7.0;
                case FirdariaRuler::NorthNode: return 3.0;
                case FirdariaRuler::SouthNode: return 2.0;
            }
            return 0.0;
        };
        const auto cycle_index =
            [&](FirdariaRuler ruler) -> std::size_t {
            for (std::size_t index = 0;
                 index < kChaldeanCycle.size(); ++index) {
                if (kChaldeanCycle[index] == ruler) {
                    return index;
                }
            }
            return 0;
        };
        const auto check_sequence =
            [&](const char* label,
                const qizheng::western::FirdariaSet& set,
                const auto& expected_rulers,
                const auto& expected_starts) -> int {
            int sequence_failures = 0;
            if (set.majors.size() !=
                expected_rulers.size()) {
                std::fprintf(stderr,
                             "%s: major count mismatch\n",
                             label);
                return 1;
            }
            for (std::size_t index = 0;
                 index < set.majors.size(); ++index) {
                const auto& major = set.majors[index];
                const double years =
                    major_years(major.ruler);
                const double end_age =
                    major.start_age_years + years;
                const bool is_node =
                    major.ruler ==
                        FirdariaRuler::NorthNode ||
                    major.ruler ==
                        FirdariaRuler::SouthNode;
                if (major.ruler !=
                        expected_rulers[index] ||
                    !near_abs(major.start_age_years,
                              expected_starts[index],
                              1e-9) ||
                    !near_abs(major.end_age_years, end_age,
                              1e-9) ||
                    !near_abs(major.start_jd_tdb,
                              set.natal_jd_tdb +
                                  major.start_age_years *
                                      set.year_days,
                              1e-9) ||
                    !near_abs(major.end_jd_tdb,
                              set.natal_jd_tdb +
                                  major.end_age_years *
                                      set.year_days,
                              1e-9)) {
                    std::fprintf(stderr,
                                 "%s: major %zu mismatch\n",
                                 label, index);
                    ++sequence_failures;
                }
                if (is_node) {
                    if (!major.subperiods.empty()) {
                        std::fprintf(
                            stderr,
                            "%s: node major %zu has subperiods\n",
                            label, index);
                        ++sequence_failures;
                    }
                    continue;
                }
                if (major.subperiods.size() != 7) {
                    std::fprintf(
                        stderr,
                        "%s: major %zu subperiod count mismatch\n",
                        label, index);
                    ++sequence_failures;
                    continue;
                }
                const std::size_t start =
                    cycle_index(major.ruler);
                const double step = years / 7.0;
                for (std::size_t sub = 0; sub < 7; ++sub) {
                    const auto& subperiod =
                        major.subperiods[sub];
                    const double sub_start_age =
                        major.start_age_years +
                        step * static_cast<double>(sub);
                    const double sub_end_age =
                        sub + 1 == 7
                            ? major.end_age_years
                            : major.start_age_years +
                                  step *
                                      static_cast<double>(
                                          sub + 1);
                    if (subperiod.ruler !=
                            kChaldeanCycle[
                                (start + sub) %
                                kChaldeanCycle.size()] ||
                        !near_abs(
                            subperiod.start_age_years,
                            sub_start_age, 1e-9) ||
                        !near_abs(subperiod.end_age_years,
                                  sub_end_age, 1e-9) ||
                        !near_abs(
                            subperiod.start_jd_tdb,
                            set.natal_jd_tdb +
                                subperiod
                                        .start_age_years *
                                    set.year_days,
                            1e-9) ||
                        !near_abs(
                            subperiod.end_jd_tdb,
                            set.natal_jd_tdb +
                                subperiod.end_age_years *
                                    set.year_days,
                            1e-9)) {
                        std::fprintf(
                            stderr,
                            "%s: major %zu subperiod %zu "
                            "mismatch\n",
                            label, index, sub);
                        ++sequence_failures;
                    }
                }
            }
            return sequence_failures;
        };

        const auto check_ab_major =
            [&](const char* label,
                const qizheng::western::FirdariaSet& set,
                std::size_t major_index,
                const auto& expected_rulers) -> int {
            int ab_failures = 0;
            if (major_index >= set.majors.size()) {
                std::fprintf(stderr,
                             "%s: missing major %zu\n",
                             label, major_index);
                return 1;
            }
            const auto& major = set.majors[major_index];
            if (major.subperiods.size() !=
                expected_rulers.size()) {
                std::fprintf(
                    stderr,
                    "%s: subperiod count mismatch\n",
                    label);
                return 1;
            }
            double total_years = 0.0;
            for (const auto ruler : expected_rulers) {
                total_years += major_years(ruler);
            }
            if (!near_abs(total_years, 75.0, 1e-9)) {
                std::fprintf(
                    stderr,
                    "%s: expected participant total mismatch\n",
                    label);
                ++ab_failures;
            }
            const double major_length =
                major.end_age_years -
                major.start_age_years;
            double cumulative_years = 0.0;
            for (std::size_t index = 0;
                 index < expected_rulers.size();
                 ++index) {
                const auto& subperiod =
                    major.subperiods[index];
                const double start_age =
                    major.start_age_years +
                    major_length *
                        (cumulative_years / total_years);
                cumulative_years +=
                    major_years(
                        expected_rulers[index]);
                const double end_age =
                    index + 1 ==
                            expected_rulers.size()
                        ? major.end_age_years
                        : major.start_age_years +
                              major_length *
                                  (cumulative_years /
                                   total_years);
                if (subperiod.ruler !=
                        expected_rulers[index] ||
                    !near_abs(
                        subperiod.start_age_years,
                        start_age, 1e-9) ||
                    !near_abs(
                        subperiod.end_age_years,
                        end_age, 1e-9) ||
                    !near_abs(
                        subperiod.start_jd_tdb,
                        set.natal_jd_tdb +
                            subperiod.start_age_years *
                                set.year_days,
                        1e-9) ||
                    !near_abs(
                        subperiod.end_jd_tdb,
                        set.natal_jd_tdb +
                            subperiod.end_age_years *
                                set.year_days,
                        1e-9)) {
                    std::fprintf(
                        stderr,
                        "%s: subperiod %zu mismatch\n",
                        label, index);
                    ++ab_failures;
                }
            }
            return ab_failures;
        };

        constexpr std::array<std::string_view, 9>
            kFirdariaNames = {
                "太阳", "月亮", "水星", "金星", "火星",
                "木星", "土星", "北交点", "南交点",
            };
        for (std::size_t index = 0;
             index < kFirdariaNames.size(); ++index) {
            if (qizheng::western::firdaria_ruler_name(
                    static_cast<FirdariaRuler>(index)) !=
                kFirdariaNames[index]) {
                std::fprintf(
                    stderr,
                    "firdaria ruler %zu name mismatch\n",
                    index);
                ++failures;
            }
        }
        if (!qizheng::western::firdaria_ruler_name(
                 static_cast<FirdariaRuler>(99))
                 .empty()) {
            std::puts(
                "unknown firdaria ruler name should be empty");
            ++failures;
        }

        constexpr std::array<FirdariaRuler, 9>
            kDayRulers = {
                FirdariaRuler::Sun, FirdariaRuler::Venus,
                FirdariaRuler::Mercury,
                FirdariaRuler::Moon,
                FirdariaRuler::Saturn,
                FirdariaRuler::Jupiter,
                FirdariaRuler::Mars,
                FirdariaRuler::NorthNode,
                FirdariaRuler::SouthNode,
            };
        constexpr std::array<double, 9>
            kDayStarts = {0.0, 10.0, 18.0, 31.0, 40.0,
                          51.0, 63.0, 70.0, 73.0};
        constexpr std::array<FirdariaRuler, 9>
            kNightRulers = {
                FirdariaRuler::Moon,
                FirdariaRuler::Saturn,
                FirdariaRuler::Jupiter,
                FirdariaRuler::Mars,
                FirdariaRuler::Sun, FirdariaRuler::Venus,
                FirdariaRuler::Mercury,
                FirdariaRuler::NorthNode,
                FirdariaRuler::SouthNode,
            };
        constexpr std::array<double, 9>
            kNightStarts = {0.0, 9.0, 20.0, 32.0, 39.0,
                            49.0, 57.0, 70.0, 73.0};
        constexpr std::array<FirdariaRuler, 9>
            kNightAfterMarsRulers = {
                FirdariaRuler::Moon,
                FirdariaRuler::Saturn,
                FirdariaRuler::Jupiter,
                FirdariaRuler::Mars,
                FirdariaRuler::NorthNode,
                FirdariaRuler::SouthNode,
                FirdariaRuler::Sun, FirdariaRuler::Venus,
                FirdariaRuler::Mercury,
            };
        constexpr std::array<double, 9>
            kNightAfterMarsStarts = {0.0, 9.0, 20.0, 32.0,
                                     39.0, 42.0, 44.0, 54.0,
                                     62.0};
        constexpr std::array<FirdariaRuler, 7>
            kNoNodeDayRulers = {
                FirdariaRuler::Sun, FirdariaRuler::Venus,
                FirdariaRuler::Mercury,
                FirdariaRuler::Moon,
                FirdariaRuler::Saturn,
                FirdariaRuler::Jupiter,
                FirdariaRuler::Mars,
            };
        constexpr std::array<double, 7>
            kNoNodeDayStarts = {0.0, 10.0, 18.0, 31.0,
                                40.0, 51.0, 63.0};

        const auto day_set =
            qizheng::western::firdaria_periods(day_chart);
        if (!day_set) {
            std::fprintf(stderr, "firdaria day: %s\n",
                         day_set.error().c_str());
            ++failures;
        } else {
            if (!day_set->day_chart ||
                !day_set->include_nodes ||
                day_set->node_placement !=
                    FirdariaNodePlacement::AfterAllPlanets ||
                day_set->subperiod_method !=
                    qizheng::western::FirdariaSubperiodMethod::
                        Equal ||
                day_set->cycle_count != 1 ||
                !near_abs(day_set->natal_jd_tdb,
                          2451545.0, 0.0) ||
                !near_abs(day_set->year_days, 365.2422,
                          0.0) ||
                !near_abs(
                    day_set->majors.back().end_age_years,
                    75.0, 1e-9)) {
                std::puts("firdaria day fields mismatch");
                ++failures;
            }
            failures += check_sequence(
                "firdaria day", *day_set, kDayRulers,
                kDayStarts);
        }

        const auto night_set =
            qizheng::western::firdaria_periods(night_chart);
        if (!night_set) {
            std::fprintf(stderr, "firdaria night: %s\n",
                         night_set.error().c_str());
            ++failures;
        } else {
            if (night_set->day_chart) {
                std::puts("firdaria night chart detected as day");
                ++failures;
            }
            failures += check_sequence(
                "firdaria night", *night_set, kNightRulers,
                kNightStarts);
        }

        qizheng::western::FirdariaOptions after_mars;
        after_mars.node_placement =
            FirdariaNodePlacement::AfterMars;
        const auto night_after_mars =
            qizheng::western::firdaria_periods(
                night_chart, after_mars);
        if (!night_after_mars) {
            std::fprintf(stderr,
                         "firdaria night after Mars: %s\n",
                         night_after_mars.error().c_str());
            ++failures;
        } else {
            if (night_after_mars->node_placement !=
                FirdariaNodePlacement::AfterMars) {
                std::puts(
                    "firdaria after-Mars placement not recorded");
                ++failures;
            }
            failures += check_sequence(
                "firdaria night after Mars",
                *night_after_mars,
                kNightAfterMarsRulers,
                kNightAfterMarsStarts);
        }
        const auto day_after_mars =
            qizheng::western::firdaria_periods(
                day_chart, after_mars);
        if (!day_after_mars) {
            std::fprintf(stderr,
                         "firdaria day after Mars: %s\n",
                         day_after_mars.error().c_str());
            ++failures;
        } else {
            failures += check_sequence(
                "firdaria day after Mars",
                *day_after_mars, kDayRulers, kDayStarts);
        }

        qizheng::western::FirdariaOptions no_nodes;
        no_nodes.include_nodes = false;
        const auto day_no_nodes =
            qizheng::western::firdaria_periods(
                day_chart, no_nodes);
        if (!day_no_nodes) {
            std::fprintf(stderr,
                         "firdaria day without nodes: %s\n",
                         day_no_nodes.error().c_str());
            ++failures;
        } else {
            if (day_no_nodes->include_nodes ||
                !near_abs(
                    day_no_nodes->majors.back()
                        .end_age_years,
                    70.0, 1e-9)) {
                std::puts(
                    "firdaria no-node fields mismatch");
                ++failures;
            }
            failures += check_sequence(
                "firdaria day without nodes",
                *day_no_nodes, kNoNodeDayRulers,
                kNoNodeDayStarts);
        }

        qizheng::western::FirdariaOptions ab_options;
        ab_options.subperiod_method =
            qizheng::western::FirdariaSubperiodMethod::
                AbProportional;
        const auto day_ab =
            qizheng::western::firdaria_periods(
                day_chart, ab_options);
        if (!day_ab) {
            std::fprintf(stderr,
                         "firdaria AB day: %s\n",
                         day_ab.error().c_str());
            ++failures;
        } else {
            if (day_ab->subperiod_method !=
                    qizheng::western::FirdariaSubperiodMethod::
                        AbProportional ||
                !day_ab->include_nodes ||
                day_ab->majors.size() != 9 ||
                !near_abs(
                    day_ab->majors.back()
                        .end_age_years,
                    75.0, 1e-9) ||
                !day_ab->majors[7].subperiods.empty() ||
                !day_ab->majors[8].subperiods.empty()) {
                std::puts(
                    "firdaria AB day fields mismatch");
                ++failures;
            }
            constexpr std::array<
                FirdariaRuler, 9>
                kAbDaySunSubperiods = {
                    FirdariaRuler::Sun,
                    FirdariaRuler::Venus,
                    FirdariaRuler::Mercury,
                    FirdariaRuler::Moon,
                    FirdariaRuler::Saturn,
                    FirdariaRuler::Jupiter,
                    FirdariaRuler::Mars,
                    FirdariaRuler::NorthNode,
                    FirdariaRuler::SouthNode,
                };
            constexpr std::array<
                FirdariaRuler, 9>
                kAbDayVenusSubperiods = {
                    FirdariaRuler::Venus,
                    FirdariaRuler::Mercury,
                    FirdariaRuler::Moon,
                    FirdariaRuler::Saturn,
                    FirdariaRuler::Jupiter,
                    FirdariaRuler::Mars,
                    FirdariaRuler::NorthNode,
                    FirdariaRuler::SouthNode,
                    FirdariaRuler::Sun,
                };
            failures += check_ab_major(
                "firdaria AB day Sun",
                *day_ab, 0,
                kAbDaySunSubperiods);
            failures += check_ab_major(
                "firdaria AB day Venus",
                *day_ab, 1,
                kAbDayVenusSubperiods);
            const double sun_second_start =
                day_ab->majors[0]
                    .subperiods[1]
                    .start_jd_tdb;
            const auto at_ab_second =
                qizheng::western::firdaria_at(
                    day_chart, sun_second_start,
                    ab_options);
            if (!at_ab_second ||
                !at_ab_second->subperiod ||
                at_ab_second->major.ruler !=
                    FirdariaRuler::Sun ||
                at_ab_second->subperiod->ruler !=
                    FirdariaRuler::Venus ||
                !near_abs(
                    at_ab_second->age_years,
                    10.0 * 10.0 / 75.0,
                    1e-9)) {
                std::puts(
                    "firdaria AB subperiod lookup "
                    "mismatch");
                ++failures;
            }
        }

        const auto night_ab =
            qizheng::western::firdaria_periods(
                night_chart, ab_options);
        if (!night_ab) {
            std::fprintf(stderr,
                         "firdaria AB night: %s\n",
                         night_ab.error().c_str());
            ++failures;
        } else {
            if (night_ab->day_chart) {
                std::puts(
                    "firdaria AB night detected as day");
                ++failures;
            }
            constexpr std::array<
                FirdariaRuler, 9>
                kAbNightMoonSubperiods = {
                    FirdariaRuler::Moon,
                    FirdariaRuler::Saturn,
                    FirdariaRuler::Jupiter,
                    FirdariaRuler::Mars,
                    FirdariaRuler::Sun,
                    FirdariaRuler::Venus,
                    FirdariaRuler::Mercury,
                    FirdariaRuler::NorthNode,
                    FirdariaRuler::SouthNode,
                };
            failures += check_ab_major(
                "firdaria AB night Moon",
                *night_ab, 0,
                kAbNightMoonSubperiods);
        }

        qizheng::western::FirdariaOptions
            ab_after_mars = ab_options;
        ab_after_mars.node_placement =
            FirdariaNodePlacement::AfterMars;
        const auto night_after_mars_ab =
            qizheng::western::firdaria_periods(
                night_chart, ab_after_mars);
        if (!night_after_mars_ab) {
            std::fprintf(
                stderr,
                "firdaria AB night after Mars: %s\n",
                night_after_mars_ab.error().c_str());
            ++failures;
        } else {
            constexpr std::array<
                FirdariaRuler, 9>
                kAbNightMarsSubperiods = {
                    FirdariaRuler::Mars,
                    FirdariaRuler::NorthNode,
                    FirdariaRuler::SouthNode,
                    FirdariaRuler::Sun,
                    FirdariaRuler::Venus,
                    FirdariaRuler::Mercury,
                    FirdariaRuler::Moon,
                    FirdariaRuler::Saturn,
                    FirdariaRuler::Jupiter,
                };
            failures += check_ab_major(
                "firdaria AB night after Mars",
                *night_after_mars_ab, 3,
                kAbNightMarsSubperiods);
        }

        qizheng::western::FirdariaOptions two_cycles;
        two_cycles.cycle_count = 2;
        const auto day_two_cycles =
            qizheng::western::firdaria_periods(
                day_chart, two_cycles);
        if (!day_two_cycles) {
            std::fprintf(stderr,
                         "firdaria two cycles: %s\n",
                         day_two_cycles.error().c_str());
            ++failures;
        } else {
            if (day_two_cycles->majors.size() != 18 ||
                !near_abs(
                    day_two_cycles->majors.back()
                        .end_age_years,
                    150.0, 1e-9)) {
                std::puts(
                    "firdaria two-cycle count or end mismatch");
                ++failures;
            }
            for (std::size_t index = 0;
                 index < 9 &&
                 index + 9 <
                     day_two_cycles->majors.size();
                 ++index) {
                const auto& first =
                    day_two_cycles->majors[index];
                const auto& second =
                    day_two_cycles->majors[index + 9];
                if (first.ruler != second.ruler ||
                    !near_abs(
                        second.start_age_years,
                        first.start_age_years + 75.0,
                        1e-9)) {
                    std::fprintf(
                        stderr,
                        "firdaria second cycle %zu mismatch\n",
                        index);
                    ++failures;
                }
            }
        }

        qizheng::western::FirdariaOptions custom_year;
        custom_year.year_days = 365.25;
        const auto day_custom =
            qizheng::western::firdaria_periods(
                day_chart, custom_year);
        if (!day_custom) {
            std::fprintf(stderr,
                         "firdaria custom year: %s\n",
                         day_custom.error().c_str());
            ++failures;
        } else {
            if (!near_abs(day_custom->year_days, 365.25,
                          0.0) ||
                !near_abs(
                    day_custom->majors.back()
                        .end_jd_tdb,
                    2451545.0 + 75.0 * 365.25, 1e-6)) {
                std::puts(
                    "firdaria custom year JD mismatch");
                ++failures;
            }
            failures += check_sequence(
                "firdaria custom year", *day_custom,
                kDayRulers, kDayStarts);
        }

        if (day_set) {
            const auto at_birth =
                qizheng::western::firdaria_at(
                    day_chart, day_set->natal_jd_tdb);
            if (!at_birth || !at_birth->subperiod ||
                at_birth->major.ruler !=
                    FirdariaRuler::Sun ||
                at_birth->subperiod->ruler !=
                    FirdariaRuler::Sun ||
                !near_abs(at_birth->age_years, 0.0, 0.0)) {
                std::puts(
                    "firdaria at birth mismatch");
                ++failures;
            }
            const auto at_venus =
                qizheng::western::firdaria_at(
                    day_chart,
                    day_set->majors[1].start_jd_tdb);
            if (!at_venus || !at_venus->subperiod ||
                at_venus->major.ruler !=
                    FirdariaRuler::Venus ||
                at_venus->subperiod->ruler !=
                    FirdariaRuler::Venus ||
                !near_abs(at_venus->age_years, 10.0,
                          1e-9)) {
                std::puts(
                    "firdaria at major boundary mismatch");
                ++failures;
            }
            const auto at_second_sub =
                qizheng::western::firdaria_at(
                    day_chart,
                    day_set->majors[0]
                        .subperiods[1].start_jd_tdb);
            if (!at_second_sub ||
                !at_second_sub->subperiod ||
                at_second_sub->major.ruler !=
                    FirdariaRuler::Sun ||
                at_second_sub->subperiod->ruler !=
                    FirdariaRuler::Venus) {
                std::puts(
                    "firdaria at subperiod boundary mismatch");
                ++failures;
            }
            const auto at_nodes =
                qizheng::western::firdaria_at(
                    day_chart,
                    2451545.0 + 71.0 * 365.2422);
            if (!at_nodes || at_nodes->subperiod ||
                at_nodes->major.ruler !=
                    FirdariaRuler::NorthNode) {
                std::puts(
                    "firdaria node major lookup mismatch");
                ++failures;
            }
            const auto day_after_end =
                qizheng::western::firdaria_at(
                    day_chart,
                    2451545.0 + 75.0 * 365.2422);
            if (day_after_end) {
                std::puts(
                    "firdaria accepted target at cycle end");
                ++failures;
            }
            const auto day_before_birth =
                qizheng::western::firdaria_at(
                    day_chart, 2451544.0);
            if (day_before_birth) {
                std::puts(
                    "firdaria accepted target before birth");
                ++failures;
            }
            if (day_two_cycles) {
                const auto second_cycle =
                    qizheng::western::firdaria_at(
                        day_chart,
                        2451545.0 + 75.0 * 365.2422,
                        two_cycles);
                if (!second_cycle ||
                    !second_cycle->subperiod ||
                    second_cycle->major.ruler !=
                        FirdariaRuler::Sun ||
                    !near_abs(second_cycle->age_years,
                              75.0, 1e-9)) {
                    std::puts(
                        "firdaria second-cycle lookup mismatch");
                    ++failures;
                }
            }
        }
        if (night_set) {
            const auto at_night_cross =
                qizheng::western::firdaria_at(
                    night_chart,
                    2451545.0 + 71.0 * 365.2422);
            if (!at_night_cross ||
                at_night_cross->subperiod ||
                at_night_cross->major.ruler !=
                    FirdariaRuler::NorthNode) {
                std::puts(
                    "firdaria night node lookup mismatch");
                ++failures;
            }
        }
        if (night_after_mars) {
            const auto at_after_mars_node =
                qizheng::western::firdaria_at(
                    night_chart,
                    2451545.0 + 40.0 * 365.2422,
                    after_mars);
            if (!at_after_mars_node ||
                at_after_mars_node->subperiod ||
                at_after_mars_node->major.ruler !=
                    FirdariaRuler::NorthNode) {
                std::puts(
                    "firdaria after-Mars node lookup mismatch");
                ++failures;
            }
            const auto at_after_mars_sun =
                qizheng::western::firdaria_at(
                    night_chart,
                    2451545.0 + 44.0 * 365.2422,
                    after_mars);
            if (!at_after_mars_sun ||
                !at_after_mars_sun->subperiod ||
                at_after_mars_sun->major.ruler !=
                    FirdariaRuler::Sun ||
                at_after_mars_sun->subperiod->ruler !=
                    FirdariaRuler::Sun) {
                std::puts(
                    "firdaria after-Mars Sun lookup mismatch");
                ++failures;
            }
        }

        auto missing_sun = day_chart;
        missing_sun.bodies[0].body = qizheng::Body::Earth;
        failures += expect_error(
            "firdaria missing Sun",
            qizheng::western::firdaria_periods(
                missing_sun));
        auto non_finite_sun_longitude = day_chart;
        non_finite_sun_longitude.bodies[0]
            .ecliptic.longitude_deg = std::nan("");
        failures += expect_error(
            "firdaria non-finite Sun longitude",
            qizheng::western::firdaria_periods(
                non_finite_sun_longitude));
        auto non_finite_sun_latitude = day_chart;
        non_finite_sun_latitude.bodies[0]
            .ecliptic.latitude_deg = std::nan("");
        failures += expect_error(
            "firdaria non-finite Sun latitude",
            qizheng::western::firdaria_periods(
                non_finite_sun_latitude));
        auto non_finite_natal = day_chart;
        non_finite_natal.request.jd_tdb = std::nan("");
        failures += expect_error(
            "firdaria non-finite natal",
            qizheng::western::firdaria_periods(
                non_finite_natal));
        auto invalid_gast = day_chart;
        invalid_gast.orientation.gast_deg = std::nan("");
        failures += expect_error(
            "firdaria non-finite GAST",
            qizheng::western::firdaria_periods(
                invalid_gast));
        auto invalid_obliquity = day_chart;
        invalid_obliquity.orientation
            .true_obliquity_deg = 0.0;
        failures += expect_error(
            "firdaria invalid obliquity",
            qizheng::western::firdaria_periods(
                invalid_obliquity));
        auto invalid_longitude = day_chart;
        invalid_longitude.request.location.longitude_deg =
            std::nan("");
        failures += expect_error(
            "firdaria non-finite location longitude",
            qizheng::western::firdaria_periods(
                invalid_longitude));
        auto invalid_latitude = day_chart;
        invalid_latitude.request.location.latitude_deg =
            90.0;
        failures += expect_error(
            "firdaria invalid location latitude",
            qizheng::western::firdaria_periods(
                invalid_latitude));

        qizheng::western::FirdariaOptions bad_year;
        bad_year.year_days = 0.0;
        failures += expect_error(
            "firdaria zero year_days",
            qizheng::western::firdaria_periods(
                day_chart, bad_year));
        qizheng::western::FirdariaOptions non_finite_year;
        non_finite_year.year_days = std::nan("");
        failures += expect_error(
            "firdaria non-finite year_days",
            qizheng::western::firdaria_periods(
                day_chart, non_finite_year));
        qizheng::western::FirdariaOptions zero_cycles;
        zero_cycles.cycle_count = 0;
        failures += expect_error(
            "firdaria zero cycles",
            qizheng::western::firdaria_periods(
                day_chart, zero_cycles));
        qizheng::western::FirdariaOptions bad_cycles;
        bad_cycles.cycle_count = 3;
        failures += expect_error(
            "firdaria invalid cycle count",
            qizheng::western::firdaria_periods(
                day_chart, bad_cycles));
        qizheng::western::FirdariaOptions bad_placement;
        bad_placement.node_placement =
            static_cast<FirdariaNodePlacement>(99);
        failures += expect_error(
            "firdaria invalid node placement",
            qizheng::western::firdaria_periods(
                day_chart, bad_placement));
        qizheng::western::FirdariaOptions ab_without_nodes;
        ab_without_nodes.subperiod_method =
            qizheng::western::FirdariaSubperiodMethod::
                AbProportional;
        ab_without_nodes.include_nodes = false;
        failures += expect_error(
            "firdaria AB requires nodes",
            qizheng::western::firdaria_periods(
                day_chart, ab_without_nodes));
        qizheng::western::FirdariaOptions bad_subperiod_method;
        bad_subperiod_method.subperiod_method =
            static_cast<
                qizheng::western::FirdariaSubperiodMethod>(
                99);
        failures += expect_error(
            "firdaria invalid subperiod method",
            qizheng::western::firdaria_periods(
                day_chart, bad_subperiod_method));
        failures += expect_error(
            "firdaria non-finite target",
            qizheng::western::firdaria_at(
                day_chart, std::nan("")));
    }

    {
        using ProfectionDirection =
            qizheng::western::ProfectionDirection;
        using ProfectionRuler =
            qizheng::western::ProfectionRuler;
        const qizheng::western::ChartRequest profection_request{
            2451545.0, 2451545.0, 2451545.0,
            qizheng::GeoLocation{0.0, 0.0}};
        qizheng::western::Chart profection_chart{
            profection_request,
            qizheng::EarthOrientation{},
            qizheng::western::Angles{100.0, 10.0},
            qizheng::western::HouseCusps{}, {}, {}};
        constexpr double kProfectionYearDays = 365.2422;
        const double natal = profection_request.jd_tdb;
        const auto base_origin =
            qizheng::western::zodiac_position(100.0);
        const double month_length =
            kProfectionYearDays / 12.0;
        const double day_length =
            kProfectionYearDays / 144.0;

        constexpr std::array<std::string_view, 7>
            kProfectionNames = {
                "太阳", "月亮", "水星", "金星",
                "火星", "木星", "土星",
            };
        for (std::size_t index = 0;
             index < kProfectionNames.size(); ++index) {
            if (qizheng::western::profection_ruler_name(
                    static_cast<ProfectionRuler>(index)) !=
                kProfectionNames[index]) {
                std::fprintf(
                    stderr,
                    "profection ruler %zu name mismatch\n",
                    index);
                ++failures;
            }
        }
        if (!qizheng::western::profection_ruler_name(
                 static_cast<ProfectionRuler>(99))
                 .empty()) {
            std::puts(
                "unknown profection ruler name should be empty");
            ++failures;
        }

        constexpr std::array<qizheng::western::ZodiacSign, 14>
            kYearSigns = {
                qizheng::western::ZodiacSign::Cancer,
                qizheng::western::ZodiacSign::Leo,
                qizheng::western::ZodiacSign::Virgo,
                qizheng::western::ZodiacSign::Libra,
                qizheng::western::ZodiacSign::Scorpio,
                qizheng::western::ZodiacSign::Sagittarius,
                qizheng::western::ZodiacSign::Capricorn,
                qizheng::western::ZodiacSign::Aquarius,
                qizheng::western::ZodiacSign::Pisces,
                qizheng::western::ZodiacSign::Aries,
                qizheng::western::ZodiacSign::Taurus,
                qizheng::western::ZodiacSign::Gemini,
                qizheng::western::ZodiacSign::Cancer,
                qizheng::western::ZodiacSign::Leo,
            };
        constexpr std::array<ProfectionRuler, 14>
            kYearRulers = {
                ProfectionRuler::Moon,
                ProfectionRuler::Sun,
                ProfectionRuler::Mercury,
                ProfectionRuler::Venus,
                ProfectionRuler::Mars,
                ProfectionRuler::Jupiter,
                ProfectionRuler::Saturn,
                ProfectionRuler::Saturn,
                ProfectionRuler::Jupiter,
                ProfectionRuler::Mars,
                ProfectionRuler::Venus,
                ProfectionRuler::Mercury,
                ProfectionRuler::Moon,
                ProfectionRuler::Sun,
            };
        constexpr std::array<qizheng::western::ZodiacSign, 12>
            kMonthSigns = {
                qizheng::western::ZodiacSign::Cancer,
                qizheng::western::ZodiacSign::Leo,
                qizheng::western::ZodiacSign::Virgo,
                qizheng::western::ZodiacSign::Libra,
                qizheng::western::ZodiacSign::Scorpio,
                qizheng::western::ZodiacSign::Sagittarius,
                qizheng::western::ZodiacSign::Capricorn,
                qizheng::western::ZodiacSign::Aquarius,
                qizheng::western::ZodiacSign::Pisces,
                qizheng::western::ZodiacSign::Aries,
                qizheng::western::ZodiacSign::Taurus,
                qizheng::western::ZodiacSign::Gemini,
            };
        constexpr std::array<ProfectionRuler, 12>
            kMonthRulers = {
                ProfectionRuler::Moon,
                ProfectionRuler::Sun,
                ProfectionRuler::Mercury,
                ProfectionRuler::Venus,
                ProfectionRuler::Mars,
                ProfectionRuler::Jupiter,
                ProfectionRuler::Saturn,
                ProfectionRuler::Saturn,
                ProfectionRuler::Jupiter,
                ProfectionRuler::Mars,
                ProfectionRuler::Venus,
                ProfectionRuler::Mercury,
            };

        for (std::size_t age = 0;
             age < kYearSigns.size(); ++age) {
            const double target =
                natal +
                static_cast<double>(age) *
                    kProfectionYearDays;
            const auto result =
                qizheng::western::profection_at(
                    profection_chart, target);
            if (!result) {
                std::fprintf(
                    stderr,
                    "profection age %zu: %s\n", age,
                    result.error().c_str());
                ++failures;
                continue;
            }
            const auto& row = *result;
            if (row.completed_years !=
                    static_cast<std::uint64_t>(age) ||
                !near_abs(row.age_years,
                          static_cast<double>(age),
                          1e-9) ||
                row.month_index != 0 ||
                row.direction !=
                    ProfectionDirection::Direct ||
                row.year.sign != kYearSigns[age] ||
                row.year.ruler != kYearRulers[age] ||
                row.year.house !=
                    static_cast<std::uint8_t>(
                        age % 12 + 1) ||
                row.month.sign != row.year.sign ||
                row.month.ruler != row.year.ruler ||
                row.month.house != row.year.house ||
                row.day_index != 0 ||
                row.day.sign != row.year.sign ||
                row.day.ruler != row.year.ruler ||
                row.day.house != row.year.house ||
                !near_abs(row.origin_longitude_deg,
                          100.0, 1e-9) ||
                !base_origin ||
                row.origin_zodiac.sign !=
                    base_origin->sign ||
                !near_abs(
                    row.origin_zodiac.degree_in_sign,
                    base_origin->degree_in_sign,
                    1e-9) ||
                !near_abs(
                    row.year.start_jd_tdb,
                    natal +
                        static_cast<double>(age) *
                            kProfectionYearDays,
                    1e-9) ||
                !near_abs(
                    row.year.end_jd_tdb,
                    natal +
                        static_cast<double>(age + 1) *
                            kProfectionYearDays,
                    1e-9) ||
                !near_abs(
                    row.month.start_jd_tdb,
                    row.year.start_jd_tdb,
                    1e-9) ||
                !near_abs(
                    row.month.end_jd_tdb,
                    row.year.start_jd_tdb +
                        kProfectionYearDays / 12.0,
                    1e-9) ||
                !near_abs(
                    row.day.start_jd_tdb,
                    row.year.start_jd_tdb,
                    1e-9) ||
                !near_abs(
                    row.day.end_jd_tdb,
                    row.year.start_jd_tdb +
                        day_length,
                    1e-9)) {
                std::fprintf(
                    stderr,
                    "profection age %zu mismatch\n", age);
                ++failures;
            }
        }

        for (std::size_t month = 0;
             month < kMonthSigns.size(); ++month) {
            const double target =
                natal +
                static_cast<double>(month) *
                    month_length;
            const auto result =
                qizheng::western::profection_at(
                    profection_chart, target);
            if (!result ||
                result->completed_years != 0 ||
                result->month_index !=
                    static_cast<std::uint8_t>(month) ||
                result->year.sign != kYearSigns[0] ||
                result->year.ruler != kYearRulers[0] ||
                result->year.house != 1 ||
                result->month.sign != kMonthSigns[month] ||
                result->month.ruler !=
                    kMonthRulers[month] ||
                result->month.house !=
                    static_cast<std::uint8_t>(
                        month + 1) ||
                result->day_index != 0 ||
                result->day.sign !=
                    kMonthSigns[month] ||
                result->day.ruler !=
                    kMonthRulers[month] ||
                result->day.house !=
                    static_cast<std::uint8_t>(
                        month + 1) ||
                !near_abs(
                    result->month.start_jd_tdb,
                    natal +
                        static_cast<double>(month) *
                            month_length,
                    1e-9) ||
                !near_abs(
                    result->month.end_jd_tdb,
                    month == 11
                        ? natal + kProfectionYearDays
                        : natal +
                              static_cast<double>(month + 1) *
                                  month_length,
                    1e-9) ||
                !near_abs(
                    result->day.start_jd_tdb,
                    result->month.start_jd_tdb,
                    1e-9) ||
                !near_abs(
                    result->day.end_jd_tdb,
                    result->month.start_jd_tdb +
                        day_length,
                    1e-9)) {
                std::fprintf(
                    stderr,
                    "profection month %zu mismatch\n",
                    month);
                ++failures;
            }
        }

        for (std::size_t day = 0;
             day < kMonthSigns.size(); ++day) {
            const double target =
                natal +
                static_cast<double>(day) * day_length;
            const auto result =
                qizheng::western::profection_at(
                    profection_chart, target);
            if (!result ||
                result->completed_years != 0 ||
                result->month_index != 0 ||
                result->day_index !=
                    static_cast<std::uint8_t>(day) ||
                result->year.sign != kYearSigns[0] ||
                result->month.sign != kMonthSigns[0] ||
                result->day.sign != kMonthSigns[day] ||
                result->day.ruler !=
                    kMonthRulers[day] ||
                result->day.house !=
                    static_cast<std::uint8_t>(
                        day + 1) ||
                !near_abs(
                    result->day.start_jd_tdb,
                    natal +
                        static_cast<double>(day) *
                            day_length,
                    1e-9) ||
                !near_abs(
                    result->day.end_jd_tdb,
                    day == 11
                        ? natal + month_length
                        : natal +
                              static_cast<double>(day + 1) *
                                  day_length,
                    1e-9)) {
                std::fprintf(
                    stderr,
                    "profection day %zu mismatch\n",
                    day);
                ++failures;
            }
        }

        const double day_boundary =
            natal + 3.0 * day_length;
        const auto at_day_boundary =
            qizheng::western::profection_at(
                profection_chart, day_boundary);
        if (!at_day_boundary ||
            at_day_boundary->day_index != 3 ||
            at_day_boundary->day.sign !=
                kMonthSigns[3] ||
            at_day_boundary->day.house != 4) {
            std::puts(
                "profection day boundary mismatch");
            ++failures;
        }
        const auto before_day_boundary =
            qizheng::western::profection_at(
                profection_chart,
                std::nextafter(day_boundary, 0.0));
        if (!before_day_boundary ||
            before_day_boundary->day_index != 2 ||
            before_day_boundary->day.sign !=
                kMonthSigns[2] ||
            before_day_boundary->day.house != 3) {
            std::puts(
                "profection before day boundary mismatch");
            ++failures;
        }

        const double month_boundary =
            natal + 6.0 * month_length;
        const auto at_month_boundary =
            qizheng::western::profection_at(
                profection_chart, month_boundary);
        if (!at_month_boundary ||
            at_month_boundary->month_index != 6 ||
            at_month_boundary->month.sign !=
                kMonthSigns[6] ||
            at_month_boundary->month.house != 7 ||
            at_month_boundary->day_index != 0 ||
            at_month_boundary->day.sign !=
                kMonthSigns[6] ||
            at_month_boundary->day.house != 7) {
            std::puts(
                "profection month boundary mismatch");
            ++failures;
        }
        const auto before_month_boundary =
            qizheng::western::profection_at(
                profection_chart,
                std::nextafter(month_boundary, 0.0));
        if (!before_month_boundary ||
            before_month_boundary->month_index != 5 ||
            before_month_boundary->month.sign !=
                kMonthSigns[5] ||
            before_month_boundary->month.house != 6 ||
            before_month_boundary->day_index != 11) {
            std::puts(
                "profection before month boundary mismatch");
            ++failures;
        }
        const double year_boundary =
            natal + kProfectionYearDays;
        const auto at_year_boundary =
            qizheng::western::profection_at(
                profection_chart, year_boundary);
        if (!at_year_boundary ||
            at_year_boundary->completed_years != 1 ||
            at_year_boundary->month_index != 0 ||
            at_year_boundary->year.sign !=
                kYearSigns[1] ||
            at_year_boundary->year.house != 2 ||
            at_year_boundary->day_index != 0 ||
            at_year_boundary->day.sign !=
                kYearSigns[1] ||
            at_year_boundary->day.house != 2) {
            std::puts(
                "profection year boundary mismatch");
            ++failures;
        }
        const auto before_year_boundary =
            qizheng::western::profection_at(
                profection_chart,
                std::nextafter(year_boundary, 0.0));
        if (!before_year_boundary ||
            before_year_boundary->completed_years != 0 ||
            before_year_boundary->month_index != 11 ||
            before_year_boundary->year.sign !=
                kYearSigns[0] ||
            before_year_boundary->year.house != 1 ||
            before_year_boundary->month.sign !=
                kMonthSigns[11] ||
            before_year_boundary->month.house != 12 ||
            before_year_boundary->day_index != 11) {
            std::puts(
                "profection before year boundary mismatch");
            ++failures;
        }

        qizheng::western::ProfectionOptions custom_origin;
        custom_origin.origin_longitude_deg = 0.0;
        const auto from_aries =
            qizheng::western::profection_at(
                profection_chart, year_boundary,
                custom_origin);
        if (!from_aries ||
            from_aries->origin_longitude_deg != 0.0 ||
            from_aries->origin_zodiac.sign !=
                qizheng::western::ZodiacSign::Aries ||
            from_aries->year.sign !=
                qizheng::western::ZodiacSign::Taurus ||
            from_aries->year.ruler !=
                ProfectionRuler::Venus ||
            from_aries->year.house != 2) {
            std::puts(
                "profection custom origin mismatch");
            ++failures;
        }
        qizheng::western::ProfectionOptions negative_origin;
        negative_origin.origin_longitude_deg = -10.0;
        const auto from_normalized_origin =
            qizheng::western::profection_at(
                profection_chart, year_boundary,
                negative_origin);
        if (!from_normalized_origin ||
            !near_abs(
                from_normalized_origin
                    ->origin_longitude_deg,
                350.0, 1e-9) ||
            from_normalized_origin
                    ->origin_zodiac.sign !=
                qizheng::western::ZodiacSign::Pisces ||
            !near_abs(
                from_normalized_origin
                    ->origin_zodiac.degree_in_sign,
                20.0, 1e-9) ||
            from_normalized_origin->year.sign !=
                qizheng::western::ZodiacSign::Aries ||
            from_normalized_origin->year.ruler !=
                ProfectionRuler::Mars) {
            std::puts(
                "profection normalized origin mismatch");
            ++failures;
        }

        qizheng::western::ProfectionOptions converse;
        converse.direction =
            ProfectionDirection::Converse;
        const auto converse_year =
            qizheng::western::profection_at(
                profection_chart, year_boundary,
                converse);
        if (!converse_year ||
            converse_year->completed_years != 1 ||
            converse_year->year.sign !=
                qizheng::western::ZodiacSign::Gemini ||
            converse_year->year.ruler !=
                ProfectionRuler::Mercury ||
            converse_year->year.house != 2) {
            std::puts(
                "profection converse year mismatch");
            ++failures;
        }
        const auto converse_month =
            qizheng::western::profection_at(
                profection_chart,
                natal + month_length, converse);
        if (!converse_month ||
            converse_month->completed_years != 0 ||
            converse_month->month_index != 1 ||
            converse_month->year.sign !=
                kYearSigns[0] ||
            converse_month->month.sign !=
                qizheng::western::ZodiacSign::Gemini ||
            converse_month->month.house != 2 ||
            converse_month->day_index != 0 ||
            converse_month->day.sign !=
                converse_month->month.sign ||
            converse_month->day.house != 2) {
            std::puts(
                "profection converse month mismatch");
            ++failures;
        }
        const auto converse_day =
            qizheng::western::profection_at(
                profection_chart,
                natal + day_length, converse);
        if (!converse_day ||
            converse_day->completed_years != 0 ||
            converse_day->month_index != 0 ||
            converse_day->day_index != 1 ||
            converse_day->day.sign !=
                qizheng::western::ZodiacSign::Gemini ||
            converse_day->day.ruler !=
                ProfectionRuler::Mercury ||
            converse_day->day.house != 2) {
            std::puts(
                "profection converse day mismatch");
            ++failures;
        }

        auto custom_origin_chart = profection_chart;
        custom_origin_chart.angles.ascendant_deg =
            std::nan("");
        const auto with_explicit_origin =
            qizheng::western::profection_at(
                custom_origin_chart, natal,
                custom_origin);
        if (!with_explicit_origin ||
            with_explicit_origin->year.sign !=
                qizheng::western::ZodiacSign::Aries ||
            with_explicit_origin->year.house != 1) {
            std::puts(
                "profection explicit origin with missing "
                "ascendant mismatch");
            ++failures;
        }

        qizheng::western::ProfectionOptions custom_year;
        custom_year.year_days = 365.25;
        const auto with_custom_year =
            qizheng::western::profection_at(
                profection_chart,
                natal + 365.25, custom_year);
        if (!with_custom_year ||
            with_custom_year->completed_years != 1 ||
            with_custom_year->year.sign !=
                kYearSigns[1] ||
            with_custom_year->year.house != 2 ||
            !near_abs(with_custom_year->year_days,
                      365.25, 0.0)) {
            std::puts(
                "profection custom year mismatch");
            ++failures;
        }

        constexpr double kMonth13Length =
            kProfectionYearDays / 13.0;
        constexpr double kDay13Length =
            kProfectionYearDays / 169.0;
        const auto default_division =
            qizheng::western::profection_at(
                profection_chart, natal);
        if (!default_division ||
            default_division->division !=
                qizheng::western::ProfectionDivision::
                    TwelveEqual) {
            std::puts(
                "profection default division mismatch");
            ++failures;
        }
        qizheng::western::ProfectionOptions thirteen;
        thirteen.division =
            qizheng::western::ProfectionDivision::
                ThirteenEqual;
        const auto thirteen_birth =
            qizheng::western::profection_at(
                profection_chart, natal, thirteen);
        if (!thirteen_birth ||
            thirteen_birth->division !=
                qizheng::western::ProfectionDivision::
                    ThirteenEqual ||
            thirteen_birth->completed_years != 0 ||
            thirteen_birth->month_index != 0 ||
            thirteen_birth->day_index != 0 ||
            thirteen_birth->year.sign !=
                kYearSigns[0] ||
            thirteen_birth->month.sign !=
                kMonthSigns[0] ||
            thirteen_birth->day.sign !=
                thirteen_birth->month.sign ||
            thirteen_birth->day.ruler !=
                thirteen_birth->month.ruler ||
            thirteen_birth->day.house != 1 ||
            !near_abs(
                thirteen_birth->month.end_jd_tdb,
                natal + kMonth13Length, 1e-9) ||
            !near_abs(
                thirteen_birth->day.end_jd_tdb,
                natal + kDay13Length, 1e-9)) {
            std::puts(
                "profection thirteen birth mismatch");
            ++failures;
        }

        for (std::size_t month = 0; month < 13; ++month) {
            const double target =
                natal +
                static_cast<double>(month) *
                    kMonth13Length;
            const auto result =
                qizheng::western::profection_at(
                    profection_chart, target, thirteen);
            const std::size_t sign_index = month % 12;
            if (!result ||
                result->division !=
                    qizheng::western::ProfectionDivision::
                        ThirteenEqual ||
                result->completed_years != 0 ||
                result->month_index !=
                    static_cast<std::uint8_t>(month) ||
                result->month.sign !=
                    kMonthSigns[sign_index] ||
                result->month.ruler !=
                    kMonthRulers[sign_index] ||
                result->month.house !=
                    static_cast<std::uint8_t>(
                        sign_index + 1) ||
                result->day_index != 0 ||
                result->day.sign !=
                    result->month.sign ||
                result->day.house !=
                    result->month.house ||
                !near_abs(
                    result->month.start_jd_tdb,
                    natal +
                        static_cast<double>(month) *
                            kMonth13Length,
                    1e-9) ||
                !near_abs(
                    result->month.end_jd_tdb,
                    month == 12
                        ? natal + kProfectionYearDays
                        : natal +
                              static_cast<double>(month + 1) *
                                  kMonth13Length,
                    1e-9) ||
                !near_abs(
                    result->day.end_jd_tdb,
                    result->month.start_jd_tdb +
                        kDay13Length,
                    1e-9)) {
                std::fprintf(
                    stderr,
                    "profection thirteen month %zu mismatch\n",
                    month);
                ++failures;
            }
        }

        for (std::size_t day = 0; day < 13; ++day) {
            const double target =
                natal +
                static_cast<double>(day) *
                    kDay13Length;
            const auto result =
                qizheng::western::profection_at(
                    profection_chart, target, thirteen);
            const std::size_t sign_index = day % 12;
            if (!result ||
                result->completed_years != 0 ||
                result->month_index != 0 ||
                result->day_index !=
                    static_cast<std::uint8_t>(day) ||
                result->day.sign !=
                    kMonthSigns[sign_index] ||
                result->day.ruler !=
                    kMonthRulers[sign_index] ||
                result->day.house !=
                    static_cast<std::uint8_t>(
                        sign_index + 1) ||
                !near_abs(
                    result->day.start_jd_tdb,
                    natal +
                        static_cast<double>(day) *
                            kDay13Length,
                    1e-9) ||
                !near_abs(
                    result->day.end_jd_tdb,
                    day == 12
                        ? natal + kMonth13Length
                        : natal +
                              static_cast<double>(day + 1) *
                                  kDay13Length,
                    1e-9)) {
                std::fprintf(
                    stderr,
                    "profection thirteen day %zu mismatch\n",
                    day);
                ++failures;
            }
        }

        const double month13_boundary =
            natal + kMonth13Length;
        const auto before_month13_boundary =
            qizheng::western::profection_at(
                profection_chart,
                std::nextafter(month13_boundary, 0.0),
                thirteen);
        if (!before_month13_boundary ||
            before_month13_boundary->month_index != 0 ||
            before_month13_boundary->day_index != 12 ||
            before_month13_boundary->day.sign !=
                kMonthSigns[0] ||
            before_month13_boundary->day.house != 1) {
            std::puts(
                "profection thirteen before month boundary mismatch");
            ++failures;
        }
        const auto at_month13_boundary =
            qizheng::western::profection_at(
                profection_chart, month13_boundary,
                thirteen);
        if (!at_month13_boundary ||
            at_month13_boundary->month_index != 1 ||
            at_month13_boundary->month.sign !=
                kMonthSigns[1] ||
            at_month13_boundary->month.house != 2 ||
            at_month13_boundary->day_index != 0 ||
            at_month13_boundary->day.sign !=
                at_month13_boundary->month.sign ||
            at_month13_boundary->day.house != 2) {
            std::puts(
                "profection thirteen month boundary mismatch");
            ++failures;
        }

        const double year13_boundary =
            natal + kProfectionYearDays;
        const auto before_year13_boundary =
            qizheng::western::profection_at(
                profection_chart,
                std::nextafter(year13_boundary, 0.0),
                thirteen);
        if (!before_year13_boundary ||
            before_year13_boundary->completed_years != 0 ||
            before_year13_boundary->month_index != 12 ||
            before_year13_boundary->month.sign !=
                kMonthSigns[0] ||
            before_year13_boundary->month.house != 1 ||
            before_year13_boundary->day_index != 12 ||
            before_year13_boundary->day.sign !=
                kMonthSigns[0] ||
            before_year13_boundary->day.house != 1) {
            std::puts(
                "profection thirteen before year boundary mismatch");
            ++failures;
        }
        const auto at_year13_boundary =
            qizheng::western::profection_at(
                profection_chart, year13_boundary,
                thirteen);
        if (!at_year13_boundary ||
            at_year13_boundary->completed_years != 1 ||
            at_year13_boundary->month_index != 0 ||
            at_year13_boundary->year.sign !=
                kYearSigns[1] ||
            at_year13_boundary->month.sign !=
                kYearSigns[1] ||
            at_year13_boundary->month.house != 2 ||
            at_year13_boundary->day_index != 0 ||
            at_year13_boundary->day.sign !=
                at_year13_boundary->month.sign ||
            at_year13_boundary->day.house != 2) {
            std::puts(
                "profection thirteen year boundary mismatch");
            ++failures;
        }

        qizheng::western::ProfectionOptions
            thirteen_converse;
        thirteen_converse.division =
            qizheng::western::ProfectionDivision::
                ThirteenEqual;
        thirteen_converse.direction =
            ProfectionDirection::Converse;
        const auto converse_thirteen_month =
            qizheng::western::profection_at(
                profection_chart, month13_boundary,
                thirteen_converse);
        const auto converse_thirteen_day =
            qizheng::western::profection_at(
                profection_chart,
                natal + kDay13Length,
                thirteen_converse);
        if (!converse_thirteen_month ||
            converse_thirteen_month->month_index != 1 ||
            converse_thirteen_month->month.sign !=
                kMonthSigns[11] ||
            converse_thirteen_month->month.house != 2 ||
            converse_thirteen_month->day_index != 0 ||
            converse_thirteen_month->day.sign !=
                converse_thirteen_month->month.sign ||
            !converse_thirteen_day ||
            converse_thirteen_day->day_index != 1 ||
            converse_thirteen_day->day.sign !=
                kMonthSigns[11] ||
            converse_thirteen_day->day.house != 2) {
            std::puts(
                "profection thirteen converse mismatch");
            ++failures;
        }

        qizheng::western::ProfectionOptions
            thirteen_custom_year;
        thirteen_custom_year.division =
            qizheng::western::ProfectionDivision::
                ThirteenEqual;
        thirteen_custom_year.year_days = 390.0;
        const auto custom_thirteen =
            qizheng::western::profection_at(
                profection_chart, natal + 390.0,
                thirteen_custom_year);
        if (!custom_thirteen ||
            custom_thirteen->completed_years != 1 ||
            custom_thirteen->month_index != 0 ||
            custom_thirteen->month.sign !=
                kYearSigns[1] ||
            custom_thirteen->day_index != 0 ||
            !near_abs(
                custom_thirteen->year_days,
                390.0, 0.0) ||
            !near_abs(
                custom_thirteen->year.start_jd_tdb,
                natal + 390.0, 1e-9)) {
            std::puts(
                "profection thirteen custom year mismatch");
            ++failures;
        }

        failures += expect_error(
            "profection before birth",
            qizheng::western::profection_at(
                profection_chart, natal - 1.0));
        failures += expect_error(
            "profection non-finite target",
            qizheng::western::profection_at(
                profection_chart, std::nan("")));
        auto non_finite_profection_natal =
            profection_chart;
        non_finite_profection_natal.request.jd_tdb =
            std::nan("");
        failures += expect_error(
            "profection non-finite natal",
            qizheng::western::profection_at(
                non_finite_profection_natal, natal));
        qizheng::western::ProfectionOptions bad_profection_year;
        bad_profection_year.year_days = 0.0;
        failures += expect_error(
            "profection zero year_days",
            qizheng::western::profection_at(
                profection_chart, natal,
                bad_profection_year));
        qizheng::western::ProfectionOptions
            non_finite_profection_year;
        non_finite_profection_year.year_days =
            std::nan("");
        failures += expect_error(
            "profection non-finite year_days",
            qizheng::western::profection_at(
                profection_chart, natal,
                non_finite_profection_year));
        qizheng::western::ProfectionOptions
            bad_profection_direction;
        bad_profection_direction.direction =
            static_cast<ProfectionDirection>(99);
        failures += expect_error(
            "profection invalid direction",
            qizheng::western::profection_at(
                profection_chart, natal,
                bad_profection_direction));
        qizheng::western::ProfectionOptions
            bad_profection_division;
        bad_profection_division.division =
            static_cast<qizheng::western::ProfectionDivision>(
                99);
        failures += expect_error(
            "profection invalid division",
            qizheng::western::profection_at(
                profection_chart, natal,
                bad_profection_division));
        qizheng::western::ProfectionOptions
            non_finite_profection_origin;
        non_finite_profection_origin
            .origin_longitude_deg = std::nan("");
        failures += expect_error(
            "profection non-finite origin",
            qizheng::western::profection_at(
                profection_chart, natal,
                non_finite_profection_origin));
        auto missing_profection_ascendant =
            profection_chart;
        missing_profection_ascendant.angles
            .ascendant_deg = std::nan("");
        failures += expect_error(
            "profection missing ascendant",
            qizheng::western::profection_at(
                missing_profection_ascendant, natal));
        failures += expect_error(
            "profection excessively large age",
            qizheng::western::profection_at(
                profection_chart, natal + 1e300));
    }

    {
        using qizheng::western::MedievalProfectionOptions;
        using qizheng::western::ProfectionDirection;
        using qizheng::western::ProfectionRuler;
        using qizheng::western::ZodiacSign;
        constexpr double kYearDays = 365.2422;
        const qizheng::western::ChartRequest request{
            2451545.0, 2451545.0, 2451545.0,
            qizheng::GeoLocation{0.0, 0.0}};
        qizheng::western::Chart chart{
            request,
            qizheng::EarthOrientation{},
            qizheng::western::Angles{100.0, 10.0},
            qizheng::western::HouseCusps{}, {}, {}};
        const double natal = chart.request.jd_tdb;

        const auto at_birth =
            qizheng::western::medieval_profection_at(
                chart, natal);
        const auto half_year =
            qizheng::western::medieval_profection_at(
                chart, natal + 0.5 * kYearDays);
        const auto one_year =
            qizheng::western::medieval_profection_at(
                chart, natal + kYearDays);
        if (!at_birth || !half_year || !one_year ||
            at_birth->completed_years != 0 ||
            !near_abs(at_birth->age_years, 0.0, 1e-12) ||
            at_birth->origin_zodiac.sign !=
                ZodiacSign::Cancer ||
            !near_abs(at_birth->origin_zodiac.degree_in_sign,
                      10.0, 1e-9) ||
            !near_abs(at_birth->shift_deg, 0.0, 1e-12) ||
            !near_abs(at_birth->progressed_longitude_deg,
                      100.0, 1e-9) ||
            at_birth->progressed_zodiac.sign !=
                ZodiacSign::Cancer ||
            !near_abs(
                at_birth->progressed_zodiac.degree_in_sign,
                10.0, 1e-9) ||
            at_birth->year_sign != ZodiacSign::Cancer ||
            at_birth->year_ruler != ProfectionRuler::Moon ||
            at_birth->direction !=
                ProfectionDirection::Direct ||
            half_year->completed_years != 0 ||
            !near_abs(half_year->shift_deg, 15.0, 1e-9) ||
            !near_abs(half_year->progressed_longitude_deg,
                      115.0, 1e-9) ||
            half_year->progressed_zodiac.sign !=
                ZodiacSign::Cancer ||
            !near_abs(
                half_year->progressed_zodiac.degree_in_sign,
                25.0, 1e-9) ||
            half_year->year_sign != ZodiacSign::Cancer ||
            half_year->year_ruler != ProfectionRuler::Moon ||
            one_year->completed_years != 1 ||
            !near_abs(one_year->shift_deg, 30.0, 1e-9) ||
            !near_abs(one_year->progressed_longitude_deg,
                      130.0, 1e-9) ||
            one_year->progressed_zodiac.sign !=
                ZodiacSign::Leo ||
            !near_abs(
                one_year->progressed_zodiac.degree_in_sign,
                10.0, 1e-9) ||
            one_year->year_sign != ZodiacSign::Leo ||
            one_year->year_ruler != ProfectionRuler::Sun) {
            std::puts("medieval profection basic mismatch");
            ++failures;
        }

        qizheng::western::MedievalProfectionOptions
            public_case;
        public_case.origin_longitude_deg = 345.0;
        const auto public_example =
            qizheng::western::medieval_profection_at(
                chart, natal + 12.5 * kYearDays, public_case);
        if (!public_example ||
            public_example->completed_years != 12 ||
            !near_abs(public_example->shift_deg,
                      375.0, 1e-9) ||
            !near_abs(public_example->progressed_longitude_deg,
                      0.0, 1e-9) ||
            public_example->progressed_zodiac.sign !=
                ZodiacSign::Aries ||
            public_example->year_sign != ZodiacSign::Pisces ||
            public_example->year_ruler !=
                ProfectionRuler::Jupiter ||
            public_example->origin_zodiac.sign !=
                ZodiacSign::Pisces ||
            !near_abs(
                public_example->origin_zodiac.degree_in_sign,
                15.0, 1e-9)) {
            std::puts(
                "medieval profection 12.5 year example mismatch");
            ++failures;
        }

        qizheng::western::MedievalProfectionOptions
            converse;
        converse.direction =
            ProfectionDirection::Converse;
        const auto converse_result =
            qizheng::western::medieval_profection_at(
                chart, natal + 1.5 * kYearDays,
                converse);
        if (!converse_result ||
            converse_result->completed_years != 1 ||
            !near_abs(converse_result->shift_deg,
                      -45.0, 1e-9) ||
            !near_abs(
                converse_result->progressed_longitude_deg,
                55.0, 1e-9) ||
            converse_result->progressed_zodiac.sign !=
                ZodiacSign::Taurus ||
            converse_result->year_sign !=
                ZodiacSign::Gemini ||
            converse_result->year_ruler !=
                ProfectionRuler::Mercury) {
            std::puts("medieval profection converse mismatch");
            ++failures;
        }

        qizheng::western::MedievalProfectionOptions
            custom_year;
        custom_year.year_days = 365.25;
        const auto custom_year_result =
            qizheng::western::medieval_profection_at(
                chart, natal + 365.25, custom_year);
        if (!custom_year_result ||
            custom_year_result->completed_years != 1 ||
            !near_abs(custom_year_result->shift_deg,
                      30.0, 1e-9) ||
            !near_abs(custom_year_result->year_days,
                      365.25, 0.0) ||
            custom_year_result->year_sign !=
                ZodiacSign::Leo ||
            custom_year_result->year_ruler !=
                ProfectionRuler::Sun) {
            std::puts(
                "medieval profection custom year mismatch");
            ++failures;
        }

        const double year_boundary =
            natal + kYearDays;
        const auto before_year =
            qizheng::western::medieval_profection_at(
                chart,
                std::nextafter(year_boundary, 0.0));
        const auto after_year =
            qizheng::western::medieval_profection_at(
                chart, year_boundary + 1e-6);
        if (!before_year || !after_year ||
            before_year->completed_years != 0 ||
            before_year->year_sign != ZodiacSign::Cancer ||
            before_year->year_ruler !=
                ProfectionRuler::Moon ||
            after_year->completed_years != 1 ||
            after_year->year_sign != ZodiacSign::Leo ||
            after_year->year_ruler !=
                ProfectionRuler::Sun) {
            std::puts(
                "medieval profection year boundary mismatch");
            ++failures;
        }

        auto missing_ascendant = chart;
        missing_ascendant.angles.ascendant_deg = std::nan("");
        const auto explicit_origin =
            qizheng::western::medieval_profection_at(
                missing_ascendant,
                natal + 12.5 * kYearDays, public_case);
        if (!explicit_origin ||
            explicit_origin->year_sign !=
                ZodiacSign::Pisces ||
            explicit_origin->year_ruler !=
                ProfectionRuler::Jupiter ||
            !near_abs(
                explicit_origin->progressed_longitude_deg,
                0.0, 1e-9)) {
            std::puts(
                "medieval profection explicit origin mismatch");
            ++failures;
        }

        failures += expect_error(
            "medieval profection before birth",
            qizheng::western::medieval_profection_at(
                chart, natal - 1.0));
        failures += expect_error(
            "medieval profection non-finite target",
            qizheng::western::medieval_profection_at(
                chart, std::nan("")));
        auto non_finite_natal = chart;
        non_finite_natal.request.jd_tdb = std::nan("");
        failures += expect_error(
            "medieval profection non-finite natal",
            qizheng::western::medieval_profection_at(
                non_finite_natal, natal));
        qizheng::western::MedievalProfectionOptions
            bad_year;
        bad_year.year_days = 0.0;
        failures += expect_error(
            "medieval profection zero year_days",
            qizheng::western::medieval_profection_at(
                chart, natal, bad_year));
        qizheng::western::MedievalProfectionOptions
            non_finite_year;
        non_finite_year.year_days = std::nan("");
        failures += expect_error(
            "medieval profection non-finite year_days",
            qizheng::western::medieval_profection_at(
                chart, natal, non_finite_year));
        qizheng::western::MedievalProfectionOptions
            bad_direction;
        bad_direction.direction =
            static_cast<ProfectionDirection>(99);
        failures += expect_error(
            "medieval profection invalid direction",
            qizheng::western::medieval_profection_at(
                chart, natal, bad_direction));
        qizheng::western::MedievalProfectionOptions
            non_finite_origin;
        non_finite_origin.origin_longitude_deg = std::nan("");
        failures += expect_error(
            "medieval profection non-finite origin",
            qizheng::western::medieval_profection_at(
                chart, natal, non_finite_origin));
        failures += expect_error(
            "medieval profection missing ascendant",
            qizheng::western::medieval_profection_at(
                missing_ascendant, natal));
        failures += expect_error(
            "medieval profection excessively large age",
            qizheng::western::medieval_profection_at(
                chart, natal + 1e300));
    }

    {
        using qizheng::Body;
        using qizheng::western::AspectKind;
        using qizheng::western::MedievalProfectionAspectOptions;
        using qizheng::western::ProfectionDirection;
        constexpr double kYearDays = 365.2422;
        const qizheng::western::ChartRequest request{
            2451545.0, 2451545.0, 2451545.0,
            qizheng::GeoLocation{0.0, 0.0}};
        const auto make_chart =
            [&](const std::array<double, 7>& longitudes) {
                qizheng::western::Chart chart{
                    request,
                    qizheng::EarthOrientation{},
                    qizheng::western::Angles{0.0, 0.0},
                    qizheng::western::HouseCusps{},
                    {},
                    {}};
                for (std::size_t index = 0;
                     index < qizheng::western::kBodyCount;
                     ++index) {
                    chart.bodies[index].body =
                        qizheng::western::kBodyOrder[index];
                    chart.bodies[index].ecliptic
                        .longitude_deg = 200.0;
                }
                for (std::size_t index = 0;
                     index < longitudes.size();
                     ++index) {
                    chart.bodies[index].ecliptic
                        .longitude_deg =
                        longitudes[index];
                }
                return chart;
            };
        const std::array<double, 7> aspect_values =
            {
                60.0, 0.0, 90.0, 150.0,
                180.0, 210.0, 240.0,
            };
        const auto chart =
            make_chart(aspect_values);
        const auto find_event =
            [&](const auto& result, Body body,
                AspectKind aspect, double age,
                double progressed) {
                if (!result) {
                    return false;
                }
                for (const auto& event : *result) {
                    if (event.body == body &&
                        event.aspect == aspect &&
                        near_abs(event.age_years,
                                 age, 1e-9) &&
                        near_abs(event
                                     .progressed_longitude_deg,
                                 progressed, 1e-9) &&
                        near_abs(
                            event.jd_tdb,
                            chart.request.jd_tdb +
                                age * kYearDays,
                            1e-6)) {
                        return true;
                    }
                }
                return false;
            };
        const auto result =
            qizheng::western::
                medieval_profection_aspects(chart);
        if (!find_event(result, Body::Sun,
                        AspectKind::Conjunction, 2.0,
                        60.0) ||
            !find_event(result, Body::Sun,
                        AspectKind::Sextile, 4.0,
                        120.0) ||
            !find_event(result, Body::Moon,
                        AspectKind::Conjunction, 0.0,
                        0.0) ||
            !find_event(result, Body::Moon,
                        AspectKind::Square, 3.0,
                        90.0) ||
            !find_event(result, Body::Venus,
                        AspectKind::Opposition, 11.0,
                        330.0) ||
            !find_event(result, Body::Mars,
                        AspectKind::Trine, 10.0,
                        300.0) ||
            !find_event(result, Body::Saturn,
                        AspectKind::Sextile, 6.0,
                        180.0)) {
            std::puts(
                "medieval profection aspect basic mismatch");
            ++failures;
        }
        if (!result) {
            std::puts(
                "medieval profection aspect result missing");
            ++failures;
        } else {
            bool ordered = true;
            std::size_t last_body = 0;
            std::size_t last_aspect = 0;
            double last_age = -1.0;
            for (const auto& event : *result) {
                const std::size_t body_index =
                    static_cast<std::size_t>(
                        event.body);
                const std::size_t aspect_index =
                    static_cast<std::size_t>(
                        event.aspect);
                if (event.age_years < last_age) {
                    ordered = false;
                } else if (event.age_years ==
                           last_age) {
                    if (body_index < last_body ||
                        (body_index == last_body &&
                         aspect_index < last_aspect)) {
                        ordered = false;
                    }
                }
                last_age = event.age_years;
                last_body = body_index;
                last_aspect = aspect_index;
            }
            if (!ordered) {
                std::puts(
                    "medieval profection aspect order mismatch");
                ++failures;
            }
        }
        MedievalProfectionAspectOptions converse;
        converse.direction =
            ProfectionDirection::Converse;
        if (!find_event(
                qizheng::western::
                    medieval_profection_aspects(
                        chart, converse),
                Body::Sun,
                AspectKind::Conjunction, 10.0,
                60.0)) {
            std::puts(
                "medieval profection aspect converse mismatch");
            ++failures;
        }
        MedievalProfectionAspectOptions explicit_origin;
        explicit_origin.origin_longitude_deg =
            60.0;
        if (!find_event(
                qizheng::western::
                    medieval_profection_aspects(
                        chart, explicit_origin),
                Body::Sun,
                AspectKind::Conjunction, 0.0,
                60.0)) {
            std::puts(
                "medieval profection aspect explicit "
                "origin mismatch");
            ++failures;
        }
        MedievalProfectionAspectOptions short_span;
        short_span.max_age_years = 11.99;
        const auto short_result =
            qizheng::western::
                medieval_profection_aspects(
                    chart, short_span);
        if (find_event(short_result, Body::Moon,
                       AspectKind::Conjunction, 12.0,
                       0.0)) {
            std::puts(
                "medieval profection aspect max age "
                "mismatch");
            ++failures;
        }
        MedievalProfectionAspectOptions boundary_span;
        boundary_span.max_age_years = 12.0;
        if (!find_event(
                qizheng::western::
                    medieval_profection_aspects(
                        chart, boundary_span),
                Body::Moon,
                AspectKind::Conjunction, 12.0,
                0.0)) {
            std::puts(
                "medieval profection aspect max age "
                "boundary mismatch");
            ++failures;
        }
        auto isolated = chart;
        for (std::size_t index = 0; index < 7;
             ++index) {
            isolated.bodies[index]
                .longitude_speed_deg_per_day =
                std::nan("");
        }
        isolated.bodies[0].ecliptic
            .latitude_deg = std::nan("");
        isolated.bodies[7].ecliptic
            .longitude_deg = std::nan("");
        isolated.bodies[8].ecliptic
            .longitude_deg = std::nan("");
        isolated.bodies[9].ecliptic
            .longitude_deg = std::nan("");
        isolated.angles.midheaven_deg =
            std::nan("");
        isolated.houses.cusp_longitudes_deg
            .fill(std::nan(""));
        if (!find_event(
                qizheng::western::
                    medieval_profection_aspects(
                        isolated),
                Body::Sun,
                AspectKind::Conjunction, 2.0,
                60.0)) {
            std::puts(
                "medieval profection aspect isolation "
                "mismatch");
            ++failures;
        }
        auto missing_ascendant = chart;
        missing_ascendant.angles.ascendant_deg =
            std::nan("");
        failures += expect_error(
            "medieval profection aspect missing "
            "ascendant",
            qizheng::western::
                medieval_profection_aspects(
                    missing_ascendant));
        auto non_finite_natal = chart;
        non_finite_natal.request.jd_tdb =
            std::nan("");
        failures += expect_error(
            "medieval profection aspect non-finite "
            "natal",
            qizheng::western::
                medieval_profection_aspects(
                    non_finite_natal));
        auto missing_body = chart;
        missing_body.bodies[0].body =
            qizheng::Body::Uranus;
        failures += expect_error(
            "medieval profection aspect missing body",
            qizheng::western::
                medieval_profection_aspects(
                    missing_body));
        auto non_finite_longitude = chart;
        non_finite_longitude.bodies[1].ecliptic
            .longitude_deg = std::nan("");
        failures += expect_error(
            "medieval profection aspect non-finite "
            "longitude",
            qizheng::western::
                medieval_profection_aspects(
                    non_finite_longitude));
        MedievalProfectionAspectOptions bad_year;
        bad_year.year_days = 0.0;
        failures += expect_error(
            "medieval profection aspect zero year",
            qizheng::western::
                medieval_profection_aspects(
                    chart, bad_year));
        MedievalProfectionAspectOptions non_finite_year;
        non_finite_year.year_days = std::nan("");
        failures += expect_error(
            "medieval profection aspect non-finite "
            "year",
            qizheng::western::
                medieval_profection_aspects(
                    chart, non_finite_year));
        MedievalProfectionAspectOptions bad_max_age;
        bad_max_age.max_age_years = 0.0;
        failures += expect_error(
            "medieval profection aspect zero max age",
            qizheng::western::
                medieval_profection_aspects(
                    chart, bad_max_age));
        MedievalProfectionAspectOptions huge_max_age;
        huge_max_age.max_age_years = 10000.5;
        failures += expect_error(
            "medieval profection aspect max age "
            "exceeds limit",
            qizheng::western::
                medieval_profection_aspects(
                    chart, huge_max_age));
        MedievalProfectionAspectOptions bad_direction;
        bad_direction.direction =
            static_cast<ProfectionDirection>(99);
        failures += expect_error(
            "medieval profection aspect invalid "
            "direction",
            qizheng::western::
                medieval_profection_aspects(
                    chart, bad_direction));
        MedievalProfectionAspectOptions non_finite_origin;
        non_finite_origin.origin_longitude_deg =
            std::nan("");
        failures += expect_error(
            "medieval profection aspect non-finite "
            "origin",
            qizheng::western::
                medieval_profection_aspects(
                    chart, non_finite_origin));
    }

    {
        using qizheng::Body;
        using qizheng::western::ChartPoint;
        using qizheng::western::MedievalProfectionOptions;
        using qizheng::western::MedievalProfectionPoint;
        using qizheng::western::ProfectionDirection;
        constexpr double kYearDays = 365.2422;
        const qizheng::western::ChartRequest request{
            2451545.0, 2451545.0, 2451545.0,
            qizheng::GeoLocation{0.0, 0.0}};
        const auto make_chart =
            [&](const std::array<double, 10>& longitudes,
                double ascendant, double midheaven) {
                qizheng::western::Chart chart{
                    request,
                    qizheng::EarthOrientation{},
                    qizheng::western::Angles{
                        ascendant, midheaven},
                    qizheng::western::HouseCusps{},
                    {},
                    {}};
                for (std::size_t index = 0;
                     index < qizheng::western::kBodyCount;
                     ++index) {
                    chart.bodies[index].body =
                        qizheng::western::kBodyOrder[index];
                    chart.bodies[index].ecliptic
                        .longitude_deg = longitudes[index];
                    chart.bodies[index]
                        .longitude_speed_deg_per_day = 0.0;
                }
                return chart;
            };
        const std::array<double, 10> values = {
            60.0, 0.0, 90.0, 150.0, 180.0,
            210.0, 240.0, 270.0, 300.0, 330.0,
        };
        const auto chart =
            make_chart(values, 350.0, 10.0);
        const double natal = chart.request.jd_tdb;
        const auto normalize = [](double value) {
            double result = std::fmod(value, 360.0);
            if (result < 0.0) {
                result += 360.0;
            }
            return result;
        };
        const auto find_point =
            [](const auto& result, ChartPoint point)
            -> const MedievalProfectionPoint* {
                if (!result) {
                    return nullptr;
                }
                for (const auto& event : *result) {
                    if (event.point == point) {
                        return &event;
                    }
                }
                return nullptr;
            };
        const auto matches_point =
            [&](const auto& result, ChartPoint point,
                double natal_longitude,
                double progressed_longitude) {
                const auto* event =
                    find_point(result, point);
                return event != nullptr &&
                       near_abs(
                           event->natal_longitude_deg,
                           natal_longitude, 1e-9) &&
                       near_abs(
                           event->progressed_longitude_deg,
                           progressed_longitude, 1e-9);
            };
        const auto at_birth =
            qizheng::western::
                medieval_profection_points(chart, natal);
        if (!at_birth || at_birth->size() !=
                              qizheng::western::
                                  kChartPointCount ||
            !matches_point(at_birth,
                           ChartPoint::Sun, 60.0,
                           60.0) ||
            !matches_point(at_birth,
                           ChartPoint::Ascendant, 350.0,
                           350.0) ||
            !matches_point(at_birth,
                           ChartPoint::Midheaven, 10.0,
                           10.0)) {
            std::puts(
                "medieval profection points birth mismatch");
            ++failures;
        }
        const auto one_year =
            qizheng::western::
                medieval_profection_points(
                    chart, natal + kYearDays);
        if (!one_year || one_year->size() !=
                             qizheng::western::
                                 kChartPointCount) {
            std::puts(
                "medieval profection points one-year "
                "size mismatch");
            ++failures;
        } else {
            bool valid = true;
            for (std::size_t index = 0;
                 index < one_year->size();
                 ++index) {
                if (one_year->at(index).point !=
                    static_cast<ChartPoint>(index)) {
                    valid = false;
                    break;
                }
            }
            for (std::size_t index = 0;
                 index < values.size(); ++index) {
                if (!matches_point(
                        one_year,
                        static_cast<ChartPoint>(index),
                        values[index],
                        normalize(
                            values[index] + 30.0))) {
                    valid = false;
                    break;
                }
            }
            if (!matches_point(one_year,
                               ChartPoint::Ascendant,
                               350.0, 20.0) ||
                !matches_point(one_year,
                               ChartPoint::Midheaven,
                               10.0, 40.0)) {
                valid = false;
            }
            if (!valid) {
                std::puts(
                    "medieval profection points one-year "
                    "mismatch");
                ++failures;
            }
        }
        MedievalProfectionOptions converse;
        converse.direction =
            ProfectionDirection::Converse;
        const auto converse_points =
            qizheng::western::
                medieval_profection_points(
                    chart, natal + kYearDays,
                    converse);
        if (!matches_point(converse_points,
                           ChartPoint::Sun, 60.0,
                           30.0) ||
            !matches_point(converse_points,
                           ChartPoint::Ascendant, 350.0,
                           320.0)) {
            std::puts(
                "medieval profection points converse "
                "mismatch");
            ++failures;
        }
        auto missing_body = chart;
        missing_body.bodies[7].body = Body::Sun;
        failures += expect_error(
            "medieval profection points missing body",
            qizheng::western::
                medieval_profection_points(
                    missing_body, natal));
        auto non_finite_body = chart;
        non_finite_body.bodies[8].ecliptic
            .longitude_deg = std::nan("");
        failures += expect_error(
            "medieval profection points non-finite "
            "body",
            qizheng::western::
                medieval_profection_points(
                    non_finite_body, natal));
        auto missing_ascendant = chart;
        missing_ascendant.angles.ascendant_deg =
            std::nan("");
        failures += expect_error(
            "medieval profection points missing "
            "ascendant",
            qizheng::western::
                medieval_profection_points(
                    missing_ascendant, natal));
        auto missing_midheaven = chart;
        missing_midheaven.angles.midheaven_deg =
            std::nan("");
        failures += expect_error(
            "medieval profection points missing "
            "midheaven",
            qizheng::western::
                medieval_profection_points(
                    missing_midheaven, natal));
        MedievalProfectionOptions explicit_origin;
        explicit_origin.origin_longitude_deg = 100.0;
        failures += expect_error(
            "medieval profection points explicit "
            "origin still needs angles",
            qizheng::western::
                medieval_profection_points(
                    missing_ascendant, natal,
                    explicit_origin));
        failures += expect_error(
            "medieval profection points before birth",
            qizheng::western::
                medieval_profection_points(
                    chart, natal - 1.0));
        failures += expect_error(
            "medieval profection points non-finite "
            "target",
            qizheng::western::
                medieval_profection_points(
                    chart, std::nan("")));
        MedievalProfectionOptions bad_year;
        bad_year.year_days = 0.0;
        failures += expect_error(
            "medieval profection points zero year",
            qizheng::western::
                medieval_profection_points(
                    chart, natal, bad_year));
        auto isolated = chart;
        for (std::size_t index = 0;
             index < qizheng::western::kBodyCount;
             ++index) {
            isolated.bodies[index]
                .longitude_speed_deg_per_day =
                std::nan("");
        }
        isolated.bodies[0].ecliptic.latitude_deg =
            std::nan("");
        isolated.houses.cusp_longitudes_deg
            .fill(std::nan(""));
        if (!matches_point(
                qizheng::western::
                    medieval_profection_points(
                        isolated, natal + kYearDays),
                ChartPoint::Sun, 60.0, 90.0)) {
            std::puts(
                "medieval profection points isolation "
                "mismatch");
            ++failures;
        }
    }

    {
        using qizheng::Body;
        using qizheng::western::AspectKind;
        using qizheng::western::ChartPoint;
        using qizheng::western::
            MedievalProfectionAspectOptions;
        using qizheng::western::ProfectionDirection;
        constexpr double kYearDays = 365.2422;
        const qizheng::western::ChartRequest request{
            2451545.0, 2451545.0, 2451545.0,
            qizheng::GeoLocation{0.0, 0.0}};
        const auto make_chart =
            [&](double ascendant, double midheaven) {
                qizheng::western::Chart chart{
                    request,
                    qizheng::EarthOrientation{},
                    qizheng::western::Angles{
                        ascendant, midheaven},
                    qizheng::western::HouseCusps{},
                    {},
                    {}};
                for (std::size_t index = 0;
                     index < qizheng::western::kBodyCount;
                     ++index) {
                    chart.bodies[index].body =
                        qizheng::western::kBodyOrder[index];
                    chart.bodies[index].ecliptic
                        .longitude_deg = 200.0;
                }
                return chart;
            };
        const qizheng::western::Chart chart =
            make_chart(0.0, 90.0);
        const double natal = request.jd_tdb;
        struct ExpectedAngle {
            double age = 0.0;
            ChartPoint point = ChartPoint::Ascendant;
            AspectKind aspect = AspectKind::Conjunction;
            double progressed = 0.0;
        };
        const std::array<ExpectedAngle, 18> expected = {{
            {0.0, ChartPoint::Ascendant,
             AspectKind::Conjunction, 0.0},
            {0.0, ChartPoint::Midheaven,
             AspectKind::Square, 0.0},
            {1.0, ChartPoint::Midheaven,
             AspectKind::Sextile, 30.0},
            {2.0, ChartPoint::Ascendant,
             AspectKind::Sextile, 60.0},
            {3.0, ChartPoint::Ascendant,
             AspectKind::Square, 90.0},
            {3.0, ChartPoint::Midheaven,
             AspectKind::Conjunction, 90.0},
            {4.0, ChartPoint::Ascendant,
             AspectKind::Trine, 120.0},
            {5.0, ChartPoint::Midheaven,
             AspectKind::Sextile, 150.0},
            {6.0, ChartPoint::Ascendant,
             AspectKind::Opposition, 180.0},
            {6.0, ChartPoint::Midheaven,
             AspectKind::Square, 180.0},
            {7.0, ChartPoint::Midheaven,
             AspectKind::Trine, 210.0},
            {8.0, ChartPoint::Ascendant,
             AspectKind::Trine, 240.0},
            {9.0, ChartPoint::Ascendant,
             AspectKind::Square, 270.0},
            {9.0, ChartPoint::Midheaven,
             AspectKind::Opposition, 270.0},
            {10.0, ChartPoint::Ascendant,
             AspectKind::Sextile, 300.0},
            {11.0, ChartPoint::Midheaven,
             AspectKind::Trine, 330.0},
            {12.0, ChartPoint::Ascendant,
             AspectKind::Conjunction, 0.0},
            {12.0, ChartPoint::Midheaven,
             AspectKind::Square, 0.0},
        }};
        MedievalProfectionAspectOptions options;
        options.max_age_years = 12.0;
        const auto events =
            qizheng::western::
                medieval_profection_angle_aspects(
                    chart, options);
        if (!events ||
            events->size() != expected.size()) {
            std::puts(
                "medieval profection angle aspects "
                "size mismatch");
            ++failures;
        } else {
            bool valid = true;
            for (std::size_t index = 0;
                 index < expected.size(); ++index) {
                const auto& event = events->at(index);
                if (!near_abs(
                        event.age_years,
                        expected[index].age, 1e-12) ||
                    event.point != expected[index].point ||
                    event.aspect != expected[index].aspect ||
                    !near_abs(
                        event.progressed_longitude_deg,
                        expected[index].progressed, 1e-9) ||
                    !near_abs(
                        event.jd_tdb,
                        natal +
                            expected[index].age *
                                kYearDays,
                        1e-9)) {
                    valid = false;
                    break;
                }
            }
            if (!valid) {
                std::puts(
                    "medieval profection angle aspects "
                    "mismatch");
                ++failures;
            }
        }
        const auto has_event =
            [](const auto& result, double age,
               ChartPoint point,
               AspectKind aspect,
               double progressed) {
                if (!result) {
                    return false;
                }
                for (const auto& event : *result) {
                    if (near_abs(event.age_years, age,
                                 1e-12) &&
                        event.point == point &&
                        event.aspect == aspect &&
                        near_abs(
                            event.progressed_longitude_deg,
                            progressed, 1e-9)) {
                        return true;
                    }
                }
                return false;
            };
        MedievalProfectionAspectOptions converse;
        converse.max_age_years = 12.0;
        converse.direction =
            ProfectionDirection::Converse;
        const auto converse_events =
            qizheng::western::
                medieval_profection_angle_aspects(
                    chart, converse);
        if (!converse_events ||
            converse_events->size() !=
                expected.size() ||
            !has_event(converse_events, 3.0,
                       ChartPoint::Ascendant,
                       AspectKind::Square, 270.0) ||
            !has_event(converse_events, 9.0,
                       ChartPoint::Midheaven,
                       AspectKind::Conjunction, 90.0)) {
            std::puts(
                "medieval profection angle aspects "
                "converse mismatch");
            ++failures;
        }
        MedievalProfectionAspectOptions explicit_origin;
        explicit_origin.max_age_years = 12.0;
        explicit_origin.origin_longitude_deg = 60.0;
        const auto explicit_events =
            qizheng::western::
                medieval_profection_angle_aspects(
                    chart, explicit_origin);
        if (!has_event(explicit_events, 1.0,
                       ChartPoint::Midheaven,
                       AspectKind::Conjunction, 90.0) ||
            !has_event(explicit_events, 10.0,
                       ChartPoint::Ascendant,
                       AspectKind::Conjunction, 0.0)) {
            std::puts(
                "medieval profection angle aspects "
                "explicit origin mismatch");
            ++failures;
        }
        auto isolated = chart;
        for (std::size_t index = 0;
             index < qizheng::western::kBodyCount;
             ++index) {
            isolated.bodies[index].ecliptic
                .longitude_deg = std::nan("");
            isolated.bodies[index].ecliptic
                .latitude_deg = std::nan("");
            isolated.bodies[index]
                .longitude_speed_deg_per_day =
                std::nan("");
        }
        isolated.houses.cusp_longitudes_deg
            .fill(std::nan(""));
        isolated.orientation.gast_deg =
            std::nan("");
        isolated.orientation.true_obliquity_deg =
            std::nan("");
        isolated.request.location.latitude_deg =
            std::nan("");
        isolated.request.location.longitude_deg =
            std::nan("");
        const auto isolated_events =
            qizheng::western::
                medieval_profection_angle_aspects(
                    isolated, options);
        if (!isolated_events ||
            isolated_events->size() !=
                expected.size()) {
            std::puts(
                "medieval profection angle aspects "
                "isolation mismatch");
            ++failures;
        }
        auto missing_ascendant = chart;
        missing_ascendant.angles.ascendant_deg =
            std::nan("");
        failures += expect_error(
            "medieval profection angle aspects "
            "missing ascendant",
            qizheng::western::
                medieval_profection_angle_aspects(
                    missing_ascendant));
        failures += expect_error(
            "medieval profection angle aspects "
            "explicit origin still needs angles",
            qizheng::western::
                medieval_profection_angle_aspects(
                    missing_ascendant,
                    explicit_origin));
        auto missing_midheaven = chart;
        missing_midheaven.angles.midheaven_deg =
            std::nan("");
        failures += expect_error(
            "medieval profection angle aspects "
            "missing midheaven",
            qizheng::western::
                medieval_profection_angle_aspects(
                    missing_midheaven));
        auto non_finite_natal = chart;
        non_finite_natal.request.jd_tdb =
            std::nan("");
        failures += expect_error(
            "medieval profection angle aspects "
            "non-finite natal",
            qizheng::western::
                medieval_profection_angle_aspects(
                    non_finite_natal));
        MedievalProfectionAspectOptions bad_year;
        bad_year.year_days = 0.0;
        failures += expect_error(
            "medieval profection angle aspects "
            "zero year",
            qizheng::western::
                medieval_profection_angle_aspects(
                    chart, bad_year));
        MedievalProfectionAspectOptions bad_max;
        bad_max.max_age_years = 0.0;
        failures += expect_error(
            "medieval profection angle aspects "
            "zero max age",
            qizheng::western::
                medieval_profection_angle_aspects(
                    chart, bad_max));
        MedievalProfectionAspectOptions too_large;
        too_large.max_age_years = 10000.5;
        failures += expect_error(
            "medieval profection angle aspects "
            "max age too large",
            qizheng::western::
                medieval_profection_angle_aspects(
                    chart, too_large));
        MedievalProfectionAspectOptions bad_direction;
        bad_direction.direction =
            static_cast<ProfectionDirection>(99);
        failures += expect_error(
            "medieval profection angle aspects "
            "invalid direction",
            qizheng::western::
                medieval_profection_angle_aspects(
                    chart, bad_direction));
        MedievalProfectionAspectOptions non_finite_origin;
        non_finite_origin.origin_longitude_deg =
            std::nan("");
        failures += expect_error(
            "medieval profection angle aspects "
            "non-finite origin",
            qizheng::western::
                medieval_profection_angle_aspects(
                    chart, non_finite_origin));
    }

    {
        using qizheng::western::ClassicalRuler;
        using qizheng::western::ZodiacalReleasingOptions;
        using qizheng::western::ZodiacalReleasingSet;
        using qizheng::western::ZodiacSign;

        constexpr double kStartJd = 2451545.0;
        constexpr double kYearDays = 360.0;
        const std::array<ZodiacSign, 15>
            kVirgoL2Signs = {
                ZodiacSign::Virgo, ZodiacSign::Libra,
                ZodiacSign::Scorpio,
                ZodiacSign::Sagittarius,
                ZodiacSign::Capricorn,
                ZodiacSign::Aquarius,
                ZodiacSign::Pisces, ZodiacSign::Aries,
                ZodiacSign::Taurus,
                ZodiacSign::Gemini,
                ZodiacSign::Cancer, ZodiacSign::Leo,
                ZodiacSign::Pisces, ZodiacSign::Aries,
                ZodiacSign::Taurus,
            };
        const std::array<double, 15>
            kVirgoL2Days = {
                600.0, 240.0, 450.0, 360.0, 810.0,
                900.0, 360.0, 450.0, 240.0, 600.0,
                750.0, 570.0, 360.0, 450.0, 60.0,
            };
        const std::array<ClassicalRuler, 15>
            kVirgoL2Rulers = {
                ClassicalRuler::Mercury,
                ClassicalRuler::Venus,
                ClassicalRuler::Mars,
                ClassicalRuler::Jupiter,
                ClassicalRuler::Saturn,
                ClassicalRuler::Saturn,
                ClassicalRuler::Jupiter,
                ClassicalRuler::Mars,
                ClassicalRuler::Venus,
                ClassicalRuler::Mercury,
                ClassicalRuler::Moon,
                ClassicalRuler::Sun,
                ClassicalRuler::Jupiter,
                ClassicalRuler::Mars,
                ClassicalRuler::Venus,
            };
        const auto virgo =
            qizheng::western::zodiacal_releasing(
                kStartJd, 150.0, 20.0);
        if (!virgo) {
            std::fprintf(
                stderr, "zodiacal releasing Virgo: %s\n",
                virgo.error().c_str());
            ++failures;
        } else if (
            !near_abs(virgo->start_jd_tdb,
                      kStartJd, 0.0) ||
            !near_abs(virgo->end_jd_tdb,
                      kStartJd + 20.0 * kYearDays,
                      1e-9) ||
            !near_abs(virgo->year_days,
                      kYearDays, 0.0) ||
            virgo->max_level != 2 ||
            virgo->start_zodiac.sign !=
                ZodiacSign::Virgo ||
            !near_abs(
                virgo->start_zodiac.degree_in_sign,
                0.0, 0.0) ||
            virgo->periods.size() != 1) {
            std::puts(
                "zodiacal releasing Virgo metadata mismatch");
            ++failures;
        } else {
            const auto& root = virgo->periods[0];
            if (root.level != 1 ||
                root.sign != ZodiacSign::Virgo ||
                root.ruler != ClassicalRuler::Mercury ||
                !near_abs(root.start_jd_tdb,
                          kStartJd, 0.0) ||
                !near_abs(root.end_jd_tdb,
                          kStartJd +
                              20.0 * kYearDays,
                          1e-9) ||
                root.is_loosing_of_the_bond ||
                root.children.size() != 15) {
                std::puts(
                    "zodiacal releasing Virgo L1 mismatch");
                ++failures;
            } else {
                double cursor = root.start_jd_tdb;
                for (std::size_t index = 0;
                     index < root.children.size();
                     ++index) {
                    const auto& child =
                        root.children[index];
                    const bool expected_loosing =
                        index == 12;
                    if (child.level != 2 ||
                        child.sign !=
                            kVirgoL2Signs[index] ||
                        child.ruler !=
                            kVirgoL2Rulers[index] ||
                        !near_abs(
                            child.start_jd_tdb,
                            cursor, 1e-9) ||
                        !near_abs(
                            child.end_jd_tdb,
                            cursor +
                                kVirgoL2Days[index],
                            1e-9) ||
                        child.is_loosing_of_the_bond !=
                            expected_loosing) {
                        std::fprintf(
                            stderr,
                            "zodiacal releasing Virgo L2 "
                            "%zu mismatch\n",
                            index);
                        ++failures;
                    }
                    cursor = child.end_jd_tdb;
                }
            }
        }

        const auto clipped =
            qizheng::western::zodiacal_releasing(
                kStartJd, 150.0, 30.0);
        if (!clipped || clipped->periods.size() != 3) {
            std::puts(
                "zodiacal releasing clipped L1 count mismatch");
            ++failures;
        } else {
            const auto& first = clipped->periods[0];
            const auto& second = clipped->periods[1];
            const auto& third = clipped->periods[2];
            if (first.sign != ZodiacSign::Virgo ||
                second.sign != ZodiacSign::Libra ||
                third.sign != ZodiacSign::Scorpio ||
                !near_abs(
                    second.start_jd_tdb,
                    kStartJd + 20.0 * kYearDays,
                    1e-9) ||
                !near_abs(
                    third.start_jd_tdb,
                    kStartJd + 28.0 * kYearDays,
                    1e-9) ||
                !near_abs(
                    third.end_jd_tdb,
                    kStartJd + 30.0 * kYearDays,
                    1e-9) ||
                third.children.size() != 2 ||
                third.children[0].sign !=
                    ZodiacSign::Scorpio ||
                !near_abs(
                    third.children[0].end_jd_tdb,
                    third.start_jd_tdb + 450.0,
                    1e-9) ||
                third.children[1].sign !=
                    ZodiacSign::Sagittarius ||
                !near_abs(
                    third.children[1].end_jd_tdb,
                    third.end_jd_tdb, 1e-9)) {
                std::puts(
                    "zodiacal releasing clipped L1 mismatch");
                ++failures;
            }
        }

        ZodiacalReleasingOptions level_one;
        level_one.max_level = 1;
        const auto l1_only =
            qizheng::western::zodiacal_releasing(
                kStartJd, 150.0, 30.0,
                level_one);
        if (!l1_only ||
            l1_only->periods.size() != 3 ||
            l1_only->max_level != 1 ||
            !l1_only->periods[0].children.empty() ||
            !l1_only->periods[1].children.empty() ||
            !l1_only->periods[2].children.empty()) {
            std::puts(
                "zodiacal releasing L1-only mismatch");
            ++failures;
        }

        ZodiacalReleasingOptions depth_four;
        depth_four.max_level = 4;
        const auto deep =
            qizheng::western::zodiacal_releasing(
                kStartJd, 150.0, 20.0, depth_four);
        if (!deep || deep->max_level != 4 ||
            deep->periods.size() != 1) {
            std::puts(
                "zodiacal releasing L3/L4 header mismatch");
            ++failures;
        } else if (deep->periods[0].children.size() !=
                   15) {
            std::puts(
                "zodiacal releasing L3/L4 L2 count "
                "mismatch");
            ++failures;
        } else {
            const auto& aquarius_l2 =
                deep->periods[0].children[5];
            const double l2_start = kStartJd + 2460.0;
            const double l2_end = kStartJd + 3360.0;
            if (aquarius_l2.level != 2 ||
                aquarius_l2.sign !=
                    ZodiacSign::Aquarius ||
                !near_abs(aquarius_l2.start_jd_tdb,
                          l2_start, 1e-9) ||
                !near_abs(aquarius_l2.end_jd_tdb,
                          l2_end, 1e-9) ||
                aquarius_l2.children.size() != 21) {
                std::fprintf(
                    stderr,
                    "zodiacal releasing L3 count "
                    "mismatch: %zu\n",
                    aquarius_l2.children.size());
                ++failures;
            } else {
                const auto& first_l3 =
                    aquarius_l2.children[0];
                const auto& lb_l3 =
                    aquarius_l2.children[12];
                const auto& last_l3 =
                    aquarius_l2.children.back();
                if (first_l3.level != 3 ||
                    first_l3.sign !=
                        ZodiacSign::Aquarius ||
                    first_l3.is_loosing_of_the_bond ||
                    !near_abs(first_l3.start_jd_tdb,
                              l2_start, 1e-9) ||
                    !near_abs(first_l3.end_jd_tdb,
                              l2_start + 75.0,
                              1e-9) ||
                    lb_l3.sign != ZodiacSign::Leo ||
                    !lb_l3.is_loosing_of_the_bond ||
                    !near_abs(lb_l3.start_jd_tdb,
                              l2_start + 527.5,
                              1e-9) ||
                    !near_abs(lb_l3.end_jd_tdb,
                              l2_start + 575.0,
                              1e-9) ||
                    last_l3.sign !=
                        ZodiacSign::Aries ||
                    last_l3.is_loosing_of_the_bond ||
                    !near_abs(last_l3.start_jd_tdb,
                              l2_start + 885.0,
                              1e-9) ||
                    !near_abs(last_l3.end_jd_tdb,
                              l2_end, 1e-9)) {
                    std::puts(
                        "zodiacal releasing L3 metadata "
                        "mismatch");
                    ++failures;
                } else if (
                    first_l3.children.size() != 21) {
                    std::fprintf(
                        stderr,
                        "zodiacal releasing L4 count "
                        "mismatch: %zu\n",
                        first_l3.children.size());
                    ++failures;
                } else {
                    const auto& first_l4 =
                        first_l3.children[0];
                    const auto& lb_l4 =
                        first_l3.children[12];
                    const auto& last_l4 =
                        first_l3.children.back();
                    const double l4_unit =
                        kYearDays / 1728.0;
                    if (first_l4.level != 4 ||
                        first_l4.sign !=
                            ZodiacSign::Aquarius ||
                        first_l4.is_loosing_of_the_bond ||
                        !first_l4.children.empty() ||
                        !near_abs(
                            first_l4.start_jd_tdb,
                            l2_start, 1e-9) ||
                        !near_abs(
                            first_l4.end_jd_tdb,
                            l2_start + 6.25,
                            1e-9) ||
                        lb_l4.sign != ZodiacSign::Leo ||
                        !lb_l4.is_loosing_of_the_bond ||
                        !near_abs(
                            lb_l4.start_jd_tdb,
                            l2_start + 211.0 * l4_unit,
                            1e-9) ||
                        last_l4.sign !=
                            ZodiacSign::Aries ||
                        last_l4.is_loosing_of_the_bond ||
                        !last_l4.children.empty() ||
                        !near_abs(
                            last_l4.start_jd_tdb,
                            l2_start + 73.75,
                            1e-9) ||
                        !near_abs(
                            last_l4.end_jd_tdb,
                            l2_start + 75.0,
                            1e-9)) {
                        std::puts(
                            "zodiacal releasing L4 metadata "
                            "mismatch");
                        ++failures;
                    }
                }
            }
        }

        ZodiacalReleasingOptions depth_three;
        depth_three.max_level = 3;
        const auto deep_three =
            qizheng::western::zodiacal_releasing(
                kStartJd, 150.0, 20.0, depth_three);
        if (!deep_three ||
            deep_three->max_level != 3 ||
            deep_three->periods.size() != 1 ||
            deep_three->periods[0].children.size() !=
                15 ||
            deep_three->periods[0]
                    .children[5]
                    .children.size() != 21 ||
            !deep_three->periods[0]
                 .children[5]
                 .children[0]
                 .children.empty()) {
            std::puts(
                "zodiacal releasing L3 stop mismatch");
            ++failures;
        }

        const auto late_degree =
            qizheng::western::zodiacal_releasing(
                kStartJd, 179.9, 20.0);
        if (!late_degree ||
            late_degree->start_zodiac.sign !=
                ZodiacSign::Virgo ||
            !near_abs(
                late_degree->start_zodiac
                    .degree_in_sign,
                29.9, 1e-9) ||
            late_degree->periods.size() != 1 ||
            !near_abs(
                late_degree->periods[0]
                    .end_jd_tdb,
                kStartJd + 20.0 * kYearDays,
                1e-9)) {
            std::puts(
                "zodiacal releasing degree shortening "
                "mismatch");
            ++failures;
        }

        ZodiacalReleasingOptions civil;
        civil.year_days = 365.2422;
        const auto civil_result =
            qizheng::western::zodiacal_releasing(
                kStartJd, 150.0, 20.0, civil);
        if (!civil_result ||
            civil_result->periods.size() != 1 ||
            !near_abs(
                civil_result->periods[0]
                    .end_jd_tdb,
                kStartJd +
                    20.0 * 365.2422,
                1e-6) ||
            !near_abs(
                civil_result->periods[0]
                    .children[0]
                    .end_jd_tdb,
                kStartJd +
                    20.0 * (365.2422 / 12.0),
                1e-6)) {
            std::puts(
                "zodiacal releasing custom year mismatch");
            ++failures;
        }

        failures += expect_error(
            "zodiacal releasing non-finite start",
            qizheng::western::zodiacal_releasing(
                std::nan(""), 150.0, 20.0));
        failures += expect_error(
            "zodiacal releasing non-finite longitude",
            qizheng::western::zodiacal_releasing(
                kStartJd, std::nan(""), 20.0));
        failures += expect_error(
            "zodiacal releasing zero span",
            qizheng::western::zodiacal_releasing(
                kStartJd, 150.0, 0.0));
        failures += expect_error(
            "zodiacal releasing non-finite span",
            qizheng::western::zodiacal_releasing(
                kStartJd, 150.0, std::nan("")));
        ZodiacalReleasingOptions zero_year;
        zero_year.year_days = 0.0;
        failures += expect_error(
            "zodiacal releasing zero year",
            qizheng::western::zodiacal_releasing(
                kStartJd, 150.0, 20.0,
                zero_year));
        ZodiacalReleasingOptions non_finite_year;
        non_finite_year.year_days = std::nan("");
        failures += expect_error(
            "zodiacal releasing non-finite year",
            qizheng::western::zodiacal_releasing(
                kStartJd, 150.0, 20.0,
                non_finite_year));
        ZodiacalReleasingOptions bad_level;
        bad_level.max_level = 5;
        failures += expect_error(
            "zodiacal releasing invalid level",
            qizheng::western::zodiacal_releasing(
                kStartJd, 150.0, 20.0,
                bad_level));
        ZodiacalReleasingOptions zero_level;
        zero_level.max_level = 0;
        failures += expect_error(
            "zodiacal releasing zero level",
            qizheng::western::zodiacal_releasing(
                kStartJd, 150.0, 20.0,
                zero_level));
        failures += expect_error(
            "zodiacal releasing overflowing end",
            qizheng::western::zodiacal_releasing(
                1e308, 150.0, 1e308));
    }

    {
        using qizheng::Body;
        using qizheng::western::LotKind;
        using qizheng::western::ZodiacalReleasingOptions;

        constexpr double kNatalJd = 2451545.0;
        const qizheng::western::ChartRequest request{
            kNatalJd, kNatalJd, kNatalJd,
            qizheng::GeoLocation{0.0, 0.0}};
        constexpr std::array<Body, 10> kBodies = {
            Body::Sun,     Body::Moon,   Body::Mercury,
            Body::Venus,   Body::Mars,   Body::Jupiter,
            Body::Saturn,  Body::Uranus, Body::Neptune,
            Body::Pluto,
        };
        const auto make_chart = [&](double gast_deg,
                                    double moon_longitude_deg) {
            qizheng::western::Chart chart{
                request,
                qizheng::EarthOrientation{
                    0.0, gast_deg, 23.4392911},
                qizheng::western::Angles{100.0, 10.0},
                qizheng::western::HouseCusps{},
                {},
                {}};
            for (std::size_t index = 0;
                 index < kBodies.size(); ++index) {
                chart.bodies[index].body =
                    kBodies[index];
                chart.bodies[index].ecliptic
                    .longitude_deg =
                    static_cast<double>(index) *
                    10.0;
                chart.bodies[index].ecliptic
                    .latitude_deg = 0.0;
            }
            chart.bodies[0].ecliptic.longitude_deg =
                0.0;
            chart.bodies[1].ecliptic.longitude_deg =
                moon_longitude_deg;
            return chart;
        };
        const auto day_different =
            make_chart(0.0, 90.0);
        const auto day_same =
            make_chart(0.0, 10.0);
        const auto night_different =
            make_chart(180.0, 90.0);
        const auto night_same =
            make_chart(180.0, 10.0);

        const auto check_peak_flags =
            [&](auto&& self,
                const qizheng::western::
                    ZodiacalReleasingPeriod& period,
                qizheng::western::ZodiacSign
                    fortune_sign,
                const char* label) -> void {
                const int offset =
                    (static_cast<int>(period.sign) -
                     static_cast<int>(fortune_sign) +
                     12) %
                    12;
                const bool angular =
                    offset == 0 || offset == 3 ||
                    offset == 6 || offset == 9;
                const bool peak = offset == 9;
                const bool major =
                    offset == 0 || offset == 9;
                const bool moderate = offset == 6;
                const bool minor = offset == 3;
                if (period.is_angular != angular ||
                    period.is_peak != peak ||
                    period.is_major != major ||
                    period.is_moderate != moderate ||
                    period.is_minor != minor) {
                    std::fprintf(
                        stderr,
                        "%s peak flags mismatch\n",
                        label);
                    ++failures;
                }
                for (const auto& child : period.children) {
                    self(self, child, fortune_sign,
                         label);
                }
            };
        const auto check_auto_start =
            [&](const char* label,
                const qizheng::western::Chart& chart,
                LotKind lot,
                double expected_longitude,
                qizheng::western::ZodiacSign
                    fortune_sign) {
                const auto automatic =
                    qizheng::western::
                        zodiacal_releasing_from_chart(
                            chart, lot, 20.0);
                const auto direct =
                    qizheng::western::zodiacal_releasing(
                        kNatalJd, expected_longitude,
                        20.0);
                const auto zodiac =
                    qizheng::western::zodiac_position(
                        expected_longitude);
                if (!automatic || !direct || !zodiac ||
                    !near_abs(automatic->start_jd_tdb,
                              kNatalJd, 0.0) ||
                    !near_abs(automatic->end_jd_tdb,
                              direct->end_jd_tdb,
                              1e-9) ||
                    automatic->start_zodiac.sign !=
                        zodiac->sign ||
                    !near_abs(
                        automatic->start_zodiac
                            .degree_in_sign,
                        zodiac->degree_in_sign,
                        1e-9) ||
                    automatic->periods.size() !=
                        direct->periods.size() ||
                    automatic->periods.empty() ||
                    automatic->periods.front().sign !=
                        direct->periods.front().sign ||
                    !near_abs(
                        automatic->periods.front()
                            .start_jd_tdb,
                        direct->periods.front()
                            .start_jd_tdb,
                        0.0) ||
                    !near_abs(
                        automatic->periods.front()
                            .end_jd_tdb,
                        direct->periods.front()
                            .end_jd_tdb,
                        1e-9) ||
                    direct->periods.front().is_angular ||
                    direct->periods.front().is_peak ||
                    direct->periods.front().is_major ||
                    direct->periods.front().is_moderate ||
                    direct->periods.front().is_minor) {
                    std::fprintf(
                        stderr,
                        "%s auto start mismatch\n",
                        label);
                    ++failures;
                }
                if (automatic) {
                    for (const auto& period :
                         automatic->periods) {
                        check_peak_flags(
                            check_peak_flags, period,
                            fortune_sign, label);
                    }
                }
            };
        const auto check_from_longitude =
            [&](const char* label,
                const qizheng::western::Chart& chart,
                double start_longitude,
                qizheng::western::ZodiacSign
                    fortune_sign) {
                const auto automatic =
                    qizheng::western::
                        zodiacal_releasing_from_chart_longitude(
                            chart, start_longitude,
                            20.0);
                const auto direct =
                    qizheng::western::zodiacal_releasing(
                        kNatalJd, start_longitude,
                        20.0);
                const auto zodiac =
                    qizheng::western::zodiac_position(
                        start_longitude);
                const bool valid =
                    automatic && direct && zodiac &&
                    near_abs(automatic->start_jd_tdb,
                             kNatalJd, 0.0) &&
                    near_abs(automatic->end_jd_tdb,
                             direct->end_jd_tdb, 1e-9) &&
                    automatic->start_zodiac.sign ==
                        zodiac->sign &&
                    near_abs(
                        automatic->start_zodiac
                            .degree_in_sign,
                        zodiac->degree_in_sign,
                        1e-9) &&
                    automatic->periods.size() ==
                        direct->periods.size() &&
                    !automatic->periods.empty() &&
                    automatic->periods.front().sign ==
                        direct->periods.front().sign &&
                    near_abs(
                        automatic->periods.front()
                            .start_jd_tdb,
                        direct->periods.front()
                            .start_jd_tdb,
                        0.0) &&
                    near_abs(
                        automatic->periods.front()
                            .end_jd_tdb,
                        direct->periods.front()
                            .end_jd_tdb,
                        1e-9) &&
                    !direct->periods.front().is_angular &&
                    !direct->periods.front().is_peak &&
                    !direct->periods.front().is_major &&
                    !direct->periods.front().is_moderate &&
                    !direct->periods.front().is_minor;
                if (!valid) {
                    std::fprintf(
                        stderr,
                        "%s chart longitude mismatch\n",
                        label);
                    ++failures;
                }
                if (automatic) {
                    for (const auto& period :
                         automatic->periods) {
                        check_peak_flags(
                            check_peak_flags, period,
                            fortune_sign, label);
                    }
                }
            };
        check_auto_start(
            "day different lots fortune",
            day_different, LotKind::Fortune, 190.0,
            qizheng::western::ZodiacSign::Libra);
        check_auto_start(
            "day different lots spirit",
            day_different, LotKind::Spirit, 10.0,
            qizheng::western::ZodiacSign::Libra);
        check_auto_start(
            "day same-sign fortune",
            day_same, LotKind::Fortune, 110.0,
            qizheng::western::ZodiacSign::Cancer);
        check_auto_start(
            "day same-sign spirit",
            day_same, LotKind::Spirit, 120.0,
            qizheng::western::ZodiacSign::Cancer);
        check_auto_start(
            "night different lots fortune",
            night_different, LotKind::Fortune, 10.0,
            qizheng::western::ZodiacSign::Aries);
        check_auto_start(
            "night different lots spirit",
            night_different, LotKind::Spirit, 190.0,
            qizheng::western::ZodiacSign::Aries);
        check_auto_start(
            "night same-sign fortune",
            night_same, LotKind::Fortune, 90.0,
            qizheng::western::ZodiacSign::Cancer);
        check_auto_start(
            "night same-sign spirit",
            night_same, LotKind::Spirit, 140.0,
            qizheng::western::ZodiacSign::Cancer);
        check_from_longitude(
            "day different explicit point",
            day_different, 100.0,
            qizheng::western::ZodiacSign::Libra);
        check_from_longitude(
            "day same-sign explicit point",
            day_same, 90.0,
            qizheng::western::ZodiacSign::Cancer);

        ZodiacalReleasingOptions deep_peak_options;
        deep_peak_options.max_level = 4;
        const auto deep_peak_auto =
            qizheng::western::
                zodiacal_releasing_from_chart(
                    day_same, LotKind::Spirit,
                    20.0, deep_peak_options);
        if (!deep_peak_auto ||
            deep_peak_auto->max_level != 4 ||
            deep_peak_auto->periods.empty() ||
            deep_peak_auto->periods.front()
                .children.empty() ||
            deep_peak_auto->periods.front()
                .children.front()
                .children.empty() ||
            deep_peak_auto->periods.front()
                .children.front()
                .children.front()
                .children.empty()) {
            std::puts(
                "zodiacal releasing from chart "
                "deep flags setup mismatch");
            ++failures;
        } else {
            for (const auto& period :
                 deep_peak_auto->periods) {
                check_peak_flags(
                    check_peak_flags, period,
                    qizheng::western::ZodiacSign::Cancer,
                    "deep auto");
            }
        }

        failures += expect_error(
            "zodiacal releasing from chart unsupported lot",
            qizheng::western::
                zodiacal_releasing_from_chart(
                    day_same, LotKind::Eros, 20.0));
        failures += expect_error(
            "zodiacal releasing from chart unknown lot",
            qizheng::western::
                zodiacal_releasing_from_chart(
                    day_same,
                    static_cast<LotKind>(99), 20.0));
        auto missing_sun = day_same;
        missing_sun.bodies[0].body = Body::Earth;
        failures += expect_error(
            "zodiacal releasing from chart missing Sun",
            qizheng::western::
                zodiacal_releasing_from_chart(
                    missing_sun, LotKind::Fortune,
                    20.0));
        auto missing_moon = day_same;
        missing_moon.bodies[1].body = Body::Earth;
        failures += expect_error(
            "zodiacal releasing from chart missing Moon",
            qizheng::western::
                zodiacal_releasing_from_chart(
                    missing_moon, LotKind::Spirit,
                    20.0));
        auto non_finite_ascendant = day_same;
        non_finite_ascendant.angles.ascendant_deg =
            std::nan("");
        failures += expect_error(
            "zodiacal releasing from chart non-finite ascendant",
            qizheng::western::
                zodiacal_releasing_from_chart(
                    non_finite_ascendant,
                    LotKind::Fortune, 20.0));
        auto invalid_orientation = day_same;
        invalid_orientation.orientation
            .true_obliquity_deg = 0.0;
        failures += expect_error(
            "zodiacal releasing from chart invalid orientation",
            qizheng::western::
                zodiacal_releasing_from_chart(
                    invalid_orientation,
                    LotKind::Spirit, 20.0));
        auto invalid_location = day_same;
        invalid_location.request.location
            .longitude_deg = std::nan("");
        failures += expect_error(
            "zodiacal releasing from chart invalid location",
            qizheng::western::
                zodiacal_releasing_from_chart(
                    invalid_location,
                    LotKind::Fortune, 20.0));
        auto invalid_time = day_same;
        invalid_time.request.jd_tdb = std::nan("");
        failures += expect_error(
            "zodiacal releasing from chart non-finite time",
            qizheng::western::
                zodiacal_releasing_from_chart(
                    invalid_time, LotKind::Fortune,
                    20.0));
        failures += expect_error(
            "zodiacal releasing from chart zero span",
            qizheng::western::
                zodiacal_releasing_from_chart(
                    day_same, LotKind::Fortune, 0.0));
        ZodiacalReleasingOptions bad_level;
        bad_level.max_level = 5;
        failures += expect_error(
            "zodiacal releasing from chart invalid level",
            qizheng::western::
                zodiacal_releasing_from_chart(
                    day_same, LotKind::Fortune,
                    20.0, bad_level));
        failures += expect_error(
            "zodiacal releasing from chart longitude non-finite longitude",
            qizheng::western::
                zodiacal_releasing_from_chart_longitude(
                    day_same, std::nan(""), 20.0));
        failures += expect_error(
            "zodiacal releasing from chart longitude missing Sun",
            qizheng::western::
                zodiacal_releasing_from_chart_longitude(
                    missing_sun, 100.0, 20.0));
        failures += expect_error(
            "zodiacal releasing from chart longitude zero span",
            qizheng::western::
                zodiacal_releasing_from_chart_longitude(
                    day_same, 100.0, 0.0));
        failures += expect_error(
            "zodiacal releasing from chart longitude invalid level",
            qizheng::western::
                zodiacal_releasing_from_chart_longitude(
                    day_same, 100.0, 20.0, bad_level));
    }

    {
        using qizheng::Body;
        using qizheng::western::ClassicalRuler;
        using qizheng::western::DecennialsOptions;

        const qizheng::western::ChartRequest dec_request{
            2451545.0, 2451545.0, 2451545.0,
            qizheng::GeoLocation{0.0, 0.0}};
        constexpr std::array<Body, 10> kDecBodies = {
            Body::Sun,     Body::Moon,   Body::Mercury,
            Body::Venus,   Body::Mars,   Body::Jupiter,
            Body::Saturn,  Body::Uranus, Body::Neptune,
            Body::Pluto,
        };
        constexpr std::array<double, 7> kLongitudes = {
            0.0, 200.0, 30.0, 60.0, 90.0, 120.0, 300.0,
        };
        const auto make_dec_chart =
            [&](double gast_deg,
                const std::array<double, 7>& longitudes) {
                qizheng::western::Chart chart{
                    dec_request,
                    qizheng::EarthOrientation{
                        0.0, gast_deg, 23.4392911},
                    qizheng::western::Angles{},
                    qizheng::western::HouseCusps{}, {}, {}};
                for (std::size_t index = 0;
                     index < kDecBodies.size(); ++index) {
                    chart.bodies[index].body =
                        kDecBodies[index];
                }
                for (std::size_t index = 0;
                     index < longitudes.size(); ++index) {
                    chart.bodies[index]
                        .ecliptic.longitude_deg =
                        longitudes[index];
                    chart.bodies[index]
                        .ecliptic.latitude_deg = 0.0;
                }
                return chart;
            };
        const auto day_chart =
            make_dec_chart(0.0, kLongitudes);
        const auto night_chart =
            make_dec_chart(180.0, kLongitudes);
        const double natal = dec_request.jd_tdb;
        constexpr double kYearDays = 360.0;
        constexpr double kMonthDays = 30.0;
        constexpr double kMajorDays = 129.0 * kMonthDays;
        const std::array<ClassicalRuler, 7>
            kDaySequence = {
                ClassicalRuler::Sun,
                ClassicalRuler::Mercury,
                ClassicalRuler::Venus,
                ClassicalRuler::Mars,
                ClassicalRuler::Jupiter,
                ClassicalRuler::Moon,
                ClassicalRuler::Saturn,
            };
        const std::array<ClassicalRuler, 7>
            kNightSequence = {
                ClassicalRuler::Moon,
                ClassicalRuler::Saturn,
                ClassicalRuler::Sun,
                ClassicalRuler::Mercury,
                ClassicalRuler::Venus,
                ClassicalRuler::Mars,
                ClassicalRuler::Jupiter,
            };
        const auto minor_days =
            [&](ClassicalRuler ruler) -> double {
            double months = 0.0;
            switch (ruler) {
                case ClassicalRuler::Sun: months = 19.0; break;
                case ClassicalRuler::Moon: months = 25.0; break;
                case ClassicalRuler::Mercury: months = 20.0; break;
                case ClassicalRuler::Venus: months = 8.0; break;
                case ClassicalRuler::Mars: months = 15.0; break;
                case ClassicalRuler::Jupiter: months = 12.0; break;
                case ClassicalRuler::Saturn: months = 30.0; break;
            }
            return months * kMonthDays;
        };

        const auto day =
            qizheng::western::decennials(
                day_chart, 80.0);
        if (!day) {
            std::fprintf(
                stderr, "decennials day: %s\n",
                day.error().c_str());
            ++failures;
        } else {
            if (!day->day_chart ||
                day->first_ruler !=
                    ClassicalRuler::Sun ||
                day->sequence != kDaySequence ||
                day->max_level != 2 ||
                !near_abs(day->year_days,
                          kYearDays, 0.0) ||
                !near_abs(day->natal_jd_tdb,
                          natal, 0.0) ||
                !near_abs(day->start_jd_tdb,
                          natal, 0.0) ||
                !near_abs(
                    day->end_jd_tdb,
                    natal + 80.0 * kYearDays,
                    1e-9) ||
                day->periods.size() != 8) {
                std::puts(
                    "decennials day header mismatch");
                ++failures;
            }
            for (std::size_t index = 0;
                 index < 7 &&
                 index < day->periods.size();
                 ++index) {
                const auto& period =
                    day->periods[index];
                if (period.level != 1 ||
                    period.ruler !=
                        kDaySequence[index] ||
                    !near_abs(
                        period.start_jd_tdb,
                        natal +
                            static_cast<double>(index) *
                                kMajorDays,
                        1e-9) ||
                    !near_abs(
                        period.end_jd_tdb,
                        natal +
                            static_cast<double>(index + 1) *
                                kMajorDays,
                        1e-9) ||
                    period.children.size() != 7) {
                    std::fprintf(
                        stderr,
                        "decennials day major %zu "
                        "mismatch\n",
                        index);
                    ++failures;
                    continue;
                }
                double child_sum = 0.0;
                for (std::size_t offset = 0;
                     offset < period.children.size();
                     ++offset) {
                    const auto& child =
                        period.children[offset];
                    const ClassicalRuler expected =
                        kDaySequence[
                            (index + offset) % 7];
                    if (child.level != 2 ||
                        child.ruler != expected ||
                        !near_abs(
                            child.start_jd_tdb,
                            period.start_jd_tdb +
                                child_sum,
                            1e-9) ||
                        !near_abs(
                            child.end_jd_tdb,
                            period.start_jd_tdb +
                                child_sum +
                                minor_days(expected),
                            1e-9)) {
                        std::fprintf(
                            stderr,
                            "decennials day major %zu "
                            "sub %zu mismatch\n",
                            index, offset);
                        ++failures;
                    }
                    child_sum += minor_days(expected);
                }
                if (!near_abs(child_sum, kMajorDays,
                              1e-9)) {
                    std::fprintf(
                        stderr,
                        "decennials day major %zu sum "
                        "mismatch\n",
                        index);
                    ++failures;
                }
            }
            if (day->periods.size() == 8) {
                const auto& last = day->periods[7];
                if (last.ruler !=
                        kDaySequence[0] ||
                    !near_abs(
                        last.start_jd_tdb,
                        natal +
                            7.0 * kMajorDays,
                        1e-9) ||
                    !near_abs(
                        last.end_jd_tdb,
                        natal + 80.0 * kYearDays,
                        1e-9) ||
                    last.children.size() != 4 ||
                    !near_abs(
                        last.children[0].end_jd_tdb -
                            last.children[0].start_jd_tdb,
                        minor_days(
                            ClassicalRuler::Sun),
                        1e-9) ||
                    !near_abs(
                        last.children[3].ruler ==
                                ClassicalRuler::Mars
                            ? last.children[3]
                                  .end_jd_tdb -
                                  last.children[3]
                                      .start_jd_tdb
                            : 0.0,
                        300.0, 1e-9) ||
                    !near_abs(
                        last.children.back()
                            .end_jd_tdb,
                        last.end_jd_tdb, 1e-9)) {
                    std::puts(
                        "decennials day final truncation "
                        "mismatch");
                    ++failures;
                }
            }
        }

        const auto night =
            qizheng::western::decennials(
                night_chart, 15.0);
        if (!night) {
            std::fprintf(
                stderr, "decennials night: %s\n",
                night.error().c_str());
            ++failures;
        } else if (
            night->day_chart ||
            night->first_ruler !=
                ClassicalRuler::Moon ||
            night->sequence != kNightSequence ||
            night->periods.size() != 2 ||
            night->periods[0].ruler !=
                ClassicalRuler::Moon ||
            night->periods[1].ruler !=
                ClassicalRuler::Saturn ||
            night->periods[0].children.size() != 7 ||
            !near_abs(
                night->periods[1].end_jd_tdb,
                natal + 15.0 * kYearDays,
                1e-9)) {
            std::puts(
                "decennials night header mismatch");
            ++failures;
        } else {
            for (std::size_t offset = 0;
                 offset <
                 night->periods[0].children.size();
                 ++offset) {
                const auto& child =
                    night->periods[0].children[offset];
                if (child.ruler !=
                        kNightSequence[offset] ||
                    !near_abs(
                        child.end_jd_tdb -
                            child.start_jd_tdb,
                        minor_days(
                            child.ruler),
                        1e-9)) {
                    std::fprintf(
                        stderr,
                        "decennials night sub %zu "
                        "mismatch\n",
                        offset);
                    ++failures;
                }
            }
        }

        const auto short_span =
            qizheng::western::decennials(
                day_chart, 5.0);
        if (!short_span ||
            short_span->periods.size() != 1 ||
            short_span->periods[0].children.size() !=
                4 ||
            !near_abs(
                short_span->periods[0]
                    .children.back().end_jd_tdb,
                natal + 5.0 * kYearDays,
                1e-9) ||
            !near_abs(
                short_span->periods[0]
                    .children[3]
                    .end_jd_tdb -
                    short_span->periods[0]
                        .children[3]
                        .start_jd_tdb,
                390.0, 1e-9)) {
            std::puts(
                "decennials short span truncation "
                "mismatch");
            ++failures;
        }

        DecennialsOptions level_one;
        level_one.max_level = 1;
        const auto l1_only =
            qizheng::western::decennials(
                day_chart, 80.0, level_one);
        if (!l1_only ||
            l1_only->max_level != 1 ||
            l1_only->periods.size() != 8) {
            std::puts(
                "decennials L1-only header mismatch");
            ++failures;
        } else {
            for (const auto& period :
                 l1_only->periods) {
                if (!period.children.empty()) {
                    std::puts(
                        "decennials L1-only has "
                        "children");
                    ++failures;
                    break;
                }
            }
        }

        DecennialsOptions custom_year;
        custom_year.year_days = 365.2422;
        const double custom_month =
            custom_year.year_days / 12.0;
        const auto with_custom_year =
            qizheng::western::decennials(
                day_chart, 20.0, custom_year);
        if (!with_custom_year ||
            !near_abs(
                with_custom_year->year_days,
                custom_year.year_days, 0.0) ||
            with_custom_year->periods.empty() ||
            !near_abs(
                with_custom_year->periods[0]
                    .end_jd_tdb,
                natal + 129.0 * custom_month,
                1e-9) ||
            with_custom_year->periods[0]
                    .children.empty() ||
            !near_abs(
                with_custom_year->periods[0]
                    .children[0].end_jd_tdb,
                natal + 19.0 * custom_month,
                1e-9) ||
            !near_abs(
                with_custom_year->end_jd_tdb,
                natal + 20.0 *
                    custom_year.year_days,
                1e-9)) {
            std::puts(
                "decennials custom year mismatch");
            ++failures;
        }

        failures += expect_error(
            "decennials non-finite span",
            qizheng::western::decennials(
                day_chart, std::nan("")));
        failures += expect_error(
            "decennials zero span",
            qizheng::western::decennials(
                day_chart, 0.0));
        failures += expect_error(
            "decennials negative span",
            qizheng::western::decennials(
                day_chart, -1.0));
        DecennialsOptions non_finite_year;
        non_finite_year.year_days = std::nan("");
        failures += expect_error(
            "decennials non-finite year_days",
            qizheng::western::decennials(
                day_chart, 20.0,
                non_finite_year));
        DecennialsOptions zero_year;
        zero_year.year_days = 0.0;
        failures += expect_error(
            "decennials zero year_days",
            qizheng::western::decennials(
                day_chart, 20.0, zero_year));
        DecennialsOptions bad_level;
        bad_level.max_level = 3;
        failures += expect_error(
            "decennials invalid level",
            qizheng::western::decennials(
                day_chart, 20.0, bad_level));
        failures += expect_error(
            "decennials overflowing end",
            qizheng::western::decennials(
                day_chart, 1e308));
        failures += expect_error(
            "decennials too many periods",
            qizheng::western::decennials(
                day_chart, 200000.0));

        auto missing_body_chart = day_chart;
        missing_body_chart.bodies[0].body =
            Body::Uranus;
        failures += expect_error(
            "decennials missing classical body",
            qizheng::western::decennials(
                missing_body_chart, 20.0));
        std::array<double, 7> nan_longitudes =
            kLongitudes;
        nan_longitudes[3] = std::nan("");
        const auto nan_chart =
            make_dec_chart(0.0, nan_longitudes);
        failures += expect_error(
            "decennials non-finite longitude",
            qizheng::western::decennials(
                nan_chart, 20.0));
        std::array<double, 7> tied_longitudes =
            kLongitudes;
        tied_longitudes[2] = 60.0;
        tied_longitudes[3] = 60.0;
        const auto tied_chart =
            make_dec_chart(0.0, tied_longitudes);
        failures += expect_error(
            "decennials tied longitudes",
            qizheng::western::decennials(
                tied_chart, 20.0));
        std::array<double, 7> tied_sect =
            kLongitudes;
        tied_sect[1] = 0.0;
        const auto tied_sect_chart =
            make_dec_chart(0.0, tied_sect);
        failures += expect_error(
            "decennials tie with sect light",
            qizheng::western::decennials(
                tied_sect_chart, 20.0));
        auto bad_location_chart = day_chart;
        bad_location_chart.request.location
            .latitude_deg = 95.0;
        failures += expect_error(
            "decennials invalid location",
            qizheng::western::decennials(
                bad_location_chart, 20.0));
    }

    {
        using qizheng::Body;
        using qizheng::western::ClassicalRuler;
        using qizheng::western::DignityOptions;
        using qizheng::western::TermSystem;
        using qizheng::western::TriplicitySystem;

        constexpr std::array<ClassicalRuler, 7> kClassicalRulers = {
            ClassicalRuler::Sun,     ClassicalRuler::Moon,
            ClassicalRuler::Mercury, ClassicalRuler::Venus,
            ClassicalRuler::Mars,    ClassicalRuler::Jupiter,
            ClassicalRuler::Saturn,
        };
        constexpr std::array<Body, 7> kClassicalBodies = {
            Body::Sun,     Body::Moon,   Body::Mercury,
            Body::Venus,   Body::Mars,   Body::Jupiter,
            Body::Saturn,
        };
        constexpr std::array<Body, 10> kDignityBodies = {
            Body::Sun,     Body::Moon,   Body::Mercury,
            Body::Venus,   Body::Mars,   Body::Jupiter,
            Body::Saturn,  Body::Uranus, Body::Neptune,
            Body::Pluto,
        };
        const qizheng::western::ChartRequest dignity_request{
            2451545.0, 2451545.0, 2451545.0,
            qizheng::GeoLocation{0.0, 0.0}};
        const auto make_dignity_chart =
            [&](const std::array<double, 7>& longitudes,
                double gast_deg) {
        qizheng::western::Chart chart{
            dignity_request,
            qizheng::EarthOrientation{
                0.0, gast_deg, 23.4392911},
            qizheng::western::Angles{},
            qizheng::western::HouseCusps{}, {}, {}};
        for (std::size_t index = 0;
             index < kDignityBodies.size(); ++index) {
            chart.bodies[index].body =
                kDignityBodies[index];
        }
        for (std::size_t index = 0;
             index < longitudes.size(); ++index) {
            chart.bodies[index].ecliptic.longitude_deg =
                longitudes[index];
            chart.bodies[index].ecliptic.latitude_deg = 0.0;
        }
        return chart;
    };
        const auto chart_with_all =
            [&](double longitude, double gast_deg) {
        const std::array<double, 7> longitudes = {
            longitude, longitude, longitude, longitude,
            longitude, longitude, longitude,
        };
        return make_dignity_chart(longitudes, gast_deg);
    };

        constexpr std::array<std::string_view, 7>
            kRulerNames = {
                "太阳", "月亮", "水星", "金星",
                "火星", "木星", "土星",
            };
        for (std::size_t index = 0;
             index < kRulerNames.size(); ++index) {
            if (qizheng::western::classical_ruler_name(
                    kClassicalRulers[index]) !=
                kRulerNames[index]) {
                std::fprintf(
                    stderr,
                    "classical ruler name %zu mismatch\n",
                    index);
                ++failures;
            }
        }
        if (!qizheng::western::classical_ruler_name(
                 static_cast<ClassicalRuler>(99))
                 .empty()) {
            std::puts("classical ruler unknown name not empty");
            ++failures;
        }

        constexpr std::array<ClassicalRuler, 12>
            kSignRulers = {
                ClassicalRuler::Mars,    ClassicalRuler::Venus,
                ClassicalRuler::Mercury, ClassicalRuler::Moon,
                ClassicalRuler::Sun,     ClassicalRuler::Mercury,
                ClassicalRuler::Venus,   ClassicalRuler::Mars,
                ClassicalRuler::Jupiter, ClassicalRuler::Saturn,
                ClassicalRuler::Saturn,  ClassicalRuler::Jupiter,
            };
        constexpr std::array<std::optional<ClassicalRuler>, 12>
            kSignExaltations = {
                ClassicalRuler::Sun,    ClassicalRuler::Moon,
                std::nullopt,           ClassicalRuler::Jupiter,
                std::nullopt,           ClassicalRuler::Mercury,
                ClassicalRuler::Saturn, std::nullopt,
                std::nullopt,           ClassicalRuler::Mars,
                std::nullopt,           ClassicalRuler::Venus,
            };
        constexpr std::array<ClassicalRuler, 12>
            kSignDetriments = {
                ClassicalRuler::Venus,   ClassicalRuler::Mars,
                ClassicalRuler::Jupiter, ClassicalRuler::Saturn,
                ClassicalRuler::Saturn,  ClassicalRuler::Jupiter,
                ClassicalRuler::Mars,    ClassicalRuler::Venus,
                ClassicalRuler::Mercury, ClassicalRuler::Moon,
                ClassicalRuler::Sun,     ClassicalRuler::Mercury,
            };
        constexpr std::array<std::optional<ClassicalRuler>, 12>
            kSignFalls = {
                ClassicalRuler::Saturn, std::nullopt,
                std::nullopt,           ClassicalRuler::Mars,
                std::nullopt,           ClassicalRuler::Venus,
                ClassicalRuler::Sun,    ClassicalRuler::Moon,
                std::nullopt,           ClassicalRuler::Jupiter,
                std::nullopt,           ClassicalRuler::Mercury,
            };
        for (std::size_t sign = 0; sign < 12; ++sign) {
            const auto result =
                qizheng::western::classical_dignities(
                    chart_with_all(
                        static_cast<double>(sign) * 30.0 +
                            15.0,
                        0.0));
            if (!result) {
                std::fprintf(
                    stderr,
                    "classical sign %zu: %s\n", sign,
                    result.error().c_str());
                ++failures;
                continue;
            }
            for (std::size_t index = 0;
                 index < kClassicalRulers.size(); ++index) {
                const auto own = kClassicalRulers[index];
                const auto& dignity =
                    result->bodies[index];
                const bool expected_domicile =
                    kSignRulers[sign] == own;
                const bool expected_exaltation =
                    kSignExaltations[sign] &&
                    *kSignExaltations[sign] == own;
                const bool expected_detriment =
                    kSignDetriments[sign] == own;
                const bool expected_fall =
                    kSignFalls[sign] &&
                    *kSignFalls[sign] == own;
                if (dignity.body !=
                        kClassicalBodies[index] ||
                    dignity.zodiac.sign !=
                        static_cast<qizheng::western::ZodiacSign>(
                            sign) ||
                    !near_abs(
                        dignity.zodiac.degree_in_sign,
                        15.0, 1e-9) ||
                    !near_abs(
                        dignity.longitude_deg,
                        static_cast<double>(sign) * 30.0 +
                            15.0,
                        1e-9) ||
                    dignity.domicile_ruler !=
                        kSignRulers[sign] ||
                    dignity.exaltation_ruler !=
                        kSignExaltations[sign] ||
                    dignity.detriment_ruler !=
                        kSignDetriments[sign] ||
                    dignity.fall_ruler !=
                        kSignFalls[sign] ||
                    dignity.domicile != expected_domicile ||
                    dignity.exaltation != expected_exaltation ||
                    dignity.detriment != expected_detriment ||
                    dignity.fall != expected_fall) {
                    std::fprintf(
                        stderr,
                        "classical sign %zu body %zu "
                        "mismatch\n",
                        sign, index);
                    ++failures;
                }
            }
        }

        const auto daytime =
            qizheng::western::classical_dignities(
                chart_with_all(0.0, 0.0));
        const auto nighttime =
            qizheng::western::classical_dignities(
                chart_with_all(0.0, 180.0));
        if (!daytime || !daytime->day_chart ||
            !nighttime || nighttime->day_chart) {
            std::puts(
                "classical day/night sect mismatch");
            ++failures;
        }

        struct ExpectedTriplicity {
            ClassicalRuler day;
            ClassicalRuler night;
            std::optional<ClassicalRuler> participating;
        };
        constexpr std::array<ExpectedTriplicity, 4>
            kExpectedDorothean = {{
                {ClassicalRuler::Sun, ClassicalRuler::Jupiter,
                 ClassicalRuler::Saturn},
                {ClassicalRuler::Venus, ClassicalRuler::Moon,
                 ClassicalRuler::Mars},
                {ClassicalRuler::Saturn,
                 ClassicalRuler::Mercury,
                 ClassicalRuler::Jupiter},
                {ClassicalRuler::Venus, ClassicalRuler::Mars,
                 ClassicalRuler::Moon},
            }};
        constexpr std::array<ExpectedTriplicity, 4>
            kExpectedPtolemaic = {{
                {ClassicalRuler::Sun, ClassicalRuler::Jupiter,
                 std::nullopt},
                {ClassicalRuler::Venus, ClassicalRuler::Moon,
                 std::nullopt},
                {ClassicalRuler::Saturn,
                 ClassicalRuler::Mercury,
                 std::nullopt},
                {ClassicalRuler::Mars, ClassicalRuler::Mars,
                 std::nullopt},
            }};
        constexpr std::array<TriplicitySystem, 2> kSystems = {
            TriplicitySystem::Dorothean,
            TriplicitySystem::Ptolemaic,
        };
        bool saw_day = false;
        bool saw_night = false;
        for (const auto system : kSystems) {
            for (const bool participating : {false, true}) {
                for (const double gast : {0.0, 180.0}) {
                    for (std::size_t sign = 0;
                         sign < 12; ++sign) {
                        DignityOptions options;
                        options.triplicity_system = system;
                        options.count_participating_triplicity =
                            participating;
                        const auto result =
                            qizheng::western::classical_dignities(
                                chart_with_all(
                                    static_cast<double>(sign) *
                                            30.0 +
                                        5.0,
                                    gast),
                                options);
                        if (!result) {
                            std::fprintf(
                                stderr,
                                "classical triplicity sign "
                                "%zu: %s\n",
                                sign,
                                result.error().c_str());
                            ++failures;
                            continue;
                        }
                        saw_day = saw_day ||
                                  result->day_chart;
                        saw_night = saw_night ||
                                    !result->day_chart;
                        const auto expected =
                            (system ==
                                     TriplicitySystem::Dorothean
                                 ? kExpectedDorothean
                                 : kExpectedPtolemaic)
                                [sign % 4];
                        if (result->options.triplicity_system !=
                                system ||
                            result->options
                                    .count_participating_triplicity !=
                                participating) {
                            std::fprintf(
                                stderr,
                                "classical triplicity rulers "
                                "mismatch sign %zu\n",
                                sign);
                            ++failures;
                        }
                        for (std::size_t index = 0;
                             index <
                             kClassicalRulers.size();
                             ++index) {
                            const auto own =
                                kClassicalRulers[index];
                            if (result->bodies[index]
                                        .triplicity_rulers.day !=
                                    expected.day ||
                                result->bodies[index]
                                        .triplicity_rulers.night !=
                                    expected.night ||
                                result->bodies[index]
                                        .triplicity_rulers
                                        .participating !=
                                    expected.participating) {
                                std::fprintf(
                                    stderr,
                                    "classical triplicity rulers "
                                    "mismatch sign %zu body "
                                    "%zu\n",
                                    sign, index);
                                ++failures;
                            }
                            bool expected_active =
                                result->day_chart
                                    ? expected.day == own
                                    : expected.night == own;
                            if (participating &&
                                system ==
                                    TriplicitySystem::Dorothean &&
                                expected.participating &&
                                *expected.participating == own) {
                                expected_active = true;
                            }
                            if (result->bodies[index]
                                    .triplicity !=
                                expected_active) {
                                std::fprintf(
                                    stderr,
                                    "classical triplicity "
                                    "flag mismatch sign %zu "
                                    "body %zu\n",
                                    sign, index);
                                ++failures;
                            }
                        }
                    }
                }
            }
        }
        if (!saw_day || !saw_night) {
            std::puts(
                "classical triplicity did not exercise day and "
                "night charts");
            ++failures;
        }

        struct ExpectedTerm {
            double end_deg;
            ClassicalRuler ruler;
        };
        constexpr std::array<
            std::array<ExpectedTerm, 5>, 12>
            kExpectedEgyptianTerms = {{
                {{{6.0, ClassicalRuler::Jupiter},
                  {12.0, ClassicalRuler::Venus},
                  {20.0, ClassicalRuler::Mercury},
                  {25.0, ClassicalRuler::Mars},
                  {30.0, ClassicalRuler::Saturn}}},
                {{{8.0, ClassicalRuler::Venus},
                  {14.0, ClassicalRuler::Mercury},
                  {22.0, ClassicalRuler::Jupiter},
                  {27.0, ClassicalRuler::Saturn},
                  {30.0, ClassicalRuler::Mars}}},
                {{{6.0, ClassicalRuler::Mercury},
                  {12.0, ClassicalRuler::Jupiter},
                  {17.0, ClassicalRuler::Venus},
                  {24.0, ClassicalRuler::Mars},
                  {30.0, ClassicalRuler::Saturn}}},
                {{{7.0, ClassicalRuler::Mars},
                  {13.0, ClassicalRuler::Venus},
                  {19.0, ClassicalRuler::Mercury},
                  {26.0, ClassicalRuler::Jupiter},
                  {30.0, ClassicalRuler::Saturn}}},
                {{{6.0, ClassicalRuler::Jupiter},
                  {11.0, ClassicalRuler::Venus},
                  {18.0, ClassicalRuler::Saturn},
                  {24.0, ClassicalRuler::Mercury},
                  {30.0, ClassicalRuler::Mars}}},
                {{{7.0, ClassicalRuler::Mercury},
                  {17.0, ClassicalRuler::Venus},
                  {21.0, ClassicalRuler::Jupiter},
                  {28.0, ClassicalRuler::Mars},
                  {30.0, ClassicalRuler::Saturn}}},
                {{{6.0, ClassicalRuler::Saturn},
                  {14.0, ClassicalRuler::Mercury},
                  {21.0, ClassicalRuler::Jupiter},
                  {28.0, ClassicalRuler::Venus},
                  {30.0, ClassicalRuler::Mars}}},
                {{{7.0, ClassicalRuler::Mars},
                  {11.0, ClassicalRuler::Venus},
                  {19.0, ClassicalRuler::Mercury},
                  {24.0, ClassicalRuler::Jupiter},
                  {30.0, ClassicalRuler::Saturn}}},
                {{{12.0, ClassicalRuler::Jupiter},
                  {17.0, ClassicalRuler::Venus},
                  {21.0, ClassicalRuler::Mercury},
                  {26.0, ClassicalRuler::Saturn},
                  {30.0, ClassicalRuler::Mars}}},
                {{{7.0, ClassicalRuler::Mercury},
                  {14.0, ClassicalRuler::Jupiter},
                  {22.0, ClassicalRuler::Venus},
                  {26.0, ClassicalRuler::Saturn},
                  {30.0, ClassicalRuler::Mars}}},
                {{{7.0, ClassicalRuler::Mercury},
                  {13.0, ClassicalRuler::Venus},
                  {20.0, ClassicalRuler::Jupiter},
                  {25.0, ClassicalRuler::Mars},
                  {30.0, ClassicalRuler::Saturn}}},
                {{{12.0, ClassicalRuler::Venus},
                  {16.0, ClassicalRuler::Jupiter},
                  {19.0, ClassicalRuler::Mercury},
                  {28.0, ClassicalRuler::Mars},
                  {30.0, ClassicalRuler::Saturn}}},
            }};
        constexpr std::array<
            std::array<ExpectedTerm, 5>, 12>
            kExpectedPtolemaicTerms = {{
                {{{6.0, ClassicalRuler::Jupiter},
                  {14.0, ClassicalRuler::Venus},
                  {21.0, ClassicalRuler::Mercury},
                  {26.0, ClassicalRuler::Mars},
                  {30.0, ClassicalRuler::Saturn}}},
                {{{8.0, ClassicalRuler::Venus},
                  {15.0, ClassicalRuler::Mercury},
                  {22.0, ClassicalRuler::Jupiter},
                  {24.0, ClassicalRuler::Saturn},
                  {30.0, ClassicalRuler::Mars}}},
                {{{7.0, ClassicalRuler::Mercury},
                  {13.0, ClassicalRuler::Jupiter},
                  {20.0, ClassicalRuler::Venus},
                  {26.0, ClassicalRuler::Mars},
                  {30.0, ClassicalRuler::Saturn}}},
                {{{6.0, ClassicalRuler::Mars},
                  {13.0, ClassicalRuler::Venus},
                  {20.0, ClassicalRuler::Mercury},
                  {27.0, ClassicalRuler::Jupiter},
                  {30.0, ClassicalRuler::Saturn}}},
                {{{6.0, ClassicalRuler::Jupiter},
                  {13.0, ClassicalRuler::Venus},
                  {19.0, ClassicalRuler::Saturn},
                  {25.0, ClassicalRuler::Mercury},
                  {30.0, ClassicalRuler::Mars}}},
                {{{7.0, ClassicalRuler::Mercury},
                  {13.0, ClassicalRuler::Venus},
                  {18.0, ClassicalRuler::Jupiter},
                  {24.0, ClassicalRuler::Mars},
                  {30.0, ClassicalRuler::Saturn}}},
                {{{6.0, ClassicalRuler::Saturn},
                  {11.0, ClassicalRuler::Mercury},
                  {19.0, ClassicalRuler::Jupiter},
                  {24.0, ClassicalRuler::Venus},
                  {30.0, ClassicalRuler::Mars}}},
                {{{6.0, ClassicalRuler::Mars},
                  {12.0, ClassicalRuler::Venus},
                  {21.0, ClassicalRuler::Mercury},
                  {24.0, ClassicalRuler::Jupiter},
                  {30.0, ClassicalRuler::Saturn}}},
                {{{8.0, ClassicalRuler::Jupiter},
                  {14.0, ClassicalRuler::Venus},
                  {19.0, ClassicalRuler::Mercury},
                  {25.0, ClassicalRuler::Saturn},
                  {30.0, ClassicalRuler::Mars}}},
                {{{6.0, ClassicalRuler::Mercury},
                  {12.0, ClassicalRuler::Jupiter},
                  {19.0, ClassicalRuler::Venus},
                  {25.0, ClassicalRuler::Saturn},
                  {30.0, ClassicalRuler::Mars}}},
                {{{6.0, ClassicalRuler::Mercury},
                  {12.0, ClassicalRuler::Venus},
                  {20.0, ClassicalRuler::Jupiter},
                  {25.0, ClassicalRuler::Mars},
                  {30.0, ClassicalRuler::Saturn}}},
                {{{8.0, ClassicalRuler::Venus},
                  {14.0, ClassicalRuler::Jupiter},
                  {20.0, ClassicalRuler::Mercury},
                  {26.0, ClassicalRuler::Mars},
                  {30.0, ClassicalRuler::Saturn}}},
            }};
        const auto check_terms =
            [&](const char* label,
                const std::array<
                    std::array<ExpectedTerm, 5>,
                    12>& expected,
                TermSystem system,
                const std::array<double, 7>&
                    expected_totals) {
            DignityOptions options;
            options.term_system = system;
            std::array<double, 7> totals{};
            for (std::size_t sign = 0; sign < 12;
                 ++sign) {
                double start = 0.0;
                for (std::size_t segment = 0;
                     segment < 5; ++segment) {
                    const auto& term =
                        expected[sign][segment];
                    const double mid =
                        (start + term.end_deg) / 2.0;
                    const auto result =
                        qizheng::western::classical_dignities(
                            chart_with_all(
                                static_cast<double>(sign) *
                                        30.0 +
                                    mid,
                                0.0),
                            options);
                    if (!result) {
                        std::fprintf(
                            stderr,
                            "%s sign %zu term %zu: %s\n",
                            label, sign, segment,
                            result.error().c_str());
                        ++failures;
                        start = term.end_deg;
                        continue;
                    }
                    const auto& dignity =
                        result->bodies[0];
                    if (dignity.term_ruler !=
                            term.ruler ||
                        dignity.term !=
                            (term.ruler ==
                             ClassicalRuler::Sun) ||
                        !near_abs(dignity.term_start_deg,
                                  start, 1e-9) ||
                        !near_abs(dignity.term_end_deg,
                                  term.end_deg, 1e-9)) {
                        std::fprintf(
                            stderr,
                            "%s sign %zu term %zu "
                            "mismatch\n",
                            label, sign, segment);
                        ++failures;
                    }
                    totals[static_cast<std::size_t>(
                        dignity.term_ruler)] +=
                        dignity.term_end_deg -
                        dignity.term_start_deg;
                    start = term.end_deg;
                }
                for (std::size_t segment = 0;
                     segment < 4; ++segment) {
                    const double boundary =
                        expected[sign][segment].end_deg;
                    const auto& next =
                        expected[sign][segment + 1];
                    const auto result =
                        qizheng::western::classical_dignities(
                            chart_with_all(
                                static_cast<double>(sign) *
                                        30.0 +
                                    boundary,
                                0.0),
                            options);
                    if (!result) {
                        std::fprintf(
                            stderr,
                            "%s sign %zu boundary %zu: %s\n",
                            label, sign, segment,
                            result.error().c_str());
                        ++failures;
                        continue;
                    }
                    const auto& dignity =
                        result->bodies[0];
                    if (dignity.term_ruler != next.ruler ||
                        !near_abs(dignity.term_start_deg,
                                  boundary, 1e-9) ||
                        !near_abs(dignity.term_end_deg,
                                  next.end_deg, 1e-9)) {
                        std::fprintf(
                            stderr,
                            "%s sign %zu boundary %zu "
                            "mismatch\n",
                            label, sign, segment);
                        ++failures;
                    }
                }
            }
            for (std::size_t index = 0; index < 7;
                 ++index) {
                if (!near_abs(totals[index],
                              expected_totals[index],
                              1e-9)) {
                    std::fprintf(
                        stderr,
                        "%s term degree total %zu "
                        "mismatch: %.12f vs %.12f\n",
                        label, index, totals[index],
                        expected_totals[index]);
                    ++failures;
                }
            }
        };
        check_terms(
            "egyptian", kExpectedEgyptianTerms,
            TermSystem::Egyptian,
            {0.0, 0.0, 76.0, 82.0, 66.0, 79.0, 57.0});
        check_terms(
            "ptolemaic", kExpectedPtolemaicTerms,
            TermSystem::Ptolemaic,
            {0.0, 0.0, 78.0, 81.0, 67.0, 76.0, 58.0});

        constexpr std::array<ClassicalRuler, 36>
            kExpectedFaces = {
                ClassicalRuler::Mars,    ClassicalRuler::Sun,
                ClassicalRuler::Venus,   ClassicalRuler::Mercury,
                ClassicalRuler::Moon,    ClassicalRuler::Saturn,
                ClassicalRuler::Jupiter, ClassicalRuler::Mars,
                ClassicalRuler::Sun,     ClassicalRuler::Venus,
                ClassicalRuler::Mercury, ClassicalRuler::Moon,
                ClassicalRuler::Saturn,  ClassicalRuler::Jupiter,
                ClassicalRuler::Mars,    ClassicalRuler::Sun,
                ClassicalRuler::Venus,   ClassicalRuler::Mercury,
                ClassicalRuler::Moon,    ClassicalRuler::Saturn,
                ClassicalRuler::Jupiter, ClassicalRuler::Mars,
                ClassicalRuler::Sun,     ClassicalRuler::Venus,
                ClassicalRuler::Mercury, ClassicalRuler::Moon,
                ClassicalRuler::Saturn,  ClassicalRuler::Jupiter,
                ClassicalRuler::Mars,    ClassicalRuler::Sun,
                ClassicalRuler::Venus,   ClassicalRuler::Mercury,
                ClassicalRuler::Moon,    ClassicalRuler::Saturn,
                ClassicalRuler::Jupiter, ClassicalRuler::Mars,
            };
        for (std::size_t sign = 0; sign < 12; ++sign) {
            for (std::size_t face = 0; face < 3; ++face) {
                const double longitude =
                    static_cast<double>(sign) * 30.0 +
                    static_cast<double>(face) * 10.0 +
                    5.0;
                const auto result =
                    qizheng::western::classical_dignities(
                        chart_with_all(longitude, 0.0));
                if (!result) {
                    std::fprintf(
                        stderr,
                        "classical face sign %zu face %zu: "
                        "%s\n",
                        sign, face,
                        result.error().c_str());
                    ++failures;
                    continue;
                }
                const auto& dignity = result->bodies[0];
                const auto expected =
                    kExpectedFaces[sign * 3 + face];
                if (dignity.face_index != face + 1 ||
                    dignity.face_ruler != expected ||
                    dignity.face !=
                        (expected ==
                         ClassicalRuler::Sun)) {
                    std::fprintf(
                        stderr,
                        "classical face sign %zu face %zu "
                        "mismatch\n",
                        sign, face);
                    ++failures;
                }
            }
            for (std::size_t face = 1; face < 3; ++face) {
                const double longitude =
                    static_cast<double>(sign) * 30.0 +
                    static_cast<double>(face) * 10.0;
                const auto result =
                    qizheng::western::classical_dignities(
                        chart_with_all(longitude, 0.0));
                if (!result) {
                    std::fprintf(
                        stderr,
                        "classical face boundary sign %zu "
                        "face %zu: %s\n",
                        sign, face,
                        result.error().c_str());
                    ++failures;
                    continue;
                }
                const auto& dignity = result->bodies[0];
                const auto expected =
                    kExpectedFaces[sign * 3 + face];
                if (dignity.face_index != face + 1 ||
                    dignity.face_ruler != expected) {
                    std::fprintf(
                        stderr,
                        "classical face boundary sign %zu "
                        "face %zu mismatch\n",
                        sign, face);
                    ++failures;
                }
            }
        }

        struct ExpectedMixedDignity {
            double longitude_deg;
            double term_start_deg;
            double term_end_deg;
            ClassicalRuler term_ruler;
            std::uint8_t face_index;
            ClassicalRuler face_ruler;
            bool domicile;
            bool exaltation;
            bool term;
            bool face;
            bool detriment;
            bool fall;
        };
        constexpr std::array<ExpectedMixedDignity, 7>
            kExpectedMixed = {{
                {19.0, 12.0, 20.0, ClassicalRuler::Mercury,
                 2, ClassicalRuler::Sun, false, true, false,
                 true, false, false},
                {215.0, 0.0, 7.0, ClassicalRuler::Mars, 1,
                 ClassicalRuler::Mars, false, false, false,
                 false, false, true},
                {155.0, 0.0, 7.0, ClassicalRuler::Mercury,
                 1, ClassicalRuler::Sun, true, true, true,
                 false, false, false},
                {345.0, 12.0, 16.0, ClassicalRuler::Jupiter,
                 2, ClassicalRuler::Jupiter, false, true,
                 false, false, false, false},
                {229.0, 19.0, 24.0, ClassicalRuler::Jupiter,
                 2, ClassicalRuler::Sun, true, false, false,
                 false, false, false},
                {115.0, 19.0, 26.0, ClassicalRuler::Jupiter,
                 3, ClassicalRuler::Moon, false, true, true,
                 false, false, false},
                {310.0, 7.0, 13.0, ClassicalRuler::Venus,
                 2, ClassicalRuler::Mercury, true, false, false,
                 false, false, false},
            }};
        const std::array<double, 7> kMixedLongitudes = {
            19.0, 215.0, 155.0, 345.0,
            229.0, 115.0, 310.0,
        };
        const auto mixed =
            qizheng::western::classical_dignities(
                make_dignity_chart(kMixedLongitudes, 0.0));
        if (!mixed) {
            std::fprintf(
                stderr, "classical mixed chart: %s\n",
                mixed.error().c_str());
            ++failures;
        } else {
            for (std::size_t index = 0;
                 index < kExpectedMixed.size(); ++index) {
                const auto& expected =
                    kExpectedMixed[index];
                const auto& dignity =
                    mixed->bodies[index];
                if (!near_abs(dignity.longitude_deg,
                              expected.longitude_deg,
                              1e-9) ||
                    !near_abs(dignity.term_start_deg,
                              expected.term_start_deg,
                              1e-9) ||
                    !near_abs(dignity.term_end_deg,
                              expected.term_end_deg,
                              1e-9) ||
                    dignity.term_ruler !=
                        expected.term_ruler ||
                    dignity.face_index !=
                        expected.face_index ||
                    dignity.face_ruler !=
                        expected.face_ruler ||
                    dignity.domicile !=
                        expected.domicile ||
                    dignity.exaltation !=
                        expected.exaltation ||
                    dignity.term != expected.term ||
                    dignity.face != expected.face ||
                    dignity.detriment !=
                        expected.detriment ||
                    dignity.fall != expected.fall) {
                    std::fprintf(
                        stderr,
                        "classical mixed chart body %zu "
                        "mismatch\n",
                        index);
                    ++failures;
                }
            }
        }

        const auto baseline =
            chart_with_all(0.0, 0.0);
        DignityOptions bad_triplicity;
        bad_triplicity.triplicity_system =
            static_cast<TriplicitySystem>(99);
        failures += expect_error(
            "classical invalid triplicity system",
            qizheng::western::classical_dignities(
                baseline, bad_triplicity));
        DignityOptions bad_terms;
        bad_terms.term_system =
            static_cast<TermSystem>(99);
        failures += expect_error(
            "classical invalid term system",
            qizheng::western::classical_dignities(
                baseline, bad_terms));
        auto missing_body = baseline;
        missing_body.bodies[0].body = Body::Earth;
        failures += expect_error(
            "classical missing body",
            qizheng::western::classical_dignities(
                missing_body));
        auto non_finite_longitude = baseline;
        non_finite_longitude.bodies[2]
            .ecliptic.longitude_deg = std::nan("");
        failures += expect_error(
            "classical non-finite longitude",
            qizheng::western::classical_dignities(
                non_finite_longitude));
        auto non_finite_sun_latitude = baseline;
        non_finite_sun_latitude.bodies[0]
            .ecliptic.latitude_deg = std::nan("");
        failures += expect_error(
            "classical non-finite sun latitude",
            qizheng::western::classical_dignities(
                non_finite_sun_latitude));
        auto non_finite_gast = baseline;
        non_finite_gast.orientation.gast_deg =
            std::nan("");
        failures += expect_error(
            "classical non-finite gast",
            qizheng::western::classical_dignities(
                non_finite_gast));
        auto invalid_obliquity = baseline;
        invalid_obliquity.orientation
            .true_obliquity_deg = 0.0;
        failures += expect_error(
            "classical invalid obliquity",
            qizheng::western::classical_dignities(
                invalid_obliquity));
        auto non_finite_obliquity = baseline;
        non_finite_obliquity.orientation
            .true_obliquity_deg = std::nan("");
        failures += expect_error(
            "classical non-finite obliquity",
            qizheng::western::classical_dignities(
                non_finite_obliquity));
        auto invalid_latitude = baseline;
        invalid_latitude.request.location.latitude_deg =
            90.0;
        failures += expect_error(
            "classical invalid latitude",
            qizheng::western::classical_dignities(
                invalid_latitude));
        auto non_finite_location = baseline;
        non_finite_location.request.location
            .longitude_deg = std::nan("");
        failures += expect_error(
            "classical non-finite location",
            qizheng::western::classical_dignities(
                non_finite_location));
    }

    {
        using qizheng::Body;
        using qizheng::western::AspectKind;
        using qizheng::western::ClassicalRuler;
        using qizheng::western::DignityOptions;
        using qizheng::western::MutualReception;
        using qizheng::western::Reception;
        using qizheng::western::ReceptionDignity;
        using qizheng::western::ReceptionOptions;
        using qizheng::western::ReceptionSet;
        using qizheng::western::TermSystem;
        using qizheng::western::TriplicitySystem;

        constexpr std::array<Body, 10> kReceptionBodies = {
            Body::Sun,     Body::Moon,   Body::Mercury,
            Body::Venus,   Body::Mars,   Body::Jupiter,
            Body::Saturn,  Body::Uranus, Body::Neptune,
            Body::Pluto,
        };
        constexpr std::array<double, 7>
            kBaseLongitudes = {
                0.0, 90.0, 0.0, 30.0, 60.0, 90.0, 120.0,
            };
        const qizheng::western::ChartRequest
            reception_request{
                2451545.0, 2451545.0, 2451545.0,
                qizheng::GeoLocation{0.0, 0.0}};
        const auto make_reception_chart =
            [&](const std::array<double, 7>& longitudes,
                double gast_deg) {
        qizheng::western::Chart chart{
            reception_request,
            qizheng::EarthOrientation{
                0.0, gast_deg, 23.4392911},
            qizheng::western::Angles{},
            qizheng::western::HouseCusps{}, {}, {}};
        for (std::size_t index = 0;
             index < kReceptionBodies.size(); ++index) {
            chart.bodies[index].body =
                kReceptionBodies[index];
        }
        for (std::size_t index = 0;
             index < longitudes.size(); ++index) {
            chart.bodies[index].ecliptic.longitude_deg =
                longitudes[index];
            chart.bodies[index].ecliptic.latitude_deg =
                0.0;
        }
        return chart;
    };
        const auto base_chart =
            make_reception_chart(kBaseLongitudes, 0.0);
        const auto shifted_chart =
            [&](std::size_t index, double longitude) {
        auto chart = base_chart;
        chart.bodies[index].ecliptic.longitude_deg =
            longitude;
        return chart;
    };
        const auto has_dignity_name =
            [](ReceptionDignity dignity,
               std::string_view expected) {
        return qizheng::western::
                   reception_dignity_name(dignity) ==
               expected;
    };
        const std::array<std::pair<ReceptionDignity,
                                   std::string_view>,
                         5>
            kDignityNames = {{
                {ReceptionDignity::Domicile, "庙"},
                {ReceptionDignity::Exaltation, "旺"},
                {ReceptionDignity::Triplicity, "三分"},
                {ReceptionDignity::Term, "界"},
                {ReceptionDignity::Face, "十度"},
            }};
        for (const auto& [dignity, name] :
             kDignityNames) {
            if (!has_dignity_name(dignity, name)) {
                std::fprintf(
                    stderr,
                    "reception dignity name %s mismatch\n",
                    std::string(name).c_str());
                ++failures;
            }
        }
        if (!qizheng::western::reception_dignity_name(
                 static_cast<ReceptionDignity>(99))
                 .empty()) {
            std::puts(
                "reception unknown dignity name not empty");
            ++failures;
        }

        struct ExpectedReception {
            ClassicalRuler receiver;
            ClassicalRuler received;
            ReceptionDignity dignity;
            std::optional<AspectKind> aspect;
        };
        constexpr std::array<ExpectedReception, 25>
            kExpectedReceptions = {{
                {ClassicalRuler::Sun,
                 ClassicalRuler::Mercury,
                 ReceptionDignity::Exaltation,
                 AspectKind::Conjunction},
                {ClassicalRuler::Sun,
                 ClassicalRuler::Mercury,
                 ReceptionDignity::Triplicity,
                 AspectKind::Conjunction},
                {ClassicalRuler::Sun,
                 ClassicalRuler::Saturn,
                 ReceptionDignity::Domicile,
                 AspectKind::Trine},
                {ClassicalRuler::Sun,
                 ClassicalRuler::Saturn,
                 ReceptionDignity::Triplicity,
                 AspectKind::Trine},
                {ClassicalRuler::Moon,
                 ClassicalRuler::Venus,
                 ReceptionDignity::Exaltation,
                 AspectKind::Sextile},
                {ClassicalRuler::Moon,
                 ClassicalRuler::Jupiter,
                 ReceptionDignity::Domicile,
                 AspectKind::Conjunction},
                {ClassicalRuler::Mercury,
                 ClassicalRuler::Venus,
                 ReceptionDignity::Face,
                 std::nullopt},
                {ClassicalRuler::Mercury,
                 ClassicalRuler::Mars,
                 ReceptionDignity::Domicile,
                 AspectKind::Sextile},
                {ClassicalRuler::Mercury,
                 ClassicalRuler::Mars,
                 ReceptionDignity::Term,
                 AspectKind::Sextile},
                {ClassicalRuler::Venus,
                 ClassicalRuler::Moon,
                 ReceptionDignity::Triplicity,
                 AspectKind::Sextile},
                {ClassicalRuler::Venus,
                 ClassicalRuler::Moon,
                 ReceptionDignity::Face,
                 AspectKind::Sextile},
                {ClassicalRuler::Venus,
                 ClassicalRuler::Jupiter,
                 ReceptionDignity::Triplicity,
                 AspectKind::Sextile},
                {ClassicalRuler::Venus,
                 ClassicalRuler::Jupiter,
                 ReceptionDignity::Face,
                 AspectKind::Sextile},
                {ClassicalRuler::Mars,
                 ClassicalRuler::Sun,
                 ReceptionDignity::Domicile,
                 AspectKind::Sextile},
                {ClassicalRuler::Mars,
                 ClassicalRuler::Sun,
                 ReceptionDignity::Face,
                 AspectKind::Sextile},
                {ClassicalRuler::Mars,
                 ClassicalRuler::Moon,
                 ReceptionDignity::Term,
                 std::nullopt},
                {ClassicalRuler::Mars,
                 ClassicalRuler::Mercury,
                 ReceptionDignity::Domicile,
                 AspectKind::Sextile},
                {ClassicalRuler::Mars,
                 ClassicalRuler::Mercury,
                 ReceptionDignity::Face,
                 AspectKind::Sextile},
                {ClassicalRuler::Mars,
                 ClassicalRuler::Jupiter,
                 ReceptionDignity::Term,
                 std::nullopt},
                {ClassicalRuler::Jupiter,
                 ClassicalRuler::Sun,
                 ReceptionDignity::Term,
                 AspectKind::Square},
                {ClassicalRuler::Jupiter,
                 ClassicalRuler::Moon,
                 ReceptionDignity::Exaltation,
                 AspectKind::Conjunction},
                {ClassicalRuler::Jupiter,
                 ClassicalRuler::Mercury,
                 ReceptionDignity::Term,
                 AspectKind::Square},
                {ClassicalRuler::Jupiter,
                 ClassicalRuler::Mars,
                 ReceptionDignity::Face,
                 std::nullopt},
                {ClassicalRuler::Jupiter,
                 ClassicalRuler::Saturn,
                 ReceptionDignity::Term,
                 std::nullopt},
                {ClassicalRuler::Saturn,
                 ClassicalRuler::Mars,
                 ReceptionDignity::Triplicity,
                 AspectKind::Sextile},
            }};
        constexpr std::array<MutualReception, 4>
            kExpectedMutual = {{
                {ClassicalRuler::Moon,
                 ClassicalRuler::Venus},
                {ClassicalRuler::Moon,
                 ClassicalRuler::Jupiter},
                {ClassicalRuler::Mercury,
                 ClassicalRuler::Mars},
                {ClassicalRuler::Mars,
                 ClassicalRuler::Jupiter},
            }};
        const auto has_reception =
            [](const ReceptionSet& set,
               ClassicalRuler receiver,
               ClassicalRuler received,
               ReceptionDignity dignity) {
        return std::any_of(
            set.receptions.begin(),
            set.receptions.end(),
            [&](const Reception& reception) {
                return reception.receiver == receiver &&
                       reception.received == received &&
                       reception.dignity == dignity;
            });
    };
        const auto has_mutual =
            [](const ReceptionSet& set,
               ClassicalRuler first,
               ClassicalRuler second) {
        return std::any_of(
            set.mutual_receptions.begin(),
            set.mutual_receptions.end(),
            [&](const MutualReception& mutual) {
                return mutual.first == first &&
                       mutual.second == second;
            });
    };
        const auto ordering_ok =
            [](const ReceptionSet& set) {
        for (std::size_t index = 1;
             index < set.receptions.size(); ++index) {
            const auto& previous =
                set.receptions[index - 1];
            const auto& current =
                set.receptions[index];
            const std::array<std::size_t, 3>
                previous_key{
                    static_cast<std::size_t>(
                        previous.receiver),
                    static_cast<std::size_t>(
                        previous.received),
                    static_cast<std::size_t>(
                        previous.dignity),
                };
            const std::array<std::size_t, 3>
                current_key{
                    static_cast<std::size_t>(
                        current.receiver),
                    static_cast<std::size_t>(
                        current.received),
                    static_cast<std::size_t>(
                        current.dignity),
                };
            if (previous_key > current_key) {
                return false;
            }
        }
        for (std::size_t index = 1;
             index < set.mutual_receptions.size();
             ++index) {
            const auto& previous =
                set.mutual_receptions[index - 1];
            const auto& current =
                set.mutual_receptions[index];
            const std::array<std::size_t, 2>
                previous_key{
                    static_cast<std::size_t>(
                        previous.first),
                    static_cast<std::size_t>(
                        previous.second),
                };
            const std::array<std::size_t, 2>
                current_key{
                    static_cast<std::size_t>(
                        current.first),
                    static_cast<std::size_t>(
                        current.second),
                };
            if (previous_key > current_key ||
                static_cast<std::size_t>(
                    current.first) >=
                    static_cast<std::size_t>(
                        current.second)) {
                return false;
            }
        }
        return true;
    };

        const auto day =
            qizheng::western::receptions(base_chart);
        if (!day) {
            std::fprintf(
                stderr, "receptions: %s\n",
                day.error().c_str());
            ++failures;
        } else if (
            !day->day_chart ||
            day->require_aspect ||
            day->dignity_options.triplicity_system !=
                TriplicitySystem::Dorothean ||
            day->dignity_options.term_system !=
                TermSystem::Egyptian ||
            day->dignity_options
                .count_participating_triplicity ||
            !near_abs(day->aspect_orbs.conjunction_deg,
                      8.0, 0.0) ||
            !near_abs(day->aspect_orbs.sextile_deg,
                      6.0, 0.0) ||
            day->aspect_orbs.quintile_deg ||
            day->receptions.size() !=
                kExpectedReceptions.size() ||
            day->mutual_receptions.size() !=
                kExpectedMutual.size() ||
            !ordering_ok(*day)) {
            std::puts(
                "reception base metadata/count mismatch");
            ++failures;
        } else {
            for (std::size_t index = 0;
                 index < kExpectedReceptions.size();
                 ++index) {
                const auto& actual =
                    day->receptions[index];
                const auto& expected =
                    kExpectedReceptions[index];
                if (actual.receiver !=
                        expected.receiver ||
                    actual.received !=
                        expected.received ||
                    actual.dignity !=
                        expected.dignity ||
                    actual.aspect !=
                        expected.aspect) {
                    std::fprintf(
                        stderr,
                        "reception base row %zu mismatch\n",
                        index);
                    ++failures;
                }
            }
            for (std::size_t index = 0;
                 index < kExpectedMutual.size();
                 ++index) {
                if (day->mutual_receptions[index]
                        .first !=
                        kExpectedMutual[index].first ||
                    day->mutual_receptions[index]
                        .second !=
                        kExpectedMutual[index].second) {
                    std::fprintf(
                        stderr,
                        "reception mutual row %zu mismatch\n",
                        index);
                    ++failures;
                }
            }
            if (day->receptions.front().receiver !=
                    ClassicalRuler::Sun ||
                day->receptions.back().receiver !=
                    ClassicalRuler::Saturn) {
                std::puts(
                    "reception base endpoint mismatch");
                ++failures;
            }
        }

        const auto find_reception =
            [](const ReceptionSet& set,
               ClassicalRuler receiver,
               ClassicalRuler received,
               ReceptionDignity dignity)
                -> const Reception* {
        for (const auto& reception : set.receptions) {
            if (reception.receiver == receiver &&
                reception.received == received &&
                reception.dignity == dignity) {
                return &reception;
            }
        }
        return nullptr;
    };
        if (day) {
            if (!has_reception(
                    *day, ClassicalRuler::Sun,
                    ClassicalRuler::Mercury,
                    ReceptionDignity::Triplicity) ||
                !has_reception(
                    *day, ClassicalRuler::Saturn,
                    ClassicalRuler::Mars,
                    ReceptionDignity::Triplicity) ||
                has_reception(
                    *day, ClassicalRuler::Mercury,
                    ClassicalRuler::Mars,
                    ReceptionDignity::Triplicity) ||
                has_reception(
                    *day, ClassicalRuler::Jupiter,
                    ClassicalRuler::Mercury,
                    ReceptionDignity::Triplicity)) {
                std::puts(
                    "reception day triplicity mismatch");
                ++failures;
            }
        }

        const auto night = qizheng::western::receptions(
            make_reception_chart(kBaseLongitudes, 180.0));
        if (!night) {
            std::fprintf(
                stderr, "night receptions: %s\n",
                night.error().c_str());
            ++failures;
        } else if (
            night->day_chart ||
            night->receptions.size() != 27 ||
            !ordering_ok(*night)) {
            std::puts(
                "reception night count/sect mismatch");
            ++failures;
        } else if (
            has_reception(
                *night, ClassicalRuler::Sun,
                ClassicalRuler::Mercury,
                ReceptionDignity::Triplicity) ||
            !has_reception(
                *night, ClassicalRuler::Jupiter,
                ClassicalRuler::Mercury,
                ReceptionDignity::Triplicity) ||
            !has_reception(
                *night, ClassicalRuler::Mercury,
                ClassicalRuler::Mars,
                ReceptionDignity::Triplicity) ||
            !has_reception(
                *night, ClassicalRuler::Mars,
                ClassicalRuler::Moon,
                ReceptionDignity::Triplicity) ||
            has_reception(
                *night, ClassicalRuler::Saturn,
                ClassicalRuler::Mars,
                ReceptionDignity::Triplicity)) {
            std::puts(
                "reception night triplicity mismatch");
            ++failures;
        }

        ReceptionOptions participating;
        participating.dignities
            .count_participating_triplicity = true;
        const auto with_participating =
            qizheng::western::receptions(
                base_chart, participating);
        if (!with_participating) {
            std::fprintf(
                stderr, "participating receptions: %s\n",
                with_participating.error().c_str());
            ++failures;
        } else if (
            with_participating->receptions.size() != 30 ||
            with_participating->mutual_receptions
                    .size() != 5 ||
            !with_participating->dignity_options
                 .count_participating_triplicity ||
            !ordering_ok(*with_participating) ||
            !has_reception(
                *with_participating,
                ClassicalRuler::Moon,
                ClassicalRuler::Jupiter,
                ReceptionDignity::Triplicity) ||
            !has_mutual(
                *with_participating,
                ClassicalRuler::Sun,
                ClassicalRuler::Saturn)) {
            std::puts(
                "reception participating mismatch");
            ++failures;
        }

        ReceptionOptions required;
        required.require_aspect = true;
        const auto with_aspect =
            qizheng::western::receptions(
                base_chart, required);
        if (!with_aspect) {
            std::fprintf(
                stderr, "aspect receptions: %s\n",
                with_aspect.error().c_str());
            ++failures;
        } else if (
            with_aspect->receptions.size() != 20 ||
            with_aspect->mutual_receptions.size() != 3 ||
            !with_aspect->require_aspect ||
            !ordering_ok(*with_aspect) ||
            std::any_of(
                with_aspect->receptions.begin(),
                with_aspect->receptions.end(),
                [](const Reception& reception) {
                    return !reception.aspect;
                }) ||
            has_reception(
                *with_aspect, ClassicalRuler::Mercury,
                ClassicalRuler::Venus,
                ReceptionDignity::Face) ||
            has_reception(
                *with_aspect, ClassicalRuler::Mars,
                ClassicalRuler::Moon,
                ReceptionDignity::Term) ||
            has_reception(
                *with_aspect, ClassicalRuler::Jupiter,
                ClassicalRuler::Mars,
                ReceptionDignity::Face) ||
            has_reception(
                *with_aspect, ClassicalRuler::Jupiter,
                ClassicalRuler::Saturn,
                ReceptionDignity::Term) ||
            has_reception(
                *with_aspect, ClassicalRuler::Mars,
                ClassicalRuler::Jupiter,
                ReceptionDignity::Term) ||
            !has_mutual(
                *with_aspect, ClassicalRuler::Moon,
                ClassicalRuler::Venus) ||
            !has_mutual(
                *with_aspect, ClassicalRuler::Moon,
                ClassicalRuler::Jupiter) ||
            !has_mutual(
                *with_aspect, ClassicalRuler::Mercury,
                ClassicalRuler::Mars) ||
            has_mutual(
                *with_aspect, ClassicalRuler::Mars,
                ClassicalRuler::Jupiter)) {
            std::puts(
                "reception aspect filter mismatch");
            ++failures;
        }

        const auto shifted_63 =
            shifted_chart(4, 63.0);
        ReceptionOptions required_default;
        required_default.require_aspect = true;
        const auto shifted_63_default =
            qizheng::western::receptions(
                shifted_63, required_default);
        if (!shifted_63_default) {
            std::fprintf(
                stderr, "shifted 63 receptions: %s\n",
                shifted_63_default.error().c_str());
            ++failures;
        } else {
            const auto* merc_mars =
                find_reception(
                    *shifted_63_default,
                    ClassicalRuler::Mercury,
                    ClassicalRuler::Mars,
                    ReceptionDignity::Domicile);
            if (merc_mars == nullptr ||
                merc_mars->aspect !=
                    AspectKind::Sextile ||
                !has_reception(
                    *shifted_63_default,
                    ClassicalRuler::Mars,
                    ClassicalRuler::Mercury,
                    ReceptionDignity::Domicile) ||
                !has_mutual(
                    *shifted_63_default,
                    ClassicalRuler::Mercury,
                    ClassicalRuler::Mars)) {
                std::puts(
                    "reception default sextile mismatch");
                ++failures;
            }
        }

        ReceptionOptions strict_sextile;
        strict_sextile.require_aspect = true;
        strict_sextile.aspect_orbs.sextile_deg = 2.0;
        const auto shifted_63_strict =
            qizheng::western::receptions(
                shifted_63, strict_sextile);
        if (!shifted_63_strict) {
            std::fprintf(
                stderr, "strict sextile receptions: %s\n",
                shifted_63_strict.error().c_str());
            ++failures;
        } else if (
            has_reception(
                *shifted_63_strict,
                ClassicalRuler::Mercury,
                ClassicalRuler::Mars,
                ReceptionDignity::Domicile) ||
            has_reception(
                *shifted_63_strict,
                ClassicalRuler::Mars,
                ClassicalRuler::Mercury,
                ReceptionDignity::Domicile) ||
            has_mutual(
                *shifted_63_strict,
                ClassicalRuler::Mercury,
                ClassicalRuler::Mars)) {
            std::puts(
                "reception custom sextile orb mismatch");
            ++failures;
        }

        const auto shifted_73 =
            shifted_chart(4, 73.0);
        const auto shifted_73_required =
            qizheng::western::receptions(
                shifted_73, required_default);
        if (!shifted_73_required) {
            std::fprintf(
                stderr, "shifted 73 receptions: %s\n",
                shifted_73_required.error().c_str());
            ++failures;
        } else if (
            find_reception(
                *shifted_73_required,
                ClassicalRuler::Mercury,
                ClassicalRuler::Mars,
                ReceptionDignity::Domicile) != nullptr ||
            has_mutual(
                *shifted_73_required,
                ClassicalRuler::Mercury,
                ClassicalRuler::Mars)) {
            std::puts(
                "reception unexpected major aspect");
            ++failures;
        }

        ReceptionOptions quintile;
        quintile.require_aspect = true;
        quintile.aspect_orbs.quintile_deg = 1.0;
        const auto shifted_73_quintile =
            qizheng::western::receptions(
                shifted_73, quintile);
        if (!shifted_73_quintile) {
            std::fprintf(
                stderr, "quintile receptions: %s\n",
                shifted_73_quintile.error().c_str());
            ++failures;
        } else {
            const auto* merc_mars =
                find_reception(
                    *shifted_73_quintile,
                    ClassicalRuler::Mercury,
                    ClassicalRuler::Mars,
                    ReceptionDignity::Domicile);
            if (merc_mars == nullptr ||
                merc_mars->aspect !=
                    AspectKind::Quintile ||
                !has_mutual(
                    *shifted_73_quintile,
                    ClassicalRuler::Mercury,
                    ClassicalRuler::Mars)) {
                std::puts(
                    "reception quintile mismatch");
                ++failures;
            }
        }

        auto outer_irrelevant = base_chart;
        for (std::size_t index = 7;
             index < outer_irrelevant.bodies.size();
             ++index) {
            outer_irrelevant.bodies[index].ecliptic
                .longitude_deg = std::nan("");
        }
        const auto without_outer =
            qizheng::western::receptions(
                outer_irrelevant);
        if (!without_outer ||
            without_outer->receptions.size() != 25) {
            std::puts(
                "reception should ignore outer planets");
            ++failures;
        }

        auto missing_body = base_chart;
        missing_body.bodies[6].body = Body::Pluto;
        failures += expect_error(
            "reception missing classical body",
            qizheng::western::receptions(
                missing_body));
        auto non_finite_longitude = base_chart;
        non_finite_longitude.bodies[0].ecliptic
            .longitude_deg = std::nan("");
        failures += expect_error(
            "reception non-finite longitude",
            qizheng::western::receptions(
                non_finite_longitude));
        auto non_finite_sun_latitude = base_chart;
        non_finite_sun_latitude.bodies[0].ecliptic
            .latitude_deg = std::nan("");
        failures += expect_error(
            "reception non-finite Sun latitude",
            qizheng::western::receptions(
                non_finite_sun_latitude));
        auto non_finite_gast = base_chart;
        non_finite_gast.orientation.gast_deg = std::nan("");
        failures += expect_error(
            "reception non-finite GAST",
            qizheng::western::receptions(
                non_finite_gast));
        auto non_finite_location = base_chart;
        non_finite_location.request.location
            .longitude_deg = std::nan("");
        failures += expect_error(
            "reception non-finite location",
            qizheng::western::receptions(
                non_finite_location));

        ReceptionOptions negative_orb;
        negative_orb.aspect_orbs.conjunction_deg = -1.0;
        failures += expect_error(
            "reception negative orb",
            qizheng::western::receptions(
                base_chart, negative_orb));
        ReceptionOptions non_finite_orb;
        non_finite_orb.aspect_orbs.quintile_deg =
            std::nan("");
        failures += expect_error(
            "reception non-finite orb",
            qizheng::western::receptions(
                base_chart, non_finite_orb));
        ReceptionOptions invalid_triplicity;
        invalid_triplicity.dignities.triplicity_system =
            static_cast<TriplicitySystem>(99);
        failures += expect_error(
            "reception invalid triplicity",
            qizheng::western::receptions(
                base_chart, invalid_triplicity));
        ReceptionOptions invalid_terms;
        invalid_terms.dignities.term_system =
            static_cast<TermSystem>(99);
        failures += expect_error(
            "reception invalid terms",
            qizheng::western::receptions(
                base_chart, invalid_terms));
    }

    {
        using qizheng::Body;
        using qizheng::western::AlmutenFigurisSet;
        using qizheng::western::AlmutenPlace;
        using qizheng::western::AlmutenPlaceKind;
        using qizheng::western::ClassicalRuler;
        using qizheng::western::DignityOptions;
        using qizheng::western::DignityScoreSet;
        using qizheng::western::PrenatalSyzygy;
        using qizheng::western::SyzygyKind;
        using qizheng::western::TermSystem;
        using qizheng::western::TriplicitySystem;
        using qizheng::western::ZodiacSign;

        constexpr std::array<Body, 10> kScoreBodies = {
            Body::Sun,     Body::Moon,   Body::Mercury,
            Body::Venus,   Body::Mars,   Body::Jupiter,
            Body::Saturn,  Body::Uranus, Body::Neptune,
            Body::Pluto,
        };
        constexpr std::array<ClassicalRuler, 7> kRulers = {
            ClassicalRuler::Sun,     ClassicalRuler::Moon,
            ClassicalRuler::Mercury, ClassicalRuler::Venus,
            ClassicalRuler::Mars,    ClassicalRuler::Jupiter,
            ClassicalRuler::Saturn,
        };

        StubProvider provider;
        constexpr double kBase = kStubBaseJd;
        constexpr double kNewMoonDt = -151.0 / 12.25;
        constexpr double kFullMoonDt = 29.0 / 12.25;
        constexpr double kNewMoonLon =
            193.0 + 13.2 * kNewMoonDt;
        constexpr double kFullSunLon =
            42.0 + 0.95 * kFullMoonDt;
        constexpr double kFullMoonLon =
            193.0 + 13.2 * kFullMoonDt;
        const auto check_syzygy =
            [&](const char* label,
                const PrenatalSyzygy& syzygy,
                SyzygyKind kind, double jd,
                double sun_longitude,
                double moon_longitude) {
        if (syzygy.kind != kind ||
            !near_abs(syzygy.jd_tdb, jd, 1e-6) ||
            !near_angle(
                syzygy.sun_longitude_deg,
                sun_longitude, 1e-6) ||
            !near_angle(
                syzygy.moon_longitude_deg,
                moon_longitude, 1e-6)) {
            std::fprintf(
                stderr, "%s syzygy mismatch\n", label);
            ++failures;
        }
    };
        const auto new_moon =
            qizheng::western::prenatal_syzygy(
                provider, kBase);
        if (!new_moon) {
            std::fprintf(
                stderr, "new moon syzygy: %s\n",
                new_moon.error().c_str());
            ++failures;
        } else {
            check_syzygy(
                "new moon", *new_moon,
                SyzygyKind::NewMoon,
                kBase + kNewMoonDt,
                kNewMoonLon, kNewMoonLon);
        }
        const auto full_moon =
            qizheng::western::prenatal_syzygy(
                provider, kBase + 3.0);
        if (!full_moon) {
            std::fprintf(
                stderr, "full moon syzygy: %s\n",
                full_moon.error().c_str());
            ++failures;
        } else {
            check_syzygy(
                "full moon", *full_moon,
                SyzygyKind::FullMoon,
                kBase + kFullMoonDt,
                kFullSunLon, kFullMoonLon);
        }
        const auto exact_full_moon =
            qizheng::western::prenatal_syzygy(
                provider, kBase + kFullMoonDt);
        if (!exact_full_moon) {
            std::fprintf(
                stderr, "exact full moon syzygy: %s\n",
                exact_full_moon.error().c_str());
            ++failures;
        } else {
            check_syzygy(
                "exact full moon", *exact_full_moon,
                SyzygyKind::FullMoon,
                kBase + kFullMoonDt,
                kFullSunLon, kFullMoonLon);
        }
        StubProvider no_syzygy = provider;
        no_syzygy.speeds[0] = 0.0;
        no_syzygy.speeds[1] = 0.0;
        failures += expect_error(
            "prenatal syzygy none",
            qizheng::western::prenatal_syzygy(
                no_syzygy, kBase));
        StubProvider slow_syzygy = provider;
        slow_syzygy.speeds[0] = 0.0;
        slow_syzygy.speeds[1] = 0.01;
        failures += expect_error(
            "prenatal syzygy slow",
            qizheng::western::prenatal_syzygy(
                slow_syzygy, kBase));
        StubProvider failing_syzygy = provider;
        failing_syzygy.fail_sun = true;
        failures += expect_error(
            "prenatal syzygy provider",
            qizheng::western::prenatal_syzygy(
                failing_syzygy, kBase));
        failures += expect_error(
            "prenatal syzygy non-finite jd",
            qizheng::western::prenatal_syzygy(
                provider, std::nan("")));

        const qizheng::western::ChartRequest
            score_request{
                2451545.0, 2451545.0, 2451545.0,
                qizheng::GeoLocation{0.0, 0.0}};
        const auto make_score_chart =
            [&](const std::array<double, 7>& longitudes,
                double gast_deg) {
        qizheng::western::Chart chart{
            score_request,
            qizheng::EarthOrientation{
                0.0, gast_deg, 23.4392911},
            qizheng::western::Angles{},
            qizheng::western::HouseCusps{}, {}, {}};
        for (std::size_t index = 0;
             index < kScoreBodies.size(); ++index) {
            chart.bodies[index].body =
                kScoreBodies[index];
        }
        for (std::size_t index = 0;
             index < longitudes.size(); ++index) {
            chart.bodies[index].ecliptic
                .longitude_deg = longitudes[index];
            chart.bodies[index].ecliptic
                .latitude_deg = 0.0;
        }
        return chart;
    };
        const auto check_scores =
            [&](const char* label,
                const DignityScoreSet& set,
                const std::array<int, 7>& expected,
                const std::array<bool, 7>& peregrine) {
        for (std::size_t index = 0;
             index < expected.size(); ++index) {
            if (set.bodies[index].ruler !=
                    kRulers[index] ||
                set.bodies[index].score !=
                    expected[index] ||
                set.bodies[index].peregrine !=
                    peregrine[index]) {
                std::fprintf(
                    stderr,
                    "%s dignity score row %zu "
                    "mismatch\n",
                    label, index);
                ++failures;
            }
        }
    };
        const std::array<double, 7> kAries{};
        const std::array<int, 7> kAriesDayScores = {
            7, -5, -5, -5, 6, 2, -4,
        };
        const std::array<int, 7> kAriesNightScores = {
            4, -5, -5, -5, 6, 5, -4,
        };
        const std::array<int, 7>
            kAriesParticipatingScores = {
                7, -5, -5, -5, 6, 2, -1,
            };
        const std::array<bool, 7> kAriesPeregrine = {
            false, true, true, false, false, false, false,
        };
        const auto day_scores =
            qizheng::western::dignity_scores(
                make_score_chart(kAries, 0.0));
        if (!day_scores) {
            std::fprintf(
                stderr, "day dignity scores: %s\n",
                day_scores.error().c_str());
            ++failures;
        } else if (
            !day_scores->day_chart ||
            day_scores->options.triplicity_system !=
                TriplicitySystem::Dorothean ||
            day_scores->options.term_system !=
                TermSystem::Egyptian ||
            day_scores->options
                .count_participating_triplicity) {
            std::puts(
                "day dignity score options mismatch");
            ++failures;
        } else {
            check_scores(
                "day", *day_scores,
                kAriesDayScores, kAriesPeregrine);
        }
        const auto night_scores =
            qizheng::western::dignity_scores(
                make_score_chart(kAries, 180.0));
        if (!night_scores) {
            std::fprintf(
                stderr, "night dignity scores: %s\n",
                night_scores.error().c_str());
            ++failures;
        } else if (night_scores->day_chart) {
            std::puts(
                "night dignity score sect mismatch");
            ++failures;
        } else {
            check_scores(
                "night", *night_scores,
                kAriesNightScores, kAriesPeregrine);
        }
        DignityOptions participating;
        participating.count_participating_triplicity = true;
        const auto participating_scores =
            qizheng::western::dignity_scores(
                make_score_chart(kAries, 0.0),
                participating);
        if (!participating_scores) {
            std::fprintf(
                stderr,
                "participating dignity scores: %s\n",
                participating_scores.error().c_str());
            ++failures;
        } else if (
            !participating_scores->options
                 .count_participating_triplicity) {
            std::puts(
                "participating score option mismatch");
            ++failures;
        } else {
            check_scores(
                "participating",
                *participating_scores,
                kAriesParticipatingScores,
                kAriesPeregrine);
        }
        auto mixed_longitudes = kAries;
        mixed_longitudes[2] = 265.0;
        const auto detriment_scores =
            qizheng::western::dignity_scores(
                make_score_chart(
                    mixed_longitudes, 0.0));
        if (!detriment_scores ||
            detriment_scores->bodies[2].score != -5 ||
            detriment_scores->bodies[2].peregrine) {
            std::puts(
                "detriment dignity score mismatch");
            ++failures;
        }
        DignityOptions invalid_dignity;
        invalid_dignity.triplicity_system =
            static_cast<TriplicitySystem>(99);
        failures += expect_error(
            "dignity scores invalid triplicity",
            qizheng::western::dignity_scores(
                make_score_chart(kAries, 0.0),
                invalid_dignity));
        auto missing_score_body =
            make_score_chart(kAries, 0.0);
        missing_score_body.bodies[6].body = Body::Pluto;
        failures += expect_error(
            "dignity scores missing body",
            qizheng::western::dignity_scores(
                missing_score_body));
        auto non_finite_score_longitude =
            make_score_chart(kAries, 0.0);
        non_finite_score_longitude.bodies[0]
            .ecliptic.longitude_deg = std::nan("");
        failures += expect_error(
            "dignity scores non-finite longitude",
            qizheng::western::dignity_scores(
                non_finite_score_longitude));

        const qizheng::western::ChartRequest
            almuten_request{
                kBase + 3.0, 0.0, 0.0,
                qizheng::GeoLocation{0.0, 0.0}};
        const auto make_almuten_chart =
            [&](double gast_deg) {
        qizheng::western::Chart chart{
            almuten_request,
            qizheng::EarthOrientation{
                0.0, gast_deg, 23.4392911},
            qizheng::western::Angles{},
            qizheng::western::HouseCusps{}, {}, {}};
        for (std::size_t index = 0;
             index < kScoreBodies.size(); ++index) {
            chart.bodies[index].body =
                kScoreBodies[index];
        }
        for (std::size_t index = 0;
             index < 7; ++index) {
            chart.bodies[index].ecliptic
                .latitude_deg = 0.0;
        }
        chart.bodies[0].ecliptic.longitude_deg = 0.0;
        chart.bodies[1].ecliptic.longitude_deg = 90.0;
        chart.angles.ascendant_deg = 100.0;
        return chart;
    };
        const qizheng::western::Chart almuten_chart =
            make_almuten_chart(0.0);
        const auto fortune =
            qizheng::western::part_of_fortune(
                almuten_chart);
        if (!fortune ||
            !near_angle(*fortune, 190.0, 1e-9)) {
            std::puts(
                "almuten fortune mismatch");
            ++failures;
        }
        const auto check_place =
            [&](const char* label,
                const AlmutenPlace& place,
                AlmutenPlaceKind kind,
                double longitude, ZodiacSign sign,
                double degree_in_sign,
                const std::array<int, 7>& expected,
                const std::vector<ClassicalRuler>&
                    expected_almutens) {
        if (place.kind != kind ||
            !near_abs(place.longitude_deg,
                      longitude, 1e-6) ||
            place.zodiac.sign != sign ||
            !near_abs(place.zodiac.degree_in_sign,
                      degree_in_sign, 1e-6) ||
            place.scores != expected ||
            place.almutens !=
                expected_almutens) {
            std::fprintf(
                stderr, "%s almuten place mismatch\n",
                label);
            ++failures;
        }
    };
        const auto day_almuten =
            qizheng::western::almuten_figuris(
                provider, almuten_chart);
        if (!day_almuten) {
            std::fprintf(
                stderr, "day almuten: %s\n",
                day_almuten.error().c_str());
            ++failures;
        } else {
            const AlmutenFigurisSet& set = *day_almuten;
            if (!set.day_chart ||
                set.options.triplicity_system !=
                    TriplicitySystem::Dorothean ||
                set.options.term_system !=
                    TermSystem::Egyptian ||
                set.options
                    .count_participating_triplicity ||
                set.syzygy.kind !=
                    SyzygyKind::FullMoon ||
                !near_abs(
                    set.syzygy.jd_tdb,
                    kBase + kFullMoonDt, 1e-6) ||
                !near_angle(
                    set.syzygy.sun_longitude_deg,
                    kFullSunLon, 1e-6) ||
                !near_angle(
                    set.syzygy.moon_longitude_deg,
                    kFullMoonLon, 1e-6)) {
                std::puts(
                    "almuten metadata mismatch");
                ++failures;
            }
            check_place(
                "sun", set.places[0],
                AlmutenPlaceKind::Sun, 0.0,
                ZodiacSign::Aries, 0.0,
                std::array<int, 7>{
                    7, -5, -5, -5, 6, 2, -4},
                std::vector<ClassicalRuler>{
                    ClassicalRuler::Sun});
            check_place(
                "moon", set.places[1],
                AlmutenPlaceKind::Moon, 90.0,
                ZodiacSign::Cancer, 0.0,
                std::array<int, 7>{
                    -5, 5, -5, 4, -2, 4, -5},
                std::vector<ClassicalRuler>{
                    ClassicalRuler::Moon});
            check_place(
                "ascendant", set.places[2],
                AlmutenPlaceKind::Ascendant, 100.0,
                ZodiacSign::Cancer, 10.0,
                std::array<int, 7>{
                    -5, 5, 1, 5, -4, 4, -5},
                std::vector<ClassicalRuler>{
                    ClassicalRuler::Moon,
                    ClassicalRuler::Venus});
            check_place(
                "fortune", set.places[3],
                AlmutenPlaceKind::Fortune, 190.0,
                ZodiacSign::Libra, 10.0,
                std::array<int, 7>{
                    -4, -5, 2, 5, -5, -5, 8},
                std::vector<ClassicalRuler>{
                    ClassicalRuler::Saturn});
            check_place(
                "syzygy", set.places[4],
                AlmutenPlaceKind::Syzygy,
                kFullMoonLon, ZodiacSign::Scorpio,
                14.24897959183673,
                std::array<int, 7>{
                    1, -4, 2, -2, 5, -5, -5},
                std::vector<ClassicalRuler>{
                    ClassicalRuler::Mars});
            const std::array<int, 7> kTotals = {
                -6, -4, -5, 7, 0, 0, -11,
            };
            if (set.totals != kTotals ||
                set.almutens !=
                    std::vector<ClassicalRuler>{
                        ClassicalRuler::Venus}) {
                std::puts(
                    "almuten totals mismatch");
                ++failures;
            }
        }

        const auto night_almuten =
            qizheng::western::almuten_figuris(
                provider, make_almuten_chart(180.0));
        if (!night_almuten ||
            night_almuten->day_chart ||
            !near_abs(
                night_almuten->places[3]
                    .longitude_deg,
                10.0, 1e-9)) {
            std::puts(
                "night almuten fortune mismatch");
            ++failures;
        }

        auto no_house_almuten =
            make_almuten_chart(0.0);
        no_house_almuten.houses
            .cusp_longitudes_deg.fill(std::nan(""));
        const auto house_free_almuten =
            qizheng::western::almuten_figuris(
                provider, no_house_almuten);
        if (!house_free_almuten ||
            house_free_almuten->totals !=
                std::array<int, 7>{
                    -6, -4, -5, 7, 0, 0, -11}) {
            std::puts(
                "almuten should not require houses");
            ++failures;
        }
        auto bad_almuten_jd = almuten_chart;
        bad_almuten_jd.request.jd_tdb =
            std::nan("");
        failures += expect_error(
            "almuten non-finite jd",
            qizheng::western::almuten_figuris(
                provider, bad_almuten_jd));
        StubProvider failing_almuten_provider;
        failing_almuten_provider.fail_sun = true;
        failures += expect_error(
            "almuten provider failure",
            qizheng::western::almuten_figuris(
                failing_almuten_provider,
                almuten_chart));
        auto missing_almuten_moon =
            almuten_chart;
        missing_almuten_moon.bodies[1].body =
            Body::Pluto;
        failures += expect_error(
            "almuten missing Moon",
            qizheng::western::almuten_figuris(
                provider, missing_almuten_moon));
        auto non_finite_almuten_asc =
            almuten_chart;
        non_finite_almuten_asc.angles
            .ascendant_deg = std::nan("");
        failures += expect_error(
            "almuten non-finite ascendant",
            qizheng::western::almuten_figuris(
                provider, non_finite_almuten_asc));
        auto non_finite_almuten_sun_latitude =
            almuten_chart;
        non_finite_almuten_sun_latitude.bodies[0]
            .ecliptic.latitude_deg = std::nan("");
        failures += expect_error(
            "almuten non-finite Sun latitude",
            qizheng::western::almuten_figuris(
                provider,
                non_finite_almuten_sun_latitude));
        DignityOptions invalid_almuten_options;
        invalid_almuten_options.term_system =
            static_cast<TermSystem>(99);
        failures += expect_error(
            "almuten invalid terms",
            qizheng::western::almuten_figuris(
                provider, almuten_chart,
                invalid_almuten_options));
        StubProvider no_syzygy_almuten = provider;
        no_syzygy_almuten.speeds[0] = 0.0;
        no_syzygy_almuten.speeds[1] = 0.0;
        failures += expect_error(
            "almuten missing syzygy",
            qizheng::western::almuten_figuris(
                no_syzygy_almuten, almuten_chart));
    }

    {
        using qizheng::Body;
        using qizheng::western::AntiscionKind;
        using qizheng::western::ChartPoint;

        constexpr std::size_t kPointCount =
            qizheng::western::kChartPointCount;
        constexpr std::array<Body, 10> kPointBodies = {
            Body::Sun,     Body::Moon,   Body::Mercury,
            Body::Venus,   Body::Mars,   Body::Jupiter,
            Body::Saturn,  Body::Uranus, Body::Neptune,
            Body::Pluto,
        };
        constexpr std::array<double, 12> kEqualCusps = {
            0.0,  30.0, 60.0, 90.0, 120.0, 150.0,
            180.0, 210.0, 240.0, 270.0, 300.0, 330.0,
        };
        const std::array<double, kPointCount> kZeroLatitudes{};
        const qizheng::western::ChartRequest point_request{
            2451545.0, 2451545.0, 2451545.0,
            qizheng::GeoLocation{0.0, 0.0}};
        const auto make_point_chart =
            [&](const std::array<double, kPointCount>& longitudes,
                const std::array<double, kPointCount>& latitudes,
                const std::array<double, 12>& cusps) {
        qizheng::western::Chart chart{
            point_request,
            qizheng::EarthOrientation{
                0.0, 0.0, 23.4392911},
            qizheng::western::Angles{},
            qizheng::western::HouseCusps{}, {}, {}};
        for (std::size_t index = 0;
             index < kPointBodies.size(); ++index) {
            chart.bodies[index].body =
                kPointBodies[index];
            chart.bodies[index].ecliptic.longitude_deg =
                longitudes[index];
            chart.bodies[index].ecliptic.latitude_deg =
                latitudes[index];
        }
        chart.angles.ascendant_deg =
            longitudes[kPointCount - 2];
        chart.angles.midheaven_deg =
            longitudes[kPointCount - 1];
        chart.houses.cusp_longitudes_deg = cusps;
        return chart;
    };

        constexpr std::array<std::string_view, kPointCount>
            kPointNames = {
                "太阳", "月亮", "水星", "金星", "火星", "木星",
                "土星", "天王星", "海王星", "冥王星", "上升", "中天",
            };
        for (std::size_t index = 0;
             index < kPointNames.size(); ++index) {
            if (qizheng::western::chart_point_name(
                    static_cast<ChartPoint>(index)) !=
                kPointNames[index]) {
                std::fprintf(
                    stderr,
                    "chart point name %zu mismatch\n", index);
                ++failures;
            }
        }
        if (!qizheng::western::chart_point_name(
                 static_cast<ChartPoint>(99))
                 .empty()) {
            std::puts("unknown chart point name not empty");
            ++failures;
        }
        constexpr std::array<std::string_view, 2>
            kAntiscionKindNames = {"映点", "对映点"};
        for (std::size_t index = 0;
             index < kAntiscionKindNames.size(); ++index) {
            if (qizheng::western::antiscion_kind_name(
                    static_cast<AntiscionKind>(index)) !=
                kAntiscionKindNames[index]) {
                std::fprintf(
                    stderr,
                    "antiscion kind name %zu mismatch\n",
                    index);
                ++failures;
            }
        }
        if (!qizheng::western::antiscion_kind_name(
                 static_cast<AntiscionKind>(99))
                 .empty()) {
            std::puts("unknown antiscion kind name not empty");
            ++failures;
        }

        const auto check_antiscion =
            [&](double input, double expected_antiscion,
                double expected_contra) {
            const auto antiscion =
                qizheng::western::antiscion_longitude_deg(
                    input);
            const auto contra =
                qizheng::western::
                    contra_antiscion_longitude_deg(input);
            if (!antiscion || !contra ||
                !near_angle(*antiscion,
                            expected_antiscion, 1e-9) ||
                !near_angle(*contra, expected_contra,
                            1e-9)) {
                std::fprintf(
                    stderr,
                    "antiscion %.12f mismatch\n", input);
                ++failures;
                return;
            }
            const auto again =
                qizheng::western::antiscion_longitude_deg(
                    *antiscion);
            if (!again ||
                !near_angle(
                    *again, normalize_degrees(input),
                    1e-9) ||
                !near_angle(
                    normalize_degrees(*antiscion + 180.0),
                    *contra, 1e-9)) {
                std::fprintf(
                    stderr,
                    "antiscion involution %.12f mismatch\n",
                    input);
                ++failures;
            }
        };
        check_antiscion(0.0, 180.0, 0.0);
        check_antiscion(20.0, 160.0, 340.0);
        check_antiscion(100.0, 80.0, 260.0);
        check_antiscion(260.0, 280.0, 100.0);
        check_antiscion(350.0, 190.0, 10.0);
        check_antiscion(-10.0, 190.0, 10.0);
        check_antiscion(370.0, 170.0, 350.0);
        failures += expect_error(
            "antiscion non-finite longitude",
            qizheng::western::antiscion_longitude_deg(
                std::nan("")));
        failures += expect_error(
            "contra-antiscion non-finite longitude",
            qizheng::western::
                contra_antiscion_longitude_deg(
                    std::nan("")));

        const std::array<double, kPointCount>
            kPositionLongitudes = {
                0.0,   190.0, 10.0,  20.0, 30.0, 40.0,
                50.0,  180.0, 70.0,  350.0, 100.0, 15.0,
            };
        const auto position_chart = make_point_chart(
            kPositionLongitudes, kZeroLatitudes,
            kEqualCusps);
        const auto positions =
            qizheng::western::antiscion_positions(
                position_chart);
        if (!positions) {
            std::fprintf(
                stderr, "antiscion positions: %s\n",
                positions.error().c_str());
            ++failures;
        } else {
            const auto house_for_equal_cusps =
                [](double longitude) {
                return static_cast<std::uint8_t>(
                    std::floor(
                        normalize_degrees(longitude) /
                        30.0) +
                    1.0);
            };
            for (std::size_t index = 0;
                 index < kPointCount; ++index) {
                const auto& row =
                    positions->positions[index];
                const double source =
                    normalize_degrees(
                        kPositionLongitudes[index]);
                const double antiscion =
                    normalize_degrees(180.0 - source);
                const double contra =
                    normalize_degrees(360.0 - source);
                const auto source_zodiac =
                    qizheng::western::zodiac_position(
                        source);
                const auto antiscion_zodiac =
                    qizheng::western::zodiac_position(
                        antiscion);
                const auto contra_zodiac =
                    qizheng::western::zodiac_position(
                        contra);
                if (!source_zodiac ||
                    !antiscion_zodiac ||
                    !contra_zodiac ||
                    row.point !=
                        static_cast<ChartPoint>(index) ||
                    !near_angle(row.longitude_deg,
                                source, 1e-9) ||
                    row.zodiac.sign !=
                        source_zodiac->sign ||
                    !near_abs(
                        row.zodiac.degree_in_sign,
                        source_zodiac->degree_in_sign,
                        1e-9) ||
                    !near_angle(
                        row.antiscion_longitude_deg,
                        antiscion, 1e-9) ||
                    !near_angle(
                        row.contra_antiscion_longitude_deg,
                        contra, 1e-9) ||
                    row.antiscion_zodiac.sign !=
                        antiscion_zodiac->sign ||
                    !near_abs(
                        row.antiscion_zodiac
                            .degree_in_sign,
                        antiscion_zodiac
                            ->degree_in_sign,
                        1e-9) ||
                    row.contra_antiscion_zodiac.sign !=
                        contra_zodiac->sign ||
                    !near_abs(
                        row.contra_antiscion_zodiac
                            .degree_in_sign,
                        contra_zodiac
                            ->degree_in_sign,
                        1e-9) ||
                    row.antiscion_house !=
                        house_for_equal_cusps(antiscion) ||
                    row.contra_antiscion_house !=
                        house_for_equal_cusps(contra)) {
                    std::fprintf(
                        stderr,
                        "antiscion position %zu mismatch\n",
                        index);
                    ++failures;
                }
            }
            if (!near_angle(
                    positions->positions[10]
                        .antiscion_longitude_deg,
                    80.0, 1e-9) ||
                positions->positions[10]
                        .antiscion_house != 3 ||
                positions->positions[10]
                        .contra_antiscion_house != 9 ||
                positions->positions[11]
                        .antiscion_longitude_deg != 165.0 ||
                positions->positions[11]
                        .antiscion_house != 6 ||
                positions->positions[11]
                        .contra_antiscion_house != 12) {
                std::puts(
                    "antiscion angle positions mismatch");
                ++failures;
            }
        }
        const std::array<double, 12> zero_cusps{};
        failures += expect_error(
            "antiscion positions invalid house coverage",
            qizheng::western::antiscion_positions(
                make_point_chart(
                    kPositionLongitudes, kZeroLatitudes,
                    zero_cusps)));
        auto missing_antiscion_body = position_chart;
        missing_antiscion_body.bodies[0].body =
            Body::Earth;
        failures += expect_error(
            "antiscion positions missing body",
            qizheng::western::antiscion_positions(
                missing_antiscion_body));
        auto non_finite_antiscion_longitude =
            position_chart;
        non_finite_antiscion_longitude.bodies[2]
            .ecliptic.longitude_deg = std::nan("");
        failures += expect_error(
            "antiscion positions non-finite longitude",
            qizheng::western::antiscion_positions(
                non_finite_antiscion_longitude));
        auto non_finite_antiscion_angle =
            position_chart;
        non_finite_antiscion_angle.angles
            .midheaven_deg = std::nan("");
        failures += expect_error(
            "antiscion positions non-finite angle",
            qizheng::western::antiscion_positions(
                non_finite_antiscion_angle));
        auto non_finite_antiscion_cusps = kEqualCusps;
        non_finite_antiscion_cusps[4] = std::nan("");
        failures += expect_error(
            "antiscion positions non-finite cusp",
            qizheng::western::antiscion_positions(
                make_point_chart(
                    kPositionLongitudes, kZeroLatitudes,
                    non_finite_antiscion_cusps)));

        const std::array<double, kPointCount>
            kContactLongitudes = {
                0.0,  10.0,  20.0,  30.0,  40.0,  50.0,
                60.0, 70.0,  80.0,  100.0, 110.0, 120.0,
            };
        const auto contact_chart = make_point_chart(
            kContactLongitudes, kZeroLatitudes,
            zero_cusps);
        qizheng::western::AntiscionContactOptions
            exact_contact_options;
        exact_contact_options.orb_deg = 0.0;
        const auto exact_contacts =
            qizheng::western::antiscion_contacts(
                contact_chart, exact_contact_options);
        if (!exact_contacts) {
            std::fprintf(
                stderr, "antiscion contacts: %s\n",
                exact_contacts.error().c_str());
            ++failures;
        } else if (
            exact_contacts->contacts.size() != 3 ||
            !near_abs(exact_contacts->allowed_orb_deg,
                      0.0, 0.0)) {
            std::puts(
                "antiscion exact contact count mismatch");
            ++failures;
        } else {
            const auto& first =
                exact_contacts->contacts[0];
            const auto& second =
                exact_contacts->contacts[1];
            const auto& third =
                exact_contacts->contacts[2];
            if (first.first != ChartPoint::Saturn ||
                first.second != ChartPoint::Midheaven ||
                first.kind !=
                    AntiscionKind::Antiscion ||
                !near_angle(
                    first.reflected_longitude_deg,
                    120.0, 1e-9) ||
                !near_abs(first.orb_deg, 0.0,
                          1e-9) ||
                second.first != ChartPoint::Uranus ||
                second.second !=
                    ChartPoint::Ascendant ||
                second.kind !=
                    AntiscionKind::Antiscion ||
                !near_angle(
                    second.reflected_longitude_deg,
                    110.0, 1e-9) ||
                third.first != ChartPoint::Neptune ||
                third.second != ChartPoint::Pluto ||
                third.kind !=
                    AntiscionKind::Antiscion ||
                !near_angle(
                    third.reflected_longitude_deg,
                    100.0, 1e-9)) {
                std::puts(
                    "antiscion exact contacts mismatch");
                ++failures;
            }
        }
        const auto default_contacts =
            qizheng::western::antiscion_contacts(
                contact_chart);
        if (!default_contacts ||
            default_contacts->contacts.size() != 3 ||
            !near_abs(default_contacts->allowed_orb_deg,
                      1.0, 0.0)) {
            std::puts(
                "antiscion default contact options mismatch");
            ++failures;
        }
        auto shifted_contact_longitudes =
            kContactLongitudes;
        shifted_contact_longitudes[11] = 120.5;
        const auto shifted_contact_chart =
            make_point_chart(
                shifted_contact_longitudes,
                kZeroLatitudes, zero_cusps);
        qizheng::western::AntiscionContactOptions
            half_orb_options;
        half_orb_options.orb_deg = 0.5;
        const auto half_contacts =
            qizheng::western::antiscion_contacts(
                shifted_contact_chart,
                half_orb_options);
        qizheng::western::AntiscionContactOptions
            tight_orb_options;
        tight_orb_options.orb_deg = 0.25;
        const auto tight_contacts =
            qizheng::western::antiscion_contacts(
                shifted_contact_chart,
                tight_orb_options);
        if (!half_contacts ||
            half_contacts->contacts.size() != 3 ||
            half_contacts->contacts[0].first !=
                ChartPoint::Saturn ||
            half_contacts->contacts[0].second !=
                ChartPoint::Midheaven ||
            !near_abs(
                half_contacts->contacts[0].orb_deg,
                0.5, 1e-9) ||
            !tight_contacts ||
            tight_contacts->contacts.size() != 2 ||
            tight_contacts->contacts[0].first !=
                ChartPoint::Uranus ||
            tight_contacts->contacts[0].second !=
                ChartPoint::Ascendant) {
            std::puts(
                "antiscion orb boundary contacts mismatch");
            ++failures;
        }
        const std::array<double, kPointCount>
            kContraContactLongitudes = {
                33.0, 327.0, 0.0,  10.0, 20.0, 30.0,
                40.0, 50.0,  60.0, 70.0, 80.0, 111.0,
            };
        qizheng::western::AntiscionContactOptions
            contra_options;
        contra_options.orb_deg = 0.0;
        const auto contra_contacts =
            qizheng::western::antiscion_contacts(
                make_point_chart(
                    kContraContactLongitudes,
                    kZeroLatitudes, zero_cusps),
                contra_options);
        if (!contra_contacts ||
            contra_contacts->contacts.size() != 1 ||
            contra_contacts->contacts[0].first !=
                ChartPoint::Sun ||
            contra_contacts->contacts[0].second !=
                ChartPoint::Moon ||
            contra_contacts->contacts[0].kind !=
                AntiscionKind::ContraAntiscion ||
            !near_angle(
                contra_contacts->contacts[0]
                    .reflected_longitude_deg,
                327.0, 1e-9) ||
            !near_abs(
                contra_contacts->contacts[0].orb_deg,
                0.0, 1e-9)) {
            std::puts(
                "antiscion contra contact mismatch");
            ++failures;
        }
        qizheng::western::AntiscionContactOptions
            negative_orb;
        negative_orb.orb_deg = -0.1;
        failures += expect_error(
            "antiscion contact negative orb",
            qizheng::western::antiscion_contacts(
                contact_chart, negative_orb));
        qizheng::western::AntiscionContactOptions
            non_finite_orb;
        non_finite_orb.orb_deg = std::nan("");
        failures += expect_error(
            "antiscion contact non-finite orb",
            qizheng::western::antiscion_contacts(
                contact_chart, non_finite_orb));
        auto missing_contact_body = contact_chart;
        missing_contact_body.bodies[4].body =
            Body::Earth;
        failures += expect_error(
            "antiscion contact missing body",
            qizheng::western::antiscion_contacts(
                missing_contact_body));
        auto non_finite_contact_longitude =
            contact_chart;
        non_finite_contact_longitude.bodies[1]
            .ecliptic.longitude_deg = std::nan("");
        failures += expect_error(
            "antiscion contact non-finite longitude",
            qizheng::western::antiscion_contacts(
                non_finite_contact_longitude));
        auto non_finite_contact_angle =
            contact_chart;
        non_finite_contact_angle.angles
            .ascendant_deg = std::nan("");
        failures += expect_error(
            "antiscion contact non-finite angle",
            qizheng::western::antiscion_contacts(
                non_finite_contact_angle));
    }

    {
        using qizheng::Body;
        using qizheng::western::ChartPoint;
        using qizheng::western::DeclinationAspectKind;

        constexpr std::size_t kPointCount =
            qizheng::western::kChartPointCount;
        constexpr double kObliquity = 23.4392911;
        constexpr std::array<Body, 10> kPointBodies = {
            Body::Sun,     Body::Moon,   Body::Mercury,
            Body::Venus,   Body::Mars,   Body::Jupiter,
            Body::Saturn,  Body::Uranus, Body::Neptune,
            Body::Pluto,
        };
        const std::array<double, kPointCount> kZeroLatitudes{};
        const qizheng::western::ChartRequest declination_request{
            2451545.0, 2451545.0, 2451545.0,
            qizheng::GeoLocation{0.0, 0.0}};
        const auto make_declination_chart =
            [&](const std::array<double, kPointCount>& longitudes,
                const std::array<double, kPointCount>& latitudes,
                double obliquity) {
        qizheng::western::Chart chart{
            declination_request,
            qizheng::EarthOrientation{
                0.0, 0.0, obliquity},
            qizheng::western::Angles{},
            qizheng::western::HouseCusps{}, {}, {}};
        for (std::size_t index = 0;
             index < kPointBodies.size(); ++index) {
            chart.bodies[index].body =
                kPointBodies[index];
            chart.bodies[index].ecliptic.longitude_deg =
                longitudes[index];
            chart.bodies[index].ecliptic.latitude_deg =
                latitudes[index];
        }
        chart.angles.ascendant_deg =
            longitudes[kPointCount - 2];
        chart.angles.midheaven_deg =
            longitudes[kPointCount - 1];
        return chart;
    };

        constexpr std::array<std::string_view, 2>
            kDeclinationAspectNames = {"平行", "反平行"};
        for (std::size_t index = 0;
             index < kDeclinationAspectNames.size(); ++index) {
            if (qizheng::western::
                    declination_aspect_kind_name(
                        static_cast<
                            DeclinationAspectKind>(index)) !=
                kDeclinationAspectNames[index]) {
                std::fprintf(
                    stderr,
                    "declination aspect kind name %zu "
                    "mismatch\n",
                    index);
                ++failures;
            }
        }
        if (!qizheng::western::
                 declination_aspect_kind_name(
                     static_cast<
                         DeclinationAspectKind>(99))
                 .empty()) {
            std::puts(
                "unknown declination aspect kind name "
                "not empty");
            ++failures;
        }

        const auto check_declination =
            [&](double longitude, double latitude,
                double expected) {
            const auto result =
                qizheng::western::declination_deg(
                    longitude, latitude, kObliquity);
            if (!result ||
                !near_abs(*result, expected, 1e-9)) {
                std::fprintf(
                    stderr,
                    "declination %.12f/%.12f mismatch\n",
                    longitude, latitude);
                ++failures;
            }
        };
        check_declination(0.0, 0.0, 0.0);
        check_declination(90.0, 0.0, kObliquity);
        check_declination(180.0, 0.0, 0.0);
        check_declination(270.0, 0.0, -kObliquity);
        check_declination(45.0, 0.0, 16.336072083550);
        check_declination(45.0, 10.0, 25.869118321057);
        check_declination(120.0, -5.0, 15.260642826903);
        check_declination(-315.0, 0.0, 16.336072083550);
        failures += expect_error(
            "declination non-finite longitude",
            qizheng::western::declination_deg(
                std::nan(""), 0.0, kObliquity));
        failures += expect_error(
            "declination non-finite latitude",
            qizheng::western::declination_deg(
                0.0, std::nan(""), kObliquity));
        failures += expect_error(
            "declination high latitude",
            qizheng::western::declination_deg(
                0.0, 90.0001, kObliquity));
        failures += expect_error(
            "declination low latitude",
            qizheng::western::declination_deg(
                0.0, -90.0001, kObliquity));
        failures += expect_error(
            "declination zero obliquity",
            qizheng::western::declination_deg(
                0.0, 0.0, 0.0));
        failures += expect_error(
            "declination ninety obliquity",
            qizheng::western::declination_deg(
                0.0, 0.0, 90.0));
        failures += expect_error(
            "declination non-finite obliquity",
            qizheng::western::declination_deg(
                0.0, 0.0, std::nan("")));

        constexpr std::array<double, kPointCount>
            kDeclinationLongitudes = {
                0.0,  90.0,  180.0, 270.0, 33.0, 45.0,
                120.0, 10.0, 20.0,  30.0,  100.0, 15.0,
            };
        constexpr std::array<double, kPointCount>
            kDeclinationLatitudes = {
                0.0, 0.0, 0.0, 0.0, 0.0, 10.0,
                -5.0, 1.0, 2.0, 3.0, 0.0, 0.0,
            };
        constexpr std::array<double, kPointCount>
            kExpectedDeclinations = {
                0.0,           23.4392911,    0.0,
                -23.4392911,   12.512051770925, 25.869118321057,
                15.260642826903, 4.880339277595,
                9.670659216873, 14.278377781695,
                23.062438730225, 5.909202789856,
            };
        const auto declination_chart =
            make_declination_chart(
                kDeclinationLongitudes,
                kDeclinationLatitudes, kObliquity);
        const auto declinations =
            qizheng::western::declination_positions(
                declination_chart);
        if (!declinations) {
            std::fprintf(
                stderr, "declination positions: %s\n",
                declinations.error().c_str());
            ++failures;
        } else {
            for (std::size_t index = 0;
                 index < kPointCount; ++index) {
                const auto& row =
                    declinations->positions[index];
                const double expected_latitude =
                    index < kPointBodies.size()
                        ? kDeclinationLatitudes[index]
                        : 0.0;
                if (row.point !=
                        static_cast<ChartPoint>(index) ||
                    !near_angle(
                        row.longitude_deg,
                        normalize_degrees(
                            kDeclinationLongitudes[index]),
                        1e-9) ||
                    !near_abs(row.latitude_deg,
                              expected_latitude, 1e-9) ||
                    !near_abs(
                        row.declination_deg,
                        kExpectedDeclinations[index],
                        1e-9)) {
                    std::fprintf(
                        stderr,
                        "declination position %zu mismatch\n",
                        index);
                    ++failures;
                }
            }
        }
        auto missing_declination_body =
            declination_chart;
        missing_declination_body.bodies[1].body =
            Body::Earth;
        failures += expect_error(
            "declination positions missing body",
            qizheng::western::declination_positions(
                missing_declination_body));
        auto non_finite_declination_longitude =
            declination_chart;
        non_finite_declination_longitude.bodies[3]
            .ecliptic.longitude_deg = std::nan("");
        failures += expect_error(
            "declination positions non-finite longitude",
            qizheng::western::declination_positions(
                non_finite_declination_longitude));
        auto non_finite_declination_latitude =
            declination_chart;
        non_finite_declination_latitude.bodies[4]
            .ecliptic.latitude_deg = std::nan("");
        failures += expect_error(
            "declination positions non-finite latitude",
            qizheng::western::declination_positions(
                non_finite_declination_latitude));
        auto non_finite_declination_angle =
            declination_chart;
        non_finite_declination_angle.angles
            .ascendant_deg = std::nan("");
        failures += expect_error(
            "declination positions non-finite angle",
            qizheng::western::declination_positions(
                non_finite_declination_angle));
        auto zero_declination_obliquity =
            declination_chart;
        zero_declination_obliquity.orientation
            .true_obliquity_deg = 0.0;
        failures += expect_error(
            "declination positions zero obliquity",
            qizheng::western::declination_positions(
                zero_declination_obliquity));
        auto non_finite_declination_obliquity =
            declination_chart;
        non_finite_declination_obliquity.orientation
            .true_obliquity_deg = std::nan("");
        failures += expect_error(
            "declination positions non-finite obliquity",
            qizheng::western::declination_positions(
                non_finite_declination_obliquity));

        constexpr std::array<double, kPointCount>
            kDeclinationAspectLongitudes = {
                20.0, 160.0, 30.0, 330.0, 5.0,  10.0,
                40.0, 50.0,  60.0, 70.0,  80.0, 65.0,
            };
        const auto declination_aspect_chart =
            make_declination_chart(
                kDeclinationAspectLongitudes,
                kZeroLatitudes, kObliquity);
        qizheng::western::DeclinationAspectOptions
            tight_declination_options;
        tight_declination_options.orb_deg = 1e-9;
        const auto exact_declination_aspects =
            qizheng::western::declination_aspects(
                declination_aspect_chart,
                tight_declination_options);
        if (!exact_declination_aspects) {
            std::fprintf(
                stderr, "declination aspects: %s\n",
                exact_declination_aspects.error().c_str());
            ++failures;
        } else if (
            exact_declination_aspects->aspects.size() != 2 ||
            !near_abs(
                exact_declination_aspects->allowed_orb_deg,
                1e-9, 0.0)) {
            std::puts(
                "declination exact aspect count mismatch");
            ++failures;
        } else {
            const auto& parallel =
                exact_declination_aspects->aspects[0];
            const auto& contra =
                exact_declination_aspects->aspects[1];
            if (parallel.first != ChartPoint::Sun ||
                parallel.second != ChartPoint::Moon ||
                parallel.kind !=
                    DeclinationAspectKind::Parallel ||
                !near_abs(
                    parallel.first_declination_deg,
                    7.819213430479, 1e-9) ||
                !near_abs(
                    parallel.second_declination_deg,
                    7.819213430479, 1e-9) ||
                parallel.orb_deg > 1e-9 ||
                contra.first != ChartPoint::Mercury ||
                contra.second != ChartPoint::Venus ||
                contra.kind !=
                    DeclinationAspectKind::Contraparallel ||
                !near_abs(
                    contra.first_declination_deg,
                    11.471973621018, 1e-9) ||
                !near_abs(
                    contra.second_declination_deg,
                    -11.471973621018, 1e-9) ||
                contra.orb_deg > 1e-9) {
                std::puts(
                    "declination exact aspects mismatch");
                ++failures;
            }
        }
        const auto default_declination_aspects =
            qizheng::western::declination_aspects(
                declination_aspect_chart);
        if (!default_declination_aspects ||
            default_declination_aspects->aspects.size() !=
                5 ||
            !near_abs(
                default_declination_aspects
                    ->allowed_orb_deg,
                1.2, 0.0) ||
            default_declination_aspects->aspects[2].first !=
                ChartPoint::Neptune ||
            default_declination_aspects->aspects[2].second !=
                ChartPoint::Midheaven ||
            default_declination_aspects->aspects[3].first !=
                ChartPoint::Pluto ||
            default_declination_aspects->aspects[3].second !=
                ChartPoint::Ascendant ||
            default_declination_aspects->aspects[4].first !=
                ChartPoint::Pluto ||
            default_declination_aspects->aspects[4].second !=
                ChartPoint::Midheaven) {
            std::puts(
                "declination default aspects mismatch");
            ++failures;
        }

        constexpr std::array<double, kPointCount>
            kZeroDeclinationLongitudes = {
                0.0,  1.0,  30.0, 330.0, 5.0,  10.0,
                40.0, 50.0, 60.0, 70.0,  80.0, 65.0,
            };
        qizheng::western::DeclinationAspectOptions
            zero_orb_declination_options;
        zero_orb_declination_options.orb_deg = 0.5;
        const auto zero_declination_aspects =
            qizheng::western::declination_aspects(
                make_declination_chart(
                    kZeroDeclinationLongitudes,
                    kZeroLatitudes, kObliquity),
                zero_orb_declination_options);
        if (!zero_declination_aspects) {
            std::fprintf(
                stderr,
                "zero declination aspects: %s\n",
                zero_declination_aspects.error().c_str());
            ++failures;
        } else {
            int sun_moon_matches = 0;
            bool sun_moon_parallel = false;
            bool sun_moon_orb_ok = false;
            for (const auto& aspect :
                 zero_declination_aspects->aspects) {
                if (aspect.first == ChartPoint::Sun &&
                    aspect.second == ChartPoint::Moon) {
                    ++sun_moon_matches;
                    sun_moon_parallel =
                        aspect.kind ==
                        DeclinationAspectKind::Parallel;
                    sun_moon_orb_ok = near_abs(
                        aspect.orb_deg,
                        0.397760156053, 1e-9);
                }
            }
            if (sun_moon_matches != 1 ||
                !sun_moon_parallel || !sun_moon_orb_ok) {
                std::puts(
                    "zero declination parallel convention "
                    "mismatch");
                ++failures;
            }
        }
        qizheng::western::DeclinationAspectOptions
            negative_declination_orb;
        negative_declination_orb.orb_deg = -0.1;
        failures += expect_error(
            "declination aspect negative orb",
            qizheng::western::declination_aspects(
                declination_aspect_chart,
                negative_declination_orb));
        qizheng::western::DeclinationAspectOptions
            non_finite_declination_orb;
        non_finite_declination_orb.orb_deg =
            std::nan("");
        failures += expect_error(
            "declination aspect non-finite orb",
            qizheng::western::declination_aspects(
                declination_aspect_chart,
                non_finite_declination_orb));
        auto non_finite_aspect_latitude =
            declination_aspect_chart;
        non_finite_aspect_latitude.bodies[0]
            .ecliptic.latitude_deg = std::nan("");
        failures += expect_error(
            "declination aspect non-finite latitude",
            qizheng::western::declination_aspects(
                non_finite_aspect_latitude));
    }

    {
        using qizheng::Body;
        using qizheng::western::AspectKind;
        using qizheng::western::MidpointAnchor;
        using qizheng::western::MidpointAspectOptions;

        constexpr std::size_t kPointCount =
            qizheng::western::kChartPointCount;
        constexpr std::array<Body, 10> kPointBodies = {
            Body::Sun,     Body::Moon,   Body::Mercury,
            Body::Venus,   Body::Mars,   Body::Jupiter,
            Body::Saturn,  Body::Uranus, Body::Neptune,
            Body::Pluto,
        };
        const std::array<double, kPointCount>
            kMidpointLongitudes = {
                0.0,   0.0,   0.0,   180.0, 60.0, 90.0,
                120.0, 240.0, 300.0, 30.0,  270.0, 1.5,
            };
        const qizheng::western::ChartRequest midpoint_request{
            2451545.0, 2451545.0, 2451545.0,
            qizheng::GeoLocation{0.0, 0.0}};
        const auto make_midpoint_chart =
            [&](const std::array<double, kPointCount>& longitudes) {
        qizheng::western::Chart chart{
            midpoint_request,
            qizheng::EarthOrientation{},
            qizheng::western::Angles{},
            qizheng::western::HouseCusps{}, {}, {}};
        for (std::size_t index = 0;
             index < kPointBodies.size(); ++index) {
            chart.bodies[index].body =
                kPointBodies[index];
            chart.bodies[index].ecliptic.longitude_deg =
                longitudes[index];
            chart.bodies[index].ecliptic.latitude_deg = 0.0;
        }
        chart.angles.ascendant_deg =
            longitudes[kPointCount - 2];
        chart.angles.midheaven_deg =
            longitudes[kPointCount - 1];
        return chart;
    };
        const auto midpoint_chart =
            make_midpoint_chart(kMidpointLongitudes);
        const auto aspects =
            qizheng::western::midpoint_aspects(
                midpoint_chart);
        if (!aspects) {
            std::fprintf(
                stderr, "midpoint aspects: %s\n",
                aspects.error().c_str());
            ++failures;
        } else {
            const auto exact_angle =
                [](AspectKind kind) -> double {
                switch (kind) {
                    case AspectKind::Conjunction:
                        return 0.0;
                    case AspectKind::Sextile:
                        return 60.0;
                    case AspectKind::Square:
                        return 90.0;
                    case AspectKind::Trine:
                        return 120.0;
                    case AspectKind::Opposition:
                        return 180.0;
                    default:
                        return -1.0;
                }
            };
            const auto shorter_midpoint =
                [](double first, double second) {
                const double a = normalize_degrees(first);
                const double b = normalize_degrees(second);
                double value = 0.5 * (a + b);
                if (std::abs(a - b) > 180.0) {
                    value -= 180.0;
                }
                return normalize_degrees(value);
            };
            bool first_row = true;
            std::size_t previous_first = 0;
            std::size_t previous_second = 0;
            std::size_t previous_trigger = 0;
            for (const auto& row : aspects->aspects) {
                const std::size_t first =
                    static_cast<std::size_t>(row.first);
                const std::size_t second =
                    static_cast<std::size_t>(row.second);
                const std::size_t trigger =
                    static_cast<std::size_t>(
                        row.trigger);
                if (first >= second ||
                    trigger == first ||
                    trigger == second) {
                    std::puts(
                        "midpoint aspect anchor order "
                        "mismatch");
                    ++failures;
                }
                if (!first_row &&
                    (first < previous_first ||
                     (first == previous_first &&
                      (second < previous_second ||
                       (second == previous_second &&
                        trigger <= previous_trigger))))) {
                    std::puts(
                        "midpoint aspect result order mismatch");
                    ++failures;
                }
                first_row = false;
                previous_first = first;
                previous_second = second;
                previous_trigger = trigger;
                const double exact =
                    exact_angle(row.kind);
                const double trigger_longitude =
                    normalize_degrees(
                        kMidpointLongitudes[trigger]);
                const double midpoint =
                    shorter_midpoint(
                        kMidpointLongitudes[first],
                        kMidpointLongitudes[second]);
                const double separation = std::abs(
                    std::remainder(
                        trigger_longitude - midpoint,
                        360.0));
                if (exact < 0.0 ||
                    !near_angle(
                        row.midpoint_longitude_deg,
                        midpoint, 1e-9) ||
                    !near_angle(
                        row.separation_deg,
                        separation, 1e-9) ||
                    !near_abs(row.exact_angle_deg,
                              exact, 1e-9) ||
                    !near_abs(
                        row.orb_deg,
                        std::abs(separation - exact),
                        1e-9) ||
                    row.orb_deg >
                        aspects->allowed_orb_deg +
                            1e-12) {
                    std::puts(
                        "midpoint aspect geometry mismatch");
                    ++failures;
                }
            }
            if (!near_abs(aspects->allowed_orb_deg,
                          1.5, 0.0)) {
                std::puts(
                    "midpoint aspect default orb mismatch");
                ++failures;
            }

            struct ExpectedMidpointAspect {
                MidpointAnchor trigger;
                AspectKind kind;
                double separation;
                double expected_orb;
            };
            constexpr std::array<
                ExpectedMidpointAspect, 9>
                kSunMoonAspects = {{
                    {MidpointAnchor::Mercury,
                     AspectKind::Conjunction, 0.0, 0.0},
                    {MidpointAnchor::Venus,
                     AspectKind::Opposition, 180.0, 0.0},
                    {MidpointAnchor::Mars,
                     AspectKind::Sextile, 60.0, 0.0},
                    {MidpointAnchor::Jupiter,
                     AspectKind::Square, 90.0, 0.0},
                    {MidpointAnchor::Saturn,
                     AspectKind::Trine, 120.0, 0.0},
                    {MidpointAnchor::Uranus,
                     AspectKind::Trine, 120.0, 0.0},
                    {MidpointAnchor::Neptune,
                     AspectKind::Sextile, 60.0, 0.0},
                    {MidpointAnchor::Ascendant,
                     AspectKind::Square, 90.0, 0.0},
                    {MidpointAnchor::Midheaven,
                     AspectKind::Conjunction, 1.5, 1.5},
                }};
            std::size_t found_sun_moon = 0;
            for (const auto& row : aspects->aspects) {
                if (row.first != MidpointAnchor::Sun ||
                    row.second != MidpointAnchor::Moon) {
                    continue;
                }
                if (found_sun_moon >=
                    kSunMoonAspects.size()) {
                    std::puts(
                        "midpoint aspect Sun/Moon count "
                        "mismatch");
                    ++failures;
                    break;
                }
                const auto& expected =
                    kSunMoonAspects[found_sun_moon];
                if (row.trigger != expected.trigger ||
                    row.kind != expected.kind ||
                    !near_angle(
                        row.midpoint_longitude_deg,
                        0.0, 1e-9) ||
                    !near_abs(row.separation_deg,
                              expected.separation,
                              1e-9) ||
                    !near_abs(row.orb_deg,
                              expected.expected_orb,
                              1e-9)) {
                    std::fprintf(
                        stderr,
                        "midpoint aspect Sun/Moon %zu "
                        "mismatch\n",
                        found_sun_moon);
                    ++failures;
                }
                ++found_sun_moon;
            }
            if (found_sun_moon !=
                kSunMoonAspects.size()) {
                std::puts(
                    "midpoint aspect Sun/Moon count "
                    "mismatch");
                ++failures;
            }

            MidpointAspectOptions tight_options;
            tight_options.orb_deg = 1.0;
            const auto tight_aspects =
                qizheng::western::midpoint_aspects(
                    midpoint_chart, tight_options);
            if (!tight_aspects) {
                std::fprintf(
                    stderr,
                    "midpoint aspects tight: %s\n",
                    tight_aspects.error().c_str());
                ++failures;
            } else {
                std::size_t tight_sun_moon_count = 0;
                for (const auto& row :
                     tight_aspects->aspects) {
                    if (row.first ==
                            MidpointAnchor::Sun &&
                        row.second ==
                            MidpointAnchor::Moon) {
                        ++tight_sun_moon_count;
                        if (row.trigger ==
                            MidpointAnchor::Midheaven) {
                            std::puts(
                                "midpoint aspect tight orb "
                                "included too-wide contact");
                            ++failures;
                        }
                    }
                }
                if (tight_sun_moon_count != 8 ||
                    !near_abs(
                        tight_aspects->allowed_orb_deg,
                        1.0, 0.0)) {
                    std::puts(
                        "midpoint aspect tight orb mismatch");
                    ++failures;
                }
            }
            if (aspects->include_opposite) {
                std::puts(
                    "midpoint aspect default included opposite");
                ++failures;
            }
            for (const auto& row : aspects->aspects) {
                if (row.pole !=
                    qizheng::western::MidpointPole::Direct) {
                    std::puts(
                        "midpoint aspect default pole mismatch");
                    ++failures;
                    break;
                }
            }
            MidpointAspectOptions opposite_options;
            opposite_options.include_opposite = true;
            const auto opposite_result =
                qizheng::western::midpoint_aspects(
                    midpoint_chart, opposite_options);
            if (!opposite_result) {
                std::fprintf(
                    stderr,
                    "midpoint opposite aspects: %s\n",
                    opposite_result.error().c_str());
                ++failures;
            } else {
                const auto opposite_kind =
                    [](AspectKind kind) -> AspectKind {
                    switch (kind) {
                        case AspectKind::Conjunction:
                            return AspectKind::Opposition;
                        case AspectKind::Sextile:
                            return AspectKind::Trine;
                        case AspectKind::Square:
                            return AspectKind::Square;
                        case AspectKind::Trine:
                            return AspectKind::Sextile;
                        case AspectKind::Opposition:
                            return AspectKind::Conjunction;
                        default:
                            return kind;
                    }
                };
                bool valid =
                    opposite_result->include_opposite &&
                    near_abs(
                        opposite_result->allowed_orb_deg,
                        1.5, 0.0);
                bool have_direct = false;
                std::size_t expected_index = 0;
                for (const auto& row :
                     opposite_result->aspects) {
                    if (row.first != MidpointAnchor::Sun ||
                        row.second != MidpointAnchor::Moon) {
                        continue;
                    }
                    if (expected_index >=
                        kSunMoonAspects.size()) {
                        valid = false;
                        break;
                    }
                    const auto& expected =
                        kSunMoonAspects[expected_index];
                    if (row.pole ==
                        qizheng::western::MidpointPole::Direct) {
                        if (have_direct ||
                            row.trigger != expected.trigger ||
                            row.kind != expected.kind ||
                            !near_angle(
                                row.midpoint_longitude_deg,
                                0.0, 1e-9) ||
                            !near_abs(
                                row.separation_deg,
                                expected.separation,
                                1e-9) ||
                            !near_abs(
                                row.orb_deg,
                                expected.expected_orb,
                                1e-9)) {
                            valid = false;
                            break;
                        }
                        have_direct = true;
                    } else if (row.pole ==
                               qizheng::western::
                                   MidpointPole::Opposite) {
                        if (!have_direct ||
                            row.trigger != expected.trigger ||
                            row.kind !=
                                opposite_kind(
                                    expected.kind) ||
                            !near_angle(
                                row.midpoint_longitude_deg,
                                180.0, 1e-9) ||
                            !near_abs(
                                row.separation_deg,
                                180.0 -
                                    expected.separation,
                                1e-9) ||
                            !near_abs(
                                row.orb_deg,
                                expected.expected_orb,
                                1e-9)) {
                            valid = false;
                            break;
                        }
                        have_direct = false;
                        ++expected_index;
                    } else {
                        valid = false;
                        break;
                    }
                }
                if (have_direct ||
                    expected_index !=
                        kSunMoonAspects.size()) {
                    valid = false;
                }
                if (!valid) {
                    std::puts(
                        "midpoint opposite aspect "
                        "order/semantics mismatch");
                    ++failures;
                }
            }
        }

        MidpointAspectOptions negative_midpoint_orb;
        negative_midpoint_orb.orb_deg = -0.1;
        failures += expect_error(
            "midpoint aspect negative orb",
            qizheng::western::midpoint_aspects(
                midpoint_chart,
                negative_midpoint_orb));
        MidpointAspectOptions non_finite_midpoint_orb;
        non_finite_midpoint_orb.orb_deg =
            std::nan("");
        failures += expect_error(
            "midpoint aspect non-finite orb",
            qizheng::western::midpoint_aspects(
                midpoint_chart,
                non_finite_midpoint_orb));
        auto missing_midpoint_body = midpoint_chart;
        missing_midpoint_body.bodies[0].body =
            Body::Earth;
        failures += expect_error(
            "midpoint aspect missing body",
            qizheng::western::midpoint_aspects(
                missing_midpoint_body));
        auto non_finite_midpoint_longitude =
            midpoint_chart;
        non_finite_midpoint_longitude.bodies[2]
            .ecliptic.longitude_deg = std::nan("");
        failures += expect_error(
            "midpoint aspect non-finite body longitude",
            qizheng::western::midpoint_aspects(
                non_finite_midpoint_longitude));
        auto non_finite_midpoint_angle =
            midpoint_chart;
        non_finite_midpoint_angle.angles
            .ascendant_deg = std::nan("");
        failures += expect_error(
            "midpoint aspect non-finite angle",
            qizheng::western::midpoint_aspects(
                non_finite_midpoint_angle));
        auto non_finite_midpoint_latitude =
            midpoint_chart;
        non_finite_midpoint_latitude.bodies[0]
            .ecliptic.latitude_deg = std::nan("");
        if (!qizheng::western::midpoint_aspects(
                non_finite_midpoint_latitude)) {
            std::puts(
                "midpoint aspects should not require "
                "body latitudes");
            ++failures;
        }
    }

    {
        using qizheng::Body;
        using qizheng::western::AspectKind;
        using qizheng::western::ChartPoint;
        using qizheng::western::Dial90Options;
        const qizheng::western::ChartRequest request{
            2451545.0, 2451545.0, 2451545.0,
            qizheng::GeoLocation{0.0, 0.0}};
        constexpr std::array<Body, 10> kDialBodies = {
            Body::Sun,     Body::Moon,    Body::Mercury,
            Body::Venus,   Body::Mars,    Body::Jupiter,
            Body::Saturn,  Body::Uranus,  Body::Neptune,
            Body::Pluto,
        };
        const std::array<double, 12> kLongitudes = {
            10.0,  40.0,  25.0,  115.0, 205.0, 100.0,
            190.0, 130.0, 280.0, 300.0, 55.0,  145.0,
        };
        qizheng::western::Chart chart{
            request,
            qizheng::EarthOrientation{},
            qizheng::western::Angles{},
            qizheng::western::HouseCusps{}, {}, {}};
        for (std::size_t index = 0;
             index < kDialBodies.size(); ++index) {
            chart.bodies[index].body = kDialBodies[index];
            chart.bodies[index].ecliptic.longitude_deg =
                kLongitudes[index];
            chart.bodies[index].ecliptic.latitude_deg = 0.0;
        }
        chart.angles.ascendant_deg = kLongitudes[10];
        chart.angles.midheaven_deg = kLongitudes[11];

        const auto result = qizheng::western::dial90(chart);
        if (!result) {
            std::fprintf(stderr, "dial 90: %s\n",
                         result.error().c_str());
            ++failures;
        } else {
            if (!near_abs(result->allowed_orb_deg,
                          1.0, 0.0)) {
                std::puts("dial 90 default orb mismatch");
                ++failures;
            }
            for (std::size_t index = 0;
                 index < result->points.size(); ++index) {
                const auto point =
                    static_cast<ChartPoint>(index);
                if (result->points[index].point != point ||
                    !near_abs(result->points[index].longitude_deg,
                              kLongitudes[index], 1e-9)) {
                    std::fprintf(
                        stderr, "dial 90 point %zu mismatch\n",
                        index);
                    ++failures;
                }
            }
            if (!near_abs(
                    result->points[0].dial_position_deg,
                    10.0, 1e-9) ||
                !near_abs(
                    result->points[3].dial_position_deg,
                    25.0, 1e-9) ||
                !near_abs(
                    result->points[10].dial_position_deg,
                    55.0, 1e-9) ||
                !near_abs(
                    result->points[11].dial_position_deg,
                    55.0, 1e-9)) {
                std::puts("dial 90 position mismatch");
                ++failures;
            }
            const auto has_contact =
                [&](ChartPoint first, ChartPoint second,
                    AspectKind kind) {
                    for (const auto& contact :
                         result->contacts) {
                        if (contact.first == first &&
                            contact.second == second &&
                            contact.kind == kind) {
                            return true;
                        }
                    }
                    return false;
                };
            if (!has_contact(ChartPoint::Sun,
                             ChartPoint::Jupiter,
                             AspectKind::Square) ||
                !has_contact(ChartPoint::Sun,
                             ChartPoint::Saturn,
                             AspectKind::Opposition) ||
                !has_contact(ChartPoint::Moon,
                             ChartPoint::Uranus,
                             AspectKind::Square) ||
                !has_contact(ChartPoint::Mercury,
                             ChartPoint::Venus,
                             AspectKind::Square) ||
                has_contact(ChartPoint::Sun,
                            ChartPoint::Moon,
                            AspectKind::Conjunction) ||
                has_contact(ChartPoint::Saturn,
                            ChartPoint::Uranus,
                            AspectKind::Square)) {
                std::puts("dial 90 contacts mismatch");
                ++failures;
            }
            if (result->contacts.size() == 0 ||
                result->contacts.front().first >=
                    result->contacts.front().second) {
                std::puts("dial 90 contact order mismatch");
                ++failures;
            }

            const auto has_picture =
                [&](ChartPoint focus, ChartPoint first,
                    ChartPoint second, AspectKind kind) {
                    const auto& entry =
                        result->midpoint_tree[static_cast<
                            std::size_t>(focus)];
                    for (const auto& picture :
                         entry.pictures) {
                        if (picture.first == first &&
                            picture.second == second &&
                            picture.kind == kind) {
                            return true;
                        }
                    }
                    return false;
                };
            if (!has_picture(ChartPoint::Mercury,
                             ChartPoint::Sun,
                             ChartPoint::Moon,
                             AspectKind::Conjunction) ||
                !has_picture(ChartPoint::Venus,
                             ChartPoint::Sun,
                             ChartPoint::Moon,
                             AspectKind::Square) ||
                !has_picture(ChartPoint::Mars,
                             ChartPoint::Sun,
                             ChartPoint::Moon,
                             AspectKind::Opposition) ||
                has_picture(ChartPoint::Jupiter,
                            ChartPoint::Sun,
                            ChartPoint::Moon,
                            AspectKind::Square)) {
                std::puts("dial 90 midpoint tree mismatch");
                ++failures;
            }
            bool tree_ok = true;
            for (std::size_t focus = 0;
                 focus < result->midpoint_tree.size();
                 ++focus) {
                const auto& entry =
                    result->midpoint_tree[focus];
                if (entry.focus !=
                    static_cast<ChartPoint>(focus)) {
                    tree_ok = false;
                }
                for (const auto& picture : entry.pictures) {
                    if (picture.focus != entry.focus ||
                        picture.focus == picture.first ||
                        picture.focus == picture.second ||
                        picture.first >= picture.second ||
                        picture.orb_deg >
                            result->allowed_orb_deg + 1e-12) {
                        tree_ok = false;
                    }
                }
            }
            if (!tree_ok) {
                std::puts("dial 90 tree invariants mismatch");
                ++failures;
            }
            const auto mercury_tree =
                result->midpoint_tree[static_cast<
                    std::size_t>(ChartPoint::Mercury)];
            bool exact_picture = false;
            for (const auto& picture :
                 mercury_tree.pictures) {
                if (picture.first == ChartPoint::Sun &&
                    picture.second == ChartPoint::Moon &&
                    picture.kind ==
                        AspectKind::Conjunction) {
                    exact_picture =
                        near_abs(
                            picture.midpoint_longitude_deg,
                            25.0, 1e-9) &&
                        near_abs(
                            picture.midpoint_dial_position_deg,
                            25.0, 1e-9) &&
                        near_abs(picture.separation_deg,
                                 0.0, 1e-9) &&
                        near_abs(picture.orb_deg,
                                 0.0, 1e-9);
                }
            }
            if (!exact_picture) {
                std::puts(
                    "dial 90 exact midpoint picture mismatch");
                ++failures;
            }
        }

        Dial90Options wide;
        wide.orb_deg = 30.0;
        const auto wide_result =
            qizheng::western::dial90(chart, wide);
        if (!wide_result) {
            std::fprintf(stderr, "dial 90 wide: %s\n",
                         wide_result.error().c_str());
            ++failures;
        } else {
            bool found_wide = false;
            for (const auto& contact :
                 wide_result->contacts) {
                if (contact.first == ChartPoint::Sun &&
                    contact.second == ChartPoint::Moon &&
                    contact.kind ==
                        AspectKind::Conjunction &&
                    near_abs(contact.separation_deg,
                             30.0, 1e-9) &&
                    near_abs(contact.orb_deg,
                             30.0, 1e-9)) {
                    found_wide = true;
                }
            }
            if (!found_wide) {
                std::puts(
                    "dial 90 wide-orb contact mismatch");
                ++failures;
            }
        }

        auto boundary_chart = chart;
        boundary_chart.bodies[0].ecliptic.longitude_deg =
            89.9999999995;
        const auto boundary =
            qizheng::western::dial90(boundary_chart);
        if (!boundary ||
            !near_abs(
                boundary->points[0].dial_position_deg,
                0.0, 0.0)) {
            std::puts("dial 90 boundary snap mismatch");
            ++failures;
        }

        Dial90Options negative_orb;
        negative_orb.orb_deg = -0.1;
        failures += expect_error(
            "dial 90 negative orb",
            qizheng::western::dial90(
                chart, negative_orb));
        Dial90Options non_finite_orb;
        non_finite_orb.orb_deg = std::nan("");
        failures += expect_error(
            "dial 90 non-finite orb",
            qizheng::western::dial90(
                chart, non_finite_orb));
        auto missing_body = chart;
        missing_body.bodies[0].body = Body::Earth;
        failures += expect_error(
            "dial 90 missing body",
            qizheng::western::dial90(missing_body));
        auto non_finite_longitude = chart;
        non_finite_longitude.bodies[2].ecliptic
            .longitude_deg = std::nan("");
        failures += expect_error(
            "dial 90 non-finite body longitude",
            qizheng::western::dial90(
                non_finite_longitude));
        auto non_finite_angle = chart;
        non_finite_angle.angles.ascendant_deg = std::nan("");
        failures += expect_error(
            "dial 90 non-finite angle",
            qizheng::western::dial90(non_finite_angle));
        auto non_finite_latitude = chart;
        non_finite_latitude.bodies[0].ecliptic
            .latitude_deg = std::nan("");
        if (!qizheng::western::dial90(
                non_finite_latitude)) {
            std::puts(
                "dial 90 should not require body latitudes");
            ++failures;
        }
        auto non_finite_houses = chart;
        for (double& cusp :
             non_finite_houses.houses.cusp_longitudes_deg) {
            cusp = std::nan("");
        }
        if (!qizheng::western::dial90(
                non_finite_houses)) {
            std::puts(
                "dial 90 should not require house cusps");
            ++failures;
        }
    }

    {
        using qizheng::Body;
        using qizheng::western::ChartPoint;
        using qizheng::western::MidpointDialKind;
        using qizheng::western::MidpointDialOptions;
        const qizheng::western::ChartRequest request{
            2451545.0, 2451545.0, 2451545.0,
            qizheng::GeoLocation{0.0, 0.0}};
        constexpr std::array<Body, 10> kBodies = {
            Body::Sun,     Body::Moon,   Body::Mercury,
            Body::Venus,   Body::Mars,   Body::Jupiter,
            Body::Saturn,  Body::Uranus, Body::Neptune,
            Body::Pluto,
        };
        constexpr std::array<double, 12> kLongitudes = {
            0.0,   22.5,  45.0,  67.5,
            90.0,  112.5, 135.0, 157.5,
            180.0, 202.5, 225.0, 247.5,
        };
        qizheng::western::Chart chart{
            request,
            qizheng::EarthOrientation{},
            qizheng::western::Angles{},
            qizheng::western::HouseCusps{}, {}, {}};
        for (std::size_t index = 0;
             index < kBodies.size(); ++index) {
            chart.bodies[index].body = kBodies[index];
            chart.bodies[index].ecliptic
                .longitude_deg = kLongitudes[index];
            chart.bodies[index].ecliptic
                .latitude_deg = 0.0;
        }
        chart.angles.ascendant_deg = kLongitudes[10];
        chart.angles.midheaven_deg = kLongitudes[11];
        const auto has_contact =
            [&](const auto& result, ChartPoint first,
                ChartPoint second, double exact) {
                if (!result) {
                    return false;
                }
                for (const auto& contact :
                     result->contacts) {
                    if (contact.first == first &&
                        contact.second == second &&
                        near_abs(contact.exact_angle_deg,
                                 exact, 1e-9) &&
                        near_abs(contact.orb_deg,
                                 0.0, 1e-9)) {
                        return true;
                    }
                }
                return false;
            };
        const auto ordered =
            [](const auto& result) {
                if (!result) {
                    return false;
                }
                std::size_t previous = 0;
                bool have_previous = false;
                for (const auto& contact :
                     result->contacts) {
                    const std::size_t first =
                        static_cast<std::size_t>(
                            contact.first);
                    const std::size_t second =
                        static_cast<std::size_t>(
                            contact.second);
                    if (!(first < second)) {
                        return false;
                    }
                    const std::size_t key =
                        first *
                            qizheng::western::
                                kChartPointCount +
                        second;
                    if (have_previous &&
                        key <= previous) {
                        return false;
                    }
                    previous = key;
                    have_previous = true;
                }
                return true;
            };

        const auto forty_five =
            qizheng::western::midpoint_dial(
                chart,
                MidpointDialKind::FortyFive);
        if (!forty_five) {
            std::fprintf(
                stderr, "midpoint dial 45: %s\n",
                forty_five.error().c_str());
            ++failures;
        } else {
            bool valid =
                forty_five->dial ==
                    MidpointDialKind::FortyFive &&
                near_abs(forty_five->modulus_deg,
                         45.0, 0.0) &&
                near_abs(forty_five->allowed_orb_deg,
                         1.0, 0.0) &&
                forty_five->contacts.size() == 30 &&
                ordered(forty_five);
            for (std::size_t index = 0;
                 valid && index < kLongitudes.size();
                 ++index) {
                const double expected_position =
                    index % 2 == 0 ? 0.0 : 22.5;
                if (forty_five->points[index].point !=
                        static_cast<ChartPoint>(index) ||
                    !near_abs(
                        forty_five->points[index]
                            .dial_position_deg,
                        expected_position, 1e-9)) {
                    valid = false;
                }
            }
            if (!valid) {
                std::puts(
                    "midpoint dial 45 position/hard contact mismatch");
                ++failures;
            }
            if (!has_contact(
                    forty_five, ChartPoint::Sun,
                    ChartPoint::Mercury, 45.0) ||
                !has_contact(
                    forty_five, ChartPoint::Sun,
                    ChartPoint::Mars, 90.0) ||
                !has_contact(
                    forty_five, ChartPoint::Sun,
                    ChartPoint::Saturn, 135.0) ||
                !has_contact(
                    forty_five, ChartPoint::Sun,
                    ChartPoint::Neptune, 180.0) ||
                has_contact(
                    forty_five, ChartPoint::Sun,
                    ChartPoint::Moon, 22.5)) {
                std::puts(
                    "midpoint dial 45 known contact mismatch");
                ++failures;
            }
            MidpointDialOptions wide;
            wide.orb_deg = 30.0;
            const auto wide_forty_five =
                qizheng::western::midpoint_dial(
                    chart,
                    MidpointDialKind::FortyFive,
                    wide);
            bool wide_ok =
                wide_forty_five &&
                near_abs(
                    wide_forty_five->allowed_orb_deg,
                    30.0, 0.0);
            bool wide_half = false;
            if (wide_forty_five) {
                for (const auto& contact :
                     wide_forty_five->contacts) {
                    if (contact.first == ChartPoint::Sun &&
                        contact.second == ChartPoint::Moon &&
                        near_abs(contact.exact_angle_deg,
                                 0.0, 1e-9) &&
                        near_abs(contact.separation_deg,
                                 22.5, 1e-9) &&
                        near_abs(contact.orb_deg,
                                 22.5, 1e-9)) {
                        wide_half = true;
                    }
                }
            }
            if (!wide_ok || !wide_half) {
                std::puts(
                    "midpoint dial 45 wide/tie mismatch");
                ++failures;
            }
            bool exact_picture = false;
            for (const auto& entry :
                 forty_five->midpoint_tree) {
                for (const auto& picture :
                     entry.pictures) {
                    const std::size_t focus =
                        static_cast<std::size_t>(
                            picture.focus);
                    const std::size_t first =
                        static_cast<std::size_t>(
                            picture.first);
                    const std::size_t second =
                        static_cast<std::size_t>(
                            picture.second);
                    if (focus == first || focus == second ||
                        !(first < second)) {
                        valid = false;
                    }
                    if (picture.focus ==
                            ChartPoint::Moon &&
                        picture.first == ChartPoint::Sun &&
                        picture.second ==
                            ChartPoint::Mercury &&
                        near_abs(picture.exact_angle_deg,
                                 0.0, 1e-9) &&
                        near_abs(picture.orb_deg,
                                 0.0, 1e-9)) {
                        exact_picture = true;
                    }
                }
            }
            if (!valid || !exact_picture) {
                std::puts(
                    "midpoint dial 45 tree mismatch");
                ++failures;
            }
        }

        const auto twenty_two =
            qizheng::western::midpoint_dial(
                chart,
                MidpointDialKind::TwentyTwoPointFive);
        if (!twenty_two) {
            std::fprintf(
                stderr, "midpoint dial 22.5: %s\n",
                twenty_two.error().c_str());
            ++failures;
        } else {
            bool valid =
                twenty_two->dial ==
                    MidpointDialKind::TwentyTwoPointFive &&
                near_abs(twenty_two->modulus_deg,
                         22.5, 0.0) &&
                twenty_two->contacts.size() == 66 &&
                ordered(twenty_two);
            for (std::size_t index = 0;
                 valid && index < kLongitudes.size();
                 ++index) {
                if (!near_abs(
                        twenty_two->points[index]
                            .dial_position_deg,
                        0.0, 1e-9)) {
                    valid = false;
                }
            }
            for (const auto& contact :
                 twenty_two->contacts) {
                if (!near_abs(contact.exact_angle_deg,
                              contact.separation_deg,
                              1e-9) ||
                    !near_abs(contact.orb_deg,
                              0.0, 1e-9)) {
                    valid = false;
                }
            }
            if (!valid) {
                std::puts(
                    "midpoint dial 22.5 position/contact mismatch");
                ++failures;
            }
            bool exact_picture = false;
            for (const auto& entry :
                 twenty_two->midpoint_tree) {
                for (const auto& picture :
                     entry.pictures) {
                    if (picture.focus ==
                            ChartPoint::Moon &&
                        picture.first == ChartPoint::Sun &&
                        picture.second ==
                            ChartPoint::Mercury &&
                        near_abs(picture.exact_angle_deg,
                                 0.0, 1e-9) &&
                        near_abs(picture.orb_deg,
                                 0.0, 1e-9)) {
                        exact_picture = true;
                    }
                }
            }
            if (!exact_picture) {
                std::puts(
                    "midpoint dial 22.5 tree mismatch");
                ++failures;
            }
        }

        failures += expect_error(
            "midpoint dial invalid kind",
            qizheng::western::midpoint_dial(
                chart,
                static_cast<MidpointDialKind>(99)));
        MidpointDialOptions negative_orb;
        negative_orb.orb_deg = -0.1;
        failures += expect_error(
            "midpoint dial negative orb",
            qizheng::western::midpoint_dial(
                chart,
                MidpointDialKind::FortyFive,
                negative_orb));
        MidpointDialOptions non_finite_orb;
        non_finite_orb.orb_deg = std::nan("");
        failures += expect_error(
            "midpoint dial non-finite orb",
            qizheng::western::midpoint_dial(
                chart,
                MidpointDialKind::FortyFive,
                non_finite_orb));
        auto missing_body = chart;
        missing_body.bodies[0].body = Body::Earth;
        failures += expect_error(
            "midpoint dial missing body",
            qizheng::western::midpoint_dial(
                missing_body,
                MidpointDialKind::FortyFive));
        auto non_finite_longitude = chart;
        non_finite_longitude.bodies[2].ecliptic
            .longitude_deg = std::nan("");
        failures += expect_error(
            "midpoint dial non-finite longitude",
            qizheng::western::midpoint_dial(
                non_finite_longitude,
                MidpointDialKind::TwentyTwoPointFive));
        auto non_finite_angle = chart;
        non_finite_angle.angles.ascendant_deg =
            std::nan("");
        failures += expect_error(
            "midpoint dial non-finite angle",
            qizheng::western::midpoint_dial(
                non_finite_angle,
                MidpointDialKind::FortyFive));
        auto non_finite_latitude = chart;
        non_finite_latitude.bodies[0].ecliptic
            .latitude_deg = std::nan("");
        if (!qizheng::western::midpoint_dial(
                non_finite_latitude,
                MidpointDialKind::FortyFive)) {
            std::puts(
                "midpoint dial should not require body latitudes");
            ++failures;
        }
        auto non_finite_houses = chart;
        for (double& cusp :
             non_finite_houses.houses.cusp_longitudes_deg) {
            cusp = std::nan("");
        }
        if (!qizheng::western::midpoint_dial(
                non_finite_houses,
                MidpointDialKind::FortyFive)) {
            std::puts(
                "midpoint dial should not require house cusps");
            ++failures;
        }
    }

    {
        using qizheng::Body;
        using qizheng::western::AspectPatternKind;
        using qizheng::western::AspectPatternOptions;
        using qizheng::western::AspectPatternSet;
        using qizheng::western::ZodiacSign;

        const qizheng::western::ChartRequest pattern_request{
            2451545.0, 2451545.0, 2451545.0,
            qizheng::GeoLocation{0.0, 0.0}};
        constexpr std::array<Body, 10> kPatternBodies = {
            Body::Sun,     Body::Moon,   Body::Mercury,
            Body::Venus,   Body::Mars,   Body::Jupiter,
            Body::Saturn,  Body::Uranus, Body::Neptune,
            Body::Pluto,
        };
        const auto make_pattern_chart =
            [&](const std::array<double, 10>& longitudes) {
                qizheng::western::Chart chart{
                    pattern_request,
                    qizheng::EarthOrientation{},
                    qizheng::western::Angles{},
                    qizheng::western::HouseCusps{}, {}, {}};
                for (std::size_t index = 0;
                     index < kPatternBodies.size(); ++index) {
                    chart.bodies[index].body =
                        kPatternBodies[index];
                    chart.bodies[index]
                        .ecliptic.longitude_deg =
                        longitudes[index];
                    chart.bodies[index]
                        .ecliptic.latitude_deg = 0.0;
                }
                return chart;
            };
        const auto count_kind =
            [](const AspectPatternSet& set,
               AspectPatternKind kind) {
                std::size_t count = 0;
                for (const auto& pattern : set.patterns) {
                    if (pattern.kind == kind) {
                        ++count;
                    }
                }
                return count;
            };
        const auto has_pattern =
            [](const AspectPatternSet& set,
               AspectPatternKind kind,
               const std::vector<Body>& expected) {
                for (const auto& pattern : set.patterns) {
                    if (pattern.kind == kind &&
                        pattern.bodies == expected) {
                        return true;
                    }
                }
                return false;
            };
        AspectPatternOptions aspect_only;
        aspect_only.min_stellium_bodies = 10;

        const std::array<double, 10> kGrandTrine = {
            0.0, 120.0, 240.0, 10.0, 10.0,
            10.0, 10.0, 10.0, 10.0, 10.0,
        };
        const auto grand_trine =
            qizheng::western::aspect_patterns(
                make_pattern_chart(kGrandTrine),
                aspect_only);
        if (!grand_trine) {
            std::fprintf(
                stderr, "aspect pattern grand trine: %s\n",
                grand_trine.error().c_str());
            ++failures;
        } else if (
            grand_trine->body_count != 10 ||
            !near_abs(
                grand_trine->options.sextile_orb_deg,
                5.0, 0.0) ||
            !near_abs(
                grand_trine->options.square_orb_deg,
                6.0, 0.0) ||
            !near_abs(
                grand_trine->options.trine_orb_deg,
                6.0, 0.0) ||
            !near_abs(
                grand_trine->options
                    .opposition_orb_deg,
                6.0, 0.0) ||
            !near_abs(
                grand_trine->options.quincunx_orb_deg,
                3.0, 0.0) ||
            !near_abs(
                grand_trine->options
                    .sesquiquadrate_orb_deg,
                2.0, 0.0) ||
            grand_trine->options
                    .min_stellium_bodies != 10 ||
            count_kind(
                *grand_trine,
                AspectPatternKind::GrandTrine) != 1 ||
            !has_pattern(
                *grand_trine,
                AspectPatternKind::GrandTrine,
                {Body::Sun, Body::Moon,
                 Body::Mercury})) {
            std::puts(
                "aspect pattern grand trine "
                "mismatch");
            ++failures;
        }

        const std::array<double, 10> kTSquare = {
            0.0, 180.0, 90.0, 10.0, 10.0,
            10.0, 10.0, 10.0, 10.0, 10.0,
        };
        const auto t_square =
            qizheng::western::aspect_patterns(
                make_pattern_chart(kTSquare),
                aspect_only);
        if (!t_square ||
            count_kind(
                *t_square,
                AspectPatternKind::TSquare) != 1 ||
            !has_pattern(
                *t_square,
                AspectPatternKind::TSquare,
                {Body::Sun, Body::Moon,
                 Body::Mercury})) {
            std::puts(
                "aspect pattern T square mismatch");
            ++failures;
        }

        const std::array<double, 10> kYod = {
            0.0, 60.0, 210.0, 100.0, 100.0,
            100.0, 100.0, 100.0, 100.0, 100.0,
        };
        const auto yod =
            qizheng::western::aspect_patterns(
                make_pattern_chart(kYod),
                aspect_only);
        if (!yod ||
            count_kind(
                *yod,
                AspectPatternKind::Yod) != 1 ||
            !has_pattern(
                *yod, AspectPatternKind::Yod,
                {Body::Sun, Body::Moon,
                 Body::Mercury})) {
            std::puts(
                "aspect pattern Yod mismatch");
            ++failures;
        }

        const std::array<double, 10> kKite = {
            0.0, 120.0, 240.0, 180.0, 45.0,
            45.0, 45.0, 45.0, 45.0, 45.0,
        };
        const auto kite =
            qizheng::western::aspect_patterns(
                make_pattern_chart(kKite),
                aspect_only);
        if (!kite ||
            count_kind(
                *kite,
                AspectPatternKind::GrandTrine) != 1 ||
            count_kind(
                *kite,
                AspectPatternKind::Kite) != 1 ||
            !has_pattern(
                *kite, AspectPatternKind::Kite,
                {Body::Venus, Body::Sun,
                 Body::Moon, Body::Mercury})) {
            std::puts(
                "aspect pattern kite mismatch");
            ++failures;
        }

        const std::array<double, 10> kMysticRectangle = {
            0.0, 60.0, 180.0, 240.0, 45.0,
            45.0, 45.0, 45.0, 45.0, 45.0,
        };
        const auto mystic =
            qizheng::western::aspect_patterns(
                make_pattern_chart(kMysticRectangle),
                aspect_only);
        if (!mystic ||
            count_kind(
                *mystic,
                AspectPatternKind::MysticRectangle) !=
                1 ||
            count_kind(
                *mystic,
                AspectPatternKind::GrandCross) != 0 ||
            !has_pattern(
                *mystic,
                AspectPatternKind::MysticRectangle,
                {Body::Sun, Body::Mercury,
                 Body::Moon, Body::Venus})) {
            std::puts(
                "aspect pattern mystic rectangle "
                "mismatch");
            ++failures;
        }

        const std::array<double, 10> kGrandCross = {
            0.0, 90.0, 180.0, 270.0, 45.0,
            45.0, 45.0, 45.0, 45.0, 45.0,
        };
        const auto grand_cross =
            qizheng::western::aspect_patterns(
                make_pattern_chart(kGrandCross),
                aspect_only);
        if (!grand_cross ||
            count_kind(
                *grand_cross,
                AspectPatternKind::GrandCross) != 1 ||
            count_kind(
                *grand_cross,
                AspectPatternKind::TSquare) != 4 ||
            count_kind(
                *grand_cross,
                AspectPatternKind::MysticRectangle) !=
                0 ||
            !has_pattern(
                *grand_cross,
                AspectPatternKind::GrandCross,
                {Body::Sun, Body::Mercury,
                 Body::Moon, Body::Venus})) {
            std::puts(
                "aspect pattern grand cross "
                "mismatch");
            ++failures;
        } else {
            bool sorted = true;
            for (std::size_t index = 1;
                 index < grand_cross->patterns.size();
                 ++index) {
                if (grand_cross->patterns[index - 1]
                        .kind >
                    grand_cross->patterns[index]
                        .kind) {
                    sorted = false;
                    break;
                }
            }
            if (!sorted) {
                std::puts(
                    "aspect pattern result order "
                    "mismatch");
                ++failures;
            }
        }

        const std::array<double, 10> kCradle = {
            0.0, 60.0, 120.0, 180.0, 45.0,
            45.0, 45.0, 45.0, 45.0, 45.0,
        };
        const auto cradle =
            qizheng::western::aspect_patterns(
                make_pattern_chart(kCradle),
                aspect_only);
        if (!cradle ||
            count_kind(
                *cradle,
                AspectPatternKind::Cradle) != 1 ||
            !has_pattern(
                *cradle, AspectPatternKind::Cradle,
                {Body::Sun, Body::Venus,
                 Body::Moon, Body::Mercury})) {
            std::puts(
                "aspect pattern cradle mismatch");
            ++failures;
        }

        const std::array<double, 10> kGrandSextile = {
            0.0, 60.0, 120.0, 180.0, 240.0,
            300.0, 45.0, 45.0, 45.0, 45.0,
        };
        const auto grand_sextile =
            qizheng::western::aspect_patterns(
                make_pattern_chart(kGrandSextile),
                aspect_only);
        if (!grand_sextile ||
            count_kind(
                *grand_sextile,
                AspectPatternKind::GrandSextile) != 1 ||
            !has_pattern(
                *grand_sextile,
                AspectPatternKind::GrandSextile,
                {Body::Sun, Body::Moon,
                 Body::Mercury, Body::Venus,
                 Body::Mars, Body::Jupiter})) {
            std::puts(
                "aspect pattern grand sextile "
                "mismatch");
            ++failures;
        }

        const std::array<double, 10> kOffCradle = {
            0.0, 60.0, 127.0, 180.0, 45.0,
            45.0, 45.0, 45.0, 45.0, 45.0,
        };
        const auto default_off_cradle =
            qizheng::western::aspect_patterns(
                make_pattern_chart(kOffCradle),
                aspect_only);
        AspectPatternOptions wide_cradle = aspect_only;
        wide_cradle.sextile_orb_deg = 8.0;
        wide_cradle.trine_orb_deg = 8.0;
        const auto wide_off_cradle =
            qizheng::western::aspect_patterns(
                make_pattern_chart(kOffCradle),
                wide_cradle);
        if (!default_off_cradle ||
            count_kind(
                *default_off_cradle,
                AspectPatternKind::Cradle) != 0 ||
            !wide_off_cradle ||
            count_kind(
                *wide_off_cradle,
                AspectPatternKind::Cradle) != 1) {
            std::puts(
                "aspect pattern cradle orb mismatch");
            ++failures;
        }

        const std::array<double, 10>
            kOffGrandSextile = {
                0.0, 60.0, 120.0, 180.0, 240.0,
                306.0, 45.0, 45.0, 45.0, 45.0,
            };
        const auto default_off_grand_sextile =
            qizheng::western::aspect_patterns(
                make_pattern_chart(kOffGrandSextile),
                aspect_only);
        AspectPatternOptions wide_sextile = aspect_only;
        wide_sextile.sextile_orb_deg = 6.0;
        const auto wide_off_grand_sextile =
            qizheng::western::aspect_patterns(
                make_pattern_chart(kOffGrandSextile),
                wide_sextile);
        if (!default_off_grand_sextile ||
            count_kind(
                *default_off_grand_sextile,
                AspectPatternKind::GrandSextile) != 0 ||
            !wide_off_grand_sextile ||
            count_kind(
                *wide_off_grand_sextile,
                AspectPatternKind::GrandSextile) != 1) {
            std::puts(
                "aspect pattern grand sextile orb "
                "mismatch");
            ++failures;
        }

        const std::array<double, 10> kSextileChain = {
            0.0, 65.0, 130.0, 185.0, 45.0,
            45.0, 45.0, 45.0, 45.0, 45.0,
        };
        const auto sextile_chain_only =
            qizheng::western::aspect_patterns(
                make_pattern_chart(kSextileChain),
                aspect_only);
        if (!sextile_chain_only ||
            count_kind(
                *sextile_chain_only,
                AspectPatternKind::SextileChain) !=
                1 ||
            count_kind(
                *sextile_chain_only,
                AspectPatternKind::Cradle) != 0 ||
            !has_pattern(
                *sextile_chain_only,
                AspectPatternKind::SextileChain,
                {Body::Sun, Body::Moon,
                 Body::Mercury, Body::Venus})) {
            std::puts(
                "aspect pattern sextile chain "
                "mismatch");
            ++failures;
        }
        if (cradle &&
            (count_kind(
                 *cradle,
                 AspectPatternKind::SextileChain) !=
                 1 ||
             !has_pattern(
                 *cradle,
                 AspectPatternKind::SextileChain,
                 {Body::Sun, Body::Moon,
                  Body::Mercury, Body::Venus}))) {
            std::puts(
                "aspect pattern cradle sextile chain "
                "overlap mismatch");
            ++failures;
        }

        const std::array<double, 10>
            kOffSextileChain = {
                0.0, 66.0, 131.0, 185.0, 45.0,
                45.0, 45.0, 45.0, 45.0, 45.0,
            };
        const auto default_off_sextile_chain =
            qizheng::western::aspect_patterns(
                make_pattern_chart(kOffSextileChain),
                aspect_only);
        AspectPatternOptions wide_sextile_chain =
            aspect_only;
        wide_sextile_chain.sextile_orb_deg = 6.0;
        const auto wide_off_sextile_chain =
            qizheng::western::aspect_patterns(
                make_pattern_chart(kOffSextileChain),
                wide_sextile_chain);
        if (!default_off_sextile_chain ||
            count_kind(
                *default_off_sextile_chain,
                AspectPatternKind::SextileChain) !=
                0 ||
            !wide_off_sextile_chain ||
            count_kind(
                *wide_off_sextile_chain,
                AspectPatternKind::SextileChain) !=
                1) {
            std::puts(
                "aspect pattern sextile chain orb "
                "mismatch");
            ++failures;
        }

        const std::array<double, 10>
            kMinorGrandTrine = {
                0.0, 120.0, 60.0, 45.0, 45.0,
                45.0, 45.0, 45.0, 45.0, 45.0,
            };
        const auto minor_grand_trine =
            qizheng::western::aspect_patterns(
                make_pattern_chart(kMinorGrandTrine),
                aspect_only);
        if (!minor_grand_trine ||
            count_kind(
                *minor_grand_trine,
                AspectPatternKind::MinorGrandTrine) !=
                1 ||
            !has_pattern(
                *minor_grand_trine,
                AspectPatternKind::MinorGrandTrine,
                {Body::Sun, Body::Moon,
                 Body::Mercury})) {
            std::puts(
                "aspect pattern minor grand trine "
                "mismatch");
            ++failures;
        }

        const std::array<double, 10> kWedge = {
            0.0, 180.0, 60.0, 45.0, 45.0,
            45.0, 45.0, 45.0, 45.0, 45.0,
        };
        const auto wedge =
            qizheng::western::aspect_patterns(
                make_pattern_chart(kWedge),
                aspect_only);
        if (!wedge ||
            count_kind(
                *wedge,
                AspectPatternKind::Wedge) != 1 ||
            !has_pattern(
                *wedge, AspectPatternKind::Wedge,
                {Body::Sun, Body::Moon,
                 Body::Mercury})) {
            std::puts(
                "aspect pattern wedge mismatch");
            ++failures;
        }

        const std::array<double, 10>
            kBoomerangYod = {
                0.0, 60.0, 210.0, 30.0, 45.0,
                45.0, 45.0, 45.0, 45.0, 45.0,
            };
        const auto boomerang_yod =
            qizheng::western::aspect_patterns(
                make_pattern_chart(kBoomerangYod),
                aspect_only);
        if (!boomerang_yod ||
            count_kind(
                *boomerang_yod,
                AspectPatternKind::BoomerangYod) !=
                1 ||
            !has_pattern(
                *boomerang_yod,
                AspectPatternKind::BoomerangYod,
                {Body::Sun, Body::Moon,
                 Body::Mercury, Body::Venus})) {
            std::puts(
                "aspect pattern boomerang Yod "
                "mismatch");
            ++failures;
        }

        const std::array<double, 10>
            kThorHammer = {
                0.0, 90.0, 225.0, 45.0, 45.0,
                45.0, 45.0, 45.0, 45.0, 45.0,
            };
        const auto thor_hammer =
            qizheng::western::aspect_patterns(
                make_pattern_chart(kThorHammer),
                aspect_only);
        if (!thor_hammer ||
            count_kind(
                *thor_hammer,
                AspectPatternKind::ThorHammer) !=
                1 ||
            !has_pattern(
                *thor_hammer,
                AspectPatternKind::ThorHammer,
                {Body::Sun, Body::Moon,
                 Body::Mercury})) {
            std::puts(
                "aspect pattern thor hammer "
                "mismatch");
            ++failures;
        }

        const std::array<double, 10>
            kOffThorHammer = {
                0.0, 90.0, 228.0, 45.0, 45.0,
                45.0, 45.0, 45.0, 45.0, 45.0,
            };
        const auto default_off_thor =
            qizheng::western::aspect_patterns(
                make_pattern_chart(kOffThorHammer),
                aspect_only);
        AspectPatternOptions wide_thor = aspect_only;
        wide_thor.sesquiquadrate_orb_deg = 3.0;
        const auto wide_off_thor =
            qizheng::western::aspect_patterns(
                make_pattern_chart(kOffThorHammer),
                wide_thor);
        if (!default_off_thor ||
            count_kind(
                *default_off_thor,
                AspectPatternKind::ThorHammer) !=
                0 ||
            !wide_off_thor ||
            count_kind(
                *wide_off_thor,
                AspectPatternKind::ThorHammer) !=
                1) {
            std::puts(
                "aspect pattern thor hammer orb "
                "mismatch");
            ++failures;
        }

        const std::array<double, 10> kStellium = {
            10.0, 15.0, 20.0, 50.0, 110.0,
            170.0, 230.0, 290.0, 320.0, 340.0,
        };
        const auto stellium =
            qizheng::western::aspect_patterns(
                make_pattern_chart(kStellium));
        if (!stellium) {
            std::fprintf(
                stderr, "aspect pattern stellium: %s\n",
                stellium.error().c_str());
            ++failures;
        } else {
            std::size_t count = 0;
            bool found_sign = false;
            for (const auto& pattern :
                 stellium->patterns) {
                if (pattern.kind !=
                    AspectPatternKind::Stellium) {
                    continue;
                }
                ++count;
                if (pattern.sign ==
                        ZodiacSign::Aries &&
                    pattern.bodies ==
                        std::vector<Body>{
                            Body::Sun, Body::Moon,
                            Body::Mercury}) {
                    found_sign = true;
                }
            }
            if (count != 1 || !found_sign) {
                std::puts(
                    "aspect pattern stellium "
                    "mismatch");
                ++failures;
            }
        }
        std::array<double, 10> boundary_stellium =
            kStellium;
        boundary_stellium[0] = -1e-16;
        const auto normalized_stellium =
            qizheng::western::aspect_patterns(
                make_pattern_chart(boundary_stellium));
        if (!normalized_stellium) {
            std::fprintf(
                stderr,
                "aspect pattern normalized stellium: "
                "%s\n",
                normalized_stellium.error().c_str());
            ++failures;
        } else {
            bool found_boundary = false;
            for (const auto& pattern :
                 normalized_stellium->patterns) {
                if (pattern.kind ==
                        AspectPatternKind::Stellium &&
                    pattern.sign ==
                        ZodiacSign::Aries &&
                    pattern.bodies ==
                        std::vector<Body>{
                            Body::Sun, Body::Moon,
                            Body::Mercury}) {
                    found_boundary = true;
                    break;
                }
            }
            if (!found_boundary) {
                std::puts(
                    "aspect pattern normalized stellium "
                    "mismatch");
                ++failures;
            }
        }
        AspectPatternOptions four_stellium;
        four_stellium.min_stellium_bodies = 4;
        const auto no_four_stellium =
            qizheng::western::aspect_patterns(
                make_pattern_chart(kStellium),
                four_stellium);
        if (!no_four_stellium ||
            count_kind(
                *no_four_stellium,
                AspectPatternKind::Stellium) != 0) {
            std::puts(
                "aspect pattern min stellium bodies "
                "mismatch");
            ++failures;
        }

        const std::array<double, 10> kOffTrine = {
            0.0, 128.0, 240.0, 10.0, 10.0,
            10.0, 10.0, 10.0, 10.0, 10.0,
        };
        const auto default_off_trine =
            qizheng::western::aspect_patterns(
                make_pattern_chart(kOffTrine),
                aspect_only);
        AspectPatternOptions wide_trine = aspect_only;
        wide_trine.trine_orb_deg = 8.0;
        const auto wide_off_trine =
            qizheng::western::aspect_patterns(
                make_pattern_chart(kOffTrine),
                wide_trine);
        if (!default_off_trine ||
            count_kind(
                *default_off_trine,
                AspectPatternKind::GrandTrine) != 0 ||
            !wide_off_trine ||
            count_kind(
                *wide_off_trine,
                AspectPatternKind::GrandTrine) != 1) {
            std::puts(
                "aspect pattern trine orb mismatch");
            ++failures;
        }

        const std::array<double, 10> kOffSquare = {
            0.0, 180.0, 98.0, 10.0, 10.0,
            10.0, 10.0, 10.0, 10.0, 10.0,
        };
        const auto default_off_square =
            qizheng::western::aspect_patterns(
                make_pattern_chart(kOffSquare),
                aspect_only);
        AspectPatternOptions wide_square = aspect_only;
        wide_square.square_orb_deg = 8.0;
        const auto wide_off_square =
            qizheng::western::aspect_patterns(
                make_pattern_chart(kOffSquare),
                wide_square);
        if (!default_off_square ||
            count_kind(
                *default_off_square,
                AspectPatternKind::TSquare) != 0 ||
            !wide_off_square ||
            count_kind(
                *wide_off_square,
                AspectPatternKind::TSquare) != 1) {
            std::puts(
                "aspect pattern square orb mismatch");
            ++failures;
        }

        const std::array<double, 10> kOffYod = {
            0.0, 60.0, 214.0, 100.0, 100.0,
            100.0, 100.0, 100.0, 100.0, 100.0,
        };
        const auto default_off_yod =
            qizheng::western::aspect_patterns(
                make_pattern_chart(kOffYod),
                aspect_only);
        AspectPatternOptions wide_quincunx = aspect_only;
        wide_quincunx.quincunx_orb_deg = 4.0;
        const auto wide_off_yod =
            qizheng::western::aspect_patterns(
                make_pattern_chart(kOffYod),
                wide_quincunx);
        if (!default_off_yod ||
            count_kind(
                *default_off_yod,
                AspectPatternKind::Yod) != 0 ||
            !wide_off_yod ||
            count_kind(
                *wide_off_yod,
                AspectPatternKind::Yod) != 1) {
            std::puts(
                "aspect pattern quincunx orb "
                "mismatch");
            ++failures;
        }

        auto isolated_chart =
            make_pattern_chart(kGrandTrine);
        isolated_chart.angles
            .ascendant_deg = std::nan("");
        isolated_chart.bodies[0]
            .ecliptic.latitude_deg = std::nan("");
        if (!qizheng::western::aspect_patterns(
                isolated_chart, aspect_only)) {
            std::puts(
                "aspect patterns should only require "
                "body longitudes");
            ++failures;
        }

        constexpr std::array<AspectPatternKind, 14>
            kPatternKinds = {
                AspectPatternKind::GrandTrine,
                AspectPatternKind::TSquare,
                AspectPatternKind::GrandCross,
                AspectPatternKind::Yod,
                AspectPatternKind::Kite,
                AspectPatternKind::MysticRectangle,
                AspectPatternKind::Stellium,
                AspectPatternKind::Cradle,
                AspectPatternKind::GrandSextile,
                AspectPatternKind::SextileChain,
                AspectPatternKind::MinorGrandTrine,
                AspectPatternKind::Wedge,
                AspectPatternKind::BoomerangYod,
                AspectPatternKind::ThorHammer,
            };
        constexpr std::array<std::string_view, 14>
            kPatternNames = {
                "大三角", "T 三角", "大十字",
                "Yod", "风筝", "神秘矩形", "星群",
                "摇篮", "大六合", "六合链",
                "小三角", "楔形", "回旋镖 Yod",
                "雷神之锤",
            };
        for (std::size_t index = 0;
             index < kPatternKinds.size();
             ++index) {
            if (qizheng::western::aspect_pattern_name(
                    kPatternKinds[index]) !=
                kPatternNames[index]) {
                std::fprintf(
                    stderr,
                    "aspect pattern name %zu "
                    "mismatch\n",
                    index);
                ++failures;
            }
        }
        if (!qizheng::western::aspect_pattern_name(
                 static_cast<AspectPatternKind>(99))
                 .empty()) {
            std::puts(
                "unknown aspect pattern name should "
                "be empty");
            ++failures;
        }

        AspectPatternOptions negative_pattern_orb;
        negative_pattern_orb.trine_orb_deg = -0.1;
        failures += expect_error(
            "aspect pattern negative orb",
            qizheng::western::aspect_patterns(
                make_pattern_chart(kGrandTrine),
                negative_pattern_orb));
        AspectPatternOptions non_finite_pattern_orb;
        non_finite_pattern_orb.sextile_orb_deg =
            std::nan("");
        failures += expect_error(
            "aspect pattern non-finite orb",
            qizheng::western::aspect_patterns(
                make_pattern_chart(kGrandTrine),
                non_finite_pattern_orb));
        AspectPatternOptions negative_sesquiquadrate;
        negative_sesquiquadrate
            .sesquiquadrate_orb_deg = -0.1;
        failures += expect_error(
            "aspect pattern negative sesquiquadrate orb",
            qizheng::western::aspect_patterns(
                make_pattern_chart(kGrandTrine),
                negative_sesquiquadrate));
        AspectPatternOptions small_stellium;
        small_stellium.min_stellium_bodies = 2;
        failures += expect_error(
            "aspect pattern small stellium minimum",
            qizheng::western::aspect_patterns(
                make_pattern_chart(kStellium),
                small_stellium));
        AspectPatternOptions large_stellium;
        large_stellium.min_stellium_bodies = 11;
        failures += expect_error(
            "aspect pattern large stellium minimum",
            qizheng::western::aspect_patterns(
                make_pattern_chart(kStellium),
                large_stellium));
        std::array<double, 10> non_finite_pattern_lons =
            kGrandTrine;
        non_finite_pattern_lons[4] = std::nan("");
        failures += expect_error(
            "aspect pattern non-finite longitude",
            qizheng::western::aspect_patterns(
                make_pattern_chart(
                    non_finite_pattern_lons),
                aspect_only));
    }

    for (const auto& reference : kOrientationReference) {
        const auto orientation =
            qizheng::earth_orientation(reference.jd_ut1, reference.jd_tt);
        if (!orientation) {
            std::fprintf(stderr, "%s: %s\n", reference.label,
                         orientation.error().c_str());
            ++failures;
            continue;
        }
        if (!near_abs(orientation->gmst_deg, reference.gmst_deg,
                      1e-6) ||
            !near_abs(orientation->gast_deg, reference.gast_deg,
                      1e-6) ||
            !near_abs(orientation->true_obliquity_deg,
                      reference.true_obliquity_deg, 1e-6)) {
            std::fprintf(stderr,
                         "%s orientation mismatch: GMST %.12f, "
                         "GAST %.12f, obliquity %.12f\n",
                         reference.label, orientation->gmst_deg,
                         orientation->gast_deg,
                         orientation->true_obliquity_deg);
            ++failures;
        }
    }

    const auto sample =
        qizheng::earth_orientation(2460889.0000007767,
                                   2460889.0008007409);
    if (!sample) {
        std::fprintf(stderr, "sample orientation: %s\n",
                     sample.error().c_str());
        return 1;
    }
    const qizheng::GeoLocation beijing{39.9042, 116.4074};
    const auto& beijing_reference = kHouseReference[1];
    const double beijing_last =
        qizheng::local_apparent_sidereal_time_deg(sample->gast_deg,
                                                  beijing);
    if (!near_angle(beijing_last,
                    normalize_degrees(130.350869892797391 + 116.4074),
                    1e-5) ||
        !near_angle(
            qizheng::local_apparent_sidereal_time_deg(
                -10.0, qizheng::GeoLocation{0.0, 350.0}),
            340.0, 1e-12)) {
        std::printf("local sidereal time mismatch\n");
        ++failures;
    }

    for (std::size_t reference_index = 0;
         reference_index < std::size(kHouseReference);
         ++reference_index) {
        const auto& reference = kHouseReference[reference_index];
        const auto orientation = qizheng::earth_orientation(
            reference.jd_ut1, reference.jd_tt);
        if (!orientation) {
            std::fprintf(stderr, "%s orientation: %s\n",
                         reference.label, orientation.error().c_str());
            ++failures;
            continue;
        }
        const qizheng::GeoLocation location{reference.latitude_deg,
                                            reference.longitude_deg};
        const double last = qizheng::local_apparent_sidereal_time_deg(
            orientation->gast_deg, location);

        const auto angles = qizheng::western::angles(
            last, orientation->true_obliquity_deg,
            reference.latitude_deg);
        if (!angles) {
            std::fprintf(stderr, "%s angles: %s\n", reference.label,
                         angles.error().c_str());
            ++failures;
        } else if (!near_angle(angles->ascendant_deg,
                               reference.ascendant_deg, 1e-4) ||
                   !near_angle(angles->midheaven_deg,
                               reference.midheaven_deg, 1e-4)) {
            std::fprintf(stderr,
                         "%s angles mismatch: asc %.12f (want %.12f), "
                         "mc %.12f (want %.12f)\n",
                         reference.label, angles->ascendant_deg,
                         reference.ascendant_deg,
                         angles->midheaven_deg,
                         reference.midheaven_deg);
            ++failures;
        }

        const auto placidus = qizheng::western::house_cusps(
            qizheng::western::HouseSystem::Placidus, last,
            orientation->true_obliquity_deg, reference.latitude_deg);
        if (!placidus) {
            std::fprintf(stderr, "%s Placidus: %s\n", reference.label,
                         placidus.error().c_str());
            ++failures;
        } else {
            for (std::size_t index = 0;
                 index < reference.placidus_cusps_deg.size(); ++index) {
                if (!near_angle(
                        placidus->cusp_longitudes_deg[index],
                        reference.placidus_cusps_deg[index], 1e-4)) {
                    std::fprintf(
                        stderr,
                        "%s Placidus cusp %zu mismatch: %.12f "
                        "(want %.12f)\n",
                        reference.label, index + 1,
                        placidus->cusp_longitudes_deg[index],
                        reference.placidus_cusps_deg[index]);
                    ++failures;
                }
            }
        }

        const auto whole_sign = qizheng::western::house_cusps(
            qizheng::western::HouseSystem::WholeSign, last,
            orientation->true_obliquity_deg, reference.latitude_deg);
        if (!whole_sign) {
            std::fprintf(stderr, "%s whole sign: %s\n",
                         reference.label, whole_sign.error().c_str());
            ++failures;
        } else {
            const double sign_start =
                std::floor(reference.ascendant_deg / 30.0) * 30.0;
            for (std::size_t index = 0; index < 12; ++index) {
                const double expected = normalize_degrees(
                    sign_start + 30.0 * static_cast<double>(index));
                if (!near_angle(
                        whole_sign->cusp_longitudes_deg[index],
                        expected, 1e-9)) {
                    std::fprintf(
                        stderr,
                        "%s whole sign cusp %zu mismatch\n",
                        reference.label, index + 1);
                    ++failures;
                }
            }
        }

        for (const auto& additional : kAdditionalHouseReference) {
            const auto cusps = qizheng::western::house_cusps(
                additional.system, last,
                orientation->true_obliquity_deg,
                reference.latitude_deg);
            if (!cusps) {
                std::fprintf(stderr, "%s %s: %s\n", reference.label,
                             additional.label, cusps.error().c_str());
                ++failures;
                continue;
            }
            for (std::size_t index = 0;
                 index < qizheng::western::kHouseCount; ++index) {
                if (!near_angle(
                        cusps->cusp_longitudes_deg[index],
                        additional.cusps_deg[reference_index][index],
                        1e-4)) {
                    std::fprintf(
                        stderr,
                        "%s %s cusp %zu mismatch: %.12f "
                        "(want %.12f)\n",
                        reference.label, additional.label, index + 1,
                        cusps->cusp_longitudes_deg[index],
                        additional.cusps_deg[reference_index][index]);
                    ++failures;
                }
            }
        }
    }

    {
        using qizheng::western::HouseSystem;
        const auto& reference = kHouseReference[0];
        const auto orientation =
            qizheng::earth_orientation(
                reference.jd_ut1, reference.jd_tt);
        if (!orientation) {
            std::fprintf(
                stderr,
                "new house system orientation: %s\n",
                orientation.error().c_str());
            ++failures;
        } else {
            const double last =
                qizheng::local_apparent_sidereal_time_deg(
                    orientation->gast_deg,
                    qizheng::GeoLocation{
                        reference.latitude_deg,
                        reference.longitude_deg});
            const double obliquity =
                orientation->true_obliquity_deg;
            const auto angles = qizheng::western::angles(
                last, obliquity,
                reference.latitude_deg);
            if (!angles) {
                std::fprintf(stderr,
                             "new house system angles: %s\n",
                             angles.error().c_str());
                ++failures;
            } else {
                const auto vehlow =
                    qizheng::western::house_cusps(
                        HouseSystem::Vehlow, last,
                        obliquity,
                        reference.latitude_deg);
                if (!vehlow) {
                    std::fprintf(stderr, "Vehlow: %s\n",
                                 vehlow.error().c_str());
                    ++failures;
                } else {
                    const double start =
                        normalize_degrees(
                            angles->ascendant_deg -
                            15.0);
                    bool valid = true;
                    for (std::size_t index = 0;
                         index < qizheng::western::
                                     kHouseCount;
                         ++index) {
                        if (!near_angle(
                                vehlow
                                    ->cusp_longitudes_deg
                                        [index],
                                normalize_degrees(
                                    start +
                                    30.0 *
                                        static_cast<double>(
                                            index)),
                                1e-9)) {
                            valid = false;
                        }
                    }
                    if (!valid) {
                        std::puts(
                            "Vehlow property mismatch");
                        ++failures;
                    }
                }
                const auto meridian =
                    qizheng::western::house_cusps(
                        HouseSystem::Meridian, last,
                        obliquity,
                        reference.latitude_deg);
                const auto meridian_south =
                    qizheng::western::house_cusps(
                        HouseSystem::Meridian, last,
                        obliquity, -60.0);
                if (!meridian || !meridian_south) {
                    std::fprintf(
                        stderr, "Meridian: %s\n",
                        meridian
                            ? meridian_south
                                  .error()
                                  .c_str()
                            : meridian.error().c_str());
                    ++failures;
                } else {
                    bool same = true;
                    for (std::size_t index = 0;
                         index < qizheng::western::
                                     kHouseCount;
                         ++index) {
                        if (!near_angle(
                                meridian
                                    ->cusp_longitudes_deg
                                        [index],
                                meridian_south
                                    ->cusp_longitudes_deg
                                        [index],
                                1e-12)) {
                            same = false;
                        }
                    }
                    if (!same ||
                        !near_angle(
                            meridian
                                ->cusp_longitudes_deg[9],
                            angles->midheaven_deg,
                            1e-9) ||
                        !near_angle(
                            meridian
                                ->cusp_longitudes_deg[3],
                            normalize_degrees(
                                angles->midheaven_deg +
                                180.0),
                            1e-9)) {
                        std::puts(
                            "Meridian property mismatch");
                        ++failures;
                    }
                }
                const auto vehlow_polar =
                    qizheng::western::house_cusps(
                        HouseSystem::Vehlow, last,
                        obliquity, 89.0);
                const auto meridian_polar =
                    qizheng::western::house_cusps(
                        HouseSystem::Meridian, last,
                        obliquity, 89.0);
                if (!vehlow_polar ||
                    !meridian_polar) {
                    std::puts(
                        "new house systems at 89N failed");
                    ++failures;
                }
            }
        }
    }

    constexpr std::array<std::string_view, 12> kSignNames = {
        "白羊", "金牛", "双子", "巨蟹", "狮子", "处女",
        "天秤", "天蝎", "射手", "摩羯", "水瓶", "双鱼",
    };
    constexpr std::array<std::string_view, 12> kSignIds = {
        "aries",   "taurus",  "gemini",   "cancer",
        "leo",     "virgo",   "libra",    "scorpio",
        "sagittarius", "capricorn", "aquarius", "pisces",
    };
    for (std::size_t index = 0; index < kSignNames.size(); ++index) {
        const auto sign =
            static_cast<qizheng::western::ZodiacSign>(index);
        if (qizheng::western::zodiac_sign_name(sign) !=
                kSignNames[index] ||
            qizheng::western::zodiac_sign_id(sign) != kSignIds[index]) {
            std::fprintf(stderr, "zodiac sign %zu name mismatch\n",
                         index);
            ++failures;
        }
    }
    if (!qizheng::western::zodiac_sign_name(
             static_cast<qizheng::western::ZodiacSign>(99))
             .empty() ||
        !qizheng::western::zodiac_sign_id(
             static_cast<qizheng::western::ZodiacSign>(99))
             .empty() ||
        !qizheng::western::aspect_name(
             static_cast<qizheng::western::AspectKind>(99))
             .empty()) {
        std::puts("zodiac or unknown aspect name mismatch");
        ++failures;
    }
    constexpr std::array<std::string_view, 11> kAspectNames = {
        "合相",   "六合",     "刑相",     "拱相",
        "冲相",   "半六合",   "半刑",     "五分相",
        "补八分相", "补五分相", "梅花相",
    };
    for (std::size_t index = 0; index < kAspectNames.size(); ++index) {
        const auto kind =
            static_cast<qizheng::western::AspectKind>(index);
        if (qizheng::western::aspect_name(kind) !=
            kAspectNames[index]) {
            std::fprintf(stderr, "aspect %zu name mismatch\n", index);
            ++failures;
        }
    }

    struct ZodiacCase {
        double longitude_deg;
        qizheng::western::ZodiacSign sign;
        double degree_in_sign;
    };
    constexpr std::array<ZodiacCase, 9> kZodiacCases = {{
        {0.0, qizheng::western::ZodiacSign::Aries, 0.0},
        {29.5, qizheng::western::ZodiacSign::Aries, 29.5},
        {30.0, qizheng::western::ZodiacSign::Taurus, 0.0},
        {45.5, qizheng::western::ZodiacSign::Taurus, 15.5},
        {193.0, qizheng::western::ZodiacSign::Libra, 13.0},
        {300.0, qizheng::western::ZodiacSign::Aquarius, 0.0},
        {359.5, qizheng::western::ZodiacSign::Pisces, 29.5},
        {-0.5, qizheng::western::ZodiacSign::Pisces, 29.5},
        {720.25, qizheng::western::ZodiacSign::Aries, 0.25},
    }};
    for (const auto& test : kZodiacCases) {
        const auto position =
            qizheng::western::zodiac_position(test.longitude_deg);
        if (!position || position->sign != test.sign ||
            !near_abs(position->degree_in_sign, test.degree_in_sign,
                      1e-12)) {
            std::fprintf(stderr,
                         "zodiac position mismatch at %.3f\n",
                         test.longitude_deg);
            ++failures;
        }
    }

    qizheng::western::HouseCusps beijing_houses;
    beijing_houses.cusp_longitudes_deg =
        beijing_reference.placidus_cusps_deg;
    for (std::size_t index = 0; index < 12; ++index) {
        const auto house = qizheng::western::house_of_longitude(
            beijing_houses, beijing_houses.cusp_longitudes_deg[index]);
        if (!house || *house != index + 1) {
            std::fprintf(stderr, "house boundary %zu mismatch\n",
                         index + 1);
            ++failures;
        }
    }
    constexpr std::array<std::pair<double, std::uint8_t>, 7>
        kHouseSamples = {{
            {42.0, 2},
            {193.0, 8},
            {161.0, 7},
            {94.0, 5},
            {83.0, 4},
            {4.0, 1},
            {300.0, 12},
        }};
    for (const auto& [longitude, expected] : kHouseSamples) {
        const auto house =
            qizheng::western::house_of_longitude(beijing_houses,
                                                 longitude);
        if (!house || *house != expected) {
            std::fprintf(stderr,
                         "house sample mismatch at %.1f\n", longitude);
            ++failures;
        }
    }
    const auto before_cusp = qizheng::western::house_of_longitude(
        beijing_houses,
        beijing_houses.cusp_longitudes_deg[0] - 1e-6);
    if (!before_cusp || *before_cusp != 12) {
        std::puts("house before cusp 1 should be house 12");
        ++failures;
    }

    StubProvider provider;
    const qizheng::western::ChartRequest stub_request{
        kStubBaseJd, 2460889.0000007767, 2460889.0008007409,
        beijing};
    const auto chart =
        qizheng::western::build_chart(provider, stub_request);
    if (!chart) {
        std::fprintf(stderr, "stub chart: %s\n",
                     chart.error().c_str());
        ++failures;
    } else {
        if (!near_angle(chart->angles.ascendant_deg,
                        beijing_reference.ascendant_deg, 1e-4) ||
            !near_angle(chart->angles.midheaven_deg,
                        beijing_reference.midheaven_deg, 1e-4)) {
            std::puts("stub chart angles mismatch");
            ++failures;
        }
        for (std::size_t index = 0;
             index < qizheng::western::kBodyCount; ++index) {
            const auto& row = chart->bodies[index];
            if (row.body != qizheng::western::kBodyOrder[index] ||
                !near_abs(row.ecliptic.longitude_deg,
                          kStubLongitudes[index], 1e-9) ||
                !near_abs(row.longitude_speed_deg_per_day,
                          kStubSpeeds[index], 1e-9) ||
                row.retrograde != kStubRetrograde[index] ||
                row.zodiac.sign != kStubSigns[index] ||
                !near_abs(row.zodiac.degree_in_sign,
                          kStubDegrees[index], 1e-9) ||
                row.house != kStubHouses[index]) {
                std::fprintf(stderr, "stub body %zu mismatch\n", index);
                ++failures;
            }
        }
        if (chart->aspects.size() != kStubAspects.size()) {
            std::fprintf(stderr, "stub aspect count %zu (want %zu)\n",
                         chart->aspects.size(), kStubAspects.size());
            ++failures;
        } else {
            for (std::size_t index = 0; index < kStubAspects.size();
                 ++index) {
                const auto& actual = chart->aspects[index];
                const auto& expected = kStubAspects[index];
                if (actual.first != expected.first ||
                    actual.second != expected.second ||
                    actual.kind != expected.kind ||
                    !near_abs(actual.exact_angle_deg,
                              expected.exact_angle_deg, 1e-9) ||
                    !near_abs(actual.separation_deg,
                              expected.separation_deg, 1e-9) ||
                    !near_abs(actual.orb_deg, expected.orb_deg,
                              1e-9)) {
                    std::fprintf(stderr,
                                 "stub aspect %zu mismatch\n", index);
                    ++failures;
                }
            }
        }
    }

    qizheng::western::ChartOptions custom_options;
    custom_options.aspect_orbs.sextile_deg = 3.0;
    const auto custom_chart = qizheng::western::build_chart(
        provider,
        qizheng::western::ChartRequest{
            kStubBaseJd, 2460889.0000007767, 2460889.0008007409,
            beijing, custom_options});
    if (!custom_chart || custom_chart->aspects.size() != 5) {
        std::puts("custom aspect orb count mismatch");
        ++failures;
    } else if (std::any_of(
                   custom_chart->aspects.begin(),
                   custom_chart->aspects.end(),
                   [](const qizheng::western::Aspect& aspect) {
                       return aspect.kind ==
                              qizheng::western::AspectKind::Sextile;
                   })) {
        std::puts("custom aspect orb kept a sextile");
        ++failures;
    }

    qizheng::western::ChartOptions extended_options;
    extended_options.aspect_orbs.semi_sextile_deg = 2.0;
    extended_options.aspect_orbs.semi_square_deg = 2.0;
    extended_options.aspect_orbs.quintile_deg = 2.0;
    extended_options.aspect_orbs.sesquiquadrate_deg = 2.0;
    extended_options.aspect_orbs.biquintile_deg = 2.0;
    extended_options.aspect_orbs.quincunx_deg = 2.0;
    const auto extended_chart = qizheng::western::build_chart(
        provider,
        qizheng::western::ChartRequest{
            kStubBaseJd, 2460889.0000007767, 2460889.0008007409,
            beijing, extended_options});
    if (!extended_chart) {
        std::fprintf(stderr, "extended aspect chart: %s\n",
                     extended_chart.error().c_str());
        ++failures;
    } else if (extended_chart->aspects.size() !=
               kStubExtendedAspects.size()) {
        std::fprintf(stderr, "extended aspect count %zu (want %zu)\n",
                     extended_chart->aspects.size(),
                     kStubExtendedAspects.size());
        ++failures;
    } else {
        for (std::size_t index = 0;
             index < kStubExtendedAspects.size(); ++index) {
            const auto& actual = extended_chart->aspects[index];
            const auto& expected = kStubExtendedAspects[index];
            if (actual.first != expected.first ||
                actual.second != expected.second ||
                actual.kind != expected.kind ||
                !near_abs(actual.exact_angle_deg,
                          expected.exact_angle_deg, 1e-9) ||
                !near_abs(actual.separation_deg,
                          expected.separation_deg, 1e-9) ||
                !near_abs(actual.orb_deg, expected.orb_deg, 1e-9)) {
                std::fprintf(stderr,
                             "extended aspect %zu mismatch\n", index);
                ++failures;
            }
        }
    }

    {
        qizheng::western::ChartOptions relocation_options;
        relocation_options.house_system =
            qizheng::western::HouseSystem::Equal;
        relocation_options.aspect_orbs.sextile_deg = 3.0;
        const auto natal_chart = qizheng::western::build_chart(
            provider,
            qizheng::western::ChartRequest{
                kStubBaseJd, 2460889.0000007767,
                2460889.0008007409, beijing,
                relocation_options});
        if (!natal_chart) {
            std::fprintf(stderr, "relocation natal: %s\n",
                         natal_chart.error().c_str());
            ++failures;
        } else {
            const qizheng::GeoLocation new_location{
                40.7128, -74.0060};
            const auto relocated =
                qizheng::western::build_relocation_chart(
                    provider, *natal_chart, new_location);
            const auto direct = qizheng::western::build_chart(
                provider,
                qizheng::western::ChartRequest{
                    kStubBaseJd, 2460889.0000007767,
                    2460889.0008007409, new_location,
                    relocation_options});
            if (!relocated || !direct) {
                std::fprintf(
                    stderr, "relocation chart: %s\n",
                    relocated ? direct.error().c_str()
                              : relocated.error().c_str());
                ++failures;
            } else {
                bool valid =
                    relocated->request.jd_tdb ==
                        natal_chart->request.jd_tdb &&
                    relocated->request.jd_ut1 ==
                        natal_chart->request.jd_ut1 &&
                    relocated->request.jd_tt ==
                        natal_chart->request.jd_tt &&
                    near_abs(
                        relocated->request.location.latitude_deg,
                        new_location.latitude_deg, 0.0) &&
                    near_abs(
                        relocated->request.location.longitude_deg,
                        new_location.longitude_deg, 0.0) &&
                    relocated->request.options.house_system ==
                        qizheng::western::HouseSystem::Equal &&
                    near_abs(
                        relocated->request.options.aspect_orbs
                            .sextile_deg,
                        3.0, 0.0) &&
                    near_angle(relocated->angles.ascendant_deg,
                               direct->angles.ascendant_deg,
                               1e-12) &&
                    near_angle(relocated->angles.midheaven_deg,
                               direct->angles.midheaven_deg,
                               1e-12) &&
                    !near_angle(
                        relocated->angles.ascendant_deg,
                        natal_chart->angles.ascendant_deg,
                        1e-3);
                for (std::size_t index = 0;
                     valid &&
                     index < qizheng::western::kBodyCount;
                     ++index) {
                    const auto& actual =
                        relocated->bodies[index];
                    const auto& natal =
                        natal_chart->bodies[index];
                    valid = valid &&
                        near_abs(actual.ecliptic.longitude_deg,
                                 natal.ecliptic.longitude_deg,
                                 1e-12) &&
                        near_abs(actual.ecliptic.latitude_deg,
                                 natal.ecliptic.latitude_deg,
                                 1e-12) &&
                        near_abs(
                            actual.longitude_speed_deg_per_day,
                            natal.longitude_speed_deg_per_day,
                            1e-12) &&
                        actual.house ==
                            direct->bodies[index].house;
                }
                for (std::size_t index = 0;
                     valid &&
                     index <
                         relocated->houses.cusp_longitudes_deg
                             .size();
                     ++index) {
                    valid = valid &&
                        near_angle(
                            relocated->houses
                                .cusp_longitudes_deg[index],
                            direct->houses
                                .cusp_longitudes_deg[index],
                            1e-12);
                }
                valid = valid &&
                    relocated->aspects.size() ==
                        natal_chart->aspects.size();
                for (std::size_t index = 0;
                     valid &&
                     index < natal_chart->aspects.size();
                     ++index) {
                    const auto& actual =
                        relocated->aspects[index];
                    const auto& natal =
                        natal_chart->aspects[index];
                    valid = valid &&
                        actual.first == natal.first &&
                        actual.second == natal.second &&
                        actual.kind == natal.kind &&
                        near_abs(actual.exact_angle_deg,
                                 natal.exact_angle_deg,
                                 1e-12) &&
                        near_abs(actual.separation_deg,
                                 natal.separation_deg,
                                 1e-12) &&
                        near_abs(actual.orb_deg,
                                 natal.orb_deg, 1e-12);
                }
                valid = valid &&
                    near_abs(
                        natal_chart->request.location.latitude_deg,
                        beijing.latitude_deg, 0.0) &&
                    near_abs(
                        natal_chart->request.location.longitude_deg,
                        beijing.longitude_deg, 0.0);
                bool house_changed = false;
                for (std::size_t index = 0;
                     index < qizheng::western::kBodyCount;
                     ++index) {
                    if (natal_chart->bodies[index].house !=
                        relocated->bodies[index].house) {
                        house_changed = true;
                    }
                }
                valid = valid && house_changed;
                if (!valid) {
                    std::puts("relocation chart stub mismatch");
                    ++failures;
                }
            }
            failures += expect_error(
                "relocation invalid latitude",
                qizheng::western::build_relocation_chart(
                    provider, *natal_chart,
                    qizheng::GeoLocation{90.0, 0.0}));
            failures += expect_error(
                "relocation non-finite longitude",
                qizheng::western::build_relocation_chart(
                    provider, *natal_chart,
                    qizheng::GeoLocation{0.0, std::nan("")}));
            StubProvider relocation_failure;
            relocation_failure.fail_pluto = true;
            failures += expect_error(
                "relocation provider failure",
                qizheng::western::build_relocation_chart(
                    relocation_failure, *natal_chart,
                    new_location));
            auto bad_natal = *natal_chart;
            bad_natal.request.jd_tdb = std::nan("");
            failures += expect_error(
                "relocation non-finite natal time",
                qizheng::western::build_relocation_chart(
                    provider, bad_natal, new_location));
        }
    }

    struct MinorAspectCase {
        qizheng::western::AspectKind kind;
        double exact_angle_deg;
        std::optional<double> qizheng::western::AspectOrbs::*field;
    };
    constexpr std::array<MinorAspectCase, 6> kMinorAspectCases = {{
        {qizheng::western::AspectKind::SemiSextile, 30.0,
         &qizheng::western::AspectOrbs::semi_sextile_deg},
        {qizheng::western::AspectKind::SemiSquare, 45.0,
         &qizheng::western::AspectOrbs::semi_square_deg},
        {qizheng::western::AspectKind::Quintile, 72.0,
         &qizheng::western::AspectOrbs::quintile_deg},
        {qizheng::western::AspectKind::Sesquiquadrate, 135.0,
         &qizheng::western::AspectOrbs::sesquiquadrate_deg},
        {qizheng::western::AspectKind::Biquintile, 144.0,
         &qizheng::western::AspectOrbs::biquintile_deg},
        {qizheng::western::AspectKind::Quincunx, 150.0,
         &qizheng::western::AspectOrbs::quincunx_deg},
    }};
    for (const auto& test : kMinorAspectCases) {
        qizheng::western::ChartOptions options;
        options.aspect_orbs.conjunction_deg = 0.0;
        options.aspect_orbs.sextile_deg = 0.0;
        options.aspect_orbs.square_deg = 0.0;
        options.aspect_orbs.trine_deg = 0.0;
        options.aspect_orbs.opposition_deg = 0.0;
        options.aspect_orbs.*(test.field) = 1.0;
        StubProvider minor_provider;
        minor_provider.longitudes.fill(0.0);
        minor_provider.speeds.fill(0.0);
        minor_provider.longitudes[1] = test.exact_angle_deg;
        const auto minor_chart = qizheng::western::build_chart(
            minor_provider,
            qizheng::western::ChartRequest{
                kStubBaseJd, 2460889.0000007767,
                2460889.0008007409, beijing, options});
        if (!minor_chart) {
            std::fprintf(stderr, "minor aspect chart: %s\n",
                         minor_chart.error().c_str());
            ++failures;
            continue;
        }
        std::size_t matches = 0;
        bool saw_pair = false;
        for (const auto& aspect : minor_chart->aspects) {
            if (aspect.kind != test.kind) {
                continue;
            }
            ++matches;
            if (aspect.first == qizheng::Body::Sun &&
                aspect.second == qizheng::Body::Moon &&
                near_abs(aspect.exact_angle_deg, test.exact_angle_deg,
                         1e-9) &&
                near_abs(aspect.separation_deg, test.exact_angle_deg,
                         1e-9) &&
                near_abs(aspect.orb_deg, 0.0, 1e-9)) {
                saw_pair = true;
            }
        }
        if (matches != 9 || !saw_pair) {
            std::fprintf(stderr, "minor aspect case %d mismatch\n",
                         static_cast<int>(test.kind));
            ++failures;
        }
    }

    constexpr std::array<std::string_view, 6> kLunarPointNames = {
        "北交点", "南交点", "莉莉丝",
        "真莉莉丝", "近地点", "真近地点",
    };
    for (std::size_t index = 0; index < kLunarPointNames.size(); ++index) {
        const auto kind = static_cast<qizheng::western::LunarPointKind>(
            index);
        if (qizheng::western::lunar_point_name(kind) !=
            kLunarPointNames[index]) {
            std::fprintf(stderr, "lunar point %zu name mismatch\n",
                         index);
            ++failures;
        }
    }
    if (!qizheng::western::lunar_point_name(
             static_cast<qizheng::western::LunarPointKind>(99))
             .empty()) {
        std::puts("unknown lunar point name should be empty");
        ++failures;
    }

    struct ExpectedLunarPoint {
        qizheng::western::LunarPointKind kind;
        double longitude_deg;
        double speed_deg_per_day;
        bool retrograde;
        qizheng::western::ZodiacSign sign;
        double degree_in_sign;
        std::uint8_t house;
    };
    constexpr std::array<ExpectedLunarPoint, 6> kLunarTrue = {{
        {qizheng::western::LunarPointKind::NorthNode,
         345.2702251557569, -0.05, true,
         qizheng::western::ZodiacSign::Pisces, 15.2702251557569, 1},
        {qizheng::western::LunarPointKind::SouthNode,
         165.2702251557569, -0.05, true,
         qizheng::western::ZodiacSign::Virgo, 15.2702251557569, 7},
        {qizheng::western::LunarPointKind::MeanLilith,
         236.662567000886, 0.11, false,
         qizheng::western::ZodiacSign::Scorpio, 26.662567000886, 9},
        {qizheng::western::LunarPointKind::TrueLilith,
         250.0, 0.2, false,
         qizheng::western::ZodiacSign::Sagittarius, 10.0, 10},
        {qizheng::western::LunarPointKind::MeanPerigee,
         56.662567000886, 0.11, false,
         qizheng::western::ZodiacSign::Taurus, 26.662567000886, 3},
        {qizheng::western::LunarPointKind::TruePerigee,
         70.0, 0.2, false,
         qizheng::western::ZodiacSign::Gemini, 10.0, 4},
    }};
    constexpr std::array<ExpectedLunarPoint, 6> kLunarMean = {{
        {qizheng::western::LunarPointKind::NorthNode,
         344.34121337076607, -0.04, true,
         qizheng::western::ZodiacSign::Pisces, 14.34121337076607, 1},
        {qizheng::western::LunarPointKind::SouthNode,
         164.34121337076607, -0.04, true,
         qizheng::western::ZodiacSign::Virgo, 14.34121337076607, 7},
        {qizheng::western::LunarPointKind::MeanLilith,
         236.662567000886, 0.11, false,
         qizheng::western::ZodiacSign::Scorpio, 26.662567000886, 9},
        {qizheng::western::LunarPointKind::TrueLilith,
         250.0, 0.2, false,
         qizheng::western::ZodiacSign::Sagittarius, 10.0, 10},
        {qizheng::western::LunarPointKind::MeanPerigee,
         56.662567000886, 0.11, false,
         qizheng::western::ZodiacSign::Taurus, 26.662567000886, 3},
        {qizheng::western::LunarPointKind::TruePerigee,
         70.0, 0.2, false,
         qizheng::western::ZodiacSign::Gemini, 10.0, 4},
    }};
    const auto check_lunar_points =
        [&](qizheng::western::NodeModel model,
            const std::array<ExpectedLunarPoint, 6>& expected,
            const char* label) {
            const auto points = qizheng::western::lunar_point_positions(
                provider, kStubBaseJd, beijing_houses, model);
            if (!points) {
                std::fprintf(stderr, "%s lunar points: %s\n", label,
                             points.error().c_str());
                ++failures;
                return;
            }
            if (!near_abs(points->jd_tdb, kStubBaseJd, 0.0) ||
                points->node_model != model) {
                std::fprintf(stderr, "%s lunar point header mismatch\n",
                             label);
                ++failures;
            }
            for (std::size_t index = 0; index < expected.size();
                 ++index) {
                const auto& actual = points->positions[index];
                const auto& want = expected[index];
                if (actual.kind != want.kind ||
                    !near_abs(actual.longitude_deg,
                              want.longitude_deg, 1e-9) ||
                    !near_abs(actual.speed_deg_per_day,
                              want.speed_deg_per_day, 1e-9) ||
                    actual.retrograde != want.retrograde ||
                    actual.zodiac.sign != want.sign ||
                    !near_abs(actual.zodiac.degree_in_sign,
                              want.degree_in_sign, 1e-9) ||
                    actual.house != want.house) {
                    std::fprintf(stderr,
                                 "%s lunar point %zu mismatch\n",
                                 label, index);
                    ++failures;
                }
            }
        };
    check_lunar_points(qizheng::western::NodeModel::TrueNode,
                       kLunarTrue, "true node");
    check_lunar_points(qizheng::western::NodeModel::MeanNode,
                       kLunarMean, "mean node");

    failures += expect_error(
        "lunar points non-finite time",
        qizheng::western::lunar_point_positions(
            provider, std::nan(""), beijing_houses,
            qizheng::western::NodeModel::TrueNode));
    failures += expect_error(
        "lunar points invalid node model",
        qizheng::western::lunar_point_positions(
            provider, kStubBaseJd, beijing_houses,
            static_cast<qizheng::western::NodeModel>(99)));
    qizheng::western::HouseCusps bad_lunar_houses = beijing_houses;
    bad_lunar_houses.cusp_longitudes_deg[3] = std::nan("");
    failures += expect_error(
        "lunar points non-finite house cusp",
        qizheng::western::lunar_point_positions(
            provider, kStubBaseJd, bad_lunar_houses,
            qizheng::western::NodeModel::TrueNode));
    StubProvider lunar_failing;
    lunar_failing.fail_lunar_points = true;
    failures += expect_error(
        "lunar points central provider failure",
        qizheng::western::lunar_point_positions(
            lunar_failing, kStubBaseJd, beijing_houses,
            qizheng::western::NodeModel::TrueNode));
    StubProvider lunar_before_failing;
    lunar_before_failing.fail_lunar_points_before = true;
    failures += expect_error(
        "lunar points before provider failure",
        qizheng::western::lunar_point_positions(
            lunar_before_failing, kStubBaseJd, beijing_houses,
            qizheng::western::NodeModel::TrueNode));
    StubProvider lunar_after_failing;
    lunar_after_failing.fail_lunar_points_after = true;
    failures += expect_error(
        "lunar points after provider failure",
        qizheng::western::lunar_point_positions(
            lunar_after_failing, kStubBaseJd, beijing_houses,
            qizheng::western::NodeModel::TrueNode));
    StubProvider lunar_non_finite;
    lunar_non_finite.lunar_longitudes[0] = std::nan("");
    failures += expect_error(
        "lunar points non-finite longitude",
        qizheng::western::lunar_point_positions(
            lunar_non_finite, kStubBaseJd, beijing_houses,
            qizheng::western::NodeModel::TrueNode));
    StubProvider lunar_non_finite_true_apogee;
    lunar_non_finite_true_apogee.non_finite_true_apogee =
        true;
    failures += expect_error(
        "lunar points non-finite true apogee",
        qizheng::western::lunar_point_positions(
            lunar_non_finite_true_apogee, kStubBaseJd,
            beijing_houses,
            qizheng::western::NodeModel::TrueNode));
    qizheng::western::HouseCusps uncovered_lunar_houses;
    uncovered_lunar_houses.cusp_longitudes_deg.fill(0.0);
    failures += expect_error(
        "lunar points house coverage",
        qizheng::western::lunar_point_positions(
            provider, kStubBaseJd, uncovered_lunar_houses,
            qizheng::western::NodeModel::TrueNode));

    qizheng::western::ChartOptions whole_sign_options;
    whole_sign_options.house_system =
        qizheng::western::HouseSystem::WholeSign;
    const auto whole_sign_chart = qizheng::western::build_chart(
        provider,
        qizheng::western::ChartRequest{
            kStubBaseJd, 2460889.0000007767, 2460889.0008007409,
            beijing, whole_sign_options});
    if (!whole_sign_chart) {
        std::fprintf(stderr, "whole-sign chart: %s\n",
                     whole_sign_chart.error().c_str());
        ++failures;
    } else {
        constexpr std::array<double, 12> kWholeSignCusps = {
            300.0, 330.0, 0.0,  30.0, 60.0,  90.0,
            120.0, 150.0, 180.0, 210.0, 240.0, 270.0,
        };
        for (std::size_t index = 0; index < 12; ++index) {
            if (!near_angle(
                    whole_sign_chart->houses.cusp_longitudes_deg[index],
                    kWholeSignCusps[index], 1e-9)) {
                std::fprintf(stderr,
                             "whole-sign chart cusp %zu mismatch\n",
                             index + 1);
                ++failures;
            }
        }
    }

    if (chart) {
        const double transit_jd = kStubBaseJd + 10.0;
        const auto transit = qizheng::western::build_transit_chart(
            provider, *chart, transit_jd);
        if (!transit) {
            std::fprintf(stderr, "stub transit: %s\n",
                         transit.error().c_str());
            ++failures;
        } else {
            constexpr std::array<std::uint8_t,
                                 qizheng::western::kBodyCount>
                kTransitHouses = {3, 1, 7, 5, 4, 2, 4, 1, 6, 12};
            if (!near_abs(transit->jd_tdb, transit_jd, 0.0)) {
                std::puts("transit JD mismatch");
                ++failures;
            }
            for (std::size_t index = 0;
                 index < qizheng::western::kBodyCount; ++index) {
                const auto& row = transit->bodies[index];
                const double expected_longitude = normalize_degrees(
                    kStubLongitudes[index] +
                    kStubSpeeds[index] * 10.0);
                const auto expected_zodiac =
                    qizheng::western::zodiac_position(
                        expected_longitude);
                if (!expected_zodiac ||
                    row.body !=
                        qizheng::western::kBodyOrder[index] ||
                    !near_abs(row.ecliptic.longitude_deg,
                              expected_longitude, 1e-9) ||
                    !near_abs(row.longitude_speed_deg_per_day,
                              kStubSpeeds[index], 1e-9) ||
                    row.retrograde != kStubRetrograde[index] ||
                    row.zodiac.sign != expected_zodiac->sign ||
                    !near_abs(row.zodiac.degree_in_sign,
                              expected_zodiac->degree_in_sign, 1e-9) ||
                    row.natal_house != kTransitHouses[index]) {
                    std::fprintf(stderr,
                                 "stub transit body %zu mismatch\n",
                                 index);
                    ++failures;
                }
            }
            if (transit->aspects.size() != 27) {
                std::fprintf(stderr,
                             "stub transit aspect count %zu (want 27)\n",
                             transit->aspects.size());
                ++failures;
            }
            const auto find_aspect =
                [&](qizheng::Body transit_body,
                    qizheng::Body natal_body)
                    -> const qizheng::western::TransitAspect* {
                for (const auto& aspect : transit->aspects) {
                    if (aspect.transit_body == transit_body &&
                        aspect.natal_body == natal_body) {
                        return &aspect;
                    }
                }
                return nullptr;
            };
            const auto* sun_neptune =
                find_aspect(qizheng::Body::Sun,
                            qizheng::Body::Neptune);
            if (sun_neptune == nullptr ||
                sun_neptune->kind !=
                    qizheng::western::AspectKind::Sextile ||
                !near_abs(sun_neptune->exact_angle_deg, 60.0, 1e-9) ||
                !near_abs(sun_neptune->separation_deg, 61.5, 1e-9) ||
                !near_abs(sun_neptune->orb_deg, 1.5, 1e-9) ||
                find_aspect(qizheng::Body::Sun,
                            qizheng::Body::Sun) != nullptr) {
                std::puts("stub transit Sun aspect mismatch");
                ++failures;
            }
            const auto* venus_neptune =
                find_aspect(qizheng::Body::Venus,
                            qizheng::Body::Neptune);
            if (venus_neptune == nullptr ||
                venus_neptune->kind !=
                    qizheng::western::AspectKind::Conjunction ||
                !near_abs(venus_neptune->separation_deg, 8.0, 1e-9) ||
                !near_abs(venus_neptune->orb_deg, 8.0, 1e-9)) {
                std::puts("stub transit conjunction boundary mismatch");
                ++failures;
            }
            const auto* pluto_pluto =
                find_aspect(qizheng::Body::Pluto,
                            qizheng::Body::Pluto);
            if (pluto_pluto == nullptr ||
                pluto_pluto->kind !=
                    qizheng::western::AspectKind::Conjunction ||
                !near_abs(pluto_pluto->separation_deg, 0.1, 1e-9) ||
                !near_abs(pluto_pluto->orb_deg, 0.1, 1e-9)) {
                std::puts("stub transit Pluto aspect mismatch");
                ++failures;
            }
            std::size_t previous_order = 0;
            bool has_previous = false;
            for (const auto& aspect : transit->aspects) {
                const auto transit_index = std::find(
                    qizheng::western::kBodyOrder.begin(),
                    qizheng::western::kBodyOrder.end(),
                    aspect.transit_body);
                const auto natal_index = std::find(
                    qizheng::western::kBodyOrder.begin(),
                    qizheng::western::kBodyOrder.end(),
                    aspect.natal_body);
                if (transit_index ==
                        qizheng::western::kBodyOrder.end() ||
                    natal_index ==
                        qizheng::western::kBodyOrder.end()) {
                    std::puts("stub transit aspect body is unknown");
                    ++failures;
                    break;
                }
                const std::size_t order =
                    static_cast<std::size_t>(
                        transit_index -
                        qizheng::western::kBodyOrder.begin()) *
                        qizheng::western::kBodyCount +
                    static_cast<std::size_t>(
                        natal_index -
                        qizheng::western::kBodyOrder.begin());
                if (has_previous && order <= previous_order) {
                    std::puts("stub transit aspect order mismatch");
                    ++failures;
                    break;
                }
                previous_order = order;
                has_previous = true;
            }
            qizheng::western::TransitOptions sextile_options;
            sextile_options.aspect_orbs.sextile_deg = 1.0;
            const auto reduced =
                qizheng::western::build_transit_chart(
                    provider, *chart, transit_jd, sextile_options);
            if (!reduced || reduced->aspects.size() != 21) {
                std::puts("stub transit custom orb count mismatch");
                ++failures;
            }
            qizheng::western::TransitOptions zero_options;
            zero_options.aspect_orbs.conjunction_deg = 0.0;
            zero_options.aspect_orbs.sextile_deg = 0.0;
            zero_options.aspect_orbs.square_deg = 0.0;
            zero_options.aspect_orbs.trine_deg = 0.0;
            zero_options.aspect_orbs.opposition_deg = 0.0;
            const auto zero =
                qizheng::western::build_transit_chart(
                    provider, *chart, transit_jd, zero_options);
            if (!zero || !zero->aspects.empty()) {
                std::puts("stub transit zero orb mismatch");
                ++failures;
            }
        }
        failures += expect_error(
            "non-finite transit TDB",
            qizheng::western::build_transit_chart(
                provider, *chart, std::nan("")));
        qizheng::western::TransitOptions bad_transit_options;
        bad_transit_options.aspect_orbs.square_deg = -1.0;
        failures += expect_error(
            "negative transit aspect orb",
            qizheng::western::build_transit_chart(
                provider, *chart, transit_jd,
                bad_transit_options));
        StubProvider transit_failing;
        transit_failing.fail_pluto = true;
        failures += expect_error(
            "transit provider failure",
            qizheng::western::build_transit_chart(
                transit_failing, *chart, transit_jd));
        auto bad_transit_natal = *chart;
        bad_transit_natal.bodies[0].ecliptic.longitude_deg = std::nan("");
        failures += expect_error(
            "transit non-finite natal longitude",
            qizheng::western::build_transit_chart(
                provider, bad_transit_natal, transit_jd));
        auto flat_transit_natal = *chart;
        flat_transit_natal.houses.cusp_longitudes_deg.fill(0.0);
        failures += expect_error(
            "transit natal house coverage",
            qizheng::western::build_transit_chart(
                provider, flat_transit_natal, transit_jd));
    } else {
        std::puts("transit checks skipped without natal chart");
        ++failures;
    }

    if (chart) {
        const double solar_arc_target =
            kStubBaseJd + 30.0 * 365.2422;
        const auto solar_arc =
            qizheng::western::build_solar_arc_chart(
                provider, *chart, solar_arc_target);
        if (!solar_arc) {
            std::fprintf(stderr, "stub solar arc: %s\n",
                         solar_arc.error().c_str());
            ++failures;
        } else {
            constexpr double kStubArc = 28.5;
            if (!near_abs(solar_arc->moment.age_years, 30.0, 1e-9) ||
                !near_abs(solar_arc->moment.progressed_jd_tdb,
                          kStubBaseJd + 30.0, 1e-9) ||
                !near_abs(solar_arc->arc_deg, kStubArc, 1e-9) ||
                solar_arc->aspects.size() != 23) {
                std::puts("solar arc summary mismatch");
                ++failures;
            }
            const auto zero_solar_arc =
                qizheng::western::build_solar_arc_chart(
                    provider, *chart, kStubBaseJd);
            if (!zero_solar_arc ||
                !near_abs(zero_solar_arc->arc_deg, 0.0, 0.0)) {
                std::puts("solar arc zero-age mismatch");
                ++failures;
            } else {
                const auto self_aspect = std::find_if(
                    zero_solar_arc->aspects.begin(),
                    zero_solar_arc->aspects.end(),
                    [](const qizheng::western::SolarArcAspect& value) {
                        return value.directed_body ==
                                   qizheng::Body::Sun &&
                               value.natal_body ==
                                   qizheng::Body::Sun &&
                               value.kind ==
                                   qizheng::western::AspectKind::
                                       Conjunction &&
                               near_abs(value.separation_deg, 0.0,
                                        1e-9) &&
                               near_abs(value.orb_deg, 0.0, 1e-9);
                    });
                if (self_aspect == zero_solar_arc->aspects.end()) {
                    std::puts("solar arc zero-age self conjunction mismatch");
                    ++failures;
                }
                for (std::size_t index = 0;
                     index < qizheng::western::kBodyCount; ++index) {
                    if (!near_abs(
                            zero_solar_arc->bodies[index].longitude_deg,
                            kStubLongitudes[index], 1e-9) ||
                        zero_solar_arc->bodies[index].natal_house !=
                            chart->bodies[index].house) {
                        std::puts("solar arc zero-age body mismatch");
                        ++failures;
                        break;
                    }
                }
            }
            bool bodies_ok = true;
            for (std::size_t index = 0;
                 index < qizheng::western::kBodyCount; ++index) {
                const auto& row = solar_arc->bodies[index];
                const double expected_longitude = normalize_degrees(
                    kStubLongitudes[index] + kStubArc);
                const auto expected_zodiac =
                    qizheng::western::zodiac_position(
                        expected_longitude);
                const auto expected_house =
                    qizheng::western::house_of_longitude(
                        chart->houses, expected_longitude);
                if (!expected_zodiac || !expected_house ||
                    row.body !=
                        qizheng::western::kBodyOrder[index] ||
                    !near_abs(row.longitude_deg, expected_longitude,
                              1e-9) ||
                    row.zodiac.sign != expected_zodiac->sign ||
                    !near_abs(row.zodiac.degree_in_sign,
                              expected_zodiac->degree_in_sign, 1e-9) ||
                    row.natal_house != *expected_house) {
                    bodies_ok = false;
                }
            }
            if (!bodies_ok) {
                std::puts("solar arc body mismatch");
                ++failures;
            }
            const auto aspect = std::find_if(
                solar_arc->aspects.begin(), solar_arc->aspects.end(),
                [](const qizheng::western::SolarArcAspect& value) {
                    return value.directed_body ==
                               qizheng::Body::Moon &&
                           value.natal_body == qizheng::Body::Sun;
                });
            if (aspect == solar_arc->aspects.end() ||
                aspect->kind !=
                    qizheng::western::AspectKind::Opposition ||
                !near_abs(aspect->exact_angle_deg, 180.0, 1e-9) ||
                !near_abs(aspect->separation_deg, 179.5, 1e-9) ||
                !near_abs(aspect->orb_deg, 0.5, 1e-9)) {
                std::puts("solar arc Moon-Sun aspect mismatch");
                ++failures;
            }
            qizheng::western::SolarArcOptions custom_options;
            custom_options.days_per_year = 0.5;
            custom_options.year_days = 360.0;
            custom_options.aspect_orbs.sextile_deg = 0.0;
            const auto custom =
                qizheng::western::build_solar_arc_chart(
                    provider, *chart,
                    kStubBaseJd + 10.0 * 360.0,
                    custom_options);
            if (!custom ||
                !near_abs(custom->moment.age_years, 10.0, 1e-9) ||
                !near_abs(custom->moment.progressed_jd_tdb,
                          kStubBaseJd + 5.0, 1e-9) ||
                !near_abs(custom->arc_deg, 0.95 * 5.0, 1e-9)) {
                std::puts("solar arc custom options mismatch");
                ++failures;
            }
            qizheng::western::SolarArcOptions zero_options;
            zero_options.aspect_orbs.square_deg = -1.0;
            failures += expect_error(
                "solar arc negative orb",
                qizheng::western::build_solar_arc_chart(
                    provider, *chart, solar_arc_target,
                    zero_options));
            failures += expect_error(
                "solar arc target before natal",
                qizheng::western::build_solar_arc_chart(
                    provider, *chart, kStubBaseJd - 1.0));
            failures += expect_error(
                "solar arc non-finite target",
                qizheng::western::build_solar_arc_chart(
                    provider, *chart, std::nan("")));
            StubProvider solar_arc_failing;
            solar_arc_failing.fail_sun = true;
            failures += expect_error(
                "solar arc provider failure",
                qizheng::western::build_solar_arc_chart(
                    solar_arc_failing, *chart,
                    solar_arc_target));
            auto bad_solar_arc_natal = *chart;
            bad_solar_arc_natal.bodies[0]
                .ecliptic.longitude_deg = std::nan("");
            failures += expect_error(
                "solar arc non-finite natal longitude",
                qizheng::western::build_solar_arc_chart(
                    provider, bad_solar_arc_natal,
                    solar_arc_target));
            auto flat_solar_arc_natal = *chart;
            flat_solar_arc_natal.houses.cusp_longitudes_deg.fill(0.0);
            failures += expect_error(
                "solar arc natal house coverage",
                qizheng::western::build_solar_arc_chart(
                    provider, flat_solar_arc_natal,
                    solar_arc_target));
        }
    }

    if (chart) {
        const auto forward = qizheng::western::find_transit_aspects(
            provider, *chart, qizheng::Body::Sun, kStubBaseJd,
            kStubBaseJd + 30.0);
        if (!forward || forward->size() != 4 ||
            !near_abs((*forward)[0].jd_tdb, kStubBaseJd, 1e-6) ||
            (*forward)[0].natal_body != qizheng::Body::Sun ||
            (*forward)[0].kind !=
                qizheng::western::AspectKind::Conjunction ||
            !near_abs((*forward)[1].jd_tdb,
                      kStubBaseJd + 11.578947368421, 1e-5) ||
            (*forward)[1].natal_body != qizheng::Body::Neptune ||
            (*forward)[1].kind !=
                qizheng::western::AspectKind::Sextile ||
            !near_abs((*forward)[2].jd_tdb,
                      kStubBaseJd + 18.947368421053, 1e-5) ||
            (*forward)[2].natal_body != qizheng::Body::Pluto ||
            (*forward)[2].kind !=
                qizheng::western::AspectKind::Trine ||
            !near_abs((*forward)[3].jd_tdb,
                      kStubBaseJd + 23.157894736842, 1e-5) ||
            (*forward)[3].natal_body != qizheng::Body::Uranus ||
            (*forward)[3].kind !=
                qizheng::western::AspectKind::Sextile ||
            !near_abs((*forward)[0].transit_longitude_deg, 42.0,
                      1e-4) ||
            !near_abs((*forward)[1].transit_longitude_deg, 53.0,
                      1e-4) ||
            !near_abs((*forward)[2].transit_longitude_deg, 60.0,
                      1e-4) ||
            !near_abs((*forward)[3].transit_longitude_deg, 64.0,
                      1e-4) ||
            !near_abs((*forward)[1].separation_deg, 60.0, 1e-4) ||
            !near_abs((*forward)[2].exact_angle_deg, 120.0, 1e-9) ||
            (*forward)[3].orb_deg > 1e-4) {
            std::puts("transit range search forward mismatch");
            ++failures;
        }
        qizheng::western::TransitSearchOptions minor_search;
        minor_search.aspect_orbs.semi_sextile_deg = 1.0;
        const auto minor_forward =
            qizheng::western::find_transit_aspects(
                provider, *chart, qizheng::Body::Sun, kStubBaseJd,
                kStubBaseJd + 30.0, minor_search);
        if (!minor_forward || minor_forward->size() != 8) {
            std::puts("transit range search minor aspect count mismatch");
            ++failures;
        } else {
            constexpr std::array<double, 4> kMinorTimes = {
                2.105263157895, 9.473684210526,
                11.578947368421, 23.157894736842,
            };
            constexpr std::array<qizheng::Body, 4> kMinorBodies = {
                qizheng::Body::Jupiter, qizheng::Body::Saturn,
                qizheng::Body::Mars, qizheng::Body::Venus,
            };
            std::size_t minor_count = 0;
            for (const auto& event : *minor_forward) {
                if (event.kind !=
                    qizheng::western::AspectKind::SemiSextile) {
                    continue;
                }
                if (minor_count >= kMinorTimes.size() ||
                    !near_abs(event.jd_tdb - kStubBaseJd,
                              kMinorTimes[minor_count], 1e-5) ||
                    event.natal_body != kMinorBodies[minor_count] ||
                    !near_abs(event.exact_angle_deg, 30.0, 1e-9) ||
                    event.orb_deg > 1e-4) {
                    std::fprintf(stderr,
                                 "transit minor event %zu mismatch\n",
                                 minor_count);
                    ++failures;
                }
                ++minor_count;
            }
            if (minor_count != kMinorTimes.size()) {
                std::puts("transit minor event count mismatch");
                ++failures;
            }
        }
        qizheng::western::TransitSearchOptions bad_minor_search;
        bad_minor_search.aspect_orbs.semi_sextile_deg = -1.0;
        failures += expect_error(
            "transit range search negative optional orb",
            qizheng::western::find_transit_aspects(
                provider, *chart, qizheng::Body::Sun, kStubBaseJd,
                kStubBaseJd + 30.0, bad_minor_search));
        const auto backward = qizheng::western::find_transit_aspects(
            provider, *chart, qizheng::Body::Mercury, kStubBaseJd,
            kStubBaseJd + 30.0);
        if (!backward || backward->size() != 3 ||
            !near_abs((*backward)[0].jd_tdb, kStubBaseJd, 1e-6) ||
            (*backward)[0].natal_body != qizheng::Body::Mercury ||
            (*backward)[0].kind !=
                qizheng::western::AspectKind::Conjunction ||
            !near_abs((*backward)[1].jd_tdb,
                      kStubBaseJd + 11.666666666667, 1e-5) ||
            (*backward)[1].natal_body != qizheng::Body::Venus ||
            (*backward)[1].kind !=
                qizheng::western::AspectKind::Sextile ||
            !near_abs((*backward)[2].jd_tdb,
                      kStubBaseJd + 30.0, 1e-5) ||
            (*backward)[2].natal_body != qizheng::Body::Mars ||
            (*backward)[2].kind !=
                qizheng::western::AspectKind::Sextile) {
            std::puts("transit range search backward mismatch");
            ++failures;
        }
        const auto none = qizheng::western::find_transit_aspects(
            provider, *chart, qizheng::Body::Sun, kStubBaseJd + 1.0,
            kStubBaseJd + 10.0);
        if (!none || !none->empty()) {
            std::puts("transit range search empty interval mismatch");
            ++failures;
        }
        const auto point = qizheng::western::find_transit_aspects(
            provider, *chart, qizheng::Body::Sun, kStubBaseJd,
            kStubBaseJd);
        if (!point || point->size() != 1 ||
            (*point)[0].kind !=
                qizheng::western::AspectKind::Conjunction) {
            std::puts("transit range search zero-length range mismatch");
            ++failures;
        }
        qizheng::western::TransitSearchOptions fine_step;
        fine_step.step_days = 0.25;
        const auto fine = qizheng::western::find_transit_aspects(
            provider, *chart, qizheng::Body::Sun, kStubBaseJd,
            kStubBaseJd + 30.0, fine_step);
        if (!fine || fine->size() != 4) {
            std::puts("transit range search custom step mismatch");
            ++failures;
        }
        qizheng::western::TransitSearchOptions too_large_step;
        too_large_step.step_days = 200.0;
        failures += expect_error(
            "transit range search angular step",
            qizheng::western::find_transit_aspects(
                provider, *chart, qizheng::Body::Sun, kStubBaseJd,
                kStubBaseJd + 200.0, too_large_step));
        qizheng::western::TransitSearchOptions one_event;
        one_event.max_events = 1;
        failures += expect_error(
            "transit range search max events",
            qizheng::western::find_transit_aspects(
                provider, *chart, qizheng::Body::Sun, kStubBaseJd,
                kStubBaseJd + 30.0, one_event));
        failures += expect_error(
            "transit range search unsupported body",
            qizheng::western::find_transit_aspects(
                provider, *chart, qizheng::Body::Earth, kStubBaseJd,
                kStubBaseJd + 30.0));
        failures += expect_error(
            "transit range search reversed range",
            qizheng::western::find_transit_aspects(
                provider, *chart, qizheng::Body::Sun,
                kStubBaseJd + 30.0, kStubBaseJd));
        failures += expect_error(
            "transit range search non-finite start",
            qizheng::western::find_transit_aspects(
                provider, *chart, qizheng::Body::Sun, std::nan(""),
                kStubBaseJd + 30.0));
        failures += expect_error(
            "transit range search zero step",
            qizheng::western::find_transit_aspects(
                provider, *chart, qizheng::Body::Sun, kStubBaseJd,
                kStubBaseJd + 30.0,
                qizheng::western::TransitSearchOptions{0.0, 1024}));
        failures += expect_error(
            "transit range search zero max events",
            qizheng::western::find_transit_aspects(
                provider, *chart, qizheng::Body::Sun, kStubBaseJd,
                kStubBaseJd + 30.0,
                qizheng::western::TransitSearchOptions{0.5, 0}));
        auto bad_search_natal = *chart;
        bad_search_natal.bodies[0].ecliptic.longitude_deg = std::nan("");
        failures += expect_error(
            "transit range search non-finite natal",
            qizheng::western::find_transit_aspects(
                provider, bad_search_natal, qizheng::Body::Sun,
                kStubBaseJd, kStubBaseJd + 30.0));
        StubProvider search_failing;
        search_failing.fail_sun = true;
        failures += expect_error(
            "transit range search provider failure",
            qizheng::western::find_transit_aspects(
                search_failing, *chart, qizheng::Body::Sun,
                kStubBaseJd, kStubBaseJd + 30.0));
    }

    if (chart) {
        const qizheng::western::ProgressionSearchOptions default_options;
        const auto forward =
            qizheng::western::find_progression_aspects(
                provider, *chart, qizheng::Body::Sun,
                kStubBaseJd + 10.0 * 365.2422,
                kStubBaseJd + 12.0 * 365.2422,
                default_options);
        if (!forward || forward->size() != 1 ||
            !near_abs((*forward)[0].jd_tdb,
                      kStubBaseJd + 4229.120210526316, 1e-3) ||
            !near_abs((*forward)[0].progressed_jd_tdb,
                      kStubBaseJd + 11.578947368421, 1e-5) ||
            !near_abs((*forward)[0].age_years,
                      11.578947368421, 1e-5) ||
            (*forward)[0].progressed_body != qizheng::Body::Sun ||
            (*forward)[0].natal_body != qizheng::Body::Neptune ||
            (*forward)[0].kind !=
                qizheng::western::AspectKind::Sextile ||
            !near_abs((*forward)[0].progressed_longitude_deg, 53.0,
                      1e-3) ||
            !near_abs((*forward)[0].separation_deg, 60.0, 1e-3) ||
            !near_abs((*forward)[0].exact_angle_deg, 60.0, 1e-9) ||
            (*forward)[0].orb_deg > 1e-3) {
            std::puts("progression range search forward mismatch");
            ++failures;
        }
        qizheng::western::ProgressionSearchOptions minor_options;
        minor_options.aspect_orbs.semi_sextile_deg = 1.0;
        const auto minor =
            qizheng::western::find_progression_aspects(
                provider, *chart, qizheng::Body::Sun,
                kStubBaseJd + 10.0 * 365.2422,
                kStubBaseJd + 12.0 * 365.2422, minor_options);
        if (!minor || minor->size() != 2) {
            std::puts("progression range search minor count mismatch");
            ++failures;
        } else {
            bool saw_minor = false;
            bool saw_major = false;
            for (const auto& event : *minor) {
                if (!near_abs(event.jd_tdb,
                              kStubBaseJd + 4229.120210526316,
                              1e-3)) {
                    std::puts("progression minor time mismatch");
                    ++failures;
                }
                if (event.kind ==
                    qizheng::western::AspectKind::SemiSextile) {
                    saw_minor =
                        event.natal_body == qizheng::Body::Mars;
                }
                if (event.kind ==
                    qizheng::western::AspectKind::Sextile) {
                    saw_major =
                        event.natal_body == qizheng::Body::Neptune;
                }
            }
            if (!saw_minor || !saw_major) {
                std::puts("progression minor event mismatch");
                ++failures;
            }
        }
        qizheng::western::ProgressionSearchOptions bad_minor_options;
        bad_minor_options.aspect_orbs.semi_sextile_deg = -1.0;
        failures += expect_error(
            "progression range search negative optional orb",
            qizheng::western::find_progression_aspects(
                provider, *chart, qizheng::Body::Sun,
                kStubBaseJd + 10.0 * 365.2422,
                kStubBaseJd + 12.0 * 365.2422, bad_minor_options));

        qizheng::western::ProgressionSearchOptions converse_options;
        converse_options.progression.allow_converse = true;
        const auto backward =
            qizheng::western::find_progression_aspects(
                provider, *chart, qizheng::Body::Sun,
                kStubBaseJd - 45.0 * 365.2422,
                kStubBaseJd - 43.0 * 365.2422,
                converse_options);
        if (!backward || backward->size() != 1 ||
            !near_abs((*backward)[0].jd_tdb,
                      kStubBaseJd - 16147.549894736843, 1e-3) ||
            !near_abs((*backward)[0].progressed_jd_tdb,
                      kStubBaseJd - 44.210526315789, 1e-5) ||
            !near_abs((*backward)[0].age_years,
                      -44.210526315789, 1e-5) ||
            (*backward)[0].natal_body != qizheng::Body::Pluto ||
            (*backward)[0].kind !=
                qizheng::western::AspectKind::Sextile ||
            !near_abs((*backward)[0].progressed_longitude_deg, 0.0,
                      1e-3) ||
            backward->front().orb_deg > 1e-3) {
            std::puts("progression range search converse mismatch");
            ++failures;
        }
        failures += expect_error(
            "progression range search converse default",
            qizheng::western::find_progression_aspects(
                provider, *chart, qizheng::Body::Sun,
                kStubBaseJd - 9.0 * 365.2422,
                kStubBaseJd - 8.0 * 365.2422));

        qizheng::western::ProgressionSearchOptions custom_options;
        custom_options.progression.days_per_year = 0.5;
        custom_options.progression.year_days = 360.0;
        const auto custom =
            qizheng::western::find_progression_aspects(
                provider, *chart, qizheng::Body::Sun,
                kStubBaseJd + 22.0 * 360.0,
                kStubBaseJd + 24.0 * 360.0, custom_options);
        if (!custom || custom->size() != 1 ||
            !near_abs((*custom)[0].jd_tdb,
                      kStubBaseJd + 8336.842105263158, 1e-3) ||
            !near_abs((*custom)[0].progressed_jd_tdb,
                      kStubBaseJd + 11.578947368421, 1e-5) ||
            !near_abs((*custom)[0].age_years,
                      23.157894736842, 1e-5) ||
            (*custom)[0].natal_body != qizheng::Body::Neptune ||
            (*custom)[0].kind !=
                qizheng::western::AspectKind::Sextile) {
            std::puts("progression range search custom rate mismatch");
            ++failures;
        }

        failures += expect_error(
            "progression range search reversed range",
            qizheng::western::find_progression_aspects(
                provider, *chart, qizheng::Body::Sun,
                kStubBaseJd + 12.0 * 365.2422,
                kStubBaseJd + 10.0 * 365.2422));
        failures += expect_error(
            "progression range search non-finite end",
            qizheng::western::find_progression_aspects(
                provider, *chart, qizheng::Body::Sun,
                kStubBaseJd + 10.0 * 365.2422, std::nan("")));
        failures += expect_error(
            "progression range search zero sample days",
            qizheng::western::find_progression_aspects(
                provider, *chart, qizheng::Body::Sun,
                kStubBaseJd + 10.0 * 365.2422,
                kStubBaseJd + 12.0 * 365.2422,
                qizheng::western::ProgressionSearchOptions{
                    0.0, 1024, {}}));
        qizheng::western::ProgressionSearchOptions large_sample;
        large_sample.sample_days = 400.0;
        failures += expect_error(
            "progression range search large sample",
            qizheng::western::find_progression_aspects(
                provider, *chart, qizheng::Body::Sun,
                kStubBaseJd + 10.0 * 365.2422,
                kStubBaseJd + 12.0 * 365.2422, large_sample));
        qizheng::western::ProgressionSearchOptions no_events;
        no_events.max_events = 0;
        failures += expect_error(
            "progression range search zero max events",
            qizheng::western::find_progression_aspects(
                provider, *chart, qizheng::Body::Sun,
                kStubBaseJd + 10.0 * 365.2422,
                kStubBaseJd + 12.0 * 365.2422, no_events));
        failures += expect_error(
            "progression range search unsupported body",
            qizheng::western::find_progression_aspects(
                provider, *chart, qizheng::Body::Earth,
                kStubBaseJd + 10.0 * 365.2422,
                kStubBaseJd + 12.0 * 365.2422));
        auto bad_progression_time = *chart;
        bad_progression_time.request.jd_tdb = std::nan("");
        failures += expect_error(
            "progression range search non-finite natal time",
            qizheng::western::find_progression_aspects(
                provider, bad_progression_time, qizheng::Body::Sun,
                kStubBaseJd + 10.0 * 365.2422,
                kStubBaseJd + 12.0 * 365.2422));
        auto bad_progression_natal = *chart;
        bad_progression_natal.bodies[0].ecliptic.longitude_deg =
            std::nan("");
        failures += expect_error(
            "progression range search non-finite natal position",
            qizheng::western::find_progression_aspects(
                provider, bad_progression_natal, qizheng::Body::Sun,
                kStubBaseJd + 10.0 * 365.2422,
                kStubBaseJd + 12.0 * 365.2422));
        StubProvider progression_failing;
        progression_failing.fail_sun = true;
        failures += expect_error(
            "progression range search provider failure",
            qizheng::western::find_progression_aspects(
                progression_failing, *chart, qizheng::Body::Sun,
                kStubBaseJd + 10.0 * 365.2422,
                kStubBaseJd + 12.0 * 365.2422));
    }

    if (chart) {
        constexpr double kMonth = 29.530588;
        constexpr double kYear = 365.2422;
        constexpr double kForwardProgressed = 11.0 / 0.95;
        constexpr double kForwardAge =
            kForwardProgressed / kMonth;
        constexpr double kForwardTarget =
            kForwardAge * kYear;
        constexpr double kBackwardProgressed = -8.0 / 0.95;
        constexpr double kBackwardAge =
            kBackwardProgressed / kMonth;
        constexpr double kBackwardTarget =
            kBackwardAge * kYear;
        constexpr double kCustomAge =
            kForwardProgressed / 30.0;
        constexpr double kCustomTarget =
            kCustomAge * 360.0;
        const double forward_start =
            kStubBaseJd + kForwardTarget -
            0.05 * kYear;
        const double forward_end =
            kStubBaseJd + kForwardTarget +
            0.05 * kYear;
        qizheng::western::
            TertiaryIIProgressionSearchOptions default_options;
        const auto forward =
            qizheng::western::
                find_tertiary_ii_progression_aspects(
                    provider, *chart, qizheng::Body::Sun,
                    forward_start, forward_end,
                    default_options);
        if (!forward || forward->size() != 1 ||
            !near_abs((*forward)[0].jd_tdb,
                      kStubBaseJd + kForwardTarget,
                      1e-3) ||
            !near_abs((*forward)[0].progressed_jd_tdb,
                      kStubBaseJd + kForwardProgressed,
                      1e-5) ||
            !near_abs((*forward)[0].age_years,
                      kForwardAge, 1e-5) ||
            (*forward)[0].progressed_body !=
                qizheng::Body::Sun ||
            (*forward)[0].natal_body !=
                qizheng::Body::Neptune ||
            (*forward)[0].kind !=
                qizheng::western::AspectKind::Sextile ||
            !near_abs((*forward)[0]
                          .progressed_longitude_deg,
                      53.0, 1e-3) ||
            !near_abs((*forward)[0].separation_deg,
                      60.0, 1e-3) ||
            !near_abs((*forward)[0].exact_angle_deg,
                      60.0, 1e-9) ||
            (*forward)[0].orb_deg > 1e-3) {
            std::puts(
                "T II progression range search forward mismatch");
            ++failures;
        }
        qizheng::western::
            TertiaryIIProgressionSearchOptions minor_options;
        minor_options.aspect_orbs.semi_sextile_deg = 1.0;
        const auto minor =
            qizheng::western::
                find_tertiary_ii_progression_aspects(
                    provider, *chart, qizheng::Body::Sun,
                    forward_start, forward_end,
                    minor_options);
        if (!minor || minor->size() != 2) {
            std::puts(
                "T II progression range search minor count mismatch");
            ++failures;
        } else {
            bool saw_minor = false;
            bool saw_major = false;
            for (const auto& event : *minor) {
                if (!near_abs(event.jd_tdb,
                              kStubBaseJd + kForwardTarget,
                              1e-3)) {
                    std::puts(
                        "T II progression minor time mismatch");
                    ++failures;
                }
                if (event.kind ==
                    qizheng::western::AspectKind::SemiSextile) {
                    saw_minor =
                        event.natal_body == qizheng::Body::Mars;
                }
                if (event.kind ==
                    qizheng::western::AspectKind::Sextile) {
                    saw_major =
                        event.natal_body == qizheng::Body::Neptune;
                }
            }
            if (!saw_minor || !saw_major) {
                std::puts(
                    "T II progression minor event mismatch");
                ++failures;
            }
        }
        qizheng::western::
            TertiaryIIProgressionSearchOptions
                bad_minor_options;
        bad_minor_options.aspect_orbs.semi_sextile_deg =
            -1.0;
        failures += expect_error(
            "T II progression range search negative optional orb",
            qizheng::western::
                find_tertiary_ii_progression_aspects(
                    provider, *chart, qizheng::Body::Sun,
                    forward_start, forward_end,
                    bad_minor_options));

        qizheng::western::
            TertiaryIIProgressionSearchOptions
                converse_options;
        converse_options.progression.allow_converse =
            true;
        const double backward_start =
            kStubBaseJd + kBackwardTarget -
            0.05 * kYear;
        const double backward_end =
            kStubBaseJd + kBackwardTarget +
            0.05 * kYear;
        const auto backward =
            qizheng::western::
                find_tertiary_ii_progression_aspects(
                    provider, *chart, qizheng::Body::Sun,
                    backward_start, backward_end,
                    converse_options);
        if (!backward || backward->size() != 1 ||
            !near_abs((*backward)[0].jd_tdb,
                      kStubBaseJd + kBackwardTarget,
                      1e-3) ||
            !near_abs((*backward)[0].progressed_jd_tdb,
                      kStubBaseJd + kBackwardProgressed,
                      1e-5) ||
            !near_abs((*backward)[0].age_years,
                      kBackwardAge, 1e-5) ||
            (*backward)[0].progressed_body !=
                qizheng::Body::Sun ||
            (*backward)[0].natal_body !=
                qizheng::Body::Venus ||
            (*backward)[0].kind !=
                qizheng::western::AspectKind::Sextile ||
            !near_abs((*backward)[0]
                          .progressed_longitude_deg,
                      34.0, 1e-3) ||
            !near_abs((*backward)[0].separation_deg,
                      60.0, 1e-3) ||
            !near_abs((*backward)[0].exact_angle_deg,
                      60.0, 1e-9) ||
            (*backward)[0].orb_deg > 1e-3) {
            std::puts(
                "T II progression range search converse mismatch");
            ++failures;
        }
        failures += expect_error(
            "T II progression range search converse default",
            qizheng::western::
                find_tertiary_ii_progression_aspects(
                    provider, *chart, qizheng::Body::Sun,
                    backward_start, backward_end));

        qizheng::western::
            TertiaryIIProgressionSearchOptions
                custom_options;
        custom_options.progression.month_days = 30.0;
        custom_options.progression.year_days = 360.0;
        const double custom_start =
            kStubBaseJd + kCustomTarget - 0.05 * 360.0;
        const double custom_end =
            kStubBaseJd + kCustomTarget + 0.05 * 360.0;
        const auto custom =
            qizheng::western::
                find_tertiary_ii_progression_aspects(
                    provider, *chart, qizheng::Body::Sun,
                    custom_start, custom_end,
                    custom_options);
        if (!custom || custom->size() != 1 ||
            !near_abs((*custom)[0].jd_tdb,
                      kStubBaseJd + kCustomTarget,
                      1e-3) ||
            !near_abs((*custom)[0].progressed_jd_tdb,
                      kStubBaseJd + kForwardProgressed,
                      1e-5) ||
            !near_abs((*custom)[0].age_years,
                      kCustomAge, 1e-5) ||
            (*custom)[0].natal_body !=
                qizheng::Body::Neptune ||
            (*custom)[0].kind !=
                qizheng::western::AspectKind::Sextile) {
            std::puts(
                "T II progression range search custom rate mismatch");
            ++failures;
        }

        failures += expect_error(
            "T II progression range search reversed range",
            qizheng::western::
                find_tertiary_ii_progression_aspects(
                    provider, *chart, qizheng::Body::Sun,
                    forward_end, forward_start));
        failures += expect_error(
            "T II progression range search non-finite end",
            qizheng::western::
                find_tertiary_ii_progression_aspects(
                    provider, *chart, qizheng::Body::Sun,
                    forward_start, std::nan("")));
        qizheng::western::
            TertiaryIIProgressionSearchOptions zero_sample;
        zero_sample.sample_days = 0.0;
        failures += expect_error(
            "T II progression range search zero sample",
            qizheng::western::
                find_tertiary_ii_progression_aspects(
                    provider, *chart, qizheng::Body::Sun,
                    forward_start, forward_end,
                    zero_sample));
        qizheng::western::
            TertiaryIIProgressionSearchOptions large_sample;
        large_sample.sample_days = 20.0;
        failures += expect_error(
            "T II progression range search large sample",
            qizheng::western::
                find_tertiary_ii_progression_aspects(
                    provider, *chart, qizheng::Body::Sun,
                    forward_start, forward_end,
                    large_sample));
        qizheng::western::
            TertiaryIIProgressionSearchOptions no_events;
        no_events.max_events = 0;
        failures += expect_error(
            "T II progression range search zero max events",
            qizheng::western::
                find_tertiary_ii_progression_aspects(
                    provider, *chart, qizheng::Body::Sun,
                    forward_start, forward_end,
                    no_events));
        failures += expect_error(
            "T II progression range search unsupported body",
            qizheng::western::
                find_tertiary_ii_progression_aspects(
                    provider, *chart, qizheng::Body::Earth,
                    forward_start, forward_end));
        auto bad_ii_search_time = *chart;
        bad_ii_search_time.request.jd_tdb = std::nan("");
        failures += expect_error(
            "T II progression range search non-finite natal time",
            qizheng::western::
                find_tertiary_ii_progression_aspects(
                    provider, bad_ii_search_time,
                    qizheng::Body::Sun,
                    forward_start, forward_end));
        auto bad_ii_search_natal = *chart;
        bad_ii_search_natal.bodies[0]
            .ecliptic.longitude_deg = std::nan("");
        failures += expect_error(
            "T II progression range search non-finite natal position",
            qizheng::western::
                find_tertiary_ii_progression_aspects(
                    provider, bad_ii_search_natal,
                    qizheng::Body::Sun,
                    forward_start, forward_end));
        StubProvider ii_search_failing;
        ii_search_failing.fail_sun = true;
        failures += expect_error(
            "T II progression range search provider failure",
            qizheng::western::
                find_tertiary_ii_progression_aspects(
                    ii_search_failing, *chart,
                    qizheng::Body::Sun,
                    forward_start, forward_end));
        qizheng::western::
            TertiaryIIProgressionSearchOptions bad_ii_options;
        bad_ii_options.progression.month_days = 0.0;
        failures += expect_error(
            "T II progression range search zero month",
            qizheng::western::
                find_tertiary_ii_progression_aspects(
                    provider, *chart, qizheng::Body::Sun,
                    forward_start, forward_end,
                    bad_ii_options));
        bad_ii_options = {};
        bad_ii_options.progression.year_days = 0.0;
        failures += expect_error(
            "T II progression range search zero year",
            qizheng::western::
                find_tertiary_ii_progression_aspects(
                    provider, *chart, qizheng::Body::Sun,
                    forward_start, forward_end,
                    bad_ii_options));
    }

    if (chart) {
        const auto forward =
            qizheng::western::find_solar_arc_aspects(
                provider, *chart, qizheng::Body::Sun,
                kStubBaseJd + 10.0 * 365.2422,
                kStubBaseJd + 12.0 * 365.2422);
        if (!forward || forward->size() != 1 ||
            !near_abs((*forward)[0].jd_tdb,
                      kStubBaseJd + 4229.120210526316, 1e-3) ||
            !near_abs((*forward)[0].progressed_jd_tdb,
                      kStubBaseJd + 11.578947368421, 1e-5) ||
            !near_abs((*forward)[0].age_years,
                      11.578947368421, 1e-5) ||
            !near_abs((*forward)[0].arc_deg, 11.0, 1e-3) ||
            (*forward)[0].directed_body != qizheng::Body::Sun ||
            (*forward)[0].natal_body != qizheng::Body::Neptune ||
            (*forward)[0].kind !=
                qizheng::western::AspectKind::Sextile ||
            !near_abs((*forward)[0].directed_longitude_deg, 53.0,
                      1e-3) ||
            !near_abs((*forward)[0].separation_deg, 60.0, 1e-3) ||
            !near_abs((*forward)[0].exact_angle_deg, 60.0, 1e-9) ||
            (*forward)[0].orb_deg > 1e-3) {
            std::puts("solar arc range search forward mismatch");
            ++failures;
        }
        qizheng::western::SolarArcSearchOptions minor_options;
        minor_options.aspect_orbs.semi_sextile_deg = 1.0;
        const auto minor =
            qizheng::western::find_solar_arc_aspects(
                provider, *chart, qizheng::Body::Sun,
                kStubBaseJd + 10.0 * 365.2422,
                kStubBaseJd + 12.0 * 365.2422, minor_options);
        if (!minor || minor->size() != 2) {
            std::puts("solar arc range search minor count mismatch");
            ++failures;
        } else {
            bool saw_minor = false;
            bool saw_major = false;
            for (const auto& event : *minor) {
                if (!near_abs(event.jd_tdb,
                              kStubBaseJd + 4229.120210526316,
                              1e-3)) {
                    std::puts("solar arc minor time mismatch");
                    ++failures;
                }
                if (event.kind ==
                    qizheng::western::AspectKind::SemiSextile) {
                    saw_minor =
                        event.natal_body == qizheng::Body::Mars;
                }
                if (event.kind ==
                    qizheng::western::AspectKind::Sextile) {
                    saw_major =
                        event.natal_body == qizheng::Body::Neptune;
                }
            }
            if (!saw_minor || !saw_major) {
                std::puts("solar arc minor event mismatch");
                ++failures;
            }
        }
        qizheng::western::SolarArcSearchOptions bad_minor_options;
        bad_minor_options.aspect_orbs.semi_sextile_deg = -1.0;
        failures += expect_error(
            "solar arc range search negative optional orb",
            qizheng::western::find_solar_arc_aspects(
                provider, *chart, qizheng::Body::Sun,
                kStubBaseJd + 10.0 * 365.2422,
                kStubBaseJd + 12.0 * 365.2422, bad_minor_options));

        const auto moon =
            qizheng::western::find_solar_arc_aspects(
                provider, *chart, qizheng::Body::Moon,
                kStubBaseJd + 30.0 * 365.2422,
                kStubBaseJd + 31.0 * 365.2422);
        if (!moon || moon->size() != 1 ||
            !near_abs((*moon)[0].jd_tdb,
                      kStubBaseJd + 11149.498736842106, 1e-3) ||
            !near_abs((*moon)[0].progressed_jd_tdb,
                      kStubBaseJd + 30.526315789474, 1e-5) ||
            !near_abs((*moon)[0].age_years,
                      30.526315789474, 1e-5) ||
            !near_abs((*moon)[0].arc_deg, 29.0, 1e-3) ||
            (*moon)[0].directed_body != qizheng::Body::Moon ||
            (*moon)[0].natal_body != qizheng::Body::Sun ||
            (*moon)[0].kind !=
                qizheng::western::AspectKind::Opposition ||
            !near_abs((*moon)[0].directed_longitude_deg, 222.0,
                      1e-3) ||
            !near_abs((*moon)[0].separation_deg, 180.0, 1e-3) ||
            (*moon)[0].orb_deg > 1e-3) {
            std::puts("solar arc range search directed body mismatch");
            ++failures;
        }

        qizheng::western::SolarArcSearchOptions custom_options;
        custom_options.days_per_year = 0.5;
        custom_options.year_days = 360.0;
        const auto custom =
            qizheng::western::find_solar_arc_aspects(
                provider, *chart, qizheng::Body::Sun,
                kStubBaseJd + 22.0 * 360.0,
                kStubBaseJd + 24.0 * 360.0, custom_options);
        if (!custom || custom->size() != 1 ||
            !near_abs((*custom)[0].jd_tdb,
                      kStubBaseJd + 8336.842105263158, 1e-3) ||
            !near_abs((*custom)[0].age_years,
                      23.157894736842, 1e-5) ||
            !near_abs((*custom)[0].arc_deg, 11.0, 1e-3) ||
            (*custom)[0].natal_body != qizheng::Body::Neptune ||
            (*custom)[0].kind !=
                qizheng::western::AspectKind::Sextile) {
            std::puts("solar arc range search custom rate mismatch");
            ++failures;
        }

        failures += expect_error(
            "solar arc range search before natal",
            qizheng::western::find_solar_arc_aspects(
                provider, *chart, qizheng::Body::Sun,
                kStubBaseJd - 1.0, kStubBaseJd + 1.0));
        failures += expect_error(
            "solar arc range search reversed range",
            qizheng::western::find_solar_arc_aspects(
                provider, *chart, qizheng::Body::Sun,
                kStubBaseJd + 12.0 * 365.2422,
                kStubBaseJd + 10.0 * 365.2422));
        failures += expect_error(
            "solar arc range search non-finite end",
            qizheng::western::find_solar_arc_aspects(
                provider, *chart, qizheng::Body::Sun,
                kStubBaseJd + 10.0 * 365.2422, std::nan("")));
        failures += expect_error(
            "solar arc range search zero sample days",
            qizheng::western::find_solar_arc_aspects(
                provider, *chart, qizheng::Body::Sun,
                kStubBaseJd + 10.0 * 365.2422,
                kStubBaseJd + 12.0 * 365.2422,
                qizheng::western::SolarArcSearchOptions{
                    0.0, 1024, 1.0, 365.2422}));
        qizheng::western::SolarArcSearchOptions large_sample;
        large_sample.sample_days = 400.0;
        failures += expect_error(
            "solar arc range search large sample",
            qizheng::western::find_solar_arc_aspects(
                provider, *chart, qizheng::Body::Sun,
                kStubBaseJd + 10.0 * 365.2422,
                kStubBaseJd + 12.0 * 365.2422, large_sample));
        qizheng::western::SolarArcSearchOptions one_event;
        one_event.max_events = 1;
        failures += expect_error(
            "solar arc range search max events",
            qizheng::western::find_solar_arc_aspects(
                provider, *chart, qizheng::Body::Sun, kStubBaseJd,
                kStubBaseJd + 40.0 * 365.2422, one_event));
        failures += expect_error(
            "solar arc range search unsupported body",
            qizheng::western::find_solar_arc_aspects(
                provider, *chart, qizheng::Body::Earth,
                kStubBaseJd + 10.0 * 365.2422,
                kStubBaseJd + 12.0 * 365.2422));
        auto bad_solar_arc_time = *chart;
        bad_solar_arc_time.request.jd_tdb = std::nan("");
        failures += expect_error(
            "solar arc range search non-finite natal time",
            qizheng::western::find_solar_arc_aspects(
                provider, bad_solar_arc_time, qizheng::Body::Sun,
                kStubBaseJd + 10.0 * 365.2422,
                kStubBaseJd + 12.0 * 365.2422));
        auto bad_solar_arc_natal = *chart;
        bad_solar_arc_natal.bodies[0].ecliptic.longitude_deg =
            std::nan("");
        failures += expect_error(
            "solar arc range search non-finite natal position",
            qizheng::western::find_solar_arc_aspects(
                provider, bad_solar_arc_natal, qizheng::Body::Sun,
                kStubBaseJd + 10.0 * 365.2422,
                kStubBaseJd + 12.0 * 365.2422));
        StubProvider solar_arc_search_failing;
        solar_arc_search_failing.fail_sun = true;
        failures += expect_error(
            "solar arc range search provider failure",
            qizheng::western::find_solar_arc_aspects(
                solar_arc_search_failing, *chart, qizheng::Body::Sun,
                kStubBaseJd + 10.0 * 365.2422,
                kStubBaseJd + 12.0 * 365.2422));
    }

    if (chart) {
        qizheng::western::Chart partner = *chart;
        for (std::size_t index = 0;
             index < qizheng::western::kBodyCount; ++index) {
            partner.bodies[index].ecliptic.longitude_deg =
                normalize_degrees(
                    partner.bodies[index].ecliptic.longitude_deg +
                    30.0);
        }
        for (double& cusp :
             partner.houses.cusp_longitudes_deg) {
            cusp = normalize_degrees(cusp + 30.0);
        }
        const auto relationship =
            qizheng::western::build_relationship_chart(
                *chart, partner);
        if (!relationship) {
            std::fprintf(stderr, "stub relationship: %s\n",
                         relationship.error().c_str());
            ++failures;
        } else {
            bool bodies_ok = true;
            for (std::size_t index = 0;
                 index < qizheng::western::kBodyCount; ++index) {
                const auto& base_row =
                    relationship->base_bodies[index];
                const auto& partner_row =
                    relationship->partner_bodies[index];
                const auto base_house =
                    qizheng::western::house_of_longitude(
                        partner.houses,
                        chart->bodies[index]
                            .ecliptic.longitude_deg);
                const auto partner_house =
                    qizheng::western::house_of_longitude(
                        chart->houses,
                        partner.bodies[index]
                            .ecliptic.longitude_deg);
                if (!base_house || !partner_house ||
                    base_row.body !=
                        qizheng::western::kBodyOrder[index] ||
                    partner_row.body !=
                        qizheng::western::kBodyOrder[index] ||
                    !near_abs(
                        base_row.ecliptic.longitude_deg,
                        chart->bodies[index]
                            .ecliptic.longitude_deg,
                        0.0) ||
                    !near_abs(
                        partner_row.ecliptic.longitude_deg,
                        partner.bodies[index]
                            .ecliptic.longitude_deg,
                        0.0) ||
                    !near_abs(
                        base_row.longitude_speed_deg_per_day,
                        chart->bodies[index]
                            .longitude_speed_deg_per_day,
                        0.0) ||
                    base_row.retrograde !=
                        chart->bodies[index].retrograde ||
                    base_row.other_house != *base_house ||
                    partner_row.other_house != *partner_house ||
                    base_row.zodiac.sign !=
                        chart->bodies[index].zodiac.sign ||
                    partner_row.zodiac.sign !=
                        partner.bodies[index].zodiac.sign) {
                    bodies_ok = false;
                }
            }
            if (!bodies_ok) {
                std::puts("stub relationship body mismatch");
                ++failures;
            }
            if (relationship->aspects.size() != 25) {
                std::fprintf(
                    stderr,
                    "stub relationship aspect count %zu (want 25)\n",
                    relationship->aspects.size());
                ++failures;
            } else {
                const auto find_aspect =
                    [&](qizheng::Body base_body,
                        qizheng::Body partner_body)
                    -> const qizheng::western::RelationshipAspect* {
                    for (const auto& aspect :
                         relationship->aspects) {
                        if (aspect.base_body == base_body &&
                            aspect.partner_body == partner_body) {
                            return &aspect;
                        }
                    }
                    return nullptr;
                };
                const auto* sun_moon =
                    find_aspect(qizheng::Body::Sun,
                                qizheng::Body::Moon);
                const auto* sun_jupiter =
                    find_aspect(qizheng::Body::Sun,
                                qizheng::Body::Jupiter);
                const auto* sun_uranus =
                    find_aspect(qizheng::Body::Sun,
                                qizheng::Body::Uranus);
                if (sun_moon == nullptr ||
                    sun_moon->kind !=
                        qizheng::western::AspectKind::Opposition ||
                    !near_abs(sun_moon->separation_deg, 179.0,
                              1e-9) ||
                    !near_abs(sun_moon->orb_deg, 1.0, 1e-9) ||
                    sun_jupiter == nullptr ||
                    sun_jupiter->kind !=
                        qizheng::western::AspectKind::Conjunction ||
                    !near_abs(sun_jupiter->orb_deg, 2.0, 1e-9) ||
                    sun_uranus == nullptr ||
                    sun_uranus->kind !=
                        qizheng::western::AspectKind::Conjunction ||
                    !near_abs(sun_uranus->orb_deg, 8.0, 1e-9)) {
                    std::puts(
                        "stub relationship aspect mismatch");
                    ++failures;
                }
                const auto& first = relationship->aspects.front();
                const auto& last = relationship->aspects.back();
                if (first.base_body != qizheng::Body::Sun ||
                    first.partner_body != qizheng::Body::Moon ||
                    last.base_body != qizheng::Body::Pluto ||
                    last.partner_body != qizheng::Body::Uranus ||
                    last.kind !=
                        qizheng::western::AspectKind::Square) {
                    std::puts(
                        "stub relationship aspect order mismatch");
                    ++failures;
                }
            }
            qizheng::western::RelationshipOptions zero_relationship;
            zero_relationship.aspect_orbs.conjunction_deg = 0.0;
            zero_relationship.aspect_orbs.sextile_deg = 0.0;
            zero_relationship.aspect_orbs.square_deg = 0.0;
            zero_relationship.aspect_orbs.trine_deg = 0.0;
            zero_relationship.aspect_orbs.opposition_deg = 0.0;
            const auto zero = qizheng::western::build_relationship_chart(
                *chart, partner, zero_relationship);
            bool exact_only = zero.has_value();
            if (zero) {
                if (zero->aspects.size() != 4) {
                    exact_only = false;
                }
                for (const auto& aspect : zero->aspects) {
                    if (!near_abs(aspect.orb_deg, 0.0, 0.0)) {
                        exact_only = false;
                    }
                }
            }
            if (!exact_only) {
                std::puts(
                    "stub relationship zero orb mismatch");
                ++failures;
            }
        }
        qizheng::western::RelationshipOptions bad_relationship_options;
        bad_relationship_options.aspect_orbs.square_deg = -1.0;
        failures += expect_error(
            "negative relationship aspect orb",
            qizheng::western::build_relationship_chart(
                *chart, partner, bad_relationship_options));
        auto bad_relationship_base = *chart;
        bad_relationship_base.bodies[0]
            .ecliptic.longitude_deg = std::nan("");
        failures += expect_error(
            "relationship non-finite base longitude",
            qizheng::western::build_relationship_chart(
                bad_relationship_base, partner));
        auto bad_relationship_partner = partner;
        bad_relationship_partner.houses.cusp_longitudes_deg[0] =
            std::nan("");
        failures += expect_error(
            "relationship non-finite partner cusp",
            qizheng::western::build_relationship_chart(
                *chart, bad_relationship_partner));
        auto flat_relationship_partner = partner;
        flat_relationship_partner.houses.cusp_longitudes_deg.fill(0.0);
        failures += expect_error(
            "relationship partner house coverage",
            qizheng::western::build_relationship_chart(
                *chart, flat_relationship_partner));

        {
            const auto composite =
                qizheng::western::build_composite_chart(
                    *chart, partner);
            if (!composite) {
                std::fprintf(stderr, "stub composite: %s\n",
                             composite.error().c_str());
                ++failures;
            } else {
                bool bodies_ok = true;
                for (std::size_t index = 0;
                     index < qizheng::western::kBodyCount; ++index) {
                    const double expected = normalize_degrees(
                        chart->bodies[index]
                            .ecliptic.longitude_deg +
                        15.0);
                    const auto expected_zodiac =
                        qizheng::western::zodiac_position(
                            expected);
                    const auto house =
                        qizheng::western::house_of_longitude(
                            composite->houses,
                            composite->bodies[index]
                                .longitude_deg);
                    if (!expected_zodiac || !house ||
                        composite->bodies[index].body !=
                            qizheng::western::kBodyOrder[index] ||
                        !near_abs(
                            composite->bodies[index]
                                .longitude_deg,
                            expected, 1e-9) ||
                        composite->bodies[index].house !=
                            *house ||
                        composite->bodies[index]
                                .zodiac.sign !=
                            expected_zodiac->sign ||
                        !near_abs(
                            composite->bodies[index]
                                .zodiac.degree_in_sign,
                            expected_zodiac->degree_in_sign,
                            1e-9)) {
                        bodies_ok = false;
                    }
                }
                bool cusps_ok = true;
                for (std::size_t index = 0;
                     index < qizheng::western::kHouseCount;
                     ++index) {
                    const double expected = normalize_degrees(
                        chart->houses.cusp_longitudes_deg[index] +
                        15.0);
                    if (!near_abs(
                            composite->houses
                                .cusp_longitudes_deg[index],
                            expected, 1e-9)) {
                        cusps_ok = false;
                    }
                }
                if (!near_abs(
                        composite->angles.ascendant_deg,
                        composite->houses
                            .cusp_longitudes_deg[0],
                        0.0) ||
                    !near_abs(
                        composite->angles.midheaven_deg,
                        composite->houses
                            .cusp_longitudes_deg[9],
                        0.0)) {
                    cusps_ok = false;
                }
                if (!bodies_ok || !cusps_ok) {
                    std::puts("stub composite chart mismatch");
                    ++failures;
                }
                if (composite->aspects.size() != 6) {
                    std::fprintf(
                        stderr,
                        "stub composite aspect count %zu (want 6)\n",
                        composite->aspects.size());
                    ++failures;
                } else {
                    const auto& first = composite->aspects.front();
                    const auto& last = composite->aspects.back();
                    bool found_exact = false;
                    for (const auto& aspect :
                         composite->aspects) {
                        if (aspect.first ==
                                qizheng::Body::Venus &&
                            aspect.second ==
                                qizheng::Body::Uranus &&
                            aspect.kind ==
                                qizheng::western::AspectKind::
                                    Square &&
                            near_abs(aspect.orb_deg, 0.0,
                                     1e-9)) {
                            found_exact = true;
                        }
                    }
                    if (first.first != qizheng::Body::Sun ||
                        first.second != qizheng::Body::Mercury ||
                        first.kind !=
                            qizheng::western::AspectKind::Trine ||
                        !near_abs(first.orb_deg, 1.0, 1e-9) ||
                        last.first != qizheng::Body::Neptune ||
                        last.second != qizheng::Body::Pluto ||
                        last.kind !=
                            qizheng::western::AspectKind::
                                Opposition ||
                        !near_abs(last.orb_deg, 7.0, 1e-9) ||
                        !found_exact) {
                        std::puts(
                            "stub composite aspect mismatch");
                        ++failures;
                    }
                }
            }
            qizheng::western::CompositeOptions zero_composite;
            zero_composite.aspect_orbs.conjunction_deg = 0.0;
            zero_composite.aspect_orbs.sextile_deg = 0.0;
            zero_composite.aspect_orbs.square_deg = 0.0;
            zero_composite.aspect_orbs.trine_deg = 0.0;
            zero_composite.aspect_orbs.opposition_deg = 0.0;
            const auto zero = qizheng::western::build_composite_chart(
                *chart, partner, zero_composite);
            if (!zero || zero->aspects.size() != 1 ||
                zero->aspects[0].first != qizheng::Body::Venus ||
                zero->aspects[0].second !=
                    qizheng::Body::Uranus ||
                zero->aspects[0].kind !=
                    qizheng::western::AspectKind::Square) {
                std::puts(
                    "stub composite zero orb mismatch");
                ++failures;
            }
            const auto identity =
                qizheng::western::build_composite_chart(
                    *chart, *chart);
            if (!identity ||
                identity->aspects.size() !=
                    chart->aspects.size()) {
                std::puts(
                    "stub composite identity aspect mismatch");
                ++failures;
            } else {
                for (std::size_t index = 0;
                     index < qizheng::western::kBodyCount; ++index) {
                    if (!near_abs(
                            identity->bodies[index]
                                .longitude_deg,
                            chart->bodies[index]
                                .ecliptic.longitude_deg,
                            1e-9)) {
                        std::puts(
                            "stub composite identity body mismatch");
                        ++failures;
                        break;
                    }
                }
                for (std::size_t index = 0;
                     index < qizheng::western::kHouseCount;
                     ++index) {
                    if (!near_abs(
                            identity->houses
                                .cusp_longitudes_deg[index],
                            chart->houses
                                .cusp_longitudes_deg[index],
                            1e-9)) {
                        std::puts(
                            "stub composite identity cusp mismatch");
                        ++failures;
                        break;
                    }
                }
            }
            auto shifted_partner = partner;
            shifted_partner.bodies[0]
                .ecliptic.longitude_deg = 350.0;
            const auto cross_zero =
                qizheng::western::build_composite_chart(
                    *chart, shifted_partner);
            if (!cross_zero ||
                !near_abs(
                    cross_zero->bodies[0].longitude_deg,
                    16.0, 1e-9)) {
                std::puts(
                    "stub composite cross-zero midpoint mismatch");
                ++failures;
            }
            shifted_partner.bodies[0]
                .ecliptic.longitude_deg = 222.0;
            const auto half_turn =
                qizheng::western::build_composite_chart(
                    *chart, shifted_partner);
            if (!half_turn ||
                !near_abs(
                    half_turn->bodies[0].longitude_deg,
                    132.0, 1e-9)) {
                std::puts(
                    "stub composite 180-degree midpoint mismatch");
                ++failures;
            }
            qizheng::western::CompositeOptions bad_composite;
            bad_composite.aspect_orbs.square_deg = -1.0;
            failures += expect_error(
                "negative composite aspect orb",
                qizheng::western::build_composite_chart(
                    *chart, partner, bad_composite));
            auto bad_composite_base = *chart;
            bad_composite_base.bodies[0]
                .ecliptic.longitude_deg = std::nan("");
            failures += expect_error(
                "composite non-finite base longitude",
                qizheng::western::build_composite_chart(
                    bad_composite_base, partner));
            auto flat_composite_partner = partner;
            flat_composite_partner.houses.cusp_longitudes_deg.fill(
                0.0);
            failures += expect_error(
                "composite partner house coverage",
                qizheng::western::build_composite_chart(
                    *chart, flat_composite_partner));
            auto duplicate_composite_partner = partner;
            duplicate_composite_partner.houses
                .cusp_longitudes_deg[1] =
                duplicate_composite_partner.houses
                    .cusp_longitudes_deg[0];
            failures += expect_error(
                "composite duplicate house cusp",
                qizheng::western::build_composite_chart(
                    *chart, duplicate_composite_partner));
            {
                using qizheng::western::CompositeOptions;
                using qizheng::western::CompositeReferencePlace;
                using qizheng::western::HouseSystem;
                CompositeOptions reference_options;
                reference_options.reference_place =
                    CompositeReferencePlace{
                        qizheng::GeoLocation{0.0, 0.0},
                        HouseSystem::Placidus};
                const auto reference =
                    qizheng::western::build_composite_chart(
                        *chart, partner, reference_options);
                const auto midpoint =
                    qizheng::western::build_composite_chart(
                        *chart, partner);
                if (!reference || !midpoint) {
                    std::fprintf(
                        stderr,
                        "stub composite reference place: %s\n",
                        reference ? midpoint.error().c_str()
                                  : reference.error().c_str());
                    ++failures;
                } else {
                    const double midheaven = normalize_degrees(
                        chart->houses.cusp_longitudes_deg[9] +
                        15.0);
                    const double obliquity =
                        partner.orientation.true_obliquity_deg;
                    const double ramc = normalize_degrees(
                        std::atan2(
                            std::sin(midheaven * std::numbers::pi /
                                     180.0) *
                                std::cos(obliquity *
                                         std::numbers::pi / 180.0),
                            std::cos(midheaven * std::numbers::pi /
                                     180.0)) *
                        180.0 / std::numbers::pi);
                    const auto expected_angles =
                        qizheng::western::angles(
                            ramc, obliquity, 0.0);
                    const auto expected_houses =
                        qizheng::western::house_cusps(
                            HouseSystem::Placidus, ramc,
                            obliquity, 0.0);
                    bool reference_ok =
                        expected_angles && expected_houses;
                    if (reference_ok) {
                        reference_ok =
                            near_angle(
                                reference->angles.midheaven_deg,
                                midheaven, 1e-9) &&
                            near_angle(
                                reference->angles.ascendant_deg,
                                expected_angles->ascendant_deg,
                                1e-9) &&
                            near_angle(
                                reference->houses
                                    .cusp_longitudes_deg[9],
                                reference->angles.midheaven_deg,
                                1e-9) &&
                            near_angle(
                                reference->houses
                                    .cusp_longitudes_deg[0],
                                reference->angles.ascendant_deg,
                                1e-9);
                        for (std::size_t index = 0;
                             index <
                                 qizheng::western::kHouseCount &&
                             reference_ok;
                             ++index) {
                            reference_ok = near_angle(
                                reference->houses
                                    .cusp_longitudes_deg[index],
                                expected_houses
                                    ->cusp_longitudes_deg[index],
                                1e-9);
                        }
                        for (std::size_t index = 0;
                             index <
                                 qizheng::western::kBodyCount &&
                             reference_ok;
                             ++index) {
                            reference_ok = near_angle(
                                reference->bodies[index]
                                    .longitude_deg,
                                midpoint->bodies[index]
                                    .longitude_deg,
                                1e-9);
                        }
                        reference_ok =
                            reference_ok &&
                            reference->aspects.size() ==
                                midpoint->aspects.size();
                        bool differs = false;
                        for (std::size_t index = 0;
                             index <
                             qizheng::western::kHouseCount;
                             ++index) {
                            if (!near_angle(
                                    reference->houses
                                        .cusp_longitudes_deg
                                            [index],
                                    midpoint->houses
                                        .cusp_longitudes_deg
                                            [index],
                                    1e-6)) {
                                differs = true;
                            }
                        }
                        reference_ok = reference_ok && differs;
                    }
                    if (!reference_ok) {
                        std::puts(
                            "stub composite reference place mismatch");
                        ++failures;
                    }
                    reference_options.reference_place
                        ->house_system =
                        HouseSystem::WholeSign;
                    const auto whole =
                        qizheng::western::build_composite_chart(
                            *chart, partner, reference_options);
                    if (!whole) {
                        std::fprintf(
                            stderr,
                            "stub composite reference whole sign: %s\n",
                            whole.error().c_str());
                        ++failures;
                    } else {
                        const double sign_start =
                            std::floor(
                                whole->angles.ascendant_deg /
                                30.0) *
                            30.0;
                        bool whole_ok = near_angle(
                            whole->angles.midheaven_deg,
                            midheaven, 1e-9);
                        for (std::size_t index = 0;
                             index <
                                 qizheng::western::kHouseCount &&
                             whole_ok;
                             ++index) {
                            whole_ok = near_angle(
                                whole->houses
                                    .cusp_longitudes_deg[index],
                                normalize_degrees(
                                    sign_start +
                                    30.0 *
                                        static_cast<double>(
                                            index)),
                                1e-9);
                        }
                        whole_ok =
                            whole_ok &&
                            !near_angle(
                                whole->angles.ascendant_deg,
                                whole->houses
                                    .cusp_longitudes_deg[0],
                                1e-6);
                        if (!whole_ok) {
                            std::puts(
                                "stub composite reference whole-sign mismatch");
                            ++failures;
                        }
                    }
                    reference_options.reference_place =
                        CompositeReferencePlace{
                            chart->request.location,
                            chart->request.options.house_system};
                    const auto identity_reference =
                        qizheng::western::build_composite_chart(
                            *chart, *chart,
                            reference_options);
                    if (!identity_reference) {
                        std::fprintf(
                            stderr,
                            "stub composite reference identity: %s\n",
                            identity_reference.error().c_str());
                        ++failures;
                    } else {
                        bool identity_ok =
                            near_angle(
                                identity_reference->angles
                                    .ascendant_deg,
                                chart->angles.ascendant_deg,
                                1e-9) &&
                            near_angle(
                                identity_reference->angles
                                    .midheaven_deg,
                                chart->angles.midheaven_deg,
                                1e-9);
                        for (std::size_t index = 0;
                             index <
                                 qizheng::western::kHouseCount &&
                             identity_ok;
                             ++index) {
                            identity_ok = near_angle(
                                identity_reference->houses
                                    .cusp_longitudes_deg[index],
                                chart->houses
                                    .cusp_longitudes_deg[index],
                                1e-9);
                        }
                        if (!identity_ok) {
                            std::puts(
                                "stub composite reference identity mismatch");
                            ++failures;
                        }
                    }
                    reference_options.reference_place =
                        CompositeReferencePlace{
                            qizheng::GeoLocation{90.0, 0.0},
                            HouseSystem::Placidus};
                    failures += expect_error(
                        "composite reference latitude",
                        qizheng::western::build_composite_chart(
                            *chart, partner, reference_options));
                    reference_options.reference_place =
                        CompositeReferencePlace{
                            qizheng::GeoLocation{
                                0.0, std::nan("")},
                            HouseSystem::Placidus};
                    failures += expect_error(
                        "composite reference longitude",
                        qizheng::western::build_composite_chart(
                            *chart, partner, reference_options));
                    reference_options.reference_place =
                        CompositeReferencePlace{
                            qizheng::GeoLocation{89.0, 0.0},
                            HouseSystem::Placidus};
                    failures += expect_error(
                        "composite reference polar latitude",
                        qizheng::western::build_composite_chart(
                            *chart, partner, reference_options));
                    reference_options.reference_place =
                        CompositeReferencePlace{
                            qizheng::GeoLocation{0.0, 0.0},
                            static_cast<HouseSystem>(99)};
                    failures += expect_error(
                        "composite reference house system",
                        qizheng::western::build_composite_chart(
                            *chart, partner, reference_options));
                    reference_options.reference_place =
                        CompositeReferencePlace{
                            qizheng::GeoLocation{0.0, 0.0},
                            HouseSystem::Placidus};
                    auto bad_composite_orientation = partner;
                    bad_composite_orientation.orientation
                        .true_obliquity_deg = 0.0;
                    failures += expect_error(
                        "composite reference obliquity",
                        qizheng::western::build_composite_chart(
                            *chart,
                            bad_composite_orientation,
                            reference_options));
                }
            }
        }
    } else {
        std::puts("relationship checks skipped without natal chart");
        ++failures;
    }

    {
        constexpr double natal_jd = 2461000.5;
        const double target_jd = natal_jd + 30.0 * 365.2422;
        const auto progression =
            qizheng::western::secondary_progression_moment(
                natal_jd, target_jd);
        if (!progression ||
            !near_abs(progression->natal_jd_tdb, natal_jd, 0.0) ||
            !near_abs(progression->target_jd_tdb, target_jd, 0.0) ||
            !near_abs(progression->age_years, 30.0, 1e-9) ||
            !near_abs(progression->progressed_jd_tdb,
                      natal_jd + 30.0, 1e-9)) {
            std::puts("secondary progression default mapping mismatch");
            ++failures;
        }
        const auto same =
            qizheng::western::secondary_progression_moment(
                natal_jd, natal_jd);
        if (!same || !near_abs(same->age_years, 0.0, 0.0) ||
            !near_abs(same->progressed_jd_tdb, natal_jd, 0.0)) {
            std::puts("secondary progression zero-age mapping mismatch");
            ++failures;
        }
        qizheng::western::SecondaryProgressionOptions custom_options;
        custom_options.days_per_year = 0.5;
        custom_options.year_days = 360.0;
        const auto custom =
            qizheng::western::secondary_progression_moment(
                natal_jd, natal_jd + 10.0 * 360.0,
                custom_options);
        if (!custom || !near_abs(custom->age_years, 10.0, 1e-9) ||
            !near_abs(custom->progressed_jd_tdb, natal_jd + 5.0,
                      1e-9)) {
            std::puts("secondary progression custom options mismatch");
            ++failures;
        }
        const auto half =
            qizheng::western::secondary_progression_moment(
                natal_jd, natal_jd + 0.5 * 365.2422);
        if (!half || !near_abs(half->age_years, 0.5, 1e-9) ||
            !near_abs(half->progressed_jd_tdb, natal_jd + 0.5,
                      1e-9)) {
            std::puts("secondary progression fractional age mismatch");
            ++failures;
        }
        failures += expect_error(
            "secondary progression target before natal",
            qizheng::western::secondary_progression_moment(
                natal_jd, natal_jd - 1.0));
        qizheng::western::SecondaryProgressionOptions converse_options;
        converse_options.allow_converse = true;
        const auto converse =
            qizheng::western::secondary_progression_moment(
                natal_jd, natal_jd - 30.0 * 365.2422,
                converse_options);
        if (!converse ||
            !near_abs(converse->age_years, -30.0, 1e-9) ||
            !near_abs(converse->progressed_jd_tdb, natal_jd - 30.0,
                      1e-9)) {
            std::puts("secondary converse progression mapping mismatch");
            ++failures;
        }
        failures += expect_error(
            "secondary progression non-finite natal",
            qizheng::western::secondary_progression_moment(
                std::nan(""), natal_jd));
        failures += expect_error(
            "secondary progression non-finite target",
            qizheng::western::secondary_progression_moment(
                natal_jd, std::nan("")));
        auto zero_days = custom_options;
        zero_days.days_per_year = 0.0;
        failures += expect_error(
            "secondary progression zero advance",
            qizheng::western::secondary_progression_moment(
                natal_jd, natal_jd + 1.0, zero_days));
        auto bad_year = custom_options;
        bad_year.year_days = -1.0;
        failures += expect_error(
            "secondary progression negative year length",
            qizheng::western::secondary_progression_moment(
                natal_jd, natal_jd + 1.0, bad_year));
        auto infinite_days = custom_options;
        infinite_days.days_per_year = INFINITY;
        failures += expect_error(
            "secondary progression infinite advance",
            qizheng::western::secondary_progression_moment(
                natal_jd, natal_jd + 1.0, infinite_days));
    }

    {
        constexpr double natal_jd = 2461000.5;
        constexpr double kTropicalMonth = 27.321582;

        const double target_jd =
            natal_jd + 12.0 * kTropicalMonth;
        const auto progression =
            qizheng::western::tertiary_progression_moment(
                natal_jd, target_jd);
        if (!progression ||
            !near_abs(progression->natal_jd_tdb, natal_jd, 0.0) ||
            !near_abs(progression->target_jd_tdb, target_jd, 0.0) ||
            !near_abs(progression->age_months, 12.0, 1e-9) ||
            !near_abs(progression->progressed_jd_tdb,
                      natal_jd + 12.0, 1e-9)) {
            std::puts(
                "tertiary progression default mapping mismatch");
            ++failures;
        }
        const auto same =
            qizheng::western::tertiary_progression_moment(
                natal_jd, natal_jd);
        if (!same || !near_abs(same->age_months, 0.0, 0.0) ||
            !near_abs(same->progressed_jd_tdb, natal_jd, 0.0)) {
            std::puts(
                "tertiary progression zero-age mapping mismatch");
            ++failures;
        }
        qizheng::western::TertiaryProgressionOptions custom_options;
        custom_options.days_per_month = 0.5;
        custom_options.month_days = 360.0;
        const auto custom =
            qizheng::western::tertiary_progression_moment(
                natal_jd, natal_jd + 10.0 * 360.0,
                custom_options);
        if (!custom || !near_abs(custom->age_months, 10.0, 1e-9) ||
            !near_abs(custom->progressed_jd_tdb,
                      natal_jd + 5.0, 1e-9)) {
            std::puts(
                "tertiary progression custom options mismatch");
            ++failures;
        }
        const auto half =
            qizheng::western::tertiary_progression_moment(
                natal_jd, natal_jd + 0.5 * kTropicalMonth);
        if (!half || !near_abs(half->age_months, 0.5, 1e-9) ||
            !near_abs(half->progressed_jd_tdb,
                      natal_jd + 0.5, 1e-9)) {
            std::puts(
                "tertiary progression fractional age mismatch");
            ++failures;
        }
        qizheng::western::TertiaryProgressionOptions sidereal_options;
        sidereal_options.days_per_month = 0.99726966;
        sidereal_options.month_days = 27.321661;
        const auto sidereal =
            qizheng::western::tertiary_progression_moment(
                natal_jd,
                natal_jd + sidereal_options.month_days,
                sidereal_options);
        if (!sidereal || !near_abs(sidereal->age_months, 1.0, 1e-9) ||
            !near_abs(sidereal->progressed_jd_tdb,
                      natal_jd + 0.99726966, 1e-9)) {
            std::puts(
                "tertiary progression sidereal-day mapping mismatch");
            ++failures;
        }
        failures += expect_error(
            "tertiary progression target before natal",
            qizheng::western::tertiary_progression_moment(
                natal_jd, natal_jd - 1.0));
        qizheng::western::TertiaryProgressionOptions converse_options;
        converse_options.allow_converse = true;
        const auto converse =
            qizheng::western::tertiary_progression_moment(
                natal_jd, natal_jd - 12.0 * kTropicalMonth,
                converse_options);
        if (!converse ||
            !near_abs(converse->age_months, -12.0, 1e-9) ||
            !near_abs(converse->progressed_jd_tdb,
                      natal_jd - 12.0, 1e-9)) {
            std::puts(
                "tertiary converse progression mapping mismatch");
            ++failures;
        }
        failures += expect_error(
            "tertiary progression non-finite natal",
            qizheng::western::tertiary_progression_moment(
                std::nan(""), natal_jd));
        failures += expect_error(
            "tertiary progression non-finite target",
            qizheng::western::tertiary_progression_moment(
                natal_jd, std::nan("")));
        auto zero_days = custom_options;
        zero_days.days_per_month = 0.0;
        failures += expect_error(
            "tertiary progression zero advance",
            qizheng::western::tertiary_progression_moment(
                natal_jd, natal_jd + 1.0, zero_days));
        auto bad_month = custom_options;
        bad_month.month_days = -1.0;
        failures += expect_error(
            "tertiary progression negative month length",
            qizheng::western::tertiary_progression_moment(
                natal_jd, natal_jd + 1.0, bad_month));
        auto infinite_days = custom_options;
        infinite_days.days_per_month = INFINITY;
        failures += expect_error(
            "tertiary progression infinite advance",
            qizheng::western::tertiary_progression_moment(
                natal_jd, natal_jd + 1.0, infinite_days));
        auto infinite_month = custom_options;
        infinite_month.month_days = INFINITY;
        failures += expect_error(
            "tertiary progression infinite month length",
            qizheng::western::tertiary_progression_moment(
                natal_jd, natal_jd + 1.0, infinite_month));
        qizheng::western::TertiaryProgressionOptions overflow;
        overflow.days_per_month = 1e308;
        overflow.month_days = 1.0;
        failures += expect_error(
            "tertiary progression overflow",
            qizheng::western::tertiary_progression_moment(
                natal_jd, natal_jd + 2.0, overflow));
    }

    {
        using qizheng::western::TertiaryIIProgressionOptions;
        constexpr double natal_jd = 2461000.5;
        constexpr double kYearDays = 365.2422;
        constexpr double kSynodicMonth = 29.530588;
        const auto same =
            qizheng::western::tertiary_ii_progression_moment(
                natal_jd, natal_jd);
        if (!same ||
            !near_abs(same->natal_jd_tdb, natal_jd, 0.0) ||
            !near_abs(same->target_jd_tdb, natal_jd, 0.0) ||
            !near_abs(same->age_years, 0.0, 0.0) ||
            !near_abs(same->progressed_jd_tdb, natal_jd,
                      0.0)) {
            std::puts(
                "T II progression zero-age mapping mismatch");
            ++failures;
        }
        const auto ten_years =
            qizheng::western::tertiary_ii_progression_moment(
                natal_jd, natal_jd + 10.0 * kYearDays);
        if (!ten_years ||
            !near_abs(ten_years->natal_jd_tdb, natal_jd, 0.0) ||
            !near_abs(ten_years->target_jd_tdb,
                      natal_jd + 10.0 * kYearDays, 0.0) ||
            !near_abs(ten_years->age_years, 10.0, 1e-9) ||
            !near_abs(ten_years->progressed_jd_tdb,
                      natal_jd + 10.0 * kSynodicMonth,
                      1e-9)) {
            std::puts(
                "T II progression default mapping mismatch");
            ++failures;
        }
        const auto half =
            qizheng::western::tertiary_ii_progression_moment(
                natal_jd, natal_jd + 0.5 * kYearDays);
        if (!half || !near_abs(half->age_years, 0.5, 1e-9) ||
            !near_abs(half->progressed_jd_tdb,
                      natal_jd + 0.5 * kSynodicMonth, 1e-9)) {
            std::puts(
                "T II progression fractional age mismatch");
            ++failures;
        }
        TertiaryIIProgressionOptions custom;
        custom.month_days = 27.321582;
        custom.year_days = 365.25636;
        const auto sidereal =
            qizheng::western::tertiary_ii_progression_moment(
                natal_jd,
                natal_jd + 2.0 * custom.year_days,
                custom);
        if (!sidereal ||
            !near_abs(sidereal->age_years, 2.0, 1e-9) ||
            !near_abs(sidereal->progressed_jd_tdb,
                      natal_jd + 2.0 * custom.month_days,
                      1e-9)) {
            std::puts(
                "T II progression custom options mismatch");
            ++failures;
        }
        failures += expect_error(
            "T II progression target before natal",
            qizheng::western::tertiary_ii_progression_moment(
                natal_jd, natal_jd - 1.0));
        TertiaryIIProgressionOptions converse;
        converse.allow_converse = true;
        const auto back =
            qizheng::western::tertiary_ii_progression_moment(
                natal_jd,
                natal_jd - 10.0 * kYearDays,
                converse);
        if (!back || !near_abs(back->age_years, -10.0, 1e-9) ||
            !near_abs(back->progressed_jd_tdb,
                      natal_jd - 10.0 * kSynodicMonth,
                      1e-9)) {
            std::puts(
                "T II converse progression mapping mismatch");
            ++failures;
        }
        failures += expect_error(
            "T II progression non-finite natal",
            qizheng::western::tertiary_ii_progression_moment(
                std::nan(""), natal_jd));
        failures += expect_error(
            "T II progression non-finite target",
            qizheng::western::tertiary_ii_progression_moment(
                natal_jd, std::nan("")));
        auto bad = custom;
        bad.month_days = 0.0;
        failures += expect_error(
            "T II progression zero month length",
            qizheng::western::tertiary_ii_progression_moment(
                natal_jd, natal_jd + 1.0, bad));
        bad = custom;
        bad.month_days = -1.0;
        failures += expect_error(
            "T II progression negative month length",
            qizheng::western::tertiary_ii_progression_moment(
                natal_jd, natal_jd + 1.0, bad));
        bad = custom;
        bad.month_days = INFINITY;
        failures += expect_error(
            "T II progression infinite month length",
            qizheng::western::tertiary_ii_progression_moment(
                natal_jd, natal_jd + 1.0, bad));
        bad = custom;
        bad.year_days = 0.0;
        failures += expect_error(
            "T II progression zero year length",
            qizheng::western::tertiary_ii_progression_moment(
                natal_jd, natal_jd + 1.0, bad));
        bad = custom;
        bad.year_days = -1.0;
        failures += expect_error(
            "T II progression negative year length",
            qizheng::western::tertiary_ii_progression_moment(
                natal_jd, natal_jd + 1.0, bad));
        bad = custom;
        bad.year_days = INFINITY;
        failures += expect_error(
            "T II progression infinite year length",
            qizheng::western::tertiary_ii_progression_moment(
                natal_jd, natal_jd + 1.0, bad));
        bad = custom;
        bad.month_days = 1e308;
        bad.year_days = 1.0;
        failures += expect_error(
            "T II progression overflow",
            qizheng::western::tertiary_ii_progression_moment(
                natal_jd, natal_jd + 2.0, bad));
    }

    failures += expect_error(
        "NaN UT1",
        qizheng::earth_orientation(std::nan(""), 2451545.0));
    failures += expect_error(
        "infinite TT",
        qizheng::earth_orientation(2451545.0, INFINITY));
    failures += expect_error(
        "obliquity zero",
        qizheng::western::angles(0.0, 0.0, 0.0));
    failures += expect_error(
        "latitude out of range",
        qizheng::western::angles(0.0, 23.4, 91.0));
    failures += expect_error(
        "latitude exactly a pole",
        qizheng::western::angles(0.0, 23.4, 90.0));
    failures += expect_error(
        "unknown house system",
        qizheng::western::house_cusps(
            static_cast<qizheng::western::HouseSystem>(99), 0.0, 23.4,
            0.0));
    failures += expect_error(
        "Placidus at 70N",
        qizheng::western::house_cusps(
            qizheng::western::HouseSystem::Placidus,
            qizheng::local_apparent_sidereal_time_deg(
                sample->gast_deg, qizheng::GeoLocation{70.0, 0.0}),
            sample->true_obliquity_deg, 70.0));
    const auto koch_at_66n = qizheng::western::house_cusps(
        qizheng::western::HouseSystem::Koch, sample->gast_deg,
        sample->true_obliquity_deg, 66.0);
    if (!koch_at_66n) {
        std::fprintf(stderr, "Koch at 66N: %s\n",
                     koch_at_66n.error().c_str());
        ++failures;
    }
    failures += expect_error(
        "Koch at 67N",
        qizheng::western::house_cusps(
            qizheng::western::HouseSystem::Koch, sample->gast_deg,
            sample->true_obliquity_deg, 67.0));
    failures += expect_error(
        "NaN zodiac longitude",
        qizheng::western::zodiac_position(std::nan("")));
    failures += expect_error(
        "NaN house longitude",
        qizheng::western::house_of_longitude(beijing_houses,
                                             std::nan("")));
    auto bad_cusps = beijing_houses;
    bad_cusps.cusp_longitudes_deg[0] = std::nan("");
    failures += expect_error(
        "NaN house cusp",
        qizheng::western::house_of_longitude(bad_cusps, 0.0));
    auto flat_cusps = beijing_houses;
    flat_cusps.cusp_longitudes_deg.fill(0.0);
    failures += expect_error(
        "house cusps without coverage",
        qizheng::western::house_of_longitude(flat_cusps, 0.0));

    StubProvider failing;
    failing.fail_pluto = true;
    failures += expect_error(
        "chart provider failure",
        qizheng::western::build_chart(failing, stub_request));
    auto bad_orb_request = stub_request;
    bad_orb_request.options.aspect_orbs.trine_deg = -1.0;
    failures += expect_error(
        "negative aspect orb",
        qizheng::western::build_chart(provider, bad_orb_request));
    constexpr std::array<
        std::optional<double> qizheng::western::AspectOrbs::*, 6>
        kMinorOrbFields = {
            &qizheng::western::AspectOrbs::semi_sextile_deg,
            &qizheng::western::AspectOrbs::semi_square_deg,
            &qizheng::western::AspectOrbs::quintile_deg,
            &qizheng::western::AspectOrbs::sesquiquadrate_deg,
            &qizheng::western::AspectOrbs::biquintile_deg,
            &qizheng::western::AspectOrbs::quincunx_deg,
        };
    for (const auto field : kMinorOrbFields) {
        auto bad_minor_request = stub_request;
        bad_minor_request.options.aspect_orbs.*field = -1.0;
        failures += expect_error(
            "negative optional aspect orb",
            qizheng::western::build_chart(provider,
                                          bad_minor_request));
    }
    auto bad_latitude_request = stub_request;
    bad_latitude_request.location.latitude_deg = 90.0;
    failures += expect_error(
        "chart latitude at pole",
        qizheng::western::build_chart(provider, bad_latitude_request));
    auto bad_longitude_request = stub_request;
    bad_longitude_request.location.longitude_deg = std::nan("");
    failures += expect_error(
        "chart non-finite longitude",
        qizheng::western::build_chart(provider, bad_longitude_request));
    auto bad_time_request = stub_request;
    bad_time_request.jd_tdb = std::nan("");
    failures += expect_error(
        "chart non-finite TDB",
        qizheng::western::build_chart(provider, bad_time_request));
    auto bad_house_request = stub_request;
    bad_house_request.options.house_system =
        static_cast<qizheng::western::HouseSystem>(99);
    failures += expect_error(
        "chart unknown house system",
        qizheng::western::build_chart(provider, bad_house_request));

    {
        const double solar_period = 360.0 / 0.95;
        const double lunar_period = 360.0 / 13.2;
        const auto solar_target =
            kStubBaseJd + solar_period + 0.5;
        const auto solar = qizheng::western::find_return(
            provider, qizheng::western::ReturnBody::Sun, 42.0,
            solar_target, 2.0);
        if (!solar ||
            solar->body != qizheng::western::ReturnBody::Sun ||
            !near_abs(solar->jd_tdb, kStubBaseJd + solar_period, 1e-6) ||
            !near_abs(solar->delta_days, -0.5, 1e-6) ||
            !near_angle(solar->longitude_deg, 42.0, 1e-6)) {
            std::puts("solar return moment mismatch");
            ++failures;
        }
        const auto lunar_target =
            kStubBaseJd + lunar_period + 0.1;
        const auto lunar = qizheng::western::find_return(
            provider, qizheng::western::ReturnBody::Moon, 193.0,
            lunar_target, 2.0);
        if (!lunar ||
            lunar->body != qizheng::western::ReturnBody::Moon ||
            !near_abs(lunar->jd_tdb, kStubBaseJd + lunar_period, 1e-6) ||
            !near_abs(lunar->delta_days, -0.1, 1e-6) ||
            !near_angle(lunar->longitude_deg, 193.0, 1e-6)) {
            std::puts("lunar return moment mismatch");
            ++failures;
        }
        const auto exact = qizheng::western::find_return(
            provider, qizheng::western::ReturnBody::Moon, 193.0,
            kStubBaseJd + lunar_period, 1.0);
        if (!exact ||
            !near_abs(exact->jd_tdb, kStubBaseJd + lunar_period, 1e-6) ||
            !near_abs(exact->delta_days, 0.0, 1e-6) ||
            !near_angle(exact->longitude_deg, 193.0, 1e-6)) {
            std::puts("exact return moment mismatch");
            ++failures;
        }
        const auto multiple_target =
            kStubBaseJd + 2.0 * lunar_period + 10.0;
        const auto multiple = qizheng::western::find_return(
            provider, qizheng::western::ReturnBody::Moon, 193.0,
            multiple_target, 30.0);
        if (!multiple ||
            !near_abs(multiple->jd_tdb,
                      kStubBaseJd + 2.0 * lunar_period, 1e-6) ||
            !near_abs(multiple->delta_days, -10.0, 1e-6)) {
            std::puts("nearest multiple lunar return mismatch");
            ++failures;
        }
        failures += expect_error(
            "no return in window",
            qizheng::western::find_return(
                provider, qizheng::western::ReturnBody::Sun, 42.0,
                kStubBaseJd + 10.0, 1.0));
        failures += expect_error(
            "unsupported return body",
            qizheng::western::find_return(
                provider,
                static_cast<qizheng::western::ReturnBody>(99), 42.0,
                kStubBaseJd, 1.0));
        failures += expect_error(
            "non-finite return natal longitude",
            qizheng::western::find_return(
                provider, qizheng::western::ReturnBody::Sun,
                std::nan(""), kStubBaseJd, 1.0));
        failures += expect_error(
            "non-finite return target time",
            qizheng::western::find_return(
                provider, qizheng::western::ReturnBody::Sun, 42.0,
                std::nan(""), 1.0));
        failures += expect_error(
            "non-positive return search span",
            qizheng::western::find_return(
                provider, qizheng::western::ReturnBody::Sun, 42.0,
                kStubBaseJd, 0.0));
        failures += expect_error(
            "return search span over 30 days",
            qizheng::western::find_return(
                provider, qizheng::western::ReturnBody::Sun, 42.0,
                kStubBaseJd, 30.5));
        StubProvider failing_return;
        failing_return.fail_sun = true;
        failures += expect_error(
            "return provider failure",
            qizheng::western::find_return(
                failing_return, qizheng::western::ReturnBody::Sun,
                42.0, kStubBaseJd, 1.0));
    }

    {
        using qizheng::western::LunarPhaseKind;

        StubProvider phase_stub;
        phase_stub.longitudes[0] = 0.0;
        phase_stub.speeds[0] = 0.9856;
        phase_stub.longitudes[1] = 0.0;
        phase_stub.speeds[1] = 13.176;
        const double relative_speed =
            13.176 - 0.9856;
        const double quarter_days =
            90.0 / relative_speed;
        const auto phases =
            qizheng::western::lunar_phase_times(
                phase_stub, kStubBaseJd,
                kStubBaseJd + 30.0);
        constexpr std::array<LunarPhaseKind, 5>
            kExpectedKinds = {
                LunarPhaseKind::NewMoon,
                LunarPhaseKind::FirstQuarter,
                LunarPhaseKind::FullMoon,
                LunarPhaseKind::LastQuarter,
                LunarPhaseKind::NewMoon,
            };
        if (!phases || phases->size() != 5) {
            std::fprintf(
                stderr, "lunar phase stub: %s\n",
                phases ? "count mismatch"
                       : phases.error().c_str());
            ++failures;
        } else {
            for (std::size_t index = 0;
                 index < phases->size(); ++index) {
                const auto& event = (*phases)[index];
                if (event.kind !=
                        kExpectedKinds[index] ||
                    !near_abs(
                        event.jd_tdb,
                        kStubBaseJd +
                            static_cast<double>(index) *
                                quarter_days,
                        1e-7)) {
                    std::fprintf(
                        stderr,
                        "lunar phase stub event %zu "
                        "mismatch\n",
                        index);
                    ++failures;
                }
                const double angle =
                    normalize_degrees(
                        13.176 *
                            (event.jd_tdb -
                             kStubBaseJd) -
                        0.9856 *
                            (event.jd_tdb -
                             kStubBaseJd));
                const double expected_angle =
                    index == 4
                        ? 0.0
                        : 90.0 *
                              static_cast<double>(index);
                if (!near_angle(angle,
                                expected_angle,
                                1e-6)) {
                    std::fprintf(
                        stderr,
                        "lunar phase stub angle %zu "
                        "mismatch\n",
                        index);
                    ++failures;
                }
            }
        }

        const auto no_events =
            qizheng::western::lunar_phase_times(
                phase_stub, kStubBaseJd + 1.0,
                kStubBaseJd + 2.0);
        if (!no_events || !no_events->empty()) {
            std::puts(
                "lunar phase stub empty window mismatch");
            ++failures;
        }
        const auto first_quarter_only =
            qizheng::western::lunar_phase_times(
                phase_stub, kStubBaseJd + 0.1,
                kStubBaseJd + quarter_days +
                    0.01);
        if (!first_quarter_only ||
            first_quarter_only->size() != 1 ||
            first_quarter_only->front().kind !=
                LunarPhaseKind::FirstQuarter) {
            std::puts(
                "lunar phase stub first quarter "
                "window mismatch");
            ++failures;
        }

        constexpr std::array<LunarPhaseKind, 4>
            kPhaseKinds = {
                LunarPhaseKind::NewMoon,
                LunarPhaseKind::FirstQuarter,
                LunarPhaseKind::FullMoon,
                LunarPhaseKind::LastQuarter,
            };
        constexpr std::array<std::string_view, 4>
            kPhaseNames = {
                "新月", "上弦", "满月", "下弦",
            };
        for (std::size_t index = 0;
             index < kPhaseKinds.size(); ++index) {
            if (qizheng::western::lunar_phase_name(
                    kPhaseKinds[index]) !=
                kPhaseNames[index]) {
                std::fprintf(
                    stderr,
                    "lunar phase name %zu mismatch\n",
                    index);
                ++failures;
            }
        }
        if (!qizheng::western::lunar_phase_name(
                 static_cast<LunarPhaseKind>(99))
                 .empty()) {
            std::puts(
                "unknown lunar phase name should be "
                "empty");
            ++failures;
        }

        failures += expect_error(
            "lunar phase non-finite start",
            qizheng::western::lunar_phase_times(
                phase_stub, std::nan(""),
                kStubBaseJd + 30.0));
        failures += expect_error(
            "lunar phase non-finite end",
            qizheng::western::lunar_phase_times(
                phase_stub, kStubBaseJd,
                std::nan("")));
        failures += expect_error(
            "lunar phase inverted window",
            qizheng::western::lunar_phase_times(
                phase_stub, kStubBaseJd + 1.0,
                kStubBaseJd));
        failures += expect_error(
            "lunar phase empty window",
            qizheng::western::lunar_phase_times(
                phase_stub, kStubBaseJd,
                kStubBaseJd));
        failures += expect_error(
            "lunar phase span too wide",
            qizheng::western::lunar_phase_times(
                phase_stub, kStubBaseJd,
                kStubBaseJd + 400.5));
        StubProvider failing_phase;
        failing_phase.fail_sun = true;
        failures += expect_error(
            "lunar phase provider failure",
            qizheng::western::lunar_phase_times(
                failing_phase, kStubBaseJd,
                kStubBaseJd + 30.0));
    }

    {
        using qizheng::Body;
        using qizheng::western::ClassicalRuler;
        using qizheng::western::DispositorSet;
        using qizheng::western::DispositorTermination;

        const qizheng::western::ChartRequest
            dispositor_request{
                2451545.0, 2451545.0, 2451545.0,
                qizheng::GeoLocation{0.0, 0.0}};
        const auto make_dispositor_chart =
            [&](const std::array<double, 7>& longitudes) {
                qizheng::western::Chart chart{
                    dispositor_request,
                    qizheng::EarthOrientation{},
                    qizheng::western::Angles{},
                    qizheng::western::HouseCusps{},
                    {},
                    {}};
                for (std::size_t index = 0;
                     index < qizheng::western::kBodyCount;
                     ++index) {
                    chart.bodies[index].body =
                        qizheng::western::kBodyOrder[index];
                    chart.bodies[index].ecliptic
                        .longitude_deg = 45.0;
                }
                for (std::size_t index = 0;
                     index < longitudes.size(); ++index) {
                    chart.bodies[index].ecliptic
                        .longitude_deg = longitudes[index];
                }
                return chart;
            };
        const auto same_dispositors =
            [](const DispositorSet& left,
               const DispositorSet& right) {
                if (left.final_dispositors !=
                        right.final_dispositors ||
                    left.cycles != right.cycles) {
                    return false;
                }
                for (std::size_t index = 0; index < 7;
                     ++index) {
                    const auto& a = left.chains[index];
                    const auto& b = right.chains[index];
                    if (a.subject != b.subject ||
                        a.chain != b.chain ||
                        a.termination != b.termination ||
                        a.cycle_members !=
                            b.cycle_members ||
                        a.is_self_disposed !=
                            b.is_self_disposed) {
                        return false;
                    }
                }
                return true;
            };
        const auto is_self_final =
            [](const DispositorSet& set,
               std::size_t index) {
                const auto& chain = set.chains[index];
                const auto expected =
                    static_cast<ClassicalRuler>(index);
                return chain.subject == expected &&
                       chain.chain.size() == 1 &&
                       chain.chain[0] == expected &&
                       chain.termination ==
                           DispositorTermination::
                               FinalDispositor &&
                       chain.cycle_members.empty() &&
                       chain.is_self_disposed;
            };

        const std::array<double, 7> all_self = {
            130.0, 100.0, 70.0, 40.0, 10.0,
            250.0, 280.0,
        };
        const auto all_self_result =
            qizheng::western::dispositor_chains(
                make_dispositor_chart(all_self));
        if (!all_self_result) {
            std::fprintf(
                stderr,
                "dispositor chains all self: %s\n",
                all_self_result.error().c_str());
            ++failures;
        } else {
            bool valid =
                all_self_result->final_dispositors.size() ==
                    7 &&
                all_self_result->cycles.empty();
            for (std::size_t index = 0;
                 index < 7 && valid; ++index) {
                if (!is_self_final(
                        *all_self_result, index) ||
                    all_self_result
                            ->final_dispositors[index] !=
                        static_cast<ClassicalRuler>(
                            index)) {
                    valid = false;
                }
            }
            if (!valid) {
                std::puts(
                    "dispositor chains all self "
                    "mismatch");
                ++failures;
            }
        }

        const std::array<double, 7> chains_to_final = {
            130.0, 10.0, 70.0, 40.0, 135.0,
            250.0, 280.0,
        };
        const auto chains_to_final_result =
            qizheng::western::dispositor_chains(
                make_dispositor_chart(
                    chains_to_final));
        if (!chains_to_final_result) {
            std::fprintf(
                stderr,
                "dispositor chains final: %s\n",
                chains_to_final_result
                    .error()
                    .c_str());
            ++failures;
        } else {
            const auto& moon =
                chains_to_final_result->chains[1];
            const auto& mars =
                chains_to_final_result->chains[4];
            const bool valid =
                moon.chain ==
                    std::vector<ClassicalRuler>{
                        ClassicalRuler::Moon,
                        ClassicalRuler::Mars,
                        ClassicalRuler::Sun} &&
                moon.termination ==
                    DispositorTermination::
                        FinalDispositor &&
                moon.cycle_members.empty() &&
                !moon.is_self_disposed &&
                mars.chain ==
                    std::vector<ClassicalRuler>{
                        ClassicalRuler::Mars,
                        ClassicalRuler::Sun} &&
                mars.termination ==
                    DispositorTermination::
                        FinalDispositor &&
                mars.cycle_members.empty() &&
                !mars.is_self_disposed &&
                chains_to_final_result
                        ->final_dispositors ==
                    std::vector<ClassicalRuler>{
                        ClassicalRuler::Sun,
                        ClassicalRuler::Mercury,
                        ClassicalRuler::Venus,
                        ClassicalRuler::Jupiter,
                        ClassicalRuler::Saturn} &&
                chains_to_final_result->cycles.empty();
            if (!valid) {
                std::puts(
                    "dispositor chains final "
                    "mismatch");
                ++failures;
            }
        }

        const std::array<double, 7> mutual = {
            130.0, 100.0, 250.0, 40.0, 10.0,
            70.0, 280.0,
        };
        const auto mutual_result =
            qizheng::western::dispositor_chains(
                make_dispositor_chart(mutual));
        if (!mutual_result) {
            std::fprintf(
                stderr,
                "dispositor chains mutual: %s\n",
                mutual_result.error().c_str());
            ++failures;
        } else {
            const auto& mercury =
                mutual_result->chains[2];
            const auto& jupiter =
                mutual_result->chains[5];
            const bool valid =
                mercury.chain ==
                    std::vector<ClassicalRuler>{
                        ClassicalRuler::Mercury,
                        ClassicalRuler::Jupiter} &&
                mercury.termination ==
                    DispositorTermination::
                        TerminalCycle &&
                mercury.cycle_members ==
                    std::vector<ClassicalRuler>{
                        ClassicalRuler::Mercury,
                        ClassicalRuler::Jupiter} &&
                !mercury.is_self_disposed &&
                jupiter.chain ==
                    std::vector<ClassicalRuler>{
                        ClassicalRuler::Jupiter,
                        ClassicalRuler::Mercury} &&
                jupiter.termination ==
                    DispositorTermination::
                        TerminalCycle &&
                jupiter.cycle_members ==
                    std::vector<ClassicalRuler>{
                        ClassicalRuler::Jupiter,
                        ClassicalRuler::Mercury} &&
                !jupiter.is_self_disposed &&
                mutual_result->final_dispositors ==
                    std::vector<ClassicalRuler>{
                        ClassicalRuler::Sun,
                        ClassicalRuler::Moon,
                        ClassicalRuler::Venus,
                        ClassicalRuler::Mars,
                        ClassicalRuler::Saturn} &&
                mutual_result->cycles.size() == 1 &&
                mutual_result->cycles[0] ==
                    std::vector<ClassicalRuler>{
                        ClassicalRuler::Mercury,
                        ClassicalRuler::Jupiter};
            if (!valid) {
                std::puts(
                    "dispositor chains mutual "
                    "mismatch");
                ++failures;
            }
        }

        const std::array<double, 7> three_cycle = {
            100.0, 280.0, 70.0, 40.0, 100.0,
            250.0, 130.0,
        };
        const auto three_cycle_result =
            qizheng::western::dispositor_chains(
                make_dispositor_chart(three_cycle));
        if (!three_cycle_result) {
            std::fprintf(
                stderr,
                "dispositor chains three cycle: "
                "%s\n",
                three_cycle_result
                    .error()
                    .c_str());
            ++failures;
        } else {
            const auto& sun =
                three_cycle_result->chains[0];
            const auto& moon =
                three_cycle_result->chains[1];
            const auto& mars =
                three_cycle_result->chains[4];
            const auto& saturn =
                three_cycle_result->chains[6];
            const bool valid =
                sun.chain ==
                    std::vector<ClassicalRuler>{
                        ClassicalRuler::Sun,
                        ClassicalRuler::Moon,
                        ClassicalRuler::Saturn} &&
                sun.cycle_members ==
                    std::vector<ClassicalRuler>{
                        ClassicalRuler::Sun,
                        ClassicalRuler::Moon,
                        ClassicalRuler::Saturn} &&
                moon.chain ==
                    std::vector<ClassicalRuler>{
                        ClassicalRuler::Moon,
                        ClassicalRuler::Saturn,
                        ClassicalRuler::Sun} &&
                moon.cycle_members ==
                    std::vector<ClassicalRuler>{
                        ClassicalRuler::Moon,
                        ClassicalRuler::Saturn,
                        ClassicalRuler::Sun} &&
                saturn.chain ==
                    std::vector<ClassicalRuler>{
                        ClassicalRuler::Saturn,
                        ClassicalRuler::Sun,
                        ClassicalRuler::Moon} &&
                mars.chain ==
                    std::vector<ClassicalRuler>{
                        ClassicalRuler::Mars,
                        ClassicalRuler::Moon,
                        ClassicalRuler::Saturn,
                        ClassicalRuler::Sun} &&
                mars.cycle_members ==
                    std::vector<ClassicalRuler>{
                        ClassicalRuler::Moon,
                        ClassicalRuler::Saturn,
                        ClassicalRuler::Sun} &&
                mars.termination ==
                    DispositorTermination::
                        TerminalCycle &&
                !mars.is_self_disposed &&
                three_cycle_result
                        ->final_dispositors ==
                    std::vector<ClassicalRuler>{
                        ClassicalRuler::Mercury,
                        ClassicalRuler::Venus,
                        ClassicalRuler::Jupiter} &&
                three_cycle_result->cycles.size() ==
                    1 &&
                three_cycle_result->cycles[0] ==
                    std::vector<ClassicalRuler>{
                        ClassicalRuler::Sun,
                        ClassicalRuler::Moon,
                        ClassicalRuler::Saturn};
            if (!valid) {
                std::puts(
                    "dispositor chains three "
                    "cycle mismatch");
                ++failures;
            }
        }

        const std::array<double, 7> normalized = {
            130.0, 100.0, 70.0, -10.0, 10.0,
            250.0, 280.0,
        };
        const auto normalized_result =
            qizheng::western::dispositor_chains(
                make_dispositor_chart(normalized));
        if (!normalized_result) {
            std::fprintf(
                stderr,
                "dispositor chains normalized: %s\n",
                normalized_result.error().c_str());
            ++failures;
        } else {
            const auto& venus =
                normalized_result->chains[3];
            if (venus.chain !=
                    std::vector<ClassicalRuler>{
                        ClassicalRuler::Venus,
                        ClassicalRuler::Jupiter} ||
                venus.termination !=
                    DispositorTermination::
                        FinalDispositor ||
                venus.is_self_disposed ||
                normalized_result
                        ->final_dispositors !=
                    std::vector<ClassicalRuler>{
                        ClassicalRuler::Sun,
                        ClassicalRuler::Moon,
                        ClassicalRuler::Mercury,
                        ClassicalRuler::Mars,
                        ClassicalRuler::Jupiter,
                        ClassicalRuler::Saturn}) {
                std::puts(
                    "dispositor chains normalized "
                    "mismatch");
                ++failures;
            }
        }

        if (chains_to_final_result) {
            auto isolated = make_dispositor_chart(
                chains_to_final);
            isolated.bodies[0].ecliptic
                .latitude_deg = std::nan("");
            isolated.bodies[7].ecliptic
                .longitude_deg = std::nan("");
            isolated.bodies[8].ecliptic
                .longitude_deg = std::nan("");
            isolated.bodies[9].ecliptic
                .longitude_deg = std::nan("");
            isolated.angles.ascendant_deg =
                std::nan("");
            isolated.angles.midheaven_deg =
                std::nan("");
            isolated.houses.cusp_longitudes_deg
                .fill(std::nan(""));
            const auto isolated_result =
                qizheng::western::dispositor_chains(
                    isolated);
            if (!isolated_result ||
                !same_dispositors(
                    *isolated_result,
                    *chains_to_final_result)) {
                std::puts(
                    "dispositor chains isolation "
                    "mismatch");
                ++failures;
            }
        }

        auto non_finite =
            make_dispositor_chart(chains_to_final);
        non_finite.bodies[0].ecliptic
            .longitude_deg = std::nan("");
        failures += expect_error(
            "dispositor chains non-finite",
            qizheng::western::dispositor_chains(
                non_finite));
        auto missing_body =
            make_dispositor_chart(chains_to_final);
        missing_body.bodies[0].body =
            qizheng::Body::Uranus;
        failures += expect_error(
            "dispositor chains missing classical body",
            qizheng::western::dispositor_chains(
                missing_body));
    }

    {
        using qizheng::Body;
        using qizheng::western::AspectKind;
        using qizheng::western::AspectOrbs;

        const qizheng::western::ChartRequest
            light_request{
                2451545.0, 2451545.0, 2451545.0,
                qizheng::GeoLocation{0.0, 0.0}};
        const auto make_light_chart =
            [&](const std::array<double, 7>& longitudes,
                const std::array<double, 7>& speeds) {
                qizheng::western::Chart chart{
                    light_request,
                    qizheng::EarthOrientation{},
                    qizheng::western::Angles{},
                    qizheng::western::HouseCusps{},
                    {},
                    {}};
                for (std::size_t index = 0;
                     index < qizheng::western::kBodyCount;
                     ++index) {
                    chart.bodies[index].body =
                        qizheng::western::kBodyOrder[index];
                    chart.bodies[index].ecliptic
                        .longitude_deg = 200.0;
                    chart.bodies[index]
                        .longitude_speed_deg_per_day = 0.0;
                }
                for (std::size_t index = 0;
                     index < longitudes.size(); ++index) {
                    chart.bodies[index].ecliptic
                        .longitude_deg = longitudes[index];
                    chart.bodies[index]
                        .longitude_speed_deg_per_day =
                        speeds[index];
                }
                return chart;
            };

        const std::array<double, 7> translation_lon = {
            255.0, 5.0, 25.0, 40.0, 80.0, 10.0, 0.0,
        };
        const std::array<double, 7> translation_speed = {
            0.0, 13.0, 0.0, 0.0, 0.0, 0.0, 0.0,
        };
        const auto translation_chart =
            make_light_chart(translation_lon,
                             translation_speed);
        const auto translations =
            qizheng::western::translations_of_light(
                translation_chart);
        if (!translations) {
            std::fprintf(
                stderr,
                "translations of light: %s\n",
                translations.error().c_str());
            ++failures;
        } else if (translations->size() != 1) {
            std::fprintf(
                stderr,
                "translations of light count %zu\n",
                translations->size());
            ++failures;
        } else {
            const auto& event = translations->front();
            if (event.translator != Body::Moon ||
                event.source != Body::Saturn ||
                event.target != Body::Jupiter ||
                event.source_aspect !=
                    AspectKind::Conjunction ||
                event.target_aspect !=
                    AspectKind::Conjunction ||
                !near_abs(event.source_orb_deg,
                          5.0, 1e-9) ||
                !near_abs(event.target_orb_deg,
                          5.0, 1e-9)) {
                std::puts(
                    "translations of light mismatch");
                ++failures;
            }
        }

        const std::array<double, 7> applying_both_lon = {
            255.0, 5.0, 25.0, 40.0, 80.0, 12.0,
            10.0,
        };
        const auto no_translation =
            qizheng::western::translations_of_light(
                make_light_chart(
                    applying_both_lon,
                    translation_speed));
        if (!no_translation ||
            !no_translation->empty()) {
            std::puts(
                "translations of light requiring "
                "separation mismatch");
            ++failures;
        }

        const std::array<double, 7>
            heavy_translator_lon = {
                255.0, 0.0, 25.0, 40.0, 80.0, 5.0,
                10.0,
            };
        const std::array<double, 7>
            heavy_translator_speed = {
                0.0, 0.0, 0.0, 0.0, 0.0, 13.0, 0.0,
            };
        const auto no_weight_translation =
            qizheng::western::translations_of_light(
                make_light_chart(
                    heavy_translator_lon,
                    heavy_translator_speed));
        if (!no_weight_translation ||
            !no_weight_translation->empty()) {
            std::puts(
                "translations of light weight "
                "mismatch");
            ++failures;
        }

        const std::array<double, 7> collection_lon = {
            200.0, 250.0, 58.0, 92.0, 300.0, 40.0,
            0.0,
        };
        const std::array<double, 7> collection_speed = {
            0.0, 0.0, 1.2, -1.5, 0.0, 0.0, 0.0,
        };
        const auto collection_chart =
            make_light_chart(collection_lon,
                             collection_speed);
        const auto collections =
            qizheng::western::collections_of_light(
                collection_chart);
        if (!collections) {
            std::fprintf(
                stderr,
                "collections of light: %s\n",
                collections.error().c_str());
            ++failures;
        } else if (collections->size() != 1) {
            std::fprintf(
                stderr,
                "collections of light count %zu\n",
                collections->size());
            ++failures;
        } else {
            const auto& event = collections->front();
            if (event.collector != Body::Saturn ||
                event.first != Body::Mercury ||
                event.second != Body::Venus ||
                event.first_aspect !=
                    AspectKind::Sextile ||
                event.second_aspect !=
                    AspectKind::Square ||
                !near_abs(event.first_orb_deg,
                          2.0, 1e-9) ||
                !near_abs(event.second_orb_deg,
                          2.0, 1e-9)) {
                std::puts(
                    "collections of light mismatch");
                ++failures;
            }
        }

        const std::array<double, 7>
            collection_aspect_lon = {
                200.0, 250.0, 58.0, 62.0, 300.0, 40.0,
                0.0,
            };
        const std::array<double, 7>
            collection_aspect_speed = {
                0.0, 0.0, 1.2, -1.2, 0.0, 0.0, 0.0,
            };
        const auto no_collection =
            qizheng::western::collections_of_light(
                make_light_chart(
                    collection_aspect_lon,
                    collection_aspect_speed));
        if (!no_collection ||
            !no_collection->empty()) {
            std::puts(
                "collections of light requiring "
                "non-aspect mismatch");
            ++failures;
        }

        auto isolated = make_light_chart(
            collection_lon, collection_speed);
        isolated.bodies[0].ecliptic
            .latitude_deg = std::nan("");
        isolated.bodies[7].ecliptic
            .longitude_deg = std::nan("");
        isolated.bodies[8].ecliptic
            .longitude_deg = std::nan("");
        isolated.bodies[9].ecliptic
            .longitude_deg = std::nan("");
        isolated.bodies[7]
            .longitude_speed_deg_per_day =
            std::nan("");
        isolated.bodies[8]
            .longitude_speed_deg_per_day =
            std::nan("");
        isolated.bodies[9]
            .longitude_speed_deg_per_day =
            std::nan("");
        isolated.angles.ascendant_deg =
            std::nan("");
        isolated.angles.midheaven_deg =
            std::nan("");
        isolated.houses.cusp_longitudes_deg
            .fill(std::nan(""));
        const auto isolated_collections =
            qizheng::western::collections_of_light(
                isolated);
        if (!isolated_collections ||
            isolated_collections->size() != 1 ||
            isolated_collections->front().collector !=
                Body::Saturn) {
            std::puts(
                "collections of light isolation "
                "mismatch");
            ++failures;
        }

        auto non_finite_speed = make_light_chart(
            translation_lon, translation_speed);
        non_finite_speed.bodies[1]
            .longitude_speed_deg_per_day =
            std::nan("");
        failures += expect_error(
            "translations of light non-finite speed",
            qizheng::western::translations_of_light(
                non_finite_speed));
        failures += expect_error(
            "collections of light non-finite speed",
            qizheng::western::collections_of_light(
                non_finite_speed));

        auto missing_light_body = make_light_chart(
            translation_lon, translation_speed);
        missing_light_body.bodies[0].body =
            qizheng::Body::Uranus;
        failures += expect_error(
            "translations of light missing body",
            qizheng::western::translations_of_light(
                missing_light_body));
        failures += expect_error(
            "collections of light missing body",
            qizheng::western::collections_of_light(
                missing_light_body));

        AspectOrbs invalid_orbs;
        invalid_orbs.trine_deg = -1.0;
        failures += expect_error(
            "translations of light invalid orbs",
            qizheng::western::translations_of_light(
                translation_chart, invalid_orbs));
        failures += expect_error(
            "collections of light invalid orbs",
            qizheng::western::collections_of_light(
                collection_chart, invalid_orbs));
    }

    {
        using qizheng::Body;
        using qizheng::western::BesiegementOptions;

        const qizheng::western::ChartRequest
            besiegement_request{
                2451545.0, 2451545.0, 2451545.0,
                qizheng::GeoLocation{0.0, 0.0}};
        const auto make_besiegement_chart =
            [&](const std::array<double, 7>& longitudes) {
                qizheng::western::Chart chart{
                    besiegement_request,
                    qizheng::EarthOrientation{},
                    qizheng::western::Angles{},
                    qizheng::western::HouseCusps{},
                    {},
                    {}};
                for (std::size_t index = 0;
                     index < qizheng::western::kBodyCount;
                     ++index) {
                    chart.bodies[index].body =
                        qizheng::western::kBodyOrder[index];
                    chart.bodies[index].ecliptic
                        .longitude_deg = 200.0;
                    chart.bodies[index]
                        .longitude_speed_deg_per_day = 0.0;
                }
                for (std::size_t index = 0;
                     index < longitudes.size(); ++index) {
                    chart.bodies[index].ecliptic
                        .longitude_deg = longitudes[index];
                }
                return chart;
            };
        const auto matches_event =
            [](const auto& result, Body target,
               Body behind, Body ahead,
               double behind_gap,
               double ahead_gap) {
                if (!result || result->size() != 1) {
                    return false;
                }
                const auto& event = result->front();
                return event.target == target &&
                       event.behind == behind &&
                       event.ahead == ahead &&
                       near_abs(event.behind_gap_deg,
                                behind_gap, 1e-9) &&
                       near_abs(event.ahead_gap_deg,
                                ahead_gap, 1e-9);
            };
        const std::array<double, 7> lilly = {
            200.0, 220.0, 250.0, 13.0, 10.0,
            300.0, 15.0,
        };
        const auto lilly_chart =
            make_besiegement_chart(lilly);
        if (!matches_event(
                qizheng::western::besiegements(
                    lilly_chart),
                Body::Venus, Body::Mars,
                Body::Saturn, 3.0, 2.0)) {
            std::puts(
                "besiegement lilly example "
                "mismatch");
            ++failures;
        }
        const std::array<double, 7> swapped = {
            200.0, 220.0, 250.0, 13.0, 15.0,
            300.0, 10.0,
        };
        if (!matches_event(
                qizheng::western::besiegements(
                    make_besiegement_chart(swapped)),
                Body::Venus, Body::Saturn,
                Body::Mars, 3.0, 2.0)) {
            std::puts(
                "besiegement swapped malefics "
                "mismatch");
            ++failures;
        }
        const std::array<double, 7> wrapped = {
            200.0, 220.0, 250.0, 1.0, 359.0,
            300.0, 3.0,
        };
        if (!matches_event(
                qizheng::western::besiegements(
                    make_besiegement_chart(wrapped)),
                Body::Venus, Body::Mars,
                Body::Saturn, 2.0, 2.0)) {
            std::puts(
                "besiegement wrap mismatch");
            ++failures;
        }
        const std::array<double, 7> cross_sign = {
            200.0, 220.0, 250.0, 29.0, 27.0,
            300.0, 31.0,
        };
        if (!matches_event(
                qizheng::western::besiegements(
                    make_besiegement_chart(cross_sign)),
                Body::Venus, Body::Mars,
                Body::Saturn, 2.0, 2.0)) {
            std::puts(
                "besiegement cross-sign mismatch");
            ++failures;
        }
        const std::array<double, 7> orb_edge = {
            200.0, 220.0, 250.0, 13.0, 10.0,
            300.0, 26.0,
        };
        const auto orb_chart =
            make_besiegement_chart(orb_edge);
        const auto default_orb_result =
            qizheng::western::besiegements(
                orb_chart);
        BesiegementOptions wide;
        wide.orb_deg = 13.0;
        const auto wide_orb_result =
            qizheng::western::besiegements(
                orb_chart, wide);
        if (!default_orb_result ||
            !default_orb_result->empty() ||
            !matches_event(
                wide_orb_result, Body::Venus,
                Body::Mars, Body::Saturn,
                3.0, 13.0)) {
            std::puts(
                "besiegement orb boundary "
                "mismatch");
            ++failures;
        }
        const std::array<double, 7> two_targets = {
            200.0, 6.0, 250.0, 5.0, 0.0,
            300.0, 10.0,
        };
        const auto two_result =
            qizheng::western::besiegements(
                make_besiegement_chart(two_targets));
        bool two_ok =
            two_result && two_result->size() == 2;
        if (two_ok) {
            const auto& moon = (*two_result)[0];
            const auto& venus = (*two_result)[1];
            two_ok =
                moon.target == Body::Moon &&
                moon.behind == Body::Mars &&
                moon.ahead == Body::Saturn &&
                near_abs(moon.behind_gap_deg,
                         6.0, 1e-9) &&
                near_abs(moon.ahead_gap_deg,
                         4.0, 1e-9) &&
                venus.target == Body::Venus &&
                venus.behind == Body::Mars &&
                venus.ahead == Body::Saturn &&
                near_abs(venus.behind_gap_deg,
                         5.0, 1e-9) &&
                near_abs(venus.ahead_gap_deg,
                         5.0, 1e-9);
        }
        if (!two_ok) {
            std::puts(
                "besiegement multiple targets or "
                "ordering mismatch");
            ++failures;
        }
        const std::array<double, 7>
            conjunct_malefic = {
                200.0, 220.0, 250.0, 10.0, 10.0,
                300.0, 20.0,
            };
        const auto conjunct_result =
            qizheng::western::besiegements(
                make_besiegement_chart(
                    conjunct_malefic));
        if (!conjunct_result ||
            !conjunct_result->empty()) {
            std::puts(
                "besiegement conjunct malefic "
                "mismatch");
            ++failures;
        }
        auto isolated =
            make_besiegement_chart(lilly);
        for (std::size_t index = 0; index < 7;
             ++index) {
            isolated.bodies[index]
                .longitude_speed_deg_per_day =
                std::nan("");
        }
        isolated.bodies[0].ecliptic
            .latitude_deg = std::nan("");
        isolated.bodies[7].ecliptic
            .longitude_deg = std::nan("");
        isolated.bodies[8].ecliptic
            .longitude_deg = std::nan("");
        isolated.bodies[9].ecliptic
            .longitude_deg = std::nan("");
        isolated.bodies[7]
            .longitude_speed_deg_per_day =
            std::nan("");
        isolated.bodies[8]
            .longitude_speed_deg_per_day =
            std::nan("");
        isolated.bodies[9]
            .longitude_speed_deg_per_day =
            std::nan("");
        isolated.angles.ascendant_deg =
            std::nan("");
        isolated.angles.midheaven_deg =
            std::nan("");
        isolated.houses.cusp_longitudes_deg
            .fill(std::nan(""));
        if (!matches_event(
                qizheng::western::besiegements(
                    isolated),
                Body::Venus, Body::Mars,
                Body::Saturn, 3.0, 2.0)) {
            std::puts(
                "besiegement isolation mismatch");
            ++failures;
        }
        auto non_finite_lon =
            make_besiegement_chart(lilly);
        non_finite_lon.bodies[1].ecliptic
            .longitude_deg = std::nan("");
        failures += expect_error(
            "besiegement non-finite longitude",
            qizheng::western::besiegements(
                non_finite_lon));
        auto missing_body =
            make_besiegement_chart(lilly);
        missing_body.bodies[0].body =
            qizheng::Body::Uranus;
        failures += expect_error(
            "besiegement missing classical body",
            qizheng::western::besiegements(
                missing_body));
        BesiegementOptions negative;
        negative.orb_deg = -1.0;
        failures += expect_error(
            "besiegement negative orb",
            qizheng::western::besiegements(
                lilly_chart, negative));
        BesiegementOptions non_finite_orb;
        non_finite_orb.orb_deg = std::nan("");
        failures += expect_error(
            "besiegement non-finite orb",
            qizheng::western::besiegements(
                lilly_chart, non_finite_orb));
        BesiegementOptions half_circle;
        half_circle.orb_deg = 180.0;
        failures += expect_error(
            "besiegement orb not less than 180",
            qizheng::western::besiegements(
                lilly_chart, half_circle));
        const std::array<double, 7> benefic = {
            200.0, 13.0, 250.0, 10.0, 300.0,
            15.0, 320.0,
        };
        const auto benefic_chart =
            make_besiegement_chart(benefic);
        if (!matches_event(
                qizheng::western::benefic_besiegements(
                    benefic_chart),
                Body::Moon, Body::Venus,
                Body::Jupiter, 3.0, 2.0)) {
            std::puts(
                "benefic besiegement example "
                "mismatch");
            ++failures;
        }
        const std::array<double, 7> benefic_swapped = {
            200.0, 13.0, 250.0, 15.0, 300.0,
            10.0, 320.0,
        };
        if (!matches_event(
                qizheng::western::benefic_besiegements(
                    make_besiegement_chart(
                        benefic_swapped)),
                Body::Moon, Body::Jupiter,
                Body::Venus, 3.0, 2.0)) {
            std::puts(
                "benefic besiegement swapped "
                "benefics mismatch");
            ++failures;
        }
        const std::array<double, 7> benefic_wrapped = {
            200.0, 0.0, 250.0, 1.0, 300.0,
            359.0, 320.0,
        };
        if (!matches_event(
                qizheng::western::benefic_besiegements(
                    make_besiegement_chart(
                        benefic_wrapped)),
                Body::Moon, Body::Jupiter,
                Body::Venus, 1.0, 1.0)) {
            std::puts(
                "benefic besiegement wrap mismatch");
            ++failures;
        }
        const std::array<double, 7> benefic_between = {
            200.0, 13.0, 250.0, 10.0, 14.0,
            15.0, 320.0,
        };
        const auto between_result =
            qizheng::western::benefic_besiegements(
                make_besiegement_chart(benefic_between));
        bool between_ok =
            between_result && between_result->size() == 2;
        if (between_ok) {
            const auto& moon = (*between_result)[0];
            const auto& mars = (*between_result)[1];
            between_ok =
                moon.target == Body::Moon &&
                moon.behind == Body::Venus &&
                moon.ahead == Body::Jupiter &&
                near_abs(moon.behind_gap_deg, 3.0,
                         1e-9) &&
                near_abs(moon.ahead_gap_deg, 2.0,
                         1e-9) &&
                mars.target == Body::Mars &&
                mars.behind == Body::Venus &&
                mars.ahead == Body::Jupiter &&
                near_abs(mars.behind_gap_deg, 4.0,
                         1e-9) &&
                near_abs(mars.ahead_gap_deg, 1.0,
                         1e-9);
        }
        if (!between_ok) {
            std::puts(
                "benefic besiegement intermediate "
                "planet mismatch");
            ++failures;
        }
        const std::array<double, 7> benefic_orb = {
            200.0, 13.0, 250.0, 10.0, 300.0,
            26.0, 320.0,
        };
        const auto benefic_orb_chart =
            make_besiegement_chart(benefic_orb);
        const auto default_benefic_orb =
            qizheng::western::benefic_besiegements(
                benefic_orb_chart);
        BesiegementOptions wide_benefic;
        wide_benefic.orb_deg = 13.0;
        if (!default_benefic_orb ||
            !default_benefic_orb->empty() ||
            !matches_event(
                qizheng::western::benefic_besiegements(
                    benefic_orb_chart,
                    wide_benefic),
                Body::Moon, Body::Venus,
                Body::Jupiter, 3.0, 13.0)) {
            std::puts(
                "benefic besiegement orb boundary "
                "mismatch");
            ++failures;
        }
        const std::array<double, 7> benefic_conjunct = {
            200.0, 10.0, 250.0, 10.0, 300.0,
            20.0, 320.0,
        };
        const auto conjunct_benefic =
            qizheng::western::benefic_besiegements(
                make_besiegement_chart(
                    benefic_conjunct));
        if (!conjunct_benefic ||
            !conjunct_benefic->empty()) {
            std::puts(
                "benefic besiegement conjunct "
                "benefic mismatch");
            ++failures;
        }
        auto isolated_benefic = benefic_chart;
        for (std::size_t index = 0; index < 7;
             ++index) {
            isolated_benefic.bodies[index]
                .longitude_speed_deg_per_day =
                std::nan("");
        }
        isolated_benefic.bodies[0].ecliptic
            .latitude_deg = std::nan("");
        isolated_benefic.bodies[7].ecliptic
            .longitude_deg = std::nan("");
        isolated_benefic.bodies[8].ecliptic
            .longitude_deg = std::nan("");
        isolated_benefic.bodies[9].ecliptic
            .longitude_deg = std::nan("");
        isolated_benefic.angles.ascendant_deg =
            std::nan("");
        isolated_benefic.angles.midheaven_deg =
            std::nan("");
        isolated_benefic.houses.cusp_longitudes_deg
            .fill(std::nan(""));
        if (!matches_event(
                qizheng::western::benefic_besiegements(
                    isolated_benefic),
                Body::Moon, Body::Venus,
                Body::Jupiter, 3.0, 2.0)) {
            std::puts(
                "benefic besiegement isolation "
                "mismatch");
            ++failures;
        }
        auto non_finite_benefic =
            make_besiegement_chart(benefic);
        non_finite_benefic.bodies[1].ecliptic
            .longitude_deg = std::nan("");
        failures += expect_error(
            "benefic besiegement non-finite longitude",
            qizheng::western::benefic_besiegements(
                non_finite_benefic));
        auto missing_benefic =
            make_besiegement_chart(benefic);
        missing_benefic.bodies[0].body =
            qizheng::Body::Uranus;
        failures += expect_error(
            "benefic besiegement missing classical body",
            qizheng::western::benefic_besiegements(
                missing_benefic));
        BesiegementOptions negative_benefic;
        negative_benefic.orb_deg = -1.0;
        failures += expect_error(
            "benefic besiegement negative orb",
            qizheng::western::benefic_besiegements(
                benefic_chart, negative_benefic));
        BesiegementOptions non_finite_benefic_orb;
        non_finite_benefic_orb.orb_deg = std::nan("");
        failures += expect_error(
            "benefic besiegement non-finite orb",
            qizheng::western::benefic_besiegements(
                benefic_chart,
                non_finite_benefic_orb));
        BesiegementOptions half_circle_benefic;
        half_circle_benefic.orb_deg = 180.0;
        failures += expect_error(
            "benefic besiegement orb not less than 180",
            qizheng::western::benefic_besiegements(
                benefic_chart, half_circle_benefic));
        {
            using qizheng::western::AlBiruniBesiegementKind;
            using qizheng::western::AlBiruniBesiegementOptions;
            using qizheng::western::AlBiruniBesiegementPair;
            const auto matches_al_biruni =
                [](const auto& result, Body target,
                   Body behind, Body ahead,
                   AlBiruniBesiegementKind kind,
                   double behind_gap,
                   double ahead_gap) {
                    if (!result ||
                        result->size() != 1) {
                        return false;
                    }
                    const auto& event = result->front();
                    return event.target == target &&
                           event.behind == behind &&
                           event.ahead == ahead &&
                           event.kind == kind &&
                           near_abs(
                               event.behind_gap_deg,
                               behind_gap, 1e-9) &&
                           near_abs(
                               event.ahead_gap_deg,
                               ahead_gap, 1e-9);
                };
            const std::array<double, 7> al_same = {
                200.0, 15.0, 250.0, 300.0,
                13.0, 310.0, 20.0,
            };
            const auto al_same_chart =
                make_besiegement_chart(al_same);
            if (!matches_al_biruni(
                    qizheng::western::
                        al_biruni_besiegements(
                            al_same_chart),
                    Body::Moon, Body::Mars,
                    Body::Saturn,
                    AlBiruniBesiegementKind::SameSign,
                    2.0, 5.0)) {
                std::puts(
                    "al-Biruni same-sign "
                    "besiegement mismatch");
                ++failures;
            }
            const std::array<double, 7> al_same_swapped = {
                200.0, 15.0, 250.0, 300.0,
                20.0, 310.0, 13.0,
            };
            if (!matches_al_biruni(
                    qizheng::western::
                        al_biruni_besiegements(
                            make_besiegement_chart(
                                al_same_swapped)),
                    Body::Moon, Body::Saturn,
                    Body::Mars,
                    AlBiruniBesiegementKind::SameSign,
                    2.0, 5.0)) {
                std::puts(
                    "al-Biruni same-sign swapped "
                    "besiegement mismatch");
                ++failures;
            }
            const std::array<double, 7> al_between = {
                17.0, 15.0, 250.0, 300.0,
                13.0, 310.0, 20.0,
            };
            const auto al_between_result =
                qizheng::western::
                    al_biruni_besiegements(
                        make_besiegement_chart(
                            al_between));
            bool al_between_ok =
                al_between_result &&
                al_between_result->size() == 2;
            if (al_between_ok) {
                const auto& sun =
                    (*al_between_result)[0];
                const auto& moon =
                    (*al_between_result)[1];
                al_between_ok =
                    sun.target == Body::Sun &&
                    moon.target == Body::Moon &&
                    sun.kind ==
                        AlBiruniBesiegementKind::SameSign &&
                    moon.kind ==
                        AlBiruniBesiegementKind::SameSign;
            }
            if (!al_between_ok) {
                std::puts(
                    "al-Biruni same-sign multiple "
                    "targets mismatch");
                ++failures;
            }
            const std::array<double, 7> al_neighbour = {
                200.0, 40.0, 250.0, 300.0,
                20.0, 310.0, 65.0,
            };
            if (!matches_al_biruni(
                    qizheng::western::
                        al_biruni_besiegements(
                            make_besiegement_chart(
                                al_neighbour)),
                    Body::Moon, Body::Mars,
                    Body::Saturn,
                    AlBiruniBesiegementKind::
                        NeighbouringSigns,
                    20.0, 25.0)) {
                std::puts(
                    "al-Biruni neighbouring-sign "
                    "besiegement mismatch");
                ++failures;
            }
            const std::array<double, 7> al_neighbour_swapped =
                {
                    200.0, 40.0, 250.0, 300.0,
                    65.0, 310.0, 20.0,
                };
            if (!matches_al_biruni(
                    qizheng::western::
                        al_biruni_besiegements(
                            make_besiegement_chart(
                                al_neighbour_swapped)),
                    Body::Moon, Body::Saturn,
                    Body::Mars,
                    AlBiruniBesiegementKind::
                        NeighbouringSigns,
                    20.0, 25.0)) {
                std::puts(
                    "al-Biruni neighbouring-sign "
                    "swapped besiegement mismatch");
                ++failures;
            }
            const std::array<double, 7> al_wrapped = {
                200.0, 10.0, 250.0, 300.0,
                359.0, 310.0, 32.0,
            };
            if (!matches_al_biruni(
                    qizheng::western::
                        al_biruni_besiegements(
                            make_besiegement_chart(
                                al_wrapped)),
                    Body::Moon, Body::Mars,
                    Body::Saturn,
                    AlBiruniBesiegementKind::
                        NeighbouringSigns,
                    11.0, 22.0)) {
                std::puts(
                    "al-Biruni wrap besiegement "
                    "mismatch");
                ++failures;
            }
            const std::array<double, 7> al_benefic = {
                200.0, 40.0, 250.0, 20.0,
                13.0, 65.0, 20.0,
            };
            AlBiruniBesiegementOptions benefic_pair;
            benefic_pair.pair =
                AlBiruniBesiegementPair::Benefics;
            if (!matches_al_biruni(
                    qizheng::western::
                        al_biruni_besiegements(
                            make_besiegement_chart(
                                al_benefic),
                            benefic_pair),
                    Body::Moon, Body::Venus,
                    Body::Jupiter,
                    AlBiruniBesiegementKind::
                        NeighbouringSigns,
                    20.0, 25.0)) {
                std::puts(
                    "al-Biruni benefic pair "
                    "mismatch");
                ++failures;
            }
            const std::array<double, 7> al_benefic_same = {
                200.0, 15.0, 250.0, 13.0,
                300.0, 20.0, 310.0,
            };
            if (!matches_al_biruni(
                    qizheng::western::
                        al_biruni_besiegements(
                            make_besiegement_chart(
                                al_benefic_same),
                            benefic_pair),
                    Body::Moon, Body::Venus,
                    Body::Jupiter,
                    AlBiruniBesiegementKind::SameSign,
                    2.0, 5.0)) {
                std::puts(
                    "al-Biruni benefic same-sign "
                    "mismatch");
                ++failures;
            }
            const std::array<double, 7> al_outside = {
                200.0, 12.0, 250.0, 300.0,
                13.0, 310.0, 20.0,
            };
            const auto outside_result =
                qizheng::western::
                    al_biruni_besiegements(
                        make_besiegement_chart(
                            al_outside));
            if (!outside_result ||
                !outside_result->empty()) {
                std::puts(
                    "al-Biruni target outside "
                    "mismatch");
                ++failures;
            }
            const std::array<double, 7> al_mixed = {
                200.0, 15.0, 250.0, 300.0,
                13.0, 310.0, 40.0,
            };
            const auto mixed_result =
                qizheng::western::
                    al_biruni_besiegements(
                        make_besiegement_chart(
                            al_mixed));
            if (!mixed_result ||
                !mixed_result->empty()) {
                std::puts(
                    "al-Biruni mixed sign "
                    "mismatch");
                ++failures;
            }
            const std::array<double, 7> al_conjunct = {
                200.0, 15.0, 250.0, 300.0,
                15.0, 310.0, 20.0,
            };
            const auto conjunct_result =
                qizheng::western::
                    al_biruni_besiegements(
                        make_besiegement_chart(
                            al_conjunct));
            if (!conjunct_result ||
                !conjunct_result->empty()) {
                std::puts(
                    "al-Biruni conjunct "
                    "mismatch");
                ++failures;
            }
            const std::array<double, 7> al_same_side = {
                200.0, 40.0, 250.0, 300.0,
                20.0, 310.0, 25.0,
            };
            const auto same_side_result =
                qizheng::western::
                    al_biruni_besiegements(
                        make_besiegement_chart(
                            al_same_side));
            if (!same_side_result ||
                !same_side_result->empty()) {
                std::puts(
                    "al-Biruni same-side "
                    "mismatch");
                ++failures;
            }
            auto isolated_al = al_same_chart;
            for (std::size_t index = 0; index < 7;
                 ++index) {
                isolated_al.bodies[index]
                    .longitude_speed_deg_per_day =
                    std::nan("");
            }
            isolated_al.bodies[0].ecliptic
                .latitude_deg = std::nan("");
            isolated_al.bodies[7].ecliptic
                .longitude_deg = std::nan("");
            isolated_al.bodies[8].ecliptic
                .longitude_deg = std::nan("");
            isolated_al.bodies[9].ecliptic
                .longitude_deg = std::nan("");
            isolated_al.angles.ascendant_deg =
                std::nan("");
            isolated_al.angles.midheaven_deg =
                std::nan("");
            isolated_al.houses.cusp_longitudes_deg
                .fill(std::nan(""));
            if (!matches_al_biruni(
                    qizheng::western::
                        al_biruni_besiegements(
                            isolated_al),
                    Body::Moon, Body::Mars,
                    Body::Saturn,
                    AlBiruniBesiegementKind::SameSign,
                    2.0, 5.0)) {
                std::puts(
                    "al-Biruni isolation "
                    "mismatch");
                ++failures;
            }
            auto non_finite_al = al_same_chart;
            non_finite_al.bodies[1].ecliptic
                .longitude_deg = std::nan("");
            failures += expect_error(
                "al-Biruni non-finite longitude",
                qizheng::western::
                    al_biruni_besiegements(
                        non_finite_al));
            auto missing_al = al_same_chart;
            missing_al.bodies[0].body =
                qizheng::Body::Uranus;
            failures += expect_error(
                "al-Biruni missing classical body",
                qizheng::western::
                    al_biruni_besiegements(missing_al));
            AlBiruniBesiegementOptions invalid_al_pair;
            invalid_al_pair.pair =
                static_cast<AlBiruniBesiegementPair>(2);
            failures += expect_error(
                "al-Biruni invalid pair",
                qizheng::western::
                    al_biruni_besiegements(
                        al_same_chart,
                        invalid_al_pair));
            {
                using qizheng::western::
                    AlBiruniRayBesiegementOptions;
                using qizheng::western::
                    AspectKind;
                const auto matches_al_biruni_ray =
                    [](const auto& result, Body target,
                       Body ahead, Body behind,
                       AspectKind aspect,
                       double ahead_gap,
                       double behind_gap,
                       double ahead_orb,
                       double behind_orb) {
                        if (!result ||
                            result->size() != 1) {
                            return false;
                        }
                        const auto& event =
                            result->front();
                        return event.target == target &&
                               event.ahead == ahead &&
                               event.behind == behind &&
                               event.aspect == aspect &&
                               near_abs(
                                   event.ahead_gap_deg,
                                   ahead_gap, 1e-9) &&
                               near_abs(
                                   event.behind_gap_deg,
                                   behind_gap, 1e-9) &&
                               near_abs(
                                   event.ahead_orb_deg,
                                   ahead_orb, 1e-9) &&
                               near_abs(
                                   event.behind_orb_deg,
                                   behind_orb, 1e-9);
                    };
                const std::array<double, 7> ray_sextile = {
                    200.0, 100.0, 250.0, 300.0,
                    160.0, 310.0, 40.0,
                };
                const auto ray_sextile_chart =
                    make_besiegement_chart(
                        ray_sextile);
                if (!matches_al_biruni_ray(
                        qizheng::western::
                            al_biruni_ray_besiegements(
                                ray_sextile_chart),
                        Body::Moon, Body::Mars,
                        Body::Saturn,
                        AspectKind::Sextile,
                        60.0, 60.0, 0.0, 0.0)) {
                    std::puts(
                        "al-Biruni ray sextile "
                        "mismatch");
                    ++failures;
                }
                const std::array<double, 7>
                    ray_sextile_swapped = {
                        200.0, 100.0, 250.0, 300.0,
                        40.0, 310.0, 160.0,
                    };
                if (!matches_al_biruni_ray(
                        qizheng::western::
                            al_biruni_ray_besiegements(
                                make_besiegement_chart(
                                    ray_sextile_swapped)),
                        Body::Moon, Body::Saturn,
                        Body::Mars,
                        AspectKind::Sextile,
                        60.0, 60.0, 0.0, 0.0)) {
                    std::puts(
                        "al-Biruni ray sextile "
                        "swapped mismatch");
                    ++failures;
                }
                const std::array<double, 7> ray_square = {
                    200.0, 100.0, 250.0, 300.0,
                    190.0, 310.0, 10.0,
                };
                if (!matches_al_biruni_ray(
                        qizheng::western::
                            al_biruni_ray_besiegements(
                                make_besiegement_chart(
                                    ray_square)),
                        Body::Moon, Body::Mars,
                        Body::Saturn,
                        AspectKind::Square,
                        90.0, 90.0, 0.0, 0.0)) {
                    std::puts(
                        "al-Biruni ray square "
                        "mismatch");
                    ++failures;
                }
                const std::array<double, 7> ray_orb = {
                    200.0, 100.0, 250.0, 300.0,
                    153.0, 310.0, 40.0,
                };
                const auto ray_orb_chart =
                    make_besiegement_chart(ray_orb);
                const auto ray_default_orb =
                    qizheng::western::
                        al_biruni_ray_besiegements(
                            ray_orb_chart);
                AlBiruniRayBesiegementOptions
                    wide_ray;
                wide_ray.sextile_deg = 7.0;
                if (!ray_default_orb ||
                    !ray_default_orb->empty() ||
                    !matches_al_biruni_ray(
                        qizheng::western::
                            al_biruni_ray_besiegements(
                                ray_orb_chart,
                                wide_ray),
                        Body::Moon, Body::Mars,
                        Body::Saturn,
                        AspectKind::Sextile,
                        53.0, 60.0, 7.0, 0.0)) {
                    std::puts(
                        "al-Biruni ray orb boundary "
                        "mismatch");
                    ++failures;
                }
                const std::array<double, 7> ray_same_side = {
                    200.0, 100.0, 250.0, 300.0,
                    160.0, 310.0, 163.0,
                };
                const auto ray_same_side_result =
                    qizheng::western::
                        al_biruni_ray_besiegements(
                            make_besiegement_chart(
                                ray_same_side));
                if (!ray_same_side_result ||
                    !ray_same_side_result->empty()) {
                    std::puts(
                        "al-Biruni ray same-side "
                        "mismatch");
                    ++failures;
                }
                const std::array<double, 7> ray_mixed = {
                    200.0, 100.0, 250.0, 300.0,
                    160.0, 310.0, 10.0,
                };
                const auto ray_mixed_result =
                    qizheng::western::
                        al_biruni_ray_besiegements(
                            make_besiegement_chart(
                                ray_mixed));
                if (!ray_mixed_result ||
                    !ray_mixed_result->empty()) {
                    std::puts(
                        "al-Biruni ray mixed aspect "
                        "mismatch");
                    ++failures;
                }
                const std::array<double, 7> ray_benefic = {
                    200.0, 100.0, 250.0, 160.0,
                    300.0, 40.0, 310.0,
                };
                AlBiruniRayBesiegementOptions
                    benefic_ray;
                benefic_ray.pair =
                    AlBiruniBesiegementPair::Benefics;
                if (!matches_al_biruni_ray(
                        qizheng::western::
                            al_biruni_ray_besiegements(
                                make_besiegement_chart(
                                    ray_benefic),
                                benefic_ray),
                        Body::Moon, Body::Venus,
                        Body::Jupiter,
                        AspectKind::Sextile,
                        60.0, 60.0, 0.0, 0.0)) {
                    std::puts(
                        "al-Biruni ray benefic "
                        "mismatch");
                    ++failures;
                }
                AlBiruniRayBesiegementOptions
                    overlap_ray;
                overlap_ray.square_deg = 30.0;
                if (!matches_al_biruni_ray(
                        qizheng::western::
                            al_biruni_ray_besiegements(
                                ray_sextile_chart,
                                overlap_ray),
                        Body::Moon, Body::Mars,
                        Body::Saturn,
                        AspectKind::Sextile,
                        60.0, 60.0, 0.0, 0.0)) {
                    std::puts(
                        "al-Biruni ray overlap "
                        "selection mismatch");
                    ++failures;
                }
                auto isolated_ray = ray_sextile_chart;
                for (std::size_t index = 0;
                     index < 7; ++index) {
                    isolated_ray.bodies[index]
                        .longitude_speed_deg_per_day =
                        std::nan("");
                }
                isolated_ray.bodies[0].ecliptic
                    .latitude_deg = std::nan("");
                isolated_ray.bodies[7].ecliptic
                    .longitude_deg = std::nan("");
                isolated_ray.bodies[8].ecliptic
                    .longitude_deg = std::nan("");
                isolated_ray.bodies[9].ecliptic
                    .longitude_deg = std::nan("");
                isolated_ray.angles.ascendant_deg =
                    std::nan("");
                isolated_ray.angles.midheaven_deg =
                    std::nan("");
                isolated_ray.houses
                    .cusp_longitudes_deg
                    .fill(std::nan(""));
                if (!matches_al_biruni_ray(
                        qizheng::western::
                            al_biruni_ray_besiegements(
                                isolated_ray),
                        Body::Moon, Body::Mars,
                        Body::Saturn,
                        AspectKind::Sextile,
                        60.0, 60.0, 0.0, 0.0)) {
                    std::puts(
                        "al-Biruni ray isolation "
                        "mismatch");
                    ++failures;
                }
                auto non_finite_ray =
                    ray_sextile_chart;
                non_finite_ray.bodies[1].ecliptic
                    .longitude_deg = std::nan("");
                failures += expect_error(
                    "al-Biruni ray non-finite "
                    "longitude",
                    qizheng::western::
                        al_biruni_ray_besiegements(
                            non_finite_ray));
                auto missing_ray = ray_sextile_chart;
                missing_ray.bodies[0].body =
                    qizheng::Body::Uranus;
                failures += expect_error(
                    "al-Biruni ray missing "
                    "classical body",
                    qizheng::western::
                        al_biruni_ray_besiegements(
                            missing_ray));
                AlBiruniRayBesiegementOptions
                    invalid_ray_pair;
                invalid_ray_pair.pair =
                    static_cast<
                        AlBiruniBesiegementPair>(2);
                failures += expect_error(
                    "al-Biruni ray invalid pair",
                    qizheng::western::
                        al_biruni_ray_besiegements(
                            ray_sextile_chart,
                            invalid_ray_pair));
                AlBiruniRayBesiegementOptions
                    wide_sextile;
                wide_sextile.sextile_deg = 60.0;
                failures += expect_error(
                    "al-Biruni ray sextile orb "
                    "not less than 60",
                    qizheng::western::
                        al_biruni_ray_besiegements(
                            ray_sextile_chart,
                            wide_sextile));
                AlBiruniRayBesiegementOptions
                    wide_square;
                wide_square.square_deg = 90.0;
                failures += expect_error(
                    "al-Biruni ray square orb "
                    "not less than 90",
                    qizheng::western::
                        al_biruni_ray_besiegements(
                            ray_sextile_chart,
                            wide_square));
                AlBiruniRayBesiegementOptions
                    negative_ray;
                negative_ray.sextile_deg = -1.0;
                failures += expect_error(
                    "al-Biruni ray negative orb",
                    qizheng::western::
                        al_biruni_ray_besiegements(
                            ray_sextile_chart,
                            negative_ray));
                AlBiruniRayBesiegementOptions
                    non_finite_ray_orb;
                non_finite_ray_orb.square_deg =
                    std::nan("");
                failures += expect_error(
                    "al-Biruni ray non-finite orb",
                    qizheng::western::
                        al_biruni_ray_besiegements(
                            ray_sextile_chart,
                            non_finite_ray_orb));
            }
            {
                using qizheng::western::
                    AlBiruniBesiegementPair;
                using qizheng::western::
                    EnclosureIntervention;
                using qizheng::western::
                    EnclosureInterventionOptions;
                using qizheng::western::AspectKind;
                const auto find_intervention =
                    [](const auto& result,
                       Body target,
                       Body intervenor)
                    -> const EnclosureIntervention* {
                    if (!result) {
                        return nullptr;
                    }
                    for (const auto& event : *result) {
                        if (event.target == target &&
                            event.intervenor ==
                                intervenor) {
                            return &event;
                        }
                    }
                    return nullptr;
                };
                const auto intervention_matches =
                    [&](const EnclosureIntervention* event,
                        Body target, Body intervenor,
                        AspectKind aspect, double point,
                        double offset, double orb) {
                        return event != nullptr &&
                               event->target == target &&
                               event->intervenor ==
                                   intervenor &&
                               event->aspect == aspect &&
                               near_abs(
                                   event
                                       ->point_longitude_deg,
                                   point, 1e-9) &&
                               near_abs(
                                   event
                                       ->offset_from_target_deg,
                                   offset, 1e-9) &&
                               near_abs(event->orb_deg,
                                        orb, 1e-9);
                    };
                const std::array<double, 7>
                    intervention_values = {
                        100.0, 10.0, 164.0, 250.0,
                        300.0, 200.0, 330.0,
                    };
                const auto intervention_chart =
                    make_besiegement_chart(
                        intervention_values);
                const auto intervention_result =
                    qizheng::western::
                        enclosure_interventions(
                            intervention_chart);
                if (!intervention_matches(
                        find_intervention(
                            intervention_result,
                            Body::Sun, Body::Mercury),
                        Body::Sun, Body::Mercury,
                        AspectKind::Sextile, 104.0,
                        4.0, 4.0)) {
                    std::puts(
                        "enclosure intervention sextile "
                        "mismatch");
                    ++failures;
                }
                auto make_intervention =
                    [&](double mercury) {
                        std::array<double, 7> values =
                            intervention_values;
                        values[2] = mercury;
                        return make_besiegement_chart(
                            values);
                    };
                const auto behind_result =
                    qizheng::western::
                        enclosure_interventions(
                            make_intervention(36.0));
                if (!intervention_matches(
                        find_intervention(
                            behind_result, Body::Sun,
                            Body::Mercury),
                        Body::Sun, Body::Mercury,
                        AspectKind::Sextile, 96.0,
                        -4.0, 4.0)) {
                    std::puts(
                        "enclosure intervention behind "
                        "mismatch");
                    ++failures;
                }
                const auto square_result =
                    qizheng::western::
                        enclosure_interventions(
                            make_intervention(193.0));
                if (!intervention_matches(
                        find_intervention(
                            square_result, Body::Sun,
                            Body::Mercury),
                        Body::Sun, Body::Mercury,
                        AspectKind::Square, 103.0,
                        3.0, 3.0)) {
                    std::puts(
                        "enclosure intervention square "
                        "mismatch");
                    ++failures;
                }
                const auto opposition_result =
                    qizheng::western::
                        enclosure_interventions(
                            make_intervention(283.0));
                if (!intervention_matches(
                        find_intervention(
                            opposition_result,
                            Body::Sun, Body::Mercury),
                        Body::Sun, Body::Mercury,
                        AspectKind::Opposition, 103.0,
                        3.0, 3.0)) {
                    std::puts(
                        "enclosure intervention opposition "
                        "mismatch");
                    ++failures;
                }
                const auto conjunction_result =
                    qizheng::western::
                        enclosure_interventions(
                            make_intervention(106.0));
                if (!intervention_matches(
                        find_intervention(
                            conjunction_result,
                            Body::Sun, Body::Mercury),
                        Body::Sun, Body::Mercury,
                        AspectKind::Conjunction, 106.0,
                        6.0, 6.0)) {
                    std::puts(
                        "enclosure intervention "
                        "conjunction mismatch");
                    ++failures;
                }
                const auto outside_result =
                    qizheng::western::
                        enclosure_interventions(
                            make_intervention(168.0));
                if (find_intervention(
                        outside_result, Body::Sun,
                        Body::Mercury) != nullptr) {
                    std::puts(
                        "enclosure intervention outside "
                        "orb mismatch");
                    ++failures;
                }
                const auto exact_result =
                    qizheng::western::
                        enclosure_interventions(
                            make_intervention(160.0));
                if (!intervention_matches(
                        find_intervention(
                            exact_result, Body::Sun,
                            Body::Mercury),
                        Body::Sun, Body::Mercury,
                        AspectKind::Sextile, 100.0,
                        0.0, 0.0)) {
                    std::puts(
                        "enclosure intervention exact "
                        "mismatch");
                    ++failures;
                }
                const auto tie_chart =
                    make_intervention(175.0);
                const auto default_tie =
                    qizheng::western::
                        enclosure_interventions(tie_chart);
                if (find_intervention(
                        default_tie, Body::Sun,
                        Body::Mercury) != nullptr) {
                    std::puts(
                        "enclosure intervention default "
                        "tie mismatch");
                    ++failures;
                }
                EnclosureInterventionOptions
                    wide_intervention;
                wide_intervention.orb_deg = 15.0;
                const auto wide_tie =
                    qizheng::western::
                        enclosure_interventions(
                            tie_chart,
                            wide_intervention);
                if (!intervention_matches(
                        find_intervention(
                            wide_tie, Body::Sun,
                            Body::Mercury),
                        Body::Sun, Body::Mercury,
                        AspectKind::Sextile, 115.0,
                        15.0, 15.0)) {
                    std::puts(
                        "enclosure intervention tie "
                        "selection mismatch");
                    ++failures;
                }
                const std::array<double, 7>
                    benefic_values = {
                        100.0, 10.0, 200.0, 300.0,
                        164.0, 330.0, 250.0,
                    };
                const auto benefic_chart =
                    make_besiegement_chart(
                        benefic_values);
                EnclosureInterventionOptions
                    benefic_intervention;
                benefic_intervention.pair =
                    AlBiruniBesiegementPair::Benefics;
                const auto benefic_result =
                    qizheng::western::
                        enclosure_interventions(
                            benefic_chart,
                            benefic_intervention);
                if (!intervention_matches(
                        find_intervention(
                            benefic_result, Body::Sun,
                            Body::Mars),
                        Body::Sun, Body::Mars,
                        AspectKind::Sextile, 104.0,
                        4.0, 4.0)) {
                    std::puts(
                        "enclosure intervention benefic "
                        "mismatch");
                    ++failures;
                }
                const auto malefic_result =
                    qizheng::western::
                        enclosure_interventions(
                            benefic_chart);
                if (find_intervention(
                        malefic_result, Body::Sun,
                        Body::Mars) != nullptr) {
                    std::puts(
                        "enclosure intervention clamp "
                        "exclusion mismatch");
                    ++failures;
                }
                auto isolated_intervention =
                    intervention_chart;
                for (std::size_t index = 0;
                     index < 7; ++index) {
                    isolated_intervention.bodies[index]
                        .longitude_speed_deg_per_day =
                        std::nan("");
                }
                isolated_intervention.bodies[0]
                    .ecliptic.latitude_deg = std::nan("");
                isolated_intervention.bodies[7]
                    .ecliptic.longitude_deg =
                    std::nan("");
                isolated_intervention.bodies[8]
                    .ecliptic.longitude_deg =
                    std::nan("");
                isolated_intervention.bodies[9]
                    .ecliptic.longitude_deg =
                    std::nan("");
                isolated_intervention.angles
                    .ascendant_deg = std::nan("");
                isolated_intervention.angles
                    .midheaven_deg = std::nan("");
                isolated_intervention.houses
                    .cusp_longitudes_deg
                    .fill(std::nan(""));
                if (!intervention_matches(
                        find_intervention(
                            qizheng::western::
                                enclosure_interventions(
                                    isolated_intervention),
                            Body::Sun, Body::Mercury),
                        Body::Sun, Body::Mercury,
                        AspectKind::Sextile, 104.0,
                        4.0, 4.0)) {
                    std::puts(
                        "enclosure intervention isolation "
                        "mismatch");
                    ++failures;
                }
                auto non_finite_intervention =
                    intervention_chart;
                non_finite_intervention.bodies[1]
                    .ecliptic.longitude_deg =
                    std::nan("");
                failures += expect_error(
                    "enclosure intervention non-finite "
                    "longitude",
                    qizheng::western::
                        enclosure_interventions(
                            non_finite_intervention));
                auto missing_intervention =
                    intervention_chart;
                missing_intervention.bodies[0].body =
                    qizheng::Body::Uranus;
                failures += expect_error(
                    "enclosure intervention missing "
                    "classical body",
                    qizheng::western::
                        enclosure_interventions(
                            missing_intervention));
                EnclosureInterventionOptions
                    invalid_intervention_pair;
                invalid_intervention_pair.pair =
                    static_cast<
                        AlBiruniBesiegementPair>(2);
                failures += expect_error(
                    "enclosure intervention invalid "
                    "pair",
                    qizheng::western::
                        enclosure_interventions(
                            intervention_chart,
                            invalid_intervention_pair));
                EnclosureInterventionOptions
                    negative_intervention_orb;
                negative_intervention_orb.orb_deg =
                    -1.0;
                failures += expect_error(
                    "enclosure intervention negative "
                    "orb",
                    qizheng::western::
                        enclosure_interventions(
                            intervention_chart,
                            negative_intervention_orb));
                EnclosureInterventionOptions
                    non_finite_intervention_orb;
                non_finite_intervention_orb.orb_deg =
                    std::nan("");
                failures += expect_error(
                    "enclosure intervention non-finite "
                    "orb",
                    qizheng::western::
                        enclosure_interventions(
                            intervention_chart,
                            non_finite_intervention_orb));
                EnclosureInterventionOptions
                    half_intervention_orb;
                half_intervention_orb.orb_deg = 90.0;
                failures += expect_error(
                    "enclosure intervention orb not "
                    "less than 90",
                    qizheng::western::
                        enclosure_interventions(
                            intervention_chart,
                            half_intervention_orb));
            }
        }
    }

    {
        using qizheng::Body;
        using qizheng::western::AspectKind;
        using qizheng::western::ZodiacSign;
        const qizheng::western::ChartRequest
            containment_request{
                2451545.0, 2451545.0, 2451545.0,
                qizheng::GeoLocation{0.0, 0.0}};
        const auto make_containment_chart =
            [&](const std::array<double, 7>& longitudes) {
                qizheng::western::Chart chart{
                    containment_request,
                    qizheng::EarthOrientation{},
                    qizheng::western::Angles{},
                    qizheng::western::HouseCusps{},
                    {},
                    {}};
                for (std::size_t index = 0;
                     index < qizheng::western::kBodyCount;
                     ++index) {
                    chart.bodies[index].body =
                        qizheng::western::kBodyOrder[index];
                    chart.bodies[index].ecliptic
                        .longitude_deg = 200.0;
                    chart.bodies[index]
                        .longitude_speed_deg_per_day = 0.0;
                }
                for (std::size_t index = 0;
                     index < longitudes.size(); ++index) {
                    chart.bodies[index].ecliptic
                        .longitude_deg = longitudes[index];
                }
                return chart;
            };
        const auto matches_containment =
            [](const auto& result, Body target,
               Body encloser, ZodiacSign target_sign,
               ZodiacSign behind_sign,
               ZodiacSign ahead_sign,
               AspectKind behind_aspect,
               AspectKind ahead_aspect) {
                if (!result) {
                    return false;
                }
                for (const auto& event : *result) {
                    if (event.target == target &&
                        event.encloser == encloser) {
                        return event.target_sign ==
                                   target_sign &&
                               event.behind_sign ==
                                   behind_sign &&
                               event.ahead_sign ==
                                   ahead_sign &&
                               event.behind_aspect ==
                                   behind_aspect &&
                               event.ahead_aspect ==
                                   ahead_aspect;
                    }
                }
                return false;
            };
        const auto has_containment_pair =
            [](const auto& result, Body target,
               Body encloser) {
                if (!result) {
                    return false;
                }
                for (const auto& event : *result) {
                    if (event.target == target &&
                        event.encloser == encloser) {
                        return true;
                    }
                }
                return false;
            };
        const std::array<double, 7> containment_values =
            {
                10.0, 160.0, 80.0, 220.0,
                10.0, 250.0, 300.0,
            };
        const auto containment_chart =
            make_containment_chart(containment_values);
        const auto containment_result =
            qizheng::western::containments(
                containment_chart);
        if (!matches_containment(
                containment_result, Body::Moon,
                Body::Mars, ZodiacSign::Virgo,
                ZodiacSign::Leo, ZodiacSign::Libra,
                AspectKind::Trine,
                AspectKind::Opposition)) {
            std::puts(
                "containment Porphyry example mismatch");
            ++failures;
        }
        const auto make_containment_with =
            [&](std::size_t index, double longitude) {
                std::array<double, 7> values =
                    containment_values;
                values[index] = longitude;
                return make_containment_chart(values);
            };
        const auto behind_square_chart =
            make_containment_with(4, 40.0);
        const auto behind_square_result =
            qizheng::western::containments(
                behind_square_chart);
        if (has_containment_pair(
                behind_square_result, Body::Moon,
                Body::Mars)) {
            std::puts(
                "containment invalid offset mismatch");
            ++failures;
        }
        const auto same_sign_chart =
            make_containment_with(4, 150.0);
        const auto same_sign_result =
            qizheng::western::containments(
                same_sign_chart);
        if (has_containment_pair(
                same_sign_result, Body::Moon,
                Body::Mars)) {
            std::puts(
                "containment conjunction mismatch");
            ++failures;
        }
        const auto libra_chart =
            make_containment_with(1, 190.0);
        const auto libra_result =
            qizheng::western::containments(
                libra_chart);
        if (has_containment_pair(
                libra_result, Body::Moon,
                Body::Mars)) {
            std::puts(
                "containment side mismatch");
            ++failures;
        }
        if (!containment_result) {
            std::puts(
                "containment main result missing");
            ++failures;
        } else {
            bool ordered = true;
            bool no_self = true;
            std::size_t last_target = 0;
            std::size_t last_encloser = 0;
            bool have_previous = false;
            for (const auto& event :
                 *containment_result) {
                const std::size_t target_index =
                    static_cast<std::size_t>(
                        event.target);
                const std::size_t encloser_index =
                    static_cast<std::size_t>(
                        event.encloser);
                if (event.target == event.encloser) {
                    no_self = false;
                }
                if (have_previous) {
                    if (target_index < last_target ||
                        (target_index == last_target &&
                         encloser_index <
                             last_encloser)) {
                        ordered = false;
                    }
                }
                last_target = target_index;
                last_encloser = encloser_index;
                have_previous = true;
            }
            if (!ordered || !no_self) {
                std::puts(
                    "containment ordering or self "
                    "pair mismatch");
                ++failures;
            }
        }
        auto isolated_containment =
            containment_chart;
        for (std::size_t index = 0; index < 7;
             ++index) {
            isolated_containment.bodies[index]
                .longitude_speed_deg_per_day =
                std::nan("");
        }
        isolated_containment.bodies[0].ecliptic
            .latitude_deg = std::nan("");
        isolated_containment.bodies[7].ecliptic
            .longitude_deg = std::nan("");
        isolated_containment.bodies[8].ecliptic
            .longitude_deg = std::nan("");
        isolated_containment.bodies[9].ecliptic
            .longitude_deg = std::nan("");
        isolated_containment.angles.ascendant_deg =
            std::nan("");
        isolated_containment.angles.midheaven_deg =
            std::nan("");
        isolated_containment.houses
            .cusp_longitudes_deg
            .fill(std::nan(""));
        if (!matches_containment(
                qizheng::western::containments(
                    isolated_containment),
                Body::Moon, Body::Mars,
                ZodiacSign::Virgo, ZodiacSign::Leo,
                ZodiacSign::Libra,
                AspectKind::Trine,
                AspectKind::Opposition)) {
            std::puts(
                "containment isolation mismatch");
            ++failures;
        }
        auto non_finite_containment =
            containment_chart;
        non_finite_containment.bodies[1].ecliptic
            .longitude_deg = std::nan("");
        failures += expect_error(
            "containment non-finite longitude",
            qizheng::western::containments(
                non_finite_containment));
        auto missing_containment =
            containment_chart;
        missing_containment.bodies[0].body =
            qizheng::Body::Uranus;
        failures += expect_error(
            "containment missing classical body",
            qizheng::western::containments(
                missing_containment));
    }

    {
        using qizheng::Body;
        using qizheng::western::AlBiruniBesiegementPair;
        using qizheng::western::Besiegement;
        using qizheng::western::UnmitigatedBesiegementOptions;
        const qizheng::western::ChartRequest unmitigated_request{
            2451545.0, 2451545.0, 2451545.0,
            qizheng::GeoLocation{0.0, 0.0}};
        const auto make_unmitigated_chart =
            [&](const std::array<double, 7>& longitudes) {
                qizheng::western::Chart chart{
                    unmitigated_request,
                    qizheng::EarthOrientation{},
                    qizheng::western::Angles{},
                    qizheng::western::HouseCusps{},
                    {},
                    {}};
                for (std::size_t index = 0;
                     index < qizheng::western::kBodyCount;
                     ++index) {
                    chart.bodies[index].body =
                        qizheng::western::kBodyOrder[index];
                    chart.bodies[index].ecliptic
                        .longitude_deg = 200.0;
                    chart.bodies[index]
                        .longitude_speed_deg_per_day = 0.0;
                }
                for (std::size_t index = 0;
                     index < longitudes.size(); ++index) {
                    chart.bodies[index].ecliptic
                        .longitude_deg = longitudes[index];
                }
                return chart;
            };
        const auto find_unmitigated =
            [](const auto& result, Body target)
            -> const Besiegement* {
                if (!result) {
                    return nullptr;
                }
                for (const auto& event : *result) {
                    if (event.target == target) {
                        return &event;
                    }
                }
                return nullptr;
            };
        const std::array<double, 7> unmitigated_values =
            {
                200.0, 100.0, 250.0, 300.0,
                94.0, 20.0, 107.0,
            };
        const auto unmitigated_chart =
            make_unmitigated_chart(unmitigated_values);
        const auto unmitigated_result =
            qizheng::western::
                unmitigated_besiegements(
                    unmitigated_chart);
        const auto* moon = find_unmitigated(
            unmitigated_result, Body::Moon);
        if (!unmitigated_result || moon == nullptr ||
            moon->behind != Body::Mars ||
            moon->ahead != Body::Saturn ||
            !near_abs(moon->behind_gap_deg, 6.0,
                      1e-9) ||
            !near_abs(moon->ahead_gap_deg, 7.0,
                      1e-9)) {
            std::puts(
                "unmitigated besiegement basic "
                "mismatch");
            ++failures;
        }
        const auto make_unmitigated_with =
            [&](std::size_t index,
                double longitude) {
                std::array<double, 7> values =
                    unmitigated_values;
                values[index] = longitude;
                return make_unmitigated_chart(values);
            };
        const auto intervene_chart =
            make_unmitigated_with(2, 163.0);
        if (find_unmitigated(
                qizheng::western::
                    unmitigated_besiegements(
                        intervene_chart),
                Body::Moon) != nullptr) {
            std::puts(
                "unmitigated besiegement "
                "intervention mismatch");
            ++failures;
        }
        const auto boundary_chart =
            make_unmitigated_with(2, 168.0);
        if (find_unmitigated(
                qizheng::western::
                    unmitigated_besiegements(
                        boundary_chart),
                Body::Moon) == nullptr) {
            std::puts(
                "unmitigated besiegement default "
                "intervention orb mismatch");
            ++failures;
        }
        UnmitigatedBesiegementOptions wide_intervention;
        wide_intervention.intervention_orb_deg = 8.0;
        if (find_unmitigated(
                qizheng::western::
                    unmitigated_besiegements(
                        boundary_chart,
                        wide_intervention),
                Body::Moon) != nullptr) {
            std::puts(
                "unmitigated besiegement widened "
                "intervention orb mismatch");
            ++failures;
        }
        if (find_unmitigated(
                qizheng::western::
                    unmitigated_besiegements(
                        make_unmitigated_with(
                            4, 88.0)),
                Body::Moon) == nullptr) {
            std::puts(
                "unmitigated besiegement body orb "
                "inclusive mismatch");
            ++failures;
        }
        if (find_unmitigated(
                qizheng::western::
                    unmitigated_besiegements(
                        make_unmitigated_with(
                            4, 87.0)),
                Body::Moon) != nullptr) {
            std::puts(
                "unmitigated besiegement body orb "
                "outside mismatch");
            ++failures;
        }
        const std::array<double, 7> benefic_values =
            {
                200.0, 100.0, 250.0, 94.0,
                300.0, 107.0, 20.0,
            };
        const auto benefic_chart =
            make_unmitigated_chart(benefic_values);
        UnmitigatedBesiegementOptions benefic_options;
        benefic_options.pair =
            AlBiruniBesiegementPair::Benefics;
        const auto benefic_result =
            qizheng::western::
                unmitigated_besiegements(
                    benefic_chart,
                    benefic_options);
        const auto* benefic_moon =
            find_unmitigated(benefic_result,
                             Body::Moon);
        if (benefic_moon == nullptr ||
            benefic_moon->behind != Body::Venus ||
            benefic_moon->ahead != Body::Jupiter ||
            !near_abs(
                benefic_moon->behind_gap_deg,
                6.0, 1e-9) ||
            !near_abs(
                benefic_moon->ahead_gap_deg,
                7.0, 1e-9)) {
            std::puts(
                "unmitigated benefic besiegement "
                "mismatch");
            ++failures;
        }
        if (find_unmitigated(
                qizheng::western::
                    unmitigated_besiegements(
                        benefic_chart),
                Body::Moon) != nullptr) {
            std::puts(
                "unmitigated malefic besiegement "
                "mismatch");
            ++failures;
        }
        auto isolated_unmitigated =
            unmitigated_chart;
        for (std::size_t index = 0; index < 7;
             ++index) {
            isolated_unmitigated.bodies[index]
                .longitude_speed_deg_per_day =
                std::nan("");
        }
        isolated_unmitigated.bodies[0].ecliptic
            .latitude_deg = std::nan("");
        isolated_unmitigated.bodies[7].ecliptic
            .longitude_deg = std::nan("");
        isolated_unmitigated.bodies[8].ecliptic
            .longitude_deg = std::nan("");
        isolated_unmitigated.bodies[9].ecliptic
            .longitude_deg = std::nan("");
        isolated_unmitigated.angles.ascendant_deg =
            std::nan("");
        isolated_unmitigated.angles.midheaven_deg =
            std::nan("");
        isolated_unmitigated.houses
            .cusp_longitudes_deg
            .fill(std::nan(""));
        const auto isolated_result =
            qizheng::western::
                unmitigated_besiegements(
                    isolated_unmitigated);
        const auto* isolated_moon =
            find_unmitigated(isolated_result,
                             Body::Moon);
        if (isolated_moon == nullptr ||
            isolated_moon->behind != Body::Mars ||
            isolated_moon->ahead != Body::Saturn) {
            std::puts(
                "unmitigated besiegement isolation "
                "mismatch");
            ++failures;
        }
        auto non_finite_unmitigated =
            unmitigated_chart;
        non_finite_unmitigated.bodies[1]
            .ecliptic.longitude_deg =
            std::nan("");
        failures += expect_error(
            "unmitigated besiegement non-finite "
            "longitude",
            qizheng::western::
                unmitigated_besiegements(
                    non_finite_unmitigated));
        auto missing_unmitigated =
            unmitigated_chart;
        missing_unmitigated.bodies[0].body =
            qizheng::Body::Uranus;
        failures += expect_error(
            "unmitigated besiegement missing "
            "classical body",
            qizheng::western::
                unmitigated_besiegements(
                    missing_unmitigated));
        UnmitigatedBesiegementOptions
            invalid_unmitigated_pair;
        invalid_unmitigated_pair.pair =
            static_cast<AlBiruniBesiegementPair>(2);
        failures += expect_error(
            "unmitigated besiegement invalid "
            "pair",
            qizheng::western::
                unmitigated_besiegements(
                    unmitigated_chart,
                    invalid_unmitigated_pair));
        UnmitigatedBesiegementOptions
            negative_body_orb;
        negative_body_orb.body_orb_deg = -1.0;
        failures += expect_error(
            "unmitigated besiegement negative "
            "body orb",
            qizheng::western::
                unmitigated_besiegements(
                    unmitigated_chart,
                    negative_body_orb));
        UnmitigatedBesiegementOptions
            half_body_orb;
        half_body_orb.body_orb_deg = 180.0;
        failures += expect_error(
            "unmitigated besiegement body orb "
            "not less than 180",
            qizheng::western::
                unmitigated_besiegements(
                    unmitigated_chart,
                    half_body_orb));
        UnmitigatedBesiegementOptions
            negative_intervention;
        negative_intervention.intervention_orb_deg =
            -1.0;
        failures += expect_error(
            "unmitigated besiegement negative "
            "intervention orb",
            qizheng::western::
                unmitigated_besiegements(
                    unmitigated_chart,
                    negative_intervention));
        UnmitigatedBesiegementOptions
            non_finite_intervention;
        non_finite_intervention
            .intervention_orb_deg = std::nan("");
        failures += expect_error(
            "unmitigated besiegement non-finite "
            "intervention orb",
            qizheng::western::
                unmitigated_besiegements(
                    unmitigated_chart,
                    non_finite_intervention));
        UnmitigatedBesiegementOptions
            wide_intervention_limit;
        wide_intervention_limit
            .intervention_orb_deg = 90.0;
        failures += expect_error(
            "unmitigated besiegement intervention "
            "orb not less than 90",
            qizheng::western::
                unmitigated_besiegements(
                    unmitigated_chart,
                    wide_intervention_limit));
    }

    {
        using qizheng::Body;
        using qizheng::western::ChartPoint;

        // Lilly 原表为 1-based Dg.；以下列表为 0-based 度序号。
        const std::array<std::vector<std::uint8_t>, 12>
            kExpectedDeep = {{
                {5, 10, 15, 22, 28},
                {4, 11, 23, 24},
                {1, 11, 16, 25, 29},
                {11, 16, 22, 25, 29},
                {5, 12, 14, 21, 22, 27},
                {7, 12, 15, 20, 21},
                {0, 6, 19, 29},
                {8, 9, 21, 22, 26},
                {6, 11, 14, 23, 26, 29},
                {6, 16, 21, 23, 28},
                {0, 11, 16, 21, 23, 28},
                {3, 8, 23, 26, 27},
            }};
        const std::array<std::vector<std::uint8_t>, 12>
            kExpectedLame = {{
                {},
                {5, 6, 7, 8, 9},
                {},
                {8, 9, 10, 11, 12, 13, 14},
                {17, 26, 27},
                {},
                {},
                {18, 27},
                {0, 6, 7, 17, 18},
                {25, 26, 27, 28},
                {17, 18},
                {},
            }};
        const std::array<std::vector<std::uint8_t>, 12>
            kExpectedIncreasing = {{
                {18},
                {2, 14, 26},
                {10},
                {0, 1, 2, 3, 14},
                {1, 4, 6, 18},
                {2, 13, 19},
                {2, 14, 20},
                {6, 17, 19},
                {12, 19},
                {11, 12, 13, 19},
                {6, 15, 16, 19},
                {12, 19},
            }};
        const auto contains =
            [](const std::vector<std::uint8_t>& degrees,
               std::uint8_t degree) {
                return std::find(degrees.begin(), degrees.end(),
                                 degree) != degrees.end();
            };
        const auto check_special =
            [&](double longitude, std::size_t sign_index,
                std::uint8_t degree_index, bool deep,
                bool lame, bool increasing) {
                const auto info =
                    qizheng::western::special_degree_at(longitude);
                const double normalized =
                    normalize_degrees(longitude);
                if (!info ||
                    info->zodiac.sign !=
                        static_cast<qizheng::western::ZodiacSign>(
                            sign_index) ||
                    info->degree_index != degree_index ||
                    !near_abs(info->longitude_deg, normalized,
                              1e-9) ||
                    !near_abs(info->zodiac.degree_in_sign,
                              normalized -
                                  30.0 * static_cast<double>(sign_index),
                              1e-9) ||
                    info->deep != deep || info->lame != lame ||
                    info->increasing_fortune != increasing) {
                    std::fprintf(
                        stderr,
                        "special degree %.6f mismatch\n",
                        longitude);
                    ++failures;
                }
            };
        for (std::size_t sign_index = 0; sign_index < 12;
             ++sign_index) {
            for (std::uint8_t degree_index = 0;
                 degree_index < 30; ++degree_index) {
                const bool deep =
                    contains(kExpectedDeep[sign_index],
                             degree_index);
                const bool lame =
                    contains(kExpectedLame[sign_index],
                             degree_index);
                const bool increasing =
                    contains(kExpectedIncreasing[sign_index],
                             degree_index);
                const double base =
                    30.0 * static_cast<double>(sign_index) +
                    static_cast<double>(degree_index);
                check_special(base, sign_index, degree_index,
                              deep, lame, increasing);
                check_special(base + 0.5, sign_index,
                              degree_index, deep, lame,
                              increasing);
                check_special(base + 0.9999, sign_index,
                              degree_index, deep, lame,
                              increasing);
            }
        }
        const auto cancer_twelfth =
            qizheng::western::special_degree_at(90.0 + 11.5);
        if (!cancer_twelfth ||
            !cancer_twelfth->deep ||
            !cancer_twelfth->lame ||
            cancer_twelfth->increasing_fortune) {
            std::puts(
                "special degree Cancer 12 overlap mismatch");
            ++failures;
        }
        const auto cancer_fifteenth =
            qizheng::western::special_degree_at(90.0 + 14.5);
        if (!cancer_fifteenth ||
            cancer_fifteenth->deep ||
            !cancer_fifteenth->lame ||
            !cancer_fifteenth->increasing_fortune) {
            std::puts(
                "special degree Cancer 15 overlap mismatch");
            ++failures;
        }
        const auto wrapped =
            qizheng::western::special_degree_at(365.5);
        const auto negative =
            qizheng::western::special_degree_at(-354.5);
        if (!wrapped || !negative ||
            !near_abs(wrapped->longitude_deg, 5.5, 1e-9) ||
            !near_abs(negative->longitude_deg, 5.5, 1e-9) ||
            wrapped->zodiac.sign !=
                qizheng::western::ZodiacSign::Aries ||
            negative->zodiac.sign !=
                qizheng::western::ZodiacSign::Aries ||
            wrapped->degree_index != 5 ||
            negative->degree_index != 5 || !wrapped->deep ||
            !negative->deep) {
            std::puts(
                "special degree longitude normalization mismatch");
            ++failures;
        }
        failures += expect_error(
            "special degree non-finite longitude",
            qizheng::western::special_degree_at(
                std::nan("")));

        constexpr std::array<Body, 10> kSpecialBodies = {
            Body::Sun,     Body::Moon,   Body::Mercury,
            Body::Venus,   Body::Mars,   Body::Jupiter,
            Body::Saturn,  Body::Uranus, Body::Neptune,
            Body::Pluto,
        };
        const qizheng::western::ChartRequest special_request{
            2451545.0, 2451545.0, 2451545.0,
            qizheng::GeoLocation{0.0, 0.0}};
        const std::array<double,
                         qizheng::western::kChartPointCount>
            kSpecialLongitudes = {
                5.5,   35.5,  41.5,  70.5,  90.5,  101.5,
                125.5, 157.5, 199.5, 227.5, 246.5, 328.5,
            };
        const auto make_special_chart =
            [&](const std::array<
                    double,
                    qizheng::western::kChartPointCount>&
                    longitudes) {
                qizheng::western::Chart chart{
                    special_request,
                    qizheng::EarthOrientation{
                        0.0, 0.0, 23.4392911},
                    qizheng::western::Angles{},
                    qizheng::western::HouseCusps{}, {}, {}};
                for (std::size_t index = 0;
                     index < kSpecialBodies.size();
                     ++index) {
                    chart.bodies[index].body =
                        kSpecialBodies[index];
                    chart.bodies[index].ecliptic
                        .longitude_deg =
                        longitudes[index];
                    chart.bodies[index].ecliptic
                        .latitude_deg = 0.0;
                }
                chart.angles.ascendant_deg =
                    longitudes[10];
                chart.angles.midheaven_deg =
                    longitudes[11];
                return chart;
            };
        const auto special_chart =
            make_special_chart(kSpecialLongitudes);
        const auto chart_special =
            qizheng::western::special_degree_positions(
                special_chart);
        if (!chart_special) {
            std::fprintf(
                stderr, "special degree positions: %s\n",
                chart_special.error().c_str());
            ++failures;
        } else {
            for (std::size_t index = 0;
                 index < kSpecialLongitudes.size();
                 ++index) {
                const auto expected =
                    qizheng::western::special_degree_at(
                        kSpecialLongitudes[index]);
                const auto& position =
                    chart_special->positions[index];
                if (!expected ||
                    position.point !=
                        static_cast<ChartPoint>(index) ||
                    !near_abs(position.info
                                  .longitude_deg,
                              expected->longitude_deg,
                              1e-9) ||
                    position.info.zodiac.sign !=
                        expected->zodiac.sign ||
                    !near_abs(position.info.zodiac
                                  .degree_in_sign,
                              expected->zodiac
                                  .degree_in_sign,
                              1e-9) ||
                    position.info.degree_index !=
                        expected->degree_index ||
                    position.info.deep != expected->deep ||
                    position.info.lame != expected->lame ||
                    position.info.increasing_fortune !=
                        expected->increasing_fortune) {
                    std::fprintf(
                        stderr,
                        "special degree position %zu "
                        "mismatch\n",
                        index);
                    ++failures;
                }
            }
            const auto& jupiter =
                chart_special->positions[5].info;
            const auto& ascendant =
                chart_special->positions[10].info;
            const auto& venus =
                chart_special->positions[3].info;
            if (!jupiter.deep || !jupiter.lame ||
                jupiter.increasing_fortune ||
                !ascendant.deep || !ascendant.lame ||
                ascendant.increasing_fortune ||
                venus.deep || venus.lame ||
                !venus.increasing_fortune) {
                std::puts(
                    "special degree chart flags mismatch");
                ++failures;
            }
        }
        auto missing_special = special_chart;
        missing_special.bodies[0].body = Body::Earth;
        failures += expect_error(
            "special degree positions missing body",
            qizheng::western::special_degree_positions(
                missing_special));
        auto non_finite_special_body = special_chart;
        non_finite_special_body.bodies[2]
            .ecliptic.longitude_deg = std::nan("");
        failures += expect_error(
            "special degree positions non-finite body",
            qizheng::western::special_degree_positions(
                non_finite_special_body));
        auto non_finite_special_asc = special_chart;
        non_finite_special_asc.angles.ascendant_deg =
            std::nan("");
        failures += expect_error(
            "special degree positions non-finite ascendant",
            qizheng::western::special_degree_positions(
                non_finite_special_asc));
        auto non_finite_special_mc = special_chart;
        non_finite_special_mc.angles.midheaven_deg =
            std::nan("");
        failures += expect_error(
            "special degree positions non-finite midheaven",
            qizheng::western::special_degree_positions(
                non_finite_special_mc));
    }

    {
        using qizheng::Body;
        using qizheng::western::AspectKind;
        using qizheng::western::RayBesiegementOptions;

        const qizheng::western::ChartRequest ray_request{
            2451545.0, 2451545.0, 2451545.0,
            qizheng::GeoLocation{0.0, 0.0}};
        const auto make_ray_chart =
            [&](const std::array<double, 7>& longitudes,
                const std::array<double, 7>& speeds) {
                qizheng::western::Chart chart{
                    ray_request,
                    qizheng::EarthOrientation{},
                    qizheng::western::Angles{},
                    qizheng::western::HouseCusps{},
                    {},
                    {}};
                for (std::size_t index = 0;
                     index < qizheng::western::kBodyCount;
                     ++index) {
                    chart.bodies[index].body =
                        qizheng::western::kBodyOrder[index];
                    chart.bodies[index].ecliptic
                        .longitude_deg = 200.0;
                    chart.bodies[index]
                        .longitude_speed_deg_per_day = 0.0;
                }
                for (std::size_t index = 0;
                     index < longitudes.size(); ++index) {
                    chart.bodies[index].ecliptic
                        .longitude_deg = longitudes[index];
                    chart.bodies[index]
                        .longitude_speed_deg_per_day =
                        speeds[index];
                }
                return chart;
            };
        const auto matches_ray =
            [](const auto& result, Body target,
               Body separating_from, Body applying_to,
               AspectKind separating_aspect,
               AspectKind applying_aspect,
               double separating_orb,
               double applying_orb) {
                if (!result || result->size() != 1) {
                    return false;
                }
                const auto& event = result->front();
                return event.target == target &&
                       event.separating_from ==
                           separating_from &&
                       event.applying_to == applying_to &&
                       event.separating_aspect ==
                           separating_aspect &&
                       event.applying_aspect ==
                           applying_aspect &&
                       near_abs(event.separating_orb_deg,
                                separating_orb, 1e-9) &&
                       near_abs(event.applying_orb_deg,
                                applying_orb, 1e-9);
            };
        const std::array<double, 7> unit_speed = {
            0.0, 0.0, 0.0, 1.0, 0.0, 0.0, 0.0,
        };
        // 金星 10° +1°/天：对火星 96°（刑，分离）、土星 284°
        // （刑，入相）。
        const std::array<double, 7> square_lon = {
            200.0, 200.0, 200.0, 10.0, 96.0, 200.0,
            284.0,
        };
        const auto square_chart =
            make_ray_chart(square_lon, unit_speed);
        if (!matches_ray(
                qizheng::western::ray_besiegements(
                    square_chart),
                Body::Venus, Body::Mars, Body::Saturn,
                AspectKind::Square, AspectKind::Square,
                4.0, 4.0)) {
            std::puts(
                "ray besiegement square mismatch");
            ++failures;
        }
        const std::array<double, 7> swapped = {
            200.0, 200.0, 200.0, 10.0, 284.0, 200.0,
            96.0,
        };
        if (!matches_ray(
                qizheng::western::ray_besiegements(
                    make_ray_chart(swapped, unit_speed)),
                Body::Venus, Body::Saturn, Body::Mars,
                AspectKind::Square, AspectKind::Square,
                4.0, 4.0)) {
            std::puts(
                "ray besiegement malefic swap mismatch");
            ++failures;
        }
        const std::array<double, 7> conjunction_lon = {
            200.0, 200.0, 200.0, 10.0, 6.0, 200.0,
            14.0,
        };
        if (!matches_ray(
                qizheng::western::ray_besiegements(
                    make_ray_chart(conjunction_lon,
                                   unit_speed)),
                Body::Venus, Body::Mars, Body::Saturn,
                AspectKind::Conjunction,
                AspectKind::Conjunction, 4.0, 4.0)) {
            std::puts(
                "ray besiegement conjunction mismatch");
            ++failures;
        }
        const std::array<double, 7> opposition_lon = {
            200.0, 200.0, 200.0, 10.0, 186.0, 200.0,
            194.0,
        };
        if (!matches_ray(
                qizheng::western::ray_besiegements(
                    make_ray_chart(opposition_lon,
                                   unit_speed)),
                Body::Venus, Body::Mars, Body::Saturn,
                AspectKind::Opposition,
                AspectKind::Opposition, 4.0, 4.0)) {
            std::puts(
                "ray besiegement opposition mismatch");
            ++failures;
        }
        const std::array<std::array<double, 7>, 2>
            soft_lon = {{
                {200.0, 200.0, 200.0, 10.0, 66.0, 200.0,
                 284.0},
                {200.0, 200.0, 200.0, 10.0, 126.0, 200.0,
                 284.0},
            }};
        for (const auto& longitudes : soft_lon) {
            const auto soft_result =
                qizheng::western::ray_besiegements(
                    make_ray_chart(longitudes,
                                   unit_speed));
            if (!soft_result || !soft_result->empty()) {
                std::puts(
                    "ray besiegement soft aspect mismatch");
                ++failures;
            }
        }
        const std::array<double, 7> exact_lon = {
            200.0, 200.0, 200.0, 10.0, 100.0, 200.0,
            280.0,
        };
        const auto exact_result =
            qizheng::western::ray_besiegements(
                make_ray_chart(exact_lon, unit_speed));
        if (!exact_result || !exact_result->empty()) {
            std::puts(
                "ray besiegement exact aspect mismatch");
            ++failures;
        }
        const std::array<double, 7> zero_speed{};
        const auto zero_speed_result =
            qizheng::western::ray_besiegements(
                make_ray_chart(square_lon,
                               zero_speed));
        if (!zero_speed_result ||
            !zero_speed_result->empty()) {
            std::puts(
                "ray besiegement zero relative speed mismatch");
            ++failures;
        }
        RayBesiegementOptions narrow;
        narrow.square_deg = 3.0;
        const auto narrow_result =
            qizheng::western::ray_besiegements(
                square_chart, narrow);
        if (!narrow_result || !narrow_result->empty()) {
            std::puts(
                "ray besiegement orb boundary mismatch");
            ++failures;
        }
        RayBesiegementOptions exact_orb;
        exact_orb.square_deg = 4.0;
        if (!matches_ray(
                qizheng::western::ray_besiegements(
                    square_chart, exact_orb),
                Body::Venus, Body::Mars, Body::Saturn,
                AspectKind::Square, AspectKind::Square,
                4.0, 4.0)) {
            std::puts(
                "ray besiegement exact orb mismatch");
            ++failures;
        }
        const std::array<double, 7> two_lon = {
            200.0, 10.0, 200.0, 10.0, 96.0, 200.0,
            284.0,
        };
        const std::array<double, 7> two_speed = {
            0.0, 2.0, 0.0, 1.0, 0.0, 0.0, 0.0,
        };
        const auto two_result =
            qizheng::western::ray_besiegements(
                make_ray_chart(two_lon, two_speed));
        if (!two_result || two_result->size() != 2 ||
            (*two_result)[0].target != Body::Moon ||
            (*two_result)[1].target != Body::Venus ||
            (*two_result)[0].separating_from !=
                Body::Mars ||
            (*two_result)[1].separating_from !=
                Body::Mars) {
            std::puts(
                "ray besiegement target ordering mismatch");
            ++failures;
        }
        auto isolated_ray = square_chart;
        for (std::size_t index =
                 static_cast<std::size_t>(
                     qizheng::Body::Uranus);
             index < qizheng::western::kBodyCount;
             ++index) {
            isolated_ray.bodies[index].ecliptic
                .longitude_deg = std::nan("");
            isolated_ray.bodies[index].ecliptic
                .latitude_deg = std::nan("");
            isolated_ray.bodies[index]
                .longitude_speed_deg_per_day =
                std::nan("");
        }
        isolated_ray.houses.cusp_longitudes_deg
            .fill(std::nan(""));
        isolated_ray.angles.ascendant_deg =
            std::nan("");
        isolated_ray.angles.midheaven_deg =
            std::nan("");
        qizheng::western::Aspect fake_aspect;
        fake_aspect.orb_deg = std::nan("");
        isolated_ray.aspects.push_back(fake_aspect);
        if (!matches_ray(
                qizheng::western::ray_besiegements(
                    isolated_ray),
                Body::Venus, Body::Mars, Body::Saturn,
                AspectKind::Square, AspectKind::Square,
                4.0, 4.0)) {
            std::puts(
                "ray besiegement isolation mismatch");
            ++failures;
        }
        RayBesiegementOptions negative_conjunction;
        negative_conjunction.conjunction_deg = -1.0;
        failures += expect_error(
            "ray besiegement negative conjunction orb",
            qizheng::western::ray_besiegements(
                square_chart, negative_conjunction));
        RayBesiegementOptions non_finite_square;
        non_finite_square.square_deg = std::nan("");
        failures += expect_error(
            "ray besiegement non-finite square orb",
            qizheng::western::ray_besiegements(
                square_chart, non_finite_square));
        RayBesiegementOptions negative_opposition;
        negative_opposition.opposition_deg = -2.0;
        failures += expect_error(
            "ray besiegement negative opposition orb",
            qizheng::western::ray_besiegements(
                square_chart, negative_opposition));
        auto non_finite_ray_longitude = square_chart;
        non_finite_ray_longitude.bodies[3].ecliptic
            .longitude_deg = std::nan("");
        failures += expect_error(
            "ray besiegement non-finite longitude",
            qizheng::western::ray_besiegements(
                non_finite_ray_longitude));
        auto non_finite_ray_speed = square_chart;
        non_finite_ray_speed.bodies[3]
            .longitude_speed_deg_per_day =
            std::nan("");
        failures += expect_error(
            "ray besiegement non-finite speed",
            qizheng::western::ray_besiegements(
                non_finite_ray_speed));
        auto missing_ray_body = square_chart;
        missing_ray_body.bodies[0].body = Body::Uranus;
        failures += expect_error(
            "ray besiegement missing body",
            qizheng::western::ray_besiegements(
                missing_ray_body));
    }

    {
        using qizheng::Body;
        using qizheng::western::AspectKind;
        using qizheng::western::ChartPoint;
        using qizheng::western::NodeModel;

        StubProvider special_provider;
        const auto lunar =
            special_provider.lunar_points(kStubBaseJd);
        const std::array<double, 12> base_longitudes = {
            0.0,   12.0,  18.0,  24.0,  36.0,  50.0,
            70.0,  90.0,  100.0, 110.0, 0.0,   10.0,
        };
        const auto make_special_chart =
            [&](bool valid_cusps) {
                const qizheng::western::ChartRequest
                    request{
                        kStubBaseJd, kStubBaseJd,
                        kStubBaseJd,
                        qizheng::GeoLocation{0.0, 0.0}};
                qizheng::western::Chart chart{
                    request,
                    qizheng::EarthOrientation{},
                    qizheng::western::Angles{},
                    qizheng::western::HouseCusps{},
                    {},
                    {}};
                for (std::size_t index = 0;
                     index < qizheng::western::kBodyCount;
                     ++index) {
                    chart.bodies[index].body =
                        qizheng::western::kBodyOrder[index];
                    chart.bodies[index].ecliptic
                        .longitude_deg =
                        base_longitudes[index];
                    chart.bodies[index].ecliptic
                        .latitude_deg = 0.0;
                    chart.bodies[index]
                        .longitude_speed_deg_per_day = 0.0;
                    chart.bodies[index].house =
                        static_cast<std::uint8_t>(
                            index + 1);
                }
                chart.angles.ascendant_deg =
                    base_longitudes[10];
                chart.angles.midheaven_deg =
                    base_longitudes[11];
                for (std::size_t index = 0;
                     index <
                     qizheng::western::kHouseCount;
                     ++index) {
                    chart.houses
                        .cusp_longitudes_deg[index] =
                        valid_cusps
                            ? 30.0 *
                                  static_cast<double>(
                                      index)
                            : std::nan("");
                }
                chart.aspects.push_back(
                    qizheng::western::Aspect{
                        Body::Sun, Body::Uranus,
                        AspectKind::Square, 90.0,
                        90.0, 0.0});
                return chart;
            };
        const auto base_chart =
            make_special_chart(true);
        if (!lunar) {
            std::puts(
                "special chart lunar points failed");
            ++failures;
        } else {
            const auto check_draconic =
                [&](NodeModel node_model,
                    double node_longitude) {
                    const auto draconic =
                        qizheng::western::
                            build_draconic_chart(
                                special_provider,
                                base_chart,
                                node_model);
                    if (!draconic ||
                        draconic->node_model !=
                            node_model ||
                        !near_abs(
                            draconic
                                ->node_longitude_deg,
                            normalize_degrees(
                                node_longitude),
                            1e-9) ||
                        !near_abs(
                            draconic->chart.request
                                .jd_tdb,
                            kStubBaseJd, 1e-12) ||
                        !near_abs(
                            draconic->chart.request
                                .jd_ut1,
                            kStubBaseJd, 1e-12) ||
                        !near_abs(
                            draconic->chart.request
                                .jd_tt,
                            kStubBaseJd, 1e-12) ||
                        draconic->chart.aspects.size() !=
                            1) {
                        std::puts(
                            "draconic chart header mismatch");
                        ++failures;
                        return;
                    }
                    const double node =
                        normalize_degrees(node_longitude);
                    for (std::size_t index = 0;
                         index <
                         qizheng::western::kBodyCount;
                         ++index) {
                        const auto& body =
                            draconic->chart.bodies[index];
                        const double expected =
                            normalize_degrees(
                                base_longitudes[index] -
                                node);
                        const auto zodiac =
                            qizheng::western::
                                zodiac_position(
                                    expected);
                        if (!zodiac ||
                            !near_abs(
                                body.ecliptic
                                    .longitude_deg,
                                expected, 1e-9) ||
                            body.zodiac.sign !=
                                zodiac->sign ||
                            !near_abs(
                                body.zodiac
                                    .degree_in_sign,
                                zodiac
                                    ->degree_in_sign,
                                1e-9) ||
                            !near_abs(
                                body.ecliptic
                                    .latitude_deg,
                                0.0, 1e-12) ||
                            !near_abs(
                                body.longitude_speed_deg_per_day,
                                0.0, 1e-12) ||
                            body.retrograde ||
                            body.house !=
                                static_cast<
                                    std::uint8_t>(
                                    index + 1)) {
                            std::fprintf(
                                stderr,
                                "draconic body %zu mismatch\n",
                                index);
                            ++failures;
                        }
                    }
                    if (!near_abs(
                            draconic->chart.angles
                                .ascendant_deg,
                            normalize_degrees(
                                base_longitudes[10] -
                                node),
                            1e-9) ||
                        !near_abs(
                            draconic->chart.angles
                                .midheaven_deg,
                            normalize_degrees(
                                base_longitudes[11] -
                                node),
                            1e-9)) {
                        std::puts(
                            "draconic angle mismatch");
                        ++failures;
                    }
                    for (std::size_t index = 0;
                         index <
                         qizheng::western::kHouseCount;
                         ++index) {
                        if (!near_abs(
                                draconic->chart
                                    .houses
                                    .cusp_longitudes_deg
                                        [index],
                                normalize_degrees(
                                    30.0 *
                                        static_cast<
                                            double>(
                                            index) -
                                    node),
                                1e-9)) {
                            std::fprintf(
                                stderr,
                                "draconic cusp %zu mismatch\n",
                                index);
                            ++failures;
                        }
                    }
                    const auto& aspect =
                        draconic->chart.aspects
                            .front();
                    if (aspect.first != Body::Sun ||
                        aspect.second != Body::Uranus ||
                        aspect.kind !=
                            AspectKind::Square ||
                        !near_abs(
                            aspect.orb_deg, 0.0,
                            1e-12)) {
                        std::puts(
                            "draconic aspect copy mismatch");
                        ++failures;
                    }
                };
            check_draconic(NodeModel::TrueNode,
                           lunar->true_node_deg);
            check_draconic(NodeModel::MeanNode,
                           lunar->mean_node_deg);

            failures += expect_error(
                "draconic invalid node model",
                qizheng::western::
                    build_draconic_chart(
                        special_provider, base_chart,
                        static_cast<NodeModel>(99)));
            StubProvider failing_special =
                special_provider;
            failing_special.fail_lunar_points = true;
            failures += expect_error(
                "draconic provider failure",
                qizheng::western::
                    build_draconic_chart(
                        failing_special, base_chart));
            StubProvider non_finite_node =
                special_provider;
            non_finite_node.lunar_longitudes[1] =
                std::nan("");
            failures += expect_error(
                "draconic non-finite node",
                qizheng::western::
                    build_draconic_chart(
                        non_finite_node, base_chart,
                        NodeModel::MeanNode));
            auto missing_special_body =
                base_chart;
            missing_special_body.bodies[0].body =
                Body::Uranus;
            failures += expect_error(
                "draconic missing body",
                qizheng::western::
                    build_draconic_chart(
                        special_provider,
                        missing_special_body));
            auto non_finite_special_body =
                base_chart;
            non_finite_special_body.bodies[2]
                .ecliptic.longitude_deg =
                std::nan("");
            failures += expect_error(
                "draconic non-finite body",
                qizheng::western::
                    build_draconic_chart(
                        special_provider,
                        non_finite_special_body));
            auto non_finite_special_angle =
                base_chart;
            non_finite_special_angle.angles
                .ascendant_deg = std::nan("");
            failures += expect_error(
                "draconic non-finite angle",
                qizheng::western::
                    build_draconic_chart(
                        special_provider,
                        non_finite_special_angle));
            auto non_finite_special_cusp =
                base_chart;
            non_finite_special_cusp.houses
                .cusp_longitudes_deg[3] =
                std::nan("");
            failures += expect_error(
                "draconic non-finite cusp",
                qizheng::western::
                    build_draconic_chart(
                        special_provider,
                        non_finite_special_cusp));
        }

        struct ExpectedHarmonicMatch {
            AspectKind kind = AspectKind::Conjunction;
            double exact = 0.0;
            double separation = 0.0;
            double orb = 0.0;
        };
        const auto expected_match =
            [](double first, double second)
            -> std::optional<
                ExpectedHarmonicMatch> {
            constexpr std::array<AspectKind, 5>
                kKinds = {
                    AspectKind::Conjunction,
                    AspectKind::Sextile,
                    AspectKind::Square,
                    AspectKind::Trine,
                    AspectKind::Opposition,
                };
            constexpr std::array<double, 5>
                kAngles = {0.0, 60.0, 90.0,
                           120.0, 180.0};
            constexpr std::array<double, 5>
                kOrbs = {8.0, 6.0, 7.0, 7.0,
                         8.0};
            const double separation =
                std::abs(std::remainder(
                    first - second, 360.0));
            std::optional<ExpectedHarmonicMatch>
                best;
            for (std::size_t index = 0;
                 index < kKinds.size(); ++index) {
                const double orb =
                    std::abs(separation -
                             kAngles[index]);
                if (orb <= kOrbs[index] &&
                    (!best || orb < best->orb)) {
                    best = ExpectedHarmonicMatch{
                        kKinds[index],
                        kAngles[index],
                        separation, orb};
                }
            }
            return best;
        };
        const auto check_harmonic =
            [&](std::uint32_t harmonic,
                const qizheng::western::
                    HarmonicChartOptions& options) {
                const auto harmonic_chart =
                    qizheng::western::
                        build_harmonic_chart(
                            base_chart, harmonic,
                            options);
                if (!harmonic_chart ||
                    harmonic_chart->harmonic !=
                        harmonic ||
                    !near_abs(
                        harmonic_chart->aspect_orbs
                            .conjunction_deg,
                        options.aspect_orbs
                            .conjunction_deg,
                        1e-12)) {
                    std::puts(
                        "harmonic chart header mismatch");
                    ++failures;
                    return;
                }
                std::array<double, 12>
                    harmonic_longitudes{};
                for (std::size_t index = 0;
                     index <
                     harmonic_longitudes.size();
                     ++index) {
                    harmonic_longitudes[index] =
                        normalize_degrees(
                            static_cast<double>(
                                harmonic) *
                            normalize_degrees(
                                base_longitudes[index]));
                    const auto& point =
                        harmonic_chart->points[index];
                    const auto zodiac =
                        qizheng::western::
                            zodiac_position(
                                harmonic_longitudes[index]);
                    if (!zodiac ||
                        point.point !=
                            static_cast<ChartPoint>(
                                index) ||
                        !near_abs(
                            point.longitude_deg,
                            harmonic_longitudes[index],
                            1e-9) ||
                        point.zodiac.sign !=
                            zodiac->sign ||
                        !near_abs(
                            point.zodiac.degree_in_sign,
                            zodiac->degree_in_sign,
                            1e-9)) {
                        std::fprintf(
                            stderr,
                            "harmonic point %zu mismatch\n",
                            index);
                        ++failures;
                    }
                }
                std::vector<qizheng::western::
                                HarmonicAspect>
                    expected;
                for (std::size_t first = 0;
                     first <
                     harmonic_longitudes.size();
                     ++first) {
                    for (std::size_t second =
                             first + 1;
                         second <
                         harmonic_longitudes.size();
                         ++second) {
                        const auto match =
                            expected_match(
                                harmonic_longitudes[first],
                                harmonic_longitudes[second]);
                        if (!match) {
                            continue;
                        }
                        expected.push_back(
                            {static_cast<ChartPoint>(
                                 first),
                             static_cast<ChartPoint>(
                                 second),
                             match->kind,
                             match->exact,
                             match->separation,
                             match->orb});
                    }
                }
                if (harmonic_chart->aspects.size() !=
                    expected.size()) {
                    std::puts(
                        "harmonic aspect count mismatch");
                    ++failures;
                    return;
                }
                for (std::size_t index = 0;
                     index < expected.size();
                     ++index) {
                    const auto& actual =
                        harmonic_chart
                            ->aspects[index];
                    const auto& want =
                        expected[index];
                    if (actual.first !=
                            want.first ||
                        actual.second !=
                            want.second ||
                        actual.kind != want.kind ||
                        !near_abs(
                            actual.exact_angle_deg,
                            want.exact_angle_deg,
                            1e-12) ||
                        !near_abs(
                            actual.separation_deg,
                            want.separation_deg,
                            1e-12) ||
                        !near_abs(actual.orb_deg,
                                  want.orb_deg,
                                  1e-12)) {
                        std::fprintf(
                            stderr,
                            "harmonic aspect %zu mismatch\n",
                            index);
                        ++failures;
                    }
                }
            };
        qizheng::western::HarmonicChartOptions
            default_harmonic;
        check_harmonic(5, default_harmonic);
        check_harmonic(1, default_harmonic);
        qizheng::western::HarmonicChartOptions
            optional_harmonic;
        optional_harmonic.aspect_orbs
            .semi_sextile_deg = 5.0;
        const auto optional_result =
            qizheng::western::
                build_harmonic_chart(
                    base_chart, 5,
                    optional_harmonic);
        if (!optional_result) {
            std::puts(
                "harmonic optional aspect failed");
            ++failures;
        } else {
            bool found = false;
            for (const auto& aspect :
                 optional_result->aspects) {
                if (aspect.first ==
                        ChartPoint::Moon &&
                    aspect.second ==
                        ChartPoint::Mercury &&
                    aspect.kind ==
                        AspectKind::SemiSextile) {
                    found = true;
                }
            }
            if (!found) {
                std::puts(
                    "harmonic optional aspect missing");
                ++failures;
            }
        }
        qizheng::western::HarmonicChartOptions
            invalid_harmonic_orbs;
        invalid_harmonic_orbs.aspect_orbs
            .sextile_deg = -1.0;
        failures += expect_error(
            "harmonic invalid orbs",
            qizheng::western::
                build_harmonic_chart(
                    base_chart, 5,
                    invalid_harmonic_orbs));
        failures += expect_error(
            "harmonic zero harmonic",
            qizheng::western::
                build_harmonic_chart(base_chart, 0));
        failures += expect_error(
            "harmonic too large",
            qizheng::western::
                build_harmonic_chart(base_chart, 361));
        auto missing_harmonic_body = base_chart;
        missing_harmonic_body.bodies[1].body =
            Body::Uranus;
        failures += expect_error(
            "harmonic missing body",
            qizheng::western::
                build_harmonic_chart(
                    missing_harmonic_body, 5));
        auto non_finite_harmonic_body =
            base_chart;
        non_finite_harmonic_body.bodies[2]
            .ecliptic.longitude_deg =
            std::nan("");
        failures += expect_error(
            "harmonic non-finite body",
            qizheng::western::
                build_harmonic_chart(
                    non_finite_harmonic_body, 5));
        auto non_finite_harmonic_angle =
            base_chart;
        non_finite_harmonic_angle.angles
            .midheaven_deg = std::nan("");
        failures += expect_error(
            "harmonic non-finite angle",
            qizheng::western::
                build_harmonic_chart(
                    non_finite_harmonic_angle, 5));
        const auto without_houses =
            make_special_chart(false);
        if (!qizheng::western::
                build_harmonic_chart(
                    without_houses, 5)) {
            std::puts(
                "harmonic should ignore houses");
            ++failures;
        }
    }

    {
        using qizheng::Body;
        using qizheng::western::AspectApplication;
        using qizheng::western::OrbCombination;
        using qizheng::western::PhasedAspectOptions;
        const qizheng::western::ChartRequest request{
            2451545.0, 2451545.0, 2451545.0,
            qizheng::GeoLocation{0.0, 0.0}};
        const auto make_chart =
            [&](const std::array<double, qizheng::western::kBodyCount>&
                    longitudes,
                const std::array<double, qizheng::western::kBodyCount>&
                    speeds) {
                qizheng::western::Chart chart{
                    request,
                    qizheng::EarthOrientation{},
                    qizheng::western::Angles{},
                    qizheng::western::HouseCusps{}, {}, {}};
                for (std::size_t index = 0;
                     index < qizheng::western::kBodyCount;
                     ++index) {
                    chart.bodies[index].body =
                        qizheng::western::kBodyOrder[index];
                    chart.bodies[index].ecliptic
                        .longitude_deg = longitudes[index];
                    chart.bodies[index].ecliptic
                        .latitude_deg = 0.0;
                    chart.bodies[index]
                        .longitude_speed_deg_per_day =
                        speeds[index];
                }
                return chart;
            };

        PhasedAspectOptions sun_moon;
        sun_moon.body_orb_deg = {
            15.0, 12.0, 0.0, 0.0, 0.0,
            0.0,  0.0,  0.0, 0.0, 0.0};
        const std::array<double, qizheng::western::kBodyCount>
            base_longitudes = {
                0.0, 118.0, 0.0, 0.0, 0.0,
                0.0, 0.0,   0.0, 0.0, 0.0};
        const std::array<double, qizheng::western::kBodyCount>
            applying_speeds = {
                1.0, 13.0, 0.0, 0.0, 0.0,
                0.0, 0.0,  0.0, 0.0, 0.0};
        const auto applying_chart =
            make_chart(base_longitudes, applying_speeds);
        const auto check_sun_moon =
            [&](const qizheng::western::PhasedAspectSet& set,
                AspectApplication expected,
                const char* label) {
                if (set.aspects.size() != 1 ||
                    set.combination != OrbCombination::Moiety ||
                    set.aspects[0].first != Body::Sun ||
                    set.aspects[0].second != Body::Moon ||
                    set.aspects[0].kind !=
                        qizheng::western::AspectKind::Trine ||
                    !near_abs(
                        set.aspects[0].separation_deg,
                        118.0, 1e-9) ||
                    !near_abs(set.aspects[0].orb_deg,
                              2.0, 1e-9) ||
                    !near_abs(
                        set.aspects[0].allowed_orb_deg,
                        13.5, 1e-9) ||
                    set.aspects[0].application != expected) {
                    std::printf(
                        "phased aspect %s mismatch\n", label);
                    ++failures;
                }
            };
        const auto applying =
            qizheng::western::phased_aspects(
                applying_chart, sun_moon);
        if (!applying) {
            std::fprintf(stderr, "phased aspects: %s\n",
                         applying.error().c_str());
            ++failures;
        } else {
            check_sun_moon(*applying,
                           AspectApplication::Applying,
                           "applying");
        }
        auto separating_chart = applying_chart;
        separating_chart.bodies[1]
            .longitude_speed_deg_per_day = 0.0;
        const auto separating =
            qizheng::western::phased_aspects(
                separating_chart, sun_moon);
        if (!separating) {
            ++failures;
        } else {
            check_sun_moon(*separating,
                           AspectApplication::Separating,
                           "separating");
        }
        auto exact_longitudes = base_longitudes;
        exact_longitudes[1] = 120.0;
        const auto exact = qizheng::western::phased_aspects(
            make_chart(exact_longitudes, applying_speeds),
            sun_moon);
        if (!exact || exact->aspects.size() != 1 ||
            exact->aspects[0].application !=
                AspectApplication::Neither) {
            std::puts("phased aspect exact mismatch");
            ++failures;
        }
        auto equal_speeds = applying_speeds;
        equal_speeds[1] = 1.0;
        const auto equal =
            qizheng::western::phased_aspects(
                make_chart(base_longitudes, equal_speeds),
                sun_moon);
        if (!equal || equal->aspects.size() != 1 ||
            equal->aspects[0].application !=
                AspectApplication::Neither) {
            std::puts("phased aspect equal-speed mismatch");
            ++failures;
        }
        auto retro_speeds = applying_speeds;
        retro_speeds[1] = -13.0;
        const auto retro =
            qizheng::western::phased_aspects(
                make_chart(base_longitudes, retro_speeds),
                sun_moon);
        if (!retro || retro->aspects.size() != 1 ||
            retro->aspects[0].application !=
                AspectApplication::Separating) {
            std::puts("phased aspect retrograde mismatch");
            ++failures;
        }

        PhasedAspectOptions sun_saturn;
        sun_saturn.body_orb_deg = {
            15.0, 0.0, 0.0, 0.0, 0.0,
            0.0,  9.0, 0.0, 0.0, 0.0};
        const std::array<double, qizheng::western::kBodyCount>
            saturn_longitudes = {
                0.0, 0.0, 0.0, 0.0, 0.0,
                0.0, 19.0, 0.0, 0.0, 0.0};
        const std::array<double, qizheng::western::kBodyCount>
            saturn_speeds = {
                1.0, 0.0, 0.0, 0.0, 0.0,
                0.0, 0.5, 0.0, 0.0, 0.0};
        const auto saturn_chart =
            make_chart(saturn_longitudes, saturn_speeds);
        const auto moiety_saturn =
            qizheng::western::phased_aspects(
                saturn_chart, sun_saturn);
        if (!moiety_saturn ||
            !moiety_saturn->aspects.empty()) {
            std::puts("phased aspect moiety limit mismatch");
            ++failures;
        }
        PhasedAspectOptions sum_saturn = sun_saturn;
        sum_saturn.combination = OrbCombination::Sum;
        const auto sum_result =
            qizheng::western::phased_aspects(
                saturn_chart, sum_saturn);
        if (!sum_result || sum_result->aspects.size() != 1 ||
            sum_result->aspects[0].first != Body::Sun ||
            sum_result->aspects[0].second != Body::Saturn ||
            sum_result->aspects[0].kind !=
                qizheng::western::AspectKind::Conjunction ||
            !near_abs(sum_result->aspects[0].orb_deg,
                      19.0, 1e-9) ||
            !near_abs(
                sum_result->aspects[0].allowed_orb_deg,
                24.0, 1e-9) ||
            sum_result->aspects[0].application !=
                AspectApplication::Applying) {
            std::puts("phased aspect sum mode mismatch");
            ++failures;
        }

        PhasedAspectOptions sun_uranus;
        sun_uranus.body_orb_deg = {
            15.0, 0.0, 0.0, 0.0, 0.0,
            0.0,  0.0, 5.0, 0.0, 0.0};
        const std::array<double, qizheng::western::kBodyCount>
            uranus_longitudes = {
                0.0, 0.0, 0.0, 0.0, 0.0,
                0.0, 0.0, 2.0, 0.0, 0.0};
        const std::array<double, qizheng::western::kBodyCount>
            uranus_speeds = {
                1.0, 0.0, 0.0, 0.0, 0.0,
                0.0, 0.0, 0.5, 0.0, 0.0};
        PhasedAspectOptions no_outer;
        no_outer.body_orb_deg = {
            15.0, 0.0, 0.0, 0.0, 0.0,
            0.0,  0.0, 0.0, 0.0, 0.0};
        const auto uranus_chart =
            make_chart(uranus_longitudes, uranus_speeds);
        const auto without_outer =
            qizheng::western::phased_aspects(
                uranus_chart, no_outer);
        if (!without_outer ||
            !without_outer->aspects.empty()) {
            std::puts("phased aspect zero-orb body mismatch");
            ++failures;
        }
        const auto with_outer =
            qizheng::western::phased_aspects(
                uranus_chart, sun_uranus);
        if (!with_outer || with_outer->aspects.size() != 1 ||
            with_outer->aspects[0].first != Body::Sun ||
            with_outer->aspects[0].second != Body::Uranus ||
            with_outer->aspects[0].kind !=
                qizheng::western::AspectKind::Conjunction ||
            !near_abs(with_outer->aspects[0].orb_deg,
                      2.0, 1e-9) ||
            !near_abs(
                with_outer->aspects[0].allowed_orb_deg,
                10.0, 1e-9) ||
            with_outer->aspects[0].application !=
                AspectApplication::Applying) {
            std::puts("phased aspect outer override mismatch");
            ++failures;
        }

        const PhasedAspectOptions defaults;
        constexpr std::array<double, qizheng::western::kBodyCount>
            kDefaultOrbs = {
                15.0, 12.0, 7.0, 7.0, 8.0,
                9.0,  9.0,  0.0, 0.0, 0.0};
        if (defaults.combination != OrbCombination::Moiety ||
            defaults.body_orb_deg != kDefaultOrbs) {
            std::puts("phased aspect default table mismatch");
            ++failures;
        }
        if (qizheng::western::aspect_application_name(
                AspectApplication::Applying) != "入相" ||
            qizheng::western::aspect_application_name(
                AspectApplication::Separating) != "出相" ||
            qizheng::western::aspect_application_name(
                AspectApplication::Neither) != "无" ||
            !qizheng::western::aspect_application_name(
                 static_cast<AspectApplication>(99)).empty()) {
            std::puts("aspect application names mismatch");
            ++failures;
        }

        auto missing_body = applying_chart;
        missing_body.bodies[0].body = Body::Earth;
        failures += expect_error(
            "phased aspects missing body",
            qizheng::western::phased_aspects(
                missing_body, sun_moon));
        auto non_finite_longitude = applying_chart;
        non_finite_longitude.bodies[0].ecliptic
            .longitude_deg = std::nan("");
        failures += expect_error(
            "phased aspects non-finite longitude",
            qizheng::western::phased_aspects(
                non_finite_longitude, sun_moon));
        auto non_finite_speed = applying_chart;
        non_finite_speed.bodies[0]
            .longitude_speed_deg_per_day = std::nan("");
        failures += expect_error(
            "phased aspects non-finite speed",
            qizheng::western::phased_aspects(
                non_finite_speed, sun_moon));
        PhasedAspectOptions negative_orb;
        negative_orb.body_orb_deg[0] = -1.0;
        failures += expect_error(
            "phased aspects negative body orb",
            qizheng::western::phased_aspects(
                applying_chart, negative_orb));
        PhasedAspectOptions non_finite_orb;
        non_finite_orb.body_orb_deg[0] = std::nan("");
        failures += expect_error(
            "phased aspects non-finite body orb",
            qizheng::western::phased_aspects(
                applying_chart, non_finite_orb));
        PhasedAspectOptions bad_combination;
        bad_combination.combination =
            static_cast<OrbCombination>(99);
        failures += expect_error(
            "phased aspects invalid combination",
            qizheng::western::phased_aspects(
                applying_chart, bad_combination));
        PhasedAspectOptions overflow_orb;
        overflow_orb.body_orb_deg[0] = 1e308;
        overflow_orb.body_orb_deg[1] = 1e308;
        overflow_orb.combination = OrbCombination::Sum;
        failures += expect_error(
            "phased aspects overflow orb",
            qizheng::western::phased_aspects(
                applying_chart, overflow_orb));

        auto ignored_inputs = applying_chart;
        ignored_inputs.angles.ascendant_deg = std::nan("");
        ignored_inputs.angles.midheaven_deg = std::nan("");
        for (double& cusp :
             ignored_inputs.houses.cusp_longitudes_deg) {
            cusp = std::nan("");
        }
        for (auto& position : ignored_inputs.bodies) {
            position.ecliptic.latitude_deg = std::nan("");
        }
        if (!qizheng::western::phased_aspects(
                ignored_inputs, sun_moon)) {
            std::puts(
                "phased aspects should ignore angles, houses and latitudes");
            ++failures;
        }
    }

    {
        using qizheng::Body;
        using qizheng::GeoLocation;
        using qizheng::western::AstrocartographyLineKind;
        using qizheng::western::AstrocartographyOptions;
        const qizheng::western::ChartRequest astro_request{
            2451545.0, 2451545.0, 2451545.0,
            GeoLocation{0.0, 0.0}};
        constexpr std::array<double, qizheng::western::kBodyCount>
            kAstroLongitudes = {
                0.0, 0.0, 90.0, 180.0, 270.0,
                45.0, 135.0, 225.0, 315.0, 30.0};
        constexpr std::array<double, qizheng::western::kBodyCount>
            kAstroLatitudes = {
                0.0, 10.0, 0.0, 0.0, 0.0,
                0.0, 0.0, 0.0, 0.0, 0.0};
        constexpr double kAstroGast = 100.0;
        constexpr double kAstroObliquity = 23.4392911;
        qizheng::western::Chart chart{
            astro_request,
            qizheng::EarthOrientation{
                0.0, kAstroGast, kAstroObliquity},
            qizheng::western::Angles{},
            qizheng::western::HouseCusps{},
            {},
            {}};
        for (std::size_t index = 0;
             index < qizheng::western::kBodyCount;
             ++index) {
            chart.bodies[index].body =
                qizheng::western::kBodyOrder[index];
            chart.bodies[index].ecliptic.longitude_deg =
                kAstroLongitudes[index];
            chart.bodies[index].ecliptic.latitude_deg =
                kAstroLatitudes[index];
        }
        const auto check =
            [&failures](bool condition, const char* message) {
                if (!condition) {
                    std::fprintf(stderr, "%s\n", message);
                    ++failures;
                }
            };
        const auto expected_geographic_longitude =
            [](double value) {
                double normalized = normalize_degrees(value);
                if (normalized > 180.0) {
                    normalized -= 360.0;
                }
                return normalized;
            };
        const auto expected_equatorial =
            [&](double longitude_deg, double latitude_deg) {
                const double longitude =
                    longitude_deg * std::numbers::pi / 180.0;
                const double latitude =
                    latitude_deg * std::numbers::pi / 180.0;
                const double obliquity =
                    kAstroObliquity * std::numbers::pi / 180.0;
                const double cos_latitude = std::cos(latitude);
                const double sin_latitude = std::sin(latitude);
                const double x =
                    cos_latitude * std::cos(longitude);
                const double y =
                    cos_latitude * std::sin(longitude) *
                        std::cos(obliquity) -
                    sin_latitude * std::sin(obliquity);
                const double z =
                    cos_latitude * std::sin(longitude) *
                        std::sin(obliquity) +
                    sin_latitude * std::cos(obliquity);
                return std::pair<double, double>{
                    normalize_degrees(
                        std::atan2(y, x) * 180.0 /
                        std::numbers::pi),
                    std::asin(std::clamp(z, -1.0, 1.0)) *
                        180.0 / std::numbers::pi};
            };
        constexpr std::array<AstrocartographyLineKind, 4>
            kAstroKinds = {
                AstrocartographyLineKind::Midheaven,
                AstrocartographyLineKind::ImumCoeli,
                AstrocartographyLineKind::Ascendant,
                AstrocartographyLineKind::Descendant};
        constexpr std::array<std::string_view, 4> kAstroKindNames = {
            "中天", "天底", "上升", "下降"};
        for (std::size_t index = 0; index < kAstroKinds.size();
             ++index) {
            check(qizheng::western::
                          astrocartography_line_kind_name(
                              kAstroKinds[index]) ==
                      kAstroKindNames[index],
                  "astrocartography line kind name mismatch");
        }
        check(qizheng::western::astrocartography_line_kind_name(
                  static_cast<AstrocartographyLineKind>(4))
                  .empty(),
              "astrocartography invalid kind name should be empty");

        const AstrocartographyOptions options{60.0, 15.0};
        const auto result =
            qizheng::western::astrocartography(chart, options);
        if (!result) {
            std::fprintf(stderr, "astrocartography: %s\n",
                         result.error().c_str());
            ++failures;
        } else {
            check(near_abs(result->gast_deg, kAstroGast, 1e-12),
                  "astrocartography GAST echo mismatch");
            check(near_abs(result->true_obliquity_deg,
                           kAstroObliquity, 1e-12),
                  "astrocartography obliquity echo mismatch");
            check(near_abs(result->max_abs_latitude_deg, 60.0,
                           1e-12) &&
                      near_abs(result->latitude_step_deg, 15.0,
                               1e-12),
                  "astrocartography options echo mismatch");
            check(result->bodies.size() ==
                      qizheng::western::kBodyCount,
                  "astrocartography body count mismatch");
            check(result->lines.size() == 40,
                  "astrocartography line count mismatch");
            for (std::size_t index = 0;
                 index < qizheng::western::kBodyCount;
                 ++index) {
                const auto& body = result->bodies[index];
                const auto expected = expected_equatorial(
                    kAstroLongitudes[index],
                    kAstroLatitudes[index]);
                check(body.body ==
                          qizheng::western::kBodyOrder[index],
                      "astrocartography body order mismatch");
                check(near_abs(body.right_ascension_deg,
                               expected.first, 1e-9) &&
                          near_abs(body.declination_deg,
                                   expected.second, 1e-9),
                      "astrocartography equatorial conversion mismatch");
                check(near_abs(
                          body.midheaven_longitude_deg,
                          expected_geographic_longitude(
                              expected.first - kAstroGast),
                          1e-9) &&
                          near_abs(
                              body.imum_coeli_longitude_deg,
                              expected_geographic_longitude(
                                  expected.first + 180.0 -
                                  kAstroGast),
                              1e-9),
                      "astrocartography MC/IC longitude mismatch");
                check(body.midheaven_longitude_deg > -180.0 &&
                          body.midheaven_longitude_deg <= 180.0 &&
                          body.imum_coeli_longitude_deg > -180.0 &&
                          body.imum_coeli_longitude_deg <= 180.0,
                      "astrocartography MC/IC longitude range mismatch");
            }
            for (std::size_t kind_index = 0;
                 kind_index < kAstroKinds.size(); ++kind_index) {
                for (std::size_t body_index = 0;
                     body_index <
                     qizheng::western::kBodyCount;
                     ++body_index) {
                    const auto& line =
                        result->lines[kind_index *
                                          qizheng::western::
                                              kBodyCount +
                                      body_index];
                    check(line.body ==
                              qizheng::western::
                                  kBodyOrder[body_index] &&
                              line.kind ==
                                  kAstroKinds[kind_index],
                          "astrocartography line order mismatch");
                    if (line.points.size() != 9) {
                        check(false,
                              "astrocartography point count mismatch");
                        continue;
                    }
                    const auto& body =
                        result->bodies[body_index];
                    for (std::size_t point_index = 0;
                         point_index < line.points.size();
                         ++point_index) {
                        const GeoLocation& point =
                            line.points[point_index];
                        const double expected_latitude =
                            -60.0 + 15.0 *
                                        static_cast<double>(
                                            point_index);
                        check(near_abs(point.latitude_deg,
                                       expected_latitude,
                                       1e-9),
                              "astrocartography latitude grid mismatch");
                        check(point.longitude_deg > -180.0 &&
                                  point.longitude_deg <= 180.0,
                              "astrocartography longitude range mismatch");
                        if (line.kind ==
                                AstrocartographyLineKind::Midheaven ||
                            line.kind ==
                                AstrocartographyLineKind::ImumCoeli) {
                            const bool midheaven =
                                line.kind ==
                                AstrocartographyLineKind::Midheaven;
                            const double expected_longitude =
                                midheaven
                                    ? body
                                          .midheaven_longitude_deg
                                    : body
                                          .imum_coeli_longitude_deg;
                            check(near_angle(
                                      point.longitude_deg,
                                      expected_longitude, 1e-9),
                                  "astrocartography MC/IC line mismatch");
                            const double local_sidereal_time =
                                normalize_degrees(
                                    kAstroGast +
                                    point.longitude_deg);
                            const double expected_sidereal_time =
                                midheaven
                                    ? body.right_ascension_deg
                                    : normalize_degrees(
                                          body.right_ascension_deg +
                                          180.0);
                            check(near_angle(
                                      local_sidereal_time,
                                      expected_sidereal_time,
                                      1e-9),
                                  "astrocartography MC/IC sidereal "
                                  "time mismatch");
                        } else {
                            const double argument =
                                -std::tan(
                                     point.latitude_deg *
                                     std::numbers::pi /
                                     180.0) *
                                std::tan(
                                    body.declination_deg *
                                    std::numbers::pi /
                                    180.0);
                            const double semidiurnal_arc =
                                std::acos(std::clamp(
                                    argument, -1.0, 1.0)) *
                                180.0 / std::numbers::pi;
                            const double expected_longitude =
                                line.kind ==
                                        AstrocartographyLineKind::
                                            Ascendant
                                    ? body.right_ascension_deg -
                                          semidiurnal_arc -
                                          kAstroGast
                                    : body.right_ascension_deg +
                                          semidiurnal_arc -
                                          kAstroGast;
                            check(near_angle(
                                      point.longitude_deg,
                                      expected_longitude, 1e-9),
                                  "astrocartography AC/DC longitude "
                                  "mismatch");
                            const double hour_angle_deg =
                                std::remainder(
                                    kAstroGast +
                                        point.longitude_deg -
                                        body.right_ascension_deg,
                                    360.0);
                            const double latitude_rad =
                                point.latitude_deg *
                                std::numbers::pi / 180.0;
                            const double declination_rad =
                                body.declination_deg *
                                std::numbers::pi / 180.0;
                            const double sine_altitude =
                                std::sin(latitude_rad) *
                                    std::sin(declination_rad) +
                                std::cos(latitude_rad) *
                                    std::cos(declination_rad) *
                                    std::cos(
                                        hour_angle_deg *
                                        std::numbers::pi /
                                        180.0);
                            check(std::abs(sine_altitude) <= 1e-9,
                                  "astrocartography AC/DC horizon "
                                  "mismatch");
                            check(line.kind ==
                                          AstrocartographyLineKind::
                                              Ascendant
                                      ? hour_angle_deg <= 1e-9
                                      : hour_angle_deg >= -1e-9,
                                  "astrocartography AC/DC branch "
                                  "mismatch");
                        }
                    }
                }
            }
        }

        const auto default_result =
            qizheng::western::astrocartography(chart);
        check(default_result && default_result->lines.size() == 40 &&
                  near_abs(default_result->max_abs_latitude_deg,
                           89.0, 1e-12) &&
                  near_abs(default_result->latitude_step_deg, 1.0,
                           1e-12),
              "astrocartography default options mismatch");

        const AstrocartographyOptions wide_options{89.0, 20.0};
        const auto wide_result =
            qizheng::western::astrocartography(chart,
                                               wide_options);
        if (!wide_result) {
            std::fprintf(stderr, "astrocartography wide: %s\n",
                         wide_result.error().c_str());
            ++failures;
        } else {
            for (std::size_t kind_index = 0;
                 kind_index < kAstroKinds.size(); ++kind_index) {
                for (std::size_t body_index = 0;
                     body_index <
                     qizheng::western::kBodyCount;
                     ++body_index) {
                    const auto& line =
                        wide_result->lines[kind_index *
                                               qizheng::western::
                                                   kBodyCount +
                                           body_index];
                    if (line.points.empty()) {
                        check(false,
                              "astrocartography wide line unexpectedly "
                              "empty");
                        continue;
                    }
                    if (line.kind ==
                            AstrocartographyLineKind::Midheaven ||
                        line.kind ==
                            AstrocartographyLineKind::ImumCoeli) {
                        check(near_abs(
                                  line.points.front().latitude_deg,
                                  -89.0, 1e-9) &&
                                  near_abs(
                                      line.points.back().latitude_deg,
                                      89.0, 1e-9),
                              "astrocartography wide MC/IC bounds "
                              "mismatch");
                        continue;
                    }
                    const double natural_limit =
                        90.0 - std::abs(
                                   wide_result->bodies[body_index]
                                       .declination_deg);
                    const double expected_bound =
                        natural_limit < 89.0 ? natural_limit : 89.0;
                    check(near_abs(
                              line.points.front().latitude_deg,
                              -expected_bound, 1e-9) &&
                              near_abs(
                                  line.points.back().latitude_deg,
                                  expected_bound, 1e-9),
                          "astrocartography wide AC/DC bounds mismatch");
                    for (const GeoLocation& point : line.points) {
                        check(std::abs(point.latitude_deg) <=
                                  natural_limit + 1e-9 &&
                                  std::abs(point.latitude_deg) <=
                                      89.0 + 1e-9,
                              "astrocartography AC/DC natural "
                              "latitude mismatch");
                    }
                }
            }
        }

        auto boundary_chart = chart;
        boundary_chart.orientation.gast_deg = 0.0;
        const auto boundary_result =
            qizheng::western::astrocartography(boundary_chart,
                                               options);
        check(boundary_result &&
                  near_abs(
                      boundary_result->bodies[3]
                          .midheaven_longitude_deg,
                      180.0, 1e-9) &&
                  boundary_result->bodies[3]
                          .midheaven_longitude_deg > -180.0,
              "astrocartography antimeridian longitude mismatch");

        auto ignored_inputs = chart;
        ignored_inputs.angles.ascendant_deg = std::nan("");
        ignored_inputs.angles.midheaven_deg = std::nan("");
        ignored_inputs.request.location =
            GeoLocation{90.0, std::nan("")};
        ignored_inputs.orientation.gmst_deg = std::nan("");
        for (double& cusp :
             ignored_inputs.houses.cusp_longitudes_deg) {
            cusp = std::nan("");
        }
        for (auto& position : ignored_inputs.bodies) {
            position.longitude_speed_deg_per_day = std::nan("");
            position.house = 0;
        }
        const auto ignored_result =
            qizheng::western::astrocartography(ignored_inputs,
                                               options);
        check(ignored_result &&
                  ignored_result->lines.size() == 40,
              "astrocartography should ignore angles, houses, "
              "location, GMST and speeds");

        AstrocartographyOptions bad = options;
        bad.max_abs_latitude_deg = 0.0;
        failures += expect_error(
            "astrocartography zero max latitude",
            qizheng::western::astrocartography(chart, bad));
        bad = options;
        bad.max_abs_latitude_deg = 90.0;
        failures += expect_error(
            "astrocartography 90 max latitude",
            qizheng::western::astrocartography(chart, bad));
        bad = options;
        bad.max_abs_latitude_deg = std::nan("");
        failures += expect_error(
            "astrocartography non-finite max latitude",
            qizheng::western::astrocartography(chart, bad));
        bad = options;
        bad.latitude_step_deg = 0.0;
        failures += expect_error(
            "astrocartography zero latitude step",
            qizheng::western::astrocartography(chart, bad));
        bad = options;
        bad.latitude_step_deg = -1.0;
        failures += expect_error(
            "astrocartography negative latitude step",
            qizheng::western::astrocartography(chart, bad));
        bad = options;
        bad.latitude_step_deg = 0.001;
        failures += expect_error(
            "astrocartography too many latitude samples",
            qizheng::western::astrocartography(chart, bad));

        auto missing_body = chart;
        missing_body.bodies[3].body = Body::Sun;
        failures += expect_error(
            "astrocartography missing body",
            qizheng::western::astrocartography(missing_body,
                                               options));
        auto non_finite_longitude = chart;
        non_finite_longitude.bodies[4].ecliptic.longitude_deg =
            std::nan("");
        failures += expect_error(
            "astrocartography non-finite longitude",
            qizheng::western::astrocartography(
                non_finite_longitude, options));
        auto non_finite_latitude = chart;
        non_finite_latitude.bodies[5].ecliptic.latitude_deg =
            std::nan("");
        failures += expect_error(
            "astrocartography non-finite ecliptic latitude",
            qizheng::western::astrocartography(
                non_finite_latitude, options));
        auto out_of_range_latitude = chart;
        out_of_range_latitude.bodies[6].ecliptic.latitude_deg =
            91.0;
        failures += expect_error(
            "astrocartography ecliptic latitude out of range",
            qizheng::western::astrocartography(
                out_of_range_latitude, options));
        auto non_finite_gast = chart;
        non_finite_gast.orientation.gast_deg = std::nan("");
        failures += expect_error(
            "astrocartography non-finite GAST",
            qizheng::western::astrocartography(non_finite_gast,
                                               options));
        auto bad_obliquity = chart;
        bad_obliquity.orientation.true_obliquity_deg = 90.0;
        failures += expect_error(
            "astrocartography bad obliquity",
            qizheng::western::astrocartography(bad_obliquity,
                                               options));
    }

    {
        using qizheng::Body;
        using qizheng::GeoLocation;
        using qizheng::western::LocalSpaceOptions;
        constexpr std::size_t kPointCount =
            qizheng::western::kBodyCount;
        constexpr double kPi = std::numbers::pi;
        constexpr double kLocalObliquity = 23.4392911;
        constexpr double kLocalGast = 90.0;
        constexpr double kLocalLatitude = 40.0;
        constexpr double kLocalLongitude = 0.0;
        const std::array<double, kPointCount>
            kLocalLongitudes = {
                0.0, 90.0, 180.0, 270.0, 270.0,
                90.0, 270.0, 225.0, 315.0, 30.0};
        const std::array<double, kPointCount>
            kLocalLatitudes = {
                0.0,
                90.0 - kLocalObliquity,
                0.0,
                0.0,
                -(90.0 - kLocalObliquity),
                kLocalLatitude - kLocalObliquity,
                -(kLocalLatitude - kLocalObliquity),
                0.0,
                0.0,
                10.0};
        const qizheng::western::ChartRequest request{
            2451545.0, 2451545.0, 2451545.0,
            GeoLocation{kLocalLatitude,
                        kLocalLongitude}};
        qizheng::western::Chart chart{
            request,
            qizheng::EarthOrientation{
                0.0, kLocalGast, kLocalObliquity},
            qizheng::western::Angles{},
            qizheng::western::HouseCusps{},
            {},
            {}};
        for (std::size_t index = 0;
             index < kPointCount; ++index) {
            chart.bodies[index].body =
                qizheng::western::kBodyOrder[index];
            chart.bodies[index].ecliptic.longitude_deg =
                kLocalLongitudes[index];
            chart.bodies[index].ecliptic.latitude_deg =
                kLocalLatitudes[index];
        }
        const auto check =
            [&failures](bool condition,
                        const char* message) {
                if (!condition) {
                    std::fprintf(stderr, "%s\n", message);
                    ++failures;
                }
            };
        const auto expected_equatorial =
            [&](double longitude_deg,
                double latitude_deg) {
                const double longitude =
                    longitude_deg * kPi / 180.0;
                const double latitude =
                    latitude_deg * kPi / 180.0;
                const double obliquity =
                    kLocalObliquity * kPi / 180.0;
                const double cos_latitude =
                    std::cos(latitude);
                const double sin_latitude =
                    std::sin(latitude);
                const double x =
                    cos_latitude * std::cos(longitude);
                const double y =
                    cos_latitude * std::sin(longitude) *
                        std::cos(obliquity) -
                    sin_latitude * std::sin(obliquity);
                const double z =
                    cos_latitude * std::sin(longitude) *
                        std::sin(obliquity) +
                    sin_latitude * std::cos(obliquity);
                const double right_ascension =
                    normalize_degrees(
                        std::atan2(y, x) * 180.0 / kPi);
                return std::pair<double, double>{
                    right_ascension >= 360.0
                        ? 0.0
                        : right_ascension,
                    std::asin(std::clamp(z, -1.0, 1.0)) *
                        180.0 / kPi};
            };
        const auto expected_horizontal =
            [&](double right_ascension_deg,
                double declination_deg) {
                const double latitude =
                    kLocalLatitude * kPi / 180.0;
                const double declination =
                    declination_deg * kPi / 180.0;
                const double hour_angle =
                    normalize_degrees(
                        kLocalGast + kLocalLongitude -
                        right_ascension_deg) *
                    kPi / 180.0;
                const double sin_latitude =
                    std::sin(latitude);
                const double cos_latitude =
                    std::cos(latitude);
                const double east =
                    -std::cos(declination) *
                    std::sin(hour_angle);
                const double north =
                    cos_latitude *
                        std::sin(declination) -
                    sin_latitude *
                        std::cos(declination) *
                        std::cos(hour_angle);
                const double up =
                    sin_latitude *
                        std::sin(declination) +
                    cos_latitude *
                        std::cos(declination) *
                        std::cos(hour_angle);
                const double horizontal =
                    std::hypot(east, north);
                const double raw_azimuth =
                    normalize_degrees(
                        std::atan2(east, north) *
                        180.0 / kPi);
                const double azimuth =
                    horizontal <= 1e-15
                        ? 0.0
                        : raw_azimuth >= 360.0
                              ? 0.0
                              : raw_azimuth;
                const double altitude =
                    std::atan2(up, horizontal) *
                    180.0 / kPi;
                return std::pair<double, double>{
                    azimuth, altitude};
            };
        const auto result =
            qizheng::western::local_space_lines(chart);
        if (!result) {
            std::fprintf(stderr, "local space: %s\n",
                         result.error().c_str());
            ++failures;
        } else {
            check(near_abs(result->gast_deg,
                           kLocalGast, 1e-12) &&
                      near_abs(
                          result->true_obliquity_deg,
                          kLocalObliquity, 1e-12),
                  "local space orientation echo mismatch");
            check(near_abs(result->line_length_deg,
                           360.0, 0.0) &&
                      near_abs(result->point_step_deg,
                               1.0, 0.0),
                  "local space default options mismatch");
            check(result->lines.size() ==
                      kPointCount,
                  "local space line count mismatch");
            const GeoLocation origin{
                kLocalLatitude, kLocalLongitude};
            for (std::size_t index = 0;
                 index < result->lines.size();
                 ++index) {
                const auto& line = result->lines[index];
                const auto expected_eq =
                    expected_equatorial(
                        kLocalLongitudes[index],
                        kLocalLatitudes[index]);
                const auto expected_h =
                    expected_horizontal(
                        expected_eq.first,
                        expected_eq.second);
                check(line.body ==
                          qizheng::western::
                              kBodyOrder[index],
                      "local space body order mismatch");
                check(near_abs(
                          line.right_ascension_deg,
                          expected_eq.first, 1e-9) &&
                          near_abs(
                              line.declination_deg,
                              expected_eq.second,
                              1e-9) &&
                          near_abs(line.azimuth_deg,
                                   expected_h.first,
                                   1e-9) &&
                          near_abs(line.altitude_deg,
                                   expected_h.second,
                                   1e-9),
                      "local space equatorial/horizontal mismatch");
                check(line.points.size() == 361,
                      "local space default point count mismatch");
                if (line.points.size() != 361) {
                    continue;
                }
                check(near_abs(
                          line.points.front().latitude_deg,
                          origin.latitude_deg, 1e-9) &&
                          near_abs(
                              line.points.front()
                                  .longitude_deg,
                              origin.longitude_deg, 1e-9) &&
                          near_abs(
                              line.points.back().latitude_deg,
                              origin.latitude_deg, 1e-9) &&
                          near_abs(
                              line.points.back()
                                  .longitude_deg,
                              origin.longitude_deg, 1e-9),
                      "local space full circle closure mismatch");
                for (const GeoLocation& point :
                     line.points) {
                    check(std::isfinite(
                              point.latitude_deg) &&
                              std::isfinite(
                                  point.longitude_deg) &&
                              point.latitude_deg >= -90.0 &&
                              point.latitude_deg <= 90.0 &&
                              point.longitude_deg > -180.0 &&
                              point.longitude_deg <= 180.0,
                          "local space point range mismatch");
                }
            }
            const auto& sun = result->lines[0];
            const auto& mercury = result->lines[2];
            const auto& moon = result->lines[1];
            const auto& jupiter = result->lines[5];
            const auto& saturn = result->lines[6];
            check(near_abs(sun.azimuth_deg, 270.0,
                           1e-9) &&
                      near_abs(sun.altitude_deg, 0.0,
                               1e-9) &&
                      near_abs(mercury.azimuth_deg, 90.0,
                               1e-9) &&
                      near_abs(mercury.altitude_deg, 0.0,
                               1e-9) &&
                      near_abs(moon.azimuth_deg, 0.0,
                               1e-9) &&
                      near_abs(moon.altitude_deg, 40.0,
                               1e-9) &&
                      near_abs(jupiter.azimuth_deg, 0.0,
                               1e-9) &&
                      near_abs(jupiter.altitude_deg, 90.0,
                               1e-9) &&
                      near_abs(saturn.azimuth_deg, 0.0,
                               1e-9) &&
                      near_abs(saturn.altitude_deg, -90.0,
                               1e-9),
                  "local space cardinal/zenith checks mismatch");
        }

        const auto quarter_result =
            qizheng::western::local_space_lines(
                chart, LocalSpaceOptions{360.0, 90.0});
        if (!quarter_result) {
            std::fprintf(stderr,
                         "local space quarter: %s\n",
                         quarter_result.error().c_str());
            ++failures;
        } else {
            check(quarter_result->lines.size() ==
                      kPointCount,
                  "local space quarter line count mismatch");
            for (const auto& line :
                 quarter_result->lines) {
                check(line.points.size() == 5,
                      "local space quarter point count mismatch");
            }
            const auto& moon_points =
                quarter_result->lines[1].points;
            check(moon_points.size() == 5 &&
                      near_abs(
                          moon_points[1].latitude_deg,
                          50.0, 1e-9) &&
                      near_abs(
                          moon_points[1].longitude_deg,
                          180.0, 1e-9) &&
                      near_abs(
                          moon_points[2].latitude_deg,
                          -40.0, 1e-9) &&
                      near_abs(
                          moon_points[2].longitude_deg,
                          180.0, 1e-9) &&
                      near_abs(
                          moon_points[3].latitude_deg,
                          -50.0, 1e-9) &&
                      near_abs(
                          moon_points[3].longitude_deg,
                          0.0, 1e-9) &&
                      near_abs(
                          moon_points[4].latitude_deg,
                          40.0, 1e-9) &&
                      near_abs(
                          moon_points[4].longitude_deg,
                          0.0, 1e-9),
                  "local space polar great-circle mismatch");
        }

        const auto half_result =
            qizheng::western::local_space_lines(
                chart, LocalSpaceOptions{180.0, 30.0});
        if (!half_result) {
            std::fprintf(stderr,
                         "local space half: %s\n",
                         half_result.error().c_str());
            ++failures;
        } else {
            for (const auto& line :
                 half_result->lines) {
                check(line.points.size() == 7 &&
                          near_abs(
                              line.points.back()
                                  .latitude_deg,
                              -40.0, 1e-9) &&
                          near_abs(
                              line.points.back()
                                  .longitude_deg,
                              180.0, 1e-9),
                      "local space antipode mismatch");
            }
        }

        auto east_chart = chart;
        east_chart.request.location =
            GeoLocation{0.0, 0.0};
        east_chart.orientation.gast_deg = 90.0;
        east_chart.bodies[0].ecliptic.longitude_deg =
            180.0;
        const auto east_result =
            qizheng::western::local_space_lines(
                east_chart, LocalSpaceOptions{90.0, 90.0});
        if (!east_result) {
            std::fprintf(stderr,
                         "local space east: %s\n",
                         east_result.error().c_str());
            ++failures;
        } else {
            const auto& sun = east_result->lines[0];
            check(near_abs(sun.azimuth_deg, 90.0,
                           1e-9) &&
                      near_abs(sun.altitude_deg, 0.0,
                               1e-9) &&
                      sun.points.size() == 2 &&
                      near_abs(
                          sun.points.back().latitude_deg,
                          0.0, 1e-9) &&
                      near_abs(
                          sun.points.back().longitude_deg,
                          90.0, 1e-9),
                  "local space equator east mismatch");
        }

        auto ignored_inputs = chart;
        ignored_inputs.angles.ascendant_deg =
            std::nan("");
        ignored_inputs.angles.midheaven_deg =
            std::nan("");
        ignored_inputs.orientation.gmst_deg =
            std::nan("");
        for (double& cusp :
             ignored_inputs.houses
                 .cusp_longitudes_deg) {
            cusp = std::nan("");
        }
        for (auto& position :
             ignored_inputs.bodies) {
            position.longitude_speed_deg_per_day =
                std::nan("");
            position.house = 0;
        }
        const auto ignored_result =
            qizheng::western::local_space_lines(
                ignored_inputs);
        check(ignored_result &&
                  ignored_result->lines.size() ==
                      kPointCount,
              "local space should ignore angles, houses, "
              "GMST and speeds");

        LocalSpaceOptions bad_options;
        bad_options.line_length_deg = 0.0;
        failures += expect_error(
            "local space zero line length",
            qizheng::western::local_space_lines(
                chart, bad_options));
        bad_options.line_length_deg = -1.0;
        failures += expect_error(
            "local space negative line length",
            qizheng::western::local_space_lines(
                chart, bad_options));
        bad_options.line_length_deg = 360.0001;
        failures += expect_error(
            "local space line length over 360",
            qizheng::western::local_space_lines(
                chart, bad_options));
        bad_options.line_length_deg =
            std::nan("");
        failures += expect_error(
            "local space non-finite line length",
            qizheng::western::local_space_lines(
                chart, bad_options));
        bad_options = LocalSpaceOptions{};
        bad_options.point_step_deg = 0.0;
        failures += expect_error(
            "local space zero point step",
            qizheng::western::local_space_lines(
                chart, bad_options));
        bad_options.point_step_deg = -1.0;
        failures += expect_error(
            "local space negative point step",
            qizheng::western::local_space_lines(
                chart, bad_options));
        bad_options.point_step_deg = std::nan("");
        failures += expect_error(
            "local space non-finite point step",
            qizheng::western::local_space_lines(
                chart, bad_options));
        bad_options.point_step_deg = 0.001;
        failures += expect_error(
            "local space too many samples",
            qizheng::western::local_space_lines(
                chart, bad_options));

        auto missing_body = chart;
        missing_body.bodies[3].body = Body::Sun;
        failures += expect_error(
            "local space missing body",
            qizheng::western::local_space_lines(
                missing_body));
        auto non_finite_longitude = chart;
        non_finite_longitude.bodies[4]
            .ecliptic.longitude_deg = std::nan("");
        failures += expect_error(
            "local space non-finite longitude",
            qizheng::western::local_space_lines(
                non_finite_longitude));
        auto non_finite_latitude = chart;
        non_finite_latitude.bodies[5]
            .ecliptic.latitude_deg = std::nan("");
        failures += expect_error(
            "local space non-finite latitude",
            qizheng::western::local_space_lines(
                non_finite_latitude));
        auto out_of_range_latitude = chart;
        out_of_range_latitude.bodies[6]
            .ecliptic.latitude_deg = 91.0;
        failures += expect_error(
            "local space ecliptic latitude out of range",
            qizheng::western::local_space_lines(
                out_of_range_latitude));
        auto non_finite_gast = chart;
        non_finite_gast.orientation.gast_deg =
            std::nan("");
        failures += expect_error(
            "local space non-finite GAST",
            qizheng::western::local_space_lines(
                non_finite_gast));
        auto bad_obliquity = chart;
        bad_obliquity.orientation.true_obliquity_deg =
            90.0;
        failures += expect_error(
            "local space bad obliquity",
            qizheng::western::local_space_lines(
                bad_obliquity));
        auto north_pole = chart;
        north_pole.request.location =
            GeoLocation{90.0, 0.0};
        failures += expect_error(
            "local space north pole location",
            qizheng::western::local_space_lines(
                north_pole));
        auto south_pole = chart;
        south_pole.request.location =
            GeoLocation{-90.0, 0.0};
        failures += expect_error(
            "local space south pole location",
            qizheng::western::local_space_lines(
                south_pole));
        auto non_finite_location = chart;
        non_finite_location.request.location =
            GeoLocation{std::nan(""), 0.0};
        failures += expect_error(
            "local space non-finite latitude",
            qizheng::western::local_space_lines(
                non_finite_location));
        auto non_finite_location_lon = chart;
        non_finite_location_lon.request.location =
            GeoLocation{40.0, std::nan("")};
        failures += expect_error(
            "local space non-finite location longitude",
            qizheng::western::local_space_lines(
                non_finite_location_lon));
    }

    {
        using qizheng::Body;
        using qizheng::GeoLocation;
        using qizheng::western::AstrocartographyLineKind;
        using qizheng::western::Paran;
        using qizheng::western::ParanOptions;
        constexpr std::size_t kPointCount =
            qizheng::western::kBodyCount;
        constexpr double kPi = std::numbers::pi;
        constexpr double kParanGast = 0.0;
        constexpr double kParanObliquity = 23.4392911;
        constexpr std::array<double, kPointCount>
            kParanRas = {
                0.0, 90.0, 180.0, 270.0, 30.0,
                150.0, 210.0, 300.0, 45.0, 330.0};
        constexpr std::array<double, kPointCount>
            kParanDecs = {
                30.0, 30.0, 0.0, -10.0, 20.0,
                10.0, -20.0, 15.0, -25.0, 5.0};
        const auto ecliptic_for_equatorial =
            [&](double ra_deg, double dec_deg) {
                const double ra =
                    ra_deg * kPi / 180.0;
                const double dec =
                    dec_deg * kPi / 180.0;
                const double eps =
                    kParanObliquity * kPi / 180.0;
                const double x =
                    std::cos(dec) * std::cos(ra);
                const double y =
                    std::cos(dec) * std::sin(ra) *
                        std::cos(eps) +
                    std::sin(dec) * std::sin(eps);
                const double z =
                    -std::cos(dec) * std::sin(ra) *
                        std::sin(eps) +
                    std::sin(dec) * std::cos(eps);
                return std::pair<double, double>{
                    normalize_degrees(
                        std::atan2(y, x) * 180.0 / kPi),
                    std::asin(std::clamp(z, -1.0, 1.0)) *
                        180.0 / kPi};
            };
        const qizheng::western::ChartRequest request{
            2451545.0, 2451545.0, 2451545.0,
            GeoLocation{0.0, 0.0}};
        qizheng::western::Chart chart{
            request,
            qizheng::EarthOrientation{
                0.0, kParanGast, kParanObliquity},
            qizheng::western::Angles{},
            qizheng::western::HouseCusps{},
            {},
            {}};
        for (std::size_t index = 0;
             index < kPointCount; ++index) {
            const auto ecliptic =
                ecliptic_for_equatorial(
                    kParanRas[index],
                    kParanDecs[index]);
            chart.bodies[index].body =
                qizheng::western::kBodyOrder[index];
            chart.bodies[index].ecliptic.longitude_deg =
                ecliptic.first;
            chart.bodies[index].ecliptic.latitude_deg =
                ecliptic.second;
        }
        const auto check =
            [&failures](bool condition,
                        const char* message) {
                if (!condition) {
                    std::fprintf(stderr, "%s\n", message);
                    ++failures;
                }
            };
        const auto body_index =
            [&](Body body) -> std::size_t {
                for (std::size_t index = 0;
                     index < kPointCount; ++index) {
                    if (qizheng::western::kBodyOrder[index] ==
                        body) {
                        return index;
                    }
                }
                return kPointCount;
            };
        const auto signed_degrees =
            [&](double degrees) {
                double normalized =
                    normalize_degrees(degrees);
                if (normalized > 180.0) {
                    normalized -= 360.0;
                }
                return normalized;
            };
        const auto hour_angle_at =
            [&](std::size_t index, double longitude_deg) {
                return signed_degrees(
                    kParanGast + longitude_deg -
                    kParanRas[index]);
            };
        const auto altitude_at =
            [&](std::size_t index, double latitude_deg,
                double longitude_deg) {
                const double phi =
                    latitude_deg * kPi / 180.0;
                const double dec =
                    kParanDecs[index] * kPi / 180.0;
                const double hour_angle =
                    hour_angle_at(index, longitude_deg) *
                    kPi / 180.0;
                return std::asin(std::clamp(
                           std::sin(phi) *
                                   std::sin(dec) +
                               std::cos(phi) *
                                   std::cos(dec) *
                                   std::cos(hour_angle),
                           -1.0, 1.0)) *
                       180.0 / kPi;
            };
        const auto near_meridian =
            [&](double hour_angle) {
                return near_abs(hour_angle, 0.0,
                                1e-7) ||
                       near_abs(std::abs(hour_angle),
                                180.0, 1e-7);
            };
        const auto result =
            qizheng::western::parans(chart);
        if (!result) {
            std::fprintf(stderr, "parans: %s\n",
                         result.error().c_str());
            ++failures;
        } else {
            check(near_abs(result->gast_deg,
                           kParanGast, 1e-12) &&
                      near_abs(
                          result->true_obliquity_deg,
                          kParanObliquity, 1e-12) &&
                      near_abs(
                          result->max_abs_latitude_deg,
                          89.0, 0.0),
                  "parans orientation/options echo mismatch");
            check(!result->parans.empty(),
                  "parans should return events");
            for (const Paran& event :
                 result->parans) {
                const bool first_horizon =
                    event.first_kind ==
                        AstrocartographyLineKind::Ascendant ||
                    event.first_kind ==
                        AstrocartographyLineKind::Descendant;
                const bool second_horizon =
                    event.second_kind ==
                        AstrocartographyLineKind::Ascendant ||
                    event.second_kind ==
                        AstrocartographyLineKind::Descendant;
                check(static_cast<unsigned>(
                          event.first_body) <
                          static_cast<unsigned>(
                              event.second_body),
                      "parans body order mismatch");
                check(first_horizon || second_horizon,
                      "parans requires a horizon angle");
                check(std::isfinite(event.latitude_deg) &&
                          std::isfinite(
                              event.longitude_deg) &&
                          event.latitude_deg > -90.0 &&
                          event.latitude_deg < 90.0 &&
                          std::abs(event.latitude_deg) <=
                              result->max_abs_latitude_deg +
                                  1e-12 &&
                          event.longitude_deg > -180.0 &&
                          event.longitude_deg <= 180.0,
                      "parans point range mismatch");
                const auto check_angle =
                    [&](Body body,
                        AstrocartographyLineKind kind) {
                        const std::size_t index =
                            body_index(body);
                        if (index >= kPointCount) {
                            check(false,
                                  "parans unknown body");
                            return;
                        }
                        const double hour_angle =
                            hour_angle_at(
                                index,
                                event.longitude_deg);
                        if (kind ==
                                AstrocartographyLineKind::
                                    Ascendant ||
                            kind ==
                                AstrocartographyLineKind::
                                    Descendant) {
                            check(near_abs(
                                      altitude_at(
                                          index,
                                          event.latitude_deg,
                                          event.longitude_deg),
                                      0.0, 1e-7),
                                  "parans horizon altitude mismatch");
                            check(kind ==
                                          AstrocartographyLineKind::
                                              Ascendant
                                      ? hour_angle < 0.0
                                      : hour_angle > 0.0,
                                  "parans horizon branch mismatch");
                            check(!near_meridian(hour_angle),
                                  "parans horizon meridian degenerate");
                        } else if (
                            kind ==
                            AstrocartographyLineKind::
                                Midheaven) {
                            check(near_abs(hour_angle,
                                           0.0, 1e-7),
                                  "parans MC hour angle mismatch");
                        } else {
                            check(near_abs(
                                      std::abs(hour_angle),
                                      180.0, 1e-7),
                                  "parans IC hour angle mismatch");
                        }
                    };
                check_angle(event.first_body,
                            event.first_kind);
                check_angle(event.second_body,
                            event.second_kind);
            }
            for (std::size_t index = 1;
                 index < result->parans.size();
                 ++index) {
                const Paran& previous =
                    result->parans[index - 1];
                const Paran& current =
                    result->parans[index];
                const auto key =
                    [](const Paran& value) {
                        return std::tuple{
                            value.latitude_deg,
                            value.longitude_deg,
                            static_cast<unsigned>(
                                value.first_body),
                            static_cast<unsigned>(
                                value.first_kind),
                            static_cast<unsigned>(
                                value.second_body),
                            static_cast<unsigned>(
                                value.second_kind)};
                    };
                check(key(previous) <= key(current),
                      "parans order mismatch");
            }

            const auto find_paran =
                [&](AstrocartographyLineKind first_kind,
                    AstrocartographyLineKind second_kind,
                    double latitude_deg,
                    double longitude_deg) -> const Paran* {
                for (const Paran& event :
                     result->parans) {
                    if (event.first_body == Body::Sun &&
                        event.second_body == Body::Moon &&
                        event.first_kind == first_kind &&
                        event.second_kind == second_kind &&
                        near_abs(event.latitude_deg,
                                 latitude_deg, 1e-9) &&
                        near_abs(event.longitude_deg,
                                 longitude_deg, 1e-9)) {
                        return &event;
                    }
                }
                return nullptr;
            };
            const double horizon_latitude =
                std::asin(std::sqrt(3.0 / 5.0)) *
                180.0 / kPi;
            check(find_paran(
                      AstrocartographyLineKind::Ascendant,
                      AstrocartographyLineKind::Descendant,
                      horizon_latitude, -135.0) != nullptr,
                  "parans Sun/Moon horizon 1 mismatch");
            check(find_paran(
                      AstrocartographyLineKind::Descendant,
                      AstrocartographyLineKind::Ascendant,
                      -horizon_latitude, 45.0) != nullptr,
                  "parans Sun/Moon horizon 2 mismatch");
            check(find_paran(
                      AstrocartographyLineKind::Descendant,
                      AstrocartographyLineKind::Midheaven,
                      0.0, 90.0) != nullptr,
                  "parans Sun/Moon meridian 1 mismatch");
            check(find_paran(
                      AstrocartographyLineKind::Ascendant,
                      AstrocartographyLineKind::ImumCoeli,
                      0.0, -90.0) != nullptr,
                  "parans Sun/Moon meridian 2 mismatch");
            check(find_paran(
                      AstrocartographyLineKind::Midheaven,
                      AstrocartographyLineKind::Ascendant,
                      0.0, 0.0) != nullptr,
                  "parans Sun/Moon meridian 3 mismatch");
            check(find_paran(
                      AstrocartographyLineKind::ImumCoeli,
                      AstrocartographyLineKind::Descendant,
                      0.0, 180.0) != nullptr,
                  "parans Sun/Moon meridian 4 mismatch");
            std::size_t sun_moon_count = 0;
            for (const Paran& event :
                 result->parans) {
                if (event.first_body == Body::Sun &&
                    event.second_body == Body::Moon) {
                    ++sun_moon_count;
                }
            }
            check(sun_moon_count == 6,
                  "parans Sun/Moon count mismatch");
        }

        const auto limited =
            qizheng::western::parans(
                chart, ParanOptions{30.0});
        if (!limited) {
            std::fprintf(stderr,
                         "parans limited: %s\n",
                         limited.error().c_str());
            ++failures;
        } else {
            std::size_t sun_moon_count = 0;
            for (const Paran& event :
                 limited->parans) {
                check(std::abs(event.latitude_deg) <=
                          30.0 + 1e-12,
                      "parans latitude limit mismatch");
                if (event.first_body == Body::Sun &&
                    event.second_body == Body::Moon) {
                    ++sun_moon_count;
                }
            }
            check(sun_moon_count == 4,
                  "parans limited Sun/Moon count mismatch");
        }

        auto ignored_inputs = chart;
        ignored_inputs.angles.ascendant_deg =
            std::nan("");
        ignored_inputs.angles.midheaven_deg =
            std::nan("");
        ignored_inputs.orientation.gmst_deg =
            std::nan("");
        ignored_inputs.request.location =
            GeoLocation{std::nan(""), std::nan("")};
        for (double& cusp :
             ignored_inputs.houses
                 .cusp_longitudes_deg) {
            cusp = std::nan("");
        }
        for (auto& position :
             ignored_inputs.bodies) {
            position.longitude_speed_deg_per_day =
                std::nan("");
            position.house = 0;
        }
        const auto ignored_result =
            qizheng::western::parans(ignored_inputs);
        check(ignored_result && result &&
                  ignored_result->parans.size() ==
                      result->parans.size(),
              "parans should ignore angles, houses, "
              "location, GMST and speeds");

        ParanOptions bad_options;
        bad_options.max_abs_latitude_deg = 0.0;
        failures += expect_error(
            "parans zero max latitude",
            qizheng::western::parans(
                chart, bad_options));
        bad_options.max_abs_latitude_deg = 90.0;
        failures += expect_error(
            "parans 90 max latitude",
            qizheng::western::parans(
                chart, bad_options));
        bad_options.max_abs_latitude_deg = -1.0;
        failures += expect_error(
            "parans negative max latitude",
            qizheng::western::parans(
                chart, bad_options));
        bad_options.max_abs_latitude_deg =
            std::nan("");
        failures += expect_error(
            "parans non-finite max latitude",
            qizheng::western::parans(
                chart, bad_options));

        auto missing_body = chart;
        missing_body.bodies[3].body = Body::Sun;
        failures += expect_error(
            "parans missing body",
            qizheng::western::parans(missing_body));
        auto non_finite_longitude = chart;
        non_finite_longitude.bodies[4]
            .ecliptic.longitude_deg = std::nan("");
        failures += expect_error(
            "parans non-finite longitude",
            qizheng::western::parans(
                non_finite_longitude));
        auto non_finite_latitude = chart;
        non_finite_latitude.bodies[5]
            .ecliptic.latitude_deg = std::nan("");
        failures += expect_error(
            "parans non-finite latitude",
            qizheng::western::parans(
                non_finite_latitude));
        auto out_of_range_latitude = chart;
        out_of_range_latitude.bodies[6]
            .ecliptic.latitude_deg = 91.0;
        failures += expect_error(
            "parans ecliptic latitude out of range",
            qizheng::western::parans(
                out_of_range_latitude));
        auto non_finite_gast = chart;
        non_finite_gast.orientation.gast_deg =
            std::nan("");
        failures += expect_error(
            "parans non-finite GAST",
            qizheng::western::parans(
                non_finite_gast));
        auto bad_obliquity = chart;
        bad_obliquity.orientation.true_obliquity_deg =
            90.0;
        failures += expect_error(
            "parans bad obliquity",
            qizheng::western::parans(
                bad_obliquity));
    }

    {
        using qizheng::Body;
        using qizheng::GeoLocation;
        using qizheng::western::PrimaryDirectionOptions;
        using qizheng::western::PrimaryDirectionTarget;
        const qizheng::western::ChartRequest request{
            2451545.0, 2451545.0, 2451545.0,
            GeoLocation{40.0, 30.0}};
        constexpr double kGast = 100.0;
        constexpr double kObliquity = 23.4392911;
        const auto radical_angles =
            qizheng::western::angles(130.0, kObliquity, 40.0);
        if (!radical_angles) {
            std::fprintf(stderr, "primary direction angles: %s\n",
                         radical_angles.error().c_str());
            ++failures;
        } else {
            qizheng::western::Chart chart{
                request,
                qizheng::EarthOrientation{
                    0.0, kGast, kObliquity},
                qizheng::western::Angles{},
                qizheng::western::HouseCusps{},
                {},
                {}};
            const std::array<double,
                             qizheng::western::kBodyCount>
                longitudes = {
                    radical_angles->midheaven_deg,
                    normalize_degrees(
                        radical_angles->midheaven_deg +
                        180.0),
                    radical_angles->ascendant_deg,
                    normalize_degrees(
                        radical_angles->ascendant_deg +
                        180.0),
                    270.0, 45.0, 135.0, 225.0, 315.0, 10.0};
            const std::array<double,
                             qizheng::western::kBodyCount>
                latitudes = {
                    0.0, 0.0, 0.0, 0.0, 0.0,
                    5.0, 0.0, 0.0, 0.0, 0.0};
            for (std::size_t index = 0;
                 index < qizheng::western::kBodyCount;
                 ++index) {
                chart.bodies[index].body =
                    qizheng::western::kBodyOrder[index];
                chart.bodies[index].ecliptic
                    .longitude_deg = longitudes[index];
                chart.bodies[index].ecliptic
                    .latitude_deg = latitudes[index];
            }
            const auto check =
                [&failures](bool condition,
                            const char* message) {
                    if (!condition) {
                        std::fprintf(stderr, "%s\n", message);
                        ++failures;
                    }
                };
            constexpr std::array<PrimaryDirectionTarget, 4>
                kTargets = {
                    PrimaryDirectionTarget::Midheaven,
                    PrimaryDirectionTarget::ImumCoeli,
                    PrimaryDirectionTarget::Ascendant,
                    PrimaryDirectionTarget::Descendant};
            constexpr std::array<std::string_view, 4>
                kTargetNames = {
                    "中天", "天底", "上升", "下降"};
            for (std::size_t index = 0;
                 index < kTargets.size(); ++index) {
                check(qizheng::western::
                              primary_direction_target_name(
                                  kTargets[index]) ==
                          kTargetNames[index],
                      "primary direction target name mismatch");
            }
            check(qizheng::western::
                          primary_direction_target_name(
                              static_cast<
                                  PrimaryDirectionTarget>(4))
                          .empty(),
                  "primary direction invalid target name should "
                  "be empty");

            const PrimaryDirectionOptions options;
            const auto result =
                qizheng::western::primary_directions(
                    chart, options);
            if (!result) {
                std::fprintf(stderr, "primary directions: %s\n",
                             result.error().c_str());
                ++failures;
            } else {
                check(near_abs(result->natal_jd_tdb,
                               2451545.0, 1e-12),
                      "primary direction natal TDB echo mismatch");
                check(near_abs(result->ramc_deg, 130.0, 1e-9),
                      "primary direction RAMC mismatch");
                check(near_abs(result->arc_deg_per_year, 1.0,
                               1e-12) &&
                          near_abs(result->year_days,
                                   365.2422, 1e-12),
                      "primary direction options echo mismatch");
                check(result->directions.size() == 40,
                      "primary direction count mismatch");
                if (result->directions.size() == 40) {
                    for (std::size_t body_index = 0;
                         body_index <
                         qizheng::western::kBodyCount;
                         ++body_index) {
                        for (std::size_t target_index = 0;
                             target_index < kTargets.size();
                             ++target_index) {
                            const auto& direction =
                                result->directions
                                    [body_index *
                                         kTargets.size() +
                                     target_index];
                            check(direction.body ==
                                      qizheng::western::
                                          kBodyOrder[body_index] &&
                                      direction.target ==
                                          kTargets[target_index],
                                  "primary direction order mismatch");
                            check(direction.direct_arc_deg >= 0.0 &&
                                      direction.direct_arc_deg <
                                          360.0 &&
                                      direction.converse_arc_deg >=
                                          0.0 &&
                                      direction.converse_arc_deg <
                                          360.0,
                                  "primary direction arc range "
                                  "mismatch");
                            if (direction.direct_arc_deg == 0.0) {
                                check(direction.converse_arc_deg ==
                                          0.0,
                                      "primary direction exact "
                                      "converse mismatch");
                            } else {
                                check(near_abs(
                                          direction
                                                  .converse_arc_deg,
                                          360.0 -
                                              direction
                                                  .direct_arc_deg,
                                          1e-9),
                                      "primary direction arc sum "
                                      "mismatch");
                            }
                            check(near_abs(
                                      direction.direct_years,
                                      direction.direct_arc_deg,
                                      1e-9) &&
                                      near_abs(
                                          direction.converse_years,
                                          -direction
                                               .converse_arc_deg,
                                          1e-9),
                                  "primary direction years mismatch");
                            check(near_abs(
                                      direction.direct_jd_tdb,
                                      2451545.0 +
                                          direction.direct_years *
                                              365.2422,
                                      1e-6) &&
                                      near_abs(
                                          direction
                                              .converse_jd_tdb,
                                          2451545.0 +
                                              direction
                                                  .converse_years *
                                                  365.2422,
                                          1e-6),
                                  "primary direction date mismatch");
                        }
                    }
                    const auto check_zero_arc =
                        [&](std::size_t body_index,
                            std::size_t target_index,
                            const char* message) {
                            const auto& direction =
                                result->directions
                                    [body_index *
                                         kTargets.size() +
                                     target_index];
                            check(direction.direct_arc_deg == 0.0 &&
                                      direction.converse_arc_deg ==
                                          0.0 &&
                                      direction.direct_years == 0.0 &&
                                      direction.converse_years ==
                                          0.0 &&
                                      near_abs(
                                          direction.direct_jd_tdb,
                                          2451545.0, 0.0) &&
                                      near_abs(
                                          direction
                                              .converse_jd_tdb,
                                          2451545.0, 0.0),
                                  message);
                        };
                    check_zero_arc(
                        0, 0,
                        "primary direction Sun-MC should be exact");
                    check_zero_arc(
                        1, 1,
                        "primary direction Moon-IC should be exact");
                    check_zero_arc(
                        2, 2,
                        "primary direction Mercury-ASC should be "
                        "exact");
                    check_zero_arc(
                        3, 3,
                        "primary direction Venus-DSC should be "
                        "exact");
                    const auto& sun_ic =
                        result->directions[0 * 4 + 1];
                    check(near_abs(sun_ic.direct_arc_deg, 180.0,
                                   1e-9) &&
                              near_abs(sun_ic.converse_arc_deg,
                                       180.0, 1e-9) &&
                              near_abs(sun_ic.direct_years,
                                       180.0, 1e-9) &&
                              near_abs(sun_ic.converse_years,
                                       -180.0, 1e-9),
                          "primary direction Sun-IC arc mismatch");
                    check(near_abs(
                              sun_ic.direct_jd_tdb,
                              2451545.0 + 180.0 * 365.2422,
                              1e-6) &&
                              near_abs(
                                  sun_ic.converse_jd_tdb,
                                  2451545.0 -
                                      180.0 * 365.2422,
                                  1e-6),
                          "primary direction Sun-IC date mismatch");

                    const auto expected_arc_to_ascendant =
                        [&](std::size_t body_index) {
                            const double longitude =
                                longitudes[body_index];
                            const double latitude =
                                latitudes[body_index];
                            const double longitude_rad =
                                longitude *
                                std::numbers::pi / 180.0;
                            const double latitude_rad =
                                latitude *
                                std::numbers::pi / 180.0;
                            const double obliquity_rad =
                                kObliquity *
                                std::numbers::pi / 180.0;
                            const double cos_latitude =
                                std::cos(latitude_rad);
                            const double sin_latitude =
                                std::sin(latitude_rad);
                            const double x =
                                cos_latitude *
                                std::cos(longitude_rad);
                            const double y =
                                cos_latitude *
                                    std::sin(longitude_rad) *
                                    std::cos(obliquity_rad) -
                                sin_latitude *
                                    std::sin(obliquity_rad);
                            const double z =
                                cos_latitude *
                                    std::sin(longitude_rad) *
                                    std::sin(obliquity_rad) +
                                sin_latitude *
                                    std::cos(obliquity_rad);
                            const double right_ascension =
                                normalize_degrees(
                                    std::atan2(y, x) *
                                    180.0 /
                                    std::numbers::pi);
                            const double declination =
                                std::asin(std::clamp(
                                    z, -1.0, 1.0)) *
                                180.0 / std::numbers::pi;
                            const double argument =
                                std::tan(
                                    40.0 *
                                    std::numbers::pi / 180.0) *
                                std::tan(
                                    declination *
                                    std::numbers::pi / 180.0);
                            const double ascensional_difference =
                                std::asin(std::clamp(
                                    argument, -1.0, 1.0)) *
                                180.0 / std::numbers::pi;
                            const double oblique_ascension =
                                normalize_degrees(
                                    right_ascension -
                                    ascensional_difference);
                            double arc = normalize_degrees(
                                oblique_ascension - 220.0);
                            if (arc < 1e-9 ||
                                arc > 360.0 - 1e-9) {
                                arc = 0.0;
                            }
                            return arc;
                        };
                    check(near_angle(
                              result->directions[5 * 4 + 2]
                                  .direct_arc_deg,
                              expected_arc_to_ascendant(5),
                              1e-9),
                          "primary direction Jupiter-ASC latitude "
                          "mismatch");
                    check(near_angle(
                              result->directions[4 * 4 + 2]
                                  .direct_arc_deg,
                              expected_arc_to_ascendant(4),
                              1e-9),
                          "primary direction Mars-ASC southern "
                          "declination mismatch");
                }
            }

            const PrimaryDirectionOptions naibod_options{
                0.9856, 365.25};
            const auto naibod_result =
                qizheng::western::primary_directions(
                    chart, naibod_options);
            if (!naibod_result) {
                std::fprintf(stderr,
                             "primary directions naibod: %s\n",
                             naibod_result.error().c_str());
                ++failures;
            } else {
                check(near_abs(
                          naibod_result->arc_deg_per_year,
                          0.9856, 1e-12) &&
                          near_abs(naibod_result->year_days,
                                   365.25, 1e-12) &&
                          naibod_result->directions.size() == 40,
                      "primary direction naibod options mismatch");
                if (naibod_result->directions.size() == 40) {
                    const auto& sun_ic =
                        naibod_result->directions[0 * 4 + 1];
                    check(near_abs(sun_ic.direct_arc_deg, 180.0,
                                   1e-9) &&
                              near_abs(
                                  sun_ic.direct_years,
                                  180.0 / 0.9856, 1e-9) &&
                              near_abs(
                                  sun_ic.converse_years,
                                  -180.0 / 0.9856, 1e-9) &&
                              near_abs(
                                  sun_ic.direct_jd_tdb,
                                  2451545.0 +
                                      sun_ic.direct_years *
                                          365.25,
                                  1e-6),
                          "primary direction naibod mapping mismatch");
                }
            }

            auto ignored_inputs = chart;
            ignored_inputs.angles.ascendant_deg = std::nan("");
            ignored_inputs.angles.midheaven_deg = std::nan("");
            ignored_inputs.orientation.gmst_deg = std::nan("");
            for (double& cusp :
                 ignored_inputs.houses.cusp_longitudes_deg) {
                cusp = std::nan("");
            }
            for (auto& position : ignored_inputs.bodies) {
                position.longitude_speed_deg_per_day =
                    std::nan("");
                position.house = 0;
            }
            const auto ignored_result =
                qizheng::western::primary_directions(
                    ignored_inputs, options);
            check(ignored_result &&
                      ignored_result->directions.size() == 40,
                  "primary directions should ignore angles, houses, "
                  "GMST and speeds");

            PrimaryDirectionOptions bad_options = options;
            bad_options.arc_deg_per_year = 0.0;
            failures += expect_error(
                "primary direction zero rate",
                qizheng::western::primary_directions(
                    chart, bad_options));
            bad_options.arc_deg_per_year = -1.0;
            failures += expect_error(
                "primary direction negative rate",
                qizheng::western::primary_directions(
                    chart, bad_options));
            bad_options.arc_deg_per_year = std::nan("");
            failures += expect_error(
                "primary direction non-finite rate",
                qizheng::western::primary_directions(
                    chart, bad_options));
            bad_options = options;
            bad_options.year_days = 0.0;
            failures += expect_error(
                "primary direction zero year days",
                qizheng::western::primary_directions(
                    chart, bad_options));
            bad_options.year_days = -1.0;
            failures += expect_error(
                "primary direction negative year days",
                qizheng::western::primary_directions(
                    chart, bad_options));
            bad_options.year_days = std::nan("");
            failures += expect_error(
                "primary direction non-finite year days",
                qizheng::western::primary_directions(
                    chart, bad_options));

            auto missing_body = chart;
            missing_body.bodies[4].body = Body::Sun;
            failures += expect_error(
                "primary direction missing body",
                qizheng::western::primary_directions(
                    missing_body, options));
            auto non_finite_longitude = chart;
            non_finite_longitude.bodies[4].ecliptic
                .longitude_deg = std::nan("");
            failures += expect_error(
                "primary direction non-finite longitude",
                qizheng::western::primary_directions(
                    non_finite_longitude, options));
            auto non_finite_latitude = chart;
            non_finite_latitude.bodies[5].ecliptic.latitude_deg =
                std::nan("");
            failures += expect_error(
                "primary direction non-finite ecliptic latitude",
                qizheng::western::primary_directions(
                    non_finite_latitude, options));
            auto out_of_range_latitude = chart;
            out_of_range_latitude.bodies[6].ecliptic
                .latitude_deg = 91.0;
            failures += expect_error(
                "primary direction ecliptic latitude out of range",
                qizheng::western::primary_directions(
                    out_of_range_latitude, options));
            auto non_finite_gast = chart;
            non_finite_gast.orientation.gast_deg = std::nan("");
            failures += expect_error(
                "primary direction non-finite GAST",
                qizheng::western::primary_directions(
                    non_finite_gast, options));
            auto bad_obliquity = chart;
            bad_obliquity.orientation.true_obliquity_deg = 90.0;
            failures += expect_error(
                "primary direction bad obliquity",
                qizheng::western::primary_directions(
                    bad_obliquity, options));
            auto bad_location = chart;
            bad_location.request.location.latitude_deg = 90.0;
            failures += expect_error(
                "primary direction invalid location latitude",
                qizheng::western::primary_directions(
                    bad_location, options));
            bad_location = chart;
            bad_location.request.location.longitude_deg =
                std::nan("");
            failures += expect_error(
                "primary direction invalid location longitude",
                qizheng::western::primary_directions(
                    bad_location, options));
            auto non_finite_birth = chart;
            non_finite_birth.request.jd_tdb = std::nan("");
            failures += expect_error(
                "primary direction non-finite birth TDB",
                qizheng::western::primary_directions(
                    non_finite_birth, options));
            auto high_latitude = chart;
            high_latitude.request.location.latitude_deg = 80.0;
            failures += expect_error(
                "primary direction circumpolar latitude",
                qizheng::western::primary_directions(
                    high_latitude, options));
            auto pole_body = chart;
            pole_body.bodies[4].ecliptic.longitude_deg = 90.0;
            pole_body.bodies[4].ecliptic.latitude_deg =
                90.0 - kObliquity;
            failures += expect_error(
                "primary direction celestial pole body",
                qizheng::western::primary_directions(
                    pole_body, options));
        }
    }

    {
        using qizheng::GeoLocation;
        using qizheng::western::Angles;
        using qizheng::western::AuxiliaryPointKind;
        using qizheng::western::HouseCusps;
        constexpr double kPi = std::numbers::pi;
        constexpr double kObliquity = 23.4392911;
        constexpr double kLatitude = 40.0;
        HouseCusps houses;
        for (std::size_t index = 0;
             index < qizheng::western::kHouseCount; ++index) {
            houses.cusp_longitudes_deg[index] =
                30.0 * static_cast<double>(index);
        }
        const qizheng::western::ChartRequest request{
            2451545.0, 2451545.0, 2451545.0,
            GeoLocation{kLatitude, 0.0}};
        qizheng::western::Chart chart{
            request,
            qizheng::EarthOrientation{0.0, 0.0, kObliquity},
            Angles{},
            houses,
            {},
            {}};
        const auto check =
            [&failures](bool condition,
                        const char* message) {
                if (!condition) {
                    std::fprintf(stderr, "%s\n", message);
                    ++failures;
                }
            };
        const auto result =
            qizheng::western::auxiliary_points(chart);
        if (!result) {
            std::fprintf(stderr,
                         "auxiliary points: %s\n",
                         result.error().c_str());
            ++failures;
        } else {
            const double phi = kLatitude * kPi / 180.0;
            const double eps = kObliquity * kPi / 180.0;
            const double expected_vertex =
                normalize_degrees(
                    std::atan2(-1.0,
                               -std::sin(eps) /
                                   std::tan(phi)) *
                    180.0 / kPi);
            const std::array<double, 4> expected_longitudes = {
                expected_vertex,
                normalize_degrees(expected_vertex + 180.0),
                90.0,
                270.0};
            constexpr std::array<AuxiliaryPointKind, 4>
                kKinds = {
                    AuxiliaryPointKind::Vertex,
                    AuxiliaryPointKind::AntiVertex,
                    AuxiliaryPointKind::EastPoint,
                    AuxiliaryPointKind::WestPoint};
            constexpr std::array<std::uint8_t, 4>
                kHouses = {9, 3, 4, 10};
            constexpr std::array<qizheng::western::ZodiacSign,
                                 4>
                kSigns = {
                    qizheng::western::ZodiacSign::Sagittarius,
                    qizheng::western::ZodiacSign::Gemini,
                    qizheng::western::ZodiacSign::Cancer,
                    qizheng::western::ZodiacSign::Capricorn};
            check(near_abs(result->local_sidereal_deg, 0.0,
                           1e-12) &&
                      near_abs(result->true_obliquity_deg,
                               kObliquity, 1e-12) &&
                      near_abs(result->latitude_deg,
                               kLatitude, 1e-12),
                  "auxiliary points echo mismatch");
            for (std::size_t index = 0; index < 4; ++index) {
                const auto& position =
                    result->positions[index];
                check(position.kind == kKinds[index],
                      "auxiliary point kind mismatch");
                check(near_angle(position.longitude_deg,
                                 expected_longitudes[index],
                                 1e-9),
                      "auxiliary point longitude mismatch");
                check(position.house == kHouses[index],
                      "auxiliary point house mismatch");
                check(position.zodiac.sign == kSigns[index],
                      "auxiliary point sign mismatch");
                check(near_abs(
                          position.zodiac.degree_in_sign,
                          normalize_degrees(
                              expected_longitudes[index]) -
                              static_cast<double>(
                                  static_cast<std::size_t>(
                                      kSigns[index])) *
                                  30.0,
                          1e-9),
                      "auxiliary point zodiac degree mismatch");
            }
            check(qizheng::western::auxiliary_point_name(
                      AuxiliaryPointKind::Vertex) ==
                          "宿命点" &&
                      qizheng::western::auxiliary_point_name(
                          AuxiliaryPointKind::AntiVertex) ==
                          "反宿命点" &&
                      qizheng::western::auxiliary_point_name(
                          AuxiliaryPointKind::EastPoint) ==
                          "东升点" &&
                      qizheng::western::auxiliary_point_name(
                          AuxiliaryPointKind::WestPoint) ==
                          "西降点" &&
                      qizheng::western::auxiliary_point_name(
                          static_cast<AuxiliaryPointKind>(4))
                          .empty(),
                  "auxiliary point name mismatch");
        }

        auto equator = chart;
        equator.request.location = GeoLocation{0.0, 0.0};
        equator.orientation.gast_deg = 90.0;
        const auto equator_result =
            qizheng::western::auxiliary_points(equator);
        if (!equator_result) {
            std::fprintf(stderr,
                         "auxiliary equator: %s\n",
                         equator_result.error().c_str());
            ++failures;
        } else {
            check(near_abs(equator_result->local_sidereal_deg,
                           90.0, 1e-12),
                  "auxiliary equator LST mismatch");
            check(near_angle(
                      equator_result->positions[0]
                          .longitude_deg,
                      0.0, 1e-9) &&
                      near_angle(
                          equator_result->positions[1]
                              .longitude_deg,
                          180.0, 1e-9) &&
                      near_angle(
                          equator_result->positions[2]
                              .longitude_deg,
                          180.0, 1e-9) &&
                      near_angle(
                          equator_result->positions[3]
                              .longitude_deg,
                          0.0, 1e-9),
                  "auxiliary equator point mismatch");
        }

        auto degenerate_zenith = equator;
        degenerate_zenith.orientation.gast_deg = 0.0;
        failures += expect_error(
            "auxiliary vertex at zenith",
            qizheng::western::auxiliary_points(
                degenerate_zenith));
        auto degenerate_nadir = equator;
        degenerate_nadir.orientation.gast_deg = 180.0;
        failures += expect_error(
            "auxiliary vertex at nadir",
            qizheng::western::auxiliary_points(
                degenerate_nadir));

        auto ignored = chart;
        ignored.angles = Angles{123.0, 45.0};
        ignored.orientation.gmst_deg = 200.0;
        ignored.bodies[0].ecliptic.longitude_deg = 45.0;
        ignored.bodies[0].longitude_speed_deg_per_day = 1.5;
        const auto ignored_result =
            qizheng::western::auxiliary_points(ignored);
        if (!ignored_result || !result) {
            failures += expect_error(
                "auxiliary ignored fields",
                qizheng::western::auxiliary_points(ignored));
        } else {
            check(near_angle(
                      ignored_result->positions[0]
                          .longitude_deg,
                      result->positions[0].longitude_deg,
                      1e-12) &&
                      near_angle(
                          ignored_result->positions[2]
                              .longitude_deg,
                          result->positions[2].longitude_deg,
                          1e-12),
                  "auxiliary points should ignore GMST/angles");
        }

        auto non_finite_gast = chart;
        non_finite_gast.orientation.gast_deg =
            std::nan("");
        failures += expect_error(
            "auxiliary non-finite gast",
            qizheng::western::auxiliary_points(
                non_finite_gast));
        auto bad_obliquity = chart;
        bad_obliquity.orientation.true_obliquity_deg = 90.0;
        failures += expect_error(
            "auxiliary bad obliquity",
            qizheng::western::auxiliary_points(
                bad_obliquity));
        auto non_finite_latitude = chart;
        non_finite_latitude.request.location.latitude_deg =
            std::nan("");
        failures += expect_error(
            "auxiliary non-finite latitude",
            qizheng::western::auxiliary_points(
                non_finite_latitude));
        auto pole = chart;
        pole.request.location.latitude_deg = 90.0;
        failures += expect_error(
            "auxiliary pole latitude",
            qizheng::western::auxiliary_points(pole));
        auto non_finite_longitude = chart;
        non_finite_longitude.request.location
            .longitude_deg = std::nan("");
        failures += expect_error(
            "auxiliary non-finite longitude",
            qizheng::western::auxiliary_points(
                non_finite_longitude));
        auto non_finite_cusp = chart;
        non_finite_cusp.houses.cusp_longitudes_deg[3] =
            std::nan("");
        failures += expect_error(
            "auxiliary non-finite cusp",
            qizheng::western::auxiliary_points(
                non_finite_cusp));
        auto empty_houses = chart;
        empty_houses.houses = HouseCusps{};
        failures += expect_error(
            "auxiliary houses not covering",
            qizheng::western::auxiliary_points(
                empty_houses));
    }

    {
        using qizheng::AyanamsaKind;
        using qizheng::AyanamsaSystem;
        constexpr double kJ2000 = 2451545.0;
        constexpr double kJdB1950 = 2433282.42345905;
        constexpr double kLahiriJ2000Deg =
            23.0 + 51.0 / 60.0 + 25.53 / 3600.0;
        constexpr double kFaganBradleyB1950Deg =
            24.0 + 2.0 / 60.0 + 31.36 / 3600.0;
        const auto check =
            [&failures](bool condition,
                        const char* message) {
                if (!condition) {
                    std::fprintf(stderr, "%s\n", message);
                    ++failures;
                }
            };
        const auto lahiri_mean = qizheng::ayanamsa_deg(
            kJ2000, AyanamsaSystem::Lahiri,
            AyanamsaKind::Mean);
        check(lahiri_mean &&
                  near_abs(*lahiri_mean, kLahiriJ2000Deg,
                           1e-12),
              "Lahiri J2000 mean ayanamsa anchor mismatch");
        const auto fagan_1950 = qizheng::ayanamsa_deg(
            kJdB1950, AyanamsaSystem::FaganBradley,
            AyanamsaKind::Mean);
        check(fagan_1950 &&
                  near_abs(*fagan_1950,
                           kFaganBradleyB1950Deg, 1e-12),
              "Fagan/Bradley B1950 mean anchor mismatch");
        const auto fagan_2000 = qizheng::ayanamsa_deg(
            kJ2000, AyanamsaSystem::FaganBradley,
            AyanamsaKind::Mean);
        check(fagan_2000 &&
                  near_abs(*fagan_2000, 24.7403, 0.001),
              "Fagan/Bradley J2000 value mismatch");
        if (lahiri_mean && fagan_2000) {
            check(near_abs(
                      normalize_degrees(
                          *fagan_2000 - *lahiri_mean),
                      0.8832, 0.001),
                  "Lahiri/Fagan Bradley J2000 difference mismatch");
        }
        const auto lahiri_1900 = qizheng::ayanamsa_deg(
            2415020.5, AyanamsaSystem::Lahiri,
            AyanamsaKind::Mean);
        if (lahiri_1900 && lahiri_mean) {
            check(near_abs(
                      normalize_degrees(
                          *lahiri_mean - *lahiri_1900),
                      1.3966, 0.002),
                  "Lahiri century precession mismatch");
        }

        constexpr double kNutationJd = 2461000.5;
        const auto orientation =
            qizheng::earth_orientation(kNutationJd,
                                       kNutationJd);
        const auto mean = qizheng::ayanamsa_deg(
            kNutationJd, AyanamsaSystem::Lahiri,
            AyanamsaKind::Mean);
        const auto true_value = qizheng::ayanamsa_deg(
            kNutationJd, AyanamsaSystem::Lahiri,
            AyanamsaKind::True);
        if (!orientation) {
            std::fprintf(stderr,
                         "ayanamsa orientation: %s\n",
                         orientation.error().c_str());
            ++failures;
        } else if (mean && true_value) {
            const double eps =
                orientation->true_obliquity_deg *
                std::numbers::pi / 180.0;
            const double equation_of_equinoxes_deg =
                std::remainder(
                    orientation->gast_deg -
                        orientation->gmst_deg,
                    360.0);
            const double expected_nutation_deg =
                equation_of_equinoxes_deg / std::cos(eps);
            const double actual_nutation_deg =
                std::remainder(
                    *true_value - *mean, 360.0);
            check(near_abs(actual_nutation_deg,
                           expected_nutation_deg, 1e-4),
                  "true ayanamsa nutation mismatch");
        } else {
            failures += expect_error(
                "ayanamsa true/mean",
                qizheng::ayanamsa_deg(
                    kNutationJd,
                    AyanamsaSystem::Lahiri,
                    AyanamsaKind::True));
        }

        const auto sidereal = qizheng::sidereal_longitude_deg(
            100.0, kJ2000, AyanamsaSystem::Lahiri,
            AyanamsaKind::Mean);
        check(sidereal &&
                  near_angle(*sidereal,
                             normalize_degrees(
                                 100.0 -
                                 kLahiriJ2000Deg),
                             1e-12),
              "sidereal longitude mismatch");
        const auto back = qizheng::tropical_longitude_deg(
            100.0 - kLahiriJ2000Deg, kJ2000,
            AyanamsaSystem::Lahiri, AyanamsaKind::Mean);
        check(back && near_angle(*back, 100.0, 1e-12),
              "tropical longitude round-trip mismatch");
        const auto wrapped =
            qizheng::sidereal_longitude_deg(
                0.5, kJ2000, AyanamsaSystem::Lahiri,
                AyanamsaKind::Mean);
        check(wrapped &&
                  near_angle(
                      *wrapped,
                      normalize_degrees(
                          0.5 - kLahiriJ2000Deg),
                      1e-12),
              "sidereal longitude wrap mismatch");
        const auto wrapped_back =
            qizheng::tropical_longitude_deg(
                0.5 - kLahiriJ2000Deg, kJ2000,
                AyanamsaSystem::Lahiri,
                AyanamsaKind::Mean);
        check(wrapped_back &&
                  near_angle(*wrapped_back, 0.5, 1e-12),
              "tropical longitude wrap round-trip mismatch");
        const auto true_sidereal =
            qizheng::sidereal_longitude_deg(
                359.75, kNutationJd,
                AyanamsaSystem::FaganBradley,
                AyanamsaKind::True);
        const auto fagan_true = qizheng::ayanamsa_deg(
            kNutationJd, AyanamsaSystem::FaganBradley,
            AyanamsaKind::True);
        if (true_sidereal && fagan_true) {
            check(near_angle(
                      *true_sidereal,
                      normalize_degrees(
                          359.75 - *fagan_true),
                      1e-12),
                  "true sidereal longitude mismatch");
        }

        check(qizheng::ayanamsa_system_name(
                  AyanamsaSystem::FaganBradley) ==
                      "Fagan/Bradley" &&
                  qizheng::ayanamsa_system_name(
                      AyanamsaSystem::Lahiri) == "Lahiri" &&
                  qizheng::ayanamsa_system_name(
                      static_cast<AyanamsaSystem>(2))
                      .empty() &&
                  qizheng::ayanamsa_kind_name(
                      AyanamsaKind::Mean) == "平" &&
                  qizheng::ayanamsa_kind_name(
                      AyanamsaKind::True) == "真" &&
                  qizheng::ayanamsa_kind_name(
                      static_cast<AyanamsaKind>(2))
                      .empty(),
              "ayanamsa name mismatch");

        failures += expect_error(
            "ayanamsa non-finite TT",
            qizheng::ayanamsa_deg(
                std::nan(""), AyanamsaSystem::Lahiri,
                AyanamsaKind::Mean));
        failures += expect_error(
            "ayanamsa invalid system",
            qizheng::ayanamsa_deg(
                kJ2000,
                static_cast<AyanamsaSystem>(2),
                AyanamsaKind::Mean));
        failures += expect_error(
            "ayanamsa invalid kind",
            qizheng::ayanamsa_deg(
                kJ2000, AyanamsaSystem::Lahiri,
                static_cast<AyanamsaKind>(2)));
        failures += expect_error(
            "sidereal longitude non-finite input",
            qizheng::sidereal_longitude_deg(
                std::nan(""), kJ2000,
                AyanamsaSystem::Lahiri,
                AyanamsaKind::Mean));
        failures += expect_error(
            "tropical longitude non-finite input",
            qizheng::tropical_longitude_deg(
                std::nan(""), kJ2000,
                AyanamsaSystem::Lahiri,
                AyanamsaKind::Mean));
        failures += expect_error(
            "sidereal longitude non-finite TT",
            qizheng::sidereal_longitude_deg(
                100.0, std::nan(""),
                AyanamsaSystem::Lahiri,
                AyanamsaKind::Mean));
        failures += expect_error(
            "tropical longitude invalid system",
            qizheng::tropical_longitude_deg(
                100.0, kJ2000,
                static_cast<AyanamsaSystem>(2),
                AyanamsaKind::Mean));
        {
            using qizheng::Body;
            using qizheng::GeoLocation;
            using qizheng::western::Angles;
            using qizheng::western::Aspect;
            using qizheng::western::AspectKind;
            using qizheng::western::Chart;
            using qizheng::western::ChartRequest;
            using qizheng::western::HouseCusps;
            using qizheng::western::ZodiacPosition;
            using qizheng::western::ZodiacSign;
            constexpr double kSiderealJd = kJ2000;
            const ChartRequest request{
                kSiderealJd, kSiderealJd, kSiderealJd,
                GeoLocation{0.0, 0.0}};
            HouseCusps houses{};
            for (std::size_t index = 0;
                 index < 12; ++index) {
                houses.cusp_longitudes_deg[index] =
                    30.0 *
                        static_cast<double>(index) +
                    0.5;
            }
            Chart source{
                request,
                qizheng::EarthOrientation{},
                Angles{10.0, 20.0},
                houses,
                {},
                {}};
            for (std::size_t index = 0;
                 index < qizheng::western::kBodyCount;
                 ++index) {
                auto& body = source.bodies[index];
                body.body =
                    qizheng::western::kBodyOrder[index];
                body.ecliptic.longitude_deg =
                    25.0 +
                    31.0 * static_cast<double>(index);
                body.ecliptic.latitude_deg = 1.5;
                body.longitude_speed_deg_per_day =
                    index == 0
                        ? 0.00001
                        : 1.0 +
                              0.25 *
                                  static_cast<double>(
                                      index);
                body.retrograde = false;
                body.zodiac = ZodiacPosition{
                    ZodiacSign::Aries, 0.0};
                body.house =
                    static_cast<std::uint8_t>(
                        index + 1);
            }
            source.aspects.push_back(Aspect{
                Body::Sun, Body::Moon,
                AspectKind::Square, 90.0, 88.0,
                2.0});
            const Chart original = source;
            const auto sidereal_result =
                qizheng::western::sidereal_chart(
                    source, AyanamsaSystem::Lahiri,
                    AyanamsaKind::Mean);
            if (!sidereal_result) {
                std::fprintf(
                    stderr, "sidereal chart: %s\n",
                    sidereal_result.error().c_str());
                ++failures;
            } else {
                const double ayanamsa =
                    kLahiriJ2000Deg;
                const auto before =
                    qizheng::ayanamsa_deg(
                        kSiderealJd - 0.5,
                        AyanamsaSystem::Lahiri,
                        AyanamsaKind::Mean);
                const auto after =
                    qizheng::ayanamsa_deg(
                        kSiderealJd + 0.5,
                        AyanamsaSystem::Lahiri,
                        AyanamsaKind::Mean);
                if (!before || !after) {
                    ++failures;
                } else {
                    const double speed =
                        std::remainder(
                            *after - *before, 360.0);
                    check(
                        sidereal_result->system ==
                                AyanamsaSystem::Lahiri &&
                            sidereal_result->kind ==
                                AyanamsaKind::Mean &&
                            near_abs(
                                sidereal_result
                                    ->ayanamsa_deg,
                                ayanamsa, 1e-12) &&
                            near_abs(
                                sidereal_result
                                    ->ayanamsa_speed_deg_per_day,
                                speed, 1e-12) &&
                            sidereal_result->chart
                                    .request.jd_tt ==
                                kSiderealJd,
                        "sidereal chart header mismatch");
                    check(
                        sidereal_result->chart.request
                                .options.sidereal.enabled &&
                            sidereal_result->chart.request
                                    .options.sidereal.system ==
                                AyanamsaSystem::Lahiri &&
                            sidereal_result->chart.request
                                    .options.sidereal.kind ==
                                AyanamsaKind::Mean &&
                            !source.request.options
                                 .sidereal.enabled,
                        "sidereal chart marker mismatch");
                    check(
                        !qizheng::western::sidereal_chart(
                             sidereal_result->chart,
                             AyanamsaSystem::Lahiri,
                             AyanamsaKind::Mean)
                             .has_value(),
                        "sidereal chart double conversion accepted");
                    qizheng::western::ChartOptions
                        default_options;
                    check(
                        !default_options.sidereal.enabled,
                        "sidereal ChartOptions default not tropical");
                    for (std::size_t index = 0;
                         index <
                         qizheng::western::kBodyCount;
                         ++index) {
                        const auto& body =
                            source.bodies[index];
                        const auto& converted =
                            sidereal_result->chart
                                .bodies[index];
                        const double expected =
                            normalize_degrees(
                                body.ecliptic
                                        .longitude_deg -
                                ayanamsa);
                        const auto zodiac =
                            qizheng::western::
                                zodiac_position(
                                    expected);
                        check(
                            near_abs(
                                converted.ecliptic
                                    .longitude_deg,
                                expected, 1e-12) &&
                                zodiac &&
                                converted.zodiac.sign ==
                                    zodiac->sign &&
                                near_abs(
                                    converted.zodiac
                                        .degree_in_sign,
                                    zodiac
                                        ->degree_in_sign,
                                    1e-12),
                            "sidereal chart body position mismatch");
                        check(
                            near_abs(
                                converted.ecliptic
                                    .latitude_deg,
                                body.ecliptic
                                    .latitude_deg,
                                1e-12) &&
                                converted.house ==
                                    body.house &&
                                near_abs(
                                    converted
                                        .longitude_speed_deg_per_day,
                                    body
                                            .longitude_speed_deg_per_day -
                                        speed,
                                    1e-12) &&
                                converted.retrograde ==
                                    (converted
                                         .longitude_speed_deg_per_day <
                                     0.0),
                            "sidereal chart body fields mismatch");
                    }
                    check(
                        near_abs(
                            sidereal_result->chart
                                .angles.ascendant_deg,
                            normalize_degrees(
                                10.0 - ayanamsa),
                            1e-12) &&
                            near_abs(
                                sidereal_result->chart
                                    .angles.midheaven_deg,
                                normalize_degrees(
                                    20.0 - ayanamsa),
                                1e-12),
                        "sidereal chart angles mismatch");
                    for (std::size_t index = 0;
                         index < 12; ++index) {
                        check(
                            near_abs(
                                sidereal_result->chart
                                    .houses
                                    .cusp_longitudes_deg
                                        [index],
                                normalize_degrees(
                                    30.0 *
                                            static_cast<double>(
                                                index) +
                                        0.5 - ayanamsa),
                                1e-12),
                            "sidereal chart cusp mismatch");
                    }
                    check(
                        sidereal_result->chart.aspects
                                    .size() == 1 &&
                            sidereal_result->chart
                                    .aspects.front()
                                    .exact_angle_deg ==
                                90.0 &&
                            sidereal_result->chart
                                    .aspects.front()
                                    .separation_deg ==
                                88.0 &&
                            sidereal_result->chart
                                    .aspects.front()
                                    .orb_deg == 2.0,
                        "sidereal chart aspects changed");
                }
            }
            check(
                source.bodies[0].ecliptic
                        .longitude_deg ==
                    original.bodies[0].ecliptic
                        .longitude_deg &&
                    source.bodies[0].zodiac.sign ==
                        original.bodies[0].zodiac.sign &&
                    source.aspects.size() ==
                        original.aspects.size(),
                "sidereal chart mutated source");
            check(
                sidereal_result &&
                    sidereal_result->chart.bodies[0]
                        .retrograde &&
                    !sidereal_result->chart.bodies[1]
                         .retrograde,
                "sidereal chart retrograde recomputation mismatch");
            Chart true_chart = source;
            true_chart.request.jd_tdb =
                kNutationJd;
            true_chart.request.jd_ut1 =
                kNutationJd;
            true_chart.request.jd_tt =
                kNutationJd;
            const auto true_result =
                qizheng::western::sidereal_chart(
                    true_chart,
                    AyanamsaSystem::FaganBradley,
                    AyanamsaKind::True);
            const auto true_ayanamsa =
                qizheng::ayanamsa_deg(
                    kNutationJd,
                    AyanamsaSystem::FaganBradley,
                    AyanamsaKind::True);
            check(
                true_result && true_ayanamsa &&
                    true_result->kind ==
                        AyanamsaKind::True &&
                    near_abs(
                        true_result->ayanamsa_deg,
                        *true_ayanamsa, 1e-12) &&
                    near_abs(
                        true_result->chart.bodies[2]
                            .ecliptic.longitude_deg,
                        normalize_degrees(
                            source.bodies[2].ecliptic
                                    .longitude_deg -
                                *true_ayanamsa),
                        1e-12),
                "sidereal chart true conversion mismatch");
            auto bad_tt = source;
            bad_tt.request.jd_tt = std::nan("");
            failures += expect_error(
                "sidereal chart non-finite TT",
                qizheng::western::sidereal_chart(
                    bad_tt, AyanamsaSystem::Lahiri,
                    AyanamsaKind::Mean));
            auto bad_body = source;
            bad_body.bodies[1].ecliptic
                .longitude_deg = std::nan("");
            failures += expect_error(
                "sidereal chart non-finite body",
                qizheng::western::sidereal_chart(
                    bad_body,
                    AyanamsaSystem::Lahiri,
                    AyanamsaKind::Mean));
            auto bad_speed = source;
            bad_speed.bodies[2]
                .longitude_speed_deg_per_day =
                std::nan("");
            failures += expect_error(
                "sidereal chart non-finite speed",
                qizheng::western::sidereal_chart(
                    bad_speed,
                    AyanamsaSystem::Lahiri,
                    AyanamsaKind::Mean));
            auto bad_angle = source;
            bad_angle.angles.midheaven_deg =
                std::nan("");
            failures += expect_error(
                "sidereal chart non-finite angle",
                qizheng::western::sidereal_chart(
                    bad_angle,
                    AyanamsaSystem::Lahiri,
                    AyanamsaKind::Mean));
            auto bad_cusp = source;
            bad_cusp.houses.cusp_longitudes_deg[3] =
                std::nan("");
            failures += expect_error(
                "sidereal chart non-finite cusp",
                qizheng::western::sidereal_chart(
                    bad_cusp,
                    AyanamsaSystem::Lahiri,
                    AyanamsaKind::Mean));
            failures += expect_error(
                "sidereal chart invalid system",
                qizheng::western::sidereal_chart(
                    source,
                    static_cast<AyanamsaSystem>(2),
                    AyanamsaKind::Mean));
            failures += expect_error(
                "sidereal chart invalid kind",
                qizheng::western::sidereal_chart(
                    source,
                    AyanamsaSystem::Lahiri,
                    static_cast<AyanamsaKind>(2)));
        }
    }

    {
        using qizheng::Body;
        using qizheng::GeoLocation;
        using qizheng::western::Angles;
        using qizheng::western::SolarProximityKind;
        using qizheng::western::SolarProximityOptions;
        constexpr double kCazimi = 17.0 / 60.0;
        constexpr double kCombust = 8.5;
        constexpr double kBeams = 17.0;
        const auto check =
            [&failures](bool condition,
                        const char* message) {
                if (!condition) {
                    std::fprintf(stderr, "%s\n", message);
                    ++failures;
                }
            };
        struct Boundary {
            double body_longitude;
            double sun_longitude;
            SolarProximityKind kind;
            double separation;
        };
        constexpr std::array<Boundary, 9> kBoundaries = {{
            {0.0, 0.0, SolarProximityKind::Cazimi, 0.0},
            {kCazimi, 0.0,
             SolarProximityKind::Cazimi, kCazimi},
            {kCazimi + 1e-6, 0.0,
             SolarProximityKind::Combust, kCazimi + 1e-6},
            {kCombust, 0.0,
             SolarProximityKind::Combust, kCombust},
            {kCombust + 1e-6, 0.0,
             SolarProximityKind::UnderBeams,
             kCombust + 1e-6},
            {kBeams, 0.0,
             SolarProximityKind::UnderBeams, kBeams},
            {kBeams + 1e-6, 0.0,
             SolarProximityKind::Free, kBeams + 1e-6},
            {180.0, 0.0, SolarProximityKind::Free,
             180.0},
            {359.0, 1.0,
             SolarProximityKind::Combust, 2.0},
        }};
        for (const auto& boundary : kBoundaries) {
            const auto result =
                qizheng::western::solar_proximity_at(
                    Body::Moon,
                    boundary.body_longitude,
                    boundary.sun_longitude);
            check(result &&
                      result->kind == boundary.kind &&
                      near_abs(result->separation_deg,
                               boundary.separation,
                               1e-9) &&
                      near_angle(
                          result->longitude_deg,
                          normalize_degrees(
                              boundary.body_longitude),
                          1e-12),
                  "solar proximity boundary mismatch");
        }
        const auto wrapped =
            qizheng::western::solar_proximity_at(
                Body::Venus, -10.0, 0.0);
        check(wrapped &&
                  wrapped->kind ==
                      SolarProximityKind::UnderBeams &&
                  near_angle(wrapped->longitude_deg,
                             350.0, 1e-12) &&
                  near_abs(wrapped->separation_deg, 10.0,
                           1e-12),
              "solar proximity negative longitude mismatch");

        const qizheng::western::ChartRequest request{
            2451545.0, 2451545.0, 2451545.0,
            GeoLocation{0.0, 0.0}};
        qizheng::western::Chart chart{
            request,
            qizheng::EarthOrientation{0.0, 0.0,
                                      23.4392911},
            Angles{},
            qizheng::western::HouseCusps{},
            {},
            {}};
        constexpr std::array<double,
                             qizheng::western::kBodyCount>
            kLongitudes = {
                0.0, 0.1, 5.0, 10.0, 25.0,
                350.0, 270.0, 180.0, 190.0, 17.0};
        for (std::size_t index = 0;
             index < qizheng::western::kBodyCount;
             ++index) {
            chart.bodies[index].body =
                qizheng::western::kBodyOrder[index];
            chart.bodies[index].ecliptic.longitude_deg =
                kLongitudes[index];
        }
        const auto result =
            qizheng::western::solar_proximities(chart);
        if (!result) {
            std::fprintf(stderr,
                         "solar proximities: %s\n",
                         result.error().c_str());
            ++failures;
        } else {
            check(near_angle(result->sun_longitude_deg,
                             0.0, 1e-12) &&
                      near_abs(
                          result->options.cazimi_orb_deg,
                          kCazimi, 0.0) &&
                      near_abs(
                          result->options.combust_orb_deg,
                          kCombust, 0.0) &&
                      near_abs(
                          result->options.beams_orb_deg,
                          kBeams, 0.0),
                  "solar proximities echo mismatch");
            constexpr std::array<SolarProximityKind, 9>
                kKinds = {
                    SolarProximityKind::Cazimi,
                    SolarProximityKind::Combust,
                    SolarProximityKind::UnderBeams,
                    SolarProximityKind::Free,
                    SolarProximityKind::UnderBeams,
                    SolarProximityKind::Free,
                    SolarProximityKind::Free,
                    SolarProximityKind::Free,
                    SolarProximityKind::UnderBeams};
            constexpr std::array<Body, 9> kOrder = {
                Body::Moon,     Body::Mercury, Body::Venus,
                Body::Mars,     Body::Jupiter, Body::Saturn,
                Body::Uranus,   Body::Neptune, Body::Pluto};
            for (std::size_t index = 0; index < 9;
                 ++index) {
                check(result->bodies[index].body ==
                          kOrder[index] &&
                          result->bodies[index].kind ==
                              kKinds[index] &&
                          near_angle(
                              result->bodies[index]
                                  .longitude_deg,
                              normalize_degrees(
                                  kLongitudes[index + 1]),
                              1e-12),
                      "solar proximities body mismatch");
            }
        }

        auto ignored = chart;
        ignored.angles = Angles{123.0, 45.0};
        ignored.houses.cusp_longitudes_deg[0] = 10.0;
        ignored.orientation.gast_deg = 200.0;
        ignored.bodies[0].ecliptic.latitude_deg =
            std::nan("");
        ignored.bodies[1]
            .longitude_speed_deg_per_day = 1.5;
        const auto ignored_result =
            qizheng::western::solar_proximities(ignored);
        check(ignored_result && result &&
                  ignored_result->bodies[0].kind ==
                      result->bodies[0].kind &&
                  near_angle(
                      ignored_result->bodies[0]
                          .longitude_deg,
                      result->bodies[0].longitude_deg,
                      1e-12),
              "solar proximities should ignore latitude/"
              "speed/angles/houses/GMST");

        const SolarProximityOptions custom{
            0.5, 3.0, 10.0};
        const auto custom_cazimi =
            qizheng::western::solar_proximity_at(
                Body::Moon, 0.5, 0.0, custom);
        const auto custom_combust =
            qizheng::western::solar_proximity_at(
                Body::Moon, 3.0, 0.0, custom);
        const auto custom_beams =
            qizheng::western::solar_proximity_at(
                Body::Moon, 10.0, 0.0, custom);
        const auto custom_free =
            qizheng::western::solar_proximity_at(
                Body::Moon, 10.1, 0.0, custom);
        check(custom_cazimi &&
                  custom_cazimi->kind ==
                      SolarProximityKind::Cazimi &&
                  custom_combust &&
                  custom_combust->kind ==
                      SolarProximityKind::Combust &&
                  custom_beams &&
                  custom_beams->kind ==
                      SolarProximityKind::UnderBeams &&
                  custom_free &&
                  custom_free->kind ==
                      SolarProximityKind::Free,
              "solar proximity custom options mismatch");

        check(qizheng::western::solar_proximity_kind_name(
                  SolarProximityKind::Cazimi) == "日核" &&
                  qizheng::western::solar_proximity_kind_name(
                      SolarProximityKind::Combust) ==
                      "焦伤" &&
                  qizheng::western::solar_proximity_kind_name(
                      SolarProximityKind::UnderBeams) ==
                      "光束下" &&
                  qizheng::western::solar_proximity_kind_name(
                      SolarProximityKind::Free) == "无" &&
                  qizheng::western::solar_proximity_kind_name(
                      static_cast<SolarProximityKind>(4))
                      .empty(),
              "solar proximity name mismatch");

        failures += expect_error(
            "solar proximity Sun body",
            qizheng::western::solar_proximity_at(
                Body::Sun, 0.0, 0.0));
        failures += expect_error(
            "solar proximity Earth body",
            qizheng::western::solar_proximity_at(
                Body::Earth, 0.0, 0.0));
        failures += expect_error(
            "solar proximity unknown body",
            qizheng::western::solar_proximity_at(
                static_cast<Body>(99), 0.0, 0.0));
        failures += expect_error(
            "solar proximity non-finite body",
            qizheng::western::solar_proximity_at(
                Body::Moon, std::nan(""), 0.0));
        failures += expect_error(
            "solar proximity non-finite Sun",
            qizheng::western::solar_proximity_at(
                Body::Moon, 0.0, std::nan("")));
        failures += expect_error(
            "solar proximity negative cazimi",
            qizheng::western::solar_proximity_at(
                Body::Moon, 0.0, 0.0,
                SolarProximityOptions{-0.1, 8.5, 17.0}));
        failures += expect_error(
            "solar proximity combust below cazimi",
            qizheng::western::solar_proximity_at(
                Body::Moon, 0.0, 0.0,
                SolarProximityOptions{0.5, 0.4, 17.0}));
        failures += expect_error(
            "solar proximity beams below combust",
            qizheng::western::solar_proximity_at(
                Body::Moon, 0.0, 0.0,
                SolarProximityOptions{0.5, 8.0, 7.0}));
        failures += expect_error(
            "solar proximity beams 180",
            qizheng::western::solar_proximity_at(
                Body::Moon, 0.0, 0.0,
                SolarProximityOptions{0.5, 8.0, 180.0}));
        failures += expect_error(
            "solar proximity non-finite option",
            qizheng::western::solar_proximity_at(
                Body::Moon, 0.0, 0.0,
                SolarProximityOptions{
                    0.5, std::nan(""), 17.0}));

        auto missing_sun = chart;
        for (auto& body : missing_sun.bodies) {
            body.body = Body::Moon;
        }
        failures += expect_error(
            "solar proximities missing Sun",
            qizheng::western::solar_proximities(
                missing_sun));
        auto missing_mercury = chart;
        missing_mercury.bodies[2].body = Body::Moon;
        failures += expect_error(
            "solar proximities missing Mercury",
            qizheng::western::solar_proximities(
                missing_mercury));
        auto non_finite_moon = chart;
        non_finite_moon.bodies[1]
            .ecliptic.longitude_deg = std::nan("");
        failures += expect_error(
            "solar proximities non-finite Moon",
            qizheng::western::solar_proximities(
                non_finite_moon));
        auto non_finite_sun = chart;
        non_finite_sun.bodies[0]
            .ecliptic.longitude_deg = std::nan("");
        failures += expect_error(
            "solar proximities non-finite Sun",
            qizheng::western::solar_proximities(
                non_finite_sun));
        failures += expect_error(
            "solar proximities invalid options",
            qizheng::western::solar_proximities(
                chart,
                SolarProximityOptions{8.0, 7.0, 6.0}));
    }

    {
        using qizheng::Body;
        using qizheng::GeoLocation;
        using qizheng::western::Angles;
        using qizheng::western::AspectKind;
        using qizheng::western::Chart;
        using qizheng::western::ChartRequest;
        using qizheng::western::HouseCusps;
        using qizheng::western::VoidOfCourseOptions;
        using qizheng::western::VoidOfCourseModel;
        using qizheng::western::VoidOfCourseScope;
        const auto check =
            [&failures](bool condition,
                        const char* message) {
                if (!condition) {
                    std::fprintf(stderr, "%s\n", message);
                    ++failures;
                }
            };
        const auto make_chart =
            [](const std::array<double,
                                qizheng::western::kBodyCount>&
                   longitudes,
               const std::array<double,
                                qizheng::western::kBodyCount>&
                   speeds) {
                const ChartRequest request{
                    2451545.0, 2451545.0, 2451545.0,
                    GeoLocation{0.0, 0.0}};
                Chart chart{
                    request,
                    qizheng::EarthOrientation{
                        0.0, 0.0, 23.4392911},
                    Angles{},
                    HouseCusps{},
                    {},
                    {}};
                for (std::size_t index = 0;
                     index <
                     qizheng::western::kBodyCount;
                     ++index) {
                    chart.bodies[index].body =
                        qizheng::western::kBodyOrder[index];
                    chart.bodies[index]
                        .ecliptic.longitude_deg =
                        longitudes[index];
                    chart.bodies[index]
                        .longitude_speed_deg_per_day =
                        speeds[index];
                }
                return chart;
            };
        const std::array<double,
                         qizheng::western::kBodyCount>
            kVoidLongitudes = {
                40.0, 10.0, 92.0, 120.0, 150.0,
                220.0, 270.0, 92.0, 160.0, 240.0};
        const std::array<double,
                         qizheng::western::kBodyCount>
            kSpeeds = {
                1.0, 13.0, 1.0, 1.0, 1.0,
                1.0, 1.0, 0.01, 0.01, 0.01};
        const Chart void_chart =
            make_chart(kVoidLongitudes, kSpeeds);
        const auto void_traditional =
            qizheng::western::void_of_course_moon(
                void_chart);
        check(void_traditional &&
                  void_traditional->scope ==
                      VoidOfCourseScope::Traditional &&
                  void_traditional->void_of_course &&
                  !void_traditional->next_aspect &&
                  near_angle(
                      void_traditional->moon_longitude_deg,
                      10.0, 1e-12) &&
                  near_abs(
                      void_traditional
                          ->moon_speed_deg_per_day,
                      13.0, 1e-12) &&
                  near_abs(
                      void_traditional->sign_exit_days,
                      20.0 / 13.0, 1e-12),
              "void of course traditional mismatch");
        const auto void_modern =
            qizheng::western::void_of_course_moon(
                void_chart,
                VoidOfCourseOptions{
                    VoidOfCourseScope::Modern});
        check(void_modern && void_modern->void_of_course &&
                  !void_modern->next_aspect,
              "void of course modern mismatch");

        auto non_void_longitudes = kVoidLongitudes;
        non_void_longitudes[0] = 75.0;
        const Chart non_void_chart =
            make_chart(non_void_longitudes, kSpeeds);
        const auto non_void =
            qizheng::western::void_of_course_moon(
                non_void_chart);
        check(non_void && !non_void->void_of_course &&
                  non_void->next_aspect &&
                  non_void->next_aspect->body ==
                      Body::Sun &&
                  non_void->next_aspect->kind ==
                      AspectKind::Sextile &&
                  near_abs(
                      non_void->next_aspect
                          ->target_separation_deg,
                      60.0, 1e-12) &&
                  near_abs(
                      non_void->next_aspect
                          ->days_from_chart,
                      5.0 / 12.0, 1e-12),
              "void of course applying aspect mismatch");
        const auto non_void_modern =
            qizheng::western::void_of_course_moon(
                non_void_chart,
                VoidOfCourseOptions{
                    VoidOfCourseScope::Modern});
        check(non_void_modern &&
                  !non_void_modern->void_of_course &&
                  non_void_modern->next_aspect &&
                  non_void_modern->next_aspect->body ==
                      Body::Sun,
              "void of course modern applying mismatch");

        auto modern_longitudes = kVoidLongitudes;
        modern_longitudes[7] = 75.0;
        const Chart modern_chart =
            make_chart(modern_longitudes, kSpeeds);
        const auto modern_traditional =
            qizheng::western::void_of_course_moon(
                modern_chart);
        const auto modern_modern =
            qizheng::western::void_of_course_moon(
                modern_chart,
                VoidOfCourseOptions{
                    VoidOfCourseScope::Modern});
        check(modern_traditional &&
                  modern_traditional->void_of_course &&
                  modern_modern &&
                  !modern_modern->void_of_course &&
                  modern_modern->next_aspect &&
                  modern_modern->next_aspect->body ==
                      Body::Uranus &&
                  modern_modern->next_aspect->kind ==
                      AspectKind::Sextile &&
                  near_abs(
                      modern_modern->next_aspect
                          ->days_from_chart,
                      5.0 / 12.99, 1e-12),
              "void of course scope isolation mismatch");

        auto exact_longitudes = kVoidLongitudes;
        exact_longitudes[0] = 70.0;
        const Chart exact_chart =
            make_chart(exact_longitudes, kSpeeds);
        const auto exact =
            qizheng::western::void_of_course_moon(
                exact_chart);
        check(exact && exact->void_of_course &&
                  !exact->next_aspect,
              "void of course separating exact aspect mismatch");

        auto boundary_longitudes = non_void_longitudes;
        boundary_longitudes[1] = 29.0;
        const Chart boundary_chart =
            make_chart(boundary_longitudes, kSpeeds);
        const auto boundary =
            qizheng::western::void_of_course_moon(
                boundary_chart);
        check(boundary && boundary->void_of_course &&
                  !boundary->next_aspect &&
                  near_abs(boundary->sign_exit_days,
                           1.0 / 13.0, 1e-12),
              "void of course sign boundary mismatch");

        auto ignored = non_void_chart;
        ignored.angles = Angles{123.0, 45.0};
        ignored.houses.cusp_longitudes_deg[0] = 10.0;
        ignored.orientation.gast_deg = 200.0;
        ignored.aspects.push_back(qizheng::western::Aspect{
            Body::Sun, Body::Moon, AspectKind::Square,
            90.0, 90.0, 0.0});
        const auto ignored_result =
            qizheng::western::void_of_course_moon(
                ignored);
        check(ignored_result && non_void &&
                  ignored_result->void_of_course ==
                      non_void->void_of_course &&
                  ignored_result->next_aspect &&
                  non_void->next_aspect &&
                  ignored_result->next_aspect->body ==
                      non_void->next_aspect->body &&
                  near_abs(
                      ignored_result->next_aspect
                          ->days_from_chart,
                      non_void->next_aspect
                          ->days_from_chart,
                      1e-12),
              "void of course should ignore angles/houses/"
              "GMST/aspects");

        check(qizheng::western::void_of_course_scope_name(
                  VoidOfCourseScope::Traditional) ==
                      "传统" &&
                  qizheng::western::void_of_course_scope_name(
                      VoidOfCourseScope::Modern) ==
                      "现代" &&
                  qizheng::western::void_of_course_scope_name(
                      static_cast<VoidOfCourseScope>(2))
                      .empty(),
              "void of course scope name mismatch");

        failures += expect_error(
            "void of course invalid scope",
            qizheng::western::void_of_course_moon(
                non_void_chart,
                VoidOfCourseOptions{
                    static_cast<VoidOfCourseScope>(2)}));
        auto moon_zero = non_void_chart;
        moon_zero.bodies[1].longitude_speed_deg_per_day =
            0.0;
        failures += expect_error(
            "void of course zero Moon speed",
            qizheng::western::void_of_course_moon(
                moon_zero));
        auto moon_negative = non_void_chart;
        moon_negative.bodies[1]
            .longitude_speed_deg_per_day = -1.0;
        failures += expect_error(
            "void of course negative Moon speed",
            qizheng::western::void_of_course_moon(
                moon_negative));
        auto moon_nan = non_void_chart;
        moon_nan.bodies[1].ecliptic.longitude_deg =
            std::nan("");
        failures += expect_error(
            "void of course non-finite Moon longitude",
            qizheng::western::void_of_course_moon(
                moon_nan));
        auto sun_speed_nan = non_void_chart;
        sun_speed_nan.bodies[0]
            .longitude_speed_deg_per_day = std::nan("");
        failures += expect_error(
            "void of course non-finite Sun speed",
            qizheng::western::void_of_course_moon(
                sun_speed_nan));
        auto missing_moon = non_void_chart;
        missing_moon.bodies[1].body = Body::Sun;
        failures += expect_error(
            "void of course missing Moon",
            qizheng::western::void_of_course_moon(
                missing_moon));
        auto missing_mercury = non_void_chart;
        missing_mercury.bodies[2].body = Body::Sun;
        failures += expect_error(
            "void of course missing Mercury",
            qizheng::western::void_of_course_moon(
                missing_mercury));
        auto uranus_nan = void_chart;
        uranus_nan.bodies[7].longitude_speed_deg_per_day =
            std::nan("");
        check(qizheng::western::void_of_course_moon(
                  uranus_nan)
                  .has_value(),
              "void of course traditional scope should ignore "
              "outer planet");
        failures += expect_error(
            "void of course modern non-finite Uranus speed",
            qizheng::western::void_of_course_moon(
                uranus_nan,
                VoidOfCourseOptions{
                    VoidOfCourseScope::Modern}));

        const std::array<double,
                         qizheng::western::kBodyCount>
            kLillyLongitudes = {
                39.0, 27.0, 105.0, 135.0, 165.0,
                220.0, 285.0, 110.0, 170.0, 235.0};
        const std::array<double,
                         qizheng::western::kBodyCount>
            kLillySpeeds = {
                1.0, 13.0, 1.0, 1.0, 1.0,
                1.0, 1.0, 0.01, 0.01, 0.01};
        const Chart lilly_chart =
            make_chart(kLillyLongitudes, kLillySpeeds);
        VoidOfCourseOptions lilly_options;
        lilly_options.model = VoidOfCourseModel::LillyOrb;
        const auto lilly_default =
            qizheng::western::void_of_course_moon(
                lilly_chart);
        const auto lilly_orb =
            qizheng::western::void_of_course_moon(
                lilly_chart, lilly_options);
        check(lilly_default &&
                  lilly_default->void_of_course &&
                  !lilly_default->next_aspect &&
                  lilly_default->model ==
                      VoidOfCourseModel::Perfection &&
                  !lilly_default->sign_mitigation &&
                  !lilly_default
                       ->next_aspect_after_sign_exit,
              "void of course lilly default mismatch");
        check(lilly_orb &&
                  !lilly_orb->void_of_course &&
                  lilly_orb->next_aspect &&
                  lilly_orb->model ==
                      VoidOfCourseModel::LillyOrb &&
                  lilly_orb->next_aspect->body ==
                      Body::Sun &&
                  lilly_orb->next_aspect->kind ==
                      AspectKind::Conjunction &&
                  near_abs(
                      lilly_orb->next_aspect
                          ->days_from_chart,
                      1.0, 1e-12) &&
                  lilly_orb->next_aspect_after_sign_exit,
              "void of course lilly orb mismatch");

        auto pre_longitudes = kLillyLongitudes;
        pre_longitudes[0] = 30.0;
        pre_longitudes[1] = 17.9;
        const Chart pre_chart = make_chart(
            pre_longitudes, kLillySpeeds);
        const auto pre_default =
            qizheng::western::void_of_course_moon(
                pre_chart);
        const auto pre_orb =
            qizheng::western::void_of_course_moon(
                pre_chart, lilly_options);
        check(pre_default &&
                  pre_default->void_of_course &&
                  pre_orb && pre_orb->void_of_course &&
                  pre_orb->model ==
                      VoidOfCourseModel::LillyOrb &&
                  !pre_orb->next_aspect_after_sign_exit,
              "void of course lilly pre-18 mismatch");

        auto edge18_longitudes = kLillyLongitudes;
        edge18_longitudes[0] = 30.0;
        edge18_longitudes[1] = 18.0;
        const Chart edge18_chart = make_chart(
            edge18_longitudes, kLillySpeeds);
        const auto edge18_default =
            qizheng::western::void_of_course_moon(
                edge18_chart);
        const auto edge18_orb =
            qizheng::western::void_of_course_moon(
                edge18_chart, lilly_options);
        check(edge18_default &&
                  edge18_default->void_of_course &&
                  edge18_orb &&
                  !edge18_orb->void_of_course &&
                  edge18_orb->next_aspect &&
                  edge18_orb->next_aspect->body ==
                      Body::Sun &&
                  edge18_orb
                      ->next_aspect_after_sign_exit,
              "void of course lilly 18 boundary mismatch");

        VoidOfCourseOptions small_orb = lilly_options;
        small_orb.moon_applying_orb_deg = 11.9;
        const auto small_orb_result =
            qizheng::western::void_of_course_moon(
                lilly_chart, small_orb);
        check(small_orb_result &&
                  small_orb_result->void_of_course &&
                  !small_orb_result->next_aspect,
              "void of course lilly orb 11.9 mismatch");
        VoidOfCourseOptions exact_orb = lilly_options;
        exact_orb.moon_applying_orb_deg = 12.0;
        const auto exact_orb_result =
            qizheng::western::void_of_course_moon(
                lilly_chart, exact_orb);
        check(exact_orb_result &&
                  !exact_orb_result->void_of_course &&
                  exact_orb_result->next_aspect &&
                  exact_orb_result->next_aspect->body ==
                      Body::Sun,
              "void of course lilly orb 12 mismatch");
        VoidOfCourseOptions zero_orb = lilly_options;
        zero_orb.moon_applying_orb_deg = 0.0;
        const auto zero_orb_result =
            qizheng::western::void_of_course_moon(
                lilly_chart, zero_orb);
        check(zero_orb_result &&
                  zero_orb_result->void_of_course &&
                  !zero_orb_result->next_aspect,
              "void of course lilly orb 0 mismatch");

        auto late_longitudes = kLillyLongitudes;
        late_longitudes[0] = 45.0;
        const Chart late_chart = make_chart(
            late_longitudes, kLillySpeeds);
        const auto late_default =
            qizheng::western::void_of_course_moon(
                late_chart);
        const auto late_orb =
            qizheng::western::void_of_course_moon(
                late_chart, lilly_options);
        check(late_default &&
                  late_default->void_of_course &&
                  late_orb && late_orb->void_of_course &&
                  !late_orb->next_aspect,
              "void of course lilly later decan mismatch");

        auto decan_longitudes = kLillyLongitudes;
        decan_longitudes[0] = 39.9;
        decan_longitudes[1] = 27.5;
        const Chart decan_chart = make_chart(
            decan_longitudes, kLillySpeeds);
        const auto decan_orb =
            qizheng::western::void_of_course_moon(
                decan_chart, lilly_options);
        check(decan_orb && !decan_orb->void_of_course &&
                  decan_orb->next_aspect &&
                  decan_orb->next_aspect->body ==
                      Body::Sun,
              "void of course lilly 9.9 decan mismatch");
        auto decan_edge_longitudes =
            decan_longitudes;
        decan_edge_longitudes[0] = 40.0;
        const Chart decan_edge_chart = make_chart(
            decan_edge_longitudes, kLillySpeeds);
        const auto decan_edge_orb =
            qizheng::western::void_of_course_moon(
                decan_edge_chart, lilly_options);
        check(decan_edge_orb &&
                  decan_edge_orb->void_of_course &&
                  !decan_edge_orb->next_aspect,
              "void of course lilly 10.0 decan mismatch");

        auto cancer_chart = lilly_chart;
        cancer_chart.bodies[1]
            .ecliptic.longitude_deg = 117.0;
        const auto cancer_orb =
            qizheng::western::void_of_course_moon(
                cancer_chart, lilly_options);
        check(cancer_orb &&
                  cancer_orb->sign_mitigation &&
                  !lilly_orb->sign_mitigation,
              "void of course lilly sign mitigation mismatch");

        check(qizheng::western::
                      void_of_course_model_name(
                          VoidOfCourseModel::Perfection) ==
                      "精确成相" &&
                  qizheng::western::
                          void_of_course_model_name(
                              VoidOfCourseModel::LillyOrb) ==
                      "Lilly 容许度" &&
                  qizheng::western::
                      void_of_course_model_name(
                          static_cast<
                              VoidOfCourseModel>(2))
                      .empty(),
              "void of course model name mismatch");
        VoidOfCourseOptions bad_model;
        bad_model.model =
            static_cast<VoidOfCourseModel>(2);
        failures += expect_error(
            "void of course invalid model",
            qizheng::western::void_of_course_moon(
                lilly_chart, bad_model));
        VoidOfCourseOptions bad_orb;
        bad_orb.model = VoidOfCourseModel::LillyOrb;
        bad_orb.moon_applying_orb_deg = -1.0;
        failures += expect_error(
            "void of course negative applying orb",
            qizheng::western::void_of_course_moon(
                lilly_chart, bad_orb));
        bad_orb.moon_applying_orb_deg = 180.0;
        failures += expect_error(
            "void of course applying orb 180",
            qizheng::western::void_of_course_moon(
                lilly_chart, bad_orb));
        bad_orb.moon_applying_orb_deg = std::nan("");
        failures += expect_error(
            "void of course non-finite applying orb",
            qizheng::western::void_of_course_moon(
                lilly_chart, bad_orb));
    }

    {
        using qizheng::Body;
        using qizheng::GeoLocation;
        using qizheng::western::Angles;
        using qizheng::western::Chart;
        using qizheng::western::ChartRequest;
        using qizheng::western::ChartSect;
        using qizheng::western::ClassicalRuler;
        using qizheng::western::HouseCusps;
        using qizheng::western::SectMembership;
        using qizheng::western::SectStatus;
        const auto check =
            [&failures](bool condition,
                        const char* message) {
                if (!condition) {
                    std::fprintf(stderr, "%s\n", message);
                    ++failures;
                }
            };
        constexpr std::array<std::uint8_t, 7>
            kJoyHouses = {9, 3, 1, 5, 6, 11, 12};
        for (std::size_t index = 0;
             index < kJoyHouses.size(); ++index) {
            check(qizheng::western::planetary_joy_house(
                      static_cast<ClassicalRuler>(index)) ==
                      kJoyHouses[index],
                  "planetary joy table mismatch");
        }
        check(qizheng::western::planetary_joy_house(
                  static_cast<ClassicalRuler>(7)) == 0,
              "unknown planetary joy should be zero");

        const auto make_chart =
            [](const std::array<double,
                                qizheng::western::kBodyCount>&
                   longitudes,
               const HouseCusps& houses,
               double sun_latitude, double gast,
               GeoLocation location) {
                const ChartRequest request{
                    2451545.0, 2451545.0, 2451545.0,
                    location};
                Chart chart{
                    request,
                    qizheng::EarthOrientation{
                        0.0, gast, 23.4392911},
                    Angles{},
                    houses,
                    {},
                    {}};
                for (std::size_t index = 0;
                     index <
                     qizheng::western::kBodyCount;
                     ++index) {
                    chart.bodies[index].body =
                        qizheng::western::kBodyOrder[index];
                    chart.bodies[index]
                        .ecliptic.longitude_deg =
                        longitudes[index];
                    chart.bodies[index].ecliptic
                        .latitude_deg = 0.0;
                }
                chart.bodies[0].ecliptic.latitude_deg =
                    sun_latitude;
                return chart;
            };

        HouseCusps joy_houses;
        for (std::size_t index = 0;
             index < qizheng::western::kHouseCount;
             ++index) {
            joy_houses.cusp_longitudes_deg[index] =
                30.0 * static_cast<double>(index);
        }
        constexpr std::array<double,
                             qizheng::western::kBodyCount>
            kJoyLongitudes = {
                255.0, 75.0, 15.0, 135.0, 165.0,
                315.0, 345.0, 0.0, 0.0, 0.0};
        const Chart joy_chart = make_chart(
            kJoyLongitudes, joy_houses, 0.0, 0.0,
            GeoLocation{0.0, 0.0});
        const auto joys =
            qizheng::western::planetary_joys(joy_chart);
        if (!joys) {
            std::fprintf(stderr,
                         "planetary joys: %s\n",
                         joys.error().c_str());
            ++failures;
        } else {
            for (std::size_t index = 0;
                 index < kJoyHouses.size(); ++index) {
                check(joys->bodies[index].ruler ==
                          static_cast<ClassicalRuler>(
                              index) &&
                          joys->bodies[index].joy_house ==
                              kJoyHouses[index] &&
                          joys->bodies[index]
                                  .actual_house ==
                              kJoyHouses[index] &&
                          joys->bodies[index].in_joy,
                      "planetary joys match mismatch");
            }
        }

        auto not_joy_houses = joy_houses;
        auto not_joy_longitudes = kJoyLongitudes;
        for (std::size_t index = 0; index < 7;
             ++index) {
            not_joy_longitudes[index] = 45.0;
        }
        const Chart not_joy_chart = make_chart(
            not_joy_longitudes, not_joy_houses, 0.0,
            0.0, GeoLocation{0.0, 0.0});
        const auto not_joys =
            qizheng::western::planetary_joys(
                not_joy_chart);
        check(not_joys &&
                  not_joys->bodies[0].actual_house == 2 &&
                  !not_joys->bodies[0].in_joy &&
                  not_joys->bodies[6].actual_house == 2 &&
                  !not_joys->bodies[6].in_joy,
              "planetary joys not-in-joy mismatch");

        auto joy_boundary = joy_chart;
        joy_boundary.bodies[0].ecliptic.longitude_deg =
            240.0;
        const auto boundary_result =
            qizheng::western::planetary_joys(
                joy_boundary);
        check(boundary_result &&
                  boundary_result->bodies[0]
                          .actual_house == 9 &&
                  boundary_result->bodies[0].in_joy,
              "planetary joy cusp boundary mismatch");
        joy_boundary.bodies[0].ecliptic.longitude_deg =
            270.0;
        const auto boundary_out =
            qizheng::western::planetary_joys(
                joy_boundary);
        check(boundary_out &&
                  boundary_out->bodies[0].actual_house ==
                      10 &&
                  !boundary_out->bodies[0].in_joy,
              "planetary joy outside mismatch");

        auto ignored_joy = joy_chart;
        ignored_joy.orientation.gast_deg = 200.0;
        ignored_joy.request.location =
            GeoLocation{40.0, 50.0};
        ignored_joy.angles = Angles{123.0, 45.0};
        ignored_joy.bodies[0].house = 3;
        ignored_joy.bodies[0]
            .longitude_speed_deg_per_day = 1.5;
        const auto ignored_joys =
            qizheng::western::planetary_joys(
                ignored_joy);
        check(ignored_joys && joys &&
                  ignored_joys->bodies[0].actual_house ==
                      joys->bodies[0].actual_house &&
                  ignored_joys->bodies[0].in_joy ==
                      joys->bodies[0].in_joy,
              "planetary joys should ignore orientation/"
              "location/angles/speed/stored house");

        failures += expect_error(
            "planetary joys missing Sun",
            qizheng::western::planetary_joys(
                [&] {
                    auto bad = joy_chart;
                    bad.bodies[0].body = Body::Moon;
                    return bad;
                }()));
        failures += expect_error(
            "planetary joys non-finite Sun longitude",
            qizheng::western::planetary_joys(
                [&] {
                    auto bad = joy_chart;
                    bad.bodies[0]
                        .ecliptic.longitude_deg =
                        std::nan("");
                    return bad;
                }()));
        failures += expect_error(
            "planetary joys missing Saturn",
            qizheng::western::planetary_joys(
                [&] {
                    auto bad = joy_chart;
                    bad.bodies[6].body = Body::Sun;
                    return bad;
                }()));
        failures += expect_error(
            "planetary joys houses not covering",
            qizheng::western::planetary_joys(
                [&] {
                    auto bad = joy_chart;
                    bad.houses = HouseCusps{};
                    return bad;
                }()));
        failures += expect_error(
            "planetary joys non-finite cusp",
            qizheng::western::planetary_joys(
                [&] {
                    auto bad = joy_chart;
                    bad.houses.cusp_longitudes_deg[4] =
                        std::nan("");
                    return bad;
                }()));

        constexpr std::array<double,
                             qizheng::western::kBodyCount>
            kFlats = {0.0, 0.0, 0.0, 0.0, 0.0,
                      0.0, 0.0, 0.0, 0.0, 0.0};
        const Chart day_chart = make_chart(
            kFlats, HouseCusps{}, 0.0, 0.0,
            GeoLocation{0.0, 0.0});
        const auto day_sects =
            qizheng::western::planetary_sects(
                day_chart);
        constexpr std::array<SectMembership, 7>
            kMemberships = {
                SectMembership::Diurnal,
                SectMembership::Nocturnal,
                SectMembership::Common,
                SectMembership::Nocturnal,
                SectMembership::Nocturnal,
                SectMembership::Diurnal,
                SectMembership::Diurnal};
        constexpr std::array<SectStatus, 7>
            kDayStatuses = {
                SectStatus::InSect,
                SectStatus::OutOfSect,
                SectStatus::Common,
                SectStatus::OutOfSect,
                SectStatus::OutOfSect,
                SectStatus::InSect,
                SectStatus::InSect};
        constexpr std::array<SectStatus, 7>
            kNightStatuses = {
                SectStatus::OutOfSect,
                SectStatus::InSect,
                SectStatus::Common,
                SectStatus::InSect,
                SectStatus::InSect,
                SectStatus::OutOfSect,
                SectStatus::OutOfSect};
        if (!day_sects) {
            std::fprintf(stderr,
                         "planetary sects: %s\n",
                         day_sects.error().c_str());
            ++failures;
        } else {
            check(day_sects->sect == ChartSect::Day,
                  "day sect mismatch");
            for (std::size_t index = 0; index < 7;
                 ++index) {
                check(day_sects->bodies[index]
                              .membership ==
                          kMemberships[index] &&
                          day_sects->bodies[index]
                                  .status ==
                              kDayStatuses[index],
                      "day sect row mismatch");
            }
        }

        auto night_chart = day_chart;
        night_chart.bodies[0].ecliptic.longitude_deg =
            180.0;
        const auto night_sects =
            qizheng::western::planetary_sects(
                night_chart);
        if (!night_sects) {
            std::fprintf(stderr,
                         "planetary sects night: %s\n",
                         night_sects.error().c_str());
            ++failures;
        } else {
            check(night_sects->sect == ChartSect::Night,
                  "night sect mismatch");
            for (std::size_t index = 0; index < 7;
                 ++index) {
                check(night_sects->bodies[index]
                              .membership ==
                          kMemberships[index] &&
                          night_sects->bodies[index]
                                  .status ==
                              kNightStatuses[index],
                      "night sect row mismatch");
            }
        }
        check(qizheng::western::chart_sect_name(
                  ChartSect::Day) == "昼" &&
                  qizheng::western::chart_sect_name(
                      ChartSect::Night) == "夜" &&
                  qizheng::western::chart_sect_name(
                      static_cast<ChartSect>(2))
                      .empty() &&
                  qizheng::western::sect_membership_name(
                      SectMembership::Diurnal) == "昼生" &&
                  qizheng::western::sect_membership_name(
                      SectMembership::Nocturnal) ==
                      "夜生" &&
                  qizheng::western::sect_membership_name(
                      SectMembership::Common) == "共" &&
                  qizheng::western::sect_status_name(
                      SectStatus::InSect) == "入宗" &&
                  qizheng::western::sect_status_name(
                      SectStatus::OutOfSect) == "出宗" &&
                  qizheng::western::sect_status_name(
                      SectStatus::Common) == "共",
              "sect name mismatch");

        auto ignored_sect = day_chart;
        ignored_sect.angles = Angles{123.0, 45.0};
        ignored_sect.houses = joy_houses;
        ignored_sect.bodies[1].ecliptic.longitude_deg =
            200.0;
        ignored_sect.bodies[2]
            .longitude_speed_deg_per_day = 1.5;
        const auto ignored_sects =
            qizheng::western::planetary_sects(
                ignored_sect);
        check(ignored_sects && day_sects &&
                  ignored_sects->sect == day_sects->sect,
              "planetary sects should ignore angles/houses/"
              "other planets/speeds");

        failures += expect_error(
            "planetary sects missing Sun",
            qizheng::western::planetary_sects(
                [&] {
                    auto bad = day_chart;
                    bad.bodies[0].body = Body::Moon;
                    return bad;
                }()));
        failures += expect_error(
            "planetary sects non-finite Sun longitude",
            qizheng::western::planetary_sects(
                [&] {
                    auto bad = day_chart;
                    bad.bodies[0]
                        .ecliptic.longitude_deg =
                        std::nan("");
                    return bad;
                }()));
        failures += expect_error(
            "planetary sects non-finite Sun latitude",
            qizheng::western::planetary_sects(
                [&] {
                    auto bad = day_chart;
                    bad.bodies[0].ecliptic.latitude_deg =
                        std::nan("");
                    return bad;
                }()));
        failures += expect_error(
            "planetary sects non-finite GAST",
            qizheng::western::planetary_sects(
                [&] {
                    auto bad = day_chart;
                    bad.orientation.gast_deg =
                        std::nan("");
                    return bad;
                }()));
        failures += expect_error(
            "planetary sects invalid obliquity",
            qizheng::western::planetary_sects(
                [&] {
                    auto bad = day_chart;
                    bad.orientation
                        .true_obliquity_deg = 90.0;
                    return bad;
                }()));
        failures += expect_error(
            "planetary sects invalid location",
            qizheng::western::planetary_sects(
                [&] {
                    auto bad = day_chart;
                    bad.request.location =
                        GeoLocation{90.0, 0.0};
                    return bad;
                }()));
    }

    {
        using qizheng::Body;
        using qizheng::GeoLocation;
        using qizheng::western::Angles;
        using qizheng::western::Chart;
        using qizheng::western::ChartRequest;
        using qizheng::western::ChartSect;
        using qizheng::western::ClassicalRuler;
        using qizheng::western::HouseCusps;
        using qizheng::western::PlanetaryGender;
        using qizheng::western::SectMembership;
        using qizheng::western::ZodiacSign;
        const auto check =
            [&failures](bool condition,
                        const char* message) {
                if (!condition) {
                    std::fprintf(stderr, "%s\n", message);
                    ++failures;
                }
            };
        const auto make_chart =
            [](const std::array<double,
                                qizheng::western::kBodyCount>&
                   longitudes,
               double gast, GeoLocation location) {
                const ChartRequest request{
                    2451545.0, 2451545.0, 2451545.0,
                    location};
                Chart chart{
                    request,
                    qizheng::EarthOrientation{
                        0.0, gast, 23.4392911},
                    Angles{},
                    HouseCusps{},
                    {},
                    {}};
                for (std::size_t index = 0;
                     index <
                     qizheng::western::kBodyCount;
                     ++index) {
                    chart.bodies[index].body =
                        qizheng::western::kBodyOrder[index];
                    chart.bodies[index]
                        .ecliptic.longitude_deg =
                        longitudes[index];
                    chart.bodies[index].ecliptic
                        .latitude_deg = 0.0;
                }
                return chart;
            };
        struct ExpectedHayz {
            ClassicalRuler ruler;
            SectMembership membership;
            PlanetaryGender gender;
            ZodiacSign sign;
            bool above_horizon;
            bool halb;
            bool hayz;
        };
        constexpr std::array<ExpectedHayz, 7>
            kDayExpected = {{
                {ClassicalRuler::Sun,
                 SectMembership::Diurnal,
                 PlanetaryGender::Masculine,
                 ZodiacSign::Aries, true, true, true},
                {ClassicalRuler::Moon,
                 SectMembership::Nocturnal,
                 PlanetaryGender::Feminine,
                 ZodiacSign::Scorpio, false, true, true},
                {ClassicalRuler::Mercury,
                 SectMembership::Common,
                 PlanetaryGender::Neutral,
                 ZodiacSign::Aries, true, false, false},
                {ClassicalRuler::Venus,
                 SectMembership::Nocturnal,
                 PlanetaryGender::Feminine,
                 ZodiacSign::Taurus, true, false, false},
                {ClassicalRuler::Mars,
                 SectMembership::Nocturnal,
                 PlanetaryGender::Masculine,
                 ZodiacSign::Virgo, false, true, false},
                {ClassicalRuler::Jupiter,
                 SectMembership::Diurnal,
                 PlanetaryGender::Masculine,
                 ZodiacSign::Taurus, true, true, false},
                {ClassicalRuler::Saturn,
                 SectMembership::Diurnal,
                 PlanetaryGender::Masculine,
                 ZodiacSign::Gemini, true, true, true},
            }};
        constexpr std::array<double,
                             qizheng::western::kBodyCount>
            kDayLongitudes = {
                0.0, 210.0, 0.0, 45.0, 150.0,
                45.0, 60.0, 0.0, 0.0, 0.0};
        const Chart day_chart = make_chart(
            kDayLongitudes, 0.0,
            GeoLocation{0.0, 0.0});
        const auto day =
            qizheng::western::planetary_hayz(day_chart);
        if (!day) {
            std::fprintf(stderr,
                         "planetary hayz day: %s\n",
                         day.error().c_str());
            ++failures;
        } else {
            check(day->sect == ChartSect::Day,
                  "planetary hayz day sect mismatch");
            for (std::size_t index = 0;
                 index < kDayExpected.size(); ++index) {
                const auto& row = day->bodies[index];
                const auto& want = kDayExpected[index];
                check(row.ruler == want.ruler &&
                          row.membership ==
                              want.membership &&
                          row.gender == want.gender &&
                          row.sign == want.sign &&
                          row.above_horizon ==
                              want.above_horizon &&
                          row.halb == want.halb &&
                          row.hayz == want.hayz,
                      "planetary hayz day row mismatch");
            }
            const auto local_space =
                qizheng::western::local_space_lines(
                    day_chart);
            if (!local_space) {
                std::fprintf(
                    stderr,
                    "planetary hayz local space: %s\n",
                    local_space.error().c_str());
                ++failures;
            } else {
                for (std::size_t index = 0;
                     index < kDayExpected.size();
                     ++index) {
                    check(near_abs(
                              day->bodies[index]
                                  .altitude_deg,
                              local_space->lines[index]
                                  .altitude_deg,
                              1e-9) &&
                              day->bodies[index]
                                      .above_horizon ==
                                  (day->bodies[index]
                                       .altitude_deg > 0.0),
                          "planetary hayz altitude mismatch");
                }
            }
        }

        constexpr std::array<ExpectedHayz, 7>
            kNightExpected = {{
                {ClassicalRuler::Sun,
                 SectMembership::Diurnal,
                 PlanetaryGender::Masculine,
                 ZodiacSign::Libra, false, true, true},
                {ClassicalRuler::Moon,
                 SectMembership::Nocturnal,
                 PlanetaryGender::Feminine,
                 ZodiacSign::Taurus, true, true, true},
                {ClassicalRuler::Mercury,
                 SectMembership::Common,
                 PlanetaryGender::Neutral,
                 ZodiacSign::Libra, false, false, false},
                {ClassicalRuler::Venus,
                 SectMembership::Nocturnal,
                 PlanetaryGender::Feminine,
                 ZodiacSign::Taurus, true, true, true},
                {ClassicalRuler::Mars,
                 SectMembership::Nocturnal,
                 PlanetaryGender::Masculine,
                 ZodiacSign::Taurus, true, true, false},
                {ClassicalRuler::Jupiter,
                 SectMembership::Diurnal,
                 PlanetaryGender::Masculine,
                 ZodiacSign::Libra, false, true, true},
                {ClassicalRuler::Saturn,
                 SectMembership::Diurnal,
                 PlanetaryGender::Masculine,
                 ZodiacSign::Scorpio, false, true, false},
            }};
        constexpr std::array<double,
                             qizheng::western::kBodyCount>
            kNightLongitudes = {
                180.0, 45.0, 180.0, 45.0, 45.0,
                180.0, 210.0, 0.0, 0.0, 0.0};
        const Chart night_chart = make_chart(
            kNightLongitudes, 0.0,
            GeoLocation{0.0, 0.0});
        const auto night =
            qizheng::western::planetary_hayz(
                night_chart);
        if (!night) {
            std::fprintf(stderr,
                         "planetary hayz night: %s\n",
                         night.error().c_str());
            ++failures;
        } else {
            check(night->sect == ChartSect::Night,
                  "planetary hayz night sect mismatch");
            for (std::size_t index = 0;
                 index < kNightExpected.size(); ++index) {
                const auto& row = night->bodies[index];
                const auto& want = kNightExpected[index];
                check(row.ruler == want.ruler &&
                          row.membership ==
                              want.membership &&
                          row.gender == want.gender &&
                          row.sign == want.sign &&
                          row.above_horizon ==
                              want.above_horizon &&
                          row.halb == want.halb &&
                          row.hayz == want.hayz,
                      "planetary hayz night row mismatch");
            }
        }

        auto gender_chart = night_chart;
        gender_chart.bodies[1].ecliptic.longitude_deg =
            0.0;
        gender_chart.bodies[4].ecliptic.longitude_deg =
            0.0;
        const auto gender_result =
            qizheng::western::planetary_hayz(
                gender_chart);
        check(gender_result &&
                  gender_result->bodies[1].halb &&
                  !gender_result->bodies[1].hayz &&
                  gender_result->bodies[4].halb &&
                  gender_result->bodies[4].hayz,
              "planetary hayz planet gender mismatch");

        auto ignored = day_chart;
        ignored.angles = Angles{123.0, 45.0};
        ignored.houses.cusp_longitudes_deg[0] = 10.0;
        ignored.bodies[0].house = 5;
        ignored.bodies[3]
            .longitude_speed_deg_per_day = 1.5;
        ignored.bodies[8].ecliptic.longitude_deg =
            std::nan("");
        const auto ignored_result =
            qizheng::western::planetary_hayz(ignored);
        check(ignored_result && day &&
                  ignored_result->sect == day->sect &&
                  ignored_result->bodies[0].halb ==
                      day->bodies[0].halb &&
                  ignored_result->bodies[0].hayz ==
                      day->bodies[0].hayz,
              "planetary hayz should ignore angles/houses/"
              "speeds/stored house/outer bodies");

        auto shifted = day_chart;
        shifted.orientation.gast_deg = 180.0;
        const auto shifted_result =
            qizheng::western::planetary_hayz(shifted);
        check(shifted_result &&
                  shifted_result->sect ==
                      ChartSect::Night &&
                  !shifted_result->bodies[0]
                       .above_horizon &&
                  shifted_result->bodies[1]
                      .above_horizon,
              "planetary hayz should use sidereal time");

        failures += expect_error(
            "planetary hayz missing Sun",
            qizheng::western::planetary_hayz(
                [&] {
                    auto bad = day_chart;
                    bad.bodies[0].body = Body::Moon;
                    return bad;
                }()));
        failures += expect_error(
            "planetary hayz missing Saturn",
            qizheng::western::planetary_hayz(
                [&] {
                    auto bad = day_chart;
                    bad.bodies[6].body = Body::Sun;
                    return bad;
                }()));
        failures += expect_error(
            "planetary hayz non-finite Sun longitude",
            qizheng::western::planetary_hayz(
                [&] {
                    auto bad = day_chart;
                    bad.bodies[0]
                        .ecliptic.longitude_deg =
                        std::nan("");
                    return bad;
                }()));
        failures += expect_error(
            "planetary hayz non-finite Sun latitude",
            qizheng::western::planetary_hayz(
                [&] {
                    auto bad = day_chart;
                    bad.bodies[0]
                        .ecliptic.latitude_deg =
                        std::nan("");
                    return bad;
                }()));
        failures += expect_error(
            "planetary hayz non-finite Moon latitude",
            qizheng::western::planetary_hayz(
                [&] {
                    auto bad = day_chart;
                    bad.bodies[1]
                        .ecliptic.latitude_deg =
                        std::nan("");
                    return bad;
                }()));
        failures += expect_error(
            "planetary hayz non-finite GAST",
            qizheng::western::planetary_hayz(
                [&] {
                    auto bad = day_chart;
                    bad.orientation.gast_deg =
                        std::nan("");
                    return bad;
                }()));
        failures += expect_error(
            "planetary hayz invalid obliquity",
            qizheng::western::planetary_hayz(
                [&] {
                    auto bad = day_chart;
                    bad.orientation
                        .true_obliquity_deg = 90.0;
                    return bad;
                }()));
        failures += expect_error(
            "planetary hayz invalid location",
            qizheng::western::planetary_hayz(
                [&] {
                    auto bad = day_chart;
                    bad.request.location =
                        GeoLocation{90.0, 0.0};
                    return bad;
                }()));
        failures += expect_error(
            "planetary hayz non-finite location longitude",
            qizheng::western::planetary_hayz(
                [&] {
                    auto bad = day_chart;
                    bad.request.location =
                        GeoLocation{0.0, std::nan("")};
                    return bad;
                }()));
    }

    {
        using qizheng::Body;
        using qizheng::GeoLocation;
        using qizheng::western::Angles;
        using qizheng::western::Chart;
        using qizheng::western::ChartRequest;
        using qizheng::western::HouseCusps;
        using qizheng::western::PlanetaryPhaseKind;
        const auto check =
            [&failures](bool condition,
                        const char* message) {
                if (!condition) {
                    std::fprintf(stderr, "%s\n", message);
                    ++failures;
                }
            };
        struct PhaseCase {
            Body body;
            double planet_longitude;
            double sun_longitude;
            PlanetaryPhaseKind kind;
            double normalized;
            double forward;
        };
        constexpr std::array<PhaseCase, 8> kPhaseCases = {{
            {Body::Mercury, 10.0, 20.0,
             PlanetaryPhaseKind::Oriental, 10.0, 10.0},
            {Body::Venus, 20.0, 10.0,
             PlanetaryPhaseKind::Occidental, 20.0, 350.0},
            {Body::Mars, 0.0, 180.0,
             PlanetaryPhaseKind::Undetermined, 0.0, 180.0},
            {Body::Jupiter, 100.0, 100.0,
             PlanetaryPhaseKind::Undetermined, 100.0, 0.0},
            {Body::Saturn, 359.0, 1.0,
             PlanetaryPhaseKind::Oriental, 359.0, 2.0},
            {Body::Mercury, 1.0, 359.0,
             PlanetaryPhaseKind::Occidental, 1.0, 358.0},
            {Body::Venus, -10.0, 0.0,
             PlanetaryPhaseKind::Oriental, 350.0, 10.0},
            {Body::Mars, 370.0, 20.0,
             PlanetaryPhaseKind::Oriental, 10.0, 10.0},
        }};
        for (const auto& test : kPhaseCases) {
            const auto phase =
                qizheng::western::planetary_phase_at(
                    test.body, test.planet_longitude,
                    test.sun_longitude);
            check(phase && phase->body == test.body &&
                      phase->kind == test.kind &&
                      near_abs(phase->longitude_deg,
                               test.normalized, 1e-12) &&
                      near_abs(
                          phase->forward_separation_deg,
                          test.forward, 1e-9),
                  "planetary phase single case mismatch");
        }
        const auto conj_tolerance =
            qizheng::western::planetary_phase_at(
                Body::Venus, 0.0, 1e-13);
        const auto conj_after =
            qizheng::western::planetary_phase_at(
                Body::Venus, 0.0, 1e-9);
        const auto opp_before =
            qizheng::western::planetary_phase_at(
                Body::Mars, 0.0, 180.0 - 1e-9);
        const auto opp_after =
            qizheng::western::planetary_phase_at(
                Body::Mars, 0.0, 180.0 + 1e-9);
        const auto opp_tolerance =
            qizheng::western::planetary_phase_at(
                Body::Mars, 0.0, 180.0 + 1e-13);
        check(conj_tolerance &&
                  conj_tolerance->kind ==
                      PlanetaryPhaseKind::Undetermined &&
                  conj_after &&
                  conj_after->kind ==
                      PlanetaryPhaseKind::Oriental &&
                  opp_before &&
                  opp_before->kind ==
                      PlanetaryPhaseKind::Oriental &&
                  opp_after &&
                  opp_after->kind ==
                      PlanetaryPhaseKind::Occidental &&
                  opp_tolerance &&
                  opp_tolerance->kind ==
                      PlanetaryPhaseKind::Undetermined,
              "planetary phase boundary mismatch");

        const auto make_chart =
            [](const std::array<double,
                                qizheng::western::kBodyCount>&
                   longitudes) {
                const ChartRequest request{
                    2451545.0, 2451545.0, 2451545.0,
                    GeoLocation{0.0, 0.0}};
                Chart chart{
                    request,
                    qizheng::EarthOrientation{
                        0.0, 0.0, 23.4392911},
                    Angles{},
                    HouseCusps{},
                    {},
                    {}};
                for (std::size_t index = 0;
                     index <
                     qizheng::western::kBodyCount;
                     ++index) {
                    chart.bodies[index].body =
                        qizheng::western::kBodyOrder[index];
                    chart.bodies[index]
                        .ecliptic.longitude_deg =
                        longitudes[index];
                    chart.bodies[index].ecliptic
                        .latitude_deg = 0.0;
                }
                return chart;
            };
        constexpr std::array<double,
                             qizheng::western::kBodyCount>
            kPhaseLongitudes = {
                20.0, 250.0, 10.0, 30.0, 200.0,
                20.0, 300.0, 50.0, 60.0, 70.0};
        const Chart phase_chart =
            make_chart(kPhaseLongitudes);
        const auto phases =
            qizheng::western::planetary_phases(
                phase_chart);
        constexpr std::array<Body, 5> kPhaseBodies = {
            Body::Mercury, Body::Venus, Body::Mars,
            Body::Jupiter, Body::Saturn};
        constexpr std::array<PlanetaryPhaseKind, 5>
            kPhaseKinds = {
                PlanetaryPhaseKind::Oriental,
                PlanetaryPhaseKind::Occidental,
                PlanetaryPhaseKind::Undetermined,
                PlanetaryPhaseKind::Undetermined,
                PlanetaryPhaseKind::Oriental};
        constexpr std::array<double, 5> kPhaseForwards = {
            10.0, 350.0, 180.0, 0.0, 80.0};
        if (!phases) {
            std::fprintf(stderr, "planetary phases: %s\n",
                         phases.error().c_str());
            ++failures;
        } else {
            check(near_abs(phases->sun_longitude_deg,
                           20.0, 1e-12),
                  "planetary phases Sun longitude mismatch");
            for (std::size_t index = 0; index < 5;
                 ++index) {
                check(phases->bodies[index].body ==
                          kPhaseBodies[index] &&
                          phases->bodies[index].kind ==
                              kPhaseKinds[index] &&
                          near_abs(
                              phases->bodies[index]
                                  .forward_separation_deg,
                              kPhaseForwards[index],
                              1e-9),
                      "planetary phases row mismatch");
            }
        }

        auto ignored = phase_chart;
        ignored.angles = Angles{123.0, 45.0};
        ignored.houses.cusp_longitudes_deg[0] = 10.0;
        ignored.orientation.gast_deg = 200.0;
        ignored.bodies[0].house = 5;
        ignored.bodies[2]
            .longitude_speed_deg_per_day = 1.5;
        ignored.bodies[2].ecliptic.latitude_deg = 3.0;
        ignored.bodies[1].ecliptic.longitude_deg =
            std::nan("");
        ignored.bodies[7].ecliptic.longitude_deg =
            std::nan("");
        const auto ignored_result =
            qizheng::western::planetary_phases(
                ignored);
        check(ignored_result && phases &&
                  ignored_result->sun_longitude_deg ==
                      phases->sun_longitude_deg &&
                  ignored_result->bodies[0].kind ==
                      phases->bodies[0].kind &&
                  ignored_result->bodies[2].kind ==
                      phases->bodies[2].kind,
              "planetary phases should ignore angles/houses/"
              "speeds/latitudes/GMST/Moon/outer bodies");

        check(qizheng::western::planetary_phase_kind_name(
                  PlanetaryPhaseKind::Oriental) ==
                      "东出" &&
                  qizheng::western::
                          planetary_phase_kind_name(
                              PlanetaryPhaseKind::
                                  Occidental) ==
                      "西入" &&
                  qizheng::western::
                          planetary_phase_kind_name(
                              PlanetaryPhaseKind::
                                  Undetermined) ==
                      "未定" &&
                  qizheng::western::
                      planetary_phase_kind_name(
                          static_cast<
                              PlanetaryPhaseKind>(3))
                      .empty(),
              "planetary phase name mismatch");

        for (const Body unsupported :
             {Body::Sun, Body::Moon, Body::Earth,
              Body::Uranus, Body::Neptune, Body::Pluto}) {
            failures += expect_error(
                "planetary phase unsupported body",
                qizheng::western::planetary_phase_at(
                    unsupported, 10.0, 20.0));
        }
        failures += expect_error(
            "planetary phase unknown body",
            qizheng::western::planetary_phase_at(
                static_cast<Body>(99), 10.0, 20.0));
        failures += expect_error(
            "planetary phase non-finite planet longitude",
            qizheng::western::planetary_phase_at(
                Body::Venus, std::nan(""), 20.0));
        failures += expect_error(
            "planetary phase non-finite Sun longitude",
            qizheng::western::planetary_phase_at(
                Body::Venus, 10.0, std::nan("")));

        failures += expect_error(
            "planetary phases missing Sun",
            qizheng::western::planetary_phases(
                [&] {
                    auto bad = phase_chart;
                    bad.bodies[0].body = Body::Moon;
                    return bad;
                }()));
        failures += expect_error(
            "planetary phases non-finite Sun longitude",
            qizheng::western::planetary_phases(
                [&] {
                    auto bad = phase_chart;
                    bad.bodies[0]
                        .ecliptic.longitude_deg =
                        std::nan("");
                    return bad;
                }()));
        failures += expect_error(
            "planetary phases missing Mercury",
            qizheng::western::planetary_phases(
                [&] {
                    auto bad = phase_chart;
                    bad.bodies[2].body = Body::Sun;
                    return bad;
                }()));
        failures += expect_error(
            "planetary phases missing Saturn",
            qizheng::western::planetary_phases(
                [&] {
                    auto bad = phase_chart;
                    bad.bodies[6].body = Body::Sun;
                    return bad;
                }()));
        failures += expect_error(
            "planetary phases non-finite Mercury longitude",
            qizheng::western::planetary_phases(
                [&] {
                    auto bad = phase_chart;
                    bad.bodies[2]
                        .ecliptic.longitude_deg =
                        std::nan("");
                    return bad;
                }()));
        failures += expect_error(
            "planetary phases non-finite Saturn longitude",
            qizheng::western::planetary_phases(
                [&] {
                    auto bad = phase_chart;
                    bad.bodies[6]
                        .ecliptic.longitude_deg =
                        std::nan("");
                    return bad;
                }()));
    }

    {
        using qizheng::Body;
        using qizheng::GeoLocation;
        using qizheng::western::AccidentalDignity;
        using qizheng::western::AccidentalDignityKind;
        using qizheng::western::AccidentalDignityOptions;
        AccidentalDignityOptions base_options;
        base_options.include_aspects = false;
        base_options.include_besiegement = false;
        using qizheng::western::Angles;
        using qizheng::western::Chart;
        using qizheng::western::ChartRequest;
        using qizheng::western::ClassicalRuler;
        using qizheng::western::HouseCusps;
        const auto check =
            [&failures](bool condition,
                        const char* message) {
                if (!condition) {
                    std::fprintf(stderr, "%s\n", message);
                    ++failures;
                }
            };
        const auto make_houses = []() {
            HouseCusps houses;
            for (std::size_t index = 0;
                 index < qizheng::western::kHouseCount;
                 ++index) {
                houses.cusp_longitudes_deg[index] =
                    30.0 *
                    static_cast<double>(index);
            }
            return houses;
        };
        const auto make_chart =
            [&make_houses](
                const std::array<double,
                                 qizheng::western::kBodyCount>&
                    longitudes,
                const std::array<double,
                                 qizheng::western::kBodyCount>&
                    speeds) {
                const ChartRequest request{
                    2451545.0, 2451545.0, 2451545.0,
                    GeoLocation{0.0, 0.0}};
                Chart chart{
                    request,
                    qizheng::EarthOrientation{
                        0.0, 0.0, 23.4392911},
                    Angles{},
                    make_houses(),
                    {},
                    {}};
                for (std::size_t index = 0;
                     index <
                     qizheng::western::kBodyCount;
                     ++index) {
                    chart.bodies[index].body =
                        qizheng::western::kBodyOrder[index];
                    chart.bodies[index]
                        .ecliptic.longitude_deg =
                        longitudes[index];
                    chart.bodies[index].ecliptic
                        .latitude_deg = 0.0;
                    chart.bodies[index]
                        .longitude_speed_deg_per_day =
                        speeds[index];
                }
                return chart;
            };
        const auto has_component =
            [](const AccidentalDignity& row,
               AccidentalDignityKind kind) {
                for (const auto& component :
                     row.components) {
                    if (component.kind == kind) {
                        return true;
                    }
                }
                return false;
            };
        const auto check_row =
            [&check](
                const qizheng::western::
                    AccidentalDignitySet* set,
                std::size_t index,
                std::uint8_t house, int total,
                const std::vector<std::pair<
                    AccidentalDignityKind, int>>&
                    expected,
                const char* label) {
                if (set == nullptr) {
                    std::fprintf(stderr,
                                 "%s: missing set\n",
                                 label);
                    return;
                }
                const auto& row = set->bodies[index];
                check(row.ruler ==
                              static_cast<ClassicalRuler>(
                                  index) &&
                          row.house == house &&
                          row.total_score == total &&
                          row.components.size() ==
                              expected.size(),
                      label);
                for (std::size_t component_index = 0;
                     component_index < expected.size() &&
                     component_index <
                         row.components.size();
                     ++component_index) {
                    check(
                        row.components[component_index]
                                    .kind ==
                                expected[component_index]
                                    .first &&
                            row.components[component_index]
                                    .weight ==
                                expected[component_index]
                                    .second,
                        label);
                }
            };

        constexpr std::array<double,
                             qizheng::western::kBodyCount>
            kMainLongitudes = {
                280.0, 10.0, 110.0, 190.0, 250.0,
                345.0, 165.0, 0.0, 0.0, 0.0};
        constexpr std::array<double,
                             qizheng::western::kBodyCount>
            kMainSpeeds = {
                1.0, 12.0, 1.2, -0.5, 0.4,
                0.1, -0.05, 0.0, 0.0, 0.0};
        const Chart main_chart =
            make_chart(kMainLongitudes, kMainSpeeds);
        const auto main =
            qizheng::western::accidental_dignities(
                main_chart, base_options);
        if (!main) {
            std::fprintf(stderr,
                         "accidental dignities: %s\n",
                         main.error().c_str());
            ++failures;
        }
        const auto* main_ptr =
            main ? &*main : nullptr;
        check_row(
            main_ptr, 0, 10, 7,
            {{AccidentalDignityKind::House, 5},
             {AccidentalDignityKind::SwiftMotion, 2}},
            "accidental main Sun mismatch");
        check_row(
            main_ptr, 1, 1, 10,
            {{AccidentalDignityKind::House, 5},
             {AccidentalDignityKind::SlowMotion, -2},
             {AccidentalDignityKind::FreeFromSun, 5},
             {AccidentalDignityKind::MoonWaxing, 2}},
            "accidental main Moon mismatch");
        check_row(
            main_ptr, 2, 4, 13,
            {{AccidentalDignityKind::House, 4},
             {AccidentalDignityKind::DirectMotion, 4},
             {AccidentalDignityKind::SwiftMotion, 2},
             {AccidentalDignityKind::FreeFromSun, 5},
             {AccidentalDignityKind::InferiorOriental, -2}},
            "accidental main Mercury mismatch");
        check_row(
            main_ptr, 3, 7, 0,
            {{AccidentalDignityKind::House, 4},
             {AccidentalDignityKind::RetrogradeMotion, -5},
             {AccidentalDignityKind::SlowMotion, -2},
             {AccidentalDignityKind::FreeFromSun, 5},
             {AccidentalDignityKind::InferiorOriental, -2}},
            "accidental main Venus mismatch");
        check_row(
            main_ptr, 4, 9, 11,
            {{AccidentalDignityKind::House, 2},
             {AccidentalDignityKind::DirectMotion, 4},
             {AccidentalDignityKind::SlowMotion, -2},
             {AccidentalDignityKind::FreeFromSun, 5},
             {AccidentalDignityKind::SuperiorOriental, 2}},
            "accidental main Mars mismatch");
        check_row(
            main_ptr, 5, 12, 4,
            {{AccidentalDignityKind::House, -5},
             {AccidentalDignityKind::DirectMotion, 4},
             {AccidentalDignityKind::SwiftMotion, 2},
             {AccidentalDignityKind::FreeFromSun, 5},
             {AccidentalDignityKind::SuperiorOccidental, -2}},
            "accidental main Jupiter mismatch");
        check_row(
            main_ptr, 6, 6, -2,
            {{AccidentalDignityKind::House, -2},
             {AccidentalDignityKind::RetrogradeMotion, -5},
             {AccidentalDignityKind::SlowMotion, -2},
             {AccidentalDignityKind::FreeFromSun, 5},
             {AccidentalDignityKind::SuperiorOriental, 2}},
            "accidental main Saturn mismatch");

        constexpr std::array<double,
                             qizheng::western::kBodyCount>
            kBandLongitudes = {
                0.0, 190.0, 5.0, 10.0, 0.2,
                17.5, 180.0, 0.0, 0.0, 0.0};
        constexpr std::array<double,
                             qizheng::western::kBodyCount>
            kBandSpeeds = {
                1.0, 12.0, 1.0, 1.0, 1.0,
                1.0, 1.0, 0.0, 0.0, 0.0};
        const Chart band_chart =
            make_chart(kBandLongitudes, kBandSpeeds);
        const auto band =
            qizheng::western::accidental_dignities(
                band_chart, base_options);
        if (!band) {
            std::fprintf(stderr,
                         "accidental bands: %s\n",
                         band.error().c_str());
            ++failures;
        }
        const auto* band_ptr =
            band ? &*band : nullptr;
        check_row(
            band_ptr, 0, 1, 7,
            {{AccidentalDignityKind::House, 5},
             {AccidentalDignityKind::SwiftMotion, 2}},
            "accidental bands Sun mismatch");
        check_row(
            band_ptr, 1, 7, 5,
            {{AccidentalDignityKind::House, 4},
             {AccidentalDignityKind::SlowMotion, -2},
             {AccidentalDignityKind::FreeFromSun, 5},
             {AccidentalDignityKind::MoonWaning, -2}},
            "accidental bands Moon mismatch");
        check_row(
            band_ptr, 2, 1, 8,
            {{AccidentalDignityKind::House, 5},
             {AccidentalDignityKind::DirectMotion, 4},
             {AccidentalDignityKind::SwiftMotion, 2},
             {AccidentalDignityKind::Combust, -5},
             {AccidentalDignityKind::InferiorOccidental, 2}},
            "accidental bands Mercury mismatch");
        check_row(
            band_ptr, 3, 1, 9,
            {{AccidentalDignityKind::House, 5},
             {AccidentalDignityKind::DirectMotion, 4},
             {AccidentalDignityKind::SwiftMotion, 2},
             {AccidentalDignityKind::UnderBeams, -4},
             {AccidentalDignityKind::InferiorOccidental, 2}},
            "accidental bands Venus mismatch");
        check_row(
            band_ptr, 4, 1, 14,
            {{AccidentalDignityKind::House, 5},
             {AccidentalDignityKind::DirectMotion, 4},
             {AccidentalDignityKind::SwiftMotion, 2},
             {AccidentalDignityKind::Cazimi, 5},
             {AccidentalDignityKind::SuperiorOccidental, -2}},
            "accidental bands Mars mismatch");
        check_row(
            band_ptr, 5, 1, 14,
            {{AccidentalDignityKind::House, 5},
             {AccidentalDignityKind::DirectMotion, 4},
             {AccidentalDignityKind::SwiftMotion, 2},
             {AccidentalDignityKind::FreeFromSun, 5},
             {AccidentalDignityKind::SuperiorOccidental, -2}},
            "accidental bands Jupiter mismatch");
        check_row(
            band_ptr, 6, 7, 15,
            {{AccidentalDignityKind::House, 4},
             {AccidentalDignityKind::DirectMotion, 4},
             {AccidentalDignityKind::SwiftMotion, 2},
             {AccidentalDignityKind::FreeFromSun, 5}},
            "accidental bands Saturn mismatch");

        auto conjunction = band_chart;
        conjunction.bodies[2].ecliptic.longitude_deg =
            0.0;
        const auto conjunction_result =
            qizheng::western::accidental_dignities(
                conjunction, base_options);
        check(conjunction_result &&
                  conjunction_result->bodies[2]
                          .total_score == 16 &&
                  has_component(
                      conjunction_result->bodies[2],
                      AccidentalDignityKind::Cazimi) &&
                  !has_component(
                      conjunction_result->bodies[2],
                      AccidentalDignityKind::
                          InferiorOriental) &&
                  !has_component(
                      conjunction_result->bodies[2],
                      AccidentalDignityKind::
                          InferiorOccidental),
              "accidental conjunction boundary mismatch");

        auto new_moon = band_chart;
        new_moon.bodies[1].ecliptic.longitude_deg = 0.0;
        const auto new_moon_result =
            qizheng::western::accidental_dignities(
                new_moon, base_options);
        check(new_moon_result &&
                  new_moon_result->bodies[1]
                          .total_score == 8 &&
                  !has_component(
                      new_moon_result->bodies[1],
                      AccidentalDignityKind::MoonWaxing) &&
                  !has_component(
                      new_moon_result->bodies[1],
                      AccidentalDignityKind::MoonWaning) &&
                  has_component(
                      new_moon_result->bodies[1],
                      AccidentalDignityKind::Cazimi),
              "accidental new moon boundary mismatch");

        auto full_moon = band_chart;
        full_moon.bodies[1].ecliptic.longitude_deg =
            180.0;
        const auto full_moon_result =
            qizheng::western::accidental_dignities(
                full_moon, base_options);
        check(full_moon_result &&
                  full_moon_result->bodies[1]
                          .total_score == 7 &&
                  !has_component(
                      full_moon_result->bodies[1],
                      AccidentalDignityKind::MoonWaxing) &&
                  !has_component(
                      full_moon_result->bodies[1],
                      AccidentalDignityKind::MoonWaning) &&
                  has_component(
                      full_moon_result->bodies[1],
                      AccidentalDignityKind::FreeFromSun),
              "accidental full moon boundary mismatch");

        auto luminary_retro = band_chart;
        luminary_retro.bodies[0]
            .longitude_speed_deg_per_day = -1.0;
        luminary_retro.bodies[1]
            .longitude_speed_deg_per_day = -1.0;
        const auto luminary_retro_result =
            qizheng::western::accidental_dignities(
                luminary_retro, base_options);
        check(luminary_retro_result &&
                  !has_component(
                      luminary_retro_result->bodies[0],
                      AccidentalDignityKind::RetrogradeMotion) &&
                  !has_component(
                      luminary_retro_result->bodies[0],
                      AccidentalDignityKind::DirectMotion) &&
                  has_component(
                      luminary_retro_result->bodies[0],
                      AccidentalDignityKind::SlowMotion) &&
                  !has_component(
                      luminary_retro_result->bodies[1],
                      AccidentalDignityKind::RetrogradeMotion) &&
                  !has_component(
                      luminary_retro_result->bodies[1],
                      AccidentalDignityKind::DirectMotion),
              "accidental luminary motion mismatch");

        auto stationary = band_chart;
        stationary.bodies[4]
            .longitude_speed_deg_per_day = 0.0;
        const auto stationary_result =
            qizheng::western::accidental_dignities(
                stationary, base_options);
        check(stationary_result &&
                  !has_component(
                      stationary_result->bodies[4],
                      AccidentalDignityKind::DirectMotion) &&
                  !has_component(
                      stationary_result->bodies[4],
                      AccidentalDignityKind::RetrogradeMotion) &&
                  has_component(
                      stationary_result->bodies[4],
                      AccidentalDignityKind::SlowMotion),
              "accidental stationary mismatch");

        auto mean_speed = band_chart;
        mean_speed.bodies[4]
            .longitude_speed_deg_per_day =
            (31.0 + 27.0 / 60.0) / 60.0;
        const auto mean_speed_result =
            qizheng::western::accidental_dignities(
                mean_speed, base_options);
        check(mean_speed_result &&
                  !has_component(
                      mean_speed_result->bodies[4],
                      AccidentalDignityKind::SwiftMotion) &&
                  !has_component(
                      mean_speed_result->bodies[4],
                      AccidentalDignityKind::SlowMotion) &&
                  has_component(
                      mean_speed_result->bodies[4],
                      AccidentalDignityKind::DirectMotion),
              "accidental mean speed mismatch");

        auto ignored = main_chart;
        ignored.angles = Angles{123.0, 45.0};
        ignored.orientation.gast_deg = 200.0;
        ignored.orientation.true_obliquity_deg = 30.0;
        ignored.request.location =
            GeoLocation{90.0, 0.0};
        ignored.bodies[0].ecliptic.latitude_deg =
            std::nan("");
        ignored.bodies[2].house = 5;
        ignored.bodies[7].ecliptic.longitude_deg =
            std::nan("");
        for (auto& body : ignored.bodies) {
            body.retrograde = true;
        }
        const auto ignored_result =
            qizheng::western::accidental_dignities(
                ignored, base_options);
        bool ignored_ok =
            main && ignored_result &&
            main->bodies.size() ==
                ignored_result->bodies.size();
        if (ignored_ok) {
            for (std::size_t index = 0;
                 index < main->bodies.size();
                 ++index) {
                const auto& left =
                    main->bodies[index];
                const auto& right =
                    ignored_result->bodies[index];
                if (left.house != right.house ||
                    left.total_score !=
                        right.total_score ||
                    left.components.size() !=
                        right.components.size()) {
                    ignored_ok = false;
                    break;
                }
                for (std::size_t component_index = 0;
                     component_index <
                     left.components.size();
                     ++component_index) {
                    if (left.components[component_index]
                                .kind !=
                            right.components
                                [component_index]
                                    .kind ||
                        left.components[component_index]
                                .weight !=
                            right.components
                                [component_index]
                                    .weight) {
                        ignored_ok = false;
                        break;
                    }
                }
            }
        }
        check(ignored_ok,
              "accidental dignities should ignore "
              "latitude/angles/orientation/location/"
              "retrograde flag/stored house/outer bodies");

        AccidentalDignityOptions custom_options;
        custom_options.include_aspects = false;
        custom_options.include_besiegement = false;
        custom_options.solar_proximity.cazimi_orb_deg =
            0.5;
        custom_options.solar_proximity.combust_orb_deg =
            3.0;
        custom_options.solar_proximity.beams_orb_deg =
            20.0;
        const auto custom_result =
            qizheng::western::accidental_dignities(
                band_chart, custom_options);
        check(custom_result &&
                  near_abs(custom_result->options
                               .solar_proximity
                               .combust_orb_deg,
                           3.0, 1e-12) &&
                  has_component(
                      custom_result->bodies[2],
                      AccidentalDignityKind::
                          UnderBeams) &&
                  !has_component(
                      custom_result->bodies[2],
                      AccidentalDignityKind::Combust) &&
                  has_component(
                      custom_result->bodies[5],
                      AccidentalDignityKind::
                          UnderBeams) &&
                  !has_component(
                      custom_result->bodies[5],
                      AccidentalDignityKind::
                          FreeFromSun),
              "accidental custom solar options mismatch");

        constexpr std::array<
            std::pair<AccidentalDignityKind,
                      std::string_view>,
            15>
            kKindNames = {{
                {AccidentalDignityKind::House, "宫位"},
                {AccidentalDignityKind::DirectMotion,
                 "顺行"},
                {AccidentalDignityKind::RetrogradeMotion,
                 "逆行"},
                {AccidentalDignityKind::SwiftMotion,
                 "快行"},
                {AccidentalDignityKind::SlowMotion,
                 "慢行"},
                {AccidentalDignityKind::Cazimi, "日核"},
                {AccidentalDignityKind::Combust, "焦伤"},
                {AccidentalDignityKind::UnderBeams,
                 "光束下"},
                {AccidentalDignityKind::FreeFromSun,
                 "远离太阳"},
                {AccidentalDignityKind::MoonWaxing,
                 "月盈"},
                {AccidentalDignityKind::MoonWaning,
                 "月亏"},
                {AccidentalDignityKind::SuperiorOriental,
                 "优等东出"},
                {AccidentalDignityKind::SuperiorOccidental,
                 "优等西入"},
                {AccidentalDignityKind::InferiorOriental,
                 "劣等东出"},
                {AccidentalDignityKind::InferiorOccidental,
                 "劣等西入"},
            }};
        for (const auto& [kind, name] : kKindNames) {
            check(qizheng::western::
                          accidental_dignity_kind_name(
                              kind) == name,
                  "accidental dignity kind name mismatch");
        }
        check(qizheng::western::
                  accidental_dignity_kind_name(
                      static_cast<
                          AccidentalDignityKind>(99))
                  .empty(),
              "unknown accidental dignity kind name");

        failures += expect_error(
            "accidental dignities missing Sun",
            qizheng::western::accidental_dignities(
                [&] {
                    auto bad = main_chart;
                    bad.bodies[0].body = Body::Moon;
                    return bad;
                }()));
        failures += expect_error(
            "accidental dignities missing Moon",
            qizheng::western::accidental_dignities(
                [&] {
                    auto bad = main_chart;
                    bad.bodies[1].body = Body::Sun;
                    return bad;
                }()));
        failures += expect_error(
            "accidental dignities missing Saturn",
            qizheng::western::accidental_dignities(
                [&] {
                    auto bad = main_chart;
                    bad.bodies[6].body = Body::Sun;
                    return bad;
                }()));
        failures += expect_error(
            "accidental dignities non-finite Sun longitude",
            qizheng::western::accidental_dignities(
                [&] {
                    auto bad = main_chart;
                    bad.bodies[0]
                        .ecliptic.longitude_deg =
                        std::nan("");
                    return bad;
                }()));
        failures += expect_error(
            "accidental dignities non-finite Moon speed",
            qizheng::western::accidental_dignities(
                [&] {
                    auto bad = main_chart;
                    bad.bodies[1]
                        .longitude_speed_deg_per_day =
                        std::nan("");
                    return bad;
                }()));
        failures += expect_error(
            "accidental dignities non-finite Saturn speed",
            qizheng::western::accidental_dignities(
                [&] {
                    auto bad = main_chart;
                    bad.bodies[6]
                        .longitude_speed_deg_per_day =
                        std::nan("");
                    return bad;
                }()));
        failures += expect_error(
            "accidental dignities houses not covering",
            qizheng::western::accidental_dignities(
                [&] {
                    auto bad = main_chart;
                    bad.houses = HouseCusps{};
                    return bad;
                }()));
        failures += expect_error(
            "accidental dignities non-finite cusp",
            qizheng::western::accidental_dignities(
                [&] {
                    auto bad = main_chart;
                    bad.houses.cusp_longitudes_deg[4] =
                        std::nan("");
                    return bad;
                }()));
        AccidentalDignityOptions bad_options;
        bad_options.solar_proximity.cazimi_orb_deg =
            10.0;
        bad_options.solar_proximity.combust_orb_deg =
            5.0;
        failures += expect_error(
            "accidental dignities invalid solar options",
            qizheng::western::accidental_dignities(
                main_chart, bad_options));
        AccidentalDignityOptions bad_beams;
        bad_beams.solar_proximity.beams_orb_deg =
            180.0;
        failures += expect_error(
            "accidental dignities beams at 180",
            qizheng::western::accidental_dignities(
                main_chart, bad_beams));
        AccidentalDignityOptions nan_beams;
        nan_beams.solar_proximity.beams_orb_deg =
            std::nan("");
        failures += expect_error(
            "accidental dignities non-finite beams",
            qizheng::western::accidental_dignities(
                main_chart, nan_beams));
    }

    {
        using qizheng::Body;
        using qizheng::GeoLocation;
        using qizheng::western::AccidentalDignity;
        using qizheng::western::AccidentalDignityComponent;
        using qizheng::western::AccidentalDignityKind;
        using qizheng::western::AccidentalDignityOptions;
        using qizheng::western::Angles;
        using qizheng::western::Chart;
        using qizheng::western::ChartRequest;
        using qizheng::western::HouseCusps;
        const auto check =
            [&failures](bool condition,
                        const char* message) {
                if (!condition) {
                    std::fprintf(stderr, "%s\n", message);
                    ++failures;
                }
            };
        const auto make_houses = []() {
            HouseCusps houses;
            for (std::size_t index = 0;
                 index < qizheng::western::kHouseCount;
                 ++index) {
                houses.cusp_longitudes_deg[index] =
                    30.0 *
                    static_cast<double>(index);
            }
            return houses;
        };
        const auto make_chart =
            [&make_houses](
                const std::array<double,
                                 qizheng::western::kBodyCount>&
                    longitudes,
                const std::array<double,
                                 qizheng::western::kBodyCount>&
                    speeds) {
                const ChartRequest request{
                    2451545.0, 2451545.0, 2451545.0,
                    GeoLocation{0.0, 0.0}};
                Chart chart{
                    request,
                    qizheng::EarthOrientation{
                        0.0, 0.0, 23.4392911},
                    Angles{},
                    make_houses(),
                    {},
                    {}};
                for (std::size_t index = 0;
                     index <
                     qizheng::western::kBodyCount;
                     ++index) {
                    chart.bodies[index].body =
                        qizheng::western::kBodyOrder[index];
                    chart.bodies[index]
                        .ecliptic.longitude_deg =
                        longitudes[index];
                    chart.bodies[index].ecliptic
                        .latitude_deg = 0.0;
                    chart.bodies[index]
                        .longitude_speed_deg_per_day =
                        speeds[index];
                }
                return chart;
            };
        const auto has_kind =
            [](const AccidentalDignity& row,
               AccidentalDignityKind kind) {
                for (const auto& component :
                     row.components) {
                    if (component.kind == kind) {
                        return true;
                    }
                }
                return false;
            };
        const auto count_kind =
            [](const AccidentalDignity& row,
               AccidentalDignityKind kind) {
                std::size_t count = 0;
                for (const auto& component :
                     row.components) {
                    if (component.kind == kind) {
                        ++count;
                    }
                }
                return count;
            };
        const auto find_witness =
            [](const AccidentalDignity& row,
               AccidentalDignityKind kind,
               Body witness)
            -> const AccidentalDignityComponent* {
                for (const auto& component :
                     row.components) {
                    if (component.kind == kind &&
                        component.witness &&
                        *component.witness == witness) {
                        return &component;
                    }
                }
                return nullptr;
            };
        constexpr std::array<
            AccidentalDignityKind, 7>
            kExtendedKinds = {
                AccidentalDignityKind::BeneficConjunction,
                AccidentalDignityKind::BeneficTrine,
                AccidentalDignityKind::BeneficSextile,
                AccidentalDignityKind::MaleficConjunction,
                AccidentalDignityKind::MaleficOpposition,
                AccidentalDignityKind::MaleficSquare,
                AccidentalDignityKind::Besieged};

        constexpr std::array<double,
                             qizheng::western::kBodyCount>
            kAspectLongitudes = {
                0.0, 45.0, 60.0, 0.0, 0.0,
                120.0, 180.0, 0.0, 0.0, 0.0};
        constexpr std::array<double,
                             qizheng::western::kBodyCount>
            kUnitSpeeds = {
                1.0, 1.0, 1.0, 1.0, 1.0, 1.0, 1.0,
                0.0, 0.0, 0.0};
        const Chart aspect_chart =
            make_chart(kAspectLongitudes, kUnitSpeeds);
        AccidentalDignityOptions base_options;
        base_options.include_aspects = false;
        base_options.include_besiegement = false;
        const auto aspect_base =
            qizheng::western::accidental_dignities(
                aspect_chart, base_options);
        const auto aspect_full =
            qizheng::western::accidental_dignities(
                aspect_chart);
        if (!aspect_base || !aspect_full) {
            std::fprintf(stderr,
                         "accidental aspects input: %s / %s\n",
                         aspect_base
                             ? "ok"
                             : aspect_base.error().c_str(),
                         aspect_full
                             ? "ok"
                             : aspect_full.error().c_str());
            ++failures;
        } else {
            check(!aspect_base->options.include_aspects &&
                      !aspect_base->options
                           .include_besiegement,
                  "accidental aspects base option echo");
            for (const auto& row :
                 aspect_base->bodies) {
                for (const auto kind : kExtendedKinds) {
                    check(!has_kind(row, kind),
                          "accidental base should not "
                          "include extended kind");
                }
            }
            constexpr std::array<int, 7>
                kBaseTotals = {7, 8, 14, 16, 16, 12, 15};
            constexpr std::array<int, 7>
                kFullTotals = {7, 8, 20, 11, 21, 16, 14};
            for (std::size_t index = 0;
                 index < 7; ++index) {
                check(aspect_base->bodies[index]
                              .total_score ==
                          kBaseTotals[index] &&
                          aspect_full->bodies[index]
                                  .total_score ==
                              kFullTotals[index],
                      "accidental aspect totals mismatch");
            }
            const auto& sun = aspect_full->bodies[0];
            check(find_witness(
                      sun,
                      AccidentalDignityKind::
                          BeneficConjunction,
                      Body::Venus) &&
                      find_witness(
                          sun,
                          AccidentalDignityKind::
                              BeneficConjunction,
                          Body::Venus)
                              ->weight == 5 &&
                      find_witness(
                          sun,
                          AccidentalDignityKind::
                              BeneficTrine,
                          Body::Jupiter) &&
                      find_witness(
                          sun,
                          AccidentalDignityKind::
                              BeneficTrine,
                          Body::Jupiter)
                              ->weight == 4 &&
                      find_witness(
                          sun,
                          AccidentalDignityKind::
                              MaleficConjunction,
                          Body::Mars) &&
                      find_witness(
                          sun,
                          AccidentalDignityKind::
                              MaleficConjunction,
                          Body::Mars)
                              ->weight == -5 &&
                      find_witness(
                          sun,
                          AccidentalDignityKind::
                              MaleficOpposition,
                          Body::Saturn) &&
                      find_witness(
                          sun,
                          AccidentalDignityKind::
                              MaleficOpposition,
                          Body::Saturn)
                              ->weight == -4 &&
                      !has_kind(
                          sun,
                          AccidentalDignityKind::
                              BeneficSextile),
                  "accidental Sun aspects mismatch");
            const auto& mercury =
                aspect_full->bodies[2];
            check(find_witness(
                      mercury,
                      AccidentalDignityKind::
                          BeneficSextile,
                      Body::Venus) &&
                      find_witness(
                          mercury,
                          AccidentalDignityKind::
                              BeneficSextile,
                          Body::Jupiter) &&
                      count_kind(
                          mercury,
                          AccidentalDignityKind::
                              BeneficSextile) == 2,
                  "accidental Mercury multiple sextiles "
                  "mismatch");
            const auto& venus =
                aspect_full->bodies[3];
            check(find_witness(
                      venus,
                      AccidentalDignityKind::
                          BeneficTrine,
                      Body::Jupiter) &&
                      find_witness(
                          venus,
                          AccidentalDignityKind::
                              MaleficConjunction,
                          Body::Mars) &&
                      find_witness(
                          venus,
                          AccidentalDignityKind::
                              MaleficOpposition,
                          Body::Saturn),
                  "accidental Venus aspects mismatch");
            const auto& mars =
                aspect_full->bodies[4];
            check(find_witness(
                      mars,
                      AccidentalDignityKind::
                          BeneficConjunction,
                      Body::Venus) &&
                      find_witness(
                          mars,
                          AccidentalDignityKind::
                              BeneficTrine,
                          Body::Jupiter) &&
                      find_witness(
                          mars,
                          AccidentalDignityKind::
                              MaleficOpposition,
                          Body::Saturn) &&
                      find_witness(
                          mars,
                          AccidentalDignityKind::
                              MaleficOpposition,
                          Body::Mars) == nullptr,
                  "accidental Mars aspects mismatch");
            const auto& jupiter =
                aspect_full->bodies[5];
            check(find_witness(
                      jupiter,
                      AccidentalDignityKind::
                          BeneficTrine,
                      Body::Venus) &&
                      find_witness(
                          jupiter,
                          AccidentalDignityKind::
                              BeneficConjunction,
                          Body::Jupiter) == nullptr,
                  "accidental Jupiter self witness "
                  "mismatch");
            const auto& saturn =
                aspect_full->bodies[6];
            check(find_witness(
                      saturn,
                      AccidentalDignityKind::
                          MaleficOpposition,
                      Body::Mars) &&
                      find_witness(
                          saturn,
                          AccidentalDignityKind::
                              BeneficSextile,
                          Body::Jupiter) &&
                      count_kind(
                          saturn,
                          AccidentalDignityKind::
                              MaleficOpposition) == 1,
                  "accidental Saturn aspects mismatch");
            check(!has_kind(aspect_full->bodies[1],
                            AccidentalDignityKind::
                                BeneficConjunction) &&
                      !has_kind(aspect_full->bodies[1],
                                AccidentalDignityKind::
                                    BeneficSextile),
                  "accidental Moon aspects mismatch");
            for (const auto& component :
                 aspect_full->bodies[0].components) {
                if (component.kind ==
                        AccidentalDignityKind::House ||
                    component.kind ==
                        AccidentalDignityKind::SwiftMotion) {
                    check(!component.witness.has_value(),
                          "accidental base component should "
                          "have no witness");
                }
            }

            constexpr std::array<double,
                                 qizheng::western::kBodyCount>
                kBoundaryLongitudes = {
                    0.0, 300.0, 300.0, 59.5, 0.0,
                    121.0, 180.0, 0.0, 0.0, 0.0};
            const Chart boundary_chart =
                make_chart(kBoundaryLongitudes,
                           kUnitSpeeds);
            const auto boundary_result =
                qizheng::western::accidental_dignities(
                    boundary_chart);
            check(boundary_result &&
                      find_witness(
                          boundary_result->bodies[0],
                          AccidentalDignityKind::
                              BeneficSextile,
                          Body::Venus) &&
                      find_witness(
                          boundary_result->bodies[0],
                          AccidentalDignityKind::
                              BeneficTrine,
                          Body::Jupiter) == nullptr &&
                      find_witness(
                          boundary_result->bodies[0],
                          AccidentalDignityKind::
                              MaleficConjunction,
                          Body::Mars) &&
                      find_witness(
                          boundary_result->bodies[0],
                          AccidentalDignityKind::
                              MaleficOpposition,
                          Body::Saturn),
                  "accidental partile boundary mismatch");
            AccidentalDignityOptions wide_options;
            wide_options.partile_orb_deg = 1.5;
            const auto wide_result =
                qizheng::western::accidental_dignities(
                    boundary_chart, wide_options);
            check(wide_result &&
                      find_witness(
                          wide_result->bodies[0],
                          AccidentalDignityKind::
                              BeneficTrine,
                          Body::Jupiter),
                  "accidental wide partile orb mismatch");
            AccidentalDignityOptions zero_orb;
            zero_orb.partile_orb_deg = 0.0;
            const auto zero_result =
                qizheng::western::accidental_dignities(
                    boundary_chart, zero_orb);
            check(zero_result &&
                      !has_kind(
                          zero_result->bodies[0],
                          AccidentalDignityKind::
                              BeneficSextile) &&
                      !has_kind(
                          zero_result->bodies[0],
                          AccidentalDignityKind::
                              MaleficConjunction) &&
                      !has_kind(
                          zero_result->bodies[0],
                          AccidentalDignityKind::
                              MaleficOpposition),
                  "accidental zero partile orb mismatch");

            constexpr std::array<double,
                                 qizheng::western::kBodyCount>
                kSiegeLongitudes = {
                    100.0, 300.0, 300.0, 300.0, 95.0,
                    300.0, 106.0, 0.0, 0.0, 0.0};
            const Chart siege_chart =
                make_chart(kSiegeLongitudes, kUnitSpeeds);
            const auto siege_base =
                qizheng::western::accidental_dignities(
                    siege_chart, base_options);
            const auto siege_default =
                qizheng::western::accidental_dignities(
                    siege_chart);
            check(siege_base && siege_default &&
                      siege_base->bodies[0].total_score ==
                          6 &&
                      siege_default->bodies[0]
                              .total_score == 1 &&
                      has_kind(
                          siege_default->bodies[0],
                          AccidentalDignityKind::
                              Besieged) &&
                      !has_kind(
                          siege_base->bodies[0],
                          AccidentalDignityKind::
                              Besieged),
                  "accidental besiegement mismatch");
            if (siege_default) {
                for (const auto& component :
                     siege_default->bodies[0]
                         .components) {
                    if (component.kind ==
                        AccidentalDignityKind::Besieged) {
                        check(!component.witness
                                   .has_value() &&
                                  component.weight == -5,
                              "accidental besieged component "
                              "mismatch");
                    }
                }
            }
            AccidentalDignityOptions siege_5;
            siege_5.besiegement_orb_deg = 5.0;
            const auto siege_5_result =
                qizheng::western::accidental_dignities(
                    siege_chart, siege_5);
            check(siege_5_result &&
                      !has_kind(
                          siege_5_result->bodies[0],
                          AccidentalDignityKind::
                              Besieged) &&
                      siege_5_result->bodies[0]
                              .total_score == 6,
                  "accidental besiegement orb 5 mismatch");
            AccidentalDignityOptions siege_6;
            siege_6.besiegement_orb_deg = 6.0;
            const auto siege_6_result =
                qizheng::western::accidental_dignities(
                    siege_chart, siege_6);
            check(siege_6_result &&
                      has_kind(
                          siege_6_result->bodies[0],
                          AccidentalDignityKind::
                              Besieged),
                  "accidental besiegement orb 6 mismatch");

            constexpr std::array<double,
                                 qizheng::western::kBodyCount>
                kDoubleLongitudes = {
                    0.0, 300.0, 300.0, 0.0, 300.0,
                    0.0, 300.0, 0.0, 0.0, 0.0};
            const Chart double_chart =
                make_chart(kDoubleLongitudes,
                           kUnitSpeeds);
            const auto double_result =
                qizheng::western::accidental_dignities(
                    double_chart);
            check(double_result &&
                      count_kind(
                          double_result->bodies[0],
                          AccidentalDignityKind::
                              BeneficConjunction) == 2 &&
                      find_witness(
                          double_result->bodies[0],
                          AccidentalDignityKind::
                              BeneficConjunction,
                          Body::Venus) &&
                      find_witness(
                          double_result->bodies[0],
                          AccidentalDignityKind::
                              BeneficConjunction,
                          Body::Jupiter) &&
                      count_kind(
                          double_result->bodies[5],
                          AccidentalDignityKind::
                              BeneficConjunction) == 1 &&
                      find_witness(
                          double_result->bodies[5],
                          AccidentalDignityKind::
                              BeneficConjunction,
                          Body::Jupiter) == nullptr &&
                      find_witness(
                          double_result->bodies[6],
                          AccidentalDignityKind::
                              MaleficConjunction,
                          Body::Mars),
                  "accidental multiple witnesses mismatch");
        }
        constexpr std::array<
            std::pair<AccidentalDignityKind,
                      std::string_view>,
            7>
            kExtendedNames = {{
                {AccidentalDignityKind::BeneficConjunction,
                 "吉星合相"},
                {AccidentalDignityKind::BeneficTrine,
                 "吉星拱相"},
                {AccidentalDignityKind::BeneficSextile,
                 "吉星六合"},
                {AccidentalDignityKind::MaleficConjunction,
                 "凶星合相"},
                {AccidentalDignityKind::MaleficOpposition,
                 "凶星冲相"},
                {AccidentalDignityKind::MaleficSquare,
                 "凶星刑相"},
                {AccidentalDignityKind::Besieged,
                 "火土夹宫"},
            }};
        for (const auto& [kind, name] :
             kExtendedNames) {
            check(qizheng::western::
                          accidental_dignity_kind_name(
                              kind) == name,
                  "accidental extended kind name mismatch");
        }
        constexpr std::array<
            std::pair<AccidentalDignityKind,
                      std::string_view>,
            5>
            kEphemerisNames = {{
                {AccidentalDignityKind::
                     NorthNodeConjunction,
                 "北交点合相"},
                {AccidentalDignityKind::
                     SouthNodeConjunction,
                 "南交点合相"},
                {AccidentalDignityKind::
                     RegulusConjunction,
                 "轩辕十四合相"},
                {AccidentalDignityKind::
                     SpicaConjunction,
                 "角宿一合相"},
                {AccidentalDignityKind::
                     AlgolConjunction,
                 "大陵五合相"},
            }};
        for (const auto& [kind, name] :
             kEphemerisNames) {
            check(qizheng::western::
                          accidental_dignity_kind_name(
                              kind) == name,
                  "accidental ephemeris kind name mismatch");
        }
        AccidentalDignityOptions bad_orb;
        bad_orb.partile_orb_deg = 30.0;
        failures += expect_error(
            "accidental partile orb 30",
            qizheng::western::accidental_dignities(
                aspect_chart, bad_orb));
        bad_orb.partile_orb_deg = -1.0;
        failures += expect_error(
            "accidental partile orb negative",
            qizheng::western::accidental_dignities(
                aspect_chart, bad_orb));
        bad_orb.partile_orb_deg = std::nan("");
        failures += expect_error(
            "accidental partile orb non-finite",
            qizheng::western::accidental_dignities(
                aspect_chart, bad_orb));
        AccidentalDignityOptions bad_siege;
        bad_siege.besiegement_orb_deg = 180.0;
        failures += expect_error(
            "accidental besiegement orb 180",
            qizheng::western::accidental_dignities(
                aspect_chart, bad_siege));
        bad_siege.besiegement_orb_deg = -1.0;
        failures += expect_error(
            "accidental besiegement orb negative",
            qizheng::western::accidental_dignities(
                aspect_chart, bad_siege));
        bad_siege.besiegement_orb_deg = std::nan("");
        failures += expect_error(
            "accidental besiegement orb non-finite",
            qizheng::western::accidental_dignities(
                aspect_chart, bad_siege));
    }

    {
        using qizheng::Body;
        using qizheng::GeoLocation;
        using qizheng::western::Angles;
        using qizheng::western::Chart;
        using qizheng::western::ChartRequest;
        using qizheng::western::DignityOptions;
        using qizheng::western::DignityTotalOptions;
        using qizheng::western::HouseCusps;
        using qizheng::western::TriplicitySystem;
        const auto check =
            [&failures](bool condition,
                        const char* message) {
                if (!condition) {
                    std::fprintf(stderr, "%s\n", message);
                    ++failures;
                }
            };
        const auto make_houses = []() {
            HouseCusps houses;
            for (std::size_t index = 0;
                 index < qizheng::western::kHouseCount;
                 ++index) {
                houses.cusp_longitudes_deg[index] =
                    30.0 *
                    static_cast<double>(index);
            }
            return houses;
        };
        const auto make_chart =
            [&make_houses](
                const std::array<double,
                                 qizheng::western::kBodyCount>&
                    longitudes) {
                const ChartRequest request{
                    2451545.0, 2451545.0, 2451545.0,
                    GeoLocation{0.0, 0.0}};
                Chart chart{
                    request,
                    qizheng::EarthOrientation{
                        0.0, 0.0, 23.4392911},
                    Angles{},
                    make_houses(),
                    {},
                    {}};
                for (std::size_t index = 0;
                     index <
                     qizheng::western::kBodyCount;
                     ++index) {
                    chart.bodies[index].body =
                        qizheng::western::kBodyOrder[index];
                    chart.bodies[index]
                        .ecliptic.longitude_deg =
                        longitudes[index];
                    chart.bodies[index].ecliptic
                        .latitude_deg = 0.0;
                    chart.bodies[index]
                        .longitude_speed_deg_per_day =
                        1.0;
                }
                return chart;
            };
        constexpr std::array<double,
                             qizheng::western::kBodyCount>
            kDomicileLongitudes = {
                0.0, 150.0, 100.0, 210.0, 45.0,
                240.0, 270.0, 0.0, 0.0, 0.0};
        constexpr std::array<double,
                             qizheng::western::kBodyCount>
            kExaltationLongitudes = {
                0.0, 345.0, 60.0, 30.0, 240.0,
                180.0, 270.0, 0.0, 0.0, 0.0};
        constexpr std::array<double,
                             qizheng::western::kBodyCount>
            kMixedLongitudes = {
                100.0, 0.0, 240.0, 270.0, 180.0,
                210.0, 330.0, 0.0, 0.0, 0.0};
        const Chart domicile_chart =
            make_chart(kDomicileLongitudes);
        const Chart exaltation_chart =
            make_chart(kExaltationLongitudes);
        const Chart mixed_chart =
            make_chart(kMixedLongitudes);
        constexpr std::array<int, 7>
            kDomicileMutual = {0, 5, 5, 5, 5, 0, 0};
        constexpr std::array<int, 7>
            kExaltationMutual = {0, 4, 0, 4, 0, 0, 0};
        constexpr std::array<int, 7>
            kNoMutual = {0, 0, 0, 0, 0, 0, 0};
        const auto check_totals =
            [&](const Chart& chart,
                const std::array<int, 7>& expected_mutual,
                const char* label) {
                const auto totals =
                    qizheng::western::dignity_totals(
                        chart);
                const auto essential =
                    qizheng::western::dignity_scores(
                        chart);
                const auto accidental =
                    qizheng::western::
                        accidental_dignities(chart);
                if (!totals || !essential ||
                    !accidental) {
                    std::fprintf(stderr,
                                 "%s inputs failed\n",
                                 label);
                    ++failures;
                    return;
                }
                for (std::size_t index = 0;
                     index < 7; ++index) {
                    const auto& row =
                        totals->bodies[index];
                    check(
                        row.ruler ==
                                static_cast<
                                    qizheng::western::
                                        ClassicalRuler>(
                                    index) &&
                            row.essential_score ==
                                essential->bodies[index]
                                    .score &&
                            row.mutual_reception_score ==
                                expected_mutual[index] &&
                            row.accidental_score ==
                                accidental->bodies[index]
                                    .total_score &&
                            row.total_score ==
                                row.essential_score +
                                    row.mutual_reception_score +
                                    row.accidental_score,
                        label);
                }
            };
        check_totals(domicile_chart,
                     kDomicileMutual,
                     "dignity totals domicile mismatch");
        check_totals(exaltation_chart,
                     kExaltationMutual,
                     "dignity totals exaltation mismatch");
        check_totals(mixed_chart, kNoMutual,
                     "dignity totals mixed mismatch");

        DignityTotalOptions no_mutual;
        no_mutual.include_mutual_reception = false;
        const auto no_mutual_result =
            qizheng::western::dignity_totals(
                domicile_chart, no_mutual);
        const auto no_mutual_essential =
            qizheng::western::dignity_scores(
                domicile_chart);
        const auto no_mutual_accidental =
            qizheng::western::
                accidental_dignities(domicile_chart);
        if (!no_mutual_result ||
            !no_mutual_essential ||
            !no_mutual_accidental) {
            std::puts(
                "dignity totals no mutual inputs failed");
            ++failures;
        } else {
            check(!no_mutual_result->options
                       .include_mutual_reception,
                  "dignity totals no mutual option echo");
            for (std::size_t index = 0;
                 index < 7; ++index) {
                const auto& row =
                    no_mutual_result->bodies[index];
                check(
                    row.mutual_reception_score == 0 &&
                        row.essential_score ==
                            no_mutual_essential->bodies
                                [index]
                                    .score &&
                        row.accidental_score ==
                            no_mutual_accidental->bodies
                                [index]
                                    .total_score &&
                        row.total_score ==
                            row.essential_score +
                                row.accidental_score,
                    "dignity totals no mutual mismatch");
            }
        }

        DignityTotalOptions custom;
        custom.include_mutual_reception = false;
        custom.essential.triplicity_system =
            TriplicitySystem::Ptolemaic;
        custom.accidental.include_aspects = false;
        custom.accidental.include_besiegement = false;
        const auto custom_totals =
            qizheng::western::dignity_totals(
                domicile_chart, custom);
        const auto custom_essential =
            qizheng::western::dignity_scores(
                domicile_chart, custom.essential);
        const auto custom_accidental =
            qizheng::western::
                accidental_dignities(
                    domicile_chart,
                    custom.accidental);
        if (!custom_totals || !custom_essential ||
            !custom_accidental) {
            std::puts(
                "dignity totals custom inputs failed");
            ++failures;
        } else {
            check(
                custom_totals->options
                        .essential.triplicity_system ==
                    TriplicitySystem::Ptolemaic &&
                    !custom_totals->options.accidental
                         .include_aspects &&
                    !custom_totals->options.accidental
                         .include_besiegement,
                "dignity totals custom option echo");
            for (std::size_t index = 0;
                 index < 7; ++index) {
                const auto& row =
                    custom_totals->bodies[index];
                check(
                    row.mutual_reception_score == 0 &&
                        row.essential_score ==
                            custom_essential->bodies
                                [index]
                                    .score &&
                        row.accidental_score ==
                            custom_accidental->bodies
                                [index]
                                    .total_score &&
                        row.total_score ==
                            row.essential_score +
                                row.accidental_score,
                    "dignity totals custom mismatch");
            }
        }

        DignityTotalOptions bad_essential;
        bad_essential.essential.triplicity_system =
            static_cast<TriplicitySystem>(99);
        failures += expect_error(
            "dignity totals invalid essential options",
            qizheng::western::dignity_totals(
                domicile_chart, bad_essential));
        DignityTotalOptions bad_accidental;
        bad_accidental.accidental.partile_orb_deg =
            30.0;
        failures += expect_error(
            "dignity totals invalid accidental options",
            qizheng::western::dignity_totals(
                domicile_chart, bad_accidental));
        failures += expect_error(
            "dignity totals missing body",
            qizheng::western::dignity_totals(
                [&] {
                    auto bad = domicile_chart;
                    bad.bodies[2].body = Body::Sun;
                    return bad;
                }()));
        failures += expect_error(
            "dignity totals houses not covering",
            qizheng::western::dignity_totals(
                [&] {
                    auto bad = domicile_chart;
                    bad.houses = HouseCusps{};
                    return bad;
                }()));
        failures += expect_error(
            "dignity totals non-finite speed",
            qizheng::western::dignity_totals(
                [&] {
                    auto bad = domicile_chart;
                    bad.bodies[0]
                        .longitude_speed_deg_per_day =
                        std::nan("");
                    return bad;
                }()));
        failures += expect_error(
            "dignity totals non-finite Sun latitude",
            qizheng::western::dignity_totals(
                [&] {
                    auto bad = domicile_chart;
                    bad.bodies[0]
                        .ecliptic.latitude_deg =
                        std::nan("");
                    return bad;
                }()));
        failures += expect_error(
            "dignity totals invalid location",
            qizheng::western::dignity_totals(
                [&] {
                    auto bad = domicile_chart;
                    bad.request.location =
                        GeoLocation{90.0, 0.0};
                    return bad;
                }()));
    }

    {
        using qizheng::Body;
        using qizheng::GeoLocation;
        using qizheng::western::Angles;
        using qizheng::western::Chart;
        using qizheng::western::ChartRequest;
        using qizheng::western::ClassicalRuler;
        using qizheng::western::DignityOptions;
        using qizheng::western::HouseCusps;
        using qizheng::western::TriplicitySystem;
        using qizheng::western::ZodiacSign;
        const auto check =
            [&failures](bool condition,
                        const char* message) {
                if (!condition) {
                    std::fprintf(stderr, "%s\n", message);
                    ++failures;
                }
            };
        const auto make_houses = []() {
            HouseCusps houses;
            for (std::size_t index = 0;
                 index < qizheng::western::kHouseCount;
                 ++index) {
                houses.cusp_longitudes_deg[index] =
                    30.0 *
                    static_cast<double>(index);
            }
            return houses;
        };
        const auto make_chart =
            [&](double sun_longitude, double gast) {
                const ChartRequest request{
                    2451545.0, 2451545.0, 2451545.0,
                    GeoLocation{0.0, 0.0}};
                Chart chart{
                    request,
                    qizheng::EarthOrientation{
                        0.0, gast, 23.4392911},
                    Angles{0.0, 90.0},
                    make_houses(),
                    {},
                    {}};
                for (std::size_t index = 0;
                     index <
                     qizheng::western::kBodyCount;
                     ++index) {
                    chart.bodies[index].body =
                        qizheng::western::kBodyOrder[index];
                    chart.bodies[index]
                        .ecliptic.longitude_deg = 0.0;
                    chart.bodies[index].ecliptic
                        .latitude_deg = 0.0;
                    chart.bodies[index]
                        .longitude_speed_deg_per_day =
                        1.0;
                }
                chart.bodies[0]
                    .ecliptic.longitude_deg =
                    sun_longitude;
                return chart;
            };
        const Chart day_chart =
            make_chart(0.0, 0.0);
        const Chart night_chart =
            make_chart(180.0, 0.0);
        const auto day =
            qizheng::western::almuten_of_degree(
                day_chart, 0.0);
        const auto night =
            qizheng::western::almuten_of_degree(
                night_chart, 0.0);
        constexpr std::array<int, 7> kDayScores = {
            7, -5, -5, -5, 6, 2, -4};
        constexpr std::array<int, 7> kNightScores = {
            4, -5, -5, -5, 6, 5, -4};
        if (!day || !night) {
            std::fprintf(stderr,
                         "almuten of degree inputs failed\n");
            ++failures;
        } else {
            check(day->day_chart &&
                      !night->day_chart &&
                      day->longitude_deg == 0.0 &&
                      night->longitude_deg == 0.0 &&
                      day->zodiac.sign ==
                          ZodiacSign::Aries &&
                      near_abs(
                          day->zodiac.degree_in_sign,
                          0.0, 1e-12),
                  "almuten of degree header mismatch");
            for (std::size_t index = 0;
                 index < 7; ++index) {
                check(day->scores[index] ==
                              kDayScores[index] &&
                          night->scores[index] ==
                              kNightScores[index],
                      "almuten of degree scores mismatch");
            }
            check(day->almutens.size() == 1 &&
                      day->almutens[0] ==
                          ClassicalRuler::Sun &&
                      night->almutens.size() == 1 &&
                      night->almutens[0] ==
                          ClassicalRuler::Mars,
                  "almuten of degree winner mismatch");
        }
        const auto tie =
            qizheng::western::almuten_of_degree(
                day_chart, 21.0);
        check(tie && tie->almutens.size() == 2 &&
                  tie->almutens[0] ==
                      ClassicalRuler::Sun &&
                  tie->almutens[1] ==
                      ClassicalRuler::Mars &&
                  tie->scores[0] == 7 &&
                  tie->scores[4] == 7,
              "almuten of degree tie mismatch");
        const auto wrapped =
            qizheng::western::almuten_of_degree(
                day_chart, 360.0);
        const auto negative =
            qizheng::western::almuten_of_degree(
                day_chart, -30.0);
        const auto positive =
            qizheng::western::almuten_of_degree(
                day_chart, 330.0);
        check(day && wrapped && negative && positive &&
                  wrapped->longitude_deg == 0.0 &&
                  near_abs(negative->longitude_deg,
                           330.0, 1e-12) &&
                  near_abs(positive->longitude_deg,
                           330.0, 1e-12) &&
                  wrapped->scores == day->scores &&
                  negative->scores == positive->scores,
              "almuten of degree normalization mismatch");
        const auto gast_night =
            qizheng::western::almuten_of_degree(
                make_chart(0.0, 180.0), 0.0);
        check(gast_night &&
                  !gast_night->day_chart &&
                  gast_night->scores[0] == 4,
              "almuten of degree GAST mismatch");
        const auto day_scores =
            qizheng::western::dignity_scores(day_chart);
        if (day && day_scores) {
            for (std::size_t index = 0;
                 index < 7; ++index) {
                check(day->scores[index] ==
                          day_scores->bodies[index].score,
                      "almuten of degree vs dignity scores "
                      "mismatch");
            }
        } else {
            std::puts(
                "almuten of degree dignity cross-check failed");
            ++failures;
        }
        DignityOptions custom;
        custom.term_system =
            qizheng::western::TermSystem::Ptolemaic;
        const auto custom_almuten =
            qizheng::western::almuten_of_degree(
                day_chart, 0.0, custom);
        const auto custom_scores =
            qizheng::western::dignity_scores(
                day_chart, custom);
        if (custom_almuten && custom_scores) {
            for (std::size_t index = 0;
                 index < 7; ++index) {
                check(custom_almuten->scores[index] ==
                          custom_scores->bodies[index].score,
                      "almuten of degree custom options "
                      "mismatch");
            }
        } else {
            std::puts(
                "almuten of degree custom options failed");
            ++failures;
        }
        auto ignored = day_chart;
        ignored.bodies[1].ecliptic.longitude_deg =
            std::nan("");
        ignored.bodies[2].ecliptic.longitude_deg =
            std::nan("");
        ignored.bodies[2]
            .longitude_speed_deg_per_day =
            std::nan("");
        ignored.houses = HouseCusps{};
        ignored.angles =
            Angles{123.0, std::nan("")};
        ignored.bodies[0].house = 5;
        const auto ignored_result =
            qizheng::western::almuten_of_degree(
                ignored, 0.0);
        check(ignored_result && day &&
                  ignored_result->scores ==
                      day->scores &&
                  ignored_result->almutens ==
                      day->almutens,
              "almuten of degree should ignore other "
              "bodies/houses/angles/speeds");

        const auto houses =
            qizheng::western::house_almutens(
                day_chart);
        if (!houses) {
            std::fprintf(stderr,
                         "house almutens: %s\n",
                         houses.error().c_str());
            ++failures;
        } else {
            check(houses->day_chart,
                  "house almutens day chart mismatch");
            for (std::size_t index = 0;
                 index < 12; ++index) {
                const auto direct =
                    qizheng::western::almuten_of_degree(
                        day_chart,
                        30.0 *
                            static_cast<double>(
                                index));
                check(direct &&
                          near_abs(
                              houses->houses[index]
                                  .longitude_deg,
                              30.0 *
                                  static_cast<double>(
                                      index),
                              1e-12) &&
                          direct->scores ==
                              houses->houses[index]
                                  .scores &&
                          direct->almutens ==
                              houses->houses[index]
                                  .almutens,
                      "house almutens mismatch");
            }
        }
        const auto mc =
            qizheng::western::midheaven_almuten(
                day_chart);
        const auto mc_direct =
            qizheng::western::almuten_of_degree(
                day_chart, 90.0);
        check(mc && mc_direct &&
                  near_abs(mc->longitude_deg,
                           90.0, 1e-12) &&
                  mc->scores == mc_direct->scores &&
                  mc->almutens == mc_direct->almutens,
              "midheaven almuten mismatch");
        auto distinct = day_chart;
        distinct.houses.cusp_longitudes_deg[9] =
            30.0;
        const auto distinct_mc =
            qizheng::western::midheaven_almuten(
                distinct);
        const auto distinct_houses =
            qizheng::western::house_almutens(
                distinct);
        check(distinct_mc && distinct_houses &&
                  near_abs(
                      distinct_houses->houses[9]
                          .longitude_deg,
                      30.0, 1e-12) &&
                  near_abs(distinct_mc->longitude_deg,
                           90.0, 1e-12),
              "midheaven vs tenth cusp mismatch");

        failures += expect_error(
            "almuten of degree non-finite longitude",
            qizheng::western::almuten_of_degree(
                day_chart, std::nan("")));
        failures += expect_error(
            "almuten of degree missing Sun",
            qizheng::western::almuten_of_degree(
                [&] {
                    auto bad = day_chart;
                    bad.bodies[0].body = Body::Moon;
                    return bad;
                }(),
                0.0));
        failures += expect_error(
            "almuten of degree non-finite Sun longitude",
            qizheng::western::almuten_of_degree(
                [&] {
                    auto bad = day_chart;
                    bad.bodies[0]
                        .ecliptic.longitude_deg =
                        std::nan("");
                    return bad;
                }(),
                0.0));
        failures += expect_error(
            "almuten of degree non-finite Sun latitude",
            qizheng::western::almuten_of_degree(
                [&] {
                    auto bad = day_chart;
                    bad.bodies[0]
                        .ecliptic.latitude_deg =
                        std::nan("");
                    return bad;
                }(),
                0.0));
        failures += expect_error(
            "almuten of degree non-finite GAST",
            qizheng::western::almuten_of_degree(
                [&] {
                    auto bad = day_chart;
                    bad.orientation.gast_deg =
                        std::nan("");
                    return bad;
                }(),
                0.0));
        failures += expect_error(
            "almuten of degree invalid obliquity",
            qizheng::western::almuten_of_degree(
                [&] {
                    auto bad = day_chart;
                    bad.orientation
                        .true_obliquity_deg = 90.0;
                    return bad;
                }(),
                0.0));
        failures += expect_error(
            "almuten of degree invalid location",
            qizheng::western::almuten_of_degree(
                [&] {
                    auto bad = day_chart;
                    bad.request.location =
                        GeoLocation{90.0, 0.0};
                    return bad;
                }(),
                0.0));
        DignityOptions bad_options;
        bad_options.triplicity_system =
            static_cast<TriplicitySystem>(99);
        failures += expect_error(
            "almuten of degree invalid options",
            qizheng::western::almuten_of_degree(
                day_chart, 0.0, bad_options));
        failures += expect_error(
            "midheaven almuten non-finite MC",
            qizheng::western::midheaven_almuten(
                [&] {
                    auto bad = day_chart;
                    bad.angles.midheaven_deg =
                        std::nan("");
                    return bad;
                }()));
        failures += expect_error(
            "house almutens non-finite cusp",
            qizheng::western::house_almutens(
                [&] {
                    auto bad = day_chart;
                    bad.houses
                        .cusp_longitudes_deg[4] =
                        std::nan("");
                    return bad;
                }()));
        failures += expect_error(
            "house almutens missing Sun",
            qizheng::western::house_almutens(
                [&] {
                    auto bad = day_chart;
                    bad.bodies[0].body = Body::Moon;
                    return bad;
                }()));
    }

    if (failures != 0) {
        std::fprintf(stderr, "%d western test(s) failed\n",
                     failures);
        return 1;
    }
    std::puts("western tests passed");
    return 0;
}
