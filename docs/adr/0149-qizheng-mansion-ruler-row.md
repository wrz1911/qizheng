# ADR-0149：七政二十八宿带内行度主

- 状态：已接受（2026-12-26）
- 实现状态（2026-12-26）：在七政盘二十八宿带内行显示各宿度主；不改变
  宿带边界、刻度、命中区域、提示文本与星曜标签；三套构建、CTest 与
  全部 LAP 通过；重拍全部 18 张含七政盘的页面/提示截图
- 范围：`app/src/wheel.cpp`、`app/src/wheel.hpp`、`docs/APP.md`、
  `docs/JAVA-RENDERING.md`、`README.md`、`AGENTS.md` 与七政截图；不新增
  领域数据、命令、输入对象或 LAP 状态
- 承接：[ADR-0066](0066-qizheng-mansion-ring-degree-ticks.md) 的二十八宿带
  刻度与 [ADR-0131](0131-qizheng-mansion-band-tip.md) 的宿带点击提示
- 决定：复用宿带已有的第二标签半径作为度主行，不新增独立圆环或二十四山
  罗盘层；不复制 Java 的 `.prop` 表、资源文本或截图

## 背景

Java 的 `full_stellar_signs` 以“宿名+五行/日月”为二十八宿全名，例如
“婁金”“胃土”“角木”；`half_stellar_signs` 只含单字宿名。当前应用
二十八宿带只显示单字宿名，度主出现在左栏“命度/身度”、十一曜表的
“宿/古度”、行限宿度与宿带点击提示中，盘面本身看不到度主。此前环层
调研确认默认 Java 七政盘不显示独立度主环或二十四山层；因此本轮不新增
环带，只在现有宿带内部利用已有的第二行半径。

## 决定

1. `draw_mansion_band` 先按既有两层半径放置宿名。若 28 个单字宿名全部
   落在宿带外行，则在内行 `mansion_label_radii[1]` 用 8.8×scale 的
   `caption` 字号显示 `mansion_ruler` 对应的 `chart_body_name`（如
   “角”下显示“木”、“胃”下显示“土”）；外行宿名仍用 10.4×scale。
2. 如宿名因避让落到了内行，则跳过整个度主行，避免与宿名叠字；当前
   28 个单字宿名均可落外行，默认显示度主行。
3. 宿带内外缘的宿界、1°/5° 刻度、半径范围、点击命中扇区、提示文本
   “二十八宿 · 宿名 · 度主 · 宿界 起°–止°”和星曜标签避让均不变。
4. 不新增独立度主环、二十四山/罗盘层或显示开关；是否显示度主行只由
   宿名放置结果决定。

## 依据

- Java `moira_t.prop` 的 `full_stellar_signs`/`half_stellar_signs` 与
  `ChartData.draw` 的宿环分支（仅查阅）；该资源是 GPL，本实现只在
  本地用公开宿度主映射 `mansion_ruler` 构造显示文本，不复制该表；
- 本仓库 `tests/chart_test.cpp` 已对 28 宿的 `mansion_ruler` 映射做
  全量断言；本轮只改变绘制位置；
- [ADR-0066](0066-qizheng-mansion-ring-degree-ticks.md) 与
  [ADR-0131](0131-qizheng-mansion-band-tip.md) 的宿带几何与命中口径
  保持不变。

## 验证

- `qizheng.chart` 继续核对 28 宿度主映射；
- `qizheng.app`、三套 CTest 与三套构建保持通过；全部 29 条真实 Wayland
  LAP 通过；
- 重拍 18 张七政截图：默认页、流年页、四柱页、盘种菜单、输入面板、
  输入选择器、中心提示、童限提示、当前虚岁月限、流年神煞提示、大限
  起岁环提示、大限年格提示、宿带提示、宫环提示、神煞环提示、星格提示、
  星名标签提示与星曜圆点提示；
- 检查默认页与宿带提示截图：28 宿外行宿名、内行度主均清晰可读，未
  与宿界刻度和内圈宫名重叠；西洋与比较盘截图不变。

## 参考

- [APP.md](../APP.md)、[JAVA-RENDERING.md](../JAVA-RENDERING.md)、
  [README.md](../../README.md)、[AGENTS.md](../../AGENTS.md)；
- [wheel.cpp](../../app/src/wheel.cpp)、
  [wheel.hpp](../../app/src/wheel.hpp)、
  [chart.hpp](../../include/qizheng/chart.hpp)、
  [chart_test.cpp](../../tests/chart_test.cpp)；
- [ADR-0066](0066-qizheng-mansion-ring-degree-ticks.md)、
  [ADR-0131](0131-qizheng-mansion-band-tip.md)。
