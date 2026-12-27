# ADR-0279：西洋固定恒星黄纬平行/反平行

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：新增 `LatitudeAspectKind`、
  `latitude_aspect_kind_name`、`FixedStarLatitudeAspectOptions`、
  `FixedStarLatitudeAspect`、`FixedStarLatitudeAspectSet`、
  `fixed_star_latitude_aspects`、`FixedStarPairLatitudeAspectOptions`、
  `FixedStarPairLatitudeAspect`、`FixedStarPairLatitudeAspectSet` 与
  `fixed_star_pair_latitude_aspects`；不修改 `Chart`、既有恒星 API、
  应用选择器、LAP 或截图
- 范围：`include/qizheng/western_stars.hpp`、
  `src/ephemeris/western_stars.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；
  不新增星历、数据文件、依赖或页面
- 承接：[ADR-0164](0164-western-antiscia-declination.md) 的平行/反平行
  语义、[ADR-0269](0269-western-fixed-star-declination-aspects.md) 与
  [ADR-0270](0270-western-fixed-star-pair-declination-aspects.md) 的恒星
  赤纬版本，以及 [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 恒星
  “不含黄纬相位”的缺口
- 决定：新增固定恒星与本命锚点、以及固定恒星之间的**黄纬平行/反平行**：
  恒星取日期真黄道黄纬，锚点取十曜实际视黄纬（上升/中天按 0°）；同号
  （含任一为 0）判平行取 `|β_star − β_point|`，严格异号判反平行取
  `|β_star + β_point|`；默认容许度 1.2°，每对至多一条

## 背景

固定恒星领域已有：目录与视位置、与本命锚点黄经相位与合相接触、
恒星之间黄经相位、与本命锚点赤纬平行/反平行（ADR-0269）、恒星之间赤纬
平行/反平行（ADR-0270）、每日升落/上下中天（ADR-0206）。缺口清单在
恒星条目仍记录“不含 … 黄纬相位、入相/出相、偕日升落/偕日合 …”。

黄纬是黄道坐标中与黄经正交的维度；恒星与锚点的黄纬平行/反平行可用与
赤纬平行/反平行相同的“同号平行、异号反平行、取偏差、按容许度筛选”
语义表达，只是比较量从赤纬换成黄纬。本决定补齐该入口，与既有赤纬版本
并列；不改变赤纬 API 或恒星视位置归约。

## 决定

1. 在 `qizheng/western_stars.hpp` 新增：
   - `LatitudeAspectKind { Parallel, Contraparallel }` 与
     `latitude_aspect_kind_name`（“平行”“反平行”，未知为空）；
   - `FixedStarLatitudeAspectOptions { double orb_deg = 1.2; }`；
   - `FixedStarLatitudeAspect { star; point; kind; star_latitude_deg;
     point_latitude_deg; orb_deg; }`；每个恒星-锚点对最多一条；
   - `FixedStarLatitudeAspectSet { allowed_orb_deg; aspects; }`；
   - `fixed_star_latitude_aspects(provider, chart, options)`；
   - `FixedStarPairLatitudeAspectOptions`、
     `FixedStarPairLatitudeAspect { first; second; kind;
     first_latitude_deg; second_latitude_deg; orb_deg; }`、
     `FixedStarPairLatitudeAspectSet` 与
     `fixed_star_pair_latitude_aspects(provider, jd_tdb, options)`。
2. 口径：
   - 恒星黄纬取 `fixed_star_position` 在目标 TDB 的日期真黄道黄纬；
   - 本命锚点：十曜取 `Chart` 中各星体的实际视黄纬，上升与中天按
     0°；恒星对取 60 颗固定恒星两两 `first < second`；
   - 同号（含任一为 0）判平行，偏差 `|β_first − β_second|`；严格异号
     判反平行，偏差 `|β_first + β_second|`；偏差不超过 `orb_deg` 时
     返回一条；结果按恒星、锚点枚举序（恒星对按 first、second）；
   - 不判断黄经相位、赤纬、落宫、入相/出相或偕日升落。
3. 校验：`orb_deg` 须非负有限；`Chart` 的十曜黄经与黄纬须有效（黄纬
   在 [-90, 90]）、上升/中天须有限；本命/目标时间有限；provider 失败
   传播错误；不修改 `Chart`，不需要真黄赤交角、GAST、地点或宫头。
4. 测试（真实 DE440s，`chart_jpl_test`）：
   - 桩构造以 Regulus 的视黄纬设太阳为同号、月亮为异号，核对默认
     1.2° 下 Regulus-太阳平行、Regulus-月亮反平行的偏差与黄纬字段；
   - 真实盘独立重算 60 恒星 × 12 锚点在默认 1.2°、0.5°、3.0° 下的
     结果，比较数量、顺序、kind、黄纬与偏差；
   - 真实时间独立重算 60 恒星两两在默认 1.2°、0.5°、3.0° 下的结果；
   - 错误路径：负/非有限 orb、非有限黄纬、黄纬 91°、缺曜、非有限
     上升、非有限时间、provider 失败；pair 的负/非有限 orb、非有限
     时间与 provider 失败；枚举名称核对。
5. 三套构建零告警，CTest 18/18、19/19、19/19，LAP 冒烟通过，文档链接
   扫描无缺失，`git diff --check` 通过。

## 后果

- 固定恒星的黄纬平行/反平行（与本命锚点、恒星之间）进入领域层，
  缺口清单恒星“黄纬相位”补齐这一口径；仍不含入相/出相、偕日升落/
  偕日合、视差/引力偏折/透视加速、更多恒星或页面。
- 尚未接入 `Chart`、相位表、盘面或 LAP；默认容许度与既有赤纬版本
  一致为 1.2°，不引入新的默认值。

## 来源与边界

平行/反平行判定与默认 1.2° 容许度沿用
[ADR-0164](0164-western-antiscia-declination.md)、
[ADR-0269](0269-western-fixed-star-declination-aspects.md) 与
[ADR-0270](0270-western-fixed-star-pair-declination-aspects.md)；恒星黄纬
来自既有 `fixed_star_position` 的公开天文归约；不复制第三方代码、
数据表或字符串。
