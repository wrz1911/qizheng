# ADR-0520：西洋宫制极区收尾（Campanus、Regiomontanus、Topocentric 与 APC）

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`src/western.cpp` 新增内部辅助
  `polar_house_axis_flip(last, obliquity, latitude)` 与
  `flip_polar_house_axes(HouseCusps&)`；Campanus、Regiomontanus、
  Topocentric 在极区（`|φ| ≥ 90° − ε`）且原始 `AC − MC` 为负时，保持
  1/7 宫头为校正后的上升/下降，其余宫头各加 180°；APC 改用
  `raw_degree_angles` 计算并按同一条件把 12 宫头整体加 180°；
  `tests/western_test.cpp` 增加六组高纬 12 宫头 Swiss 2.10.03 参考；
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`
  同步；不改公开函数、`HouseSystem`、`Chart`、应用或 LAP 的接口
- 范围：`src/western.cpp`、`tests/western_test.cpp`、`docs/WESTERN.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不改头文件、星历、
  数据、应用或页面
- 承接：[ADR-0519](0519-western-polar-ascendant-correction.md) 的极区上升点
  修正；此前已经完成的 Sunshine 两解与其余宫制

## 背景

ADR-0519 修正了 `angles()` 在极区返回下降点的问题后，开发期 22 宫制高纬
网格（10 个 LAST × 8 个纬度 × 2 个交角）仍显示两组与 Swiss Ephemeris
2.10.03 的系统差异：Campanus、Regiomontanus、Topocentric 在极区未做
Swiss 的极区翻转（除 1/7 外的宫头各加 180°）；APC 以校正后的上升点计算
半日弧与平行圈，而 Swiss 的 `apc_sector` 使用原始轴并在极区对 12 宫头
整体加 180°。

## 决定

1. 新增内部 `polar_house_axis_flip`：仅在 `|φ| ≥ 90° − ε` 且
   `normalize(原始上升 − 原始中天) ≥ 180°` 时为真；与 Swiss 的
   `fabs(fi) >= 90 - ekl && swe_difdeg2n(ac, mc) < 0` 判定等价。
2. Campanus、Regiomontanus、Topocentric 在计算完成后若该条件成立，则
   保持宫头 1/7（已校正的上升/下降）不变，其余十个宫头各加 180°；非极区
   与条件不成立时结果不变。这样与 Swiss 2.10.03 的 12 宫头一致。
3. APC 改用原始轴（`raw_degree_angles`）计算 `δ_A`、半日弧与各平行圈
   交点，再在极区条件成立时把 12 宫头全部加 180°，与 Swiss 2.10.03 的
   结构一致；不再使用校正后的上升点作为 APC 内部轴。
4. 不改变 `angles()` 本身（ADR-0519 已修正）、Sunshine 两解、其他宫制、
   应用、LAP、页面或星历。APC 在高纬其余样例与 Swiss 仍有既有几何口径
   差异（开发网格 160 例中 74 例一致、86 例不一致），不在本轮范围；
   本轮只保证新增的六组高纬参考与其余既有测试通过。
5. 公开 API 无变化；`HouseCusps` 结构与 `HouseSystem` 枚举不变。

## 验证

- `tests/western_test.cpp` 新增 Swiss Ephemeris 2.10.03 参考（阈值
  `1e-6°`，每组 12 宫头）：
  - Campanus：LAST 30°/ε 23.4/φ −89° 与 −80°；
  - Regiomontanus、Topocentric：LAST 30°/ε 23.4/φ −89°；
  - APC：LAST 90°/ε 23.4/φ −70° 与 LAST 270°/ε 23.4/φ 67°。
- 开发期网格（22 宫制 × 10 LAST × 8 纬度 × 2 交角，共 3520 例）与
  pyswisseph 2.10.03 对照：Campanus、Regiomontanus、Topocentric 在 160 个
  高纬样例上全部一致（此前各 35 例差异）；APC 从 90 例差异降为 86 例，
  无新增回退；其余宫制保持不变（WholeSign 0/360 边界已由 ADR-0519 归零）。
- 三套构建零告警；CTest 19/19、20/20、20/20（`qizheng.western` 2.19 秒、
  `qizheng.chart_jpl` 4.25 秒、`qizheng.app` 8.73 秒）；文档相对链接
  6541 个 0 缺失；`git diff --check` 与 LAP 冒烟通过。
- 兼容性：非极区与极区条件不成立时既有宫制结果不变；条件成立时
  Campanus/Regiomontanus/Topocentric 的中间宫头、APC 的全部宫头按
  Swiss 2.10.03 口径变化；未新增公开符号。
