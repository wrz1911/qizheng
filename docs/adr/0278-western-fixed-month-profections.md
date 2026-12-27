# ADR-0278：西洋固定月长（28 天）小限

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：新增 `FixedMonthProfectionOptions`、
  `FixedMonthProfectionResult` 与 `fixed_month_profection_at`；不修改
  `Chart`、既有小限/太阳返照/中世纪小限 API、应用选择器、LAP 或截图
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`docs/WESTERN.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增星历、
  数据文件、依赖或页面
- 承接：[ADR-0162](0162-western-profections.md) 与
  [ADR-0168](0168-western-profections-daily.md) 的整宫计数、起点与
  守护星规则，[ADR-0205](0205-western-profections-thirteen-divisions.md)
  的月制变体边界，以及 [第三方功能缺口对照](../THIRD-PARTY-GAP.md)
  #12 小限中“固定 28 天月未实现”
- 决定：新增独立的固定月长小限入口 `fixed_month_profection_at`：
  自本命起每 `days_per_month`（默认 28）天为一个固定月，月主星座从
  起点星座按顺/逆整宫每过一月推进一宫，月主取该星座传统守护星；
  不使用年度小限年界、不与 `profection_at` 的年等分月混算

## 背景

小限领域已实现：

- `profection_at`：年度整宫小限、年等分月（十二/十三等分）、每月份
  等分日度（十二/十三等分），使用固定回归年 `year_days`；
- `solar_profection_at`：以实际太阳返照为年界、太阳 30° 推进为月界；
- `medieval_profection_at`：连续度数（每年 30°）小限；
- 中世纪小限的精确相位搜索、整盘旋转点等。

缺口清单仍记录“时度、一日一宫等其他历史日度法、固定 28 天月、其他
历史月制未实现”。固定 28 天月是一种独立的月界方案：每过 28 天月主
前进一宫，不依赖年等分或太阳返照。本决定只实现该月界口径，作为与
现有小限并列的独立入口，不改变 `profection_at` 的默认模型。

## 决定

1. 在 `qizheng/western.hpp` 新增：
   - `FixedMonthProfectionOptions { double days_per_month = 28.0;
     std::optional<double> origin_longitude_deg;
     ProfectionDirection direction = ProfectionDirection::Direct; }`；
   - `FixedMonthProfectionResult { natal_jd_tdb; target_jd_tdb;
     days_per_month; origin_longitude_deg; origin_zodiac; direction;
     completed_months; month_index; month; }`；
   - `fixed_month_profection_at(const Chart&, double target_jd_tdb,
     const FixedMonthProfectionOptions& = {})`。
2. 计算口径：
   - 自本命起每 `days_per_month` 天为一月，`completed_months` 为
     已完成的固定月数，区间为
     `[natal + n*days_per_month, natal + (n+1)*days_per_month)`；
   - `month_index = completed_months % 12`（0..11），
     `month.house = month_index + 1`；
   - 月主星座从起点星座（默认本命上升点，起点只取所在星座）出发，
     每过一月按 `direction` 沿整宫顺行或逆行一宫；月主为该星座传统
     守护星（同既有 `kProfectionSignRulers`）；
   - 不使用年度小限年界、不调用星历、不修改 `Chart`，不写入相位、
     宫位表、盘种、界面或 LAP。
3. 校验：`days_per_month` 须正有限；`direction` 合法；本命与目标 TDB
   须有限且目标不早于本命；起点（显式黄经或本命上升）须有限；
   完成月数达到 `2^53` 时返回错误；错误带
   `fixed month profection` 前缀。
4. 测试（桩盘 `Asc=100°`，起点巨蟹）：
   - 出生月与第一个 28 天月界前后，`completed_months`、`month_index`、
     星座、守护星、宫序与起止 TDB；逐月 0..12 验证 12 宫循环与
     十三个月后的重复；
   - 逆行方向（巨蟹 −1 = 双子/水星）、显式起点 345° 与 +2 月（金牛/
     金星）、自定义 30 天月长与月界；
   - 既有 `profection_at` 在 +28 天仍为月序号 0，确认未改变默认等分月；
   - 错误路径覆盖零/非有限 `days_per_month`、非法方向、非有限起点、
     缺少上升、早于本命、非有限目标与过大月数。
5. 三套构建零告警，CTest 18/18、19/19、19/19，LAP 冒烟通过，文档链接
   扫描无缺失，`git diff --check` 通过。

## 后果

- “固定 28 天月”在领域层补齐为独立的连续固定月长小限；时度、一日
  一宫等其他历史日度法、其他年/月制仍未实现；应用、LAP 与既有小限
  默认口径不变。
- 该模型是缺口所列变体的本仓库口径：连续固定月长、月主按整宫推进、
  年界不参与，不等同于历史文献中把固定月与年界绑定的各种变体；后续
  如需年界绑定或时度/日度变体，应另行定义入口而非修改本入口。

## 来源与边界

整宫计数、起点规则与七古典守护星沿用
[ADR-0162](0162-western-profections.md)、
[ADR-0168](0168-western-profections-daily.md) 与
[ADR-0205](0205-western-profections-thirteen-divisions.md)；
固定 28 天月是公开小限月制变体中的一种，本决定只固定其连续月长算术
口径，不复制第三方代码、表格或字符串。
