# ADR-0420：日食本地见食（local circumstances）

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`include/qizheng/planetary_hours.hpp` 新增
  `SolarEclipseLocalCircumstances` 与
  `solar_eclipse_local_circumstances(provider, maximum_jd_tdb, location)`；
  `src/ephemeris/planetary_hours.cpp` 以椭球地球观测者位置修正求站心日月
  视位置，求本地最大食、本地类型、食分、遮掩率、太阳高度与本地 C1–C4；
  位于 `qizheng_ephemeris`，不修改 `Chart`、既有日食/月食 API、应用界面
  或 LAP
- 范围：`include/qizheng/planetary_hours.hpp`、
  `src/ephemeris/planetary_hours.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；
  不新增星历数据、依赖、数据文件、应用视图或 LAP 状态
- 承接：[ADR-0417](0417-western-solar-eclipse.md) 的日食几何（类型与最大
  食）、[ADR-0419](0419-lunar-eclipse-location-visibility.md) 的地点
  可见性口径、[ADR-0174](0174-western-rise-set-transits.md) 的太阳升落阈值，
  以及 [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 22 域“未做日食
  可见性与大气放大”

## 背景

日食几何（ADR-0417）给出地心类型、最大食与 gamma，应用视图（ADR-0418）
只显示地心口径；月食已有地点可见性（ADR-0419）。本轮补日食的本地见食：
对给定的地心最大食时刻与地点，求本地最大食、本地类型（偏食/环食/全食）、
食分、遮掩率、太阳高度与本地四个接触时刻（C1–C4），并按地平线口径判
本地可见性。公开资料（如 EclipseWise 的 Solar Eclipse Circumstances
Calculator 与城市本地见食表）以 C1/C4 为外切、C2/C3 为内切（全食或环食
时存在）、最大食为日月中心角距最小，食分为
`(r_s + r_m − 分离角) / (2 r_s)`。本仓库按自己的站心几何自行求解，不复制
Besselian 元素、数据表或第三方代码。

## 决定

1. 新增 `SolarEclipseLocalCircumstances`：
   - `kind` 本地类型（`SolarEclipseKind`：无日食、日偏食、日环食、日全食）；
   - `maximum_jd_tdb` 本地最大食（日月站心视位置角距最小）的 TDB 时刻；
   - `separation_deg`、`sun_radius_deg`、`moon_radius_deg`（本地视角量）；
   - `magnitude = (r_s + r_m − 分离角) / (2 r_s)`（本地无食时可为负）；
   - `obscuration` 两圆交叠面积占日面面积的比例，范围 [0, 1]；
   - `sun_altitude_deg` 本地最大食时的太阳几何高度，
     `sun_threshold_deg = −0.8333°`；
   - `visible_at_maximum` 为本地有日食且太阳高度 > 阈值；
     `visible_during_eclipse` 为 C1–C4 内太阳高于阈值（用
     `rise_set_events` 查升落，无升落时看 C1 高度）；
   - `first_contact_jd_tdb`/`fourth_contact_jd_tdb` 为本地 C1/C4；
     `second_contact_jd_tdb`/`third_contact_jd_tdb` 为本地 C2/C3，仅在
     本地为日全食或日环食时存在；本地无食时四者均为 `std::nullopt`。
2. 新增 `solar_eclipse_local_circumstances(provider, maximum_jd_tdb,
   location)`：
   - 校验最大食 TDB 有限、地点经度有限且纬度在 `(-90, 90)`；以
     `solar_eclipse_state` 确认给定时刻是地心日食（None 报错）；
   - 在给定时刻 ±0.35 天内以 0.005 天粗扫 + 60 次黄金分割最小化站心
     日月角距，作为本地最大食；同一时刻取太阳/月球站心视半径与太阳高度；
   - 观测者按椭球地球（赤道半径 6378.14 km、扁率 1/298.257223563）与
     真赤道视位置求站心日月向量（含视差）；太阳半径 695700 km、月球半径
     1737.4 km；
   - 本地类型按站心分离角与视半径判：`sep ≥ r_s + r_m` 无食；
     `sep ≤ |r_m − r_s|` 时按 `r_m > r_s` 判全食或环食；其余为偏食；
   - 本地有食时从本地最大食向外按固定步长（外切 0.005 天、内切 0.0002
     天）寻找 `sep − (r_s + r_m)` 与 `sep − |r_m − r_s|` 的符号变化并二分
     70 次求根；无法包围时返回错误；
   - 错误带 `solar eclipse local circumstances` 上下文。
3. 位于 `qizheng_ephemeris`（需要地球定向、TT/UT1 换算与升落）；不修改
   `Chart`、既有日食/月食 API、盘种、应用或 LAP；不含天气、地形、气压/
   折射修正、月面地形或月缘修正（月缘）、时区/民用历或页面。

## 验证

- 真实 DE440s（`tests/chart_jpl_test.cpp`）：对 2024-04-08 日全食调用
  `find_solar_eclipses` 取地心最大食，再核对本地见食：
  - Waco（31.5493°N, 97.1467°W）为本地日全食，食分 1.01993（公开表
    1.02）、遮掩率 1.0；以 UT1 对照公开本地时刻：C1 17:20:27、C2 18:38:00、
    最大 18:40:07、C3 18:42:13、C4 20:00:44 UTC，全部差 ≤ 6 秒；
  - Dallas（32.7767°N, 96.7970°W）为本地日全食，食分 1.0154，C1 17:23、
    C2 18:40、最大 18:42、C3 18:44、C4 20:02 UTC（公开表按分钟取整，
    全部差 < 1 分钟）；
  - New York（40.7128°N, 74.0060°W）为本地日偏食，食分 0.91085、遮掩率
    0.89947，只有 C1/C4，无 C2/C3；Los Angeles（34.0522°N, 118.2437°W）
    为本地日偏食，食分 0.57993、遮掩率 0.48887，只有 C1/C4；两者太阳都在
    地平线上，可见；
  - Sydney（−33.8688°N, 151.2093°E）与 London（51.5072°N, 0.1276°W）有
    本地日偏食但太阳在地平线下（高度 −39.8212°、−9.7075°），不可见；
  - Cape Town（−33.9249°N, 18.4241°E）本地无日食（食分 −1.0550、遮掩率
    0、四接触为 nullopt）；Anchorage（61.2181°N, 149.9003°W）本地无日食
    但太阳在地平线上（高度 23.55°），仍为不可见；
  - 错误路径：非有限最大食、非法纬度（90°）、非有限经度、非日食时刻。
- 三套构建零告警，CTest 19/19、20/20、20/20；文档相对链接扫描与
  `git diff --check` 通过；LAP 冒烟通过。

## 来源与边界

- [EclipseWise Solar Eclipse Circumstances Calculator](https://w.w.eclipsewise.com/solar/SEcirc/2001-2100/SE2024Apr08Tcirc.html)：
  本地见食（C1–C4、最大食、食分、遮掩率）的公开口径；
- [AAS Solar Eclipses 2023–2024 Educator PDF](https://eclipse.aas.org/sites/eclipse.aas.org/files/SolarEclipses2023_Educator.pdf)：
  Dallas 本地见食表（按分钟，用于测试对照）；
- [Solar eclipse of April 8, 2024（Wikipedia）](https://en.wikipedia.org/wiki/Solar_eclipse_of_April_8,_2024)：
  Waco 本地 C1/C2/最大/C3/C4 与食分 1.02 的公开对照（仅用于测试）；
- 本轮按公开定义与自身站心几何自行编码，不复制 Besselian 元素、数据表
  或第三方代码；只对测试对照使用上述公开数值；
- 不含天气、地形、气压/折射修正、月面地形/月缘修正、时区/民用历、
  应用视图或 LAP。
