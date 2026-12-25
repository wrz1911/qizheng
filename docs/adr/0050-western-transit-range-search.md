# ADR-0050：西洋流年相位范围搜索领域

- 状态：已接受（2026-12-25）
- 实现状态（2026-12-25）：`TransitSearchOptions`、`TransitAspectEvent` 与
  `find_transit_aspects` 已实现；桩 provider（含太阳/水星）、真实 DE440s
  与错误路径测试通过；应用层日期范围搜索面板由 ADR-0054 接入。
- 范围：流年星体相对本命十曜的精确主要相位日期范围搜索；不改
  `build_transit_chart`、流年应用页面、输入面板、目标字段或现有 LAP 对象
- 承接：[ADR-0031](0031-western-transit-domain.md)、
  [ADR-0032](0032-app-western-transit-chart.md)
- 说明：这是流年日期范围搜索的领域先行里程碑；应用层查询面板与结果展示
  留待后续 ADR，不引入新盘种或显示模式。

## 背景

ADR-0031 的 `build_transit_chart` 只计算单个流年时刻的十曜、本命落宫与
流年→本命相位；流年页也只按共享目标时刻显示这一时刻。项目待办把“流年
日期范围搜索”列为流年进阶项。Java 版 `ChartData` 的 TRANSIT 搜索
（`computeTransitData` 的 TRANSIT 分支）按本命星体与主要相位构造目标
黄经（合相/冲相一个方向，六合/刑/拱两个方向），再求流年星体精确经过
目标黄经的时刻并按时间列出；它不按容许度筛选，而是返回精确过境时刻。
本轮按这一语义实现领域函数，为后续应用查询面板提供唯一数值来源。

## 决定

1. 选项 `TransitSearchOptions`：
   - `step_days` 默认 `0.5` 天，必须为正、有限且不超过 `1.0` 天；
   - `max_events` 默认 `1024`，必须为正；超过时返回错误。
2. 新增
   `find_transit_aspects(provider, natal, transit_body, start_jd_tdb,
   end_jd_tdb, options)`：
   - 只支持 `kBodyOrder` 中十曜作为 `transit_body`；本命十曜黄经须有限；
   - 搜索区间包含起止端点，允许起止相同（只检查该时刻的精确命中），但
     起点晚于终点返回错误；
   - 对本命每颗星与五项主要相位构造目标黄经：合相 `+0°`、冲相 `+180°`，
     六合 `±60°`、刑 `±90°`、拱 `±120°`；不读取 `AspectOrbs`，不按容许度
     截断事件；
   - 在每个采样区间内用最短弧解缠流年黄经，检查目标黄经的整数圈跨越；
     对每个跨越在区间内二分细化（64 次或 1e-6 天），再用 provider 复核
     根时刻黄经；起止端点、逆行中多次过境与同刻多事件均保留；
   - 根求解后按星体/相位/时间去重；事件按 `jd_tdb` 升序排列；唯一事件数
     超过 `max_events` 时返回错误。
3. `TransitAspectEvent` 字段：
   - `jd_tdb`：相位精确成立的 TDB 时刻；
   - `transit_body`/`natal_body`/`kind`/`exact_angle_deg`：双方星体、相位
     类型与精确相位角；
   - `transit_longitude_deg`：根时刻流年星体视黄经（[0,360)）；
   - `separation_deg`：根时刻最短角距；`orb_deg`：实际角距与精确角的
     绝对差（根求解残差，不是筛选容许度）。
4. 算法与边界：
   - 采样步长上限 1 天用于保证主要星体单步不会接近半圈；若两个相邻采样
     点的黄经差达到 180°，方向无法判定，返回错误；更小步长更可靠地
     捕捉逆行回摆；
   - 非有限日期、倒置区间、非法选项、非 `kBodyOrder` 流年体、本命黄经
     非有限、provider 失败、事件数超过 `max_events` 返回错误；
   - 不计算流年自身角度/宫位、流年星体间相位、按容许度过滤事件、完整
     日期范围 HTML 报告或应用界面；需要搜索全部流年十曜时由调用方逐个
     调用本函数。
5. 测试：
   - `qizheng.western` 桩 provider（线性太阳 0.95°/日、水星 -0.6°/日）：
     30 天太阳事件恰为 4 条（起点太阳合本命太阳、海王六合、冥王拱、
     天王六合），核对时间、星体、相位、流年黄经、角距与残差；30 天水星
     逆行恰为 3 条（含终点事件与中点六合）；另核对空区间、起止相同、
     0.25 天步长、步长超过 1 天、`max_events`、非法流年体、倒置区间、
     非有限时间/本命黄经与 provider 失败；
   - `qizheng.chart_jpl` 真实 DE440s：以示例本命盘与太阳 30 天范围核对
     事件非空、在区间内且时间升序、流年黄经与 provider 一致、角距与
     精确角自洽、根残差 ≤1e-4°、相位角与星体属于 `kBodyOrder`。
6. 应用边界：本轮不新增 `ChartState`、菜单项、LAP 对象或界面字段；
   现有流年页、`state.transit` 与共享目标字段不变。应用后续若接入日期
   范围搜索，应新增显式输入/结果界面与 ADR；该界面后由 ADR-0054 接入
   流年页顶部“流年搜索”面板。

## 后果

- 领域层可按任意日期区间、以单个流年星体为单位查询精确主要相位时刻；
  同一逆行相位可多次出现，调用方按 `jd_tdb` 排序即可展示。
- 搜索结果不含容许度筛选；若未来界面需要“容许度内区间”，应另行定义
  区间语义而不是改变事件模型。
- 应用页面、输入面板与现有 LAP 行为不变；README、WESTERN、APP 与
  AGENTS 的边界同步更新；应用层日期范围搜索后由 ADR-0054 接入。

## 参考

- [WESTERN.md](../WESTERN.md)、[APP.md](../APP.md)、
  [README.md](../../README.md)、[AGENTS.md](../../AGENTS.md)；
- [western.hpp](../../include/qizheng/western.hpp)、
  [western.cpp](../../src/western.cpp)、
  [western_test.cpp](../../tests/western_test.cpp)、
  [chart_jpl_test.cpp](../../tests/chart_jpl_test.cpp)；
- [ADR-0031](0031-western-transit-domain.md)；
- Java 版语义参考（仅查阅，不复制代码）：
  [ChartData.java](https://raw.githubusercontent.com/wrz1911/moira-modern/main/src/org/athomeprojects/base/ChartData.java)。
