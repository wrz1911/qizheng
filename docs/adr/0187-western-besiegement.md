# ADR-0187：西洋夹宫/身体围攻（Besiegement）

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：新增 `BesiegementOptions`、`Besiegement` 与
  `besiegements`；只使用七古典行星黄经，火星、土星为凶星，目标为其余
  五颗；默认容差 12°；不修改 `Chart`、既有相位表、盘种、应用界面、
  LAP 或截图
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`、[ADR-0163](0163-western-essential-dignities.md)、
  [ADR-0185](0185-western-translation-collection-of-light.md)；不引入
  星历、依赖、数据文件、盘种结构或 UI 选择器
- 承接：[ADR-0163](0163-western-essential-dignities.md)（七古典行星与
  庙主）、[ADR-0185](0185-western-translation-collection-of-light.md)
  （七曜之间的传统关系）与
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 18 域
  “古典尊贵/宫神星/古典参数”
- 决定：先实现“被火星与土星从黄经两侧夹住”的身体围攻；只读七古典
  黄经，不实现光线围攻、吉星解救、同星座限制或 Bonatus 口径

> 后续扩展：[ADR-0191](0191-western-ray-besiegement.md) 增加 Sahl 口径的
> 光线围攻（分离/入相 + 合/刑/冲）；本 ADR 的身体夹宫语义不变。

## 背景

传统占星对“夹宫/围攻”（besiegement）有几种不同表述：

- Lilly 的定义是一颗行星位于两颗凶星（火星与土星）的身体之间；公开
  词条给出的示例为火星 10° 白羊、金星 13° 白羊、土星 15° 白羊；
- Bonatus 描述为行星从一颗凶星分离、并向另一颗凶星入相；
- 公开词条也指出，通常认为围攻可以发生在身体之间，也可以发生在相位/
  光线之间（by aspect）；
- 对于是否要求三者同星座、是否要求两颗凶星为目标最近邻、是否因吉星
  解救而解除、是否把两颗吉星夹持也算作“围攻”，各家并无统一做法。

本库已有七古典行星黄经与统一容许度，但围攻不需要视黄经速度、相位表、
宫位或地球定向；目标是否被两颗凶星夹住可以由纯黄经几何判断。本 ADR
只实现最核心的“身体包围”（body besiegement），并把未实现的分支
写成显式边界，避免把多种传统混成一个无法解释的默认值。

## 决定

1. 新增 `BesiegementOptions`（`double orb_deg = 12.0`）、
   `Besiegement`（`target`、`behind`、`ahead`、`behind_gap_deg`、
   `ahead_gap_deg`）与 `besiegements(chart, options)`。
2. 参与星曜只限七古典行星；火星与土星是两颗凶星，目标只取其余五颗
   （太阳、月亮、水星、金星、木星）。外行星、交点与虚点不参与黄经
   相邻判断。
3. 黄经按白羊 0° 起递增方向排列。`behind` 是位于目标向后（沿黄经
   倒退一侧）的凶星，`ahead` 是位于目标向前（沿黄经前进一侧）的凶星。目标
   满足以下两种之一时列为夹宫：
   - 火星在 `behind`、土星在 `ahead`，且两段间距都不超过
     `options.orb_deg`；
   - 土星在 `behind`、火星在 `ahead`，且两段间距都不超过
     `options.orb_deg`。
   两段间距都必须严格大于 0；目标与某颗凶星恰同经（间距为 0）时不
   报告为夹于二者之间。两段间距分别是 `(target − behind) mod 360` 与
   `(ahead − target) mod 360`。
4. 不要求三者同星座；不要求凶星是目标的最近邻居，其他行星可以位于
   目标与凶星之间；不检查吉星解救、相位/光线围攻、Bonatus 的分离—
   入相定义、偶然尊贵或其他条件。木星/金星夹持（benefic besiegement）
   不实现。
5. 只读取 `Chart::bodies` 中七古典行星的归一化黄经；不读取
   `Chart::aspects`、速度、宫头、角度、地点或地球定向，不调用星历，
   不修改 `Chart`。
6. 每个目标最多一条结果；多个目标可以同时满足。结果按 `target` 的
   `Body` 枚举序排列。七古典黄经非有限、缺少七古典之一，或
   `orb_deg` 非有限、为负、不小于 180° 时返回错误；错误带
   `besiegements` 上下文。
7. 不实现：光线/相位围攻、吉星解救、同星座限制、最近邻限制、
   Bonatus 定义、吉星夹持、外行星/交点/虚点参与、解释文本、盘面或
   LAP。

## 边界

12° 是项目入口默认值，不是所有传统统一的固定值；公开词条没有给出
统一容差，调用方可以逐项覆盖。由于要求两侧间距都小于 180°，该范围下
“两侧”与 `behind`/`ahead` 方向唯一；`orb_deg = 180` 或更大被拒绝。
本函数只判断身体夹持，不判断是否同时存在相位解救/加重，也不把
“分离—入相”或光线包围算进来。

## 验证

1. 桩盘：火星 10°、金星 13°、土星 15°（其余七曜远置）返回金星为
   target、Mars 为 behind（3°）、Saturn 为 ahead（2°）；交换凶星位置
   返回 behind 为 Saturn、ahead 为 Mars。
2. 桩盘核对跨 0°（金星 1°、火星 359°、土星 3°）、跨星座（火星 27°、
   金星 29°、土星 31°）；容差边界（土星 26°）默认 12° 不检出、放宽至
   13° 检出；多目标（月亮 6°、金星 5° 位于火星 0° 与土星 10° 之间）
   按 target 枚举序返回两条；目标与火星同经时不列为夹宫。
3. 速度、外行星黄经、角度、宫头设为 NaN 后结果不变；七古典黄经非有限、
   缺七曜之一、负/非有限/不小于 180° 的容差均返回错误。
4. 真实 DE440s：按相同定义由本命七曜黄经独立枚举，比较数量、target、
   behind/ahead 与间距。
5. 三套构建零警告、CTest（18/18、19/19、19/19）与全部 29 条 LAP 通过；
   Markdown 链接与 `git diff --check` 通过。

## 来源

- 夹宫（besieged）的 Lilly 定义、示例与“可借身体或相位”的说明参考
  [Skyscript Glossary: Besieged](https://www.skyscript.co.uk/glossary/besiegement-1/)；
- 不同作者对同星座、吉星解救与夹持对象的差异，以及将火星与土星作为
  两颗凶星的说明，另参考
  [Moira Lexicon: Besiegement](https://moira-astro.com/lexicon/besiegement)
  与 [Malefic planet](https://en.wikipedia.org/wiki/Malefic_planet)；
- 本仓库只按上述公开描述自行实现黄经判断与容差选项，不复制其代码、
  数据表、字符串表或资源；12° 是项目入口约定而非传统常数。

## 后续
- 与身体夹宫同几何的吉星（金星、木星）围合由
  [ADR-0230](0230-western-benefic-besiegement.md) 的
  `benefic_besiegements` 提供；本 ADR 的 `besiegements` 与火土默认
  行为不变。
- 本函数已由 [ADR-0224](0224-western-accidental-aspects-besieging.md)
  的偶然尊贵 `Besieged` 分项复用（阈值由
  `AccidentalDignityOptions::besiegement_orb_deg` 传入）；本 ADR 的
  规则、结果结构与入口默认值不变。
- 星座层面的 al-Biruni 围合（同星座居中与前后相邻星座、火土或
  金木夹持星对）由
  [ADR-0233](0233-western-al-biruni-besiegement.md) 的
  `al_biruni_besiegements` 提供；本 ADR 的 `besiegements` 与火土
  12° 几何不变。
- 未被第三星光线干预的身体围困（围攻虐待）由
  [ADR-0237](0237-western-unmitigated-besiegements.md) 的
  `unmitigated_besiegements` 提供；本 ADR 的 `besiegements` 不变。
