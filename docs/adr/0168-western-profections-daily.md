# ADR-0168：西洋小限日度（每月份十二等分）

- 状态：已接受（2026-12-26）
- 实现状态（2026-12-26）：扩展 `ProfectionResult`（新增 `day_index`、
  `day`）并让 `profection_at` 计算日度小限；不新增函数、不修改 `Chart`、
  既有相位表、应用界面、LAP 或截图
- 后续扩展：[ADR-0198](0198-western-medieval-profections.md) 增加中世纪
  连续度数小限；[ADR-0205](0205-western-profections-thirteen-divisions.md)
  增加可选十三等分月/日，默认十二等分日度结果不变
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`；不引入星历、依赖、数据文件、盘种结构或 UI 选择器
- 承接：[ADR-0162](0162-western-profections.md)（年度/月度小限）、
  [ADR-0033](0033-western-secondary-progression.md)（固定回归年约定）
  与 [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 的“小限”条目
- 决定：把既有固定回归年的每个月再等分为十二份，作为日度小限；日度从
  该月小限星座起每份前进一宫；不采用太阳返照月长、一日一宫或月分
  十三等分的变体

## 背景

小限按年、月与更小时间层推进。公开资料记录了多种日度小限做法：一种
把一段月度区间分为十二份，每份平均约 2.5 天；另有每日一宫的做法，
以及早期近代手册将日度月分成十三等分的做法。不同做法对月长、每月
起算与重置点的定义并不相同。

ADR-0162 已把年度与月度小限定义为：固定回归年、整宫计数、十二等分月
度，不使用太阳返照。为了让新增日度层与已有月度层严格一致，本轮选择
“每个月再等分十二份”的算术模型。这样日度小限的十二份正好覆盖该月，
月界和年界仍是 ADR-0162 的固定边界；它不代表太阳返照或逐宫月份口径。

## 决定

1. `ProfectionResult` 在原有 `year`/`month` 之后追加 `day_index`
   （0..11）与 `day`（`ProfectionPeriod`）。`profection_at` 仍返回同一
   结果类型，调用方无需改用新函数；年度与月度字段的语义不变。
2. 一个月度周期继续采用 `month_length = year_days / 12`；日度周期为
   `day_length = month_length / 12 = year_days / 144`。月内第
   `d` 份的区间为 `month_start + d * day_length` 到
   `month_start + (d + 1) * day_length`，最后一份的终点取 `month_end`。
3. 日度星座从该月的小限星座起，沿所选 `ProfectionDirection` 每份前进
   一宫；`day.house` 仍是自起点沿计数方向数的 1..12 序号，日主沿用
   该星座的传统七古典守护星。顺行与逆行都由同一 `profected_sign`
   序列处理，不另设方向。
4. 目标时刻恰在月份边界时，`month_index` 指向新月，`day_index = 0`，
   日度星座等于该月小限星座；恰在日度边界时，归入后一份。目标早于本命、
   非有限时间、非法方向、起点或年龄过大等错误仍由原有校验返回。
5. 本函数不调用星历、不修改 `Chart`、不写入相位表、宫位表、盘种、界面
   或 LAP；日度只使用本命 TDB、目标 TDB、`year_days` 与起点信息。
6. 本 ADR 不实现：太阳返照年界/月界、太阳逐宫月份、Vettius Valens 式
   一日一宫、月分十三等分、时度/更细层级、其他历史月制、外行星守护、
   中世纪小限、盘面显示或 LAP。上述变体应另行设计，不能把本 ADR 视为
   全部日度传统。
7. 测试：
   - 桩盘核对年度/月度边界处 `day_index = 0` 且日度等于当月星座；
   - 核对年龄 0 内十二份日度小限的星座、守护星、宫序与起止 TDB，
     覆盖日界、月界与年界；
   - 核对顺行与逆行的日度符号、自定义起点与缺少上升点时使用显式起点；
   - 真实 DE440s 本命盘核对出生、日度、一周年、自定义太阳起点与逆行的
     日度字段；
   - 错误路径沿用原有小限校验。
8. 不改应用界面；截图不变。三套构建零警告、CTest（18/18、19/19、19/19）
   与全部 29 条 LAP 通过；Markdown 链接与 `git diff --check` 通过。

## 后果

- 领域层现在可在同一目标时刻同时返回年、月、日三层小限，且日度与既有
  固定年长、整宫计数、顺/逆方向和起点规则保持一致。
- 缺口表中的“小限”仍为“部分”：年度、月度与每月份十二等分的日度已
  实现，但时度、其他日度法、太阳返照年界/月界与中世纪小限仍未实现；
  本轮不改变 25 域总体计数。

## 来源与边界

- 日度小限存在不同传统口径：把月度区间分为十二份（平均约 2.5 天）、
  每日一宫与月分十三等分的做法，可参见公开讨论
  [Medieval Forecasting Methods](https://forum.jcremers.com/index.php/topic,399.msg3745.html)、
  [Monthly and Daily Profections Based on the SR Month Length](https://forum.jcremers.com/index.php/topic,395.msg2805.html)
  及 Regiomontanus 的
  [Tabulae directionum profectionumque](https://sourcelibrary.org/book/ioannis-de-monteregio-tabulae-directionum-profectionumque-regiomontanus/page/69b64fac18b87551bfc96b32)
  公开页。本仓库只采用“固定回归年的每月份十二等分”这一种算术模型，
  不把其他口径混入结果，也不复制其代码、数据表、字符串表或资源。
- 年度/月度定义、固定回归年约定与整宫计数沿用
  [ADR-0162](0162-western-profections.md) 与
  [ADR-0033](0033-western-secondary-progression.md)；不新增星历、依赖、
  数据文件或第三方数据。
