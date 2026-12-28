# ADR-0423：西洋日食全局接触时刻（P1/U1/U4/P4）

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`include/qizheng/western.hpp` 新增
  `SolarEclipseContacts` 与
  `solar_eclipse_contacts(provider, maximum_jd_tdb)`；`src/western.cpp` 复用
  `solar_eclipse_geometry` 的地心到影轴距离与影锥半径求四个全局接触时刻；
  位于 `qizheng_core`，不修改 `Chart`、既有日食/月食 API、盘种、应用界面
  或 LAP
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/chart_jpl_test.cpp`、`docs/WESTERN.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增星历数据、
  依赖、数据文件、应用视图或 LAP 状态
- 承接：[ADR-0417](0417-western-solar-eclipse.md) 的日食几何/类型/最大食
  搜索、[ADR-0420](0420-solar-eclipse-local-circumstances.md) 的本地见食
  与 C1–C4，以及 [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 22 域

## 背景

日食几何与搜索已给出地心类型、最大食与 gamma，本地见食给出单地点的 C1–C4，
但没有“全球接触时刻”：NASA 与 EclipseWise 目录为每次日食给出 P1（半影
第一次接触地球）、U1（本影/反本影第一次接触地球，中央食类型才有）、
U4（中央食最后一次接触地球）与 P4（半影最后一次接触地球）。本轮按本仓库
的球体影轴模型自行求根，补这四个全局接触时刻（不含地点的局部接触）。

## 决定

1. 新增 `SolarEclipseContacts`：`kind`/`maximum_jd_tdb` 回显类型与最大食
   时刻；`p1_jd_tdb`/`p4_jd_tdb` 为半影始/终（TDB）；`u1_jd_tdb`/
   `u4_jd_tdb` 为中央食始/终，仅日全食、日环食与全环食存在（日偏食为
   `std::nullopt`）。
2. 新增 `solar_eclipse_contacts(provider, maximum_jd_tdb)`：
   - 校验最大食 TDB 有限，以 `solar_eclipse_state` 确认该时刻为日食
     （None 报错），函数不重新搜索最大食；
   - P1/P4 求 `d(t) = R_e + 半影半径(t)` 的根（`d` 为地心到影轴距离，
     `R_e = 6378.137 km`，半径取基本平面处值）；U1/U4 求
     `d(t) = R_e + |本影半径(t)|` 的根（本影半径为负时表示反本影）；
   - 自最大食时刻以 0.005 天步长向两侧扫（最多 400 步 = 2 天）包围符号
     变化，再二分 60 次；最大食处恰好相切时接触等于最大食时刻；
   - 错误带 `solar eclipse contacts` 上下文；输入非有限、无日食或无法
     包围时返回错误。
3. 位于 `qizheng_core`，不依赖地点、地球定向或 UT1/TT；不含
   `U2/U3` 等局部全食/环食起止、见食地、局部 C1–C4、食分、可见性、
   应用或 LAP；不修改 `Chart`、既有 API、盘种或界面。

## 验证

- 真实 DE440s（`tests/chart_jpl_test.cpp`）：
  - 2024-04-08 日全食：P1 15:42:14、U1 16:38:50、U4 19:55:50、P4 20:52:29
    UT1，对照 Wikipedia 条目的 15:42:07、16:38:44、19:55:29、20:52:14 UTC
    （差 ≤ 21 秒，容差 60 秒）；顺序 P1 < U1 < 最大食 < U4 < P4。
  - 2023-10-14 日环食：P1 15:03:40、U1 16:09:57、U4 19:49:02、P4 20:55:17
    UT1，对照 KASI 数据的 15:03:38.4、16:09:59.1、19:48:53.5、20:55:06.9
    UT（差 ≤ 10 秒，容差 30 秒）。
  - 2025-03-29 日偏食：仅 P1/P4（08:50:44、12:44:08 UT1，对照 EclipseWise
    的 08:50:40.6、12:43:42.2 UT1，差 ≤ 26 秒，容差 60 秒），`u1`/`u4`
    为 `nullopt`。
  - 2026-02-17 掠地日环食：P1/U1/P4 对照 KASI 09:56:14.4、11:42:37.6、
    14:27:29.8 UT（差分别约 8、60、11 秒；容差 60/120/60 秒），U1/U4
    存在且顺序正确。
  - 各接触时刻以 `solar_eclipse_state` 独立复核接触条件：P1/P4 处
    `d ≈ R_e + 半影半径`，U1/U4 处 `d ≈ R_e + |本影半径|`（容差 1e-2 km）；
    错误路径覆盖非有限最大食与非日食时刻。
- 三套构建零告警，CTest 19/19、20/20、20/20；文档相对链接扫描与
  `git diff --check` 通过；LAP 冒烟通过。

## 来源与边界

- [Solar eclipse of April 8, 2024（Wikipedia）](https://en.wikipedia.org/wiki/Solar_eclipse_of_April_8,_2024)：
  P1/U1/U4/P4 时间对照；
- [KASI 日食数据 2023-10-14 / 2026-02-17 / 2025-03-29](https://astro.kasi.re.kr/)：
  P1/U1/U4/P4 时间对照；
- [EclipseWise Partial Solar Eclipse of 2025 Mar 29](https://business.eclipsewise.com/oh/oh-figures/ec2025-Fig02.pdf)：
  P1/P4 时间对照；
- 本轮按公开定义与本仓库球体影轴几何自行编码，不复制 Besselian 元素、
  数据表或第三方代码；仅对测试对照使用公开数值；
- 球体地球模型与 NASA 的椭球口径在掠地事件上可有约 1 分钟差异（如
  2026-02-17）；不含地点局部接触、U2/U3、可见性、应用或 LAP。
