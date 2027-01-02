# ADR-0567：Meridian、Topocentric 与 Koch 十曜至十二宫头映点主限

- 状态：已接受（2027-01-02）
- 实现状态（2027-01-02）：`include/qizheng/western.hpp`/`src/western.cpp`（`qizheng_core`）新增 `PrimaryDirectionMeridianHouseCuspAntiscion`/`Set`、`PrimaryDirectionTopocentricHouseCuspAntiscion`/`Set`、`PrimaryDirectionKochHouseCuspAntiscion`/`Set` 与 `primary_directions_to_house_cusp_antiscia_meridian`/`_topocentric`/`_koch`（内部复用共享 `compute_to_target_longitudes`）；应用新增三组视图模型与构建函数、`WesternViewModel` 三个可选字段、6 个只读 LAP 状态；`tests/western_test.cpp`、`tests/chart_jpl_test.cpp` 与 `app/tests/app_test.cpp` 在原测试 `failures` 检查之前新增断言；同步 `WESTERN.md`、`APP.md`、`LAP.md`、`THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不改既有 API、`Chart`、页面或视觉。
- 范围：上述文件与文档；不新增星历调用或外部数据。
- 关联：承接 ADR-0433（Placidus 十曜至十二宫头映点主限）与 ADR-0543（Regiomontanus 宫头映点主限），继续补 `docs/THIRD-PARTY-GAP.md` 第 8 节三体系“其余方向点”缺口。

## 背景与公开调研记录（含主限学派取舍）

本轮继续扩展三体系的纯黄道方向点覆盖（宫头映点与对映点）。方向点取 `house_cusp_antiscia(chart)` 的 12 个宫头各自映点（`normalize(180° − λ_c)`）与对映点（`normalize(−λ_c)`）黄经（黄纬 0），与 ADR-0433/0543 范围一致；主限弧几何沿用 ADR-0555/0563 已按 Makransky 公开文献核对的赤经/位置圈 `W` 口径。

本轮亦专项检索了接手卡缺口中的“极点下独立变体（directions under poles）”公版原始文献，调研成果记录如下供后续专门深入（本轮**不仓促实现**该学派）：
- 原始出处：Sepharial（R.C. Smith / Raphael 传统）*Directional Astrology*（1921, D. McKay），公版扫描与文本层见 [IAPSOP 公开 PDF](http://www.iapsop.com/ssoc/1921__sepharial___directional_astrology.pdf)（Chapter “DIRECTIONS UNDER POLES”, pp. 71–72）及 [archive.org 哈佛藏本](https://ia801408.us.archive.org/32/items/DirectionalAstrology/DirectionalAstrology.pdf)；旁证 [J. D. Parkes, *The Star Being*（1839 公版，美国国会图书馆藏本）](https://tile.loc.gov/storage-services/public/gdcmassbookdig/starbeingcomplet00park/starbeingcomplet00park.pdf)（“The Moon to the Conjunction of Saturn” 完整对数算例表）。
- 已核实还原的极点公式（经 Sepharial p.71 对数表逐位验证）：在 significator 自身极 `P` 下作方向；`prop = 90° × MD / SA`（地平下取夜半弧与距天底的 MD），`AD_p = MD − prop`，`tan P = sin(AD_p) / tan(|δ|)`。原书 Ruskin 太阳算例 `prop = 88°57′`、`AD_p = 19°47′`（`log sin = 9.52951`）、`δ = 15°13′`（`log tan = 9.43458`）相加得 `log tan P = 10.09493` → `P = 51°13′`（中天 `P=0`、地平 `P=φ`，与原书文字一致）。
- 未在本轮实现的原因（遵循“无十足把握不把半套古典分支硬编码入库”）：Sepharial/Raphael 该法后续还包含目标星“取与赤纬相当的黄道经度而非本身黄经”（原书 p.7 明示）以及 OD/OA 升降半圆切换、冲相轴在极下 OD 值上 `+180°`（原书 p.72 月亮算例 `120°17′ + 31°32′ = 151°49′`、`+180° = 331°49′` 已核实）等特殊约定；仅依赖网络搜索得到的截断片段难以保证全部象限（南北赤纬、地平上下、东西侧）分支 100% 无遗漏，故本轮只交付完全由已验证几何决定的宫头映点方向族。后续若实现该学派，应取得原书 pp.71–80 完整连续原文并用书中 Ruskin、月亮至土星冲相等完整算例逐条建立基准。

## 决定

1. **领域类型与 API**（`western.hpp`/`western.cpp`，`qizheng_core`）：
   - `PrimaryDirection*HouseCuspAntiscion`（`body`、`house`（`std::uint8_t` 1..12）、`kind`（`AntiscionKind`）与 8 个弧/年/TDB 字段）与各自 `Set`；
   - `primary_directions_to_house_cusp_antiscia_meridian`、`_topocentric`、`_koch`：固定 240 条（10 星 × 12 宫头 × 2 类），排序 `body`（`kBodyOrder`）→ `house`（1..12）→ `kind`（映点、对映点），含宫头 1（上升）与 10（中天）的映点/对映点（按宫头来源报告，与 ADR-0433 一致）；
   - 方向点黄经取 `house_cusp_antiscia(chart)` 对应宫头的 `antiscion_longitude_deg` / `contra_antiscion_longitude_deg`（黄纬恒 0），继承其前提（十二宫头有限并覆盖映点/对映点）；Meridian 赤经差，Topocentric/Koch 位置圈 `W` 求正逆弧（正逆一般不互补，`direct_years ≥ 0`、`converse_years ≤ 0`）。错误前缀 `Meridian/Topocentric/Koch primary directions to house cusp antiscia`。不调用星历、不修改 `Chart`。
2. **应用视图与只读 LAP（不改视觉）**：
   - 三组视图模型 `Western*HouseCuspAntiscionDirectionsViewModel` 与 `make_western_*_house_cusp_antiscion_directions_view_model`（失败前缀 `Meridian/Topocentric/Koch house cusp antiscion direction view: `）；条目格式与 Regiomontanus 宫头映点视图一致：`太阳→第1宫 映点 直接 …° … 年 逆向 …° … 年`，摘要 `十曜 · 24 宫头映点 · N 条 <方法> 主限弧`；
   - `WesternViewModel` 新增 `meridian_house_cusp_antiscion_directions`、`topocentric_house_cusp_antiscion_directions`、`koch_house_cusp_antiscion_directions`；`main.cpp` 初始与重建按 `--primary-direction-time-key` 构建；
   - 只读 LAP 新增 `state.meridian_house_cusp_antiscion_directions`（`Meridian 宫头映点主限`）/`_list`、`state.topocentric_house_cusp_antiscion_directions`（`Topocentric 宫头映点主限`）/`_list`、`state.koch_house_cusp_antiscion_directions`（`Koch 宫头映点主限`）/`_list` 共 6 个状态。

## 验证

1. `qizheng.western`：独立公式 `norm(180−λ_c)`/`norm(−λ_c)` 求 24 个方向点黄经，独立三角公式重算全部 240×3 = 720 条正逆弧与顺序（误差 < 1e-6°）；零速率报错且三组前缀精确匹配。
2. `qizheng.chart_jpl`（真实 DE440s）：三体系各 240 条且排序一致、弧在 `[0,360)`。
3. `qizheng.app`：三组视图逐条文本（`第N宫` + `映点/对映点`）、拼接、摘要与零速率报错核对。
4. 真实 LAP 0.3 冒烟（北京 `--latitude 39.9 --longitude 116.4`）：
   - `十曜 · 24 宫头映点 · 240 条 Meridian 主限弧`（240 条 13397 字符，首条 `太阳→第1宫 映点 直接 56.164° 56.164 年 逆向 303.836° 303.836 年`，末条 `冥王星→第12宫 对映点 直接 188.647° 188.647 年 逆向 171.353° 171.353 年`）；
   - `十曜 · 24 宫头映点 · 240 条 Topocentric 主限弧`（240 条 13353 字符，首条 `直接 57.695°`，末条 `直接 171.901° 171.901 年 逆向 156.618° 156.618 年`）；
   - `十曜 · 24 宫头映点 · 240 条 Koch 主限弧`（240 条 13321 字符，首条 `直接 58.041°`，末条 `直接 152.143° 152.143 年 逆向 134.849° 134.849 年`）；
   - 三组列表互不相同；`lap stop` 后无 `qizheng_app` 残留进程。
5. 三套构建、CTest、链接与差异检查：三套构建（`build`、`build-app`、`/home/wrz/jing/qizheng-build-app-warn` `-Wall -Wextra -Wpedantic`）零告警；三套 CTest 严格串行 19/19、20/20、20/20（`qizheng.western` 2.18 秒、`qizheng.chart_jpl` 4.59 秒、`qizheng.app` 8.56 秒，warn 套 `qizheng.app` 8.57 秒）；文档相对链接 6868 个 0 缺失；`git diff --check` 通过。

## 参考

- 本仓库 ADR-0433、ADR-0543、ADR-0555、ADR-0563～0566；
- Sepharial, *Directional Astrology*（1921, 公版，IAPSOP/archive.org）pp. 71–72；J. D. Parkes, *The Star Being*（1839, 公版，LOC）主限对数表。
