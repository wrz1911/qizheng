# ADR-0227：西洋偶然尊贵的星历扩展（月球交点与固定恒星合相）

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：`AccidentalDignityKind` 追加
  `NorthNodeConjunction`、`SouthNodeConjunction`、
  `RegulusConjunction`、`SpicaConjunction`、`AlgolConjunction` 与对应
  名称；新增 `EphemerisAccidentalDignityOptions`、
  `EphemerisAccidentalDignitySet` 与
  `accidental_dignities_with_ephemeris`（位于 `qizheng_ephemeris`）；
  不修改 `Chart`、星历数据、盘种、应用界面、LAP 或截图
- 范围：`include/qizheng/western.hpp`、`include/qizheng/western_stars.hpp`、
  `src/western.cpp`、`src/ephemeris/western_stars.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`、相关 ADR 的后续说明；不新增星历数据、依赖或页面
- 承接：[ADR-0223](0223-western-accidental-dignities.md) 的偶然尊贵基础
  评分、[ADR-0224](0224-western-accidental-aspects-besieging.md) 的
  偶然尊贵成相与火土夹宫、[ADR-0225](0225-western-dignity-totals.md) 的
  尊贵合计、[ADR-0158](0158-western-lunar-points.md) 的月球交点与
  [ADR-0192](0192-western-fixed-stars.md) 的固定恒星视位置
- 决定：以独立的星历层 API 在既有偶然尊贵结果上追加月球交点与
  Regulus、Spica、Algol 的黄经合相项；核心层 `accidental_dignities`
  不调用星历、结果不变

## 背景

第三方功能缺口中的偶然尊贵在 ADR-0224 后仍缺交点与固定恒星项。
公开 Lilly《Christian Astrology》（1647）的偶然尊贵表给出：

- 与龙首（北交点）部分相合相 +4，与龙尾（南交点）部分相合相 -4；
- 与 Regulus 合相（6° 以内）+6，与 Spica 合相（5° 以内）+5，
  与 Algol 合相（5° 以内）-5。

这些项需要月球交点与固定恒星的位置，而核心层
`accidental_dignities(chart, options)` 只读取 `Chart` 数据、不调用
星历；把它改成接收 provider 会破坏既有核心 API 与分层。因此本轮在
`qizheng_ephemeris` 增加独立扩展 API，保留核心函数不变。

## 决定

1. `AccidentalDignityKind` 末尾追加五个项目（保持既有枚举值不变）：
   `NorthNodeConjunction`（北交点合相）、`SouthNodeConjunction`
   （南交点合相）、`RegulusConjunction`（轩辕十四合相）、
   `SpicaConjunction`（角宿一合相）、`AlgolConjunction`（大陵五合相）；
   `accidental_dignity_kind_name` 同步返回中文名称。
2. 新增 `EphemerisAccidentalDignityOptions`：
   - `accidental`：既有 `AccidentalDignityOptions`，传给
     `accidental_dignities` 作为基础选项；
   - `node_orb_deg`：与北/南交点合相的容许度，默认 1°，对应 Lilly 的
     partile 口径，按严格小于判断；
   - `regulus_orb_deg`、`spica_orb_deg`、`algol_orb_deg`：分别默认
     6°、5°、5°，按不超过（含等号）判断，与既有 `fixed_star_contacts`
     的边界语义一致；
   - 四个容许度均须有限、非负且小于 180°。
3. 新增
   `accidental_dignities_with_ephemeris(provider, chart, node_model,
   options)`，返回 `EphemerisAccidentalDignitySet`：
   - 先调用 `accidental_dignities(chart, options.accidental)` 得到基础
     分项与总分；
   - 以显式 `node_model`（无默认值，沿用 `lunar_point_positions` 的
     显式选择要求）调用 `provider.lunar_points(chart.request.jd_tdb)`，
     取真/平北交点黄经，南交点为北交点加 180° 并归一；
   - 以 `fixed_star_position` 取 Regulus、Spica、Algol 在
     `chart.request.jd_tdb` 的日期真黄道/真春分点视黄经；
   - 对七古典行星的黄经与该五处位置求最短圆周角距：北/南交点严格小于
     `node_orb_deg` 时分别计 +4/-4；Regulus、Spica、Algol 不超过对应
     容许度时分别计 +6/+5/-5；
   - 命中项按 `AccidentalDignityKind` 枚举顺序追加到对应行星的
     `components`，`witness` 保持空，`total_score` 在基础分上累加。
4. 结果保存选项、实际使用的 `node_model`、南北交点与三颗恒星的归一
   黄经；七古典行星的 `bodies` 顺序仍为日、月、水、金、火、木、土。
5. 不包含：黄纬相位、入相/出相、恒星之间相位、其他固定恒星、日主/
   时主/宫位加权、宫神星加重、喜乐/宗派、光线围攻、互容分项或其他
   Lilly 偶然尊贵项目；不修改 `Chart`、既有 `accidental_dignities`、
   `fixed_star_contacts`、`fixed_star_aspects`、盘种、界面或 LAP。

## 验证

- 核心测试检查五个新枚举名称；
- 真实 DE440s 测试核对 `accidental_dignities_with_ephemeris` 的基础
  分项与 `accidental_dignities` 一致、节点与恒星黄经来自 provider、
  每颗行星的新增分项、顺序、权重与总分，并独立重算圆周角距与阈值；
- 真实 DE440s 以构造行星黄经核对北/南交点严格边界、Regulus 6°、
  Spica 5°、Algol 5° 的含边界、阈值覆盖、MeanNode 与多分项顺序；
- 基于现有桩 provider 核对非法容许度、非法节点取法、非有限 TDB、
  缺太阳/行星黄经非有限、交点失败、恒星位置失败与非有限节点；
- 三套构建零警告、CTest（18/18、19/19、19/19）与应用 LAP 启动/输入
  面板状态冒烟通过；此前 29 条临时 LAP 脚本在本机重启后已被清理，本轮
  未逐条重跑；应用 CTest 19/19 覆盖交互，且本轮未修改应用界面；本地
  Markdown 链接无缺失，应用界面与截图未改动。

## 来源

- Lilly《Christian Astrology》（1647）偶然尊贵表及 Regulus、Spica、
  Algol、龙首/龙尾条目参考
  [Oracle Sanctum: Accidental Dignities](https://oraclesanctum.com/horary/learn/rules/accidental-dignities/)、
  [Fixed Stars](https://oraclesanctum.com/horary/learn/rules/fixed-stars/) 与
  [Dragon's Head and Tail](https://oraclesanctum.com/horary/learn/rules/dragons-head-and-tail/)；
- 固定恒星位置沿用本仓库既有
  [ADR-0192](0192-western-fixed-stars.md) 的 `fixed_star_position`；
  交点位置沿用 [ADR-0158](0158-western-lunar-points.md) 的
  `provider.lunar_points` 与显式 `NodeModel`；
- 本仓库按公开权重与自身 `Chart`/星历接口独立设计类型、边界与验证，
  不复制其代码、数据表、字符串表或软件资源；不包含上述未实现项目、
  其他作者的差异表或 `Chart`/界面/LAP 接入。

## 后续

- 本扩展与核心必然/互容合计的组合由
  [ADR-0229](0229-western-ephemeris-dignity-totals.md) 的
  `dignity_totals_with_ephemeris` 提供；本扩展接口不变。
