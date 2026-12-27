# ADR-0328：应用相位格局视图与只读 LAP 语义状态

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：`app/src/western_view_model.hpp` 新增
  `WesternAspectPatternViewModel`，并在 `WesternViewModel` 末尾追加
  `std::optional<WesternAspectPatternViewModel> aspect_patterns`；新增
  `make_western_aspect_pattern_view_model(chart, options)`；
  `app/src/western_view_model.cpp` 调用 `aspect_patterns` 生成每条格局
  文本与汇总；`app/src/main.cpp` 在本命视图初始构建与每次重建后填充该
  字段，并新增只读 LAP 状态 `state.aspect_patterns`；
  `app/tests/app_test.cpp` 增加桩盘测试；不改变页面、盘种、菜单、布局、
  绘制或截图
- 范围：`app/src/western_view_model.hpp`、
  `app/src/western_view_model.cpp`、`app/src/main.cpp`、
  `app/tests/app_test.cpp`、`docs/APP.md`、`docs/LAP.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增领域 API、
  星历、数据文件或依赖
- 承接：[ADR-0171](0171-western-aspect-patterns.md)、
  [ADR-0182](0182-western-aspect-pattern-variants.md)、
  [ADR-0184](0184-western-aspect-sextile-chain.md)、
  [ADR-0186](0186-western-aspect-pattern-supplement.md)、
  [ADR-0288](0288-western-grand-quintile-pattern.md)、
  [ADR-0293](0293-western-aspect-patterns-with-angles.md)、
  [ADR-0297](0297-western-aspect-patterns-with-lunar-points.md)、
  [ADR-0303](0303-western-quintile-septile-triangles.md)、
  [ADR-0307](0307-western-huber-aspect-patterns.md) 的相位格局领域 API，
  以及 [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 19 域“格局未接入
  盘面或 LAP”的现状；做法与 [ADR-0319](0319-app-primary-direction-summary-lap-state.md)
  的主限语义汇总一致
- 决定：把已实现的十曜相位格局检测接入应用视图模型与只读 LAP 语义
  状态；默认使用 `AspectPatternOptions{}`（不含可选五分相/七分相/Huber
  族）；不改变界面视觉、不新增页面或选项控件

## 背景

相位格局领域 API 已覆盖大三角、T 三角、大十字、Yod、风筝、神秘矩形、
星群、摇篮、大六合、六合链、小三角、楔形、回旋镖 Yod、雷神之锤、
可选大五分相、五分相三角、七分相三角与可选 Huber 格局族，并另有角点
参与（12 点）与月球虚点参与（16 点）的接口（ADR-0171 至 ADR-0307）。
第 19 域仍记“未接入盘面或 LAP”；界面视觉细节需人工配合，本轮按“语义
接入”做法，为自动化核对与后续格局页面提供只读摘要；不改盘种、页面、
布局与绘制。

## 决定

1. `WesternAspectPatternViewModel` 保存：
   - `patterns`：按 `aspect_patterns(chart, options)` 的顺序保存每条格局
     文本，格式为 `格局名 [（共同星座）] 成员1、成员2、…`：
     - 一般格局如 `大三角 太阳、木星、土星`；
     - 星群带共同星座，如 `星群（天蝎） 太阳、水星、金星`；
     - 格局名取自 `aspect_pattern_name`，成员名使用应用已有中文星体名
       （太阳、月亮、水星、金星、火星、木星、土星、天王星、海王星、
       冥王星），星座名取自 `zodiac_sign_name`；
   - `summary`：有格局时为 `N 条相位格局：…`（条目以 ` · ` 连接），
     无格局时为 `无相位格局`。
2. `make_western_aspect_pattern_view_model(chart, options)` 调用
   `aspect_patterns(chart, options)`；`options` 默认 `AspectPatternOptions{}`
   （默认容许度、不含可选五分相/七分相/Huber 族；领域可传其他选项）。
   任一十曜黄经非有限、选项非法或计算失败时返回带
   `aspect pattern view` 上下文的错误。不调用星历 provider、不读取
   `Chart::aspects`、不修改 `Chart`、既有视图字段、盘种或界面。
3. `app/src/main.cpp`：在本命视图初始构建与每次输入重建成功后（与主限
   方向汇总同样位置）计算并写入 `WesternViewModel::aspect_patterns`；
   失败时打印 stderr 并保持该字段为空，不影响其他视图与既有状态；
   其他盘种视图不填充该字段。
4. LAP 新增只读状态 `state.aspect_patterns`（`summary` 文本）；视图不
   可用（本命视图缺失或格局计算失败）时为空。应用不新增格局页面、盘种、
   菜单项或选项控件；Huber 族、可选五分相/七分相与角点/虚点参与的格局
   不通过界面暴露（领域 API 仍可直接调用）。

## 验证

- `app/tests/app_test.cpp`（桩 provider）：
  - 默认选项：视图 `patterns` 与 `summary` 同按 `aspect_patterns(chart)`
    领域结果独立拼装（格局名、星群星座、成员中文名与顺序、` · ` 连接）
    完全一致；无格局时 `summary` 为 `无相位格局`；
  - `include_huber_patterns = true` 时视图与领域该选项结果一致，证明选项
    透传；
  - 36° 等间隔黄经样例（十曜黄经 0,36,…,324）视图与领域一致；
  - 十曜黄经非有限时返回错误。
- 真实 LAP 读取（`qizheng_app`）：`state.aspect_patterns` 为
  `26 条相位格局：大三角 太阳、木星、土星 · 大三角 太阳、木星、海王星 ·
  … · 星群（天蝎） 太阳、水星、金星 · 摇篮 太阳、天王星、海王星、冥王星 ·
  … · 楔形 太阳、天王星、木星 · …`（共 26 条，每类按领域顺序）。
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接无缺失；
  `git diff --check` 与 LAP 冒烟通过。

## 后果

- 应用可经 LAP 读取本命十曜相位格局的逐条文本与总数；每次本命视图
  重建多调用一次 `aspect_patterns`（默认容许度），只在视图重建时发生，
  不进入每帧绘制。
- 页面、盘种、视觉与截图不变；后续格局页面可复用
  `WesternViewModel::aspect_patterns`；角点/虚点参与的格局仍由领域入口
  单独提供，尚未接入本视图。

## 来源与边界

- 格局检测、顺序、容许度与选项沿用 ADR-0171 至 ADR-0307；
- 本轮不新增领域算法、星历、数据或第三方资源；文本格式由本仓库约定，
  不改既有 LAP 对象与界面。
