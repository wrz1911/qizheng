# ADR-0566：Meridian、Topocentric 与 Koch 十曜至本命中点主限

- 状态：已接受（2027-01-02）
- 实现状态（2027-01-02）：`include/qizheng/western.hpp`/`src/western.cpp`（`qizheng_core`）新增 `PrimaryDirectionMeridianMidpoint`/`Set`、`PrimaryDirectionTopocentricMidpoint`/`Set`、`PrimaryDirectionKochMidpoint`/`Set` 与 `primary_directions_to_midpoints_meridian`/`_topocentric`/`_koch`（内部 `compute_to_midpoint_variant` 复用共享 `compute_to_target_longitudes`）；应用新增三组视图与构建函数、`WesternViewModel` 三个可选字段、6 个只读 LAP 状态；`tests/western_test.cpp`、`tests/chart_jpl_test.cpp` 与 `app/tests/app_test.cpp` 在原测试 `failures` 检查之前新增断言；同步 `WESTERN.md`、`APP.md`、`LAP.md`、`THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不改既有 API、`Chart`、页面或视觉。
- 范围：上述文件与文档；不新增星历调用或外部数据。
- 关联：紧接 ADR-0563/0564/0565，承接 ADR-0318（Placidus 十曜至本命中点主限）与 ADR-0530/0537（Regiomontanus 本命中点主限及视图），继续补 `docs/THIRD-PARTY-GAP.md` 第 8 节三体系“其余方向点”缺口。

## 背景与口径核对

本命中点（66 对中点 × direct/opposite = 132 个方向极点）在 Placidus（ADR-0318）与 Regiomontanus（ADR-0530）已有十曜主限，Meridian/Topocentric/Koch 三体系此前未覆盖。中点本身是黄道上的点（`chart_midpoints` 的 direct 较短弧中点与 opposite 对点，黄纬取 0），其位置圈/赤经处理与宫头、辅助点、映点等同属“黄纬为 0 的黄道方向点”（与 ADR-0555/0563 核对的 Makransky 公开位置圈几何一致）。本轮直接复用已验证的共享求值器与公开中点函数，不做任何新几何假设或外部闭源抓取。

## 决定

1. **领域类型与 API**（`western.hpp`/`western.cpp`，`qizheng_core`）：
   - `PrimaryDirection*Midpoint`（字段 `body`、`first`、`second`（`MidpointAnchor`）、`opposite`（`bool`）与 8 个弧/年/TDB 字段）与各自 `Set`（含 `natal_jd_tdb`/`ramc_deg`/`arc_deg_per_year`/`year_days`/`frame`/`directions`）；
   - `primary_directions_to_midpoints_meridian`、`_topocentric`、`_koch`：固定 1320 条（`body` 按 `kBodyOrder` 外循环、中点对按 `chart_midpoints` 的 `positions` 顺序（66 对，`first < second`）、每对先 `opposite=false` 后 `opposite=true`）；方向点黄经分别取 `direct_longitude_deg` 与 `opposite_longitude_deg`（黄纬 0），继承 `chart_midpoints` 的全部前提；
   - 几何规则与宫头/七点/四点/映点版完全一致（Meridian 赤经差，Topocentric/Koch 在相应极点下取 `W` 正逆弧，正逆一般不互补；`direct_years ≥ 0`、`converse_years ≤ 0`）。任一方向点或星体在对应极/斜升坐标下无定义时整体报错（不静默跳过），错误前缀 `Meridian/Topocentric/Koch primary directions to midpoints`；`chart_midpoints` 失败包装为其后上下文。不调用星历、不修改 `Chart`。
2. **应用视图与只读 LAP（不改视觉）**：
   - `Western*MidpointDirectionsViewModel` 与 `make_western_*_midpoint_directions_view_model`（失败前缀 `Meridian/Topocentric/Koch midpoint direction view: `）；条目格式与 Regiomontanus 本命中点视图一致：`太阳→太阳/月亮 直接 …° … 年 逆向 …° … 年`（对点时 `太阳→太阳/月亮 对点 直接 …° … 年 逆向 …° … 年`，中文锚点名、三位小数、逆向年数绝对值显示），摘要 `十曜 · 66 对中点 · N 条 <方法> 主限弧`；
   - `WesternViewModel` 新增 `meridian_midpoint_directions`、`topocentric_midpoint_directions`、`koch_midpoint_directions`；`main.cpp` 初始与重建按 `--primary-direction-time-key` 构建（失败打印日志并留空）；
   - 只读 LAP 新增 `state.meridian_midpoint_directions`（`Meridian 中点主限`）/`_list`、`state.topocentric_midpoint_directions`（`Topocentric 中点主限`）/`_list`、`state.koch_midpoint_directions`（`Koch 中点主限`）/`_list` 共 6 个状态。

## 验证

1. `qizheng.western`：39.9°N 非整度桩盘上独立三角公式重算全部 **1320 × 3 = 3960 条**正逆弧与顺序（误差 < 1e-6°）；首对中点独立均值核对；`InZodiaco` 忽略金星黄纬 NaN 三组仍各得 1320 条；零速率报错且前缀精确匹配。
2. `qizheng.chart_jpl`（真实 DE440s 北京盘）：三体系各 1320 条、跨方法排序一致且弧在 `[0,360)`。
3. `qizheng.app`：三组视图全量 1320 条文本（含 ` 对点` 标记）、` · ` 拼接、摘要逐字核对及零速率报错。
4. 真实 LAP 0.3 冒烟（北京 `--latitude 39.9 --longitude 116.4`）：
   - `十曜 · 66 对中点 · 1320 条 Meridian 主限弧`（1320 条 73931 字符，首条 `太阳→太阳/月亮 直接 4.058° 4.058 年 逆向 355.942° 355.942 年`，次条对点 `直接 184.058°` 与首条 direct 互补，末条 `冥王星→上升/中天 对点 直接 85.539° 85.539 年 逆向 274.461° 274.461 年`）；
   - `十曜 · 66 对中点 · 1320 条 Topocentric 主限弧`（1320 条 73765 字符，首条 `太阳→太阳/月亮 直接 4.714° 4.714 年 逆向 355.230° 355.230 年`，次条对点 `直接 154.282°`，末条 `直接 70.923° 70.923 年 逆向 261.126° 261.126 年`）；
   - `十曜 · 66 对中点 · 1320 条 Koch 主限弧`（1320 条 73701 字符，首条 `直接 4.861° 4.861 年 逆向 355.139° 355.139 年`，次条对点 `直接 147.984°`，末条 `直接 53.706° 53.706 年 逆向 242.628° 242.628 年`）；
   - 三组列表互不相同；`lap stop` 后无 `qizheng_app` 残留进程。
   - 注：Meridian 下一对 direct 与对点的 direct 弧严格互补（因只取赤经差，黄经相差 180° 对应赤经相差 180°）；Topocentric/Koch 由于对点赤纬相反且 owner 极固定，其两点 direct 弧不互补（次条 154.282° 与首条 4.714° 和为 158.996°），正确体现了位置圈几何差异。
5. 三套构建、CTest、链接与差异检查：三套构建（`build`、`build-app`、`/home/wrz/jing/qizheng-build-app-warn` `-Wall -Wextra -Wpedantic`）零告警；三套 CTest 严格串行 19/19、20/20、20/20（`qizheng.western` 2.16 秒、`qizheng.chart_jpl` 4.56 秒、`qizheng.app` 8.55 秒，warn 套 `qizheng.app` 8.56 秒）；文档相对链接 6861 个 0 缺失；`git diff --check` 通过。

## 参考

- 本仓库 ADR-0318、ADR-0530、ADR-0537、ADR-0555、ADR-0563～0565；
- Makransky 位置圈/赤经主限公开几何（见 ADR-0551/0555 参考）。
