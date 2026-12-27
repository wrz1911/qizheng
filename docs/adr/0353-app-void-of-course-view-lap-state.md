# ADR-0353：应用月空亡视图及只读 LAP 语义状态

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/western_view_model.hpp` 新增
  `WesternVoidOfCourseViewModel`，并在 `WesternViewModel` 中追加
  `std::optional<WesternVoidOfCourseViewModel> void_of_course`；新增
  `make_western_void_of_course_view_model(chart, options)`（默认
  `VoidOfCourseOptions{}`：传统范围、`Perfection` 精确成相口径）；
  `app/src/western_view_model.cpp` 调用 `void_of_course_moon(chart,
  options)` 并经 `void_of_course_scope_name`/`void_of_course_model_name`
  与 `aspect_name` 生成摘要与详情文本；`app/src/main.cpp` 在本命视图
  初始构建与每次重建后填充该字段，并新增只读 LAP 状态
  `state.void_of_course` 与 `state.void_of_course_details`；不改变页面、
  盘种、菜单、布局、绘制或截图
- 范围：`app/src/western_view_model.hpp`、
  `app/src/western_view_model.cpp`、`app/src/main.cpp`、
  `app/tests/app_test.cpp`、`docs/APP.md`、`docs/LAP.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增领域 API、
  星历、数据文件或依赖
- 承接：[ADR-0218](0218-western-void-of-course-moon.md) 的月空亡领域
  API（`void_of_course_moon(chart, options)`，按月亮离开当前星座前的
  合/六合/刑/拱/冲入相判定；默认 `Perfection` 精确成相口径），以及
  [ADR-0228](0228-western-void-of-course-lilly-orb.md)、
  [ADR-0249](0249-western-void-of-course-moiety.md) 的 Lilly 容许度、
  分离与半容许度模型扩展，以及
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) “古典尊贵”节月空亡
  已有领域 API 而未接入应用的现状

## 背景

月空亡领域 API 已由 ADR-0218 提供并由 ADR-0228/ADR-0249/ADR-0305 扩展：
`void_of_course_moon(chart, options)` 只使用 `Chart` 中月亮与参与星体的
黄经及月亮当前速度，按恒定速度线性推算离开当前星座前的精确相位；
支持传统/现代参与范围与 `Perfection`/`LillyOrb`/`LillySeparating`/
`LillyMoiety` 四种口径，返回判定、月亮黄经速度、离星座时间、下一/上一
相位、下一相位是否在离星座后与星座例外标记。应用侧已有其他古典参数
语义视图，但月空亡仍无应用视图或 LAP；本轮沿用既有语义接入做法，只做
该视图及只读 LAP 状态，不改变界面视觉。

## 决定

1. 在应用视图模型新增 `WesternVoidOfCourseViewModel`（`void_of_course`、
   `summary`、`details`、`details_text`），并在 `WesternViewModel` 中追加
   可选 `void_of_course`；新增
   `make_western_void_of_course_view_model(chart, options)`。
2. 计算口径：
   - 以 `options`（默认 `VoidOfCourseOptions{}`：`Traditional` 范围、
     `Perfection` 模型、默认容许度与 Lilly 逐星容许度）调用
     `void_of_course_moon(chart, options)`；
   - `summary` 为 `范围名 · 口径名 · 空亡/非空亡`（范围/口径名取
     `void_of_course_scope_name`/`void_of_course_model_name`）；
   - `details` 按固定顺序保存：`月亮 黄经 …° 速度 …°/日 离星座 … 天`
     （三位小数）、有下一相位时的 `下一相位 星体 相位 天数 天`、有
     上一相位时的 `上一相位 星体 相位 天数 天`（天数为相对星盘时刻的
     负值）、`下一相位在离星座后`（仅真）与 `星座例外`（仅真）；
     `details_text` 以 ` · ` 连接；
   - 选项非法（如 `moon_applying_orb_deg` 为负）、缺星或月亮速度非正
     时返回带 `void of course view` 上下文的错误。
3. `app/src/main.cpp` 在本命视图初始构建与每次重建后调用上述函数并
   填充 `WesternViewModel::void_of_course`；LAP 新增只读
   `state.void_of_course`（摘要）与 `state.void_of_course_details`
   （详情文本）；不改页面、盘种、布局、绘制或截图。
4. 真实 LAP 读取（默认测试盘）：`state.void_of_course` 为
   `传统 · 精确成相 · 非空亡`；`state.void_of_course_details` 为
   `月亮 黄经 246.701° 速度 11.879°/日 离星座 1.961 天 · 下一相位
   火星 合相 0.468 天 · 星座例外`；启动到读取约 7.72 秒。
5. 验证：`app/tests/app_test.cpp` 在本命盘上独立调用
   `void_of_course_moon(chart)` 核对 `summary`、`void_of_course` 标志、
   全部详情文本与 `details_text`；负 `moon_applying_orb_deg` 返回错误；
   三套构建零告警，CTest 19/19、20/20、20/20，文档相对链接扫描
   0 缺失，`git diff --check` 与 LAP 冒烟通过。

## 后果

- 应用可经 LAP 读取本命月空亡判定、范围与口径、月亮黄经速度、离星座
  时间、下一/上一相位与星座例外标志；每次本命视图重建计算一次（只用
  黄经与速度，不调用星历），不进入每帧绘制；真实星历下启动到读取完成
  约 7.72 秒。
- 页面、盘种、视觉与截图不变；本视图不含次相位、交点/莉莉丝、偶然
  尊贵、解释文本或页面；Lilly 三种变体可由领域 API 或后续选项扩展
  调用，本视图默认使用 `Perfection` 口径。

## 来源与边界

- 月空亡的判定、范围、口径与字段含义沿用
  [ADR-0218](0218-western-void-of-course-moon.md)、
  [ADR-0228](0228-western-void-of-course-lilly-orb.md) 与
  [ADR-0249](0249-western-void-of-course-moiety.md)；
- 应用语义视图与 LAP 状态做法沿用
  [ADR-0319](0319-app-primary-direction-summary-lap-state.md) 与
  [ADR-0352](0352-app-solar-proximity-view-lap-state.md)；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉。
