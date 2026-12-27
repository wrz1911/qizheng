# ADR-0223：西洋偶然尊贵基础评分

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：新增 `AccidentalDignityKind`、
  `AccidentalDignityComponent`、`AccidentalDignity`、
  `AccidentalDignityOptions`、`AccidentalDignitySet`、
  `accidental_dignity_kind_name` 与 `accidental_dignities`；位于
  `qizheng::western` 核心库；不修改 `Chart`、星历、宫位/相位、盘种、
  应用界面、LAP 或截图
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`；不新增星历、数据文件、依赖或页面
- 承接：[ADR-0167](0167-western-dignity-scores-almuten.md) 的必然尊贵评分与宫神星、
  [ADR-0217](0217-western-solar-proximity.md) 的太阳附近状态、
  [ADR-0222](0222-western-planetary-phases.md) 的行星黄经相位，以及
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) “尊贵评分与宫神星”中
  尚未实现的偶然尊贵
- 决定：实现 Lilly《Christian Astrology》偶然尊贵表中的不依赖其他
  星体成相、交点、恒星、围攻或互容的基础项目：宫位、顺行/逆行、快行/
  慢行、日核/焦伤/光束下/远离太阳、月盈/月亏、优等/劣等行星东出/西入

## 背景

[第三方功能缺口对照](../THIRD-PARTY-GAP.md) 的“尊贵评分与宫神星”条目
已实现必然尊贵（庙/旺/三分/界/十度与陷/弱）的 Lilly 权重评分，但明确
不含偶然尊贵。Lilly《Christian Astrology》（1647）的偶然尊贵表由多类
相互独立的 testimonies 组成，公开资料给出的固定权重包括：

- 宫位：1/10 宫 +5；4/7/11 宫 +4；2/5 宫 +3；9 宫 +2；3 宫 +1；
  6/8 宫 -2；12 宫 -5；
- 顺行 +4、逆行 -5（太阳、月亮无顺逆项）；快于平均日行 +2、慢于
  平均日行 -2（Lilly 平均日行：日/水/金 59′8″、月 13°10′36″、
  火 31′27″、木 4′59″、土 2′1″）；
- 日核 +5、焦伤 -5、光束下 -4、远离太阳光束 +5（阈值 17′/8°30′/17°）；
- 月盈 +2、月亏 -2；
- 优等行星（火、木、土）东出 +2、西入 -2；劣等行星（水、金）西入
  +2、东出 -2；
- 以及本轮不实现的条目：与吉/凶星的部分相（partile）成相、互容、
  南北交点、Regulus/Spica/Algol 固定恒星合相、被火星与土星围攻等。

本轮先实现基础项目，原因是它们只依赖本命盘的黄经、速度、宫位与太阳
距离，不需要星历搜索、恒星位置或额外的成相规则，可以独立测试并作为
后续扩展的稳定接口。结果不称为“完整 Lilly 总分”，避免把尚未实现的
成相、交点、恒星与围攻项误算为 0。

## 决定

1. 新增 `AccidentalDignityKind`，枚举顺序固定为：`House`、
   `DirectMotion`、`RetrogradeMotion`、`SwiftMotion`、`SlowMotion`、
   `Cazimi`、`Combust`、`UnderBeams`、`FreeFromSun`、`MoonWaxing`、
   `MoonWaning`、`SuperiorOriental`、`SuperiorOccidental`、
   `InferiorOriental`、`InferiorOccidental`；
   `accidental_dignity_kind_name` 返回“宫位”“顺行”“逆行”“快行”
   “慢行”“日核”“焦伤”“光束下”“远离太阳”“月盈”“月亏”“优等东出”
   “优等西入”“劣等东出”“劣等西入”，未知枚举为空。
2. 新增 `AccidentalDignityComponent`（`kind`、`weight`）、
   `AccidentalDignity`（`ruler`、`house`、`components`、`total_score`）、
   `AccidentalDignityOptions`（`solar_proximity`，默认 Lilly 阈值）与
   `AccidentalDignitySet`（`options`、`bodies`，顺序日、月、水、金、火、
   木、土）。`components` 只保存已命中项，按上述枚举顺序排列；
   `total_score` 为已命中项权重之和。
3. `accidental_dignities(chart, options)`：
   - 宫位分按其黄经经 `house_of_longitude` 判定；宫位权如上表；
   - 非太阳/月亮行星速度 > 0 为顺行 +4、< 0 为逆行 -5、= 0 为留
     （两者都不计）；不读取 `BodyPosition::retrograde` 标志；
   - 七曜均按速度与 Lilly 平均日行比较：大于为快 +2、小于为慢 -2、
     恰等不计；
   - 太阳不取太阳附近项，其余六曜按 `solar_proximity_at` 与
     `options.solar_proximity`（默认 17′/8°30′/17°）分档计 +5/-5/-4/+5；
   - 月亮按从太阳到月亮的顺行角距 `normalize(moon - sun)` 判定月盈/
     月亏：`(0°,180°)` +2、`(180°,360°)` -2，朔/望附近 1e-12° 内不计；
   - 非太阳/月亮行星按 `planetary_phase_at` 与自身类别计东出/西入分：
     火、木、土为优等，水、金为劣等；合/冲边界不计；
   - 需要七曜位置齐全、黄经与视黄经速度有限，宫头有限且覆盖七曜，
     `options.solar_proximity` 合法；不读取黄纬、角度、地点、地球定向、
     `Chart::aspects`、上升/中天或缓存宫位，不调用星历、不修改
     `Chart`。
4. 明确不包含（不是 0 分伪造）：吉/凶星部分相成相、互容、南北交点
   合相、Regulus/Spica/Algol 合相、被火星与土星围攻、喜乐/宗派/hayz
   的偶然状态（Lilly 表中也不计分）、宫位/日主/时主、解释文本、页面
   或 LAP。

## 验证

- 桩测试：
  - 主盘覆盖 1/4/6/7/9/10/12 宫与日月水金火木土的顺逆、快慢、
    太阳附近与东出西入极性，逐项核对 `kind`、`weight` 与 `total_score`；
  - 第二盘覆盖日核、焦伤、光束下、远离太阳、月亏与东出/西入；另测
    合相、冲相边界、朔/望边界、日月不顺逆、留与恰等于平均速度；
  - 修改黄纬、角度、地球定向、地点、`BodyPosition::retrograde` 标志、
    缓存宫位或外行星不改变结果；自定义太阳附近阈值会改变对应分项并回显选项；
  - 名称表、未知枚举、缺太阳/月亮/卫星、非有限黄经/速度、宫头不
    覆盖、非有限宫头与非法太阳选项等错误路径；
  - 真实 DE440s：用 `solar_proximities`、`planetary_phases` 与独立
    重算的宫位、速度、月盈亏核对每一颗星的分项与总分。
- 三套构建零警告、CTest（18/18、19/19、19/19）与应用 LAP 启动/输入
  面板状态冒烟通过；此前 29 条临时 LAP 脚本在本机重启后已被清理，本轮
  未逐条重跑；应用 CTest 19/19 覆盖交互，且本轮未修改应用界面；本地
  Markdown 链接无缺失，应用界面与截图未改动。

## 后果

- “尊贵评分与宫神星”的偶然尊贵新增基础领域 API；缺口的偶然尊贵项
  只补齐基础分项，成相、互容、交点、恒星、围攻与宫位/日主/时主仍未
  实现；25 域总体计数保持**完整 8、部分 17、缺 0**；
- 既有必然尊贵评分、宫神星、太阳附近状态、行星黄经相位与其他领域
  API 不受影响；
- 固定 Lilly 权重与平均日行表；其他作者的偶然尊贵表若需要应另加显式
  选项或新 API，不混入默认结果；
- 本结果不是完整 Lilly 偶然尊贵总分；后续扩展应追加枚举项与权重，
  并在文档与测试中明确已实现范围。

## 来源与边界

- 权重表与平均日行参考 William Lilly, *Christian Astrology*（1647）
  ready table of planetary fortitudes and debilities 的公开影印本：
  <https://archive.org/details/b30338724>；
- 宫位分数与子集划分另参考公开整理
  [Horary dignity scoring (Zenodo)](https://zenodo.org/records/24090195)
  与 [Moira Dignities Backend Standard](https://raw.githubusercontent.com/wiki/TheDaniel166/moira/DIGNITIES_BACKEND_STANDARD.md)；
- 优等/劣等行星的东出/西入极性参考
  [iHorary: Oriental](https://ihorary.com/glossary/oriental) 与
  [iHorary: Occidental](https://ihorary.com/glossary/occidental)；
- 本仓库按公开权重与自身 `Chart` 数据独立设计类型、边界与验证，不复制
  其代码、数据表、字符串表或软件资源；不包含上述未实现项目、其他作者
  的差异表或 `Chart`/界面/LAP 接入。

## 后续

- 吉/凶星部分相成相与火土夹宫已由
  [ADR-0224](0224-western-accidental-aspects-besieging.md) 追加；
  关闭 `AccidentalDignityOptions::include_aspects` 与
  `include_besiegement` 可恢复本 ADR 实现的 15 项基础结果。互容分值
  与必然/偶然合计由
  [ADR-0225](0225-western-dignity-totals.md) 的 `dignity_totals`
  提供；本 ADR 的 `accidental_dignities` 仍不包含互容、交点、固定
  恒星、光线围攻或宫位/日主/时主。
- 南北交点与 Regulus/Spica/Algol 的合相由
  [ADR-0227](0227-western-ephemeris-accidental-dignities.md) 的星历层
  `accidental_dignities_with_ephemeris` 追加；本 ADR 的
  `accidental_dignities` 仍不产生这些分项，只是枚举值预留。
