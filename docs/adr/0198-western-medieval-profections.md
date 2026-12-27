# ADR-0198：西洋中世纪小限（连续度数小限）

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：新增 `MedievalProfectionOptions`、
  `MedievalProfectionResult` 与 `medieval_profection_at`；实现位于
  `qizheng::western` 核心库；不修改既有整宫小限、`Chart`、应用界面、
  LAP 或截图
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、`docs/WESTERN.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增星历、
  数据文件、依赖或页面
- 承接：[ADR-0162](0162-western-profections.md) 的年度/月度小限、
  [ADR-0168](0168-western-profections-daily.md) 的日度小限、
  [ADR-0033](0033-western-secondary-progression.md) 的固定回归年约定，
  以及 [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 16 域“中世纪小限”
- 决定：新增每年 30° 的连续度数小限，默认以本命上升为起点；年主仍按
  完成整年处的整宫星座给出；不改变整宫小限或 Chart

## 背景

[第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 16 域“中世纪小限”原为
缺，备注“无中世纪小限盘”。既有 `profection_at` 只实现每年跳一宫的
整宫小限（年/月/日），ADR-0162 明确把中世纪小限留作后续。

公开资料把中世纪/波斯度数小限与希腊星座小限区分如下：

- 星座小限每年离散跳一宫；中世纪度数小限每年连续推进 30°；
- 典型算例：本命上升双鱼 15°，12.5 岁时的推进上升为白羊 0°；
- 年主仍由完成整年处的整宫星座决定：上例 12.5 岁时年主仍是双鱼宫主
  木星，不因推进上升已进入白羊而改变；
- 推进对象以上升为主，也可扩展至其他行星、四轴点或希腊点；
- 该法主要用于确定连续推进与某个本命星体/点的精确相位时刻；本轮先
  实现推进位置与年主，不实现精确相位搜索。

## 决定

1. 新增 `MedievalProfectionOptions`（`year_days`、可选
   `origin_longitude_deg`、`ProfectionDirection`）与
   `MedievalProfectionResult`（出生/目标 TDB、年龄、完成年数、起点与
   起点星座、方向、累计位移、推进黄经与推进星座、年主星座与守护星）。
2. `medieval_profection_at(chart, target_jd_tdb, options = {})`：
   - `age_years = (target - natal) / year_days`，`year_days` 默认
     365.2422；
   - `shift_deg = 30 × age_years`，`Converse` 时为负；不取模，允许调用方
     用它旋转其他本命点；
   - 起点默认本命上升，也可显式给出任意黄经；与整宫小限不同，本函数
     使用起点的**完整度数**；
   - `progressed_longitude_deg` 为起点加位移后归一到 `[0, 360)`；距 0°
     不足 `1e-9°` 的结果按 0° 处理，以吸收儒略日基点相减产生的浮点
     边界误差；
   - 完成年数按 `natal + n * year_days` 的年界计算，与既有小限一致；
   - `year_sign` 是起点星座按完成年数（或逆行）前进得到的整宫星座，
     `year_ruler` 是其传统守护星；连续推进在年内进入下一星座时年主不变。
3. 公开传统通例为顺行；`Converse` 作为显式研究选项保留，默认不使用。
   年主守护星沿用既有七古典行星映射，不外推现代外行星守护。
4. 保留 `profection_at` 的整宫年/月/日行为不变；本函数是独立的连续
   度数小限，不返回整宫 house、月/日小限或太阳返照边界。
5. 本轮不实现：推进点与本命星体的精确相位搜索、整盘旋转点列表、其他
   起始点体系、太阳返照年界/月界、时度/月分十三等分等历史变体、
   `Chart` 接入、应用页面或 LAP。调用方可使用 `shift_deg` 旋转任意
   黄经，或结合既有相位工具自行求相位。
6. 校验：`year_days` 正有限；方向合法；本命与目标 TDB 有限；目标不早于
   本命；起点有限（缺省时需要有限上升）；年龄达到 `2^53` 年时报错；
   错误带 `medieval profection` 上下文。

## 依据

- “从星座小限到度数小限：小限法的传承与发展”梳理了奥马尔·塔巴里、
  阿布·马沙尔以来的波斯-中世纪每年 30° 连续推进、岁主星保留与相位
  定时用途，并给出双鱼 15°、12.5 岁到白羊 0° 的说明：
  <https://sectastrology.com/degree_profections/>；
- 连续（中世纪）小限“30 degrees per year”的公开实现说明：
  <https://astrology-api.io/p/profections>；
- 波斯度数小限的 30° 速率与算例另见 Seven Stars Astrology：
  <https://sevenstarsastrology.com/astrological-predictive-techniques-5-persian-degree-based-style-profections/>；
- 年龄起算、固定回归年、整宫年主映射与顺/逆选项沿用
  [ADR-0162](0162-western-profections.md)、
  [ADR-0168](0168-western-profections-daily.md) 与
  [ADR-0033](0033-western-secondary-progression.md)；
- 本仓库只按公开规则自行编码，不复制第三方的代码、数据表、字符串表
  或资源。

## 验证

- `qizheng.western` 桩盘以 `Asc=100°`（巨蟹 10°）核对：
  - 出生时年龄 0、位移 0、推进黄经 100°、年主巨蟹/月亮；
  - 半年时位移 15°、推进巨蟹 25°、完成年数 0、年主仍巨蟹/月亮；
  - 一周年时位移 30°、推进狮子 10°、完成年数 1、年主狮子/太阳；
  - 双鱼 15°、12.5 岁算例：位移 375°、推进白羊 0°、完成年数 12、
    年主仍双鱼/木星；
  - 自定义起点、自定义年长、逆行、整年年界前后、缺上升但提供显式
    起点，以及错误路径（早于本命、非有限输入、非法选项/方向、过大
    年龄与缺上升）。
- `qizheng.chart_jpl` 用真实 DE440s 本命盘核对出生、一周年与 12.5 年
  的连续位置，并与既有整宫小限的年主星座/守护星对照；
- 不调用星历、不改变 `Chart` 或现有整宫小限；三套构建零警告、CTest
  （18/18、19/19、19/19）与全部 29 条 LAP 通过，本地 Markdown 链接
  无缺失，应用界面与截图未改动。

## 后续

- 精确推进相位搜索由
  [ADR-0238](0238-western-medieval-profection-aspects.md) 的
  `medieval_profection_aspects` 提供；本 ADR 的推进位置与年主规则不变。
- 整盘旋转点列表由
  [ADR-0239](0239-western-medieval-profection-points.md) 的
  `medieval_profection_points` 提供；本 ADR 的推进位置与年主规则不变。
