# ADR-0292：西洋固定恒星与十二宫宫头的入相/出相相位

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：新增 `FixedStarCuspPhasedAspectOptions`、
  `FixedStarCuspPhasedAspect`、`FixedStarCuspPhasedAspectSet` 与
  `fixed_star_cusp_phased_aspects(provider, chart, options)`；不修改
  `Chart`、既有 `fixed_star_aspects`/`fixed_star_angle_phased_aspects`、
  应用界面、LAP 或截图
- 范围：`include/qizheng/western_stars.hpp`、
  `src/ephemeris/western_stars.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`；不新增星历、数据文件、依赖或页面
- 承接：[ADR-0207](0207-western-fixed-star-aspects.md) 的恒星黄经相位
  匹配、[ADR-0285](0285-western-fixed-star-phased-aspects.md) 的入相/
  出相共享判定、[ADR-0289](0289-western-fixed-star-angle-phased-aspects.md)
  的上升/中天入相/出相，以及
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 恒星“宫头入相出相”缺口；
  宫制使用既有 `HouseSystem` 与 `house_cusps`（ADR-0155、ADR-0157 等）
- 决定：新增 `fixed_star_cusp_phased_aspects`：锚点为 `chart.houses`
  的十二宫头；宫头速度按 `ChartOptions::house_system` 在 `jd_ut1`/
  `jd_tt ± 0.001` 天重算 `house_cusps` 后中心差分，恒星黄道盘再扣除
  ayanamsa 差分速度；入相/出相与 `phased_aspects` 共用
  `aspect_core::aspect_application`

## 背景

固定恒星的入相/出相已覆盖十曜（ADR-0285）与上升点/中天（ADR-0289）。
缺口清单恒星一行仍记录“宫头入相出相”未实现。十二宫宫头由调用方所选
宫制决定，随本命时刻的地方视恒星时、真黄赤交角与地理纬度变化；要在
同一套入相/出相框架下给出宫头锚点，需要为宫头定义显式速度口径。

本决定按调用方所选宫制重算宫头并对其黄经作中心差分，作为宫头速度；
其余匹配、恒星速度、入相/出相判定与既有入口一致。它不引入新宫制、
不修改既有 `HouseCusps`/`Chart`，也不改变 `fixed_star_aspects` 的锚点
（十曜 + 上升/中天）。

## 决定

1. 在 `qizheng/western_stars.hpp` 新增（实现位于
   `qizheng_ephemeris`）：
   - `FixedStarCuspPhasedAspectOptions { AspectOrbs aspect_orbs; }`；
   - `FixedStarCuspPhasedAspect { FixedStar star; std::uint8_t house;
     AspectKind kind; double exact_angle_deg; double separation_deg;
     double orb_deg; AspectApplication application; }`，`house` 取
     1..12（对应 `HouseCusps::cusp_longitudes_deg[house − 1]`）；
   - `FixedStarCuspPhasedAspectSet { AspectOrbs aspect_orbs;
     std::vector<FixedStarCuspPhasedAspect> aspects; }`；
   - `fixed_star_cusp_phased_aspects(provider, chart, options)`。
2. 计算口径：
   - 相位匹配与 `AspectOrbs` 沿用 `fixed_star_aspects`（默认五项主相位
     含合相，次相位仅在显式赋非负值时参与，每对取角距误差最小者）；
   - 锚点黄经取 `chart.houses.cusp_longitudes_deg[0..11]`；
   - 恒星视黄经与速度同 `fixed_star_phased_aspects`（`fixed_star_position`
     在 `jd_tdb ± 0.5` 天中心差分 `remainder(λ₊ − λ₋, 360)`）；
   - 宫头速度：在 `chart.request.jd_ut1`、`jd_tt ± 0.001` 天调用
     `earth_orientation`，以 `local_apparent_sidereal_time_deg` 求地方
     视恒星时，再调用 `house_cusps(chart.request.options.house_system,
     last, true_obliquity, latitude)`；对 12 个黄经作
     `remainder(λ₊ − λ₋, 360) / 0.002`（度/天）中心差分；若
     `chart.request.options.sidereal.enabled`，另以 `ayanamsa_deg` 在
     `jd_tt ± 0.001` 天的差分速率同时从 12 个宫头速度扣除；
   - 入相/出相与 `phased_aspects`、`fixed_star_phased_aspects`、
     `fixed_star_angle_phased_aspects` 共用 `aspect_core::aspect_application`；
   - 结果按恒星枚举序、再按宫头 1..12 排列；每颗恒星与每个宫头至多
     一条最佳相位。
3. 输入校验与边界：
   - 需要 `chart.request.jd_tdb`/`jd_ut1`/`jd_tt` 有限，地点经度有限且
     纬度在 `(-90, 90)`，12 个宫头有限，`aspect_orbs` 合法；
   - provider 恒星位置、`earth_orientation`、`house_cusps`（如高纬
     Placidus 不可定义）或 `ayanamsa_deg` 失败时返回错误，错误带
     `fixed star cusp phased aspects` 上下文；
   - 只匹配十二宫头；不含十曜、上升/中天（另由既有入口提供）、黄纬、
     落宫或恒星之间相位；不修改 `Chart`、既有 API、盘种、界面或 LAP。
4. 测试（`tests/chart_jpl_test.cpp`，真实 DE440s）：
   - `kJd`、北京坐标 `build_chart`（默认 Placidus）热带盘：
     - 独立枚举 60 恒星 × 12 宫头、按默认五项主相位与 `AspectOrbs`
       核对结果条数一致；逐条核对 `house`（1..12）、`separation_deg`
       （由恒星视黄经与宫头黄经重算）、`exact_angle_deg`、`orb_deg`；
     - 宫头 1 与 10 的条目与 `fixed_star_angle_phased_aspects` 的
       上升/中天条目核对（star、kind、separation、orb，1e-9°），条数
       一致；
     - 结果按恒星枚举序、再按宫头 1..12 排序且非空；
   - `ChartOptions` 设为 `WholeSign` 构建：核对非空、各宫头为 30° 倍数、
     每条 `separation_deg` 与恒星—宫头重算一致；
   - 错误路径覆盖非有限 TDB/UT1/TT、纬度 90°、非有限宫头、非有限/
     负可选容许度与 provider 失败。
5. 三套构建零告警，CTest 18/18、19/19、19/19，LAP 冒烟通过，文档相对
   链接扫描无缺失，`git diff --check` 通过。

## 后果

- 固定恒星的入相/出相现在覆盖十曜、上升/中天与十二宫宫头；仍不含
  宫头之间、黄纬/赤纬入相/出相、更多恒星、视差/透视加速、恒星环与
  页面/LAP。
- 宫头速度随所选宫制与 `ChartOptions::sidereal` 变化；高纬不可定义的
  宫制（如 Placidus 极区）按 `house_cusps` 的错误返回，不静默退回其他
  宫制。新增入口不改变既有恒星 API 输出。

## 来源与边界

恒星视位置与速度沿用 [ADR-0192](0192-western-fixed-stars.md) 与
[ADR-0285](0285-western-fixed-star-phased-aspects.md)；相位匹配沿用
[ADR-0207](0207-western-fixed-star-aspects.md)；角点速度与 ayanamsa
口径沿用 [ADR-0289](0289-western-fixed-star-angle-phased-aspects.md)；
宫头由既有 `house_cusps` 按所选宫制计算；不复制第三方代码、数据表或
字符串。
