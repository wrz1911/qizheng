# ADR-0568：Meridian、Topocentric 与 Koch 十曜至扩展中点主限

- 状态：已接受（2027-01-02）
- 实现状态（2027-01-02）：`include/qizheng/western.hpp`/`src/western.cpp`（`qizheng_core`）新增 `PrimaryDirectionMeridianExtendedMidpoint`/`Set`、`PrimaryDirectionTopocentricExtendedMidpoint`/`Set`、`PrimaryDirectionKochExtendedMidpoint`/`Set` 与 `primary_directions_to_extended_midpoints_meridian`/`_topocentric`/`_koch`（内部复用共享 `compute_to_target_longitudes`）；应用新增三组视图与构建函数、`WesternViewModel` 三个可选字段、6 个只读 LAP 状态；`tests/western_test.cpp`、`tests/chart_jpl_test.cpp` 与 `app/tests/app_test.cpp` 在原测试 `failures` 检查之前新增断言；同步 `WESTERN.md`、`APP.md`、`LAP.md`、`THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不改既有 API、`Chart`、页面或视觉。
- 范围：上述文件与文档；不新增星历调用或外部数据。
- 关联：紧接 ADR-0563～0567，承接 ADR-0321（Placidus 扩展中点主限）、ADR-0531/0538（Regiomontanus 扩展中点主限及视图）与 ADR-0245（`chart_midpoints_extended`），收尾三体系的纯黄道方向点族扩展。

## 背景

扩展中点由 19 个锚点（十曜、上升、中天与七赫尔墨斯点）组成 `C(19,2)=171` 对，每对取 direct（较短弧中点）与 opposite（对点）黄纬为 0 的黄道点，共 342 个方向点。Placidus（ADR-0321）与 Regiomontanus（ADR-0531）已有十曜至扩展中点主限，三体系尚缺。中点作为黄道无黄纬方向点，其位置圈/赤经几何与宫头/赫尔墨斯点一致（沿用 ADR-0555 已按 Makransky 公开文献核对的位置圈 `W` 与赤经公式）。

## 决定

1. **领域类型与 API**（`western.hpp`/`western.cpp`，`qizheng_core`）：
   - `PrimaryDirection*ExtendedMidpoint`（`body`、`first`/`second`（`ExtendedMidpointAnchor`）、`opposite`（`bool`）与 8 个弧/年/TDB 字段）与各自 `Set`；
   - `primary_directions_to_extended_midpoints_meridian`、`_topocentric`、`_koch`：固定 3420 条（`body` 按 `kBodyOrder`、中点对按 `chart_midpoints_extended` 的 `positions` 顺序、每对先 direct 后 opposite）；方向点黄经取 `direct_longitude_deg`/`opposite_longitude_deg`（黄纬恒 0），继承 `chart_midpoints_extended` 的全部前提；
   - Meridian 取赤经差，Topocentric/Koch 用位置圈 `W`（正逆一般不互补），`direct_years ≥ 0`、`converse_years ≤ 0`；任一方向点或星体极/斜升坐标无定义时报错不跳过。错误前缀 `Meridian/Topocentric/Koch primary directions to extended midpoints`（`chart_midpoints_extended` 失败包装为其后 `extended midpoints` 上下文）。不调用星历、不修改 `Chart`。
2. **应用视图与只读 LAP（不改视觉）**：
   - 三组视图与 `make_western_*_extended_midpoint_directions_view_model`（失败前缀 `Meridian/Topocentric/Koch extended midpoint direction view: `）；条目格式 `太阳→太阳/月亮 直接 …° … 年 逆向 …° … 年`（对点含 ` 对点`，用 `extended_midpoint_anchor_name`、三位小数、逆向年数绝对值），摘要 `十曜 · 171 对扩展中点 · N 条 <方法> 主限弧`；
   - `WesternViewModel` 新增 `meridian_extended_midpoint_directions` 等三个可选字段，`main.cpp` 初始与重建按 `--primary-direction-time-key` 构建；
   - 只读 LAP 新增 `state.meridian_extended_midpoint_directions`（`Meridian 扩展中点主限`）/`_list`、`state.topocentric_extended_midpoint_directions`/`_list`、`state.koch_extended_midpoint_directions`/`_list` 共 6 个状态。

## 验证

1. `qizheng.western`：39.9°N 桩盘独立三角公式重算全部 **3420 × 3 = 10260 条**正逆弧与顺序（误差 < 1e-6°）；171 对中点基线核对；零速率三组报错。
2. `qizheng.chart_jpl`（真实 DE440s 北京盘）：三体系各 3420 条且跨方法顺序完全一致。
3. `qizheng.app`：三组全量 3420 条文本（含 ` 对点`）、拼接、摘要与零速率报错逐字核对。
4. 真实 LAP 0.3 冒烟（北京 `--latitude 39.9 --longitude 116.4`）：
   - `十曜 · 171 对扩展中点 · 3420 条 Meridian 主限弧`（3420 条 193189 字符，首条 `太阳→太阳/月亮 直接 4.058° 4.058 年 逆向 355.942° 355.942 年`，末条 `冥王星→胜利点/复仇点 对点 直接 14.122° 14.122 年 逆向 345.878° 345.878 年`）；
   - `十曜 · 171 对扩展中点 · 3420 条 Topocentric 主限弧`（3420 条 192717 字符，首条 `直接 4.714°`，末条 `直接 10.762° 10.762 年 逆向 348.488° 348.488 年`）；
   - `十曜 · 171 对扩展中点 · 3420 条 Koch 主限弧`（3420 条 192453 字符，首条 `直接 4.861°`，末条 `直接 6.621° 6.621 年 逆向 353.379° 353.379 年`）；
   - 三组列表互不相同；`lap stop` 后无 `qizheng_app` 残留进程。
5. 三套构建、CTest、链接与差异检查：三套构建（`build`、`build-app`、`/home/wrz/jing/qizheng-build-app-warn` `-Wall -Wextra -Wpedantic`）零告警；三套 CTest 严格串行 19/19、20/20、20/20（`qizheng.western` 2.18 秒、`qizheng.chart_jpl` 4.48 秒、`qizheng.app` 8.57 秒，warn 套 `qizheng.app` 8.50 秒）；文档相对链接 6875 个 0 缺失；`git diff --check` 通过。

## 边界与后续

- 三体系纯黄经方向点族至此已覆盖星体间、十二宫头、七赫尔墨斯点、四辅助点、十曜/宫头映点、本命中点与扩展中点；仍需星历的月球虚点（provider）、固定恒星（provider）方向点，以及非方向点类的世俗相位角、独立主限盘面仍属后续缺口。

## 参考

- 本仓库 ADR-0245、ADR-0321、ADR-0531、ADR-0538、ADR-0555、ADR-0563～0567。
