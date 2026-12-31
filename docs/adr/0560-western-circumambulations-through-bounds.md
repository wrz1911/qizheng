# ADR-0560：西洋界限绕行（circumambulations through the bounds）

- 状态：已接受（2026-12-31）
- 实现状态（2026-12-31）：`include/qizheng/western.hpp` 新增 `CircumambulationOrigin`、`CircumambulationMeasure`、`CircumambulationOptions`、`CircumambulationPeriod`、`CircumambulationSet` 与 `circumambulations`；`src/western.cpp`（`qizheng_core`）实现；应用新增 `WesternCircumambulationsViewModel`、`make_western_circumambulations_view_model`、`WesternViewModel::circumambulations` 与只读 LAP `state.circumambulations`/`_list`；`tests/western_test.cpp` 与 `app/tests/app_test.cpp` 在原测试内新增断言（并修正 `western_test` 提前返回导致后续测试不计退出码的隐患及两处历史测试笔误）；同步 `WESTERN.md`、`APP.md`、`LAP.md`、`THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不改 `Chart`、页面或视觉。
- 范围：上述文件与文档；不新增源文件、数据表、星历调用或外部依赖。
- 关联：承接 [ADR-0554](0554-western-term-distributions.md)（界限分布）与 ADR-0455（`PrimaryDirectionTimeKey` 主限时间键）；补齐 `docs/THIRD-PARTY-GAP.md` 第 8 节“绕行（circumambulations）”P1 缺口。

## 背景

`THIRD-PARTY-GAP.md` 第 8 节与接手状态列出“绕行（circumambulations）”为 P1 纯逻辑缺口（不需要新星历），与 ADR-0554 已实现的“界限分布（distributions through the bounds）”相邻。术语上 circumambulation、distribution、bounds direction 在古今资料中常被混用，因此在实现前先按公开文献口径做了专项调研，明确本轮实现的“界限绕行（circumambulations through the bounds）”几何口径，避免做成 `term_distribution` 的换皮重复品。

## 公开口径调研（先于实现完成）

1. **界限绕行是“释放点通过各界限的主限式推进”，以周日运动经过赤道的均匀时间（equinoctial periods）量度，而非黄经线性分段**：
   - 来源：[托勒密《Tetrabiblis》III.10（Loeb LCL435 p.289 公开预览检索摘要）](https://www.loebclassics.com/display/ptolemy-tetrabiblos/1940/pb_LCL435.289.xml?print)：“calculating after how many equinoctial periods the place of the following body or aspect comes to the place of the one preceding… because the equinoctial periods pass evenly through both the horizon and the mid-heaven… Whenever the prorogative and preceding place is actually on the eastern horizon, we should take the times of ascension of the degrees up to the meeting-place”（赤道时周期均匀通过地平与中天；在东方地平线上时取各黄经度的上升时间）；[Planetdance《Circumambulation through the Bounds Module》帮助文件（论坛发布页）](https://forum.jcremers.com/index.php/topic,22.msg2089.html)（注明算法口径参考 Martin Gansten, *Primary Directions: Astrology's Old Master Technique*, 2009）。
   - 一句话结论：界限绕行计算“各界限边界依次升起越过东方地平线（或在周天推进中到达释放点位置）”的主限方向序列并折成年数；斜升升起的时间可多于或少于两点间黄道经度度数之差。
   - 对应本项目现象：ADR-0554 的 `term_distribution` 已覆盖黄道经度线性分布（`years_per_degree` 线性缩放）；本轮 `circumambulations` 改用在出生地理纬度与真黄赤交角下的**斜升 OA**（Asc/Explicit 起点）或**赤经 RA**（MC 起点）量度，同一黄道宽度的界段不再对应固定年数。
2. **Asc 用斜升、MC 用赤经；in zodiaco 时目标黄道度黄纬取 0**：
   - 来源：[Skyscript 论坛《Circumambulations/Directing through the bounds》（t=9077）](https://mail.skyscript.co.uk/forums/viewtopic.php?t=9077&sid=c3a616c980d6eaff7f09b7deefa0ff55&view=print)（回帖：“with Ptolemaic directions, as you say: directing the Asc by oblique ascension, the MC by right ascension... although the promissors are unchanged”）；Planetdance 帮助：“All directions are calculated 'in zodiaco'. This means that the bound cusp positions are taken to be the zodiacal degree (without latitude). However, the declination of the degree occupied by the bound cusp means that the time taken for the aspect to form may be more or less than number of ecliptic degrees”。
   - 一句话结论：起推点位于东方上升（Asc）时按斜升 OA 量度，位于中天（MC）时按赤经 RA 量度；作为推进目标的界边界取黄道经度本身（黄纬 β=0），其斜升/赤经由黄赤交角换算。
   - 对应本项目现象：本仓库 `western.cpp` 已有经主限测试验证的 `equatorial_from_ecliptic` 与斜升公式 `OA = normalize(RA − asin(tan φ · tan δ))`（与 ADR-0551 星体间主限一致），直接复用；`Midheaven` 起点使用 RA（与纬度无关），`Ascendant` 与 `Explicit` 起点使用 OA。
3. **时间键：Ptolemy 键 1°/年与 Naibod 键约 59′08″/年，速率含义是“每年对应的赤道弧长”**：
   - 来源：Planetdance 帮助：“The Ptolemaic key may be used - one year of life for each degree that passes the midheaven. Alternatively the naibod key may be used which is 59 minutes, 8 seconds of arc per annum, which is equivalent to the average daily motion of the Sun.”
   - 一句话结论：Ptolemy 键每度赤道弧折 1 年，Naibod 键按太阳平均日运动约 59′08″ 弧折 1 年；弧越长则经历年数越久，年数 = 弧 / 每年弧长。
   - 对应本项目现象：直接复用本仓库 ADR-0455 的 `PrimaryDirectionTimeKey`（`Ptolemy = 1.0`、`Naibod = 360/365.2422 ≈ 0.9856473` 即 59′08.33″、`Cardan = 74/75` 即 59′12″）及 `primary_direction_arc_deg_per_year` 与 `primary_direction_time_key_name`，与既有主限完全一致，另允许 `arc_deg_per_year` 自定义覆盖。`years = arc_deg / rate`（不是乘 rate）。
4. **术语混用与恒星黄道脱钩陷阱（排除错误方向）**：
   - 来源：① [AstrologyNew《What Are Bounds Directions?》](https://astrologynew.com/guides/bounds-directions/) 提醒 circumambulation（period method）与 bounds directions（direction hits）容易混淆，而古文中 distribution 与 circumambulation 亦常互称；② [Planetdance 同帖后续回复](https://forum.jcremers.com/index.php/topic,22.msg2089.html) 中作者与使用者排查出的“恒星黄道 bug”：简单把热带 `Asc`/`MC` 减去 ayanamsa 后，恒星黄道 `Asc` 不再对应该地理纬度下真实升起的黄道度，恒星黄道 `MC` 与 `RAMC` 脱钩，导致斜升/上升时刻错乱。
   - 一句话结论：公开软件间口径并不唯一（有按线性黄经段的 period 口径、也有主限斜升口径，部分软件还提供 phase/ray partner），实现必须显式声明自己的口径；同时斜升/升起时刻建立在恒星时与角度天文自洽之上，不能把任意平移黄经后的 `Asc`/`MC` 与另一个 `RAMC` 混用。
   - 对应本项目现象：
     - 本轮明确只实现**主限式斜升/赤经界限绕行（period 序列）**，公式、进入边界规则与测试锚点全部公开写明，不宣称与 Moonview Stars 数值对齐（亦不访问其接口/代码）；
     - 函数只读取 `chart.orientation.true_obliquity_deg` 与 `chart.angles.ascendant_deg`/`midheaven_deg`（不读 `GAST`/`RAMC` 做二次平移，纯以起推点坐标为模 360° 参考差），只要 `chart.angles` 与 `true_obliquity_deg` 来自同一黄道口径即自洽；本仓库 `build_chart` 的角度默认按热带黄道计算，`--ayanamsa` 恒星黄道盘的角度与恒星时脱钩风险在文档“边界”中明确提示，不对 ayanamsa 做盲目加减修正。寿元法中的释放星（hyleg/apheta）、毁害星光线与昼夜宫条件（属 length-of-life 寿命判断子集）不在本轮范围，避免把“界限时主序列”与“断寿命”混为一谈。

## 决定

1. **公开类型与函数**（`western.hpp`/`western.cpp`，`qizheng_core`）：
   - `CircumambulationOrigin`：`Ascendant`（默认）/`Midheaven`/`Explicit`（读 `start_longitude_deg`）；
   - `CircumambulationMeasure`：`ObliqueAscension`（Asc/Explicit 起点，斜升 OA）/`RightAscension`（Midheaven 起点，赤经 RA），在 `CircumambulationSet::measure` 回显；
   - `CircumambulationOptions`：`terms`（`Egyptian` 默认/`Ptolemaic`，复用 `kEgyptianTerms`/`kPtolemaicTerms`）、`origin`、`start_longitude_deg`、`time_key`（默认 `Ptolemy`）、`arc_deg_per_year`（`std::optional<double>`，非空覆盖时间键速率）、`year_days`（默认 365.2422）、`converse`（默认 false）、`max_years`（默认 80，范围 `(0, 1200]`）；
   - `CircumambulationPeriod`：`sign_index`、`ruler`（该区间掌权的界主星）、`start_arc_deg`/`end_arc_deg`（自出生累计推进赤道弧，跨圈可大于 360）、`start_longitude_deg`/`end_longitude_deg`（黄经，`[0,360)`）、`start_years`/`end_years`、`start_jd_tdb`/`end_jd_tdb`；
   - `CircumambulationSet`：`natal_jd_tdb`、`origin_longitude_deg`、`measure`、`origin_coordinate_deg`（起推点 OA/RA，归一 `[0,360)`）、`options`（`arc_deg_per_year` 填为实际生效速率）、`periods`。
2. **坐标与进入边界规则（in zodiaco，界边界 β=0）**：
   - 坐标函数 `C(λ)`：OA 模式取 `normalize(RA(λ) − asin(clamp(tan φ·tan δ(λ), −1, 1)))`，RA 模式取 `RA(λ)`；沿推进方向的有向标量 `P(λ)` 在 direct 取 `C(λ)`、converse 取 `−C(λ)`，因此从任意起点 `a` 推进到 `b` 的赤道弧恒为 `pos_arc(P(λ_b) − P(λ_a))`（`[0,360)` 正向模差）。
   - 共 60 段界（12 星座 × 5 段，区间左闭右开 `[lo, hi)`）：direct 时段 `i` 的进入边界黄经为段起点 `lo`（越过 `lo` 进入段 `i`），converse 时取段终点 `hi`（沿黄经减小方向越过上界 `hi` 进入段 `i`）。首段界主星与星座取起推点黄经 `start_lon` 所在段；随后每到达一个推进顺序在前的进入边界，下一段就由该边界所属段 `i` 的 `ruler` 与 `sign_index` 掌权。
   - 出生时恰好位于某进入边界（相对弧在 `1e-9°` 或 `360°−1e-9°` 内）时跳过该命中，避免 0 长首段；首段从 `start_lon` 延伸到下一个非零命中的 `entry_lon`，所有相邻段 `end_longitude_deg == 下一段 start_longitude_deg`、`end_years == 下一段 start_years`、`end_arc_deg == 下一段 start_arc_deg` 严格衔接。
3. **高纬极圈与末段精确截断**：
   - 起推点在 OA 模式下要求 `latitude ∈ (−90, 90)` 且 `|tan φ·tan δ| ≤ 1+1e-12`（本身可升），否则报错；候选边界中不可升（未饱和 `argument` 超出 `[-1−1e-12, 1+1e-12]`，如极圈内永不升起的黄道度）的点**不产生独立升起事件**，自然并入相邻期间。RA 模式不读取纬度（在 80°N、90°N 结果一致）。
   - 按单圈候选 `rel_arc` 升序列表以多圈游标惰性展开累计弧（`cycle*360 + rel_arc`），当下一命中累计弧 `≥ max_years * rate` 时，末段在 `end_years = max_years`、`end_arc_deg = max_years * rate` 精确截断；末段 `end_longitude_deg` 在该段黄经推进区间 `[cur_lon → next_entry_lon]` 上用二分法（80 次迭代）反解使推进弧等于 `end_arc_deg − start_arc_deg` 的黄经。由于 `argument` 饱和延拓的斜升函数对黄经连续且严格单调（不可升区段 `asin` 饱和为常数 ±90°，`RA` 对 λ 导数 ≥ `cos ε` > 0），二分严格收敛、无 0/360 回绕歧义。段数硬上限 200000 段，超出报错防止极端自定义速率产生海量段。
4. **校验与边界**：非法 `terms`/`origin`/`time_key`、`arc_deg_per_year` 非有限或 `≤0`、`year_days` 非有限或 `≤0`、`max_years` 非有限或不在 `(0,1200]`、`jd_tdb`/起点黄经非有限、`true_obliquity_deg` 非有限或不在 `(0,90)`、OA 模式纬度非有限或不在 `(−90,90)` 均返回带 `circumambulation` 前缀的错误。不调用星历、不修改 `Chart`、与 ADR-0554 `term_distribution` 完全独立并存。
5. **应用视图与只读 LAP（不改视觉）**：
   - `WesternCircumambulationsViewModel{summary, entries, entries_text}` 与 `make_western_circumambulations_view_model(chart, options)`（错误前缀 `Circumambulation view: `）；条目 `<星座中文名> <主星中文名> 起黄经°–止黄经° 起年龄–止年龄 岁`（三位小数），摘要 `<埃及界|托勒密界> · <斜升|赤经>绕行 · <时间键名|自定义速率> · N 段`；
   - `WesternViewModel` 新增 `std::optional<WesternCircumambulationsViewModel> circumambulations`；`main.cpp` 在初始建盘与输入提交重建时以默认埃及界、Asc 起点、 `--primary-direction-time-key`（`options.primary_direction_time_key`）与 `max_years = 80` 构建，失败打印 `界限绕行视图失败` 并留空（极圈等不可算场景不影响本命盘）；只读 LAP 新增 `state.circumambulations`（`界限绕行`）与 `state.circumambulations_list`（`界限绕行列表`）。

## 顺带修复：western_test 提前返回掩盖历史测试失败

在本轮给 `western_test.cpp` 追加测试时发现：此前 ADR-0554/0555 把新测试块插在了 `main()` 中部的 `if (failures != 0) { ... return 1; } std::puts("western tests passed");` **之后**、函数末尾裸 `return 0;` 之前。这导致那两个测试块虽然执行，但其中 `++failures` 永远不会触发非零退出，CTest 必然误报 Passed。

修复：把 `if (failures != 0)` 检查与 `std::puts("western tests passed")` 移到 `main()` 真正末尾（所有测试块之后）。启用真实退出码后，立即暴露出那两个历史测试块中的**两处测试代码笔误**（经核对领域实现与 ADR-0554/0555 定义完全一致，**领域代码无需改动**）：

1. ADR-0554 `years_per_degree` 缩放测试：固定 `max_years = 60` 把速率从 1 改为 2 时，黄道跨度从 60° 变成 30°，界段数本就不同，原断言却要求段数相等。修正为比较同一黄道跨度（`years_per_degree=2, max_years=60` 与 `years_per_degree=1, max_years=30`，均覆盖相同 30° 黄经），验证“速率翻倍只改年龄、不改黄经端点”的原意。
2. ADR-0555 Topocentric 宫头测试：`tan_ps` 变量已是极点正切值 `tan P_s`，其中 `w_c1` 却写成 `tan(atan(tan_ps) * π/180)`（多做了 `atan` 后再把弧度误当角度乘 π/180 的变换），导致与 `w_s1`（直接使用 `tan_ps * tan δ`）不对称。修正 `w_c1` 为 `ra_c − asin(tan_ps * tan δ_c)`，与 `regiomontanus_w_deg`/`W` 定义一致。修正后 ADR-0554/0555 全部核心断言真实运行并通过。

## 验证

1. `qizheng.western`（原测试内追加，不新增 CTest 项，且位于函数末尾 `failures` 检查之前）：
   - **退化等价锚点**：`φ=0°`（故 `AD=0`、`OA=RA`）与极小黄赤交角 `ε=10⁻⁷°` 下，显式 `2.5°` 起点、埃及/托勒密界 × Ptolemy/Naibod 键下，绕行 `circumambulations` 与 `term_distribution`（`years_per_degree = 1/rate`）段数、逐段主星、星座、起止年龄与起止黄经（含末段截断）一致；
   - **独立三角公式锚点**：北纬 40°、白羊 0° 起，独立用 `sin/cos/tan/atan2/asin` 计算 `OA(6°) ≈ 3.508°`（白羊短上升，明显小于黄道宽 6°），首段木星界 `0–3.508 岁` 与独立计算吻合到 `1e-9`；
   - **量度方式不变量**：Midheaven RA 起点结果在 40°/75°/90° 纬度下完全一致；Ascendant OA 起点随纬度 40°/60° 改变而年龄改变；
   - **速率缩放**：自定义 `arc_deg_per_year = 0.5` 的未截断段弧坐标与 Ptolemy 键一致、年龄恰为 2 倍；Naibod 键生效速率回显为 `360/365.2422`；
   - **converse 边界归属**：白羊 `10°`（金星界内）逆向，首段 `10°→6°` 金星、次段 `6°` 起由木星界接管（不串到水界）；
   - **全组合连续闭合**：2 界制 × 正逆 × 3 起点模式 × 7 个起点（含精确压在界边界 `0°/6°/12°` 上）共 84 组，逐段验证首尾黄经/年龄/累计弧严格衔接、末段 `end_years == max_years`、每段黄经端点的独立三角推进弧差与 `(end_arc_deg − start_arc_deg)` 吻合到 `1e-7°`（直接验证末段二分反解精度）；
   - **极圈与错误路径**：80°N 跳过不升边界仍输出连续闭合期间至 120 岁；90°N/−90°N 报错；80°N 下不可升黄经 `90°` 作为显式起点报错；全套枚举/速率/时间/纬度/黄赤交角错误均返回带 `circumambulation` 的错误。
2. `qizheng.app`（原测试内追加）：默认上升斜升 Ptolemy、中天赤经 Naibod 托勒密界逆向、自定义速率三组对照领域 API 核对逐条文本（星座名、主星名、起止黄经与起止年龄三位小数）、` · ` 拼接与摘要（含 `自定义速率` 标签）；零速率报错且前缀为 `Circumambulation view: `。
3. 真实 LAP 冒烟（`--latitude 39.9 --longitude 116.4`，`libliui/scripts/lap` 启动读取 `observe.snapshot` 后 `lap stop`）：
   - 默认 Ptolemy 键：摘要 `埃及界 · 斜升绕行 · Ptolemy 键 · 16 段`，16 条 664 字符，首条 `射手 木星 248.851°–252.000° 0.000–3.829 岁`、末条 `双鱼 金星 330.000°–337.597° 75.208–80.000 岁`（同盘 `state.term_distribution` 为 `埃及界 · 15 段界限分布`，段数与弧长均不同；首段黄道宽 3.149° 而斜升弧对应 3.829 岁）；
   - `--primary-direction-time-key naibod`：摘要 `埃及界 · 斜升绕行 · Naibod 键 · 16 段`，16 条 664 字符，首条 `射手 木星 248.851°–252.000° 0.000–3.885 岁`（`3.829 / (360/365.2422) ≈ 3.885`，速率换算自洽）、末条 `双鱼 金星 330.000°–335.748° 76.304–80.000 岁`；与 Ptolemy 列表不同；两轮 `lap stop` 后均无 `qizheng_app` 残留进程。
4. 三套构建（`build`、`build-app`、`/home/wrz/jing/qizheng-build-app-warn` `-Wall -Wextra -Wpedantic`）零告警；三套 CTest 严格串行 19/19、20/20、20/20（`qizheng.western` 2.17 秒、`qizheng.chart_jpl` 4.52 秒、`qizheng.app` 8.51 秒，warn 套 `qizheng.app` 8.53 秒）；文档相对链接 6809 个 0 缺失；`git diff --check` 通过，无 `qizheng_app` 残留进程。

## 边界与未做项

- 本轮只做黄经起推点（Asc/MC/显式黄经）通过各界限的主限式斜升/赤经绕行时主序列；不含以行星为释放星的 circumambulation、相位射线/行星交会的 partner 列表、寿元法 anaereta 寿命截断判断与独立页面。
- 恒星黄道盘若使用与真实恒星时/上升脱钩的平移角度，斜升升起时刻的几何自洽由调用方保证（本项目建盘默认热带黄道角度自洽；不对角度做盲目 ayanamsa 加减）。

## 参考

- Ptolemy, *Tetrabiblis* III.10（Loeb LCL435，https://www.loebclassics.com/display/ptolemy-tetrabiblos/1940/pb_LCL435.289.xml）；
- Planetdance 论坛《Circumambulation through the Bounds Module》帮助文件与讨论（https://forum.jcremers.com/index.php/topic,22.msg2089.html，引用 Martin Gansten, *Primary Directions: Astrology's Old Master Technique*, The Wessex Astrologer, 2009）；
- Skyscript 论坛《Circumambulations/Directing through the bounds》（https://mail.skyscript.co.uk/forums/viewtopic.php?t=9077）；
- AstrologyNew《What Are Bounds Directions?》（https://astrologynew.com/guides/bounds-directions/）；
- 本仓库 [WESTERN.md](../WESTERN.md)、ADR-0455、ADR-0551 与 ADR-0554。
