# ADR-0164：西洋映点与赤纬领域

- 状态：已接受（2026-12-26）
- 实现状态（2026-12-26）：新增 `ChartPoint`、`AntiscionKind`、
  `AntiscionPosition`、`AntiscionSet`、`AntiscionContactOptions`、
  `AntiscionContact`、`AntiscionContactSet`、`DeclinationPosition`、
  `DeclinationSet`、`DeclinationAspectKind`、`DeclinationAspectOptions`、
  `DeclinationAspect`、`DeclinationAspectSet`、`antiscion_longitude_deg`、
  `contra_antiscion_longitude_deg`、`antiscion_positions`、
  `antiscion_contacts`、`declination_deg`、`declination_positions`、
  `declination_aspects`、`chart_point_name`、`antiscion_kind_name` 与
  `declination_aspect_kind_name`；不修改 `Chart`、相位、应用界面、LAP 或
  截图
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`；不引入星历、依赖、数据文件、盘种结构或 UI 选择器
- 承接：[ADR-0016](0016-western-astrology-and-chart-menu.md)、
  [ADR-0160](0160-western-chart-midpoints.md)（十曜、上升、中天的 12 个
  锚点）与 [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 的“映点、赤纬”
  条目
- 决定：先交付映点/对映点位置、直接接触、赤纬位置与平行/反平行；
  不把接纳、特殊度、宫神星或其他古典判断混入本轮

> 后续扩展：[ADR-0190](0190-western-special-degrees.md) 复用本 ADR 的
> 十二锚点 `ChartPoint` 增加特殊度位置；本 ADR 的映点/赤纬语义不变。

## 背景

缺口对照把“映点、赤纬”列为古典参数中尚未实现的项目。公开传统中，
映点（antiscion）是黄道度数关于 0° Cancer 与 0° Capricorn 至点轴的
镜像；对映点（contra-antiscion）是映点相距 180° 的对点。其黄经公式为：

- 映点：`(180° − λ) mod 360°`；
- 对映点：`(360° − λ) mod 360°`。

映点不是赤纬平行：只有落在黄道上的点才必然同时具有相同赤纬，带黄纬的
行星可以落在映点上而赤纬不同；赤纬平行是从天赤道量起的另一关系。公开
传统资料也提醒不要把这两者混同。

赤纬（declination）由黄经 λ、黄纬 β 与真黄赤交角 ε 按球面天文转换求得：
`sin δ = sin β cos ε + cos β sin ε sin λ`。传统占星以同赤纬为平行
（parallel）、以相反赤纬为反平行（contraparallel）；常见的容许度说明为
约 1°12′，但不同作者与软件并不统一。映点的直接接触可按史例以很紧的
容许度判断，并没有普遍固定的统一数值。

既有 `MidpointAnchor` 已经定义十曜、上升、中天共 12 个锚点；本 ADR
复用这一锚点集合，以便与独立中点表、宫头表和后续古典参数保持一致的
点集与顺序。

## 决定

1. 新增 `ChartPoint` 作为 `MidpointAnchor` 的公开别名（仍是同一枚枚举），
   并新增 `chart_point_name` 作为对应的通用名称函数；顺序保持十曜（日、
   月、水、金、火、木、土、天王、海王、冥王）、上升、中天。
2. 新增 `antiscion_longitude_deg` 与 `contra_antiscion_longitude_deg`，
   接受有限黄经并归一到 `[0, 360)`；非有限输入返回错误。纯函数不依赖
   盘、宫头或星历。
3. `antiscion_positions` 为 12 个锚点给出源黄经/星座、映点与对映点的
   归一化黄经/星座/落宫。需要十曜与上升/中天黄经有限、十二宫头有限且
   宫头覆盖全部反射点；不调用星历、不修改 `Chart`。宫头不完整时返回
   错误，不静默用整宫制代替。
4. `antiscion_contacts` 只判断“第二锚点接近第一锚点的映点或对映点”的
   直接接触（合到反射点），不判断反射点的六合/刑/拱/冲，也不检查十二
   宫宫头。`first`/`second` 按枚举顺序排列，排除同一锚点；因为映点映射
   是对合，反向检查等价。`AntiscionContactOptions::orb_deg` 默认 1°，
   这是本项目的入口默认值，不是传统固定的统一容许度；非负有限值才合法。
   结果按锚点对顺序及映点、对映点类别排序。
5. `declination_deg` 按上面的球面公式由黄经、黄纬与真黄赤交角求赤纬；
   黄纬须在 `[-90, 90]`，真黄赤交角须在 `(0, 90)` 且有限。
   `declination_positions` 为 12 个锚点求赤纬；十曜使用各自黄纬，上升与
   中天按黄纬 0° 计算；不要求宫头、GAST 或地点。
6. `declination_aspects` 在每对锚点（first < second）之间判断平行/反平行。
   两者赤纬同号（含任一为 0）时比较 `|d1 − d2|` 并只在容许度内记平行；
   只有严格异号时才比较 `|d1 + d2|` 并记反平行；每对最多返回一条结果。
   `DeclinationAspectOptions::orb_deg` 默认 1.2°（1°12′），可由调用方覆盖；
   非负有限值才合法。结果中的 `orb_deg` 是相对精确平行/反平行的偏差。
7. 校验：缺十曜、任一所需黄经非有限、缺或非有限上升/中天、黄纬非有限、
   真黄赤交角非法、映点位置所需宫头非有限或不覆盖、非法选项时返回错误。
   不静默选择容许度、宫制或另一套含义。
8. 本 ADR 不实现：对映点的非直接相位、十二宫宫头的映点、接纳、宫神星、
   尊贵评分、特殊度、夹宫、光线围攻/传递、定位星链、恒星赤纬、行星
   平行于恒星、赤纬速度/赤纬回归；也不把映点与赤纬平行互相换算。
9. 测试：
   - 桩盘核对 12 个锚点名称、映点/对映点纯公式与对合关系、非有限输入，
     以及映点位置、源/反射星座与按等宫宫头判定的落宫；
   - 桩盘核对直接接触的精确命中、容许度边界、映点/对映点类别、按锚点
     对的顺序，并验证接触不需要宫头；
   - 桩盘核对赤纬转换的公开算例、非有限与越界输入、赤纬位置与上升/中天
     黄纬 0° 规则；
   - 桩盘核对平行/反平行的同号/异号判定、1°12′ 默认容许度、精确例与
     零赤纬的平行约定；
   - 错误路径覆盖缺星曜、非有限黄经/黄纬/上升/中天/宫头、非法黄赤交角、
     非法容许度，以及映点位置宫头不覆盖；
   - 真实 DE440s 核对 12 锚点映点/对映点位置与宫位、直接接触的结构、
     赤纬位置，以及平行/反平行的类别与容许度约束。
10. 不改应用界面；截图不变。三套构建零警告、CTest（18/18、19/19、19/19）
    与全部 29 条 LAP 通过；Markdown 链接与 `git diff --check` 通过。

## 后果

- 领域层可以独立求映点、对映点及其直接接触，并求十曜与上升/中天的
  赤纬、平行和反平行；结果仍不写入 `Chart`，不进入现有相位表或应用
  盘面。
- 映点与赤纬仍保持为两套不同概念：映点按黄经镜像，赤纬按天赤道量度；
  后续若实现接纳、特殊度、宫神星或其他判断，应另行设计，不能把本 ADR
  的布尔/数值结果当成完整古典评分。
- 缺口表中的“古典尊贵/宫神星/古典参数”仍为“部分”：尊贵、映点与
  赤纬已有领域 API，但评分、宫神星、接纳、特殊度、夹宫、光线传递等
  尚未实现；本轮不改变 25 域的总体计数。

## 来源与边界

- 映点与对映点的历史定义、至点轴镜像公式及其与赤纬平行的区别，参考
  Deborah Houlding《The Classical Basis of Antiscia and Contra-antiscia》
  （Skyscript，2005）：
  <https://www.skyscript.co.uk/antiscia.html>。本仓库只按公开的几何与
  历史说明自行实现，不复制该文或任何软件的代码、数据表、字符串表或
  资源。
- 赤纬平行/反平行的概念与约 1°12′ 的常见容许度说明，参考公开条目
  [Astrological aspect](https://en.wikipedia.org/wiki/Astrological_aspect)；
  黄道坐标到赤道赤纬的标准转换采用 Meeus《Astronomical Algorithms》
  中的坐标转换公式。1.0°/1.2° 两项入口默认值已在选项中显式给出并可
  覆盖，不声称它们是各传统作者共同采用的唯一数值。
- 十曜、上升、中天的锚点集合与名称沿用 [ADR-0160](0160-western-chart-midpoints.md)；
  不新增星历、依赖或第三方数据。
