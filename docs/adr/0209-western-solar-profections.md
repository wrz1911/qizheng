# ADR-0209：西洋太阳返照年/月小限

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：新增 `SolarProfectionOptions`、
  `SolarProfectionResult` 与 `solar_profection_at`；位于核心库，使用
  provider 的太阳视黄经与既有 `find_return`；不修改 `Chart`、既有
  固定回归年小限、相位、盘种、应用界面、LAP 或截图
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/chart_jpl_test.cpp`、`docs/WESTERN.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增星历、
  数据文件、依赖或页面
- 承接：[ADR-0162](0162-western-profections.md) 的整宫年/月小限、
  [ADR-0168](0168-western-profections-daily.md) 的日度、
  [ADR-0205](0205-western-profections-thirteen-divisions.md) 的十三等分
  变体，以及 [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 12 域
  “小限”的太阳返照年界/月界缺口
- 决定：新增独立的太阳返照年与太阳 30° 月小限入口；年界取太阳视黄经
  回到本命太阳黄经的返照时刻，月界取太阳相对本命太阳推进的 30° 弧；
  不改变既有固定回归年模型

## 背景

既有 `profection_at` 使用固定回归年 `year_days`，把年、月、日等分，
并明确标记不使用太阳返照年界或太阳逐宫月份。缺口第 12 域同时列出
“太阳返照年界/月界”和“固定 28 天月”等历史口径，说明既有固定年长
模型不能代表全部传统。

公开整理把太阳返照小限期分为：年 n 从第 n 次太阳返照到下一次；年 0
从出生开始；“太阳”月制下第一个月从太阳返照开始，后续月份在行运太阳
相对本命太阳再前进 30° 时切换。不同资料对年 0 的月首、夜间月亮起算、
固定 28 天月或其他月制有差异，因此本轮只实现明确的太阳返照年与太阳
30° 月，并保持既有固定等分接口不变。

## 决定

1. 新增 `SolarProfectionOptions { origin_longitude_deg,
   direction = Direct; }`，复用 `ProfectionDirection`、整宫起点与
   顺/逆计数规则；默认起点为本命上升。
2. 新增 `SolarProfectionResult`，保存本命/目标 TDB、本命/目标太阳视黄经、
   `sun_advance_deg`（目标太阳相对本命太阳的顺行推进角，[0,360)）、
   `completed_years`、起点、方向、`month_index` 0..11、年与月
   `ProfectionPeriod`。
3. 新增 `solar_profection_at(provider, chart, target_jd_tdb, options)`：
   - 年 0 为 `[本命, 第一次太阳返照)`；年 n≥1 为
     `[第 n 次太阳返照, 第 n+1 次太阳返照)`；
   - 太阳返照由 `find_return` 按 provider 的太阳视黄经寻找；以
     `natal + n × 365.2422` 天为估计、±3 天搜索窗口，再按实际返照时刻
     校正年份；不使用民用生日或固定年界；
   - 月 0 从年开始；月 m>0 为太阳相对本命太阳顺行推进 30°m 的起点，
     月 11 止于下一年开始；`month_index = floor((advance + 1e-9)/30)`，
     上限 11，`advance` 接近 360° 时按 0° 处理；
   - 年、月星座沿用整宫起点与顺/逆计数；年主/月主沿用七古典守护星；
     `year.house = n mod 12 + 1`，`month.house = (n + month_index) mod 12 + 1`；
   - 月界由 `find_return` 查找太阳到达 30°m 或 30°(m+1) 弧的时刻：
     月首以目标前 15 天为搜索中心、月末以目标后 15 天为搜索中心，
     30 天窗口，月 0 月首取年起、月 11 月末取年止。
4. 只读取 `chart.request.jd_tdb`、本命太阳黄经、可选本命上升点与 provider
   的太阳视黄经；不调用宫头、黄纬、星体速度或相位，不修改 `Chart`。
5. 目标早于本命、时间/太阳黄经/起点非有限、方向非法、缺太阳或上升点、
   太阳返照查找失败、年/月界非法或年龄过大时返回错误，错误带
   `solar profection` 上下文。不实现日度、时度、固定 28 天月、
   其他起算约定、夜间月亮月份、中世纪小限、页面或 LAP。

## 依据

- 太阳返照年界、年 0 从出生开始、太阳 30° 月界与月 11 止于下一年的
  公开整理，参考
  [Hellenistic timing techniques](https://raw.githubusercontent.com/zodiacs-org/engine/main/docs/timing-hellenistic.md)；
  该文所引 al-Bīrūnī 的太阳返照年/月与 Valens 资料只用于确认口径，
  本轮按本仓库 `find_return` 与整宫小限规则自行实现，不复制其代码、
  数据或字符串；
- 太阳返照查找、±3 天搜索与二分沿用
  [ADR-0029](0029-western-return-moments.md) 与
  `qizheng::western::find_return`；整宫起点、方向与守护星表沿用
  [ADR-0162](0162-western-profections.md)；
- 年长估计采用与既有次限/固定小限一致的回归年常量 `365.2422`，但本
  接口的最终年界以实际太阳返照时刻为准，固定年长模型保持不变。

## 验证

- `qizheng.chart_jpl` 以真实 DE440s 北京本命盘核对：
  - 出生时 `completed_years = 0`、`month_index = 0`、`sun_advance ≈ 0`、
    年起/月起等于本命、年止等于第一次太阳返照、月止等于第一次 30°
    太阳推进；
  - 第一次太阳返照后 +1 天：年 1、月 0、年/月起等于返照、月止等于
    第一次 30° 推进、年止等于第二次返照；
  - 第二次太阳返照后 +1 天：年 2；
  - 第一次返照后 40 天：月 1，月首/月末与独立的 30°/60° 太阳推进
    `find_return` 一致；核对目标太阳视黄经、推进角与 `month_index`；
  - 起点白羊、逆行时年 1/月 1 的星座与宫序；缺上升但显式起点可用；
  - 错误路径覆盖早于本命、非有限目标/起点、非法方向、缺太阳、非有限
    本命太阳、缺上升、年龄过大与 provider 失败。
- 既有固定回归年小限、十三等分、中世纪连续度数小限与其他小限测试保持
  不变；三套构建零警告、CTest（18/18、19/19、19/19）与全部 29 条 LAP
  通过；本地 Markdown 链接无缺失，应用界面与截图未改动。

## 后果

- 第 12 域“小限”新增独立的太阳返照年/太阳 30° 月入口；仍为“部分”，
  因为时度、一日一宫等其他历史日度法、固定 28 天月、其他年界/月制、
  应用盘面或 LAP 尚未实现；25 域总体计数保持**完整 8、部分 17、缺 0**；
- 既有 `profection_at` 的固定回归年与 12/13 等分行为不变；太阳返照小限
  需要 provider 与真实太阳位置，不能与纯算术的固定年长模型混用；
- 后续若补固定 28 天月、时度或夜间月亮月份，应新增显式选项或接口，
  不应改变本 ADR 与既有小限的默认语义。

## 来源与边界

本 ADR 只使用公开太阳返照年/月小限概念、`find_return` 的既有太阳
返照搜索与整宫计数规则。没有引入新的星历或数据表；不声称与任何商业
软件的太阳返照年/月日期、宫序或页面一致。
