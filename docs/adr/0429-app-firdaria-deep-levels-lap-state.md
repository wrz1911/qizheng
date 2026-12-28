# ADR-0429：应用法达视图与只读 LAP 语义状态接入第五、六层

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/western_view_model.hpp` 的
  `WesternFirdariaViewModel` 末尾追加
  `subsubsubsubperiod_ruler`/`subsubsubsubsubperiod_ruler`；
  `app/src/western_view_model.cpp` 的 `make_western_firdaria_view_model`
  对 `firdaria_at` 的 `deeper_subperiods` 追加“第五层”“第六层”摘要；
  `app/src/main.cpp` 在初始构建与每次输入重建时以
  `FirdariaOptions{max_level=6}` 构建法达视图；只读 LAP
  `state.firdaria` 随之包含第三至第六层，`state.firdaria_periods` 不变；
  不改变页面、盘种、菜单、布局、绘制或截图
- 范围：`app/src/western_view_model.hpp`、`app/src/western_view_model.cpp`、
  `app/src/main.cpp`、`app/tests/app_test.cpp`、`docs/APP.md`、
  `docs/LAP.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；
  不新增领域算法、星历、LAP 键、数据文件或依赖
- 承接：[ADR-0428](0428-western-firdaria-deeper-levels.md) 的领域第五、六
  层细分、[ADR-0322](0322-app-firdaria-view-lap-state.md) 的应用法达
  视图与只读 LAP 语义状态，以及
  [ADR-0320](0320-western-firdaria-fourth-level.md) 的第四层应用接入方式

## 背景

领域在 ADR-0428 提供法达第五、六层细分（`max_level` 1..6，
`FirdariaMoment::deeper_subperiods`），应用法达视图只回填到第四层
（`subsubperiod_ruler`/`subsubsubperiod_ruler`），且主程序在初始与每次
重建时以默认 `max_level=2` 构建法达视图，只读 LAP `state.firdaria`
因此只显示到子周期。本轮按既有语义视图模式把视图扩展到第五、六层，
并让主程序以 `max_level=6` 构建，使 LAP 语义状态完整到第六层；不改
视觉。

## 决定

1. `WesternFirdariaViewModel` 末尾追加
   `subsubsubsubperiod_ruler`（第五层）与
   `subsubsubsubsubperiod_ruler`（第六层）；既有字段不变。
2. `make_western_firdaria_view_model` 在既有第三、四层摘要之后，对
   `moment->deeper_subperiods` 依次追加“第五层 `<ruler> <起>–<止> 岁`”
   与“第六层 …”；未达到层级时不追加，默认 `max_level=2` 的调用结果
   不变。
3. 主程序在初始视图（星盘时刻，年龄 0）与每次输入重建（共享目标时刻，
   留空取星盘时刻）时以 `FirdariaOptions{max_level=6}` 构建法达视图；
   只读 LAP `state.firdaria` 自动包含第三至第六层，不新增 LAP 键；
   `state.firdaria_periods` 与 `ShellViews::firdaria` 仅更新指针，不变。
4. 不修改页面、盘种、菜单、布局、绘制、截图或领域算法；不新增星历、
   数据或依赖。

## 验证

- `app/tests/app_test.cpp`：`max_level=4` 的既有第三、四层摘要与字段
  断言不变；新增 `max_level=6` 断言摘要含“第五层”“第六层”且两个新
  字段回填；非法 `max_level=7` 返回错误；专项 `qizheng.app` 通过 8.25 秒。
- 真实 LAP（启动 7.80 秒）`state.firdaria` 为
  `目标 0.000 岁 · 夜生 · 主周期 月亮 0.000–9.000 岁 · 子周期 月亮
  0.000–1.286 岁 · 第三层 月亮 0.000–0.184 岁 · 第四层 月亮
  0.000–0.026 岁 · 第五层 月亮 0.000–0.004 岁 · 第六层 月亮
  0.000–0.001 岁`，`state.firdaria_periods` 仍为 9 个主周期摘要。
- 三套构建零告警，CTest 19/19、20/20、20/20；文档相对链接扫描与
  `git diff --check` 通过；LAP 冒烟通过。

## 后果

- 应用法达视图具备第五、六层字段与摘要；LAP `state.firdaria` 文本
  变长（追加第三至第六层），既有字段与前两层不变。
- 主程序每次都按 `max_level=6` 构建周期表（约 13 万条子周期），只在
  构建视图时临时占用，启动时间与重建耗时仍可接受（启动 7.80 秒）。
- 页面视觉仍不展示法达层级；视觉细节另由人工配合。

## 来源与边界

- 法达第五、六层定义、递归规则与 `deeper_subperiods` 契约沿用
  [ADR-0428](0428-western-firdaria-deeper-levels.md)；
- 应用法达视图与只读 LAP 模式沿用
  [ADR-0322](0322-app-firdaria-view-lap-state.md)；
- 本轮不新增领域算法、星历、数据或第三方资源，不改变界面视觉；不含
  法达页面、盘种或其他法达变体。
