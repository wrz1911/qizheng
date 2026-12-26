# ADR-0183：西洋定位星链（Dispositor Chains）

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：新增 `DispositorTermination`、
  `DispositorChain`、`DispositorSet` 与 `dispositor_chains`；仅七古典
  行星与传统庙主；自庙终点与闭环两种终止；不修改 `Chart`、既有相位表、
  盘种、应用界面、LAP 或截图
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`；不引入星历、依赖、数据文件、盘种结构或 UI 选择器
- 承接：[ADR-0163](0163-western-essential-dignities.md)（七古典尊贵与
  庙主）、[ADR-0166](0166-western-receptions.md)（七曜接纳）与
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 18 域
  “古典尊贵/宫神星/古典参数”
- 决定：先交付七古典行星、传统庙主口径的定位星链；只读本命黄经，
  不混入外行星/交点、旺/三分/界/十度/宫位定位或现代守护

## 背景

定位星（dispositor）是某颗星曜所在星座的庙主；反复查询其庙主得到
有向的“定位星链”（dispositorship chain）。公开传统资料把链的终止
分成几种情况：

- **最终定位星（final dispositor）**：链终止于位于自己庙宫的星曜；
- **终止环（terminal cycle）**：链进入闭环，且闭环不终止于自庙星；
  两颗星曜按庙主互容是最常见的二元情形；
- **未解决终止（unresolved）**：无法继续且没有达到上述两类。

公开资料同时强调，参与的星曜集合与守护体系必须显式固定：若把外行星
加入却仍沿用传统庙主表，会得到与原范围不同的图，不能作为“默认扩展”
静默混入。本仓库已有七古典行星的庙/旺/三分/界/十度（ADR-0163）与
七曜接纳（ADR-0166）；定位星链只需要七曜黄经与传统庙主表，不依赖
星历、相位、宫位或地球定向，因此先作为独立领域模块实现。

本库的定位星链与接纳不同：接纳按尊贵所有权（可要求相位）判定两星
关系；定位星链只按“所在星座的庙主”做有向遍历，不读取相位。它也不
计算宫主星、宫位定位、盘主（almuten）或现代守护。

## 决定

1. 新增 `DispositorTermination`（`FinalDispositor`、`TerminalCycle`）、
   `DispositorChain`（`subject`、`chain`、`termination`、
   `cycle_members`、`is_self_disposed`）、`DispositorSet`（`chains`、
   `final_dispositors`、`cycles`）与 `dispositor_chains(chart)`。
2. 参与星曜只限七古典行星，按 `ClassicalRuler` 枚举序（日、月、水、
   金、火、木、土）；守护体系只用传统庙主：白羊/天蝎→火星、金牛/天秤→
   金星、双子/处女→水星、巨蟹→月亮、狮子→太阳、射手/双鱼→木星、
   摩羯/水瓶→土星。
3. 只读取 `Chart::bodies` 中七古典行星的黄经，按归一化黄经每 30° 一宫
   判星座；不读取外行星、交点、虚点、宫头、相位或地球定向，不调用星历，
   不修改 `Chart`。
4. 链遍历：`chain` 从 `subject` 起，连续追加当前星曜所在星座的庙主；
   每个星曜至多出现一次。若某星曜的庙主就是自身，终止为
   `FinalDispositor`；若庙主已在链中出现，终止为 `TerminalCycle`，
   `cycle_members` 按链中从该庙主（环入口）起至链尾的顺序列出，不含
   再次出现的重复入口。`is_self_disposed` 表示 `subject` 位于自身庙宫
   （此时链只有该星）。
5. 汇总：`chains` 固定按 `ClassicalRuler` 枚举序给出七条；
   `final_dispositors` 只列实际作为某条链终点的自庙星（去重、按枚举序）；
   `cycles` 只列本盘实际到达的闭环（去重；每个环成员按枚举序，环间按
   成员序列字典序）。`DispositorChain::cycle_members` 保留链中遍历顺序，
   `DispositorSet::cycles` 使用排序后的环集合，二者顺序约定不同。
6. 七古典行星黄经非有限，或手工构造的 `Chart` 缺少七曜之一时返回错误；
   其他字段（外行星黄经/黄纬、角度、宫头等）即使非有限也不影响结果。
7. 不实现：外行星/交点参与、旺/三分/界/十度/宫位或现代守护定位、
   宫位/宫主定位、未解决终止（`unresolved`）分类、评分、解释文本、
   `Chart` 变更、盘种、应用界面或 LAP；也不修改既有接纳/尊贵 API。

## 边界

本范围下七古典行星的庙主仍在七古典行星内，任一链必然以自庙星或
闭环终止，因此不产生 `unresolved`。若未来引入外行星、交点或其他
守护体系，必须另立策略并定义新的终止分类，不能在现有函数中静默扩展。

## 验证

1. 桩盘：全自庙时七条链均为单星、七个 `final_dispositors` 且无环；
   构造 Moon→Mars→Sun 与 Mars→Sun 链到自庙终点；构造 Mercury↔Jupiter
   二元环与 Sun→Moon→Saturn 三元环，并让 Mars 经 Moon 入环以核对尾部
   链的环入口；核对 `final_dispositors` 不含环内星、`cycles` 去重与
   排序。
2. 将外行星黄经、全部黄纬、角度与宫头设为 NaN 后结果不变；黄经
   `-10°` 归一化到双鱼→木星；七古典黄经非有限与缺失七曜之一返回错误。
3. 真实 DE440s：独立由本命七曜黄经与传统庙主表复核每条链的相邻转移、
   无重复、`FinalDispositor`/`TerminalCycle` 终止、`cycle_members` 与
   `is_self_disposed`，以及 `final_dispositors`/`cycles` 的去重与排序。
4. 三套构建零警告、CTest（18/18、19/19、19/19）与全部 29 条 LAP 通过；
   Markdown 链接与 `git diff --check` 通过。

## 来源

- 定位星、最终定位星、终止环与显式政策说明参考公开文档
  [Dispositorship Doctrine](https://github.com/TheDaniel166/moira/blob/main/wiki/01_doctrines/dispositorship/dispositorship_doctrine.md)；
  本仓库只按公开规则自行实现遍历、终止分类与汇总排序，不复制其代码、
  数据表、字符串表或资源。
- 庙主表沿用 [ADR-0163](0163-western-essential-dignities.md) 的传统
  基本尊贵口径；与接纳（[ADR-0166](0166-western-receptions.md)）的
  区别是本条目的显式项目约定。
