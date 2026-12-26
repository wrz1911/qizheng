# ADR-0142：西洋盘相位线点击提示

- 状态：已接受（2026-12-26）
- 实现状态（2026-12-26）：西洋单/双轮与比较盘两列的相位线（`0.40R`
  相位圆内）支持点击提示，显示与右侧相位表相同的文本；应用测试、
  真实 LAP、三套构建与严格警告构建通过；既有截图不重拍，新增西洋
  相位提示截图
- 范围：`app/src/western_page.cpp`、`app/src/western_page.hpp`、
  `app/src/shell.cpp`、`app/tests/app_test.cpp`、`docs/APP.md`、
  `docs/LAP.md`、`docs/JAVA-RENDERING.md`、`README.md`、`AGENTS.md`；
  不改相位计算、圆盘几何、相位表或视图模型
- 承接：[ADR-0125](0125-western-wheel-body-tip.md) 的星曜圆点、
  [ADR-0135](0135-western-ring-tip.md) 的环层、
  [ADR-0137](0137-western-body-label-tip.md) 的星名标签与
  [ADR-0140](0140-western-angle-tip.md) 的升/中天标记，补齐西洋盘
  相位圆的线段交互
- 决定：复用现有 `state.wheel_tip` 与浮层，不新增常驻面板、命令、
  agency 对象或状态；不复制 Java Moira 的 GPL 代码、`.prop` 表或截图
  资源

## 背景

西洋盘的中央相位圆（`0.40R`）内按实际黄经画出连接两颗星曜的彩色
相位线；右侧相位表列出星曜简称、相位名、实际角距与容许度。此前
表格可读、线段不可点击，且没有统一的图形命中方式。

双轮页面的相位线随页面变化：

- 流年画流年→本命跨盘相位线；
- 推运画推运盘自身相位线与推运→本命跨盘相位线；
- 太阳弧画方向十曜→本命相位线；
- 关系盘画按当前筛选过滤后的第一盘→第二盘跨盘相位线；
- 单轮本命、返照与组合盘画本盘相位线。

比较盘左右两列各自画本盘相位线，不画跨盘相位线。

## 决定

1. 新增内部 `western_wheel_aspect_tip_at(view, cx, cy, radius, scale,
   x, y)`，按与绘制完全相同的线段来源构造候选：
   - 单轮（含返照、组合盘）：`chart.aspects`，文本取对齐的
     `view.aspects[index]`；
   - 流年：`transit->aspects` 与 `transit_aspects`；
   - 推运：`chart.aspects` + `view.aspects`，再追加
     `progression_lines` + `progression_cross_aspects`；
   - 太阳弧：`solar_arc_lines` + `solar_arc_aspects`；
   - 关系盘：`relationship_lines` + `relationship_aspects`（已按当前
     相位筛选过滤）。
2. 每条线段的端点为两颗星曜黄经经 `angle_from_lambda` 换算后投影到
   `0.40R` 圆上的点，与绘制端点一致；两段端点重合的退化线与绘制
   一样跳过。
3. 提示文本为“相位 · ”加右侧相位表的原行文本（如“相位 · 日月 刑相
   89.7°/0.3°”）。比较盘两列各用自己的轮盘中心（`420/1230, 330`）、
   半径 `235` 与盘内相位线，并在文本前加“第一盘 · ”或“第二盘 · ”。
4. 命中范围限定在相位圆内；按到线段的最短距离取最近一条，页面
   命中半径为 `max(6 / scale, 0.015R)`。圆心附近多条线均可命中时，
   选择最近线段。星曜圆点、星名标签、星座带/宫位环与升/中天标记的
   检查顺序不变，角度标记仍先于相位线。
5. 公共 `western_aspect_tip_at` 经 `fit_page_viewport` 换算窗口坐标；
   `western_comparison_aspect_tip_at` 负责比较盘两列与列前缀。
6. 不实现鼠标悬停、比较盘跨盘相位/表格式文本、相位线选中高亮或
   提示内交互；不显示 Java 的相位悬停 tip。

## 依据

- 相位表已经保存了每条可绘制相位的展示文本，线段命中直接复用同一
  行，避免新造格式或与表格不一致；
- 左右星曜黄经与 `0.40R` 半径是绘制函数已经采用的几何，命中函数
  不新增角度或投影口径；
- 比较盘页面目前只绘制两盘各自的本盘相位线，因此其相位提示也只覆盖
  这些实际可见线段，跨盘相位仍留待单独里程碑。

## 验证

- `qizheng.app` 使用应用测试 provider 核对：
  - 单轮本命盘相位线中点返回与对应相位表行一致的“相位 · …”文本，
    `(10,50)` 与 `0.45R` 处不命中，外壳点击写入 `state.wheel_tip` 并
    在空白处清除；
  - 流年跨盘、推运自身与推运→本命跨盘、太阳弧→本命、关系盘跨盘
    （筛选后）的线段均返回各自相位表文本；
  - 比较盘两列各自返回带“第一盘 · / 第二盘 ·”前缀的相位文本；外壳
    点击与空白清除通过；
- 真实 LAP（DE440s，2025-08-01T12:00:00 UTC，北京）点击
  (893.459, 405.874) 为“相位 · 日月 刑相 89.7°/0.3°”，点击
  (824.037, 518.873) 为“相位 · 水海 拱相 126.7°/6.7°”；点击上升内缘
  圆点 (671.1, 458.1) 仍为“上升 · 水瓶 22°17′”，空白清除；
  比较盘（第一盘 2025-08-01T04:00、第二盘 2010-05-15T08:30）点击
  (512.856, 344.981)/(1254.231, 333.757) 分别得到
  “第一盘 · 相位 · 土天 六合 59.3°/0.7°”与
  “第二盘 · 相位 · 金木 刑相 87.8°/2.2°”；
- 既有七政、西洋与比较盘截图不变，新增西洋相位提示截图。

## 参考

- [APP.md](../APP.md)、[LAP.md](../LAP.md)、
  [JAVA-RENDERING.md](../JAVA-RENDERING.md)；
- [western_page.hpp](../../app/src/western_page.hpp)、
  [western_page.cpp](../../app/src/western_page.cpp)、
  [shell.cpp](../../app/src/shell.cpp)、
  [app_test.cpp](../../app/tests/app_test.cpp)；
- [ADR-0125](0125-western-wheel-body-tip.md)、
  [ADR-0135](0135-western-ring-tip.md)、
  [ADR-0137](0137-western-body-label-tip.md)、
  [ADR-0140](0140-western-angle-tip.md)。
