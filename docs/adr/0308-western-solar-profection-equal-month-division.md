# ADR-0308：西洋太阳返照年小限的等分月制（十二/十三等分）

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：`include/qizheng/western.hpp` 新增
  `SolarProfectionMonthDivision`（`SunAdvance`/`TwelveEqual`/
  `ThirteenEqual`）与 `solar_profection_month_division_name`；
  `SolarProfectionOptions` 末尾追加 `month_division`（默认
  `SunAdvance`）；`SolarProfectionResult` 末尾追加回显字段
  `month_division`；`src/western.cpp` 的 `solar_profection_at` 校验月制
  枚举，`SunAdvance` 保持既有逻辑不变，`TwelveEqual`/`ThirteenEqual`
  以实际太阳返照年等分并校正月界；`tests/chart_jpl_test.cpp` 增加真实
  DE440s 的等分月测试；不修改 `Chart`、星历、盘种、界面、LAP 或既有
  默认结果
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/chart_jpl_test.cpp`、`docs/WESTERN.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增星历、
  数据文件、依赖或页面
- 承接：[ADR-0209](0209-western-solar-profections.md) 的太阳返照年/
  太阳 30° 月小限、[ADR-0162](0162-western-profections.md)
  与 [ADR-0205](0205-western-profections-thirteen-divisions.md) 的十二/
  十三等分小限口径，以及 [第三方功能缺口对照](../THIRD-PARTY-GAP.md)
  第 12 域“其他历史月制未实现”
- 决定：把太阳返照年的月制显式化为三选一；默认仍为太阳 30° 推进；
  新增实际返照年等分 12 月与 13 月的两个算术变体，作为可选研究口径，
  月界只由实际返照年起止与等份长度决定，不回退到 30° 推进搜索

## 背景

太阳返照年小限已有独立入口 `solar_profection_at`（ADR-0209）：年界为
实际太阳返照时刻，月界为太阳相对本命太阳推进 30° 的返照时刻，
`month_index` 为 0..11。第 12 域仍记“其他历史月制未实现”。

小限的其他公开月制中，把一年按等份切分为若干月是常见算术变体（本仓库
已为固定回归年提供十二/十三等分月/日/时，ADR-0162、ADR-0205、ADR-0302）；
但在太阳返照年上，若继续用固定 30° 推进，月中点并不落在实际返照年的
等分点上。本轮把这一变体显式化为可选月制：`TwelveEqual` 将实际太阳
返照年等分 12 月，`ThirteenEqual` 等分 13 月（第十三个月重复年主星座）。

## 决定

1. `SolarProfectionMonthDivision` 新增三种取值：
   - `SunAdvance`：默认，保持既有月界口径（太阳 30° 推进，月界由
     `find_return` 求太阳到达本命太阳 + 30°×m 的时刻）；
   - `TwelveEqual`：将实际太阳返照年 `[年起点, 年终点)` 等分 12 月，
     `month_index` 为 0..11；
   - `ThirteenEqual`：等分 13 月，`month_index` 为 0..12；第十三个月
     重复年主星座，`month.house` 与年宫序相同。
2. `SolarProfectionOptions` 末尾追加
   `SolarProfectionMonthDivision month_division = SunAdvance`；
   `SolarProfectionResult` 末尾追加回显字段 `month_division`。
3. `TwelveEqual`/`ThirteenEqual` 的月界：`月长 = (年终点 − 年起点) /
   12（或 13）`，先以 `floor((目标 − 年起点) / 月长)` 求月序并夹紧到
   `0..月数−1`，再按 `month_start = 年起点 + 月序×月长`、
   `month_end = 月起点 + 月长`（末月终点取年终点）向两侧校正，使边界
   时刻严格归入后一月。校正不引入 1e-9 类容差，保证
   `nextafter(边界, 年起点)` 归前月而边界本身归后月。
4. 月星座与月宫序沿用既有整宫规则：`month_steps = (year_steps +
   month_index) % 12`；十三等分的 `month_index = 12` 因此回到
   `year_steps`，月主星座与年主相同，月宫序与年宫序相同；月主仍取该
   星座的七古典守护星。
5. 非法 `month_division` 枚举值返回错误
   `solar profection month division is invalid`；`SunAdvance` 下既有
   输出、月界搜索与错误路径不变。
6. 新增名称函数 `solar_profection_month_division_name`，返回
   “太阳 30° 推进”“年十二等分”“年十三等分”，未知枚举值为空。
7. `sun_advance_deg` 仍按目标太阳相对本命太阳的顺行推进角给出，
   不随月制改变；`year`、`month` 的起止 TDB 与宫序字段语义不变。

## 未实现

- 其他历史月制/年制（如其他年界或混合等分口径）、日度/时度、固定
  28 天月、夜间月亮月份、十日/其他月长变体；
- 页面、LAP 接入或盘面显示；本函数仍不调用星历以外的模块、不修改
  `Chart`。

## 验证

- `tests/chart_jpl_test.cpp`（真实 DE440s，`qizheng.chart_jpl`）：
  默认结果回显 `SunAdvance`；`TwelveEqual` 以 `[first, second)` 为第 1
  年核对中点 `month_index = 6`、月宫序 8、月星座为上升 +7、起止为
  `first + 6/12 与 7/12 年长`；边界 `first + 年长/12` 归月 1，
  `nextafter(边界, first)` 归月 0；`ThirteenEqual` 核对中点月 6、
  `first + 12/13 年长` 月 12、月星座与宫序重复年主、末月终点为年终点；
  名称表三项与未知枚举空串；非法月制枚举报错。
- 三套构建零告警；CTest 19/19、20/20、20/20；LAP 冒烟通过；文档
  相对链接扫描无缺失；`git diff --check` 通过。

## 后果

- 用户可在太阳返照年真实年界下选择十二等分或十三等分月制，用于
  对照研究；默认 `SunAdvance` 的既有调用与输出不变。
- 等分月制的月界是年长的等分点，不保证与太阳 30° 推进月界或民用
  月界一致；这是显式的算术口径，不代表传统唯一做法。

## 来源与边界

月制分类沿用 [ADR-0162](0162-western-profections.md)、
[ADR-0205](0205-western-profections-thirteen-divisions.md) 与
[ADR-0209](0209-western-solar-profections.md) 的既有口径；等分月制
作为公开常见的年等分算术变体由本仓库自行设计实现，不复制任何第三方
代码、数据表、字符串或资源。年界仍由 provider 的真实太阳返照求得，
不引入固定年界或民用生日。
