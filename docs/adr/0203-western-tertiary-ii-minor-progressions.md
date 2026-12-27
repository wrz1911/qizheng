# ADR-0203：西洋 T II/minor 推运时间键与推运盘

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：新增 `TertiaryIIProgressionOptions`、
  `TertiaryIIProgressionMoment`、`tertiary_ii_progression_moment`、
  `TertiaryIIProgressionChart` 与
  `build_tertiary_ii_progression_chart`；时间键位于 `qizheng_core`，
  推运盘位于 `qizheng_ephemeris`；不修改 `Chart`、既有 T I/次限/相位/
  盘种、应用界面、LAP 或截图
- 范围：`include/qizheng/western.hpp`、
  `include/qizheng/western_progressions.hpp`、`src/western.cpp`、
  `src/ephemeris/western_progressions.cpp`、`tests/western_test.cpp`、
  `tests/chart_jpl_test.cpp`、`docs/WESTERN.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增星历、
  数据文件、依赖或页面
- 承接：[ADR-0175](0175-western-tertiary-progression-time-key.md) 的
  T I 时间键、[ADR-0193](0193-western-progression-charts.md) 的推运盘
  构建，以及 [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 5 域“三限”
  的 T II/minor 缺口
- 决定：实现“一月代表一年”的 T II/minor 时间键与推运盘；把 T II 与
  minor/quaternary 视为同一时间键的不同公开命名，月长与年长显式可覆盖

## 背景

[第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 5 域已有三限 T I（1 天 =
1 月）时间键、相位范围搜索与推运盘，但没有 T II/minor（1 个月 = 1 年）。
公开资料中：

- T I 为“一天代表一个太阴月”；
- T II 常被描述为“一个朔望月代表一年”（部分资料用恒星月或恒星年）；
- minor/quaternary 也被描述为“一个太阴月代表一年”。

不同资料对“月”与“年”的具体长度、月相种类及是否以整年计算存在差异，
因此本实现把月长与年长都做成显式选项，不宣称只有一个月长口径。

## 决定

1. 新增 `TertiaryIIProgressionOptions`：
   - `month_days` 默认 `29.530588`（朔望月）TDB 天；
   - `year_days` 默认 `365.2422`（回归年）TDB 天；
   - `allow_converse` 默认 `false`；两者须有限且大于 0。
2. 新增 `TertiaryIIProgressionMoment` 与
   `tertiary_ii_progression_moment`：
   - `age_years = (target_jd_tdb - natal_jd_tdb) / year_days`；
   - `progressed_jd_tdb = natal_jd_tdb + age_years * month_days`；
   - 结果保存本命/目标/推进 TDB 与 `age_years`。
3. 目标等於本命时 `age_years = 0`、推进时刻等于本命；目标早于本命且
   `allow_converse=false` 时返回错误；`allow_converse=true` 时得到负年龄
   与早于本命的推进 TDB。输入非有限、选项非正/非有限或结果非有限时返回
   错误；错误带 `T II progression` 上下文。
4. 新增 `TertiaryIIProgressionChart` 与
   `build_tertiary_ii_progression_chart`：
   - 先用 `tertiary_ii_progression_moment` 求时间键；
   - 年龄为 0 时沿用本命请求的 UT1/TT，否则由推进 TDB 反算 UT1/TT；
   - 以推进 TDB、UT1/TT、本命地点与本命 `ChartOptions` 调用
     `build_chart`；结果保存 `moment` 与完整 `Chart`；只读取
     `natal.request`，不读取本命算出的星体/宫头/相位，不修改 `natal`；
   - 目标非有限、时间键错误、UT1/TT 计算失败、provider 失败或排盘失败
     时返回错误，错误带 `tertiary II progression chart` 上下文。
5. 只提供时间键与推运盘；不实现 T II/minor 相位范围搜索、整年舍入、
   应用三限盘/页面、T II 风格的角度特殊规则、解释文本或地点/选项覆盖。
   T I、次限、太阳弧、返照、主限与既有盘种不变。

## 依据

- T I 与 quaternary/minor 的“一天/一年”和“一月/一年”时间键定义参考
  [Astrological progression](https://en.wikipedia.org/wiki/Astrological_progression)；
- T II 使用朔望月代表一年的公开说明参考
  [AstroWiki: Tertiary Progression](https://www.astro.com/wiki/astrowiki-en/index.php?title=Tertiary_Progression)；
- T II/minor 采用恒星月、恒星年或其他月长/年长的变体参考
  [Progressions in Astrology](https://archive.org/download/ProgressionsInAstrology/Progressions%20in%20astrology.pdf)
  与
  [Considerations 关于推运的讨论](http://www.archive.org/download/considerations-21-1/considerations-11-4_text.pdf)；
  本仓库只按公开时间键关系自行实现，不复制表格、示例、数据或软件；
- 推运盘的 UT1/TT 反算、本命地点与 `ChartOptions` 继承沿用
  [ADR-0193](0193-western-progression-charts.md) 的既有口径；
  回归年 `365.2422` 与 T I/次限默认常量一致。

## 验证

- `qizheng.western` 桩测试覆盖：
  - 零年龄与 10 年目标：`age_years = 10`、推进 TDB = 本命 +
    `10 × 29.530588`；
  - 半年龄与自定义月长/年长（恒星月 27.321582、恒星年 365.25636）；
  - 目标早于本命的默认错误与 `allow_converse=true` 时负年龄/提前推进；
  - 非有限本命/目标、零或负或非有限月长/年长、结果溢出错误。
- `qizheng.chart_jpl` 用真实 DE440s 与北京 `Chart` 核对：
  - 默认 T II 推运盘的年龄、推进 TDB、UT1/TT 反算、请求地点/宫制/
    容许度继承，与直接 `build_chart` 的完整盘逐项一致；
  - 零年龄盘复现本命盘与 UT1/TT；
  - 逆向推运与自定义月长盘的推进 TDB 与直接重建一致；
  - 目标非有限、非法选项与 provider 失败的错误路径。
- 三套构建零警告、CTest（18/18、19/19、19/19）与全部 29 条 LAP 通过；
  本地 Markdown 链接无缺失，应用界面与截图未改动。

## 后果

- 第 5 域“三限”在 T I 之外新增 T II/minor 时间键与推运盘；仍为“部分”，
  因为 T II 相位搜索、应用三限盘/页面与更多时间键变体未实现；25 域总体
  计数保持 **完整 8、部分 17、缺 0**；
- 既有 T I、次限、相位、盘种、应用界面与 29 条 LAP 不受影响；
- 后续如需 T II 相位搜索或页面，可在本时间键上扩展；不得把本实现宣称为
  完整的 T II/minor 推运体系。

## 来源与边界

本 ADR 只使用公开推运时间键概念与本仓库既有时间/盘构建口径。没有引入
新的第三方星历、数据表、表格、示例或运行时依赖；不声称与任何商业软件的
T II/minor 月长、日期舍入、页面或相位搜索一致。
