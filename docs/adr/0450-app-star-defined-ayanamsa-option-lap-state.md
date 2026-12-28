# ADR-0450：应用通用恒星定义动态 ayanamsa 的启动选项与只读 LAP 语义状态

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`app/src/main.cpp` 新增启动参数
  `--star-defined-ayanamsa STAR:DEG`（默认关闭；星名按固定恒星目录英文名
  归一化匹配，经度须有限）与
  `StarDefinedAyanamsaOption`；在 `WesternViewModel` 初始构建与每次重建
  后，若参数启用则调用
  `make_western_star_defined_sidereal_chart_view_model` 写入
  `WesternViewModel::star_defined_sidereal_chart`（失败打印
  `通用恒星定义视图失败` 并留空）；新增只读 LAP
  `state.star_defined_sidereal_chart` 与
  `state.star_defined_sidereal_chart_list`；不改变页面、盘种、菜单、布局、
  绘制或截图
- 范围：`app/src/main.cpp`、`app/src/western_view_model.hpp`（仅追加
  `WesternViewModel::star_defined_sidereal_chart` 字段）、`docs/APP.md`、
  `docs/LAP.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；
  不新增领域算法、星历、数据文件或应用测试
- 承接：[ADR-0449](0449-app-star-defined-sidereal-view.md) 的通用恒星定义
  参数化应用视图、[ADR-0448](0448-western-star-defined-ayanamsa.md) 的
  领域 `star_ayanamsa_deg`/`star_sidereal_chart`，以及
  [ADR-0443](0443-app-spica-sidereal-view-lap-state.md) 的 Spica 视图与 LAP
  状态模式

## 背景

ADR-0449 提供参数化应用视图
`make_western_star_defined_sidereal_chart_view_model`，但没有固定默认恒星
与黄经，主程序不自动构建，LAP 也没有对应状态。为了让用户能在启动时显式
启用某个星位定义并观察只读语义状态（例如 `Regulus` 固定 150°），本轮新增
启动选项与只读 LAP 状态；默认关闭，不改变任何现有盘面与状态。

## 决定

1. 新增 `StarDefinedAyanamsaOption { western::FixedStar star;
   double longitude_deg; }` 与启动参数
   `--star-defined-ayanamsa STAR:DEG`：按 `:` 分隔星名与黄经；星名与
   `fixed_star_catalog()` 的英文名做归一化匹配（忽略大小写、空格、连字符与
   下划线，如 `spica`、`regulus`、`deneb-algedi`）；黄经用既有
   `parse_double` 解析且须有限；格式非法、未知星名未见参数时返回用法失败。
2. 参数默认关闭（`std::nullopt`）；启用时在 `WesternViewModel` 初始构建与
   每次重建后调用
   `make_western_star_defined_sidereal_chart_view_model(provider, chart,
   option.star, option.longitude_deg)` 并写入
   `WesternViewModel::star_defined_sidereal_chart`；失败打印
   `通用恒星定义视图失败` 并留空；未启用时字段保持为空。不改变
   `make_western_view_model` 的既有调用与字段。
3. 只读 LAP 新增 `state.star_defined_sidereal_chart`（摘要）与
   `state.star_defined_sidereal_chart_list`（12 条，以 ` · ` 连接）；默认
   关闭时两者为空；视图不可用或计算失败时为空。既有
   `state.spica_sidereal_chart`/`state.spica_sidereal_chart_list`、
   `state.sidereal_chart`/`state.sidereal_chart_list` 与页面、盘种、布局、
   绘制和截图不变。
4. 不新增领域 API、不改 `star_ayanamsa_deg`/`star_sidereal_chart` 或
   `ChartOptions`；不把 `--star-defined-ayanamsa` 写入 `SiderealOptions`；
   仅主程序 CLI 解析与只读语义接入。

## 验证

- 真实 LAP（启动 7.93 秒）带
  `--star-defined-ayanamsa regulus:150` 启动：`state.star_defined_sidereal_chart`
  为 `恒星黄道 · Regulus 定义 150.000° · 黄经偏移 0.190° · 12 锚点`，
  `state.star_defined_sidereal_chart_list` 为 12 条（344 字符，首条
  `太阳 本命 238.922° 恒星 238.732°`）。
- 真实 LAP（启动 7.92 秒）默认启动：两状态均为空。
- 非法参数 `--star-defined-ayanamsa bogus:150`、`regulus:abc`、`regulus`
  均以退出码 2 被拒绝（未进入窗口）。
- 应用测试 `qizheng.app` 仍通过（本轮未新增仓内 CLI 解析测试；参数与 LAP
  由真实 LAP 脚本验证）；验证结果：三套构建零告警；CTest 19/19、20/20、
  20/20；文档相对链接 0 缺失；`git diff --check` 与 LAP 冒烟通过。

## 后果

- 用户可通过启动参数显式启用任意固定恒星定义 ayanamsa 的语义视图并在
  LAP 读取；默认关闭，不影响既有视图、状态与页面。
- 页面、盘种、布局、绘制和截图不变；通用星位定义的页面展示留待人工
  配合。
- 星名归一化匹配仅覆盖固定恒星目录中的 60 颗星；未知星名与非法黄经在解析
  阶段拒绝。

## 来源与边界

- 通用恒星定义与整盘换算沿用
  [ADR-0448](0448-western-star-defined-ayanamsa.md)，参数化视图沿用
  [ADR-0449](0449-app-star-defined-sidereal-view.md)；
- 应用 Spica 视图与只读 LAP 模式沿用
  [ADR-0443](0443-app-spica-sidereal-view-lap-state.md)；
- 本轮不新增领域算法、星历、数据或第三方资源，不改界面视觉。
