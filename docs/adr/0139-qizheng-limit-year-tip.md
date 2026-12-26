# ADR-0139：七政大限年格行限提示

- 状态：已接受（2026-12-26）
- 实现状态（2026-12-26）：七政大限起岁环内按年格命中，显示该虚岁所在
  大限宫、岁数与年度对应的宿度起止（行限）；应用测试、真实 LAP、三套
  构建与严格警告构建通过；既有七政、西洋与比较盘截图不重拍，新增行限
  提示截图
- 范围：`app/src/wheel.cpp`、`app/src/wheel.hpp`、`app/src/page.hpp`、
  `app/src/page.cpp`、`app/src/shell.cpp`、`app/tests/app_test.cpp`、
  `docs/APP.md`、`docs/LIMITS.md`、`docs/LAP.md`、
  `docs/JAVA-RENDERING.md`、`README.md`、`AGENTS.md`；不改环层几何、
  大限起岁、宫段年数或视图模型
- 承接：[ADR-0130](0130-qizheng-limit-ring-tip.md) 的起岁标签命中与
  [ADR-0131](0131-qizheng-mansion-band-tip.md) 的宿度文本，补上 Java
  大限年格内的“行限”度数范围
- 决定：复用现有 `state.wheel_tip` 与浮层，不新增常驻面板、命令或输入
  对象；不复制 Java Moira 的 GPL 代码、`.prop` 表或截图资源

## 背景

大限起岁环已有十二宫起岁标签、年格细刻度、当前大限宫段高亮与选择流年
时的年格高亮；`limit_ring_age_angle` 将虚岁映射为环上角度，但年格不可
点击，也没有显示某一虚岁年度在对应大限宫内推进的宿度起止（Java 的
“行限”）。

## 决定

1. 新增 `wheel_limit_year_tip_at(view, cx, cy, radius, scale, x, y)`：
   - 只命中大限环带 `limit_ring_inner`–`limit_ring_outer`，不命中内外
     相邻环层；
   - 用与 `limit_ring_age_angle` 相同的十二段宫界比例，把指针环上角度
     反推为连续虚岁；再取该虚岁所在整数年格 `[year, year+1)`；
   - 由年格的起止虚岁经 `limit_ring_age_angle` 得环上角度，换算回黄经
     `normalize_degrees(270 - theta)`，再用
     `mansion_start_longitudes_deg` 找宿，返回
     “行限 · 大限宫名 · N 岁 · 宿名度主 起°–宿名度主 止°”，宿内度数
     为 360 度制两位小数；
   - 起止按虚岁递增顺序（环上角度增大方向），因此黄经方向与起止值可能
     递减，与 Java 行限的度数口径一致。
2. 新增 `qizheng_limit_year_tip_at`，经 `fit_page_viewport` 换算窗口
   坐标后调用；外壳在七政页依次检查星曜圆点、星格外环、神煞命中矩形、
   起岁标签（`qizheng_limit_tip_at`）、大限年格、宿带、十二宫环与中心，
   因此起岁标签仍优先于年格提示；写入同一 `state.wheel_tip` 与坐标，
   空白点击清除。
3. 查看年格不要求选择流年虚岁；若已选择，年格高亮与行限提示按同一
   `limit_ranges`/`limit_ring_age_angle` 口径，不改变选中状态。行限
   提示不显示 Java 的当前日期自动年龄，也不计算顶度/顶星、月限/飞限/
   童限或大限到公历日期的换算。
4. 不新增常驻面板、命令、输入对象或显示模式；不改变环层几何、年格
   刻度位置或默认盘面。

## 依据

- `limit_ring_age_angle` 的环上角度与 `limit_ranges` 的虚岁区间；
- `mansion_start_longitudes_deg` 与 `mansion_ruler` 的二十八宿划分；
- [ADR-0130](0130-qizheng-limit-ring-tip.md) 的起岁标签命中与
  [ADR-0131](0131-qizheng-mansion-band-tip.md) 的宿度格式化；
- Java `birth_year_ring` 的年度行限度数与“limit: 起 to 止”显示口径。

## 测试与验证

- `qizheng.app`：命中 15.5 岁年格得含“行限、相貌、15 岁、°–”的文本，
  25.5 岁年格得含“行限、福德、25 岁”的文本；圆心与 (10,50) 未命中；
  `handle_shell_pointer` 点击 15.5 岁年格写入并包含“行限、相貌”，
  点击空白清空；
- 真实 LAP：默认七政页点击大限年格 (727.0,770.2) 后
  `state.wheel_tip` 为“行限 · 相貌 · 15 岁 · 毕月 6.78°–毕月 3.82°”；
  点击 (10,50) 清空；点击相貌起岁标签 (661.46,735.02) 仍为
  “大限 · 相貌 · 15–25 岁”，起岁标签优先；
- 三套构建零警告，CTest 为默认 18/18、应用 19/19、严格警告 19/19；
  既有七政、西洋与比较盘截图不变，新增
  `qizheng-limit-year-tip-2025.png` 截图。

## 未实现

- 顶度/顶星、月限/飞限/童限与按当前日期自动计算虚岁；
- 大限虚岁到公历日期的时间轴与按当前日期的行限高亮；
- 当前日期驱动的 now 环、精确 66/36 神煞显示名单与主限。

## 后果

- 大限环的年格可点击查看该年度对应的宿度起止，补齐 Java 行限的核心
  数值展示；起岁标签和年格提示互不覆盖；
- 行限文本完全由已有大限、命宫与宿度数据推导，不新增数表、星历调用
  或显示层；
- 默认盘面与既有提示不变，仅新增一种命中分支。
