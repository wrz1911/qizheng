# ADR-0422：月食地影模型选项（Geometric / Danjon / Chauvenet）

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`include/qizheng/western.hpp` 新增
  `LunarEclipseShadowModel`（`Geometric`、`Danjon`、`Chauvenet`）与
  `LunarEclipseOptions`（默认 `Geometric`）；`lunar_eclipse_state`、
  `find_lunar_eclipses`、`lunar_eclipse_contacts` 与
  `qizheng/planetary_hours.hpp` 的 `lunar_eclipse_visibility` 新增
  `const LunarEclipseOptions& options = {}`；`src/western.cpp` 按模型计算
  影锥角半径，`src/ephemeris/planetary_hours.cpp` 透传选项；默认几何结果
  不变；不修改 `Chart`、盘种、应用界面或 LAP
- 范围：`include/qizheng/western.hpp`、
  `include/qizheng/planetary_hours.hpp`、`src/western.cpp`、
  `src/ephemeris/planetary_hours.cpp`、`tests/western_test.cpp`、
  `tests/chart_jpl_test.cpp`、`docs/WESTERN.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增星历数据、
  依赖、数据文件、应用视图或 LAP 状态
- 承接：[ADR-0411](0411-western-lunar-eclipse.md) 的月食几何、
  [ADR-0413](0413-western-lunar-eclipse-contacts.md) 的接触时刻、
  [ADR-0419](0419-lunar-eclipse-location-visibility.md) 的地点可见性，以及
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 22 域“未做大气放大”

## 背景

既有月食几何采用纯几何球体影锥：本影
`r_u = R_e − Δ_m (R_s − R_e) / D_s`、半影
`r_p = R_e + Δ_m (R_s + R_e) / D_s`，不含地球大气放大，因此与 NASA 5MCLE
目录（采用 Danjon 放大）相比食分约小 0.018、持续期也略短。NASA 的公开
资料（“Enlargement of Earth's Shadows”）给出两种口径：

- Danjon：`Ru = 1.01 × Pm − Ss + Ps`、`Rp = 1.01 × Pm + Ss + Ps`（1/85
  放大与 1/594 扁率修正合并为 1.01；5MCLE 目录采用）；
- Chauvenet（传统 1/50）：`Ru = 1.02 × (0.998340 × Pm − Ss + Ps)`、
  `Rp = 1.02 × (0.998340 × Pm + Ss + Ps)`（0.998340 为 45° 纬度平均扁率
  修正）。

其中 Pm 为月球地平视差、Ss 为太阳地心视半径、Ps 为太阳地平视差。本轮
把这些模型做成显式可选项，默认仍为既有纯几何口径，避免改变既有结果。

## 决定

1. 新增 `LunarEclipseShadowModel { Geometric, Danjon, Chauvenet }` 与
   `LunarEclipseOptions { shadow_model = Geometric }`。
2. `lunar_eclipse_state`、`find_lunar_eclipses`、`lunar_eclipse_contacts`
   与 `lunar_eclipse_visibility` 新增尾部 `const LunarEclipseOptions&
   options = {}` 形参；既有调用保持默认 `Geometric`，结果不变。
3. 影锥角半径计算：
   - `Geometric`：保持既有 km 公式与 `asin(r / Δ_m)`；
   - `Danjon`：以 `Pm = asin(R_e / Δ_m)`、`Ss = asin(R_s / D_s)`、
     `Ps = asin(R_e / D_s)` 求弧度角半径 `1.01 × Pm ∓ Ss + Ps`（本影取
     `− Ss`、半影取 `+ Ss`）；
   - `Chauvenet`：同上，`1.02 × (0.998340 × Pm ∓ Ss + Ps)`。
   所得角半径（转度）用于类型判定、食分、接触条件与可见性；月球角半径
   不变。
4. 不改变 `Chart`、盘种、应用视图与 LAP（应用仍使用默认几何模型）；
   不含地球形状修正（仅 Chauvenet 的 0.998340 平均因子）、月面地形、
   天气或可见性。

## 验证

- 桩测试（`tests/western_test.cpp`）：以桩盘（太阳 149597870.7 km、月球
  384400 km、月黄纬 0.2°）核对 `Danjon` 与 `Chauvenet` 的本影/半影角
  半径与食分等于从 Pm/Ss/Ps 独立计算的期望值；`Danjon` 与 `Chauvenet`
  类型为月全食且 `Chauvenet > Danjon > Geometric` 的半径；`find_lunar_eclipses`
  在三种模型下的食分与直接状态一致；`lunar_eclipse_contacts` 在 `Danjon`
  下的 P1/U1/U2/U3/U4/P4 逐项满足对应的放大后接触条件，且 P1 早于几何
  模型、P4 晚于几何模型。
- 真实 DE440s（`tests/chart_jpl_test.cpp`）：`Danjon` 食分与 NASA 5MCLE
  目录对照（容差 0.001）：2025-03-14 1.1789/2.2598（目录 1.1784/2.2595）、
  2025-09-07 1.3623/2.3444（目录 1.3619/2.3440）、2026-03-03
  1.1511/2.1842（目录 1.1507/2.1838）、2026-08-28 偏食 0.9303/1.9648
  （目录 0.9299/1.9645）；2025-09-07 接触持续期 326.7/209.4/82.1 分钟与
  2026-08-28 337.8/198.1 分钟与目录一致（容差 0.2 分钟）；`Danjon` 食分
  大于 `Geometric`、`Chauvenet` 大于 `Danjon`；`Danjon` 下北京
  (39.9042, 116.4074) 2025-09-07 最大食可见；默认几何的既有断言继续通过。

## 来源与边界

- [NASA Enlargement of Earth's Shadows](https://eclipse.gsfc.nasa.gov/LEcat5/shadow.html)：
  Danjon 与 Chauvenet 的公开公式及各约数；
- [NASA Five Millennium Catalog of Lunar Eclipses: 2001 to 2100](https://eclipse.gsfc.nasa.gov/LEcat5/LE2001-2100.html)：
  月食食分与持续期对照（仅用于测试，未复制目录数据表）；
- 本轮按公开定义自行编码，不复制第三方代码或数据表；不含地球形状的
  完整修正、月面地形、天气/地形/折射、应用选项界面或 LAP。
