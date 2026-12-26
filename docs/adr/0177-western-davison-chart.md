# ADR-0177：西洋戴维森时空盘（Davison Time-Space Midpoint Chart）

- 状态：已接受（2026-12-26）
- 实现状态（2026-12-26）：新增 `DavisonBirth`、`DavisonOptions` 与
  `build_davison_chart`；新增 UT1→TT 与 UT1→TDB 反算；实现两人出生瞬时
  的 UT1 中点与地点的算术/较短弧中点，并在中点时刻与地点重建真实星盘；
  不修改 `Chart`、既有组合盘/关系盘、盘种、界面或 LAP
- 范围：`include/qizheng/time.hpp`、`src/ephemeris/time.cpp`、
  `include/qizheng/davison.hpp`、`src/ephemeris/davison.cpp`、
  `CMakeLists.txt`、`tests/time_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；
  不引入星历数据、依赖、数据文件或 UI 选择器
- 承接：[ADR-0013](0013-utc-ut1-delta-t-and-civil-time-input.md)（UT1/TT/
  TDB 时间尺度）、[ADR-0016](0016-western-astrology-and-chart-menu.md)、
  [ADR-0036](0036-western-composite-domain.md)（组合中点盘）与
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 的“组合盘/时空盘/马盘”
  条目
- 决定：实现真正戴维森盘（uncorrected）的普通时间/空间算术中点；时间
  中点取两侧显式 UT1 的平均，空间取纬度算术平均、经度较短弧平均，再以
  既有 `build_chart` 生成真实星盘；不把大圆中点、中天校正、马盘或界面
  逻辑混入本函数

> 后续扩展：[ADR-0181](0181-western-marks-chart.md) 增加马盘
> （Marks chart）：以一方本命与戴维森关系盘再做一次戴维森中点；本
> ADR 的普通戴维森语义不变。

## 背景

第三方功能缺口表第 10 域“组合盘/时空盘/马盘”原为部分：已有组合中点盘
与关系盘，缺时空盘（戴维森盘）、马盘及其推运变体。公开资料对戴维森盘的
定义是：两人出生时刻的中点与出生地点的中点各取一半，得到“第三张”
真实时刻/地点的星盘；它与把两张本命盘星曜黄经直接取中点的组合盘不同。
时间中点通常先将两人出生时刻换算为世界时（Universal Time）再取平均；
空间经度需处理跨 0°/360°（较短弧），纬度取算术平均。公开资料也把
“大圆中点”作为关系盘变体，把“校正戴维森盘”（使中点中天与组合中天对齐）
作为另一变体；本项目只实现普通时间/空间算术中点的真正戴维森盘。

本仓库的组合盘/关系盘在领域层已经存在，`build_chart` 也能由显式
`ChartRequest` 生成角度、宫头、十曜与相位。戴维森盘的关键是：时间中点
按 UT1 取平均，而 `ChartRequest` 还需要同一瞬时的 TT 与 TDB。此前
`time.hpp` 只有 TDB→TT/UT1 与民用时→各尺度的正向换算，缺少 UT1→TT/TDB
的反算。因此本轮需要先补上时间反算，再在一个独立的星历目标模块中构建
戴维森盘；不能把“平均 TDB/UT1/TT 三个字段”当成时间中点，否则在较长的
出生间隔下会得到尺度不一致的中点。

## 决定

1. 在 `time.hpp`/`time.cpp` 新增：
   - `tt_jd_from_ut1(jd_ut1)`：按 UT1 历日年份处的 GoodStar ΔT 年表求 TT，
     并用 TT 年份再迭代一次；年份须在 1..3000 内，非有限输入、越界或
     结果非有限返回错误；`tyme::JulianDay` 对越界 JD 的异常被捕获并转成
     错误，不向调用方泄漏异常。
   - `tdb_jd_from_ut1(jd_ut1)`：先按上项求 TT，再加
     `tdb_minus_tt_seconds` 级数；校验同上。
   这两个函数属于 `qizheng_ephemeris`，与既有时间反算共享 ΔT 年表与
   TDB−TT 公式；`time_test` 用 1972–2025 与 1312 的公开参考核对。
2. 新增公共头 `include/qizheng/davison.hpp`（命名空间
   `qizheng::western`），声明：
   - `DavisonBirth { double jd_ut1; GeoLocation location; }`：只接受显式
     UT1 瞬时与地点；不接收民用时、时区或 DST；
   - `DavisonOptions { ChartOptions chart_options; }`：决定中点时刻/地点
     下使用的宫制与相位容许度；
   - `build_davison_chart(provider, first, second, options = {})`，实现放在
     `src/ephemeris/davison.cpp`，加入 `qizheng_ephemeris`。
3. 时间与空间中点：
   - `mid_ut1 = 0.5 × first.jd_ut1 + 0.5 × second.jd_ut1`；
   - `mid_tt = tt_jd_from_ut1(mid_ut1)`、
     `mid_tdb = tdb_jd_from_ut1(mid_ut1)`；
   - `mid_latitude = (first.latitude + second.latitude) / 2`；
   - 经度采用与组合盘/独立中点表相同的较短弧中点规则：两侧经度先归一到
     `[0, 360)`，若差值绝对值大于 180° 则从算术平均减 180°，再归一；
     恰差 180° 时取归一化算术平均；
   - 以 `mid_tdb`、`mid_ut1`、`mid_tt`、中点地点和
     `options.chart_options` 构造 `ChartRequest`，调用 `build_chart` 得到
     真实星盘。结果请求即包含中点时刻与地点。
4. 输入只使用两方的 `jd_ut1` 与 `location`；不读取两方已有的 TDB/TT 或
   `ChartOptions`。宫制与相位容许度统一取自 `DavisonOptions`，避免两方
   设置不一致时隐式选边；未显式覆盖时使用 `ChartOptions` 的默认
   Placidus 与默认主相位容许度。
5. 非有限 UT1、地点经度非有限或纬度不在 `(-90, 90)`、UT1 年份越界/
   时间反算失败、provider 失败、宫制/容许度非法或中点地点排盘失败（如
   极区 Placidus）时返回错误；错误带 `davison chart` 上下文。不静默改用
   其他宫制、地点、大圆中点或平均 TDB/UT1/TT。
6. 本轮不实现 UTC/时区/DST 到 UT1 的输入换算、城市库、大圆空间中点、
   校正中天的 Davison 变体、马盘（Marks chart）、戴维森的推运/流年/
   返照变体、解释文本、盘种、界面或 LAP；不修改 `Chart`、组合盘、
   关系盘、既有盘种或 LAP。
7. 不改应用界面；截图不变。三套构建零警告、CTest（18/18、19/19、19/19）
   与全部 29 条 LAP 通过；Markdown 链接与 `git diff --check` 通过。

## 来源

- 戴维森盘是两人出生时刻与地点的中点、并在该真实时刻/地点起盘的公开
  说明，以及“corrected”和普通戴维森盘的区别参考
  [Overview chart types](https://www.astro.com/cgi/xa.cgi/faq/fq_fh_owtype_e.htm)
  与 [Circular charts FAQ](https://www.astro.com/cgi/xa.cgi/faq/fq_fh_round_e.htm)；
- “真正戴维森盘用严格数学平均、关系盘用大圆中点”的公开说明参考
  [Skymates（公开档案）](https://archive.org/stream/Book1964LouisMacNeiceAstrology/Book_1949_Jodie%20%26%20Steven%20Forrest_Skymates_djvu.txt)；
- 时间取 UT 平均、纬度平均、经度沿较短弧（或大圆中点）的公开算法说明
  参考
  [astrology-calculators](https://github.com/fahimafrit/astrology-calculators)
  与 [Composite and Davison charts design notes](https://github.com/teispace/teistro-sdk/blob/main/docs/03-design/western-composites.md)；
- UT1/TT/TDB 与离线 ΔT 年表沿用
  [ADR-0013](0013-utc-ut1-delta-t-and-civil-time-input.md)。

实现是本仓库按公开定义自行编写的 UT1 反算、较短弧经度平均与真实星盘
重建，不复制上述资料或任何第三方代码、数据表、字符串表或资源。

## 后果

- 缺口表第 10 域“组合盘/时空盘/马盘”的说明更新为：已有组合盘、关系盘
  与戴维森时空盘领域 API；马盘、它们的推运变体与页面仍未实现。该域仍为
  “部分”，总计数保持“完整 8、部分 13、缺 4”“8/25 完整，21/25 有入口”。
- `qizheng_ephemeris` 新增 UT1→TT/TDB 反算，可被后续时间/盘种模块复用；
  其越界输入按错误返回，不抛出内部 `tyme` 异常。`qizheng_core` 仍不依赖
  时间换算或星历数据；仅链接 `Qizheng::Core` 时不能调用戴维森盘 API。
- 戴维森盘结果是真实的 `Chart`，因此沿用 `build_chart` 的宫制、相位、
  极区与 provider 边界；调用方需要解释、页面或其他盘种时仍由应用层决定。
- 时间/空间使用普通算术中点，不实现大圆空间中点或校正中天的 Davison
  变体；这两者与马盘保留为后续领域决定。新增测试放在既有的
  `time_test` 与 `chart_jpl_test`，不改变 CTest 目标数与 18/19/19 计数。
- 本轮不改变应用界面、菜单、输入面板、LAP 或截图；戴维森盘页面与输入
  控件仍未实现。
