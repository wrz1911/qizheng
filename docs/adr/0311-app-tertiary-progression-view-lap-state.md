# ADR-0311：三限推运 T I 接入应用视图模型与 LAP 语义状态

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：`app/src/western_view_model.hpp` 新增
  `make_western_tertiary_progression_view_model`；`app/src/western_view_model.cpp`
  以 `TertiaryProgressionOptions` 调用 `tertiary_progression_moment` 并
  复用推运字段；`app/src/main.cpp` 构建三限视图、在 `ShellViews` 增加
  `western_tertiary`，并新增只读 LAP 状态
  `state.tertiary_progression` 与 `state.tertiary_progression_aspects`；
  `app/tests/app_test.cpp` 增加桩 provider 测试；不改变页面、盘种、菜单、
  布局、绘制或截图
- 范围：`app/src/western_view_model.hpp`、`app/src/western_view_model.cpp`、
  `app/src/shell.hpp`、`app/src/main.cpp`、`app/tests/app_test.cpp`、
  `docs/APP.md`、`docs/LAP.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`；不新增领域 API、星历、数据文件或依赖
- 承接：[ADR-0175](0175-western-tertiary-progression-time-key.md) 的
  三限 T I 时间键、[ADR-0193](0193-western-progression-charts.md) 的
  三限盘领域构建、[ADR-0203](0203-western-tertiary-ii-minor-progressions.md)
  与 [ADR-0204](0204-western-tertiary-ii-progression-range-search.md) 的
  T II/minor 时间键与范围搜索，以及
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 5 域“无应用三限盘、
  页面与更多时间键变体”
- 决定：先把三限 T I 的推进盘、时间映射与推运→本命跨盘相位做成应用视图
  模型与 LAP 语义状态，供自动化核对和后续页面接入；不修改界面视觉

## 背景

领域已有三限推运 T I 时间键、盘构建与相位范围搜索（ADR-0175、ADR-0193、
ADR-0189），但应用层只有次限推运页面与视图，LAP 也没有三限语义状态。
界面视觉细节需人工配合，本轮不改盘种菜单、页面或绘制；按既有做法把
领域结果接入 `WesternViewModel` 和只读 LAP 状态。

## 决定

1. 新增应用函数
   `make_western_tertiary_progression_view_model(provider, natal_request,
   target, allow_converse = false)`：
   - `target` 为空时取星盘时刻（月数 0、推运盘等于本命盘）；
   - 用 `TertiaryProgressionOptions{allow_converse}` 调用
     `tertiary_progression_moment` 求推进 TDB；月数 0 时沿用本命
     UT1/TT，否则由推进 TDB 显式反算 UT1/TT；
   - 以推进时刻、本命地点与宫制调用 `make_western_view_model` 重建盘；
     另建本命视图并调用 `western::build_relationship_chart` 得到
     推运→本命跨盘相位，复用 `progression_cross_aspects`/
     `progression_lines` 字段；
   - 结果 `title = "三限推运"`、`subtitle = "三限推运 T I · 宫制"`；
     `progression_rows` 依次为本命/目标/推运 UT1 与“月数”行（
     `age_months` 三位小数，负值带“（逆向）”），有本命福点时追加
     “本命福点”，目标留空时追加“说明 目标时刻留空，取星盘时刻”；
   - 页脚写本命/目标/推运 TDB、推运 UT1 与推运 TT；跨盘相位文本前缀
     用“三”以区别于次限推运的“推”。
2. 应用主程序：
   - 在初始构建与每次重建中与次限推运视图并列构建
     `western_tertiary_view`（三限调用 `allow_converse=true`）；
   - `ShellViews` 增加 `western_tertiary` 指针；
   - LAP 新增只读状态：
     - `state.tertiary_progression`：三限推运信息行，以 ` · ` 连接
       （如 `本命 UT1 … · 目标 UT1 … · 推运 UT1 … · 月数 … 月`）；
     - `state.tertiary_progression_aspects`：三限推运→本命跨盘相位
       文本，以 ` · ` 连接；无相位或视图不可用时为空。
3. 不改变现有次限推运页面、盘种菜单、输入面板、布局、绘制、截图或
   既有 LAP 对象；`state.progression` 仍只对应次限推运视图。
4. 页面、日期范围搜索、三限时间键变体、T II/minor 应用视图与视觉
   验收不在本轮范围。

## 验证

- `app/tests/app_test.cpp`（桩 provider）：
  - 空目标三限视图：标题/副标题、6 行信息（本命/目标/推运/月数/
    本命福点/说明）、“0.000 月”、月数 0 时盘请求等于本命，跨盘相位
    与 `build_relationship_chart` 一致，内圈本命十曜与本命视图一致；
  - 显式 30 年目标：5 行信息、“月数”行、盘请求 TDB 等于
    `tertiary_progression_moment` 推进 TDB（1e-6）、跨盘相位前缀“三”；
  - 目标早于本命默认拒绝；`allow_converse=true` 时成功且月数行带
    “（逆向）”，盘请求等于逆向推进 TDB；
  - 时间换算或领域调用失败时返回错误。
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接无缺失；
  `git diff --check` 与 LAP 冒烟通过。

## 后果

- 应用层可构建三限 T I 视图并通过两份 LAP 状态读取其时间映射、月数、
  盘与跨盘相位，供后续页面/交互接入；视觉页面、盘种与截图不变。
- 应用每次重建额外构建一个三限视图（含一次本命视图与一次关系盘计算），
  成本与既有次限推运视图同量级。

## 来源与边界

三限时间键、盘构建与字段口径沿用
[ADR-0175](0175-western-tertiary-progression-time-key.md) 与
[ADR-0193](0193-western-progression-charts.md)；视图模型复用
`progression_*` 字段、`WesternTargetMoment` 与关系盘跨盘相位规则，属于
本仓库应用层约定，不复制第三方代码、数据或字符串。
