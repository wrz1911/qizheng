# ADR-0417：西洋日食几何（状态、最大食搜索、类型与 gamma）

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`include/qizheng/western.hpp` 新增
  `SolarEclipseKind`、`SolarEclipseState`、`SolarEclipseEvent`、
  `solar_eclipse_name`、`solar_eclipse_state` 与 `find_solar_eclipses`；
  `src/western.cpp` 按日月地心视位置与球体影轴几何求日食类型、最大食、
  gamma 与影锥半径；位于 `qizheng_core`，不修改 `Chart`、既有月食 API、
  盘种、应用界面或 LAP
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`；不新增星历数据、依赖、数据文件、应用视图或 LAP 状态
- 承接：[ADR-0411](0411-western-lunar-eclipse.md) 的球体影锥月食几何、
  [ADR-0413](0413-western-lunar-eclipse-contacts.md) 的月食接触时刻、
  [ADR-0173](0173-western-lunar-phase-times.md) 的月相时刻，以及
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 22 域“未做日食、可见性
  与大气放大”

## 背景

第 22 域已有月相、月食几何、月食接触时刻与应用视图，但日食仍未实现。
NASA 的公开日食资料把日食分为偏食（只有半影扫过地球）、环食（反本影
扫过地球）、全食（本影扫过地球）与全环食（本影与反本影在地球不同区域
都触及地表）；`gamma` 为最大食时影轴到地心距离与地球赤道半径之比，
影轴过地心北侧为正；最大食为影轴最接近地心的时刻。本仓库按自己的球体
影轴几何自行求解，不复制 NASA 的 Besselian 元素、目录表格或第三方代码。

## 决定

1. 新增 `SolarEclipseKind { None, Partial, Annular, Total, Hybrid }` 与
   `solar_eclipse_name`（无日食、日偏食、日环食、日全食、全环食；未知
   枚举返回空）。
2. 新增 `solar_eclipse_state(provider, jd_tdb)`：取
   `provider.apparent_geocentric_ecliptic` 的日月地心视位置（有限且距离
   为正），按球体模型（地球赤道半径 6378.137 km、太阳半径 695700 km、
   月球平均半径 1737.4 km）求：
   - 影轴为过月球、背离太阳的直线（由日月位置向量确定）；
     `axis_distance_km` 为地心到影轴的垂直距离，`gamma` 为带符号的
     `axis_distance_km / 6378.137`（月球黄纬高于太阳时为正）；
   - 地心到月影基本平面的轴向距离 s 处本影半径
     `R_m − s tan f2`（负值为反本影）、半影半径 `R_m + s tan f1`，
     `sin f1 = (R_s + R_m) / 日月距离`、`sin f2 = (R_s − R_m) / 日月距离`；
   - 类型：`d > R_e + 半影半径` 为无日食；`d < R_e` 时按影轴与地表两个
     交点处本影半径符号判全食（均正）、环食（均负）或全环食（一正一
     负）；`d ≥ R_e` 但本影/反本影擦过地球（`d − R_e < |本影半径|`）时
     为全食/环食（非中心食），否则为偏食；
   - `separation_deg` 为日月地心视角距，`sun_radius_deg`/
     `moon_radius_deg` 为视半直径。
   只用日月视位置；不依赖地点、地球定向、UT1/TT、大气折射或椭球地球；
   不采用月面地形、月缘修正、见食地、局部食分/持续期、接触时刻或
   可见性；错误带 `solar eclipse` 上下文。
3. 新增 `find_solar_eclipses(provider, start_jd_tdb, end_jd_tdb)`：先以
   `lunar_phase_times` 取窗口内（含两端，≤400 天）的新月，再在每次新月
   ±1 天内以 0.05 天步长粗扫 + 60 次黄金分割细化地心到影轴距离的最小值，
   作为最大食时刻；只返回非 None 事件，按最大食时刻升序；最大食可略
   越出请求窗口（仍在对应新月 ±1 天内）；窗口内无新月时返回空；错误带
   `solar eclipse search` 上下文。
4. 不修改 `Chart`、月食 API、盘种、应用视图或 LAP；不新增星历、数据
   文件或依赖。

## 验证

- 桩测试（`tests/western_test.cpp`）：以日月视位置独立重算全部状态字段
  与类型，核对月球距离 360000 km（全食）、400000 km（环食）、373000 km
  （全环食）、黄纬 1.1°（偏食）、2.0°（无食）五种情形；核对 gamma 符号
  （±1.1°）、日月视角距、视半直径、名称；搜索覆盖单事件、多新月（第二
  次新月间隔 360/(13.176−0.9856) 天）与无食新月；错误路径覆盖非有限
  TDB、Sun/Moon provider 失败、非有限黄纬、零/负距离、非法窗口与过宽
  窗口。
- 真实 DE440s（`tests/chart_jpl_test.cpp`）：以 NASA 2021 世纪日食目录
  的 8 次事件逐条核对类型、最大食 TDB 时刻（容差 60 秒）与 gamma（容差
  0.001），全部吻合，实测最大食时刻偏差小于 1 秒、gamma 与目录 4 位
  小数一致：2005-04-08 全环食（gamma −0.3473）、2023-10-14 环食
  （+0.3753）、2024-04-08 全食（+0.3431）、2025-03-29 偏食（+1.0405）、
  2025-09-21 偏食（−1.0651）、2026-02-17 环食（−0.9743）、2026-08-12
  全食（+0.8977）、2027-08-02 全食（+0.1421）；另外核对 2024-05 无食
  新月窗口返回空，以及最大食时刻状态与事件字段一致。

## 来源与边界

- [NASA Five Millennium Catalog of Solar Eclipses: 2001 to 2100](https://eclipse.gsfc.nasa.gov/SEcat5/SE2001-2100.html)：
  日食类型与最大食、gamma 的口径及对照数据（仅用于测试，未复制的目录
  表格不进入仓库）；
- [NASA Key to Catalog of Solar Eclipses](https://eclipse.gsfc.nasa.gov/SEcat5/SEcatkey.html)：
  gamma、最大食与类型的公开定义；
- 本轮按公开定义与自身几何自行编码，不复制 NASA 的 Besselian 元素、
  数据表或第三方代码；
- 不含见食地、局部食分、接触时刻、可见性、大气放大、地球椭率、月面
  地形、应用视图或 LAP。
