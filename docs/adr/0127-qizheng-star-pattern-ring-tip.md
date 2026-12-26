# ADR-0127：七政星格外环标签点击提示

- 状态：已接受（2026-12-26）
- 实现状态（2026-12-26）：七政星格命中名外环支持点击提示，显示吉/忌/
  未分分类、星格名与规则摘要；应用测试、真实 LAP、三套构建与严格警告
  构建通过；既有七政、西洋与比较盘截图不重拍，新增星格提示截图
- 范围：`app/src/view_model.hpp`、`app/src/view_model.cpp`、
  `app/src/wheel.hpp`、`app/src/wheel.cpp`、`app/src/page.hpp`、
  `app/src/page.cpp`、`app/src/shell.cpp`、`app/tests/app_test.cpp`、
  `docs/APP.md`、`docs/LAP.md`、`docs/JAVA-RENDERING.md`、`README.md`、
  `AGENTS.md`；不改星格领域、命盘环层几何、盘种或布局
- 承接：[ADR-0124](0124-qizheng-wheel-body-tip.md) 的窗口临时提示状态，
  把同一交互从星曜圆点扩展到七政星格外环标签
- 决定：复用现有 `state.wheel_tip` 与浮层，不新增常驻面板、命令或输入
  对象；不复制 Java Moira 的 GPL 代码、`.prop` 表或截图资源

> 后续：[ADR-0128](0128-qizheng-shensha-ring-tip.md) 在同一提示机制下补齐
> 神煞环标签；本 ADR 的星格外环范围与此处未实现边界不变。

## 背景

七政星格外环已把全部命中名按吉/忌/未分着色绕排，但所有标签只读；
左侧摘要受八行限制，长名或参数化星格在截断后不能从盘面看到判定条件。
Java 版在盘面元素上提供信息提示，本仓库已为星曜圆点实现点击提示，
尚无星格标签提示。

## 决定

1. `ChartViewModel` 新增 `star_pattern_rules`，与
   `star_pattern_names`/`star_pattern_natures` 一一对齐；其值直接取
   `qizheng::star_patterns` 返回的 `StarPatternMatch::rule`，不新增领域
   计算、不改变既有名称顺序与分类。
2. 新增 `wheel_star_pattern_tip_at(view, cx, cy, radius, scale, x, y)`：
   - 复用 `geometry_for`，按 `view.flow_age` 选择与绘制一致的星格环带；
   - 只命中神煞环外缘（`0.775R`）至流年神煞环内缘（未选流年
     `0.875R`、选中流年 `0.865R`）之间的环带；
   - 全部标签等间距排在星格环带上，按指针相对圆心的角度取最近标签，
     `0` 度在正上方、顺时针增加；不依赖字体宽度；
   - 返回文本为“星格 · 吉/忌/未分 · 名称 · 规则摘要”，规则为空时省略
     末段；不命中星曜圆点、神煞环、宫位、大限环或中心。
3. 新增 `qizheng_star_pattern_tip_at(view, area, x, y)`，由
   `fit_page_viewport` 把窗口坐标换算到页面坐标后调用上述函数；外壳在
   七政页面先检查星曜圆点，未命中再检查星格环带，仍写入同一
   `state.wheel_tip`、`wheel_tip_x/y`，清除条件与浮层绘制沿用
   ADR-0124：点击其他位置清除，菜单/面板打开时不绘制。
4. 不实现神煞环、宿环、宫位环、大限环或中心摘要的提示，不实现鼠标
   悬停、键盘选择或提示内跳转。

## 依据

- `draw_star_pattern_ring`：星格名按索引从正上方顺时针等间距绕排，标签
  半径随是否选中流年取 `0.820R` 或 `0.825R`，环带为神煞环外缘到流年
  神煞环内缘；
- `geometry_for` 的既有环带几何与 `state.wheel_tip` 临时浮层；
- [ADR-0124](0124-qizheng-wheel-body-tip.md) 与
  [ADR-0125](0125-western-wheel-body-tip.md) 的点击、清除与绘制边界；
- 实际默认七政页中 34 个命中星格的顺序、吉忌与摘要素材。

## 测试与验证

- `qizheng.app`：核对 `star_pattern_rules` 与名称等长；按默认几何点击
  第 0 个标签，命中的提示含“星格”、名称、吉忌分类与规则摘要，点击
  圆心未命中；通过 `handle_shell_pointer` 在七政页面点击星格标签写入
  `state.wheel_tip`、点击空白清空；再构造流年虚岁 15 的视图，按
  `0.820R` 命中同一标签；
- 真实 LAP：默认七政页（1620×880 窗口）的 `state.star_patterns` 为 34
  个命中；点击“日月并明”标签（约 (1002.97,246.45)）后
  `state.wheel_tip` 为“星格 · 吉 · 日月并明 · 日、月同宫，昼生”；
  点击 (10,50) 后为空；提示只由真实指针点击写入，复用 `state.wheel_tip`，
  不新增 LAP 命令或输入对象；
- 三套构建零警告，CTest 为默认 18/18、应用 19/19、严格警告 19/19；
  既有七政、西洋与比较盘截图不变，新增
  `qizheng-star-pattern-tip-2025.png` 截图。

## 未实现

- 神煞环、二十八宿、宫位、流年神煞环与大限环的标签提示；
- 鼠标悬停、长规则换行、键盘选择、提示内跳转或持久选择；
- Java 中心提示全文、强弱评价与其他 Java 未对齐功能。

## 后果

- 七政盘外环的星格名不再只是只读装饰，可直接查看规则摘要与吉忌分类；
  提示不改变星格领域、环层位置或左右栏摘要；
- 星格环带整段按角度分区命中，同环的多标签共用同一套无重叠排布；
- 其余内环标注与外环的提示仍可在后续轮次按同一模式补齐。
