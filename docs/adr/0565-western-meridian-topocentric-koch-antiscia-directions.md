# ADR-0565：Meridian、Topocentric 与 Koch 十曜至十曜映点主限

- 状态：已接受（2027-01-02）
- 实现状态（2027-01-02）：`include/qizheng/western.hpp`/`src/western.cpp`（`qizheng_core`）新增 `PrimaryDirectionMeridianAntiscionPoint`/`Set`、`PrimaryDirectionTopocentricAntiscionPoint`/`Set`、`PrimaryDirectionKochAntiscionPoint`/`Set` 与 `primary_directions_to_antiscia_meridian`/`_topocentric`/`_koch`（内部薄包装 `compute_to_antiscion_variant` 复用共享 `compute_to_target_longitudes` 求值器）；应用新增三组视图模型与构建函数、`WesternViewModel` 三个可选字段、6 个只读 LAP 状态；`tests/western_test.cpp`、`tests/chart_jpl_test.cpp` 与 `app/tests/app_test.cpp` 在原测试 `failures` 检查之前新增断言；同步 `WESTERN.md`、`APP.md`、`LAP.md`、`THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不改既有 API、`Chart`、页面或视觉。
- 范围：上述文件与文档；不新增星历调用或外部数据。
- 关联：紧接 ADR-0563/0564，承接 ADR-0426（Placidus 十曜至映点主限）、ADR-0528（Regiomontanus 映点主限）与 ADR-0420（`antiscion_positions` 至点轴镜像映射），继续补 `docs/THIRD-PARTY-GAP.md` 第 8 节三体系“其余方向点”缺口。

## 背景与口径核对

映点（antiscion）与对映点（contra-antiscion）以巨蟹 0°/摩羯 0° 至点轴为镜像（黄经公式 `antiscion(λ) = normalize(180° − λ)`、对映点 `normalize(−λ)`），是古典主限重要方向点族。Placidus（ADR-0426）与 Regiomontanus 体系已有十曜至映点/对映点主限，Meridian/Topocentric/Koch 尚缺。

本轮复用本仓库已公开的 `antiscion_positions`（只取其中十曜来源的前 10 项，对应 `source` 按 `kBodyOrder` 排列，不含上升/中天映点，与 Placidus ADR-0426 的 200 条范围完全一致）求出 20 个方向点黄经，黄纬恒取 0；主限几何沿用 ADR-0555/0563/0564 已按 Makransky 公开文献核对过的位置圈 `W` 与赤经公式（方向点无黄纬，`InMundo` 星体保留视黄纬，`InZodiaco` 星体黄纬置 0），未采用任何闭源或 GPL 代码。

## 决定

1. **领域类型与 API**（`western.hpp`/`western.cpp`，`qizheng_core`）：
   - `PrimaryDirection*AntiscionPoint`（字段 `body`、`source`（映点来源星）、`kind`（`AntiscionKind`：`Antiscion`/`ContraAntiscion`）与 8 个弧/年/TDB 字段）与各自 `Set`（字段同前几个 ADR）；
   - `primary_directions_to_antiscia_meridian`、`_topocentric`、`_koch`：固定 200 条（`body` 按 `kBodyOrder` 外循环、`source` 按 `kBodyOrder` 中循环、`kind` 映点/对映点内循环，含星体到自身映点与对映点的方向）；
   - Meridian 取赤经差；Topocentric/Koch 用位置圈 `W` 求正逆弧（direct 与 converse 在不同极下求得，弧在 `[0,360)` 一般不必互补，1e-9° 内归零；`direct_years ≥ 0`、`converse_years ≤ 0`）；方向点黄经取 `antiscion_positions(chart)` 前 10 锚点对应的映点/对映点黄经（黄纬 0），继承其前提（十曜与上升/中天黄经有限、宫头有限等）。错误前缀 `Meridian/Topocentric/Koch primary directions to antiscia`。内部复用共享 `compute_to_target_longitudes`，不调用星历、不修改 `Chart`。
2. **应用视图与只读 LAP（不改视觉）**：
   - `WesternMeridianAntiscionDirectionsViewModel` 等三个视图与 `make_western_meridian_antiscion_directions_view_model` 等函数（失败前缀 `Meridian/Topocentric/Koch antiscion direction view: `）；条目格式与 Regiomontanus 映点视图一致：`太阳→月亮 映点 直接 …° … 年 逆向 …° … 年`（用 `antiscion_kind_name`，三位小数，逆向年数取绝对值），摘要 `十曜 · 20 映点 · N 条 <Meridian|Topocentric|Koch> 主限弧`；
   - `WesternViewModel` 新增 `meridian_antiscion_directions`、`topocentric_antiscion_directions`、`koch_antiscion_directions`；`main.cpp` 初始与重建按 `--primary-direction-time-key` 构建；
   - 只读 LAP 新增 `state.meridian_antiscion_directions`（`Meridian 映点主限`）/`_list`、`state.topocentric_antiscion_directions`（`Topocentric 映点主限`）/`_list`、`state.koch_antiscion_directions`（`Koch 映点主限`）/`_list` 共 6 个状态。

## 公开口径与几何不变量发现（球面几何自证）

推导并双向验证了星体至自身映点弧的一个重要几何性质：
- 映点黄经为 `λ' = 180° − λ` 且方向点黄纬恒为 0。当星体本身黄纬也为 0（即 `InZodiaco` 或视黄纬为 0）时，其赤纬 `δ = asin(sin λ · sin ε)` 与映点赤纬 `δ' = asin(sin(180°−λ)·sin ε)` **严格相等**（因 `sin(180°−λ)=sin λ`）。
- 同一 owner 极 `P` 下 `W(x) = RA(x) − asin(tan P · tan δ_x)`，两点相减时 `asin(tan P · tan δ)` 项**严格抵消**，因此 Topocentric/Koch 的 direct 弧退化为赤经差，**在 `InZodiaco` 下任意星体指向自身映点的 direct 弧在 Meridian、Topocentric、Koch 三法中严格相等**。
- 反之，若星体视黄纬非零（`InMundo` 下 β≠0），星体赤纬与黄纬 0 的映点赤纬不等，抵消条件破坏，三法 direct 弧随之分化。本发现已同时写成双向单元测试（`InZodiaco` 全 10 星自身映点三法差 < 1e-8° 验证相等；`InMundo` 非零黄纬金星自身映点断言三法不全等），既验证了实现的球面一致性也验证了黄纬分支没有混用。

## 验证

1. `qizheng.western`：独立三角公式重算全部 200 条正逆弧（误差 < 1e-6°）、顺序（`body`/`source`/`kind`）与计数；映点黄经本身用独立公式 `norm(180−λ)`/`norm(−λ)` 计算；另加“自身映点三法相等”的双向几何不变量测试；零速率与 NaN 宫头报错且前缀正确。
2. `qizheng.chart_jpl`（真实 DE440s）：三体系各 200 条与 `body`/`source`/`kind` 顺序核对。
3. `qizheng.app`：三组 200 条视图逐条文本、` · ` 拼接、摘要与零速率报错核对。
4. 真实 LAP 0.3 冒烟（北京 `--latitude 39.9 --longitude 116.4`）：
   - `十曜 · 20 映点 · 200 条 Meridian 主限弧`（200 条 10969 字符，首条 `太阳→太阳 映点 直接 66.603° 66.603 年 逆向 293.397° 293.397 年`，末条 `冥王星→冥王星 对映点 直接 111.182° 111.182 年 逆向 248.818° 248.818 年`）；
   - `十曜 · 20 映点 · 200 条 Topocentric 主限弧`（200 条 10919 字符，首条太阳自身映点同为 `66.603°`（太阳视黄纬近 0 故至小数三位与 Meridian 相同），末条 `冥王星→冥王星 对映点 直接 93.420° 93.420 年 逆向 217.274° 217.274 年`）；
   - `十曜 · 20 映点 · 200 条 Koch 主限弧`（200 条 10881 字符，末条 `冥王星→冥王星 对映点 直接 72.421° 72.421 年 逆向 210.057° 210.057 年`）；
   - 三组列表互不相同；`lap stop` 后无 `qizheng_app` 残留进程。
5. 三套构建、CTest、链接与差异检查：三套构建（`build`、`build-app`、`/home/wrz/jing/qizheng-build-app-warn` `-Wall -Wextra -Wpedantic`）零告警；三套 CTest 严格串行 19/19、20/20、20/20（`qizheng.western` 2.19 秒、`qizheng.chart_jpl` 4.57 秒、`qizheng.app` 8.54 秒，warn 套 `qizheng.app` 8.53 秒）；文档相对链接 6854 个 0 缺失；`git diff --check` 通过。

## 边界与后续

- 本轮仅覆盖十曜来源的映点与对映点（不含 Asc/MC 映点、宫头映点、月球虚点、中点、恒星方向点与世俗相位角）。

## 参考

- 本仓库 ADR-0420、ADR-0426、ADR-0528、ADR-0555、ADR-0563、ADR-0564；
- 至点轴镜像几何与 Makransky 主限公开位置圈/赤经口径（见 ADR-0551/0555 与 ADR-0563 引用来源）。
