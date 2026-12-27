# ADR-0277：本地时区与夏令时规则的民用时换算

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：新增 `include/qizheng/local_time.hpp`、
  `src/local_time.cpp`（加入 `qizheng_core`）与 `tests/time_test.cpp` 测试块；
  后续（2026-12-27）：实现已下沉到 tyme4cpp 1.4.0 的 `tyme::time`
  （`tyme/time/local_time.h`），qizheng 保留公共头与转换适配层；
  新增 `MonthWeekday`、`LocalTimeRule`、`LocalTimeAmbiguity`、
  `LocalTimeGap`、`LocalTimeOptions`、`LocalTimeConversion`、
  `local_time_to_utc` 与 `utc_to_local_time`；不修改 `Chart`、既有时间
  尺度 API、应用输入、LAP 或截图
- 范围：`include/qizheng/local_time.hpp`、`src/local_time.cpp`、
  `CMakeLists.txt`、`tests/time_test.cpp`、`docs/adr/0277-local-time-rule-conversion.md`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；
  不新增星历、数据文件、依赖或页面
- 承接：[ADR-0018](0018-in-app-time-location-input.md) 的显式时间输入
  边界、[第三方功能缺口对照](../THIRD-PARTY-GAP.md) P0 输入基础中的
  “本地时区、夏令时”；沿用既有 `CivilDateTime` 的历法口径（1582 年
  10 月改历、年份 1..3000）与 `qizheng/time.hpp` 的时间尺度边界
- 决定：新增显式规则（标准偏移、夏令时偏移、每年重复的开始/结束
  月周星期几分钟）驱动的本地民用时 ↔ UTC 民用时换算；重复本地时由
  `LocalTimeAmbiguity`（Reject/Earlier/Later）消歧，缺失本地时由
  `LocalTimeGap`（Reject/ShiftForward）处理；不内置时区数据库、不处理
  闰秒或历史时区变更

## 背景

缺口清单 P0“输入基础”长期记录本地时区、夏令时、城市库未实现；
ADR-0273/ADR-0274 补齐真太阳时、平太阳时与均时差后，本地钟点与 UTC
之间的显式关系仍缺。IANA 时区数据库、城市库与历史规则属于数据许可
与维护问题，本决定先提供**无内置数据、调用方显式给规则**的领域层
换算：足以表达现代常见的固定偏移与每年重复的夏令时规则，并可在后续
接入 IANA 数据或输入层时作为内层算法。

既有 `CivilDateTime` 是不带时区的民用日期时间，`ut1_jd_from_civil`
等负责其后的 UTC/UT1/TT/TDB 换算；本决定只停在“本地民用时 ↔ UTC
民用时”这一层，不改变既有时间尺度 API 与四柱/星盘的输入口径。

## 决定

1. 新增 `qizheng/local_time.hpp`：
   - `MonthWeekday`：`month`（1..12）、`week`（1..5，5 为该月最后一个）、
     `weekday`（0=周日..6=周六）、`minute_of_day`（0..1439，秒固定 0）；
   - `LocalTimeRule`：`standard_offset_minutes`、`daylight_saving`、
     `daylight_offset_minutes`、`daylight_start`、`daylight_end`；偏移
     单位分钟、东区为正，`UTC + 偏移 = 本地钟点`，范围 [-720, 840]；
     开启夏令时时要求夏令时偏移大于标准偏移，开始按标准时、结束按
     夏令时解释；
   - `LocalTimeAmbiguity`（Reject/Earlier/Later）、`LocalTimeGap`
     （Reject/ShiftForward）、`LocalTimeOptions`；
   - `LocalTimeConversion`：`local`、`utc`、`offset_minutes`、
     `daylight_saving`。
2. `local_time_to_utc(local, rule, options)`：对标准时与夏令时两个候选
   偏移分别减出 UTC 候选，再按对应 UTC 瞬时是否处于夏令时判定候选
   是否有效；两候选均有效（夏令时结束重复）按 `ambiguity` 处理，均为
   无效（夏令时开始缺失）按 `gap` 处理，`ShiftForward` 返回顺延夏令时
   差值后的有效本地时与对应 UTC；唯一有效时返回该解。
3. `utc_to_local_time(utc, rule)`：先求 UTC 瞬时采用的偏移与夏令时状态，
   再加到 UTC 得到本地民用时与采用的偏移。
4. 校验与边界：
   - 输入 `CivilDateTime` 年份 1..3000、月 1..12、时 0..23、分 0..59、
     秒有限且 [0,60)，日期须符合该月天数并使用既有历法（1582-10-15 起
     格里历、此前儒略历，1582-10-05..14 不存在）；
   - 规则偏移范围、夏令时偏移须大于标准偏移、`week`/`weekday`/
     `minute_of_day`/`month` 范围、开始与结束不得相同；
   - 输出年份须在 1..3000；不处理闰秒（秒 60 输入拒绝）、不内置时区
     数据库/历史政治变更/城市库/海拔、不计算真/平太阳时或均时差；
   - 不调用星历或系统时钟、不读取 `Chart`、不修改输入或既有 API。
5. 测试：固定偏移（+330 正逆、跨日、1582 前后日界）；北美 2024 年春/
   秋切换（重复与缺失、Earlier/Later、ShiftForward、正逆 UTC）；南半球
   澳大利亚 2024 年跨年规则（重复、缺失、正逆 UTC）；错误路径覆盖偏移、
   夏令时偏移、月周星期几分钟、相同切换、非法日期、1582 空档、闰秒、
   年份 0 与结果越界前后。测试位于 `tests/time_test.cpp`（`qizheng.time`）。
6. 三套构建零告警，CTest 18/18、19/19、19/19，LAP 冒烟通过，文档链接
   扫描无缺失，`git diff --check` 通过。

## 后果

- P0 输入基础中的“本地时区、夏令时”在领域层以显式规则补齐；内置
  IANA 时区数据库、城市库/可搜索地点、历史规则、闰秒处理与界面接入
  仍未实现；应用、四柱与星盘输入口径不变（仍以显式 UTC/UT1 或地方
  民用时输入）。
- 后续可在调用方按地点/日期选择规则或接入 IANA 数据，也可把规则表
  与日历算术下沉到公共时间库。

## 来源与边界

民用时偏移与夏令时规则采用公开通用定义（固定 UTC 偏移、每年指定月
第 N 个或最后一个星期几的切换时刻）；测试采用公开的北美与澳大利亚
2024 年夏令时日期作为例子，只含规则事实，不复制第三方代码、数据表
或字符串；闰秒与民用历法沿用既有 `CivilDateTime` 与 tyme4cpp 时间尺度。
