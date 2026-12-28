# ADR-0437：西洋自定义阿拉伯点（Lot）公式

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`include/qizheng/western.hpp` 新增
  `LotOperandKind`、`LotOperand`、`CustomLotFormula`、`CustomLotResult` 与
  `custom_lot(chart, formula)`；`src/western.cpp` 按三项公式与可选昼夜翻转
  计算一个自定义阿拉伯点，操作数可为十曜/上升/中天或七赫尔墨斯点；
  `tests/western_test.cpp` 与 `tests/chart_jpl_test.cpp` 增加桩盘/真实
  DE440s 验证；不修改既有 `hermetic_lots`、`part_of_fortune`、`Chart`、
  星历、盘种、界面或 LAP
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、`docs/WESTERN.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增星历、数据
  文件、依赖或页面
- 承接：[ADR-0159](0159-western-hermetic-lots.md) 的七赫尔墨斯点、
  [ADR-0064](0064-western-part-of-fortune.md) 的福点昼夜公式，以及
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 17 域“无其他传统变体、
  177 项全表或完整系统列表”

## 背景

阿拉伯点（Lot/Part）在各传统中多为“上升 + 某星 − 某星”一类的三项公式，
夜生时交换加/减项。既有 `hermetic_lots` 只提供七赫尔墨斯点固定组合；缺口
第 17 域记“无其他传统变体、177 项全表或完整系统列表”。为让调用方表达
其他传统中的 Lot 而无需复制任何第三方 177 项表，本轮提供通用的自定义
公式 API：一个调用方给三项操作数与是否昼夜翻转，本库按已建本命盘计算并
返回黄经、星座与落宫。

## 决定

1. 新增 `LotOperandKind`（`ChartPoint` 使用 `ChartPoint`/`MidpointAnchor`，
   `Lot` 使用 `LotKind` 的七赫尔墨斯点）与 `LotOperand`（`kind` 选择哪一
   字段生效，默认 `ChartPoint::Sun`）；`CustomLotFormula` 含 `first`、
   `second`、`third` 与 `sect_flip`（默认 true）；`CustomLotResult` 保存
   `day_chart`、`longitude_deg`、`zodiac` 与 `house`。
2. 公式：日生 `first + second − third`；`sect_flip=true` 且夜生（太阳
   几何高度 ≤ 0°）时为 `first + third − second`；`sect_flip=false` 昼夜
   同用日生公式；结果归一到 `[0, 360)`，并给出星座与按本命宫头判定的
   落宫。操作数黄经与结果均须有限。
3. 昼夜判定始终需要太阳视黄经/黄纬有限、真黄赤交角在 `(0, 90)`、GAST
   有限与地点合法，使用与 `part_of_fortune` 相同的太阳几何高度判据；即使
   `sect_flip=false` 也需要这些输入，以保证 `day_chart` 字段可信。
4. 每个 `ChartPoint` 操作数要求该星曜存在且黄经有限，或上升/中天有限；
   任一 `Lot` 操作数按需调用 `hermetic_lots(chart)` 并继承其全部前提
   （七古典行星、宫头、地球定向、真黄赤交角与地点），错误带
   `custom lot hermetic lots` 上下文；结果落宫另需十二宫头有限并覆盖结果
   黄经。错误带 `custom lot` 上下文。
5. 不调用星历、不修改 `Chart`、不写入相位、盘种、界面或 LAP；不提供
   固定 177 项表、名称列表或解释文本；调用方可组合三项公式与昼夜翻转
   表达其他传统变体。

## 验证

- 桩盘（`western_test`，升 100°、日 0°、月 90°、金 20°、土 50°、
  GAST 0/180）：
  - Fortune `{Asc, Moon, Sun}` 昼夜分别与 `hermetic_lots` positions[0] 的
    黄经/落宫一致；Spirit `{Asc, Sun, Moon}` 同理；
  - 自定义 `{Asc, Venus, Saturn}` 昼 70°、夜 130°，落宫在 1..12；
    `sect_flip=false` 时昼夜均 70°；
  - `Lot` 操作数 `{Fortune, Moon, Sun}`（无翻转）昼夜为
    `normalize(Fortune + 90)`；
  - 错误路径：非法 operand kind、非法 `ChartPoint`、非法 `LotKind`、
    NaN 星曜/上升/宫头/太阳黄纬/地点经度、非法黄赤交角、缺少星曜。
- 真实 DE440s（`chart_jpl_test`）：
  - Fortune/Spirit 公式与 `hermetic_lots` positions[0]/[1] 黄经（1e-9）、
    落宫与昼夜标志一致；
  - 自定义 `{Asc, Venus, Saturn}` 按 `lots->day_chart` 与独立公式核对；
  - `Lot` 操作数 `{Fortune, Moon, Sun}`（无翻转）与
    `normalize(Fortune + Moon − Sun)` 核对。
- 验证结果：三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接
  0 缺失；`git diff --check` 与 LAP 冒烟通过。

## 后果

- 调用方可用三项公式与昼夜翻转自行表达某传统的 Lot 公式，而无需本库
  复制 177 项表；既有 `hermetic_lots` 与 `part_of_fortune` 不变。
- 结果是独立领域 API，不进入 `Chart`、相位、现有宫位表、盘种视图、LAP
  或界面；页面暂不展示自定义 Lot。
- `Lot` 操作数每次调用最多触发一次 `hermetic_lots`，计算成本与既有七点
  求值相同；`ChartPoint` 操作数的逐星校验只在需要时检查缺失星曜。

## 来源与边界

- 公式与昼夜判定沿用本仓库 [ADR-0159](0159-western-hermetic-lots.md) 与
  [ADR-0064](0064-western-part-of-fortune.md) 的公开公式；
- 不复制 Swiss Ephemeris、其他第三方 177 项阿拉伯点表、名称、字符串或
  数据；调用方自行提供公式，本库仅做几何与归约；
- 不引入 JPL 星历以外的新天文数据；真实星历核对复用测试内既有 DE440s。
