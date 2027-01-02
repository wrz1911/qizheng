# ADR-0569：Meridian、Topocentric 与 Koch 十曜至六月球虚点主限

- 状态：已接受（2027-01-02）
- 实现状态（2027-01-02）：`include/qizheng/western.hpp`/`src/western.cpp`（`qizheng_core`）新增 `PrimaryDirectionMeridianLunarPoint`/`Set`、`PrimaryDirectionTopocentricLunarPoint`/`Set`、`PrimaryDirectionKochLunarPoint`/`Set` 与 `primary_directions_to_lunar_points_meridian`/`_topocentric`/`_koch`（内部复用共享 `compute_to_target_longitudes`，方向点由 `lunar_point_positions` 经 `EphemerisProvider` 抽象接口取得）；应用新增三组视图与构建函数、`WesternViewModel` 三个可选字段、6 个只读 LAP 状态；`tests/western_test.cpp`、`tests/chart_jpl_test.cpp` 与 `app/tests/app_test.cpp` 在原测试 `failures` 检查之前新增断言；同步 `WESTERN.md`、`APP.md`、`LAP.md`、`THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不改既有 API、`Chart`、页面或视觉。
- 范围：上述文件与文档；不修改 `qizheng_ephemeris` 库或 `JplEphemeris` 实现（通过 `qizheng_core` 已有的 `EphemerisProvider` 抽象接口获取虚点黄经）。
- 关联：承接 ADR-0316（Placidus 六月球虚点主限）与 ADR-0529（Regiomontanus 六月球虚点主限），补齐 `docs/THIRD-PARTY-GAP.md` 第 8 节三体系主限方向点缺口中的虚点族。

## 背景

六月球虚点（北交点、南交点、平莉莉丝、真莉莉丝、平近地点、真近地点）需要星历 `provider.lunar_points` 在 TDB 及其 ±0.5 天提供月球交点/远地点黄经（`lunar_point_positions` 中心差分算速度并校验宫头覆盖）。本仓库 Placidus（ADR-0316）与 Regiomontanus（ADR-0529）均已通过 `qizheng_core` 的 `EphemerisProvider` 抽象接口实现对应主限，而 Meridian/Topocentric/Koch 尚缺。三体系对黄道方向点（黄纬视为 0）的位置圈/赤经几何已在 ADR-0555 按 Makransky 公开文献核对，本轮直接复用，零新几何假设。

## 决定

1. **领域类型与 API**（`western.hpp`/`western.cpp`，均在 `qizheng_core`）：
   - `PrimaryDirection*LunarPoint`（`body`、`point`（`LunarPointKind`）与 8 个弧/年/TDB 字段）与各自 `Set`（额外回显 `NodeModel node_model` 字段，与 ADR-0316/0529 一致）；
   - `primary_directions_to_lunar_points_meridian`、`_topocentric`、`_koch`（签名 `(const EphemerisProvider& provider, const Chart& chart, NodeModel node_model, const PrimaryDirectionOptions& options = {})`）：固定 60 条（`body` 按 `kBodyOrder` 外循环、`point` 按 `LunarPointKind` 北交点/南交点/平莉莉丝/真莉莉丝/平近地点/真近地点内循环）；
   - 方向点黄经取自 `lunar_point_positions(provider, chart.request.jd_tdb, chart.houses, node_model)`（继承 provider 三次调用、交点取法与宫头覆盖前提），方向点黄纬恒 0；Meridian 赤经差，Topocentric/Koch 位置圈 `W`（正逆一般不互补），`direct_years ≥ 0`、`converse_years ≤ 0`；任一虚点或星体极/斜升无定义时报错。错误前缀 `Meridian/Topocentric/Koch primary directions to lunar points`（`lunar_point_positions` 失败包装为其后 `lunar points: ...` 上下文）。不修改 `Chart`、仅在求虚点位置时调用 provider。
2. **应用视图与只读 LAP（不改视觉）**：
   - 三组视图 `Western*LunarPointDirectionsViewModel` 与 `make_western_*_lunar_point_directions_view_model(provider, chart, options)`（与 ADR-0529 一致在应用侧固定采用 `NodeModel::TrueNode` 调用领域 API；失败前缀 `Meridian/Topocentric/Koch lunar point direction view: `）；条目格式 `太阳→北交点 直接 …° … 年 逆向 …° … 年`（用 `lunar_point_name`），摘要 `十曜 · 6 月球虚点 · N 条 <方法> 主限弧`；
   - `WesternViewModel` 新增 `meridian_lunar_point_directions` 等三个可选字段，`main.cpp` 初始与重建按 `*ephemeris` 与 `--primary-direction-time-key` 构建（失败打印日志并留空）；
   - 只读 LAP 新增 `state.meridian_lunar_point_directions`（`Meridian 月球虚点主限`）/`_list`、`state.topocentric_lunar_point_directions`/`_list`、`state.koch_lunar_point_directions`/`_list` 共 6 个状态。

## 验证

1. `qizheng.western`（`StubProvider`）：独立三角公式重算全部 60 条正逆弧与顺序（误差 < 1e-6°）及 `node_model` 回显；`MeanNode` 回显正确且首条弧随交点取法改变；`fail_lunar_points = true` 时三组报错且各自 `... to lunar points` 前缀精确匹配。
2. `qizheng.chart_jpl`（真实 DE440s）：`TrueNode` 三组各 60 条与顺序、`MeanNode` 的 `node_model` 回显核对。
3. `qizheng.app`：三组 60 条文本（`lunar_point_name`）、拼接、摘要与零速率报错核对。
4. 真实 LAP 0.3 冒烟（北京 `--latitude 39.9 --longitude 116.4`）：
   - `十曜 · 6 月球虚点 · 60 条 Meridian 主限弧`（60 条 3135 字符，首条 `太阳→北交点 直接 109.741° 109.741 年 逆向 250.259° 250.259 年`，末条 `冥王星→真近地点 直接 112.064° 112.064 年 逆向 247.936° 247.936 年`）；
   - `十曜 · 6 月球虚点 · 60 条 Topocentric 主限弧`（60 条 3127 字符，首条 `太阳→北交点 直接 99.225° 99.225 年 逆向 251.604° 251.604 年`，末条 `直接 94.219° 94.219 年 逆向 215.676° 215.676 年`）；
   - `十曜 · 6 月球虚点 · 60 条 Koch 主限弧`（60 条 3121 字符，首条 `太阳→北交点 直接 96.981° 96.981 年 逆向 263.019° 263.019 年`，末条 `直接 73.118° 73.118 年 逆向 208.990° 208.990 年`）；
   - 三组列表互不相同；`lap stop` 后无 `qizheng_app` 残留进程。
5. 三套构建、CTest、链接与差异检查：三套构建（`build`、`build-app`、`/home/wrz/jing/qizheng-build-app-warn` `-Wall -Wextra -Wpedantic`）零告警；三套 CTest 严格串行 19/19、20/20、20/20（`qizheng.western` 2.13 秒、`qizheng.chart_jpl` 4.54 秒、`qizheng.app` 8.82 秒，warn 套 `qizheng.app` 8.51 秒）；文档相对链接 6882 个 0 缺失；`git diff --check` 通过。

## 边界与后续

- 应用视图与 LAP 与既有 Regiomontanus 虚点主限一致默认使用 `TrueNode`；领域 API 已支持调用方显式传入 `MeanNode`/`TrueNode`。三体系主限方向点仅剩固定恒星（`provider` 恒星视位置，跨 `western_stars.hpp`/`qizheng_ephemeris` 层）未接入。

## 参考

- 本仓库 ADR-0316、ADR-0529、ADR-0555、ADR-0563～0568。
