# ADR-0510：西洋恒星黄道银道面动态 ayanamsa（IAU 1958、2010 银极、Ardra）

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`include/qizheng/western_stars.hpp` 新增
  `galactic_equator_iau1958_ayanamsa_deg(double jd_tdb)`、
  `galactic_equator_ayanamsa_deg(double jd_tdb)` 与
  `galactic_equator_mula_ayanamsa_deg(double jd_tdb)`；
  `src/ephemeris/western_stars.cpp` 新增银极内部记录与只做
  ICRS→日期真赤道换算的银极黄经辅助；`src/ephemeris/reduction.hpp/.cpp`
  公开内部真黄赤交角辅助 `true_obliquity_rad(jd_tdb)`；
  `tests/chart_jpl_test.cpp` 增加测试；不改 `AyanamsaSystem`、核心
  `ayanamsa` 函数、`Chart`、公开 60 颗固定恒星目录、应用视图/LAP 或页面
- 范围：`include/qizheng/western_stars.hpp`、
  `src/ephemeris/western_stars.cpp`、`src/ephemeris/reduction.hpp`、
  `src/ephemeris/reduction.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`；不新增星历、公开数据表、依赖或页面
- 承接：[ADR-0448](0448-western-star-defined-ayanamsa.md) 的通用恒星定义、
  [ADR-0507](0507-western-named-true-ayanamsas.md)、
  [ADR-0508](0508-western-true-revati-pushya-ayanamsas.md) 与
  [ADR-0509](0509-western-galactic-center-ayanamsas.md) 的命名动态入口与
  内部天体记录模式

## 背景

Swiss Ephemeris 公开文档给出三个以银道面与黄道交点（银道节点）定义的
动态 ayanamsa：“Galactic Equator (IAU1958)”（第 31 号，IAU 1958 银极，
节点置于射手 0° = 240°）、“Galactic Equator”（第 32 号，改用
Liu/Zhu/Zhang 2010 现代银极）与 “Galactic Equator mid-Mula”（第 33 号，
现代银极，节点置于 Mula 中段 246°40′，故相对第 32 号再减 6°40′）。
Swiss 以银极方向在日期真黄经下的黄经减去 150°（再减 6°40′）实现；
银极只做岁差/章动、不做周年光行差与太阳引力偏折（银极是固定方向）。
本轮按这些公开定义自行实现，使用公开银极坐标：

- IAU 1958 银极（Hipparcos 定义）：ICRS RA 192.85948°、Dec +27.12825°；
- 2010 现代银极（J.-C. Liu, Z. Zhu & H. Zhang, "Reconsidering the
  Galactic coordinate system", A&A 2011, doi:10.1051/0004-6361/201014961）：
  ICRS RA 12h51m36.7151981s = 192.9029799°、Dec +27°06′11.193172″ =
  27.1031092°。

## 决定

1. 新增三个只依赖 TT 儒略日的函数（不调用星历）：
   - `galactic_equator_iau1958_ayanamsa_deg`：
     `normalize(λ_银极(IAU 1958) − 150°)`；
   - `galactic_equator_ayanamsa_deg`：
     `normalize(λ_银极(2010 现代) − 150°)`；
   - `galactic_equator_mula_ayanamsa_deg`：
     `normalize(λ_银极(2010 现代) − 150° − 6°40′)`
     （Mula 中段 = 射手 6°40′ = 246.6667°，Ardra）。
   要求 `jd_tdb` 有限；错误带 `galactic equator ayanamsa` 上下文。
2. 银极黄经换算：由 ICRS 银极方向经 `icrs_to_true_equator_of_date`
   （IAU 2006 岁差、IAU 2000B 章动与框架偏差）得到日期真赤道向量，再用
   `true_obliquity_rad`（IAU 2006 平交角 + Δε）旋转到日期真黄道并取黄经；
   不含周年光行差与太阳引力偏折。`true_obliquity_rad` 在内部
   `reduction.hpp` 公开，供本模块与既有星位换算共用。
3. 不修改 `AyanamsaSystem`、核心 `ayanamsa` 函数、`Chart`、公开 60 颗
   固定恒星目录；未接入应用或 LAP。
4. 口径说明：Swiss 同名模式相对平春分点（`SEFLG_NONUT`）；本库结果含
   IAU 2000B 章动，二者相差当前章动。J2000 本库约
   30.019355°/30.072222°/23.405555°，Swiss 2.10.03 为
   30.02317°/30.07609°/23.40943°，差约 0.0038°（≈14″）。银极不在黄道上
   （黄纬约 30°），其黄经变化除岁差外还受黄赤交角变化影响，故
   J2000→J2100 变化约 1.4094°，略大于纯黄道点的 1.3972°。

## 边界

未实现 True Sheoran（δ Cnc 103.49264221625°）等其余动态口径；
Djwhal Khul 与 J.N. Bhasin 等静态体系仍未实现；公开 60 颗固定恒星目录
不变。

## 验证

- `tests/chart_jpl_test.cpp`：J2000 约 30.0194°/30.0722°/23.4056°
  （±0.03°，含章动）、Mula = Galactic Equator − 6°40′（1e-9）、现代 −
  IAU 1958 约 0.05287°、J2000→J2100 变化约 1.4094°（测试以 1.3972° ±
  0.02° 容差覆盖黄赤交角变化效应）；NaN TDB 返回错误；
  `qizheng.chart_jpl` 4.43 秒通过。
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接与
  `git diff --check` 通过；LAP 冒烟通过。
