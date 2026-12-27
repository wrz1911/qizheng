# ADR-0413：西洋月食接触时刻（P1/U1/U2/U3/U4/P4）

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`include/qizheng/western.hpp` 新增
  `LunarEclipseContacts` 与
  `lunar_eclipse_contacts(provider, maximum_jd_tdb)`；`src/western.cpp`
  在给定最大食时刻两侧扫描并二分求解六个接触条件；位于 `qizheng_core`，
  不修改 `Chart`、既有月食状态/搜索、盘种、应用界面或 LAP
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、`docs/WESTERN.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增星历数据、
  依赖、数据文件、应用视图或 LAP 状态
- 承接：[ADR-0411](0411-western-lunar-eclipse.md) 的球体影锥月食几何、
  [ADR-0412](0412-app-lunar-eclipse-view-lap-state.md) 的应用月食视图与
  只读 LAP 语义状态（本轮不修改），以及
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 22 域的接触时刻条目

## 背景

领域在 ADR-0411 已提供月食状态、最大食搜索与食分，但不提供月食各阶段
的接触时刻与持续期。NASA 的月食定义把接触时刻定为月球与地球半影/本影
的相切时刻：P1/P4 为与半影外缘的外切（半影食起止）、U1/U4 为与本影
外缘的外切（偏食起止）、U2/U3 为与本影内缘的内切（全食起止）；持续期
分别为 P4−P1（半影）、U4−U1（偏食）与 U3−U2（全食）。本仓库按自己的
球体影锥几何与接触条件自行求根，不复制 NASA 表格或第三方代码。

## 决定

1. 新增 `LunarEclipseContacts`：`kind` 与 `maximum_jd_tdb` 回显输入时刻的
   月食类型/时刻；`p1_jd_tdb`、`u1_jd_tdb`、`u2_jd_tdb`、`u3_jd_tdb`、
   `u4_jd_tdb`、`p4_jd_tdb` 为 TDB 时刻（`std::optional<double>`，缺失为
   `std::nullopt`）。
2. 新增 `lunar_eclipse_contacts(provider, maximum_jd_tdb)`：
   - 先以 `lunar_eclipse_state` 求输入时刻状态；输入须有限且为月食
     （`kind != None`），否则返回带 `lunar eclipse contacts` 上下文的错误；
     输入应为该次月食的最大食时刻（如 `find_lunar_eclipses` 的
     `maximum_jd_tdb`），函数不重新搜索最大食；
   - 接触存在性由该时刻的类型决定：半影月食仅 P1/P4；月偏食有
     P1/U1/U4/P4；月全食有全部六项；
   - 接触条件使用当时刻的 `separation_deg`（`d`）与 `umbral_radius_deg`
     （`ρ_u`）、`penumbral_radius_deg`（`ρ_p`）、`moon_radius_deg`（`ρ_m`）：
     `d − (ρ_p + ρ_m)`（P1/P4 半影外缘）、`d − (ρ_u + ρ_m)`（U1/U4 本影
     外缘）、`d − (ρ_u − ρ_m)`（U2/U3 本影内缘）；
   - 以最大食时刻为中心、±0.5 天内从中心向两侧以 0.02 天步长扫描到接触
     函数 `> 0`，再用 60 次二分求根（P1 左侧半影外缘、P4 右侧半影外缘、
     U1/U4 左右本影外缘、U2/U3 左右本影内缘）；最大食处恰好相切时接触
     取最大食时刻；必要接触在 0.5 天内未找到时返回错误；
   - 只用日月视位置，不依赖地点、地球定向或 UT1/TT 换算；不含日食、
     可见性、Danjon 大气本影放大、地球椭率、月面地形、盘种、界面或 LAP。
3. 不修改 `find_lunar_eclipses`、`LunarEclipseEvent`、应用月食视图、
   `Chart`、既有月相函数或 LAP 状态；接触不接入应用页面。

## 测试

- `tests/western_test.cpp`（桩）：
  - 全食（月黄纬 0.2°）：`P1 < U1 < U2 < 最大食 < U3 < U4 < P4`，
    P1/P4 处 `d = ρ_p + ρ_m`、U1/U4 处 `d = ρ_u + ρ_m`、
    U2/U3 处 `d = ρ_u − ρ_m`（各时刻半径取当时状态，容差 1e-6°）；
  - 月偏食（0.5°）：P1/U1/U4/P4 存在且有序，U2/U3 缺失；
  - 半影月食（1.2°）：仅 P1/P4，U1–U4 缺失；
  - 无食桩（1.6°）搜索为空，接触函数对无食时刻报错；非有限时刻、Sun
    provider 失败、非月食时刻均返回错误。
- `tests/chart_jpl_test.cpp`（真实 DE440s）：
  - 2025-09-07 月全食（最大食 TDB 2460926.259004）六接触，UT1 为
    P1 15:29:31、U1 16:28:14、U2 17:32:05、U3 18:51:35、U4 19:55:26、
    P4 20:54:02；持续期 324.506、207.194、79.495 分钟，对照 NASA 目录
    326.7、209.4、82.1 分钟（容差 5 分钟；本实现无 Danjon 放大，故略短）；
  - 2026-08-28 月偏食（最大食 TDB 2461280.676439）：P1 01:25:12、
    U1 02:35:12、U4 05:50:43、P4 07:00:35 UT1，U2/U3 缺失；持续期
    335.375、195.516 分钟，对照 NASA 337.8、198.1 分钟；
  - 接触顺序与最大食时刻关系、类型/最大食/食分同 NASA 目录（此前
    ADR-0411/ADR-0412 已核对）。
- 结果：三套构建零告警，CTest 19/19、20/20、20/20；文档相对链接扫描与
  `git diff --check` 通过；本轮未改应用，LAP 冒烟通过。

## 来源与边界

- [NASA Five Millennium Catalog of Lunar Eclipses: 2001 to 2100](https://eclipse.gsfc.nasa.gov/LEcat5/LE2001-2100.html)：
  月食类型、各阶段持续期（Pen./Par./Total）与 2025/2026 年目录；
- [NASA 5MCLE-Text10（选摘）](https://eclipse.gsfc.nasa.gov/5MCLE/5MCLE-Text10.pdf)：
  半影/偏食/全食持续期分别为 P4−P1、U4−U1、U3−U2 的定义；
- [NASA 1999 日/月食接触定义文档（RP1398）](https://eclipse.gsfc.nasa.gov/SEpubs/19990811/RP1398.pdf)：
  P1/P4 半影外切与 U1/U4/U2/U3 本影外/内切的公开定义；
- 本轮按公开定义与自身几何自行编码求根，未复制 NASA 表格数据、第三方
  代码或字符串；NASA 目录与 2025-09-07 月食接触/持续期对照仅用于测试；
- 不含日食、可见性/地点、Danjon 放大、地球椭率、月面地形、应用视图、
  页面或 LAP。
