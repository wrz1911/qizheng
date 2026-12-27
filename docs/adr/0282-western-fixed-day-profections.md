# ADR-0282：西洋固定日长（一日一宫）小限

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：新增 `FixedDayProfectionOptions`、
  `FixedDayProfectionResult` 与 `fixed_day_profection_at`；不修改
  `Chart`、既有小限/固定月长/太阳返照/中世纪小限 API、应用选择器、
  LAP 或截图
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`docs/WESTERN.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增星历、
  数据文件、依赖或页面
- 承接：[ADR-0162](0162-western-profections.md) 与
  [ADR-0168](0168-western-profections-daily.md) 的整宫计数、起点与守护星
  规则，[ADR-0278](0278-western-fixed-month-profections.md) 的连续固定
  周期模型，以及 [第三方功能缺口对照](../THIRD-PARTY-GAP.md) #12 小限中
  “一日一宫等其他历史日度法未实现”
- 决定：新增独立的固定日长小限入口 `fixed_day_profection_at`：
  自本命起每 `days_per_house`（默认 1）天推进一宫（一日一宫），
  `completed_days` 为完整步数、`day_index = completed_days % 12`、
  `day.house = day_index + 1`，区间
  `[natal + n*days_per_house, natal + (n+1)*days_per_house)`；日主星座
  从起点星座按顺/逆整宫每步推进一宫，日主取该星座传统守护星；
  不使用年度小限年界

## 背景

小限领域已实现：

- `profection_at`：年度整宫小限、年等分月（十二/十三等分）、每月
  等分日度（十二/十三等分；默认日长约 `year_days / 144 ≈ 2.54` 天，
  不是“一日一宫”）；
- `solar_profection_at`：太阳返照年与太阳 30° 月；
- `fixed_month_profection_at`：固定月长（默认 28 天）连续月小限
  （ADR-0278）；
- `medieval_profection_at`：连续度数小限。

缺口清单仍记录“时度、一日一宫等其他历史日度法、其他年/月制未实现”。
“一日一宫”是把每个整宫对应到一天的历史日度法：每过一天，日主星座沿
整宫前进一宫，十二天循环一次。本决定按与固定月长相同的连续周期模型
（周期步长可显式覆写）补齐该日度变体，作为与 `profection_at` 并列的
独立入口，不改变既有年等分日或月内日度。

## 决定

1. 在 `qizheng/western.hpp` 新增：
   - `FixedDayProfectionOptions { double days_per_house = 1.0;
     std::optional<double> origin_longitude_deg;
     ProfectionDirection direction = ProfectionDirection::Direct; }`；
   - `FixedDayProfectionResult { natal_jd_tdb; target_jd_tdb;
     days_per_house; origin_longitude_deg; origin_zodiac; direction;
     completed_days; day_index; day; }`；
   - `fixed_day_profection_at(const Chart&, double target_jd_tdb,
     const FixedDayProfectionOptions& = {})`。
2. 计算口径：
   - 自本命起每 `days_per_house` 天推进一宫，`completed_days` 为完整
     步数，`day_index = completed_days % 12`（0..11），
     `day.house = day_index + 1`，区间为
     `[natal + n*days_per_house, natal + (n+1)*days_per_house)`；
   - 日主星座从起点星座（默认本命上升点，起点只取所在星座）出发，
     每步按 `direction` 沿整宫顺行或逆行一宫；日主为该星座传统守护星
     （同既有 `kProfectionSignRulers`）；
   - 不使用年度小限年界、不调用星历、不修改 `Chart`，不写入相位、
     宫位表、盘种、界面或 LAP。
3. 校验：`days_per_house` 须正有限；`direction` 合法；本命与目标 TDB
   须有限且目标不早于本命；起点（显式黄经或本命上升）须有限；完成
   步数达到 `2^53` 时返回错误；错误带 `fixed day profection` 前缀。
4. 测试（桩盘 `Asc=100°`，起点巨蟹）：
   - 出生、第一天界前后与 `+1` 天：`completed_days`、`day_index`、
     星座、守护星、宫序与起止 TDB；
   - 逐日 0..12 验证 12 宫循环与第十二天后的重复；
   - 逆行（巨蟹 −1 = 双子/水星）、显式起点 345° 与 +2 天（金牛/金星）、
     自定义 2 天步长与边界；
   - 既有 `profection_at` 在 +1 天仍为日序号 0（月内日度约 2.54 天），
     确认未改变默认等分日；
   - 错误路径覆盖零/非有限 `days_per_house`、非法方向、非有限起点、
     缺少上升、早于本命、非有限目标与过大步数。
5. 三套构建零告警，CTest 18/18、19/19、19/19，LAP 冒烟通过，文档链接
   扫描无缺失，`git diff --check` 通过。

## 后果

- “一日一宫”在领域层补齐为独立的连续固定日长日度小限（默认 1 天
  一宫、12 天循环）；时度、其他历史日度法与其他年/月制仍未实现；
  应用、LAP 与既有小限默认口径不变。
- 该模型是缺口所列变体的本仓库口径：连续、步长可覆写、不使用年界，
  不等同于历史文献中把日度与年/月界绑定的各种变体；后续如需绑定
  变体，应另行定义入口而非修改本入口。

## 来源与边界

整宫计数、起点规则与七古典守护星沿用
[ADR-0162](0162-western-profections.md)、
[ADR-0168](0168-western-profections-daily.md) 与
[ADR-0278](0278-western-fixed-month-profections.md)；“一日一宫”是公开
日度小限变体，本决定只固定其连续日长算术口径，不复制第三方代码、
数据表或字符串。
