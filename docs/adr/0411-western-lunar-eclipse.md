# ADR-0411：西洋月食几何（月食状态、最大食搜索与食分）

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`include/qizheng/western.hpp` 新增
  `LunarEclipseKind`、`LunarEclipseState`、`LunarEclipseEvent`、
  `lunar_eclipse_name`、`lunar_eclipse_state(provider, jd_tdb)` 与
  `find_lunar_eclipses(provider, start_jd_tdb, end_jd_tdb)`；
  `src/western.cpp` 按球体影锥几何实现月食状态、分类与食分，并以
  `lunar_phase_times` 的满月事件搜索最大食；位于 `qizheng_core`，不修改
  `Chart`、既有月相/照明函数、盘种、应用界面或 LAP
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、`docs/WESTERN.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增星历数据、
  依赖、数据文件、应用视图或 LAP 状态
- 承接：[ADR-0409](0409-western-moon-illumination.md) 的日月地心视位置与
  角距口径、[ADR-0173](0173-western-lunar-phase-times.md) 的满月搜索与
  独立月相 API，以及 [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 22 域
  “食相”未做条目

## 背景

月相时刻与月相照明没有判断月食。公开资料把月食定义为月球在满月附近进入
地球半影或本影；NASA Five Millennium Catalog of Lunar Eclipses（Espenak
& Meeus）把月食分为半影食、月偏食、月全食，食分为月面直径被半影/本影
遮挡的比例；最大食时刻为月球中心距地影轴最近的时刻。NASA 使用 Danjon
的本影放大方法，本仓库按球体影锥几何自行实现，明确不做该放大。

## 决定

1. 常量与公式（实现文件匿名命名空间）：
   - 地球赤道半径 `R_e = 6378.137 km`、太阳半径 `R_s = 695700 km`、
     月球平均半径 `R_m = 1737.4 km`（IAU 2015 Resolution B3 与公开常数）；
   - 月球地心距离 `Δ`、太阳地心距离 `D_s`：本影半径
     `r_u = R_e − Δ (R_s − R_e) / D_s`，半影半径
     `r_p = R_e + Δ (R_s + R_e) / D_s`；`r_u < 0` 时取 0；地心角半径
     `ρ = asin(clamp(r / Δ, 0, 1))`；月球角半径 `ρ_m = asin(R_m / Δ)`；
   - 日月地心角距 `ψ` 由黄经、黄纬的球面余弦求，月球中心到地影轴（反日
     点方向）角距 `d = atan2(sin ψ, −cos ψ)`（即 `π − ψ`）；
   - 分类：`d ≥ ρ_p + ρ_m` 为 None；否则 `d ≥ ρ_u + ρ_m` 为 Penumbral；
     否则 `d > ρ_u − ρ_m` 为 Partial；否则为 Total；
   - 食分：`umbral_magnitude = (ρ_u + ρ_m − d) / (2 ρ_m)`、
     `penumbral_magnitude = (ρ_p + ρ_m − d) / (2 ρ_m)`，未进入对应影锥时
     可为负。
2. `lunar_eclipse_state(provider, jd_tdb)`：要求 TDB、日月位置、黄纬与
   距离有限且距离为正，错误带 `lunar eclipse` 上下文；只用 provider 的
   日月地心视位置，不依赖地点、地球定向或 UT1/TT 换算。
3. `find_lunar_eclipses(provider, start_jd_tdb, end_jd_tdb)`：
   - 先调用 `lunar_phase_times` 取窗口内（含两端，窗口须为正且不超过
     400 天）的满月事件；
   - 对每个满月在满月时刻 ±1 天内以 0.05 天步长粗扫，再用 60 次黄金分割
     细化使 `d` 最小的时刻，作为最大食；
   - 只返回非 None 事件，按最大食时刻升序；最大食可略越出请求窗口（仍在
     对应满月 ±1 天内）；窗口无满月返回空结果；
   - 时间/窗口非法或 provider 失败返回带 `lunar eclipse search` 上下文的
     错误。
4. `lunar_eclipse_name` 返回“无月食”“半影月食”“月偏食”“月全食”，
   未知枚举为空。
5. 不处理日食、食相接触时刻、可见性/地点、时区/民用历、大气本影放大
   （Danjon）、地球椭率、月面地形或应用界面/LAP。

## 测试

- `tests/western_test.cpp`（桩 provider 设太阳/月球黄经、黄纬与真实距离）：
  - 核对全食（月黄纬 0.2°）、偏食（0.5°）、半影（1.2°）、无食（1.6°）
    的分类、地心角半径、食分，以及黄经差 170° 时轴距 10°；
  - 名称与错误路径（非有限 TDB、Sun/Moon provider 失败、非有限黄纬、
    零/负距离、搜索窗口 NaN/倒置/超过 400 天、搜索 provider 失败）；
  - 搜索：0.2° 得到 1 个全食且最大食约在满月时刻、0.5° 偏食、1.2° 半影、
    1.6° 为空；35 天窗口（含 2 次满月）得到 2 个事件，第二个最大食在
    `360 / (13.176 − 0.9856)` 天后，时间升序。
- `tests/chart_jpl_test.cpp`（真实 DE440s）：
  - 2025 年窗口（TDB 2460676.5–2461041.5）得到 2 次月全食，最大食
    2460748.79162（2025-03-14）与 2460926.259004（2025-09-07），
    本影食分均 > 1，与 NASA 目录的日期/类型一致；
  - 2026 年窗口（TDB 2461041.5–2461406.5）得到 2026-03-03 月全食
    （2461102.982548）与 2026-08-28 月偏食（2461280.676439），
    后者 `0 < 本影食分 < 1`；
  - 2025-03-14 最大食附近状态为 Total：`separation=0.317139°`、本影
    食分 1.160461、半影食分 2.241577（NASA 目录使用 Danjon 放大，本实现
    食分约小 0.018；类型与最大食时刻一致）；
  - 名称“月全食”“月偏食”。
- 结果：三套构建零告警，CTest 19/19、20/20、20/20；文档相对链接扫描与
  `git diff --check` 通过；本轮未改应用，LAP 冒烟通过。

## 来源与边界

- [NASA Five Millennium Catalog of Lunar Eclipses: 2001 to 2100](https://eclipse.gsfc.nasa.gov/LEcat5/LE2001-2100.html)：
  月食分类（N/P/T）、2001–2100 年目录、最大食定义（月球中心距本影轴最近）
  与 Danjon 放大说明；
- [NASA Five Millennium Canon of Lunar Eclipses（5MCLE-Text10.pdf）](https://eclipse.gsfc.nasa.gov/5MCLE/5MCLE-Text10.pdf)：
  月食食分定义为月面直径被本影/半影遮挡的比例；半影食/月偏食/月全食定义；
- [IAU 2015 Resolution B3](https://ar5iv.labs.arxiv.org/html/1510.07674)：
  太阳半径 695700 km 等名义常数；月球平均半径 1737.4 km、地球赤道半径
  6378.137 km 为公开常数；
- 本轮按公开定义与几何自行编码，未复制任何 GPL/AGPL 代码、数据表或
  字符串；NASA 目录仅用于测试对照与调研记录，不导入运行时数据；
- 不含日食、可见性/地点、接触时刻（P1/P4/U1–U4）、大气本影放大
  （Danjon）、地球椭率、月面地形、视差、时区/民用历或界面/LAP。
