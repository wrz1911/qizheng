# ADR-0159：七赫尔墨斯点（Arabic lots）领域

- 状态：已接受（2026-12-26）
- 实现状态（2026-12-26）：新增 `LotKind`、`LotPosition`、`LotSet`、
  `hermetic_lots` 与 `lot_name` 领域 API；福点、精神点、爱欲点、必然点、
  勇气点、胜利点、复仇点按公开的昼夜公式计算；不修改 `Chart`、相位、
  应用界面、LAP 或截图
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`；不改星历、依赖、数据、盘种结构或 UI 选择器
- 承接：[ADR-0016](0016-western-astrology-and-chart-menu.md)、既有
  `part_of_fortune` 与
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 的“阿拉伯点/lots”条目
- 决定：只实现公开定义的七个赫尔墨斯点及其公式；不导入任何软件的
  阿拉伯点表，不追求 177 项完整清单，不新增数据文件或星历调用

## 背景

现有西洋领域只有 `part_of_fortune` 一个福点。缺口对照把阿拉伯点列为
部分实现，并建议先交付福点/精神点等基础。传统七赫尔墨斯点（七核心
lots）使用上升点、日月与五颗古典行星，按昼夜选择两项相减的顺序；这
正好可以由既有 `Chart` 的本命星曜、上升点与太阳几何高度完成，无需
新的星历或外部数据。

## 决定

1. 新增 `LotKind`，顺序固定为：
   `Fortune`、`Spirit`、`Eros`、`Necessity`、`Courage`、`Victory`、
   `Nemesis`。`lot_name` 返回“福点”“精神点”“爱欲点”“必然点”
   “勇气点”“胜利点”“复仇点”，未知枚举值为空。
2. 新增 `LotPosition`（点类型、黄经、星座/度数、宫位）与 `LotSet`
   （`day_chart` 与七个点的固定顺序数组）。点没有独立速度或逆行标志。
3. 昼夜由太阳的几何高度判定，与现有 `part_of_fortune` 完全共用同一
   计算：真黄赤交角、GAST、地点经纬度与太阳视黄经/黄纬换算太阳高度，
   高度 `> 0°` 为昼生，否则夜生。`part_of_fortune` 的既有输入校验与
   公式不变，只将太阳高度计算抽成内部共用函数。
4. 令 `Asc` 为上升、`Sun`/`Moon`/`Mercury`/`Venus`/`Mars`/`Jupiter`/
   `Saturn` 为对应星曜黄经；每个点均先按 `Asc + day_add − day_subtract`
   的公式求得，夜生改为 `Asc + day_subtract − day_add`：
   - 福点：昼 `Moon − Sun`，夜 `Sun − Moon`（与 `part_of_fortune` 一致）；
   - 精神点：昼 `Sun − Moon`，夜 `Moon − Sun`；
   - 爱欲点：昼 `Venus − Spirit`，夜 `Spirit − Venus`；
   - 必然点：昼 `Fortune − Mercury`，夜 `Mercury − Fortune`；
   - 勇气点：昼 `Fortune − Mars`，夜 `Mars − Fortune`；
   - 胜利点：昼 `Jupiter − Spirit`，夜 `Spirit − Jupiter`；
   - 复仇点：昼 `Fortune − Saturn`，夜 `Saturn − Fortune`。
   所有结果归一到 `[0, 360)`；后五个点使用同一盘的福点或精神点黄经。
5. 函数要求 `Chart` 中能找到日、月、水、金、火、木、土七个古典星曜，
   且它们的黄经与太阳黄纬有限；同时要求真黄赤交角在 `(0, 90)`、GAST
   与地点合法、上升点有限、十二宫头有限并覆盖全部七点。任意条件不满足
   时返回明确错误，不静默跳过某个点或换用其他宫头。
6. 不修改 `Chart`/`BodyPosition`、不新增 `Aspect` 参与者、不将七点放入
   现有相位/宫位表、盘种视图或 LAP；不改变 `part_of_fortune`、应用中
   福点显示或截图。应用与 UI 接入留到后续。
7. 本轮不提供任意公式的自定义点、其他传统变体或 177 项阿拉伯点全表；
   也不实现独立中点表/中点相位（后续里程碑）。

## 兼容性

- 只在 `qizheng::western` 增加新的枚举、结构与两个函数；不改变既有
  `Chart` 布局、`part_of_fortune` 签名或默认行为。
- 把太阳高度计算抽成内部函数后，`part_of_fortune` 仍保留原来的输入
  校验、错误文本和日/夜结果；领域测试继续核对日生福点 190°、夜生 10°。
- 七点结果使用调用方 `Chart` 的宫头；无新星历、依赖、数据文件或
  许可证变化，也不修改现有 LAP 或界面。

## 验证

- 桩盘以 `Asc=100°`、日 0°、月 90°、水 10°、金 20°、火 30°、木 40°、
  土 50° 及等宫宫头，核对昼生与夜生两组七点黄经、固定顺序、星座/度数
  与落宫，并核对 `lot_name` 及未知枚举空值。
- 同一盘的福点与 `part_of_fortune` 在昼夜两种情况下均一致；覆盖缺少
  古典星曜、非有限星曜黄经、非有限太阳黄纬、非法黄赤交角、非法地点、
  非有限上升点、非有限宫头与宫头不覆盖错误。
- 真实 DE440s 本命盘上核对 `hermetic_lots` 可计算、顺序正确、福点与
  `part_of_fortune` 一致，七个点的星座/度数与落宫字段和盘一致；三套
  构建零警告、CTest（18/18、19/19、19/19）与 29 条 LAP 全部通过。
- 不改应用界面；截图不变；Markdown 链接与 `git diff --check` 通过。

## 来源与边界

- 七赫尔墨斯点的传统归属与公式表参考 Paulus Alexandrinus
  《Introductory Matters》及公开条目
  [Arabic parts](https://en.wikipedia.org/wiki/Arabic_parts)；本仓库只
  采用福点/精神点与五颗古典行星的传统昼夜公式，不复制任何软件的
  阿拉伯点表、字符串表或数据；
- 昼夜判定与既有福点使用同一太阳几何高度实现，参考
  [ADR-0064](0064-western-part-of-fortune.md)；
- 不新增外部数据、星历或依赖；公式均以类型化 C++ 实现并可由桩盘验证。

## 后续

- 可另行实现更多阿拉伯点、独立中点表/中点相位、相位与盘面接入；
- 本轮不修改现有 `Chart`、相位、宫位表、现有盘种、UI 或 LAP；
- 阿拉伯点全表与不同传统的差异留待有明确公开来源时再设计。
