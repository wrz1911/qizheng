# ADR-0300：希腊十年 L3/L4 的“重复 129 天周期”细分变体

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：新增 `DecennialsSubdivision`
  （`Proportional`/`DayCycle`）、`decennials_subdivision_name`、
  `DecennialsOptions::subdivision` 与 `DecennialsSet::subdivision`；
  `decennials` 在 `DayCycle` 下把 L3/L4 子周期长度改为各曜小年的天数
  （19/25/20/8/15/12/30 天，一周期 129 天）并循环到父周期终点；
  不修改默认 `Proportional` 结果、`Chart`、星历、盘种、界面或 LAP
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、`docs/WESTERN.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`
- 承接：[ADR-0170](0170-western-decennials.md) 的希腊十年基础、
  [ADR-0256](0256-western-decennials-l3-l4.md) 的 L3/L4 按小年比例
  递归、[ADR-0262](0262-western-decennials-start-rules.md) 与
  [ADR-0296](0296-western-decennials-sect-light-affliction.md) 的起算
  规则，以及 [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 15 域
  “重复 129 天周期变体”缺口
- 决定：新增 `DecennialsSubdivision::DayCycle`，在 L3/L4 中以“小年天数”
  为一个 129 天周期循环细分（从父周期主星起按同一序列），末项截断到
  父周期终点；L1/L2 不变，默认 `Proportional` 不变

## 背景

公开整理（Astrobot.chat “Decennials” 条目）提到第三层细分有两种做法：
按小年比例，或“a repeating 129-day planetary cycle”。本仓库的 L3/L4
（ADR-0256）只实现了按小年比例（标称长度 = 父周期标称长度 × 小年/129），
缺口清单仍记“重复 129 天周期变体”。该变体与既有比例法相互独立，
因此以显式选项提供，不改变默认输出。

## 决定

1. 在 `qizheng/western.hpp`：
   - 新增 `enum class DecennialsSubdivision : std::uint8_t {
     Proportional, DayCycle }`：`Proportional` 为默认（与既有 L3/L4
     一致）；`DayCycle` 为重复 129 天周期；
   - `decennials_subdivision_name`：返回“按小年比例”“129 天周期”，
     未知枚举值为空；
   - `DecennialsOptions` 末尾追加 `DecennialsSubdivision subdivision`
     （默认 `Proportional`）；`DecennialsSet` 末尾追加同名字段回显。
2. `decennials` 的递归生成：
   - L1（129 个月）与 L2（各曜小年月数 × 月长）不变；
   - `subdivision == Proportional` 时 L3/L4 与既有行为逐位一致；
   - `subdivision == DayCycle` 时 L3/L4 每个子周期的标称长度 = 该子周期
     主星的“小年天数”：太阳 19、月亮 25、水星 20、金星 8、火星 15、
     木星 12、土星 30（七天合计 129 天）；从父周期主星起按同一
     `sequence` 循环，直到父周期终点，末项截断到父周期终点；每个
     L2/L3 的子周期数不再限于 7（上限保护 1000）；
   - L4 在 `DayCycle` 下同样按上述规则再分：由于 L3 的标称长度恰为其主星
     的小年天数（未截断时），L4 通常只有一个等于 L3 区间的子周期。
3. 校验：`subdivision` 非法值返回错误（`decennials subdivision is
   invalid`）；其余校验、序列排序、起算规则、受克判据与截断规则不变；
   不调用星历、不修改 `Chart`、既有 API、盘种、界面或 LAP。

## 验证

- `tests/western_test.cpp`（`qizheng.western`）新增块：日生桩盘
  `sequence = Sun, Mercury, Venus, Mars, Jupiter, Moon, Saturn`：
  - `max_level=3`、`span=40 年`、`DayCycle`：L1/L2 不变；首个 L2
    （太阳 19 月 = 570 天）有 32 个 L3 子周期——4 个完整 129 天周期
    （28 个：19/20/8/15/12/25/30 循环）加 19/20/8/7（末项火星截断），
    逐项核对主星、起止与长度，合计 570 天；
  - 默认 `Proportional`：`subdivision` 回显且首个 L2 仍为 7 个子周期
    （首项 570×19/129）；
  - `max_level=4`、`DayCycle`：每个 L3 恰有一个 L4 子周期（主星与区间
    等于 L3）；
  - 非法 `subdivision` 报错；名称表（“按小年比例”“129 天周期”与未知
    枚举空名称）。
- `tests/chart_jpl_test.cpp` 真实 DE440s：`decennials(*natal, 30.0,
  DayCycle, max_level=3)` 的每个 L2 的 L3 子周期按序列循环、长度等于
  小年天数（末项截断）、起止连续且末尾等于 L2 终点，并至少有一个 L2
  超过 7 个子周期（验证循环确实发生）。

## 后果

- 希腊十年 L3/L4 可在“按小年比例”（默认）与“重复 129 天周期”之间
  显式选择；`DecennialsSet` 回显所选方式。L4 在 `DayCycle` 下通常退化
  为单个子周期，这是“小年天数”口径的直接结果，已在文档说明。
- 未实现：其他小年表/月制变体、L1/L2 的日周期变体、民用历月或太阳年
  换算、其他起算规则、解释文本、盘面或 LAP。

## 来源与边界

L1..L4 结构、小年表与序列沿用 [ADR-0170](0170-western-decennials.md)、
[ADR-0256](0256-western-decennials-l3-l4.md) 与
[ADR-0262](0262-western-decennials-start-rules.md)；日周期口径依据
公开整理中“a repeating 129-day planetary cycle”与各曜小年月数合计 129
的公开数据；具体天数值与循环规则由本仓库显式定义，不复制第三方代码、
数据表或字符串。
