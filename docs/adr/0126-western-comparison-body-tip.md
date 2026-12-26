# ADR-0126：西洋比较盘星曜点选提示

- 状态：已接受（2026-12-26）
- 实现状态（2026-12-26）：比较盘左右两列的本命星曜圆点支持点击提示；
  应用测试、真实 LAP、三套构建与严格警告构建通过；既有七政、西洋与
  比较盘截图不重拍，新增比较盘星曜提示截图
- 范围：`app/src/western_page.*`、`app/src/shell.*`、
  `app/tests/app_test.cpp`、`docs/APP.md`、`docs/LAP.md`、
  `docs/JAVA-RENDERING.md`、`README.md`、`AGENTS.md`；不改领域
  `WesternComparisonViewModel`、两盘宫位、相位、盘种或页面几何
- 承接：[ADR-0125](0125-western-wheel-body-tip.md) 的西洋单/双轮星曜
  点选提示，补齐尚未支持的双列比较盘
- 决策：复用现有 `state.wheel_tip` 与窗口浮层，不新增常驻面板、命令、
  输入对象或领域数据；不复制 Java Moira 的 GPL 代码、`.prop` 表或截图
  资源

## 背景

ADR-0125 已支持西洋本命、返照、流年、推运、组合盘、关系盘与太阳弧的
星曜点选，但比较盘由左右两列独立的单轮组成，使用不同的轮盘中心、半径
与缩放，且视图容器是 `WesternComparisonViewModel`，此前点击两列星曜
不产生提示。比较盘是唯一仍不支持的西洋页面。

## 决定

1. 新增 `western_comparison_body_tip_at(view, area, x, y)`：
   - 通过 `fit_page_viewport` 把窗口坐标换算为页面坐标；
   - 按比较盘两列固定几何 `kComparisonWheelCx[0/1] = 420/1230`、
     `kComparisonWheelCy = 330`、`kComparisonWheelRadius = 235` 检查
     两列单轮；十曜圆点半径按 `0.71R` 计算；
   - 两列均用各自的 `chart.angles.ascendant_deg` 与
     `wheel_longitude_deg` 计算屏幕位置，命中半径约为窗口 8 像素与
     页面半径 2% 的较大值，取最近圆点；
   - 命中文本前加“第一盘 · ”或“第二盘 · ”，后接与
     `western_body_tip_at` 相同的星曜名、星座度数、宫位与速度；福点
     同样以“福”参与命中。
2. 外壳在 `ChartKind::WesternComparison` 且无菜单/面板时调用该函数，
   写入同一 `state.wheel_tip`；清除、浮层位置与 `draw_wheel_tip`
   沿用 ADR-0124/ADR-0125。比较盘两列的不同几何只在本函数内处理，
   不改变 `draw_western_wheel_at` 或页面坐标。
3. 两列同时附近各有一个圆点时，按到各自圆点的距离取最近者；当前比较盘
   两轮水平分列，正常点击不会同时命中。提示文本的星曜数据只来自
   `comparison.first/second` 的既有 `WesternBodyRow`，不新增计算。
4. 不实现比较盘的星名、宫位、相位、福点专用说明，不实现鼠标悬停、
   持久选择、键盘选择或提示内跳转。

## 依据

- `western_page.cpp` 的 `draw_comparison_column` 与
  `draw_western_wheel_at` 的单轮几何：页中心 `(420/1230,330)`、
  半径 235、体标记 `0.71R`；
- [ADR-0124](0124-qizheng-wheel-body-tip.md) 与
  [ADR-0125](0125-western-wheel-body-tip.md) 的窗口提示状态、清除与
  绘制边界；
- 实际比较盘截图中 2025-08-01 04:00 北京第一盘、2010-05-15 08:30
  上海第二盘的星曜圆点与提示框位置。

## 测试与验证

- `qizheng.app`：构建两盘比较视图，计算两列太阳圆点，核对
  `western_comparison_body_tip_at` 的第一盘/第二盘前缀、太阳星曜名、
  空白未命中；通过 `handle_shell_pointer` 在
  `ChartKind::WesternComparison` 页面点击第一盘太阳，核对
  `state.wheel_tip` 的“第一盘”与清空；
- 真实 LAP：以比较盘、2025-08-01 04:00 UTC 北京第一盘、2010-05-15
  08:30 UTC 上海第二盘启动，点击两列太阳；
  `state.wheel_tip` 分别为“第一盘 · 太阳 · 狮子 9°10′ · 10宫 ·
  顺 0.96°/日”与“第二盘 · 太阳 · 金牛 24°25′ · 7宫 · 顺 0.96°/日”；
- 三套构建零警告，CTest 为默认 18/18、应用 19/19、严格警告 19/19；
  既有七政、输入、七政提示与西洋提示 LAP 不变；既有截图不变，新增
  `qizheng-western-comparison-body-tip-2025.png` 截图。

## 未实现

- 比较盘的星名标签、相位线和比较盘表格式文本提示（宫位与星座带提示由
  [ADR-0136](0136-western-comparison-ring-tip.md) 补齐）；
- 鼠标悬停、键盘选择、持久选择或提示内跳转；
- Java 中心提示全文、强弱评价与其余 Java 未对齐功能。

## 后果

- 七政单盘、西洋单/双轮和比较盘双列现在共享同一套星曜圆点点击提示；
  比较盘通过“第一盘/第二盘”前缀区分两张盘；
- 比较盘仍保持左右独立宫位/相位与原有布局，提示不写入视图模型；
- 其余环层、悬停、星名/宫位/相位与 Java 中心提示仍未实现，继续按
  独立里程碑补齐。

> 后续：[ADR-0136](0136-western-comparison-ring-tip.md) 补入比较盘双列
> 星座带与宫位环提示；星名标签、相位线与悬停仍未实现。
