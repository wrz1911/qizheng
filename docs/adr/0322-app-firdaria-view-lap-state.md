# ADR-0322：应用法达视图模型与 LAP 语义状态

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：`app/src/western_view_model.hpp` 新增
  `WesternFirdariaViewModel` 与
  `make_western_firdaria_view_model(chart, target_jd_tdb, options)`；
  `app/src/western_view_model.cpp` 调用 `firdaria_periods` 与
  `firdaria_at` 生成摘要与主周期表；`app/src/shell.hpp` 的
  `ShellViews` 末尾追加 `firdaria`；`app/src/main.cpp` 在初始视图与每次
  输入重建时构建该视图，并新增只读 LAP 状态 `state.firdaria` 与
  `state.firdaria_periods`；`app/tests/app_test.cpp` 增加桩盘测试；
  不改变页面、盘种、菜单、布局、绘制或截图
- 范围：`app/src/western_view_model.hpp`、
  `app/src/western_view_model.cpp`、`app/src/shell.hpp`、
  `app/src/main.cpp`、`app/tests/app_test.cpp`、`docs/APP.md`、
  `docs/LAP.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；
  不新增领域 API、星历、数据文件或依赖
- 承接：[ADR-0161](0161-western-firdaria.md) 至
  [ADR-0320](0320-western-firdaria-fourth-level.md) 的法达领域 API，以及
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 11 域“法达未接入盘面
  或 LAP”的现状
- 决定：先做法达的语义接入：以默认 `FirdariaOptions`（`max_level=2`、
  含节点、Equal、1 轮）求目标时刻的主/子周期与主周期表，接入应用视图
  与只读 LAP 状态；目标时刻复用共享的流年/推运/太阳弧目标，留空取星盘
  时刻（年龄 0）；不改界面视觉、不新增页面或法达选项控件

## 背景

法达领域 API 已覆盖主/子周期、昼夜序、节点位、是否含节点、1/2 轮、
AB 比例子周期、节点主周期细分与 L3/L4 细分（ADR-0161 至 ADR-0320），
但应用没有法达视图或 LAP 状态。界面视觉细节需人工配合，本轮按“语义
接入”做法，为自动化核对与后续页面提供只读摘要；不改盘种、页面、布局
与绘制。

## 决定

1. `WesternFirdariaViewModel` 保存：`natal_jd_tdb`、`target_jd_tdb`、
   `age_years`、`day_chart`、`major_ruler`、可选的
   `subperiod_ruler`/`subsubperiod_ruler`/`subsubsubperiod_ruler`、
   `summary` 与 `periods` 文本。
   - `summary` 形如
     `目标 0.000 岁 · 昼生 · 主周期 太阳 0.000–10.000 岁 · 子周期 太阳 0.000–1.429 岁`
     （年龄三位小数；节点主周期默认无子周期时不写子周期；`options.max_level`
     为 3/4 时追加“第三层 … 岁”“第四层 … 岁”）；
   - `periods` 为 9 个主周期的摘要，形如
     `月亮 0.000–9.000 岁 · 土星 9.000–20.000 岁 · … · 南交点 73.000–75.000 岁`。
2. `make_western_firdaria_view_model` 先调用 `firdaria_periods`，再调用
   `firdaria_at`；选项非法、缺太阳、非有限输入、目标早于本命或超出
   周期表时返回带 `firdaria view` 上下文的错误。不调用星历、不修改
   `Chart`、既有视图字段、盘种或界面。
3. `app/src/main.cpp`：
   - 初始构建时用星盘时刻（目标未设，年龄 0）构建法达视图；
   - 每次 `input.apply` 重建时使用共享目标时刻 `target_time`（留空取
     星盘时刻）；目标早于本命或超出默认一轮时打印 stderr 并置空该视图，
     不影响其他视图与既有状态；
   - `ShellViews::firdaria` 保存当前视图指针（末尾追加，默认空）。
4. LAP 新增只读状态：
   - `state.firdaria`：`summary` 文本；
   - `state.firdaria_periods`：`periods` 文本。
   视图不可用时两者为空。应用不新增法达页面、盘种、菜单项或选项控件；
   `max_level`/AB 等选项不通过界面暴露（领域 API 仍可直接调用）。

## 验证

- `app/tests/app_test.cpp`（桩 provider）：
  - 出生时刻（目标 = 本命时刻）：年龄 0、昼夜与领域一致、主周期与
    子周期统治者同 `firdaria_at`、摘要前缀含“目标 0.000 岁 · 昼/夜生 ·
    主周期 …”、`periods` 逐项与 `firdaria_periods` 独立拼装一致（9 个
    主周期）；
  - 1 岁目标：年龄、主/子周期与领域一致，摘要含“目标 1.000 岁”与
    主周期区间；
  - 71 岁目标：主周期北交点（70–73 岁），无子周期且摘要不含“子周期”；
  - 目标早于本命或本命后 80 年（超出默认周期表）、非法 `max_level=5`
    返回错误；
  - `max_level=4` 选项：摘要含“第三层”“第四层”，四个层级统治者均
    回填。
- 真实 LAP 读取（`qizheng_app`）：初始
  `state.firdaria` 为
  `目标 0.000 岁 · 夜生 · 主周期 月亮 0.000–9.000 岁 · 子周期 月亮 0.000–1.286 岁`；
  `state.firdaria_periods` 为 9 个主周期（月亮 0–9 … 北交点 70–73、
  南交点 73–75）。注入共享目标时刻 `2027-06-01T12:00:00` 并应用后，
  `state.firdaria` 更新为
  `目标 1.526 岁 · 夜生 · 主周期 月亮 0.000–9.000 岁 · 子周期 土星 1.286–2.571 岁`，
  `state.firdaria_periods` 不变。
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接无缺失；
  `git diff --check` 与 LAP 冒烟通过。

## 后果

- 应用可通过 LAP 读取目标时刻所在法达周期与 9 个主周期表；初始状态
  对应星盘时刻（年龄 0）。每次输入重建多调用两次法达计算（目标时刻与
  周期表），只在视图重建时发生，不进入每帧绘制。
- 页面、盘种、视觉与截图不变；后续法达页面可复用
  `WesternFirdariaViewModel`。

## 来源与边界

- 法达规则与层级沿用 ADR-0161 至 ADR-0320；
- 本轮不新增领域算法、星历、数据或第三方资源；文本格式由本仓库约定，
  不改既有 LAP 对象与界面。
