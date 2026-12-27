# ADR-0205：西洋小限十三等分月/日

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：新增 `ProfectionDivision`、
  `ProfectionOptions::division` 与 `ProfectionResult::division`；扩展现有
  `profection_at` 支持十三等分月/日；不新增函数、不修改 `Chart`、既有
  十二等分行为、相位、盘种、应用界面、LAP 或截图
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`；不新增星历、数据文件、依赖或页面
- 承接：[ADR-0162](0162-western-profections.md) 的年度/月度小限、
  [ADR-0168](0168-western-profections-daily.md) 的每月份十二等分日度，以及
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 12 域“小限”的其他
  日度法缺口
- 决定：在既有固定回归年整宫小限上新增显式的月/日十三等分口径；每年
  十三等分月、每月十三等分日，第十三月重复年主星座、第十三日重复月主
  星座；默认十二等分保持不变

## 背景

[第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 12 域已有年度、月度与
每月份十二等分的日度小限，以及独立的中世纪连续度数小限，但仍标记
“时度与其他日度法未实现”。公开资料至少记录了以下小限细分方式：

- 每月十二等分（本仓库 ADR-0168 的默认算术模型）；
- 每年十三等分月、每月十三等分日的历史口径，第十三月/日重复年/月主
  星座；
- 固定 28 天月、太阳返照月界、太阳逐宫月份、一日一宫、时度等变体。

公开的 [Hellenistic timing techniques](https://raw.githubusercontent.com/zodiacs-org/engine/main/docs/timing-hellenistic.md)
整理把“每年十三等分月（约 28 天 2 小时 17.6 分）”列为一种月制，并指出
该口径下第十三个月重复年主星座；该文也明确把日度与时度小限另列为未
覆盖范围。Regiomontanus 的公开页与 Lilly 的公开页更早记录了十三等分
月/日的做法，但历史月长、年界与起算并不完全一致。

本仓库既有小限统一使用固定回归年，而非太阳返照年。为保持这一已公开
口径，本轮不引入太阳返照时刻，也不引入固定 28 天月；只把“每月十二
等分”扩展为显式的“每年十三等分月、每月十三等分日”变体。

## 决定

1. 新增 `ProfectionDivision`：
   - `TwelveEqual`：既有默认，每年十二等分月、每月十二等分日；
   - `ThirteenEqual`：每年十三等分月、每月十三等分日。
2. `ProfectionOptions` 末尾追加 `division`，默认
   `ProfectionDivision::TwelveEqual`；`ProfectionResult` 末尾记录本次
   采用的口径。既有调用不传该选项时行为不变。
3. `ThirteenEqual` 下：
   - 年界仍是 `natal + n * year_days`，年龄与完成年数不变；
   - 月数 `13`，`month_length = year_days / 13`，
     `month_index = 0..12`；月份仍从当年小限星座起，第十三个月（索引
     12）重复年主星座，`month.house` 回到 1；
   - 日数 `13`，`day_length = month_length / 13 = year_days / 169`，
     `day_index = 0..12`；日度仍从当月小限星座起，第十三个日度段
     （索引 12）重复月主星座，`day.house` 回到 1；
   - 每个 `month`/`day` 返回星座、传统守护星、沿计数方向的整宫序号与
     起止 TDB；年、月、日周期仍为左闭右开，恰在边界时归入后一段；
   - `Direct`/`Converse` 继续按星座顺/逆计数，`house` 仍为沿所选
     方向数的 1..12；十三等分不改变七古典守护星关系。
4. 非法 `division` 枚举值返回 `profection division is invalid`；其余
   校验沿用 `profection_at`。默认 `TwelveEqual` 仍保持既有
   `year_days`、起点、方向、月/日边界与错误行为。
5. 只扩展本仓库固定年长、整宫、等分月的算术模型。不实现时度小限、
   一日一宫/其他历史日度法、固定 28 天月、太阳返照年界/月界、太阳
   逐宫月份、夜间月亮起算、其他十三月年长、应用盘面或 LAP；不把本实现
   宣称为全部历史小限口径的完整实现。

## 依据

- Regiomontanus，*Tabulae directionum profectionumque* 的公开页记载日度
  小限把 profectional month 十三等分：
  [Public page](https://sourcelibrary.org/book/ioannis-de-monteregio-tabulae-directionum-profectionumque-regiomontanus/page/69b64fac18b87551bfc96b33)；
- William Lilly，*Christian Astrology* 的公开页记载月小限把太阳年分成
  十三等分：
  [Public page](https://sourcelibrary.org/book/christian-astrology-lilly/page/699060268cbcc9a4dba2d24d)；
- 十三月制、al-Bīrūnī §§522–524、第十三月重复年主星座，以及日度/时度
  小限未被同一公开整理覆盖的边界说明，参考
  [Hellenistic timing techniques](https://raw.githubusercontent.com/zodiacs-org/engine/main/docs/timing-hellenistic.md)；
- 固定回归年、整宫计数、起点与顺/逆方向沿用
  [ADR-0162](0162-western-profections.md) 与
  [ADR-0168](0168-western-profections-daily.md)；
  本仓库只按公开的等分原则自行实现，不复制表格、示例、数据或软件。

## 验证

- `qizheng.western` 桩测试覆盖：
  - 默认结果仍标记 `TwelveEqual`，既有十二等分年/月/日测试全部保留；
  - 十三等分出生时刻的月/日索引 0、月界 `year_days / 13`、日界
    `year_days / 169`；
  - 月份 0..12 的星座、守护星、整宫序号与起止 TDB，其中索引 12 重复
    年主星座且序号回到 1；
  - 日度 0..12 的星座、守护星、序号与起止 TDB，其中索引 12 重复月主
    星座且序号回到 1；
  - 月界/年界前后用 `nextafter` 核对日前归后一段，跨年后月份归零；
  - 顺/逆方向与自定义 `year_days = 390` 的十三等分结果；
  - 非法 `division` 枚举值错误。
- `qizheng.chart_jpl` 用真实 DE440s 与北京本命盘核对：
  - 十三等分出生、首日、第十三月（索引 12）、跨年后的月/日星座、
    宫序与起止 TDB；
  - 十三等分逆行月与既有十二等分结果互不改变。
- 三套构建零警告、CTest（18/18、19/19、19/19）与全部 29 条 LAP 通过；
  本地 Markdown 链接无缺失，应用界面与截图未改动。

## 后果

- 第 12 域“小限”在默认十二等分之外新增显式十三等分月/日；仍为“部分”，
  因为时度、其他历史日度法、太阳返照年界/月界、固定 28 天月与其他月制
  尚未实现；25 域总体计数保持**完整 8、部分 17、缺 0**；
- 既有 `profection_at` 调用、默认十二等分结果、中世纪连续度数小限、其他
  领域 API、应用界面与 29 条 LAP 不受影响；
- 后续如需时度或太阳返照/固定月长变体，应另行设计并新增显式选项或接口，
  不得改变本 ADR 的默认十二等分与十三等分固定年长模型。

## 来源与边界

本 ADR 只使用公开的等分月/日小限概念与本仓库既有固定回归年、整宫计数
架构。没有引入新的第三方星历、数据表、表格、示例或运行时依赖；不声称
与历史年界、固定 28 天月、太阳返照小限或任何商业软件的日度/时度小限
一致。
