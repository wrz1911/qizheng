# ADR-0330：应用固定恒星视位置视图与只读 LAP 语义状态

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：`app/src/western_view_model.hpp` 新增
  `WesternFixedStarViewModel`，并在 `WesternViewModel` 末尾追加
  `std::optional<WesternFixedStarViewModel> fixed_stars`；新增
  `make_western_fixed_star_view_model(provider, chart, options)`；
  `app/src/western_view_model.cpp` 对 60 颗 BSC5 子集恒星调用
  `fixed_star_position` 生成英文常用名与日期真黄道/真赤道视位置文本；
  `app/src/main.cpp` 在本命视图初始构建与每次重建后填充该字段，并新增
  只读 LAP 状态 `state.fixed_stars`；`app/tests/app_test.cpp` 增加桩盘
  测试；不改变页面、盘种、菜单、布局、绘制或截图
- 范围：`app/src/western_view_model.hpp`、
  `app/src/western_view_model.cpp`、`app/src/main.cpp`、
  `app/tests/app_test.cpp`、`docs/APP.md`、`docs/LAP.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增领域 API、
  星历、数据文件或依赖
- 承接：[ADR-0192](0192-western-fixed-stars.md) 的 60 颗 BSC5 子集固定
  恒星目录与视位置（自行运动 + 太阳引力偏折 + 周年光行差 + 岁差/章动）、
  [ADR-0207](0207-western-fixed-star-aspects.md) 的太阳引力偏折选项，
  以及 [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 20 域“尚未接入
  盘面、恒星环或 LAP”的现状

## 背景

固定恒星的领域能力已覆盖 60 颗 BSC5 子集目录、名称/Bayer 缩写与日期视
位置（ADR-0192），以及与本命锚点的相位、合相接触、赤纬/黄纬平行/反
平行、每日升落/上下中天、偕日升/没/合、入相/出相与十曜至恒星主限等。
但应用侧没有恒星视位置语义状态，LAP 无法读取这 60 颗恒星的结果；缺口
第 20 域记为“尚未接入盘面、恒星环或 LAP”。本轮沿用 ADR-0319 至
ADR-0329 的语义接入做法，只做视位置视图与只读 LAP 状态，不改变界面
视觉，也不扩展其他恒星类功能。

## 决定

1. 在应用视图模型新增 `WesternFixedStarViewModel`，并在
   `WesternViewModel` 末尾追加可选 `fixed_stars` 字段；其他盘种或失败时
   为空。
2. 新增 `make_western_fixed_star_view_model(provider, chart, options =
   {})`：以默认 `FixedStarPositionOptions`（太阳引力偏折开启）对
   `FixedStar` 枚举中的 60 颗恒星调用
   `fixed_star_position(provider, star, chart.request.jd_tdb, options)`。
3. 每颗恒星生成文本
   `Achernar 黄经 345.683° 黄纬 -59.384° 赤经 24.681° 赤纬 -57.107°`
   （英文常用名 + 日期真黄道黄经/黄纬 + 日期真赤道赤经/赤纬，各三位
   小数；黄经/赤经归一到 [0,360)，黄纬/赤纬在 [-90,90]），按
   `FixedStar` 枚举（英文名排序）顺序保存 60 条。
4. `summary` 为 `60 颗固定恒星：` 加所有文本，以 ` · ` 连接。
5. 任一恒星计算失败时返回带 `fixed star view` 上下文的错误；不改
   `Chart`、不改既有视图字段。
6. 主程序在本命视图初始构建与每次输入重建后调用上述函数并写入
   `WesternViewModel::fixed_stars`；不新增恒星环、页面、输入或选项 UI。
7. LAP 新增只读语义状态 `state.fixed_stars`（`summary`，60 颗）；视图
   不可用时为空；只读，不改变页面、盘种、布局或绘制。

## 验证

- `app/tests/app_test.cpp` 以桩盘对 60 颗恒星独立调用
  `fixed_star_position`，逐条核对文本与领域结果一致、核对汇总独立拼装
  一致，并核对非有限 `jd_tdb` 返回错误。
- 真实 LAP 读取 `state.fixed_stars` 得 `60 颗固定恒星：` 加 60 条，开头
  如 `Achernar 黄经 345.683° 黄纬 -59.384° 赤经 24.681° 赤纬 -57.107°`、
  `Acubens 黄经 134.006° 黄纬 -5.078° 赤经 134.978° 赤纬 11.757°`。
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接无缺失；
  `git diff --check` 与 LAP 冒烟通过。

## 后果

- 应用可经 LAP 读取本命时刻 60 颗固定恒星的日期视位置；每次本命视图
  重建多调用 60 次 `fixed_star_position`，只在视图重建时发生，不进入
  每帧绘制。
- 页面、盘种、视觉与截图不变；恒星相位/合相、升落/偕日、主限与恒星环
  页面尚未接入本视图，仍由领域 API 单独提供。

## 来源与边界

- 恒星目录、视位置归约与偏折选项沿用
  [ADR-0192](0192-western-fixed-stars.md) 与
  [ADR-0207](0207-western-fixed-star-aspects.md)；
- 应用语义视图与 LAP 状态做法沿用
  [ADR-0319](0319-app-primary-direction-summary-lap-state.md)、
  [ADR-0328](0328-app-aspect-pattern-view-lap-state.md) 与
  [ADR-0329](0329-app-acg-view-lap-state.md)；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉。
