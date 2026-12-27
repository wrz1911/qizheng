# ADR-0270：西洋固定恒星之间赤纬平行/反平行

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：新增
  `FixedStarPairDeclinationAspectOptions`、
  `FixedStarPairDeclinationAspect`、
  `FixedStarPairDeclinationAspectSet` 与
  `fixed_star_pair_declination_aspects(provider, jd_tdb, options)`；
  在目标 TDB 求全部 60 颗恒星的日期真赤道赤纬，对 `first < second`
  的每一对按同号/异号判定平行/反平行；不修改 `Chart`、既有恒星 API、
  应用选择器、LAP 或截图
- 范围：`include/qizheng/western_stars.hpp`、
  `src/ephemeris/western_stars.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`；不新增星历、数据文件、依赖或页面
- 承接：[ADR-0164](0164-western-antiscia-declination.md) 的赤纬
  平行/反平行约定、[ADR-0192](0192-western-fixed-stars.md) 的固定恒星
  目录与视位置、[ADR-0208](0208-western-fixed-star-pair-aspects.md) 的
  恒星之间黄经相位与 [ADR-0269](0269-western-fixed-star-declination-aspects.md)
  的固定恒星与本命锚点赤纬平行/反平行；补齐缺口清单“恒星”中
  “恒星之间赤纬相位”一项
- 决定：新增固定恒星两两之间的赤纬平行/反平行 API：在目标 TDB 求
  全部 60 颗恒星的日期真赤道赤纬；对 `first < second` 的每一对，
  赤纬同号（含任一为 0）判平行、偏差 `|d_first − d_second|`；严格
  异号判反平行、偏差 `|d_first + d_second|`；偏差不超过 `orb_deg`
  （默认 1.2°）时返回一条，结果按 first、再按 second 枚举序排列

## 背景

固定恒星领域已具备：目录、名称/Bayer 缩写、视位置（ADR-0192）、
盘点与恒星之间的黄经相位（ADR-0207）、恒星之间的黄经相位（ADR-0208）、
盘点与恒星之间的赤纬平行/反平行（ADR-0269）以及每日升落/中天
（ADR-0206）。缺口清单仍记录“恒星之间赤纬相位”未实现。

赤纬平行/反平行的判定约定已经固定（ADR-0164、ADR-0269）：同号
（含任一为 0）为平行、偏差 `|d1 − d2|`；严格异号为反平行、偏差
`|d1 + d2|`；默认容许度 1.2°（1°12′）；每一对锚点至多返回一条。
本决定把这套约定复用到全部 60 颗固定恒星两两之间，不引入新的容许度
口径，也不把黄经/黄纬判断混入结果。

## 决定

1. 在 `qizheng/western_stars.hpp`（实现属于 `qizheng_ephemeris`）
   新增：
   - `FixedStarPairDeclinationAspectOptions { double orb_deg = 1.2; }`；
   - `FixedStarPairDeclinationAspect`：`first`、`second`
     （`first < second`，枚举序）、`kind`
     （`DeclinationAspectKind`）、`first_declination_deg`、
     `second_declination_deg`、`orb_deg`；
   - `FixedStarPairDeclinationAspectSet`：`allowed_orb_deg`、
     `aspects`；
   - `fixed_star_pair_declination_aspects(provider, jd_tdb, options)`。
2. 计算规则：
   - 在 `jd_tdb` 用 `fixed_star_position` 求全部 60 颗恒星的
     `declination_deg`；
   - 对 `first < second` 的每一对：`d_first * d_second >= 0` 判
     `Parallel`、偏差 `|d_first − d_second|`；严格异号判
     `Contraparallel`、偏差 `|d_first + d_second|`；
   - 偏差不超过 `options.orb_deg` 时加入结果；每对至多一条；结果按
     first、再按 second 枚举序排列。
3. 选项 `orb_deg` 须有限且非负；`jd_tdb` 须有限；provider 的恒星
   位置错误带上下文返回。只判断赤纬平行/反平行，不判断黄经相位、
   黄纬、落宫、与盘点的赤纬相位或入相/出相；不需要 `Chart`，不修改
   `Chart`、既有恒星 API、应用界面或 LAP。

## 验证

- `tests/chart_jpl_test.cpp`：真实 DE440s 在 `kJd` 以
  `fixed_star_position` 独立重算全部 60×59/2 对恒星的赤纬，对默认
  1.2° 与自定义 5° 两组选项比较数量、`allowed_orb_deg`、`first < second`、
  排序、类别、两方赤纬与 `orb_deg`；
- 错误路径：负/非有限 `orb_deg`、非有限 `jd_tdb` 与 provider 失败；
- 三套构建零告警，CTest 18/18、19/19、19/19，LAP 冒烟通过，文档链接
  扫描无缺失，`git diff --check` 通过。

## 后果

- 固定恒星赤纬覆盖“恒星-本命锚点”（ADR-0269）与“恒星-恒星”
  （本 ADR）两个方向；既有恒星目录/视位置/黄经相位/每日升落与赤纬
  位置/平行反平行 API 不变。
- 尚未接入 `Chart`、相位表、盘面、恒星环或 LAP；不包含更多恒星、
  黄纬相位、入相/出相、偕日升落、视差/引力偏折/透视加速或页面。

## 来源与边界

恒星目录与视位置沿用 [ADR-0192](0192-western-fixed-stars.md) 的 BSC5
来源与归约边界；赤纬平行/反平行的同号/异号、零赤纬与容许度约定沿用
[ADR-0164](0164-western-antiscia-declination.md) 与
[ADR-0269](0269-western-fixed-star-declination-aspects.md)；恒星之间
黄经相位的枚举与排序沿用 [ADR-0208](0208-western-fixed-star-pair-aspects.md)。
