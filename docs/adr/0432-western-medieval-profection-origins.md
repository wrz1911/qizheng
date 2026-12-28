# ADR-0432：西洋中世纪连续度数小限的其他起点体系

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`include/qizheng/western.hpp` 新增
  `MedievalProfectionOrigin` 与 `medieval_profection_origin_name`；
  `MedievalProfectionOptions` 末尾追加 `origin`（默认 `Ascendant`），
  `MedievalProfectionResult` 末尾追加 `origin` 回显；`src/western.cpp`
  的 `medieval_profection_at` 由上升、中天、福点、精神点、太阳或月亮
  推导起点；`tests/western_test.cpp` 与 `tests/chart_jpl_test.cpp` 增加
  桩盘/真实 DE440s 验证；默认上升起点与 `origin_longitude_deg` 显式
  起点结果不变；不修改 `Chart`、星历、盘种、界面或 LAP
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`；不新增星历、数据文件、依赖或页面
- 承接：[ADR-0198](0198-western-medieval-profections.md) 的连续度数
  小限、[ADR-0159](0159-western-hermetic-lots.md) 的七赫尔墨斯点，以及
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 16 域“其他起点体系
  未实现”

## 背景

`medieval_profection_at` 默认以本命上升点为起点，允许调用方给任意
`origin_longitude_deg`；但没有以传统意义点（中天、福点、精神点、太阳、
月亮）命名的起点入口。缺口第 16 域仍记“其他起点体系未实现”。本轮以
枚举提供六种命名起点，既保留显式黄经入口，也把福点/精神点与
`hermetic_lots` 的既有口径统一起来。

## 决定

1. 新增枚举：
   `MedievalProfectionOrigin { Ascendant, Midheaven, Fortune, Spirit,
   Sun, Moon }`，名称函数返回“上升点”“中天”“福点”“精神点”“太阳”
   “月亮”，未知枚举值为空。
2. `MedievalProfectionOptions` 末尾追加
   `MedievalProfectionOrigin origin = Ascendant`：
   - 未给 `origin_longitude_deg` 时按 `origin` 取起点黄经；
   - 给出 `origin_longitude_deg` 时保持既有显式起点行为，但 `origin`
     必须仍为默认 `Ascendant`，否则返回“origin conflicts with explicit
     longitude”错误。
3. 起点推导：
   - `Ascendant`：`chart.angles.ascendant_deg` 须有限（既有错误）；
   - `Midheaven`：`chart.angles.midheaven_deg` 须有限；
   - `Fortune`/`Spirit`：调用 `hermetic_lots(chart)`，分别取
     `positions[0]`/`positions[1]` 的黄经（继承其全部前提：七古典星、
     上升、宫头与地球定向等）；
   - `Sun`/`Moon`：从 `chart.bodies` 取太阳/月亮黄经，须存在且有限。
   所有新错误带 `medieval profection` 上下文。
4. `MedievalProfectionResult` 末尾追加 `origin`（回显 `options.origin`）；
   既有字段与默认上升起点的结果逐位不变。所有以
   `MedievalProfectionOptions` 为选项的搜索/列表 API（精确相位、整盘
   旋转点等）自动支持命名起点，无须新增参数。
5. 不调用星历、不修改 `Chart`、不写入盘种、界面或 LAP；不包含上述六种
   之外的起点、其他宫位体系或整宫小限的起点变更。

## 验证

- 桩盘（`tests/western_test.cpp`）：构造上升 100°、中天 10°、太阳
  123.45°、月亮 234.56°、七古典星与 30° 等宫宫头的盘；核对
  `Ascendant`/`Midheaven`/`Sun`/`Moon` 的 `origin_longitude_deg` 与
  相应角度/黄经一致，`Fortune`/`Spirit` 与 `hermetic_lots` 的福点/精神点
  黄经一致，六种 `origin` 均在结果中回显；`origin + 显式黄经` 冲突、
  非法 `origin`、缺中天、缺太阳、缺福点前提分别报错；名称表与未知值。
- 真实 DE440s（`tests/chart_jpl_test.cpp`）：以真实本命盘核对六种
  `origin` 的起点黄经与上升、中天、太阳、月亮及 `hermetic_lots` 的
  福点/精神点一致（≤ 1e-9）。
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接无缺失；
  `git diff --check` 与 LAP 冒烟通过。

## 后果

- 中世纪连续度数小限可在上升（默认）、中天、福点、精神点、太阳、月亮
  六种命名起点间选择；显式黄经入口与既有默认结果保持兼容。
- `hermetic_lots` 的前提成为福点/精神点起点的前提；`Midheaven` 需要
  中天，`Sun`/`Moon` 需要相应星体位置。
- 其他起点体系（如爱欲点等 lot、其他角点）仍未实现；页面、LAP 文本与
  视觉不变。

## 来源与边界

- 连续度数小限的 30°/年推进、年界、年主与显式起点口径沿用
  [ADR-0198](0198-western-medieval-profections.md)；
- 福点/精神点及七赫尔墨斯点的定义与前提沿用
  [ADR-0159](0159-western-hermetic-lots.md)；
- 本轮只新增命名起点枚举与推导，不复制第三方代码、数据表或字符串，
  不新增外部数据或来源。
