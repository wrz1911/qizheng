# ADR-0551：西洋 Meridian、Topocentric 与 Koch 星体间主限及视图/LAP 接入

- 状态：已接受（2026-12-31）
- 实现状态（2026-12-31）：`include/qizheng/western.hpp` 新增
  `PrimaryDirectionMeridianBetween`/`Set`、
  `PrimaryDirectionTopocentricBetween`/`Set`、
  `PrimaryDirectionKochBetween`/`Set` 与
  `primary_directions_between_bodies_meridian`、
  `primary_directions_between_bodies_topocentric`、
  `primary_directions_between_bodies_koch`；`src/western.cpp` 以共享内部
  核心 `compute_between_body_variant` 实现三种几何，各固定 90 条有序对；
  `tests/western_test.cpp` 新增独立公式重算、南北半球、`InZodiaco`、MC
  退化锚点与错误路径测试；应用侧新增三个视图模型与只读 LAP 状态
  `state.meridian_directions`、`state.topocentric_directions`、
  `state.koch_directions`（及 `_list`）；`app/tests/app_test.cpp` 新增
  文本/摘要/零速率测试；同步 `docs/WESTERN.md`、`docs/APP.md`、
  `docs/LAP.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；
  不改既有 Placidus 与 Regiomontanus 主限 API、`Chart`、页面或视觉
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`app/src/western_view_model.hpp`、
  `app/src/western_view_model.cpp`、`app/src/main.cpp`、
  `app/tests/app_test.cpp`、上述文档；不新增星历、数据或视觉
- 关联：承接 [ADR-0264](0264-western-primary-direction-between-bodies.md)
  的 Placidus 星体间主限与 [ADR-0522](0522-western-regiomontanus-primary-directions.md)
  的 Regiomontanus 极球法主限；公开定义参考 Bob Makransky《Primary
  Directions: A Primer of Calculation》第 IV、VI、VIII 章关于 Meridian、
  Topocentric 与 Koch 位置/Mundane Position 的球面几何说明（仅参考数学
  概念，自行以向量与球面几何推导实现，未复制其代码、表格或示例文字）

## 背景

ADR-0551 之前的公开站点功能对照（见 `docs/THIRD-PARTY-GAP.md` 第 8 节）
指出：本仓库宫制虽已有 24 种（含 Meridian、Topocentric、Koch），但主限
只有 Placidus 比例半日弧与 Regiomontanus 位置圈极点下两条线，缺少其他
主限方法体系。Meridian、Topocentric 与 Koch 三种方法的位置圈几何在
公开文献中定义明确，且不依赖新星历或观测者高程数据，可作为主限方法
扩展的第一批（星体间合相主限，十曜 90 个有序对）先行落地。

## 决定

1. 沿用 `PrimaryDirectionOptions`（`arc_deg_per_year` 默认 1°/年、
   `year_days` 默认 365.2422 天、`InMundo`/`InZodiaco` 可选），返回结构与
   排列顺序对齐 `PrimaryDirectionRegiomontanusSet`：固定 90 条有序对
   （`kBodyOrder` 先 significator 再 promissor 跳过同星），`direct_arc_deg`
   与 `converse_arc_deg` 均在 `[0,360)`（1e-9° 内视为 0），
   `direct_years` 非负、`converse_years` 非正，`direct_jd_tdb` 与
   `converse_jd_tdb` 按同一速率与 `year_days` 映射；两弧不必互补。
   赤纬由黄经/黄纬与真黄赤交角换算；`InZodiaco` 将黄纬置 0（允许输入
   黄纬非有限而忽略）。
2. **Meridian（子午法）**：位置圈为时圈（hour circle，过南北天极），
   Mundane Position 即赤经 `RA`。`direct_arc = normalize(RA_p − RA_s)`、
   `converse_arc = normalize(RA_s − RA_p)`（非精确时互补为 360°）。
   不做半日弧或 `tan φ tan δ` 升落检查，高纬 80° 仍可计算（天球极点
   除外）。错误上下文 `Meridian primary directions between bodies`。
3. **Topocentric（可变斜升圈法）**：以本仓库 Placidus 相同的日/夜半弧
   `DSA = 90° + AD`、`NSA = 90° − AD`（`AD = asin(tan φ tan δ)`）与
   `H = remainder(RAMC − RA)` 求 `MD/SA`（地平线上 `|H|/DSA`，地平线下
   `(180°−|H|)/NSA`，比例夹在 `0..1`）。位置圈极满足
   `tan P_s = sgn · tan φ · (MD_s/SA_s)`，其中 `sgn` 在 `sin(RA_s − RAMC)
   ≥ 0`（东侧）取 `+1`、否则 `-1`；斜升坐标
   `W_P(x) = normalize(RA_x − asin(tan P · tan δ_x))`，直接弧
   `normalize(W_{P_s}(promissor) − W_{P_s}(significator))`，逆向弧交换
   角色。需要 `tan φ tan δ ∈ [-1,1]` 与半日弧非退化（`SA > 1e-9`、
   `MD ≤ SA + 1e-9`）。该带符号极在南北半球均满足两个几何锚点：
   `MD_s = 0`（中天）时 `P_s = 0` 退化为 RA 差；地平线上东侧
   `MD_s/SA_s = 1` 时 `tan P_s = tan φ` 使 `W` 等于 `OA`，弧等于
   `OA_p − OA_s`。错误上下文
   `Topocentric primary directions between bodies`。
4. **Koch（斜升/斜降圈法）**：位置圈极取 `P_s = φ`（东侧 significator）
   或 `P_s = −φ`（西侧 significator），于是 `W_{P_s}(x)` 在东侧即斜升
   `OA = RA − AD`、西侧即斜降 `OD = RA + AD`。直接弧为东侧
   `normalize(OA_p − OA_s)` 或西侧 `normalize(OD_p − OD_s)`，逆向弧按
   promissor 所在侧取 `normalize(OA_s − OA_p)` 或 `normalize(OD_s − OD_p)`。
   要求每颗星 `tan φ tan δ ∈ [-1,1]`（本命纬度可升落）。错误上下文
   `Koch primary directions between bodies`。
5. 应用层：新增 `WesternMeridianDirectionsViewModel`、
   `WesternTopocentricDirectionsViewModel`、
   `WesternKochDirectionsViewModel` 及对应构造函数
   `make_western_meridian_directions_view_model` 等（错误前缀分别为
   `Meridian direction view`、`Topocentric direction view`、
   `Koch direction view`）；条目为
   `太阳→月亮 直接 …° … 年 逆向 …° … 年`（中文星体名、三位小数、逆向年数
   取绝对值），摘要分别为 `十曜 · 90 条 Meridian 主限弧`、
   `十曜 · 90 条 Topocentric 主限弧`、`十曜 · 90 条 Koch 主限弧`，
   `entries_text` 以 ` · ` 连接；`WesternViewModel` 新增可选字段
   `meridian_directions`/`topocentric_directions`/`koch_directions`，
   主程序在本命视图初始构建与每次重建后按 `--primary-direction-time-key`
   构建（失败分别打印 `Meridian 主限视图失败` 等并留空）。只读 LAP 新增
   `state.meridian_directions`/`_list`（`Meridian 主限`/`列表`）、
   `state.topocentric_directions`/`_list`、`state.koch_directions`/`_list`。
6. 验证：核心测试用独立的黄赤转换三角公式与显式 OA/OD 分支独立重算全部
   90 对（北半球 40°、南半球 −35°），核对 `InZodiaco`、MC 退化锚点、
   Naibod 时间键、Meridian 80°N 可算与 Topocentric/Koch 极圈报错、全套
   选项与输入错误路径；固定锚点（木星→土星 direct/converse）：Meridian
   `96.497504/263.502496°`、Topocentric `92.739095/263.182364°`、Koch
   `91.832835/258.837826°`。注意默认测试纬度 φ=0（赤道）时三者几何退化
   等价于 Meridian 是正确性质。真实 LAP 以 `--latitude 39.9 --longitude
   116.4` 启动验证：三组各 90 条且 90/90 两两互不相同；Meridian 列表
   4623 字符（首条 `太阳→月亮 直接 7.226° 7.226 年 逆向 352.774° 352.774
   年`，末条 `冥王星→海王星 直接 55.199° 55.199 年 逆向 304.801° 304.801
   年`）；Topocentric 4603 字符（首条 `太阳→月亮 直接 12.720° 12.720 年
   逆向 346.115° 346.115 年`，末条 `冥王星→海王星 直接 46.047° 46.047 年
   逆向 304.070° 304.070 年`）；Koch 4591 字符（首条 `太阳→月亮 直接
   13.999° 13.999 年 逆向 346.001° 346.001 年`，末条 `冥王星→海王星
   直接 35.152° 35.152 年 逆向 284.755° 284.755 年`）。
7. 三套构建零告警；CTest 19/19、20/20、20/20（`qizheng.western` 2.19 秒、
   `qizheng.chart_jpl` 4.30 秒、`qizheng.app` 8.54 秒）；文档相对链接
   6741 个 0 缺失；`git diff --check` 与真实 LAP 冒烟验证通过，无
   `qizheng_app` 残留。
8. 范围与边界：本轮只做星体间合相主限三种体系；不含宫头、虚点、恒星、
   中点或世俗相位角等方向点，不含 Placidus 极点下与 Campanus 体系、
   “真太阳弧”换算键、页面盘种与视觉调整；不改既有 24 族主限汇总视图。

## 参考

- Bob Makransky, *Primary Directions: A Primer of Calculation*, Chapter VI
  (The Meridian System) 与 Chapter VIII (Topocentric Primary Directions)
  及 Chapter VI Koch Mundane Conjunctions 的公开球面几何定义。
- ADR-0264、ADR-0522 的主限选项、正逆弧与 TDB 映射约定。
- 公开站点功能对照见 `docs/THIRD-PARTY-GAP.md` 第 8 节（仅功能名称参照，
  未调用其接口或复制其内容）。
