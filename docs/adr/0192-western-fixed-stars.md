# ADR-0192：西洋固定恒星表与视位置/合相接触

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：新增 `FixedStar`（60 颗）、
  `FixedStarDefinition`、`FixedStarPosition`、
  `FixedStarContactOptions`、`FixedStarContact`、`FixedStarContactSet`、
  `fixed_star_catalog`、`fixed_star_name`、`fixed_star_designation`、
  `fixed_star_position` 与 `fixed_star_contacts`；数据为 BSC5 子集；
  实现属于 `qizheng_ephemeris`；不修改 `Chart`、既有相位表、盘种、
  应用界面、LAP 或截图
- 后续扩展：[ADR-0206](0206-western-fixed-star-rise-set.md) 增加固定恒星
  每日升落/上下中天；[ADR-0207](0207-western-fixed-star-aspects.md) 增加
  固定恒星黄经相位（含合相，保留本 ADR 的合相接触入口）；
  [ADR-0208](0208-western-fixed-star-pair-aspects.md) 增加恒星之间黄经相位
- 范围：新增 `include/qizheng/western_stars.hpp`、
  `src/ephemeris/western_stars.cpp`、`src/fixed_stars.inc`；
  修改 `src/ephemeris/reduction.hpp`/`.cpp`、`CMakeLists.txt`、
  `tests/chart_jpl_test.cpp`、`docs/WESTERN.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`、`NOTICE.md`；
  不引入星历数据文件、依赖、盘种结构或 UI 选择器
- 承接：[ADR-0160](0160-western-chart-midpoints.md)（十曜、上升、中天
  十二锚点）、[ADR-0164](0164-western-antiscia-declination.md)
  （`ChartPoint` 与十二锚点位置）、[ADR-0016](0016-western-astrology-and-chart-menu.md)
  与 [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 20 域“恒星”
- 决定：从公开 BSC5 星表取 60 颗传统明星，建立本库自己的固定星表；
  视位置含自行运动、周年光行差、岁差与章动；先实现黄经合相接触，
  不接入盘面或恒星环

## 背景

[第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 20 域把“恒星”列为缺失，
并注明现有二十八宿距星不是这一项。现有 `mansion_star_position` 只处理
二十八宿距星，返回日期真赤道位置；本仓库还没有面向西洋占星的通用
固定恒星表、恒星黄道位置或恒星与盘点的接触 API。

公开可用星表方面，Yale Bright Star Catalogue, 5th Revised Ed.（BSC5，
Hoffleit & Warren）提供 9,110 条记录，含 J2000 赤经/赤纬、自行运动与
视星等；HEASARC 的 `heasarc_bsc5p` 镜像以公开数据发布（要求引用，
无再分发限制）。本仓库不复制任何第三方软件的 134 星表，也不把
第三方星表当作数值验收真值；而是从 BSC5 自行选取 60 颗传统明星并保留
其 HR 编号、J2000 坐标、自行运动与视星等，作为本库自己的固定星表。

现有归约管线（`src/ephemeris/reduction.cpp`）已提供 IAU 2006 岁差、
IAU 2000B 章动、周年光行差与太阳引力偏折辅助；`mansion_star_position`
采用 J2000 位置 + 线性自行 + 岁差/章动（不含周年光行差）。本轮新增
内部 `detail::apparent_star_of_date`，对恒星方向应用周年光行差后再作
岁差/章动与黄道转换，使恒星位置与星体视位置采用同一套天文归约。

固定恒星在占星中的常见用法是与行星或角度在黄经上合相；其他相位、
恒星之间的相位、恒星黄纬、恒星升落与恒星环属于后续扩展。为了避免
把不同口径混成一个无法解释的默认值，本轮只实现黄经合相接触。

## 决定

1. 新增 `FixedStar` 枚举，共 60 颗，按英文常用名排序：
   Achernar、Acubens、Adhara、Alcyone、Aldebaran、Algenib、Algol、
   Alhena、Alioth、Alkaid、Alphard、Alpheratz、Altair、Aludra、
   Antares、Arcturus、Bellatrix、Betelgeuse、Canopus、Capella、Caph、
   Deneb、Deneb Algedi、Deneb Kaitos、Denebola、Dubhe、Elnath、
   Fomalhaut、Gomeisa、Hamal、Kaus Australis、Kochab、Megrez、Menkar、
   Merak、Mirach、Mirfak、Mirzam、Nashira、Nunki、Phecda、Polaris、
   Pollux、Procyon、Regulus、Rigel、Sadalmelik、Sadalsuud、Saiph、
   Scheat、Schedar、Shaula、Sheratan、Sirius、Spica、Vega、Vindemiatrix、
   Wezen、Zosma、Zubeneschamali；`kFixedStarCount` 等于枚举中的哨兵前
   数量。
2. `FixedStarDefinition` 保存星、英文名、Bayer 缩写（BSC5 `alt_name`
   去掉 Flamsteed 前缀）、HR 编号、J2000 RA/Dec（度）、
   `pm_ra_arcsec_per_year`（μα*，已含 cos δ）、
   `pm_dec_arcsec_per_year` 与视星等；`fixed_star_catalog()` 返回完整
   60 项，`fixed_star_name`/`fixed_star_designation` 返回名称与 Bayer
   缩写，未知枚举值为空。
3. `FixedStarPosition` 保存日期真赤道 RA/Dec 与日期真黄道黄经/黄纬。
   `fixed_star_position(provider, star, jd_tdb)` 的计算为：
   - 从 BSC5 的 J2000 赤道坐标构造 ICRS 单位向量；
   - 用东/北基向量与线性自行运动到目标时刻（不含径向速度引起的透视
     加速）；
   - 经 `detail::apparent_star_of_date` 应用周年光行差（provider 的
     地球速度与日地距离）、IAU 2006 岁差、IAU 2000B 章动与框架偏差；
   - 换算为真赤道 RA/Dec 与真黄道黄经/黄纬（热带黄道口径）。
   恒星视为无穷远，不做光行时、视差与太阳引力偏折。
4. 新增 `FixedStarContactOptions`（`orb_deg` 默认 1.0°，须有限且非负）、
   `FixedStarContact` 与 `FixedStarContactSet`。
   `fixed_star_contacts(provider, chart, options)` 以
   `chart.request.jd_tdb` 的恒星视黄经，与十曜、上升、中天的黄经逐一
   比较圆周角距，小于等于 `orb_deg` 时报告接触；结果按恒星枚举序、
   再按 `ChartPoint` 枚举序排列。
5. 只读取 `Chart::request.jd_tdb`、十曜黄经与上升/中天黄经；不读取
   黄纬、宫头、地点、相位表或地球定向，不修改 `Chart`。十曜须齐全且
   黄经有限、上升/中天须有限；恒星枚举非法、时间非有限、provider
   失败、`orb_deg` 非有限或为负，或缺失/非有限星体与角度时返回错误。
6. 不实现：更多恒星或完整 BSC5、恒星之间的相位、非合相相位、黄纬
   接触、恒星升落/中天、视差/引力偏折/透视加速/历元以外的自行模型、
   恒星环界面、页面或 LAP。

## 边界

- 数据选取是项目自定的 60 颗传统明星，不是完整 BSC5，也不是任何
  第三方软件的星表；J2000 坐标、自行与视星等保留 BSC5 数值精度，
  只把 `alt_name` 的 Flamsteed 前缀去掉。
- 自行运动采用线性模型（365.25 天/年），对高自行恒星的极长跨度会
  偏离真实轨迹；当前不提供透视加速修正。
- 视位置含周年光行差，因此与只做岁差/章动的星表或软件可能相差
  约 20″ 以内；本库不声称与任何第三方数值一致。太阳引力偏折与
  视差未计入（对一般恒星影响很小，但靠近太阳时并非严格为零）。
- 接触只看黄经合相，默认 1° 是项目入口约定，不是传统统一常数；
  不提供其他相位的容许度选项，也不判断黄纬或落宫。

## 验证

1. 星表：核对 60 项、枚举顺序、名字按字典序、HR 唯一、坐标/自行/
   星等范围；核对 Sirius（HR 2491）、Regulus（HR 3982）、
   Vega（HR 7001）与 Spica（HR 5056）的已知 J2000 值；未知枚举返回空。
2. 星位：真实 DE440s 核对 Regulus、Spica、Aldebaran、Antares、
   Fomalhaut 在 J2000 的公开黄经/黄纬（容差 0.03°/0.02°），
   J2000 赤道坐标与 BSC5 接近；核对 kJd 时 Regulus、Spica、Sirius、
   Vega 的视黄经；非法枚举、非有限时间与 provider 失败返回错误。
3. 接触：以 Regulus、Spica 的真实星位构造本命锚点，核对默认 1°、
   2°、0.25° 三组接触与独立枚举一致；覆盖外行星（天王星）与上升/
   中天锚点、排序、orb 显示；负/非有限 orb、缺曜、非有限黄经/上升/
   中天/本命时间与 provider 失败返回错误。
4. 三套构建零警告、CTest（18/18、19/19、19/19）、全部 29 条 LAP、
   本地 Markdown 链接与 `git diff --check` 均通过。

## 来源

- Yale Bright Star Catalogue, 5th Revised Ed.（BSC5），Hoffleit & Warren；
  镜像与字段说明见
  [HEASARC Bright Star Catalog](https://heasarc.gsfc.nasa.gov/W3Browse/star-catalog/bsc5p.html)；
  本仓库使用其中 60 颗传统明星的 J2000 坐标、自行运动与视星等，
  原表要求引用；派生 C++ 表见 `src/fixed_stars.inc`，来源与修改记录见
  [NOTICE.md](../../NOTICE.md)；
- 岁差/章动/光行差归约沿用本仓库现有的 IAU 2006 F-W 岁差、tyme4cpp
  IAU 2000B 章动与既有周年光行差实现（见
  [NOTICE.md](../../NOTICE.md) 的 ERFA/tyme 条目）；
- 本仓库只按公开星表与公开天文归约自行编码，不复制第三方软件的
  134 星表、代码或资源。

## 后续

- `fixed_star_position` 的日期真黄道/真春分点视黄经由
  [ADR-0227](0227-western-ephemeris-accidental-dignities.md) 的
  `accidental_dignities_with_ephemeris` 复用于 Regulus、Spica、Algol
  的偶然尊贵合相；本 ADR 的目录、位置与接触接口不变。
