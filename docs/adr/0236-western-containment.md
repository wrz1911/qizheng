# ADR-0236：西洋遏制（Containment）

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：新增 `Containment` 与 `containments`；位于
  `qizheng::western` 核心库；不修改 `besiegements`、
  `benefic_besiegements`、`ray_besiegements`、`al_biruni_besiegements`、
  `al_biruni_ray_besiegements`、`enclosure_interventions`、`Chart`、星历、
  盘种、应用界面或 LAP
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`、相关 ADR 的后续说明；不新增星历、数据文件、依赖或页面
- 承接：[ADR-0187](0187-western-besiegement.md) 的身体夹宫、
  [ADR-0191](0191-western-ray-besiegement.md) 的 Sahl 光线围攻、
  [ADR-0230](0230-western-benefic-besiegement.md) 的吉星围合、
  [ADR-0233](0233-western-al-biruni-besiegement.md) 的 al-Biruni 身体
  围困、[ADR-0234](0234-western-al-biruni-ray-besiegement.md) 的
  al-Biruni 光线围困、[ADR-0235](0235-western-enclosure-interventions.md)
  的围困干预
- 决定：按 Porphyry/Antiochus 传统与 Demetra George 的转述，实现整宫
  （星座）层面的遏制：单颗包围星向目标所在星座两侧的相邻星座各发一条
  主要相位光线（六合/刑/拱/冲）；不评分、不检查第三星干预

## 背景

本项目已实现五种围攻判定与围困干预，但仍缺狭义哲学传统所说的
“遏制”（containment，perischesis）：它与围攻（enclosure）相关，却由
**单颗**行星向目标两侧发出两条光线构成。

Demetra George《Ancient Astrology in Theory and Practice》第 49 章的
中文介绍与 Porphyry 的例子给出：月亮在处女座，火星在白羊座，火星向
月亮右侧的狮子座发出三分相光线、向月亮左侧的天秤座发出对冲相光线，
月亮因此被破坏性的光线包围。该文并指出每个行星会发出 7 条光线，且
遏制通过星座相位（整宫相位）实现：例如白羊的火星与处女座的月亮不
直接成相位，但火星的光线仍可通过与它成相位的狮子、天秤两星座遏制
月亮。

因此本实现只按整宫（星座）判断，不使用逐度容许度；包围星的光线取
六合（±2 星座）、刑（±3）、拱（±4）与冲（6）共 7 条，不含合相；
目标星座前后相邻的两个星座都落在这些落点上时，构成遏制。这与
[ADR-0235](0235-western-enclosure-interventions.md) 的逐度干预光线
（第三颗星进入目标两侧 ±7°）不同，两者可以互补使用。

## 决定

1. 新增 `Containment`：
   - `target`：被包围的古典行星；
   - `encloser`：发出两条包围光线的古典行星；
   - `target_sign`：目标所在星座；
   - `behind_sign`/`ahead_sign`：目标星座的前一个/后一个星座；
   - `behind_aspect`/`ahead_aspect`：包围星照向这两个星座的相位
     （`Sextile`/`Square`/`Trine`/`Opposition`，不含合相）。
2. 新增 `containments(chart)`：
   - 目标与包围星都是七古典行星，排除自身；外行星、交点与虚点不参与；
   - 整宫光线落点为包围星所在星座加 `±2`、`±3`、`±4` 与 `6` 个星座
     （六合、刑、拱、冲），不含合相（同星座）与梅花/半六合；
   - 目标星座为 `T` 时，若 `(T − 1) mod 12` 与 `(T + 1) mod 12`
     两个星座都在包围星的整宫光线落点上，则报告一条 `Containment`；
   - 不使用 `AspectOrbs`、度数容许度、速度、入相/出相或 `Chart::aspects`；
     不检查第三星是否介入（另见 `enclosure_interventions`），不判定
     其他围攻口径，不评分、不并入偶然尊贵；
   - 只读取 `Chart::bodies` 中七古典行星的归一化黄经；不读取速度、
     宫头、角度、地点或地球定向，不调用星历、不修改 `Chart`；结果按
     `target` 再按 `encloser` 的 `Body` 枚举序排列；
   - 七古典黄经非有限或缺少七古典之一时返回错误。
3. 不评分，不并入 `accidental_dignities` 或 `dignity_totals`；不修改
   既有围攻与干预 API。

## 验证

- 桩测试覆盖：
  - Porphyry 例子：Moon 160°（处女 10°）与 Mars 10°（白羊 10°）时，
    目标 `Moon`、包围星 `Mars`、`target_sign=Virgo`、
    `behind_sign=Leo`（拱）、`ahead_sign=Libra`（冲）一条；
  - 反例：Mars 改金牛（一侧偏移 5 个星座，无相位）、Mars 与 Moon 同
    星座（合相不算光线）、Moon 改天秤（一侧偏移 5 个星座）均不报告
    `(Moon, Mars)`；
  - 结果按 `target` 再按 `encloser` 的 `Body` 枚举序排列、无自对；
    速度、其他星体黄纬、外行星黄经、角度与宫头设为 NaN 后结果不变；
    非有限黄经与缺古典行星返回错误；
- 真实 DE440s 对真实本命盘以七古典黄经独立重算整宫遏制，逐字段比较
  `target`/`encloser`/三个星座/两个相位；
- 三套构建零警告、CTest（18/18、19/19、19/19）与应用 LAP 启动/输入
  面板状态冒烟通过；此前 29 条临时 LAP 脚本在本机重启后已被清理，本轮
  未逐条重跑；应用 CTest 19/19 覆盖交互，且本轮未修改应用界面；本地
  Markdown 链接无缺失，应用界面与截图未改动。

## 来源

- Porphyry/Antiochus 的 containment（perischesis）描述与月亮处女、
  火星白羊的例子参考
  [古典占星技法｜光线围攻（含学习资料推荐）](https://sectastrology.com/enclosure/)
  对 Demetra George《Ancient Astrology in Theory and Practice》第 49 章
  的介绍；“每个行星发出 7 条光线”与“通过星座相位实现遏制”见同文；
- Hellenistic Astrology 的
  [Porphyry/Antiochus 摘录](https://www.hellenisticastrology.com/translations/porphyry-antiochus-excerpts.pdf)
  中“On containment”的公开引文；
- 既有围攻与干预的边界沿用
  [ADR-0187](0187-western-besiegement.md)、
  [ADR-0191](0191-western-ray-besiegement.md)、
  [ADR-0230](0230-western-benefic-besiegement.md)、
  [ADR-0233](0233-western-al-biruni-besiegement.md)、
  [ADR-0234](0234-western-al-biruni-ray-besiegement.md) 与
  [ADR-0235](0235-western-enclosure-interventions.md)；
- 本仓库按上述公开描述与自身 `Chart` 黄经数据独立实现整宫星座判断与
  验证，不复制其代码、数据表、字符串表或资源；不包含逐度容许度版本、
  合相光线、第三星干预判定、其他围攻口径、`Chart`/界面/LAP 接入或
  其他作者的差异表。
