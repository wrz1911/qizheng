# ADR-0175：西洋三限推运时间键（Tertiary Progression T I）

- 状态：已接受（2026-12-26）
- 实现状态（2026-12-26）：新增 `TertiaryProgressionOptions`、
  `TertiaryProgressionMoment` 与 `tertiary_progression_moment`；实现
  T I“一天代表一月”时间键、可选月长/推进率与逆向开关；不修改
  `Chart`、次限推运、盘种、界面或 LAP
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`docs/WESTERN.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不引入星历数据、
  依赖、数据文件或 UI 选择器
- 承接：[ADR-0033](0033-western-secondary-progression.md)（次限推运时间键）、
  [ADR-0044](0044-western-converse-progression.md)（逆向次限）、
  [ADR-0068](0068-western-progression-range-search.md)（次限相位范围搜索）
  与 [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 的“三限”条目
- 决定：先实现公开的 T I 时间键；默认 1 个星历日 = 1 个回归月
  （27.321582 天），月长与推进率显式可覆盖，T II/minor 不混入本函数，也不
  在界面层重复实现时间换算

> 后续扩展：[ADR-0189](0189-western-tertiary-progression-range-search.md)
> 在 T I 时间键上增加三限推运相位范围搜索；本 ADR 的时间键语义不变。

> 后续扩展：[ADR-0193](0193-western-progression-charts.md) 增加三限推运盘
> 领域构建；本 ADR 的时间键语义不变。

## 背景

第三方功能缺口表的“三限”条目原先为缺失：本仓库只有次限推运时间键、
次限盘面与次限相位搜索。公开资料把“三限”主要定义为 T I（“一天代表
一月”）：出生后的每一天象征生命中的一个太阴月。公开资料同时存在变体：

- 以**回归月** `27.321582` 天为一个月长、1 个星历日推进 1 个月；
- 以**恒星月** `27.321661` 天为一个月长，并可能以恒星日而非太阳日推进
  （公开算例的速率约为 `0.99726966 / 27.321661`）；
- 还有朔望月 `29.530588` 天或自定义月长的做法；
- 另一种常见口径是 T II（1 个太阴月 = 生命 1 年），有些资料称之为
  minor 或 quaternary 推运，与 T I 不是同一个时间键。

因此不能把“三限”写成一个隐含常量。本仓库次限默认采用
`1 星历日 = 1 回归年（365.2422 天）`，本轮三限默认采用同源的
`1 星历日 = 1 回归月（27.321582 天）`，并通过选项显式提供月长与推进率，
避免在调用方或界面层复制常量。

## 决定

1. 在 `western.hpp` 新增：
   - `TertiaryProgressionOptions { days_per_month = 1.0,
     month_days = 27.321582, allow_converse = false }`；
   - `TertiaryProgressionMoment { natal_jd_tdb, target_jd_tdb,
     progressed_jd_tdb, age_months }`；
   - `tertiary_progression_moment(natal_jd_tdb, target_jd_tdb, options)`，
     实现放在 `src/western.cpp`，属于 `qizheng_core`。
2. 计算以 TDB 天为单位：
   - `age_months = (target_jd_tdb - natal_jd_tdb) / month_days`；
   - `progressed_jd_tdb = natal_jd_tdb + age_months * days_per_month`。
   默认 `month_days = 27.321582`（回归月）与 `days_per_month = 1.0` 对应
   公开 T I 回归月约定；结果同时保留本命、目标、推进 TDB 与 `age_months`。
   目标等于本命时月数为 0、推进时刻等于本命。
3. `month_days` 与 `days_per_month` 必须为正且有限；`days_per_month` 表示
   每个回归月推进的星历日数。常见变体由调用方显式覆盖：
   - 恒星月：`month_days = 27.321661`、`days_per_month = 1.0`；
   - 朔望月：`month_days = 29.530588`、`days_per_month = 1.0`；
   - “1 恒星日 = 1 恒星月”：`days_per_month = 0.99726966`、配合恒星月；
   - 其他自定义月长与推进率直接赋值即可，不设隐藏预设或全局偏好。
4. 目标早于本命时：`allow_converse = false`（默认）返回错误；
   `true` 时按同一公式得到负 `age_months` 与早于本命的推进 TDB
   （逆向三限），不另设逆向推进率。输入非有限、选项非正/非有限或结果
   非有限时返回错误。次限推运 API 不受影响。
5. 本函数只做时间键映射：不生成 `Chart`、角度、宫位、相位或解释文本，
   不处理民用日期、时区/DST 或恒星日换算。调用方需用
   `tt_jd_from_tdb`/`ut1_jd_from_tdb` 把推进 TDB 换算为 TT/UT1，并以本命
   地点和现有宫制构造 `ChartRequest` 后调用 `build_chart`。
6. 本轮不实现 T II（1 个月 = 1 年）、minor/quaternary 推运、三限盘种、
   三限相位范围搜索、三限应用页面、主限或太阳弧；不修改次限时间键、
   推运范围搜索、`Chart`、盘种、输入面板或 LAP。
7. 不改应用界面；截图不变。三套构建零警告、CTest（18/18、19/19、19/19）
   与全部 29 条 LAP 通过；Markdown 链接与 `git diff --check` 通过。

## 来源

- “Tertiary progression（一天代表一月）”与“Quaternary/Minor（一月代表
  一年）”的公开区分参考
  [Astrological progression](https://en.wikipedia.org/wiki/Astrological_progression)；
- T I 使用回归月（`27.321582` 天）、T II 使用“1 个太阴月 = 1 年”的公开
  说明参考
  [Astrodienst Forum Archive: Tertiary progressions](https://www.astro.com/forarch/pdf/1462025728.pdf)；
- Tertiary I 的恒星日/恒星月变体与速率说明参考
  [Progressions in astrology](https://archive.org/download/ProgressionsInAstrology/Progressions%20in%20astrology.pdf)；
- 次限时间键、逆向与范围搜索沿用
  [ADR-0033](0033-western-secondary-progression.md)、
  [ADR-0044](0044-western-converse-progression.md) 与
  [ADR-0068](0068-western-progression-range-search.md)。

实现是本仓库按公开定义自行编写的纯算术时间键，不复制上述资料或任何
第三方代码、数据表、字符串表或资源。

## 后果

- 第三方缺口表中“三限”从“缺”变为“部分（领域时间键）”；其余三限盘种、
  相位搜索、页面与 T II/minor 仍未实现，总计数相应变为“完整 8、部分 12、
  缺 5”“8/25 完整，20/25 有入口”。
- 三限时间键可在后续 ADR 中复用 `build_chart` 或现有流年相位搜索来生成
  三限盘/三限相位搜索；本轮不改变应用界面、菜单、输入面板、LAP 或截图。
- 默认月长与推进率是显式选项；使用恒星月、朔望月或恒星日键的调用方必须
  自行传入，不把某一传统写成唯一口径。
- 本轮只增加核心库纯算术函数与桩测试，不新增星历数据测试或 CTest 目标；
  无数据环境下行为不变。
