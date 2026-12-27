# ADR-0302：西洋小限时度（等分时度）

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：在 `ProfectionResult` 末尾追加
  `hour_index`、`hour`（`ProfectionPeriod`）；`profection_at` 在日度之后
  按同一 `division` 把每个日度再等分为 12 或 13 个时度小限并返回时度
  星座、传统守护星、整宫宫序与起止 TDB；不新增函数、不修改既有字段、
  `Chart`、星历、盘种、应用界面、LAP 或截图
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`docs/WESTERN.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增星历、
  数据文件、依赖或页面
- 承接：[ADR-0162](0162-western-profections.md) 的年度/月度小限、
  [ADR-0168](0168-western-profections-daily.md) 的每月份十二等分日度、
  [ADR-0205](0205-western-profections-thirteen-divisions.md) 的十三等分
  月/日，以及 [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 12 域“小限”
  的“时度等其他历史日度法未实现”缺口
- 决定：在既有固定回归年、整宫、等分小限上把“日度→时度”作为第四层
  等分：每个日度按 `division` 再等分为 12 或 13 个时度，每份前进一个
  星座；TwelveEqual 时度长度 = `year_days / 1728`，ThirteenEqual =
  `year_days / 2197`；默认十二等分与既有年/月/日结果不变

## 背景

[第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 12 域已有年度、月度、
每月份十二/十三等分日度、太阳返照年/太阳 30° 月、固定月长（28 天）
与固定日长（一日一宫）小限，并注明“时度等其他历史日度法未实现”。
本仓库的 `profection_at` 使用固定回归年算术模型，年、月、日逐层按
`division` 等分并每份前进一宫；在既有模型下补上“时度”是最小的自然
扩展。

公开整理 [Hellenistic timing techniques](https://raw.githubusercontent.com/zodiacs-org/engine/main/docs/timing-hellenistic.md)
在该文结尾明确列出 “daily or hourly profections” 未在其引擎中实现；
该文把年度、月度按太阳回归年处理，而日度/时度没有给出固定的等分
时制。因此本仓库只沿用自身已公开的固定回归年等分口径：每一层都按
`division` 等分父区间并每份前进一个星座。这不等于历史时制（如连续
时或季节时），也不使用太阳返照年界。

## 决定

1. `profection_at` 在日度之后增加第四层“时度”：每个日度按
   `division` 等分为 12（`TwelveEqual`）或 13（`ThirteenEqual`）份，
   每份长度 = `日度长度 / 时数`：
   - TwelveEqual：`year_days / 1728`；
   - ThirteenEqual：`year_days / 2197`。
2. `ProfectionResult` 末尾追加：
   - `hour_index`：时度序号，TwelveEqual 为 0..11，ThirteenEqual 为
     0..12；
   - `hour`：`ProfectionPeriod`，给出时度星座、传统守护星、沿计数方向
     的整宫宫序与起止 TDB。
3. 时度星座从该日度小限星座起，按时度序号每份前进一宫；十三等分口径的
   第十三个时度段（索引 12）重复当日小限星座，`hour.house` 按整宫序数
   与日度一致。`Direct`/`Converse` 继续作用于自起点起的星座计数，
   `hour.house` 仍是沿所选方向数的 1..12。
4. 时度周期左闭右开：恰在边界时归入后一段，最后一个时度段止于日度
   终点（该日度终点可能落在月界/年界）。边界与浮点回退沿用日度算法。
5. 默认 `TwelveEqual` 下既有年/月/日结果与错误行为保持不变；只增加
   时度字段，不改变原有字段。非法 `division` 枚举仍返回
   `profection division is invalid`，其余校验沿用 `profection_at`。
6. 不实现连续时/季节时、夜间月亮起算、其他月制/年界、固定 28 天月、
   一日一宫、时度顺/逆单独选项、页面或 LAP；不把本口径宣称为所有
   历史时度小限的唯一实现。

## 测试

`tests/western_test.cpp`（`qizheng.western`）新增桩盘块：以
`Asc=100°`（巨蟹）核对

- TwelveEqual：首个日度内的 0..11 时度序号、星座、守护星、宫序与起止
  TDB；第 5 日第 3 时度的联合序号/星座/宫序与起止；逆行时星座按逆向
  计数而降序宫序不变；日界处（`day_length`）归入下一日第 0 时度，界前
  用 `nextafter` 核对属上一日第 11 时度；
- ThirteenEqual：首个日度内 0..12 时度的序号、星座/守护星/宫序与起止
  TDB，第十三时度重复当日星座；日界处（`13 × hour13`）归入下一日
  第 0 时度，界前属上一日第 12 时度、`division` 回显十三等分；
- 既有年/月/日、十二/十三等分与错误路径断言继续通过。

## 后果

- 西洋小限在 `profection_at` 中补齐年度→月度→日度→时度四层等分；
  不改变既有字段与结果，也不把结果写入 `Chart`、页面或 LAP。
- 公开文档中“时度不在本函数范围”的表述相应更新为已提供；其他历史
  日度法、其他年/月制、太阳返照年界与中世纪小限仍各自独立。
- 未实现：夜间月亮起算、连续时/季节时、其他历史日度法与其他年/月制、
  固定 28 天月以外的月制、页面或 LAP。

## 来源与边界

年度/月度/日度模型、固定回归年与整宫计数沿用
[ADR-0162](0162-western-profections.md)、
[ADR-0168](0168-western-profections-daily.md) 与
[ADR-0205](0205-western-profections-thirteen-divisions.md)；“hourly
profections” 未在 [Hellenistic timing techniques](https://raw.githubusercontent.com/zodiacs-org/engine/main/docs/timing-hellenistic.md)
覆盖，本仓库按上述固定回归年等分口径自行推导时度，不复制第三方代码、
数据表或字符串。
