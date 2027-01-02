# ADR-0579：ACG 地理线交点（Crossings）精确解析求根与只读 LAP

- 状态：已接受（2027-01-02）
- 实现状态（2027-01-02）：`include/qizheng/western.hpp`/`src/western.cpp`（`qizheng_core`）新增 `AstrocartographyCrossingOptions`、`AstrocartographyCrossing`、`AstrocartographyCrossingSet` 与 `astrocartography_crossings(chart, options)`（内部复用公开 `astrocartography` 获取各星日期真赤道 RA/δ 与 GAST，再做解析曲线 `λ(φ)` 扫描变号 + 二分求根）；应用 `western_view_model.hpp/.cpp` 新增 `WesternAcgCrossingsViewModel` 与 `make_western_acg_crossings_view_model`，`WesternViewModel` 新增可选字段 `acg_crossings`，`main.cpp` 初始与重建两处同步填充并发布只读 LAP `state.acg_crossings`/`state.acg_crossings_list`；`tests/western_test.cpp`、`tests/chart_jpl_test.cpp` 与 `app/tests/app_test.cpp` 在原测试 `failures` 检查之前新增断言；同步 `WESTERN.md`、`APP.md`、`LAP.md`、`THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不改既有 `astrocartography` 40 条线 API、`Chart`、页面或视觉。
- 范围：上述文件与文档；不依赖星历 provider、不修改 ACG 默认地心视位置几何口径。
- 关联：承接 ADR-0201（十曜 MC/IC/AC/DC 占星地理线）、ADR-0253（地点最近线筛选）与 ADR-0261（Parans 纬度带），补齐 `docs/THIRD-PARTY-GAP.md` 第 13 节 ACG 方向的“线交点”功能域。

## 背景与公开概念调研

ACG（Astro*Carto*Graphy，Jim Lewis 推广）地图上有 40 条行星角线（十曜 × MC/IC/ASC/DSC），两颗行星的线相交处表示**出生时刻这两颗不同行星同时处于星盘四角**的地理位置。本仓库此前已有线生成（ADR-0201）、最近距离（ADR-0253）、时间窗（ADR-0299）与纬度带 Parans（ADR-0261），但没有线交点（Crossings）的精确经纬度计算。

公开概念调研（仅参考公开概念说明与球面天文定义，**未查看或复制任何第三方 ACG 实现代码**，也未使用 Swiss Ephemeris）：
1. **Jim Lewis ACG Crossings 公开概念说明**（Hali 公开指南 [Astrocartography line crossings and parans, explained](https://haliknows.com/wanderlines/guide/astrocartography-line-crossings-and-parans)；另见公开概念综述 <https://tropicalastro.com/learn/how-to-read-astrocartography>）：
   - 结论：“An astrocartography line crossing is the point where two of your planets meet”——交点是**两颗（不同）行星**的线在地图上的交汇点，在该精确经纬度上出生时两星各自位于指定角点（例如金星上升与木星中天）；交点是一个**经纬度点**，而 Paran（纬度带）是该交汇性质沿同一纬度环绕全球的带状区域，二者互补不同。
   - 对应本项目现象：
     - 返回精确的 `(latitude_deg, longitude_deg)` 交点坐标而非纬度带（纬度带已有 ADR-0261）；
     - **只统计两颗不同星体**的线对交点（`first_body != second_body`），同一颗星自身的 MC 与 AC 在极圈截止边界（永昼临界纬度，天体既中天又在地平线 0°、时角 H=0）的相切点不属于行星间交汇，不计入——实测未过滤时首条会混入 `太阳中天×太阳上升`（纬度 66.968°），过滤后首条变为纯粹的 `太阳中天×火星上升`；
     - 几何口径与 ADR-0201 完全一致：地心视位置日期真赤道 RA/δ，MC/IC 为常数经线 `RA ∓ … − GAST`，AC/DC 为几何地平 `cos H = -tan φ tan δ`（不修正折射与视差）。
2. **球面天文几何推导（自行推导，无第三方代码）**：
   - 对 MC/IC：`λ_MC(φ) = RA − GAST`、`λ_IC(φ) = RA + 180° − GAST`（常数经线）；
   - 对 AC/DC：由地平高度 `sin h = sin φ sin δ + cos φ cos δ cos H = 0` 得 `cos H = −tan φ tan δ`（`|tan φ tan δ| ≤ 1` 即可升落），`H ∈ [0, 180]`；按 ADR-0201 约定 ASC 取时角 `−H`、DSC 取 `+H`，得 `λ_ASC(φ) = norm(RA − H − GAST)`、`λ_DSC(φ) = norm(RA + H − GAST)`；
   - 在每条线的有效纬度域 `[-φ_bound, +φ_bound]` 内，`H(φ)` 连续单调，因此每条线 `λ(φ)` 连续；两线交点的必要条件即 `λ_a(φ) = λ_b(φ)`（模 360°），等价于 `d(φ) = norm180(λ_a(φ) − λ_b(φ)) = 0`。
   - 测试中对全部返回交点独立验证物理定义：在交点经纬度处计算两颗星各自的时角 `H_local = norm180(LAST − RA)` 与地平高度 `h = asin(sin φ sin δ + cos φ cos δ cos H)`，要求 MC 线 `|H_local|≈0`、IC 线 `|H_local|≈180°`、ASC 线 `|h|≈0` 且 `sin(H) ≤ 0`（东半平面，含边界）、DSC 线 `|h|≈0` 且 `sin(H) ≥ 0`（西半平面）——直接验证“两颗不同星在该经纬度确实同时位于指定角点”。使用 `sin(H)` 判东西半球避免了 `H = ±180°` 归一化环绕歧义（极圈边界处 ASC 时角可恰为 −180°/0°）。

## 决定

1. **领域 API（`western.hpp`/`western.cpp`，`qizheng_core`）**：
   - `AstrocartographyCrossingOptions{max_abs_latitude_deg = 89.0, scan_step_deg = 0.5, dedup_arc_deg = 1e-5}`（`max_abs_latitude_deg ∈ (0, 90)`、`scan_step_deg ∈ [0.05, 5]`、`dedup_arc_deg ∈ (0, 0.01]`，越界报 `astrocartography crossings: ` 前缀错误）；
   - 调用公开 `astrocartography(chart, {max_abs_latitude_deg, 1.0})` 取得 RA/δ 与 GAST（复用其全部输入校验与赤道坐标换算；`latitude_step_deg` 传 1.0 仅为满足调用校验，交点计算完全使用解析曲线不受折线网格影响）；`astrocartography` 错误原样包装前缀；
   - 显式按 `kind`（Midheaven、ImumCoeli、Ascendant、Descendant）× `kBodyOrder` 构造 40 个线引用（按 `body` 字段匹配 `bodies` 取 RA/δ 防错位）；线对 `(i, j)`（`i < j`）跳过 `a.body == b.body`；
   - 每对先求公共有效纬度区间 `[lo, hi]`（`[-φmax, φmax]` 与两星 `90 − |δ|` 的交集），为空则跳过，否则 `pair_count_checked` 加 1（本仓库十曜赤纬下默认最多 `C(40,2) − 10×C(4,2) = 720` 对）；
   - 粗扫描 `n_steps = ceil((hi − lo)/scan_step)` 等分网格，计算 `d_k = norm180(λ_a − λ_b)`：对相邻真异号（`(d_k < 0 && d_{k+1} > 0) || ...`）且跨度 `|d_{k+1} − d_k| < 180°`（排除经度 ±180° 回绕假变号）的区间做 45 次二分至机器精度，并捕获 `|d| ≤ 1e-13` 的网格点根；
   - 对候选根升序排序后按 `dedup_arc_deg` 去重，并复算两线经度差残差 `< 1e-5°` 确认；交点经度取圆均值后归一到 `(-180, 180]`；
   - 结果 `crossings` 按线对字典序、同线对内按纬度升序排列，确定性输出（测试验证两次调用逐位一致）。
2. **应用视图与只读 LAP（不改视觉）**：
   - `WesternAcgCrossingsViewModel{pair_count_checked, summary, entries, entries_text}` 与 `make_western_acg_crossings_view_model(chart, options = {})`（错误前缀 `ACG crossings view`）：条目 `<星A中文><角点>×<星B中文><角点> 纬度 <%.3f>° 经度 <%.3f>°`（如 `太阳中天×火星上升 纬度 70.265° 经度 -138.636°`，用 `fixed(v, 3)` 自带正负号格式化对齐既有视图风格），摘要 `ACG 线交点 · N 处（已查 M 对线）`；
   - `WesternViewModel` 新增 `std::optional<WesternAcgCrossingsViewModel> acg_crossings`；`main.cpp` 在初始与重建两处 ACG 时间窗填充段后同步构建填充（失败打印 stderr 留空）；
   - 只读 LAP 新增 `state.acg_crossings`（`ACG 线交点`）与 `state.acg_crossings_list`（`ACG 线交点列表`），视图不可用时为空。

## 验证

1. `qizheng.western`（纯 `Qizheng::Core`）：
   - 合成盘（GAST=45°，十曜不同黄经黄纬）求得 270 级规模的交点集（合成测试样例实测具体数见打印，所有交点逐一通过独立物理核对：两颗**不同**星体在交点经纬度处精确满足各自角点方程，误差 `< 1e-5°`，且东西半平面由 `sin(H)` 符号验证正确，包含极圈边界相切端点）；`pair_count_checked ≤ 720`；
   - **解析闭式精确算例**：构造 Sun 的 RA=100°、δ=0，Moon 的 RA=150°、δ=−30°，GAST=45°，求 Sun MC 线（常数经度 `100−45 = 55°`）与 Moon ASC 线交点：理论闭式解为 `tan φ = cos(50°)/tan(30°)` 即 `φ_exact = atan(cos 50° / tan 30°) = 48.069894810°`、经度 `55.000000000°`——实测程序结果纬度误差仅 **`7.105e-15` 度**（机器精度级），远优于 `< 1e-6°` 断言；
   - 非法 `scan_step_deg = 0` 参数拒绝。
2. `qizheng.chart_jpl`（真实 DE440s）：`astrocartography_crossings` 返回非空交点集，结果坐标均在有效经纬范围，两次调用结果逐位一致（确定性）。
3. `qizheng.app`：视图条目数与领域交点数一致，所有条目含 `×` 与 `纬度`/`经度` 且不含 `" · "`，`entries_text` 拼接核对一致。
4. 真实 LAP 0.3 冒烟（`observe.snapshot` 带 `include.node_ids` 过滤）：
   - `--jd-tdb 2451545.0 --latitude 39.9 --longitude 116.4` 启动后读取 `state.acg_crossings`：
     - 摘要 `ACG 线交点 · 270 处（已查 720 对线）`，列表共 **270 条、9715 字符**；
     - 前四条：`太阳中天×火星上升 纬度 70.265° 经度 -138.636°`、`太阳中天×木星上升 纬度 55.265° 经度 -138.636°`、`太阳中天×土星上升 纬度 64.133° 经度 -138.636°`、`太阳中天×天王星上升 纬度 69.227° 经度 -138.636°`（同一条太阳 MC 经线上不同纬度与不同行星 AC 线相交的地理分布清晰可见）；末条 `海王星下降×冥王星下降 纬度 70.786° 经度 -113.823°`；
     - `lap stop` 后无 `qizheng_app` 残留进程。
5. 三套构建、CTest、链接与差异检查：三套构建（`build`、`build-app`、`/home/wrz/jing/qizheng-build-app-warn` `-Wall -Wextra -Wpedantic`）零告警；三套 CTest 严格串行 19/19、20/20、20/20（`qizheng.western` 2.01 秒、`qizheng.chart_jpl` 4.56 秒、`qizheng.app` 8.55 秒，warn 套 `qizheng.app` 8.62 秒）；文档相对链接 6958 个 0 缺失；`git diff --check` 通过。

## 边界

- 采用与 ADR-0201 相同的地心视位置 ACG 线几何（不叠加折射、视差或周日光行差改正——若未来做地面真实角点交点，需另行明确折射模型口径）。解析求根精确到机器精度，但交点精度仍受地心 RA/δ 与 GAST 模型精度约束。
- 只输出两两线交点坐标，不做城市库名称匹配、三条线共点聚类或命理强弱解读，也不接入地图绘制视觉。

## 参考

- Hali 公开概念说明（Crossings 为两颗行星交汇点，Parans 为对应纬度带）：<https://haliknows.com/wanderlines/guide/astrocartography-line-crossings-and-parans>。
- 本仓库 ADR-0201、ADR-0253、ADR-0261、ADR-0329。
