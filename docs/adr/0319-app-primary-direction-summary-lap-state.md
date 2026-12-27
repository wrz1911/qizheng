# ADR-0319：应用主限方向汇总与 LAP 语义状态

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：`app/src/western_view_model.hpp` 新增
  `WesternPrimaryDirectionRow`、`WesternPrimaryDirectionsViewModel`、
  `make_western_primary_directions_view_model` 与
  `WesternViewModel::primary_directions`；`app/src/western_view_model.cpp`
  调用十一个主限方向 API 生成十一条方向族汇总与四角方向逐条文本；
  `app/src/main.cpp` 在本命视图初始构建与每次重建时填充，并新增只读 LAP
  状态 `state.primary_directions`、`state.primary_angle_directions`；
  `app/tests/app_test.cpp` 增加桩 provider 主限视图测试；不改变页面、
  盘种、菜单、布局、绘制或截图
- 范围：`app/src/western_view_model.hpp`、
  `app/src/western_view_model.cpp`、`app/src/main.cpp`、
  `app/tests/app_test.cpp`、`docs/APP.md`、`docs/LAP.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增领域 API、
  星历、数据文件或依赖
- 承接：[ADR-0202](0202-western-primary-direction-arcs.md) 至
  [ADR-0318](0318-western-primary-direction-midpoints.md) 的主限方向族，
  以及 [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 24 域“主限领域
  API 未接入盘面/LAP”的现状
- 决定：先把已实现的主限方向族接入应用视图模型与只读 LAP 语义状态，
  不改动任何界面视觉；应用以默认 `PrimaryDirectionOptions`（1°/年、
  365.2422 天/年、`InMundo`）与显式 `NodeModel::TrueNode` 构建汇总

## 背景

主限领域 API 已覆盖四角、行星至行星、黄道平行/反平行、十二宫头、
rapt parallel、mundane parallel、七赫尔墨斯点、四辅助点、六月球虚点、
六十固定恒星与本命中点（ADR-0202 至 ADR-0318），但应用没有主限页面、
盘种、菜单或 LAP 状态。界面视觉细节需人工配合，本轮按“语义接入”
做法，先为自动化核对与后续页面提供只读汇总；不改盘种、页面、布局与
绘制。

## 决定

1. `WesternPrimaryDirectionsViewModel` 保存：
   - `rows`：十一条方向族的汇总行，按固定顺序：
     角度（`primary_directions`）、星对（`primary_directions_between_bodies`）、
     黄道平行（`primary_directions_zodiacal_parallels`）、宫头
     （`primary_directions_to_house_cusps`）、联合
     （`primary_directions_rapt_parallels`）、世界
     （`primary_directions_mundane_parallels`）、赫尔墨斯点
     （`primary_directions_to_hermetic_lots`）、辅助点
     （`primary_directions_to_auxiliary_points`）、月虚点
     （`primary_directions_to_lunar_points`，应用显式使用
     `NodeModel::TrueNode`）、恒星（`primary_directions_to_fixed_stars`）
     与中点（`primary_directions_to_midpoints`）；每行
     `value` 为“N 条 · 直接弧 min°–max°”（空集仅“N 条”）；
   - `angle_directions`：四角方向 40 条逐条文本，格式
     `日→中天 直接 176.448° 逆向 183.552°`（以 ` · ` 连接，星体用应用
     短名，目标用 `primary_direction_target_name`）。
2. `WesternViewModel` 追加 `std::optional<WesternPrimaryDirectionsViewModel>
   primary_directions`；主程序在本命视图初始构建与每次重建成功后调用
   `make_western_primary_directions_view_model(*ephemeris, chart)` 填充；
   其他盘种或汇总失败时为空。
3. 视图模型函数逐个调用十一个方向 API；任一方向族失败时返回带其错误
   上下文的错误（不修改 `Chart`、不改变其他视图字段）；应用在失败时向
   stderr 打印并令主限语义为空，不影响既有页面与其他 LAP 状态。
4. LAP 新增只读状态：
   - `state.primary_directions`：十一条方向族以 ` · ` 连接（每族
     `标签 值`，如 `角度 40 条 · 直接弧 3.674°–357.062°`）；
   - `state.primary_angle_directions`：四角方向 40 条文本。
5. 应用测试的 `StubProvider` 补充圆形地球轨道与位于原点的太阳
   `barycentric_state`，使 `fixed_star_position` 在 app 测试中可运行；
   只影响该桩 provider，不进入领域或真实应用路径。测试核对 11 条标签、
   各固定条数（40/90/120/90/90/70/40/60/1320）、黄道平行与恒星条数
   与领域一致、四角文本 40 条与 NaN 上升报错。
6. 不改变盘种菜单、页面布局、绘制、截图或既有 LAP 对象；不新增主限
   页面或盘种（后续视觉接入需人工配合）。

## 验证

- `qizheng.app` 测试通过：主限视图 11 行标签顺序、固定条数、黄道平行
  与恒星条数与领域 API 一致、四角方向 40 条文本、上升非有限时报错；
  既有 app 测试全部通过。
- 真实 LAP 读取得：`state.primary_directions` 为
  `角度 40 条 · 直接弧 3.674°–357.062° · 星对 90 条 · 直接弧
  0.122°–61.676° · 黄道平行 288 条 · … · 恒星 600 条 · … · 中点
  1320 条 · 直接弧 0.002°–86.702°`；
  `state.primary_angle_directions` 以 `日→中天 直接 176.448° 逆向
  183.552° · 日→天底 …` 开头。
- 三套构建零告警；CTest 19/19、20/20、20/20；文档相对链接无缺失；
  `git diff --check` 与 LAP 冒烟通过。

## 后果

- 应用可经 LAP 读取主限方向族的条数、直接弧范围与四角方向逐条弧；
  每次本命视图重建额外计算十一次主限方向（其中月球虚点与固定恒星需
  provider），只在视图重建时发生，不进入每帧绘制。
- 页面、盘种、视觉与截图不变；后续页面可复用
  `WesternViewModel::primary_directions`。

## 来源与边界

- 各方向族的定义、公式、前置与边界沿用 ADR-0202 至 ADR-0318；
- 本轮不新增领域算法、星历、数据或第三方资源；应用汇总的数值范围与
  逐条文本均直接来自既有领域 API。
