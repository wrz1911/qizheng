# ADR-0162：西洋小限（Profections）领域

- 状态：已接受（2026-12-26）
- 实现状态（2026-12-26）：新增 `ProfectionRuler`、
  `ProfectionDirection`、`ProfectionOptions`、`ProfectionPeriod`、
   `ProfectionResult`、`profection_at` 与 `profection_ruler_name`；
  实现年度与月度小限、可选起点、顺/逆计数方向；不修改 `Chart`、相位、
  应用界面、LAP 或截图
- 后续扩展：[ADR-0168](0168-western-profections-daily.md) 增加每月份
  十二等分的日度层；[ADR-0198](0198-western-medieval-profections.md)
  增加中世纪连续度数小限（独立函数；每年 30° 连续推进，不改变本 ADR
  的整宫年/月/日行为）；[ADR-0205](0205-western-profections-thirteen-divisions.md)
  增加可选十三等分月/日（默认十二等分不变）；
  [ADR-0209](0209-western-solar-profections.md) 增加独立太阳返照年/
  太阳 30° 月（不改变本 ADR 的固定回归年模型）；年度与月度语义不变
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`；不引入星历、依赖、数据、盘种结构或 UI 选择器
- 承接：[ADR-0016](0016-western-astrology-and-chart-menu.md)、
  [ADR-0033](0033-western-secondary-progression.md)（固定回归年约定）
  与 [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 的“小限”条目
- 决定：只实现年度与月度小限的独立领域 API，采用整宫计数；年界按
  本命 TDB 与可覆写的固定回归年计算，月度按十二等分；本 ADR 当时不实现
  日度/时度、中世纪小限或太阳返照边界；日度由后续 ADR-0168 追加

## 背景

缺口对照把小限列为缺失，并特别说明七政小限属于另一体系，不能与西洋
Profections 混算。公开传统规则中，小限以本命起点（通常是上升）所在的
星座为第一宫：出生至第一年末为第一宫，之后每完成一年前进一宫，十二
年循环；每完成一个月再前进一宫。公开资料也记录了从其他起点（如日、
月、中天、阿拉伯点）起算的做法。

公开资料对月度小限有不同口径：有按太阳返照后逐 30° 的太阳度分区，
有将回归年等分十二份，也有将回归年等分十三份；Ptolemy 等文献还记载了
日度小限。传统通例通常以顺行多年；逆时针/逆向计数属于需要显式说明的
研究选项。

本项目已有固定的回归年约定（`year_days = 365.2422`，见 ADR-0033 与法达
领域），但没有太阳返照小限、日度小限或中世纪小限的基础设施。为避免在
本轮混入未确认的太阳返照边界和多种历史月制，先交付可验证的年度＋月度
小限核心，并让起点、年长与计数方向都成为显式选项。

## 决定

1. 新增 `ProfectionRuler`（太阳、月亮、水星、金星、火星、木星、土星）、
   `ProfectionDirection`（`Direct` / `Converse`）、
   `ProfectionOptions`、`ProfectionPeriod`、`ProfectionResult`、
   `profection_at` 与 `profection_ruler_name`。
   `profection_ruler_name` 返回七颗古典行星的中文名，未知枚举值为空。
2. 以 `chart.request.jd_tdb` 为本命时刻，目标时刻为显式 TDB：
   `age_years = (target_jd_tdb - natal_jd_tdb) / year_days`；完成年数为
   年龄的整数年。年龄 0 对应出生至第一年末，之后每完成一年前进一个
   星座；`year_days` 默认 365.2422，可由调用方覆盖。年界明确定义为
   `natal_jd_tdb + n * year_days`，不使用太阳返照时刻或民用生日。
3. 小限按整宫计数，不使用本命盘已有的分宫宫头。起点默认为本命上升点，
   也可由 `origin_longitude_deg` 显式传入任意黄经；结果先归一到
   `[0, 360)`，再取起点所在星座。起点所在星座为第一宫，之后沿计数方向
   每宫一个星座。`house` 是从起点沿所选计数方向数的 1..12 序号；默认
   顺行且起点为上升时，它等同于整宫制宫号。
4. 一年等分为十二个月，`month_index` 为 0..11；月份 0 使用当年小限
   星座，之后每月前进一个星座。年、月周期都返回星座、传统守护星、
   `house` 与起止 TDB。`Direct` 时在起点星座上顺行加年数或月数，
   `Converse` 时逆行减年数或月数；`house` 仍按计数方向的序数报告。
   公开传统通例为顺行；`Converse` 是显式研究选项，不是默认。
5. 年主／月主采用传统星座守护关系：白羊与天蝎为火星，金牛与天秤为
   金星，双子与处女为水星，巨蟹为月亮，狮子为太阳，射手与双鱼为木星，
   摩羯与水瓶为土星。不提供现代外行星守护选项。
6. 输入校验：`year_days` 正有限；方向与起点为合法值；本命与目标 TDB
   有限；目标不早于本命；未提供起点时上升点必须有限；提供起点时黄经
   必须有限；年龄达到 `2^53` 年时返回“过大”错误，避免整数转换溢出。
   错误显式返回，不静默选择起点、宫位或方向。
7. 本函数只读取本命 TDB 与起点黄经（默认上升点），不调用星历、不修改
   `Chart`、不写入相位、现有宫位表、盘种、界面或 LAP；不计算时度小限、
   太阳返照小限、其他月度口径、外行星守护或中世纪小限。日度小限由
   ADR-0168 以每月份十二等分追加，不改变本 ADR 的年度/月度语义。
8. 测试：
   - 桩盘以 `Asc=100°`（巨蟹）核对年龄 0–13 的年度星座、宫序与守护星
     循环，以及历次 `year`/`month` 的起止 TDB；
   - 核对年龄 0 年内 12 个月度星座、宫序、守护星与首尾月界，覆盖
     月初/年末边界；核对自定义起点（白羊、归一化的双鱼）、顺/逆方向、
     自定义年长与缺少上升点但提供显式起点；
   - 错误路径覆盖早于本命、非有限本命/目标、零或非有限 `year_days`、
     非法方向、非有限起点、过大年龄与缺少有限上升点；
   - 真实 DE440s 本命盘核对出生点、一周年、自定义太阳起点、逆行的
     前一行星与早于本命错误。
9. 不改应用界面；截图不变。三套构建零警告、CTest（18/18、19/19、19/19）
   与全部 29 条 LAP 通过；Markdown 链接与 `git diff --check` 通过。

## 后果

- 领域层现在可以直接从本命盘求目标时刻的年度与月度小限，且起点、年长
  与计数方向都显式可见；默认口径与七政小限完全分离，不会误用七政小限
  的宫位或算法。
- 本轮采用固定回归年与等分十二月的口径，尚不能代表太阳返照年界或
  其他历史月制；后续若加入太阳返照/月度口径，应以新的 ADR 或显式扩展
  提供，不改变本 ADR 的已有默认语义。

## 来源与边界

- 年/月小限的年龄 0 起算、整宫进一宫、可选起点与月度章节的公开整理
  参考 [Hellenistic timing techniques](https://github.com/zodiacs-org/engine/blob/main/docs/timing-hellenistic.md)
  中引用的 Vettius Valens、al-Bīrūnī 与 Ptolemy 传统，以及
  [Annual profections 说明](https://yourhearth.org/tag/timing-techniques/)
  对年龄 0 与第一宫的整理；本仓库只按这些公开规则自行实现，不复制其
  代码、数据表、字符串表或资源。
- 年度边界采用本仓库既有的固定回归年约定（参见
  [ADR-0033](0033-western-secondary-progression.md) 与法达 ADR-0161）。
- 月度采用回归年十二等分，是明确的算术约定；太阳逐宫月份、十三等分、
  固定 28 天月与日度小限未在本轮实现，不能把本 ADR 视为这些口径的
  完整实现。
- 逆行的计数方向是本项目的显式研究选项；公开传统通例为顺行，本 ADR
  不把逆向计数称为唯一传统。整宫计数与守护星关系沿用公开传统占星定义，
  不复制任何软件的代码、数据或资源。
