# ADR-0234：西洋 al-Biruni 光线围困（Al-Biruni Ray Besiegement）

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：新增 `AlBiruniRayBesiegementOptions`、
  `AlBiruniRayBesiegement` 与 `al_biruni_ray_besiegements`；位于
  `qizheng::western` 核心库；不修改 `al_biruni_besiegements`、
  `ray_besiegements`、`besiegements`、`benefic_besiegements`、`Chart`、
  星历、盘种、应用界面或 LAP
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`、相关 ADR 的后续说明；不新增星历、数据文件、依赖或页面
- 承接：[ADR-0191](0191-western-ray-besiegement.md) 的 Sahl 光线围攻、
  [ADR-0233](0233-western-al-biruni-besiegement.md) 的 al-Biruni 身体围困
- 决定：按 al-Biruni《占星学入门》§500 的公开转述，实现“目标前方一颗
  夹持星以六合或刑成相、后方另一颗夹持星以同一相位成相”的光线围困；
  前后以有向黄经差与容许度判定，不检查入相/出相、不评分

## 背景

[ADR-0233](0233-western-al-biruni-besiegement.md) 已实现 al-Biruni 的
星座层面身体围困（同星座居中与前后相邻星座），但同一公开转述还给出
“besieged by the rays”的光线形态：目标行星前方有一颗星以六合或刑成相，
后方另有一颗星以同一相位成相。公开的 Skyscript 论坛转述 al-Biruni §500
为 “when in front of it is another in sextile or quartile and another is
behind it in like aspect”；Moira Lexicon 的转述与之相合。

项目已有的 `ray_besiegements`（[ADR-0191](0191-western-ray-besiegement.md)）
是 Sahl 的分离—入相口径，使用合/刑/冲与视黄经速度；al-Biruni 的光线
围困则只看当前前后位置与同一相位（六合或刑），两者不同，不能互相替代。
因此新增独立 API，沿用 `AlBiruniBesiegementPair` 的夹持星对选择。

## 决定

1. 新增 `AlBiruniRayBesiegementOptions`：
   - `pair` 复用 `AlBiruniBesiegementPair`，默认 `Malefics`（火星、
     土星），可选 `Benefics`（金星、木星）；
   - `sextile_deg` 默认 6°，须有限、非负且小于 60°；
   - `square_deg` 默认 7°，须有限、非负且小于 90°；
   - 默认值与项目 `AspectOrbs` 的同名默认值一致，不是传统统一常数。
2. 新增 `AlBiruniRayBesiegement`：
   - `target`：被围困的古典行星（夹持星之外的五颗）；
   - `ahead`/`behind`：目标黄经前方/后方的夹持星；
   - `aspect`：`AspectKind::Sextile` 或 `AspectKind::Square`；
   - `ahead_gap_deg` 为 `(ahead − target) mod 360`，
     `behind_gap_deg` 为 `(target − behind) mod 360`；
   - `ahead_orb_deg`/`behind_orb_deg` 为对应有向差与精确角的绝对差。
3. 新增
   `al_biruni_ray_besiegements(chart, options)`：
   - 对六合（60°）分别要求前方与后方各有一颗夹持星，有向差与精确角
     的绝对差都不超过 `sextile_deg`；对刑（90°）同理使用
     `square_deg`；两颗夹持星可互换 ahead/behind；
   - 同一相位须前后各有一颗夹持星；两颗都在同一侧、或一颗成六合另一颗
     成刑时不报告；
   - 若六合与刑同时满足，取两侧误差之和较小者，相同时按六合；每个目标
     最多一条结果，按 `target` 的 `Body` 枚举序排列；
   - 不要求同星座或最近邻；不检查入相/出相（不读取速度）、身体围困
     （由 `al_biruni_besiegements` 提供）、Sahl 分离—入相（由
     `ray_besiegements` 提供）、合/冲相位、救应/解除、接纳、偶然尊贵，
     不评分、不并入偶然尊贵；
   - 只读取 `Chart::bodies` 中七古典行星的归一化黄经；不读取
     `Chart::aspects`、速度、宫头、角度、地点或地球定向，不调用星历、
     不修改 `Chart`；外行星、交点与虚点不参与；
   - 七古典黄经非有限、缺少七古典之一、`pair` 非已定义枚举值，或
     `sextile_deg >= 60`、`square_deg >= 90`、容许度非有限/为负时返回
     错误。
4. 不修改既有 `al_biruni_besiegements`、`besiegements`、
   `benefic_besiegements` 与 `ray_besiegements`，不评分、不并入
   `accidental_dignities` 或 `dignity_totals`。

## 验证

- 桩测试覆盖：六合围困（前后 60°）、六合前后互换、刑围困（前后 90°）、
  容许度边界（前方 53° 误差 7° 默认 6° 不命中、放宽 7° 命中）、
  夹持星同侧不报告、一颗六合一顆刑不报告、吉星对、六合与刑同时满足
  时取误差和较小的六合、速度/黄纬/角度/宫头/外行星非有限隔离；
  非有限黄经、缺七古典、非法 `pair`、`sextile_deg=60`、`square_deg=90`、
  负/非有限容许度错误；
- 真实 DE440s 对真实本命盘以七古典黄经独立重算凶星与吉星两对的光线
  围困，逐字段比较 `target`/`ahead`/`behind`/`aspect`/两侧 gap 与 orb；
- 三套构建零警告、CTest（18/18、19/19、19/19）与应用 LAP 启动/输入
  面板状态冒烟通过；此前 29 条临时 LAP 脚本在本机重启后已被清理，本轮
  未逐条重跑；应用 CTest 19/19 覆盖交互，且本轮未修改应用界面；本地
  Markdown 链接无缺失，应用界面与截图未改动。

## 来源

- al-Biruni《占星学入门》§500 的“besieged by the rays when in front of
  it is another in sextile or quartile and another is behind it in like
  aspect”公开转述参考
  [Skyscript Astrology Forum](https://skyscript.co.uk/forums/viewtopic.php?t=156)
  与 [Moira Lexicon: Besiegement](https://moira-astro.com/lexicon/besiegement)；
  原书为 al-Biruni, *The Book of Instruction in the Elements of the Art
  of Astrology*（trans. R. Ramsay Wright, Luzac, 1934）, §500；
- 现有 Sahl 光线围攻与 al-Biruni 身体围困的边界沿用
  [ADR-0191](0191-western-ray-besiegement.md) 与
  [ADR-0233](0233-western-al-biruni-besiegement.md)；
- 本仓库按公开描述与自身 `Chart` 黄经数据独立实现几何与验证，不复制
  其代码、数据表、字符串表或资源；不包含合/冲相位、入相/出相、Porphyry
  两侧 7° 距离、救应/解除、其他历史分支、`Chart`/界面/LAP 接入或其他
  作者的差异表。


## 后续

- 围困的干预/解救光线判定由
  [ADR-0235](0235-western-enclosure-interventions.md) 的
  `enclosure_interventions` 提供；本 ADR 的光线围困规则不变。
