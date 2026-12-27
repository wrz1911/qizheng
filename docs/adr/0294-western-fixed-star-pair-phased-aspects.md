# ADR-0294：西洋固定恒星两两入相/出相相位

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：新增 `FixedStarPairPhasedAspectOptions`、
  `FixedStarPairPhasedAspect`、`FixedStarPairPhasedAspectSet` 与
  `fixed_star_pair_phased_aspects(provider, jd_tdb, options)`；不修改
  `Chart`、既有 `fixed_star_pair_aspects`、应用界面、LAP 或截图
- 范围：`include/qizheng/western_stars.hpp`、
  `src/ephemeris/western_stars.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`；不新增星历、数据文件、依赖或页面
- 承接：[ADR-0208](0208-western-fixed-star-pair-aspects.md) 的恒星之间
  黄经相位、[ADR-0285](0285-western-fixed-star-phased-aspects.md) 的
  恒星入相/出相判定与共享 `aspect_core::aspect_application`，以及
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 恒星“恒星之间入相/出相”缺口
  （十曜、上升/中天、十二宫宫头锚点已由 ADR-0285、ADR-0289、ADR-0292
  提供）
- 决定：新增 `fixed_star_pair_phased_aspects`：对 `first < second` 的
  恒星对复用 `fixed_star_pair_aspects` 的匹配与 `AspectOrbs`，两颗恒星
  速度各由 `fixed_star_position` 在 `jd_tdb ± 0.5` 天中心差分，按
  `aspect_core::aspect_application` 判定入相/出相

## 背景

固定恒星入相/出相已有三个锚点入口：十曜（ADR-0285）、上升/中天
（ADR-0289）与十二宫宫头（ADR-0292）。恒星之间已有静态黄经相位
`fixed_star_pair_aspects`（ADR-0208），但仍未提供恒星对之间的入相/出相。
本决定补齐该入口，使“入相/出相”在恒星领域的锚点集合（十曜、角度、
宫头与恒星之间）完整；不改变既有静态相位与任何其他入口。

## 决定

1. 在 `qizheng/western_stars.hpp` 新增（实现位于
   `qizheng_ephemeris`）：
   - `FixedStarPairPhasedAspectOptions { AspectOrbs aspect_orbs; }`；
   - `FixedStarPairPhasedAspect { FixedStar first; FixedStar second;
     AspectKind kind; double exact_angle_deg; double separation_deg;
     double orb_deg; AspectApplication application; }`，`first < second`
     （枚举序）；
   - `FixedStarPairPhasedAspectSet { AspectOrbs aspect_orbs;
     std::vector<FixedStarPairPhasedAspect> aspects; }`；
   - `fixed_star_pair_phased_aspects(provider, jd_tdb, options)`。
2. 计算口径：
   - 相位匹配与 `AspectOrbs` 沿用 `fixed_star_pair_aspects`（对
     `first < second` 每对按角距误差最小取一条启用相位；默认五项主相位
     含合相，次相位须显式赋非负值）；
   - 每颗恒星视黄经 `λ(t)` 取 `fixed_star_position(provider, star,
     jd_tdb)`，速度取 `remainder(λ(t+0.5) − λ(t−0.5), 360)`（度/天，同
     ADR-0285）；两颗星速度各自独立计算；
   - 入相/出相与 `phased_aspects` 共用 `aspect_core::aspect_application`
     （以 first 为第一方、second 为第二方，残差在 1e-12° 内或相对速度
     为零为 `Neither`，角距减小为 `Applying`、增大为 `Separating`）；
   - 结果按 first、再按 second 枚举序排列，每对至多一条最佳相位；不读
     `Chart`、地点、地球定向、宫头、宫位或相位表。
3. 校验与边界：
   - `aspect_orbs` 须合法（各相位与可选次相位有限非负）；`jd_tdb` 须
     有限；`fixed_star_position`/provider 失败时返回错误，错误带
     `fixed star pair phased aspects` 上下文；
   - 不调用星历本身（仅 provider 恒星位置）；不修改既有
     `fixed_star_pair_aspects`、`fixed_star_phased_aspects`、
     `fixed_star_angle_phased_aspects`、`fixed_star_cusp_phased_aspects`、
     盘种、界面或 LAP。
4. 测试（`tests/chart_jpl_test.cpp`，真实 DE440s）：
   - 在 `kJd` 默认选项下与 `fixed_star_pair_aspects` 逐条比较
     first/second/kind/精确角/角距/orb（1e-12°），条数一致；
   - 独立以 `fixed_star_position` 重算 60 颗恒星的视黄经与 ±0.5 天速度，
     核对每条角距与 `application`（同一几何公式）；
   - 自定义 `semi_square_deg = 1.0` 选项与 `fixed_star_pair_aspects` 的
     同选项条数与字段一致；核对 first < second 与 first/second 排序；
   - 错误路径覆盖负/非有限可选容许度、非有限 `jd_tdb` 与 provider 失败。
5. 三套构建零告警，CTest 18/18、19/19、19/19，LAP 冒烟通过，文档相对
   链接扫描无缺失，`git diff --check` 通过。

## 后果

- 固定恒星入相/出相覆盖十曜、上升/中天、十二宫宫头与恒星之间；
  未实现：更多恒星、视差/透视加速、恒星环、页面或 LAP 接入。
- 新增入口不改变既有固定恒星相位/入相/出相入口的输出；ABI 仅追加
  新类型与函数。

## 来源与边界

恒星视位置与速度沿用 [ADR-0192](0192-western-fixed-stars.md) 与
[ADR-0285](0285-western-fixed-star-phased-aspects.md)；恒星之间相位
匹配沿用 [ADR-0208](0208-western-fixed-star-pair-aspects.md)；入相/
出相判定沿用 [ADR-0200](0200-western-phased-aspects-body-orbs.md) 的
共享 `aspect_core::aspect_application`；不复制第三方代码、数据表或
字符串。
