# ADR-0431：西洋希腊十年 L1/L2 日周期变体

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`include/qizheng/western.hpp` 的
  `DecennialsSubdivision` 追加 `DayCycleFromL2` 与 `DayCycleFromL1`；
  `src/western.cpp` 的 `decennials` 按起始层启用日周期、`DayCycleFromL1`
  的每个 L1 为 129 天，并相应调整主周期数上限估算；
  `decennials_subdivision_name` 追加两个名称；
  `tests/western_test.cpp` 与 `tests/chart_jpl_test.cpp` 增加桩盘/真实
  DE440s 验证；默认 `Proportional`、既有 `DayCycle` 与 `max_level` 1..4
  语义、`Chart`、星历、盘种、界面或 LAP 均不变
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`；不新增星历、数据文件、依赖或页面
- 承接：[ADR-0170](0170-western-decennials.md) 的 L1/L2 与 129 个月主
  周期、[ADR-0256](0256-western-decennials-l3-l4.md) 的 L3/L4 递归、
  [ADR-0300](0300-western-decennials-day-cycle-subdivision.md) 的重复
  129 天周期（L3/L4），以及 [第三方功能缺口对照](../THIRD-PARTY-GAP.md)
  第 15 域“L1/L2 日周期变体与年制换算未实现”

## 背景

希腊十年的 `DayCycle`（ADR-0300）只在 L3/L4 使用“各曜小年天数”循环，
L1 恒为 129 个月、L2 恒为各曜小年月数。缺口第 15 域仍记“L1/L2 日周期
变体”。本轮沿用既有 129 天周期规则，把日周期起始层扩展到 L2（L1 仍
129 个月）与 L1（每个 L1 为 129 天），作为显式枚举变体提供，不改变默认
`Proportional`、既有 `DayCycle` 或任何 L1/L2 正常结果。

## 决定

1. `DecennialsSubdivision` 追加两个值（既有 `Proportional`、`DayCycle`
   不变）：
   - `DayCycleFromL2`：L1 仍为 129 个月；L2/L3/L4 每层子周期的标称长度 =
     该子周期主星的“小年天数”（太阳 19、月亮 25、水星 20、金星 8、火星
     15、木星 12、土星 30 天，合计 129 天），从父周期主星起沿同一
     `sequence` 循环至父周期终点，末项截断；
   - `DayCycleFromL1`：每个 L1 主周期改为 129 天（固定周期、按
     `sequence` 轮换），L2/L3/L4 同 `DayCycleFromL2` 的日周期规则。
2. `decennials_subdivision_name` 返回“129 天周期（自 L2）”“129 天周期
   （自 L1）”；`DecennialsSet::subdivision` 回显所选值。
3. 递归构造：以 `day_cycle_min_level` 表示日周期起始层（`Proportional`
   无、`DayCycle` 3、`DayCycleFromL2` 2、`DayCycleFromL1` 1），子周期
   层号 `>=` 该值时启用日周期（`child_limit` 仍为 1000）；`DayCycleFromL1`
   的 L1 长度取 129 天，其余 L1 仍为 `129 × year_days / 12`。
4. 主周期数上限估算：`DayCycleFromL1` 用
   `major_span_years = 129 / year_days` 估算 L1 个数（仍限制 10000），
   其他变体与默认仍用 10.75 年。
5. 校验：四个枚举值合法，其余值仍报 `decennials subdivision is
   invalid`；`max_level` 1..4、`year_days`、起算规则、受克判据、末段截断
   与既有 API 边界不变；不调用星历、不修改 `Chart`、不写入盘种、界面或
   LAP。

## 验证

- 桩盘（`tests/western_test.cpp`，日生 `chart`）：`DayCycleFromL2`、
  `span=40` 年时 L1 仍为 3870 天，首个 L1 有 210 个 L2（30 个 129 天
  周期），逐个核对主星/起止/长度与合计；`max_level=4` 时 L2 太阳 19 天
  的子周期退化为单个同主同长的 L3 与 L4；`DayCycleFromL1`、`span=2` 年
  时 6 个 L1（5×129 天 + 75 天），首个 L1 的 L2 为 7 项小年天数合计
  129 天，末个 L1（月亮 75 天）的 L2 为月亮 25、土星 30、太阳 19、
  水星 1 天；`max_level=1` 只返回 3 个 L1 且无 `children`；两个新名称与
  非法枚举错误。
- 真实 DE440s（`tests/chart_jpl_test.cpp`）：`DayCycleFromL2`、30 年时
  首个 L1 有 210 个 L2；`DayCycleFromL1`、1 年时首个 L1 长度 129 天且
  L2 7 项合计 129 天。
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接无缺失；
  `git diff --check` 与 LAP 冒烟通过。

## 后果

- 希腊十年可在 `Proportional`、`DayCycle`（L3/L4）、`DayCycleFromL2`
  （L1 不变、L2–L4 日周期）与 `DayCycleFromL1`（L1–L4 全为日周期）之间
  显式选择；L1 日周期使用 129 天固定主周期，属本项目对既有 129 天规则
  的推广约定，不声称是唯一的传统做法。
- 民用历月/太阳年换算、其他月制或小年表、其他起算规则与受克定义仍
  未实现；应用视图、LAP 与页面未新增显示。

## 来源与边界

- 129 个月主周期、L2 小年月数、起算规则与 `year_days` 口径沿用
  [ADR-0170](0170-western-decennials.md)；
- L3/L4 递归与 `DayCycle` 的小年天数规则沿用
  [ADR-0256](0256-western-decennials-l3-l4.md) 与
  [ADR-0300](0300-western-decennials-day-cycle-subdivision.md)；
- 本轮只扩展既有公开规则的起始层，采用项目自定口径并显式枚举，不复制
  第三方代码、表格、示例数据或字符串，不新增外部数据或来源。
