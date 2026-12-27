# ADR-0289：西洋固定恒星与上升/中天的入相/出相相位

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：新增 `FixedStarAnglePhasedAspectOptions`、
  `FixedStarAnglePhasedAspect`、`FixedStarAnglePhasedAspectSet` 与
  `fixed_star_angle_phased_aspects(provider, chart, options)`；不修改
  `Chart`、既有 `fixed_star_aspects`/`fixed_star_phased_aspects`、应用
  界面、LAP 或截图
- 范围：`include/qizheng/western_stars.hpp`、
  `src/ephemeris/western_stars.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`；不新增星历、数据文件、依赖或页面
- 承接：[ADR-0207](0207-western-fixed-star-aspects.md) 的恒星—角点
  黄经相位、[ADR-0285](0285-western-fixed-star-phased-aspects.md) 的
  十曜入相/出相与共享判定、[ADR-0232](0232-western-chart-options-sidereal-mode.md)
  的 `ChartOptions` 恒星黄道模式，以及
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 恒星“上升/中天入相出相”
  缺口
- 决定：新增 `fixed_star_angle_phased_aspects`：锚点只取上升点与中天；
  恒星速度沿用 `jd_tdb ± 0.5` 天中心差分；上升/中天速度由
  `earth_orientation`/`local_apparent_sidereal_time_deg`/`angles` 在
  `jd_ut1`、`jd_tt ± 0.001` 天重算后中心差分得到；恒星黄道盘再扣除
  ayanamsa 在 `jd_tt ± 0.001` 天的差分速度；入相/出相与 `phased_aspects`
  共用 `aspect_core::aspect_application`

## 背景

固定恒星阶段已实现与十曜、上升、中天的黄经相位
（`fixed_star_aspects`，ADR-0207），并在 ADR-0285 为十曜锚点补了入相/
出相（`fixed_star_phased_aspects`，速度用 ±0.5 天中心差分）。当时
的边界明确写着“不含上升/中天（其速度口径需另行定义）”。

本决定为上升点与中天定义显式速度口径并新增独立入口：通过重算本命
前后小步长的地球定向、地方视恒星时与角度求上升/中天黄经的中心差分；
若 `Chart` 处于恒星黄道模式，再减去 ayanamsa 的差分速率（与
`sidereal_chart` 的速度口径一致）。不修改十曜入口与既有 `fixed_star_aspects`。

## 决定

1. 在 `qizheng/western_stars.hpp` 新增（实现位于
   `qizheng_ephemeris`）：
   - `FixedStarAnglePhasedAspectOptions { AspectOrbs aspect_orbs; }`；
   - `FixedStarAnglePhasedAspect { FixedStar star; ChartPoint point;
     AspectKind kind; double exact_angle_deg; double separation_deg;
     double orb_deg; AspectApplication application; }`，`point` 只取
     `ChartPoint::Ascendant` 或 `ChartPoint::Midheaven`；
   - `FixedStarAnglePhasedAspectSet { AspectOrbs aspect_orbs;
     std::vector<FixedStarAnglePhasedAspect> aspects; }`；
   - `fixed_star_angle_phased_aspects(provider, chart, options)`。
2. 计算口径：
   - 相位匹配与 `AspectOrbs` 沿用 `fixed_star_aspects`（默认五项主相位
     含合相，次相位仅在显式赋非负值时参与，每对取角距误差最小者）；
   - 锚点黄经取 `chart.angles.ascendant_deg` 与 `midheaven_deg`；
   - 恒星视黄经取 `fixed_star_position(provider, star,
     chart.request.jd_tdb)`；恒星速度取 `jd_tdb ± 0.5` 天的黄经中心差分
     `remainder(λ₊ − λ₋, 360)`（同 ADR-0285）；
   - 上升/中天速度：在 `chart.request.jd_ut1 ± 0.001` 与
     `jd_tt ± 0.001` 天调用 `earth_orientation`，以
     `local_apparent_sidereal_time_deg(gast, location)` 与
     `angles(last, true_obliquity, latitude)` 求两端的上升/中天黄经，
     作 `remainder(λ₊ − λ₋, 360) / 0.002`（度/天）中心差分；若
     `chart.request.options.sidereal.enabled`，另以
     `ayanamsa_deg(jd_tt ± 0.001, system, kind)` 的差分速率
     `remainder(Δk, 360) / 0.002` 同时从上升与中天速度中扣除；
   - 入相/出相与 `phased_aspects`、`fixed_star_phased_aspects` 共用
     `aspect_core::aspect_application`：残差在 1e-12° 内或相对速度为
     零为 `Neither`，角距减小为 `Applying`、增大为 `Separating`；
   - 结果按恒星枚举序、再按 `{Ascendant, Midheaven}` 顺序；每颗恒星
     与每个角点至多一条最佳相位。
3. 输入校验与边界：
   - 需要 `chart.request.jd_tdb`、`jd_ut1`、`jd_tt` 有限，地点经度有限
     且纬度在 `(-90, 90)`，`chart.angles` 上升/中天有限，`aspect_orbs`
     合法；
   - provider 恒星位置、`earth_orientation`、`angles`、`ayanamsa_deg`
     失败时返回错误，错误带 `fixed star angle phased aspects` 上下文；
   - 只匹配上升与中天；不含十曜锚点、宫头、黄纬、落宫或恒星之间相位；
     不调用 `Chart` 其他字段以外的数据，不修改 `Chart`、既有 API、盘种、
     界面或 LAP。
   - 近极区或角度变化过快时中心差分可能跨过 360°、或上升/中天本身不可
     定义；此时由 `earth_orientation`/`angles` 的错误或结果数值体现，本
     入口不在本决定内引入额外容差或回退。
4. 测试（`tests/chart_jpl_test.cpp`，真实 DE440s）：
   - 以 `kJd`、北京坐标调用 `build_chart` 构造热带盘；
     `fixed_star_angle_phased_aspects` 与 `fixed_star_aspects` 的
     Ascendant/Midheaven 条数一致，逐条比较 star/point/kind/
     exact_angle_deg/separation_deg/orb_deg（1e-12）；
   - 独立重算恒星速度（±0.5 天）与角点速度（±0.001 天的
     `earth_orientation` → LAST → `angles`），按同一判定公式逐条核对
     `application`；核对结果按恒星枚举序、再按上升/中天顺序，且非空；
   - 以 `ChartOptions::sidereal.enabled = true` 构造恒星黄道盘，核对条数
     与 `fixed_star_aspects` 一致，并独立扣除 `ayanamsa_deg` 在
     `jd_tt ± 0.001` 天的差分速度后逐条核对 `application`；
   - 错误路径覆盖非有限 TDB/UT1/TT、经度 NaN、纬度 90°、非有限角度、
     非有限/负可选容许度与 provider 失败。
5. 三套构建零告警，CTest 18/18、19/19、19/19，LAP 冒烟通过，文档相对
   链接扫描无缺失，`git diff --check` 通过。

## 后果

- 固定恒星的“入相/出相”覆盖十曜（ADR-0285）与上升/中天（本 ADR）；
  仍不含宫头锚点、恒星之间入相/出相、赤纬/黄纬入相/出相、更多恒星、
  视差/透视加速、恒星环与页面/LAP。
- 新增入口不改变既有 `fixed_star_aspects` 与 `fixed_star_phased_aspects`
  的输出；`ChartOptions::sidereal` 模式下的角度速度口径与
  `sidereal_chart` 一致。

## 来源与边界

恒星视位置与速度沿用 [ADR-0192](0192-western-fixed-stars.md) 与
[ADR-0285](0285-western-fixed-star-phased-aspects.md)；相位匹配沿用
[ADR-0207](0207-western-fixed-star-aspects.md)；恒星黄道化与 ayanamsa
速度口径沿用 [ADR-0231](0231-western-sidereal-chart.md)/
[ADR-0232](0232-western-chart-options-sidereal-mode.md)；
`earth_orientation`、`local_apparent_sidereal_time_deg` 与 `angles` 为
本仓库既有公开几何实现；不复制第三方代码、数据表或字符串。
