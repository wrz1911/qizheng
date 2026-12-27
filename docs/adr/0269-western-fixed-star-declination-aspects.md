# ADR-0269：西洋固定恒星赤纬平行/反平行

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：新增 `FixedStarDeclinationAspectOptions`、
  `FixedStarDeclinationAspect`、`FixedStarDeclinationAspectSet` 与
  `fixed_star_declination_aspects(provider, chart, options)`；以
  `fixed_star_position` 的日期真赤道赤纬与 `declination_positions`
  比较，按同号/异号判定平行/反平行；不修改 `Chart`、既有恒星 API、
  应用选择器、LAP 或截图
- 范围：`include/qizheng/western_stars.hpp`、
  `src/ephemeris/western_stars.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`；不新增星历、数据文件、依赖或页面
- 承接：[ADR-0164](0164-western-antiscia-declination.md) 的赤纬
  平行/反平行约定、[ADR-0192](0192-western-fixed-stars.md) 的固定恒星
  目录与视位置、[ADR-0207](0207-western-fixed-star-aspects.md) 与
  [ADR-0208](0208-western-fixed-star-pair-aspects.md) 的恒星相位，以及
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md)“恒星赤纬”缺口
- 决定：新增固定恒星与十曜、上升、中天的赤纬平行/反平行 API：赤纬
  同号（含任一为 0）判平行、偏差 `|d_star − d_point|`；严格异号判
  反平行、偏差 `|d_star + d_point|`；偏差不超过 `orb_deg`（默认
  1.2°）时每星-锚点对报告一条

## 背景

固定恒星领域已有目录、名称/Bayer 缩写、视位置、盘点/恒星之间黄经
相位、合相接触与每日升落/中天（ADR-0192、ADR-0206、ADR-0207、
ADR-0208）；赤纬领域已有十曜、上升、中天的赤纬位置与平行/反平行
（ADR-0164）。缺口清单记录“不含……恒星赤纬”，即尚未把固定恒星的
日期真赤道赤纬与本命锚点的赤纬作平行/反平行比较。

固定恒星视位置已经返回日期真赤道 RA/Dec；赤纬相位已有明确的入口
约定：同号（含任一为 0）为平行、严格异号为反平行，每一对锚点最多
返回一条，平行偏差取 `|d1 − d2|`、反平行偏差取 `|d1 + d2|`，默认
容许度 1.2°（1°12′）。本决定把这套约定复用到恒星与本命锚点之间，
不引入新的容许度口径或行星黄经/黄纬判断。

## 决定

1. 在 `qizheng/western_stars.hpp`（实现属于 `qizheng_ephemeris`）
   新增：
   - `FixedStarDeclinationAspectOptions { double orb_deg = 1.2; }`；
   - `FixedStarDeclinationAspect`：`star`、`point`、
     `kind`（`DeclinationAspectKind`，平行/反平行）、
     `star_declination_deg`、`point_declination_deg`、`orb_deg`；
   - `FixedStarDeclinationAspectSet`：`allowed_orb_deg` 与
     `aspects`；
   - `fixed_star_declination_aspects(provider, chart, options)`。
2. 计算规则：
   - 恒星赤纬取 `fixed_star_position(provider, star,
     chart.request.jd_tdb)` 的 `declination_deg`；
   - 本命锚点赤纬取 `declination_positions(chart)`（十曜、上升、中天）；
   - 对每颗恒星与每个锚点：`star_dec * point_dec >= 0` 判
     `Parallel`、偏差 `|star_dec − point_dec|`；严格异号判
     `Contraparallel`、偏差 `|star_dec + point_dec|`；
   - 偏差不超过 `options.orb_deg` 时加入结果；每对至多一条；
   - 结果按 `FixedStar` 枚举序、再按 `ChartPoint` 枚举序排列。
3. 选项 `orb_deg` 须有限且非负；本命 `jd_tdb` 须有限；
   `declination_positions` 的错误与 provider 的恒星位置错误原样带
   上下文返回。只判断赤纬平行/反平行，不判断黄经相位、黄纬、落宫、
   入相/出相或恒星之间赤纬相位；不修改 `Chart`、既有恒星 API、
   应用界面或 LAP。

## 验证

- `tests/chart_jpl_test.cpp`：真实 DE440s 在 `kJd` 建北京本命盘，以
  `declination_positions` 与 `fixed_star_position` 独立重算全部
  60 恒星 × 12 锚点的平行/反平行，比较默认（1.2°）与自定义 5° 两组
  结果的排序、类别、两方赤纬与 `orb_deg`；
- 构造夹具：令太阳取 Regulus 的视黄经/黄纬（精确平行）、月亮取
  其 `λ+180°` 与反号黄纬（精确反平行），核对 `kind` 与 `orb ≈ 0`；
- 错误路径：负/非有限 `orb_deg`、非有限本命 `jd_tdb`、非有限黄纬与
  provider 失败；
- 三套构建零告警，CTest 18/18、19/19、19/19，LAP 冒烟通过，文档链接
  扫描无缺失，`git diff --check` 通过。

## 后果

- 固定恒星与赤纬两领域在领域层接通；既有恒星目录/视位置/黄经相位/
  合相接触/每日升落与既有赤纬位置/平行反平行 API 不变。
- 尚未接入 `Chart`、相位表、盘面、恒星环或 LAP；不包含恒星之间
  赤纬相位、黄纬相位、入相/出相、偕日升落、视差/引力偏折/透视加速
  或更多恒星。

## 来源与边界

恒星目录与视位置沿用 [ADR-0192](0192-western-fixed-stars.md) 的 BSC5
来源与归约边界；赤纬平行/反平行的同号/异号、零赤纬与容许度约定沿用
[ADR-0164](0164-western-antiscia-declination.md)；入相/出相、黄纬
相位、恒星之间赤纬相位与恒星环不在本次范围。
