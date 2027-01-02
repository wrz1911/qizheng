# qizheng · 项目记忆

## 目标

用现代 C++26 重建七政四余领域库 `qizheng`：

- 领域算法独立于 GUI；
- 使用 JPL DE440/DE441 与公开天文标准，不依赖 Swiss Ephemeris；
- 不复刻 Moira/Java，不复制 GPL 代码或整表；
- 为基于 libliui 的现代排盘应用提供稳定、可测试、可追溯的数据与算法层。
- 在同一应用与领域中增加西洋占星支持（见 ADR-0016），现有七政四余目标不变。

仓库名、项目名：`qizheng`。库目标：`qizheng_core`（别名
`Qizheng::Core`）；星历模块为 `qizheng_ephemeris`（别名
`Qizheng::Ephemeris`），组合目标为 `Qizheng::Full`。

## 用户决定（2026-12-25）

| 项 | 决定 |
|---|---|
| 仓库/项目名 | `qizheng` |
| 代码许可证 | MIT |
| 星历 | 尽量不依赖 SWE；采用 JPL DE + 自写/自有 SPK 读取与视位置归算 |
| 星历位置 | 先放在 `qizheng` 仓库内，作为 `qizheng` 的可选依赖模块，不单独建 `libephemeris` |
| 规则/数表 | 使用公开、可署名的数据来源，保留出处与许可；不复制 Moira GPL 表 |
| UI | 应用层基于主线 libliui；首版为仓库内可选 `app/`，领域库不依赖 libliui |
| 排盘界面 | 每个盘种单一整页浅色盘面，圆环按实际度数排布，四周信息常显；盘种之间用现成菜单切换；不维护显示模式/主题切换；参考 Moira 高分辨率界面的排版，不复制其 GPL 代码或资源 |
| 西洋占星 | 与七政四余同属一个应用；先做热带黄道本命盘（七政三王、Placidus/整宫制、主要相位、逆行），用 libliui 现成菜单做盘种切换；太阳/太阴返照、流年双轮页、推运双轮页、太阳弧角双轮页、组合盘单轮页、第二盘输入面板、组合盘参考地点面板、双轮关系盘页（含跨盘相位筛选）与比较盘并排页已接入（关系盘与组合中点盘领域已实现），推运日期搜索与小行星、恒星后补 |
| 推进顺序 | 共享天文与输入基础 → 西洋本命盘领域 → 盘种菜单、西洋单页与基本输入 → 七政四余未完成项 → 西洋进阶盘种 |
| 开发方式 | 过程透明：每个里程碑提交并推送 GitHub；不重写历史 |
| 精度 | 不要求逐位复现 Moira/SWE 的 0.0001° 结果；定义并验收自己的精度与边界 |

## 硬约束

- 纯 C++ 领域库：不依赖 Qt、libliui、窗口、网络或系统服务；
- 公共头不暴露 tyme、JPL/SPK 或 ERFA 类型；内部适配单独隔离；
- 不使用 Swiss Ephemeris 源码/`.se1` 数据、AGPL 运行时或 Moira Java/GPL 代码；
- 星历数据与第三方数表不随意提交；导入时在 `NOTICE.md` 记录来源、版本、许可与修改；
- 规则用类型化 C++ 数据与判定器表达，不复刻 Moira 的字符串宏 DSL；
- 输入、选项、数据版本和边界策略必须显式；不使用隐藏全局偏好；
- 时间统一以无歧义输入进入领域库（优先 UTC 瞬时 + 地点），时区/DST 由应用或输入层处理；
- 每次改动运行构建与测试；只改文档也要检查文档链接和 `git diff --check`。

## 数据与来源政策

优先候选（导入前逐项核对许可证与出处）：

- GoodStar `qizheng-data`：宿度、量天尺、起法、庙旺、神煞、化曜、星格、限运、
  距星、ΔT 与《郑氏星案》四十盘；**CC BY 4.0**，必须署名 GoodStar、链接
  <https://goodstar.app> 并注明修改；**授时历宿度、距星、量天尺、
  起法（`methods.json`）、庙旺表（`dignity.json`）、恩难表
  （`life-helpers.json`）、大限年数表（`limits.json`）、化曜表
  （`huayao.json`）、神煞表（`shensha.json`）与星格
  （`styles.json`）已导入**
  （见 [docs/GOODSTAR-DATA.md](docs/GOODSTAR-DATA.md)）；
  ΔT 年表已迁移到 tyme4cpp 1.3.0（CC BY 4.0，署名 GoodStar，来源与
  许可见 tyme4cpp 的 `NOTICE.md` 与 `docs/TIME-SCALES.md`），
  其余数据待导入；
  距星还须署名何柏良《中国古代天文基本参考星表》（DOI 10.12149/100877）；
- 何柏良《中国古代天文基本参考星表》：**CC BY 4.0**，DOI 10.12149/100877；
- JPL DE440/DE441：公开星历数据，文件不入 Git；
- ERFA：BSD-3-Clause，保留声明；
- libliui：MIT；应用首版的 UI 外部依赖，仅 `QIZHENG_BUILD_APP=ON` 时链接；
- libpng：PNG Reference Library License v2；仅应用首版窗口快照导出；
- nlohmann_json：MIT；仅应用 LAP JSON 解析/输出（app-only）；
- xkbcommon：MIT 系列许可；仅应用 LAP 键盘注入（app-only）；
- 本仓库代码：MIT，Copyright (c) 2026 地天泰。

不采用：Swiss Ephemeris、`.se1`、Moira Java、Moira GPL 代码与整表。

## 架构边界

```text
领域值/规则   qizheng_core
                    │
                    ├── 内部历法适配 → tyme4cpp
                    └── EphemerisProvider → qizheng_ephemeris（可选，JPL DE）

应用层（仓库内可选 app/）：libliui + qizheng_core + qizheng_ephemeris
```

- `qizheng_core` 不链接星历数据，可用 stub provider 做单元测试；
- `qizheng_core` 以 PRIVATE 方式链接 tyme4cpp 做内部历法/纳音换算；
  公共头不暴露 tyme 类型；
- `qizheng_ephemeris` 读 JPL DE、实现 provider，不暴露 SPK/JPL 类型；
- `Qizheng::Full` 提供组合目标；应用默认链接组合目标；
- libliui 不进入领域目标或默认构建；仅 `QIZHENG_BUILD_APP=ON` 时由 `app/`
  链接，应用边界见 ADR-0004。

## 构建与测试

```sh
# 先构建/安装 ../tyme4cpp；然后：
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_PREFIX_PATH=../tyme4cpp/install
cmake --build build
ctest --test-dir build --output-on-failure

# 可选应用首版
cmake -S . -B build-app -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_PREFIX_PATH=../tyme4cpp/install \
  -DQIZHENG_BUILD_APP=ON
cmake --build build-app
ctest --test-dir build-app --output-on-failure
```

当前进度（2026-12-27）：

- `qizheng_core` 提供 `EphemerisProvider`、`Body`、`StateVector` 和
  `EclipticPosition`、`geocentric_state`；
- `qizheng_ephemeris` 提供 `JplEphemeris`，自写 DAF/SPK Type 2 读取器，
  已用 `data/de440s.bsp` 对照 `jplephem` 生成的参考状态验证；
- 已实现地心视黄经：光行时、周年光行差、太阳引力偏折、IAU 2006 岁差、
  tyme4cpp IAU 2000B 章动、黄道坐标转换；已用 Skyfield/DE440s 的视位置
  参考值验证到 2e-6 度（约 7 mas）以内（实测约 2 mas 以内）；
- 已实现月球真/平交点与平远地点：真节点由月球地心状态求瞬时轨道，
  平节点与平远地点采用 Meeus 平均要素、倾角投影与章动；用 SWE 2.10.03
  参考值校验（平远地点差异约 0.15″以内，节点在毫角秒至十几毫角秒量级）；
- 已实现时间尺度层：`CivilDateTime` + `CivilTimeBasis::Utc/Ut1` 到 TT/TDB
  与 `ut1_jd_from_civil`；UTC 使用 IERS 闰秒表，UT1 使用 GoodStar ΔT
  年表（Catmull-Rom 插值），`ut1_jd_from_civil` 的 UTC 分支按 ΔT 年表
  迭代求 UTC→UT1（离线模型，不是 IERS EOP），`ut1_jd_from_tdb` 由
  TDB 经 TT 求 UT1；`tt_jd_from_ut1`/`tdb_jd_from_ut1` 由 UT1 反算
  TT/TDB（离线 ΔT 年表，年份 1..3000）；TDB−TT 使用 USNO Circular
  179 第 2.6 节级数；实现、闰秒表与 GoodStar ΔT 年表现已下沉到
  tyme4cpp 1.3.0 的 `tyme::time`，本仓库 `qizheng/time.hpp` 保留原
  公共 API；已用 Skyfield、GoodStar 与独立计算验证；
- 时间尺度数据已迁移到 tyme4cpp 1.3.0：原始 ΔT JSON、生成表与生成器
  现在位于 tyme4cpp 的 `data/goodstar-delta-t.json`、
  `tyme/time/goodstar_delta_t.inc`、`tools/generate_goodstar_delta_t.py`；
  来源、CC BY 4.0 署名与修改记录见 tyme4cpp 的 `NOTICE.md` 与
  `docs/TIME-SCALES.md`；本仓库不再保存这份数据或生成器；
- 已实现本地时区/夏令时规则换算：新增 `include/qizheng/local_time.hpp`、
  `src/local_time.cpp`（加入 `qizheng_core`）、`MonthWeekday`、
  `LocalTimeRule`、`LocalTimeAmbiguity`（Reject/Earlier/Later）、
  `LocalTimeGap`（Reject/ShiftForward）、`LocalTimeOptions`、
  `LocalTimeConversion` 与 `local_time_to_utc`/`utc_to_local_time`；
  偏移为分钟（UTC + 偏移 = 本地钟点，范围 [-720,840]），开启夏令时时
  要求夏令时偏移大于标准偏移，`daylight_start` 按标准时、`daylight_end`
  按夏令时解释；每年重复的月周星期几切换规则（`week` 5 = 最后一个）；
  重复本地时按 Reject/Earlier/Later、缺失按 Reject/ShiftForward；不带
  内置时区数据库/历史变更/城市库/闰秒（秒 60 拒绝）；输入日期沿用既有
  历法（1582 改历）与年份 1..3000 校验；不调用星历或系统时钟、不修改
  输入、既有时间 API、`Chart`、应用或 LAP；测试在 `tests/time_test.cpp`
  （`qizheng.time`）：固定偏移正逆与跨日、1582 日界、北美 2024 年 3 月/
  11 月切换（重复/缺失/正逆）、南半球 2024 年跨年规则（重复/缺失/正逆）
  与错误路径；实现已下沉到 tyme4cpp 1.4.0 的 `tyme::time`
  （`tyme/time/local_time.h`），qizheng 只保留公共头与转换适配层；见
  [ADR-0277](docs/adr/0277-local-time-rule-conversion.md)；
- 已实现 IANA TZif 时区数据适配：新增 `include/qizheng/iana_time.hpp`、
  `src/iana_time.cpp`（加入 `qizheng_core`）、`IanaTimeConversion`
  （`local`/`utc`/`offset_seconds`/`daylight_saving`）与 `IanaTimeZone`
  （`load(path)`/`utc_to_local`/`local_to_utc`）；调用方提供 TZif v1–v4
  文件（如系统 `/usr/share/zoneinfo/...`），偏移为秒（保留历史 LMT 秒级
  偏移），重复/缺失沿用 `LocalTimeOptions`；不内置时区数据、不缓存文件、
  不暴露 tyme 类型；解析与换算位于 tyme4cpp 1.5.0 的 `tyme::time`
  （`tyme/time/tzif.h`）；构建依赖提升为 tyme4cpp ≥ 1.5.0；不修改
  `Chart`、既有 `local_time` API、界面或 LAP；`time_test` 自构造 TZif
  样本、LMT −17762 秒、重复/缺失、复制、错误路径与系统 tzdata 对照；
  见
  [ADR-0295](docs/adr/0295-qizheng-iana-tzif-time-zone-adapter.md)；
- 已实现授时历二十八宿黄道宿度：`qizheng::Mansion`、`locate_mansion`、
  `mansion_start_longitudes_deg`，输出 360 度制入宿度与古度；宿制选择通过
  `MansionOptions`/`MansionScheme::Shoushi` 显式表达；
- 已导入授时历宿度与 28+2 距星数据（GoodStar，CC BY 4.0；距星另须署名
  何柏良）；已实现距星真赤道位置：自行、IAU 2006 岁差、IAU 2000B 章动，
  不含光行差/视差/偏折；与 Skyfield astrometric 位置在 1e-6 度阈值内，
  实测小于 1 毫角秒；
- 已实现七政现代 360° 宿度（星历层独立 API）：在
  `qizheng/mansion_star.hpp` / `src/ephemeris/mansion_star.cpp`
  （`qizheng_ephemeris`）新增
  `modern_mansion_start_longitudes_deg(jd_tdb)` 与
  `locate_modern_mansion(apparent_ecliptic_longitude_deg, jd_tdb)`；以
  标准今距星（`MansionStarSet::Standard`）的日期真赤道位置
  （`mansion_star_position`：J2000 ICRS + 线性年自行 + IAU 2006 岁差 +
  IAU 2000B 章动，不含光行差/视差/偏折/透视加速）经 `tt_jd_from_tdb`/
  `ut1_jd_from_tdb` 与 `earth_orientation` 的日期真黄赤交角转为真黄道
  视黄经 `λ = atan2(cosδ sinα cosε + sinδ sinε, cosδ cosα)`，作为 28 宿
  起点；校验宿界按宿序递增（宽度为正）且合计 360°，否则报错；入宿按
  起点含、终点归下宿（1e-12° 容差），返回宿、360 度制入宿度与古度
  （`degree × 365.2575/360`）；授时历觜/参异说在现代黄经下次序互换，
  不纳入该口径；不修改 `MansionScheme`/`locate_mansion`/
  `mansion_start_longitudes_deg`、`Chart`、星格、界面或 LAP；测试
  （`mansion_star_test`）：1900/J2000/2025 起点范围/宽度/合计、独立
  RA/δ→λ 重算、起点/中点/边界前后/±360°、古度、非有限输入错误；见
  [ADR-0301](docs/adr/0301-qizheng-modern-360-mansion-scheme.md)；
- 已实现七政现代 360° 宿度接入视图模型与 LAP 语义状态：
  `app/src/view_model.hpp` 的 `ChartViewModel` 追加
  `modern_mansion_start_longitudes_deg`、`modern_mansions_available`
  与 `modern_mansion_degrees`；`make_chart_view_model` 用请求
  `jd_tdb` 调用 `modern_mansion_start_longitudes_deg` 与
  `locate_modern_mansion`（标准今距星口径）填充 28 起点和十一曜
  “宿名 360度制入宿度”（紫气无实测黄经时为空），失败不影响视图；
  `app/src/main.cpp` 新增只读 LAP 状态 `state.modern_mansion_starts`
  （28 起点，三位小数，`, ` 分隔）与 `state.modern_mansions`（每曜
  一行“星名 宿名 度”，紫气等 `—`）；不改变盘面绘制、宿制选择器、
  界面、截图或既有 LAP 对象；`app_test` 独立核对起点与逐曜文本；见
  [ADR-0306](docs/adr/0306-qizheng-modern-mansion-view-lap-state.md)；
- 已实现应用三限推运 T I 视图模型与 LAP 语义状态：新增
  `make_western_tertiary_progression_view_model`，以
  `tertiary_progression_moment` 求推进 TDB（应用以
  `allow_converse=true` 调用），复用推运视图字段（本命/目标/推运 UT1、
  `月数`行、内圈本命十曜、推运→本命跨盘相位）；`ShellViews` 增加
  `western_tertiary`；`main.cpp` 在初始与每次重建中构建该视图，新增
  只读 LAP 状态 `state.tertiary_progression` 与
  `state.tertiary_progression_aspects`；不改变页面、盘种、布局、绘制、
  截图或既有 LAP 对象；`app_test` 覆盖空/显式/逆向目标；见
  [ADR-0311](docs/adr/0311-app-tertiary-progression-view-lap-state.md)；
- 已实现应用主限方向汇总与 LAP 语义状态：`app/src/western_view_model.hpp`
  新增 `WesternPrimaryDirectionsViewModel` /
  `make_western_primary_directions_view_model`，`WesternViewModel` 追加
  可选 `primary_directions`；视图按默认 `PrimaryDirectionOptions` 调用
  十二个主限方向 API（四角、星对、黄道平行、宫头、联合、世界、赫尔墨斯
  点、辅助点、月虚点（应用显式 `NodeModel::TrueNode`）、恒星、中点与
  扩展中点），
  每条族汇总条数与直接弧 min/max，并另存四角方向 40 条逐条文本；
  `main.cpp` 在本命视图初始与每次重建后填充，LAP 新增只读
  `state.primary_directions` 与 `state.primary_angle_directions`；不改
  页面、盘种、布局、绘制或截图；app 测试桩 provider 补充圆形地球轨道与
  原点太阳 `barycentric_state` 供恒星视位置使用，并核对 12 条族、固定
  条数、黄道平行/恒星/扩展中点条数同领域、四角文本与上升非有限报错；见
  [ADR-0319](docs/adr/0319-app-primary-direction-summary-lap-state.md)
  （扩展中点后由 ADR-0327 追加；世界反平行后由 ADR-0416 追加，共 13 族）；
- 已实现应用主限方向汇总加入世界反平行（第 13 族）：在
  `make_western_primary_directions_view_model` 的“世界”之后插入调用
  `primary_directions_mundane_contra_parallels(chart, options)`，压入
  “世界反平行”行，复用 `row_value` 汇总条数与直接弧范围（固定 90 条）；
  `rows` 固定 13 行，既有 12 族顺序/文本与四角/`state.primary_angle_directions`
  不变；`state.primary_directions` 含第 13 族；不新增 LAP 键，不改页面、
  盘种、布局、绘制或截图；app 测试核对 13 条标签、固定条数、世界反平行
  同领域、四角文本与上升非有限报错；真实 LAP 13 族（世界反平行 90 条 ·
  直接弧 0.736°–353.510°）；见
  [ADR-0416](docs/adr/0416-app-primary-direction-summary-mundane-contra-parallels.md)；
- 已实现西洋日食几何领域：新增 `SolarEclipseKind`（无日食/日偏食/日环食/
  日全食/全环食）、`SolarEclipseState`、`SolarEclipseEvent`、
  `solar_eclipse_name`、`solar_eclipse_state(provider, jd_tdb)` 与
  `find_solar_eclipses(provider, start_jd_tdb, end_jd_tdb)`；按日月地心
  视位置与球体影轴几何（地球赤道半径 6378.137 km、太阳半径 695700 km、
  月球半径 1737.4 km）求地心到影轴距离、带符号 gamma（影轴过地心北侧、
  即月球黄纬高于太阳时为正）、基本平面本影/半影半径
  （`R_m − s tan f2` / `R_m + s tan f1`）、日月视角距与视半直径，按
  半影不触地/日偏食/日环食/日全食/全环食分类；最大食取影轴最接近地心
  的时刻，用 `lunar_phase_times` 的新月 ±1 天 0.05 天粗扫 + 60 次黄金
  分割，只返回非 None、按时间升序、最大食可略越窗，窗口 ≤400 天；错误
  带 `solar eclipse`/`solar eclipse search` 上下文；不依赖地点、地球
  定向或 UT1/TT，不含可见性、局部食分/持续期、接触时刻、椭球地球、
  月面地形或月缘修正；位于 `qizheng_core`，不修改 `Chart`、月食 API、
  盘种、界面或 LAP；桩测试独立重算五类（360000/400000/373000 km 与
  1.1°/2.0° 黄纬）、搜索/多新月/名称/错误路径；真实 DE440s 核对 NASA
  目录 8 次事件（含 2005-04-08 全环食）类型、最大食时刻（容差 60 秒，
  实测 < 1 秒）与 gamma（容差 0.001，4 位小数一致）及无食新月空结果；
  见 [ADR-0417](docs/adr/0417-western-solar-eclipse.md)；
- 已实现应用日食视图及只读 LAP 语义状态：`app/src/western_view_model.hpp/.cpp`
  新增 `WesternSolarEclipseViewModel` 与
  `make_western_solar_eclipse_view_model(provider, jd_tdb)`，以
  `solar_eclipse_state` 取当前状态、`find_solar_eclipses` 搜索前后各
  180 天事件，固定 8 行（类型/日月角距/太阳角半径/月球角半径/gamma/
  影轴距/本影半径/半影半径）与事件文本（`类型 UT1 时刻 UT1 · gamma … ·
  轴距 … km`）；`WesternViewModel` 追加可选 `solar_eclipse`，主程序在
  初始与每次重建后填充；LAP 新增只读 `state.solar_eclipse`、
  `state.solar_eclipse_list`、`state.solar_eclipse_events`；不改变页面、
  盘种、布局、绘制或截图；app 测试以桩盘核对当前日环食/日全食/无日食、
  8 行、摘要、窗口事件独立拼装与非有限 TDB 错误；真实 LAP 初始
  `当前 无日食 · 前后 180 天 2 次日食`（事件 2025-09-21、2026-02-17），
  改时刻 2024-04-08T18:17:20 后 `当前 日全食 · 前后 180 天 3 次日食`
  （事件 2023-10-14、2024-04-08、2024-10-02）；见
  [ADR-0418](docs/adr/0418-app-solar-eclipse-view-lap-state.md)；
- 已实现西洋月食地点可见性领域：`include/qizheng/planetary_hours.hpp`
  新增 `LunarEclipseVisibility` 与
  `lunar_eclipse_visibility(provider, maximum_jd_tdb, location)`；
  `src/ephemeris/planetary_hours.cpp` 以 `lunar_eclipse_state`/
  `lunar_eclipse_contacts` 取类型与 P1–P4，按与 `rise_set_events` 相同的
  月球赤道视位置、几何高度与月球默认阈值（`0.7275 × 水平视差 −
  0.5667°`）求最大食高度、阈值、最大食时可见性与 P1–P4 期间可见性
  （用 `rise_set_events` 查升落，无升落时比较 P1 高度与阈值）；错误带
  `lunar eclipse visibility` 上下文；位于 `qizheng_ephemeris`，不修改
  `Chart`、既有 API、盘种、界面或 LAP；不含天气、地形、月面亮度/食相
  颜色、局部折射修正、食分可见阈值、大气放大或日食可见性；桩测试核对
  上/下中天高度与阈值，真实 DE440s 核对 2025-03-14、2025-09-07 与
  2026-08-28 在北京/伦敦/纽约的高度与可见性，并对照 NASA 5MCLE Greatest
  in Zenith 坐标约 89.6°–89.7° 与对跖点；见
  [ADR-0419](docs/adr/0419-lunar-eclipse-location-visibility.md)；
- 已实现西洋日食本地见食领域：`include/qizheng/planetary_hours.hpp` 新增
  `SolarEclipseLocalCircumstances` 与
  `solar_eclipse_local_circumstances(provider, maximum_jd_tdb, location)`；
  `src/ephemeris/planetary_hours.cpp` 按椭球地球（赤道半径 6378.14 km、
  扁率 1/298.257223563）与真赤道视位置求站心日月向量、角半径与太阳
  高度，在给定地心最大食 ±0.35 天内 0.005 天粗扫 + 60 次黄金分割求本地
  最大食，按站心分离角与视半径判本地无食/偏食/环食/全食，给出食分
  `(r_s+r_m−sep)/(2 r_s)`、遮掩率、太阳高度与阈值 −0.8333°、本地可见性，
  以及 C1/C4 外切与本地全食/环食时的 C2/C3 内切（固定步长包围 + 70 次
  二分）；错误带 `solar eclipse local circumstances` 上下文；位于
  `qizheng_ephemeris`，不修改 `Chart`、既有 API、盘种、界面或 LAP；
  不含天气、地形、气压/折射、月面地形/月缘修正或时区；真实 DE440s 核对
  2024-04-08 日全食的 Waco（C1–C4 与公开表差 ≤ 6 秒、食分 1.01993）、
  Dallas（差 < 1 分钟、食分 1.0154）、New York/Los Angeles 本地偏食、
  Sydney/London 地平线下、Cape Town/Anchorage 无本地食；见
  [ADR-0420](docs/adr/0420-solar-eclipse-local-circumstances.md)；
- 已实现应用食相地点视图及只读 LAP 语义状态：
  `WesternLunarEclipseViewModel` 追加 `visibility_events`/
  `visibility_events_text`，`WesternSolarEclipseViewModel` 追加
  `local_events`/`local_events_text`；新增接受地点的三参重载，逐窗口
  事件调用 `lunar_eclipse_visibility`/`solar_eclipse_local_circumstances`，
  每条月食如 `月全食 2025-09-07 18:11:49 UT1 · 最大食高度 3.3° · 本地
  可见`，日食本地有食时如 `日全食 2024-04-08 18:17:20 UT1 · 本地
  日全食 2024-04-08 18:40:07 UT1 · 食分 1.020 · 遮掩率 100.0% · 太阳
  高度 65.9° · 本地可见`、本地无食时 `日偏食 2025-09-21 19:41:55 UT1 ·
  本地 无日食`；二参重载字段为空；主程序以星盘地点在初始与每次重建后
  填充；LAP 新增只读 `state.lunar_eclipse_visibility` 与
  `state.solar_eclipse_local`；不改变页面、盘种、布局、绘制或截图；
  app 测试以桩盘逐事件独立拼装核对与二参重载空字段；真实 LAP（默认
  地点 0°, 0°）初始月食可见性为 2025-09-07 本地可见 3.3°、2026-03-03
  本地不可见 −78.7°，改为 2025-09-07T18:12:58 后为 2025-03-14（−12.2°
  本地可见）、2025-09-07、2026-03-03 三次，日食本地见食初始 2025-09-21、
  2026-02-17 均为本地无日食，改后含 2025-03-29、2025-09-21、2026-02-17；
  见
  [ADR-0421](docs/adr/0421-app-eclipse-location-views-lap-state.md)；
- 已实现西洋月食地影模型选项：`include/qizheng/western.hpp` 新增
  `LunarEclipseShadowModel`（`Geometric`/`Danjon`/`Chauvenet`）与
  `LunarEclipseOptions`（默认 `Geometric`）；`lunar_eclipse_state`、
  `find_lunar_eclipses`、`lunar_eclipse_contacts` 与
  `qizheng/planetary_hours.hpp` 的 `lunar_eclipse_visibility` 新增
  `options` 形参（默认几何，结果不变）；`Danjon` 用
  `Ru = 1.01 × Pm − Ss + Ps`、`Rp = 1.01 × Pm + Ss + Ps`，`Chauvenet` 用
  `1.02 × (0.998340 × Pm ∓ Ss + Ps)`（Pm/Ss/Ps 为月球地平视差、太阳地心
  视半径、太阳地平视差；弧度转度），影响类型、食分、接触与可见性；
  不修改 `Chart`、盘种、应用界面或 LAP；桩盘核对 Danjon/Chauvenet
  半径与食分公式、搜索与接触条件；真实 DE440s 的 Danjon 食分与 NASA
  5MCLE 目录差 ≤ 0.0005（如 2025-09-07 1.3623/2.3444 对 1.3619/2.3440）
  且持续期 326.7/209.4/82.1 分钟与目录一致；见
  [ADR-0422](docs/adr/0422-lunar-eclipse-shadow-model-options.md)；
- 已实现西洋日食全局接触时刻：`include/qizheng/western.hpp` 新增
  `SolarEclipseContacts` 与
  `solar_eclipse_contacts(provider, maximum_jd_tdb)`；`src/western.cpp` 以
  `solar_eclipse_geometry` 求 P1/P4（`d = R_e + 半影半径`）与 U1/U4
  （`d = R_e + |本影半径|`，负值表示反本影）的根（自最大食 0.005 天
  步长向两侧扫描最多 2 天，再二分 60 次）；P1/P4 对所有日食存在，
  U1/U4 仅日全食、日环食与全环食存在（偏食为 `nullopt`）；错误带
  `solar eclipse contacts` 上下文；位于 `qizheng_core`，不修改 `Chart`、
  既有 API、盘种、界面或 LAP；真实 DE440s 核对 2024-04-08 日全食
  （P1 15:42:14、U1 16:38:50、U4 19:55:50、P4 20:52:29 UT1，公开表差
  ≤ 21 秒）、2023-10-14 日环食（KASI 差 ≤ 10 秒）、2025-03-29 偏食仅
  P1/P4（差 ≤ 26 秒）与 2026-02-17 掠地环食，并复核接触条件
  `d ≈ R_e + 半径`；见
  [ADR-0423](docs/adr/0423-western-solar-eclipse-global-contacts.md)；
- 已实现应用日食全局接触视图及只读 LAP 语义状态：
  `WesternSolarEclipseViewModel` 追加 `contact_events`/
  `contact_events_text`；不带地点与带地点两个构建重载都对窗口每个事件
  调用 `solar_eclipse_contacts`，每条以事件类型/最大食 UT1 时刻开头，
  后接存在的 `P1/U1/U4/P4` 完整 UT1 日期时间（日偏食仅 P1/P4），以
  ` · ` 连接；既有 `events`/`events_text`/`local_events`/
  `local_events_text` 不变；主程序新增只读 LAP
  `state.solar_eclipse_contacts`；不改变页面、盘种、布局、绘制或截图；
  app 测试以桩盘逐事件独立拼装并与两重载比对；真实 LAP 初始
  `state.solar_eclipse_contacts` 为 2025-09-21 日偏食（P1 17:29:43、P4
  21:54:13 UT1）与 2026-02-17 日环食（P1 09:56:06、U1 11:41:38、
  U4 12:42:12、P4 14:27:41 UT1），改为 2025-09-07T18:12:58 后含
  2025-03-29 日偏食（P1 08:50:44、P4 12:44:08）等三次；见
  [ADR-0424](docs/adr/0424-app-solar-eclipse-contacts-view-lap-state.md)；
- 已实现应用月食 Danjon 地影口径视图及只读 LAP 语义状态：
  `make_western_lunar_eclipse_view_model` 的两个重载新增
  `const western::LunarEclipseOptions& options = {}` 并透传到
  `lunar_eclipse_state`/`find_lunar_eclipses`/`lunar_eclipse_contacts`/
  `lunar_eclipse_visibility`；`WesternViewModel` 新增可选
  `lunar_eclipse_danjon`，主程序在初始与每次重建后以
  `LunarEclipseShadowModel::Danjon` 与星盘地点构建（失败打印
  `月食 Danjon 视图失败` 并留空）；LAP 新增只读
  `state.lunar_eclipse_danjon`、`_list`、`_events`、`_contacts`、
  `_visibility`；既有几何状态不变；不改变页面、盘种、布局、绘制或截图；
  app 测试以桩盘核对 Danjon 视图全部字段与领域 Danjon 独立拼装一致；
  真实 LAP 初始 `state.lunar_eclipse_danjon` 为 `当前 无月食 · 前后 180 天
  2 次月食`、`_events` 为 `月全食 2025-09-07 18:11:49 UT1 · 本影食分
  1.362 · 半影食分 2.344 · 月全食 2026-03-03 11:33:43 UT1 · 本影食分
  1.151 · 半影食分 2.184`，2025-09-07 六接触 P1 15:28:27 至 P4 20:55:07
  UT1 与公开目录差 ≤ 7 秒；改时刻后含 2025-03-14（1.179/2.260）等三次；
  见
  [ADR-0425](docs/adr/0425-app-lunar-eclipse-danjon-view-lap-state.md)；
- 已实现西洋主限十曜至映点与对映点：新增 `PrimaryDirectionAntiscionPoint`、
  `PrimaryDirectionAntiscionPointSet` 与
  `primary_directions_to_antiscia(chart, options)`，复用
  `PrimaryDirectionOptions`；方向点取 `antiscion_positions` 中十曜映点
  `normalize(180°−L)` 与对映点 `normalize(360°−L)` 黄经并视为黄纬 0，
  `source` 为映点来源星、`kind` 区分映点/对映点，十曜按 `frame` 取实际
  黄纬或 0；按非角宫头 Placidus 比例半日弧求正逆弧；固定 200 条
  （`body`→`source`→`kind`，含星体到自身映点/对映点）；校验先调用
  `primary_directions` 再调用 `antiscion_positions`，错误带
  `primary directions to antiscia` 上下文；不含上升/中天映点、恒星、
  月球虚点、七赫尔墨斯点、中点、其他阿拉伯点、其他方向点、其他体系、
  页面或 LAP；不调用星历、不修改 `Chart`、既有主限 API、盘种或界面；
  桩与真实 DE440s 测试；见
  [ADR-0426](docs/adr/0426-western-primary-direction-antiscia.md)；
- 已实现应用主限方向汇总加入映点与对映点（第 14 族）：在
  `make_western_primary_directions_view_model` 的“辅助点”之后插入调用
  `primary_directions_to_antiscia(chart, options)`，压入“映点”行，复用
  `row_value` 汇总条数与直接弧范围（固定 200 条）；`rows` 固定 14 行，
  既有 13 族顺序/文本与四角/`state.primary_angle_directions` 不变；
  `state.primary_directions` 含第 14 族；不新增 LAP 键，不改页面、盘种
  或视觉；app 测试核对 14 条标签与固定条数、映点条数同领域、四角文本
  与上升非有限报错；真实 LAP 含 `映点 200 条 · 直接弧 0.074°–71.646°`；
  见
  [ADR-0427](docs/adr/0427-app-primary-direction-summary-antiscia.md)；
- 已实现西洋法达第五、六层细分：`FirdariaOptions::max_level` 接受 1..6
  （默认仍 2；`firdaria max_level must be in 1..6`），`FirdariaMoment`
  末尾追加 `deeper_subperiods`；`max_level=5/6` 时每个 L4/L5 按父层同一
  规则递归生成第五、六层 `children`（`Equal` 七等分 / `AbProportional`
  九位比例，首末对齐父周期）；`firdaria_at` 第 3..max_level 层逐层匹配，
  第三、四层仍写 `subsubperiod`/`subsubsubperiod`，第五、六层依次压入
  `deeper_subperiods`；1..4 既有结果不变，`max_level=7` 报错；不改
  `Chart`、星历、盘种、界面或 LAP；桩盘（Equal/AB 五、六层结构与路径）
  与真实 DE440s 测试；app 测试中法达视图的旧 `max_level=5` 非法断言改为 7；见
  [ADR-0428](docs/adr/0428-western-firdaria-deeper-levels.md)；
- 已实现应用法达视图与只读 LAP 接入第五、六层：`WesternFirdariaViewModel`
  追加 `subsubsubsubperiod_ruler`/`subsubsubsubsubperiod_ruler`；
  `make_western_firdaria_view_model` 对 `firdaria_at` 的
  `deeper_subperiods` 追加“第五层”“第六层”摘要；主程序在初始与每次
  重建时以 `FirdariaOptions{max_level=6}` 构建法达视图，只读 LAP
  `state.firdaria` 含第三至第六层，`state.firdaria_periods` 与页面、
  盘种、布局、绘制、截图不变；app 测试 `max_level=6` 摘要含第五、六层
  且两个字段回填、非法 7 报错；真实 LAP 启动 7.80 秒含 `… 第五层
  月亮 0.000–0.004 岁 · 第六层 月亮 0.000–0.001 岁`；见
  [ADR-0429](docs/adr/0429-app-firdaria-deep-levels-lap-state.md)；
- 已实现恒星黄道用户自定义 ayanamsa 锚点：新增 `AyanamsaAnchor`
  （参考 TT 与平 ayanamsa）以及 `ayanamsa_deg`/`sidereal_longitude_deg`/
  `tropical_longitude_deg` 的锚点重载；按 `normalize(anchor +
  P03(jd_tt) − P03(anchor.jd_tt) + (True 时 Δψ(jd_tt)))` 传播，`True`
  只在目标日期加章动；锚点两项须有限、kind 已定义；不改既有系统重载、
  `Chart`、`ChartOptions`、星历、盘种、界面或 LAP；桩盘（Lahiri/Fagan
  锚点与系统一致、任意锚点、双向换算/回绕、错误路径）与真实 DE440s
  测试；见 [ADR-0430](docs/adr/0430-ayanamsa-custom-anchor.md)；
- 已实现西洋希腊十年 L1/L2 日周期变体：`DecennialsSubdivision` 追加
  `DayCycleFromL2`/`DayCycleFromL1`；`DayCycleFromL2` 的 L1 仍 129 个月、
  L2–L4 为小年天数循环；`DayCycleFromL1` 每个 L1 为 129 天、L2–L4 为
  日周期；主周期数上限按 L1 日周期估算；名称追加“129 天周期（自 L2）”
  “129 天周期（自 L1）”；默认 `Proportional`、既有 `DayCycle` 与
  `max_level` 1..4 不变；不改 `Chart`、星历、盘种、界面或 LAP；
  桩盘（L2 40 年 210 个 L2、L1 2 年 6 个 L1 与截断、max_level=1）与
  真实 DE440s 测试；见
  [ADR-0431](docs/adr/0431-western-decennials-day-cycle-l1-l2.md)；
- 已实现西洋中世纪连续度数小限命名起点：新增 `MedievalProfectionOrigin`
  （`Ascendant` 默认/`Midheaven`/`Fortune`/`Spirit`/`Sun`/`Moon`）与
  `medieval_profection_origin_name`；`MedievalProfectionOptions` 追加
  `origin`、`MedievalProfectionResult` 追加 `origin` 回显；未给显式黄经
  时按 `origin` 取上升/中天（须有限）、福点/精神点（`hermetic_lots`）
  或太阳/月亮（本命黄经）；显式 `origin_longitude_deg` 保留，但与
  `origin != Ascendant` 冲突报错；不调用星历、不改 `Chart`、既有默认
  结果、盘种、界面或 LAP；桩盘（六种起点、冲突/缺来源错误、名称表）与
  真实 DE440s 测试；见
  [ADR-0432](docs/adr/0432-western-medieval-profection-origins.md)；
- 已实现西洋主限十曜至十二宫头映点与对映点：新增
  `PrimaryDirectionHouseCuspAntiscion`、
  `PrimaryDirectionHouseCuspAntiscionSet` 与
  `primary_directions_to_house_cusp_antiscia(chart, options)`，复用
  `PrimaryDirectionOptions`；方向点取 `house_cusp_antiscia` 十二宫头
  （1..12）映点与对映点黄经并视为黄纬 0，`house` 为来源宫头、`kind`
  区分映点/对映点，十曜按 `frame` 取实际黄纬或 0；按比例半日弧求正逆弧；
  固定 240 条（`body`→`house`→`kind`）；校验继承 `primary_directions`
  与 `house_cusp_antiscia`，错误带 `primary directions to house cusp
  antiscia` 上下文；宫头 1/10 的映点与 `antiscion` 族同黄经时按宫头来源
  分别报告；不含宫头直接黄经、上升/中天映点、恒星、月球虚点、七赫尔墨斯
  点、中点、其他阿拉伯点、其他方向点、其他体系、页面或 LAP；不调用星历、
  不修改 `Chart`、既有主限 API、盘种或界面；桩与真实 DE440s 测试；见
  [ADR-0433](docs/adr/0433-western-primary-direction-house-cusp-antiscia.md)；
- 已实现应用主限方向汇总加入宫头映点与对映点（第 15 族）：在
  `make_western_primary_directions_view_model` 的“映点”之后插入调用
  `primary_directions_to_house_cusp_antiscia(chart, options)`，压入
  “宫头映点”行，复用 `row_value` 汇总条数与直接弧范围（固定 240 条）；
  `rows` 固定 15 行，既有 14 族顺序/文本与四角/`state.primary_angle_directions`
  不变；`state.primary_directions` 含第 15 族；不新增 LAP 键，不改页面、
  盘种或视觉；app 测试核对 15 条标签与固定条数、宫头映点条数同领域、四角
  文本与上升非有限报错；真实 LAP（启动 7.79 秒）含 `宫头映点 240 条 ·
  直接弧 0.313°–86.562°`；见
  [ADR-0434](docs/adr/0434-app-primary-direction-summary-house-cusp-antiscia.md)；
- 已实现西洋相位格局十二宫头参与：新增 `AspectPatternHouseMember`
  （十曜 + 十二宫头，共 22 值）、`AspectPatternWithHouseCusps`、
  `AspectPatternWithHouseCuspsSet` 与
  `aspect_patterns_with_house_cusps(chart, options)`；点位 = 十曜 +
  `chart.houses.cusp_longitudes_deg[0..11]`，不读取 `Chart::angles`；
  几何/容许度沿用 `aspect_patterns`，星群按 22 点、`min_stellium_bodies`
  3..22；用 307 个 10 点覆盖子集复用 `aspect_patterns` 映射去重，星群
  在 22 点单独计算；结果按类型/星座/points 排序；不调用星历、不改
  `Chart`、既有格局 API、盘种、界面或 LAP；桩盘（`{Sun, Moon, House1}`
  大三角与星群、错误路径）与真实 DE440s（纯十曜非星群双向一致、无重复、
  最小 22/23、NaN 宫头）测试；见
  [ADR-0435](docs/adr/0435-western-aspect-patterns-with-house-cusps.md)；
- 已实现应用宫头参与相位格局语义视图及只读 LAP 语义状态：新增
  `make_western_house_cusp_aspect_pattern_view_model(chart, options = {})`
  （调用 `aspect_patterns_with_house_cusps`，十曜 + 十二宫头 22 点，宫头
  成员显示 `第N宫头`）；`WesternViewModel` 追加可选
  `house_cusp_aspect_patterns`；主程序在本命视图初始与每次重建后构建，
  失败打印并留空；只读 LAP 新增 `state.house_cusp_aspect_patterns`；
  既有 `aspect_patterns`/`state.aspect_patterns` 不变；不改变页面、盘种、
  布局、绘制或截图；app 测试（大三角/星群文本、NaN 宫头）与真实 LAP
  （557 条，启动 7.99 秒）验证；见
  [ADR-0436](docs/adr/0436-app-house-cusp-aspect-pattern-view-lap-state.md)；
- 已实现西洋自定义阿拉伯点（Lot）公式领域 API：新增 `LotOperandKind`
  （`ChartPoint` 使用十曜/上升/中天的 `ChartPoint`，`Lot` 使用七赫尔墨斯
  点的 `LotKind`）、`LotOperand`、`CustomLotFormula`（`first`/`second`/
  `third` 与 `sect_flip`，默认 true）、`CustomLotResult`（`day_chart`、
  `longitude_deg`、`zodiac`、`house`）与 `custom_lot(chart, formula)`；
  日生 `first + second − third`，`sect_flip=true` 且夜生改为
  `first + third − second`，结果归一 `[0, 360)` 并给出星座与落宫；昼夜
  判定沿用太阳几何高度，始终需要太阳黄经/黄纬、真黄赤交角 `(0, 90)`、
  GAST 与地点；`ChartPoint` 操作数要求该星曜存在或上升/中天有限，
  `Lot` 操作数按需调用 `hermetic_lots` 并继承其前提，结果落宫需十二宫头
  有限并覆盖；不调用星历、不改 `Chart`、既有 API、相位、盘种、界面或
  LAP；不提供固定 177 项表；桩盘（Fortune/Spirit、自定义 70°/130°、
  无翻转、Lot 操作数与错误路径）与真实 DE440s（七点一致、自定义公式、
  Lot 操作数）测试；见
  [ADR-0437](docs/adr/0437-western-custom-lot-formula.md)；
- 已实现应用七赫尔墨斯点与自定义阿拉伯点语义视图及只读 LAP 语义状态：
  新增 `WesternHermeticLotViewModel`（`day_chart`/`summary`/`positions`/
  `positions_text`）、`WesternCustomLotViewModel`（`day_chart`/`summary`/
  `text`）、`make_western_hermetic_lot_view_model(chart)` 与
  `make_western_custom_lot_view_model(chart, formula)`；七赫尔墨斯点按领域
  顺序生成中文名、星座/度数与落宫文本（摘要 `昼盘/夜盘 · 7 个赫尔墨斯点`）；
  自定义点以调用方公式生成昼夜、黄经三位小数、星座/度数与落宫摘要，主程序
  固定福点公式 `{上升, 月亮, 太阳}`、`sect_flip=true`；`WesternViewModel`
  追加可选 `hermetic_lots` 与 `custom_lot`；主程序本命视图初始与每次重建后
  构建（失败打印 `赫尔墨斯点视图失败`、`自定义阿拉伯点视图失败` 并留空）；
  LAP 新增只读 `state.hermetic_lots`、`state.hermetic_lots_list` 与
  `state.custom_lot`；不改变页面、盘种、布局、绘制或截图；app 测试（7 条
  文本、福点与自定义 `{上升, 金星, 土星}` 公式、NaN 宫头错误）与真实 LAP
  （7 条 127 字符、启动 7.91 秒）验证；见
  [ADR-0438](docs/adr/0438-app-hermetic-custom-lot-view-lap-state.md)；
- 已实现应用命宫/身宫宫度摘要语义视图及只读 LAP 语义状态：
  `ChartViewModel` 追加 `life_self_summary`、`life_self_lines`（2 条）与
  `life_self_text`，由 `make_chart_view_model` 调用
  `life_self_summary(chart)` 填充（查表失败留空、不影响排盘）；摘要
  `命宫 宫支 · 宫主 X · 度主 Y · 身宫 宫支 · 宫主 X · 度主 Y`，两条完整
  文本 `命宫/身宫 宫支 阴阳 宫主 X 度主 Y 宿度 古度`（示例盘
  `命宫 申 阳 宫主 水 度主 水 参水 1.86 古度`）；LAP 新增只读
  `state.life_self` 与 `state.life_self_list`；页面上已有零散命宫/身宫
  文本不变；不改变盘种、布局、绘制或截图；app 测试独立拼装核对与真实
  LAP（启动 7.90 秒）验证；见
  [ADR-0439](docs/adr/0439-app-life-self-view-lap-state.md)；
- 已实现应用七政五行生克与命宫恩用仇难语义视图及只读 LAP 语义状态：
  `ChartViewModel` 追加 `wuxing_summary`、`wuxing_relations`（4 条）与
  `wuxing_text`，由 `make_chart_view_model` 调用
  `life_palace_wuxing_relations(chart.life.palace)` 并按 `ChartBody` 顺序
  生成恩、用、仇、难星曜文本（失败留空、不影响排盘）；摘要如
  `命宫 申 水 · 恩 金 · 用 木、炁 · 仇 火、罗 · 难 土、计`（午/未命宫
  五行项记作太阳/太阴）；LAP 新增只读 `state.wuxing_relations` 与
  `state.wuxing_relations_list`；不改变页面、盘种、布局、绘制或截图；
  app 测试独立拼装核对与真实 LAP（启动 8.03 秒）验证；见
  [ADR-0440](docs/adr/0440-app-wuxing-relations-view-lap-state.md)；
- 已实现应用七政升殿语义视图及只读 LAP 语义状态：`ChartViewModel` 追加
  `dian_summary`、`dian_bodies` 与 `dian_text`，由 `make_chart_view_model`
  对每颗星调用三参数 `dignity_set(body, palace, mansion)` 筛选
  `DignityState::Dian`（按 `ChartBody` 顺序收集 `星曜单字 宿名` 条目），
  摘要 `升殿 N 曜` 或 `无升殿`（查表失败时留空、不影响排盘）；
  `BodyRow::dignity` 仍只显示六种宫支表状态；LAP 新增只读 `state.dian`
  与 `state.dian_list`；不改变页面、盘种、布局、绘制或截图；app 测试
  独立筛选核对与真实 LAP（启动 7.91 秒，`升殿 1 曜`、`木 井`）验证；
  见 [ADR-0441](docs/adr/0441-app-dian-dignity-view-lap-state.md)；
- 已实现恒星黄道 Spica 定义动态 ayanamsa：新增
  `qizheng::western::spica_ayanamsa_deg(provider, jd_tdb)`（角宿一视黄经
  减 180°）、`SpicaSiderealChart` 与 `spica_sidereal_chart(provider, chart)`
  （位于 `qizheng_ephemeris`）；按 `sidereal_chart` 相同规则换算十曜
  黄经/星座/速度、上升/中天与十二宫宫头，黄纬/落宫/相位保留，ayanamsa
  速度取 TDB ±0.5 天中心差分；输入须未标记恒星黄道，结果
  `request.options.sidereal` 保持关闭（Spica 模式不以 `SiderealOptions`
  记录）；不改 `AyanamsaSystem`/核心 `ayanamsa` 函数、自定义锚点、应用
  或 LAP；真实 DE440s 测试（Spica 恒星黄经 180°、换算一致与错误路径）；
  见 [ADR-0442](docs/adr/0442-western-spica-defined-ayanamsa.md)；
- 已实现应用 Spica 定义动态 ayanamsa 恒星黄道视图及只读 LAP 语义状态：
  新增 `WesternSpicaSiderealChartViewModel`
  （`ayanamsa_deg`/`ayanamsa_speed_deg_per_day`/`summary`/`entries`/
  `entries_text`）与 `make_western_spica_sidereal_chart_view_model(provider,
  chart)`；调用 `spica_sidereal_chart` 生成 12 条 `锚点 本命 X° 恒星 Y°`
  文本与 `恒星黄道 · Spica 定义 · 黄经偏移 N.NNN° · 12 锚点` 摘要；
  `WesternViewModel` 追加可选 `spica_sidereal_chart`，主程序本命视图初始
  与每次重建后构建（失败打印 `Spica 恒星黄道视图失败` 并留空）；LAP 新增
  只读 `state.spica_sidereal_chart` 与 `state.spica_sidereal_chart_list`；
  既有恒星黄道（system/kind）视图/状态与页面、盘种、布局、绘制、截图
  不变；app 测试（桩 provider，12 条/摘要/字段/错误路径）与真实 LAP
  （启动 7.91 秒，`黄经偏移 24.199°`，12 条 343 字符）验证；见
  [ADR-0443](docs/adr/0443-app-spica-sidereal-view-lap-state.md)；
- 已实现西洋相位格局七赫尔墨斯点参与：新增 `AspectPatternLotMember`
  （十曜 + 福点、精神点、爱欲点、必然点、勇气点、胜利点、复仇点，共 17
  值）、`AspectPatternWithHermeticLots`、`AspectPatternWithHermeticLotsSet`
  与 `aspect_patterns_with_hermetic_lots(chart, options = {})`；点位 =
  十曜 + `hermetic_lots` 七点，继承其全部前提（七古典行星、上升/宫头、
  地球定向、真黄赤交角与地点），`day_chart` 回显；几何/容许度沿用
  `aspect_patterns`，星群按 17 点、`min_stellium_bodies` 3..17；用 66 个
  10 点覆盖子集（离线验证覆盖全部 C(17,5)=6188 个 5 点子集）复用
  `aspect_patterns` 映射去重，星群在 17 点单独计算；结果按类型/星座/
  points 排序；不调用星历、不改 `Chart`、既有格局 API、盘种、界面或
  LAP；桩盘（`{Sun, Moon, Mercury}` 大三角、星群、十曜双向一致、错误
  路径）与真实 DE440s 测试；见
  [ADR-0444](docs/adr/0444-western-aspect-patterns-with-hermetic-lots.md)；
- 已实现应用七赫尔墨斯点参与相位格局语义视图及只读 LAP 语义状态：
  新增 `make_western_hermetic_lot_aspect_pattern_view_model(chart,
  options = {})`（调用 `aspect_patterns_with_hermetic_lots`，十曜 + 七点
  17 点，七点成员显示 `lot_name` 名称）；`WesternViewModel` 追加可选
  `hermetic_lot_aspect_patterns`；主程序本命视图初始与每次重建后构建
  （失败打印 `赫尔墨斯点参与相位格局视图失败` 并留空）；LAP 新增只读
  `state.hermetic_lot_aspect_patterns`；既有十曜/宫头参与视图与状态、
  页面、盘种、布局、绘制或截图不变；app 测试（17 点桩盘大三角/星群/
  摘要、NaN 宫头/体）与真实 LAP（51 条、922 字符、启动 7.91 秒）验证；
  [ADR-0445](docs/adr/0445-app-hermetic-lot-aspect-pattern-view-lap-state.md)；
- 已实现西洋相位格局四辅助点参与：新增
  `AspectPatternAuxiliaryPointMember`（十曜 + 宿命点、反宿命点、东升点、
  西降点，共 14 值）、`AspectPatternWithAuxiliaryPoints`、
  `AspectPatternWithAuxiliaryPointsSet`（`options`/`point_count`/
  `local_sidereal_deg`/`true_obliquity_deg`/`latitude_deg`/`patterns`）与
  `aspect_patterns_with_auxiliary_points(chart, options = {})`；点位 = 十曜 +
  `auxiliary_points` 四辅助点，继承其前提并回显当地恒星时/真黄赤交角/
  纬度；几何/容许度沿用 `aspect_patterns`，星群按 14 点、
  `min_stellium_bodies` 3..14；用 22 个 10 点覆盖子集（离线验证覆盖全部
  C(14,5)=2002 个 5 点子集）复用 `aspect_patterns` 映射去重，星群在 14 点
  单独计算；结果按类型/星座/points 排序；不调用星历、不改 `Chart`、
  既有格局 API、盘种、界面或 LAP；桩盘（`{Sun, Mars, Neptune}` 大三角、
  十曜双向一致、错误路径）与真实 DE440s 测试；见
  [ADR-0446](docs/adr/0446-western-aspect-patterns-with-auxiliary-points.md)；
- 已实现应用四辅助点参与相位格局语义视图及只读 LAP 语义状态：新增
  `make_western_auxiliary_point_aspect_pattern_view_model(chart,
  options = {})`（调用 `aspect_patterns_with_auxiliary_points`，十曜 +
  四辅助点 14 点，辅助点成员显示 `auxiliary_point_name` 名称）；
  `WesternViewModel` 追加可选 `auxiliary_point_aspect_patterns`；主程序
  本命视图初始与每次重建后构建（失败打印 `辅助点参与相位格局视图失败`
  并留空）；LAP 新增只读 `state.auxiliary_point_aspect_patterns`；既有
  十曜/宫头/七赫尔墨斯点参与视图与状态、页面、盘种、布局、绘制或截图
  不变；app 测试（14 点桩盘大三角/摘要、NaN 宫头/GAST）与真实 LAP
  （109 条、2091 字符、启动 7.96 秒）验证；见
  [ADR-0447](docs/adr/0447-app-auxiliary-point-aspect-pattern-view-lap-state.md)；
- 已实现恒星黄道通用恒星定义动态 ayanamsa：新增
  `qizheng::western::star_ayanamsa_deg(provider, star,
  sidereal_longitude_deg, jd_tdb)`（任意 `FixedStar` 视黄经减指定恒星
  黄经）、`StarDefinedSiderealChart` 与
  `star_sidereal_chart(provider, star, sidereal_longitude_deg, chart)`
  （位于 `qizheng_ephemeris`）；按 `sidereal_chart` 相同规则换算十曜
  黄经/星座/速度、上升/中天与十二宫宫头，黄纬/落宫/相位保留，回显所用
  恒星与指定黄经；输入须未标记恒星黄道，结果 `request.options.sidereal`
  保持关闭；不改 Spica 特例、`AyanamsaSystem`/`SiderealOptions`、核心
  `ayanamsa` 函数、应用或 LAP；真实 DE440s 测试（Spica+180 等价、
  Regulus+150、错误路径）；见
  [ADR-0448](docs/adr/0448-western-star-defined-ayanamsa.md)；
- 已实现应用通用恒星定义动态 ayanamsa 参数化语义视图：新增
  `WesternStarDefinedSiderealChartViewModel`（`star`/
  `sidereal_longitude_deg`/`ayanamsa_deg`/`ayanamsa_speed_deg_per_day`/
  `summary`/`entries`/`entries_text`）与
  `make_western_star_defined_sidereal_chart_view_model(provider, chart,
  star, sidereal_longitude_deg)`；以 `star_sidereal_chart` 换算整盘并回显
  定义，生成 12 条 `锚点 本命 X° 恒星 Y°` 文本与
  `恒星黄道 · <星名> 定义 N.NNN° · 黄经偏移 N.NNN° · 12 锚点` 摘要；
  参数化视图（无固定默认恒星/黄经），主程序不自动构建、不新增 LAP 状态；
  不改 Spica/system-kind 视图、页面、盘种、布局、绘制或截图；app 测试
  （Spica+180 与 Spica 视图等价、Regulus+150 与领域一致、非法恒星/NaN
  指定黄经/已标记恒星盘错误）验证；见
  [ADR-0449](docs/adr/0449-app-star-defined-sidereal-view.md)；
- 已实现应用通用恒星定义动态 ayanamsa 启动选项与只读 LAP 语义状态：
  新增启动参数 `--star-defined-ayanamsa STAR:DEG`（默认关闭；星名按固定
  恒星目录英文名归一化匹配，忽略大小写/空格/连字符/下划线，黄经须有限）与
  `StarDefinedAyanamsaOption`；启用时主程序在本命视图初始与每次重建后调用
  `make_western_star_defined_sidereal_chart_view_model` 写入
  `WesternViewModel::star_defined_sidereal_chart`（失败打印
  `通用恒星定义视图失败` 并留空）；LAP 新增只读
  `state.star_defined_sidereal_chart` 与
  `state.star_defined_sidereal_chart_list`（默认关闭时为空）；不改既有
  Spica/system-kind 视图/状态、页面、盘种、布局、绘制或截图；真实 LAP
  （`regulus:150` 摘要 `恒星黄道 · Regulus 定义 150.000° · 黄经偏移
  0.190° · 12 锚点`、12 条 344 字符，默认空，非法参数退出 2）验证；见
  [ADR-0450](docs/adr/0450-app-star-defined-ayanamsa-option-lap-state.md)；
- 已实现恒星黄道自定义锚点接入 `SiderealOptions`/`build_chart`：
  `SiderealOptions` 追加 `std::optional<AyanamsaAnchor> anchor`（有值优先于
  `system`，`enabled=false` 时忽略）；新增 `AnchoredSiderealChart` 与
  `sidereal_chart(chart, anchor, kind)` 重载（以
  `ayanamsa_deg(jd_tt, anchor, kind)` 求偏移并按既有规则换算整盘，回显
  anchor/kind/速度，结果 `request.options.sidereal` 置 enabled/kind/anchor）；
  `build_chart` 恒星分支在 anchor 有值时优先调用锚点重载；不改既有
  system/kind 重载、`SiderealChart`、`Chart` 布局、`AyanamsaSystem`、应用
  或 LAP；桩测试（Lahiri 锚点等价、回显、NaN/已标记错误、`build_chart`
  锚点与 `enabled=false` 热带）验证；见
  [ADR-0451](docs/adr/0451-western-sidereal-anchor-chart-options.md)；
- 已实现应用自定义 ayanamsa 锚点视图、启动选项与只读 LAP 语义状态：
  新增 `WesternAnchoredSiderealChartViewModel`
  （`anchor`/`kind`/`ayanamsa_deg`/`ayanamsa_speed_deg_per_day`/`summary`/
  `entries`/`entries_text`）与
  `make_western_anchored_sidereal_chart_view_model(chart, anchor,
  kind = True)`；以 `sidereal_chart(chart, anchor, kind)` 换算整盘并回显
  定义，生成 12 条 `锚点 本命 X° 恒星 Y°` 与 `恒星黄道 · 自定义锚点 JD
  N.NNN N.NNN° · 真/平 · 黄经偏移 N.NNN° · 12 锚点` 摘要；新增启动参数
  `--ayanamsa-anchor JD:DEG`（默认关闭，与 `--ayanamsa-kind` 配合），主
  程序本命视图初始与每次重建后构建并写入
  `WesternViewModel::anchored_sidereal_chart`（失败打印
  `自定义锚点恒星黄道视图失败` 并留空）；LAP 新增只读
  `state.anchored_sidereal_chart`/`state.anchored_sidereal_chart_list`；
  不改既有 Spica/system-kind/通用恒星定义视图/状态、页面、盘种、布局、
  绘制或截图；app 测试（锚点与领域一致、NaN/已标记错误）与真实 LAP
  （`2451545:23.85` 摘要黄经偏移 24.213°、12 条 343 字符；默认空；非法
  参数退出 2）验证；见
  [ADR-0452](docs/adr/0452-app-anchored-sidereal-view-lap-state.md)；
- 已实现西洋十二宫头之间入相/出相相位：新增 `HouseCuspPhasedAspect`
  （`first`/`second` 1..12、`kind`/`exact_angle_deg`/`separation_deg`/
  `orb_deg`/`application`）、`HouseCuspPhasedAspectSet` 与
  `house_cusp_phased_aspects(chart, orbs = {})`；对 66 对宫头（`first <
  second`）按 `AspectOrbs` 取最佳主相位（每对至多一条、按对升序），宫头
  速度由 `earth_orientation`/`house_cusps` 在 UT1/TT ±0.001 天重算并中心
  差分（恒星黄道减 ayanamsa 速度、`anchor` 优先）；`aspect_application`
  判入相/出相；需要 UT1/TT、地点、宫头与宫制合法；不读取 `Chart::aspects`、
  不调用星历、不改 `Chart`/既有 API/应用/LAP；桩盘（成员/顺序/无重复/
  orb 关系、自定义或负 orbs、NaN 宫头/UT1、非法纬度/宫制、Lahiri 与锚点
  一致）与真实 DE440s 测试；见
  [ADR-0453](docs/adr/0453-western-house-cusp-phased-aspects.md)；
- 已实现应用宫头之间入相/出相语义视图及只读 LAP 语义状态：新增
  `make_western_house_cusp_phased_aspect_view_model(chart, orbs = {})`
  （复用 `WesternPhasedAspectViewModel`），以 `house_cusp_phased_aspects`
  生成 `第N宫头 相位名 第M宫头 入相/出相 分离 X° 偏差 Y°` 文本与
  `12 宫头 · 相位容许度 · N 条入相出相相位` 摘要；`WesternViewModel`
  追加可选 `house_cusp_phased_aspects`；主程序本命视图初始与每次重建后
  构建（失败打印 `宫头之间入相出相视图失败` 并留空）；LAP 新增只读
  `state.house_cusp_phased_aspects` 与
  `state.house_cusp_phased_aspects_list`；不改既有星体/恒星入相出相视图
  与状态、页面、盘种、布局、绘制或截图；app 测试（逐条/摘要/NaN 宫头/
  自定义 orbs）与真实 LAP（42 条、1668 字符、启动 7.96 秒）验证；见
  [ADR-0454](docs/adr/0454-app-house-cusp-phased-aspect-view-lap-state.md)；
- 已实现西洋主限时间键具名枚举、选项工厂与应用选项回显：新增
  `PrimaryDirectionTimeKey`（`Ptolemy`/`Naibod`）、
  `primary_direction_time_key_name`、`primary_direction_arc_deg_per_year`
  （Ptolemy `1.0`、Naibod `360/365.2422`≈`0.9856473`、未知 `0.0`）与
  `primary_direction_options_for_time_key`（只设速率，未知键交主限 API
  报错）；`make_western_primary_directions_view_model` 增加
  `PrimaryDirectionOptions` 参数（默认不变）并在
  `WesternPrimaryDirectionsViewModel` 回显 `arc_deg_per_year`/`year_days`/
  `frame`；主程序新增 `--primary-direction-time-key NAME`（`ptolemy` 默认
  或 `naibod`，非法值退出 2），LAP 新增只读
  `state.primary_direction_options`（默认 `Ptolemy 键 · 1.000000°/年 ·
  365.2422 天/年 · 实际位置`；Naibod 为 `Naibod 键 · 0.985647°/年 · …`；
  未知速率 `自定义速率`，主限视图不可用时为空）；不改既有主限弧算法、
  结果、视图行、`state.primary_directions`/`state.primary_angle_directions`、
  页面、盘种、布局、绘制或截图；桩盘（名称/速率/工厂/未知枚举）、应用
  （默认/Naibod 回显、rows 与四角文本一致、零速率报错）与真实 LAP
  （默认/naibod 启动 7.94/7.89 秒，主限汇总 494 字符，非法 mars 退出 2）
  验证；见 [ADR-0455](docs/adr/0455-western-primary-direction-time-key.md)；
- 已实现西洋主限 Cardan 时间键：`PrimaryDirectionTimeKey` 追加 `Cardan`，
  `primary_direction_time_key_name` 返回 `Cardan 键`，
  `primary_direction_arc_deg_per_year` 返回 `59′12″`
  （`(59×60+12)/3600` ≈ `0.9866667`）；`primary_direction_options_for_time_key`
  对该键设置速率并保持 `year_days=365.2422`/`InMundo`；主程序
  `--primary-direction-time-key` 接受 `cardan` 与 `Cardan 键`，LAP
  `state.primary_direction_options` 回显 `Cardan 键 · 0.986667°/年 ·
  365.2422 天/年 · 实际位置`；不改既有 Ptolemy/Naibod 速率、主限弧算法
  与结果、视图行、页面或盘种；桩盘（名称/速率/工厂）、应用（视图回显、
  15 行与四角文本一致）与真实 LAP（cardan 启动 7.88 秒、主限汇总 494
  字符、非法 mars 退出 2）验证；见
  [ADR-0456](docs/adr/0456-western-primary-direction-cardan-time-key.md)；
- 已实现应用主限四角方向年数与符号 TDB 日期视图：`WesternPrimaryDirectionsViewModel`
  新增 `angle_years`（与 `angle_directions` 同序的 40 条
  `日→中天 直接 X.XXX 年（JD N.NNN） 逆向 Y.YYY 年（JD M.MMM）`，
  逆向年数非负），在既有四角方向循环中按选项速率/年天数生成；主程序新增
  只读 LAP `state.primary_angle_years`；不改既有 `angle_directions`/
  `state.primary_directions`/`state.primary_angle_directions`、页面或盘种；
  app 测试（默认首条与领域独立格式化一致、Naibod/Cardan 与默认不同）与
  真实 LAP（默认/naibod/cardan 均 40 条 2569 字符，首条 176.448/179.018/
  178.833 年）验证；见
  [ADR-0457](docs/adr/0457-app-primary-angle-years-view-lap-state.md)；
- 已实现西洋主限固定恒星至四角点：在 `western_stars.hpp`（实现属于
  `qizheng_ephemeris`）新增 `PrimaryDirectionFromStar`、
  `PrimaryDirectionFromStarSet` 与
  `primary_directions_from_fixed_stars(provider, chart, options,
  star_options)`；六十 BSC5 子集恒星取 `fixed_star_position`
  （`InMundo` 直接使用位置的真赤道 RA/δ，`InZodiaco` 只用真黄经、黄纬
  视为 0 并按本命真黄赤交角换算），由 `AD = asin(tan φ tan δ)`、
  `OA`/`OD` 与 RAMC 求中天/天底/上升/下降四角弧，最多 240 条；不可
  升落（`tan φ tan δ` 超出 `[-1,1]`）或天球极/半天弧退化的恒星跳过；
  只读本命 TDB、GAST、真黄赤交角、地理经纬度与 `fixed_star_position`，
  不读取十曜、宫头、速度或 `Chart::aspects`，不调用
  `primary_directions`，不修改 `Chart`、既有主限 API、盘种或界面；
  错误带 `primary directions from fixed stars` 上下文；不包含十曜至
  恒星、恒星之间、恒星至其他方向点、其他体系、解释或页面/LAP；真实
  DE440s 测试；见
  [ADR-0458](docs/adr/0458-western-primary-direction-from-fixed-stars.md)；
- 已实现应用固定恒星至四角点主限语义视图及只读 LAP 状态：新增
  `WesternFixedStarAngleDirectionsViewModel`（`summary`/`entries`/
  `entries_text`）与
  `make_western_fixed_star_angle_directions_view_model(provider, chart,
  options = {}, star_options = {})`，调用
  `primary_directions_from_fixed_stars` 生成 `Achernar→中天 直接
  324.431° 324.431 年 逆向 35.569° 35.569 年`、摘要 `60 颗固定恒星 ·
  4 角点 · N 条主限方向` 与 `entries_text`；`WesternViewModel` 追加可选
  `fixed_star_angle_directions`，主程序本命视图初始与每次重建后构建
  （失败打印 `固定恒星四角主限视图失败` 并留空）；LAP 新增只读
  `state.fixed_star_angle_directions` 与
  `state.fixed_star_angle_directions_list`；不改既有固定恒星/主限视图
  与状态、页面或盘种；app 测试（桩 provider 独立拼装一致、零速率报错）
  与真实 LAP（240 条 13409 字符，首条 `Achernar→中天 直接 324.431°
  324.431 年 逆向 35.569° 35.569 年`，启动 7.78 秒）验证；见
  [ADR-0459](docs/adr/0459-app-fixed-star-angle-primary-directions-view-lap-state.md)；
- 已实现西洋主限固定恒星之间（Placidus 比例半日弧）：在
  `western_stars.hpp`（实现属于 `qizheng_ephemeris`）新增
  `PrimaryDirectionStarPair`、`PrimaryDirectionStarPairSet` 与
  `primary_directions_between_fixed_stars(provider, chart, options,
  star_options)`；六十 BSC5 子集恒星取 `fixed_star_position`
  （`InMundo` 直接使用位置真赤道 RA/δ，`InZodiaco` 只用真黄经、黄纬
  视为 0 并按本命真黄赤交角换算），按 `AD = asin(tan φ tan δ)`、
  日/夜半弧与子午距求 Placidus 比例半日弧；对每对有序
  `(significator, promissor)` 求正逆弧、年数与符号 TDB，最多 3540 条；
  不可升落（`tan φ tan δ` 超出 `[-1,1]`）或天球极/半天弧/子午距退化的
  恒星跳过；只读本命 TDB、GAST、交角、地点与恒星位置，不读十曜、宫头、
  速度或 `Chart::aspects`，不调用其他主限 API，不修改 `Chart`、既有主限
  API、盘种或界面；错误带 `primary directions between fixed stars`
  上下文；真实 DE440s 测试；见
  [ADR-0460](docs/adr/0460-western-primary-direction-between-fixed-stars.md)；
- 已实现应用固定恒星之间主限语义视图及只读 LAP 状态：新增
  `WesternFixedStarPairDirectionsViewModel`（`summary`/`entries`/
  `entries_text`）与
  `make_western_fixed_star_pair_directions_view_model(provider, chart,
  options = {}, star_options = {})`，调用
  `primary_directions_between_fixed_stars` 生成 `Achernar→Acubens 直接
  39.159° 39.159 年 逆向 39.159° 39.159 年`、摘要 `60 颗固定恒星 ·
  N 条主限弧` 与 `entries_text`；`WesternViewModel` 追加可选
  `fixed_star_pair_directions`，主程序本命视图初始与每次重建后构建
  （失败打印 `固定恒星之间主限视图失败` 并留空）；LAP 新增只读
  `state.fixed_star_pair_directions` 与
  `state.fixed_star_pair_directions_list`；不改既有固定恒星/主限视图
  与状态、页面或盘种；app 测试（桩 provider 独立拼装一致、零速率报错）
  与真实 LAP（3540 条 202671 字符，首条 `Achernar→Acubens 直接
  39.159° 39.159 年 逆向 39.159° 39.159 年`，启动 7.97 秒）验证；见
  [ADR-0461](docs/adr/0461-app-fixed-star-pair-primary-directions-view-lap-state.md)；
- 已实现西洋主限固定恒星至十二宫头：在 `western_stars.hpp`（实现属于
  `qizheng_ephemeris`）新增 `PrimaryDirectionStarCusp`、
  `PrimaryDirectionStarCuspSet` 与
  `primary_directions_from_fixed_stars_to_house_cusps(provider, chart,
  options, star_options)`；六十 BSC5 子集恒星取 `fixed_star_position`
  （`InMundo` 直接使用位置真赤道 RA/δ，`InZodiaco` 只用真黄经、黄纬
  视为 0 并按本命真黄赤交角换算），角宫头 1/4/7/10 沿用四角点弧，其余
  宫头取 `chart.houses.cusp_longitudes_deg` 并黄纬视为 0 按 Placidus
  比例半日弧，最多 720 条；不可升落/半天弧退化的恒星跳过；只读本命
  TDB、GAST、交角、地点、本命宫头与恒星位置，不读十曜、速度或
  `Chart::aspects`，不调用其他主限 API，不修改 `Chart`、既有主限 API、
  盘种或界面；错误带
  `primary directions from fixed stars to house cusps` 上下文；真实
  DE440s 测试；见
  [ADR-0462](docs/adr/0462-western-primary-direction-fixed-stars-to-house-cusps.md)；
- 已实现应用固定恒星至十二宫头主限语义视图及只读 LAP 状态：新增
  `WesternFixedStarCuspDirectionsViewModel`（`summary`/`entries`/
  `entries_text`）与
  `make_western_fixed_star_cusp_directions_view_model(provider, chart,
  options = {}, star_options = {})`，调用
  `primary_directions_from_fixed_stars_to_house_cusps` 生成
  `Achernar→第1宫 直接 234.431° 234.431 年 逆向 125.569° 125.569 年`、
  摘要 `60 颗固定恒星 · 12 宫头 · N 条主限方向` 与 `entries_text`；
  `WesternViewModel` 追加可选 `fixed_star_cusp_directions`，主程序本命
  视图初始与每次重建后构建（失败打印 `固定恒星宫头主限视图失败` 并留空）；
  LAP 新增只读 `state.fixed_star_cusp_directions` 与
  `state.fixed_star_cusp_directions_list`；不改既有固定恒星/主限视图与
  状态、页面或盘种；app 测试（桩 provider 独立拼装一致、零速率报错）与
  真实 LAP（720 条 39341 字符，首条 `Achernar→第1宫 直接 234.431°
  234.431 年 逆向 125.569° 125.569 年`，启动 8.02 秒）验证；见
  [ADR-0463](docs/adr/0463-app-fixed-star-cusp-primary-directions-view-lap-state.md)；
- 已实现西洋主限固定恒星至七赫尔墨斯点：在 `western_stars.hpp`（实现
  属于 `qizheng_ephemeris`）新增 `PrimaryDirectionStarLot`、
  `PrimaryDirectionStarLotSet` 与
  `primary_directions_from_fixed_stars_to_hermetic_lots(provider, chart,
  options, star_options)`；六十 BSC5 子集恒星取 `fixed_star_position`
  （`InMundo` 直接使用位置真赤道 RA/δ，`InZodiaco` 只用真黄经、黄纬
  视为 0 并按本命真黄赤交角换算），方向点取 `hermetic_lots(chart)` 的
  七个黄经（黄纬视为 0），按 Placidus 比例半日弧求正逆弧、年数与符号
  TDB，最多 420 条；需要 `hermetic_lots` 前提；不可升落/半天弧退化的
  恒星跳过；只读本命 TDB、GAST、交角、地点、七点与恒星位置，不读
  速度或 `Chart::aspects`，不调用其他主限 API，不修改 `Chart`、既有
  主限 API、盘种或界面；错误带
  `primary directions from fixed stars to hermetic lots` 上下文；真实
  DE440s 测试；见
  [ADR-0464](docs/adr/0464-western-primary-direction-fixed-stars-to-hermetic-lots.md)；
- 已实现应用固定恒星至七赫尔墨斯点主限语义视图及只读 LAP 状态：新增
  `WesternFixedStarLotDirectionsViewModel`（`summary`/`entries`/
  `entries_text`）与
  `make_western_fixed_star_lot_directions_view_model(provider, chart,
  options = {}, star_options = {})`，调用
  `primary_directions_from_fixed_stars_to_hermetic_lots` 生成
  `Achernar→福点 直接 46.884° 46.884 年 逆向 46.884° 46.884 年`、摘要
  `60 颗固定恒星 · 7 赫尔墨斯点 · N 条主限方向` 与 `entries_text`；
  `WesternViewModel` 追加可选 `fixed_star_lot_directions`，主程序本命
  视图初始与每次重建后构建（失败打印 `固定恒星七点主限视图失败` 并留空）；
  LAP 新增只读 `state.fixed_star_lot_directions` 与
  `state.fixed_star_lot_directions_list`；不改既有固定恒星/主限视图与
  状态、页面或盘种；app 测试（桩 provider 独立拼装一致、零速率报错）与
  真实 LAP（420 条 22290 字符，首条 `Achernar→福点 直接 46.884°
  46.884 年 逆向 46.884° 46.884 年`，启动 7.96 秒）验证；见
  [ADR-0465](docs/adr/0465-app-fixed-star-lot-primary-directions-view-lap-state.md)；
- 已实现地球定向与恒星时下沉 tyme4cpp 1.6.0：tyme4cpp 新增
  `tyme/time/sidereal.h/.cpp`（`EarthOrientation`、`earth_orientation`、
  `local_apparent_sidereal_time_deg`；IAU 2006 ERA/GMST、IAU 2000B
  章动与真黄赤交角），登记 sources/CMake/聚合头/测试/ABI/文档；
  qizheng `src/sidereal.cpp` 改为调用 `tyme::time` 的薄适配层，
  `qizheng/sidereal.hpp` 公共 API/ABI 与错误上下文不变（仅更新注释），
  不改星历、盘种、界面或 LAP；tyme4cpp CTest 6/6（含新增 sidereal
  测试）与 qizheng 三套构建/CTest 通过；见
  [ADR-0466](docs/adr/0466-qizheng-earth-orientation-tyme4cpp.md)；
- 已实现西洋恒星黄道 Krishnamurti（KP）体系：`AyanamsaSystem` 追加
  `Krishnamurti`，`src/ayanamsa.cpp` 以 J1900.0（JD 2415020.0 TT）的
  公开锚点 `22°21′50″` 按既有 IAU 2006/P03 总进动传播（不使用 KP 的
  Newcomb 线性年率；`True` 仍加 IAU 2000B 黄经章动），名称返回
  `Krishnamurti`；应用 `--ayanamsa-system` 接受 `krishnamurti`/`kp`
  （及 `Krishnamurti`），默认仍 Fagan/Bradley；原把枚举 2 当非法的测试
  改用 99；新增领域锚点/名称/与 Lahiri 差恒定测试、应用
  Krishnamurti+Mean 视图测试与真实 LAP（`恒星黄道 · Krishnamurti · 平 ·
  黄经偏移 24.122° · 12 锚点`，首条 `太阳 本命 238.922° 恒星 214.800°`，
  启动 8.33 秒）；不改既有 Fagan/Bradley、Lahiri 值、视图/LAP 格式、
  页面或盘种；见
  [ADR-0467](docs/adr/0467-western-ayanamsa-krishnamurti.md)；
- 已实现西洋主限固定恒星至四辅助点：在 `western_stars.hpp`（实现属于
  `qizheng_ephemeris`）新增 `PrimaryDirectionStarAuxiliaryPoint`、
  `PrimaryDirectionStarAuxiliaryPointSet` 与
  `primary_directions_from_fixed_stars_to_auxiliary_points(provider,
  chart, options, star_options)`；六十 BSC5 子集恒星取
  `fixed_star_position`（`InMundo` 直接使用位置真赤道 RA/δ，`InZodiaco`
  只用真黄经、黄纬视为 0 并按本命真黄赤交角换算），方向点取
  `auxiliary_points(chart)` 四点黄经（黄纬视为 0），按 Placidus 比例
  半日弧求正逆弧、年数与符号 TDB，最多 240 条；需要辅助点前提；不可
  升落/半天弧退化的恒星跳过；只读本命 TDB、GAST、交角、地点、四点与
  恒星位置，不读速度或 `Chart::aspects`，不调用其他主限 API，不修改
  `Chart`、既有主限 API、盘种或界面；错误带
  `primary directions from fixed stars to auxiliary points` 上下文；真实
  DE440s 测试；见
  [ADR-0468](docs/adr/0468-western-primary-direction-fixed-stars-to-auxiliary-points.md)；
- 已实现应用固定恒星至四辅助点主限语义视图及只读 LAP 状态：新增
  `WesternFixedStarAuxiliaryPointDirectionsViewModel`（`summary`/`entries`/
  `entries_text`）与
  `make_western_fixed_star_auxiliary_point_directions_view_model(provider,
  chart, options = {}, star_options = {})`，调用
  `primary_directions_from_fixed_stars_to_auxiliary_points` 生成
  `Achernar→宿命点 直接 24.681° 24.681 年 逆向 24.681° 24.681 年`、摘要
  `60 颗固定恒星 · 4 辅助点 · N 条主限方向` 与 `entries_text`；
  `WesternViewModel` 追加可选
  `fixed_star_auxiliary_point_directions`，主程序本命视图初始与每次重建后
  构建（失败打印 `固定恒星辅助点主限视图失败` 并留空）；LAP 新增只读
  `state.fixed_star_auxiliary_point_directions` 与
  `state.fixed_star_auxiliary_point_directions_list`；不改既有固定恒星/
  主限视图与状态、页面或盘种；app 测试（桩 provider 独立拼装一致、零速率
  报错）与真实 LAP（240 条 12893 字符，首条 `Achernar→宿命点 直接
  24.681° 24.681 年 逆向 24.681° 24.681 年`，启动 7.92 秒）验证；见
  [ADR-0469](docs/adr/0469-app-fixed-star-auxiliary-point-directions-view-lap-state.md)；
- 已实现西洋恒星黄道 Raman 体系：`AyanamsaSystem` 追加 `Raman`，
  `src/ayanamsa.cpp` 以 J1912.0（JD 2419403.0 TT）的公开锚点
  `21°11′29″` 按既有 IAU 2006/P03 总进动传播（不使用 Raman 自身线性
  年率；`True` 仍加 IAU 2000B 黄经章动），名称返回 `Raman`；应用
  `--ayanamsa-system` 接受 `raman`（及 `Raman`），默认仍
  Fagan/Bradley；新增领域锚点/名称/与 Lahiri 差恒定测试、应用
  Raman+Mean 视图测试与真实 LAP（`恒星黄道 · Raman · 平 · 黄经偏移
  22.782° · 12 锚点`，首条 `太阳 本命 238.922° 恒星 216.140°`，启动
  8.61 秒）；不改既有 Fagan/Bradley、Lahiri、Krishnamurti 值、视图/LAP
  格式、页面或盘种；见
  [ADR-0470](docs/adr/0470-western-ayanamsa-raman.md)；
- 已实现西洋主限固定恒星至本命中点：在 `western_stars.hpp`（实现属于
  `qizheng_ephemeris`）新增 `PrimaryDirectionStarMidpoint`、
  `PrimaryDirectionStarMidpointSet` 与
  `primary_directions_from_fixed_stars_to_midpoints(provider, chart,
  options, star_options)`；六十 BSC5 子集恒星取 `fixed_star_position`
  （`InMundo` 直接使用位置真赤道 RA/δ，`InZodiaco` 只用真黄经、黄纬视为 0
  并按本命真黄赤交角换算），方向点取 `chart_midpoints(chart)` 66 对中点的
  `direct_longitude_deg`/`opposite_longitude_deg`（黄纬均视为 0），按
  Placidus 比例半日弧求正逆弧、年数与符号 TDB，按恒星→中点对→
  direct/opposite 排列，最多 60 × 66 × 2 = 7920 条；需要 `chart_midpoints`
  前提；不可升落/半天弧退化的恒星跳过；只读本命 TDB、GAST、交角、地点、
  中点与恒星位置，不读速度或 `Chart::aspects`，不调用其他主限 API，不修改
  `Chart`、既有主限 API、盘种或界面；错误带 `primary directions from fixed
  stars to midpoints` 上下文；真实 DE440s 测试；见
  [ADR-0471](docs/adr/0471-western-primary-direction-fixed-stars-to-midpoints.md)；
- 已实现应用固定恒星至本命中点主限语义视图及只读 LAP 状态：新增
  `WesternFixedStarMidpointDirectionsViewModel`（`summary`/`entries`/
  `entries_text`）与
  `make_western_fixed_star_midpoint_directions_view_model(provider,
  chart, options = {}, star_options = {})`，调用
  `primary_directions_from_fixed_stars_to_midpoints` 生成
  `Achernar→太阳/月亮 直接 35.063° 35.063 年 逆向 35.063° 35.063 年`
  （对点条目标记 ` 对点`）、摘要 `60 颗固定恒星 · 66 对中点 · N 条主限方向`
  与 `entries_text`；`WesternViewModel` 追加可选
  `fixed_star_midpoint_directions`，主程序本命视图初始与每次重建后构建
  （失败打印 `固定恒星中点主限视图失败` 并留空）；LAP 新增只读
  `state.fixed_star_midpoint_directions` 与
  `state.fixed_star_midpoint_directions_list`；不改既有固定恒星/主限视图与
  状态、页面或盘种；app 测试（桩 provider 独立拼装一致、零速率报错）与
  真实 LAP（7920 条 453601 字符，首条 `Achernar→太阳/月亮 直接 35.063°
  35.063 年 逆向 35.063° 35.063 年`，启动 7.97 秒）验证；见
  [ADR-0472](docs/adr/0472-app-fixed-star-midpoint-directions-view-lap-state.md)；
- 已实现西洋恒星黄道 Yukteshwar 体系：`AyanamsaSystem` 追加 `Yukteshwar`，
  `src/ayanamsa.cpp` 以 1894 年春分（JD 2412908.124575 TT）的公开锚点
  `20°54′36″`（《The Holy Science》；部分版本记 1893 年）按既有
  IAU 2006/P03 总进动传播（不使用 Yukteshwar 的 54″/年线性岁差；`True`
  仍加 IAU 2000B 黄经章动），名称返回 `Yukteshwar`；应用
  `--ayanamsa-system` 接受 `yukteshwar`（及 `Yukteshwar`），默认仍
  Fagan/Bradley；新增领域锚点/名称/与 Lahiri 差恒定及小于 Lahiri、Raman
  测试、应用 Yukteshwar+Mean 视图测试与真实 LAP（`恒星黄道 · Yukteshwar ·
  平 · 黄经偏移 22.749° · 12 锚点`，首条 `太阳 本命 238.922° 恒星
  216.173°`，启动 8.76 秒）；不改既有 Fagan/Bradley、Lahiri、Krishnamurti、
  Raman 值、视图/LAP 格式、页面或盘种；见
  [ADR-0473](docs/adr/0473-western-ayanamsa-yukteshwar.md)；
- 已实现西洋主限固定恒星至映点与对映点：在 `western_stars.hpp`（实现属于
  `qizheng_ephemeris`）新增 `PrimaryDirectionStarAntiscion`、
  `PrimaryDirectionStarAntiscionSet` 与
  `primary_directions_from_fixed_stars_to_antiscia(provider, chart,
  options, star_options)`；六十 BSC5 子集恒星取 `fixed_star_position`
  （`InMundo` 直接使用位置真赤道 RA/δ，`InZodiaco` 只用真黄经、黄纬视为 0
  并按本命真黄赤交角换算），方向点取 `antiscion_positions(chart)` 中十曜的
  映点与对映点黄经（黄纬均视为 0），按 Placidus 比例半日弧求正逆弧、年数
  与符号 TDB，按恒星→来源星→映点/对映点排列，最多 60 × 10 × 2 = 1200 条；
  需要 `antiscion_positions` 前提；不可升落/半天弧退化的恒星跳过；只读
  本命 TDB、GAST、交角、地点、十曜映点与恒星位置，不读速度或
  `Chart::aspects`，不调用其他主限 API，不修改 `Chart`、既有主限 API、
  盘种或界面；错误带 `primary directions from fixed stars to antiscia`
  上下文；真实 DE440s 测试；见
  [ADR-0474](docs/adr/0474-western-primary-direction-fixed-stars-to-antiscia.md)；
- 已实现应用固定恒星至映点与对映点主限语义视图及只读 LAP 状态：新增
  `WesternFixedStarAntiscionDirectionsViewModel`（`summary`/`entries`/
  `entries_text`）与
  `make_western_fixed_star_antiscion_directions_view_model(provider,
  chart, options = {}, star_options = {})`，调用
  `primary_directions_from_fixed_stars_to_antiscia` 生成每条
  `Achernar→太阳 映点 直接 27.483° 27.483 年 逆向 27.483° 27.483 年`
  （来源星为中文曜名，类别为映点/对映点）、摘要 `60 颗固定恒星 · 20 映点 ·
  N 条主限方向` 与 `entries_text`；`WesternViewModel` 追加可选
  `fixed_star_antiscion_directions`，主程序本命视图初始与每次重建后构建
  （失败打印 `固定恒星映点主限视图失败` 并留空）；LAP 新增只读
  `state.fixed_star_antiscion_directions` 与
  `state.fixed_star_antiscion_directions_list`；不改既有固定恒星/主限视图与
  状态、页面或盘种；app 测试（桩 provider 独立拼装一致、零速率报错）与
  真实 LAP（1200 条 67273 字符，首条 `Achernar→太阳 映点 直接 27.483°
  27.483 年 逆向 27.483° 27.483 年`，启动 7.94 秒）验证；见
  [ADR-0475](docs/adr/0475-app-fixed-star-antiscion-directions-view-lap-state.md)；
- 已实现西洋主限固定恒星至十二宫头映点与对映点：在 `western_stars.hpp`
  （实现属于 `qizheng_ephemeris`）新增
  `PrimaryDirectionStarHouseCuspAntiscion`、
  `PrimaryDirectionStarHouseCuspAntiscionSet` 与
  `primary_directions_from_fixed_stars_to_house_cusp_antiscia(provider,
  chart, options, star_options)`；六十 BSC5 子集恒星取
  `fixed_star_position`（`InMundo` 直接使用位置真赤道 RA/δ，`InZodiaco`
  只用真黄经、黄纬视为 0 并按本命真黄赤交角换算），方向点取
  `house_cusp_antiscia(chart)` 十二宫头的映点与对映点黄经（黄纬均视为 0），
  按 Placidus 比例半日弧求正逆弧、年数与符号 TDB，按恒星→宫头→映点/
  对映点排列，最多 60 × 12 × 2 = 1440 条；需要 `house_cusp_antiscia` 前提；
  不可升落/半天弧退化的恒星跳过；只读本命 TDB、GAST、交角、地点、宫头
  映点与恒星位置，不读速度或 `Chart::aspects`，不调用其他主限 API，不修改
  `Chart`、既有主限 API、盘种或界面；错误带
  `primary directions from fixed stars to house cusp antiscia` 上下文；真实
  DE440s 测试；见
  [ADR-0476](docs/adr/0476-western-primary-direction-fixed-stars-to-house-cusp-antiscia.md)；
- 已实现应用固定恒星至十二宫头映点与对映点主限语义视图及只读 LAP 状态：
  新增 `WesternFixedStarHouseCuspAntiscionDirectionsViewModel`（`summary`/
  `entries`/`entries_text`）与
  `make_western_fixed_star_house_cusp_antiscion_directions_view_model(provider,
  chart, options = {}, star_options = {})`，调用
  `primary_directions_from_fixed_stars_to_house_cusp_antiscia` 生成每条
  `Achernar→第1宫 映点 直接 5.069° 5.069 年 逆向 5.069° 5.069 年`、摘要
  `60 颗固定恒星 · 24 宫头映点 · N 条主限方向` 与 `entries_text`；
  `WesternViewModel` 追加可选
  `fixed_star_house_cusp_antiscion_directions`，主程序本命视图初始与每次
  重建后构建（失败打印 `固定恒星宫头映点主限视图失败` 并留空）；LAP 新增只读
  `state.fixed_star_house_cusp_antiscion_directions` 与
  `state.fixed_star_house_cusp_antiscion_directions_list`；不改既有固定恒星/
  主限视图与状态、页面或盘种；app 测试（桩 provider 独立拼装一致、零速率
  报错）与真实 LAP（1440 条 82189 字符，首条 `Achernar→第1宫 映点 直接
  5.069° 5.069 年 逆向 5.069° 5.069 年`，启动 7.85 秒）验证；见
  [ADR-0477](docs/adr/0477-app-fixed-star-house-cusp-antiscion-directions-view-lap-state.md)；
- 已实现西洋主限固定恒星至六月球虚点：在 `western_stars.hpp`（实现属于
  `qizheng_ephemeris`）新增 `PrimaryDirectionStarLunarPoint`、
  `PrimaryDirectionStarLunarPointSet` 与
  `primary_directions_from_fixed_stars_to_lunar_points(provider, chart,
  node_model, options, star_options)`；六十 BSC5 子集恒星取
  `fixed_star_position`（`InMundo` 直接使用位置真赤道 RA/δ，`InZodiaco`
  只用真黄经、黄纬视为 0 并按本命真黄赤交角换算），方向点取
  `lunar_point_positions(provider, chart.request.jd_tdb, chart.houses,
  node_model)` 六点黄经（黄纬均视为 0，`node_model` 显式选择真/平交点），
  按 Placidus 比例半日弧求正逆弧、年数与符号 TDB，按恒星→虚点排列，最多
  60 × 6 = 360 条；需要 `lunar_point_positions` 前提；不可升落/半天弧
  退化的恒星跳过；只读本命 TDB、GAST、交角、地点、六虚点与恒星位置，不读
  十曜黄纬或速度（虚点前提除外），不读 `Chart::aspects`，不调用其他主限
  API，不修改 `Chart`、既有主限 API、盘种或界面；错误带
  `primary directions from fixed stars to lunar points` 上下文；真实 DE440s
  测试；见
  [ADR-0478](docs/adr/0478-western-primary-direction-fixed-stars-to-lunar-points.md)；
- 已实现应用固定恒星至六月球虚点主限语义视图及只读 LAP 状态：新增
  `WesternFixedStarLunarPointDirectionsViewModel`（`summary`/`entries`/
  `entries_text`）与
  `make_western_fixed_star_lunar_point_directions_view_model(provider,
  chart, node_model, options = {}, star_options = {})`，调用
  `primary_directions_from_fixed_stars_to_lunar_points` 生成每条
  `Achernar→北交点 直接 38.242° 38.242 年 逆向 38.242° 38.242 年`、摘要
  `60 颗固定恒星 · 6 月球虚点 · N 条主限方向` 与 `entries_text`；
  `WesternViewModel` 追加可选 `fixed_star_lunar_point_directions`，主程序
  本命视图初始与每次重建后以 `NodeModel::TrueNode` 构建（失败打印
  `固定恒星月球虚点主限视图失败` 并留空）；LAP 新增只读
  `state.fixed_star_lunar_point_directions` 与
  `state.fixed_star_lunar_point_directions_list`；不改既有固定恒星/主限视图
  与状态、页面或盘种；app 测试（桩 provider 独立拼装一致、零速率报错）与
  真实 LAP（360 条 19391 字符，首条 `Achernar→北交点 直接 38.242° 38.242
  年 逆向 38.242° 38.242 年`，启动 7.99 秒）验证；见
  [ADR-0479](docs/adr/0479-app-fixed-star-lunar-point-directions-view-lap-state.md)；
- 已实现应用主限方向汇总加入固定恒星方向族：
  `make_western_primary_directions_view_model` 在原有 15 个十曜方向族后
  追加 9 个固定恒星方向族行（`恒星至角度`、`恒星之间`、`恒星至宫头`、
  `恒星至七点`、`恒星至辅助点`、`恒星至中点`、`恒星至映点`、`恒星至宫头
  映点`、`恒星至虚点`），`rows` 由 15 行变为 24 行，
  `state.primary_directions` 自动包含新行；既有 15 族顺序/文本、四角方向
  文本、选项回显与 LAP 键不变，不改页面、盘种或视觉；app 测试（24 行标签
  与 9 族条数）与真实 LAP（`state.primary_directions` 817 字符、24 族，
  启动 7.95 秒）验证；见
  [ADR-0480](docs/adr/0480-app-primary-directions-summary-fixed-star-families.md)；
- 已实现西洋恒星黄道 Usha/Shashi 体系：`AyanamsaSystem` 追加
  `UshaShashi`，`src/ayanamsa.cpp` 以 J1900.0（JD 2415020.0 TT）的公开
  锚点 `18°39′39″.46`（Usha & Shashi《Hindu Astrological Calculations》1978，
  经 Swiss Ephemeris 公开文档转述）按既有 IAU 2006/P03 总进动传播（`True`
  仍加 IAU 2000B 黄经章动），名称返回 `Usha/Shashi`；应用
  `--ayanamsa-system` 接受 `usha-shashi`（及 `ushashashi`、
  `Usha/Shashi`），默认仍 Fagan/Bradley；新增领域锚点/名称/与 Lahiri 差
  恒定及小于 Lahiri、Yukteshwar 测试、应用 UshaShashi+Mean 视图测试与真实
  LAP（`恒星黄道 · Usha/Shashi · 平 · 黄经偏移 20.419° · 12 锚点`，首条
  `太阳 本命 238.922° 恒星 218.503°`，启动 8.51 秒）；不改既有
  Fagan/Bradley、Lahiri、Krishnamurti、Raman、Yukteshwar 值、视图/LAP
  格式、页面或盘种；见
  [ADR-0481](docs/adr/0481-western-ayanamsa-usha-shashi.md)；
- 已实现西洋角度参与黄经相位：在 `western.hpp`/`src/western.cpp` 新增
  `ChartPointAspect`、`ChartPointAspectSet` 与
  `chart_point_aspects(chart, orbs = {})`；对十曜（`kBodyOrder`）、上升与
  中天 12 个 `ChartPoint` 每对 `first < second` 以 `AspectOrbs`（默认五主
  相位，次相位字段显式启用、容许度可逐项覆盖）按 `match_aspect` 取最佳
  相位，按 `first`/`second` 排序，`ChartPointAspectSet` 回显
  `aspect_orbs`；需要十曜、上升/中天黄经有限与容许度合法；不读
  `Chart::aspects`、星体黄纬或速度、不调用星历、不修改 `Chart`；不含
  十二宫头其余宫头、恒星、月球虚点、中点、赫尔墨斯点、入相/出相、页面
  或 LAP；桩盘与真实 DE440s 测试；见
  [ADR-0482](docs/adr/0482-western-chart-point-aspects.md)；
- 已实现应用角度参与黄经相位语义视图及只读 LAP 状态：新增
  `WesternChartPointAspectViewModel`（`summary`/`aspects`/`aspects_text`）与
  `make_western_chart_point_aspect_view_model(chart, orbs = {})`，调用
  `chart_point_aspects` 生成每条 `太阳 刑相 上升 分离 123.456° 容许
  45.678°`、摘要 `十曜、上升与中天 · N 条黄经相位` 与 `aspects_text`；
  `WesternViewModel` 追加可选 `chart_point_aspects`，主程序本命视图初始与
  每次重建后构建（失败打印 `角度参与相位视图失败` 并留空）；LAP 新增只读
  `state.chart_point_aspects` 与 `state.chart_point_aspects_list`；不改既有
  相位/格局视图与状态、页面或盘种；app 测试（独立拼装一致、半六合一致、
  负容许度报错）与真实 LAP（34 条、1120 字符，首条 `太阳 合相 月亮 分离
  7.779° 容许 7.779°`，启动 8.49 秒）验证；见
  [ADR-0483](docs/adr/0483-app-chart-point-aspects-view-lap-state.md)；
- 已实现西洋宫头参与黄经相位：在 `western.hpp`/`src/western.cpp` 新增
  `HouseCuspAspect`、`HouseCuspAspectSet` 与
  `house_cusp_aspects(chart, orbs = {})`；十曜（`kBodyOrder`）与十二宫头
  （`chart.houses.cusp_longitudes_deg`）共 22 个
  `AspectPatternHouseMember` 锚点，每对 `first < second` 以 `AspectOrbs`
  （默认五主相位，次相位字段显式启用、容许度可逐项覆盖）按
  `match_aspect` 取最佳相位，按枚举序排序，`HouseCuspAspectSet` 回显
  `aspect_orbs`；不额外加入 `Chart::angles` 的上升/中天；需要十曜与十二
  宫头黄经有限与容许度合法，不读 `Chart::aspects`、星体黄纬或速度、不调用
  星历、不改 `Chart`；不含 `Chart::angles`、恒星、月球虚点、中点、七赫尔
  墨斯点、入相/出相、页面或 LAP；桩盘与真实 DE440s 测试；见
  [ADR-0484](docs/adr/0484-western-house-cusp-aspects.md)；
- 已实现应用宫头参与黄经相位语义视图及只读 LAP 状态：新增
  `WesternHouseCuspAspectViewModel`（`summary`/`aspects`/`aspects_text`）与
  `make_western_house_cusp_aspect_view_model(chart, orbs = {})`，调用
  `house_cusp_aspects` 生成每条 `太阳 合相 第1宫头 分离 123.456° 容许
  45.678°`、摘要 `十曜与十二宫头 · N 条黄经相位` 与 `aspects_text`；
  `WesternViewModel` 追加可选 `house_cusp_aspects`，主程序本命视图初始与
  每次重建后构建（失败打印 `宫头参与相位视图失败` 并留空）；LAP 新增只读
  `state.house_cusp_aspects` 与 `state.house_cusp_aspects_list`；不改既有
  相位/格局视图与状态、页面或盘种；app 测试（独立拼装一致、半六合一致、
  负容许度报错）与真实 LAP（119 条、4198 字符，首条 `太阳 合相 月亮 分离
  7.779° 容许 7.779°`，启动 8.49 秒）验证；见
  [ADR-0485](docs/adr/0485-app-house-cusp-aspects-view-lap-state.md)；
- 已实现西洋恒星黄道 De Luce 体系：`AyanamsaSystem` 追加 `DeLuce`，
  `src/ayanamsa.cpp` 以 1 Jan 1 BCE（儒略历，天文年 0；JD 1721057.5 TT）的
  零 ayanamsa 锚点（0°；Robert DeLuce《Constellational Astrology》1963
  p.5，Swiss Ephemeris 公开文档说明其 2.09 版按该历元零值 + 标准岁差
  校正）按既有 IAU 2006/P03 总进动传播（`True` 仍加 IAU 2000B 黄经
  章动），名称返回 `De Luce`；应用 `--ayanamsa-system` 接受 `de-luce`
  （及 `deluce`、`De Luce`、`DeLuce`），默认仍 Fagan/Bradley；新增领域
  锚点/名称/与 Lahiri 差恒定及大于 Lahiri 测试、应用 DeLuce+Mean 视图
  测试与真实 LAP（`恒星黄道 · De Luce · 平 · 黄经偏移 28.177° · 12 锚点`，
  首条 `太阳 本命 238.922° 恒星 210.745°`，启动 8.34 秒）；不改既有体系
  值、视图/LAP 格式、页面或盘种；见
  [ADR-0486](docs/adr/0486-western-ayanamsa-deluce.md)；
- 已实现西洋流年角度相位范围搜索：新增 `TransitAngleAspectEvent` 与
  `find_transit_angle_aspects(provider, natal, transit_body, start_jd_tdb,
  end_jd_tdb, options = {})`；目标为本命 `Chart::angles` 的上升与中天
  固定黄经（仅 `ChartPoint::Ascendant`/`Midheaven`，需有限），复用
  `TransitSearchOptions`（`step_days` 默认 0.5、须为正且不超过 1.0 天，
  `max_events` 默认 1024，`aspect_orbs` 默认五主相位、次相位字段显式
  启用，不按容许度截断），事件按 `jd_tdb`→`angle`→`kind` 排序并去重，
  支持逆行多次过境；不读取本命十曜/宫头/`Chart::aspects`，流年体仅
  `kBodyOrder` 十曜；错误带 `transit angle search` 上下文；不含流年对
  十二宫头其余宫头、流年自身角度/宫位、流年星体之间相位、应用视图或
  LAP；桩与真实 DE440s 测试；见
  [ADR-0487](docs/adr/0487-western-transit-angle-aspect-search.md)；
- 已实现应用流年角度相位语义视图及只读 LAP 状态：新增
  `WesternTransitAngleAspectViewModel`（`summary`/`aspects`/`aspects_text`）
  与 `make_western_transit_angle_aspect_view_model(provider, natal,
  transit_body, start_jd_tdb, end_jd_tdb, options = {})`；以默认
  `TransitSearchOptions` 调用 `find_transit_angle_aspects`，每条行
  `<UT1 民用时间> UT1 太阳 相位中文名 上升/中天 分离 …° 容许 …°`，摘要
  `流年 太阳 · 上升与中天 · N 条黄经相位`，`aspects_text` 以 ` · ` 连接；
  `WesternViewModel` 追加可选 `transit_angle_aspects`，主程序在本命视图
  初始与每次重建后以流年太阳、本命起 365.2422 天调用（失败打印
  `流年角度相位视图失败` 并留空）；LAP 新增只读
  `state.transit_angle_aspects`/`state.transit_angle_aspects_list`；不改
  页面、盘种、布局、绘制或交互式流年搜索面板；app 测试（独立拼装一致、
  半六合、错误路径）与真实 LAP（16 条、897 字符，首条 `2025-11-24
  08:51:58 UT1 太阳 冲相 中天 分离 180.000° 容许 0.000°`，启动 8.61 秒）
  验证；见
  [ADR-0488](docs/adr/0488-app-transit-angle-aspects-view-lap-state.md)；
- 已实现西洋恒星黄道 Hipparchos 体系：`AyanamsaSystem` 追加 `Hipparchos`，
  `src/ayanamsa.cpp` 以 JD 1674484.0 TT 的公开锚点 −9°20′（−9.33333°；
  Swiss Ephemeris 公开 ayanamsa 表的 `Hipparchos` 行）按既有 IAU 2006/P03
  总进动传播（`True` 仍加 IAU 2000B 黄经章动），结果归一化到 `[0, 360)`
  （锚点 Mean 为 `350°40′00″`），名称返回 `Hipparchos`；应用
  `--ayanamsa-system` 接受 `hipparchos`（及 `hipparchus`、`Hipparchos`、
  `Hipparchus`），默认仍 Fagan/Bradley；新增领域锚点/名称/J2000 范围与
  与 Lahiri 差恒定测试、应用 Hipparchos+Mean 视图测试与真实 LAP
  （`恒星黄道 · Hipparchos · 平 · 黄经偏移 20.609° · 12 锚点`，首条
  `太阳 本命 238.922° 恒星 218.313°`，启动 8.47 秒）；不改既有体系值、
  视图/LAP 格式、页面或盘种；见
  [ADR-0489](docs/adr/0489-western-ayanamsa-hipparchos.md)；
- 已实现西洋流年宫头相位范围搜索：新增 `TransitHouseCuspAspectEvent` 与
  `find_transit_house_cusp_aspects(provider, natal, transit_body,
  start_jd_tdb, end_jd_tdb, options = {})`；目标为本命十二宫头
  （`Chart::houses.cusp_longitudes_deg[0..11]`，`house` 为 1..12），复用
  `TransitSearchOptions`（`step_days` 默认 0.5、须为正且不超过 1.0 天，
  `max_events` 默认 1024，`aspect_orbs` 默认五主相位、次相位字段显式
  启用，不按容许度截断）与同一目标生成/根搜索；事件按
  `jd_tdb`→`house`→`kind` 排序并去重，支持逆行多次过境；不读取
  `Chart::angles`、本命十曜或 `Chart::aspects`，流年体仅 `kBodyOrder`
  十曜；错误带 `transit house cusp search` 上下文；不含流年星体间相位、
  应用视图或 LAP；桩与真实 DE440s 测试；见
  [ADR-0490](docs/adr/0490-western-transit-house-cusp-aspect-search.md)；
- 已实现应用流年宫头相位语义视图及只读 LAP 状态：新增
  `WesternTransitHouseCuspAspectViewModel`（`summary`/`aspects`/`aspects_text`）
  与 `make_western_transit_house_cusp_aspect_view_model(provider, natal,
  transit_body, start_jd_tdb, end_jd_tdb, options = {})`；以默认
  `TransitSearchOptions` 调用 `find_transit_house_cusp_aspects`，每条行
  `<UT1 民用时间> UT1 太阳 相位中文名 第N宫头 分离 …° 容许 …°`，摘要
  `流年 太阳 · 十二宫头 · N 条黄经相位`，`aspects_text` 以 ` · ` 连接；
  `WesternViewModel` 追加可选 `transit_house_cusp_aspects`，主程序在本命
  视图初始与每次重建后以流年太阳、本命起 365.2422 天调用（失败打印
  `流年宫头相位视图失败` 并留空）；LAP 新增只读
  `state.transit_house_cusp_aspects`/`state.transit_house_cusp_aspects_list`；
  不改页面、盘种、布局、绘制或交互式流年搜索面板；app 测试（独立拼装
  一致、半六合、错误路径）与真实 LAP（96 条、5613 字符，首条 `2025-11-22
  08:04:00 UT1 太阳 六合 第2宫头 分离 60.000° 容许 0.000°`，启动 8.52 秒）
  验证；见
  [ADR-0491](docs/adr/0491-app-transit-house-cusp-aspects-view-lap-state.md)；
- 已实现西洋流年星体之间相位范围搜索：新增 `TransitPairAspectEvent` 与
  `find_transit_pair_aspects(provider, first_body, second_body,
  start_jd_tdb, end_jd_tdb, options = {})`；对 `first_body - second_body`
  的相对黄经按已启用相位生成目标（0°/180° 各一个、其余各两个带符号），
  复用 `TransitSearchOptions`（`step_days` 默认 0.5、须为正且不超过 1.0 天，
  `max_events` 默认 1024，`aspect_orbs` 默认五主相位、次相位字段显式
  启用，不按容许度截断）与根搜索；两颗星都仅 `kBodyOrder` 十曜且须不同；
  事件按 `jd_tdb`→`kind` 排序、同 `kind` 在 `1e-5` 天内去重，支持逆行
  回摆多次过境；错误带 `transit pair search` 上下文；不读取本命盘/
  `Chart`/角度/宫头，不含对本命星体/角点/宫头相位、应用视图或 LAP；
  桩与真实 DE440s 测试；见
  [ADR-0492](docs/adr/0492-western-transit-pair-aspect-search.md)；
- 已实现应用流年星体之间相位语义视图及只读 LAP 状态：新增
  `WesternTransitPairAspectViewModel`（`summary`/`aspects`/`aspects_text`）
  与 `make_western_transit_pair_aspect_view_model(provider, first_body,
  second_body, start_jd_tdb, end_jd_tdb, options = {})`；以默认
  `TransitSearchOptions` 调用 `find_transit_pair_aspects`，每条行
  `<UT1 民用时间> UT1 太阳 相位中文名 月亮 分离 …° 容许 …°`，摘要
  `流年 太阳—月亮 · N 条黄经相位`，`aspects_text` 以 ` · ` 连接；
  `WesternViewModel` 追加可选 `transit_pair_aspects`，主程序在本命视图
  初始与每次重建后以流年太阳—月亮、本命起 365.2422 天调用（失败打印
  `流年星体间相位视图失败` 并留空）；LAP 新增只读
  `state.transit_pair_aspects`/`state.transit_pair_aspects_list`；不改
  页面、盘种、布局、绘制或交互式流年搜索面板；app 测试（独立拼装一致、
  半六合、错误路径）与真实 LAP（99 条、5566 字符，首条 `2025-11-25
  17:27:32 UT1 太阳 六合 月亮 分离 60.000° 容许 0.000°`，启动 8.57 秒）
  验证；见
  [ADR-0493](docs/adr/0493-app-transit-pair-aspects-view-lap-state.md)；
- 已实现西洋恒星黄道 Sassanian 体系：`AyanamsaSystem` 追加 `Sassanian`，
  `src/ayanamsa.cpp` 以 JD 1927135.8747793 TT（约公元 564 年 3 月 18 日）的
  零 ayanamsa 锚点（0°；Swiss Ephemeris 公开 ayanamsa 表的 `Sassanian` 行）
  按既有 IAU 2006/P03 总进动传播（`True` 仍加 IAU 2000B 黄经章动），名称
  返回 `Sassanian`；应用 `--ayanamsa-system` 接受 `sassanian`（及
  `Sassanian`），默认仍 Fagan/Bradley；新增领域锚点/名称/J2000 范围与
  与 Lahiri 差恒定测试、应用 Sassanian+Mean 视图测试与真实 LAP
  （`恒星黄道 · Sassanian · 平 · 黄经偏移 20.355° · 12 锚点`，首条
  `太阳 本命 238.922° 恒星 218.567°`，启动 9.04 秒）；不改既有体系值、
  视图/LAP 格式、页面或盘种；见
  [ADR-0494](docs/adr/0494-western-ayanamsa-sassanian.md)；
- 已实现西洋月球虚点参与黄经相位：`include/qizheng/western.hpp` 新增
  `LunarPointAspect`、`LunarPointAspectSet` 与
  `lunar_point_aspects(provider, chart, node_model, orbs = {})`；锚点为
  十曜（`kBodyOrder`）与六月球虚点（`lunar_point_positions` 顺序：北/南
  交点、平/真莉莉丝、平/真近地点）共 16 个 `AspectPatternMember`，每对
  `first < second` 以 `AspectOrbs`（默认五主相位，次相位显式启用、可逐项
  覆盖）按 `match_aspect` 取最佳相位；`LunarPointAspectSet` 回显
  `aspect_orbs` 与 `node_model`；不额外加入上升/中天、十二宫头、恒星、
  中点或七赫尔墨斯点；需要十曜与六虚点黄经有限、容许度合法、node model
  合法与 `lunar_point_positions` 前提，不读 `Chart::aspects`/速度，不调用
  `build_chart`、不改 `Chart`；不含入相/出相、应用视图或 LAP；桩（31 条、
  半六合 37 条含 6 条）与真实 DE440s 测试；见
  [ADR-0495](docs/adr/0495-western-lunar-point-aspects.md)；
- 已实现应用月球虚点相位语义视图及只读 LAP 状态：新增
  `WesternLunarPointAspectViewModel`（`summary`/`aspects`/`aspects_text`）
  与 `make_western_lunar_point_aspect_view_model(provider, chart,
  node_model, orbs = {})`；以默认 `AspectOrbs` 与 `NodeModel::TrueNode`
  调用 `lunar_point_aspects`，每条行 `<第一锚点> <相位中文名> <第二锚点>
  分离 …° 容许 …°`，摘要 `十曜与六月球虚点 · 真交点 · N 条黄经相位`，
  `aspects_text` 以 ` · ` 连接；`WesternViewModel` 追加可选
  `lunar_point_aspects`，主程序在本命视图初始与每次重建后以
  `NodeModel::TrueNode` 与默认容许度调用（失败打印 `月球虚点相位视图失败`
  并留空）；LAP 新增只读 `state.lunar_point_aspects`/
  `state.lunar_point_aspects_list`；不改页面、盘种、布局、绘制或交互式
  流年搜索面板；app 测试（独立拼装、半六合 8°、错误路径）与真实 LAP
  （65 条、2199 字符，首条 `太阳 合相 月亮 分离 7.779° 容许 7.779°`，启动
  8.55 秒）验证；见
  [ADR-0496](docs/adr/0496-app-lunar-point-aspects-view-lap-state.md)；
- 已实现西洋七赫尔墨斯点参与黄经相位：`include/qizheng/western.hpp` 新增
  `HermeticLotAspect`、`HermeticLotAspectSet` 与
  `hermetic_lot_aspects(chart, orbs = {})`；锚点为十曜（`kBodyOrder`）与
  `hermetic_lots` 七点（福、精神、爱欲、必然、勇气、胜利、复仇）共 17 个
  `AspectPatternLotMember`，每对 `first < second` 以 `AspectOrbs`（默认五
  主相位，次相位显式启用、可逐项覆盖）按 `match_aspect` 取最佳相位；
  `HermeticLotAspectSet` 回显 `aspect_orbs` 与 `day_chart`；不额外加入
  上升/中天、十二宫头、月球虚点、恒星或中点；需要容许度合法并满足
  `hermetic_lots` 前提，不读 `Chart::aspects`/速度，不调用星历、不改
  `Chart`；不含入相/出相、应用视图或 LAP；桩与真实 DE440s 测试；见
  [ADR-0497](docs/adr/0497-western-hermetic-lot-aspects.md)；
- 已实现应用七赫尔墨斯点相位语义视图及只读 LAP 状态：新增
  `WesternHermeticLotAspectViewModel`（`summary`/`aspects`/`aspects_text`）
  与 `make_western_hermetic_lot_aspect_view_model(chart, orbs = {})`；以
  默认 `AspectOrbs` 调用 `hermetic_lot_aspects`，每条行 `<第一锚点>
  <相位中文名> <第二锚点> 分离 …° 容许 …°`，摘要 `十曜与七赫尔墨斯点 ·
  昼/夜盘 · N 条黄经相位`，`aspects_text` 以 ` · ` 连接；
  `WesternViewModel` 追加可选 `hermetic_lot_aspects`，主程序在本命视图
  初始与每次重建后以默认容许度调用（失败打印 `赫尔墨斯点相位视图失败`
  并留空）；LAP 新增只读 `state.hermetic_lot_aspects`/
  `state.hermetic_lot_aspects_list`；不改页面、盘种、布局、绘制或交互式
  流年搜索面板；app 测试（独立拼装、半六合 8°、错误路径）与真实 LAP
  （55 条、1830 字符，首条 `太阳 合相 月亮 分离 7.779° 容许 7.779°`，启动
  8.88 秒）验证；见
  [ADR-0498](docs/adr/0498-app-hermetic-lot-aspects-view-lap-state.md)；
- 已实现西洋四辅助点参与黄经相位：`include/qizheng/western.hpp` 新增
  `AuxiliaryPointAspect`、`AuxiliaryPointAspectSet` 与
  `auxiliary_point_aspects(chart, orbs = {})`；锚点为十曜（`kBodyOrder`）与
  `auxiliary_points(chart)` 四点（宿命点、反宿命点、东升点、西降点）共 14
  个 `AspectPatternAuxiliaryPointMember`，每对 `first < second` 以
  `AspectOrbs`（默认五主相位，次相位显式启用、可逐项覆盖）按
  `match_aspect` 取最佳相位；`AuxiliaryPointAspectSet` 回显
  `aspect_orbs`、`local_sidereal_deg`、`true_obliquity_deg`、
  `latitude_deg`；不额外加入上升/中天、十二宫头、月球虚点、七赫尔墨斯点、
  恒星或中点；需要容许度合法并满足 `auxiliary_points` 前提，不读
  `Chart::aspects`/速度，不调用星历、不改 `Chart`；不含入相/出相、应用
  视图或 LAP；桩与真实 DE440s 测试；见
  [ADR-0499](docs/adr/0499-western-auxiliary-point-aspects.md)；
- 已实现应用四辅助点相位语义视图及只读 LAP 状态：新增
  `WesternAuxiliaryPointAspectViewModel`（`summary`/`aspects`/
  `aspects_text`）与 `make_western_auxiliary_point_aspect_view_model(chart,
  orbs = {})`；以默认 `AspectOrbs` 调用 `auxiliary_point_aspects`，每条行
  `<第一锚点> <相位中文名> <第二锚点> 分离 …° 容许 …°`，摘要
  `十曜与四辅助点 · N 条黄经相位`，`aspects_text` 以 ` · ` 连接；
  `WesternViewModel` 追加可选 `auxiliary_point_aspects`，主程序在本命视图
  初始与每次重建后以默认容许度调用（失败打印 `辅助点相位视图失败` 并
  留空）；LAP 新增只读 `state.auxiliary_point_aspects`/
  `state.auxiliary_point_aspects_list`；不改页面、盘种、布局、绘制或
  交互式流年搜索面板；app 测试（独立拼装、半六合 8°、错误路径）与真实
  LAP（47 条、1578 字符，首条 `太阳 合相 月亮 分离 7.779° 容许 7.779°`，
  启动 8.96 秒）验证；见
  [ADR-0500](docs/adr/0500-app-auxiliary-point-aspects-view-lap-state.md)；
- 已实现西洋恒星黄道 Babylonian/Britton 体系：`AyanamsaSystem` 追加
  `BabylonianBritton`，`src/ayanamsa.cpp` 以 JD 1721057.5 TT（1 Jan 1 BCE
  儒略历，天文年 0）的公开锚点 −3.2°（John P. Britton 2010 论文；Swiss
  Ephemeris 公开 ayanamsa 表的 `Babylonian/Britton` 行）按既有 IAU 2006/P03
  总进动传播（`True` 仍加 IAU 2000B 黄经章动），负值经归一化后锚点 Mean 为
  `356°48′`，名称返回 `Babylonian/Britton`；应用 `--ayanamsa-system` 接受
  `babylonian-britton`（及 `babylonian_britton`、`britton`、
  `Babylonian/Britton`、`BabylonianBritton`），默认仍 Fagan/Bradley；新增
  领域锚点/名称/J2000 范围与 Lahiri 差恒定测试、应用 BabylonianBritton+Mean
  视图测试与真实 LAP（`恒星黄道 · Babylonian/Britton · 平 · 黄经偏移
  24.977° · 12 锚点`，首条 `太阳 本命 238.922° 恒星 213.945°`，启动 7.16
  秒）；不改既有体系值、视图/LAP 格式、页面或盘种；见
  [ADR-0501](docs/adr/0501-western-ayanamsa-babylonian-britton.md)；
- 已实现西洋恒星黄道 Vettius Valens 体系：`AyanamsaSystem` 追加
  `VettiusValens`，`src/ayanamsa.cpp` 以 1 Jan 150 CE（儒略历；JD 1775845.5
  TT）的公开锚点 −2.9422°（Swiss Ephemeris 公开 ayanamsa 表的 `Vettius
  Valens` 行，注明由 Holden 1995 p.12 的 Valens 历元导出，取月交点口径）按
  既有 IAU 2006/P03 总进动传播（`True` 仍加 IAU 2000B 黄经章动），负值经
  归一化后锚点 Mean 为 `357°03′28″`，名称返回 `Vettius Valens`；应用
  `--ayanamsa-system` 接受 `vettius-valens`（及 `vettius_valens`、`valens`、
  `Vettius Valens`、`VettiusValens`），默认仍 Fagan/Bradley；新增领域锚点/
  名称/J2000 范围与 Lahiri 差恒定测试、应用 VettiusValens+Mean 视图测试与
  真实 LAP（`恒星黄道 · Vettius Valens · 平 · 黄经偏移 23.157° · 12 锚点`，
  首条 `太阳 本命 238.922° 恒星 215.765°`，启动 8.39 秒）；不改既有体系值、
  视图/LAP 格式、页面或盘种；见
  [ADR-0502](docs/adr/0502-western-ayanamsa-vettius-valens.md)；
- 已实现西洋恒星黄道 499 CE 印度六体系：`AyanamsaSystem` 追加
  `Suryasiddhanta`、`SuryasiddhantaMeanSun`、`Aryabhata`、
  `AryabhataMeanSun`、`SSRevati`、`SSCitra`；`src/ayanamsa.cpp` 以
  21 Mar 499 CE 的公开锚点（`Suryasiddhanta`/`SS Revati`/`SS Citra` 用
  JD 1903396.8128654 TT，`Aryabhata` 用 JD 1903396.7895321 TT；锚点分别
  为 0°、0°、−0.79167046°、2.11070444° 及两个 mean Sun 变体的
  −0.21463395°、−0.23763238°；Swiss Ephemeris 公开 ayanamsa 表同名行）
  按既有 IAU 2006/P03 总进动传播（`True` 仍加 IAU 2000B 黄经章动），
  负值经归一化（Mean 锚点分别为 359°47′12″、359°45′44″、359°12′30″），
  名称返回 `Suryasiddhanta`、`Suryasiddhanta, mean Sun`、`Aryabhata`、
  `Aryabhata, mean Sun`、`SS Revati`、`SS Citra`；应用
  `--ayanamsa-system` 接受 `suryasiddhanta`、`suryasiddhanta-mean-sun`、
  `aryabhata`、`aryabhata-mean-sun`、`ss-revati`、`ss-citra`（及下划线与
  简写别名），默认仍 Fagan/Bradley；领域表驱动测试（锚点 Mean、名称、
  J2000 范围、对 Lahiri 差恒定）、应用六体系 +Mean 视图测试与真实 LAP
  （六摘要，Suryasiddhanta 21.257°、Suryasiddhanta, mean Sun 21.042°、
  Aryabhata 21.257°、Aryabhata, mean Sun 21.019°、SS Revati 20.465°、
  SS Citra 23.367°，启动 8.51–9.10 秒）；不改既有体系值、视图/LAP 格式、
  页面或盘种；见
  [ADR-0503](docs/adr/0503-western-ayanamsa-indian-499ce.md)；
- 已实现西洋恒星黄道巴比伦黄道零点六体系：`AyanamsaSystem` 追加
  `BabylonianKugler1`、`BabylonianKugler2`、`BabylonianKugler3`、
  `BabylonianHuber`、`BabylonianEtaPiscium`、`BabylonianAldebaran`；
  `src/ayanamsa.cpp` 以 Swiss Ephemeris 公开 ayanamsa 表同名行的锚点
  （Kugler 1/2/3 与 Huber 为 JD 1684532.5 TT 的 −5.66667°/−4.26667°/
  −3.41667°/−4.46667°，Aldebaran 为 −4.44138598°；Eta Piscium 为
  JD 1673941 TT 的 −5.079167°）按既有 IAU 2006/P03 总进动传播（`True` 仍
  加 IAU 2000B 黄经章动），负值归一化（Mean 锚点分别为 354°20′00″、
  355°44′00″、356°35′00″、355°32′00″、354°55′15″、355°33′31″），名称返回
  `Babylonian/Kugler 1`、`Babylonian/Kugler 2`、`Babylonian/Kugler 3`、
  `Babylonian/Huber`、`Babylonian/Eta Piscium`、`Babylonian/Aldebaran =
  15 Tau`；应用 `--ayanamsa-system` 接受 `babylonian-kugler-1`、
  `babylonian-kugler-2`、`babylonian-kugler-3`、`babylonian-huber`、
  `babylonian-eta-piscium`、`babylonian-aldebaran`（及下划线与简写别名），
  默认仍 Fagan/Bradley；领域表驱动测试（锚点 Mean、名称、J2000 范围、
  对 Lahiri 差恒定）、应用六体系 +Mean 视图测试与真实 LAP（六摘要，
  Kugler 1 23.895°、Kugler 2 25.295°、Kugler 3 26.145°、Huber 25.095°、
  Eta Piscium 24.884°、Aldebaran 25.120°，首条太阳本命 238.922°，
  启动 8.45–9.08 秒）；不改既有体系值、视图/LAP 格式、页面或盘种；见
  [ADR-0504](docs/adr/0504-western-ayanamsa-babylonian-reconstructions.md)；
- 已实现主限真太阳弧（True Solar Arc in RA）时间键与视图/只读 LAP：新增
  `include/qizheng/western_keys.hpp` 与 `src/ephemeris/western_keys.cpp`
  （属 `qizheng_ephemeris`）提供 `true_solar_arc_mapping`（参数/Chart 两
  重载）与 `true_solar_arc_pair_mapping`：顺向向星历未来求太阳赤经达
  `RA_sun+|arc|` 的时刻、逆向向过去求，星历天数幅值按 1 天 = 1 岁给出
  `years`（顺正逆负），事件 TDB 按 `year_days` 映射；连续赤经展开二分
  不受多圈回绕影响；应用新增 `WesternTrueSolarArcDirectionsViewModel`
  与只读 LAP `state.true_solar_arc_directions`/`_list`；真实 DE440s 与
  真实 LAP（90 条 4227 字符）验证；不改页面与既有静态键；见
  [ADR-0552](docs/adr/0552-western-true-solar-arc-key.md)；
- 已实现行星入座与留（station）时刻搜索与只读 LAP：新增
  `PlanetaryMotionEventKind`/`PlanetaryMotionEvent` 与
  `find_planetary_motion_events`（`planetary_hours.hpp/.cpp`，限十曜、
  窗口 ≤800 天、步长 ∈ (0,2]），连续黄经半开区间枚举 `30°` 边界二分
  求入座、0.06 天中心差分速度二分求留顺/留逆；应用新增
  `WesternPlanetaryMotionEventsViewModel` 与只读 LAP
  `state.mercury_motion_events`/`_list`（本命起 400 天窗口）；真实
  DE440s 与真实 LAP（21 条 916 字符）验证；不改页面；见
  [ADR-0553](docs/adr/0553-western-planetary-motion-events.md)；
- 已实现西洋界限分布（distributions through the bounds）：新增
  `TermDistributionOptions`/`Period`/`Set` 与 `term_distribution(chart,
  options)`（`qizheng_core`），复用 `kEgyptianTerms`/`kPtolemaicTerms` 表，
  支持埃及/托勒密界、上升/中天/显式黄经起点、顺/逆黄道方向、自定义
  `years_per_degree` 与 `max_years`，纯区间交集分段（连续无缝、无零长段）；
  应用新增 `WesternTermDistributionViewModel` 与只读 LAP
  `state.term_distribution`/`_list`（默认埃及界上升起 1°/年至 80 岁）；
  白羊精确锚点与连续不变量测试、真实 LAP 验证；不改页面；见
  [ADR-0554](docs/adr/0554-western-term-distributions.md)；
- 已实现 Meridian、Topocentric 与 Koch 十曜至十二宫头主限及视图/LAP：新增
  `primary_directions_to_house_cusps_meridian`/`_topocentric`/`_koch` 与
  各自 `Cusp`/`Set`（120 条，宫头黄经黄纬 0 统一处理；converse 在方向点
  自身极下反推）；应用新增三组宫头视图与只读 LAP
  `state.meridian_cusp_directions`/`topocentric_cusp_directions`/
`koch_cusp_directions`（及 `_list`），按 `--primary-direction-time-key`
  构建；独立公式测试与真实 LAP（北京 39.9°N 三组各 120 条）验证；不改页面；见
  [ADR-0555](docs/adr/0555-western-meridian-topocentric-koch-cusp-directions.md)；
- 已实现七政日落身宫法与月出身宫法：`SelfPalaceModel` 末尾新增 `Sunset`
  与 `Moonrise`，核心 `self_palace`/`self_point` 追加可选参数
  `horizon_hour_branch`（Sunset/Moonrise 未传时报错），`ChartOptions` 新增
  `self_horizon_hour_branch` 并由 `build_chart` 透传；星历层
  `planetary_hours.hpp/.cpp` 新增 `horizon_hour_branch`（用 `rise_set_events`
  找出生前 16 天最晚日落/月出，按事件时刻太阳真太阳时时角 `H` 求时支
  `(floor((H+15)/30)+6) mod 12`）与 `self_point_at_horizon`；self/chart/
  chart_jpl 测试通过（未接界面选择器，视觉留后）；见
  [ADR-0556](docs/adr/0556-qizheng-sunset-moonrise-self-palace.md)；
- 已实现七政十二人事宫宫主与宫主飞入宫派生 API：新增 `HouseLordInfo`、
  `house_lord_branch` 与 `house_lords`（`chart.hpp/.cpp`），复用
  `branch_ruler`/`branch_of_house`/`house_of`（与 `star_patterns` 宫主
  口径同源），返回 12 宫宫支/宫主/宫主所在宫支/飞入人事宫；`ChartViewModel`
  新增 `house_lords_summary`/`_lines`/`_text` 与只读 LAP `state.house_lords`
  及 `_list`；测试覆盖寅宫十二宫逆布与亥宫边界并做了真实 LAP 验证；不改
  视觉；见 [ADR-0557](docs/adr/0557-qizheng-house-lords.md)；
- 已实现授时历古赤道宿度表接入与查询：修改 `generate_goodstar_mansions.py`
  同步生成 `detail::kShoushiEquatorialDu`（保留原署名与数值不变），新增
  `mansion_equatorial_width_du`/`_deg` 与 `mansion_equatorial_start_du`/`_deg`
  （古度一周 365.2575，乘 360/365.2575 换算 360° 制）及只读 LAP
  `state.equatorial_mansions`/`_list`；满周总和/箕宿起点 68.8 古度锚点测试
  与真实 LAP 通过；不进 `MansionScheme`、不改默认宿制与视觉；见
  [ADR-0558](docs/adr/0558-shoushi-equatorial-mansion-widths.md)；
- 已实现四柱历法层桥接神煞与化曜（ADR-0559）：`shensha.hpp/.cpp` 新增
  `shensha_input(const FourPillars&)` 与 `shensha_at(civil, options)`，
  `huayao.hpp/.cpp` 新增 `huayao_input(const FourPillars&, life_branch)` 与
  `huayao_at(civil, life_branch, options)`（均属 `qizheng_core`）；取年柱干支
  与节气月支，`life_branch` 显式传入并原样保留（不用月支代替），`ShenshaInput`/
  `HuayaoInput`/`Chart` 结构不变；晚子时 `LateZiRule` 只改日柱/时干，对神煞与
  化曜桥接结果零影响。应用 `ChartViewModel` 新增 `pillars_shensha_*`/`pillars_huayao_*`
  摘要与文本及 `fill_pillars_bridge_fields`（仅四柱用时启用且成功时非空，命宫支取
  `chart.life.palace`，不污染既有面板字段），只读 LAP 新增
  `state.pillars_shensha_bridge`/`_list` 与 `state.pillars_huayao_bridge`/`_list`；
  不改页面/视觉。公开口径调研结论（详见
  [ADR-0559](docs/adr/0559-four-pillars-shensha-huayao-bridge.md)“公开口径调研”）：
  ① 年柱以立春交节换年、月支以十二节换月而非正月初一或中气（[《千里命稿》例五～七](https://daizhige.org/%e6%98%93%e8%97%8f/%e6%9c%af%e6%95%b0/%e5%8d%83%e9%87%8c%e5%91%bd%e7%a8%bf.html#2)）——对应本项目桥接取 `FourPillars.year`/`month.branch` 而非农历年月，2025-01-30（春节后立春前）仍甲辰年丑月；
  ② 七政神煞化曜以年干年支为主（“年之干为禄，年之支为命”，[《果老星宗入门图示》](https://ia601307.us.archive.org/16/items/20240117_20240117_1032/%E6%9E%9C%E8%80%81%E6%98%9F%E5%AE%97%E5%85%A5%E9%97%A8%E5%9B%BE%E7%A4%BA.pdf)、[化曜破解](https://xm.yi958.com/gsqm/213)），不同于子平以日干起神煞——对应本项目桥接绝不取 `day.stem`/`hour.stem`；
  ③ 命宫地支与节气月建是两套独立坐标（公开七政体系资料）——对应 `life_branch` 必须由调用方显式传入，应用侧取命盘 `chart.life.palace`；见
  [ADR-0559](docs/adr/0559-four-pillars-shensha-huayao-bridge.md)；
- 已实现西洋界限绕行（circumambulations through the bounds，ADR-0560）：
  `western.hpp/.cpp`（`qizheng_core`）新增 `CircumambulationOrigin`/`Measure`/
  `Options`/`Period`/`Set` 与 `circumambulations(chart, options)`：Asc/显式
  起点用斜升 OA（`RA − asin(tan φ tan δ)`），MC 起点用赤经 RA（与纬度无关），
  界边界 in zodiaco（β=0），首段取起推点所在段、direct 进入边界取 `lo` 而
  converse 取 `hi`（逆向跨过上界进入黄经减小方向的段），时间键复用
  `PrimaryDirectionTimeKey`（`years = arc / rate`）并支持 `arc_deg_per_year`
  覆盖；末段按 `max_years` 精确截断并用 clamp 延拓单调斜升二分反解黄经；
  极圈内不升边界跳过。应用新增 `WesternCircumambulationsViewModel` 与只读 LAP
  `state.circumambulations`/`_list`（默认埃及界上升斜升、`--primary-direction-time-key`、
  至 80 岁），不改页面/视觉。公开口径调研（详见
  [ADR-0560](docs/adr/0560-western-circumambulations-through-bounds.md)）：
  ① 界限绕行是主限式斜升/赤道时量度而非黄经线性分段（[Ptolemy III.10 Loeb](https://www.loebclassics.com/display/ptolemy-tetrabiblos/1940/pb_LCL435.289.xml?print)、[Planetdance 帮助（引 Gansten 2009）](https://forum.jcremers.com/index.php/topic,22.msg2089.html)：“rising of the bounds across the horizon... in zodiaco... without latitude”）——对应本项目用 OA/RA 赤道弧折年而非 ADR-0554 的黄经线性段；
  ② Asc 用斜升、MC 用赤经（[Skyscript t=9077](https://mail.skyscript.co.uk/forums/viewtopic.php?t=9077&sid=c3a616c980d6eaff7f09b7deefa0ff55&view=print)）——对应本项目按 origin 选 measure；
  ③ 前人陷阱：把热带 Asc/MC 直接减 ayanamsa 会使其脱离恒星时与纬度导致斜升错乱（Planetdance 同帖讨论）——对应本项目只读 `chart.angles` 与 `true_obliquity_deg` 自洽坐标差，不对角度做盲目 ayanamsa 修正。
  **测试教训**：本轮发现并修复 `tests/western_test.cpp` 中 `if (failures != 0) return 1;`
  被留在 `main()` 中部、其后 ADR-0554/0555 测试块失败也 `return 0` 的隐患，并修正
  因此暴露的两处历史测试笔误（速率缩放未同步 `max_years`、Topocentric `w_c1`
  对正切值多做 `tan(atan(x)*π/180)`；领域实现无误未改）。以后给已有测试文件
  追加断言必须放在 `if (failures != 0)` 检查**之前**；见
  [ADR-0560](docs/adr/0560-western-circumambulations-through-bounds.md)；
- 已适配上游 libliui 大改（ADR-0561）：libliui 源码推进至 `4f08b77d`（“景”拆离至独立仓、
  日志总线独立成 `liblibliui_log.so` 并被 `core`/`ui`/`canvas_agency` 依赖、`libliui_agency`
  SOVERSION 升 3、`libliui_agency_host` SOVERSION 为 1、线协议 `libliui-agency/0.3`
  强校验、`scripts/lap` Agent First 重构）；`tyme4cpp` 与 `qizheng` 远端各 1 个
  README Gitee 镜像提交已快进（`a453289`、`e63d563`）。重建 `libliui/build`（`clang`/
  `clang++` Release，不再沿用旧 Debug 库避免新旧 ABI 混链），`app/CMakeLists.txt` 增导
  `libliui::log` 并由 `libliui::core` 传播；`main.cpp` 的 `lap_command_result` 按新版
  `agency.h` 补第 5 参 `char** out_error_message`。LAP 0.3 下 `act`/`command` 返回内嵌
  变更对象（`command` 的 `kind` 在 `result.result.kind`），单客户端无租约持有者时不带
  凭证默认自由写。真实 LAP 0.3 冒烟（含 `command chart.set_kind`、`act`/`input.inject`
  驱动四柱桥接与绕行状态）通过；见
  [ADR-0561](docs/adr/0561-upstream-libliui-lap03-adaptation.md)；
- 已实现固定传统阿拉伯点表（Al-Biruni §476 精选 28 项，ADR-0562）：`western.hpp/.cpp`
  （`qizheng_core`）新增 `TraditionalLotKind`（28 项）/`TraditionalLotSpec`/`TraditionalLotPosition`/
  `TraditionalLotSet` 与 `traditional_lot_specs`、`traditional_lot_name`/`_id`、
  `traditional_lot_formula(kind, day_chart)`、`traditional_lots(chart)`；公式复用 `custom_lot`
  三元式求值（`sect_flip=false` 显式展开昼夜两式）。应用新增 `WesternTraditionalLotsViewModel`
  与只读 LAP `state.traditional_lots`/`_list`（摘要 `<昼盘|夜盘> · 28 个传统阿拉伯点（比鲁尼 §476）`，
  28 条文本），不改 `hermetic_lots`、页面或视觉。合规与口径调研（详见
  [ADR-0562](docs/adr/0562-western-traditional-lots-biruni.md)）：
  ① 公式事实出自 Al-Biruni《Tafhim》§476（转引 Abū Maʿshar 的 97 lots，Wright 1934 英译），
  三位置记法 `place3 + place2 − place1`（从 place1 到 place2 距离投到 place3），S=昼夜同式、
  R=夜生交换（[原典数字化与建议引用格式](https://www.skyscript.co.uk/albiruni_elements.html)、
  [§476 公式转录核对页](https://www.skyscript.co.uk/alparts.html)，仅取数学公式事实不抄注释文字；
  背景另参 [Haddad/Pingree/Kennedy 比鲁尼 lots 专论](https://www.jphogendijk.nl/biruni/Haddad.pdf)）——
  对应本项目用 `CustomLotFormula{base, plus, minus, false}` 展开表达；
  ② §476 中有些条目含 §477–§481 条件替代（如土星距日 15° 内父母点改用木星）、宫主星/固定星座度/
  宫头/歧义符号，或与本仓库 ADR-0159 同名不同式（如 Friendship and love vs Eros）——对应本项目
  只选 28 个纯 `LotOperand` 无条件点并避开同名混称，中文名自定义并标注流派；
  ③ 硬合规红线：未采用 Moira（含同名衍生仓 `TheDaniel166/moira` 的 lots 表）或 GPL/AGPL 表
  （如 `libephemeris` 代码，仅借其公开方法论文档得知原典链接），不追 177 项全表；见
  [ADR-0562](docs/adr/0562-western-traditional-lots-biruni.md)；
- 已实现 Meridian、Topocentric 与 Koch 十曜至七赫尔墨斯点主限（ADR-0563）：
  `western.hpp/.cpp`（`qizheng_core`）新增 `PrimaryDirectionMeridianLot`/`TopocentricLot`/
  `KochLot` 及各自 `Set` 与 `primary_directions_to_hermetic_lots_meridian`/`_topocentric`/
  `_koch`（内部 `compute_to_lot_variant` 实现，未动既有宫头 `compute_to_cusp_variant`）：
  方向点取 `hermetic_lots` 黄经（黄纬 0），几何与 ADR-0555 宫头版完全一致（Meridian
  赤经差，Topocentric/Koch 用 `W` 且 converse 在点自身极下反推），固定 70 条
  （`kBodyOrder` × `LotKind` 顺序）。应用新增三组视图与只读 LAP
  `state.meridian_lot_directions`/`topocentric_lot_directions`/`koch_lot_directions`（及 `_list`，
  摘要 `十曜 · 7 赫尔墨斯点 · 70 条 <方法> 主限弧`），按 `--primary-direction-time-key`
  构建，不改页面/视觉。公开口径核对（[Considerations 公开主限文本](http://archive.org/download/considerations-21-1/considerations-08-4_text.pdf#11)、
  [Makransky 公开算例表摘录](https://ising.my1.ru/news/pervichnye_direkcii/2013-02-23-86#1)）：
  黄道无黄纬方向点按 `(RA, δ(β=0))` 求位置圈坐标而 `InMundo` 星体保留自身黄纬——
  对应本项目星体与点分别求极并复用 `regiomontanus_w_deg`；见
  [ADR-0563](docs/adr/0563-western-meridian-topocentric-koch-lot-directions.md)；
- 已实现 Meridian、Topocentric 与 Koch 十曜至四辅助点主限（ADR-0564）：领域新增
  `primary_directions_to_auxiliary_points_meridian`/`_topocentric`/`_koch`（固定 40 条，
  `kBodyOrder` × `AuxiliaryPointKind` 顺序），内部把七点求值抽取为共享
  `compute_to_target_longitudes` 求值器（七点薄包装 + 四点薄包装，上轮测试回归通过）。
  方向点取 `auxiliary_points` 黄经且黄纬 0。应用新增三组视图模型与 6 个只读 LAP
  `state.meridian_auxiliary_point_directions`/`topocentric_auxiliary_point_directions`/
  `koch_auxiliary_point_directions`（及 `_list`，摘要 `十曜 · 4 辅助点 · 40 条 <方法> 主限弧`）。
  **术语陷阱调研**：公开资料（[pyswisseph 文档](https://github.com/astrorigin/pyswisseph/blob/778903d59bed84b8da020cee77f1995b0df5106b/docs/sidereal_time_ascendant_mc_houses_vertex/astrological_house_systems.rst)）指出
  “East Point”有两种混淆定义——地平正东几何点（黄纬非 0）与赤道上升点 Equatorial Ascendant；
  本仓库 ADR-0215 的 `auxiliary_points` 明确采用**赤道上升点**（纬度 0 的上升点），本轮直接取
  其黄经作黄纬 0 的方向点（与 ADR-0315 一致），绝不误用地平正东点；见
  [ADR-0564](docs/adr/0564-western-meridian-topocentric-koch-auxiliary-point-directions.md)；
- 已实现 Meridian、Topocentric 与 Koch 十曜至十曜映点与对映点主限（ADR-0565）：领域新增
  `primary_directions_to_antiscia_meridian`/`_topocentric`/`_koch`（固定 200 条，`body`/`source`
  均按 `kBodyOrder`、`kind` 按映点/对映点，含自身映点/对映点；方向点取 `antiscion_positions`
  前 10 项黄经且黄纬 0，内部复用 `compute_to_target_longitudes`）。应用新增三组视图与只读 LAP
  `state.meridian_antiscion_directions`/`topocentric_antiscion_directions`/`koch_antiscion_directions`
  （及 `_list`，摘要 `十曜 · 20 映点 · 200 条 <方法> 主限弧`）。推导并双向测试了一条球面不变量：
  **当星体黄纬也为 0（如 `InZodiaco`）时，星体与自身映点赤纬严格相同（`sin(180−λ)=sin λ`），
  位置圈 `W` 中的 `AD` 项在相减时抵消，故三法的自身映点 direct 弧恒等于赤经差；而 `InMundo`
  非零黄纬星体因映点黄纬取 0 不满足该抵消条件，三法分化**——该测试同时验证了“β≠0 时不能
  滥用同赤纬假设”的边界；见
  [ADR-0565](docs/adr/0565-western-meridian-topocentric-koch-antiscia-directions.md)；
- 已实现 Meridian、Topocentric 与 Koch 十曜至本命中点主限（ADR-0566）：领域新增
  `primary_directions_to_midpoints_meridian`/`_topocentric`/`_koch`（66 对 direct/opposite 共 132
  个方向点、固定 1320 条，取 `chart_midpoints` 黄经黄纬 0，复用共享求值器）。应用新增三组视图与
  6 个只读 LAP `state.meridian_midpoint_directions`/`topocentric_midpoint_directions`/
  `koch_midpoint_directions`（及 `_list`，摘要 `十曜 · 66 对中点 · 1320 条 <方法> 主限弧`）。
  几何特点：Meridian 仅看赤经，故一对中点的 direct 与对点 direct 弧严格互补（和为 360°）；而
  Topocentric/Koch 用位置圈 `W`（含 `tan P·tan δ` 赤纬项），对点赤纬相反使该对点的两点 direct 弧
  不再互补——测试已按独立三角重算 3960 条弧验证；见
  [ADR-0566](docs/adr/0566-western-meridian-topocentric-koch-midpoint-directions.md)；
- 已实现 Meridian、Topocentric 与 Koch 十曜至十二宫头映点与对映点主限（ADR-0567）：领域新增
  `primary_directions_to_house_cusp_antiscia_meridian`/`_topocentric`/`_koch`（固定 240 条，`body`×
  `house(1..12)`×`kind`，取 `house_cusp_antiscia` 黄经黄纬 0，复用共享求值器）。应用新增三组视图与
  6 个只读 LAP `state.meridian_house_cusp_antiscion_directions` 等（及 `_list`）。另在本轮 ADR-0567
  “背景与公开调研记录”中沉淀了 Sepharial 1921《Directional Astrology》“directions under poles”
  学派的公版出处与已验证极公式（`prop=90·MD/SA`、`AD_p=MD−prop`、`tan P=sin AD_p/tan|δ|`）及未仓促
  实现的原因（其后半套还有赤纬换黄经、OD/OA 半圆切换与冲相 `+180°` 约定，需原书 pp.71–80 全表
  建立算例基准后再做，勿凭截断片段硬编码）；见
  [ADR-0567](docs/adr/0567-western-meridian-topocentric-koch-house-cusp-antiscia-directions.md)；
- 已实现 Meridian、Topocentric 与 Koch 十曜至扩展中点主限（ADR-0568）：领域新增
  `primary_directions_to_extended_midpoints_meridian`/`_topocentric`/`_koch`（19 锚点 171 对 direct/opposite
  共 342 方向点、固定 3420 条，取 `chart_midpoints_extended` 黄经黄纬 0，复用共享求值器）。应用新增三组
  视图与 6 个只读 LAP `state.meridian_extended_midpoint_directions` 等（及 `_list`，摘要
  `十曜 · 171 对扩展中点 · 3420 条 <方法> 主限弧`）。至此三体系**纯黄道方向点族已全部覆盖**
  （星体间/十二宫头/七赫点/四辅助点/十曜映点/宫头映点/本命中点/扩展中点），后续主限方向点只剩需星历
  provider 的月球虚点与固定恒星（跨 `ephemeris` 层）或非方向点类世俗相位角；见
  [ADR-0568](docs/adr/0568-western-meridian-topocentric-koch-extended-midpoint-directions.md)；
- 已实现 Meridian、Topocentric 与 Koch 十曜至六月球虚点主限（ADR-0569）：领域新增
  `primary_directions_to_lunar_points_meridian`/`_topocentric`/`_koch(provider, chart, node_model, options)`
  （均在 `qizheng_core` 经 `EphemerisProvider` 抽象接口调 `lunar_point_positions` 取六虚点黄经，黄纬 0，
  固定 60 条，回显 `node_model`）。应用视图与 ADR-0529 一致默认传 `TrueNode`，新增三组视图与 6 个只读
  LAP `state.meridian_lunar_point_directions` 等（及 `_list`，摘要 `十曜 · 6 月球虚点 · 60 条 <方法> 主限弧`）；
  三体系主限方向点现仅剩跨 `qizheng_ephemeris` 层的固定恒星；见
  [ADR-0569](docs/adr/0569-western-meridian-topocentric-koch-lunar-point-directions.md)；
- 已实现 Meridian、Topocentric 与 Koch 星体间主限及应用视图/只读 LAP：
  `include/qizheng/western.hpp` 与 `src/western.cpp` 新增
  `primary_directions_between_bodies_meridian`/`_topocentric`/`_koch` 与
  各自 `Between`/`Set` 结构体（固定 90 有序对、`InMundo`/`InZodiaco`、
  正逆弧 [0,360)）；Meridian 取赤经差（极区亦可算），Topocentric 以
  `tan P_s = ±tan φ·MD_s/SA_s` 极下 `W` 求弧，Koch 东取 `OA` 西取 `OD`；
  应用新增三个 `make_western_*_directions_view_model` 与只读 LAP
  `state.meridian_directions`/`topocentric_directions`/`koch_directions`
  （及 `_list`），按 `--primary-direction-time-key` 构建；核心独立重算
  与几何锚点测试、app 测试与真实 LAP（北京 39.9°N 三组各 90 条且两两
  不同；注意 φ=0 赤道下三者几何退化等价）验证；不含宫头等其余方向点、
  页面或视觉改动；见
  [ADR-0551](docs/adr/0551-western-meridian-topocentric-koch-directions.md)；
- 已实现应用 Regiomontanus 固定恒星至四辅助点主限视图与只读 LAP
  状态：新增 `WesternRegiomontanusFixedStarAuxiliaryPointDirectionsViewModel`
  与 `make_western_regiomontanus_fixed_star_auxiliary_point_directions_view_model`；
  `WesternViewModel` 新增 `regiomontanus_fixed_star_auxiliary_point_directions`；
  主程序初始建盘与重建时以星历 provider 与
  `--primary-direction-time-key` 构建（失败打印日志并留空）；LAP 新增只读
  `state.regiomontanus_fixed_star_auxiliary_point_directions`/`_list`；app
  测试核对 N 条文本、拼接、摘要与零速率错误；真实 LAP 读取摘要、240 条
  13697 字符（首条 Achernar→宿命点、末条 Zubeneschamali→西降点）；不改
  页面、盘种、布局或既有 24 族主限汇总；见
  [ADR-0550](docs/adr/0550-app-regiomontanus-fixed-star-auxiliary-point-view-lap-state.md)；
- 已实现应用 Regiomontanus 固定恒星至七赫尔墨斯点主限视图与只读 LAP
  状态：新增 `WesternRegiomontanusFixedStarLotDirectionsViewModel` 与
  `make_western_regiomontanus_fixed_star_lot_directions_view_model`；
  `WesternViewModel` 新增 `regiomontanus_fixed_star_lot_directions`；主
  程序初始建盘与重建时以星历 provider 与
  `--primary-direction-time-key` 构建（失败打印日志并留空）；LAP 新增只读
  `state.regiomontanus_fixed_star_lot_directions`/`_list`；app 测试核对 N
  条文本、拼接、摘要与零速率错误；真实 LAP 读取摘要、420 条 23812 字符
  （首条 Achernar→福点、末条 Zubeneschamali→复仇点）；不改页面、盘种、
  布局或既有 24 族主限汇总；见
  [ADR-0549](docs/adr/0549-app-regiomontanus-fixed-star-lot-view-lap-state.md)；
- 已实现应用 Regiomontanus 十曜至固定恒星主限视图与只读 LAP 状态：新增
  `WesternRegiomontanusFixedStarDirectionsViewModel` 与
  `make_western_regiomontanus_fixed_star_directions_view_model`；
  `WesternViewModel` 新增 `regiomontanus_fixed_star_directions`；主程序
  初始建盘与重建时以星历 provider 与 `--primary-direction-time-key`
  构建（失败打印日志并留空）；LAP 新增只读
  `state.regiomontanus_fixed_star_directions`/`_list`；app 测试核对 N 条
  文本、拼接、摘要与零速率错误；真实 LAP 读取摘要、600 条 33751 字符
  （首条太阳→Achernar、末条冥王星→Zubeneschamali）；不改页面、盘种、
  布局或既有 24 族主限汇总；见
  [ADR-0548](docs/adr/0548-app-regiomontanus-fixed-star-view-lap-state.md)；
- 已实现西洋主限固定恒星至十二宫头 Regiomontanus 极球法：新增
  `PrimaryDirectionRegiomontanusStarCusp`/
  `PrimaryDirectionRegiomontanusStarCuspSet` 与
  `primary_directions_from_fixed_stars_to_house_cusps_regiomontanus`；角
  宫头 1/4/7/10 沿用角点弧、其余八个宫头按 Regiomontanus 极球法；最多
  720 条，恒星/宫头无定义时跳过；真实 DE440s InMundo/InZodiaco 独立重算
  测试（本命 588 条）；不改既有 Placidus 固定恒星至十二宫头主限 API、
  `Chart`、应用或 LAP；见
  [ADR-0547](docs/adr/0547-western-regiomontanus-fixed-stars-to-house-cusps.md)；
- 已实现西洋主限固定恒星之间 Regiomontanus 极球法：新增
  `PrimaryDirectionRegiomontanusStarPair`/
  `PrimaryDirectionRegiomontanusStarPairSet` 与
  `primary_directions_between_fixed_stars_regiomontanus`；significator/
  promissor 均为固定恒星，按带符号位置圈极与斜升坐标求正逆弧（[0,360)、
  不必互补）；最多 3540 条，恒星/星对无定义时跳过；真实 DE440s
  InMundo/InZodiaco 独立重算测试（本命 2884 条）；不改既有 Placidus 固定
  恒星之间主限 API、`Chart`、应用或 LAP；见
  [ADR-0546](docs/adr/0546-western-regiomontanus-fixed-stars-between.md)；
- 已实现西洋主限固定恒星至本命中点 Regiomontanus 极球法：新增
  `PrimaryDirectionRegiomontanusStarMidpoint`/
  `PrimaryDirectionRegiomontanusStarMidpointSet` 与
  `primary_directions_from_fixed_stars_to_midpoints_regiomontanus`；
  恒星为 significator、本命中点为 promissor，按带符号位置圈极与斜升坐标
  求正逆弧（[0,360)、不必互补）；最多 7920 条，恒星/星对无定义时跳过；
  真实 DE440s InMundo/InZodiaco 独立重算测试（本命 7176 条）；不改既有
  Placidus 固定恒星至本命中点主限 API、`Chart`、应用或 LAP；见
  [ADR-0545](docs/adr/0545-western-regiomontanus-fixed-stars-to-midpoints.md)；
- 已实现西洋主限固定恒星至六月球虚点 Regiomontanus 极球法：新增
  `PrimaryDirectionRegiomontanusStarLunarPoint`/
  `PrimaryDirectionRegiomontanusStarLunarPointSet` 与
  `primary_directions_from_fixed_stars_to_lunar_points_regiomontanus`；
  恒星为 significator、虚点为 promissor，按带符号位置圈极与斜升坐标求
  正逆弧（[0,360)、不必互补）；最多 360 条，恒星/星对无定义时跳过；
  `TrueNode`/`MeanNode` 与真实 DE440s InMundo/InZodiaco 独立重算测试
  （各 314 条）；不改既有 Placidus 固定恒星至月球虚点主限 API、`Chart`、
  应用或 LAP；见
  [ADR-0544](docs/adr/0544-western-regiomontanus-fixed-stars-to-lunar-points.md)；
- 已实现西洋主限固定恒星至十二宫头映点与对映点 Regiomontanus 极球法：
  新增 `PrimaryDirectionRegiomontanusStarHouseCuspAntiscion`/
  `PrimaryDirectionRegiomontanusStarHouseCuspAntiscionSet` 与
  `primary_directions_from_fixed_stars_to_house_cusp_antiscia_regiomontanus`；
  恒星为 significator、宫头映点/对映点为 promissor，按带符号位置圈极与
  斜升坐标求正逆弧（[0,360)、不必互补）；最多 1440 条，恒星/星对无定义
  时跳过；真实 DE440s InMundo/InZodiaco 独立重算测试（本命 1340 条）；
  不改既有 Placidus 固定恒星至宫头映点主限 API、`Chart`、应用或 LAP；
  见
  [ADR-0543](docs/adr/0543-western-regiomontanus-fixed-stars-to-house-cusp-antiscia.md)；
- 已实现西洋主限固定恒星至映点与对映点 Regiomontanus 极球法：新增
  `PrimaryDirectionRegiomontanusStarAntiscion`/
  `PrimaryDirectionRegiomontanusStarAntiscionSet` 与
  `primary_directions_from_fixed_stars_to_antiscia_regiomontanus`；
  恒星为 significator、映点/对映点为 promissor，按带符号位置圈极与斜升
  坐标求正逆弧（[0,360)、不必互补）；最多 1200 条，恒星/星对无定义时
  跳过；真实 DE440s InMundo/InZodiaco 独立重算测试（本命 1110 条）；不改
  既有 Placidus 固定恒星至映点主限 API、`Chart`、应用或 LAP；见
  [ADR-0542](docs/adr/0542-western-regiomontanus-fixed-stars-to-antiscia.md)；
- 已实现西洋主限固定恒星至四辅助点 Regiomontanus 极球法：新增
  `PrimaryDirectionRegiomontanusStarAuxiliaryPoint`/
  `PrimaryDirectionRegiomontanusStarAuxiliaryPointSet` 与
  `primary_directions_from_fixed_stars_to_auxiliary_points_regiomontanus`；
  恒星为 significator、四辅助点为 promissor，按带符号位置圈极与斜升坐标
  求正逆弧（[0,360)、不必互补）；最多 240 条，恒星/星对无定义时跳过；
  真实 DE440s InMundo/InZodiaco 独立重算测试（本命 210 条）；不改既有
  Placidus 固定恒星至四辅助点主限 API、`Chart`、应用或 LAP；见
  [ADR-0541](docs/adr/0541-western-regiomontanus-fixed-stars-to-auxiliary-points.md)；
- 已实现西洋主限固定恒星至七赫尔墨斯点 Regiomontanus 极球法：新增
  `PrimaryDirectionRegiomontanusStarLot`/
  `PrimaryDirectionRegiomontanusStarLotSet` 与
  `primary_directions_from_fixed_stars_to_hermetic_lots_regiomontanus`；
  恒星为 significator、七点为 promissor，按带符号位置圈极与斜升坐标求
  正逆弧（[0,360)、不必互补）；最多 420 条，恒星/星对无定义时跳过；
  真实 DE440s InMundo/InZodiaco 独立重算测试（本命 361 条）；不改既有
  Placidus 固定恒星至七点主限 API、`Chart`、应用或 LAP；见
  [ADR-0540](docs/adr/0540-western-regiomontanus-fixed-stars-to-lots.md)；
- 已实现西洋主限十曜至固定恒星 Regiomontanus 极球法：新增
  `PrimaryDirectionRegiomontanusStar`/
  `PrimaryDirectionRegiomontanusStarSet` 与
  `primary_directions_to_fixed_stars_regiomontanus`；方向点取
  `fixed_star_position`（InMundo 黄经黄纬、InZodiaco 仅黄经），星体为
  significator、点为 promissor，按带符号位置圈极与斜升坐标求正逆弧
  （[0,360)、不必互补）；最多 600 条，位置圈极/斜升坐标无定义的恒星或
  星对跳过；真实 DE440s InMundo/InZodiaco 独立重算测试（本命 529 条）；
  不改既有 Placidus 固定恒星主限 API、`Chart`、应用或 LAP；见
  [ADR-0539](docs/adr/0539-western-regiomontanus-fixed-stars.md)；
- 已实现应用 Regiomontanus 扩展中点主限视图与只读 LAP 状态：新增
  `WesternRegiomontanusExtendedMidpointDirectionsViewModel` 与
  `make_western_regiomontanus_extended_midpoint_directions_view_model`；
  `WesternViewModel` 新增 `regiomontanus_extended_midpoint_directions`；
  主程序初始建盘与重建时按 `--primary-direction-time-key` 构建（失败打印
  日志并留空）；LAP 新增只读
  `state.regiomontanus_extended_midpoint_directions`/`_list`；app 测试核对
  3420 条文本（含 ` 对点` 标记）、拼接、摘要与零速率错误；真实 LAP 读取
  摘要、3420 条 193281 字符（首条太阳→太阳/月亮、末条冥王星→胜利点/复仇点
  对点）；不改页面、盘种、布局或既有 24 族主限汇总；见
  [ADR-0538](docs/adr/0538-app-regiomontanus-extended-midpoint-view-lap-state.md)；
- 已实现应用 Regiomontanus 本命中点主限视图与只读 LAP 状态：新增
  `WesternRegiomontanusMidpointDirectionsViewModel` 与
  `make_western_regiomontanus_midpoint_directions_view_model`；
  `WesternViewModel` 新增 `regiomontanus_midpoint_directions`；主程序初始
  建盘与重建时按 `--primary-direction-time-key` 构建（失败打印日志并留空）；
  LAP 新增只读 `state.regiomontanus_midpoint_directions`/`_list`；app 测试
  核对 1320 条文本（含 ` 对点` 标记）、拼接、摘要与零速率错误；真实 LAP
  读取摘要、1320 条 73963 字符（首条太阳→太阳/月亮、末条冥王星→上升/中天
  对点）；不改页面、盘种、布局或既有 24 族主限汇总；见
  [ADR-0537](docs/adr/0537-app-regiomontanus-midpoint-view-lap-state.md)；
- 已实现应用 Regiomontanus 四辅助点主限视图与只读 LAP 状态：新增
  `WesternRegiomontanusAuxiliaryPointDirectionsViewModel` 与
  `make_western_regiomontanus_auxiliary_point_directions_view_model`；
  `WesternViewModel` 新增 `regiomontanus_auxiliary_point_directions`；主
  程序初始建盘与重建时按 `--primary-direction-time-key` 构建（失败打印
  日志并留空）；LAP 新增只读
  `state.regiomontanus_auxiliary_point_directions`/`_list`；app 测试核对
  40 条文本、拼接、摘要与零速率错误；真实 LAP 读取摘要、40 条 2087 字符
  （首条太阳→宿命点、末条冥王星→西降点）；不改页面、盘种、布局或既有
  24 族主限汇总；见
  [ADR-0536](docs/adr/0536-app-regiomontanus-auxiliary-point-view-lap-state.md)；
- 已实现应用 Regiomontanus 七赫尔墨斯点主限视图与只读 LAP 状态：新增
  `WesternRegiomontanusLotDirectionsViewModel` 与
  `make_western_regiomontanus_lot_directions_view_model`；
  `WesternViewModel` 新增 `regiomontanus_lot_directions`；主程序初始建盘
  与重建时按 `--primary-direction-time-key` 构建（失败打印日志并留空）；
  LAP 新增只读 `state.regiomontanus_lot_directions`/`_list`；app 测试核对
  70 条文本、拼接、摘要与零速率错误；真实 LAP 读取摘要、70 条 3628 字符
  （首条太阳→福点、末条冥王星→复仇点）；不改页面、盘种、布局或既有 24 族
  主限汇总；见
  [ADR-0535](docs/adr/0535-app-regiomontanus-lot-view-lap-state.md)；
- 已实现应用 Regiomontanus 宫头映点与对映点主限视图与只读 LAP 状态：
  新增 `WesternRegiomontanusHouseCuspAntiscionDirectionsViewModel` 与
  `make_western_regiomontanus_house_cusp_antiscion_directions_view_model`；
  `WesternViewModel` 新增
  `regiomontanus_house_cusp_antiscion_directions`；主程序初始建盘与重建
  时按 `--primary-direction-time-key` 构建（失败打印日志并留空）；LAP
  新增只读 `state.regiomontanus_house_cusp_antiscion_directions`/`_list`；
  app 测试核对 240 条文本、拼接、摘要与零速率错误；真实 LAP 读取摘要、
  240 条 13385 字符（首条太阳→第1宫 映点、末条冥王星→第12宫 对映点）；
  不改页面、盘种、布局或既有 24 族主限汇总；见
  [ADR-0534](docs/adr/0534-app-regiomontanus-house-cusp-antiscion-view-lap-state.md)；
- 已实现应用 Regiomontanus 映点与对映点主限视图与只读 LAP 状态：新增
  `WesternRegiomontanusAntiscionDirectionsViewModel` 与
  `make_western_regiomontanus_antiscion_directions_view_model`；
  `WesternViewModel` 新增 `regiomontanus_antiscion_directions`；主程序
  初始建盘与重建时按 `--primary-direction-time-key` 构建（失败打印日志并
  留空）；LAP 新增只读 `state.regiomontanus_antiscion_directions`/`_list`；
  app 测试核对 200 条文本、拼接、摘要与零速率错误；真实 LAP 读取摘要、
  200 条 10969 字符（首条太阳→太阳 映点、末条冥王星→冥王星 对映点）；
  不改页面、盘种、布局或既有 24 族主限汇总；见
  [ADR-0533](docs/adr/0533-app-regiomontanus-antiscion-view-lap-state.md)；
- 已实现应用 Regiomontanus 月球虚点主限视图与只读 LAP 状态：新增
  `WesternRegiomontanusLunarPointDirectionsViewModel` 与
  `make_western_regiomontanus_lunar_point_directions_view_model`；
  `WesternViewModel` 新增 `regiomontanus_lunar_point_directions`；主程序
  初始建盘与重建时以星历 provider 显式 `NodeModel::TrueNode` 构建（失败
  打印日志并留空）；LAP 新增只读
  `state.regiomontanus_lunar_point_directions`/`_list`；app 测试核对 60 条
  文本、拼接、摘要与零速率错误；真实 LAP 读取摘要、60 条 3135 字符
  （首条太阳→北交点、末条冥王星→真近地点）；不改页面、盘种、布局或既有
  24 族主限汇总；见
  [ADR-0532](docs/adr/0532-app-regiomontanus-lunar-points-view-lap-state.md)；
- 已实现西洋主限十曜至扩展中点 Regiomontanus 极球法：新增
  `PrimaryDirectionRegiomontanusExtendedMidpoint`/
  `PrimaryDirectionRegiomontanusExtendedMidpointSet` 与
  `primary_directions_to_extended_midpoints_regiomontanus`；方向点取
  `chart_midpoints_extended(chart)` 的 171 对中点 direct/opposite（黄纬
  0），星体为 significator、点为 promissor，按带符号位置圈极与斜升坐标
  求正逆弧（[0,360)、不必互补）；固定 3420 条；40°N、南纬 −35°、
  `InZodiaco`、锚点与错误路径测试；不改既有 Placidus 扩展中点主限 API、
  `Chart`、应用或 LAP；见
  [ADR-0531](docs/adr/0531-western-regiomontanus-extended-midpoints.md)；
- 已实现西洋主限十曜至本命中点 Regiomontanus 极球法：新增
  `PrimaryDirectionRegiomontanusMidpoint`/
  `PrimaryDirectionRegiomontanusMidpointSet` 与
  `primary_directions_to_midpoints_regiomontanus`；方向点取
  `chart_midpoints(chart)` 的 66 对中点 direct/opposite（黄纬 0），星体为
  significator、点为 promissor，按带符号位置圈极与斜升坐标求正逆弧
  （[0,360)、不必互补）；固定 1320 条；40°N、南纬 −35°、`InZodiaco`、
  锚点与错误路径测试；不改既有 Placidus 本命中点主限 API、`Chart`、应用
  或 LAP；见
  [ADR-0530](docs/adr/0530-western-regiomontanus-midpoints.md)；
- 已实现西洋主限十曜至六月球虚点 Regiomontanus 极球法：新增
  `PrimaryDirectionRegiomontanusLunarPoint`/
  `PrimaryDirectionRegiomontanusLunarPointSet` 与
  `primary_directions_to_lunar_points_regiomontanus`；方向点取
  `lunar_point_positions` 的六黄经（北/南交点、平/真莉莉丝、平/真近地点，
  黄纬 0），星体为 significator、点为 promissor，按带符号位置圈极与斜升
  坐标求正逆弧（[0,360)、不必互补）；固定 60 条；`TrueNode`/`MeanNode`、
  40°N、南纬 −35°、`InZodiaco`、锚点与错误路径测试；不改既有 Placidus
  月球虚点主限 API、`Chart`、应用或 LAP；见
  [ADR-0529](docs/adr/0529-western-regiomontanus-lunar-points.md)；
- 已实现西洋主限十曜至十二宫头映点与对映点 Regiomontanus 极球法：新增
  `PrimaryDirectionRegiomontanusHouseCuspAntiscion`/
  `PrimaryDirectionRegiomontanusHouseCuspAntiscionSet` 与
  `primary_directions_to_house_cusp_antiscia_regiomontanus`；方向点取
  `house_cusp_antiscia(chart)` 的 12 宫头映点/对映点 24 点（黄纬 0），
  星体为 significator、点为 promissor，按带符号位置圈极与斜升坐标求
  正逆弧（[0,360)、不必互补）；固定 240 条；40°N、南纬 −35°、
  `InZodiaco`、锚点与错误路径测试；不改既有 Placidus 宫头映点主限 API、
  `Chart`、应用或 LAP；见
  [ADR-0528](docs/adr/0528-western-regiomontanus-house-cusp-antiscia.md)；
- 已实现西洋主限十曜至映点与对映点 Regiomontanus 极球法：新增
  `PrimaryDirectionRegiomontanusAntiscionPoint`/
  `PrimaryDirectionRegiomontanusAntiscionPointSet` 与
  `primary_directions_to_antiscia_regiomontanus`；方向点取
  `antiscion_positions(chart)` 的十曜映点/对映点 20 点（黄纬 0），星体为
  significator、点为 promissor，按带符号位置圈极与斜升坐标求正逆弧
  （[0,360)、不必互补）；固定 200 条；40°N、南纬 −35°、`InZodiaco`、
  锚点与错误路径测试；不改既有 Placidus 映点主限 API、`Chart`、应用或
  LAP；见
  [ADR-0527](docs/adr/0527-western-regiomontanus-antiscia.md)；
- 已实现西洋主限十曜至四辅助点 Regiomontanus 极球法：新增
  `PrimaryDirectionRegiomontanusAuxiliaryPoint`/
  `PrimaryDirectionRegiomontanusAuxiliaryPointSet` 与
  `primary_directions_to_auxiliary_points_regiomontanus`；方向点取
  `auxiliary_points(chart)` 四黄经（黄纬 0），星体为 significator、点为
  promissor，按带符号位置圈极与斜升坐标求正逆弧（[0,360)、不必互补）；
  固定 40 条；40°N、南纬 −35°、`InZodiaco`、锚点与错误路径测试；
  不改既有 Placidus 四辅助点主限 API、`Chart`、应用或 LAP；见
  [ADR-0526](docs/adr/0526-western-regiomontanus-auxiliary-points.md)；
- 已实现西洋主限十曜至七赫尔墨斯点 Regiomontanus 极球法：新增
  `PrimaryDirectionRegiomontanusLot`/
  `PrimaryDirectionRegiomontanusLotSet` 与
  `primary_directions_to_hermetic_lots_regiomontanus`；方向点取
  `hermetic_lots(chart)` 七黄经（黄纬 0），星体为 significator、点为
  promissor，按带符号位置圈极与斜升坐标求正逆弧（[0,360)、不必互补）；
  固定 70 条；40°N、南纬 −35°、`InZodiaco`、锚点与错误路径测试；
  不改既有 Placidus 七点主限 API、`Chart`、应用或 LAP；见
  [ADR-0525](docs/adr/0525-western-regiomontanus-hermetic-lots.md)；
- 已实现应用 Regiomontanus 主限视图与只读 LAP 状态：新增
  `WesternRegiomontanusDirectionsViewModel`/
  `WesternRegiomontanusCuspDirectionsViewModel` 与两个
  `make_western_regiomontanus_*_view_model` 函数；
  `WesternViewModel` 新增 `regiomontanus_directions` 与
  `regiomontanus_cusp_directions`；主程序初始建盘与重建时按
  `--primary-direction-time-key` 构建并写入（失败打印日志并留空）；
  LAP 新增只读 `state.regiomontanus_directions`/`_list` 与
  `state.regiomontanus_cusp_directions`/`_list`；app 测试核对 90/120
  条文本、拼接、摘要与零速率错误；真实 LAP 读取摘要、90 条 4623 字符
  （首条太阳→月亮）、120 条 6271 字符（首条太阳→第1宫）；不改页面、
  盘种、布局或既有 24 族主限汇总；见
  [ADR-0524](docs/adr/0524-app-regiomontanus-directions-view-lap-state.md)；
- 已实现西洋主限十曜至十二宫头 Regiomontanus 极球法：新增
  `PrimaryDirectionRegiomontanusCusp`/
  `PrimaryDirectionRegiomontanusCuspSet` 与
  `primary_directions_to_house_cusps_regiomontanus`；四角沿用
  `primary_directions`，八个非角宫头以星体为 significator、宫头为
  promissor，按带符号位置圈极与斜升坐标求正逆弧（[0,360)、不必互补）；
  固定 120 条；北/南半球、`InZodiaco`、Naibod 时间键、锚点与错误路径
  测试；不改既有 Placidus cusp API、`Chart`、应用或 LAP；见
  [ADR-0523](docs/adr/0523-western-regiomontanus-house-cusps.md)；
- 已实现西洋主限 Regiomontanus 极球法（星体间）：新增
  `PrimaryDirectionRegiomontanusBetween`/`PrimaryDirectionRegiomontanusSet`
  与 `primary_directions_between_bodies_regiomontanus`；带符号极高度
  `P = asin((S×X)_z/|S×X|)`（S 为南地平点），斜升坐标
  `W_P(x) = normalize(RA_x − asin(tan P · tan δ_x))`；直接弧
  `W_{P_s}(prom) − W_{P_s}(sig)`、逆向弧交换两星，两弧在 `[0,360)`
  且不必互补；复用 `PrimaryDirectionOptions` 与 `InMundo`/`InZodiaco`；
  固定 90 条；北/南半球、黄道帧、锚点与错误路径测试；开发期 6000 组
  随机样例与公开 moira 口径一致（最大差 4.7e-11°）；不改既有 Placidus
  API、`Chart`、应用或 LAP；见
  [ADR-0522](docs/adr/0522-western-regiomontanus-primary-directions.md)；
- 已实现 APC 闭式实现与 Placidus 极圈拒绝：`src/western.cpp` 以公开
  `apc_sector` 闭式替换 APC 的交点/半弧几何（`κ`、`δ_A`、`a`、黄道投影），
  极区按原始轴整体翻转；Placidus 在 `|φ| ≥ 90° − ε` 显式返回错误；
  APC 独立几何测试继续通过；开发期 APC 1008 组网格与 Swiss 2.10.03
  一致（最大差 2.6e-11°），22 宫制高纬网格 3520 例全部一致或双方报错；
  新增 Placidus 南极圈拒绝测试；不改公开 API、其他宫制或非极区结果；
  见 [ADR-0521](docs/adr/0521-western-apc-closed-form-and-placidus-polar.md)；
- 已实现西洋宫制极区收尾：`src/western.cpp` 新增内部
  `polar_house_axis_flip`/`flip_polar_house_axes`；在 `|φ| ≥ 90° − ε` 且
  原始 `AC−MC` 为负时，Campanus、Regiomontanus、Topocentric 保持 1/7
  为校正后的上升/下降、其余宫头加 180°；APC 改用 `raw_degree_angles`
  计算并把 12 宫头整体加 180°；新增六组 Swiss 2.10.03 高纬 12 宫头参考；
  开发期 22 宫制高纬网格中 C/R/T 的 35 例差异清零、APC 从 90 例降至
  86 例无回退；不改公开 API、非极区结果或其余宫制；APC 其余高纬几何
  差异仍在；见 [ADR-0520](docs/adr/0520-western-polar-house-flips.md)；
- 已实现极区上升点修正：`src/western.cpp` 保留原公式为内部
  `raw_angle_radians`/`raw_degree_angles`，公开 `angles()` 与
  `degree_angles` 在 `|φ| + ε > 90°` 且原交点位于西方地平线时翻转 180°，
  切线退化取东点 `LAST + 90°`，极小 0/360° 归零；中天保持原公式；
  Sunshine Treindl/Makransky 继续使用原始角度与既有轴线规则；Savard-A
  在极区按原始轴交换 4/10 宫头；Pullen SD/SR、Sripati、Krusinski、
  Savard-A 在 LAST 240°/ε 23.4/φ 70° 由象限顺序报错改为可计算并与
  Swiss 2.10.03 一致；测试新增极区 `angles()` 用例与 912 组边界网格核对
  （最大差 4.95e-10°）；不改公开签名、非极区结果或 Sunshine 参考值；
  其他宫制的极区口径差异未在本轮处理；见
  [ADR-0519](docs/adr/0519-western-polar-ascendant-correction.md)；
- 已实现应用宫制启动选项扩展到全部 24 种与宫头相位 provider 视图：
  `app/src/main.cpp` 的 `parse_house_system` 改为忽略大小写并忽略连字符/
  下划线/空格/括号后匹配 24 种规范名（含中文“普拉西德”“整宫制”，非法值
  退出 2），新增 `house_system_id` 供 LAP 两个宫制状态返回规范 id；
  `--house-system` 帮助文本同步；`app/src/western_view_model.hpp/.cpp`
  新增带 provider 的 `make_western_house_cusp_phased_aspect_view_model`
  重载并抽取共享渲染辅助，主程序初始与重建改用该重载，Sunshine 两解可用；
  输入面板选择器、页面、布局、绘制与截图不变；app 测试（provider 视图、
  Sunshine 无 provider 报错/provider 视图与领域一致）与真实 LAP
  （`sunshine-treindl` 42 条、`sunshine-makransky` 42 条、`horizontal`
  12 条、`bogus` 退出 2）验证；见
  [ADR-0518](docs/adr/0518-app-house-system-options-and-cusp-view.md)；
- 已实现西洋 Sunshine（Makransky）宫制变体：`HouseSystem` 末尾追加
  `SunshineMakransky`；四参 `house_cusps` 对两种 Sunshine 都报需要太阳
  赤纬，五参按枚举分派；`src/western.cpp` 的 Makransky 分支按 Swiss
  Ephemeris 2.10.03 'i' 行为求昼/夜半日弧三等分偏移，再经 `a`/`b`/`c`/
  `f`/`zd`/`pole`/`q`/`w` 与 `w` 分支（含 90°/270°/180°、`z == 90°`、
  `z > 90°`）投影；`normalize(上升 − 中天)` 为负时只翻转上升（中天不变）；
  南半球按 `180° + rah` 与宫头 `+180°` 规则；`|tan δ⊙ tan φ| ≥ 1` 报错；
  `build_chart`、`house_cusp_phased_aspects` 的 provider 重载与
  `fixed_star_cusp_phased_aspects` 均支持两种 Sunshine；应用仅补名称映射
  `Sunshine (Makransky)`，`--house-system`、选择器、LAP、页面与既有宫制
  结果不变；9 组 Swiss 2.10.03 'i' 参考样本（含 89°S/80°N 轴翻转、
  58.5°N 的 md=90、89°N、−30° 南纬、赤道）核对 12 宫头（差 < 1e-6°）、
  轴关系与错误路径；`build_chart` 桩测试（1e-9°）与真实 DE440s 集成测试
  验证；见 [ADR-0517](docs/adr/0517-western-sunshine-makransky-house-system.md)；
- 已实现西洋 Sunshine 宫头入相/出相接入：`include/qizheng/western.hpp`
  新增 `house_cusp_phased_aspects(provider, chart, orbs = {})` 重载，
  `src/western.cpp` 抽取内部模板 `house_cusp_phased_aspects_with`，无 provider
  重载保留（对 Sunshine 报错且既有宫制行为不变）；provider 重载在
  `SunshineTreindl` 时于 `jd_tdb ± 0.001` 天以 provider 太阳视黄经/黄纬与
  该时刻真黄赤交角求太阳视赤纬后调用五参 `house_cusps`（宫头速度含太阳
  视赤纬随时间的变化），其他宫制不调用 provider；`fixed_star_cusp_phased_
  aspects` 的宫头速度重算按同一路径支持 Sunshine；`western_stars.hpp` 更新
  文档；不改 `Chart`、应用选择器、LAP、页面或既有宫制结果，组合盘参考
  地点仍对 Sunshine 返回明确错误；桩测试（带 provider 重载成功且逐条
  application 与独立五参宫头速度一致、无 provider 重载报错、非 Sunshine
  委托一致、Sun 失败上下文）与真实 DE440s 固定恒星宫头相位测试验证；见
  [ADR-0516](docs/adr/0516-western-sunshine-cusp-phased-aspects.md)；
- 已实现西洋 Sunshine 宫制接入 `build_chart`：`src/western.cpp` 新增内部
  辅助 `sun_declination_for_chart(provider, jd_tdb, true_obliquity_deg)`，
  以 `provider.apparent_geocentric_ecliptic(Body::Sun, jd_tdb)` 的太阳视
  黄经/黄纬与真黄赤交角按 `δ = asin(sinβ cosε + cosβ sinε sinλ)` 求太阳
  视赤纬；`build_chart` 仅在 `ChartOptions::house_system ==
  SunshineTreindl` 时调用五参 `house_cusps`，其他宫制仍走四参、不增加
  星历调用；太阳位置非有限、交角非法或 provider 失败返回
  `houses: sun declination:` 错误；透传 `ChartOptions` 的建盘路径自动
  支持，`house_cusp_phased_aspects`/`fixed_star_cusp_phased_aspects`/
  组合盘参考地点等仍四参重算宫头的路径对 Sunshine 返回明确错误；不改
  `Chart`、`ChartOptions`、应用选择器、LAP、页面或既有宫制行为；桩测试
  （宫头与直接五参一致 1e-9°、Sun 失败/非有限、相位函数报错）与真实
  DE440s 测试（kJd 北京太阳视赤纬 −19.917688722° 对 Swiss 2.10.03 的
  −19.917688698°，阈值 1e-7°；宫头与直接五参一致 1e-12°）验证；见
  [ADR-0515](docs/adr/0515-western-sunshine-chart-integration.md)；
- 已实现西洋 Sunshine（Treindl）宫制：`HouseSystem` 末尾追加
  `SunshineTreindl`；新增五参 `house_cusps(system, last, true_obliquity,
  latitude, sun_declination_deg)`，四参对 Sunshine 返回错误（不静默回退），
  五参对非 Sunshine 忽略太阳赤纬并委托四参；以太阳视赤纬求升差
  `AD = asin(tan δ⊙ tan φ)`，昼/夜半日弧三等分后经球面三角投影到黄道，
  宫头 1/10 取上升/中天、4/7 取对宫；`normalize(上升 − 中天)` 为负时先
  同时翻转上升与中天，中天在地平线下（`|φ − δ_MC| > 90°`）时
  2/3/5/6/8/9/11/12 宫头各加 180°；`c < 1e-6°` 的球面三角形退化、
  太阳赤纬 NaN/±90°/越界、四参调用均报错；应用视图模型仅补名称映射
  `Sunshine (Treindl)`，输入面板选择器、`--house-system`、LAP、页面与
  视觉不变；领域测试以 9 组 Swiss 2.10.03 I 参考样本（含 80°N 轴交换与
  中天翻转、89°N、−30°、赤道）核对 12 宫头（差 < 1e-6°）、核对
  1/10/4/7 宫头与上升/中天关系、退化与非法参数错误路径以及五参对
  Placidus/整宫制/Porphyry/Horizontal 与四参一致；不改 `Chart`、
  `build_chart`、既有宫制结果、界面或视觉；见
  [ADR-0514](docs/adr/0514-western-sunshine-treindl-house-system.md)；
- 已实现西洋 Horizontal（Azimuthal）宫制：`HouseSystem` 末尾追加
  `Horizontal`；`house_cusps` 以 LAST/真黄赤交角/纬度构造地平框架
  （`zenith`、`east`、`north`），第 1..6 宫头取方位角 A_h 的过天顶垂直圈
  与黄道交点（φ ≥ 0 时 A_h = 90° − 30°(h−1)、φ < 0 时 90° + 30°(h−1)；
  赤道按北半球方向），第 4 宫头取天底、第 7..12 宫头为对应第 1..6 宫头
  加 180°；黄道过天顶/天底或垂直圈与黄道重合时返回错误；应用视图模型
  仅补名称映射 `Horizontal`，输入面板选择器与 LAP 仍只提供 Placidus/
  整宫制；领域测试以 LAST {123.456, 280.457} × ε {23.4, 15} × 纬度
  {0, ±10, ±40, ±60, ±89} 核对宫头方位角、对宫与天底/中天，并以 Swiss
  2.10.03 H 的 lat 40/−30 参考样本对照（差 < 1e-6°）；记录 Swiss 在低
  南纬/部分恒星时输出相对公开定义翻转 180° 的边界（本库按定义取东点）；
  不改 `Chart`、既有宫制结果、界面或视觉；见
  [ADR-0505](docs/adr/0505-western-horizontal-house-system.md)；
- 已实现西洋恒星黄道剩余有锚点体系：`AyanamsaSystem` 追加 `J2000`、
  `J1900`、`B1950`、`Aryabhata522`、`Lahiri1940`、`LahiriVP285`、
  `KrishnamurtiVP291`、`LahiriICRC`、`SkydramMardyks`、
  `GalacticEquatorFiorenza`；`src/ayanamsa.cpp` 按 Swiss Ephemeris 公开
  ayanamsa 表同名行给出锚点（J2000/J1900/B1950 零锚点、Aryabhata 522/
  VP285/VP291 零锚点、Lahiri 1940 22.44597222°、Lahiri ICRC
  23.25°−0.00464207°、Skydram 30°、Fiorenza 25°），按既有 IAU 2006/P03
  总进动传播并归一化（Lahiri 1940/ICRC 不使用 Newcomb 多项式，按 P03
  可能有角秒级差异），名称返回 `J2000`、`J1900`、`B1950`、`Aryabhata 522`、
  `Lahiri 1940`、`Lahiri VP285`、`Krishnamurti-Senthilathiban`、
  `Lahiri ICRC`、`Skydram (Mardyks)`、`Galactic Equator (Fiorenza)`；
  应用 `--ayanamsa-system` 接受 `j2000`、`j1900`、`b1950`、`aryabhata-522`、
  `lahiri-1940`、`lahiri-vp285`、`krishnamurti-vp291`、`lahiri-icrc`、
  `skydram`、`galactic-equator-fiorenza`（及下划线与名称写法），默认仍
  Fagan/Bradley；领域表驱动测试（锚点 Mean、名称、J2000 范围、对 Lahiri
  差恒定）、应用十体系 +Mean 视图测试与真实 LAP（十次启动 8.46–8.93 秒，
  J2000 0.362°、J1900 1.758°、B1950 1.060°、Aryabhata 522 20.937°、
  Lahiri 1940 24.204°、Lahiri VP285 24.225°、Krishnamurti-Senthilathiban
  24.142°、Lahiri ICRC 24.219°、Skydram 30.379°、Fiorenza 25.362°）；
  不改既有体系值、视图/LAP 格式、页面或盘种；见
  [ADR-0506](docs/adr/0506-western-ayanamsa-remaining-anchors.md)；
- 已实现西洋恒星黄道命名动态 ayanamsa（真 Citra 与真 Mula）：`include/
  qizheng/western_stars.hpp` 新增 `true_citra_ayanamsa_deg(provider,
  jd_tdb)`（等价 `spica_ayanamsa_deg`，Spica 恒星黄经恒为 180°）与
  `true_mula_ayanamsa_deg(provider, jd_tdb)`（K. Chandra Hari；Shaula/
  λ Sco 恒星黄经恒为 240°，即 `normalize(Shaula 视黄经 − 240°)`，与
  `star_ayanamsa_deg(provider, FixedStar::Shaula, 240.0, jd_tdb)` 等价）；
  两者随固定恒星自行与视位置（自行、太阳引力偏折、周年光行差、岁差与
  章动）逐日变化，要求 `jd_tdb` 有限且 `fixed_star_position` 成功，错误
  分别带 `true citra ayanamsa`/`true mula ayanamsa` 上下文；不改
  `AyanamsaSystem`、核心 `ayanamsa` 函数或 `Chart`；整盘用通用
  `star_sidereal_chart`，应用沿用 `--star-defined-ayanamsa Spica:180`/
  `Shaula:240` 与既有只读 LAP 状态；真实 DE440s 测试（等价性、星位 240°、
  速度与 NaN 路径）与真实 LAP（`恒星黄道 · Shaula 定义 240.000° · 黄经
  偏移 24.943° · 12 锚点`，启动 8.00 秒）验证；True Revati/True Pushya
  需补 ζ Psc/δ Cnc 星表；见
  [ADR-0507](docs/adr/0507-western-named-true-ayanamsas.md)；
- 已实现西洋恒星黄道命名动态 ayanamsa（真 Revati 与真 Pushya）：
  `include/qizheng/western_stars.hpp` 新增
  `true_revati_ayanamsa_deg(provider, jd_tdb)`（ζ Psc 视黄经恒为
  359°50′＝双鱼 29°50′，即 `normalize(ζ Psc 视黄经 − 359°50′)`）与
  `true_pushya_ayanamsa_deg(provider, jd_tdb)`（δ Cnc 视黄经恒为 106°＝
  巨蟹 16°，PVRN Rao，即 `normalize(δ Cnc 视黄经 − 106°)`）；
  `fixed_star_position` 的视位置核心提取为内部 `star_position_from_record`，
  原行为与错误文本不变；ζ Psc 与 δ Cnc 使用内部 BSC5 记录（HR 361：
  01h13m43.9s +07°34′31″、pm +0.144/−0.056；HR 3461：08h44m41.1s
  +18°09′15″、pm −0.018/−0.228），不进入公开的 60 颗固定恒星目录
  （既有固定恒星视图/LAP 计数与示例不变）；错误分别带 `true revati
  ayanamsa`/`true pushya ayanamsa` 上下文；不改 `AyanamsaSystem`、`Chart`，
  `--star-defined-ayanamsa` 不能表达这两个体系、未接入 LAP；真实 DE440s
  测试（J2000 约 20.044°/22.722°、±0.05°；J2000→J2100 约 1.3972°、
  ±0.02°；本命范围与 NaN 路径）验证；见
  [ADR-0508](docs/adr/0508-western-true-revati-pushya-ayanamsas.md)；
- 已实现西洋恒星黄道银心动态 ayanamsa（四个银心口径）：
  `include/qizheng/western_stars.hpp` 新增
  `galactic_center_0_sagittarius_ayanamsa_deg`（Sgr A* 视黄经 − 240°）、
  `galactic_center_0_capricorn_ayanamsa_deg`（− 270°）、
  `galactic_center_gil_brand_ayanamsa_deg`（− (210° + 90° ×
  0.3819660113)）与 `dhruva_galactic_center_ayanamsa_deg`（沿日期真赤道
  时圈极投影到黄道后 − 246.6667°，Wilhelm）；递归复用内部
  `star_position_from_record` 并新增 Sgr A* 内部记录（公开 ICRS 坐标
  RA 266.4168371°、Dec −29.0078106°、0 自行），`RecordedStarPosition`
  增加 `polar_longitude_deg`；视位置链含自行、太阳引力偏折、周年光行差、
  岁差与章动；错误带 `galactic center ayanamsa` 上下文；不改
  `AyanamsaSystem`、`Chart`、公开 60 颗目录、应用或 LAP；真实 DE440s
  测试（J2000 约 26.8422°/356.8422°/22.4653°/20.0352°、0 Cap = 0 Sag −
  30°、Gil Brand = 0 Sag − 4.37694°、百年变化 1.4020°/1.4641°、NaN
  路径）验证；银道面/银极口径未做；见
  [ADR-0509](docs/adr/0509-western-galactic-center-ayanamsas.md)；
- 已实现西洋恒星黄道银道面动态 ayanamsa（IAU 1958、2010 银极、Ardra）：
  `include/qizheng/western_stars.hpp` 新增
  `galactic_equator_iau1958_ayanamsa_deg`、`galactic_equator_ayanamsa_deg`
  与 `galactic_equator_mula_ayanamsa_deg`（只依赖 TT 儒略日、不调用星历）；
  银极取公开 ICRS 坐标（IAU 1958：RA 192.85948°、Dec +27.12825°；
  Liu/Zhu/Zhang 2010：RA 192.9029799°、Dec 27.1031092°），只做
  ICRS→日期真赤道（岁差、章动、框架偏差）→日期真黄道换算，不含周年
  光行差与太阳引力偏折；公式为银极真黄经 − 150°（再减 6°40′ 得 Ardra）；
  `src/ephemeris/reduction.hpp` 公开内部 `true_obliquity_rad`；错误带
  `galactic equator ayanamsa` 上下文；不改 `AyanamsaSystem`、`Chart`、
  应用或 LAP；测试（J2000 约 30.0194°/30.0722°/23.4056°、Mula = Galactic
  Equator − 6°40′、现代 − IAU 1958 约 0.05287°、J2000→J2100 约
  1.4094°、NaN 路径）；与 Swiss 2.10.03 同名模式差约 0.0038°（≈14″，
  章动口径差）；见
  [ADR-0510](docs/adr/0510-western-galactic-equator-ayanamsas.md)；
- 已补齐 Swiss 公开 ayanamsa 表剩余三体系：`AyanamsaSystem` 追加
  `DjwhalKhul`（J1900 锚点 360° − 333.0369024° = 26.9630976°，按 P03
  传播，名称 `Djwhal Khul`）与 `JNBhasin`（J1900 锚点 360° − 338.634444°
  = 21.365556°，按 P03 传播，名称 `J.N. Bhasin`）；`include/qizheng/
  western_stars.hpp` 新增 `true_sheoran_ayanamsa_deg(provider, jd_tdb)`
  （δ Cnc 视黄经 − 103.49264221625°，Sunil Sheoran 2017，复用 True Pushya
  内部 BSC5 记录，与 True Pushya 之差恒为 2.50735778375°；错误带
  `true sheoran ayanamsa` 上下文）；应用 `--ayanamsa-system` 接受
  `djwhal-khul`、`jn-bhasin`（及别名）；至此 Swiss 公开表 0–46 号 47 个
  预定义体系在本库均有领域入口（35 个静态 + 12 个动态）；测试（静态锚点/
  名称/J2000/对 Lahiri 差恒定；True Sheoran J2000 约 25.2306°、与 True
  Pushya 差 2.50735778375°、百年变化、NaN；应用两静态视图）与真实 LAP
  （`恒星黄道 · Djwhal Khul · 平 · 黄经偏移 28.721° · 12 锚点`、`恒星
  黄道 · J.N. Bhasin · 平 · 黄经偏移 23.124° · 12 锚点`）验证；不改既有
  体系值、视图/LAP 格式、页面或盘种；见
  [ADR-0511](docs/adr/0511-western-ayanamsa-final-three.md)；
- 已实现命名动态 ayanamsa 统一入口与整盘换算：`include/qizheng/
  western_stars.hpp` 新增 `NamedDynamicAyanamsa`（12 值：True
  Citra/Revati/Pushya/Mula/Sheoran、银心 0 Sag/0 Cap/Gil Brand/Dhruva、
  银道面 IAU 1958/2010 银极/mid-Mula）、`named_dynamic_ayanamsa_name`、
  `named_dynamic_ayanamsa_deg`（转发既有独立函数并保留错误上下文；未知
  枚举 `named dynamic ayanamsa: invalid ayanamsa`）与
  `named_dynamic_sidereal_chart`（`NamedDynamicSiderealChart`：以
  `chart.request.jd_tdb` 求 ayanamsa 与 TDB ±0.5 天速度并换算十曜黄经/
  星座/速度/逆行、上升/中天与十二宫头，`request.options.sidereal` 保持
  关闭）；内部 `convert_sidereal_chart` 同时供 Spica 与通用星定义整盘
  换算使用（行为与错误文本不变）；不改 `AyanamsaSystem`、`Chart`，未接入
  应用或 LAP；真实 DE440s 测试（12 枚举等价与整盘换算、非法枚举、NaN、
  已标记输入）；见
  [ADR-0512](docs/adr/0512-western-named-dynamic-ayanamsa-entry.md)；
- 已接入应用命名动态 ayanamsa 启动选项与只读 LAP 状态：
  `app/src/western_view_model.hpp/.cpp` 新增
  `WesternNamedDynamicSiderealChartViewModel` 与
  `make_western_named_dynamic_sidereal_chart_view_model(provider, chart,
  ayanamsa)`（`summary` 如 `恒星黄道 · True Citra 定义 · 黄经偏移 N.NNN° ·
  12 锚点`，12 条 `锚点 本命 X° 恒星 Y°`）；`WesternViewModel` 追加可选
  `named_dynamic_sidereal_chart`；`app/src/main.cpp` 新增
  `--dynamic-ayanamsa NAME`（`true-citra`、`true-revati`、`true-pushya`、
  `true-mula`、`true-sheoran`、`gc-0-sag`、`gc-0-cap`、`gil-brand`、
  `dhruva`、`gal-equ-iau1958`、`gal-equ`、`gal-equ-mula` 及下划线/名称/
  简写别名；非法名称退出码 2），本命视图初始与每次重建后构建（失败打印
  `命名动态 ayanamsa 视图失败` 并留空）；LAP 新增只读
  `state.named_dynamic_sidereal_chart`/`state.named_dynamic_sidereal_chart_list`；
  不改 `Chart`、既有视图/状态、页面、盘种或视觉；app 测试（12 枚举与领域
  对比、True Citra 与 Spica 一致、非法枚举/NaN）与真实 LAP（`恒星黄道 ·
  True Citra 定义 · 黄经偏移 24.199° · 12 锚点`、Gil Brand 22.832°、
  Galactic Equator mid-Mula 23.774°，启动 8.50–8.89 秒）验证；见
  [ADR-0513](docs/adr/0513-app-named-dynamic-ayanamsa-view-lap-state.md)；
- 已导入量天尺数据（GoodStar `life-degree-ruler.json`，CC BY 4.0）并实现
  授时历十二宫过宫、命宫与命度：`EarthlyBranch`、`palace_of_longitude`、
  `life_palace`、`life_degree`、`life_point`；命宫/命度按 GoodStar
  `methods.json` 的 `lifePalace`/`lifeDegree` 口径，星案抽样回归通过；
- 已导入 GoodStar `methods.json`（CC BY 4.0）并实现紫气：
  `qizheng::ziqi_position` 按 `ziqi` 的周期与起算常数计算授时历宿度尺位置、
  宿度与十二宫宫支；星案抽样回归通过；时间尺度为 UT1，可由
  `ut1_jd_from_civil` 从 UTC 按 ΔT 年表模型换算，IERS EOP/DUT1 尚未实现；
- 已实现最小排盘对象：`ChartRequest`/`Chart`/`build_chart` 组合七政、
  计都/罗睺/月孛/紫气与命宫命度；`JiduModel` 默认真交点并支持平均交点，
  四余口径见 ADR-0002；`ChartRequest` 显式要求 TDB、UT1 与时支；
- 已实现七政计都取月远地点流派：`JiduModel` 末尾追加 `MeanApogee`；该
  模型下计都 = 月球平均远地点（与月孛同度）、罗睺 = 计都对宫（+180°）；
  `build_chart` 接受该值，应用视图 footer 计都标签改为“月远地点”；默认
  `TrueNode`、`MeanNode` 与既有四余结果不变；不新增星历、数据、页面或
  LAP 字段；桩测试 `chart_test` 核对计都/罗睺/月孛 = kMeanApogee /
  kMeanApogee−180° / kMeanApogee 与非法枚举错误路径；见
  [ADR-0290](docs/adr/0290-qizheng-jidu-mean-apogee-model.md)；
- 已实现七政四余其余流派开关：`ChartOptions` 追加
  `bool swap_luohou_jidu = false`（为真时罗睺取基础点、计都为其对宫）
  与 `YuebeiModel { MeanApogee, TrueApogee }`（默认 `MeanApogee`；月孛
  平/真远地点，独立于 `jidu_model` 与互换开关）；`build_chart` 校验
  `YuebeiModel` 非法值并计算罗睺/计都/月孛黄经；默认 `TrueNode` +
  `swap=false` + `MeanApogee` 与 ADR-0002 一致；应用无这两个选项的界面
  控件，不改 footer/页面/LAP；桩测试 `chart_test`：互换（罗睺=kTrueNode、
  计都=kTrueNode−180°、月孛=kMeanApogee）、真月孛（月孛=kTrueApogee）、
  组合 `MeanApogee+swap+TrueApogee`、非法 `YuebeiModel(99)` 及既有测试；
  见
  [ADR-0291](docs/adr/0291-qizheng-swap-luohou-jidu-and-yuebei-models.md)；
- 已实现十二人事宫：`House`、`house_name`、`house_of`、`branch_of_house`；
  按《果老星宗》宫序自命宫逆布，宫名从 GoodStar；`ChartBodyPosition::house`
  由宫支与命宫填写；宫序见 ADR-0003；
- 已实现十二宫支主星查表：`branch_ruler(branch)` 按传统星座守护关系返回
  土、土、木、火、金、水、日、月、水、金、火、木（子至亥），无效宫支
  返回空值；应用宫支环显示“宫主+卦+宫支”（如“土坎子”）并按主星分组
  色着色；见 ADR-0058、ADR-0061 与 [docs/CHART.md](docs/CHART.md)；
- 已实现身宫与身度：`SelfPalaceModel`（默认 `Moon` 太阴为身，可选
  `HourToYou` 生时逆酉）、`SelfPoint`、`self_palace`、`self_point`；
  身度固定取太阴授时历宿度；`ChartOptions::self_palace_model`、`Chart::self`
  已接入；应用单页左侧显示命宫/命度、身宫/身度与起限，圆心显示
  命宫/身宫/起限摘要，页脚显示身法，命令行 `--self-palace`；
  口径见 ADR-0005；
- 已实现七政命身宫度摘要：新增 `BranchYinYang`、`branch_yin_yang`、
  `branch_yin_yang_name`、`PalaceDegree`、`LifeSelfSummary` 与
  `life_self_summary`；命主/身主取宫支主星（`palace_ruler`），另给
  宿度主（`degree_ruler`）与宫支阴阳；命度/身度坐标、身宫取法与恩难表
  不变；飞限阴阳判断改用同一 helper（输出不变）；只读 `Chart`、不调用
  星历；桩与真实 DE440s 测试；见
  [ADR-0195](docs/adr/0195-qizheng-life-self-summary.md)；
- 已实现七政五行生克与命宫恩用仇难：新增 `include/qizheng/wuxing.hpp`、
  `src/wuxing.cpp`、`WuXingRelation`、`WuXingRelationSet`、
  `wuxing_relation_name`、`wuxing_generates`、`wuxing_overcomes`、
  `chart_body_wuxing`、`life_palace_wuxing` 与
  `life_palace_wuxing_relations`；五曜四余五行与四余随正曜，普通十宫按
  五行生克，午宫按太阳、未宫按太阴专表；`helper_set` 与现有恩难表保持
  不变；见
  [ADR-0196](docs/adr/0196-qizheng-wuxing-life-palace-relations.md)；
- 已导入 GoodStar `dignity.json`（CC BY 4.0）并实现庙旺查表：
  `DignityState`（垣、庙、旺、乐、喜、怒；后追加殿，见 ADR-0197）、
  `DignitySet`、`dignity_set`、
  `dignity_name`；`ChartBodyPosition::dignities` 保留同宫全部匹配状态，
  不设优先级；应用十一曜表增加庙旺列；见 ADR-0006 与 DIGNITY.md；
- 已实现七政升殿（殿）状态：`DignityState` 末尾追加 `Dian`，
  `kDignityStateCount` 为 7；新增
  `dignity_set(body, palace, mansion)` 重载，按“宿度主等于本星”判定
  升殿；两参数 `dignity_set` 的六状态行为、`Chart`、应用庙旺列、LAP 与
  截图不变；GoodStar 派生表维度固定为六行；见
  [ADR-0197](docs/adr/0197-qizheng-ascend-dignity.md)；
- 已实现西洋中世纪小限（连续度数小限）：新增
  `MedievalProfectionOptions`、`MedievalProfectionResult` 与
  `medieval_profection_at`；默认以本命上升为完整度数起点、每年连续推进
  30°，返回累计位移、推进黄经/星座与按完成整年处整宫星座给出的年主；
  支持自定义起点/年长、显式顺/逆与缺上升但显式起点；不改既有整宫小限、
  `Chart`、应用界面、LAP 或截图；见
  [ADR-0198](docs/adr/0198-western-medieval-profections.md)；
- 已实现西洋中世纪小限精确相位搜索：新增
  `MedievalProfectionAspectOptions`、`MedievalProfectionAspect` 与
  `medieval_profection_aspects(chart, options)`；沿用
  `medieval_profection_at` 的连续度数推进：起点默认本命上升（或显式
  `origin_longitude_deg`），每年 30°（`Converse` 为 −30°/年）；对每颗
  本命七古典行星与合/六合/刑/拱/冲五主相位解析求
  `origin ± 30 × age ≡ planet ± exact (mod 360)`，返回
  `[0, max_age_years]` 内的全部事件，按 `age_years` 升序、年龄相同时
  按 `body`/`aspect` 枚举序；事件保存 `body`/`aspect`/`age_years`/
  `jd_tdb`（`natal + age × year_days`）/`progressed_longitude_deg`；
  `year_days` 默认 365.2422，`max_age_years` 默认 100（须 ≤10000）；
  只读取本命时刻、七古典黄经与（默认）上升点，不要求宫头/中天/速度/
  相位表/地点/地球定向，不调用星历、不修改 `Chart`、
  `medieval_profection_at`、盘种、界面或 LAP；非法选项/缺少上升/非有限
  黄经或缺古典返回错误；应用行星目标精确相位搜索视图与只读 LAP 语义
  状态由 ADR-0385 接入（不改变视觉）；桩与真实 DE440s 测试；见
  [ADR-0238](docs/adr/0238-western-medieval-profection-aspects.md)；
- 已实现西洋中世纪小限整盘旋转点列表：新增
  `MedievalProfectionPoint` 与
  `medieval_profection_points(chart, target_jd_tdb, options)`；复用
  `medieval_profection_at` 的 `shift_deg`，把本命十曜（含天王、海王、
  冥王）、上升与中天统一旋转并归一到 `[0, 360)`；结果按 `ChartPoint`
  枚举序排列共 12 项（前 10 项与 `kBodyOrder` 同序，随后上升、中天），
  每项含 `point`/`natal_longitude_deg`/`progressed_longitude_deg`；
  十曜须齐全且黄经有限、上升/中天须有限；不旋转宫头或其他虚点；不读取
  宫头/速度/黄纬/相位/地点或地球定向，不调用星历、不修改 `Chart`；
  应用整盘旋转点视图与只读 LAP 语义状态由 ADR-0383 接入（不改变视觉）；
  桩与真实 DE440s 测试；见
  [ADR-0239](docs/adr/0239-western-medieval-profection-points.md)；
- 已实现西洋中世纪小限上升/中天精确相位搜索：新增
  `MedievalProfectionAngleAspect` 与
  `medieval_profection_angle_aspects(chart, options)`；复用
  `MedievalProfectionAspectOptions`，对先上升后中天两目标解析求
  `origin ± 30 × age ≡ angle ± exact (mod 360)`，返回
  `[0, max_age_years]` 内全部事件，按年龄、`point`、`aspect` 枚举序；
  事件含 `point`/`aspect`/`age_years`/`jd_tdb`/`progressed_longitude_deg`；
  上升与中天均须有限（显式起点不豁免）；不要求七古典行星、宫头、速度、
  黄纬、相位表、地点或地球定向，不调用星历、不修改 `Chart`、既有小限
  API、盘种、界面或 LAP；应用上升/中天精确相位搜索视图与只读 LAP
  语义状态由 ADR-0384 接入（不改变视觉）；桩与真实 DE440s 测试；见
  [ADR-0240](docs/adr/0240-western-medieval-profection-angle-aspects.md)；
- 已实现西洋中世纪小限福点/精神点精确相位搜索：新增
  `MedievalProfectionLotAspect` 与
  `medieval_profection_lot_aspects(chart, options)`；复用
  `MedievalProfectionAspectOptions`；目标为 `part_of_fortune` 求得的
  福点与镜像精神点（`2×上升−福点`）；对两目标与合/六合/刑/拱/冲五主
  相位解析求 `origin ± 30 × age ≡ lot ± exact (mod 360)`，返回
  `[0, max_age_years]` 事件，按年龄、`lot`、`aspect` 枚举序；需太阳/
  月亮、上升、地球定向、真黄赤交角与地点；不要求其他行星或宫头；
  不调用星历、不修改 `Chart` 与既有小限 API；应用福点/精神点精确相位
  搜索视图与只读 LAP 语义状态由 ADR-0386 接入（不改变视觉）；桩与真实
  DE440s 测试；见
  [ADR-0243](docs/adr/0243-western-medieval-profection-lot-aspects.md)；
- 已实现西洋中世纪小限七赫尔墨斯点精确相位搜索：新增
  `medieval_profection_hermetic_lot_aspects(chart, options)`，复用
  `MedievalProfectionAspectOptions` 与 `MedievalProfectionLotAspect`；
  目标取 `hermetic_lots(chart)` 的七个点（福、精神、爱欲、必然、勇气、
  胜利、复仇），错误原样传播；对七个目标与合/六合/刑/拱/冲五主相位
  解析求 `origin ± 30 × age ≡ lot ± exact (mod 360)`，按年龄、`lot`、
  `aspect` 枚举序；需七古典行星、上升、宫头、地球定向、真黄赤交角与
  地点；不要求速度或黄纬（太阳黄纬由 `hermetic_lots` 要求）；不调用
  星历、不修改 `Chart`、既有两点接口、`hermetic_lots` 或盘种/界面/
  LAP；应用七赫尔墨斯点精确相位搜索视图与只读 LAP 语义状态由 ADR-0387
  接入（不改变视觉）；桩与真实 DE440s 测试；见
  [ADR-0244](docs/adr/0244-western-medieval-profection-hermetic-lot-aspects.md)；
- 已实现西洋宫制 Vehlow 与 Meridian：`HouseSystem` 末尾追加 `Vehlow`
  与 `Meridian`；`Vehlow` 为等宫变体，宫头 1 = 上升 − 15°、每宫 30°、
  上升点位于第一宫中间；`Meridian`（Axial Rotation）把天赤道按赤经每
  30° 等分，以 `λ=atan2(sinα, cosα·cosε)` 投影到黄道，宫头 10 为中天、
  宫头 1 为赤道上升点，不依赖地理纬度；两者在 89°N 可计算；
  `app/src/western_view_model.cpp` 仅补名称映射，界面选择器、LAP 与
  截图不变；见
  [ADR-0241](docs/adr/0241-western-vehlow-meridian-house-systems.md)；
- 已实现西洋宫制 Pullen SD 与 Pullen SR：`HouseSystem` 末尾追加
  `PullenSD` 与 `PullenSR`；两套宫制在上升/天底的黄道象限内按较小象限
  压缩、较大象限扩张分配三宫宽；SD 用 `n=(90-q)/4`、`x=(q-30)/2` 得
  `x+n,x,x+n` 与 `x+3n,x+4n,x+3n`，`q<30°` 时压缩改用 `q/2,0,q/2`；
  SR 数值解 `q·r³(2+r)/(2r+1)=180°-q` 后用 `rx,x,rx` 与
  `xr³,xr⁴,xr³`；宫头 1/4/7/10 仍为上升/天底/下降/中天；上升/天底/
  下降/中天不按黄道顺序时返回错误；测试以等宫退化、宫宽不变量与 89°N
  核对；`app/src/western_view_model.cpp` 仅补名称映射，界面选择器、LAP
  与截图不变；见
  [ADR-0242](docs/adr/0242-western-pullen-sinusoidal-house-systems.md)；
- 已导入 GoodStar `life-helpers.json`（CC BY 4.0）并实现恩、难查表：
  `HelperKind`（恩、难）、`HelperSet`、`helper_set`、`helper_name`；
  七政直接查表，四余随正曜继承（水→孛、木→炁、火→罗、土→计）；
  原表未列关系返回空集，不实现数据中没有的“用、仇”；见 ADR-0007 与
  HELPERS.md；
- 已导入 GoodStar `limits.json`（CC BY 4.0）并实现大限起岁与宫段年数：
  `LimitStart`、`limit_start`、`limit_years`、`kLimitHouseOrder`；
  并追加 `LimitRange`、`limit_ranges` 生成含命宫的十二段虚岁区间；
  `Chart::limit` 保存起岁；应用圆心显示“起限 X 岁”，宫位环外显示十二宫
  大限起岁环与虚岁年格细刻度，可选择当前流年虚岁并高亮所在大限宫段
  与年格；见 ADR-0008、ADR-0021、ADR-0025、ADR-0026、ADR-0027 与
  [docs/LIMITS.md](docs/LIMITS.md)；
  用《郑氏星案》印刷命度复算 39 张，31 张相符、8 张差一岁；
- 已导入 GoodStar `huayao.json`（CC BY 4.0）并实现化曜；同时导入
  `shensha.json`。新增 `HeavenlyStem`、`WuXing`、
  `nayin_element`（内部用 tyme4cpp 六十甲子纳音）、`HuayaoInput`、
  `HuayaoResult`、`ChartBodySet` 与 `huayao`；18 年干化曜、24 表、
  4 规则，多星“木孛”保留为两颗；`Chart` 尚未接入化曜；应用整页右侧
  显示显式年柱/月支下的十八化曜、其余二十四表与四规则；见 ADR-0009、
  ADR-0012、ADR-0022 与 HUAYAO.md；
- 已导入 GoodStar `shensha.json`（CC BY 4.0）并实现 99 张表与七条规则：
  `ShenshaValue`、`ShenshaResult`、`ShenshaPlacement`、`Trigram`、
  `sixty_cycle_index`、`shensha_palaces`、`shensha_stem_ranges`、
  `shensha`、`GuaqiInput`、`GuaqiResult` 与 `guaqi`；十二长生、隔角、
  四煞宫度、干神起止宿度、
  空亡、孤虚由 `shensha` 返回；卦气由独立 `guaqi` 计算，需要显式昼/夜生
  与太阳/太阴宫（按《张果星宗》卷 568 算例的逆数口径）；神煞不进入 `Chart`；
  应用整页左侧显示显式年柱/月支/时支下的空亡/孤虚/四煞、十二长生、
  隔角与干神起止宿度（十二段起止宿度），全部 99 表、十二长生阶段与
  空亡/孤虚按落宫归组显示于盘圈神煞环（按宫支自适应字号，无重叠，
  同宫多煞并排）；应用也显示卦气一行
  （日月宫取自命盘，“昼夜（卦气）”由面板输入）；说明合并为两行；
  见 ADR-0010/ADR-0011/ADR-0012/ADR-0014/ADR-0023/ADR-0024/ADR-0028/
  ADR-0055/ADR-0056 与 SHENSHA.md；
- 已导入 GoodStar `styles.json`（CC BY 4.0，144 个命名星格与 7 组参数化
  条目）并实现 144 条明确星格，另将参数化 7 组展开为 244 个实例
  （日月拱夹十二人事宫 24 个；日月拱夹某星/某主 24 个，吉 14、忌 10；
  日月拱夹某神煞 48 个，吉 18、忌 30；
  命入某宫 11 个、身居某宫 11 个，命主/身主取命宫/身宫宫支主星；
  财田官福妻嗣宫主守/入宫 67 个，名称按 Java 别名与《十二宫定格》；
  财田官福妻嗣失躔垣/星殿垣 24 个，吉 12、忌 12；命临/身临神煞 35 个，
  吉 13、忌 22；共 388 个可命中项）：新增
  `StarPatternMatch`、`StarPatternContext`
  与 `star_patterns(chart, context)`；按星曜宫支、明确宿度（日躔/月躔等）、
  日月黄经月相、年干/年支神煞、月支/时支斗杓神煞、命/身宫、人事宫及
  显式月支/昼夜/时支判定，
  固定顺序返回标准名
  与规则摘要；
  第二批 14 条由 ADR-0074、第三批 8 条由 ADR-0077、第四批 9 条由
  ADR-0079、身居闲极 1 条由 ADR-0080、第五批 4 条由 ADR-0082 扩充；
  第六批 5 条由 ADR-0083 扩充；
  第七批 5 条由 ADR-0084 扩充；
  第八批 4 条由 ADR-0087 扩充；
  第九批 3 条由 ADR-0088 扩充；
  第十批 3 条由 ADR-0089 扩充；
  第十一批 3 条由 ADR-0094 扩充；
  第十二批 3 条由 ADR-0096 扩充；
  第十三批 2 条由 ADR-0097 扩充；
  第十四批 2 条由 ADR-0098 扩充；
  第十五批 3 条由 ADR-0099 扩充；
  第十六批 3 条由 ADR-0100 扩充；
  第十七批 3 条由 ADR-0101 扩充；
  第十八批 3 条由 ADR-0102 扩充；
  第十九批 3 条由 ADR-0103 扩充；
  第二十批 3 条由 ADR-0104 扩充；
  第二十一批 3 条由 ADR-0106 扩充；
  第二十二批 3 条由 ADR-0107 扩充；
  第二十三批 3 条由 ADR-0108 扩充；
  第二十四批 2 条由 ADR-0109 扩充；
  第二十五批 3 条由 ADR-0110 扩充；
  第二十六批 2 条由 ADR-0111 扩充；
  第二十七批 2 条由 ADR-0112 扩充；
  第二十八批 2 条由 ADR-0113 扩充；
  第二十九批 2 条由 ADR-0114 扩充；
  参数化第一组 24 个实例由 ADR-0115 追加；
  第一组某星/某主变体 24 个实例由 ADR-0121 追加；
  命主星与身主星入宫 22 个实例由 ADR-0116 追加；
  财田官福妻嗣宫主守/入宫 67 个实例由 ADR-0117 追加；
  命临/身临神煞 35 个实例由 ADR-0118 追加；
  日月拱夹某神煞 48 个实例由 ADR-0119 追加；
  财田官福妻嗣失躔垣/星殿垣 24 个实例由 ADR-0120 追加；
  仍不判断命/身度强弱、神煞组合、相位、用神或庙旺加权，
  也不计算强弱/轻重；
  星格吉/忌/未分按来源篇名标注，盘圈与左栏摘要按绿/红/
  正文着色，LAP 新增 `state.star_pattern_natures` 与
  `state.star_pattern_summary`；应用分组摘要与盘圈星格外环由
  ADR-0053/ADR-0057/ADR-0090 接入；见 ADR-0052、ADR-0053、ADR-0057、
  ADR-0074、ADR-0075、ADR-0077、ADR-0079、ADR-0080、ADR-0082、
  ADR-0083、ADR-0084、ADR-0087、ADR-0088、ADR-0089、ADR-0090、ADR-0094、
  ADR-0096、ADR-0097、ADR-0098、ADR-0099、ADR-0100、ADR-0101、ADR-0102、ADR-0103、ADR-0104、ADR-0106、ADR-0107、ADR-0108、ADR-0109、ADR-0110、ADR-0111、ADR-0112、ADR-0113、ADR-0114、ADR-0115、ADR-0116、ADR-0117、ADR-0118、ADR-0119、ADR-0120、ADR-0121 与
  [docs/STAR_PATTERNS.md](docs/STAR_PATTERNS.md)；
- 已实现四柱与节气月历法层：`Pillar`、`FourPillars`、
  `FourPillarsOptions`、`LateZiRule`、`pillar_name` 与 `four_pillars`；
  输入为不带时区的地方民用时，年柱以立春、月柱以十二节（非中气）为界，
  晚子时支持 NextDay（默认）与 SameDay 两种规则；内部用 tyme4cpp 的节气
  （北京时间口径）与干支/四柱算法，公共头不暴露 tyme 类型；支持年份
  2..3000，`qizheng.four_pillars` 测试覆盖公开命例、2025 立春/惊蛰边界、
  独立 JDN 日柱/时柱循环与非法输入；应用接入由 ADR-0020 完成，四柱用时
  留空时仍使用显式年/月/时柱；见 ADR-0019 与 [docs/SIZHU.md](docs/SIZHU.md)；
- 已实现可选 `app/`：libliui Wayland 窗口与七政四余、西洋占星、太阳返照、
  太阴返照、流年、推运、组合盘、关系盘、太阳弧角、比较盘十个盘种；Xun 只承载一个 `qizheng.shell` 自定义叶子；顶部 40px 栏用
  `MenuButton` + `Menu` 切换盘种，当前项带选中标记，点击菜单外或 `Esc`
  关闭；右侧“时间/地点”“第二盘”与“参考地点”`Button` 分别打开第一盘
  固定输入面板、第二盘输入浮层与组合盘宫头/参考地点面板。每个盘种仍是
  1640×900 基准的单一整页浅色盘面，页面区域变化时等比缩放，不增加
  显示模式或主题切换。七政四余页的圆环按实际宫界、宿界
  与度数排布，二十八宿带内外缘各有一圈按实际黄经的 1°/5° 刻度，命度/身度
  与十一曜表的宿名带度主（如“参水”“氐土”），宫支环显示“宫主+卦+宫支”（如“土坎子”“金兑酉”），
  其外另有十二星座中文名内圈（中心 0.260R，子=水瓶……亥=双鱼，见 ADR-0105），圆心为命宫/身宫/
  起限摘要，宫位环外是十二宫大限起岁环
  及虚岁年格细刻度；未选流年且当前虚岁落在大限区间内时默认按当前
  虚岁高亮所在大限宫段与年格，选择流年虚岁后改按所选虚岁并让圆心
  追加“大限 宫名”与“流年 年柱 · N 岁”（排成五行）；
  真实 DE440s 排盘、命/身、
  十一曜表（含庙旺）、方向键切换时支/身宫法、`[`/`]` 与 `,`/`.` 的应用内
  步进年柱/月支、面板年/月/时步进按钮、显式 TDB/UT1、`--utc`/`--ut1`
  民用时刻、干支下拉选择器、七政/西洋/比较盘星曜点选提示、七政/西洋/比较盘星名标签、
  西洋与比较盘中心摘要提示、七政左栏今日日期/当前虚岁行、
  中心提示当前年柱/农历月日及当前限、
  七政未选流年时默认当前虚岁高亮、
  星格外环、神煞环、流年神煞环、大限起岁环、大限年格行限、大限公历年份、
  飞限、童限、当前虚岁月限与年格年柱/小限、宿带宿名/度主双行、
  中心提示 UT1 日期与农历日期、
  二十八宿带与
  十二宫环标签与中心摘要、西洋/比较盘星座带与宫位环、升/顶标记、中心摘要与相位线
  点击提示、比较盘两列盘内相位文本表、星盘/四柱
  时刻滚轮日/时步进、输入面板“当前”虚岁按钮、时支参数与 PNG
  快照；左侧显示命身（含今日公历、农历日期与当前虚岁）、图例、神煞规则（六条）、分组星格摘要、卦气与说明，
  盘圈另有星格外环，右侧显示十一曜、十八化曜（三列）、
  其余二十四表（六列四行）、四规则与快捷键，四凶行用危险色。流年页
  顶部另有“流年搜索”按钮，推运页顶部另有“推运搜索”、太阳弧页顶部另有
  “太阳弧搜索”按钮，打开共用的 540×560 日期范围搜索面板；其他盘种
  页面仍只有四个按钮。
  西洋本命盘页显示按上升点定向的圆盘、
  十曜、十二宫宫头与宫名（命宫、财帛、兄弟……）、单轮与双轮盘的卦＋宫支＋
  宫主行（如“巽辰金”）、盘内“升/顶”标记、福点（双轮含第二盘）、
  全部主要相位与说明；
  太阳/太阴返照页复用其布局；
  流年页以本命盘为参照系画内圈本命、外圈流年双轮与流年→本命相位；
  左表三列并列本命/流年宫头，流年块含流年上升/中天，右侧流年十曜并列
  本命/流年宫位，相位表合并跨盘与流年自身相位；推运页是次限推运双轮盘：
  内圈本命、外圈
  推运，宫头/上升/中天仍按推运时刻与本命地点/宫制重算，中心含推运自身与
  推运→本命相位，左侧“推运”块显示本命/目标/推运 UT1 与年龄；组合盘页
  复用单轮布局，圆盘/宫头/
  角度/十曜/相位为两盘合成结果（速度“—”），左侧“组合”块列出第一/第二
  盘 UT1 与地点；顶部“第二盘”按钮打开独立 540×310 面板，可填写第二盘
  时刻（UTC/UT1）与经纬度，留空沿用第一盘、清空恢复沿用，显式覆盖值独立
  保存；也可由 `--partner-utc`/`--partner-ut1`（或成对的 `--partner-jd-tdb`/
  `--partner-jd-ut1`）与 `--partner-latitude`/`--partner-longitude` 启动选项
  提供初始覆盖值；未覆盖的时刻/坐标随第一盘当前值变化，共用宫制。
  顶部“参考地点”面板（540×310）可把组合盘宫头从中点法切换为参考地点法
  并填写独立第三地点，或用“取第一盘地点/取第二盘地点”预设填入；设置
  独立保存，第一盘宫制变化后按新宫制重建；组合盘页副标题与“组合”说明
  行标出当前方法。
  关系盘页复用双轮圆盘：内圈第一盘、外圈第二盘，圆盘宫头取第一盘，中心画
  第一盘→第二盘跨盘相位；圆盘上浅灰线第一盘宫头、细蓝线叠加第二盘宫头
  （ADR-0046）；右侧“关系十曜”列出双方星座度数与互落对方宫位，
  “跨盘相位”列出跨盘主要相位；左上并列两盘上升/中天（一/二），左栏
  “两盘十二宫宫头”三列表格并列两盘宫头；左栏“关系”块列出两盘 UT1 与
  地点；组合盘与关系盘共用第二盘面板与覆盖值，修改第二盘后面板只重建
  这两页。
  太阳弧角页复用双轮圆盘：内圈本命、外圈方向十曜，星座、宫头、上升/中天
  与宫数取本命盘，中心只画方向→本命相位；左栏“太阳弧”块显示本命/目标/
  推进 UT1、年龄与太阳弧，右侧“太阳弧十曜”（速度“—”、本命宫位）与
  “太阳弧相位”；目标早于本命时显示不可用。
  各盘共用的星盘时刻、地点与西洋宫制由启动参数或“时间/地点”面板配置；面板有星盘时刻（UTC/UT1）、
  四柱用时（北京时间口径）、显式年柱、月支、时支、经纬度、流年虚岁（右侧“当前”按钮）、返照目标时刻、流年/推运/太阳弧
  共享目标时刻、Placidus/整宫制与昼夜（卦气）。星盘时刻留空保持
  当前 TDB/UT1，四柱用时留空沿用显式年/月/时柱；四柱用时留空时，
  可直接输入有效六十甲子年柱与十二支月支/时支（中文或拼音），留空沿用当前值，
  四柱用时非空时忽略直接输入；填写四柱用时后按
  ADR-0019 推算四柱并驱动七政年/月/时柱，页头显示完整四柱，年/月/时柱
  快捷键暂停而 ↑/↓ 身法仍可用；清空后派生柱保留为显式输入并恢复快捷键。
  星盘时刻与四柱用时独立；应用后重建七政、西洋本命、太阳/太阴返照、
  流年、推运、太阳弧、组合盘与关系盘视图并更新页脚/页头，校验错误留在面板；昼夜默认昼生，只影响卦气；流年
  虚岁为空时不标流年，有效时按当前大限区间校验后标大限宫段、年格与推得
  年柱，时支改变时清除；返照目标为空取下一返照（太阳约 365.24 天、太阴
  约 27.32 天），非空按目标前后 30 天查找；流年虚岁右侧“当前”按钮可按
  当前本地年份与“星盘时刻”年份填入草稿（仍需应用；无民用日期时报错）；
  目标时刻为空取星盘时刻，
  流年盘按该时刻计算流年十曜，推运盘以该时刻为目标日期（年龄 0、推运盘
  等于本命盘），太阳弧盘以该时刻为太阳弧目标（弧 0、方向等于本命）；
  目标早于本命时推运按逆向次限计算（ADR-0044）、太阳弧页面不可用。面板是
  浮层而非显示模式；打开时接管键盘（Tab/Shift+Tab 切换
  十个文本字段、回车应用、Esc 或外部点击取消），与盘种菜单互斥。默认
  窗口 1620×880，最小 1280×720；页面坐标、字号与线宽在 `page.*`
  手动换算，顶部菜单在窗口坐标独立绘制。应用测试
  `qizheng.app` 无头验证单页外壳、视口适配、七政键盘映射与摘要、西洋
  本命、太阳/太阴返照、流年、推运、太阳弧、组合盘、关系盘与比较盘视图、十二宫
  起岁文本、十项菜单标签/选中标志、按钮打开、菜单项选择、
  `Esc` 与菜单外关闭；另核对 `parse_chart_input` 与输入面板的预填、字段聚焦、文本
  编辑、Tab/Shift+Tab、基准/宫制/昼夜分段、星盘/四柱时刻滚轮日/时步进、
  年柱两步菜单与月支/时支菜单、选择器禁用与菜单关闭、七政/西洋星曜
  圆点点选提示（含双轮内外圈与比较盘双列）与七政星名标签、星格外环、
  神煞环、流年神煞环、大限起岁环、大限年格行限、二十八宿带、十二宫环
  标签与中心摘要提示、西洋与比较盘星座带/宫位环、升/顶标记、中心摘要与相位线
  提示、
  四柱用时解析/四柱摘要/锁定标记、
  显式年柱/月支/时支的中文与拼音解析、无效六十甲子/月支/时支错误、四柱用时优先、
  卦气昼夜与 `guaqi_text`、神煞 99 表数量与关键索引/取值、盘圈神煞环
  的落宫分组、同宫顺序与每宫十二长生/空亡/孤虚标签、星格外环与左栏摘要、
  十二长生/隔角/干神起止宿度格式化文本、
  农历日期转换（2025-11-21 → 农历乙巳年十月初二、2023-03-22 闰二月初一）、
  中心提示的 UT1 日期与农历日期、
  当前虚岁月限（固定本地日期 2026-12-26：流年 2 岁月限午、15 岁为空）、
  当前日期字段与“今日 公历 · 农历 · 虚岁”行（固定 2026-12-26 →
  2026-12-26 / 农历丙午年十一月十八 / 年柱丙午 / 农历月日十一月十八 /
  虚岁 2；当前虚岁 2 的童限、小限、月限、飞限；“未选流年”或流年 15
  时中心提示追加“当前 丙午年 · 2 岁 · 农历十一月十八”当前块，流年 2
  时不重复；固定 2026-02-10 年柱丙午而农历乙巳年十二月廿三；未传当前
  日期时为空）、
  `limit_ring_age_angle` 的年龄角度/越界检查、
  `limit_highlight_age` 未选流年时取当前虚岁、选流年时取所选虚岁、
  无当前日期或当前虚岁越界时为空、
  `qizheng_limit_year_tip_at` 的 5.5/15.5/25.5 岁年格行限文本、圆心/空白
  未命中与外壳清空、大限起岁/年格提示的出生年换算与公历年份范围、
  年格的活动年柱/童限/小限/飞限、
  `western_angle_tip_at`/`western_comparison_angle_tip_at` 的升/中天与
  内缘圆点命中、比较盘前缀、空白未命中与外壳清空、
  `western_center_tip_at`/`western_comparison_center_tip_at` 的中心摘要、
  `0.20R` 与空白未命中、比较盘前缀与外壳清空、
  `western_aspect_tip_at`/`western_comparison_aspect_tip_at` 的单轮本命、
  流年跨盘、推运自身/跨盘、太阳弧、关系盘跨盘与比较盘双列相位线文本、
  `0.40R` 外未命中与外壳清空、
  比较盘两盘 `aspects` 文本与其本命视图一致、
  输入面板“当前”按钮按“星盘时刻”草稿/已提交民用时刻与当前本地年份
  填流年虚岁草稿、聚焦与无民用日期报错、
 流年虚岁解析/视图校验与年柱推导（甲子年 1/15/100 → 甲子/戊寅/癸卯）、
  飞限宫（1/15/25/81/95/96/100 岁）、
  童限宫（1/5/15 岁）、
  大限宫推导与半岁边界（25/95/96 岁 → 福德/兄弟/财帛）、
  应用/回车、取消、`Esc`、外部点击与菜单互斥；真实窗口快照已检查；
  `--agency SOCKET` 可启用 libliui LAP host/World/CanvasAgency，提供语义
  观察、`render.snapshot`、`input.inject`、
  盘种菜单动作、时间/地点面板对象/动作（含 `input.local_time`、
  `input.year_pillar`、`input.month_branch`、`input.hour_branch`、
  `input.*.pick`、`input.picker.*`、`state.input_picker`、
  `state.wheel_tip`、
  `input.flow_age`、`state.four_pillars*`、`state.flow_age`/
  `state.flow_year`、`state.flow_limit_house`、`state.flow_child_limit`、
  `state.flow_small_limit`、`state.flow_month_limit`、`state.flow_fly_limit`、
  `state.current_date`/`state.current_lunar`/
  `state.current_year_pillar`/`state.current_lunar_month_day`、
  `state.current_age`/`state.current_limits`、
  `input.return_target`、
  `state.return_target_text`、`state.solar_return`/`state.lunar_return`、
  `input.target_time`、`state.target_time_text`、`state.transit`/
  `state.progression`、`state.composite`、`state.relationship`、
  `state.comparison`/`state.comparison_aspects`、
  `chart_menu.progression`/`chart_menu.composite`/
  `chart_menu.relationship`、`topbar.partner`、`partner_input.*`、
  `state.partner_open`、`state.partner_input_focus`/
  `state.partner_input_error`、`state.partner_time_text`/
  `state.partner_time_basis`/`state.partner_time_jd_override`、
  `state.partner_latitude`/`state.partner_longitude`）
  与 `chart.set_kind` 命令，真实输入与命令驱动同一
  界面状态机；
  详见 [docs/APP.md](docs/APP.md) 与 [docs/LAP.md](docs/LAP.md)；
- 已实现西洋占星共享基础：`GeoLocation`、`EarthOrientation`、
  `earth_orientation`、`local_apparent_sidereal_time_deg`、
  `tt_jd_from_tdb`、`ut1_jd_from_tdb`、`western::angles` 与
  `western::house_cusps`
  （Placidus、整宫制、Porphyry、Equal、Alcabitius、Campanus、
  Regiomontanus、Koch、Equal(MC)、Morinus、Topocentric、Vehlow、Meridian、
  Pullen SD、Pullen SR、Sripati、Krusinski、Savard-A、Carter Poli-Equatorial、
  APC、Natural Gradient、Horizontal、Sunshine（Treindl）、Sunshine（Makransky）二十四种宫制（Sunshine 需五参太阳赤纬重载，build_chart 已自动求太阳视赤纬，ADR-0515；宫头入相/出相 provider 重载与固定恒星宫头相位已由 ADR-0516 支持；Makransky 替代解由 ADR-0517 提供）；另有高奎林 36 扇区领域 API
  （ADR-0287，1=上升/10=中天/19=下降/28=天底，每象限 Placidus 半弧
  九分，非 `HouseSystem`；ADR-0298 追加正区/中性区分区与盘级统计；应用
  高奎林 36 扇区视图与只读 LAP 语义状态由 ADR-0347 接入，不改变视觉）；
  应用输入面板目前仍只提供 Placidus/整宫制，但 `--house-system` 已接受全部 24 种（ADR-0518））；
  天王/海王/冥王视位置参照已加入
  `qizheng.jpl`；测试见 `qizheng.western` 与
  [docs/WESTERN.md](docs/WESTERN.md)；
- 已实现西洋本命盘领域：十曜（日、月、水、金、火、木、土、天王、海王、
  冥王）视位置、±0.5 天中心差分速度与逆行、热带星座/度数、主相位与
  可选次相位、`AspectOrbs`、宫头到落宫、`ChartRequest`/`Chart`/`build_chart`；
  测试见 `qizheng.western`；见 [docs/WESTERN.md](docs/WESTERN.md)；
- 已实现西洋重置盘领域：新增
  `build_relocation_chart(provider, natal, new_location)`；复制本命请求的
  TDB/UT1/TT 与 `ChartOptions`，仅替换地点并调用 `build_chart`；
  星体位置/速度与相位由同一 provider/时刻重建，上升/中天/宫头与落宫
  按新地点重算；不修改本命盘；非法地点、provider 失败或极区宫制排盘
  失败返回错误；不修改盘种、界面或 LAP；应用重置盘视图与只读 LAP 语义
  状态由 ADR-0402 接入（不改变视觉）；见
  [ADR-0176](docs/adr/0176-western-relocation-chart.md)；
- 已实现西洋戴维森时空盘领域：新增 `qizheng/davison.hpp`、
  `src/ephemeris/davison.cpp`（加入 `qizheng_ephemeris` 目标）、
  `DavisonBirth`、`DavisonOptions` 与
  `build_davison_chart(provider, first, second, options)`；双方取显式
  UT1 时间中点，由新增 `tt_jd_from_ut1`/`tdb_jd_from_ut1` 反算 TT/TDB；
  空间取纬度算术平均与经度较短弧平均（恰 180° 取归一化算术平均）；
  按 `DavisonOptions::chart_options` 调用 `build_chart` 重建真实中点
  星盘；仅用双方 UT1 与地点，不读取各自 TDB/TT 或 `ChartOptions`；
  非法 UT1/地点、时间反算失败、provider 失败或极区宫制排盘失败返回错误；
  不修改 `Chart`、组合盘、关系盘、盘种、界面或 LAP；应用戴维森时空盘视图
  与只读 LAP 语义状态由 ADR-0400 接入（不改变视觉）；见
  [ADR-0177](docs/adr/0177-western-davison-chart.md)；
- 已实现西洋马盘（Marks chart）领域：新增
  `build_marks_chart(provider, natal, relationship, options)`；只取一方
  本命与戴维森关系盘的 `request.jd_ut1` 与 `location`，再做一次戴维森
  中点（时间 UT1 平均、纬度算术平均、经度较短弧平均），按
  `options.chart_options` 重建真实星盘；两方各调用一次得到各自马盘；
  不读取其他时刻字段或各自 `ChartOptions`；不修改 `Chart`、组合盘、
  关系盘、盘种、界面或 LAP；应用马盘视图与只读 LAP 语义状态由 ADR-0401
  接入（不改变视觉）；见
  [ADR-0181](docs/adr/0181-western-marks-chart.md)；
- 已实现西洋相位扩展与可选容许度：`AspectKind` 保留原有五项并在末尾
  追加半六合 30°、半刑 45°、五分相 72°、补八分相 135°、补五分相 144°、
  梅花相 150°；`AspectOrbs` 新增六个默认空的
  `std::optional<double>` 字段（半六合/半刑/五分相/补八分相/补五分相/
  梅花相），赋值有限且非负后参与匹配；`build_chart`、流年/推运/太阳弧/
  关系/组合的相位匹配与命中优先规则随之支持次相位。流年、次限推运、
  太阳弧的精确相位搜索选项（`TransitSearchOptions`/*
  `ProgressionSearchOptions`/`SolarArcSearchOptions`）各增加
  `aspect_orbs`，默认仍只搜索主相位；给定次相位容许度后将其加入精确
  搜索目标，不按该值截断事件。默认相位集合、应用界面、LAP 与截图不变；
  见 [ADR-0156](docs/adr/0156-western-secondary-aspects.md)；
- 已实现西洋星体容许度与入相/出相分析：将 `AspectApplication`（Applying/
  Separating/Neither）提升为公共枚举并新增 `aspect_application_name`；
  新增 `OrbCombination`、`PhasedAspectOptions`、`PhasedAspect`、
  `PhasedAspectSet` 与 `phased_aspects`；默认 Lilly 七政容许度
  `{15,12,7,7,8,9,9,0,0,0}`，按星体 moiety（默认）或 sum 组合五大
  主相位，依双方当前速度判入相/出相；不读取 `Chart::aspects`、不要求
  宫头/黄纬/角度/地点，不调用星历、不修改 `Chart`、既有相位表、盘种、
  界面或 LAP；应用星体容许度与入相/出相视图与只读 LAP 语义状态由
  ADR-0403 接入（不改变视觉）；不包含次相位星体容许度、按相位分层、
  orb 等级、三王默认容许度或页面；见
  [ADR-0200](docs/adr/0200-western-phased-aspects-body-orbs.md)；
- 已实现西洋占星地理线领域：新增 `AstrocartographyLineKind`、
  `astrocartography_line_kind_name`、`AstrocartographyOptions`、
  `AstrocartographyBody`、`AstrocartographyLine`、
  `AstrocartographySet` 与 `astrocartography`；由十曜视黄经/黄纬与
  真黄赤交角求日期真赤道视赤经/赤纬，以 GAST 求中天/天底经度
  `RA - GAST`/`RA + 180 - GAST`，并以
  `cos H = -tan φ tan δ` 求上升/下降线；默认纬度上限 89°、步长 1°，
  MC/IC 全采样、AC/DC 按 `90 - |δ|` 极圈截断，固定 40 条线，经度输出
  `(-180, 180]`；不读取宫头、上升/中天、地点、速度、GMST 或相位，
  不调用星历、不修改 `Chart`、既有相位表、盘种、界面或 LAP；不包含
  城市沿线、Parans、地方空间线、地图投影或页面；见
  [ADR-0201](docs/adr/0201-western-astrocartography-lines.md)；
- 已实现地理线地点最近距离：新增 `AstrocartographyProximity`、
  `AstrocartographyProximitySet` 与
  `astrocartography_proximities(chart, places, options)`；对调用方
  提供的 `GeoLocation` 列表，在 `astrocartography` 生成的固定 40 条
  采样线（空线跳过、单点线按点）上以单位向量投影求点到球面短弧的
  最近点，返回距离、最近点、星体/角点、`line_index` 与 `segment_index`；
  并列保留 `lines` 顺序先者；地点纬度须在 `(-90, 90)`、经度有限，
  空列表仍校验 `chart`/`options`；不读取城市名、不导入城市库、不依赖
  地图投影（通用投影另见 ADR-0257），不调用星历、不修改 `Chart`、
  既有占星地理线/地方空间线/Parans、盘种、界面或 LAP；桩与真实 DE440s
  测试；见
  [ADR-0253](docs/adr/0253-western-astrocartography-place-proximities.md)；
- 已实现 ACG 本地成角时间窗：新增 `AstrocartographyTimingOptions`
  （`orb_deg=1.0`、`scan_step_days=0.02`）、`AstrocartographyTimeWindow`
  （body/angle/exact/start/end）与 `AstrocartographyTimeWindowSet`，以及
  `astrocartography_time_windows(provider, location, start_jd_tdb,
  end_jd_tdb, options)`；声明在 `qizheng/western.hpp`，实现位于
  `src/ephemeris/acg_timing.cpp`（`qizheng_ephemeris`，需 TDB↔UT1/TT 与
  `earth_orientation`）；每刻由 provider 视黄经/黄纬（含黄纬）求日期
  真赤道 RA/δ，中天/天底为地方时角 0°/180°、上升/下降为几何高度 0°
  升/落穿越（不修正折射）；按步长扫描 + 60 次二分求精确时刻，角距
  （中天/天底时角绝对值、上升/下降高度绝对值）倍增试探 + 50 次二分
  求 `orb_deg` 边界并裁剪到请求范围（`orb=0` 零宽）；`windows` 按
  `kBodyOrder`、精确时刻、角点枚举排序；需要地点经度有限、纬度
  (-90,90)、起止有限且 end>start、`orb` ∈ [0,90)、步长 >0、每星体采样
  ≤50000；不读 `Chart`/宫头/相位/速度/城市库、不修改既有对象、界面或
  LAP；新增 CTest `qizheng.acg_timing`（`tests/acg_timing_test.cpp`，
  线性桩 provider 独立重算、0.002 天细扫描计数、边界、零容许度与错误
  路径）与真实 DE440s 1 天窗口测试；见
  [ADR-0299](docs/adr/0299-western-astrocartography-time-windows.md)；
- 已实现地图投影领域：新增 `MapProjection`（Equirectangular/Mercator）、
  `MapViewport`、`MapPoint`、`map_projection_name`、`project_map_point`
  与 `project_map_path`（`include/qizheng/map_projection.hpp`、
  `src/map_projection.cpp`，加入 `qizheng_core`）；`MapPoint` 的 x 向东、
  y 向南，视口内为 [0,1]；经度按 360° 周期归一到视口，纬度不环绕；
  等距圆柱线性、墨卡托用 `asinh(tan φ)`；折线相邻点经度差超过 180° 时
  调整 ±360° 使跨日界线连续；非法枚举/视口/坐标显式报错；不包含城市库/
  名称、地图底图、椭球、瓦片或页面/LAP，不修改 `Chart`、既有 ACG/地方
  空间线/Parans、盘种、界面或 LAP；桩与真实 DE440s 测试；见
  [ADR-0257](docs/adr/0257-map-projection.md)；
- 已实现西洋地方空间线：新增 `LocalSpaceOptions`、`LocalSpaceLine`、
  `LocalSpaceSet` 与 `local_space_lines`；由十曜视黄经/黄纬与真黄赤
  交角求日期真赤道 RA/δ，以 GAST 与出生地点求方位角/高度，再沿方位角
  采样球面大圆；默认整圈 360°、步长 1°，也可显式取 180° 射线到对跖点；
  高度用 `atan2(up, 水平分量)`、方位严格归一到 `[0, 360)`；球面模型，
  不处理椭球、地图投影或城市沿线；不要求宫头、上升/中天、速度、相位
  或 GMST，不调用星历、不修改 `Chart`、既有占星地理线、盘种、界面或
  LAP；不包含 Parans、恒星/虚点/中点地方空间线或页面；桩与真实 DE440s
  测试；见
  [ADR-0213](docs/adr/0213-western-local-space-lines.md)；
- 已实现西洋 Parans（同时成角）：新增 `ParanOptions`、`Paran`、
  `ParanSet` 与 `parans`；由十曜 RA/δ 与 GAST 求本命时刻地平角×子午角
  和地平角×地平角的地图交点；事件按 `Body` 枚举顺序规范为
  `first_body < second_body`，至少一个角型为上升/下降，结果按纬度、
  经度、星体与角型排序；默认纬度上限 89°；跳过相同/对跖星体、天球极
  与地平体恰在子午圈的退化情形；不读取地点、上升/中天、宫头、速度或
  GMST，不调用星历、不修改 `Chart`、既有占星地理线、盘种、界面或 LAP；
  不包含城市沿线、地图投影、出生地邻域筛选或页面（与经度无关的
  Parans 纬度带后由 ADR-0261 的 `paran_latitude_bands` 提供）；桩与
  真实 DE440s 测试；见
  [ADR-0214](docs/adr/0214-western-parans.md)；
- 已实现西洋辅助点（宿命点、反宿命点、东升点与西降点）：新增
  `AuxiliaryPointKind`、`AuxiliaryPointPosition`、`AuxiliaryPointSet`、
  `auxiliary_points` 与 `auxiliary_point_name`；由 `gast_deg` 与地点
  求地方视恒星时，东升点取 `angles(..., 0°)` 的上升点，西降点为其
  180° 对点；宿命点用赤道直角坐标 `K × N` 求主垂圈与黄道交点并选
  `R·E < 0` 的西侧分支，反宿命点为其 180° 对点；交点在天顶/天底
  （`|R·E| ≤ 1e-12`）时返回错误；每个点返回黄经、星座/度数与落宫；
  不读取行星、上升/中天、速度或 GMST，不调用星历、不修改 `Chart`、
  既有虚点/阿拉伯点、盘种、界面或 LAP；不包含真莉莉丝、近地点、
  凯龙、小行星或页面；桩与真实 DE440s 测试；见
  [ADR-0215](docs/adr/0215-western-auxiliary-points.md)；
- 已实现恒星黄道 ayanamsa 基础：新增 `AyanamsaSystem`
  （`FaganBradley`/`Lahiri`）、`AyanamsaKind`（`Mean`/`True`）、
  `ayanamsa_system_name`、`ayanamsa_kind_name`、`ayanamsa_deg`、
  `sidereal_longitude_deg` 与 `tropical_longitude_deg`；Fagan/Bradley
  取 B1950.0 的 SVP 字面定义 24°02′31″.36，Lahiri 取 J2000.0 的
  官方值 23°51′25″.53，均用 IAU 2006（P03）总进动黄经传播；`True`
  另加 IAU 2000B 黄经章动；热带↔恒星黄经换算归一到 [0, 360)；
  不调用星历、不依赖 UT1/ΔT、不修改 `Chart`、宫头/角度、相位、盘种、
  界面或 LAP；应用恒星黄道视图与只读 LAP 语义状态由 ADR-0406 接入
  （不改变视觉）；尚未接入盘种选择器或页面；见
  [ADR-0216](docs/adr/0216-ayanamsa-sidereal-zodiac.md)；
- 已实现西洋恒星黄道化 Chart：新增 `western::SiderealChart` 与
  `western::sidereal_chart(chart, system, kind)`（位于
  `qizheng_core`，头文件 `qizheng/ayanamsa.hpp`）；以
  `chart.request.jd_tt` 与显式 `AyanamsaSystem`/`AyanamsaKind` 求
  ayanamsa，将十曜视黄经、星座/度数、视黄经速度（减去 ayanamsa 在
  TT ±0.5 天的中心差分速率并重算逆行）、上升/中天与十二宫宫头按
  `normalize(tropical - ayanamsa)` 转为恒星黄经；`Chart::request`、
  `Chart::orientation`、`Chart::aspects`、黄纬与落宫保留，传入 Chart
  不改；结果记录 system/kind/ayanamsa/ayanamsa 速度；需要 jd_tt、
  十曜黄经与速度、上升/中天、十二宫头有限及合法枚举；不调用星历、
  不含 `ChartOptions`/`build_chart` 恒星模式、盘种、界面或 LAP；
  桩与真实 DE440s 测试；见
  [ADR-0231](docs/adr/0231-western-sidereal-chart.md)；
- 已实现西洋恒星黄道 ChartOptions/build_chart：新增 `SiderealOptions`
  （`enabled=false` 默认、`system`、`kind`）与 `ChartOptions::sidereal`，
  并将 ayanamsa 枚举拆到共享头 `qizheng/ayanamsa_types.hpp`；
  `build_chart` 在 `sidereal.enabled` 时先建热带盘，再清空副本的
  `request.options.sidereal` 并调用 `sidereal_chart`，返回恒星盘且
  `request.options.sidereal` 记录实际体系/平真；默认关闭保持热带输出；
  `sidereal_chart` 成功时标记 `request.options.sidereal` 并拒绝已标记
  输入以避免重复转换；重置、戴维森、马盘与推运等透传 `ChartOptions`
  的路径遵循该选项；不修改应用界面/LAP 或既有盘种默认；桩与真实
  DE440s 测试；见
  [ADR-0232](docs/adr/0232-western-chart-options-sidereal-mode.md)；
- 已实现西洋太阳附近状态：新增 `SolarProximityKind`
  （`Cazimi`/`Combust`/`UnderBeams`/`Free`）、
  `SolarProximityOptions`、`SolarProximity`、`SolarProximitySet`、
  `solar_proximity_kind_name`、`solar_proximity_at` 与
  `solar_proximities`；只按星体与太阳的最短黄经角距分类，默认阈值
  17′/8°30′/17°，可由选项覆盖且须 `0 <= cazimi <= combust <= beams
  < 180`，边界按从近到远包含；盘级结果按 `kBodyOrder` 去掉太阳
  （月、水、金、火、木、土、天、海、冥）；不读取黄纬、速度、宫头、
  角度、地点、相位或 GMST，不调用星历、不修改 `Chart`、宫头/相位、
  盘种或界面；应用太阳附近状态视图与只读 LAP 语义状态由 ADR-0352
  接入（不改变视觉）；不包含交点/莉莉丝、偶然尊贵评分、oriental/
  occidental、月空亡或页面；桩与真实 DE440s 测试；见
  [ADR-0217](docs/adr/0217-western-solar-proximity.md)；
- 已实现西洋月空亡：新增 `VoidOfCourseScope`
  （`Traditional`/`Modern`）、`VoidOfCourseOptions`、
  `VoidOfCourseAspect`、`VoidOfCourseResult`、
  `void_of_course_scope_name` 与 `void_of_course_moon`；判定月亮在
  离开当前星座前是否仍会入相合/六合/刑/拱/冲；传统范围为七古典
  行星，现代追加天王/海王/冥王；用 `Chart` 当前黄经与速度线性推算
  未来精确相位；当前恰在精确相位上不算入相，精确相位恰落星座边界时
  不计数；不读取宫头、角度、地点、相位表、容许度、黄纬或 GMST，
  不调用星历、不修改 `Chart`、盘种或界面；应用月空亡视图与只读 LAP
  语义状态由 ADR-0353 接入（不改变视觉）；不含 Lilly 的
  moiety/半容许度口径、金牛/巨蟹/射手/双鱼例外、次相位、交点/
  莉莉丝或页面；桩与真实 DE440s 测试；见
  [ADR-0218](docs/adr/0218-western-void-of-course-moon.md)；
- 已实现西洋月空亡 Lilly 容许度变体：新增 `VoidOfCourseModel`
  （`Perfection`/`LillyOrb`）与 `void_of_course_model_name`；
  `VoidOfCourseOptions` 追加 `model`（默认 `Perfection`）与
  `moon_applying_orb_deg`（默认 12.5°，须有限、非负且 <180°）；
  `VoidOfCourseResult` 追加 `model`、`next_aspect_after_sign_exit` 与
  `sign_mitigation`；`LillyOrb` 在默认口径无结果且月亮星座内度数
  ≥18° 时，检查对其余星座首十度（星座内度数 <10°）行星的托勒密应用
  相位，当前到精确相位的弧距不超过容许度（含边界）即非空亡并取最早，
  精确时刻可在离开星座后；前 18° 仍按精确成相；四星座（金牛、巨蟹、
  射手、双鱼）只写入 `sign_mitigation`，不改变判定；不包含 8.5° 分离
  条件、moiety/半容许度、次相位、交点/莉莉丝等；不调用星历、不修改
  `Chart`、盘种、界面或 LAP；桩与真实 DE440s 测试；见
  [ADR-0228](docs/adr/0228-western-void-of-course-lilly-orb.md)；
- 已实现西洋月空亡 Lilly 分离与半容许度模型：`VoidOfCourseModel`
  追加 `LillySeparating` 与 `LillyMoiety`；
  `VoidOfCourseOptions` 追加 `moon_separating_orb_deg`（默认 8.5°，
  须有限、非负且 <180°）；`VoidOfCourseResult` 追加
  `previous_aspect`；`LillySeparating` 在 `LillyOrb` 上增加 8.5°
  分离容许度条件（月亮仍处于上一相位的分离容许度内则记录
  `previous_aspect` 并不判空亡）；`LillyMoiety` 以 Lilly 七政容许度
  的共同半容许度 `(moon_orb + body_orb)/2` 判断分离与入相，入相以
  离开星座前进入共同容许度为准（精确可在离开星座后），不使用后
  12°首十度规则或两个月度容许度选项，容许度为 0 的星体（默认三王）
  不参与；新模型 `void_of_course = !next_aspect && !previous_aspect`，
  `previous_aspect.days_from_chart` 为负的已过天数；`Perfection` 与
  `LillyOrb` 的结果、名称及 `previous_aspect` 为空不变；不调用星历、
  不修改 `Chart`、盘种、界面或 LAP；桩与真实 DE440s 测试；见
  [ADR-0249](docs/adr/0249-western-void-of-course-moiety.md)；
- 已实现西洋月空亡 Lilly 半容许度逐星容许度覆写：`VoidOfCourseOptions`
  末尾追加 `std::array<double, kBodyCount> lilly_body_orbs_deg`（按
  `kBodyOrder`，默认 Lilly 七政表 日 15/月 12/水 7/金 7/火 8/木 9/
  土 9，三王 0）；`void_of_course_moon` 在计算前校验每项有限、非负且
  <180°（否则 `void of course lilly body orbs ...` 错误），并只在
  `LillyMoiety` 中采用；月亮或某星为 0 时不参与 moiety 匹配；
  `LillyOrb`/`LillySeparating`/`Perfection` 不受影响；默认结果与既有
  测试不变；不修改 `Chart`、星历、盘种、界面或 LAP；见
  [ADR-0305](docs/adr/0305-western-void-of-course-lilly-body-orb-override.md)；
- 已实现西洋古典喜乐宫与昼夜宗派：新增 `PlanetaryJoy`、
  `PlanetaryJoySet`、`planetary_joy_house`、`planetary_joys` 与
  `ChartSect`、`SectMembership`、`SectStatus`、`PlanetarySect`、
  `SectSet`、`chart_sect_name`、`sect_membership_name`、
  `sect_status_name`、`planetary_sects`；喜乐表为日 9、月 3、水 1、
  金 5、火 6、木 11、土 12，实际落宫由 `house_of_longitude` 重算，
  不信任缓存的 `BodyPosition::house`；宗派按太阳几何高度判昼夜，
  日/木/土为昼生、月/金/火为夜生、水星为共；两者不读取速度/黄纬/
  角度/相位，不调用星历、不修改 `Chart`、盘种或界面；应用行星喜乐宫
  视图与只读 LAP 语义状态由 ADR-0355 接入（不改变视觉）；不包含
  其他喜乐表变体、hayz、oriental/occidental 或页面；桩与真实 DE440s
  测试；见
  [ADR-0219](docs/adr/0219-western-planetary-joys-and-sect.md)；
- 已实现西洋真莉莉丝与月球近地点：`LunarPoints` 新增
  `true_apogee_deg`（真黄道/真春分点，日期）；`detail::lunar_points`
  用 DE440 地月引力常数与月球地心状态求偏心率向量
  `e = (v × h)/μ − r/|r|`，取 `-normalize(e)` 为密切远地点，经与真
  交点相同的岁差/章动矩阵并投影真黄道取黄经；`LunarPointKind` 追加
  `TrueLilith`、`MeanPerigee`、`TruePerigee`，`LunarPointSet::positions`
  扩展为六点（前三点不变）；平/真近地点为对应远地点加 180°；速度沿用
  三点中心差分；`lunar_point_name` 更新；不改 `Chart`、相位、盘种、
  界面或 LAP；桩、真实 DE440s 与 `jpl_test` 的 J2000 独立状态公式
  校验；见
  [ADR-0220](docs/adr/0220-western-true-lilith-and-perigee.md)；
- 已实现西洋宗派半球与 hayz：新增 `PlanetaryGender`（`Masculine`/
  `Feminine`/`Neutral`）、`PlanetaryHayz`、`HayzSet` 与
  `planetary_hayz`；采用 al-Biruni 常见口径——昼生星（日、木、土）
  在昼盘位于地平线上、夜盘位于地平线下，夜生星（月、金、火）相反，
  满足为 halb；hayz 再加所在星座性别与行星自身性别一致（阳性星座
  为白羊、双子、狮子、天秤、射手、水瓶，阴性星座为金牛、巨蟹、处女、
  天蝎、摩羯、双鱼；太阳、火星、木星、土星为阳性，月亮、金星为
  阴性）；水星为共且中性，不取 halb/hayz（不按晨昏星补判）；行星
  高度由黄经/黄纬、真黄赤交角、地方视恒星时与地理纬度求球面几何
  高度且不修正折射，高度 0° 视为地平线下；太阳高度逻辑抽为
  `geometric_altitude_deg` 并保持既有结果；不读取宫头、角度、速度或
  相位，不调用星历、不修改 `Chart`、盘种或界面；应用行星宗派半球与 hayz
  视图与只读 LAP 语义状态由 ADR-0359 接入（不改变视觉）；不并入“星盘
  宗派须与行星宗派一致”或按宗派取星座性别的差异口径；桩与真实
  DE440s 测试；见
  [ADR-0221](docs/adr/0221-western-halb-hayz.md)；
- 已实现西洋行星黄经相位（oriental/occidental）：新增
  `PlanetaryPhaseKind`（`Oriental`/`Occidental`/`Undetermined`）、
  `PlanetaryPhase`、`PlanetaryPhaseSet`、`planetary_phase_kind_name`、
  `planetary_phase_at` 与 `planetary_phases`；只对水星、金星、火星、
  木星、土星，按从行星黄经顺行到太阳黄经的角距分类：`(0,180)` 为
  东出、`(180,360)` 为西入，合/冲 0°/180° 在 1e-12° 容差内记未定；
  返回归一化黄经与顺行角距；不读取速度、黄纬、宫头、角度、地点、
  相位或地球定向，不调用星历、不修改 `Chart`、盘种或界面；应用行星
  黄经相位（东出/西入）视图与只读 LAP 语义状态由 ADR-0360 接入（不改变
  视觉）；不包含太阳、月亮盈亏、外行星、虚点、升落时刻/赤纬、优等/劣等
  行星吉凶极性/加权或水星有效宗派；桩与真实 DE440s 测试；见
  [ADR-0222](docs/adr/0222-western-planetary-phases.md)；
- 已实现西洋偶然尊贵基础评分：新增 `AccidentalDignityKind`、
  `AccidentalDignityComponent`、`AccidentalDignity`、
  `AccidentalDignityOptions`、`AccidentalDignitySet`、
  `accidental_dignity_kind_name` 与 `accidental_dignities`；按 Lilly
  权重计入宫位（1/10 +5、4/7/11 +4、2/5 +3、9 +2、3 +1、6/8 -2、
  12 -5）、非日月顺逆（+4/-5，留不计）、七曜快慢（相对 Lilly 平均
  日行 +2/-2，恰等不计）、太阳距离（日核 +5、焦伤 -5、光束下 -4、
  远离太阳 +5，太阳不计，阈值可由选项覆盖）、月盈亏（+2/-2，朔望
  不计）、东出/西入极性（水金西入 +2 东出 -2，火木土东出 +2 西入
  -2，合/冲不计）；宫位由 `house_of_longitude` 判定，速度以视黄经
  速度为准、不读 `retrograde` 标志；不读取黄纬、角度、地点、地球
  定向、相位或缓存宫位，不调用星历、不修改 `Chart`、盘种或界面；应用
  古典行星偶然尊贵评分视图与只读 LAP 语义状态由 ADR-0361 接入（不改变
  视觉）；吉凶星成相与火土夹宫由下一条扩展；不包含互容、交点、固定
  恒星、光线围攻、喜乐/宗派、
  宫位/日主/时主或完整 Lilly 总分；桩与真实 DE440s 测试；见
  [ADR-0223](docs/adr/0223-western-accidental-dignities.md)；
- 已实现西洋偶然尊贵扩展：`AccidentalDignityKind` 追加吉星合相/拱相/
  六合、凶星合相/冲相/刑相与火土夹宫；`AccidentalDignityComponent`
  追加 `witness`（成相见证星）；`AccidentalDignityOptions` 追加
  `include_aspects`、`partile_orb_deg`（默认 1°，须有限、非负且
  <30°）、`include_besiegement`、`besiegement_orb_deg`（默认 12°，
  须有限、非负且 <180°）；金星/木星合 0°、拱 120°、六合 60° 的残差
  严格小于阈值时计 +5/+4/+3，火星/土星合 0°、冲 180°、刑 90° 的
  残差严格小于阈值时计 -5/-4/-3，排除目标自身、每颗见证星每个角度
  组至多一项、多见证星可分别计项；目标位于火星与土星之间且两侧间距
  都不超过夹宫阈值时计 `Besieged` -5，沿用 `besiegements` 的目标与
  同经规则；关闭两个开关可恢复 ADR-0223 的 15 项基础结果；不读取
  `Chart::aspects`、不调用星历、不修改 `Chart`、盘种、界面或 LAP；
  不含互容、交点、固定恒星、光线围攻、喜乐/宗派、宫位/日主/时主或
  完整 Lilly 总分；桩与真实 DE440s 测试；见
  [ADR-0224](docs/adr/0224-western-accidental-aspects-besieging.md)；
- 已实现西洋尊贵合计：新增 `DignityTotalOptions`、
  `DignityTotal`、`DignityTotalSet` 与 `dignity_totals`；按行星合计
  `dignity_scores` 的必然分、同类型双向互容分与
  `accidental_dignities` 的偶然分；互容仅取双方互在对方庙宫（各 +5）
  或双方互在对方旺宫（各 +4），混合庙/旺、单向与其他尊贵互惠不计，
  互容不要求成相；保留 `essential_score`、`mutual_reception_score`、
  `accidental_score` 与 `total_score`；`include_mutual_reception`
  可关闭互容项；不读取 `Chart::aspects`、不调用星历、不修改
  `Chart`、盘种或界面；应用古典行星尊贵合计视图与只读 LAP 语义状态由
  ADR-0362 接入（不改变视觉）；不含宫位/日主/时主、中天宫神星、
  宫神星加重、交点/固定恒星合相与其他 Lilly 项，不是完整 Lilly 总分；
  桩与真实 DE440s 测试；见
  [ADR-0225](docs/adr/0225-western-dignity-totals.md)；
- 已实现西洋宫神星扩展：新增 `DegreeAlmuten`、`HouseAlmutenSet`、
  `almuten_of_degree`、`midheaven_almuten` 与 `house_almutens`；按与
  `dignity_scores` 相同的必然尊贵权重对任意归一化黄经评分并返回七古典
  行星分数与并列最高者（按枚举顺序）；昼夜沿用太阳几何高度判定；
  `midheaven_almuten` 取 `Chart::angles.midheaven_deg`，
  `house_almutens` 对 `Chart::houses.cusp_longitudes_deg[0..11]` 逐一
  调用 `almuten_of_degree`；需要太阳黄经/黄纬、地球定向、真黄赤交角
  与地点有效，宫头须全部有限；不要求其他行星、宫头（前两个函数）、
  角度、速度或相位；不调用星历、不修改 `Chart`、盘种或界面；应用十二宫
  宫头宫神星视图与只读 LAP 语义状态由 ADR-0354 接入（不改变视觉）；不含
  日主/时主/宫位加权、宫神星加重、偶然尊贵或互容加分，不改变
  `almuten_figuris` 五处结果；应用任意度数（以本命上升接入）与中天
  宫神星视图与只读 LAP 语义状态由 ADR-0380 接入（不改变视觉）；桩与
  真实 DE440s 测试；见
  [ADR-0226](docs/adr/0226-western-degree-and-house-almutens.md)；
- 已实现西洋偶然尊贵星历扩展：`AccidentalDignityKind` 追加北交点合相/
  南交点合相/轩辕十四合相/角宿一合相/大陵五合相；新增
  `EphemerisAccidentalDignityOptions`、`EphemerisAccidentalDignitySet`
  与 `accidental_dignities_with_ephemeris(provider, chart, node_model,
  options)`（位于 `qizheng_ephemeris`）；先取 `accidental_dignities`
  基础结果，再由 `provider.lunar_points(chart.request.jd_tdb)` 按显式
  `node_model` 取交点，由 `fixed_star_position` 取 Regulus/Spica/Algol
  的日期视黄经；行星与北/南交点严格小于 `node_orb_deg`（默认 1°）
  分别计 +4/-4，与 Regulus、Spica、Algol 不超过 6°/5°/5°（含等号，
  可覆盖）分别计 +6/+5/-5；四个阈值须有限、非负且 <180°；命中项按
  枚举顺序追加并重算总分，`witness` 为空；结果保存选项、节点取法、
  五处位置黄经与七曜结果；不判断黄纬、入相/出相、恒星之间相位或
  其他恒星，不修改 `Chart`、既有偶然尊贵或其他星历 API；桩与真实
  DE440s 测试；应用星历层偶然尊贵扩展视图与只读 LAP 语义状态由
  ADR-0382 接入（不改变视觉）；见
  [ADR-0227](docs/adr/0227-western-ephemeris-accidental-dignities.md)；
- 已实现西洋星历层尊贵合计：新增 `EphemerisDignityTotalOptions`
  （`total` 与四个星历阈值）、`EphemerisDignityTotalSet` 与
  `dignity_totals_with_ephemeris(provider, chart, node_model, options)`
  （位于 `qizheng_ephemeris`）；以 `dignity_totals(chart,
  options.total)` 取必然与互容分（核心偶然分被替换），以
  `accidental_dignities_with_ephemeris` 取含节点/恒星的偶然总分
  （基础偶然为 `options.total.accidental`）；`bodies` 的
  `accidental_score` 为星历偶然，`total_score` 为三项之和；
  `accidental` 保存完整星历偶然明细；`node_model` 显式；不修改
  `Chart`、核心合计或星历偶然 API；不包含宫位/日主/时主、宫神星
  加重、中天宫神星、光线围攻或其他 Lilly 项；应用星历层尊贵合计视图与
  只读 LAP 语义状态由 ADR-0381 接入（不改变视觉）；真实 DE440s 测试；见
  [ADR-0229](docs/adr/0229-western-ephemeris-dignity-totals.md)；
- 已实现西洋主限（十曜至四角点）领域：新增 `PrimaryDirectionTarget`、
  `primary_direction_target_name`、`PrimaryDirectionOptions`、
  `PrimaryDirection`、`PrimaryDirectionSet` 与 `primary_directions`；
  由十曜视黄经/黄纬与真黄赤交角求 RA/δ，按本命地点求 RAMC、斜升差
  `asin(tan φ tan δ)`、OA/OD，再求十曜到中天/天底/上升/下降的直接与
  逆向弧；直接/逆向非精确时和为 360°，默认 1°/年（Ptolemy 键），
  可用 Naibod `0.9856` 或其他正速率，`year_days` 默认 365.2422；时间键
  具名枚举 `PrimaryDirectionTimeKey`（Ptolemy/Naibod）、名称/速率函数与
  选项工厂见 ADR-0455；Cardan 键由 ADR-0456 追加；
  不读取宫头、角度、速度、相位或 GMST，不调用星历、不修改 `Chart`、
  既有推运/相位、盘种、界面或 LAP；当时不包含行星至行星主限（后由
  ADR-0264 的 Placidus 比例半日弧提供）、黄道投影（后由 ADR-0255 提供）/
  恒星黄道方向、平行/反平行、极球法或其他方向点；见
  [ADR-0202](docs/adr/0202-western-primary-direction-arcs.md)；
- 已实现西洋主限黄道投影（in zodiaco）领域：新增 `PrimaryDirectionFrame`
  （`InMundo`/`InZodiaco`）与 `primary_direction_frame_name`；
  `PrimaryDirectionOptions`/`PrimaryDirectionSet` 末尾追加 `frame`
  （默认 `InMundo`）；`InZodiaco` 只取视黄经、黄纬视为 0 后按 ADR-0202
  同一公式求十曜到中天/天底/上升/下降的直接/逆向弧与符号日期；
  in-mundo 默认行为、40 条顺序与既有字段不变；黄纬置非有限值不影响
  in-zodiaco、仍被 in-mundo 拒绝；不读取宫头/角度/速度/相位/GMST，
  不调用星历、不修改 `Chart`、盘种、界面或 LAP；当时不含行星至行星主限
  （后由 ADR-0264 的 Placidus 比例半日弧提供）、平行/反平行、极球法等；
  桩与真实 DE440s 测试；见
  [ADR-0255](docs/adr/0255-western-primary-direction-in-zodiaco.md)；
- 已实现西洋交点与平莉莉丝虚点领域：新增 `NodeModel`（真/平交点，
  由调用方显式选择）、`LunarPointKind`（北交点/南交点/平莉莉丝）、
  `LunarPointPosition`、`LunarPointSet`、`lunar_point_positions` 与
  `lunar_point_name`；函数显式接收 TDB 与宫头，调用
  `provider.lunar_points` 的中心与前/后 ±0.5 天求中心差分速度，
  南交点为北交点加 180°，莉莉丝取 `mean_apogee_deg`，并计算星座与
  落宫；输入/覆盖/provider 失败返回错误。不写入 `Chart`、不参与相位，
  不改现有盘种、界面、LAP 或截图；见
  [ADR-0158](docs/adr/0158-western-lunar-points.md)；
- 已实现七赫尔墨斯点领域：新增 `LotKind`（福点/精神点/爱欲点/必然点/
  勇气点/胜利点/复仇点）、`LotPosition`、`LotSet`、`hermetic_lots` 与
  `lot_name`；按公开昼夜公式计算七个点，昼夜判定沿用
  `part_of_fortune` 的太阳几何高度；要求日、月、水、金、火、木、土
  七古典星曜、上升点、宫头与地点有效；返回黄经、星座/度数与落宫，
  不写入 `Chart`、不参与相位，不改现有盘种、界面、LAP 或截图；
  见 [ADR-0159](docs/adr/0159-western-hermetic-lots.md)；
- 已实现独立中点表领域：新增 `MidpointAnchor`（十曜、上升、中天）、
  `MidpointPosition`、`MidpointSet`、`chart_midpoints` 与
  `midpoint_anchor_name`；按 `first < second` 枚举 12 个锚点的 66 对，
  以与组合盘相同的较短弧中点给出 `direct`/`opposite` 极点、星座/度数
  与落宫；不调用星历、不写入 `Chart`、不参与相位；应用中点表视图与
  只读 LAP 语义状态由 ADR-0390 接入（不改变视觉）；不改变组合盘、盘种、
  界面、LAP 或截图；见
  [ADR-0160](docs/adr/0160-western-chart-midpoints.md)；
- 已实现含七赫尔墨斯点的扩展中点表：新增
  `ExtendedMidpointAnchor`（19 项：前 12 项与 `MidpointAnchor` 同序，
  随后福、精神、爱欲、必然、勇气、胜利、复仇）、
  `kExtendedMidpointAnchorCount`、`ExtendedMidpointPosition`、
  `ExtendedMidpointSet`、`chart_midpoints_extended` 与
  `extended_midpoint_anchor_name`；按 `first < second` 枚举 171 对，
  沿用较短弧中点与对点规则，前 12 锚点的 66 对与 `chart_midpoints`
  一致；需要 `hermetic_lots` 全部输入（七古典行星、宫头、地球定向、
  真黄赤交角与地点），错误原样传播；`extended_midpoint_anchor_name`
  前 12 项复用中点锚点名称、后 7 项复用点名称；不调用星历、不写入
  `Chart`、不计算中点相位、不修改 `MidpointAnchor`/`ChartPoint`、
  `chart_midpoints`、`hermetic_lots`、组合中点盘、盘种、界面或 LAP；
  应用扩展中点表视图与只读 LAP 语义状态由 ADR-0392 接入（不改变视觉）；
  桩与真实 DE440s 测试；见
  [ADR-0245](docs/adr/0245-western-extended-midpoints-with-hermetic-lots.md)；
- 已实现扩展中点相位：新增 `ExtendedMidpointAspect`、
  `ExtendedMidpointAspectSet` 与 `midpoint_aspects_extended(chart,
  options)`；复用 `MidpointAspectOptions` 与 `MidpointPole`；锚点为
  19 个扩展锚点（十曜、上升、中天与七赫尔墨斯点），按 `first < second`
  枚举 171 个中点，对除组成锚点外的 17 个扩展锚点检查五主相位；direct
  用较短弧中点，`include_opposite` 可选 direct/opposite；默认容许度
  1.5° 可覆盖；每个中点/触发锚点对取误差最小的一条；结果按中点对、
  触发锚点、direct 后 opposite 排序；需要十曜、上升/中天有限与
  `hermetic_lots` 的全部输入，错误原样传播；不要求宫头覆盖全部 171 个
  中点；不调用星历、不写入 `Chart`、不修改 `midpoint_aspects`、
  `chart_midpoints_extended`、`hermetic_lots`、组合中点盘、盘种、界面
  或 LAP；应用扩展中点相位视图与只读 LAP 语义状态由 ADR-0393 接入
  （不改变视觉）；桩与真实 DE440s 测试；见
  [ADR-0246](docs/adr/0246-western-extended-midpoint-aspects.md)；
- 已实现中点与中点相位：新增 `MidpointToMidpointAspectOptions`、
  `MidpointToMidpointAspect`、`MidpointToMidpointAspectSet` 与
  `midpoint_to_midpoint_aspects(chart, options)`；取 12 锚点所成 66 个
  较短弧 direct 中点，按 `chart_midpoints` 的中点对顺序两两比较
  `first < second` 与 `third < fourth` 两个不同中点，五主相位共用
  `orb_deg`（默认 1.5°）；`exclude_shared_anchors` 默认 false（保留
  共享组成锚点的中点对），true 时仅保留四个锚点互异；每对中点至多
  一条结果并按第一中点对、第二中点对顺序排列；两个中点轴的 180° 对点
  关系由 direct 对 direct 的五主相位表达，不另列 opposite 极点；只读
  十曜、上升与中天黄经，不要求宫头、速度、黄纬、地点或地球定向，
  不调用星历、不写入 `Chart`、不修改既有中点表/中点相位/扩展中点 API、
  盘种、界面或 LAP；应用中点与中点相位视图与只读 LAP 语义状态由
  ADR-0394 接入（不改变视觉）；桩与真实 DE440s 测试；见
  [ADR-0250](docs/adr/0250-western-midpoint-to-midpoint-aspects.md)；
- 已实现扩展中点与中点相位：新增
  `ExtendedMidpointToMidpointAspect`、
  `ExtendedMidpointToMidpointAspectSet` 与
  `midpoint_to_midpoint_aspects_extended(chart, options)`；复用
  `MidpointToMidpointAspectOptions`（`orb_deg` 默认 1.5°、
  `exclude_shared_anchors` 默认 false）；锚点为十曜、上升、中天与
  `hermetic_lots` 七点，按 `ExtendedMidpointAnchor` 枚举序取 171 个
  较短弧 direct 中点，按 `chart_midpoints_extended` 中点对顺序两两
  比较五主相位，每对至多一条；结果保存两组锚点、相位、两 direct 中点
  黄经、精确角、间隔与偏差；需要十曜/上升/中天黄经有限并满足
  `hermetic_lots` 的全部输入（错误原样传播）；不要求宫头覆盖全部
  171 个中点；不调用星历、不修改 `Chart`、12 锚点中点间相位、扩展
  中点表/中点相位、盘种、界面或 LAP；应用扩展中点与中点相位视图与
  只读 LAP 语义状态由 ADR-0395 接入（不改变视觉）；桩与真实 DE440s
  测试；见
  [ADR-0252](docs/adr/0252-western-extended-midpoint-to-midpoint-aspects.md)；
- 已实现中点间 opposite 极点选项：`MidpointToMidpointAspectOptions`
  追加 `include_opposite`（默认 false）；`MidpointToMidpointAspect` 与
  `ExtendedMidpointToMidpointAspect` 追加 `MidpointPole pole`（默认
  `Direct`），两个结果集合追加 `include_opposite`；
  `midpoint_to_midpoint_aspects` 与
  `midpoint_to_midpoint_aspects_extended` 在开启时另检查第一中点
  direct 对第二中点 opposite（第二中点黄经 +180° 归一到 [0,360)）的
  五主相位，同一对中点最多 direct 与 opposite 各一条（direct 先行）；
  不重复检查相反组合与 opposite-opposite；默认关闭时旧结果数量、顺序
  与字段不变；不调用星历、不修改 `Chart`、盘种、界面或 LAP；桩与真实
  DE440s 测试；见
  [ADR-0254](docs/adr/0254-western-midpoint-to-midpoint-opposite-pole.md)；
- 已实现西洋中点相位领域：新增 `MidpointAspectOptions`、
  `MidpointAspect`、`MidpointAspectSet` 与 `midpoint_aspects`；以
  12 锚点组成的 66 个较短弧中点为被相位点，检查组成锚点外的第三锚点，
  匹配合/六合/刑/拱/冲五个主相位；默认容许度 1.5° 且可显式覆盖；
  不调用星历、不要求宫头或黄纬、不修改 `Chart`、既有相位表、盘种、
  界面或 LAP；应用中点相位视图与只读 LAP 语义状态由 ADR-0391 接入
  （不改变视觉）；该里程碑不包含对点独立相位（后续由 ADR-0211 提供）、
  中点与中点相位、宫头触发、次相位、按星体容许度或相位搜索；见
  [ADR-0165](docs/adr/0165-western-midpoint-aspects.md)；
- 已实现西洋中点对点独立相位：新增 `MidpointPole`，在
  `MidpointAspectOptions` 中增加 `include_opposite`（默认 false），在
  `MidpointAspect` 中记录 `pole` 与实际极点黄经，在
  `MidpointAspectSet` 中记录是否启用；启用后对同一中点/触发锚点另行
  检查 opposite 对点，按中点对、触发点、direct 后 opposite 的顺序输出
  独立互补相位；默认 direct-only 的行为与结果数量不变；不调用星历、
  不修改 `Chart`、既有中点表/盘/相位、盘种、界面或 LAP；不包含对点
  次相位、按极向分别设置容许度、更多锚点；桩与真实 DE440s 测试；
  见 [ADR-0211](docs/adr/0211-western-midpoint-opposite-aspects.md)；
- 已实现西洋 90°盘与中点树领域：新增 `Dial90Options`、
  `Dial90Position`、`Dial90Contact`、`Dial90MidpointPicture`、
  `Dial90TreeEntry`、`Dial90Set` 与 `dial90`；十二锚点黄经对 90°取模，
  默认 1.0°容许度下按最近的合/刑/冲记录硬相位接触，并按焦点分组检查
  不含焦点自身的锚点对较短弧中点图像；不要求宫头或黄纬、不调用星历、
  不修改 `Chart`、现有中点表/相位、盘种、界面或 LAP；应用 90°盘与中点树
  视图与只读 LAP 语义状态由 ADR-0396 接入（不改变视觉）；不包含
  45°/22.5°盘（后续由 ADR-0210 提供）、对点独立相位、半刑/补八分相独立
  处理、中点与中点相位或更多锚点；见
  [ADR-0199](docs/adr/0199-western-dial90-midpoint-tree.md)；
- 已实现扩展 90°盘与中点树：新增 `ExtendedDial90Position`、
  `ExtendedDial90Contact`、`ExtendedDial90MidpointPicture`、
  `ExtendedDial90TreeEntry`、`ExtendedDial90Set` 与
  `dial90_extended(chart, options)`；复用 `Dial90Options`；锚点为
  19 个扩展锚点（十曜、上升、中天与七赫尔墨斯点）；盘面位置按黄经
  对 90°取模（距 90° 不足 1e-9° 时归零）；`contacts` 对
  `first < second` 记录合/刑/冲硬相位接触；`midpoint_tree` 按焦点固定
  19 项，对不含焦点的两两锚点对以较短弧中点为被合相点，按合/刑/冲
  之一生成图像并按 `first < second` 排列；需要十曜、上升/中天有限与
  `hermetic_lots` 的全部输入，错误原样传播；不要求宫头覆盖全部扩展
  中点、速度或其他星体黄纬；不调用星历、不写入 `Chart`、不修改
  `dial90`、`chart_midpoints_extended`、`midpoint_aspects_extended`、
  `hermetic_lots`、盘种、界面或 LAP；应用扩展 90°盘与中点树视图与只读
  LAP 语义状态由 ADR-0398 接入（不改变视觉）；桩与真实 DE440s 测试；
  见
  [ADR-0247](docs/adr/0247-western-extended-dial90-midpoint-tree.md)；
- 已实现扩展 45°/22.5°折叠盘：新增 `ExtendedMidpointDialPosition`、
  `ExtendedMidpointDialContact`、`ExtendedMidpointDialPicture`、
  `ExtendedMidpointDialTreeEntry`、`ExtendedMidpointDialSet` 与
  `midpoint_dial_extended(chart, dial, options)`；复用
  `MidpointDialKind` 与 `MidpointDialOptions`；锚点为 19 个扩展锚点；
  盘面位置按 45°/22.5° 取模（距模数不足 1e-9° 时归零）；`contacts` 对
  `first < second` 取最近盘面倍数并以数值 `exact_angle_deg` 表达；
  `midpoint_tree` 按焦点固定 19 项，对不含焦点的两两锚点对以较短弧
  中点为被合相点并复用同一倍数匹配；需要十曜、上升/中天有限与
  `hermetic_lots` 的全部输入，错误原样传播；不要求宫头覆盖全部扩展
  中点、速度或其他星体黄纬；不调用星历、不写入 `Chart`、不修改
  `midpoint_dial`、`dial90_extended`、`chart_midpoints_extended`、
  `midpoint_aspects_extended`、`hermetic_lots`、盘种、界面或 LAP；
  应用扩展 45°/22.5°折叠盘视图与只读 LAP 语义状态由 ADR-0399 接入
  （不改变视觉）；桩与真实 DE440s 测试；见
  [ADR-0248](docs/adr/0248-western-extended-folded-midpoint-dials.md)；
- 已实现西洋 45°/22.5°折叠中点盘：新增 `MidpointDialKind`
  （`FortyFive`/`TwentyTwoPointFive`）、`MidpointDialOptions`、
  `MidpointDialPosition`、`MidpointDialContact`、`MidpointDialPicture`、
  `MidpointDialTreeEntry`、`MidpointDialSet` 与 `midpoint_dial`；对十二
  锚点按 45°/22.5° 模数取模，默认 1.0° 容许度下以最近盘面倍数记录
  数值精确角接触，并复用最短弧中点/焦点排除规则生成中点树；记录
  `exact_angle_deg` 而不用 `AspectKind`；不要求宫头或黄纬、不调用星历、
  不修改 `Chart`、既有 `dial90`、盘种、界面或 LAP；应用 45°/22.5°
  折叠盘视图与只读 LAP 语义状态由 ADR-0397 接入（不改变视觉）；不包含
  360°/其他模数、对点独立相位、中点与中点相位、更多锚点；桩与真实
  DE440s 测试；见
  [ADR-0210](docs/adr/0210-western-midpoint-dials-45-225.md)；
- 已实现西洋法达（Firdaria）领域：新增 `FirdariaRuler`、
  `FirdariaNodePlacement`、`FirdariaOptions`、`FirdariaSubperiod`、
  `FirdariaMajorPeriod`、`FirdariaSet`、`FirdariaMoment`、
  `firdaria_periods`、`firdaria_at` 与 `firdaria_ruler_name`；实现七曜
  主周期、七等分子周期、昼/夜序、南北交点位置、是否含节点、1/2 轮
  重复与可覆写年长；不调用星历、不修改 `Chart`、相位、盘种、界面、
  LAP 或截图；见
  [ADR-0161](docs/adr/0161-western-firdaria.md)；
- 已实现西洋法达 AB 比例子周期：新增 `FirdariaSubperiodMethod`
  （`Equal`/`AbProportional`），在 `FirdariaOptions` 中增加
  `subperiod_method`（默认 `Equal`），在 `FirdariaSet` 中记录方法；
  扩展 `firdaria_periods`/`firdaria_at`；AB 要求 `include_nodes=true`，
  行星主周期按本命九位主序列从主周期统治者处循环，每位参与者按
  “主周期年数 × 参与者自身法达年数 / 75”加权，节点主周期仍不细分；
  默认七等分结果不变；不调用星历、不修改 `Chart`、既有默认法达、
  盘种、界面或 LAP；当时未实现节点主周期细分、节点 AB 版本与第三层
  细分（节点细分、节点 AB 与第三层分别由 ADR-0251、ADR-0258、ADR-0260
  补齐）；桩与真实 DE440s 测试；见
  [ADR-0212](docs/adr/0212-western-firdaria-ab-subperiods.md)；
- 已实现西洋法达节点主周期细分：`FirdariaOptions` 追加
  `include_node_subperiods`（默认 false），`FirdariaSet` 记录该选项；
  在 `Equal` 且开启时，南北交点主周期各分成七个等长子周期，从火星起
  沿迦勒底顺序循环（火星、太阳、金星、水星、月亮、土星、木星），
  北交点每段 3/7 年、南交点每段 2/7 年，年龄与 TDB 起止与行星子周期
  同式连续且末段复用主周期终点；当时 `AbProportional` 与开启选项同时
  使用返回错误（后由 ADR-0258 扩展）；默认关闭时既有结果与
  `firdaria_at` 默认行为不变；不调用星历、不修改 `Chart`、盘种、界面
  或 LAP；桩与真实 DE440s 测试；见
  [ADR-0251](docs/adr/0251-western-firdaria-node-subperiods.md)；
- 已实现西洋法达 AB 节点主周期细分：`AbProportional` 与
  `include_node_subperiods=true` 现在可以组合；AB 下节点主周期按九位
  参与者比例分成九个子周期，从该节点主星起沿本命九位主序列循环
  （主星、南/北交点、其余曜按序列），每位时长为“节点主周期年数 ×
  参与者法达年数 / 75”，首段起点与末段终点对齐主周期，年龄与 TDB
  起止同式；默认 AB（未开节点细分）的节点主周期仍无子周期，经典七等分
  节点细分不变，行星主周期 AB 结果不变；不调用星历、不修改 `Chart`、
  盘种、界面或 LAP；桩与真实 DE440s 测试；见
  [ADR-0258](docs/adr/0258-western-firdaria-ab-node-subperiods.md)；
- 已实现西洋法达第三层细分：`FirdariaOptions` 末尾追加 `max_level`
  （默认 2，接受 1..3；非法报 `firdaria max_level must be in 1..3`），
  `FirdariaSet` 追加 `max_level` 回显，`FirdariaSubperiod` 追加
  `children`，`FirdariaMoment` 追加 `subsubperiod`；`max_level=1` 只返回
  主周期；`max_level=3` 为每个 L2 生成第三层：`Equal` 从 L2 主星起沿
  迦勒底顺序七等分（每段 = L2 时长/7），`AbProportional` 从 L2 主星起
  沿本命九位主序列循环、按参与者法达年数/75 比例九等分；首段起点与
  末段终点对齐父 L2，年龄/TDB 同式；节点 L2 同规则；`firdaria_at` 在
  max_level=3 时返回命中的 `subsubperiod`；默认 max_level=2 结果不变；
  不调用星历、不修改 `Chart`、盘种、界面或 LAP；桩与真实 DE440s 测试；
  见 [ADR-0260](docs/adr/0260-western-firdaria-third-level.md)；
- 已实现西洋法达第四层细分：`FirdariaOptions::max_level` 接受 1..4
  （非法报 `firdaria max_level must be in 1..4`），`FirdariaMoment`
  末尾追加 `subsubsubperiod`；`max_level=4` 时每个 L3 按与其父层相同
  的方法递归生成第四层 `children`：`Equal` 从 L3 主星起沿迦勒底顺序
  七等分（每段 = L3 时长/7），`AbProportional` 从 L3 主星起沿本命九位
  主序列循环、按参与者法达年数/75 比例分成九段；首段起点对齐父 L3
  起点、末段终点对齐父 L3 终点，年龄/TDB 同式；节点 L3 同规则；
  `firdaria_at` 在 max_level=4 时返回命中的 `subsubsubperiod`；
  1/2/3 的既有结果不变；不调用星历、不修改 `Chart`、盘种、界面或 LAP；
  桩与真实 DE440s 测试；见
  [ADR-0320](docs/adr/0320-western-firdaria-fourth-level.md)；
- 已实现西洋法达第五、六层细分：`FirdariaOptions::max_level` 接受 1..6
  （默认仍 2；`firdaria max_level must be in 1..6`），`FirdariaMoment`
  末尾追加 `deeper_subperiods`；`max_level=5/6` 时每个 L4/L5 按父层同一
  规则递归生成第五、六层 `children`（`Equal` 七等分 / `AbProportional`
  九位比例，首末对齐父周期）；`firdaria_at` 第 3..max_level 层逐层匹配，
  第三、四层仍写 `subsubperiod`/`subsubsubperiod`，第五、六层依次压入
  `deeper_subperiods`；1..4 既有结果不变，`max_level=7` 报错；不改
  `Chart`、星历、盘种、界面或 LAP；桩盘（Equal/AB 五、六层结构与路径）
  与真实 DE440s 测试；app 测试中法达视图的旧 `max_level=5` 非法断言改为 7；见
  [ADR-0428](docs/adr/0428-western-firdaria-deeper-levels.md)；
- 已实现应用法达视图与只读 LAP 接入第五、六层：`WesternFirdariaViewModel`
  追加 `subsubsubsubperiod_ruler`/`subsubsubsubsubperiod_ruler`；
  `make_western_firdaria_view_model` 对 `firdaria_at` 的
  `deeper_subperiods` 追加“第五层”“第六层”摘要；主程序在初始与每次
  重建时以 `FirdariaOptions{max_level=6}` 构建法达视图，只读 LAP
  `state.firdaria` 含第三至第六层，`state.firdaria_periods` 与页面、
  盘种、布局、绘制、截图不变；app 测试 `max_level=6` 摘要含第五、六层
  且两个字段回填、非法 7 报错；真实 LAP 启动 7.80 秒含 `… 第五层
  月亮 0.000–0.004 岁 · 第六层 月亮 0.000–0.001 岁`；见
  [ADR-0429](docs/adr/0429-app-firdaria-deep-levels-lap-state.md)；
- 已实现恒星黄道用户自定义 ayanamsa 锚点：新增 `AyanamsaAnchor`
  （参考 TT 与平 ayanamsa）以及 `ayanamsa_deg`/`sidereal_longitude_deg`/
  `tropical_longitude_deg` 的锚点重载；按 `normalize(anchor +
  P03(jd_tt) − P03(anchor.jd_tt) + (True 时 Δψ(jd_tt)))` 传播，`True`
  只在目标日期加章动；锚点两项须有限、kind 已定义；不改既有系统重载、
  `Chart`、`ChartOptions`、星历、盘种、界面或 LAP；桩盘（Lahiri/Fagan
  锚点与系统一致、任意锚点、双向换算/回绕、错误路径）与真实 DE440s
  测试；见 [ADR-0430](docs/adr/0430-ayanamsa-custom-anchor.md)；
- 已实现西洋希腊十年 L1/L2 日周期变体：`DecennialsSubdivision` 追加
  `DayCycleFromL2`/`DayCycleFromL1`；`DayCycleFromL2` 的 L1 仍 129 个月、
  L2–L4 为小年天数循环；`DayCycleFromL1` 每个 L1 为 129 天、L2–L4 为
  日周期；主周期数上限按 L1 日周期估算；名称追加“129 天周期（自 L2）”
  “129 天周期（自 L1）”；默认 `Proportional`、既有 `DayCycle` 与
  `max_level` 1..4 不变；不改 `Chart`、星历、盘种、界面或 LAP；
  桩盘（L2 40 年 210 个 L2、L1 2 年 6 个 L1 与截断、max_level=1）与
  真实 DE440s 测试；见
  [ADR-0431](docs/adr/0431-western-decennials-day-cycle-l1-l2.md)；
- 已实现西洋中世纪连续度数小限命名起点：新增 `MedievalProfectionOrigin`
  （`Ascendant` 默认/`Midheaven`/`Fortune`/`Spirit`/`Sun`/`Moon`）与
  `medieval_profection_origin_name`；`MedievalProfectionOptions` 追加
  `origin`、`MedievalProfectionResult` 追加 `origin` 回显；未给显式黄经
  时按 `origin` 取上升/中天（须有限）、福点/精神点（`hermetic_lots`）
  或太阳/月亮（本命黄经）；显式 `origin_longitude_deg` 保留，但与
  `origin != Ascendant` 冲突报错；不调用星历、不改 `Chart`、既有默认
  结果、盘种、界面或 LAP；桩盘（六种起点、冲突/缺来源错误、名称表）与
  真实 DE440s 测试；见
  [ADR-0432](docs/adr/0432-western-medieval-profection-origins.md)；
- 已实现西洋主限十曜至十二宫头映点与对映点：新增
  `PrimaryDirectionHouseCuspAntiscion`、
  `PrimaryDirectionHouseCuspAntiscionSet` 与
  `primary_directions_to_house_cusp_antiscia(chart, options)`，复用
  `PrimaryDirectionOptions`；方向点取 `house_cusp_antiscia` 十二宫头
  （1..12）映点与对映点黄经并视为黄纬 0，`house` 为来源宫头、`kind`
  区分映点/对映点，十曜按 `frame` 取实际黄纬或 0；按比例半日弧求正逆弧；
  固定 240 条（`body`→`house`→`kind`）；校验继承 `primary_directions`
  与 `house_cusp_antiscia`，错误带 `primary directions to house cusp
  antiscia` 上下文；宫头 1/10 的映点与 `antiscion` 族同黄经时按宫头来源
  分别报告；不含宫头直接黄经、上升/中天映点、恒星、月球虚点、七赫尔墨斯
  点、中点、其他阿拉伯点、其他方向点、其他体系、页面或 LAP；不调用星历、
  不修改 `Chart`、既有主限 API、盘种或界面；桩与真实 DE440s 测试；见
  [ADR-0433](docs/adr/0433-western-primary-direction-house-cusp-antiscia.md)；
- 已实现应用主限方向汇总加入宫头映点与对映点（第 15 族）：在
  `make_western_primary_directions_view_model` 的“映点”之后插入调用
  `primary_directions_to_house_cusp_antiscia(chart, options)`，压入
  “宫头映点”行，复用 `row_value` 汇总条数与直接弧范围（固定 240 条）；
  `rows` 固定 15 行，既有 14 族顺序/文本与四角/`state.primary_angle_directions`
  不变；`state.primary_directions` 含第 15 族；不新增 LAP 键，不改页面、
  盘种或视觉；app 测试核对 15 条标签与固定条数、宫头映点条数同领域、四角
  文本与上升非有限报错；真实 LAP（启动 7.79 秒）含 `宫头映点 240 条 ·
  直接弧 0.313°–86.562°`；见
  [ADR-0434](docs/adr/0434-app-primary-direction-summary-house-cusp-antiscia.md)；
- 已实现西洋相位格局十二宫头参与：新增 `AspectPatternHouseMember`
  （十曜 + 十二宫头，共 22 值）、`AspectPatternWithHouseCusps`、
  `AspectPatternWithHouseCuspsSet` 与
  `aspect_patterns_with_house_cusps(chart, options)`；点位 = 十曜 +
  `chart.houses.cusp_longitudes_deg[0..11]`，不读取 `Chart::angles`；
  几何/容许度沿用 `aspect_patterns`，星群按 22 点、`min_stellium_bodies`
  3..22；用 307 个 10 点覆盖子集复用 `aspect_patterns` 映射去重，星群
  在 22 点单独计算；结果按类型/星座/points 排序；不调用星历、不改
  `Chart`、既有格局 API、盘种、界面或 LAP；桩盘（`{Sun, Moon, House1}`
  大三角与星群、错误路径）与真实 DE440s（纯十曜非星群双向一致、无重复、
  最小 22/23、NaN 宫头）测试；见
  [ADR-0435](docs/adr/0435-western-aspect-patterns-with-house-cusps.md)；
- 已实现应用宫头参与相位格局语义视图及只读 LAP 语义状态：新增
  `make_western_house_cusp_aspect_pattern_view_model(chart, options = {})`
  （调用 `aspect_patterns_with_house_cusps`，十曜 + 十二宫头 22 点，宫头
  成员显示 `第N宫头`）；`WesternViewModel` 追加可选
  `house_cusp_aspect_patterns`；主程序在本命视图初始与每次重建后构建，
  失败打印并留空；只读 LAP 新增 `state.house_cusp_aspect_patterns`；
  既有 `aspect_patterns`/`state.aspect_patterns` 不变；不改变页面、盘种、
  布局、绘制或截图；app 测试（大三角/星群文本、NaN 宫头）与真实 LAP
  （557 条，启动 7.99 秒）验证；见
  [ADR-0436](docs/adr/0436-app-house-cusp-aspect-pattern-view-lap-state.md)；
- 已实现西洋自定义阿拉伯点（Lot）公式领域 API：新增 `LotOperandKind`
  （`ChartPoint` 使用十曜/上升/中天的 `ChartPoint`，`Lot` 使用七赫尔墨斯
  点的 `LotKind`）、`LotOperand`、`CustomLotFormula`（`first`/`second`/
  `third` 与 `sect_flip`，默认 true）、`CustomLotResult`（`day_chart`、
  `longitude_deg`、`zodiac`、`house`）与 `custom_lot(chart, formula)`；
  日生 `first + second − third`，`sect_flip=true` 且夜生改为
  `first + third − second`，结果归一 `[0, 360)` 并给出星座与落宫；昼夜
  判定沿用太阳几何高度，始终需要太阳黄经/黄纬、真黄赤交角 `(0, 90)`、
  GAST 与地点；`ChartPoint` 操作数要求该星曜存在或上升/中天有限，
  `Lot` 操作数按需调用 `hermetic_lots` 并继承其前提，结果落宫需十二宫头
  有限并覆盖；不调用星历、不改 `Chart`、既有 API、相位、盘种、界面或
  LAP；不提供固定 177 项表；桩盘（Fortune/Spirit、自定义 70°/130°、
  无翻转、Lot 操作数与错误路径）与真实 DE440s（七点一致、自定义公式、
  Lot 操作数）测试；见
  [ADR-0437](docs/adr/0437-western-custom-lot-formula.md)；
- 已实现应用七赫尔墨斯点与自定义阿拉伯点语义视图及只读 LAP 语义状态：
  新增 `WesternHermeticLotViewModel`（`day_chart`/`summary`/`positions`/
  `positions_text`）、`WesternCustomLotViewModel`（`day_chart`/`summary`/
  `text`）、`make_western_hermetic_lot_view_model(chart)` 与
  `make_western_custom_lot_view_model(chart, formula)`；七赫尔墨斯点按领域
  顺序生成中文名、星座/度数与落宫文本（摘要 `昼盘/夜盘 · 7 个赫尔墨斯点`）；
  自定义点以调用方公式生成昼夜、黄经三位小数、星座/度数与落宫摘要，主程序
  固定福点公式 `{上升, 月亮, 太阳}`、`sect_flip=true`；`WesternViewModel`
  追加可选 `hermetic_lots` 与 `custom_lot`；主程序本命视图初始与每次重建后
  构建（失败打印 `赫尔墨斯点视图失败`、`自定义阿拉伯点视图失败` 并留空）；
  LAP 新增只读 `state.hermetic_lots`、`state.hermetic_lots_list` 与
  `state.custom_lot`；不改变页面、盘种、布局、绘制或截图；app 测试（7 条
  文本、福点与自定义 `{上升, 金星, 土星}` 公式、NaN 宫头错误）与真实 LAP
  （7 条 127 字符、启动 7.91 秒）验证；见
  [ADR-0438](docs/adr/0438-app-hermetic-custom-lot-view-lap-state.md)；
- 已实现应用命宫/身宫宫度摘要语义视图及只读 LAP 语义状态：
  `ChartViewModel` 追加 `life_self_summary`、`life_self_lines`（2 条）与
  `life_self_text`，由 `make_chart_view_model` 调用
  `life_self_summary(chart)` 填充（查表失败留空、不影响排盘）；摘要
  `命宫 宫支 · 宫主 X · 度主 Y · 身宫 宫支 · 宫主 X · 度主 Y`，两条完整
  文本 `命宫/身宫 宫支 阴阳 宫主 X 度主 Y 宿度 古度`（示例盘
  `命宫 申 阳 宫主 水 度主 水 参水 1.86 古度`）；LAP 新增只读
  `state.life_self` 与 `state.life_self_list`；页面上已有零散命宫/身宫
  文本不变；不改变盘种、布局、绘制或截图；app 测试独立拼装核对与真实
  LAP（启动 7.90 秒）验证；见
  [ADR-0439](docs/adr/0439-app-life-self-view-lap-state.md)；
- 已实现应用七政五行生克与命宫恩用仇难语义视图及只读 LAP 语义状态：
  `ChartViewModel` 追加 `wuxing_summary`、`wuxing_relations`（4 条）与
  `wuxing_text`，由 `make_chart_view_model` 调用
  `life_palace_wuxing_relations(chart.life.palace)` 并按 `ChartBody` 顺序
  生成恩、用、仇、难星曜文本（失败留空、不影响排盘）；摘要如
  `命宫 申 水 · 恩 金 · 用 木、炁 · 仇 火、罗 · 难 土、计`（午/未命宫
  五行项记作太阳/太阴）；LAP 新增只读 `state.wuxing_relations` 与
  `state.wuxing_relations_list`；不改变页面、盘种、布局、绘制或截图；
  app 测试独立拼装核对与真实 LAP（启动 8.03 秒）验证；见
  [ADR-0440](docs/adr/0440-app-wuxing-relations-view-lap-state.md)；
- 已实现应用七政升殿语义视图及只读 LAP 语义状态：`ChartViewModel` 追加
  `dian_summary`、`dian_bodies` 与 `dian_text`，由 `make_chart_view_model`
  对每颗星调用三参数 `dignity_set(body, palace, mansion)` 筛选
  `DignityState::Dian`（按 `ChartBody` 顺序收集 `星曜单字 宿名` 条目），
  摘要 `升殿 N 曜` 或 `无升殿`（查表失败时留空、不影响排盘）；
  `BodyRow::dignity` 仍只显示六种宫支表状态；LAP 新增只读 `state.dian`
  与 `state.dian_list`；不改变页面、盘种、布局、绘制或截图；app 测试
  独立筛选核对与真实 LAP（启动 7.91 秒，`升殿 1 曜`、`木 井`）验证；
  见 [ADR-0441](docs/adr/0441-app-dian-dignity-view-lap-state.md)；
- 已实现恒星黄道 Spica 定义动态 ayanamsa：新增
  `qizheng::western::spica_ayanamsa_deg(provider, jd_tdb)`（角宿一视黄经
  减 180°）、`SpicaSiderealChart` 与 `spica_sidereal_chart(provider, chart)`
  （位于 `qizheng_ephemeris`）；按 `sidereal_chart` 相同规则换算十曜
  黄经/星座/速度、上升/中天与十二宫宫头，黄纬/落宫/相位保留，ayanamsa
  速度取 TDB ±0.5 天中心差分；输入须未标记恒星黄道，结果
  `request.options.sidereal` 保持关闭（Spica 模式不以 `SiderealOptions`
  记录）；不改 `AyanamsaSystem`/核心 `ayanamsa` 函数、自定义锚点、应用
  或 LAP；真实 DE440s 测试（Spica 恒星黄经 180°、换算一致与错误路径）；
  见 [ADR-0442](docs/adr/0442-western-spica-defined-ayanamsa.md)；
- 已实现应用 Spica 定义动态 ayanamsa 恒星黄道视图及只读 LAP 语义状态：
  新增 `WesternSpicaSiderealChartViewModel`
  （`ayanamsa_deg`/`ayanamsa_speed_deg_per_day`/`summary`/`entries`/
  `entries_text`）与 `make_western_spica_sidereal_chart_view_model(provider,
  chart)`；调用 `spica_sidereal_chart` 生成 12 条 `锚点 本命 X° 恒星 Y°`
  文本与 `恒星黄道 · Spica 定义 · 黄经偏移 N.NNN° · 12 锚点` 摘要；
  `WesternViewModel` 追加可选 `spica_sidereal_chart`，主程序本命视图初始
  与每次重建后构建（失败打印 `Spica 恒星黄道视图失败` 并留空）；LAP 新增
  只读 `state.spica_sidereal_chart` 与 `state.spica_sidereal_chart_list`；
  既有恒星黄道（system/kind）视图/状态与页面、盘种、布局、绘制、截图
  不变；app 测试（桩 provider，12 条/摘要/字段/错误路径）与真实 LAP
  （启动 7.91 秒，`黄经偏移 24.199°`，12 条 343 字符）验证；见
  [ADR-0443](docs/adr/0443-app-spica-sidereal-view-lap-state.md)；
- 已实现西洋相位格局七赫尔墨斯点参与：新增 `AspectPatternLotMember`
  （十曜 + 福点、精神点、爱欲点、必然点、勇气点、胜利点、复仇点，共 17
  值）、`AspectPatternWithHermeticLots`、`AspectPatternWithHermeticLotsSet`
  与 `aspect_patterns_with_hermetic_lots(chart, options = {})`；点位 =
  十曜 + `hermetic_lots` 七点，继承其全部前提（七古典行星、上升/宫头、
  地球定向、真黄赤交角与地点），`day_chart` 回显；几何/容许度沿用
  `aspect_patterns`，星群按 17 点、`min_stellium_bodies` 3..17；用 66 个
  10 点覆盖子集（离线验证覆盖全部 C(17,5)=6188 个 5 点子集）复用
  `aspect_patterns` 映射去重，星群在 17 点单独计算；结果按类型/星座/
  points 排序；不调用星历、不改 `Chart`、既有格局 API、盘种、界面或
  LAP；桩盘（`{Sun, Moon, Mercury}` 大三角、星群、十曜双向一致、错误
  路径）与真实 DE440s 测试；见
  [ADR-0444](docs/adr/0444-western-aspect-patterns-with-hermetic-lots.md)；
- 已实现应用七赫尔墨斯点参与相位格局语义视图及只读 LAP 语义状态：
  新增 `make_western_hermetic_lot_aspect_pattern_view_model(chart,
  options = {})`（调用 `aspect_patterns_with_hermetic_lots`，十曜 + 七点
  17 点，七点成员显示 `lot_name` 名称）；`WesternViewModel` 追加可选
  `hermetic_lot_aspect_patterns`；主程序本命视图初始与每次重建后构建
  （失败打印 `赫尔墨斯点参与相位格局视图失败` 并留空）；LAP 新增只读
  `state.hermetic_lot_aspect_patterns`；既有十曜/宫头参与视图与状态、
  页面、盘种、布局、绘制或截图不变；app 测试（17 点桩盘大三角/星群/
  摘要、NaN 宫头/体）与真实 LAP（51 条、922 字符、启动 7.91 秒）验证；
  [ADR-0445](docs/adr/0445-app-hermetic-lot-aspect-pattern-view-lap-state.md)；
- 已实现西洋相位格局四辅助点参与：新增
  `AspectPatternAuxiliaryPointMember`（十曜 + 宿命点、反宿命点、东升点、
  西降点，共 14 值）、`AspectPatternWithAuxiliaryPoints`、
  `AspectPatternWithAuxiliaryPointsSet`（`options`/`point_count`/
  `local_sidereal_deg`/`true_obliquity_deg`/`latitude_deg`/`patterns`）与
  `aspect_patterns_with_auxiliary_points(chart, options = {})`；点位 = 十曜 +
  `auxiliary_points` 四辅助点，继承其前提并回显当地恒星时/真黄赤交角/
  纬度；几何/容许度沿用 `aspect_patterns`，星群按 14 点、
  `min_stellium_bodies` 3..14；用 22 个 10 点覆盖子集（离线验证覆盖全部
  C(14,5)=2002 个 5 点子集）复用 `aspect_patterns` 映射去重，星群在 14 点
  单独计算；结果按类型/星座/points 排序；不调用星历、不改 `Chart`、
  既有格局 API、盘种、界面或 LAP；桩盘（`{Sun, Mars, Neptune}` 大三角、
  十曜双向一致、错误路径）与真实 DE440s 测试；见
  [ADR-0446](docs/adr/0446-western-aspect-patterns-with-auxiliary-points.md)；
- 已实现应用四辅助点参与相位格局语义视图及只读 LAP 语义状态：新增
  `make_western_auxiliary_point_aspect_pattern_view_model(chart,
  options = {})`（调用 `aspect_patterns_with_auxiliary_points`，十曜 +
  四辅助点 14 点，辅助点成员显示 `auxiliary_point_name` 名称）；
  `WesternViewModel` 追加可选 `auxiliary_point_aspect_patterns`；主程序
  本命视图初始与每次重建后构建（失败打印 `辅助点参与相位格局视图失败`
  并留空）；LAP 新增只读 `state.auxiliary_point_aspect_patterns`；既有
  十曜/宫头/七赫尔墨斯点参与视图与状态、页面、盘种、布局、绘制或截图
  不变；app 测试（14 点桩盘大三角/摘要、NaN 宫头/GAST）与真实 LAP
  （109 条、2091 字符、启动 7.96 秒）验证；见
  [ADR-0447](docs/adr/0447-app-auxiliary-point-aspect-pattern-view-lap-state.md)；
- 已实现恒星黄道通用恒星定义动态 ayanamsa：新增
  `qizheng::western::star_ayanamsa_deg(provider, star,
  sidereal_longitude_deg, jd_tdb)`（任意 `FixedStar` 视黄经减指定恒星
  黄经）、`StarDefinedSiderealChart` 与
  `star_sidereal_chart(provider, star, sidereal_longitude_deg, chart)`
  （位于 `qizheng_ephemeris`）；按 `sidereal_chart` 相同规则换算十曜
  黄经/星座/速度、上升/中天与十二宫宫头，黄纬/落宫/相位保留，回显所用
  恒星与指定黄经；输入须未标记恒星黄道，结果 `request.options.sidereal`
  保持关闭；不改 Spica 特例、`AyanamsaSystem`/`SiderealOptions`、核心
  `ayanamsa` 函数、应用或 LAP；真实 DE440s 测试（Spica+180 等价、
  Regulus+150、错误路径）；见
  [ADR-0448](docs/adr/0448-western-star-defined-ayanamsa.md)；
- 已实现应用通用恒星定义动态 ayanamsa 参数化语义视图：新增
  `WesternStarDefinedSiderealChartViewModel`（`star`/
  `sidereal_longitude_deg`/`ayanamsa_deg`/`ayanamsa_speed_deg_per_day`/
  `summary`/`entries`/`entries_text`）与
  `make_western_star_defined_sidereal_chart_view_model(provider, chart,
  star, sidereal_longitude_deg)`；以 `star_sidereal_chart` 换算整盘并回显
  定义，生成 12 条 `锚点 本命 X° 恒星 Y°` 文本与
  `恒星黄道 · <星名> 定义 N.NNN° · 黄经偏移 N.NNN° · 12 锚点` 摘要；
  参数化视图（无固定默认恒星/黄经），主程序不自动构建、不新增 LAP 状态；
  不改 Spica/system-kind 视图、页面、盘种、布局、绘制或截图；app 测试
  （Spica+180 与 Spica 视图等价、Regulus+150 与领域一致、非法恒星/NaN
  指定黄经/已标记恒星盘错误）验证；见
  [ADR-0449](docs/adr/0449-app-star-defined-sidereal-view.md)；
- 已实现应用通用恒星定义动态 ayanamsa 启动选项与只读 LAP 语义状态：
  新增启动参数 `--star-defined-ayanamsa STAR:DEG`（默认关闭；星名按固定
  恒星目录英文名归一化匹配，忽略大小写/空格/连字符/下划线，黄经须有限）与
  `StarDefinedAyanamsaOption`；启用时主程序在本命视图初始与每次重建后调用
  `make_western_star_defined_sidereal_chart_view_model` 写入
  `WesternViewModel::star_defined_sidereal_chart`（失败打印
  `通用恒星定义视图失败` 并留空）；LAP 新增只读
  `state.star_defined_sidereal_chart` 与
  `state.star_defined_sidereal_chart_list`（默认关闭时为空）；不改既有
  Spica/system-kind 视图/状态、页面、盘种、布局、绘制或截图；真实 LAP
  （`regulus:150` 摘要 `恒星黄道 · Regulus 定义 150.000° · 黄经偏移
  0.190° · 12 锚点`、12 条 344 字符，默认空，非法参数退出 2）验证；见
  [ADR-0450](docs/adr/0450-app-star-defined-ayanamsa-option-lap-state.md)；
- 已实现恒星黄道自定义锚点接入 `SiderealOptions`/`build_chart`：
  `SiderealOptions` 追加 `std::optional<AyanamsaAnchor> anchor`（有值优先于
  `system`，`enabled=false` 时忽略）；新增 `AnchoredSiderealChart` 与
  `sidereal_chart(chart, anchor, kind)` 重载（以
  `ayanamsa_deg(jd_tt, anchor, kind)` 求偏移并按既有规则换算整盘，回显
  anchor/kind/速度，结果 `request.options.sidereal` 置 enabled/kind/anchor）；
  `build_chart` 恒星分支在 anchor 有值时优先调用锚点重载；不改既有
  system/kind 重载、`SiderealChart`、`Chart` 布局、`AyanamsaSystem`、应用
  或 LAP；桩测试（Lahiri 锚点等价、回显、NaN/已标记错误、`build_chart`
  锚点与 `enabled=false` 热带）验证；见
  [ADR-0451](docs/adr/0451-western-sidereal-anchor-chart-options.md)；
- 已实现应用自定义 ayanamsa 锚点视图、启动选项与只读 LAP 语义状态：
  新增 `WesternAnchoredSiderealChartViewModel`
  （`anchor`/`kind`/`ayanamsa_deg`/`ayanamsa_speed_deg_per_day`/`summary`/
  `entries`/`entries_text`）与
  `make_western_anchored_sidereal_chart_view_model(chart, anchor,
  kind = True)`；以 `sidereal_chart(chart, anchor, kind)` 换算整盘并回显
  定义，生成 12 条 `锚点 本命 X° 恒星 Y°` 与 `恒星黄道 · 自定义锚点 JD
  N.NNN N.NNN° · 真/平 · 黄经偏移 N.NNN° · 12 锚点` 摘要；新增启动参数
  `--ayanamsa-anchor JD:DEG`（默认关闭，与 `--ayanamsa-kind` 配合），主
  程序本命视图初始与每次重建后构建并写入
  `WesternViewModel::anchored_sidereal_chart`（失败打印
  `自定义锚点恒星黄道视图失败` 并留空）；LAP 新增只读
  `state.anchored_sidereal_chart`/`state.anchored_sidereal_chart_list`；
  不改既有 Spica/system-kind/通用恒星定义视图/状态、页面、盘种、布局、
  绘制或截图；app 测试（锚点与领域一致、NaN/已标记错误）与真实 LAP
  （`2451545:23.85` 摘要黄经偏移 24.213°、12 条 343 字符；默认空；非法
  参数退出 2）验证；见
  [ADR-0452](docs/adr/0452-app-anchored-sidereal-view-lap-state.md)；
- 已实现西洋十二宫头之间入相/出相相位：新增 `HouseCuspPhasedAspect`
  （`first`/`second` 1..12、`kind`/`exact_angle_deg`/`separation_deg`/
  `orb_deg`/`application`）、`HouseCuspPhasedAspectSet` 与
  `house_cusp_phased_aspects(chart, orbs = {})`；对 66 对宫头（`first <
  second`）按 `AspectOrbs` 取最佳主相位（每对至多一条、按对升序），宫头
  速度由 `earth_orientation`/`house_cusps` 在 UT1/TT ±0.001 天重算并中心
  差分（恒星黄道减 ayanamsa 速度、`anchor` 优先）；`aspect_application`
  判入相/出相；需要 UT1/TT、地点、宫头与宫制合法；不读取 `Chart::aspects`、
  不调用星历、不改 `Chart`/既有 API/应用/LAP；桩盘（成员/顺序/无重复/
  orb 关系、自定义或负 orbs、NaN 宫头/UT1、非法纬度/宫制、Lahiri 与锚点
  一致）与真实 DE440s 测试；见
  [ADR-0453](docs/adr/0453-western-house-cusp-phased-aspects.md)；
- 已实现应用宫头之间入相/出相语义视图及只读 LAP 语义状态：新增
  `make_western_house_cusp_phased_aspect_view_model(chart, orbs = {})`
  （复用 `WesternPhasedAspectViewModel`），以 `house_cusp_phased_aspects`
  生成 `第N宫头 相位名 第M宫头 入相/出相 分离 X° 偏差 Y°` 文本与
  `12 宫头 · 相位容许度 · N 条入相出相相位` 摘要；`WesternViewModel`
  追加可选 `house_cusp_phased_aspects`；主程序本命视图初始与每次重建后
  构建（失败打印 `宫头之间入相出相视图失败` 并留空）；LAP 新增只读
  `state.house_cusp_phased_aspects` 与
  `state.house_cusp_phased_aspects_list`；不改既有星体/恒星入相出相视图
  与状态、页面、盘种、布局、绘制或截图；app 测试（逐条/摘要/NaN 宫头/
  自定义 orbs）与真实 LAP（42 条、1668 字符、启动 7.96 秒）验证；见
  [ADR-0454](docs/adr/0454-app-house-cusp-phased-aspect-view-lap-state.md)；
- 已实现西洋主限时间键具名枚举、选项工厂与应用选项回显：新增
  `PrimaryDirectionTimeKey`（`Ptolemy`/`Naibod`）、
  `primary_direction_time_key_name`、`primary_direction_arc_deg_per_year`
  （Ptolemy `1.0`、Naibod `360/365.2422`≈`0.9856473`、未知 `0.0`）与
  `primary_direction_options_for_time_key`（只设速率，未知键交主限 API
  报错）；`make_western_primary_directions_view_model` 增加
  `PrimaryDirectionOptions` 参数（默认不变）并在
  `WesternPrimaryDirectionsViewModel` 回显 `arc_deg_per_year`/`year_days`/
  `frame`；主程序新增 `--primary-direction-time-key NAME`（`ptolemy` 默认
  或 `naibod`，非法值退出 2），LAP 新增只读
  `state.primary_direction_options`（默认 `Ptolemy 键 · 1.000000°/年 ·
  365.2422 天/年 · 实际位置`；Naibod 为 `Naibod 键 · 0.985647°/年 · …`；
  未知速率 `自定义速率`，主限视图不可用时为空）；不改既有主限弧算法、
  结果、视图行、`state.primary_directions`/`state.primary_angle_directions`、
  页面、盘种、布局、绘制或截图；桩盘（名称/速率/工厂/未知枚举）、应用
  （默认/Naibod 回显、rows 与四角文本一致、零速率报错）与真实 LAP
  （默认/naibod 启动 7.94/7.89 秒，主限汇总 494 字符，非法 mars 退出 2）
  验证；见 [ADR-0455](docs/adr/0455-western-primary-direction-time-key.md)；
- 已实现西洋主限 Cardan 时间键：`PrimaryDirectionTimeKey` 追加 `Cardan`，
  `primary_direction_time_key_name` 返回 `Cardan 键`，
  `primary_direction_arc_deg_per_year` 返回 `59′12″`
  （`(59×60+12)/3600` ≈ `0.9866667`）；`primary_direction_options_for_time_key`
  对该键设置速率并保持 `year_days=365.2422`/`InMundo`；主程序
  `--primary-direction-time-key` 接受 `cardan` 与 `Cardan 键`，LAP
  `state.primary_direction_options` 回显 `Cardan 键 · 0.986667°/年 ·
  365.2422 天/年 · 实际位置`；不改既有 Ptolemy/Naibod 速率、主限弧算法
  与结果、视图行、页面或盘种；桩盘（名称/速率/工厂）、应用（视图回显、
  15 行与四角文本一致）与真实 LAP（cardan 启动 7.88 秒、主限汇总 494
  字符、非法 mars 退出 2）验证；见
  [ADR-0456](docs/adr/0456-western-primary-direction-cardan-time-key.md)；
- 已实现应用主限四角方向年数与符号 TDB 日期视图：`WesternPrimaryDirectionsViewModel`
  新增 `angle_years`（与 `angle_directions` 同序的 40 条
  `日→中天 直接 X.XXX 年（JD N.NNN） 逆向 Y.YYY 年（JD M.MMM）`，
  逆向年数非负），在既有四角方向循环中按选项速率/年天数生成；主程序新增
  只读 LAP `state.primary_angle_years`；不改既有 `angle_directions`/
  `state.primary_directions`/`state.primary_angle_directions`、页面或盘种；
  app 测试（默认首条与领域独立格式化一致、Naibod/Cardan 与默认不同）与
  真实 LAP（默认/naibod/cardan 均 40 条 2569 字符，首条 176.448/179.018/
  178.833 年）验证；见
  [ADR-0457](docs/adr/0457-app-primary-angle-years-view-lap-state.md)；
- 已实现西洋主限固定恒星至四角点：在 `western_stars.hpp`（实现属于
  `qizheng_ephemeris`）新增 `PrimaryDirectionFromStar`、
  `PrimaryDirectionFromStarSet` 与
  `primary_directions_from_fixed_stars(provider, chart, options,
  star_options)`；六十 BSC5 子集恒星取 `fixed_star_position`
  （`InMundo` 直接使用位置的真赤道 RA/δ，`InZodiaco` 只用真黄经、黄纬
  视为 0 并按本命真黄赤交角换算），由 `AD = asin(tan φ tan δ)`、
  `OA`/`OD` 与 RAMC 求中天/天底/上升/下降四角弧，最多 240 条；不可
  升落（`tan φ tan δ` 超出 `[-1,1]`）或天球极/半天弧退化的恒星跳过；
  只读本命 TDB、GAST、真黄赤交角、地理经纬度与 `fixed_star_position`，
  不读取十曜、宫头、速度或 `Chart::aspects`，不调用
  `primary_directions`，不修改 `Chart`、既有主限 API、盘种或界面；
  错误带 `primary directions from fixed stars` 上下文；不包含十曜至
  恒星、恒星之间、恒星至其他方向点、其他体系、解释或页面/LAP；真实
  DE440s 测试；见
  [ADR-0458](docs/adr/0458-western-primary-direction-from-fixed-stars.md)；
- 已实现应用固定恒星至四角点主限语义视图及只读 LAP 状态：新增
  `WesternFixedStarAngleDirectionsViewModel`（`summary`/`entries`/
  `entries_text`）与
  `make_western_fixed_star_angle_directions_view_model(provider, chart,
  options = {}, star_options = {})`，调用
  `primary_directions_from_fixed_stars` 生成 `Achernar→中天 直接
  324.431° 324.431 年 逆向 35.569° 35.569 年`、摘要 `60 颗固定恒星 ·
  4 角点 · N 条主限方向` 与 `entries_text`；`WesternViewModel` 追加可选
  `fixed_star_angle_directions`，主程序本命视图初始与每次重建后构建
  （失败打印 `固定恒星四角主限视图失败` 并留空）；LAP 新增只读
  `state.fixed_star_angle_directions` 与
  `state.fixed_star_angle_directions_list`；不改既有固定恒星/主限视图
  与状态、页面或盘种；app 测试（桩 provider 独立拼装一致、零速率报错）
  与真实 LAP（240 条 13409 字符，首条 `Achernar→中天 直接 324.431°
  324.431 年 逆向 35.569° 35.569 年`，启动 7.78 秒）验证；见
  [ADR-0459](docs/adr/0459-app-fixed-star-angle-primary-directions-view-lap-state.md)；
- 已实现西洋主限固定恒星之间（Placidus 比例半日弧）：在
  `western_stars.hpp`（实现属于 `qizheng_ephemeris`）新增
  `PrimaryDirectionStarPair`、`PrimaryDirectionStarPairSet` 与
  `primary_directions_between_fixed_stars(provider, chart, options,
  star_options)`；六十 BSC5 子集恒星取 `fixed_star_position`
  （`InMundo` 直接使用位置真赤道 RA/δ，`InZodiaco` 只用真黄经、黄纬
  视为 0 并按本命真黄赤交角换算），按 `AD = asin(tan φ tan δ)`、
  日/夜半弧与子午距求 Placidus 比例半日弧；对每对有序
  `(significator, promissor)` 求正逆弧、年数与符号 TDB，最多 3540 条；
  不可升落（`tan φ tan δ` 超出 `[-1,1]`）或天球极/半天弧/子午距退化的
  恒星跳过；只读本命 TDB、GAST、交角、地点与恒星位置，不读十曜、宫头、
  速度或 `Chart::aspects`，不调用其他主限 API，不修改 `Chart`、既有主限
  API、盘种或界面；错误带 `primary directions between fixed stars`
  上下文；真实 DE440s 测试；见
  [ADR-0460](docs/adr/0460-western-primary-direction-between-fixed-stars.md)；
- 已实现应用固定恒星之间主限语义视图及只读 LAP 状态：新增
  `WesternFixedStarPairDirectionsViewModel`（`summary`/`entries`/
  `entries_text`）与
  `make_western_fixed_star_pair_directions_view_model(provider, chart,
  options = {}, star_options = {})`，调用
  `primary_directions_between_fixed_stars` 生成 `Achernar→Acubens 直接
  39.159° 39.159 年 逆向 39.159° 39.159 年`、摘要 `60 颗固定恒星 ·
  N 条主限弧` 与 `entries_text`；`WesternViewModel` 追加可选
  `fixed_star_pair_directions`，主程序本命视图初始与每次重建后构建
  （失败打印 `固定恒星之间主限视图失败` 并留空）；LAP 新增只读
  `state.fixed_star_pair_directions` 与
  `state.fixed_star_pair_directions_list`；不改既有固定恒星/主限视图
  与状态、页面或盘种；app 测试（桩 provider 独立拼装一致、零速率报错）
  与真实 LAP（3540 条 202671 字符，首条 `Achernar→Acubens 直接
  39.159° 39.159 年 逆向 39.159° 39.159 年`，启动 7.97 秒）验证；见
  [ADR-0461](docs/adr/0461-app-fixed-star-pair-primary-directions-view-lap-state.md)；
- 已实现西洋主限固定恒星至十二宫头：在 `western_stars.hpp`（实现属于
  `qizheng_ephemeris`）新增 `PrimaryDirectionStarCusp`、
  `PrimaryDirectionStarCuspSet` 与
  `primary_directions_from_fixed_stars_to_house_cusps(provider, chart,
  options, star_options)`；六十 BSC5 子集恒星取 `fixed_star_position`
  （`InMundo` 直接使用位置真赤道 RA/δ，`InZodiaco` 只用真黄经、黄纬
  视为 0 并按本命真黄赤交角换算），角宫头 1/4/7/10 沿用四角点弧，其余
  宫头取 `chart.houses.cusp_longitudes_deg` 并黄纬视为 0 按 Placidus
  比例半日弧，最多 720 条；不可升落/半天弧退化的恒星跳过；只读本命
  TDB、GAST、交角、地点、本命宫头与恒星位置，不读十曜、速度或
  `Chart::aspects`，不调用其他主限 API，不修改 `Chart`、既有主限 API、
  盘种或界面；错误带
  `primary directions from fixed stars to house cusps` 上下文；真实
  DE440s 测试；见
  [ADR-0462](docs/adr/0462-western-primary-direction-fixed-stars-to-house-cusps.md)；
- 已实现应用固定恒星至十二宫头主限语义视图及只读 LAP 状态：新增
  `WesternFixedStarCuspDirectionsViewModel`（`summary`/`entries`/
  `entries_text`）与
  `make_western_fixed_star_cusp_directions_view_model(provider, chart,
  options = {}, star_options = {})`，调用
  `primary_directions_from_fixed_stars_to_house_cusps` 生成
  `Achernar→第1宫 直接 234.431° 234.431 年 逆向 125.569° 125.569 年`、
  摘要 `60 颗固定恒星 · 12 宫头 · N 条主限方向` 与 `entries_text`；
  `WesternViewModel` 追加可选 `fixed_star_cusp_directions`，主程序本命
  视图初始与每次重建后构建（失败打印 `固定恒星宫头主限视图失败` 并留空）；
  LAP 新增只读 `state.fixed_star_cusp_directions` 与
  `state.fixed_star_cusp_directions_list`；不改既有固定恒星/主限视图与
  状态、页面或盘种；app 测试（桩 provider 独立拼装一致、零速率报错）与
  真实 LAP（720 条 39341 字符，首条 `Achernar→第1宫 直接 234.431°
  234.431 年 逆向 125.569° 125.569 年`，启动 8.02 秒）验证；见
  [ADR-0463](docs/adr/0463-app-fixed-star-cusp-primary-directions-view-lap-state.md)；
- 已实现西洋主限固定恒星至七赫尔墨斯点：在 `western_stars.hpp`（实现
  属于 `qizheng_ephemeris`）新增 `PrimaryDirectionStarLot`、
  `PrimaryDirectionStarLotSet` 与
  `primary_directions_from_fixed_stars_to_hermetic_lots(provider, chart,
  options, star_options)`；六十 BSC5 子集恒星取 `fixed_star_position`
  （`InMundo` 直接使用位置真赤道 RA/δ，`InZodiaco` 只用真黄经、黄纬
  视为 0 并按本命真黄赤交角换算），方向点取 `hermetic_lots(chart)` 的
  七个黄经（黄纬视为 0），按 Placidus 比例半日弧求正逆弧、年数与符号
  TDB，最多 420 条；需要 `hermetic_lots` 前提；不可升落/半天弧退化的
  恒星跳过；只读本命 TDB、GAST、交角、地点、七点与恒星位置，不读
  速度或 `Chart::aspects`，不调用其他主限 API，不修改 `Chart`、既有
  主限 API、盘种或界面；错误带
  `primary directions from fixed stars to hermetic lots` 上下文；真实
  DE440s 测试；见
  [ADR-0464](docs/adr/0464-western-primary-direction-fixed-stars-to-hermetic-lots.md)；
- 已实现应用固定恒星至七赫尔墨斯点主限语义视图及只读 LAP 状态：新增
  `WesternFixedStarLotDirectionsViewModel`（`summary`/`entries`/
  `entries_text`）与
  `make_western_fixed_star_lot_directions_view_model(provider, chart,
  options = {}, star_options = {})`，调用
  `primary_directions_from_fixed_stars_to_hermetic_lots` 生成
  `Achernar→福点 直接 46.884° 46.884 年 逆向 46.884° 46.884 年`、摘要
  `60 颗固定恒星 · 7 赫尔墨斯点 · N 条主限方向` 与 `entries_text`；
  `WesternViewModel` 追加可选 `fixed_star_lot_directions`，主程序本命
  视图初始与每次重建后构建（失败打印 `固定恒星七点主限视图失败` 并留空）；
  LAP 新增只读 `state.fixed_star_lot_directions` 与
  `state.fixed_star_lot_directions_list`；不改既有固定恒星/主限视图与
  状态、页面或盘种；app 测试（桩 provider 独立拼装一致、零速率报错）与
  真实 LAP（420 条 22290 字符，首条 `Achernar→福点 直接 46.884°
  46.884 年 逆向 46.884° 46.884 年`，启动 7.96 秒）验证；见
  [ADR-0465](docs/adr/0465-app-fixed-star-lot-primary-directions-view-lap-state.md)；
- 已实现地球定向与恒星时下沉 tyme4cpp 1.6.0：tyme4cpp 新增
  `tyme/time/sidereal.h/.cpp`（`EarthOrientation`、`earth_orientation`、
  `local_apparent_sidereal_time_deg`；IAU 2006 ERA/GMST、IAU 2000B
  章动与真黄赤交角），登记 sources/CMake/聚合头/测试/ABI/文档；
  qizheng `src/sidereal.cpp` 改为调用 `tyme::time` 的薄适配层，
  `qizheng/sidereal.hpp` 公共 API/ABI 与错误上下文不变（仅更新注释），
  不改星历、盘种、界面或 LAP；tyme4cpp CTest 6/6（含新增 sidereal
  测试）与 qizheng 三套构建/CTest 通过；见
  [ADR-0466](docs/adr/0466-qizheng-earth-orientation-tyme4cpp.md)；
- 已实现西洋恒星黄道 Krishnamurti（KP）体系：`AyanamsaSystem` 追加
  `Krishnamurti`，`src/ayanamsa.cpp` 以 J1900.0（JD 2415020.0 TT）的
  公开锚点 `22°21′50″` 按既有 IAU 2006/P03 总进动传播（不使用 KP 的
  Newcomb 线性年率；`True` 仍加 IAU 2000B 黄经章动），名称返回
  `Krishnamurti`；应用 `--ayanamsa-system` 接受 `krishnamurti`/`kp`
  （及 `Krishnamurti`），默认仍 Fagan/Bradley；原把枚举 2 当非法的测试
  改用 99；新增领域锚点/名称/与 Lahiri 差恒定测试、应用
  Krishnamurti+Mean 视图测试与真实 LAP（`恒星黄道 · Krishnamurti · 平 ·
  黄经偏移 24.122° · 12 锚点`，首条 `太阳 本命 238.922° 恒星 214.800°`，
  启动 8.33 秒）；不改既有 Fagan/Bradley、Lahiri 值、视图/LAP 格式、
  页面或盘种；见
  [ADR-0467](docs/adr/0467-western-ayanamsa-krishnamurti.md)；
- 已实现西洋主限固定恒星至四辅助点：在 `western_stars.hpp`（实现属于
  `qizheng_ephemeris`）新增 `PrimaryDirectionStarAuxiliaryPoint`、
  `PrimaryDirectionStarAuxiliaryPointSet` 与
  `primary_directions_from_fixed_stars_to_auxiliary_points(provider,
  chart, options, star_options)`；六十 BSC5 子集恒星取
  `fixed_star_position`（`InMundo` 直接使用位置真赤道 RA/δ，`InZodiaco`
  只用真黄经、黄纬视为 0 并按本命真黄赤交角换算），方向点取
  `auxiliary_points(chart)` 四点黄经（黄纬视为 0），按 Placidus 比例
  半日弧求正逆弧、年数与符号 TDB，最多 240 条；需要辅助点前提；不可
  升落/半天弧退化的恒星跳过；只读本命 TDB、GAST、交角、地点、四点与
  恒星位置，不读速度或 `Chart::aspects`，不调用其他主限 API，不修改
  `Chart`、既有主限 API、盘种或界面；错误带
  `primary directions from fixed stars to auxiliary points` 上下文；真实
  DE440s 测试；见
  [ADR-0468](docs/adr/0468-western-primary-direction-fixed-stars-to-auxiliary-points.md)；
- 已实现应用固定恒星至四辅助点主限语义视图及只读 LAP 状态：新增
  `WesternFixedStarAuxiliaryPointDirectionsViewModel`（`summary`/`entries`/
  `entries_text`）与
  `make_western_fixed_star_auxiliary_point_directions_view_model(provider,
  chart, options = {}, star_options = {})`，调用
  `primary_directions_from_fixed_stars_to_auxiliary_points` 生成
  `Achernar→宿命点 直接 24.681° 24.681 年 逆向 24.681° 24.681 年`、摘要
  `60 颗固定恒星 · 4 辅助点 · N 条主限方向` 与 `entries_text`；
  `WesternViewModel` 追加可选
  `fixed_star_auxiliary_point_directions`，主程序本命视图初始与每次重建后
  构建（失败打印 `固定恒星辅助点主限视图失败` 并留空）；LAP 新增只读
  `state.fixed_star_auxiliary_point_directions` 与
  `state.fixed_star_auxiliary_point_directions_list`；不改既有固定恒星/
  主限视图与状态、页面或盘种；app 测试（桩 provider 独立拼装一致、零速率
  报错）与真实 LAP（240 条 12893 字符，首条 `Achernar→宿命点 直接
  24.681° 24.681 年 逆向 24.681° 24.681 年`，启动 7.92 秒）验证；见
  [ADR-0469](docs/adr/0469-app-fixed-star-auxiliary-point-directions-view-lap-state.md)；
- 已实现西洋恒星黄道 Raman 体系：`AyanamsaSystem` 追加 `Raman`，
  `src/ayanamsa.cpp` 以 J1912.0（JD 2419403.0 TT）的公开锚点
  `21°11′29″` 按既有 IAU 2006/P03 总进动传播（不使用 Raman 自身线性
  年率；`True` 仍加 IAU 2000B 黄经章动），名称返回 `Raman`；应用
  `--ayanamsa-system` 接受 `raman`（及 `Raman`），默认仍
  Fagan/Bradley；新增领域锚点/名称/与 Lahiri 差恒定测试、应用
  Raman+Mean 视图测试与真实 LAP（`恒星黄道 · Raman · 平 · 黄经偏移
  22.782° · 12 锚点`，首条 `太阳 本命 238.922° 恒星 216.140°`，启动
  8.61 秒）；不改既有 Fagan/Bradley、Lahiri、Krishnamurti 值、视图/LAP
  格式、页面或盘种；见
  [ADR-0470](docs/adr/0470-western-ayanamsa-raman.md)；
- 已实现西洋主限固定恒星至本命中点：在 `western_stars.hpp`（实现属于
  `qizheng_ephemeris`）新增 `PrimaryDirectionStarMidpoint`、
  `PrimaryDirectionStarMidpointSet` 与
  `primary_directions_from_fixed_stars_to_midpoints(provider, chart,
  options, star_options)`；六十 BSC5 子集恒星取 `fixed_star_position`
  （`InMundo` 直接使用位置真赤道 RA/δ，`InZodiaco` 只用真黄经、黄纬视为 0
  并按本命真黄赤交角换算），方向点取 `chart_midpoints(chart)` 66 对中点的
  `direct_longitude_deg`/`opposite_longitude_deg`（黄纬均视为 0），按
  Placidus 比例半日弧求正逆弧、年数与符号 TDB，按恒星→中点对→
  direct/opposite 排列，最多 60 × 66 × 2 = 7920 条；需要 `chart_midpoints`
  前提；不可升落/半天弧退化的恒星跳过；只读本命 TDB、GAST、交角、地点、
  中点与恒星位置，不读速度或 `Chart::aspects`，不调用其他主限 API，不修改
  `Chart`、既有主限 API、盘种或界面；错误带 `primary directions from fixed
  stars to midpoints` 上下文；真实 DE440s 测试；见
  [ADR-0471](docs/adr/0471-western-primary-direction-fixed-stars-to-midpoints.md)；
- 已实现应用固定恒星至本命中点主限语义视图及只读 LAP 状态：新增
  `WesternFixedStarMidpointDirectionsViewModel`（`summary`/`entries`/
  `entries_text`）与
  `make_western_fixed_star_midpoint_directions_view_model(provider,
  chart, options = {}, star_options = {})`，调用
  `primary_directions_from_fixed_stars_to_midpoints` 生成
  `Achernar→太阳/月亮 直接 35.063° 35.063 年 逆向 35.063° 35.063 年`
  （对点条目标记 ` 对点`）、摘要 `60 颗固定恒星 · 66 对中点 · N 条主限方向`
  与 `entries_text`；`WesternViewModel` 追加可选
  `fixed_star_midpoint_directions`，主程序本命视图初始与每次重建后构建
  （失败打印 `固定恒星中点主限视图失败` 并留空）；LAP 新增只读
  `state.fixed_star_midpoint_directions` 与
  `state.fixed_star_midpoint_directions_list`；不改既有固定恒星/主限视图与
  状态、页面或盘种；app 测试（桩 provider 独立拼装一致、零速率报错）与
  真实 LAP（7920 条 453601 字符，首条 `Achernar→太阳/月亮 直接 35.063°
  35.063 年 逆向 35.063° 35.063 年`，启动 7.97 秒）验证；见
  [ADR-0472](docs/adr/0472-app-fixed-star-midpoint-directions-view-lap-state.md)；
- 已实现西洋恒星黄道 Yukteshwar 体系：`AyanamsaSystem` 追加 `Yukteshwar`，
  `src/ayanamsa.cpp` 以 1894 年春分（JD 2412908.124575 TT）的公开锚点
  `20°54′36″`（《The Holy Science》；部分版本记 1893 年）按既有
  IAU 2006/P03 总进动传播（不使用 Yukteshwar 的 54″/年线性岁差；`True`
  仍加 IAU 2000B 黄经章动），名称返回 `Yukteshwar`；应用
  `--ayanamsa-system` 接受 `yukteshwar`（及 `Yukteshwar`），默认仍
  Fagan/Bradley；新增领域锚点/名称/与 Lahiri 差恒定及小于 Lahiri、Raman
  测试、应用 Yukteshwar+Mean 视图测试与真实 LAP（`恒星黄道 · Yukteshwar ·
  平 · 黄经偏移 22.749° · 12 锚点`，首条 `太阳 本命 238.922° 恒星
  216.173°`，启动 8.76 秒）；不改既有 Fagan/Bradley、Lahiri、Krishnamurti、
  Raman 值、视图/LAP 格式、页面或盘种；见
  [ADR-0473](docs/adr/0473-western-ayanamsa-yukteshwar.md)；
- 已实现西洋主限固定恒星至映点与对映点：在 `western_stars.hpp`（实现属于
  `qizheng_ephemeris`）新增 `PrimaryDirectionStarAntiscion`、
  `PrimaryDirectionStarAntiscionSet` 与
  `primary_directions_from_fixed_stars_to_antiscia(provider, chart,
  options, star_options)`；六十 BSC5 子集恒星取 `fixed_star_position`
  （`InMundo` 直接使用位置真赤道 RA/δ，`InZodiaco` 只用真黄经、黄纬视为 0
  并按本命真黄赤交角换算），方向点取 `antiscion_positions(chart)` 中十曜的
  映点与对映点黄经（黄纬均视为 0），按 Placidus 比例半日弧求正逆弧、年数
  与符号 TDB，按恒星→来源星→映点/对映点排列，最多 60 × 10 × 2 = 1200 条；
  需要 `antiscion_positions` 前提；不可升落/半天弧退化的恒星跳过；只读
  本命 TDB、GAST、交角、地点、十曜映点与恒星位置，不读速度或
  `Chart::aspects`，不调用其他主限 API，不修改 `Chart`、既有主限 API、
  盘种或界面；错误带 `primary directions from fixed stars to antiscia`
  上下文；真实 DE440s 测试；见
  [ADR-0474](docs/adr/0474-western-primary-direction-fixed-stars-to-antiscia.md)；
- 已实现应用固定恒星至映点与对映点主限语义视图及只读 LAP 状态：新增
  `WesternFixedStarAntiscionDirectionsViewModel`（`summary`/`entries`/
  `entries_text`）与
  `make_western_fixed_star_antiscion_directions_view_model(provider,
  chart, options = {}, star_options = {})`，调用
  `primary_directions_from_fixed_stars_to_antiscia` 生成每条
  `Achernar→太阳 映点 直接 27.483° 27.483 年 逆向 27.483° 27.483 年`
  （来源星为中文曜名，类别为映点/对映点）、摘要 `60 颗固定恒星 · 20 映点 ·
  N 条主限方向` 与 `entries_text`；`WesternViewModel` 追加可选
  `fixed_star_antiscion_directions`，主程序本命视图初始与每次重建后构建
  （失败打印 `固定恒星映点主限视图失败` 并留空）；LAP 新增只读
  `state.fixed_star_antiscion_directions` 与
  `state.fixed_star_antiscion_directions_list`；不改既有固定恒星/主限视图与
  状态、页面或盘种；app 测试（桩 provider 独立拼装一致、零速率报错）与
  真实 LAP（1200 条 67273 字符，首条 `Achernar→太阳 映点 直接 27.483°
  27.483 年 逆向 27.483° 27.483 年`，启动 7.94 秒）验证；见
  [ADR-0475](docs/adr/0475-app-fixed-star-antiscion-directions-view-lap-state.md)；
- 已实现西洋主限固定恒星至十二宫头映点与对映点：在 `western_stars.hpp`
  （实现属于 `qizheng_ephemeris`）新增
  `PrimaryDirectionStarHouseCuspAntiscion`、
  `PrimaryDirectionStarHouseCuspAntiscionSet` 与
  `primary_directions_from_fixed_stars_to_house_cusp_antiscia(provider,
  chart, options, star_options)`；六十 BSC5 子集恒星取
  `fixed_star_position`（`InMundo` 直接使用位置真赤道 RA/δ，`InZodiaco`
  只用真黄经、黄纬视为 0 并按本命真黄赤交角换算），方向点取
  `house_cusp_antiscia(chart)` 十二宫头的映点与对映点黄经（黄纬均视为 0），
  按 Placidus 比例半日弧求正逆弧、年数与符号 TDB，按恒星→宫头→映点/
  对映点排列，最多 60 × 12 × 2 = 1440 条；需要 `house_cusp_antiscia` 前提；
  不可升落/半天弧退化的恒星跳过；只读本命 TDB、GAST、交角、地点、宫头
  映点与恒星位置，不读速度或 `Chart::aspects`，不调用其他主限 API，不修改
  `Chart`、既有主限 API、盘种或界面；错误带
  `primary directions from fixed stars to house cusp antiscia` 上下文；真实
  DE440s 测试；见
  [ADR-0476](docs/adr/0476-western-primary-direction-fixed-stars-to-house-cusp-antiscia.md)；
- 已实现应用固定恒星至十二宫头映点与对映点主限语义视图及只读 LAP 状态：
  新增 `WesternFixedStarHouseCuspAntiscionDirectionsViewModel`（`summary`/
  `entries`/`entries_text`）与
  `make_western_fixed_star_house_cusp_antiscion_directions_view_model(provider,
  chart, options = {}, star_options = {})`，调用
  `primary_directions_from_fixed_stars_to_house_cusp_antiscia` 生成每条
  `Achernar→第1宫 映点 直接 5.069° 5.069 年 逆向 5.069° 5.069 年`、摘要
  `60 颗固定恒星 · 24 宫头映点 · N 条主限方向` 与 `entries_text`；
  `WesternViewModel` 追加可选
  `fixed_star_house_cusp_antiscion_directions`，主程序本命视图初始与每次
  重建后构建（失败打印 `固定恒星宫头映点主限视图失败` 并留空）；LAP 新增只读
  `state.fixed_star_house_cusp_antiscion_directions` 与
  `state.fixed_star_house_cusp_antiscion_directions_list`；不改既有固定恒星/
  主限视图与状态、页面或盘种；app 测试（桩 provider 独立拼装一致、零速率
  报错）与真实 LAP（1440 条 82189 字符，首条 `Achernar→第1宫 映点 直接
  5.069° 5.069 年 逆向 5.069° 5.069 年`，启动 7.85 秒）验证；见
  [ADR-0477](docs/adr/0477-app-fixed-star-house-cusp-antiscion-directions-view-lap-state.md)；
- 已实现西洋主限固定恒星至六月球虚点：在 `western_stars.hpp`（实现属于
  `qizheng_ephemeris`）新增 `PrimaryDirectionStarLunarPoint`、
  `PrimaryDirectionStarLunarPointSet` 与
  `primary_directions_from_fixed_stars_to_lunar_points(provider, chart,
  node_model, options, star_options)`；六十 BSC5 子集恒星取
  `fixed_star_position`（`InMundo` 直接使用位置真赤道 RA/δ，`InZodiaco`
  只用真黄经、黄纬视为 0 并按本命真黄赤交角换算），方向点取
  `lunar_point_positions(provider, chart.request.jd_tdb, chart.houses,
  node_model)` 六点黄经（黄纬均视为 0，`node_model` 显式选择真/平交点），
  按 Placidus 比例半日弧求正逆弧、年数与符号 TDB，按恒星→虚点排列，最多
  60 × 6 = 360 条；需要 `lunar_point_positions` 前提；不可升落/半天弧
  退化的恒星跳过；只读本命 TDB、GAST、交角、地点、六虚点与恒星位置，不读
  十曜黄纬或速度（虚点前提除外），不读 `Chart::aspects`，不调用其他主限
  API，不修改 `Chart`、既有主限 API、盘种或界面；错误带
  `primary directions from fixed stars to lunar points` 上下文；真实 DE440s
  测试；见
  [ADR-0478](docs/adr/0478-western-primary-direction-fixed-stars-to-lunar-points.md)；
- 已实现应用固定恒星至六月球虚点主限语义视图及只读 LAP 状态：新增
  `WesternFixedStarLunarPointDirectionsViewModel`（`summary`/`entries`/
  `entries_text`）与
  `make_western_fixed_star_lunar_point_directions_view_model(provider,
  chart, node_model, options = {}, star_options = {})`，调用
  `primary_directions_from_fixed_stars_to_lunar_points` 生成每条
  `Achernar→北交点 直接 38.242° 38.242 年 逆向 38.242° 38.242 年`、摘要
  `60 颗固定恒星 · 6 月球虚点 · N 条主限方向` 与 `entries_text`；
  `WesternViewModel` 追加可选 `fixed_star_lunar_point_directions`，主程序
  本命视图初始与每次重建后以 `NodeModel::TrueNode` 构建（失败打印
  `固定恒星月球虚点主限视图失败` 并留空）；LAP 新增只读
  `state.fixed_star_lunar_point_directions` 与
  `state.fixed_star_lunar_point_directions_list`；不改既有固定恒星/主限视图
  与状态、页面或盘种；app 测试（桩 provider 独立拼装一致、零速率报错）与
  真实 LAP（360 条 19391 字符，首条 `Achernar→北交点 直接 38.242° 38.242
  年 逆向 38.242° 38.242 年`，启动 7.99 秒）验证；见
  [ADR-0479](docs/adr/0479-app-fixed-star-lunar-point-directions-view-lap-state.md)；
- 已实现应用主限方向汇总加入固定恒星方向族：
  `make_western_primary_directions_view_model` 在原有 15 个十曜方向族后
  追加 9 个固定恒星方向族行（`恒星至角度`、`恒星之间`、`恒星至宫头`、
  `恒星至七点`、`恒星至辅助点`、`恒星至中点`、`恒星至映点`、`恒星至宫头
  映点`、`恒星至虚点`），`rows` 由 15 行变为 24 行，
  `state.primary_directions` 自动包含新行；既有 15 族顺序/文本、四角方向
  文本、选项回显与 LAP 键不变，不改页面、盘种或视觉；app 测试（24 行标签
  与 9 族条数）与真实 LAP（`state.primary_directions` 817 字符、24 族，
  启动 7.95 秒）验证；见
  [ADR-0480](docs/adr/0480-app-primary-directions-summary-fixed-star-families.md)；
- 已实现西洋恒星黄道 Usha/Shashi 体系：`AyanamsaSystem` 追加
  `UshaShashi`，`src/ayanamsa.cpp` 以 J1900.0（JD 2415020.0 TT）的公开
  锚点 `18°39′39″.46`（Usha & Shashi《Hindu Astrological Calculations》1978，
  经 Swiss Ephemeris 公开文档转述）按既有 IAU 2006/P03 总进动传播（`True`
  仍加 IAU 2000B 黄经章动），名称返回 `Usha/Shashi`；应用
  `--ayanamsa-system` 接受 `usha-shashi`（及 `ushashashi`、
  `Usha/Shashi`），默认仍 Fagan/Bradley；新增领域锚点/名称/与 Lahiri 差
  恒定及小于 Lahiri、Yukteshwar 测试、应用 UshaShashi+Mean 视图测试与真实
  LAP（`恒星黄道 · Usha/Shashi · 平 · 黄经偏移 20.419° · 12 锚点`，首条
  `太阳 本命 238.922° 恒星 218.503°`，启动 8.51 秒）；不改既有
  Fagan/Bradley、Lahiri、Krishnamurti、Raman、Yukteshwar 值、视图/LAP
  格式、页面或盘种；见
  [ADR-0481](docs/adr/0481-western-ayanamsa-usha-shashi.md)；
- 已实现西洋角度参与黄经相位：在 `western.hpp`/`src/western.cpp` 新增
  `ChartPointAspect`、`ChartPointAspectSet` 与
  `chart_point_aspects(chart, orbs = {})`；对十曜（`kBodyOrder`）、上升与
  中天 12 个 `ChartPoint` 每对 `first < second` 以 `AspectOrbs`（默认五主
  相位，次相位字段显式启用、容许度可逐项覆盖）按 `match_aspect` 取最佳
  相位，按 `first`/`second` 排序，`ChartPointAspectSet` 回显
  `aspect_orbs`；需要十曜、上升/中天黄经有限与容许度合法；不读
  `Chart::aspects`、星体黄纬或速度、不调用星历、不修改 `Chart`；不含
  十二宫头其余宫头、恒星、月球虚点、中点、赫尔墨斯点、入相/出相、页面
  或 LAP；桩盘与真实 DE440s 测试；见
  [ADR-0482](docs/adr/0482-western-chart-point-aspects.md)；
- 已实现应用角度参与黄经相位语义视图及只读 LAP 状态：新增
  `WesternChartPointAspectViewModel`（`summary`/`aspects`/`aspects_text`）与
  `make_western_chart_point_aspect_view_model(chart, orbs = {})`，调用
  `chart_point_aspects` 生成每条 `太阳 刑相 上升 分离 123.456° 容许
  45.678°`、摘要 `十曜、上升与中天 · N 条黄经相位` 与 `aspects_text`；
  `WesternViewModel` 追加可选 `chart_point_aspects`，主程序本命视图初始与
  每次重建后构建（失败打印 `角度参与相位视图失败` 并留空）；LAP 新增只读
  `state.chart_point_aspects` 与 `state.chart_point_aspects_list`；不改既有
  相位/格局视图与状态、页面或盘种；app 测试（独立拼装一致、半六合一致、
  负容许度报错）与真实 LAP（34 条、1120 字符，首条 `太阳 合相 月亮 分离
  7.779° 容许 7.779°`，启动 8.49 秒）验证；见
  [ADR-0483](docs/adr/0483-app-chart-point-aspects-view-lap-state.md)；
- 已实现西洋宫头参与黄经相位：在 `western.hpp`/`src/western.cpp` 新增
  `HouseCuspAspect`、`HouseCuspAspectSet` 与
  `house_cusp_aspects(chart, orbs = {})`；十曜（`kBodyOrder`）与十二宫头
  （`chart.houses.cusp_longitudes_deg`）共 22 个
  `AspectPatternHouseMember` 锚点，每对 `first < second` 以 `AspectOrbs`
  （默认五主相位，次相位字段显式启用、容许度可逐项覆盖）按
  `match_aspect` 取最佳相位，按枚举序排序，`HouseCuspAspectSet` 回显
  `aspect_orbs`；不额外加入 `Chart::angles` 的上升/中天；需要十曜与十二
  宫头黄经有限与容许度合法，不读 `Chart::aspects`、星体黄纬或速度、不调用
  星历、不改 `Chart`；不含 `Chart::angles`、恒星、月球虚点、中点、七赫尔
  墨斯点、入相/出相、页面或 LAP；桩盘与真实 DE440s 测试；见
  [ADR-0484](docs/adr/0484-western-house-cusp-aspects.md)；
- 已实现应用宫头参与黄经相位语义视图及只读 LAP 状态：新增
  `WesternHouseCuspAspectViewModel`（`summary`/`aspects`/`aspects_text`）与
  `make_western_house_cusp_aspect_view_model(chart, orbs = {})`，调用
  `house_cusp_aspects` 生成每条 `太阳 合相 第1宫头 分离 123.456° 容许
  45.678°`、摘要 `十曜与十二宫头 · N 条黄经相位` 与 `aspects_text`；
  `WesternViewModel` 追加可选 `house_cusp_aspects`，主程序本命视图初始与
  每次重建后构建（失败打印 `宫头参与相位视图失败` 并留空）；LAP 新增只读
  `state.house_cusp_aspects` 与 `state.house_cusp_aspects_list`；不改既有
  相位/格局视图与状态、页面或盘种；app 测试（独立拼装一致、半六合一致、
  负容许度报错）与真实 LAP（119 条、4198 字符，首条 `太阳 合相 月亮 分离
  7.779° 容许 7.779°`，启动 8.49 秒）验证；见
  [ADR-0485](docs/adr/0485-app-house-cusp-aspects-view-lap-state.md)；
- 已实现西洋恒星黄道 De Luce 体系：`AyanamsaSystem` 追加 `DeLuce`，
  `src/ayanamsa.cpp` 以 1 Jan 1 BCE（儒略历，天文年 0；JD 1721057.5 TT）的
  零 ayanamsa 锚点（0°；Robert DeLuce《Constellational Astrology》1963
  p.5，Swiss Ephemeris 公开文档说明其 2.09 版按该历元零值 + 标准岁差
  校正）按既有 IAU 2006/P03 总进动传播（`True` 仍加 IAU 2000B 黄经
  章动），名称返回 `De Luce`；应用 `--ayanamsa-system` 接受 `de-luce`
  （及 `deluce`、`De Luce`、`DeLuce`），默认仍 Fagan/Bradley；新增领域
  锚点/名称/与 Lahiri 差恒定及大于 Lahiri 测试、应用 DeLuce+Mean 视图
  测试与真实 LAP（`恒星黄道 · De Luce · 平 · 黄经偏移 28.177° · 12 锚点`，
  首条 `太阳 本命 238.922° 恒星 210.745°`，启动 8.34 秒）；不改既有体系
  值、视图/LAP 格式、页面或盘种；见
  [ADR-0486](docs/adr/0486-western-ayanamsa-deluce.md)；
- 已实现西洋流年角度相位范围搜索：新增 `TransitAngleAspectEvent` 与
  `find_transit_angle_aspects(provider, natal, transit_body, start_jd_tdb,
  end_jd_tdb, options = {})`；目标为本命 `Chart::angles` 的上升与中天
  固定黄经（仅 `ChartPoint::Ascendant`/`Midheaven`，需有限），复用
  `TransitSearchOptions`（`step_days` 默认 0.5、须为正且不超过 1.0 天，
  `max_events` 默认 1024，`aspect_orbs` 默认五主相位、次相位字段显式
  启用，不按容许度截断），事件按 `jd_tdb`→`angle`→`kind` 排序并去重，
  支持逆行多次过境；不读取本命十曜/宫头/`Chart::aspects`，流年体仅
  `kBodyOrder` 十曜；错误带 `transit angle search` 上下文；不含流年对
  十二宫头其余宫头、流年自身角度/宫位、流年星体之间相位、应用视图或
  LAP；桩与真实 DE440s 测试；见
  [ADR-0487](docs/adr/0487-western-transit-angle-aspect-search.md)；
- 已实现应用流年角度相位语义视图及只读 LAP 状态：新增
  `WesternTransitAngleAspectViewModel`（`summary`/`aspects`/`aspects_text`）
  与 `make_western_transit_angle_aspect_view_model(provider, natal,
  transit_body, start_jd_tdb, end_jd_tdb, options = {})`；以默认
  `TransitSearchOptions` 调用 `find_transit_angle_aspects`，每条行
  `<UT1 民用时间> UT1 太阳 相位中文名 上升/中天 分离 …° 容许 …°`，摘要
  `流年 太阳 · 上升与中天 · N 条黄经相位`，`aspects_text` 以 ` · ` 连接；
  `WesternViewModel` 追加可选 `transit_angle_aspects`，主程序在本命视图
  初始与每次重建后以流年太阳、本命起 365.2422 天调用（失败打印
  `流年角度相位视图失败` 并留空）；LAP 新增只读
  `state.transit_angle_aspects`/`state.transit_angle_aspects_list`；不改
  页面、盘种、布局、绘制或交互式流年搜索面板；app 测试（独立拼装一致、
  半六合、错误路径）与真实 LAP（16 条、897 字符，首条 `2025-11-24
  08:51:58 UT1 太阳 冲相 中天 分离 180.000° 容许 0.000°`，启动 8.61 秒）
  验证；见
  [ADR-0488](docs/adr/0488-app-transit-angle-aspects-view-lap-state.md)；
- 已实现西洋恒星黄道 Hipparchos 体系：`AyanamsaSystem` 追加 `Hipparchos`，
  `src/ayanamsa.cpp` 以 JD 1674484.0 TT 的公开锚点 −9°20′（−9.33333°；
  Swiss Ephemeris 公开 ayanamsa 表的 `Hipparchos` 行）按既有 IAU 2006/P03
  总进动传播（`True` 仍加 IAU 2000B 黄经章动），结果归一化到 `[0, 360)`
  （锚点 Mean 为 `350°40′00″`），名称返回 `Hipparchos`；应用
  `--ayanamsa-system` 接受 `hipparchos`（及 `hipparchus`、`Hipparchos`、
  `Hipparchus`），默认仍 Fagan/Bradley；新增领域锚点/名称/J2000 范围与
  与 Lahiri 差恒定测试、应用 Hipparchos+Mean 视图测试与真实 LAP
  （`恒星黄道 · Hipparchos · 平 · 黄经偏移 20.609° · 12 锚点`，首条
  `太阳 本命 238.922° 恒星 218.313°`，启动 8.47 秒）；不改既有体系值、
  视图/LAP 格式、页面或盘种；见
  [ADR-0489](docs/adr/0489-western-ayanamsa-hipparchos.md)；
- 已实现西洋流年宫头相位范围搜索：新增 `TransitHouseCuspAspectEvent` 与
  `find_transit_house_cusp_aspects(provider, natal, transit_body,
  start_jd_tdb, end_jd_tdb, options = {})`；目标为本命十二宫头
  （`Chart::houses.cusp_longitudes_deg[0..11]`，`house` 为 1..12），复用
  `TransitSearchOptions`（`step_days` 默认 0.5、须为正且不超过 1.0 天，
  `max_events` 默认 1024，`aspect_orbs` 默认五主相位、次相位字段显式
  启用，不按容许度截断）与同一目标生成/根搜索；事件按
  `jd_tdb`→`house`→`kind` 排序并去重，支持逆行多次过境；不读取
  `Chart::angles`、本命十曜或 `Chart::aspects`，流年体仅 `kBodyOrder`
  十曜；错误带 `transit house cusp search` 上下文；不含流年星体间相位、
  应用视图或 LAP；桩与真实 DE440s 测试；见
  [ADR-0490](docs/adr/0490-western-transit-house-cusp-aspect-search.md)；
- 已实现应用流年宫头相位语义视图及只读 LAP 状态：新增
  `WesternTransitHouseCuspAspectViewModel`（`summary`/`aspects`/`aspects_text`）
  与 `make_western_transit_house_cusp_aspect_view_model(provider, natal,
  transit_body, start_jd_tdb, end_jd_tdb, options = {})`；以默认
  `TransitSearchOptions` 调用 `find_transit_house_cusp_aspects`，每条行
  `<UT1 民用时间> UT1 太阳 相位中文名 第N宫头 分离 …° 容许 …°`，摘要
  `流年 太阳 · 十二宫头 · N 条黄经相位`，`aspects_text` 以 ` · ` 连接；
  `WesternViewModel` 追加可选 `transit_house_cusp_aspects`，主程序在本命
  视图初始与每次重建后以流年太阳、本命起 365.2422 天调用（失败打印
  `流年宫头相位视图失败` 并留空）；LAP 新增只读
  `state.transit_house_cusp_aspects`/`state.transit_house_cusp_aspects_list`；
  不改页面、盘种、布局、绘制或交互式流年搜索面板；app 测试（独立拼装
  一致、半六合、错误路径）与真实 LAP（96 条、5613 字符，首条 `2025-11-22
  08:04:00 UT1 太阳 六合 第2宫头 分离 60.000° 容许 0.000°`，启动 8.52 秒）
  验证；见
  [ADR-0491](docs/adr/0491-app-transit-house-cusp-aspects-view-lap-state.md)；
- 已实现西洋流年星体之间相位范围搜索：新增 `TransitPairAspectEvent` 与
  `find_transit_pair_aspects(provider, first_body, second_body,
  start_jd_tdb, end_jd_tdb, options = {})`；对 `first_body - second_body`
  的相对黄经按已启用相位生成目标（0°/180° 各一个、其余各两个带符号），
  复用 `TransitSearchOptions`（`step_days` 默认 0.5、须为正且不超过 1.0 天，
  `max_events` 默认 1024，`aspect_orbs` 默认五主相位、次相位字段显式
  启用，不按容许度截断）与根搜索；两颗星都仅 `kBodyOrder` 十曜且须不同；
  事件按 `jd_tdb`→`kind` 排序、同 `kind` 在 `1e-5` 天内去重，支持逆行
  回摆多次过境；错误带 `transit pair search` 上下文；不读取本命盘/
  `Chart`/角度/宫头，不含对本命星体/角点/宫头相位、应用视图或 LAP；
  桩与真实 DE440s 测试；见
  [ADR-0492](docs/adr/0492-western-transit-pair-aspect-search.md)；
- 已实现应用流年星体之间相位语义视图及只读 LAP 状态：新增
  `WesternTransitPairAspectViewModel`（`summary`/`aspects`/`aspects_text`）
  与 `make_western_transit_pair_aspect_view_model(provider, first_body,
  second_body, start_jd_tdb, end_jd_tdb, options = {})`；以默认
  `TransitSearchOptions` 调用 `find_transit_pair_aspects`，每条行
  `<UT1 民用时间> UT1 太阳 相位中文名 月亮 分离 …° 容许 …°`，摘要
  `流年 太阳—月亮 · N 条黄经相位`，`aspects_text` 以 ` · ` 连接；
  `WesternViewModel` 追加可选 `transit_pair_aspects`，主程序在本命视图
  初始与每次重建后以流年太阳—月亮、本命起 365.2422 天调用（失败打印
  `流年星体间相位视图失败` 并留空）；LAP 新增只读
  `state.transit_pair_aspects`/`state.transit_pair_aspects_list`；不改
  页面、盘种、布局、绘制或交互式流年搜索面板；app 测试（独立拼装一致、
  半六合、错误路径）与真实 LAP（99 条、5566 字符，首条 `2025-11-25
  17:27:32 UT1 太阳 六合 月亮 分离 60.000° 容许 0.000°`，启动 8.57 秒）
  验证；见
  [ADR-0493](docs/adr/0493-app-transit-pair-aspects-view-lap-state.md)；
- 已实现西洋恒星黄道 Sassanian 体系：`AyanamsaSystem` 追加 `Sassanian`，
  `src/ayanamsa.cpp` 以 JD 1927135.8747793 TT（约公元 564 年 3 月 18 日）的
  零 ayanamsa 锚点（0°；Swiss Ephemeris 公开 ayanamsa 表的 `Sassanian` 行）
  按既有 IAU 2006/P03 总进动传播（`True` 仍加 IAU 2000B 黄经章动），名称
  返回 `Sassanian`；应用 `--ayanamsa-system` 接受 `sassanian`（及
  `Sassanian`），默认仍 Fagan/Bradley；新增领域锚点/名称/J2000 范围与
  与 Lahiri 差恒定测试、应用 Sassanian+Mean 视图测试与真实 LAP
  （`恒星黄道 · Sassanian · 平 · 黄经偏移 20.355° · 12 锚点`，首条
  `太阳 本命 238.922° 恒星 218.567°`，启动 9.04 秒）；不改既有体系值、
  视图/LAP 格式、页面或盘种；见
  [ADR-0494](docs/adr/0494-western-ayanamsa-sassanian.md)；
- 已实现西洋月球虚点参与黄经相位：`include/qizheng/western.hpp` 新增
  `LunarPointAspect`、`LunarPointAspectSet` 与
  `lunar_point_aspects(provider, chart, node_model, orbs = {})`；锚点为
  十曜（`kBodyOrder`）与六月球虚点（`lunar_point_positions` 顺序：北/南
  交点、平/真莉莉丝、平/真近地点）共 16 个 `AspectPatternMember`，每对
  `first < second` 以 `AspectOrbs`（默认五主相位，次相位显式启用、可逐项
  覆盖）按 `match_aspect` 取最佳相位；`LunarPointAspectSet` 回显
  `aspect_orbs` 与 `node_model`；不额外加入上升/中天、十二宫头、恒星、
  中点或七赫尔墨斯点；需要十曜与六虚点黄经有限、容许度合法、node model
  合法与 `lunar_point_positions` 前提，不读 `Chart::aspects`/速度，不调用
  `build_chart`、不改 `Chart`；不含入相/出相、应用视图或 LAP；桩（31 条、
  半六合 37 条含 6 条）与真实 DE440s 测试；见
  [ADR-0495](docs/adr/0495-western-lunar-point-aspects.md)；
- 已实现应用月球虚点相位语义视图及只读 LAP 状态：新增
  `WesternLunarPointAspectViewModel`（`summary`/`aspects`/`aspects_text`）
  与 `make_western_lunar_point_aspect_view_model(provider, chart,
  node_model, orbs = {})`；以默认 `AspectOrbs` 与 `NodeModel::TrueNode`
  调用 `lunar_point_aspects`，每条行 `<第一锚点> <相位中文名> <第二锚点>
  分离 …° 容许 …°`，摘要 `十曜与六月球虚点 · 真交点 · N 条黄经相位`，
  `aspects_text` 以 ` · ` 连接；`WesternViewModel` 追加可选
  `lunar_point_aspects`，主程序在本命视图初始与每次重建后以
  `NodeModel::TrueNode` 与默认容许度调用（失败打印 `月球虚点相位视图失败`
  并留空）；LAP 新增只读 `state.lunar_point_aspects`/
  `state.lunar_point_aspects_list`；不改页面、盘种、布局、绘制或交互式
  流年搜索面板；app 测试（独立拼装、半六合 8°、错误路径）与真实 LAP
  （65 条、2199 字符，首条 `太阳 合相 月亮 分离 7.779° 容许 7.779°`，启动
  8.55 秒）验证；见
  [ADR-0496](docs/adr/0496-app-lunar-point-aspects-view-lap-state.md)；
- 已实现西洋七赫尔墨斯点参与黄经相位：`include/qizheng/western.hpp` 新增
  `HermeticLotAspect`、`HermeticLotAspectSet` 与
  `hermetic_lot_aspects(chart, orbs = {})`；锚点为十曜（`kBodyOrder`）与
  `hermetic_lots` 七点（福、精神、爱欲、必然、勇气、胜利、复仇）共 17 个
  `AspectPatternLotMember`，每对 `first < second` 以 `AspectOrbs`（默认五
  主相位，次相位显式启用、可逐项覆盖）按 `match_aspect` 取最佳相位；
  `HermeticLotAspectSet` 回显 `aspect_orbs` 与 `day_chart`；不额外加入
  上升/中天、十二宫头、月球虚点、恒星或中点；需要容许度合法并满足
  `hermetic_lots` 前提，不读 `Chart::aspects`/速度，不调用星历、不改
  `Chart`；不含入相/出相、应用视图或 LAP；桩与真实 DE440s 测试；见
  [ADR-0497](docs/adr/0497-western-hermetic-lot-aspects.md)；
- 已实现应用七赫尔墨斯点相位语义视图及只读 LAP 状态：新增
  `WesternHermeticLotAspectViewModel`（`summary`/`aspects`/`aspects_text`）
  与 `make_western_hermetic_lot_aspect_view_model(chart, orbs = {})`；以
  默认 `AspectOrbs` 调用 `hermetic_lot_aspects`，每条行 `<第一锚点>
  <相位中文名> <第二锚点> 分离 …° 容许 …°`，摘要 `十曜与七赫尔墨斯点 ·
  昼/夜盘 · N 条黄经相位`，`aspects_text` 以 ` · ` 连接；
  `WesternViewModel` 追加可选 `hermetic_lot_aspects`，主程序在本命视图
  初始与每次重建后以默认容许度调用（失败打印 `赫尔墨斯点相位视图失败`
  并留空）；LAP 新增只读 `state.hermetic_lot_aspects`/
  `state.hermetic_lot_aspects_list`；不改页面、盘种、布局、绘制或交互式
  流年搜索面板；app 测试（独立拼装、半六合 8°、错误路径）与真实 LAP
  （55 条、1830 字符，首条 `太阳 合相 月亮 分离 7.779° 容许 7.779°`，启动
  8.88 秒）验证；见
  [ADR-0498](docs/adr/0498-app-hermetic-lot-aspects-view-lap-state.md)；
- 已实现西洋四辅助点参与黄经相位：`include/qizheng/western.hpp` 新增
  `AuxiliaryPointAspect`、`AuxiliaryPointAspectSet` 与
  `auxiliary_point_aspects(chart, orbs = {})`；锚点为十曜（`kBodyOrder`）与
  `auxiliary_points(chart)` 四点（宿命点、反宿命点、东升点、西降点）共 14
  个 `AspectPatternAuxiliaryPointMember`，每对 `first < second` 以
  `AspectOrbs`（默认五主相位，次相位显式启用、可逐项覆盖）按
  `match_aspect` 取最佳相位；`AuxiliaryPointAspectSet` 回显
  `aspect_orbs`、`local_sidereal_deg`、`true_obliquity_deg`、
  `latitude_deg`；不额外加入上升/中天、十二宫头、月球虚点、七赫尔墨斯点、
  恒星或中点；需要容许度合法并满足 `auxiliary_points` 前提，不读
  `Chart::aspects`/速度，不调用星历、不改 `Chart`；不含入相/出相、应用
  视图或 LAP；桩与真实 DE440s 测试；见
  [ADR-0499](docs/adr/0499-western-auxiliary-point-aspects.md)；
- 已实现应用四辅助点相位语义视图及只读 LAP 状态：新增
  `WesternAuxiliaryPointAspectViewModel`（`summary`/`aspects`/
  `aspects_text`）与 `make_western_auxiliary_point_aspect_view_model(chart,
  orbs = {})`；以默认 `AspectOrbs` 调用 `auxiliary_point_aspects`，每条行
  `<第一锚点> <相位中文名> <第二锚点> 分离 …° 容许 …°`，摘要
  `十曜与四辅助点 · N 条黄经相位`，`aspects_text` 以 ` · ` 连接；
  `WesternViewModel` 追加可选 `auxiliary_point_aspects`，主程序在本命视图
  初始与每次重建后以默认容许度调用（失败打印 `辅助点相位视图失败` 并
  留空）；LAP 新增只读 `state.auxiliary_point_aspects`/
  `state.auxiliary_point_aspects_list`；不改页面、盘种、布局、绘制或
  交互式流年搜索面板；app 测试（独立拼装、半六合 8°、错误路径）与真实
  LAP（47 条、1578 字符，首条 `太阳 合相 月亮 分离 7.779° 容许 7.779°`，
  启动 8.96 秒）验证；见
  [ADR-0500](docs/adr/0500-app-auxiliary-point-aspects-view-lap-state.md)；
- 已实现西洋恒星黄道 Babylonian/Britton 体系：`AyanamsaSystem` 追加
  `BabylonianBritton`，`src/ayanamsa.cpp` 以 JD 1721057.5 TT（1 Jan 1 BCE
  儒略历，天文年 0）的公开锚点 −3.2°（John P. Britton 2010 论文；Swiss
  Ephemeris 公开 ayanamsa 表的 `Babylonian/Britton` 行）按既有 IAU 2006/P03
  总进动传播（`True` 仍加 IAU 2000B 黄经章动），负值经归一化后锚点 Mean 为
  `356°48′`，名称返回 `Babylonian/Britton`；应用 `--ayanamsa-system` 接受
  `babylonian-britton`（及 `babylonian_britton`、`britton`、
  `Babylonian/Britton`、`BabylonianBritton`），默认仍 Fagan/Bradley；新增
  领域锚点/名称/J2000 范围与 Lahiri 差恒定测试、应用 BabylonianBritton+Mean
  视图测试与真实 LAP（`恒星黄道 · Babylonian/Britton · 平 · 黄经偏移
  24.977° · 12 锚点`，首条 `太阳 本命 238.922° 恒星 213.945°`，启动 7.16
  秒）；不改既有体系值、视图/LAP 格式、页面或盘种；见
  [ADR-0501](docs/adr/0501-western-ayanamsa-babylonian-britton.md)；
- 已实现西洋恒星黄道 Vettius Valens 体系：`AyanamsaSystem` 追加
  `VettiusValens`，`src/ayanamsa.cpp` 以 1 Jan 150 CE（儒略历；JD 1775845.5
  TT）的公开锚点 −2.9422°（Swiss Ephemeris 公开 ayanamsa 表的 `Vettius
  Valens` 行，注明由 Holden 1995 p.12 的 Valens 历元导出，取月交点口径）按
  既有 IAU 2006/P03 总进动传播（`True` 仍加 IAU 2000B 黄经章动），负值经
  归一化后锚点 Mean 为 `357°03′28″`，名称返回 `Vettius Valens`；应用
  `--ayanamsa-system` 接受 `vettius-valens`（及 `vettius_valens`、`valens`、
  `Vettius Valens`、`VettiusValens`），默认仍 Fagan/Bradley；新增领域锚点/
  名称/J2000 范围与 Lahiri 差恒定测试、应用 VettiusValens+Mean 视图测试与
  真实 LAP（`恒星黄道 · Vettius Valens · 平 · 黄经偏移 23.157° · 12 锚点`，
  首条 `太阳 本命 238.922° 恒星 215.765°`，启动 8.39 秒）；不改既有体系值、
  视图/LAP 格式、页面或盘种；见
  [ADR-0502](docs/adr/0502-western-ayanamsa-vettius-valens.md)；
- 已实现西洋恒星黄道 499 CE 印度六体系：`AyanamsaSystem` 追加
  `Suryasiddhanta`、`SuryasiddhantaMeanSun`、`Aryabhata`、
  `AryabhataMeanSun`、`SSRevati`、`SSCitra`；`src/ayanamsa.cpp` 以
  21 Mar 499 CE 的公开锚点（`Suryasiddhanta`/`SS Revati`/`SS Citra` 用
  JD 1903396.8128654 TT，`Aryabhata` 用 JD 1903396.7895321 TT；锚点分别
  为 0°、0°、−0.79167046°、2.11070444° 及两个 mean Sun 变体的
  −0.21463395°、−0.23763238°；Swiss Ephemeris 公开 ayanamsa 表同名行）
  按既有 IAU 2006/P03 总进动传播（`True` 仍加 IAU 2000B 黄经章动），
  负值经归一化（Mean 锚点分别为 359°47′12″、359°45′44″、359°12′30″），
  名称返回 `Suryasiddhanta`、`Suryasiddhanta, mean Sun`、`Aryabhata`、
  `Aryabhata, mean Sun`、`SS Revati`、`SS Citra`；应用
  `--ayanamsa-system` 接受 `suryasiddhanta`、`suryasiddhanta-mean-sun`、
  `aryabhata`、`aryabhata-mean-sun`、`ss-revati`、`ss-citra`（及下划线与
  简写别名），默认仍 Fagan/Bradley；领域表驱动测试（锚点 Mean、名称、
  J2000 范围、对 Lahiri 差恒定）、应用六体系 +Mean 视图测试与真实 LAP
  （六摘要，Suryasiddhanta 21.257°、Suryasiddhanta, mean Sun 21.042°、
  Aryabhata 21.257°、Aryabhata, mean Sun 21.019°、SS Revati 20.465°、
  SS Citra 23.367°，启动 8.51–9.10 秒）；不改既有体系值、视图/LAP 格式、
  页面或盘种；见
  [ADR-0503](docs/adr/0503-western-ayanamsa-indian-499ce.md)；
- 已实现西洋恒星黄道巴比伦黄道零点六体系：`AyanamsaSystem` 追加
  `BabylonianKugler1`、`BabylonianKugler2`、`BabylonianKugler3`、
  `BabylonianHuber`、`BabylonianEtaPiscium`、`BabylonianAldebaran`；
  `src/ayanamsa.cpp` 以 Swiss Ephemeris 公开 ayanamsa 表同名行的锚点
  （Kugler 1/2/3 与 Huber 为 JD 1684532.5 TT 的 −5.66667°/−4.26667°/
  −3.41667°/−4.46667°，Aldebaran 为 −4.44138598°；Eta Piscium 为
  JD 1673941 TT 的 −5.079167°）按既有 IAU 2006/P03 总进动传播（`True` 仍
  加 IAU 2000B 黄经章动），负值归一化（Mean 锚点分别为 354°20′00″、
  355°44′00″、356°35′00″、355°32′00″、354°55′15″、355°33′31″），名称返回
  `Babylonian/Kugler 1`、`Babylonian/Kugler 2`、`Babylonian/Kugler 3`、
  `Babylonian/Huber`、`Babylonian/Eta Piscium`、`Babylonian/Aldebaran =
  15 Tau`；应用 `--ayanamsa-system` 接受 `babylonian-kugler-1`、
  `babylonian-kugler-2`、`babylonian-kugler-3`、`babylonian-huber`、
  `babylonian-eta-piscium`、`babylonian-aldebaran`（及下划线与简写别名），
  默认仍 Fagan/Bradley；领域表驱动测试（锚点 Mean、名称、J2000 范围、
  对 Lahiri 差恒定）、应用六体系 +Mean 视图测试与真实 LAP（六摘要，
  Kugler 1 23.895°、Kugler 2 25.295°、Kugler 3 26.145°、Huber 25.095°、
  Eta Piscium 24.884°、Aldebaran 25.120°，首条太阳本命 238.922°，
  启动 8.45–9.08 秒）；不改既有体系值、视图/LAP 格式、页面或盘种；见
  [ADR-0504](docs/adr/0504-western-ayanamsa-babylonian-reconstructions.md)；
- 已实现 APC 闭式实现与 Placidus 极圈拒绝：`src/western.cpp` 以公开
  `apc_sector` 闭式替换 APC 的交点/半弧几何（`κ`、`δ_A`、`a`、黄道投影），
  极区按原始轴整体翻转；Placidus 在 `|φ| ≥ 90° − ε` 显式返回错误；
  APC 独立几何测试继续通过；开发期 APC 1008 组网格与 Swiss 2.10.03
  一致（最大差 2.6e-11°），22 宫制高纬网格 3520 例全部一致或双方报错；
  新增 Placidus 南极圈拒绝测试；不改公开 API、其他宫制或非极区结果；
  见 [ADR-0521](docs/adr/0521-western-apc-closed-form-and-placidus-polar.md)；
- 已实现西洋宫制极区收尾：`src/western.cpp` 新增内部
  `polar_house_axis_flip`/`flip_polar_house_axes`；在 `|φ| ≥ 90° − ε` 且
  原始 `AC−MC` 为负时，Campanus、Regiomontanus、Topocentric 保持 1/7
  为校正后的上升/下降、其余宫头加 180°；APC 改用 `raw_degree_angles`
  计算并把 12 宫头整体加 180°；新增六组 Swiss 2.10.03 高纬 12 宫头参考；
  开发期 22 宫制高纬网格中 C/R/T 的 35 例差异清零、APC 从 90 例降至
  86 例无回退；不改公开 API、非极区结果或其余宫制；APC 其余高纬几何
  差异仍在；见 [ADR-0520](docs/adr/0520-western-polar-house-flips.md)；
- 已实现极区上升点修正：`src/western.cpp` 保留原公式为内部
  `raw_angle_radians`/`raw_degree_angles`，公开 `angles()` 与
  `degree_angles` 在 `|φ| + ε > 90°` 且原交点位于西方地平线时翻转 180°，
  切线退化取东点 `LAST + 90°`，极小 0/360° 归零；中天保持原公式；
  Sunshine Treindl/Makransky 继续使用原始角度与既有轴线规则；Savard-A
  在极区按原始轴交换 4/10 宫头；Pullen SD/SR、Sripati、Krusinski、
  Savard-A 在 LAST 240°/ε 23.4/φ 70° 由象限顺序报错改为可计算并与
  Swiss 2.10.03 一致；测试新增极区 `angles()` 用例与 912 组边界网格核对
  （最大差 4.95e-10°）；不改公开签名、非极区结果或 Sunshine 参考值；
  其他宫制的极区口径差异未在本轮处理；见
  [ADR-0519](docs/adr/0519-western-polar-ascendant-correction.md)；
- 已实现应用宫制启动选项扩展到全部 24 种与宫头相位 provider 视图：
  `app/src/main.cpp` 的 `parse_house_system` 改为忽略大小写并忽略连字符/
  下划线/空格/括号后匹配 24 种规范名（含中文“普拉西德”“整宫制”，非法值
  退出 2），新增 `house_system_id` 供 LAP 两个宫制状态返回规范 id；
  `--house-system` 帮助文本同步；`app/src/western_view_model.hpp/.cpp`
  新增带 provider 的 `make_western_house_cusp_phased_aspect_view_model`
  重载并抽取共享渲染辅助，主程序初始与重建改用该重载，Sunshine 两解可用；
  输入面板选择器、页面、布局、绘制与截图不变；app 测试（provider 视图、
  Sunshine 无 provider 报错/provider 视图与领域一致）与真实 LAP
  （`sunshine-treindl` 42 条、`sunshine-makransky` 42 条、`horizontal`
  12 条、`bogus` 退出 2）验证；见
  [ADR-0518](docs/adr/0518-app-house-system-options-and-cusp-view.md)；
- 已实现西洋 Sunshine（Makransky）宫制变体：`HouseSystem` 末尾追加
  `SunshineMakransky`；四参 `house_cusps` 对两种 Sunshine 都报需要太阳
  赤纬，五参按枚举分派；`src/western.cpp` 的 Makransky 分支按 Swiss
  Ephemeris 2.10.03 'i' 行为求昼/夜半日弧三等分偏移，再经 `a`/`b`/`c`/
  `f`/`zd`/`pole`/`q`/`w` 与 `w` 分支（含 90°/270°/180°、`z == 90°`、
  `z > 90°`）投影；`normalize(上升 − 中天)` 为负时只翻转上升（中天不变）；
  南半球按 `180° + rah` 与宫头 `+180°` 规则；`|tan δ⊙ tan φ| ≥ 1` 报错；
  `build_chart`、`house_cusp_phased_aspects` 的 provider 重载与
  `fixed_star_cusp_phased_aspects` 均支持两种 Sunshine；应用仅补名称映射
  `Sunshine (Makransky)`，`--house-system`、选择器、LAP、页面与既有宫制
  结果不变；9 组 Swiss 2.10.03 'i' 参考样本（含 89°S/80°N 轴翻转、
  58.5°N 的 md=90、89°N、−30° 南纬、赤道）核对 12 宫头（差 < 1e-6°）、
  轴关系与错误路径；`build_chart` 桩测试（1e-9°）与真实 DE440s 集成测试
  验证；见 [ADR-0517](docs/adr/0517-western-sunshine-makransky-house-system.md)；
- 已实现西洋 Sunshine 宫头入相/出相接入：`include/qizheng/western.hpp`
  新增 `house_cusp_phased_aspects(provider, chart, orbs = {})` 重载，
  `src/western.cpp` 抽取内部模板 `house_cusp_phased_aspects_with`，无 provider
  重载保留（对 Sunshine 报错且既有宫制行为不变）；provider 重载在
  `SunshineTreindl` 时于 `jd_tdb ± 0.001` 天以 provider 太阳视黄经/黄纬与
  该时刻真黄赤交角求太阳视赤纬后调用五参 `house_cusps`（宫头速度含太阳
  视赤纬随时间的变化），其他宫制不调用 provider；`fixed_star_cusp_phased_
  aspects` 的宫头速度重算按同一路径支持 Sunshine；`western_stars.hpp` 更新
  文档；不改 `Chart`、应用选择器、LAP、页面或既有宫制结果，组合盘参考
  地点仍对 Sunshine 返回明确错误；桩测试（带 provider 重载成功且逐条
  application 与独立五参宫头速度一致、无 provider 重载报错、非 Sunshine
  委托一致、Sun 失败上下文）与真实 DE440s 固定恒星宫头相位测试验证；见
  [ADR-0516](docs/adr/0516-western-sunshine-cusp-phased-aspects.md)；
- 已实现西洋 Sunshine 宫制接入 `build_chart`：`src/western.cpp` 新增内部
  辅助 `sun_declination_for_chart(provider, jd_tdb, true_obliquity_deg)`，
  以 `provider.apparent_geocentric_ecliptic(Body::Sun, jd_tdb)` 的太阳视
  黄经/黄纬与真黄赤交角按 `δ = asin(sinβ cosε + cosβ sinε sinλ)` 求太阳
  视赤纬；`build_chart` 仅在 `ChartOptions::house_system ==
  SunshineTreindl` 时调用五参 `house_cusps`，其他宫制仍走四参、不增加
  星历调用；太阳位置非有限、交角非法或 provider 失败返回
  `houses: sun declination:` 错误；透传 `ChartOptions` 的建盘路径自动
  支持，`house_cusp_phased_aspects`/`fixed_star_cusp_phased_aspects`/
  组合盘参考地点等仍四参重算宫头的路径对 Sunshine 返回明确错误；不改
  `Chart`、`ChartOptions`、应用选择器、LAP、页面或既有宫制行为；桩测试
  （宫头与直接五参一致 1e-9°、Sun 失败/非有限、相位函数报错）与真实
  DE440s 测试（kJd 北京太阳视赤纬 −19.917688722° 对 Swiss 2.10.03 的
  −19.917688698°，阈值 1e-7°；宫头与直接五参一致 1e-12°）验证；见
  [ADR-0515](docs/adr/0515-western-sunshine-chart-integration.md)；
- 已实现西洋 Sunshine（Treindl）宫制：`HouseSystem` 末尾追加
  `SunshineTreindl`；新增五参 `house_cusps(system, last, true_obliquity,
  latitude, sun_declination_deg)`，四参对 Sunshine 返回错误（不静默回退），
  五参对非 Sunshine 忽略太阳赤纬并委托四参；以太阳视赤纬求升差
  `AD = asin(tan δ⊙ tan φ)`，昼/夜半日弧三等分后经球面三角投影到黄道，
  宫头 1/10 取上升/中天、4/7 取对宫；`normalize(上升 − 中天)` 为负时先
  同时翻转上升与中天，中天在地平线下（`|φ − δ_MC| > 90°`）时
  2/3/5/6/8/9/11/12 宫头各加 180°；`c < 1e-6°` 的球面三角形退化、
  太阳赤纬 NaN/±90°/越界、四参调用均报错；应用视图模型仅补名称映射
  `Sunshine (Treindl)`，输入面板选择器、`--house-system`、LAP、页面与
  视觉不变；领域测试以 9 组 Swiss 2.10.03 I 参考样本（含 80°N 轴交换与
  中天翻转、89°N、−30°、赤道）核对 12 宫头（差 < 1e-6°）、核对
  1/10/4/7 宫头与上升/中天关系、退化与非法参数错误路径以及五参对
  Placidus/整宫制/Porphyry/Horizontal 与四参一致；不改 `Chart`、
  `build_chart`、既有宫制结果、界面或视觉；见
  [ADR-0514](docs/adr/0514-western-sunshine-treindl-house-system.md)；
- 已实现西洋 Horizontal（Azimuthal）宫制：`HouseSystem` 末尾追加
  `Horizontal`；`house_cusps` 以 LAST/真黄赤交角/纬度构造地平框架
  （`zenith`、`east`、`north`），第 1..6 宫头取方位角 A_h 的过天顶垂直圈
  与黄道交点（φ ≥ 0 时 A_h = 90° − 30°(h−1)、φ < 0 时 90° + 30°(h−1)；
  赤道按北半球方向），第 4 宫头取天底、第 7..12 宫头为对应第 1..6 宫头
  加 180°；黄道过天顶/天底或垂直圈与黄道重合时返回错误；应用视图模型
  仅补名称映射 `Horizontal`，输入面板选择器与 LAP 仍只提供 Placidus/
  整宫制；领域测试以 LAST {123.456, 280.457} × ε {23.4, 15} × 纬度
  {0, ±10, ±40, ±60, ±89} 核对宫头方位角、对宫与天底/中天，并以 Swiss
  2.10.03 H 的 lat 40/−30 参考样本对照（差 < 1e-6°）；记录 Swiss 在低
  南纬/部分恒星时输出相对公开定义翻转 180° 的边界（本库按定义取东点）；
  不改 `Chart`、既有宫制结果、界面或视觉；见
  [ADR-0505](docs/adr/0505-western-horizontal-house-system.md)；
- 已实现西洋恒星黄道剩余有锚点体系：`AyanamsaSystem` 追加 `J2000`、
  `J1900`、`B1950`、`Aryabhata522`、`Lahiri1940`、`LahiriVP285`、
  `KrishnamurtiVP291`、`LahiriICRC`、`SkydramMardyks`、
  `GalacticEquatorFiorenza`；`src/ayanamsa.cpp` 按 Swiss Ephemeris 公开
  ayanamsa 表同名行给出锚点（J2000/J1900/B1950 零锚点、Aryabhata 522/
  VP285/VP291 零锚点、Lahiri 1940 22.44597222°、Lahiri ICRC
  23.25°−0.00464207°、Skydram 30°、Fiorenza 25°），按既有 IAU 2006/P03
  总进动传播并归一化（Lahiri 1940/ICRC 不使用 Newcomb 多项式，按 P03
  可能有角秒级差异），名称返回 `J2000`、`J1900`、`B1950`、`Aryabhata 522`、
  `Lahiri 1940`、`Lahiri VP285`、`Krishnamurti-Senthilathiban`、
  `Lahiri ICRC`、`Skydram (Mardyks)`、`Galactic Equator (Fiorenza)`；
  应用 `--ayanamsa-system` 接受 `j2000`、`j1900`、`b1950`、`aryabhata-522`、
  `lahiri-1940`、`lahiri-vp285`、`krishnamurti-vp291`、`lahiri-icrc`、
  `skydram`、`galactic-equator-fiorenza`（及下划线与名称写法），默认仍
  Fagan/Bradley；领域表驱动测试（锚点 Mean、名称、J2000 范围、对 Lahiri
  差恒定）、应用十体系 +Mean 视图测试与真实 LAP（十次启动 8.46–8.93 秒，
  J2000 0.362°、J1900 1.758°、B1950 1.060°、Aryabhata 522 20.937°、
  Lahiri 1940 24.204°、Lahiri VP285 24.225°、Krishnamurti-Senthilathiban
  24.142°、Lahiri ICRC 24.219°、Skydram 30.379°、Fiorenza 25.362°）；
  不改既有体系值、视图/LAP 格式、页面或盘种；见
  [ADR-0506](docs/adr/0506-western-ayanamsa-remaining-anchors.md)；
- 已实现西洋恒星黄道命名动态 ayanamsa（真 Citra 与真 Mula）：`include/
  qizheng/western_stars.hpp` 新增 `true_citra_ayanamsa_deg(provider,
  jd_tdb)`（等价 `spica_ayanamsa_deg`，Spica 恒星黄经恒为 180°）与
  `true_mula_ayanamsa_deg(provider, jd_tdb)`（K. Chandra Hari；Shaula/
  λ Sco 恒星黄经恒为 240°，即 `normalize(Shaula 视黄经 − 240°)`，与
  `star_ayanamsa_deg(provider, FixedStar::Shaula, 240.0, jd_tdb)` 等价）；
  两者随固定恒星自行与视位置（自行、太阳引力偏折、周年光行差、岁差与
  章动）逐日变化，要求 `jd_tdb` 有限且 `fixed_star_position` 成功，错误
  分别带 `true citra ayanamsa`/`true mula ayanamsa` 上下文；不改
  `AyanamsaSystem`、核心 `ayanamsa` 函数或 `Chart`；整盘用通用
  `star_sidereal_chart`，应用沿用 `--star-defined-ayanamsa Spica:180`/
  `Shaula:240` 与既有只读 LAP 状态；真实 DE440s 测试（等价性、星位 240°、
  速度与 NaN 路径）与真实 LAP（`恒星黄道 · Shaula 定义 240.000° · 黄经
  偏移 24.943° · 12 锚点`，启动 8.00 秒）验证；True Revati/True Pushya
  需补 ζ Psc/δ Cnc 星表；见
  [ADR-0507](docs/adr/0507-western-named-true-ayanamsas.md)；
- 已实现西洋恒星黄道命名动态 ayanamsa（真 Revati 与真 Pushya）：
  `include/qizheng/western_stars.hpp` 新增
  `true_revati_ayanamsa_deg(provider, jd_tdb)`（ζ Psc 视黄经恒为
  359°50′＝双鱼 29°50′，即 `normalize(ζ Psc 视黄经 − 359°50′)`）与
  `true_pushya_ayanamsa_deg(provider, jd_tdb)`（δ Cnc 视黄经恒为 106°＝
  巨蟹 16°，PVRN Rao，即 `normalize(δ Cnc 视黄经 − 106°)`）；
  `fixed_star_position` 的视位置核心提取为内部 `star_position_from_record`，
  原行为与错误文本不变；ζ Psc 与 δ Cnc 使用内部 BSC5 记录（HR 361：
  01h13m43.9s +07°34′31″、pm +0.144/−0.056；HR 3461：08h44m41.1s
  +18°09′15″、pm −0.018/−0.228），不进入公开的 60 颗固定恒星目录
  （既有固定恒星视图/LAP 计数与示例不变）；错误分别带 `true revati
  ayanamsa`/`true pushya ayanamsa` 上下文；不改 `AyanamsaSystem`、`Chart`，
  `--star-defined-ayanamsa` 不能表达这两个体系、未接入 LAP；真实 DE440s
  测试（J2000 约 20.044°/22.722°、±0.05°；J2000→J2100 约 1.3972°、
  ±0.02°；本命范围与 NaN 路径）验证；见
  [ADR-0508](docs/adr/0508-western-true-revati-pushya-ayanamsas.md)；
- 已实现西洋恒星黄道银心动态 ayanamsa（四个银心口径）：
  `include/qizheng/western_stars.hpp` 新增
  `galactic_center_0_sagittarius_ayanamsa_deg`（Sgr A* 视黄经 − 240°）、
  `galactic_center_0_capricorn_ayanamsa_deg`（− 270°）、
  `galactic_center_gil_brand_ayanamsa_deg`（− (210° + 90° ×
  0.3819660113)）与 `dhruva_galactic_center_ayanamsa_deg`（沿日期真赤道
  时圈极投影到黄道后 − 246.6667°，Wilhelm）；递归复用内部
  `star_position_from_record` 并新增 Sgr A* 内部记录（公开 ICRS 坐标
  RA 266.4168371°、Dec −29.0078106°、0 自行），`RecordedStarPosition`
  增加 `polar_longitude_deg`；视位置链含自行、太阳引力偏折、周年光行差、
  岁差与章动；错误带 `galactic center ayanamsa` 上下文；不改
  `AyanamsaSystem`、`Chart`、公开 60 颗目录、应用或 LAP；真实 DE440s
  测试（J2000 约 26.8422°/356.8422°/22.4653°/20.0352°、0 Cap = 0 Sag −
  30°、Gil Brand = 0 Sag − 4.37694°、百年变化 1.4020°/1.4641°、NaN
  路径）验证；银道面/银极口径未做；见
  [ADR-0509](docs/adr/0509-western-galactic-center-ayanamsas.md)；
- 已实现西洋恒星黄道银道面动态 ayanamsa（IAU 1958、2010 银极、Ardra）：
  `include/qizheng/western_stars.hpp` 新增
  `galactic_equator_iau1958_ayanamsa_deg`、`galactic_equator_ayanamsa_deg`
  与 `galactic_equator_mula_ayanamsa_deg`（只依赖 TT 儒略日、不调用星历）；
  银极取公开 ICRS 坐标（IAU 1958：RA 192.85948°、Dec +27.12825°；
  Liu/Zhu/Zhang 2010：RA 192.9029799°、Dec 27.1031092°），只做
  ICRS→日期真赤道（岁差、章动、框架偏差）→日期真黄道换算，不含周年
  光行差与太阳引力偏折；公式为银极真黄经 − 150°（再减 6°40′ 得 Ardra）；
  `src/ephemeris/reduction.hpp` 公开内部 `true_obliquity_rad`；错误带
  `galactic equator ayanamsa` 上下文；不改 `AyanamsaSystem`、`Chart`、
  应用或 LAP；测试（J2000 约 30.0194°/30.0722°/23.4056°、Mula = Galactic
  Equator − 6°40′、现代 − IAU 1958 约 0.05287°、J2000→J2100 约
  1.4094°、NaN 路径）；与 Swiss 2.10.03 同名模式差约 0.0038°（≈14″，
  章动口径差）；见
  [ADR-0510](docs/adr/0510-western-galactic-equator-ayanamsas.md)；
- 已补齐 Swiss 公开 ayanamsa 表剩余三体系：`AyanamsaSystem` 追加
  `DjwhalKhul`（J1900 锚点 360° − 333.0369024° = 26.9630976°，按 P03
  传播，名称 `Djwhal Khul`）与 `JNBhasin`（J1900 锚点 360° − 338.634444°
  = 21.365556°，按 P03 传播，名称 `J.N. Bhasin`）；`include/qizheng/
  western_stars.hpp` 新增 `true_sheoran_ayanamsa_deg(provider, jd_tdb)`
  （δ Cnc 视黄经 − 103.49264221625°，Sunil Sheoran 2017，复用 True Pushya
  内部 BSC5 记录，与 True Pushya 之差恒为 2.50735778375°；错误带
  `true sheoran ayanamsa` 上下文）；应用 `--ayanamsa-system` 接受
  `djwhal-khul`、`jn-bhasin`（及别名）；至此 Swiss 公开表 0–46 号 47 个
  预定义体系在本库均有领域入口（35 个静态 + 12 个动态）；测试（静态锚点/
  名称/J2000/对 Lahiri 差恒定；True Sheoran J2000 约 25.2306°、与 True
  Pushya 差 2.50735778375°、百年变化、NaN；应用两静态视图）与真实 LAP
  （`恒星黄道 · Djwhal Khul · 平 · 黄经偏移 28.721° · 12 锚点`、`恒星
  黄道 · J.N. Bhasin · 平 · 黄经偏移 23.124° · 12 锚点`）验证；不改既有
  体系值、视图/LAP 格式、页面或盘种；见
  [ADR-0511](docs/adr/0511-western-ayanamsa-final-three.md)；
- 已实现命名动态 ayanamsa 统一入口与整盘换算：`include/qizheng/
  western_stars.hpp` 新增 `NamedDynamicAyanamsa`（12 值：True
  Citra/Revati/Pushya/Mula/Sheoran、银心 0 Sag/0 Cap/Gil Brand/Dhruva、
  银道面 IAU 1958/2010 银极/mid-Mula）、`named_dynamic_ayanamsa_name`、
  `named_dynamic_ayanamsa_deg`（转发既有独立函数并保留错误上下文；未知
  枚举 `named dynamic ayanamsa: invalid ayanamsa`）与
  `named_dynamic_sidereal_chart`（`NamedDynamicSiderealChart`：以
  `chart.request.jd_tdb` 求 ayanamsa 与 TDB ±0.5 天速度并换算十曜黄经/
  星座/速度/逆行、上升/中天与十二宫头，`request.options.sidereal` 保持
  关闭）；内部 `convert_sidereal_chart` 同时供 Spica 与通用星定义整盘
  换算使用（行为与错误文本不变）；不改 `AyanamsaSystem`、`Chart`，未接入
  应用或 LAP；真实 DE440s 测试（12 枚举等价与整盘换算、非法枚举、NaN、
  已标记输入）；见
  [ADR-0512](docs/adr/0512-western-named-dynamic-ayanamsa-entry.md)；
- 已接入应用命名动态 ayanamsa 启动选项与只读 LAP 状态：
  `app/src/western_view_model.hpp/.cpp` 新增
  `WesternNamedDynamicSiderealChartViewModel` 与
  `make_western_named_dynamic_sidereal_chart_view_model(provider, chart,
  ayanamsa)`（`summary` 如 `恒星黄道 · True Citra 定义 · 黄经偏移 N.NNN° ·
  12 锚点`，12 条 `锚点 本命 X° 恒星 Y°`）；`WesternViewModel` 追加可选
  `named_dynamic_sidereal_chart`；`app/src/main.cpp` 新增
  `--dynamic-ayanamsa NAME`（`true-citra`、`true-revati`、`true-pushya`、
  `true-mula`、`true-sheoran`、`gc-0-sag`、`gc-0-cap`、`gil-brand`、
  `dhruva`、`gal-equ-iau1958`、`gal-equ`、`gal-equ-mula` 及下划线/名称/
  简写别名；非法名称退出码 2），本命视图初始与每次重建后构建（失败打印
  `命名动态 ayanamsa 视图失败` 并留空）；LAP 新增只读
  `state.named_dynamic_sidereal_chart`/`state.named_dynamic_sidereal_chart_list`；
  不改 `Chart`、既有视图/状态、页面、盘种或视觉；app 测试（12 枚举与领域
  对比、True Citra 与 Spica 一致、非法枚举/NaN）与真实 LAP（`恒星黄道 ·
  True Citra 定义 · 黄经偏移 24.199° · 12 锚点`、Gil Brand 22.832°、
  Galactic Equator mid-Mula 23.774°，启动 8.50–8.89 秒）验证；见
  [ADR-0513](docs/adr/0513-app-named-dynamic-ayanamsa-view-lap-state.md)；
- 已实现西洋 Parans 纬度带（与经度无关）：新增 `ParanLatitudeBand`、
  `ParanLatitudeBandSet` 与 `paran_latitude_bands(chart, options)`；
  只读取十曜视黄经/黄纬与真黄赤交角求真赤道视 RA/δ，不读取 GAST、
  地点、上升/中天、宫头、速度或 GMST，也不返回经度；角型组合与求法
  沿用 `parans`：地平角×子午角与地平角×地平角，至少含一个地平角，
  `first_body < second_body` 按 `Body` 枚举规范化；`ParanOptions::max_abs_latitude_deg`
  默认 89°，只返回 `|latitude| <= 上限` 的纬线；`bands` 按纬度、星体
  枚举、角型枚举排序；与 `parans` 的纬度多重集一致，但 `parans` 用 GAST
  给出本命时刻经度交点；相同/对跖星体、天球极、地平体恰在子午圈、地平
  星赤纬 0 且 |H|=90 的退化情形跳过；不调用星历、不修改 `Chart`、
  既有 `parans`、盘种、界面或 LAP；桩与真实 DE440s 测试；见
  [ADR-0261](docs/adr/0261-western-parans-latitude-bands.md)；
- 已实现西洋 Parans 纬度带出生地筛选：新增
  `ParanLatitudeProximityOptions`（`bands` 与 `orb_deg`，默认 1°）、
  `ParanLatitudeProximity`、`ParanLatitudePlaceProximity`、
  `ParanLatitudeProximitySet` 与
  `paran_latitude_proximities(chart, places, options)`；按
  `|band.latitude_deg - place.latitude_deg| <= orb_deg`（边界包含）筛选，
  返回每地点命中带、最小球面角距、最近点（带纬度 + 地点经度）与带索引；
  地点与输入同序、命中按距离升序（同距保持带序）；空列表仍校验
  `Chart`/选项；`orb_deg` 须有限且在 `[0, 180)`；不读 GAST、不调用星历、
  不修改 `Chart`、既有 `parans`/`paran_latitude_bands`、盘种、界面或
  LAP；桩与真实 DE440s 测试；见
  [ADR-0263](docs/adr/0263-western-paran-latitude-proximities.md)；
- 已实现西洋行星至行星主限（Placidus 比例半日弧）：新增
  `PrimaryDirectionBetween`、`PrimaryDirectionBetweenSet` 与
  `primary_directions_between_bodies(chart, options)`；在 `InMundo`/
  `InZodiaco`（复用 `PrimaryDirectionOptions`）下求十曜两两有序对（90 条）
  的正向/逆向弧；每颗星取所在半球的半日弧 `SA`（`|H| < DSA` 地平线上
  取 `DSA = 90° + AD`，否则 `NSA = 90° − AD`）与到该半球子午线的赤道
  距离 `MD`（上半 `|H|`、下半 `180° − |H|`）；正向弧
  `|MD_p − SA_p × MD_s / SA_s|`、逆向弧交换两星；两弧在 `[0,180]`、
  不互补；1e-9° 内为 0；`direct_years` 非负、`converse_years` 非正，
  日期按既有时间键映射；`converse(s,p) = direct(p,s)`；按 `kBodyOrder`
  排 significator/promissor 跳过同一星体；不读取宫头/角度/速度/相位/
  GMST，不调用星历、不修改 `Chart`；非法速率/年长/frame、缺曜、坐标/
  地点/黄赤交角错误、极圈/天球极、半天弧退化或 `MD` 越界报错；桩与
  真实 DE440s 测试；见
  [ADR-0264](docs/adr/0264-western-primary-direction-between-bodies.md)；
- 已实现西洋主限黄道平行/反平行（Ptolemaic 等赤纬黄道点）：新增
  `PrimaryDirectionParallelKind`（`Parallel`/`ContraParallel`）、
  `primary_direction_parallel_kind_name`、`PrimaryDirectionParallel`、
  `PrimaryDirectionParallelSet` 与
  `primary_directions_zodiacal_parallels(chart, options)`，复用
  `PrimaryDirectionOptions`（默认 1°/年、365.2422 天/年、`InMundo`）；
  源星赤纬由 `frame` 决定（`InMundo` 用实际黄经/黄纬，`InZodiaco` 黄纬
  视为 0），平行保留、反平行反射后按 `sin δ = sin ε · sin λ` 求等效
  黄道度数（两个解、至点合并，按黄经升序；`|δ_源| > ε` 无解则跳过该
  有序对/类型），再以该黄道点按既有 Placidus 比例半日弧求正逆弧；结果
  按 `significator`、`promissor`、类型、目标黄经排序，每个有序对/
  类型最多两条；目标点不能升落或半天弧退化时该解跳过；选项/本命时刻/
  GAST/地点/真黄赤交角/缺曜/必要黄经黄纬/星体半日弧失败返回带
  `primary directions zodiacal parallels` 上下文的错误；不含世界平行
  （Placidian mundane parallel）/rapt parallel/Regiomontanus 等其他
  体系、恒星或虚点参与、其他时间键、页面或 LAP；不修改 `Chart`、既有
  主限 API、盘种或界面；桩与真实 DE440s 测试；见
  [ADR-0309](docs/adr/0309-western-primary-direction-zodiacal-parallels.md)；
- 已实现西洋主限十曜至十二宫头：新增 `PrimaryDirectionCusp`、
  `PrimaryDirectionCuspSet` 与
  `primary_directions_to_house_cusps(chart, options)`，复用
  `PrimaryDirectionOptions`（默认 1°/年、365.2422 天/年、`InMundo`）；
  四角宫头（1 上升、4 天底、7 下降、10 中天）直接沿用
  `primary_directions` 对应条目（弧/年数/TDB 一致，不读取 `houses` 中
  这四个宫头）；其余八个宫头读取 `houses.cusp_longitudes_deg`
  （黄纬 0），视为受推点按 Placidus 比例半日弧求正逆弧；固定 120 条
  （十曜按 `kBodyOrder`、每曜按宫头 1..12）；八个非角宫头须有限且可
  升落，否则带 `primary directions to house cusps` 上下文报错；四角
  宫头黄经即使非有限也不读取；`InZodiaco` 忽略十曜黄纬；不含行星至
  行星、平行/反平行、其他方向点、其他时间键、页面或 LAP；不调用星历、
  不修改 `Chart`、既有主限 API、盘种或界面；桩与真实 DE440s 测试；
  见 [ADR-0310](docs/adr/0310-western-primary-direction-house-cusps.md)；
- 已实现西洋主限 Placidian rapt parallel：新增
  `PrimaryDirectionRaptParallel`、`PrimaryDirectionRaptParallelSet` 与
  `primary_directions_rapt_parallels(chart, options)`，复用
  `PrimaryDirectionOptions`；`promissor` 为公开公式的应用星/被推动星，
  `significator` 为固定参照；直接弧用两星当前半天弧之和、应用星半天弧
  与赤经差求第二距离，`|MD_p − ΔRA×SA_p/(SA_p+SA_s)|`（半球不同时把
  `significator` 赤经加 180° 后取最小角距）；逆向弧用应用星相反半天弧、
  `180°−MD` 与顺行差 `(RA_s−RA_p) mod 360`；固定 90 个有序对；不含
  mundane parallel、Regiomontanus 等其他体系、其他方向点、页面或 LAP；
  不调用星历、不修改 `Chart`、既有主限 API、盘种或界面；桩与真实
  DE440s 测试；见
  [ADR-0312](docs/adr/0312-western-primary-direction-rapt-parallels.md)；
- 已实现西洋主限 Placidian mundane parallel：新增
  `PrimaryDirectionMundaneParallel`、
  `PrimaryDirectionMundaneParallelSet` 与
  `primary_directions_mundane_parallels(chart, options)`，复用
  `PrimaryDirectionOptions`；`promissor` 为沿日周运动被推动星，
  `significator` 为固定参照星；带符号归一化子午比例
  `f = sign(H)×MD/SA`（地平线上 `MD=|H|`、`SA=DSA`，下方
  `MD=180°−|H|`、`SA=NSA`），目标 `t=−f_significator`，一个日周内取
  `H_upper=t×DSA_promissor` 与
  `H_lower=signed(180°−t×NSA_promissor)` 两个解；直接弧取沿 H 增加
  方向、逆向弧取沿 H 减少方向到两个解的最小非负弧（[0,360)，1e-9°
  归 0），固定 90 个有序对；不含 mundane contra-parallel、其他半日弧
  体系、其他方向点、页面或 LAP；不调用星历、不修改 `Chart`、既有主限
  API、盘种或界面；桩与真实 DE440s 测试；见
  [ADR-0313](docs/adr/0313-western-primary-direction-mundane-parallels.md)；
- 已实现西洋主限 Placidian mundane contra-parallel（世界反平行）：新增
  `PrimaryDirectionMundaneContraParallel`、
  `PrimaryDirectionMundaneContraParallelSet` 与
  `primary_directions_mundane_contra_parallels(chart, options)`，复用
  `PrimaryDirectionOptions` 与 mundane parallel 的带符号归一化子午比例
  `f = sign(H)×MD/SA` 和 90 个有序对；公开定义要求两星位于子午圈同侧、
  地平线异侧且 MD/SA 比值相等；目标 `f_promissor = f_significator` 并
  取与参照星相反的地平线侧：参照星在上方时
  `H_target = signed(180° − f_significator × NSA_promissor)`，下方时
  `H_target = f_significator × DSA_promissor`；直接弧取沿 H 增加方向、
  逆向弧取沿 H 减少方向到唯一目标的最小非负模 360° 弧（1e-9° 归 0）；
  校验与错误处理同 mundane parallel，错误带
  `primary directions mundane contra parallels` 上下文；不含 mundane
  parallel 本身、rapt parallel、黄道平行/反平行、其他半日弧体系、其他
  方向点、页面或 LAP；不调用星历、不修改 `Chart`、既有主限 API、盘种
  或界面；桩与真实 DE440s 独立重算全部 90 条；见
  [ADR-0415](docs/adr/0415-western-primary-direction-mundane-contra-parallels.md)；
- 已实现西洋主限十曜至七赫尔墨斯点：新增
  `PrimaryDirectionLot`、`PrimaryDirectionLotSet` 与
  `primary_directions_to_hermetic_lots(chart, options)`，复用
  `PrimaryDirectionOptions`；方向点取 `hermetic_lots` 七个黄经并视为
  黄纬 0，十曜按 `frame` 取实际黄纬或 0；按非角宫头 Placidus 比例
  半日弧求 `|MD_点−SA_点×MD_星/SA_星|` 与
  `|MD_星−SA_星×MD_点/SA_点|`；固定 70 条（星体 × 七点）；校验继承
  `primary_directions` 与 `hermetic_lots`，错误带
  `primary directions to hermetic lots` 上下文；不含恒星/虚点/中点/
  其他阿拉伯点、其他方向点、其他体系、页面或 LAP；不调用星历、不修改
  `Chart`、既有主限 API、盘种或界面；桩与真实 DE440s 测试；见
  [ADR-0314](docs/adr/0314-western-primary-direction-hermetic-lots.md)；
- 已实现西洋主限十曜至四辅助点：新增
  `PrimaryDirectionAuxiliaryPoint`、
  `PrimaryDirectionAuxiliaryPointSet` 与
  `primary_directions_to_auxiliary_points(chart, options)`，复用
  `PrimaryDirectionOptions`；方向点取 `auxiliary_points` 的宿命点/
  反宿命点/东升点/西降点黄经并视为黄纬 0，十曜按 `frame` 取实际黄纬或
  0；按非角宫头 Placidus 比例半日弧求 `|MD_点−SA_点×MD_星/SA_星|` 与
  `|MD_星−SA_星×MD_点/SA_点|`；固定 40 条（星体 × 四点）；校验继承
  `primary_directions` 与 `auxiliary_points`，错误带
  `primary directions to auxiliary points` 上下文；不含恒星/交点/莉莉丝/
  近地点/七赫尔墨斯点/中点/其他阿拉伯点、其他方向点、其他体系、页面或
  LAP；不调用星历、不修改 `Chart`、既有主限 API、盘种或界面；桩与真实
  DE440s 测试；见
  [ADR-0315](docs/adr/0315-western-primary-direction-auxiliary-points.md)；
- 已实现西洋主限十曜至映点与对映点：新增
  `PrimaryDirectionAntiscionPoint`、
  `PrimaryDirectionAntiscionPointSet` 与
  `primary_directions_to_antiscia(chart, options)`，复用
  `PrimaryDirectionOptions`；方向点取 `antiscion_positions` 中十曜映点
  `normalize(180°−L)` 与对映点 `normalize(360°−L)` 黄经并视为黄纬 0，
  `source` 为映点来源星、`kind` 区分映点/对映点，十曜按 `frame` 取实际
  黄纬或 0；按非角宫头 Placidus 比例半日弧求正逆弧；固定 200 条
  （`body`→`source`→`kind`，含星体到自身映点/对映点）；校验继承
  `primary_directions` 与 `antiscion_positions`；不含上升/中天映点、恒星、
  月球虚点、七赫尔墨斯点、中点、其他阿拉伯点、其他方向点、其他体系、
  页面或 LAP；不调用星历、不修改 `Chart`、既有主限 API、盘种或界面；
  桩与真实 DE440s 测试；见
  [ADR-0426](docs/adr/0426-western-primary-direction-antiscia.md)；
- 已实现应用主限方向汇总加入映点与对映点（第 14 族）：在
  `make_western_primary_directions_view_model` 的“辅助点”之后插入调用
  `primary_directions_to_antiscia(chart, options)`，压入“映点”行，复用
  `row_value` 汇总条数与直接弧范围（固定 200 条）；`rows` 固定 14 行，
  既有 13 族顺序/文本与四角/`state.primary_angle_directions` 不变；
  `state.primary_directions` 含第 14 族；不新增 LAP 键，不改页面、盘种
  或视觉；app 测试核对 14 条标签与固定条数、映点条数同领域、四角文本
  与上升非有限报错；真实 LAP（启动 7.80 秒）含 `辅助点 40 条 · 直接弧
  0.063°–87.062° · 映点 200 条 · 直接弧 0.074°–71.646° · 月虚点（真交点）
  60 条`；见
  [ADR-0427](docs/adr/0427-app-primary-direction-summary-antiscia.md)；
- 已实现西洋主限十曜至六月球虚点：新增
  `PrimaryDirectionLunarPoint`、`PrimaryDirectionLunarPointSet` 与
  `primary_directions_to_lunar_points(provider, chart, node_model,
  options)`，复用 `PrimaryDirectionOptions`；方向点取
  `lunar_point_positions` 的北/南交点、平/真莉莉丝、平/真近地点黄经并
  视为黄纬 0，十曜按 `frame` 取实际黄纬或 0；按非角宫头 Placidus 比例
  半日弧求 `|MD_点−SA_点×MD_星/SA_星|` 与
  `|MD_星−SA_星×MD_点/SA_点|`；固定 60 条（星体 × 六点）；校验继承
  `primary_directions` 与 `lunar_point_positions`（provider 在 `jd_tdb`
  与 ±0.5 天、宫头覆盖、`node_model`），错误带
  `primary directions to lunar points` 上下文；不含恒星/七赫尔墨斯点/
  四辅助点/中点/其他阿拉伯点、其他方向点、其他体系、页面或 LAP；只在
  求虚点位置时调用 provider，不做星历归算；不修改 `Chart`、既有主限
  API、盘种或界面；桩 provider 与真实 DE440s 测试；见
  [ADR-0316](docs/adr/0316-western-primary-direction-lunar-points.md)；
- 已实现西洋主限十曜至六十固定恒星：在 `western_stars.hpp`（实现属于
  `qizheng_ephemeris`）新增 `PrimaryDirectionStar`、
  `PrimaryDirectionStarSet` 与
  `primary_directions_to_fixed_stars(provider, chart, options,
  star_options)`，复用 `PrimaryDirectionOptions` 与
  `FixedStarPositionOptions`；恒星位置取 `fixed_star_position`（BSC5
  子集），`InMundo` 用黄经与黄纬、`InZodiaco` 只用黄经；按非角宫头
  Placidus 比例半日弧求解；按星体→星表顺序，最多 600 条，在本命纬度
  不能升落（`tan φ tan δ` 超出 `[-1,1]`）或半天弧退化的恒星跳过；校验
  继承 `primary_directions` 与 `fixed_star_position`，错误带
  `primary directions to fixed stars` 上下文；不含中点/其他阿拉伯点/
  七赫尔墨斯点/四辅助点/月球虚点作为方向点、其他体系、页面或 LAP；
  不修改 `Chart`、既有主限 API、盘种或界面；真实 DE440s 测试；见
  [ADR-0317](docs/adr/0317-western-primary-direction-fixed-stars.md)；
- 已实现西洋主限十曜至本命中点：新增
  `PrimaryDirectionMidpoint`、`PrimaryDirectionMidpointSet` 与
  `primary_directions_to_midpoints(chart, options)`，复用
  `PrimaryDirectionOptions`；方向点取 `chart_midpoints` 66 对中点的
  `direct_longitude_deg` 与 `opposite_longitude_deg` 并视为黄纬 0，
  十曜按 `frame` 取实际黄纬或 0；按非角宫头 Placidus 比例半日弧求
  `|MD_点−SA_点×MD_星/SA_星|` 与 `|MD_星−SA_星×MD_点/SA_点|`；按星体→
  中点对（`first<second`）→ direct/opposite 排列，固定 1320 条；校验
  继承 `primary_directions` 与 `chart_midpoints`，错误带
  `primary directions to midpoints` 上下文；不含扩展中点（171 对）/
  恒星/七赫尔墨斯点/四辅助点/月球虚点/其他阿拉伯点作为方向点、其他
  体系、页面或 LAP；不调用星历、不修改 `Chart`、既有主限 API、盘种或
  界面；桩与真实 DE440s 测试；见
  [ADR-0318](docs/adr/0318-western-primary-direction-midpoints.md)；
- 已实现西洋主限十曜至扩展中点：新增
  `PrimaryDirectionExtendedMidpoint`、
  `PrimaryDirectionExtendedMidpointSet` 与
  `primary_directions_to_extended_midpoints(chart, options)`，复用
  `PrimaryDirectionOptions` 与 `chart_midpoints_extended` 的 19 锚点
  171 对中点的 `direct_longitude_deg`/`opposite_longitude_deg`（黄纬
  0），十曜按 `frame` 取实际黄纬或 0；按非角宫头 Placidus 比例半日弧
  求解；按星体→扩展中点对（`first<second`）→ direct/opposite 排列，
  固定 3420 条；校验继承 `primary_directions` 与
  `chart_midpoints_extended`（含七赫尔墨斯点前提），错误带
  `primary directions to extended midpoints` 上下文；不含其他阿拉伯点/
  方向点、其他体系、页面或 LAP；不调用星历、不修改 `Chart`、既有主限
  API、盘种或界面；桩与真实 DE440s 测试；见
  [ADR-0321](docs/adr/0321-western-primary-direction-extended-midpoints.md)；
- 已实现应用法达视图模型与 LAP 语义状态：新增
  `WesternFirdariaViewModel` 与
  `make_western_firdaria_view_model(chart, target_jd_tdb, options)`
  （`app/src/western_view_model.hpp/.cpp`），以默认 `FirdariaOptions`
  调用 `firdaria_periods` 与 `firdaria_at` 生成目标时刻主/子周期摘要
  （目标年龄、昼夜、主/子周期区间；`max_level` 3/4 时追加第三层/
  第四层）与 9 个主周期表；`ShellViews` 追加 `firdaria`；`main.cpp` 在
  初始视图（星盘时刻，年龄 0）与每次输入重建（共享目标时刻，留空取
  星盘时刻）时构建，目标越界或计算失败时置空；LAP 新增只读
  `state.firdaria` 与 `state.firdaria_periods`；不改变页面、盘种、布局、
  绘制或截图；app 测试覆盖出生/1 岁/节点主周期/越界/非法 `max_level`/
  `max_level=4`；真实 LAP 验证初始与目标注入后的状态；见
  [ADR-0322](docs/adr/0322-app-firdaria-view-lap-state.md)；
- 已实现应用小限视图模型与 LAP 语义状态：新增
  `WesternProfectionViewModel` 与
  `make_western_profection_view_model(chart, target_jd_tdb, options)`
  （`app/src/western_view_model.hpp/.cpp`），以默认 `ProfectionOptions`
  （十二等分、顺行、365.2422 天/年）调用 `profection_at` 生成目标时刻
  年度/月度/日度/时度小限摘要与 12 年表；`ShellViews` 追加
  `profection`；`main.cpp` 在初始视图（星盘时刻，年龄 0）与每次输入
  重建（共享目标时刻，留空取星盘时刻）时构建，目标早于本命或计算失败
  时置空；LAP 新增只读 `state.profection` 与 `state.profection_years`；
  不改变页面、盘种、布局、绘制或截图；app 测试覆盖出生/1 年/12 年循环/
  十三等分+逆行/错误路径；真实 LAP 验证初始与目标注入后的状态；见
  [ADR-0323](docs/adr/0323-app-profection-view-lap-state.md)；
- 已实现应用黄道释放视图模型与 LAP 语义状态：新增
  `WesternZodiacalReleasingLevel`、
  `WesternZodiacalReleasingViewModel` 与
  `make_western_zodiacal_releasing_view_model(chart, target_jd_tdb, lot,
  options)`（`app/src/western_view_model.hpp/.cpp`），以固定 211 年调用
  `zodiacal_releasing_from_chart`（默认福点起运、精神点可选）求目标
  命中 L1..L4 链与前 12 个 L1（含 LB/角宫/峰值字段）；`ShellViews` 追加
  `zodiacal_releasing`；`main.cpp` 在初始视图（星盘时刻，目标年龄 0）与
  每次输入重建（共享目标时刻，留空取星盘时刻）时构建，目标早于本命/
  达到 211 年跨度末端或失败时置空；LAP 新增只读
  `state.zodiacal_releasing` 与 `state.zodiacal_releasing_periods`；
  不改变页面、盘种、布局、绘制或截图；app 测试覆盖出生/1 年/210 年/
  211 年边界/Spirit/`max_level=3`/错误路径；真实 LAP 验证；见
  [ADR-0324](docs/adr/0324-app-zodiacal-releasing-view-lap-state.md)；
- 已实现应用希腊十年视图模型与 LAP 语义状态：新增
  `WesternDecennialsLevel`、`WesternDecennialsViewModel` 与
  `make_western_decennials_view_model(chart, target_jd_tdb, options)`
  （`app/src/western_view_model.hpp/.cpp`），以固定 75.25 年调用
  `decennials` 求目标命中 L1..L4 链与 7 个 L1 主周期（含起运统治者/
  起算规则/昼夜/受克标记/细分方式）；`ShellViews` 追加 `decennials`；
  `main.cpp` 在初始视图（星盘时刻，目标年龄 0）与每次输入重建（共享
  目标时刻，留空取星盘时刻）时构建，目标早于本命/达到 75.25 年跨度
  末端或失败时置空；LAP 新增只读 `state.decennials` 与
  `state.decennials_periods`；不改变页面、盘种、布局、绘制或截图；
  app 测试覆盖出生/1 年/75 年/75.25 年边界/`max_level=4`/显式起运主星/
  129 天周期/错误路径；真实 LAP 验证；见
  [ADR-0325](docs/adr/0325-app-decennials-view-lap-state.md)；
- 已实现应用中世纪小限视图模型与 LAP 语义状态：新增
  `WesternMedievalProfectionViewModel` 与
  `make_western_medieval_profection_view_model(chart, target_jd_tdb,
  options)`（`app/src/western_view_model.hpp/.cpp`），以默认
  `MedievalProfectionOptions`（365.2422 天/年、从本命上升完整度数起、
  顺行）调用 `medieval_profection_at`，生成目标年龄、累计位移、推进
  黄经/星座与完成整年处年主摘要；`ShellViews` 追加
  `medieval_profection`；`main.cpp` 在初始视图与每次输入重建（共享目标
  时刻，留空取星盘时刻）时构建，目标早于本命或失败时置空；LAP 新增
  只读 `state.medieval_profection`；不改变页面、盘种、布局、绘制或
  截图；app 测试覆盖出生/1 年/2.5 年/30 年/Converse/显式起点/错误
  路径；真实 LAP 验证；见
  [ADR-0326](docs/adr/0326-app-medieval-profection-view-lap-state.md)；
- 已实现应用主限方向汇总加入扩展中点（第 12 族）：在
  `make_western_primary_directions_view_model` 的“中点”后追加
  `primary_directions_to_extended_midpoints(chart, options)`，新增
  “扩展中点”行（3420 条 · 直接弧范围）；`rows` 固定 12 行，既有 11 族
  顺序/文本与 `state.primary_angle_directions` 不变；
  `state.primary_directions` 追加末段 `扩展中点 3420 条 · 直接弧
  0.002°–87.062°`；app 测试核对 12 条标签/条数/四角文本/错误路径；
  不改页面、盘种、布局、绘制或截图；见
  [ADR-0327](docs/adr/0327-app-primary-direction-summary-extended-midpoints.md)；
- 已实现应用相位格局视图与 LAP 语义状态：新增
  `WesternAspectPatternViewModel` 与
  `make_western_aspect_pattern_view_model(chart, options)`
  （`app/src/western_view_model.hpp/.cpp`），以默认
  `AspectPatternOptions` 调用 `aspect_patterns` 按领域顺序生成每条格局
  文本（`格局名 [（星座）] 成员…`）与汇总 `N 条相位格局：…`（无格局
  `无相位格局`）；`WesternViewModel` 追加可选 `aspect_patterns`，主程序
  在本命视图初始与每次重建后填充；LAP 新增只读 `state.aspect_patterns`；
  不改变页面、盘种、布局、绘制或截图；app 测试覆盖默认/Huber 选项、
  36° 间隔样例与非有限黄经错误；真实 LAP 读取 26 条格局；见
  [ADR-0328](docs/adr/0328-app-aspect-pattern-view-lap-state.md)；
- 已实现应用 ACG 视图与 LAP 语义状态：新增 `WesternAcgViewModel`、
  `WesternAcgProximityViewModel` 与
  `make_western_acg_view_model(chart, places, options)`
  （`app/src/western_view_model.hpp/.cpp`），以默认
  `AstrocartographyOptions` 调用 `astrocartography` 与
  `astrocartography_proximities`，生成 40 条线文本（中天/天底
  `太阳 中天 经度 …`、上升/下降 `太阳 上升 纬度 … 至 …（经度 …→…）`）
  与本命地点最近线文本；`WesternViewModel` 追加可选 `acg`，主程序在
  本命视图初始与每次重建后以本命地点填充；LAP 新增只读
  `state.acg_lines` 与 `state.acg_proximities`；不改变页面、盘种、布局、
  绘制或截图；app 测试覆盖 40 条线、地点最近线、空地点与非有限黄经
  错误；真实 LAP 读取 40 条线与地点最近线；见
  [ADR-0329](docs/adr/0329-app-acg-view-lap-state.md)；
- 已实现应用固定恒星视位置视图与 LAP 语义状态：新增
  `WesternFixedStarViewModel` 与
  `make_western_fixed_star_view_model(provider, chart, options)`
  （`app/src/western_view_model.hpp/.cpp`），以默认
  `FixedStarPositionOptions`（太阳引力偏折开启）对 60 颗 BSC5 子集恒星
  调用 `fixed_star_position`，生成英文常用名与日期真黄道/真赤道视位置
  文本（`Achernar 黄经 345.683° 黄纬 -59.384° 赤经 24.681° 赤纬
  -57.107°`）与汇总 `60 颗固定恒星：…`；`WesternViewModel` 追加可选
  `fixed_stars`，主程序在本命视图初始与每次重建后填充；LAP 新增只读
  `state.fixed_stars`；不改变页面、盘种、布局、绘制或截图；app 测试覆盖
  60 颗逐条/汇总与非有限时刻错误；真实 LAP 读取 60 颗；见
  [ADR-0330](docs/adr/0330-app-fixed-star-position-view-lap-state.md)；
- 已实现应用固定恒星每日升落与中天视图及 LAP 语义状态：新增
  `WesternFixedStarRiseSetViewModel` 与
  `make_western_fixed_star_rise_set_view_model(provider, start_jd_tdb,
  end_jd_tdb, location, options)`
  （`app/src/western_view_model.hpp/.cpp`），对 60 颗 BSC5 子集恒星调用
  `fixed_star_rise_set_events`（默认 `RiseSetOptions{}`：恒星阈值
  -0.5667°），事件名映射为升起/落下/上中天/下中天，时间经
  `ut1_jd_from_tdb`/`civil_from_ut1_jd` 转为 UT1 民用时文本；
  `WesternViewModel` 追加可选 `fixed_star_rise_set`，主程序在本命视图
  初始与每次重建后以本命时刻前后各 0.5 天（1 天窗口）与本命地点填充；
  LAP 新增只读 `state.fixed_star_rise_set` 与
  `state.fixed_star_rise_set_list`；不改变页面、盘种、布局、绘制或
  截图；app 测试覆盖 1 天窗口逐条/汇总与空区间错误；真实 LAP 读取
  240 条升落中天事件；见
  [ADR-0339](docs/adr/0339-app-fixed-star-rise-set-view-lap-state.md)；
- 已实现应用固定恒星偕日合视图及 LAP 语义状态：新增
  `WesternHeliacalConjunctionViewModel` 与
  `make_western_heliacal_conjunction_view_model(provider,
  start_jd_tdb, end_jd_tdb)`
  （`app/src/western_view_model.hpp/.cpp`），对 60 颗 BSC5 子集恒星调用
  `heliacal_conjunctions`（1 天采样与过零二分），生成
  `恒星英文名 偕日合 UT1 时刻 黄经 …°` 事件文本；`WesternViewModel`
  追加可选 `heliacal_conjunctions`，主程序在本命视图初始与每次重建后
  以本命时刻前后各 15 天（30 天窗口）填充；LAP 新增只读
  `state.heliacal_conjunctions` 与 `state.heliacal_conjunctions_list`；
  不改变页面、盘种、布局、绘制或截图；app 测试覆盖 30 天窗口逐条/
  汇总与空区间错误；真实 LAP 读取 2 次偕日合；见
  [ADR-0340](docs/adr/0340-app-heliacal-conjunction-view-lap-state.md)；
- 已实现应用固定恒星偕日升/偕日没视图及 LAP 语义状态：新增
  `WesternHeliacalEventViewModel` 与
  `make_western_heliacal_event_view_model(provider, start_jd_tdb,
  end_jd_tdb, location, options)`（`app/src/western_view_model.hpp/.cpp`，
  默认 `HeliacalOptions{}`），对 60 颗 BSC5 子集恒星调用
  `heliacal_events`，生成 `恒星英文名 偕日升/偕日没 UT1 时刻 太阳高度
  …° 时角 …°` 事件文本；`WesternViewModel` 追加可选 `heliacal_events`，
  主程序在本命视图初始与每次重建后以本命时刻前后各 15 天（30 天窗口）
  与本命地点填充；LAP 新增只读 `state.heliacal_events` 与
  `state.heliacal_events_list`；不改变页面、盘种、布局、绘制或截图；
  app 测试覆盖 30 天窗口逐条/汇总与空窗口、地点纬度 90° 错误；真实
  LAP 读取 4 条偕日升落事件；见
  [ADR-0350](docs/adr/0350-app-heliacal-event-view-lap-state.md)；
- 已实现应用古典行星接纳视图及 LAP 语义状态：新增
  `WesternReceptionViewModel` 与
  `make_western_reception_view_model(chart, options)`
  （`app/src/western_view_model.hpp/.cpp`，默认 `ReceptionOptions{}`），
  调用 `receptions(chart, options)`，生成七古典行星间的有向接纳文本
  （如 `太阳 接纳 金星 十度`）与互惠接纳对文本（如 `太阳 ↔ 金星`）；
  `WesternViewModel` 追加可选 `receptions`，主程序在本命视图初始与每次
  重建后填充；LAP 新增只读 `state.receptions`、`state.receptions_list`
  与 `state.mutual_receptions`；不改变页面、盘种、布局、绘制或截图；
  app 测试覆盖逐条/互惠/汇总文本与负 `opposition_deg` 错误；真实 LAP
  读取 28 条接纳与 4 对互惠；见
  [ADR-0351](docs/adr/0351-app-reception-view-lap-state.md)；
- 已实现应用太阳附近状态视图及 LAP 语义状态：新增
  `WesternSolarProximityViewModel` 与
  `make_western_solar_proximity_view_model(chart, options)`
  （`app/src/western_view_model.hpp/.cpp`，默认
  `SolarProximityOptions{}`），调用 `solar_proximities(chart, options)`，
  生成太阳黄经与九曜（月、水、金、火、木、土、天、海、冥）的状态名、
  黄经与最短角距文本；`WesternViewModel` 追加可选 `solar_proximity`，
  主程序在本命视图初始与每次重建后填充；LAP 新增只读
  `state.solar_proximity` 与 `state.solar_proximity_bodies`；不改变页面、
  盘种、布局、绘制或截图；app 测试覆盖 9 条状态文本/汇总与负
  `beams_orb_deg` 错误；真实 LAP 读取 9 条太阳附近状态；见
  [ADR-0352](docs/adr/0352-app-solar-proximity-view-lap-state.md)；
- 已实现应用月空亡视图及 LAP 语义状态：新增
  `WesternVoidOfCourseViewModel` 与
  `make_western_void_of_course_view_model(chart, options)`
  （`app/src/western_view_model.hpp/.cpp`，默认
  `VoidOfCourseOptions{}`：传统范围、`Perfection` 精确成相口径），
  调用 `void_of_course_moon(chart, options)`，生成范围/口径/判定摘要与
  月亮黄经速度、离星座时间、下一/上一相位与标志文本；`WesternViewModel`
  追加可选 `void_of_course`，主程序在本命视图初始与每次重建后填充；
  LAP 新增只读 `state.void_of_course` 与 `state.void_of_course_details`；
  不改变页面、盘种、布局、绘制或截图；app 测试覆盖摘要/详情/连接文本
  与负 `moon_applying_orb_deg` 错误；真实 LAP 读取 `传统 · 精确成相 ·
  非空亡` 与详情；见
  [ADR-0353](docs/adr/0353-app-void-of-course-view-lap-state.md)；
- 已实现应用十二宫宫头宫神星视图及 LAP 语义状态：新增
  `WesternHouseAlmutenViewModel` 与
  `make_western_house_almuten_view_model(chart, options)`
  （`app/src/western_view_model.hpp/.cpp`，默认 `DignityOptions{}`），
  调用 `house_almutens(chart, options)`，生成十二宫宫头的星座/度数与
  并列宫神星文本，以及昼夜与各行星宫神星计数摘要；`WesternViewModel`
  追加可选 `house_almutens`，主程序在本命视图初始与每次重建后填充；
  LAP 新增只读 `state.house_almutens` 与 `state.house_almutens_list`；
  不改变页面、盘种、布局、绘制或截图；app 测试覆盖 12 条宫头/汇总文本
  与非法三分体系错误；真实 LAP 读取 12 条宫头宫神星；见
  [ADR-0354](docs/adr/0354-app-house-almuten-view-lap-state.md)；
- 已实现应用行星喜乐宫视图及 LAP 语义状态：新增
  `WesternPlanetaryJoyViewModel` 与
  `make_western_planetary_joy_view_model(chart)`
  （`app/src/western_view_model.hpp/.cpp`），调用 `planetary_joys(chart)`，
  生成七古典行星（日、月、水、金、火、木、土）的传统喜乐宫号、按本命
  宫头判定的实际落宫与是否在喜乐宫文本；`WesternViewModel` 追加可选
  `planetary_joys`，主程序在本命视图初始与每次重建后填充；LAP 新增
  只读 `state.planetary_joys` 与 `state.planetary_joys_list`；不改变页面、
  盘种、布局、绘制或截图；app 测试覆盖 7 条星体/汇总文本与宫头 NaN
  错误；真实 LAP 读取 7 条喜乐宫状态；见
  [ADR-0355](docs/adr/0355-app-planetary-joy-view-lap-state.md)；
- 已实现应用古典行星必然尊贵评分视图及 LAP 语义状态：新增
  `WesternDignityScoreViewModel` 与
  `make_western_dignity_score_view_model(chart, options)`
  （`app/src/western_view_model.hpp/.cpp`，默认 `DignityOptions{}`），
  调用 `dignity_scores(chart, options)`，生成七古典行星（日、月、水、
  金、火、木、土）的 Lilly 必然尊贵总分与游走标志文本；
  `WesternViewModel` 追加可选 `dignity_scores`，主程序在本命视图初始与
  每次重建后填充；LAP 新增只读 `state.dignity_scores` 与
  `state.dignity_scores_list`；不改变页面、盘种、布局、绘制或截图；
  app 测试覆盖逐条/汇总文本与非法三分体系错误；真实 LAP 读取 7 条
  尊贵评分；见
  [ADR-0356](docs/adr/0356-app-dignity-score-view-lap-state.md)；
- 已实现应用古典行星定位星链视图及 LAP 语义状态：新增
  `WesternDispositorViewModel` 与
  `make_western_dispositor_view_model(chart)`
  （`app/src/western_view_model.hpp/.cpp`），调用
  `dispositor_chains(chart)`，生成七古典行星（日、月、水、金、火、木、
  土）定位星链文本（自庙为 `星体 自庙`，其余以 ` → ` 连接，闭环追加
  ` 闭环`）；`WesternViewModel` 追加可选 `dispositors`，主程序在本命
  视图初始与每次重建后填充；LAP 新增只读 `state.dispositors` 与
  `state.dispositors_list`；不改变页面、盘种、布局、绘制或截图；app
  测试覆盖 7 条链文本/汇总与太阳黄经 NaN 错误；真实 LAP 读取 7 条
  定位星链；见
  [ADR-0357](docs/adr/0357-app-dispositor-view-lap-state.md)；
- 已实现应用古典行星光线传递与收集视图及 LAP 语义状态：新增
  `WesternLightTransferViewModel` 与
  `make_western_light_transfer_view_model(chart, orbs)`
  （`app/src/western_view_model.hpp/.cpp`，默认 `AspectOrbs{}`），调用
  `translations_of_light` 与 `collections_of_light`，生成七古典行星的
  传递光线与收集光线文本；`WesternViewModel` 追加可选 `light_transfer`，
  主程序在本命视图初始与每次重建后填充；LAP 新增只读
  `state.light_translations`、`state.light_translations_list` 与
  `state.light_collections`；不改变页面、盘种、布局、绘制或截图；app
  测试覆盖传递/收集逐条文本与汇总、负 `opposition_deg` 错误；真实 LAP
  读取 3 条传递、0 条收集；见
  [ADR-0358](docs/adr/0358-app-light-transfer-view-lap-state.md)；
- 已实现应用行星宗派半球与 hayz 视图及 LAP 语义状态：新增
  `WesternHayzViewModel` 与
  `make_western_hayz_view_model(chart)`
  （`app/src/western_view_model.hpp/.cpp`），调用
  `planetary_hayz(chart)`，生成七古典行星（日、月、水、金、火、木、土）
  的宗派归属、性别、所在星座、几何高度、地平线上下与 halb/hayz 判定
  文本（水星 `不判`）；`WesternViewModel` 追加可选 `hayz`，主程序在本命
  视图初始与每次重建后填充；LAP 新增只读 `state.hayz` 与
  `state.hayz_list`；不改变页面、盘种、布局、绘制或截图；app 测试覆盖
  7 条星体/汇总文本与地点纬度 90° 错误；真实 LAP 读取 7 条 halb/hayz；
  见 [ADR-0359](docs/adr/0359-app-hayz-view-lap-state.md)；
- 已实现应用行星黄经相位（东出/西入）视图及 LAP 语义状态：新增
  `WesternPlanetaryPhaseViewModel` 与
  `make_western_planetary_phase_view_model(chart)`
  （`app/src/western_view_model.hpp/.cpp`），调用
  `planetary_phases(chart)`，生成水星、金星、火星、木星、土星相对太阳
  的东出/西入/未定相位、归一黄经与顺行角距文本；`WesternViewModel`
  追加可选 `planetary_phases`，主程序在本命视图初始与每次重建后填充；
  LAP 新增只读 `state.planetary_phases` 与
  `state.planetary_phases_list`；不改变页面、盘种、布局、绘制或截图；
  app 测试覆盖 5 条星体/汇总文本与太阳黄经 NaN 错误；真实 LAP 读取 5 条
  行星黄经相位；见
  [ADR-0360](docs/adr/0360-app-planetary-phase-view-lap-state.md)；
- 已实现应用古典行星偶然尊贵评分视图及 LAP 语义状态：新增
  `WesternAccidentalDignityViewModel` 与
  `make_western_accidental_dignity_view_model(chart, options)`
  （`app/src/western_view_model.hpp/.cpp`，默认
  `AccidentalDignityOptions{}`），调用
  `accidental_dignities(chart, options)`，生成七古典行星的宫位、总分与
  已命中分项（分项名、带符号权重与部分相成相见证星）文本；
  `WesternViewModel` 追加可选 `accidental_dignities`，主程序在本命视图
  初始与每次重建后填充；LAP 新增只读 `state.accidental_dignities` 与
  `state.accidental_dignities_list`；不改变页面、盘种、布局、绘制或
  截图；app 测试覆盖 7 条分项/总分/汇总文本与负 `partile_orb_deg` 错误；
  真实 LAP 读取 7 条偶然尊贵；见
  [ADR-0361](docs/adr/0361-app-accidental-dignity-view-lap-state.md)；
- 已实现应用古典行星尊贵合计视图及 LAP 语义状态：新增
  `WesternDignityTotalViewModel` 与
  `make_western_dignity_total_view_model(chart, options)`
  （`app/src/western_view_model.hpp/.cpp`，默认
  `DignityTotalOptions{}`），调用 `dignity_totals(chart, options)`，
  生成七古典行星（日、月、水、金、火、木、土）的必然、互容、偶然与
  合计分数文本；`WesternViewModel` 追加可选 `dignity_totals`，主程序在
  本命视图初始与每次重建后填充；LAP 新增只读 `state.dignity_totals` 与
  `state.dignity_totals_list`；不改变页面、盘种、布局、绘制或截图；
  app 测试覆盖 7 条分项/合计文本与负 `partile_orb_deg` 错误；真实 LAP
  读取 7 条尊贵合计；见
  [ADR-0362](docs/adr/0362-app-dignity-total-view-lap-state.md)；
- 已实现应用古典行星夹宫与吉星围合视图及 LAP 语义状态：新增
  `WesternBesiegementViewModel` 与
  `make_western_besiegement_view_model(chart, options)`
  （`app/src/western_view_model.hpp/.cpp`），以默认
  `BesiegementOptions{}`（容许度 12°）调用 `besiegements(chart, options)`
  与 `benefic_besiegements(chart, options)`，生成目标、前后夹持星与角距
  文本；`WesternViewModel` 追加可选 `besiegements`，主程序在本命视图
  初始与每次重建后填充；LAP 新增只读 `state.besiegements`、
  `state.besiegements_list` 与 `state.benefic_besiegements`；不改变页面、
  盘种、布局、绘制或截图；app 测试覆盖两组条目/摘要文本与 `orb_deg=-1`
  错误；真实 LAP 读取摘要 0/0 与空列表；见
  [ADR-0363](docs/adr/0363-app-besiegement-view-lap-state.md)；
- 已实现应用古典行星光线围攻（Sahl 口径）视图及 LAP 语义状态：新增
  `WesternRayBesiegementViewModel` 与
  `make_western_ray_besiegement_view_model(chart, options)`
  （`app/src/western_view_model.hpp/.cpp`），以默认
  `RayBesiegementOptions{}`（合 8°、刑 7°、冲 8°）调用
  `ray_besiegements(chart, options)`，生成目标从凶星分离并向另一凶星
  入相的相位中文名与角距文本；`WesternViewModel` 追加可选
  `ray_besiegements`，主程序在本命视图初始与每次重建后填充；LAP 新增
  只读 `state.ray_besiegements` 与 `state.ray_besiegements_list`；不改变
  页面、盘种、布局、绘制或截图；app 测试覆盖逐条/摘要文本与
  `conjunction_deg=-1` 错误；真实 LAP 读取摘要 0 条与空列表；见
  [ADR-0364](docs/adr/0364-app-ray-besiegement-view-lap-state.md)；
- 已实现应用 al-Biruni 围合（星座层面身体围困）视图及 LAP 语义状态：
  新增 `WesternAlBiruniBesiegementViewModel` 与
  `make_western_al_biruni_besiegement_view_model(chart, options)`
  （`app/src/western_view_model.hpp/.cpp`），以默认
  `AlBiruniBesiegementOptions{}`（夹持星对为凶星）调用
  `al_biruni_besiegements(chart, options)`，生成目标、`同星座`/`相邻星座`、
  前后夹持星与角距文本；`WesternViewModel` 追加可选
  `al_biruni_besiegements`，主程序在本命视图初始与每次重建后填充；LAP
  新增只读 `state.al_biruni_besiegements` 与
  `state.al_biruni_besiegements_list`；不改变页面、盘种、布局、绘制或
  截图；app 测试覆盖逐条/摘要文本与非法 `pair` 错误；真实 LAP 读取摘要
  0 条与空列表；见
  [ADR-0365](docs/adr/0365-app-al-biruni-besiegement-view-lap-state.md)；
- 已实现应用 al-Biruni 光线围困视图及 LAP 语义状态：新增
  `WesternAlBiruniRayBesiegementViewModel` 与
  `make_western_al_biruni_ray_besiegement_view_model(chart, options)`
  （`app/src/western_view_model.hpp/.cpp`），以默认
  `AlBiruniRayBesiegementOptions{}`（夹持星对为凶星、六合 6°、刑 7°）
  调用 `al_biruni_ray_besiegements(chart, options)`，生成目标、相位中文
  名、前/后夹持星与有向黄经差文本；`WesternViewModel` 追加可选
  `al_biruni_ray_besiegements`，主程序在本命视图初始与每次重建后填充；
  LAP 新增只读 `state.al_biruni_ray_besiegements` 与
  `state.al_biruni_ray_besiegements_list`；不改变页面、盘种、布局、
  绘制或截图；app 测试覆盖逐条/摘要文本与负 `sextile_deg` 错误；真实
  LAP 读取摘要 0 条与空列表；见
  [ADR-0366](docs/adr/0366-app-al-biruni-ray-besiegement-view-lap-state.md)；
- 已实现应用围困干预（Porphyry 第三星光线）视图及 LAP 语义状态：新增
  `WesternEnclosureInterventionViewModel` 与
  `make_western_enclosure_intervention_view_model(chart, options)`
  （`app/src/western_view_model.hpp/.cpp`），以默认
  `EnclosureInterventionOptions{}`（夹持星对为凶星、容许度 7°）调用
  `enclosure_interventions(chart, options)`，生成目标、干预星、相位中文
  名、光线落点黄经、有向偏移与绝对偏差文本；`WesternViewModel` 追加
  可选 `enclosure_interventions`，主程序在本命视图初始与每次重建后填充；
  LAP 新增只读 `state.enclosure_interventions` 与
  `state.enclosure_interventions_list`；不改变页面、盘种、布局、绘制或
  截图；app 测试覆盖逐条/摘要文本与负 `orb_deg` 错误；真实 LAP 读取
  6 条；见
  [ADR-0367](docs/adr/0367-app-enclosure-intervention-view-lap-state.md)；
- 已实现应用遏制（containment，perischesis）视图及 LAP 语义状态：新增
  `WesternContainmentViewModel` 与
  `make_western_containment_view_model(chart)`
  （`app/src/western_view_model.hpp/.cpp`），调用 `containments(chart)`，
  经 `zodiac_sign_name`/`aspect_name` 生成目标、包围星、目标星座、后/前
  相邻星座与对应相位文本；`WesternViewModel` 追加可选 `containments`，
  主程序在本命视图初始与每次重建后填充；LAP 新增只读
  `state.containments` 与 `state.containments_list`；不改变页面、盘种、
  布局、绘制或截图；app 测试覆盖逐条/摘要文本与太阳黄经 NaN 错误；
  真实 LAP 读取 8 条；见
  [ADR-0368](docs/adr/0368-app-containment-view-lap-state.md)；
- 已实现应用围攻虐待（未受干预的身体围困）视图及 LAP 语义状态：新增
  `WesternUnmitigatedBesiegementViewModel` 与
  `make_western_unmitigated_besiegement_view_model(chart, options)`
  （`app/src/western_view_model.hpp/.cpp`），以默认
  `UnmitigatedBesiegementOptions{}`（夹持星对为凶星、身体围困容许度
  12°、干预容许度 7°）调用 `unmitigated_besiegements(chart, options)`，
  生成目标、`夹宫`/`围合`、前后夹持星与角距文本；`WesternViewModel`
  追加可选 `unmitigated_besiegements`，主程序在本命视图初始与每次重建后
  填充；LAP 新增只读 `state.unmitigated_besiegements` 与
  `state.unmitigated_besiegements_list`；不改变页面、盘种、布局、绘制
  或截图；app 测试覆盖逐条/摘要文本与负 `body_orb_deg` 错误；真实 LAP
  读取摘要 0 条与空列表；见
  [ADR-0369](docs/adr/0369-app-unmitigated-besiegement-view-lap-state.md)；
- 已实现应用映点与对映点位置视图及 LAP 语义状态：新增
  `WesternAntiscionPositionViewModel` 与
  `make_western_antiscion_position_view_model(chart)`
  （`app/src/western_view_model.hpp/.cpp`），调用
  `antiscion_positions(chart)`，经 `chart_point_name`/`zodiac_sign_name`
  生成十曜、上升、中天的源黄经、映点/对映点黄经、星座与落宫文本；
  `WesternViewModel` 追加可选 `antiscion_positions`，主程序在本命视图
  初始与每次重建后填充；LAP 新增只读 `state.antiscion_positions` 与
  `state.antiscion_positions_list`；不改变页面、盘种、布局、绘制或
  截图；app 测试覆盖逐条/摘要文本与太阳黄经 NaN 错误；真实 LAP 读取
  12 条；见
  [ADR-0370](docs/adr/0370-app-antiscion-position-view-lap-state.md)；
- 已实现应用映点直接接触视图及 LAP 语义状态：新增
  `WesternAntiscionContactViewModel` 与
  `make_western_antiscion_contact_view_model(chart, options)`
  （`app/src/western_view_model.hpp/.cpp`），以默认
  `AntiscionContactOptions{}`（容许度 1°）调用
  `antiscion_contacts(chart, options)`，经 `chart_point_name`、
  `antiscion_kind_name` 生成第一/第二锚点、`映点`/`对映点`、反射黄经与
  圆周偏差文本；`WesternViewModel` 追加可选 `antiscion_contacts`，主程序
  在本命视图初始与每次重建后填充；LAP 新增只读
  `state.antiscion_contacts` 与 `state.antiscion_contacts_list`；不改变
  页面、盘种、布局、绘制或截图；app 测试覆盖逐条/摘要文本与负
  `orb_deg` 错误；真实 LAP 读取 2 条；见
  [ADR-0371](docs/adr/0371-app-antiscion-contact-view-lap-state.md)；
- 已实现应用赤纬位置视图及 LAP 语义状态：新增
  `WesternDeclinationPositionViewModel` 与
  `make_western_declination_position_view_model(chart)`
  （`app/src/western_view_model.hpp/.cpp`），调用
  `declination_positions(chart)`，经 `chart_point_name` 生成十曜、上升、
  中天的源黄经、黄纬与赤道赤纬文本；`WesternViewModel` 追加可选
  `declination_positions`，主程序在本命视图初始与每次重建后填充；LAP
  新增只读 `state.declination_positions` 与
  `state.declination_positions_list`；不改变页面、盘种、布局、绘制或
  截图；app 测试覆盖逐条/摘要文本与太阳黄经 NaN 错误；真实 LAP 读取
  12 条；见
  [ADR-0372](docs/adr/0372-app-declination-position-view-lap-state.md)；
- 已实现应用赤纬平行/反平行视图及 LAP 语义状态：新增
  `WesternDeclinationAspectViewModel` 与
  `make_western_declination_aspect_view_model(chart, options)`
  （`app/src/western_view_model.hpp/.cpp`），以默认
  `DeclinationAspectOptions{}`（容许度 1.2°）调用
  `declination_aspects(chart, options)`，经 `chart_point_name`、
  `declination_aspect_kind_name` 生成第一/第二锚点、`平行`/`反平行`、
  两侧赤纬与偏差文本；`WesternViewModel` 追加可选
  `declination_aspects`，主程序在本命视图初始与每次重建后填充；LAP
  新增只读 `state.declination_aspects` 与
  `state.declination_aspects_list`；不改变页面、盘种、布局、绘制或
  截图；app 测试覆盖逐条/摘要文本与负 `orb_deg` 错误；真实 LAP 读取
  7 条；见
  [ADR-0373](docs/adr/0373-app-declination-aspect-view-lap-state.md)；
- 已实现应用宫头映点与对映点视图及 LAP 语义状态：新增
  `WesternHouseCuspAntiscionViewModel` 与
  `make_western_house_cusp_antiscion_view_model(chart)`
  （`app/src/western_view_model.hpp/.cpp`），调用
  `house_cusp_antiscia(chart)`，经 `zodiac_sign_name` 生成十二宫头的源
  黄经、映点/对映点黄经、星座与落宫文本；`WesternViewModel` 追加可选
  `house_cusp_antiscia`，主程序在本命视图初始与每次重建后填充；LAP 新增
  只读 `state.house_cusp_antiscia` 与 `state.house_cusp_antiscia_list`；
  不改变页面、盘种、布局、绘制或截图；app 测试覆盖逐条/摘要文本与第一
  宫头黄经 NaN 错误；真实 LAP 读取 12 条；见
  [ADR-0374](docs/adr/0374-app-house-cusp-antiscion-view-lap-state.md)；
- 已实现应用宫头赤纬位置视图及 LAP 语义状态：新增
  `WesternHouseCuspDeclinationViewModel` 与
  `make_western_house_cusp_declination_view_model(chart)`
  （`app/src/western_view_model.hpp/.cpp`），调用
  `house_cusp_declinations(chart)`，生成十二宫头的源黄经与赤道赤纬文本；
  `WesternViewModel` 追加可选 `house_cusp_declinations`，主程序在本命
  视图初始与每次重建后填充；LAP 新增只读
  `state.house_cusp_declinations` 与
  `state.house_cusp_declinations_list`；不改变页面、盘种、布局、绘制或
  截图；app 测试覆盖逐条/摘要文本与第一宫头黄经 NaN 错误；真实 LAP
  读取 12 条；见
  [ADR-0375](docs/adr/0375-app-house-cusp-declination-view-lap-state.md)；
- 已实现应用宫头赤纬相位视图及 LAP 语义状态：新增
  `WesternHouseCuspDeclinationAspectViewModel` 与
  `make_western_house_cusp_declination_aspect_view_model(chart, options)`
  （`app/src/western_view_model.hpp/.cpp`），以默认
  `HouseCuspDeclinationAspectOptions{}`（容许度 1.2°）调用
  `house_cusp_declination_aspects(chart, options)`，经 `chart_point_name`、
  `declination_aspect_kind_name` 生成宫号、锚点、`平行`/`反平行`、两侧
  赤纬与偏差文本；`WesternViewModel` 追加可选
  `house_cusp_declination_aspects`，主程序在本命视图初始与每次重建后
  填充；LAP 新增只读 `state.house_cusp_declination_aspects` 与
  `state.house_cusp_declination_aspects_list`；不改变页面、盘种、布局、
  绘制或截图；app 测试覆盖逐条/摘要文本与负 `orb_deg` 错误；真实 LAP
  读取 24 条；见
  [ADR-0376](docs/adr/0376-app-house-cusp-declination-aspect-view-lap-state.md)；
- 已实现应用映点/对映点相位视图及 LAP 语义状态：新增
  `WesternAntiscionAspectViewModel` 与
  `make_western_antiscion_aspect_view_model(chart, options)`（默认
  `AntiscionAspectOptions{}`：五项主相位默认容许度），调用
  `antiscion_aspects(chart, options)`，经 `chart_point_name`、
  `antiscion_kind_name`、`aspect_name` 生成有序锚点对、`映点`/`对映点`、
  相位名、反射黄经、精确相位角、实际角距与偏差文本；`WesternViewModel`
  追加可选 `antiscion_aspects`，主程序在本命视图初始与每次重建后填充；
  LAP 新增只读 `state.antiscion_aspects` 与
  `state.antiscion_aspects_list`；不改变页面、盘种、布局、绘制或截图；
  app 测试覆盖逐条/摘要文本与负 `conjunction_deg` 错误；真实 LAP 读取
  144 条；见
  [ADR-0377](docs/adr/0377-app-antiscion-aspect-view-lap-state.md)；
- 已实现应用宫头映点/对映点相位视图及 LAP 语义状态：新增
  `WesternHouseCuspAntiscionAspectViewModel` 与
  `make_western_house_cusp_antiscion_aspect_view_model(chart, options)`
  （默认 `HouseCuspAntiscionAspectOptions{}`：五项主相位默认容许度），
  调用 `house_cusp_antiscion_aspects(chart, options)`，经
  `chart_point_name`、`antiscion_kind_name`、`aspect_name` 生成宫号、
  `与`、锚点、`映点`/`对映点`、相位名、反射黄经、精确相位角、实际
  角距与偏差文本；`WesternViewModel` 追加可选
  `house_cusp_antiscion_aspects`，主程序在本命视图初始与每次重建后
  填充；LAP 新增只读 `state.house_cusp_antiscion_aspects` 与
  `state.house_cusp_antiscion_aspects_list`；不改变页面、盘种、布局、
  绘制或截图；app 测试覆盖逐条/摘要文本与负 `conjunction_deg` 错误；
  真实 LAP 读取 146 条；见
  [ADR-0378](docs/adr/0378-app-house-cusp-antiscion-aspect-view-lap-state.md)；
- 已实现应用古典特殊度数视图及 LAP 语义状态：新增
  `WesternSpecialDegreeViewModel` 与
  `make_western_special_degree_view_model(chart)`，调用
  `special_degree_positions(chart)`，按十曜、上升与中天顺序生成源黄经、
  星座名、星座内度数与 `陷度`/`慢病`/`增福` 标记文本（未命中任一类别时
  为 `无`）；`WesternViewModel` 追加可选 `special_degrees`，主程序在本命
  视图初始与每次重建后填充；LAP 新增只读 `state.special_degrees` 与
  `state.special_degrees_list`；不改变页面、盘种、布局、绘制或截图；
  app 测试覆盖逐条/摘要文本与上升点黄经 NaN 错误；真实 LAP 读取 12 条；
  见
  [ADR-0379](docs/adr/0379-app-special-degree-view-lap-state.md)；
- 已实现应用任意度数（以本命上升接入）与中天宫神星视图及 LAP 语义
  状态：新增 `WesternDegreeAlmutenViewModel` 与
  `make_western_degree_almuten_view_model(chart, options)`（默认
  `DignityOptions{}`：多罗修斯三分、埃及界、不把参与主星计入三分），
  以本命上升黄经调用 `almuten_of_degree` 并调用
  `midheaven_almuten`，经 `sign_degree_text`、`classical_ruler_name`
  生成上升、中天两点的星座/度数与并列宫神星文本；`WesternViewModel`
  追加可选 `degree_almutens`，主程序在本命视图初始与每次重建后填充；
  LAP 新增只读 `state.degree_almutens` 与
  `state.degree_almutens_list`；不改变页面、盘种、布局、绘制或截图；
  app 测试覆盖逐条/摘要文本与太阳黄经 NaN 错误；真实 LAP 读取 2 条；
  见
  [ADR-0380](docs/adr/0380-app-degree-almuten-view-lap-state.md)；
- 已实现应用星历层尊贵合计视图及 LAP 语义状态：新增
  `WesternEphemerisDignityTotalViewModel` 与
  `make_western_ephemeris_dignity_total_view_model(provider, chart,
  options)`（默认 `EphemerisDignityTotalOptions{}`：节点合相 1°、
  Regulus 6°、Spica 5°、Algol 5°），以显式 `NodeModel::TrueNode` 调用
  `dignity_totals_with_ephemeris`，生成七古典行星必然/互容/偶然/合计
  文本与最高分行星摘要；`WesternViewModel` 追加可选
  `ephemeris_dignity_totals`，主程序在本命视图初始与每次重建后填充；
  LAP 新增只读 `state.ephemeris_dignity_totals` 与
  `state.ephemeris_dignity_totals_list`；不改变页面、盘种、布局、绘制或
  截图；app 测试覆盖逐条/摘要文本与负节点容许度错误；真实 LAP 读取
  7 条；见
  [ADR-0381](docs/adr/0381-app-ephemeris-dignity-total-view-lap-state.md)；
- 已实现应用星历层偶然尊贵扩展视图及 LAP 语义状态：新增
  `WesternEphemerisAccidentalDignityViewModel` 与
  `make_western_ephemeris_accidental_dignity_view_model(provider,
  chart, options)`（默认 `EphemerisAccidentalDignityOptions{}`：节点
  合相 1°、Regulus 6°、Spica 5°、Algol 5°），以显式
  `NodeModel::TrueNode` 调用
  `accidental_dignities_with_ephemeris`，生成七古典行星宫位/总分/
  分项文本与节点、三颗固定恒星黄经；`WesternViewModel` 追加可选
  `ephemeris_accidental_dignities`，主程序在本命视图初始与每次重建
  后填充；LAP 新增只读 `state.ephemeris_accidental_dignities`、
  `state.ephemeris_accidental_dignities_list` 与
  `state.ephemeris_accidental_points`；不改变页面、盘种、布局、绘制
  或截图；app 测试覆盖逐条/摘要/点文本与负节点容许度错误；真实 LAP
  读取 7 条与 5 点；见
  [ADR-0382](docs/adr/0382-app-ephemeris-accidental-dignity-view-lap-state.md)；
- 已实现应用中世纪小限整盘旋转点视图及 LAP 语义状态：新增
  `WesternMedievalProfectionPointsViewModel` 与
  `make_western_medieval_profection_points_view_model(chart,
  target_jd_tdb, options)`（默认 `MedievalProfectionOptions{}`），调用
  `medieval_profection_at` 与 `medieval_profection_points`，生成十曜、
  上升与中天的旋转点文本；`ShellViews` 追加
  `medieval_profection_points`，主程序与中世纪连续度数小限视图同处按
  共享目标时刻构建（初始用星盘时刻，重建用共享目标时刻，留空取星盘
  时刻）；LAP 新增只读 `state.medieval_profection_points` 与
  `state.medieval_profection_points_list`；不改变页面、盘种、布局、
  绘制或截图；app 测试覆盖逐条/摘要文本、时刻字段与早于本命目标
  错误；真实 LAP 读取 12 条；见
  [ADR-0383](docs/adr/0383-app-medieval-profection-points-view-lap-state.md)；
- 已实现应用中世纪小限上升/中天精确相位搜索视图及 LAP 语义状态：新增
  `WesternMedievalProfectionAngleAspectViewModel` 与
  `make_western_medieval_profection_angle_aspect_view_model(chart,
  options)`（默认 `MedievalProfectionAspectOptions{}`：365.2422 天/年、
  上限 100 岁、本命上升起、顺行），调用
  `medieval_profection_angle_aspects(chart, options)`，经
  `chart_point_name`、`aspect_name` 生成年龄、目标点、相位名与推进黄经
  文本；`WesternViewModel` 追加可选
  `medieval_profection_angle_aspects`，主程序在本命视图初始与每次重建
  后填充；LAP 新增只读 `state.medieval_profection_angle_aspects` 与
  `state.medieval_profection_angle_aspects_list`；不改变页面、盘种、
  布局、绘制或截图；app 测试覆盖逐条/摘要文本与 `max_age_years=0`
  错误；真实 LAP 读取 135 条；见
  [ADR-0384](docs/adr/0384-app-medieval-profection-angle-aspect-view-lap-state.md)；
- 已实现应用中世纪小限行星目标精确相位搜索视图及 LAP 语义状态：新增
  `WesternMedievalProfectionAspectViewModel` 与
  `make_western_medieval_profection_aspect_view_model(chart, options)`
  （默认 `MedievalProfectionAspectOptions{}`：365.2422 天/年、上限
  100 岁、本命上升起、顺行），调用
  `medieval_profection_aspects(chart, options)`，经星体中文名与
  `aspect_name` 生成年龄、星体、相位名与推进黄经文本；`WesternViewModel`
  追加可选 `medieval_profection_aspects`，主程序在本命视图初始与每次
  重建后填充；LAP 新增只读 `state.medieval_profection_aspects` 与
  `state.medieval_profection_aspects_list`；不改变页面、盘种、布局、
  绘制或截图；app 测试覆盖逐条/摘要文本与 `max_age_years=0` 错误；
  真实 LAP 读取 467 条；见
  [ADR-0385](docs/adr/0385-app-medieval-profection-aspect-view-lap-state.md)；
- 已实现应用中世纪小限福点/精神点精确相位搜索视图及 LAP 语义状态：
  新增 `WesternMedievalProfectionLotAspectViewModel` 与
  `make_western_medieval_profection_lot_aspect_view_model(chart,
  options)`（默认 `MedievalProfectionAspectOptions{}`：365.2422 天/年、
  上限 100 岁、本命上升起、顺行），调用
  `medieval_profection_lot_aspects(chart, options)`，经 `lot_name`、
  `aspect_name` 生成年龄、目标点、相位名与推进黄经文本；
  `WesternViewModel` 追加可选 `medieval_profection_lot_aspects`，主程序
  在本命视图初始与每次重建后填充；LAP 新增只读
  `state.medieval_profection_lot_aspects` 与
  `state.medieval_profection_lot_aspects_list`；不改变页面、盘种、
  布局、绘制或截图；app 测试覆盖逐条/摘要文本与 `max_age_years=0`
  错误；真实 LAP 读取 134 条；见
  [ADR-0386](docs/adr/0386-app-medieval-profection-lot-aspect-view-lap-state.md)；
- 已实现应用中世纪小限七赫尔墨斯点精确相位搜索视图及 LAP 语义状态：
  新增 `WesternMedievalProfectionHermeticLotAspectViewModel` 与
  `make_western_medieval_profection_hermetic_lot_aspect_view_model(chart,
  options)`（默认 `MedievalProfectionAspectOptions{}`：365.2422 天/年、
  上限 100 岁、本命上升起、顺行），调用
  `medieval_profection_hermetic_lot_aspects(chart, options)`，经
  `lot_name`、`aspect_name` 生成年龄、目标点、相位名与推进黄经文本；
  `WesternViewModel` 追加可选
  `medieval_profection_hermetic_lot_aspects`，主程序在本命视图初始与
  每次重建后填充；LAP 新增只读
  `state.medieval_profection_hermetic_lot_aspects` 与
  `state.medieval_profection_hermetic_lot_aspects_list`；不改变页面、
  盘种、布局、绘制或截图；app 测试覆盖逐条/摘要文本与
  `max_age_years=0` 错误；真实 LAP 读取 467 条；见
  [ADR-0387](docs/adr/0387-app-medieval-profection-hermetic-lot-aspect-view-lap-state.md)；
- 已实现应用龙首盘视图及 LAP 语义状态：新增
  `WesternDraconicChartViewModel` 与
  `make_western_draconic_chart_view_model(provider, chart)`，以显式
  `NodeModel::TrueNode` 调用 `build_draconic_chart`，读取节点黄经与
  平移后的十曜、上升/中天黄经，经 `chart_point_name` 生成本命/龙首黄经
  文本；`WesternViewModel` 追加可选 `draconic_chart`，主程序在本命
  视图初始与每次重建后填充；LAP 新增只读 `state.draconic_chart` 与
  `state.draconic_chart_list`；不改变页面、盘种、布局、绘制或截图；
  app 测试覆盖逐条/摘要文本与上升黄经 NaN 错误；真实 LAP 读取 12 条；
  见
  [ADR-0388](docs/adr/0388-app-draconic-chart-view-lap-state.md)；
- 已实现应用泛音盘视图及 LAP 语义状态：新增
  `WesternHarmonicChartViewModel` 与
  `make_western_harmonic_chart_view_model(chart, harmonic = 5,
  options = {})`，以默认 `HarmonicChartOptions` 调用
  `build_harmonic_chart(chart, harmonic, options)`，经
  `chart_point_name`、`aspect_name` 生成 12 条锚点与相位文本；
  `WesternViewModel` 追加可选 `harmonic_chart`，主程序在本命视图初始与
  每次重建后以谐波数 5 填充；LAP 新增只读 `state.harmonic_chart`、
  `state.harmonic_chart_list` 与 `state.harmonic_chart_aspects`；不改变
  页面、盘种、布局、绘制或截图；app 测试覆盖逐条/摘要文本、谐波数 0
  与上升黄经 NaN 错误；真实 LAP 读取 12 条锚点与 22 条相位；见
  [ADR-0389](docs/adr/0389-app-harmonic-chart-view-lap-state.md)；
- 已实现应用中点表视图及 LAP 语义状态：新增
  `WesternMidpointViewModel` 与
  `make_western_midpoint_view_model(chart)`，调用
  `chart_midpoints(chart)`，按 `midpoint_anchor_name`、
  `sign_degree_text` 生成 66 对中点轴文本；`WesternViewModel` 追加可选
  `midpoints`，主程序在本命视图初始与每次重建后填充；LAP 新增只读
  `state.midpoints` 与 `state.midpoints_list`；不改变页面、盘种、布局、
  绘制或截图；app 测试覆盖逐条/摘要文本、66 条计数与宫头 NaN 错误；
  真实 LAP 读取 66 条；见
  [ADR-0390](docs/adr/0390-app-midpoint-table-view-lap-state.md)；
- 已实现应用中点相位视图及 LAP 语义状态：新增
  `WesternMidpointAspectViewModel` 与
  `make_western_midpoint_aspect_view_model(chart, options = {})`，以默认
  `MidpointAspectOptions`（1.5°、direct-only）调用
  `midpoint_aspects(chart, options)`，经 `midpoint_anchor_name`、
  `aspect_name` 生成组成锚点、相位名、触发锚点、极点、中点黄经、分离角
  与容许度文本；`WesternViewModel` 追加可选 `midpoint_aspects`，主程序在
  本命视图初始与每次重建后填充；LAP 新增只读 `state.midpoint_aspects` 与
  `state.midpoint_aspects_list`；不改变页面、盘种、布局、绘制或截图；
  app 测试覆盖逐条/摘要文本、对点选项、负容许度与上升黄经 NaN 错误；
  真实 LAP 读取 69 条；见
  [ADR-0391](docs/adr/0391-app-midpoint-aspect-view-lap-state.md)；
- 已实现应用扩展中点表视图及 LAP 语义状态：新增
  `WesternExtendedMidpointViewModel` 与
  `make_western_extended_midpoint_view_model(chart)`，调用
  `chart_midpoints_extended(chart)`，按 `extended_midpoint_anchor_name`、
  `sign_degree_text` 生成 171 对中点轴文本；`WesternViewModel` 追加可选
  `extended_midpoints`，主程序在本命视图初始与每次重建后填充；LAP 新增
  只读 `state.extended_midpoints` 与 `state.extended_midpoints_list`；
  不改变页面、盘种、布局、绘制或截图；app 测试覆盖逐条/摘要文本、171 条
  计数与宫头 NaN 错误；真实 LAP 读取 171 条；见
  [ADR-0392](docs/adr/0392-app-extended-midpoint-table-view-lap-state.md)；
- 已实现应用扩展中点相位视图及 LAP 语义状态：新增
  `WesternExtendedMidpointAspectViewModel` 与
  `make_western_extended_midpoint_aspect_view_model(chart, options = {})`，
  以默认 `MidpointAspectOptions`（1.5°、direct-only）调用
  `midpoint_aspects_extended(chart, options)`，经
  `extended_midpoint_anchor_name`、`aspect_name` 生成组成锚点、相位名、
  触发锚点、极点标记、中点黄经、分离角与容许度文本；`WesternViewModel`
  追加可选 `extended_midpoint_aspects`，主程序在本命视图初始与每次重建后
  填充；LAP 新增只读 `state.extended_midpoint_aspects` 与
  `state.extended_midpoint_aspects_list`；不改变页面、盘种、布局、绘制或
  截图；app 测试覆盖逐条/摘要文本、对点选项、负容许度与上升黄经 NaN
  错误；真实 LAP 读取 222 条；见
  [ADR-0393](docs/adr/0393-app-extended-midpoint-aspect-view-lap-state.md)；
- 已实现应用中点与中点相位视图及 LAP 语义状态：新增
  `WesternMidpointToMidpointAspectViewModel` 与
  `make_western_midpoint_to_midpoint_aspect_view_model(chart,
  options = {})`，以默认 `MidpointToMidpointAspectOptions`（1.5°、
  不排除共锚、direct-only）调用
  `midpoint_to_midpoint_aspects(chart, options)`，经
  `midpoint_anchor_name`、`aspect_name` 生成两个中点组成锚点、相位名、
  极点标记、两中点黄经、间隔角与容许度文本；`WesternViewModel` 追加可选
  `midpoint_to_midpoint_aspects`，主程序在本命视图初始与每次重建后填充；
  LAP 新增只读 `state.midpoint_to_midpoint_aspects` 与
  `state.midpoint_to_midpoint_aspects_list`；不改变页面、盘种、布局、
  绘制或截图；app 测试覆盖逐条/摘要文本、共锚排除与对点选项、负容许度
  与上升黄经 NaN 错误；真实 LAP 读取 219 条；见
  [ADR-0394](docs/adr/0394-app-midpoint-to-midpoint-aspect-view-lap-state.md)；
- 已实现应用扩展中点与中点相位视图及 LAP 语义状态：新增
  `WesternExtendedMidpointToMidpointAspectViewModel` 与
  `make_western_extended_midpoint_to_midpoint_aspect_view_model(
  chart, options = {})`，以默认 `MidpointToMidpointAspectOptions`（1.5°、
  不排除共锚、direct-only）调用
  `midpoint_to_midpoint_aspects_extended(chart, options)`，经
  `extended_midpoint_anchor_name`、`aspect_name` 生成两个扩展中点组成
  锚点、相位名、极点标记、两中点黄经、间隔角与容许度文本；
  `WesternViewModel` 追加可选 `extended_midpoint_to_midpoint_aspects`，
  主程序在本命视图初始与每次重建后填充；LAP 新增只读
  `state.extended_midpoint_to_midpoint_aspects` 与
  `state.extended_midpoint_to_midpoint_aspects_list`；不改变页面、盘种、
  布局、绘制或截图；app 测试覆盖逐条/摘要文本、共锚排除与对点选项、
  负容许度与上升黄经 NaN 错误；真实 LAP 读取 1053 条；见
  [ADR-0395](docs/adr/0395-app-extended-midpoint-to-midpoint-aspect-view-lap-state.md)；
- 已实现应用 90°盘与中点树视图及 LAP 语义状态：新增
  `WesternDial90ViewModel` 与
  `make_western_dial90_view_model(chart, options = {})`，以默认
  `Dial90Options`（1.0°）调用 `dial90(chart, options)`，经
  `chart_point_name`、`aspect_name` 生成 12 锚点盘位、硬相位接触与中点树
  图像文本；`WesternViewModel` 追加可选 `dial90`，主程序在本命视图初始与
  每次重建后填充；LAP 新增只读 `state.dial90`、`state.dial90_list`、
  `state.dial90_contacts` 与 `state.dial90_midpoint_tree`；不改变页面、
  盘种、布局、绘制或截图；app 测试覆盖逐条/摘要文本、宽容许度、负容许度
  与上升黄经 NaN 错误；真实 LAP 读取 12 锚点、3 接触、25 图像；见
  [ADR-0396](docs/adr/0396-app-dial90-midpoint-tree-view-lap-state.md)；
- 已实现应用 45°/22.5°折叠盘视图及 LAP 语义状态：新增
  `WesternFoldedDialViewModel` 与
  `make_western_folded_dial_view_model(chart, dial =
  MidpointDialKind::FortyFive, options = {})`，以默认
  `MidpointDialOptions`（1.0°）调用 `midpoint_dial(chart, dial, options)`，
  经 `chart_point_name` 生成 12 锚点盘位、数值精确角接触与中点树图像
  文本；`WesternViewModel` 追加可选 `folded_dial`，主程序在本命视图初始
  与每次重建后以 45°盘填充；LAP 新增只读 `state.folded_dial`、
  `state.folded_dial_list`、`state.folded_dial_contacts` 与
  `state.folded_dial_midpoint_tree`；不改变页面、盘种、布局、绘制或截图；
  app 测试覆盖逐条/摘要文本、22.5°盘、非法盘种、负容许度与上升黄经 NaN
  错误；真实 LAP 读取 12 锚点、3 接触、37 图像；见
  [ADR-0397](docs/adr/0397-app-folded-dial-view-lap-state.md)；
- 已实现应用扩展 90°盘与中点树视图及 LAP 语义状态：新增
  `WesternExtendedDial90ViewModel` 与
  `make_western_extended_dial90_view_model(chart, options = {})`，以默认
  `Dial90Options`（1.0°）调用 `dial90_extended(chart, options)`，经
  `extended_midpoint_anchor_name`、`aspect_name` 生成 19 锚点盘位、硬相位
  接触与中点树图像文本；`WesternViewModel` 追加可选 `extended_dial90`，
  主程序在本命视图初始与每次重建后填充；LAP 新增只读
  `state.extended_dial90`、`state.extended_dial90_list`、
  `state.extended_dial90_contacts` 与
  `state.extended_dial90_midpoint_tree`；不改变页面、盘种、布局、绘制或
  截图；app 测试覆盖逐条/摘要文本、宽容许度、负容许度与上升黄经 NaN
  错误；真实 LAP 读取 19 锚点、5 接触、73 图像；见
  [ADR-0398](docs/adr/0398-app-extended-dial90-midpoint-tree-view-lap-state.md)；
- 已实现应用扩展 45°/22.5°折叠盘视图及 LAP 语义状态：新增
  `WesternExtendedFoldedDialViewModel` 与
  `make_western_extended_folded_dial_view_model(chart, dial =
  MidpointDialKind::FortyFive, options = {})`，以默认
  `MidpointDialOptions`（1.0°）调用
  `midpoint_dial_extended(chart, dial, options)`，经
  `extended_midpoint_anchor_name` 生成 19 锚点盘位、数值精确角接触与
  中点树图像文本；`WesternViewModel` 追加可选 `extended_folded_dial`，
  主程序在本命视图初始与每次重建后以 45°盘填充；LAP 新增只读
  `state.extended_folded_dial`、`state.extended_folded_dial_list`、
  `state.extended_folded_dial_contacts` 与
  `state.extended_folded_dial_midpoint_tree`；不改变页面、盘种、布局、
  绘制或截图；app 测试覆盖逐条/摘要文本、22.5°盘、非法盘种、负容许度
  与上升黄经 NaN 错误；真实 LAP 读取 19 锚点、7 接触、135 图像；见
  [ADR-0399](docs/adr/0399-app-extended-folded-dial-view-lap-state.md)；
- 已实现应用戴维森时空盘视图及 LAP 语义状态：`WesternViewModel` 新增
  `davison_rows`，新增
  `make_western_davison_view_model(provider, base_request,
  partner_request, options = {})`，取双方请求显式 UT1 与地点调用
  `build_davison_chart`，再以戴维森盘自身请求复用本命盘视图字段；
  `ShellViews` 追加 `western_davison`，主程序在初始、输入重建、第二盘
  面板提交与清除 JD 覆盖等路径重建；LAP 新增只读 `state.davison`；
  不改变页面、盘种、布局、绘制或截图；app 测试核对标题/五行/请求与太阳
  黄经、第二盘 UT1 NaN 错误；真实 LAP 初始两盘相同、第二盘面板改为
  2025-12-01 12:00:00 与北纬 10°/东经 20° 后 `state.davison` 更新；
  见
  [ADR-0400](docs/adr/0400-app-davison-chart-view-lap-state.md)；
- 已实现应用马盘视图及 LAP 语义状态：新增 `WesternMarksViewModel`
  （`first`/`second`/`rows`/`footer`）与
  `make_western_marks_view_model(provider, base_request, partner_request,
  options = {})`，分别建两张本命盘，以双方显式 UT1 与地点调用
  `build_davison_chart` 得戴维森关系盘，再对两方各调用
  `build_marks_chart(provider, 本命盘, 关系盘, options)`；`first`/`second`
  标题为 `第一方马盘`/`第二方马盘`，副标题为 `马盘 · <宫制>`；`rows`
  六行（两方马盘 UT1 与马盘地点、关系盘 UT1、地点一/地点二、说明）；
  `ShellViews` 追加 `western_marks`，主程序在初始、输入重建、第二盘面板
  提交与清除 JD 覆盖等路径重建；LAP 新增只读 `state.marks`；不改变页面、
  盘种、布局、绘制或截图；app 测试核对标题/六行/请求与太阳黄经、两次
  中点公式、第二盘 UT1 NaN 错误；真实 LAP 初始两张马盘 UT1 2025-11-21
  00:00:00、地点 0°/0°，第二盘面板改为 2025-12-01 12:00:00 与北纬
  10°/东经 20° 后第一方马盘 UT1 2025-11-23 15:00:00（北纬 2.5000°/
  东经 5.0000°）、第二方马盘 UT1 2025-11-28 21:00:00（北纬 7.5000°/
  东经 15.0000°）、关系盘 UT1 2025-11-26 06:00:00；见
  [ADR-0401](docs/adr/0401-app-marks-chart-view-lap-state.md)；
- 已实现应用重置盘视图及 LAP 语义状态：`WesternViewModel` 新增
  `relocation_rows`，新增
  `make_western_relocation_view_model(provider, natal, new_location)`，以
  已建本命盘与迁移地点调用 `build_relocation_chart`（保持本命请求的
  TDB/UT1/TT 与 `ChartOptions`，仅换地点重算上升/中天、宫头与落宫），再
  以重置盘自身请求复用 `make_western_view_model`；`title` 为 `重置盘`、
  `subtitle` 为 `重置盘 · <宫制>`，五行信息为本命地点、重置地点、上升与
  中天的本命/重置对照与说明；新增启动参数 `--relocation-latitude`/
  `--relocation-longitude`（未给出时沿用第一盘地点）；`ShellViews` 追加
  `western_relocation`，主程序在初始与输入重建路径重建；LAP 新增只读
  `state.relocation`；不改变页面、盘种、布局、绘制或截图；app 测试核对
  标题/五行/请求/升中与本命未改、同地点退化、非法纬度错误；真实 LAP 带
  `--relocation-latitude 10 --relocation-longitude 20` 读到 `重置地点
  北纬 10.0000° · 东经 20.0000°`、`上升 本命 狮子 28°04′ · 重置 处女
  20°08′`、`中天 本命 双子 2°19′ · 重置 双子 21°02′`，默认启动重置地点
  0°/0° 且上升/中天与本命相同；见
  [ADR-0402](docs/adr/0402-app-relocation-chart-view-lap-state.md)；
- 已实现应用星体容许度与入相/出相视图及 LAP 语义状态：新增
  `WesternPhasedAspectViewModel`（`summary`/`aspects`/`aspects_text`）与
  `make_western_phased_aspect_view_model(chart, options = {})`，以默认
  `PhasedAspectOptions`（Lilly 七政容许度 `{15,12,7,7,8,9,9,0,0,0}`、
  `Moiety`；三王默认 0 不参与）调用 `phased_aspects(chart, options)`，
  逐条生成 `第一星体中文名 相位中文名 第二星体中文名 入相/出相/无 分离
  …° 偏差 …° 容许 …°`，`summary` 如 `十曜 · 星体容许度 · 11 条入相出相
  相位`；`WesternViewModel` 追加可选 `phased_aspects`，主程序在本命视图
  初始与每次重建后填充；LAP 新增只读 `state.phased_aspects` 与
  `state.phased_aspects_list`；不改变页面、盘种、布局、绘制或截图；app
  测试核对逐条文本/摘要、默认不含三王、`Sum` 选项与非有限黄经错误；
  真实 LAP 初始 11 条（首条 `太阳 合相 月亮 出相 分离 7.779° 偏差
  7.779° 容许 13.500°`），星盘时刻改为 2025-12-01 12:00:00 后首条
  `太阳 拱相 月亮 出相 分离 131.137° 偏差 11.137° 容许 13.500°`；见
  [ADR-0403](docs/adr/0403-app-phased-aspects-view-lap-state.md)；
- 已实现应用固定恒星赤纬/黄纬平行反平行视图及 LAP 语义状态：新增
  `WesternFixedStarDeclinationAspectViewModel`、
  `WesternFixedStarLatitudeAspectViewModel`、
  `WesternFixedStarPairDeclinationAspectViewModel`、
  `WesternFixedStarPairLatitudeAspectViewModel` 与
  `make_western_fixed_star_declination_aspect_view_model(provider, chart,
  options = {})`、`make_western_fixed_star_latitude_aspect_view_model`、
  `make_western_fixed_star_pair_declination_aspect_view_model(provider,
  jd_tdb, options = {})`、`make_western_fixed_star_pair_latitude_aspect_view_model`，
  默认 `orb_deg=1.2°`，分别调用 `fixed_star_declination_aspects`、
  `fixed_star_latitude_aspects`、`fixed_star_pair_declination_aspects`、
  `fixed_star_pair_latitude_aspects`；`summary` 如 `60 颗固定恒星 · 12
  锚点 · 容许 1.200° · 30 条赤纬平行反平行` 与 `60 颗固定恒星 · 容许
  1.200° · 74 对赤纬平行反平行`，`aspects` 如 `Acubens 平行 上升 恒星
  赤纬 11.757° 锚点赤纬 12.141° 偏差 0.383°`、`Achernar 反平行 Megrez
  赤纬 -57.107°/56.885° 偏差 0.222°`；`WesternViewModel` 追加四个可选
  字段，主程序在本命视图初始与每次重建后填充；LAP 新增 8 个只读状态
  （四组摘要与列表）；不改变页面、盘种、布局、绘制或截图；app 测试以
  `orb_deg=30.0` 核对逐条文本/摘要与负 orb 错误；真实 LAP 初始赤纬
  30 条、黄纬 24 条、恒星之间赤纬 74 对、恒星之间黄纬 59 对，星盘时刻
  改为 2025-12-01 12:00:00 后黄纬变 26 条且列表更新；见
  [ADR-0404](docs/adr/0404-app-fixed-star-declination-latitude-views-lap-state.md)；
- 已实现应用真太阳时/平太阳时/均时差视图及 LAP 语义状态：新增
  `WesternSolarTimeViewModel`（`apparent_hour_angle_deg`、
  `apparent_hours`、`mean_hours`、`equation_hours`、
  `equation_degrees`、`equation_minutes`、`summary`、`rows`、
  `rows_text`）与 `make_western_solar_time_view_model(chart)`，依次调用
  `apparent_solar_time(chart)`、`mean_solar_time(chart)` 与
  `equation_of_time(chart)`（真 − 平，(−12,12]）；`summary` 如 `真太阳时
  0.237 时 · 平太阳时 0.000 时 · 均时差 0.237 时`，三行 `rows` 为
  `真太阳时`（`时角 183.552° · 0.237 时`）、`平太阳时`（`0.000 时`）、
  `均时差`（`0.237 时 · 3.552° · 14.207 分`）；`WesternViewModel` 追加
  可选 `solar_time`，主程序在本命视图初始与每次重建后填充；LAP 新增
  只读 `state.solar_time` 与 `state.solar_time_list`；不改变页面、盘种、
  布局、绘制或截图；app 测试核对六个数值字段/摘要/三行与 `rows_text`、
  非有限 GAST 错误；真实 LAP 初始 `真太阳时 0.237 时 · 平太阳时 0.000
  时 · 均时差 0.237 时`，星盘时刻改为 2025-12-01 12:00:00 后 `真太阳时
  12.181 时 · 平太阳时 12.000 时 · 均时差 0.181 时`；见
  [ADR-0405](docs/adr/0405-app-solar-time-view-lap-state.md)；
- 已实现应用恒星黄道（ayanamsa）视图及 LAP 语义状态：新增
  `WesternSiderealChartViewModel`（`system`、`kind`、`ayanamsa_deg`、
  `ayanamsa_speed_deg_per_day`、`summary`、`entries`、`entries_text`）与
  `make_western_sidereal_chart_view_model(chart, system = FaganBradley,
  kind = True)`，调用 `western::sidereal_chart(chart, system, kind)`；
  `summary` 如 `恒星黄道 · Fagan/Bradley · 真 · 黄经偏移 25.103° · 12
  锚点`，`entries` 如 `太阳 本命 238.922° 恒星 213.819°`；`WesternViewModel`
  追加可选 `sidereal_chart`；新增启动参数 `--ayanamsa-system`
  （`fagan-bradley` 默认或 `lahiri`）与 `--ayanamsa-kind`（`true` 默认或
  `mean`），主程序在本命视图初始与每次重建后填充；LAP 新增只读
  `state.sidereal_chart` 与 `state.sidereal_chart_list`；主盘仍为热带盘；
  不改变页面、盘种、布局、绘制或截图；app 测试核对字段/摘要/12 条文本、
  `Lahiri` + `Mean`、非法体系与已标记恒星盘错误；真实 LAP 默认
  `Fagan/Bradley · 真 · 黄经偏移 25.103°`（首条 `太阳 本命 238.922°
  恒星 213.819°`），`--ayanamsa-system lahiri --ayanamsa-kind mean` 读到
  `Lahiri · 平 · 黄经偏移 24.219°`（首条 `太阳 本命 238.922° 恒星
  214.703°`）；见
  [ADR-0406](docs/adr/0406-app-sidereal-chart-view-lap-state.md)；
- 已实现应用三限 T II/minor 推运视图及 LAP 语义状态：新增
  `make_western_tertiary_ii_progression_view_model(provider, natal_request,
  target, allow_converse = false)`，以 `tertiary_ii_progression_moment`
  （默认 `month_days=29.530588`、`year_days=365.2422`，可覆盖；
  `allow_converse` 逆向）求推进 TDB，换算 UT1/TT 后复用推运字段生成
  “年数”行、内圈本命十曜与推运→本命跨盘相位（前缀“三”）；`title` 为
  `三限推运`、`subtitle` 为 `三限推运 T II/minor · <宫制>`；
  `ShellViews` 追加 `western_tertiary_ii`，主程序在初始与每次输入重建后
  以共享目标时刻填充；LAP 新增只读 `state.tertiary_ii_progression` 与
  `state.tertiary_ii_progression_aspects`；不改变页面、盘种、布局、绘制
  或截图；app 测试覆盖空目标（`年数 0.000 年`）、30 年目标（`年数
  30.000 年`）、跨盘相位、默认拒绝早于本命与逆向（`-30.000 年（逆向）`）；
  真实 LAP 初始 `年数 0.000 年`，目标时刻改为 2027-06-01T12:00:00 后为
  `推运 UT1 2026-01-05 01:46:59 · 年数 1.526 年`；见
  [ADR-0407](docs/adr/0407-app-tertiary-ii-progression-view-lap-state.md)；
- 已实现应用独立天象单盘（mundane chart）视图及 LAP 语义状态：新增
  `make_western_mundane_chart_view_model(provider, base_request, target)`，
  以目标时刻（为空取星盘时刻）与本命地点/选项调用
  `make_western_view_model` 构建该时刻/地点的独立单盘，`title` 为
  `天象单盘`、`subtitle` 为 `天象单盘 · <宫制>`；新增
  `build_mundane_chart_view` lambda 与 `ShellViews::western_mundane_chart`，
  主程序在初始与每次输入重建后以共享目标时刻填充；LAP 新增只读
  `state.mundane_chart`、`state.mundane_chart_bodies` 与
  `state.mundane_chart_aspects`；不改变页面、盘种、布局、绘制或截图；
  app 测试核对空目标与本命单盘一致、40 天后显式目标与直接单盘对照、
  非有限目标错误；真实 LAP 初始 `天象单盘 · Placidus · UT1 2025-11-21
  00:00:00 · 北纬 0.0000° · 东经 0.0000°`（十曜首条 `太阳 天蝎 28°55′
  3宫`、相位首条 `日月 合相 7.8°/7.8°`），目标时刻改为 2027-06-01
  12:00:00 后 `UT1 2027-06-01 12:00:00`（十曜首条 `太阳 双子 10°47′
  9宫`、相位首条 `日火 刑相 86.6°/3.4°`）；见
  [ADR-0408](docs/adr/0408-app-mundane-chart-view-lap-state.md)；
- 已实现西洋月相照明领域：新增 `MoonIllumination`（`elongation_deg`、
  `phase_angle_deg`、`illuminated_fraction`、`moon_distance_km`、
  `sun_distance_km`、`waxing`）与 `moon_illumination(provider, jd_tdb)`；
  由日月地心视黄经、黄纬与距离按 Meeus《Astronomical Algorithms》第 48
  章的 `i = atan2(R sin ψ, Δ − R cos ψ)`、`k = (1 + cos i) / 2` 求
  月球相位角（0° 满月、180° 新月）、月面照亮比例与日月地心距离；
  视黄经差归一到 `[0, 360)` 判 `waxing`；位于 `qizheng_core`，不修改
  `Chart`、相位表、盘种、界面或 LAP；桩测试覆盖新月/满月/上下弦、
  黄经差归一、黄纬与距离比的影响及错误路径，真实 DE440s 在月相时刻处
  核对照亮范围、距离一致与盈亏翻转；见
  [ADR-0409](docs/adr/0409-western-moon-illumination.md)；
- 已实现应用月相照明视图及 LAP 语义状态：新增
  `WesternMoonIlluminationViewModel`（六字段 + `summary` + 固定 6 行
  `rows` + `rows_text`）与
  `make_western_moon_illumination_view_model(provider, jd_tdb)`，调用
  `western::moon_illumination`；摘要如 `照亮 0.006 · 相位角 170.764° ·
  盈月`，盈亏行值为 `盈月` 或 `亏月或朔望`；`WesternViewModel` 追加
  可选 `moon_illumination`，主程序在本命视图初始与每次重建后以星盘 TDB
  填充；LAP 新增只读 `state.moon_illumination` 与
  `state.moon_illumination_list`；不改变页面、盘种、布局、绘制或截图；
  app 测试以桩核对字段/摘要/6 行/拼接与非有限 TDB 错误；真实 LAP 初始
  `照亮 0.006 · 相位角 170.764° · 盈月`（列表含 `月地距离 406444.5 km`），
  星盘时刻改为 2025-11-28T06:58:48 后 `照亮 0.501 · 相位角 89.851° ·
  盈月`，`--utc 2025-12-04T23:14:05` 启动 `照亮 0.998 · 相位角 4.984° ·
  亏月或朔望`；见
  [ADR-0410](docs/adr/0410-app-moon-illumination-view-lap-state.md)；
- 已实现西洋月食几何领域：新增 `LunarEclipseKind`、`LunarEclipseState`、
  `LunarEclipseEvent`、`lunar_eclipse_name`、`lunar_eclipse_state` 与
  `find_lunar_eclipses`；由日月地心视位置按球体影锥几何求本影/半影
  角半径（地球赤道半径 6378.137 km、太阳 695700 km、月球 1737.4 km）、
  月心到地影轴角距与食分（可为负），按半影/偏/全/无分类；最大食搜索
  先取窗口内满月，在满月 ±1 天内 0.05 天粗扫 + 60 次黄金分割最小化
  角距；窗口须为正且 ≤400 天；位于 `qizheng_core`，不修改 `Chart`、
  盘种、界面或 LAP；桩测试核对分类/半径/食分/名称/错误与 1/2 事件搜索；
  真实 DE440s 2025 年两次月全食与 2026 年月全食/月偏食，类型与最大食
  时刻同 NASA 目录（本实现无 Danjon 放大，食分约小 0.018）；见
  [ADR-0411](docs/adr/0411-western-lunar-eclipse.md)；
- 已实现应用月食视图及 LAP 语义状态：新增 `WesternLunarEclipseViewModel`
  （当前状态 7 字段 + `summary` + 固定 7 行 `rows` + `rows_text` + `events`
  + `events_text`）与 `make_western_lunar_eclipse_view_model(provider,
  jd_tdb)`，调用领域 `lunar_eclipse_state` 与前后 180 天窗口的
  `find_lunar_eclipses`；`summary` 如 `当前 无月食 · 前后 180 天 2 次月食`，
  每条事件如 `月全食 2025-09-07 18:11:49 UT1 · 本影食分 1.344 · 半影食分
  2.326`；`WesternViewModel` 追加可选 `lunar_eclipse`，主程序在初始与每次
  重建后以星盘 TDB 填充；LAP 新增只读 `state.lunar_eclipse`、
  `state.lunar_eclipse_list` 与 `state.lunar_eclipse_events`；不改变页面、
  盘种、布局、绘制或截图；app 测试以桩核对当前状态/7 行/事件拼接/
  月全食/非有限 TDB 错误；真实 LAP 初始 `当前 无月食 · 前后 180 天 2 次
  月食`（事件 2025-09-07、2026-03-03），星盘时刻改为 2025-09-07T18:12:58
  后 `当前 月全食 · 前后 180 天 3 次月食`（事件 3 次）；见
  [ADR-0412](docs/adr/0412-app-lunar-eclipse-view-lap-state.md)；
- 已实现西洋月食接触时刻领域：新增 `LunarEclipseContacts`（`kind`、
  `maximum_jd_tdb`、`p1_jd_tdb`/`u1_jd_tdb`/`u2_jd_tdb`/`u3_jd_tdb`/
  `u4_jd_tdb`/`p4_jd_tdb` 可选）与
  `lunar_eclipse_contacts(provider, maximum_jd_tdb)`；按最大食时刻的月食
  类型决定存在接触（半影 P1/P4、偏食 P1/U1/U4/P4、全食六项），在 ±0.5 天
  内以 0.02 天步长向两侧扫描 + 60 次二分对当时刻半径的接触条件
  `d−(ρ_p+ρ_m)`、`d−(ρ_u+ρ_m)`、`d−(ρ_u−ρ_m)` 求根；返回 TDB；不重新
  求最大食；位于 `qizheng_core`，不修改 `Chart`、盘种、界面或 LAP；
  桩测试核对全食/偏食/半影接触顺序与阈值、无食/非有限/provider 失败/
  非月食错误；真实 DE440s 2025-09-07 月全食六接触（UT1 P1 15:29:31、
  U1 16:28:14、U2 17:32:05、U3 18:51:35、U4 19:55:26、P4 20:54:02；
  Pen/Par/Tot 324.506/207.194/79.495 分 vs NASA 326.7/209.4/82.1，差
  均 < 5 分）与 2026-08-28 月偏食（U2/U3 缺失；Pen/Par 335.375/195.516
  分 vs NASA 337.8/198.1）；见
  [ADR-0413](docs/adr/0413-western-lunar-eclipse-contacts.md)；
- 已实现应用月食接触视图及 LAP 语义状态：`WesternLunarEclipseViewModel`
  追加 `contact_events`/`contact_events_text`；
  `make_western_lunar_eclipse_view_model` 对窗口每个事件调用领域
  `lunar_eclipse_contacts`，每条接触文本为
  `<类型> <最大食 UT1> UT1 · P1 <UT1> UT1 · U1 … · P4 …`（仅存在接触、
  完整 UT1 日期时间），以 ` · ` 连接；已有 `events`/`events_text`/`rows`/
  `summary` 不变；LAP 新增只读 `state.lunar_eclipse_contacts`；不改变页面、
  盘种、布局、绘制或截图；app 测试以桩核对接触文本独立拼装、当前月全食
  接触数与非有限 TDB；真实 LAP 初始 `state.lunar_eclipse_contacts` 为
  2025-09-07、2026-03-03 两次月全食接触文本，时间面板改为
  2025-09-07T18:12:58 后为 2025-03-14/2025-09-07/2026-03-03 三次；见
  [ADR-0414](docs/adr/0414-app-lunar-eclipse-contacts-view-lap-state.md)；
- 已实现应用固定恒星黄经相位视图及 LAP 语义状态：新增
  `WesternFixedStarAspectViewModel` 与
  `make_western_fixed_star_aspect_view_model(provider, chart, options)`
  （`app/src/western_view_model.hpp/.cpp`），以默认
  `FixedStarAspectOptions`（默认 `AspectOrbs` 五项主相位容许度）调用
  `fixed_star_aspects`，生成英文恒星名、相位中文名、锚点中文名、实际
  角距与容许度三位小数；`WesternViewModel` 追加可选
  `fixed_star_aspects`，主程序在本命视图初始与每次重建后填充；LAP
  新增只读 `state.fixed_star_aspects` 与
  `state.fixed_star_aspects_list`；不改变页面、盘种、布局、绘制或
  截图；app 测试覆盖逐条/汇总与非法容许度错误；真实 LAP 读取 229 条
  黄经相位；见
  [ADR-0341](docs/adr/0341-app-fixed-star-aspect-view-lap-state.md)；
- 已实现应用固定恒星与十曜入相/出相视图及 LAP 语义状态：新增
  `WesternFixedStarPhasedAspectViewModel` 与
  `make_western_fixed_star_phased_aspect_view_model(provider, chart,
  options)`（`app/src/western_view_model.hpp/.cpp`），以默认
  `FixedStarPhasedAspectOptions`（默认 `AspectOrbs` 五项主相位容许度）
  调用 `fixed_star_phased_aspects`，生成恒星英文名、相位中文名、星体
  中文名、入相/出相/无、实际角距与容许度三位小数；`WesternViewModel`
  追加可选 `fixed_star_phased_aspects`，主程序在本命视图初始与每次
  重建后填充；LAP 新增只读 `state.fixed_star_phased_aspects` 与
  `state.fixed_star_phased_aspects_list`；不改变页面、盘种、布局、
  绘制或截图；app 测试覆盖逐条/汇总与非法容许度错误；真实 LAP 读取
  188 条入相出相相位；见
  [ADR-0342](docs/adr/0342-app-fixed-star-phased-aspect-view-lap-state.md)；
- 已实现应用固定恒星合相接触视图及 LAP 语义状态：新增
  `WesternFixedStarContactViewModel` 与
  `make_western_fixed_star_contact_view_model(provider, chart, options)`
  （`app/src/western_view_model.hpp/.cpp`），以默认
  `FixedStarContactOptions`（`orb_deg=1.0`）调用
  `fixed_star_contacts`，生成恒星英文名、合相、锚点中文名与角距三位
  小数；`WesternViewModel` 追加可选 `fixed_star_contacts`，主程序在本命
  视图初始与每次重建后填充；LAP 新增只读 `state.fixed_star_contacts` 与
  `state.fixed_star_contacts_list`；不改变页面、盘种、布局、绘制或
  截图；app 测试覆盖逐条/汇总与非法容许度错误；真实 LAP 读取 5 条合相
  接触；见
  [ADR-0343](docs/adr/0343-app-fixed-star-contact-view-lap-state.md)；
- 已实现应用固定恒星与上升/中天入相/出相视图及 LAP 语义状态：新增
  `WesternFixedStarAnglePhasedAspectViewModel` 与
  `make_western_fixed_star_angle_phased_aspect_view_model(provider,
  chart, options)`（`app/src/western_view_model.hpp/.cpp`），以默认
  `FixedStarAnglePhasedAspectOptions`（默认 `AspectOrbs` 五项主相位
  容许度）调用 `fixed_star_angle_phased_aspects`，对 60 颗 BSC5 子集
  恒星与上升/中天求最佳黄经相位与入相/出相判定；`WesternViewModel`
  追加可选 `fixed_star_angle_phased_aspects`，主程序在本命视图初始与
  每次重建后填充；LAP 新增只读
  `state.fixed_star_angle_phased_aspects` 与
  `state.fixed_star_angle_phased_aspects_list`；不改变页面、盘种、
  布局、绘制或截图；app 测试覆盖逐条/汇总与非法容许度错误；真实 LAP
  读取 41 条入相出相相位；见
  [ADR-0344](docs/adr/0344-app-fixed-star-angle-phased-aspect-view-lap-state.md)；
- 已实现应用固定恒星之间入相/出相视图及 LAP 语义状态：新增
  `WesternFixedStarPairPhasedAspectViewModel` 与
  `make_western_fixed_star_pair_phased_aspect_view_model(provider,
  jd_tdb, options)`（`app/src/western_view_model.hpp/.cpp`），以默认
  `FixedStarPairPhasedAspectOptions`（默认 `AspectOrbs` 五项主相位
  容许度）调用 `fixed_star_pair_phased_aspects`，对 60 颗 BSC5 子集
  恒星两两（`first < second`）求最佳黄经相位与入相/出相判定；
  `WesternViewModel` 追加可选 `fixed_star_pair_phased_aspects`，主程序
  在本命视图初始与每次重建后以本命 `chart.request.jd_tdb` 填充；LAP
  新增只读 `state.fixed_star_pair_phased_aspects` 与
  `state.fixed_star_pair_phased_aspects_list`；不改变页面、盘种、布局、
  绘制或截图；app 测试覆盖逐条/汇总与非法容许度错误；真实 LAP 读取
  534 对入相出相相位；见
  [ADR-0345](docs/adr/0345-app-fixed-star-pair-phased-aspect-view-lap-state.md)；
- 已实现应用固定恒星与十二宫宫头入相/出相视图及 LAP 语义状态：新增
  `WesternFixedStarCuspPhasedAspectViewModel` 与
  `make_western_fixed_star_cusp_phased_aspect_view_model(provider,
  chart, options)`（`app/src/western_view_model.hpp/.cpp`），以默认
  `FixedStarCuspPhasedAspectOptions`（默认 `AspectOrbs` 五项主相位
  容许度）调用 `fixed_star_cusp_phased_aspects`，对 60 颗 BSC5 子集
  恒星与十二宫宫头（1..12）求最佳黄经相位与入相/出相判定；
  `WesternViewModel` 追加可选 `fixed_star_cusp_phased_aspects`，主程序
  在本命视图初始与每次重建后填充；LAP 新增只读
  `state.fixed_star_cusp_phased_aspects` 与
  `state.fixed_star_cusp_phased_aspects_list`；不改变页面、盘种、
  布局、绘制或截图；app 测试覆盖逐条/汇总与非法容许度错误；真实 LAP
  读取 236 条入相出相相位；见
  [ADR-0346](docs/adr/0346-app-fixed-star-cusp-phased-aspect-view-lap-state.md)；
- 已实现应用地方空间线视图与 LAP 语义状态：新增
  `WesternLocalSpaceViewModel` 与
  `make_western_local_space_view_model(chart, options)`
  （`app/src/western_view_model.hpp/.cpp`），以默认 `LocalSpaceOptions`
  （整圈 360°、步长 1°）调用 `local_space_lines`，生成十曜出生地方位角/
  高度与采样数文本（`太阳 方位 170.298° 高度 -69.781° 采样 361`）与
  `lines_text`；`WesternViewModel` 追加可选 `local_space`，主程序在本命
  视图初始与每次重建后填充；LAP 新增只读 `state.local_space_lines`；
  不改变页面、盘种、布局、绘制或截图；app 测试覆盖 10 条逐条/汇总与
  出生纬度 90° 错误；真实 LAP 读取 10 条；见
  [ADR-0331](docs/adr/0331-app-local-space-view-lap-state.md)；
- 已实现应用 Parans 视图与 LAP 语义状态：新增
  `WesternParanViewModel` 与
  `make_western_paran_view_model(chart, options)`
  （`app/src/western_view_model.hpp/.cpp`），以默认 `ParanOptions`
  （纬度上限 89°）调用 `parans`，按领域顺序生成十曜地平角×子午角与
  地平角×地平角交点文本（`太阳 上升 × 月亮 中天 纬度 -12.345° 经度
  67.890°`）与 `parans_text`（默认最多 270 条）；`WesternViewModel`
  追加可选 `parans`，主程序在本命视图初始与每次重建后填充；LAP 新增
  只读 `state.parans`；不改变页面、盘种、布局、绘制或截图；app 测试
  覆盖逐条/汇总与非法纬度上限错误；真实 LAP 读取 270 条；见
  [ADR-0332](docs/adr/0332-app-parans-view-lap-state.md)；
- 已实现应用 Parans 纬度带与出生地筛选视图及 LAP 语义状态：新增
  `WesternParanLatitudeViewModel` 与
  `make_western_paran_latitude_view_model(chart, places, options)`
  （`app/src/western_view_model.hpp/.cpp`），以默认
  `ParanLatitudeProximityOptions`（纬度带上限 89°、地点容差 1°）调用
  `paran_latitude_bands` 与 `paran_latitude_proximities`，生成 270 条
  与经度无关的纬度带文本（`土星 天底 × 海王星 下降 纬度 -88.544°`）与
  出生地匹配文本（`地点 纬度 … 经度 … · 星体 角型 × 星体 角型 纬度 … ·
  距离 …° · 最近点 纬度 … 经度 …`）；`WesternViewModel` 追加可选
  `paran_latitude`，主程序在本命视图初始与每次重建后以本命地点填充；
  LAP 新增只读 `state.paran_latitude_bands` 与
  `state.paran_latitude_proximities`；不改变页面、盘种、布局、绘制或
  截图；app 测试覆盖 270 条纬度带、默认空匹配、`orb_deg=90°` 全 270 条
  匹配、空地点与非法纬度上限错误；真实 LAP 读取 270 条纬度带与空匹配；
  见 [ADR-0333](docs/adr/0333-app-paran-latitude-view-lap-state.md)；
- 已实现应用 ACG 地图投影视图与 LAP 语义状态：新增
  `WesternAcgMapViewModel` 与
  `make_western_acg_map_view_model(chart, places, projection, viewport)`
  （`app/src/western_view_model.hpp/.cpp`），调用 `astrocartography` 的
  40 条线并以默认等距圆柱与默认 `MapViewport{}`（经度 -180°..180°、纬度
  -80°..80°）调用 `project_map_path`/`project_map_point`，生成 `summary`
  （`等距圆柱 · 视口 经度 -180.000°–180.000° 纬度 -80.000°–80.000° · 40 条线 · 1 个地点`）、
  40 条线文本（`太阳 中天 179 点 起点 (0.9901, 1.0562) 终点 (0.9901,
  -0.0563)`，空线 `无采样点`）与地点投影文本（`地点 纬度 … 经度 … 投影 (x, y)`）；
  `WesternViewModel` 追加可选 `acg_map`，主程序在本命视图初始与每次
  重建后以本命地点填充；LAP 新增只读 `state.acg_map`、
  `state.acg_map_lines` 与 `state.acg_map_locations`；不改变页面、盘种、
  布局、绘制或截图；app 测试覆盖等距/墨卡托、空地点与非法视口错误；
  真实 LAP 读取摘要、40 条线与地点投影；见
  [ADR-0334](docs/adr/0334-app-acg-map-projection-view-lap-state.md)；
- 已实现应用 ACG 本地成角时间窗视图与 LAP 语义状态：新增
  `WesternAcgTimingViewModel` 与
  `make_western_acg_timing_view_model(provider, location, start_jd_tdb,
  end_jd_tdb, options)`（`app/src/western_view_model.hpp/.cpp`），以默认
  `AstrocartographyTimingOptions`（`orb_deg=1.0`、`scan_step_days=0.02`）
  调用 `astrocartography_time_windows`，生成 `summary` 与窗口文本，时间
  经 `ut1_jd_from_tdb`/`civil_from_ut1_jd` 转为 UT1 民用时；
  `WesternViewModel` 追加可选 `acg_timing`，主程序在本命视图初始与每次
  重建后以本命地点、本命时刻前后 0.5 天（1 天窗口）填充；LAP 新增只读
  `state.acg_timing` 与 `state.acg_timing_windows`；不改变页面、盘种、
  布局、绘制或截图；app 测试覆盖 1 天窗口逐条/汇总与空区间错误；真实
  LAP 读取 39 条时间窗；见
  [ADR-0335](docs/adr/0335-app-acg-timing-view-lap-state.md)；
- 已实现应用太阳出没与 24 行星时视图及 LAP 语义状态：新增
  `WesternPlanetaryHoursViewModel` 与
  `make_western_planetary_hours_view_model(provider, target_jd_tdb,
  location, options)`（`app/src/western_view_model.hpp/.cpp`），以默认
  `SolarTimesOptions`（日出/日落高度 -0.8333°）调用 `solar_day_times`，
  按日出时刻 UT1 民用日期确定星期（未接入时区/DST），再调用
  `planetary_hours`，生成摘要与 24 条行星时文本（时间经
  `ut1_jd_from_tdb`/`civil_from_ut1_jd` 转 UT1）；`WesternViewModel`
  追加可选 `planetary_hours`，主程序在本命视图初始与每次重建后以本命
  TDB/地点填充；LAP 新增只读 `state.planetary_hours` 与
  `state.planetary_hours_list`；不改变页面、盘种、布局、绘制或截图；
  app 测试覆盖摘要/24 条文本与极区错误；真实 LAP 读取 24 条行星时；见
  [ADR-0336](docs/adr/0336-app-planetary-hours-view-lap-state.md)；
- 已实现应用月相时刻视图与 LAP 语义状态：新增 `WesternLunarPhaseViewModel`
  与 `make_western_lunar_phase_view_model(provider, start_jd_tdb,
  end_jd_tdb)`（`app/src/western_view_model.hpp/.cpp`），调用
  `lunar_phase_times`，时间经 `ut1_jd_from_tdb`/`civil_from_ut1_jd` 转为
  UT1 民用时文本，生成 `summary` 与 `phases`/`phases_text`；
  `WesternViewModel` 追加可选 `lunar_phases`，主程序在本命视图初始与每次
  重建后以本命时刻前后各 15 天（30 天窗口）填充；LAP 新增只读
  `state.lunar_phases` 与 `state.lunar_phases_list`；不改变页面、盘种、
  布局、绘制或截图；app 测试覆盖 30 天窗口逐条/汇总与空区间错误；真实
  LAP 读取 4 条月相时刻；见
  [ADR-0337](docs/adr/0337-app-lunar-phase-view-lap-state.md)；
- 已实现应用星体升落与中天视图及 LAP 语义状态：新增
  `WesternRiseSetViewModel` 与 `make_western_rise_set_view_model(provider,
  start_jd_tdb, end_jd_tdb, location, options)`
  （`app/src/western_view_model.hpp/.cpp`），对 `kBodyOrder` 十曜逐个
  调用 `rise_set_events`（默认 `RiseSetOptions{}`，按星体采用公开阈值），
  事件名映射为升起/落下/上中天/下中天，时间经
  `ut1_jd_from_tdb`/`civil_from_ut1_jd` 转为 UT1 民用时文本；
  `WesternViewModel` 追加可选 `rise_set`，主程序在本命视图初始与每次
  重建后以本命时刻前后各 0.5 天（1 天窗口）与本命地点填充；LAP 新增
  只读 `state.rise_set` 与 `state.rise_set_list`；不改变页面、盘种、
  布局、绘制或截图；app 测试覆盖 1 天窗口逐条/汇总与空区间错误；真实
  LAP 读取 39 条升落中天事件；见
  [ADR-0338](docs/adr/0338-app-rise-set-view-lap-state.md)；
- 已实现西洋宫制 Sripati：`HouseSystem` 末尾追加 `Sripati`；
  `house_cusps` 复用内部 Porphyry 宫头辅助，再取相邻 Porphyry 宫头沿
  顺行黄道弧的中点作为 Sripati 宫头
  （`S_i = mid(P_{i-1}, P_i)`，`P_0 = P_12`）；上升 `P_1` 与中天
  `P_10` 分别落在第 1/10 宫内部，宫头 1/10 不等于上升/中天；四角点
  不满足有序黄道象限（`normalize(I−A) + normalize(D−I) ≠ 180°`，
  1e-9° 容差）时返回错误
  `Sripati house cusps require ordered ecliptic quadrants`；既有 Porphyry
  结果、其他 15 种宫制、`Chart` 与 `house_of_longitude` 不变；应用仅
  增加 "Sripati" 名称映射，选择器仍只提供 Placidus/整宫制，无界面/
  LAP 变化；桩盘六个参考地点与 0°/65°N/89°N 核对中点/宫宽/落宫，
  240°/70°N 报错；三套构建、CTest 与 LAP 通过；见
  [ADR-0265](docs/adr/0265-western-sripati-house-system.md)；
- 已实现西洋宫制 Krusinski（Krusinski-Pisa）：`HouseSystem` 末尾追加
  `Krusinski`；`house_cusps` 以过上升点与天顶的大圆（垂直圈）自上升点
  起每 30° 分点（朝北天顶为正、90° 为天顶），各分点沿时圈投到黄道：
  宫头 1 = 上升、12/11 = +30°/+60°、10 = 中天（天顶投影）、
  2/3 = −30°/−60°，其余对宫加 180°；以日期真赤道向量
  `a=(cos A, sin A cos ε, sin A sin ε)`、`z=(cos φ cos θ, cos φ sin θ,
  sin φ)`、`u=normalize(z−(z·a)a)`、`p(t)=cos t a+sin t u` 与
  `λ(t)=normalize(atan2(p_y, p_x cos ε))` 实现；先校验有序黄道象限
  （1e-9° 容差），否则返回 `Krusinski house cusps require ordered ecliptic
  quadrants`；上升/天顶方向重合或分点落在天球极也返回错误；既有 16 种
  宫制、`Chart`、`house_of_longitude` 与 `angles` 不变；应用仅增加
  "Krusinski" 名称映射，选择器仍只提供 Placidus/整宫制，无界面/LAP
  变化；桩盘六个参考地点与 0°/60°N/89°N 以独立向量公式核对宫头
  2/3/11/12、宫宽和 360°、1/4/7/10 宫头与对宫、上升/中天落第 1/10 宫，
  240°/70°N 顺序退化报错；三套构建、CTest 与 LAP 通过；见
  [ADR-0266](docs/adr/0266-western-krusinski-house-system.md)；
- 已实现西洋宫制 Savard-A：`HouseSystem` 末尾追加 `SavardA`；`house_cusps`
  以卯酉圈（东点 `E=(−sin θ, cos θ, 0)`、天顶
  `Z=(cos φ cos θ, cos φ sin θ, sin φ)`、北点 `N=Z×E`）上赤纬为纬度
  2/3、1/3 的分点（`sin t = sin(kφ/3)/sin φ`，`k=1,2`；赤道极限
  `sin t = k/3`）为锚点（东侧 `a+=cos t E+sin t Z`、西侧镜像
  `a−=−cos t E+sin t Z`），过锚点与北点的位置圈法向 `m=N×a` 与黄道
  `v(λ)=(cos λ, sin λ cos ε, sin λ sin ε)` 的交点满足
  `P cos λ + Q sin λ = 0`（`P=m_x`，`Q=m_y cos ε + m_z sin ε`），
  `λ0=atan2(−P, Q)`，按 `v·a` 正负在 `λ0` 与 `λ0+180°` 间选点：东侧
  `k=2→11`、`k=1→12`，西侧 `k=2→3`、`k=1→2`，宫头 1/4/7/10 取
  上升/天底/下降/中天，5/6/8/9 为 11/12/2/3 的对宫加 180°；先校验有序
  黄道象限（1e-9° 容差），否则返回 `Savard-A house cusps require
  ordered ecliptic quadrants`；位置圈与黄道重合（`|P|+|Q| ≤ 1e-15`）也
  返回错误；既有 17 种宫制、`Chart`、`angles`、`house_of_longitude`
  不变；应用仅增加 "Savard-A" 名称映射，选择器仍只提供
  Placidus/整宫制，无界面/LAP 变化；桩盘六个参考地点与 0°/60°N/89°N
  以独立向量公式核对宫头、宫宽和 360°、1/4/7/10 宫头与对宫、上升/中天
  落第 1/10 宫，240°/70°N 顺序退化报错；三套构建、CTest 与 LAP 通过；
  见 [ADR-0267](docs/adr/0267-western-savard-a-house-system.md)；
- 已实现西洋宫制 Carter Poli-Equatorial：`HouseSystem` 末尾追加 `Carter`；
  `house_cusps` 以上升点赤经 `RA_A=atan2(sin A cos ε, cos A)` 为起点，按
  赤经每 30° 分十二宫头（`RA_i=normalize(RA_A+30°(i−1))`），各分点沿时圈
  投影到黄道（`λ_i=normalize(atan2(sin RA_i, cos RA_i cos ε))`）；宫头 1
  直接取上升 `A`（避免 RA 往返投影 1e-14° 量级边界误差，使上升点恰在宫头 1
  时稳定判为第 1 宫）、宫头 7 为其对宫 +180°，宫头 10 不一定与中天重合；
  不依赖半日弧或迭代，可在 89°N 计算；既有 18 种宫制、`Chart`、`angles`、
  `house_of_longitude` 不变；应用仅增加 "Carter Poli-Equatorial" 名称映射，
  选择器仍只提供 Placidus/整宫制，无界面/LAP 变化；桩盘六个参考地点与
  0°/60°N/89°N/240°/70°N 以独立赤经投影公式核对宫头、宫宽和 360°、
  宫头 1 等于上升、对宫 +180°、上升落第 1 宫；三套构建、CTest 与 LAP
  通过；见
  [ADR-0268](docs/adr/0268-western-carter-poli-equatorial-house-system.md)；
- 已实现西洋宫制 APC（Ascendant Parallel Circle）：`HouseSystem` 末尾
  追加 `Apc`；`house_cusps` 取上升点黄经在真黄赤交角下的赤纬 `δ_A`，
  以日半弧 `H0=acos(−tanφ tanδ_A)`（`night=π−H0`）给出 1/7/10/4 与
  8 个中间宫头时角（11/12=−H0/3、−2H0/3；2/3=−H0−night/3、
  −H0−2night/3；9/8=+H0/3、+2H0/3；6/5=+H0+night/3、+H0+2night/3）；
  中间宫头在 δ=δ_A 平行圈上取 RA=LAST−H 锚点，过锚点与地平南/北点的
  大圆（法向 north×anchor）与黄道求交，取与锚点点积为正的交点；
  角点 1/4/7/10 取上升/天底/下降/中天；`|tanφ tanδ_A|≥1`、锚点与
  地平北点共线或位置圈与黄道重合返回错误，不静默退化；应用仅补
  "APC" 名称映射，选择器、LAP 与截图不变；真实 DE440s 六个参考地点与
  0°/40°N/60°N/−30°N、LAST 0/123.456 核对 8 个中间宫头在各自位置圈
  上且与锚点同侧、角点一致及宫头范围；非有限 LAST、0° 交角、90° 纬度
  错误；桩与真实测试；见
  [ADR-0280](docs/adr/0280-western-apc-house-system.md)；
- 已实现西洋宫制 Natural Gradient（自然梯度）：`HouseSystem` 末尾追加
  `NaturalGradient`；`house_cusps` 固定返回 0°、30°、…、330°（白羊 0°
  起每 30° 一宫，`cusp[i] = 30° × i`），不依赖 LAST/交角/纬度但仍经过
  公共校验；应用仅补 "Natural Gradient" 名称映射，选择器、LAP 与截图
  不变；桩盘 LAST 0/123.456、交角 23.4/10、纬度 0/40/−30/89 核对 12 宫头
  恒为 0..330 与 `house_of_longitude` 的 0°/30°/359°→1/2/12 宫；非有限
  LAST、0° 交角、90° 纬度报错；见
  [ADR-0281](docs/adr/0281-western-natural-gradient-house-system.md)；
- 已实现西洋高奎林 36 扇区：新增 `GauquelinSectorSet`、
  `gauquelin_sectors(last, obliquity, latitude)` 与
  `gauquelin_sector_of(sectors, longitude)`；扇区 1 起于上升点、10 起于
  中天、19 起于下降点、28 起于天底，每象限按 Placidus 比例半日弧九等分
  （`q1(k) = placidus_cusp(..., k/9, 0°)`、`q2(k) = placidus_cusp(...,
  1−k/9, 20k°)`，其余象限 +180°，与 Placidus 宫头同源），沿黄经递减
  （日周运动）方向编号 1..36；扇区 s 覆盖 `cusp[s-1]` 到
  `cusp[s % 36]` 的弧（起点属于该扇区）；校验相邻宽度为正且和为 360°；
  输入校验同 `house_cusps`，高于 Placidus 可定义纬圈（如 89°N）返回错误，
  不静默退化为等分口径；不修改 `HouseSystem`、`Chart`、既有宫制、界面或
  LAP；测试（`western_test`）：LAST {0,100,210} × 交角 {23.4,10} × 纬度
  {0,40,−30} 核对 4 轴、8 个 Placidus 宫头对应、宽度与扇区归属（起点/
  中点/两侧 1e-6°），错误路径覆盖 LAST NaN、交角 0°、纬度 90°/89°N、
  黄经 NaN 与全零边界；见
  [ADR-0287](docs/adr/0287-western-gauquelin-sectors.md)；
- 已实现西洋高奎林扇区分区与统计：新增 `GauquelinZone`
  （Neutral/Plus）、`gauquelin_zone_name`（“中性区”“正区”）、
  `gauquelin_sector_zone(sector)`（扇区 1–3、10–12、19–21、28–30 为正区，
  其余 24 个中性区；扇区不在 1..36 报错）、`GauquelinBodySector`
  （body/归一化黄经/sector/zone）、`GauquelinSectorStatistics`
  （sectors/bodies 按 `kBodyOrder`/36 扇区计数/正区与中性区计数）与
  `gauquelin_sector_statistics(chart)`；由 `orientation.gast_deg` 与地点
  求 LAST、`gauquelin_sectors` 求边界、`gauquelin_sector_of` 归属、按
  区域分类并计数（合计 10）；需要 GAST 有限、真黄赤交角 (0,90)、地点
  经度有限且纬度 (-90,90)、Placidus 可定义、十曜黄经有限；不读
  `Chart::aspects`/宫头/速度，不调用星历、不修改 `Chart`、既有接口、
  界面或 LAP；桩测试（1..36 全表、10 个扇区起点、逐扇区计数、正区 7/
  中性区 3、全部扇区 1、+360° 归一、6 类错误路径）与真实 DE440s 独立
  重算；见
  [ADR-0298](docs/adr/0298-western-gauquelin-sector-classification-statistics.md)；
- 已实现应用高奎林 36 扇区视图及 LAP 语义状态：新增
  `WesternGauquelinViewModel` 与
  `make_western_gauquelin_view_model(chart)`
  （`app/src/western_view_model.hpp/.cpp`），调用
  `gauquelin_sector_statistics(chart)`，生成正区/中性区计数摘要、十曜
  扇区/分区/黄经文本与 36 扇区星体数文本；`WesternViewModel` 追加可选
  `gauquelin`，主程序在本命视图初始与每次重建后填充；LAP 新增只读
  `state.gauquelin`、`state.gauquelin_bodies` 与
  `state.gauquelin_sectors`；不改变页面、盘种、布局、绘制或截图；app
  测试覆盖摘要/10 条星体/36 条计数与地点纬度 90° 错误；真实 LAP 读取
  10 星体扇区与 36 扇区计数；见
  [ADR-0347](docs/adr/0347-app-gauquelin-sector-view-lap-state.md)；
- 已实现应用西洋交点与平/真莉莉丝视图及 LAP 语义状态：新增
  `WesternLunarPointViewModel` 与
  `make_western_lunar_point_view_model(provider, chart, node_model)`
  （`app/src/western_view_model.hpp/.cpp`，默认
  `NodeModel::TrueNode`），调用
  `lunar_point_positions(provider, chart.request.jd_tdb, chart.houses,
  node_model)`，生成 6 个日月虚点（北/南交点、平/真莉莉丝、平/真近地点）
  的中文名、星座/度数、落宫与顺逆速度文本；`WesternViewModel` 追加可选
  `lunar_points`，主程序在本命视图初始与每次重建后填充；LAP 新增只读
  `state.lunar_points` 与 `state.lunar_points_list`；不改变页面、盘种、
  布局、绘制或截图；app 测试覆盖 6 点文本/汇总与非有限 `jd_tdb` 错误；
  真实 LAP 读取 6 个虚点；见
  [ADR-0348](docs/adr/0348-app-lunar-point-view-lap-state.md)；
- 已实现应用辅助点视图及 LAP 语义状态：新增
  `WesternAuxiliaryPointViewModel` 与
  `make_western_auxiliary_point_view_model(chart)`
  （`app/src/western_view_model.hpp/.cpp`），调用
  `auxiliary_points(chart)`，生成宿命点、反宿命点、东升点、西降点 4 个
  辅助点的中文名、星座/度数与落宫文本；`WesternViewModel` 追加可选
  `auxiliary_points`，主程序在本命视图初始与每次重建后填充；LAP 新增
  只读 `state.auxiliary_points` 与 `state.auxiliary_points_list`；不改变
  页面、盘种、布局、绘制或截图；app 测试覆盖 4 点文本/汇总与地点纬度
  90° 错误；真实 LAP 读取 4 个辅助点；见
  [ADR-0349](docs/adr/0349-app-auxiliary-point-view-lap-state.md)；
- 已实现西洋小限（Profections）领域：新增 `ProfectionRuler`、
  `ProfectionDirection`、`ProfectionOptions`、`ProfectionPeriod`、
  `ProfectionResult`、`profection_at` 与 `profection_ruler_name`；
  实现年龄 0 起的年度整宫小限、十二等分月度小限、每月份十二等分日度
  小限、可选起点与顺/逆计数方向；只在 7 古典行星中取传统守护星；
  不调用星历、不修改
  `Chart`、相位、盘种、界面、LAP 或截图；见
  [ADR-0162](docs/adr/0162-western-profections.md) 与
  [ADR-0168](docs/adr/0168-western-profections-daily.md)；
- 已实现西洋小限十三等分月/日：新增 `ProfectionDivision`
  （`TwelveEqual`/`ThirteenEqual`），在 `ProfectionOptions` 与
  `ProfectionResult` 中记录 `division`；扩展 `profection_at`，十三等分
  口径下每年十三等分月、每月十三等分日，第十三月/日重复年/月主星座，
  整宫序号回到 1；默认仍为十二等分，旧结果不变；只使用固定回归年、
  整宫计数与七古典守护星；不调用星历，不修改 `Chart`、相位、盘种、界面
  或 LAP；不包含时度（后由 ADR-0302 追加）、一日一宫等其他历史日度法、
  太阳返照年界/月界
  （后续由 ADR-0209 提供）、
  固定 28 天月或其他月制；桩与真实 DE440s 测试；见
  [ADR-0205](docs/adr/0205-western-profections-thirteen-divisions.md)；
- 已实现西洋小限时度：`ProfectionResult` 追加 `hour_index`、`hour`，
  `profection_at` 在日度后按同一 `division` 再等分 12 或 13 个时度
  （时度长度 `year_days / 1728` 或 `year_days / 2197`）；时度星座从
  日度星座起每份进一宫，十三等分第十三个时度重复当日星座，返回星座/
  传统守护星/整宫宫序/起止 TDB；默认与既有年/月/日结果不变；不调用
  星历、不修改 `Chart`、既有 API、盘种、界面或 LAP；桩测试覆盖
  十二/十三等分时度序号、边界与逆行；见
  [ADR-0302](docs/adr/0302-western-hourly-profections.md)；
- 已实现西洋太阳返照年/月小限：新增 `SolarProfectionOptions`、
  `SolarProfectionResult` 与 `solar_profection_at`（核心库，使用
  provider 太阳视黄经与既有 `find_return`）；年 0 为出生至第一次太阳
  返照，年 n≥1 为第 n 次到第 n+1 次太阳返照；月 0 从年开始，月 m>0 为
  太阳相对本命太阳推进 30°m 的起点，月 11 止于下一年；复用整宫起点、
  顺/逆方向与七古典守护星；只读本命 TDB、本命太阳黄经、可选上升点与
  provider 太阳视黄经，不修改 `Chart`、既有固定回归年小限、盘种、界面
  或 LAP；不包含日度、时度（另见 `profection_at`）、固定 28 天月、
  夜间月亮月份、其他年/月制、
  页面；真实 DE440s 测试覆盖出生、返照、跨月、跨年、逆行/自定义起点与
  错误路径；见
  [ADR-0209](docs/adr/0209-western-solar-profections.md)；
- 已实现西洋太阳返照年等分月制：`SolarProfectionMonthDivision` 新增
  `SunAdvance`（默认）、`TwelveEqual`、`ThirteenEqual`；
  `SolarProfectionOptions` 末尾追加 `month_division`，
  `SolarProfectionResult` 末尾回显；`solar_profection_at` 校验月制枚举，
  `SunAdvance` 既有逻辑不变，`TwelveEqual`/`ThirteenEqual` 以实际太阳
  返照年 `[年起点, 年终点)` 等分 12/13 月（`month_index` 0..11/0..12，
  十三等分第十三月重复年主星座与年宫序），月界按
  `floor((目标−年起点)/月长)` 夹紧后用相邻月界校正、不加容差（边界归
  后一月、`nextafter(边界, 年起点)` 归前一月）；新增
  `solar_profection_month_division_name`（“太阳 30° 推进”“年十二等分”
  “年十三等分”）；不修改 `Chart`、星历、盘种、界面或 LAP；真实
  DE440s 测试覆盖默认回显、十二等分中点/边界/nextafter、十三等分末月、
  名称与非法枚举；见
  [ADR-0308](docs/adr/0308-western-solar-profection-equal-month-division.md)；
- 已实现西洋固定月长（28 天）小限：新增 `FixedMonthProfectionOptions`、
  `FixedMonthProfectionResult` 与 `fixed_month_profection_at`；自本命起
  每 `days_per_month`（默认 28）天为一月，`completed_months` 为完整月数、
  `month_index = completed_months % 12`、`month.house = month_index + 1`，
  区间 `[natal+n*days, natal+(n+1)*days)`；月主星座从起点星座（默认
  本命上升，只取所在星座）按顺/逆整宫每过一月推进一宫，月主取传统
  守护星；不使用年度小限年界、不与 `profection_at` 年等分月混算；
  错误前缀 `fixed month profection`；不调用星历、不修改 `Chart`、既有
  小限 API、应用界面、LAP 或截图；桩盘测试覆盖月界前后、逐月 0..12
  循环、逆行、显式起点、自定义 30 天与错误路径，并核对既有
  `profection_at` 在 +28 天仍为月序号 0；见
  [ADR-0278](docs/adr/0278-western-fixed-month-profections.md)；
- 已实现西洋固定日长（一日一宫）小限：新增 `FixedDayProfectionOptions`、
  `FixedDayProfectionResult` 与 `fixed_day_profection_at`；自本命起每
  `days_per_house`（默认 1）天推进一宫，`completed_days` 为完整步数、
  `day_index = completed_days % 12`、`day.house = day_index + 1`，区间
  `[natal+n*days, natal+(n+1)*days)`；日主星座从起点星座（默认本命上升，
  只取所在星座）按顺/逆整宫每步推进一宫，日主取传统守护星；不使用年度
  小限年界、不与 `profection_at` 年等分日混算；错误前缀 `fixed day
  profection`；不调用星历、不修改 `Chart`、既有小限 API、应用界面、
  LAP 或截图；桩盘测试覆盖出生、第一天界前后、逐日 0..12 循环、逆行、
  显式起点 345°、自定义 2 天与错误路径，并核对既有 `profection_at` 在
  +1 天仍为日序号 0；见
  [ADR-0282](docs/adr/0282-western-fixed-day-profections.md)；
- 已实现西洋黄道释放（Zodiacal Releasing）基础领域：新增
  `ZodiacalReleasingOptions`、`ZodiacalReleasingPeriod`、
  `ZodiacalReleasingSet` 与 `zodiacal_releasing`；实现显式起运时间/
  黄经下的 L1/L2、十二星座小年表、211 单位满圈后的 LB、末段截断、
  `max_level` 1/2 与 360 天或自定义年长；不调用星历、不读取
  `Chart`、不修改相位表、盘种、界面或 LAP；基础版本不包含峰值/角宫、
  Fortune/Spirit 自动起运、同宫前移或其他解释层；见
  [ADR-0169](docs/adr/0169-western-zodiacal-releasing.md)；
- 已实现西洋黄道释放 L3/L4：`zodiacal_releasing` 的 `max_level` 扩展到
  1..4；L2/L3/L4 递归子周期，L3/L4 单位依次为 `year_days / 144` 与
  `year_days / 1728`；每层从父星座起按黄道顺序，父周期超过 211 个该层
  子单位时跳对宫并标记 LB，末段截断；默认仍为 2，L1/L2 结果不变；
  `max_level` 不在 1..4 时返回错误；不实现峰值/角宫或解释层；见
  [ADR-0178](docs/adr/0178-western-zodiacal-releasing-deeper-levels.md)；
- 已实现西洋黄道释放自动起运：新增
  `zodiacal_releasing_from_chart(chart, lot, span_years, options)`；
  起运时刻取本命 TDB；`lot` 只接受 `LotKind::Fortune` 或
  `LotKind::Spirit`；福点沿用 `part_of_fortune`，精神点取
  `2 × 上升 − 福点` 的镜像；福点与精神点同星座且从精神点起运时，
  生效起点前移 30°（下一星座、保留度数），福点不动；其余年长/跨度/
  层级与周期结构沿用 `zodiacal_releasing`；非法 lot、缺日月/上升点、
  非法地球定向/地点/本命时间、跨度/年长/层级非法或终点溢出返回错误；
  不实现任意点自动起运、其他同宫变体或解释层；见
  [ADR-0179](docs/adr/0179-western-zodiacal-releasing-lot-start.md)；
- 已实现西洋黄道释放峰值/角宫：`ZodiacalReleasingPeriod` 新增
  `is_angular` 与 `is_peak`；`zodiacal_releasing_from_chart` 以本命福点
  为锚点，对 L1..L4 每个周期标记（福点起 1/4/7/10 为角宫，第十宫为
  peak）；福点不随起运 lot 改变，精神点同宫前移时仍相对原始福点；
  显式 `zodiacal_releasing` 不标记（字段保持 false）；不实现
  major/moderate/minor 细分、任意点自动起运或解释层；见
  [ADR-0180](docs/adr/0180-western-zodiacal-releasing-peak-flags.md)；
- 已实现西洋黄道释放角宫分级与任意黄经起运：
  `ZodiacalReleasingPeriod` 末尾追加 `is_major`、`is_moderate`、
  `is_minor`（福点起 1/10、7、4）；`is_angular` 仍为四角、`is_peak`
  仍为第十宫；新增
  `zodiacal_releasing_from_chart_longitude(chart, start_longitude_deg,
  span_years, options)`：起运时刻取本命 TDB，任意显式黄经起运、不应用
  Fortune/Spirit 同宫前移；两个按盘起运函数以本命福点为锚递归标记
  L1..L4 的五个字段；显式 `zodiacal_releasing` 保持 false；错误带
  `zodiacal releasing from chart longitude` 上下文；不修改 `Chart`、
  相位表、盘种、界面或 LAP；不实现 lot 枚举、其他同宫变体或解释层；
  见
  [ADR-0188](docs/adr/0188-western-zodiacal-releasing-grades-and-explicit-start.md)；
- 已实现西洋黄道释放 LB 跳转目标变体：新增
  `ZodiacalReleasingLoosingBond`（`Opposite` 默认 / `Trine`）与
  `zodiacal_releasing_loosing_bond_name`（“对宫”“三角宫位”）；在
  `ZodiacalReleasingOptions` 末尾追加 `loosing_bond`，在
  `ZodiacalReleasingSet` 回显；`Trine` 时子周期满十二星座后跳到父星座
  起第四宫（本仓库自定；公开来源只说“向三角宫位”），默认 `Opposite`
  仍跳对宫（+6）；L2..L4 生效、L1 不产生 LB；两个按盘起运入口自动
  继承；非法枚举报错；默认输出不变；不修改 `Chart`、星历、盘种、界面
  或 LAP；桩测试覆盖处女 20 年下默认 15 个 L2 对宫跳转与 `Trine` 的
  14 个 L2、摩羯/双子跳转、次日截断与非法枚举；见
  [ADR-0304](docs/adr/0304-western-zodiacal-releasing-trine-loosing-bond.md)；
- 已实现西洋希腊十年（Decennials）领域：新增 `DecennialsOptions`、
  `DecennialsPeriod`、`DecennialsSet` 与 `decennials`；实现由本命七曜
  黄经与太阳高度判定的昼夜序列、昼生太阳/夜生月亮起算、129 个月 L1
  主周期、L2 小年月数、七主周期循环与末段截断、360 天或自定义分配年；
  `max_level` 支持 1..4：L3/L4 从父周期主星起按同一 `sequence` 递归，
  标称长度 = 父周期标称 × 小年 / 129，截断到父周期实际终点与实际分析
  终点，默认 2 与既有 L1/L2 不变；`DecennialsOptions::first_ruler`
  追加后可显式指定起算主星（默认 nullopt 按宗派光体），其余六曜从它
  按黄经弧排序，`day_chart` 仍按太阳高度判定；不调用星历、不修改
  `Chart`、相位表、盘种、界面或 LAP；当时不包含自动推导副光体/上升
  主星/首年小限主星（后由 ADR-0262 的 `start_rule` 提供）、“重复 129 天
  周期”变体、其他固定序列、民用历月/太阳年换算、其他小年表或解释文本；
  见 [ADR-0170](docs/adr/0170-western-decennials.md)、
  [ADR-0256](docs/adr/0256-western-decennials-l3-l4.md) 与
  [ADR-0259](docs/adr/0259-western-decennials-explicit-start-ruler.md)；
- 已实现西洋希腊十年显式起算主星：`DecennialsOptions` 末尾追加
  `std::optional<ClassicalRuler> first_ruler`（默认 `std::nullopt`），
  给出时必须是七古典主星之一（否则报 `decennials first_ruler is
  invalid`），以其为序列第一位、其余六曜按黄经从它起的顺行弧排序
  （同经报错）；`day_chart` 仍按太阳高度判定与回显；L1..L4、截断与
  默认宗派光体行为不变；用于表达副光体/上升主星/首年小限主星等起算
  约定（由调用方求定后传入），不自动推导这些变体（后由 ADR-0262 的
  `start_rule` 提供）；不调用星历、不修改 `Chart`、盘种、界面或 LAP；
  桩与真实 DE440s 测试；见
  [ADR-0259](docs/adr/0259-western-decennials-explicit-start-ruler.md)；
- 已实现西洋希腊十年起算规则推导：新增 `DecennialsStartRule`
  （`SectLight`/`OtherLight`/`PlanetAfterAscendant`/`AscendantRuler`/
  `ExplicitFirstRuler`）与 `decennials_start_rule_name`；在
  `DecennialsOptions` 与 `DecennialsSet` 末尾追加 `start_rule`；默认
  `SectLight` 不变；`OtherLight` 取另一光体（不判断宗派光体受克）；
  `PlanetAfterAscendant` 取上升度之后顺行正弧最小的七古典行星（恰在
  上升度不计、并列或没有则报错）；`AscendantRuler` 取上升星座庙主
  （整宫首年小限主星）；`first_ruler` 显式给出时有效规则为
  `ExplicitFirstRuler`，与推导规则同时使用报错；`start_rule` 非法、
  `ExplicitFirstRuler` 缺 `first_ruler`、需要上升度而上升度非有限时报错；
  L1..L4、129 个月周期、序列排序与 `day_chart` 判定不变；不调用星历、
  不修改 `Chart`、盘种、界面或 LAP；桩与真实 DE440s 测试；见
  [ADR-0262](docs/adr/0262-western-decennials-start-rules.md)；
- 已实现西洋希腊十年受克改用另一光体：`DecennialsStartRule` 末尾追加
  `SectLightOrOtherIfAfflicted`，名称“宗派光体受克用另一光体”；新增
  `DecennialsAfflictionOptions`（`malefic_aspects` 与 3° 容许度检查与
  火星/土星的合/刑/冲；`besieged` 与 12° 检查火土两侧夹持，沿用
  `besiegements` 黄经几何；`solar_beams` 与 17° 检查夜生月亮距太阳；
  三项可分别关闭与覆盖）、`DecennialsOptions::affliction` 与
  `DecennialsSet::sect_light_afflicted`；受克时 `first_ruler` 取另一
  光体，否则取宗派光体，`start_rule` 回显新规则；容许度非法（火土相位
  不在 [0,45)、夹持/光束不在 [0,180)）、与 `first_ruler` 并用报错；
  只读七曜黄经，不读宫头/黄纬/速度/相位表/地点/外行星、不调用星历、
  不修改 `Chart`、既有规则、盘种、界面或 LAP；桩测试与真实 DE440s
  独立重算受克判据；见
  [ADR-0296](docs/adr/0296-western-decennials-sect-light-affliction.md)；
- 已实现西洋希腊十年 L3/L4 的“重复 129 天周期”细分变体：新增
  `DecennialsSubdivision { Proportional, DayCycle }`、
  `decennials_subdivision_name`（“按小年比例”“129 天周期”）、
  `DecennialsOptions::subdivision`（默认 Proportional）与
  `DecennialsSet::subdivision` 回显；`DayCycle` 时 L1/L2 不变，L3/L4
  子周期标称长度 = 各曜小年天数（太阳 19、月亮 25、水星 20、金星 8、
  火星 15、木星 12、土星 30，合计 129 天），从父周期主星起按同一
  `sequence` 循环到父周期终点、末项截断（子周期数可超过 7，上限保护
  1000）；L4 按同规则再分，通常为单个等于 L3 区间的子周期；默认
  Proportional 与既有结果不变；非法 `subdivision` 报错；不调用星历、
  不修改 `Chart`、既有规则、盘种、界面或 LAP；桩测试（首个 L2 570 天
  → 32 个 L3：4 完整周期 + 19/20/8/7，默认 7 子周期，L4 单子周期，
  非法枚举与名称）与真实 DE440s 30 年 `max_level=3` 结构核对；见
  [ADR-0300](docs/adr/0300-western-decennials-day-cycle-subdivision.md)；
- 已实现西洋相位格局（Aspect Patterns）基础领域：新增
  `AspectPatternKind`、`AspectPattern`、`AspectPatternOptions`、
  `AspectPatternSet`、`aspect_patterns` 与 `aspect_pattern_name`；实现
  十曜黄经上的大三角、T 三角、大十字、Yod、风筝、神秘矩形与同星座
  星群，各相位容许度独立且可覆盖（默认六合 5°、刑/拱/冲 6°、梅花 3°），
  输出固定成员顺序并列出所有可行子格局；不调用星历、不读取
  `Chart::aspects`、不修改 `Chart`、相位表、盘种、界面或 LAP；不包含
  梯形/六合链、Group、次相位格局、角点/虚点/中点参与或解释文本（摇篮
  与大六合由 ADR-0182 补充）；见
  [ADR-0171](docs/adr/0171-western-aspect-patterns.md)；
- 已实现西洋相位格局变体（摇篮与大六合）：在 `AspectPatternKind` 末尾
  追加 `Cradle` 与 `GrandSextile`，`aspect_pattern_name` 追加“摇篮”
  “大六合”；摇篮按四曜 1 冲 + 2 拱 + 3 六合检测（对冲两曜为轴，另两曜
  为支撑，各边分别用既有冲/拱/六合容许度）；大六合按六曜黄经排序后
  相邻（含首尾回绕）间隔 60° ± 六合容许度检测，隐含的拱/冲不作为额外
  门槛；成员顺序：摇篮先轴两曜再支撑两曜（各自 `Body` 枚举序），大六合
  按枚举序；不新增选项字段，不读取 `Chart::aspects`、角点/虚点/中点，
  不调用星历，不修改 `Chart`、相位表、盘种、界面或 LAP；不实现梯形/
  六合链、Group、次相位格局或解释文本（六合链由 ADR-0184 补充）；见
  [ADR-0182](docs/adr/0182-western-aspect-pattern-variants.md)；
- 已实现西洋相位格局六合链（Sextile Chain）：在 `AspectPatternKind`
  末尾追加 `SextileChain`，`aspect_pattern_name` 追加“六合链”；检测
  四曜端→中→中→端三条连续六合且两端成冲，不要求两条对角线拱相；
  对每个四曜组合寻找一组成冲的端星，其余两曜按两种顺序检查三条六合；
  成员顺序为对冲两端（枚举较小端在前）加链序的两个中间星曜；同一
  四曜最多一条；沿用既有六合/冲容许度选项，不新增字段；完整 60° 排列
  时摇篮与六合链同时报告；不读取 `Chart::aspects`、角点/虚点/中点，
  不调用星历，不修改 `Chart`、相位表、盘种、界面或 LAP；不实现 Group、
  次相位格局或解释文本；见
  [ADR-0184](docs/adr/0184-western-aspect-sextile-chain.md)；
- 已实现西洋相位格局补遗（小三角、楔形、回旋镖 Yod、雷神之锤）：在
  `AspectPatternKind` 末尾追加 `MinorGrandTrine`、`Wedge`、
  `BoomerangYod`、`ThorHammer`，名称表追加“小三角”“楔形”“回旋镖
  Yod”“雷神之锤”；`AspectPatternOptions` 末尾追加
  `sesquiquadrate_orb_deg`（默认 2°）；检测：小三角两曜拱相、第三曜与
  二者皆六合；楔形两曜对冲、第三曜与一曜拱相并与另一曜六合；回旋镖 Yod
  为标准 Yod 加第四曜冲顶点；雷神之锤两曜刑相、第三曜与二者皆补八分相；
  成员顺序为基础两曜（枚举序）再顶点（回旋镖 Yod 再列第四曜）；同一
  三曜/四曜各最多一条；只读十曜黄经，不读取 `Chart::aspects`、角点/
  虚点/中点，不调用星历，不修改 `Chart`、相位表、盘种、界面或 LAP；
  不实现 Group、其他次相位/谐波格局或解释层；见
  [ADR-0186](docs/adr/0186-western-aspect-pattern-supplement.md)；
- 已实现西洋相位格局大五分相（Grand Quintile）：`AspectPatternKind` 末尾
  追加 `GrandQuintile`，名称表追加“大五分相”（15 项）；`AspectPatternOptions`
  追加可选 `quintile_orb_deg`（默认空，不检测；有值须非负有限）；对十曜每个
  五曜组合按黄经排序，相邻差（含首尾回绕 360°）都在 `72° ± orb` 内即闭合
  五条五分相，成员按 `Body` 枚举序、不填 `sign`；默认不检测保持既有 14 类
  结果；只读十曜黄经，不修改 `Chart`、相位表、盘面或 LAP；桩测试：
  0/72/144/216/288 默认不报、1.0° 恰 1 条、偏移盘 0/73/144/216/288 在
  0.5° 不报、负/NaN 错误、名称表 15 项；见
  [ADR-0288](docs/adr/0288-western-grand-quintile-pattern.md)；
- 已实现西洋相位格局谐波三角（五分相三角与七分相三角）：
  `AspectPatternKind` 末尾追加 `QuintileTriangle`、`SeptileTriangle`
  （名称表 17 项），`AspectPatternOptions` 末尾追加可选
  `biquintile_orb_deg`、`septile_orb_deg`（默认空不检测，有值须非负
  有限）；五分相三角只在 `quintile_orb_deg` 与 `biquintile_orb_deg`
  同时非空时检测：两曜在五分相容许度内成 72°、顶点在补五分相容许度内
  与二者皆成 144°，成员先列五分相两曜（Body 枚举序）再列顶点；七分相
  三角只在 `septile_orb_deg` 非空时检测：三曜两两最小角距可按某种对应
  分别为 1/7、2/7、3/7 周（`360/7`、`720/7`、`1080/7`）且各在容许度
  内，成员按 `Body` 枚举序；同一三曜每类最多一条；结果按类型枚举序
  排在末尾；默认与既有 15 类结果不变；角点/虚点入口经既有 10 点子集
  复用自动获得（3 成员）；不修改 `Chart`、相位表、盘面或 LAP；桩测试
  覆盖 0/72/216 与 0/3607/3×3607、乱序、边界、负/NaN 与角点映射；
  真实 DE440s 枚举分支补充；见
  [ADR-0303](docs/adr/0303-western-quintile-septile-triangles.md)；
- 已实现西洋相位格局 Huber 格局族（可选）：`AspectPatternKind` 末尾
  追加 `Eye`、`IrritationTriangle`、`HardWedge`、`DominantTriangle`、
  `SmallLearningTriangle`、`MediumLearningTriangle`、
  `LargeLearningTriangle`、`SearchTriangle`、`IrritationRectangle`、
  `Trapeze`（名称表 27 项）；`AspectPatternOptions` 末尾追加
  `include_huber_patterns`（默认 false）与 `semisextile_orb_deg`、
  `semisquare_orb_deg`（默认 2°，须有限非负）；开启后对每个三曜/四曜
  组合按两两最小角距多重集匹配（30° 用半六合、45° 用半刑、其余用既有
  容许度），成员按 `Body` 枚举序；默认与既有 17 类结果不变；角点/虚点
  入口自动获得；不修改 `Chart`、既有相位表、界面或 LAP；桩测试覆盖
  10 类图谱、默认关闭、半六合/半刑边界、负/NaN 与名称表，真实 DE440s
  枚举分支补充；见
  [ADR-0307](docs/adr/0307-western-huber-aspect-patterns.md)；
- 已实现西洋相位格局角点参与（十曜 + 上升/中天）：新增
  `AspectPatternWithAngles`（`kind`/`points` ChartPoint/`sign`）、
  `AspectPatternWithAnglesSet` 与 `aspect_patterns_with_angles(chart,
  options)`；12 点 = 十曜（`kBodyOrder`）+ 上升/中天，几何与
  `AspectPatternOptions` 沿用 `aspect_patterns`（`min_stellium_bodies`
  允许 3..12，星群按全部 12 点分组，默认 3），成员角点排在十曜之后、
  结果去重并按类型/星座/`points` 排序；实现以 66 个 10 点子集复用
  `aspect_patterns` 并对非星群结果映射 `Body`→`ChartPoint`，星群在
  12 点上单独计算；只读取十曜黄经与 `chart.angles`，不读取
  `Chart::aspects`/宫头/虚点/中点/恒星，不调用星历、不修改 `Chart`、
  既有格局、界面或 LAP；桩测试 `western_test`：十曜结果与
  `aspect_patterns` 一致、上升参与的大三角/星群、12 点星群与
  `min_stellium_bodies=12`、错误路径（min 2/13、负/非有限容许度、
  非有限星体/上升/中天）；见
  [ADR-0293](docs/adr/0293-western-aspect-patterns-with-angles.md)；
- 已实现西洋相位格局虚点参与：新增 `AspectPatternMember`（前 10 项 =
  `kBodyOrder`，后 6 项 = `LunarPointKind` 顺序）、
  `AspectPatternWithLunarPoints`（`kind`/`points`/`sign`）、
  `AspectPatternWithLunarPointsSet`（`options`/`node_model`/`point_count`
  固定 16/`patterns`）与 `aspect_patterns_with_lunar_points(provider,
  chart, node_model, options)`；点位 = 十曜 + `lunar_point_positions`
  的北/南交点、平/真莉莉丝、平/真近地点；几何与 `AspectPatternOptions`
  沿用 `aspect_patterns`（`quintile_orb_deg` 默认空），
  `min_stellium_bodies` 3..16、星群按 16 点分组；实现用 47 个 10 点子集
  的覆盖设计（覆盖全部 C(16,5)=4368 个 5 点子集，非星群格局至多 5 成员）
  复用 `aspect_patterns` 后映射成员并去重，星群单独计算；需要有限
  `jd_tdb`/十二宫头、合法节点模型、十曜黄经与容许度合法；不读取
  `Chart::aspects`/角点/中点/恒星，不修改 `Chart`、既有格局、界面或
  LAP；桩测试核对十曜一致性、真/平交点大三角差异、12 成员星群与
  min 13、北交参与大五分相、8008 子集暴力枚举对照及错误路径；真实
  DE440s 核对真/平交点回显与十曜一致性；见
  [ADR-0297](docs/adr/0297-western-aspect-patterns-with-lunar-points.md)；
- 已实现太阳出没与行星时领域：新增 `qizheng/planetary_hours.hpp` 与
  `src/ephemeris/planetary_hours.cpp`（加入 `qizheng_ephemeris` 目标）；
  新增 `Weekday`、`SolarTimesOptions`、`SolarDayTimes`、`PlanetaryHour`、
  `PlanetaryHoursSet`、`weekday_name`、`solar_day_times` 与
  `planetary_hours`；以太阳视黄经/黄纬、UT1/TT 换算、地球定向与地方视
  恒星时求太阳高度，日出起算太阳日，默认阈值 -0.8333° 可覆盖，二分求
  日出/日落、对太阳时角跨零二分求上中天；行星时按显式星期与迦勒底顺序给出 24 个
  昼/夜不等时、日主与当前时；不处理时区/DST，不接入 `Chart`、相位表、
  界面或 LAP；不包含月升落、其他星体升落/中天（见 ADR-0174）与极区
  替代约定；
  仅链接 `Qizheng::Core` 时不可用，须链接 `Qizheng::Ephemeris` 或
  `Qizheng::Full`；见
  [ADR-0172](docs/adr/0172-western-planetary-hours.md)；
- 已实现月相时刻领域：在核心库新增 `LunarPhaseKind`、
  `LunarPhaseEvent`、`lunar_phase_times` 与 `lunar_phase_name`；以日月
  视黄经差 0°/90°/180°/270° 定义新月、上弦、满月、下弦；在包含两端的
  区间内按 0.25 天采样、60 次二分细化，窗口上限 400 天，事件按时间与
  相位枚举序排列并合并边界重复；只用 provider 日月视黄经，不需要位置、
  宫头、地球定向或 UT1/TT 换算，因此位于 `qizheng_core`；不修改
  `Chart`、相位表、盘种、界面或 LAP；月相照明由 ADR-0409 的 `moon_illumination` 另行提供；
  本函数不含食相或民用历换算；月食几何由 ADR-0411 提供；月升落与
  其他星体升落/中天由 ADR-0174 的独立函数提供；见
  [ADR-0173](docs/adr/0173-western-lunar-phase-times.md)；
- 已实现星体升落与中天领域：在 `qizheng/planetary_hours.hpp` 与
  `src/ephemeris/planetary_hours.cpp`（`qizheng_ephemeris` 目标）新增
  `RiseSetEventKind`、`RiseSetEvent`、`RiseSetOptions`、
  `RiseSetWindowState`、`RiseSetResult` 与 `rise_set_events`；支持太阳、
  月球与水星至冥王星的升起、落下、上中天（时角 0°）与下中天（时角
  ±180°）；默认升落阈值太阳 -0.8333°、月球 0.7275×水平视差−0.5667°、
  其他星体 -0.5667°，可由选项覆盖；窗口为正且不超过 32 天，按 0.01 天
  采样并二分，另在上下中天处补查高纬掠地升落；`window_state` 显式报告
  窗口内升落/始终高于/始终低于，异号未解析时返回错误；不封装恒星、
  时区/民用日划分、地形/逐时折射或行星视半径/视差修正；不修改
  `Chart`、相位表、盘种、界面或 LAP；与太阳出没共用赤道/时角/高度
  内部辅助，仅链接 `Qizheng::Core` 时不可用；见
  [ADR-0174](docs/adr/0174-western-rise-set-transits.md)；
- 已实现西洋古典尊贵（Essential Dignities）领域：新增
  `ClassicalRuler`、`TriplicitySystem`、`TermSystem`、`DignityOptions`、
  `TriplicityRulers`、`ClassicalDignity`、`ClassicalDignitySet`、
  `classical_dignities` 与 `classical_ruler_name`；实现七古典行星的
  庙、旺、三分、界、十度与陷、弱，三分支持多罗修斯/托勒密体系，界支持
  埃及/托勒密体系，十度采用迦勒底顺序；不调用星历、不修改 `Chart`、
  相位、盘种、界面、LAP 或截图；不包含评分、宫神星、接纳、映点、
  赤纬、特殊度等；见
  [ADR-0163](docs/adr/0163-western-essential-dignities.md)；
- 已实现西洋接纳（Reception）领域：新增 `ReceptionDignity`、
  `ReceptionOptions`、`Reception`、`MutualReception`、`ReceptionSet`、
  `receptions` 与 `reception_dignity_name`；实现七古典行星之间按庙、
  旺、三分、界、十度的有向接纳与互惠接纳，默认不要求相位，可由
  `require_aspect` 开启并按 `AspectOrbs` 匹配；不调用星历、不修改
  `Chart`、既有相位表、盘种或界面；应用古典行星接纳视图与只读 LAP
  语义状态由 ADR-0351 接入（不改变视觉）；不包含外行星/交点/上升/
  中天接纳、光线传递、强度评分或定位星链；见
  [ADR-0166](docs/adr/0166-western-receptions.md)；
- 已实现西洋定位星链（Dispositor Chains）领域：新增
  `DispositorTermination`、`DispositorChain`、`DispositorSet` 与
  `dispositor_chains`；仅七古典行星与传统庙主，按“所在星座庙主”反复
  查询；只读取七曜黄经，不读取外行星/交点/宫头/相位/地球定向，不调用
  星历；自庙终点为 `FinalDispositor`，进入闭环（含庙主互容）为
  `TerminalCycle`；`cycle_members` 按链中从入口起顺序，汇总
  `final_dispositors` 与去重排序的 `cycles`；不修改 `Chart`、既有
  尊贵/接纳 API、盘种或界面；应用古典行星定位星链视图与只读 LAP 语义
  状态由 ADR-0357 接入（不改变视觉）；不含外行星/交点参与、旺/三分/
  界/十度/宫位/现代守护定位或解释层；见
  [ADR-0183](docs/adr/0183-western-dispositor-chains.md)；
- 已实现西洋光线传递与收集（Translation and Collection of Light）
  领域：新增 `TranslationOfLight`、`CollectionOfLight`、
  `translations_of_light` 与 `collections_of_light`；仅七古典行星，
  轻重按迦勒底序（土、木、火、日、金、水、月由重到轻）；只读取七曜
  黄经与视黄经速度，按 `AspectOrbs` 匹配相位（默认合与五主相位，
  次相位在显式赋值时参与），由双方当前速度与角距误差方向判入相/出相；
  传递要求较轻的 translator 比 source/target 都轻、与 source 正在分离
  且与 target 正在入相；收集要求 collector 比两星都重、两星均向
  collector 入相且彼此当前不成相；不读取 `Chart::aspects`、外行星、
  交点、宫头、角度或地球定向，不调用星历；不修改 `Chart`、既有相位
  表、盘种、界面或 LAP；不实现提问象征星/宫主判断、历史/未来入相
  搜索或解释层；不修改 `Chart`、既有相位表、盘种或界面；应用光线传递与
  收集视图与只读 LAP 语义状态由 ADR-0358 接入（不改变视觉）；见
  [ADR-0185](docs/adr/0185-western-translation-collection-of-light.md)；
- 已实现西洋夹宫/身体围攻（Besiegement）领域：新增
  `BesiegementOptions`、`Besiegement` 与 `besiegements`；仅七古典行星，
  火星与土星为凶星，目标为其余五颗；只按黄经判断目标是否在火星与土星
  之间：两段间距均严格为正且各自不超过 `orb_deg`（默认 12°，须有限、
  非负且小于 180°）；不要求同星座，也不要求凶星是最近邻；只读取七曜
  归一化黄经，不读取速度、相位、宫头、角度、地点或地球定向，不调用
  星历；结果按 target 枚举序，每个目标最多一条、多个目标可同时满足；
  不修改 `Chart`、既有相位表、盘种或界面；应用夹宫与吉星围合视图与只读
  LAP 语义状态由 ADR-0363 接入（不改变视觉）；不实现光线围攻、吉星
  解救、Bonatus 定义、吉星夹持或解释层；见
  [ADR-0187](docs/adr/0187-western-besiegement.md)；
- 已实现西洋古典特殊度数（Special Degrees）领域：新增
  `SpecialDegreeInfo`、`SpecialDegreePosition`、`SpecialDegreeSet`、
  `special_degree_at` 与 `special_degree_positions`；按 Lilly
  《Christian Astrology》“Two necessary tables of the signs”实现陷度
  （deep or pitted）、慢病（lame or deficient，亦称 Azimene）与增福
  （increasing fortune）三类；原表 1-based “Dg.” 转为 0-based 星座内
  度序号；纯黄经函数校验有限并归一到 [0, 360)，返回三类布尔；盘函数
  按 `AntiscionSet` 顺序返回十曜、上升、中天的 12 个锚点；只读取黄经，
  不调用星历、不修改 `Chart`、既有相位表、盘种、界面或 LAP；不包含
  现代 critical degrees、anaretic 29°、单度主星、light/dark/smoky/void、
  其他点、解释/评分或落宫；应用古典特殊度数视图与只读 LAP 语义状态
  由 ADR-0379 接入（不改变视觉）；桩与真实 DE440s 测试；见
  [ADR-0190](docs/adr/0190-western-special-degrees.md)；
- 已实现西洋光线围攻（Ray Besiegement）领域：新增
  `RayBesiegementOptions`、`RayBesiegement` 与 `ray_besiegements`；
  按 Sahl 口径，目标从一颗凶星以合/刑/冲分离并向另一颗以合/刑/冲
  入相，两边均须在容许度内；只读取七古典行星黄经与速度，不读取
  `Chart::aspects`、宫头、角度、地点或地球定向；入相/出相口径同
  ADR-0185；不修改 `Chart`、既有相位表、盘种或界面；应用光线围攻视图
  与只读 LAP 语义状态由 ADR-0364 接入（不改变视觉）；不包含
  身体夹宫、吉星围合、Porphyry/al-Biruni 口径、六合/拱相、救应/
  介入/接收、历史/未来搜索或解释层；桩与真实 DE440s 测试；见
  [ADR-0191](docs/adr/0191-western-ray-besiegement.md)；
- 已实现西洋吉星围合（benefic besiegement）：新增
  `benefic_besiegements(chart, options)`；复用 `BesiegementOptions`
  （默认 12°）与 `Besiegement`；以金星、木星为夹持星，目标为其余
  五颗（日、月、水、火、土），目标位于两吉星黄经之间且两侧间距都不
  超过容差时报告，两吉星可互换 `behind`/`ahead`；目标与吉星同经或两
  方向同时满足/不满足时不报告；不要求同星座或最近邻居，其他行星可
  在目标与吉星之间；不检查相位/光线、救应/介入、Porphyry/al-Biruni
  口径、偶然尊贵或其他条件；不评分、不并入偶然尊贵；只读取七古典
  黄经，不读取 `Chart::aspects`、速度、宫头、角度、地点或地球定向，
  不调用星历、不修改 `Chart`、`besiegements` 或 `ray_besiegements`；
  应用夹宫与吉星围合视图与只读 LAP 语义状态由 ADR-0363 接入（不改变
  视觉）；桩与真实 DE440s 测试；见
  [ADR-0230](docs/adr/0230-western-benefic-besiegement.md)；
- 已实现西洋 al-Biruni 围合：新增 `AlBiruniBesiegementKind`（`SameSign`/
  `NeighbouringSigns`）、`AlBiruniBesiegementPair`（`Malefics`/`Benefics`）、
  `AlBiruniBesiegement`、`AlBiruniBesiegementOptions` 与
  `al_biruni_besiegements(chart, options)`；按 al-Biruni《占星学入门》
  §500 公开转述识别星座层面身体围困：同星座时目标黄经严格位于两颗
  夹持星之间，或目标在某星座、两颗夹持星分处其前后相邻星座（可互换）；
  夹持星对由 `pair` 显式选择（默认火/土凶星，可选金/木吉星）；两种
  形态互斥，目标与夹持星同经、夹持星同侧或混处同星座/相邻星座时不
  报告；不要求最近邻或排除中间行星；不检查相位/光线、救应/解除、
  距离容差、偶然尊贵，不评分、不并入偶然尊贵；只读取七古典黄经，
  不读取 `Chart::aspects`、速度、宫头、角度、地点或地球定向，不调用
  星历、不修改 `Chart`、既有三种围攻、盘种或界面；应用 al-Biruni 围合
  视图与只读 LAP 语义状态由 ADR-0365 接入（不改变视觉）；结果按
  `target` 枚举序、每目标最多一条；桩与真实 DE440s 测试；见
  [ADR-0233](docs/adr/0233-western-al-biruni-besiegement.md)；
- 已实现西洋 al-Biruni 光线围困：新增 `AlBiruniRayBesiegementOptions`
  （`pair` 复用 `AlBiruniBesiegementPair`，六合/刑容许度默认 6°/7°，
  须分别小于 60°/90°）、`AlBiruniRayBesiegement`（`ahead`/`behind`/
  `aspect`/两侧 gap 与 orb）与 `al_biruni_ray_besiegements(chart,
  options)`；按 al-Biruni《占星学入门》§500 公开转述：目标前方与后方
  各有一颗夹持星以同一六合（60°）或刑（90°）成相；有向差
  `(ahead − target) mod 360` 与 `(target − behind) mod 360` 与精确角的
  绝对差不超过对应容许度；夹持星可互换 ahead/behind；同侧或一颗六合
  一颗刑不报告；六合与刑同时满足取两侧误差和较小者（相同按六合），
  每目标最多一条；不检查入相/出相、身体围困、Sahl 分离—入相、合/冲、
  救应/解除、接纳或偶然尊贵，不评分；只读取七古典黄经，不读取
  `Chart::aspects`、速度、宫头、角度、地点或地球定向，不调用星历、
  不修改 `Chart`、既有四种围攻、盘种或界面；应用 al-Biruni 光线围困
  视图与只读 LAP 语义状态由 ADR-0366 接入（不改变视觉）；结果按
  `target` 枚举序；桩与真实 DE440s 测试；见
  [ADR-0234](docs/adr/0234-western-al-biruni-ray-besiegement.md)；
- 已实现西洋围困干预（enclosure intervention）：新增
  `EnclosureInterventionOptions`（`pair` 复用 `AlBiruniBesiegementPair`，
  `orb_deg` 默认 7°，须有限、非负且 <90°）、`EnclosureIntervention` 与
  `enclosure_interventions(chart, options)`；按 Porphyry 传统的“第三颗
  星向中间度数投射光线”规则：对每颗目标（`pair` 夹持星之外的五颗古典
  行星）与每颗干预星（除目标与两颗夹持星之外的古典行星）检查合/六合/
  刑/拱/冲五主要相位；角距与精确角的绝对差不超过 `orb_deg` 时，把从
  干预星朝目标方向偏移精确角的光线落点记为一次干预；同一对取误差最小
  相位（相同按相位枚举序），每对最多一条；结果记录 `target`/
  `intervenor`/`aspect`/`point_longitude_deg`/
  `offset_from_target_deg`（正前负后、0 为恰落目标）/`orb_deg`，按
  `target` 再按 `intervenor` 枚举序；不判定围困本身、不要求目标确实被
  围困、不限定干预星为吉星，不检查身体距离、入相/出相、接纳或偶然
  尊贵，不评分；只读取七古典黄经，不读取 `Chart::aspects`、速度、
  宫头、角度、地点或地球定向，不调用星历、不修改 `Chart`、既有五种
  围攻、盘种或界面；应用围困干预视图与只读 LAP 语义状态由 ADR-0367
  接入（不改变视觉）；非有限黄经、缺七古典、非法 `pair`/`orb_deg`
  返回错误；桩与真实 DE440s 测试；见
  [ADR-0235](docs/adr/0235-western-enclosure-interventions.md)；
- 已实现西洋遏制（containment，perischesis）：新增 `Containment` 与
  `containments(chart)`；按 Porphyry/Antiochus 传统与 Demetra George
  转述，实现整宫（星座）层面的单星两侧包围：包围星的光线落点为其所在
  星座加 ±2（六合）、±3（刑）、±4（拱）与 6（冲）个星座（共 7 条，
  不含合相）；目标星座的前一星座与后一星座都落在这些落点上时报告一条，
  记录 `target`/`encloser`/`target_sign`/`behind_sign`/`ahead_sign`/
  `behind_aspect`/`ahead_aspect`；目标与包围星均取七古典行星并排除
  自身；不使用 `AspectOrbs`/度数/速度/入相出相或 `Chart::aspects`；
  不检查第三星干预（另见 `enclosure_interventions`）、不判定其他围攻
  口径、不评分、不并入偶然尊贵；只读取七古典黄经，不读取宫头/角度/
  地点或地球定向，不调用星历、不修改 `Chart`、既有五种围攻/干预、
  盘种或界面；应用遏制视图与只读 LAP 语义状态由 ADR-0368 接入（不改变
  视觉）；结果按 `target` 再按 `encloser` 的 `Body` 枚举序；
  非有限黄经或缺少七古典返回错误；桩与真实 DE440s 测试；见
  [ADR-0236](docs/adr/0236-western-containment.md)；
- 已实现西洋未受干预的身体围困（围攻虐待）：新增
  `UnmitigatedBesiegementOptions`（`pair` 复用 `AlBiruniBesiegementPair`，
  `body_orb_deg` 默认 12°、`intervention_orb_deg` 默认 7°）与
  `unmitigated_besiegements(chart, options)`；按 `pair` 调
  `besiegements`/`benefic_besiegements` 求身体围困，再以同一 `pair` 调
  `enclosure_interventions`；目标在干预结果中出现（任意干涉星）即
  过滤，其余围困原样保留（含 behind/ahead/gap），结果按 `target` 的
  `Body` 枚举序；不限定干预星为吉星，不处理光线围困/遏制或其他救应，
  不评分；只读取七古典黄经，不读取速度/相位表/宫头/角度/地点或地球
  定向，不调用星历、不修改 `Chart`、既有围攻/干预/遏制、盘种或界面；
  应用围攻虐待视图与只读 LAP 语义状态由 ADR-0369 接入（不改变视觉）；
  pair 非法、body/intervention orb 非法（沿用各自子函数）、
  非有限黄经或缺古典返回错误；桩与真实 DE440s 测试；见
  [ADR-0237](docs/adr/0237-western-unmitigated-besiegements.md)；
- 已实现西洋固定恒星目录与视位置/合相接触（ADR-0192，位于
  `qizheng_ephemeris`）：新增 `include/qizheng/western_stars.hpp`、
  `FixedStar`（60 颗 BSC5 子集）、`FixedStarDefinition`、
  `FixedStarPosition`、`FixedStarContactOptions`、`FixedStarContact`、
  `FixedStarContactSet`、`fixed_star_catalog`、`fixed_star_name`、
  `fixed_star_designation`、`fixed_star_position` 与
  `fixed_star_contacts`；数据源 BSC5（J2000 坐标、自行、视星等，派生表
  `src/fixed_stars.inc`）；位置含线性自行、周年光行差与岁差/章动；
  接触为十曜/上升/中天黄经合相（默认 1°）；不修改 `Chart`、相位表、
  盘种、界面或 LAP；该里程碑不含更多恒星、非合相相位（后续由 ADR-0207
  提供）、恒星间相位（后续由 ADR-0208 提供）、恒星升落（后续由 ADR-0206
  提供）、恒星环或页面；
  真实 DE440s 测试；见
  [ADR-0192](docs/adr/0192-western-fixed-stars.md)；
- 已实现西洋固定恒星每日升落与中天：新增
  `FixedStarRiseSetResult` 与 `fixed_star_rise_set_events`（位于
  `qizheng_ephemeris`）；以 `fixed_star_position` 的日期真赤道 RA/Dec 与
  地方视恒星时求高度/时角，返回 `RiseSetEvent` 事件与
  `RiseSetWindowState`；默认升落阈值 -0.5667°（可用 `RiseSetOptions`
  覆盖），窗口不超过 32 天；新增内部 `src/ephemeris/rise_set_core.hpp`
  共享搜索核心，并把既有 `rise_set_events` 改为复用它，星体升落公开语义
  不变；恒星视为无穷远，不含偕日升落/偕日合、恒星环、页面或 LAP；
  不修改 `Chart`、既有升落/相位/盘种/界面；真实 DE440s 测试覆盖天狼星
  默认与 10° 阈值、北极星/Achernar 极区状态、共享核心回归与错误路径；见
  [ADR-0206](docs/adr/0206-western-fixed-star-rise-set.md)；
- 已实现西洋固定恒星偕日升/偕日没：新增 `HeliacalEventKind`
  （`HeliacalRising`/`HeliacalSetting`）、`HeliacalOptions`、
  `HeliacalEvent`、`HeliacalEventSet` 与
  `heliacal_events(provider, star, start_jd_tdb, end_jd_tdb, location,
  options)`（位于 `qizheng_ephemeris`）；恒星升起/落下取既有
  `fixed_star_rise_set_events`（窗口按 ≤31 天分块、重叠 1 天去重），
  太阳几何高度与时角由 provider 太阳视黄经/黄纬、`earth_orientation`
  （GAST、真黄赤交角）与请求地点求；清晨/黄昏判据为太阳高度 ≤
  `sun_altitude_deg`（默认 −6°）且时角分别在 (−180°,0°)/(0°,180°)；
  升起序列不可见→可见处报 `HeliacalRising`、落下序列可见→不可见处报
  `HeliacalSetting`；事件按 jd 升序，窗口 ≤366 天；不含偕日合、色球/
  星等 arcus visionis 表、页面或 LAP；不修改 `Chart`、既有恒星 API；
  真实 DE440s 以 Sirius/北京/[kJd,kJd+366] 核对默认 −6° 恰 1 次升与
  1 次没、太阳高度/时角条件与在 ±0.05 天窗口核对升落类型，另测 −12°
  与恒星阈值 0°、错误路径；见
  [ADR-0283](docs/adr/0283-western-fixed-star-heliacal-events.md)；
- 已实现西洋固定恒星偕日合：新增 `HeliacalConjunction`、
  `HeliacalConjunctionSet` 与 `heliacal_conjunctions(provider, star,
  start_jd_tdb, end_jd_tdb)`（位于 `qizheng_ephemeris`）；以 1 天步长
  采样 `remainder(star 视黄经 − sun 视黄经, 360)`，在正值转非正且两侧
  均在 ±90° 处做 60 次二分，返回合时 `jd_tdb`、恒星归一角经与分离角距
  （近 0）；事件按 `jd_tdb` 升序，窗口 ≤366 天；不读取地点/地球定向/
  宫头/相位表，不修改 `Chart`、既有恒星 API、应用界面、LAP 或截图；
  真实 DE440s 以 Sirius、`[kJd, kJd+366]` 核对恰 1 条合相、恒星/太阳
  视黄经差 ≤1e-6°、±10 天窗口同一条、+10..+20 天窗口为空；错误路径
  覆盖非法恒星、非有限起止、倒置/367 天窗口与 provider 失败；见
  [ADR-0284](docs/adr/0284-western-fixed-star-heliacal-conjunctions.md)；
- 已实现西洋固定恒星视位置太阳引力偏折：新增 `FixedStarPositionOptions`
  （`solar_deflection = true` 默认）与 `fixed_star_position(provider, star,
  jd_tdb, options)`（位于 `qizheng_ephemeris`）；内部
  `detail::apparent_star_of_date` 增加 `solar_deflection` 参数，按无穷远
  源口径 `q = normalize(direction)` 套用与行星 `deflect_by_sun` 相同的
  紧凑偏折公式（在周年光行差之前）；关闭选项复现旧口径；恒星位置及
  下游恒星相位/升落/偕日/入相出相自动采用新口径；仍不做光行时、周年
  视差（目录无距离/视差数据）与径向速度透视加速；不修改 `Chart`、盘种、
  界面或 LAP；`include/qizheng/ephemeris.hpp` 中过时的“不含太阳引力偏折”
  注释一并修正；真实 DE440s 在 `kJd` 对 Sirius 核对默认与关闭偏折的
  角距差（haversine，>0 且 <1e-4°），并以 Regulus 年度合相时刻（太阳与
  恒星角距约 0.47°）核对含偏折角距更大、前后差在 0.1″ 到 0.01° 之间；
  见 [ADR-0286](docs/adr/0286-western-fixed-star-solar-deflection.md)；
- 已实现西洋固定恒星入相/出相：新增 `FixedStarPhasedAspectOptions`、
  `FixedStarPhasedAspect`、`FixedStarPhasedAspectSet` 与
  `fixed_star_phased_aspects(provider, chart, options)`（位于
  `qizheng_ephemeris`）；相位匹配与 `AspectOrbs` 沿用
  `fixed_star_aspects`（十曜锚点，不含上升/中天），恒星视黄经速度由
  `fixed_star_position` 在 `jd_tdb ± 0.5` 天中心差分
  `remainder(λ₊ − λ₋, 360)` 得到，星体速度取
  `BodyPosition::longitude_speed_deg_per_day`；把入相/出相判定上移到内部
  `western_aspect_core.hpp` 的 `aspect_core::aspect_application` 供
  `phased_aspects` 与本入口共用；残差在 1e-12° 内或相对速度为零为
  `Neither`，角距减小为 `Applying`、增大为 `Separating`；结果按恒星
  枚举序、再按 `kBodyOrder` 排列；不修改 `Chart`、既有
  `fixed_star_aspects`、应用界面、LAP 或截图；真实 DE440s 以 Regulus
  构造合成盘核对刑/拱/六合/冲的 `Neither`/`Applying`/`Separating`、
  次相位开关与 `fixed_star_aspects` 十曜条数一致，错误路径覆盖负/非
  有限容许度、缺星体、非有限黄经/速度/时间与 provider 失败；见
  [ADR-0285](docs/adr/0285-western-fixed-star-phased-aspects.md)；
- 已实现西洋固定恒星与上升/中天入相/出相：新增
  `FixedStarAnglePhasedAspectOptions`、`FixedStarAnglePhasedAspect`、
  `FixedStarAnglePhasedAspectSet` 与 `fixed_star_angle_phased_aspects(provider,
  chart, options)`（位于 `qizheng_ephemeris`）；锚点只取 `ChartPoint::Ascendant`
  与 `Midheaven`，相位匹配与 `AspectOrbs` 沿用 `fixed_star_aspects`；恒星速度取
  `fixed_star_position` 在 `jd_tdb ± 0.5` 天中心差分；上升/中天速度在
  `chart.request.jd_ut1`/`jd_tt ± 0.001` 天重算 `earth_orientation`、
  `local_apparent_sidereal_time_deg` 与 `angles` 后中心差分除以 0.002 天，
  恒星黄道盘再按该体系/平真扣除 `ayanamsa_deg` 在 `jd_tt ± 0.001` 天的差分速度；
  入相/出相共用 `aspect_core::aspect_application`；结果按恒星枚举序、先上升后
  中天；需要 TDB/UT1/TT 有限、地点合法、`chart.angles` 有限、容许度合法，
  provider/地球定向/`angles`/ayanamsa 失败报错；不修改 `Chart`、既有恒星 API、
  界面或 LAP；真实 DE440s（`build_chart` 北京热带盘与恒星黄道盘）核对与
  `fixed_star_aspects` 的 Asc/MC 条数一致、独立重算速度逐条核对 application、
  排序及错误路径；见
  [ADR-0289](docs/adr/0289-western-fixed-star-angle-phased-aspects.md)；
- 已实现西洋固定恒星与十二宫宫头入相/出相：新增
  `FixedStarCuspPhasedAspectOptions`、`FixedStarCuspPhasedAspect`（`house`
  1..12）、`FixedStarCuspPhasedAspectSet` 与
  `fixed_star_cusp_phased_aspects(provider, chart, options)`（位于
  `qizheng_ephemeris`）；锚点取 `chart.houses.cusp_longitudes_deg[0..11]`，
  相位匹配与 `AspectOrbs` 沿用 `fixed_star_aspects`；恒星速度取 ±0.5 天
  中心差分，宫头速度按 `chart.request.options.house_system` 在
  `jd_ut1`/`jd_tt ± 0.001` 天重算 `earth_orientation` → LAST →
  `house_cusps` 后对 12 个黄经作中心差分除以 0.002 天，恒星黄道盘再扣除
  `ayanamsa_deg` 差分速度；入相/出相共用 `aspect_core::aspect_application`；
  结果按恒星枚举序、宫头 1..12；需要 TDB/UT1/TT 有限、地点合法、12 宫头
  有限、容许度合法，provider/地球定向/`house_cusps`（高纬 Placidus 不可
  定义）/ayanamsa 失败报错；不修改 `Chart`、既有恒星 API、界面或 LAP；
  真实 DE440s（kJd 北京 Placidus 与 WholeSign）核对 60×12 条数、字段、
  宫头 1/10 与 `fixed_star_angle_phased_aspects` 一致、排序与错误路径；见
  [ADR-0292](docs/adr/0292-western-fixed-star-cusp-phased-aspects.md)；
- 已实现西洋固定恒星两两入相/出相：新增
  `FixedStarPairPhasedAspectOptions`、`FixedStarPairPhasedAspect`、
  `FixedStarPairPhasedAspectSet` 与
  `fixed_star_pair_phased_aspects(provider, jd_tdb, options)`（位于
  `qizheng_ephemeris`）；相位匹配与 `AspectOrbs` 沿用
  `fixed_star_pair_aspects`（first < second，每对至多一条，默认主相位、
  次相位可显式启用）；每颗恒星视黄经与速度由 `fixed_star_position` 在
  `jd_tdb` 与 `jd_tdb ± 0.5` 天求得，速度取 remainder(λ₊ − λ₋, 360)；
  入相/出相共用 `aspect_core::aspect_application`（first 为第一方、second
  为第二方）；结果按 first、再按 second 枚举序；需要有限 `jd_tdb`、合法
  容许度；provider 失败报错；不读取 `Chart`、地点、地球定向或宫头，不修改
  既有 API、界面或 LAP；真实 DE440s 默认/自定义次相位与
  `fixed_star_pair_aspects` 条数字段一致、独立重算速度与 `application`、
  排序与错误路径；见
  [ADR-0294](docs/adr/0294-western-fixed-star-pair-phased-aspects.md)；
- 已实现西洋固定恒星非合相相位：新增 `FixedStarAspectOptions`、
  `FixedStarAspect`、`FixedStarAspectSet` 与 `fixed_star_aspects`；以
  恒星视黄经和十曜、上升、中天黄经，按 `AspectOrbs` 求最佳黄经相位
  （默认五项主相位，含合相；次相位可显式启用）；每对只报告一条最小
  `orb` 的最佳相位，结果按恒星枚举序、锚点枚举序排列；新增内部
  `src/western_aspect_core.hpp`，让主盘与恒星相位共用相位表、容许度
  校验与最佳匹配；保留既有 `fixed_star_contacts` 合相专用入口；不修改
  `Chart`、既有相位/接触语义、盘种、界面或 LAP；该里程碑不包含恒星
  之间相位（后续由 ADR-0208 提供）、黄纬相位、入相/出相、偕日升落或
  页面；真实 DE440s 测试覆盖已知主/次
  相位、全星表独立重算与错误路径；见
  [ADR-0207](docs/adr/0207-western-fixed-star-aspects.md)；
- 已实现西洋固定恒星之间相位：新增 `FixedStarPairAspectOptions`、
  `FixedStarPairAspect`、`FixedStarPairAspectSet` 与
  `fixed_star_pair_aspects`；在目标 TDB 一次求全部 60 颗恒星视黄经，
  对 `first < second` 的每一对按 `AspectOrbs` 取最佳黄经相位（默认主
  相位，含合相；次相位可显式启用）；结果按 first/second 枚举序排列；
  复用内部 `western_aspect_core.hpp`；不需要 `Chart`，不修改既有恒星
  相位、合相接触、`Chart`、盘种、界面或 LAP；不包含更多恒星、黄纬
  相位、入相/出相、偕日升落或页面；真实 DE440s 测试覆盖默认/自定义
  全星对独立重算、已知星对与错误路径；见
  [ADR-0208](docs/adr/0208-western-fixed-star-pair-aspects.md)；
- 已实现西洋固定恒星赤纬平行/反平行：新增
  `FixedStarDeclinationAspectOptions`、`FixedStarDeclinationAspect`、
  `FixedStarDeclinationAspectSet` 与 `fixed_star_declination_aspects`
  （位于 `qizheng_ephemeris`）；恒星赤纬取 `fixed_star_position` 在
  `chart.request.jd_tdb` 的日期真赤道赤纬，锚点赤纬取
  `declination_positions`（十曜、上升、中天）；同号（含任一为 0）判
  `Parallel`、偏差 `|d_star−d_point|`，严格异号判 `Contraparallel`、
  偏差 `|d_star+d_point|`，默认 `orb_deg` 1.2°、每星-锚点对至多一条、
  按恒星与锚点枚举序排列；只判断赤纬平行/反平行，不判断黄经相位、黄纬、
  落宫、入相/出相或恒星之间赤纬相位；`orb_deg` 须非负有限、本命 TDB
  须有限、`declination_positions` 与 provider 错误带上下文返回；不修改
  `Chart`、既有恒星/赤纬 API、盘种、界面或 LAP；真实 DE440s 测试覆盖
  默认 1.2° 与自定义 5° 的 60×12 独立重算、Regulus 同黄经/黄纬精确平行
  与 λ+180°/反号黄纬精确反平行夹具，以及负/非有限 orb、非有限 TDB、
  非有限黄纬与 provider 失败；见
  [ADR-0269](docs/adr/0269-western-fixed-star-declination-aspects.md)；
- 已实现西洋固定恒星之间赤纬平行/反平行：新增
  `FixedStarPairDeclinationAspectOptions`、
  `FixedStarPairDeclinationAspect`、
  `FixedStarPairDeclinationAspectSet` 与
  `fixed_star_pair_declination_aspects`（位于 `qizheng_ephemeris`）；在
  目标 `jd_tdb` 以 `fixed_star_position` 求全部 60 颗恒星的日期真赤道
  赤纬；对 `first < second` 的每一对，同号（含任一为 0）判 `Parallel`、
  偏差 `|d_first−d_second|`，严格异号判 `Contraparallel`、偏差
  `|d_first+d_second|`，默认 `orb_deg` 1.2°、每对至多一条、按
  first/second 枚举序；只判断恒星之间赤纬平行/反平行，不判断黄经相位、
  黄纬、落宫、与盘点的赤纬相位或入相/出相；`orb_deg` 须非负有限、
  `jd_tdb` 须有限、provider 错误带上下文返回；不需要 `Chart`，不修改
  `Chart`、既有恒星 API、盘种、界面或 LAP；真实 DE440s 测试覆盖默认
  1.2° 与自定义 5° 的全部 60×59/2 对独立重算，以及负/非有限 orb、
  非有限时间与 provider 失败；见
  [ADR-0270](docs/adr/0270-western-fixed-star-pair-declination-aspects.md)；
- 已实现西洋固定恒星黄纬平行/反平行：新增 `LatitudeAspectKind`
  （`Parallel`/`Contraparallel`）与 `latitude_aspect_kind_name`、
  `FixedStarLatitudeAspectOptions`、`FixedStarLatitudeAspect`、
  `FixedStarLatitudeAspectSet`、`fixed_star_latitude_aspects`、
  `FixedStarPairLatitudeAspectOptions`、
  `FixedStarPairLatitudeAspect`、
  `FixedStarPairLatitudeAspectSet` 与
  `fixed_star_pair_latitude_aspects`（位于 `qizheng_ephemeris`）；恒星
  取 `fixed_star_position` 的日期真黄道黄纬，本命锚点取十曜实际视黄纬
  （上升/中天按 0°）；同号（含任一为 0）平行取 `|β_star−β_point|`、
  严格异号反平行取 `|β_star+β_point|`，默认 1.2° 容许度、每对至多一条、
  按恒星/锚点与 first/second 枚举序；只判断黄纬平行/反平行，不判断
  黄经相位、赤纬、落宫或入相/出相；`orb_deg` 须非负有限、黄纬须有限
  且在 [-90,90]、缺曜/非有限上升/非有限时间/provider 失败报错；不需要
  真黄赤交角或 GAST；不修改 `Chart`、既有恒星 API、盘种、界面或 LAP；
  真实 DE440s 测试覆盖 Regulus 合成平行/反平行、60×12 与 60×59/2 组
  默认 1.2°/0.5°/3.0° 独立重算及错误路径；应用固定恒星赤纬/黄纬平行
  反平行（含恒星之间）视图与只读 LAP 语义状态由 ADR-0404 接入（不改变
  视觉）；见
  [ADR-0279](docs/adr/0279-western-fixed-star-latitude-aspects.md)；
- 已实现西洋尊贵评分与宫神星领域：新增 `DignityScore`、
  `DignityScoreSet`、`dignity_scores`、`SyzygyKind`、
  `PrenatalSyzygy`、`prenatal_syzygy`、`AlmutenPlaceKind`、
  `AlmutenPlace`、`AlmutenFigurisSet` 与 `almuten_figuris`；实现
  Lilly 尊贵评分、出生前朔望搜索，以及太阳、月亮、上升、福点、朔望
  五处宫神星；朔望采用月亮黄经；不要求宫头、其他五颗行星；不修改
  `Chart`、既有相位表、盘种或界面；Lilly 必然尊贵评分视图与只读 LAP
  语义状态由 ADR-0356 接入（不改变视觉）；不包含偶然尊贵、宫位/日主/
  时主、中天宫神星、特殊度或宫神星加重；见
  [ADR-0167](docs/adr/0167-western-dignity-scores-almuten.md)；
- 已实现西洋映点与赤纬领域：新增 `ChartPoint`（`MidpointAnchor` 的
  别名）、`AntiscionPosition`、`AntiscionSet`、
  `AntiscionContactOptions`、`AntiscionContact`、
  `AntiscionContactSet`、`DeclinationPosition`、`DeclinationSet`、
  `DeclinationAspectOptions`、`DeclinationAspect`、
  `DeclinationAspectSet`、`antiscion_longitude_deg`、
  `contra_antiscion_longitude_deg`、`antiscion_positions`、
  `antiscion_contacts`、`declination_deg`、`declination_positions`、
  `declination_aspects`、`chart_point_name`、`antiscion_kind_name` 与
  `declination_aspect_kind_name`；实现十二锚点的映点/对映点、直接接触、
  赤纬位置与平行/反平行；不调用星历、不修改 `Chart`、相位、盘种或
  界面；应用映点与对映点位置视图与只读 LAP 语义状态由 ADR-0370 接入
  （不改变视觉）；应用映点直接接触视图与只读 LAP 语义状态由 ADR-0371
  接入（不改变视觉）；应用赤纬位置视图与只读 LAP 语义状态由 ADR-0372
  接入（不改变视觉）；应用赤纬平行/反平行视图与只读 LAP 语义状态由
  ADR-0373 接入（不改变视觉）；不包含宫头映点、其他映点相位、接纳、
  特殊度、恒星赤纬等；见
  [ADR-0164](docs/adr/0164-western-antiscia-declination.md)；
- 已实现西洋宫头映点与对映点：新增 `HouseCuspAntiscion`、
  `HouseCuspAntiscionSet` 与 `house_cusp_antiscia(chart)`；按
  `Chart::houses.cusp_longitudes_deg` 十二宫头逐一求源黄经/星座、映点
  `(180°−λ) mod 360°` 与对映点 `(360°−λ) mod 360°` 的黄经/星座，并由
  `house_of_longitude` 判定落宫（`positions[i]` 对应第 i+1 宫头，
  `house` 1..12）；需要十二宫头有限且覆盖全部反射点，否则返回错误
  （未覆盖错误带宫号上下文）；不调用星历、不修改 `Chart`、相位、
  盘种或界面；应用宫头映点与对映点位置视图与只读 LAP 语义状态由
  ADR-0374 接入（不改变视觉）；不计算宫头与其他锚点接触或对反射点的
  其他相位；桩盘等宫十二宫头核对源/反射黄经、星座与独立等宫公式落宫，
  错误路径覆盖非有限宫头与未覆盖宫头；见
  [ADR-0271](docs/adr/0271-western-house-cusp-antiscia.md)；
- 已实现西洋映点/对映点相位：新增 `AntiscionAspectOptions`、
  `AntiscionAspect`、`AntiscionAspectSet` 与 `antiscion_aspects(chart,
  options)`；对 12 锚点的每个有序对 `(first, second)`（`first !=
  second`）与两种 `AntiscionKind`，以 `AspectOrbs` 求 `second` 与
  `first` 映点/对映点的最佳已启用相位（最小偏差、同差按 `AspectKind`
  顺序；默认五项主相位、次相位显式启用）；每 (first, second, kind) 至多
  一条，按 first、second、`AntiscionKind` 枚举序；选项非法、缺锚点或
  黄经非有限报错；只读十曜与上升/中天黄经、不要求宫头；不判断直接接触
  （`antiscion_contacts` 另供）、宫头映点相位或入相/出相；不调用星历、
  不修改 `Chart`、既有映点/赤纬 API、盘种、界面或 LAP；桩盘以独立相位
  表重算 12×11 有序对 × 2 类别的默认与自定义（半六合/半刑/补八分相各
  1°）结果，核对默认不启用次相位、启用后保留；错误路径负/非有限容许度
  与非有限锚点黄经；应用映点/对映点相位视图与只读 LAP 语义状态由
  ADR-0377 接入（不改变视觉）；见
  [ADR-0272](docs/adr/0272-western-antiscion-aspects.md)；
- 已实现西洋真太阳时：新增 `ApparentSolarTime` 与
  `apparent_solar_time` 标量/`Chart` 入口；视太阳赤经由
  `atan2(cos β sin λ cos ε − sin β sin ε, cos β cos λ)` 求，地方时角
  `H=normalize(GAST+东经−α)`，真太阳时 `hours=(12+H/15) mod 24`；
  `hour_angle_deg`∈[0,360)、`hours`∈[0,24)；黄纬须在 [-90,90]、真黄赤
  交角须在 (0,90)、输入有限；`Chart` 入口读取本命太阳视黄经/黄纬、
  `EarthOrientation::gast_deg`/`true_obliquity_deg` 与请求地点东经，
  恒星黄道盘（`ChartOptions::sidereal.enabled`）、缺太阳或非有限输入
  报错；不调用星历、不修改 `Chart`、既有时间/赤纬/映点 API、盘种、
  界面或 LAP；不含时区、夏令时、均时差、平均太阳时、城市库或页面；
  桩盘测试覆盖正午/晨/东经/带黄纬、Chart 入口、恒星盘拒绝、缺太阳与
  各类非法输入；见
  [ADR-0273](docs/adr/0273-western-apparent-solar-time.md)；
- 已实现西洋平太阳时与均时差：新增 `MeanSolarTime`、
  `EquationOfTime` 与 `mean_solar_time`/`equation_of_time` 标量/`Chart`
  入口；平太阳时把 UT1 视作格林尼治平太阳时，
  `ut1_hours=frac(jd_ut1+0.5)*24`、`hours=(ut1_hours+东经/15) mod 24`，
  `Chart` 入口读 `ChartRequest::jd_ut1` 与请求地点东经；均时差为真太阳时
  − 平太阳时，差值按 24 小时取主值并归一到 (−12,12]（−12 取 +12），
  `hours`/`degrees=hours*15`/`minutes=hours*60`；`equation_of_time(chart)`
  先调 `apparent_solar_time(chart)` 与 `mean_solar_time(chart)`，恒星黄道
  盘或非法太阳/GAST/交角/经度传播错误；输入须有限；不调用星历、不修改
  `Chart`、既有真太阳时/赤纬/映点 API、盘种、界面或 LAP；不含时区、
  夏令时、民用日期、城市库或页面；桩盘测试覆盖平太阳时正午/东经/跨日
  回绕、均时差零/负/回绕/−12 取 +12、Chart 接线（`earth_orientation`
  构盘）与标量/Chart 非有限输入和恒星盘拒绝；应用真太阳时/平太阳时/
  均时差视图与只读 LAP 语义状态由 ADR-0405 接入（不改变视觉）；见
  [ADR-0274](docs/adr/0274-western-mean-solar-time-equation-of-time.md)；
- 已实现西洋宫头映点/对映点相位：新增
  `HouseCuspAntiscionAspectOptions`、
  `HouseCuspAntiscionAspect`、
  `HouseCuspAntiscionAspectSet` 与
  `house_cusp_antiscion_aspects(chart, options)`；对十二宫头（1..12）×
  十二锚点（十曜、上升、中天）× 两种 `AntiscionKind`，以 `AspectOrbs`
  求锚点与宫头映点/对映点的最佳已启用相位（最小偏差、同差按
  `AspectKind` 顺序；默认五项主相位、次相位可显式启用）；每 (house,
  point, kind) 至多一条，按 house、point、`AntiscionKind` 枚举序；需要
  十二宫头与十二锚点黄经有限；选项非法、宫头非有限或锚点缺失/非有限
  报错；只读宫头与锚点黄经；不判断宫头映点彼此相位、宫头与锚点直接
  相位或入相/出相；不调用星历、不修改 `Chart`、既有映点/赤纬 API、
  盘种、界面或 LAP；桩盘以独立相位表重算 12×12×2 组默认与自定义
  （半六合/半刑/补八分相各 1°）结果；错误路径覆盖负/非有限容许度、
  非有限宫头与非有限锚点；应用宫头映点/对映点相位视图与只读 LAP
  语义状态由 ADR-0378 接入（不改变视觉）；见
  [ADR-0275](docs/adr/0275-western-house-cusp-antiscion-aspects.md)；
- 已实现西洋宫头赤纬与宫头赤纬相位：新增 `HouseCuspDeclination`、
  `HouseCuspDeclinationSet`、`house_cusp_declinations(chart)`、
  `HouseCuspDeclinationAspectOptions`、
  `HouseCuspDeclinationAspect`、
  `HouseCuspDeclinationAspectSet` 与
  `house_cusp_declination_aspects(chart, options)`；宫头黄纬按 0°、黄经
  归一到 [0,360) 并按 `Chart::orientation.true_obliquity_deg` 求赤纬；
  宫头与十二锚点（十曜、上升、中天）按同号（含 0）平行取
  |宫头−锚点|、严格异号反平行取 |宫头+锚点|，默认 1.2° 容许度可覆盖，
  每 (house, point) 至多一条，结果按 house、point 枚举序；错误路径覆盖
  负/非有限容许度、非有限宫头黄经、非法真黄赤交角与非有限锚点；
  不调用星历、不修改 `Chart`、既有映点/赤纬 API、界面或 LAP；桩盘测试
  重算十二宫头赤纬与 12×12 组默认 1.2°、0.25°、3.0° 结果，并核对宫头
  1 对太阳与宫头 4 对上升的平行；应用宫头赤纬位置视图与只读 LAP 语义
  状态由 ADR-0375 接入（不改变视觉）；应用宫头赤纬相位视图与只读 LAP
  语义状态由 ADR-0376 接入（不改变视觉）；见
  [ADR-0276](docs/adr/0276-western-house-cusp-declination.md)；
- 已实现西洋福点：`western::part_of_fortune(const Chart&)` 按日生
  上升+月−日、夜生上升+日−月求福点，日夜按太阳几何高度判定；校验日月
  位置、真黄赤交角、GAST、地点与上升点；测试见 `qizheng.western`；
- 已实现应用西文福点：`WesternViewModel` 构造时计算并格式化主盘福点，
  左栏“盘面”块新增“福点”行，圆盘以强调色“福”标记加入主盘星曜的
  标签避让；单轮与双轮共用；双轮另由 ADR-0065 保存流年自身、关系第二盘
  与推运本命福点；
- 已实现西洋返照时刻：`western::ReturnBody`/`ReturnMoment` 与
  `find_return` 查找太阳/太阴视黄经回到本命黄经的最近时刻
  （目标 ±≤30 天，0.25 天采样+二分）；真实 DE440s 与桩 provider
  测试通过；
- 已实现应用太阳/太阴返照：盘种菜单扩为四项；输入面板新增第六字段
  `return_target`（空=下一返照，非空=目标±30 天），高度 548；视图模型
  `make_western_return_view_model` 生成返照盘与“返照”信息行；
  `civil_from_ut1_jd` 用于显示 UT1 时间；详见下面项目记忆；
- 已实现西洋流年叠盘领域：`TransitOptions`/`TransitBodyPosition`/
  `TransitAspect`/`TransitChart` 与 `build_transit_chart`；在已建本命盘上
  叠加流年 TDB 时刻的十曜位置、±0.5 天速度/逆行、本命宫位与流年→本命
  主要相位；详见下面项目记忆；
- 已实现西洋流年相位范围搜索领域：`TransitSearchOptions`/
  `TransitAspectEvent` 与 `find_transit_aspects`；在 `[start,end]` 内对
  单个流年星体搜索相对本命十曜的精确相位命中时刻（默认五项主要相位：
  合/冲各一目标，六合/刑/拱各两个带符号目标；`aspect_orbs` 为次相位
  赋值后一并加入），含逆行多次过境、起止边界与区间二分；
  `step_days` 默认 0.5 天（须 ≤1 天）、`max_events` 默认 1024；桩与真实
  DE440s 测试；应用层面板由 ADR-0054 接入；详见下面项目记忆；
- 已实现应用西洋流年双轮盘：盘种菜单固定六项中的“流年”（LAP/CLI 标识
  `transit`）；输入面板现为 540×672、十个字段、六个步进按钮与三个干支选择按钮，流年/推运共享“目标时刻”
  为第十个文本字段（空=星盘时刻）；视图模型 `make_western_transit_view_model`
  生成流年视图，页面为内圈本命、外圈流年双轮与中心流年→本命相位；后续
  ADR-0051 加入流年自身角度/宫位与星体间相位；真实 LAP/快照验证；详见
  下面项目记忆；
- 已实现应用流年自身角度/宫位与流年星体间相位：以目标时刻 TDB/UT1/TT、
  本命地点与宫制重建流年自身 `Chart`；`WesternViewModel` 增加
  `transit_own_ascendant`/`midheaven`、`transit_own_houses`（12 宫头）、
  `transit_own_body_houses` 与 `transit_own_aspects`；`transit_rows` 追加
  “流年上升/流年中天”；页面左宫头表改为“宫/本命/流年”三列、流年十曜
  宫位列显示“本命/流年宫”、相位表合并跨盘与流年自身（标题“跨盘 N ·
  自身 M”，自身行“流→流”）；中心仍只画跨盘相位；`qizheng.app` 与真实
  LAP/截图验证；详见下面项目记忆；
- 已实现西洋次限推运时间键：`SecondaryProgressionOptions`/
  `SecondaryProgressionMoment`/`secondary_progression_moment`；默认
  1 天 = 1 回归年（365.2422 天），把目标 TDB 映射为推进 TDB；默认拒绝
  目标早于本命，`allow_converse=true` 支持逆向（负年龄与提前推进 TDB，
  ADR-0044）；真实 DE440s 以 30 年目标重建推运盘验证；
- 已实现西洋三限推运时间键（T I）：`TertiaryProgressionOptions`/
  `TertiaryProgressionMoment`/`tertiary_progression_moment`；默认
  1 天 = 1 回归月（27.321582 天），以 `days_per_month`/`month_days`
  显式覆盖月长与推进率；默认拒绝目标早于本命，`allow_converse=true`
  支持逆向（负月数与提前推进 TDB）；只做时间键，不生成星盘；不修改
  次限、`Chart`、盘种、界面或 LAP；见
  [ADR-0175](docs/adr/0175-western-tertiary-progression-time-key.md)；
- 已实现西洋三限推运相位范围搜索领域：
  `TertiaryProgressionSearchOptions`/`TertiaryProgressionAspectEvent`/
  `find_tertiary_progression_aspects`；先用 T I 时间键把目标范围映射为
  推进范围，再按换算后的推进步长复用 `find_transit_aspects` 求精确相位
  并反算目标日期/年龄月数；支持自定义月长/推进率与逆向；真实 DE440s
  测试（默认/自定义推进率、逆向与错误路径）；不修改次限搜索、`Chart`、
  盘种、应用界面、LAP 或截图；见
  [ADR-0189](docs/adr/0189-western-tertiary-progression-range-search.md)；
- 已实现西洋次限/三限推运盘领域构建（ADR-0193，位于
  `qizheng_ephemeris`）：新增
  `include/qizheng/western_progressions.hpp`、
  `SecondaryProgressionChart`/`TertiaryProgressionChart`、
  `build_secondary_progression_chart`/`build_tertiary_progression_chart`；
  先用既有时间键求推进 TDB；零岁沿用本命 UT1/TT、其他由推进 TDB 反算
  UT1/TT；以推进时刻、本命地点与 `ChartOptions` 调用 `build_chart` 重算
  完整星盘；结果保存 `moment` 与 `chart`；不修改时间键、`Chart`、界面或
  LAP；真实 DE440s 测试（零岁、推进、逆向、自定义推进率、直建星盘
  对照、错误路径）；见
  [ADR-0193](docs/adr/0193-western-progression-charts.md)；
- 已实现西洋 T II/minor 推运时间键与推运盘：新增
  `TertiaryIIProgressionOptions`、`TertiaryIIProgressionMoment`、
  `tertiary_ii_progression_moment`（核心库时间键）与
  `TertiaryIIProgressionChart`、
  `build_tertiary_ii_progression_chart`（`qizheng_ephemeris`）；
  默认 `month_days = 29.530588`（朔望月）、`year_days = 365.2422`
  （回归年），`age_years = (target - natal) / year_days`、
  `progressed = natal + age_years * month_days`；可用恒星月/恒星年或
  自定义月长、年长覆盖，默认拒绝目标早于本命，`allow_converse=true`
  支持逆向；推运盘零岁沿用本命 UT1/TT，其余反算 UT1/TT，并以推进时刻、
  本命地点与 `ChartOptions` 调用 `build_chart`；不修改既有 T I、次限、
  `Chart`、盘种、界面或 LAP；该里程碑不包含 T II 相位范围搜索（后续由
  ADR-0204 提供）、应用三限盘或页面；应用三限 T II/minor 视图与只读 LAP
  语义状态由 ADR-0407 接入（不改变视觉）；桩与真实 DE440s 测试覆盖时间键、
  零岁、逆向、自定义月长、
  完整盘对照与错误路径；见
  [ADR-0203](docs/adr/0203-western-tertiary-ii-minor-progressions.md)；
- 已实现西洋 T II/minor 推运相位范围搜索：新增
  `TertiaryIIProgressionSearchOptions`、
  `TertiaryIIProgressionAspectEvent` 与
  `find_tertiary_ii_progression_aspects`；先用 T II/minor 时间键把目标
  范围映射为推进 TDB 范围，按 `sample_days * month_days / year_days`
  换算推进采样步长，再复用 `find_transit_aspects` 求单个推运星体对本命
  十曜的精确相位，最后反算目标日期与年龄年数；默认只搜索主要相位，
  可显式启用次相位，支持自定义月长/年长与逆向；仅支持十曜推运体，
  不按容许度截断，不包含推运星体之间的相位或自身宫位/角度；不修改
  T I/次限/相位、`Chart`、盘种、应用界面或 LAP；桩与真实 DE440s 测试
  覆盖默认/自定义/逆向、范围排序、时间键反算、推进黄经与错误路径；见
  [ADR-0204](docs/adr/0204-western-tertiary-ii-progression-range-search.md)；
- 已实现西洋龙首盘与泛音盘领域构建（ADR-0194）：新增
  `DraconicChart`/`build_draconic_chart`、
  `HarmonicChartOptions`/`HarmonicPoint`/`HarmonicAspect`/
  `HarmonicChart`/`build_harmonic_chart`；龙首盘按
  `provider.lunar_points` 的真/平北交点整体平移十曜、上升/中天与十二
  宫头，保留黄纬/速度/逆行/落宫/相位/request/orientation；泛音盘变换
  十曜+上升+中天十二锚点（谐波 1..360）并按 `AspectOrbs` 重算相位，
  不使用宫头；不修改 `Chart`、界面或 LAP；应用龙首盘视图与只读 LAP
  语义状态由 ADR-0388 接入（不改变视觉）；应用泛音盘视图与只读 LAP
  语义状态由 ADR-0389 接入（不改变视觉）；桩与真实 DE440s 测试；见
  [ADR-0194](docs/adr/0194-western-draconic-harmonic-charts.md)；
- 已实现西洋次限推运相位范围搜索领域：`ProgressionSearchOptions`/
  `ProgressionAspectEvent`/`find_progression_aspects`；先用次限时间键
  把目标范围映射为推进范围，再按换算后的推进步长复用
  `find_transit_aspects` 求精确相位并反算目标日期/年龄；支持逆向与
  自定义推进率，桩与真实 DE440s 测试通过；应用层面板由 ADR-0069 接入；
  详见下面
  项目记忆；
- 已实现西洋太阳弧角方向领域：`SolarArcOptions`/`SolarArcBodyPosition`/
  `SolarArcAspect`/`SolarArcChart` 与 `build_solar_arc_chart`；按次限压缩
  率求推进 TDB 后取推进太阳−本命太阳为太阳弧，方向十曜统一前进该弧并按
  本命宫头落宫，列出方向十曜→本命十曜 10×10 相位；不含方向自身速度/
  宫头/角度或方向星体间相位（日期搜索由下条单独实现）；桩与真实 DE440s
  测试通过；应用
  页面由 ADR-0048 接入；详见下面项目记忆；
- 已实现西洋太阳弧相位范围搜索领域：`SolarArcSearchOptions`/
  `SolarArcAspectEvent`/`find_solar_arc_aspects`；固定方向星体后，把
  `natal_i ± aspect − natal_k` 换算为推进太阳目标，合成盘后复用
  `find_transit_aspects` 求时刻，再反算目标日期/年龄/太阳弧/方向黄经；
  支持太阳、月亮等方向体与自定义压缩率，目标不得早于本命；桩与真实
  DE440s 测试通过；应用层面板由 ADR-0071 接入；详见下面项目记忆；
- 已实现应用西洋太阳弧角：盘种菜单扩为九项（太阳弧角，LAP/CLI 标识
  `solar-arc`）；视图模型 `make_western_solar_arc_view_model` 直接调用
  `build_solar_arc_chart`，以本命 `Chart` 为容器（内圈本命、宫位/角度
  取本命盘），`solar_arc_bodies` 为方向十曜（速度“—”）、
  `solar_arc_aspects`/`solar_arc_lines` 为方向→本命相位、`solar_arc_rows`
  为本命/目标/推进/年龄/太阳弧/留空说明；页面复用双轮布局但标题为
  “太阳弧角/太阳弧方向 · 宫制”，左栏“本命盘面/本命十二宫宫头/说明/太阳弧”，
  中心线为方向→本命相位；目标留空取星盘时刻（弧 0），目标早于本命时
  该盘不可用；`qizheng.app` 当时核对九项菜单、空目标/显式目标/领域对照与
  非法目标失败；真实 LAP 核对当时九项菜单、`state.solar_arc`、目标时刻、
  不可用边界与页面截图；
- 已实现应用西洋比较盘：盘种菜单扩为十项并追加“比较盘”（LAP/CLI 标识
  `comparison`）；`WesternComparisonViewModel` 保存两张独立本命
  `WesternViewModel`、四行时间/角度摘要与页脚；页面为 1640×900 的左右
  并排双轮（各自完整本命盘，半径 235、中心 x=420/1230、y=330），各列
  本盘 UT1/地点、上升/中天/宫制、十曜表、盘内相位文本表与福点；不计算
  跨盘相位、互落宫位或组合中点；第二盘沿用现有输入面板；`qizheng.app`
  核对双盘独立性、四行摘要与第十项菜单；真实 LAP 核对菜单切换、
  `state.comparison`/`state.comparison_aspects`、第二盘提交/清空重建与
  截图；详见下面项目记忆；
- 已实现应用西洋次限推运单轮盘（后由 ADR-0049 扩为双轮）：盘种菜单扩为
  六项（推运，LAP/CLI 标识 `progression`）；共享目标时刻在推运盘作目标
  日期；视图模型 `make_western_progression_view_model` 以次限时间键重建
  推运盘，生成本命/目标/推运/年龄/说明信息行；应用以 `allow_converse=true`
  支持目标早于本命的逆向次限推运（负年龄显示“（逆向）”，ADR-0044）；
  详见下面项目记忆；
- 已实现应用推运双轮与推运→本命相位：`WesternViewModel` 增加
  `progression_natal_bodies`（内圈本命）、`progression_cross_aspects` 与
  `progression_lines`；`make_western_progression_view_model` 另建本命视图
  并调用 `build_relationship_chart`（推运盘为 base、本命盘为 partner）取
  推运→本命跨盘相位，跨盘行以“推”开头；页面宫头/角度仍取推运盘（保持
  次限单轮语义），圆盘增内圈本命与外圈推运，中心同时画推运自身与推运→
  本命相位；右侧“推运相位”合并列出自身与跨盘（标题“自身 N · 跨盘 M”），
  超过 48 条改三列；`qizheng.app` 核对空/显式目标的内圈与跨盘相位/连线
  对照领域，真实 LAP 核对顺向/逆向双轮页与推运信息行；详见下面项目记忆；
- 已实现应用推运日期范围搜索：推运页顶部“推运搜索”复用流年搜索面板，
  `make_progression_search_result` 调用 `find_progression_aspects`
  （启用逆向次限），结果摘要以“推运”开头、行以“推”与年龄标记；
  `TransitSearchCurrent::mode` 隔离搜索模式的结果/预填，LAP 新增
  `state.transit_search_mode` 并保留 `transit_search.*` 历史 ID；真实
  LAP 验证 5 条推运事件与截图；详见下面项目记忆；
- 已实现应用太阳弧日期范围搜索：太阳弧页顶部“太阳弧搜索”复用同一
  面板；`make_solar_arc_search_result` 调用 `find_solar_arc_aspects`，
  摘要以“太阳弧”开头、行以“弧”与太阳弧度数标记；搜索模式枚举扩为
  流年/推运/太阳弧，结果、预填与分页按模式隔离；真实 LAP 搜索 5 条、
  重拍太阳弧页并新增太阳弧搜索截图；详见下面项目记忆；
- 已实现七政小限：`small_limit_palace(life_palace, age)` 以命宫为
  1 岁、按黄道宫支每岁移一宫；无效命宫或年龄小于 1 返回空值；
  `ChartViewModel::flow_small_limit` 仅在流年虚岁有效时生成
  “小限 宫支”，左栏命身块末行与圆心起限行显示“起限 X 岁 ·
  小限 宫支”，圆心仍为五行、圆盘环不变；LAP 新增
  `state.flow_small_limit`；领域/应用测试、
  真实 LAP 与流年虚岁截图核对通过；详见下面项目记忆；
- 已实现七政流年十二神煞环：流年虚岁有效时，以流年干支与本命月支、
  时支调用 `shensha()`，选太岁、太阳、丧门、太阴、官符、死符、岁破、
  龙德、白虎、天德、吊客、病符十二项，生成按宫支索引的
  `flow_shensha_labels`；盘圈在星格环与大限环之间新增强调色流年
  神煞环，LAP 新增 `state.flow_shensha`；未选流年时原环层与截图不变；
  详见下面项目记忆；
- 已实现七政流年驾后七神煞：按《星学大成》卷三“总论驾后神煞歌”，以
  流年支补入红鸾、天喜、血刃、浮沉、解神、天哭、披头，生成
  `flow_after_shensha_labels`；与驾前十二同环并按宫弧单行排布，LAP
  新增 `state.flow_after_shensha`；详见下面项目记忆；
- 已实现七政流年神煞补全年支类：GoodStar 年支神煞表 70 张按落宫向量
  归并为 36 类，既有驾前十二/驾后七 19 个标签覆盖 17 类；本轮为其余
  19 类各取一个代表（地解、咸池、的杀、孤辰、寡宿、大杀、三刑、黄幡、
  豹尾、驿马、六害、华盖、劫杀、灾杀、天杀、地杀、亡神、将星、板鞍），
  生成 `flow_extra_shensha_labels`，流年环共 38 个标签；LAP 新增
  `state.flow_extra_shensha`；详见下面项目记忆；
- 已实现七政流年神煞年干/甲子类六项：按 GoodStar 表补入天厨、禄勋、
  羊刃、游奕、擎天、天乙（对应 Java now 名单中的天厨、禄勋、阳刃、
  游奕、擎天、天贵），生成 `flow_aux_shensha_labels`，流年环合计 44 个
  标签；LAP 新增 `state.flow_aux_shensha`；详见下面项目记忆；
- 已实现西洋关系盘（合盘）领域：`RelationshipOptions`/
  `RelationshipBodyPosition`/`RelationshipAspect`/`RelationshipChart` 与
  `build_relationship_chart(base, partner, options)`；由两张已建本命盘给出
  双方互落对方宫位（`other_house`）与 base→partner 跨盘主要相位；不调用
  星历、不含各自盘内相位、组合中点盘或比较盘；桩与真实 DE440s 测试
  通过；应用双轮关系盘页已由 ADR-0039 接入（复用第二盘输入面板）；
- 已实现西洋组合中点盘（composite）领域：`CompositeOptions`/
  `CompositeBodyPosition`/`CompositeChart` 与
  `build_composite_chart(base, partner, options)`；星体/宫头取较短弧中点，
  默认中点宫头法（双方宫头解缠、逐宫平均、按合成中天 180° 对齐），合成
  星体宫位按合成宫头，内部相位沿用 `AspectOrbs`；默认中点宫头法，
  参考地点宫头法由 ADR-0040 实现（`reference_place` 显式给出参考地点与
  宫制，合成中天反推地方恒星时后调用 `angles`/`house_cusps`，真黄赤交角取
  第二盘；`angles` 保留参考地点实际上升与合成中天）；不调用星历、不计算
  速度/逆行；桩与真实 DE440s 测试通过；
- 已实现应用西洋组合盘：盘种菜单扩为七项（组合盘，LAP/CLI 标识
  `composite`）；第二盘由 `--partner-utc`/`--partner-ut1`（或成对的
  `--partner-jd-tdb`/`--partner-jd-ut1`）与 `--partner-latitude`/
  `--partner-longitude` 启动选项提供，未给出的时间/坐标取第一盘；
  `make_western_composite_view_model` 建两盘后调用
  `build_composite_chart`，把合成结果写入单轮视图并生成两盘 UT1/地点
  信息行，速度显示“—”；页面复用单轮布局（组合盘面/组合十曜/组合相位），
  面板提交只更新第一盘并重建组合盘（未覆盖的第二盘字段随第一盘变化）；
  LAP 增加 `chart_menu.composite`、`state.composite`；真实菜单/面板/快照
  验证；参考地点宫头法由 ADR-0041 接入应用（“参考地点”面板）；
- 已实现应用第二盘输入面板：顶部“第二盘”按钮打开固定 540×310 面板
  （第二盘时刻 + UTC/UT1、第二盘经纬度、应用/取消）；留空沿用第一盘、
  清空恢复沿用，显式覆盖值独立保存；`PartnerSettings` 保存民用时/成对
  JD/纬度/经度覆盖，未覆盖字段取当前第一盘值；第二盘面板提交同时重建
  组合盘与关系盘并更新 `state.composite`/`state.relationship`，非法输入
  显示“第二盘…”错误并保持面板；JD 覆盖在面板中时刻为空、留空应用保持
  该 JD，填写民用时才覆盖；ADR-0043 增加“沿用第一盘时刻”按钮，点击即
  清除时间覆盖并恢复跟随第一盘（保留坐标覆盖与面板）；LAP 增加
  `topbar.partner`、`partner_input.*`、`partner_input.clear_jd`、
  `state.partner_*`；`qizheng.app` 与真实 LAP/快照验证；第一盘面板为
  540×672、十个字段、六个步进按钮与三个干支选择按钮；
- 已实现应用西洋关系盘：盘种菜单扩为八项（关系盘，LAP/CLI 标识
  `relationship`）；新增 `make_western_relationship_view_model`：第一盘
  `Chart` 为内圈/宫头容器，`relationship_bodies` 为第二盘外圈十曜，
  `relationship_table` 为双方互落对方宫位表，`relationship_aspects`/
  `relationship_lines` 为第一盘→第二盘跨盘相位，`relationship_rows` 为
  两盘 UT1/地点/说明五行；页面为双轮关系页（关系盘面/第一盘十二宫宫头/
  说明/关系，右侧关系十曜/跨盘相位），中心画跨盘相位，零长度不画线；
  第二盘面板与启动参数同时服务组合盘/关系盘；修改第二盘面板或第一盘
  提交同时重建组合盘与关系盘（第一盘提交仍重建其余既有视图）；LAP 增加
  `chart_menu.relationship`（第 8 项）与 `state.relationship`；`qizheng.app`
  核对关系盘视图五行/互落宫位/跨盘相位/非法第二盘与八项菜单；真实 LAP
  核对菜单切换、第二盘面板更新两页、清空第二盘时间后跟随第一盘与快照；
  八盘种菜单重拍；关系盘双盘宫头/升中并列由 ADR-0042 接入，圆盘叠加
  第二盘宫头由 ADR-0046 接入；跨盘相位筛选由 ADR-0095 接入（顶部
  “相位筛选”按钮、540×310 面板、相位分组与单星体，筛选跨盘相位表/连线，
  互落宫位与两盘升中/宫头不变）；
- 下一步（尚未实现）：参考地点
  的城市库/可搜索地点列表（取两盘地点预设由 ADR-0045 实现）；主限
  搜索；再按 ADR-0016 继续主限等西洋进阶盘种；同时流年星与
  行限、输入完善；
  星盘时刻与四柱用时仍为独立输入，统一到带时区/夏令时/真太阳时的单一
  本地出生时间也是后续工作。
- 构建依赖 tyme4cpp CMake 包（≥ 1.5.0，含 `tyme::time`、本地时区/夏令时规则与 IANA TZif 读取）；本地通过
  `CMAKE_PREFIX_PATH` 指向其安装前缀；
  应用还依赖 libliui 的 agency/agency_host/canvas_agency、nlohmann_json 与
  xkbcommon（均只进入应用构建）；
- 本地有数据时默认 `ctest` 为 19/19 通过；无数据时两个 JPL 依赖测试按 77 跳过；
  开启 `QIZHENG_BUILD_APP` 后为 20/20，应用构建 `-Wall -Wextra -Wpedantic`
  零警告；
- 第三方功能缺口对照（仅调研，不复制其实现）见
  [docs/THIRD-PARTY-GAP.md](docs/THIRD-PARTY-GAP.md)：按第三方 25 个西洋
  功能域，qizheng 为 8 个完整、17 个部分、0 个缺；七政 12 块为 12 有、
  0 部分、0 缺；Java 端盘面/交互差异另列。三家的算法、数据模型、精度
  口径与输出 schema 与本仓库完全不同；我们按新架构自研，只取功能清单，
  不以其算法/数值/schema 为复现或验收目标。原建议顺序是先补宫制、相位/
  容许度、交点/莉莉丝与输入时区，再做无需新星历的古典与时间术，最后做
  需新数据/大盘种的恒星环/页面、小行星、ACG 城市/地图/页面与主限其他形式；宫制、相位/容许度、
  交点/莉莉丝/近地点（含真莉莉丝）、七点、独立中点表（应用中点表视图与只读 LAP 语义状态见 ADR-0390）、中点相位（应用中点相位视图与只读 LAP 语义状态见 ADR-0391）、显式对点独立相位、90°盘/中点树（应用 90°盘与中点树视图与只读 LAP 语义状态见 ADR-0396）、45°/22.5°折叠盘（应用 45°/22.5°折叠盘视图与只读 LAP 语义状态见 ADR-0397）、法达（含 AB 比例子周期）、小限年度/月度/日度（十二/十三等分）与太阳返照年/30°月/等分十二月/十三月、
  黄道释放 L1..L4、自动起运、峰值/角宫分级与任意黄经起运、希腊十年 L1..L4（含比例再分与起算规则推导）、相位格局（含摇篮、大六合、六合链、小三角、楔形、回旋镖 Yod、雷神之锤）、太阳出没/行星时（星历目标；应用视图与只读 LAP 语义状态见 ADR-0336）、
  月相时刻（应用视图与只读 LAP 语义状态见 ADR-0337）、月相照明（领域层，ADR-0409；应用视图与只读 LAP 语义状态见 ADR-0410）、月食几何（领域层，ADR-0411；影锥模型选项见 ADR-0422；应用视图与只读 LAP 语义状态见 ADR-0412；Danjon 对照视图见 ADR-0425）、月食接触时刻（领域层，ADR-0413；应用视图与只读 LAP 语义状态见 ADR-0414）、日食几何（领域层，ADR-0417；全局接触见 ADR-0423；应用视图与只读 LAP 语义状态见 ADR-0418；全局接触应用视图见 ADR-0424）、月食地点可见性（领域层，ADR-0419，位于 `qizheng_ephemeris`；应用视图与只读 LAP 语义状态见 ADR-0421）、日食本地见食（领域层，ADR-0420，位于 `qizheng_ephemeris`；应用视图与只读 LAP 语义状态见 ADR-0421）、星体升落与中天（星历目标；应用视图与只读 LAP 语义状态见 ADR-0338）、三限推运 T I/T II/minor 时间键与 T I/T II 相位范围搜索（领域层）、次限/三限/T II 推运盘构建（星历目标）、龙首盘与泛音盘（领域层；应用视图与只读 LAP 语义状态见 ADR-0388、ADR-0389）、
  重置盘（应用视图与只读 LAP 语义状态见 ADR-0402）、戴维森时空盘（应用视图与只读 LAP 语义状态见 ADR-0400）与马盘（应用视图与只读 LAP 语义状态见 ADR-0401）、
  古典尊贵、特殊度数、太阳附近状态、月空亡（传统/现代范围、Lilly 容许度与分离/半容许度变体）、喜乐宫与昼夜宗派（应用行星喜乐宫视图与只读 LAP 语义状态见 ADR-0355）、宗派半球与 hayz、行星黄经相位（oriental/occidental）、偶然尊贵基础评分与扩展、偶然尊贵星历扩展（节点与固定恒星）、星历层尊贵合计（必然/互容/星历偶然）、尊贵合计（必然/互容/偶然）、评分与宫神星、宫神星扩展（任意度数/中天/宫头）、接纳、定位星链、光线传递与收集、夹宫、光线围攻、吉星围合、al-Biruni 围合、al-Biruni 光线围困、围困干预、遏制、围攻虐待、映点与赤纬核心；固定恒星目录、视位置、盘点/恒星之间黄经相位与合相接触、每日升落/中天（星历目标）、占星地理线（领域层）、地方空间线（领域层）、Parans（领域层）、Parans 纬度带（与经度无关，领域层）、Parans 纬度带地点筛选（领域层）、辅助点（领域层）、恒星黄道 ayanamsa、Chart 恒星黄道化与 ChartOptions/build_chart 恒星模式（领域层）、主限十曜至四角点（in-mundo 与 in-zodiaco）与行星至行星 Placidus 比例半日弧（领域层）
  已在领域补齐，
  输入时区/城市库仍
  待做；
- 西洋宫制领域已支持 24 种：Placidus、整宫制、Porphyry、Equal、
  Alcabitius、Campanus、Regiomontanus（ADR-0155）、Koch、Equal(MC)、
  Morinus、Topocentric（ADR-0157）、Vehlow、Meridian（ADR-0241）、
  Pullen SD、Pullen SR（ADR-0242）、Sripati（ADR-0265）、
  Krusinski（ADR-0266）、Savard-A（ADR-0267）、
  Carter Poli-Equatorial（ADR-0268）、APC（ADR-0280）、
  Natural Gradient（ADR-0281）、Horizontal（ADR-0505）、
  Sunshine/Treindl（ADR-0514，需太阳视赤纬的五参重载；ADR-0515 已接入 build_chart 自动求太阳视赤纬；ADR-0516 已支持宫头入相/出相 provider 重载与固定恒星宫头相位）与
  Sunshine/Makransky（ADR-0517，Swiss 'i' 替代解）；
  应用输入面板的宫制选择器仍只有
  Placidus/整宫制（`--house-system` 已接受全部 24 种，ADR-0518）；更多少见
  宫制尚未实现；恒星黄道 ayanamsa 已有独立
  领域 API（ADR-0216、ADR-0430 用户自定义锚点，已由 ADR-0451 接入
  `SiderealOptions::anchor`/`build_chart`；应用自定义锚点视图、启动选项与
  只读 LAP 状态由 ADR-0452 接入，默认关闭），并已由 ADR-0231 的 `sidereal_chart` 将热带
  `Chart` 转为恒星盘（十曜、星座、速度、上升/中天与宫头；相位/落宫
  保留），并以 ADR-0232 的 `ChartOptions::sidereal` 接入 `build_chart`
  （默认热带）；星位定义动态 ayanamsa 由 ADR-0442 在星历层提供
  （`spica_ayanamsa_deg`/`spica_sidereal_chart`，Spica 定义，不改
  `ChartOptions::sidereal`）；通用恒星定义动态 ayanamsa 由 ADR-0448 提供
  （`star_ayanamsa_deg`/`star_sidereal_chart`，任意 `FixedStar` + 指定
  黄经，不改 `ChartOptions::sidereal`）；应用通用恒星定义参数化语义视图
  由 ADR-0449 接入，启动选项与只读 LAP 状态由 ADR-0450 接入（默认关闭）；
  应用 Spica 定义恒星黄道语义视图与只读 LAP
  `state.spica_sidereal_chart`/`state.spica_sidereal_chart_list` 由
  ADR-0443 接入（不改变视觉）；尚未接入盘种选择器或应用界面；
  其他 ayanamsa 体系仍未实现；
- 西洋相位领域已扩为 11 种（ADR-0156）：主相位五项始终启用，半六合/
  半刑/五分相/补八分相/补五分相/梅花相六项由默认空的
  `AspectOrbs` 可选字段启用；三类精确相位搜索选项可接收同一容许度
  配置，默认仍只搜索主相位。应用界面与 LAP 仍只使用主相位；入相/出相
  与按星体容许度已有独立 `phased_aspects`（ADR-0200，星体 moiety/sum）；
  按相位组合的容许度、orb 等级、按盘种覆写及 `Chart::aspects` 接入
  尚未实现；
- 西洋占星地理线已有独立领域 API（ADR-0201）：十曜在给定本命时刻的
  中天/天底/上升/下降线；按视黄经/黄纬与真黄赤交角求日期真赤道 RA/δ，
  MC/IC 为解析经度、AC/DC 按纬度采样与极圈截断，默认纬度上限 89°、
  步长 1°，固定 40 条线；地方空间线另由 ADR-0213 提供十曜在出生地的
  方位/高度与球面大圆（应用地方空间线视图与只读 LAP 语义状态由
  ADR-0331 接入，不改变视觉）；本命时刻 Parans 角线交点另由 ADR-0214
  提供（应用 Parans 视图与只读 LAP 语义状态由 ADR-0332 接入，不改变
  视觉），与经度无关的 Parans 纬度带由 ADR-0261 的
  `paran_latitude_bands` 提供
  （只读 RA/δ、不读 GAST、不返回经度；应用 Parans 纬度带与出生地筛选
  视图及只读 LAP 语义状态由 ADR-0333 接入，不改变视觉），Parans 纬度带
  出生地筛选由 ADR-0263 的 `paran_latitude_proximities` 提供（地点
  纬度差 <= 容差，默认 1°、边界包含）；不读取宫头、上升/中天、速度与相位，不调用星历、
  不修改 `Chart`；地点到地理线的最近距离另由 ADR-0253 的
  `astrocartography_proximities` 提供，本地成角时间窗由 ADR-0299 的
  `astrocartography_time_windows` 提供（十曜到四角的精确时刻与
  `orb_deg` 时间窗，需 `qizheng_ephemeris`；应用 ACG 本地成角时间窗
  视图与只读 LAP 语义状态由 ADR-0335 接入，不改变视觉）；尚未接入盘面；
  应用 ACG 视图
  与只读 LAP 语义状态由 ADR-0329 接入（`state.acg_lines`/
  `state.acg_proximities`，不改变视觉），仍不含
  城市库/名称、极区角点替代、地图底图或页面（通用地图投影另见
  ADR-0257；应用 ACG 地图投影视图与只读 LAP 语义状态由 ADR-0334 接入，
  不改变视觉）；
- 西洋主限已有独立领域 API（ADR-0202、ADR-0255、ADR-0264、ADR-0309、ADR-0310、ADR-0312、ADR-0313、ADR-0314、ADR-0315、ADR-0316、ADR-0317、ADR-0318、ADR-0321、ADR-0415、ADR-0426、ADR-0433、ADR-0434、ADR-0522、ADR-0523、ADR-0525、ADR-0526、ADR-0527、ADR-0528、ADR-0529、ADR-0530、ADR-0531、ADR-0539、ADR-0540、ADR-0541、ADR-0542、ADR-0543、ADR-0544、ADR-0545、ADR-0546、ADR-0547）：
  十曜至中天/天底/上升/下降的 in-mundo 与 in-zodiaco 直接/逆向弧；按
  RA/δ、斜升差、OA/OD 求四角点弧，默认 1°/年（Ptolemy 键）并可用
  Naibod 或自定义速率，`year_days` 默认 365.2422；时间键具名枚举
  `PrimaryDirectionTimeKey`（Ptolemy/Naibod/Cardan）与选项工厂见
  ADR-0455/ADR-0456；固定 40 条；
  `PrimaryDirectionFrame` 选择实际黄纬或黄道投影（黄纬视为 0）；另有
  行星至行星的 Placidus 比例半日弧（`primary_directions_between_bodies`，
  90 个有序对、正逆弧 [0,180]、支持 InMundo/InZodiaco）、黄道平行/
  反平行（`primary_directions_zodiacal_parallels`，等赤纬黄道点，每个
  有序对/类型至多两条、支持两种 frame）与十曜至十二宫头
  （`primary_directions_to_house_cusps`，固定 120 条；四角沿用角点法、
  八个非角宫头读取宫头黄经按比例半日弧）、Placidian rapt parallel
  （`primary_directions_rapt_parallels`，90 个有序对、正逆弧）、
  Placidian mundane parallel（`primary_directions_mundane_parallels`，
  单动点、固定参照星，90 个有序对、正逆弧）、Placidian mundane
  contra-parallel（`primary_directions_mundane_contra_parallels`，子午圈
  同侧、地平线异侧且 MD/SA 相等，90 个有序对、正逆弧）、十曜至七赫尔墨斯点
  （`primary_directions_to_hermetic_lots`，方向点黄纬 0、固定 70 条、
  正逆弧）、十曜至四辅助点
  （`primary_directions_to_auxiliary_points`，宿命/反宿命/东升/西降，
  方向点黄纬 0、固定 40 条、正逆弧）、十曜至映点与对映点
  （`primary_directions_to_antiscia`，十曜自身映点/对映点，方向点黄纬 0、
  固定 200 条、正逆弧，含星体到自身映点/对映点）、十曜至十二宫头映点与
  对映点（`primary_directions_to_house_cusp_antiscia`，十二宫头 1..12 ×
  映点/对映点，方向点黄纬 0、固定 240 条、正逆弧）、十曜至六月球虚点
  （`primary_directions_to_lunar_points`，交点/莉莉丝/近地点，方向点
  黄纬 0、固定 60 条、正逆弧，需星历目标）、十曜至六十固定恒星
  （`primary_directions_to_fixed_stars`，最多 600 条、正逆弧，不可升落
  恒星跳过，需星历目标）、固定恒星至四角点
   （`primary_directions_from_fixed_stars`，最多 240 条、正逆弧，不可升落
  恒星跳过，需星历目标）、固定恒星之间
   （`primary_directions_between_fixed_stars`，最多 3540 条、正逆弧，不可
  升落恒星跳过，需星历目标）、固定恒星至十二宫头
   （`primary_directions_from_fixed_stars_to_house_cusps`，最多 720 条、
  正逆弧，不可升落恒星跳过，需星历目标）、固定恒星至七赫尔墨斯点
   （`primary_directions_from_fixed_stars_to_hermetic_lots`，最多 420 条、
  正逆弧，不可升落恒星跳过，需星历目标）、固定恒星至四辅助点
   （`primary_directions_from_fixed_stars_to_auxiliary_points`，最多 240
  条、正逆弧，不可升落恒星跳过，需星历目标）、固定恒星至本命中点
  （`primary_directions_from_fixed_stars_to_midpoints`，最多 7920 条、
  正逆弧，不可升落恒星跳过，需星历目标）、固定恒星至十曜映点与对映点
  （`primary_directions_from_fixed_stars_to_antiscia`，最多 1200 条、正逆弧，
  不可升落恒星跳过，需映点前提）、固定恒星至十二宫头映点与对映点
  （`primary_directions_from_fixed_stars_to_house_cusp_antiscia`，最多 1440 条、
  正逆弧，不可升落恒星跳过，需宫头映点前提）、固定恒星至六月球虚点
  （`primary_directions_from_fixed_stars_to_lunar_points`，最多 360 条、正逆弧，
  不可升落恒星跳过，需虚点前提）、十曜至本命中点
   （`primary_directions_to_midpoints`，66 对 × direct/opposite，方向点
  黄纬 0、固定 1320 条、正逆弧）与十曜至扩展中点
   （`primary_directions_to_extended_midpoints`，含七赫尔墨斯点的 19
  锚点 171 对 × direct/opposite，方向点黄纬 0、固定 3420 条、正逆弧，
  继承扩展中点表前提）、Regiomontanus 极球法星体间、十二宫头、七赫尔墨斯点、四辅助点、映点/对映点、宫头映点/对映点、月球虚点、本命中点、扩展中点、十曜至固定恒星、固定恒星至七赫尔墨斯点、固定恒星至四辅助点、固定恒星至映点/对映点、固定恒星至宫头映点/对映点、固定恒星至月球虚点、固定恒星至本命中点、固定恒星之间与固定恒星至十二宫头（带符号位置圈极与斜升坐标，星体间 90 个有序对、宫头 120 条、七点 70 条、四辅助点 40 条、映点/对映点 200 条、宫头映点/对映点 240 条、月球虚点 60 条、本命中点 1320 条、扩展中点 3420 条、固定恒星最多 600 条（跳过无定义恒星/星对）、固定恒星至七赫尔墨斯点最多 420 条（跳过无定义星对）、固定恒星至四辅助点最多 240 条（跳过无定义星对）、固定恒星至映点/对映点最多 1200 条（跳过无定义星对）、固定恒星至宫头映点/对映点最多 1440 条（跳过无定义星对）、固定恒星至月球虚点最多 360 条（跳过无定义星对）、固定恒星至本命中点最多 7920 条（跳过无定义星对）、固定恒星之间最多 3540 条（跳过无定义星对）、固定恒星至十二宫头最多 720 条（跳过无定义恒星/宫头），正逆弧 [0,360)、支持 InMundo/InZodiaco，ADR-0522/ADR-0523/ADR-0525/ADR-0526/ADR-0527/ADR-0528/ADR-0529/ADR-0530/ADR-0531/ADR-0539/ADR-0540/ADR-0541/ADR-0542/ADR-0543/ADR-0544/ADR-0545/ADR-0546/ADR-0547）；不读取宫头（十二宫头 API 除外）、
  上升/中天、速度、相位与 GMST，不调用星历、不修改 `Chart`；应用主限
  方向汇总与只读 LAP 语义状态由 ADR-0319 接入（不改变视觉；扩展中点后
  由 ADR-0327 追加、世界反平行后由 ADR-0416 追加、映点族后由 ADR-0427
  追加、宫头映点族后由 ADR-0434 追加、固定恒星方向族后由 ADR-0480 追加，
  共 24 族），主限页面
  未接入；除 ADR-0522/ADR-0523/ADR-0525/ADR-0526/ADR-0527/ADR-0528/ADR-0529/ADR-0530/ADR-0531/ADR-0539/ADR-0540/ADR-0541/ADR-0542/ADR-0543/ADR-0544/ADR-0545/ADR-0546/ADR-0547 的 Regiomontanus 极球法星体间、十二宫头、七赫尔墨斯点、四辅助点、映点/对映点、宫头映点/对映点、月球虚点、本命中点、扩展中点、十曜至固定恒星、固定恒星至七赫尔墨斯点、固定恒星至四辅助点、固定恒星至映点/对映点、固定恒星至宫头映点/对映点、固定恒星至月球虚点、固定恒星至本命中点、固定恒星之间与固定恒星至十二宫头外，不含其他半日弧体系、其他方向点
  （其他阿拉伯点等；十曜映点与对映点已由 ADR-0426、十二宫头映点与对映点
  已由 ADR-0433 接入）；
- 西洋交点、莉莉丝与近地点虚点领域已有独立 API（ADR-0158、ADR-0220）：
  显式选择真/平交点，返回北/南交点、平/真莉莉丝、平/真近地点的黄经、
  中心差分速度、逆行、星座与落宫；真莉莉丝由 DE440 月球状态求密切
  远地点；尚未接入 `Chart`、相位或盘面（应用交点与平/真莉莉丝视图与
  只读 LAP 语义状态由 ADR-0348 接入，不改变视觉；独立 API 可按调用方
  给定宫头计算落宫；六月球虚点已由 ADR-0316 作为主限方向点接入）；
  宿命点、反宿命点、东升点与西降点已新增独立 API
  （ADR-0215），应用辅助点视图与只读 LAP 语义状态由 ADR-0349 接入
  （不改变视觉），同样尚未接入 `Chart`、相位或盘面；凯龙与小行星
  等仍未实现；
- 西洋阿拉伯点已有独立领域 API：七赫尔墨斯点由 ADR-0159 提供（福点、
  精神点、爱欲点、必然点、勇气点、胜利点、复仇点，返回黄经/星座/落宫），
  自定义 Lot 公式由 ADR-0437 提供（三项公式 + 可选昼夜翻转，操作数为
  `ChartPoint` 或七赫尔墨斯点，可表达其他传统变体）；不进入 `Chart`、
  相位或现有宫位表/盘种视图；应用七赫尔墨斯点与自定义阿拉伯点语义视图
  及只读 LAP 状态由 ADR-0438 接入（不改变视觉；自定义点为固定福点公式），
  页面未接入；固定其他传统变体表与 177 项阿拉伯点全表未提供；
- 西洋独立中点表已新增独立 API（ADR-0160）：十曜、上升、中天共 66 对，
  返回较短弧中点与对点、星座/落宫；应用中点表视图与只读 LAP 语义状态
  已由 ADR-0390 接入（不改变视觉）；尚未接入 `Chart`、相位或盘面；
  含七赫尔墨斯点的 19 锚点 171 对扩展表由 ADR-0245 另行提供；
- 西洋含七赫尔墨斯点的扩展中点表已有独立领域 API（ADR-0245）：19 个
  锚点（十曜、上升、中天与七赫尔墨斯点）按 `first < second` 枚举 171 对，
  沿用较短弧中点与对点规则；需要 `hermetic_lots` 的输入；应用扩展中点表
  视图与只读 LAP 语义状态已由 ADR-0392 接入（不改变视觉）；尚未接入
  `Chart`、相位或盘面；不包含其他阿拉伯点、交点、虚点或中点相位
  搜索；
- 西洋扩展中点相位已有独立领域 API（ADR-0246）：以 19 个扩展锚点的
  171 个中点为被相位点，触发点为除组成锚点外的 17 个扩展锚点；五主
  相位共用 `orb_deg`（默认 1.5°），`include_opposite` 可选
  direct/opposite；需要 `hermetic_lots` 的输入；应用扩展中点相位视图与
  只读 LAP 语义状态已由 ADR-0393 接入（不改变视觉）；尚未接入 `Chart`、
  相位表或盘面；不包含中点间相位、宫头触发、次相位、按极向/星体
  设置容许度、入相/出相或相位搜索；
- 西洋中点与中点相位已有独立领域 API（ADR-0250）：12 锚点 66 个
  较短弧 direct 中点两两五主相位比较；`orb_deg` 默认 1.5°，默认包含
  共享组成锚点，`exclude_shared_anchors=true` 时排除；应用中点与中点相位
  视图与只读 LAP 语义状态已由 ADR-0394 接入（不改变视觉）；尚未进入
  `Chart`、相位表或盘面；不包含 19 锚点扩展中点对（另由 ADR-0252 提供）、
  opposite 极点独立行（改由 ADR-0254 的选项提供）、次相位或宫头/虚点
  锚点；
- 西洋扩展中点与中点相位已有独立领域 API（ADR-0252）：19 个扩展锚点
  （十曜、上升、中天与七赫尔墨斯点）的 171 个直接中点两两五主相位
  比较；复用 `MidpointToMidpointAspectOptions`（默认 1.5°、默认包含
  共享组成锚点，可排除）；需要 `hermetic_lots` 的输入；应用扩展中点与
  中点相位视图与只读 LAP 语义状态已由 ADR-0395 接入（不改变视觉）；
  尚未进入 `Chart`、相位表或盘面；不包含次相位或宫头/虚点/交点锚点；
- 中点间 opposite 极点已有独立选项（ADR-0254）：12 与 19 锚点两函数
  的 `MidpointToMidpointAspectOptions::include_opposite` 默认 false，
  开启时另列第一中点 direct 对第二中点 opposite 的独立相位，结果以
  `MidpointPole pole` 区分；默认结果不变；尚未进入 `Chart`、相位表、
  盘面或 LAP；
- 西洋扩展 90°盘与中点树已有独立领域 API（ADR-0247）：19 个扩展锚点
  的 90°盘位置、合/刑/冲硬相位接触与按焦点分组的中点树；复用
  `Dial90Options`（默认 1.0°）；需要 `hermetic_lots` 的输入；应用扩展
  90°盘与中点树视图与只读 LAP 语义状态已由 ADR-0398 接入（不改变视觉）；
  尚未进入 `Chart`、相位表或盘面；不包含 45°/22.5° 折叠盘、对点独立
  相位或中点间相位；
- 西洋扩展 45°/22.5°折叠盘已有独立领域 API（ADR-0248）：19 个扩展
  锚点的 45°/22.5° 盘面位置、盘面倍数数值接触与按焦点分组的中点树；
  复用 `MidpointDialKind` 与 `MidpointDialOptions`（默认 1.0°）；需要
  `hermetic_lots` 的输入；应用扩展 45°/22.5°折叠盘视图与只读 LAP 语义
  状态已由 ADR-0399 接入（不改变视觉）；尚未进入 `Chart`、相位表或
  盘面；不包含 360°/其他模数、对点独立相位或中点间相位；
- 西洋中点相位已有独立领域 API（ADR-0165、ADR-0211）：第三锚点对 66 个
  较短弧中点的五个主相位，默认 1.5° 且可覆盖；另有显式
  `include_opposite` 选项核对 opposite 对点独立相位，默认仍 direct-only；
  应用中点相位视图与只读 LAP 语义状态已由 ADR-0391 接入（不改变视觉）；
  尚未接入 `Chart`、相位表或盘面；不包含对点次相位、按极向分别
  设置容许度、中点与中点相位、宫头触发、次相位、按星体容许度或相位
  搜索；90°盘与中点树另见 ADR-0199，扩展 90°盘与中点树另见
  ADR-0247，45°/22.5°折叠盘另见 ADR-0210；
- 西洋法达已有独立领域 API（ADR-0161、ADR-0212、ADR-0251、ADR-0258、
  ADR-0260、ADR-0320、ADR-0428；应用视图见 ADR-0322）：七曜主周期、七等分子周期、
  昼/夜序、节点位置、
  是否含节点与 1/2 轮重复、显式 AB 比例子周期、默认关闭的节点主周期
  细分（经典七等分法从火星起循环；AB 比例法下按九位参与者 75 年加权），
  以及 `max_level` 1..6 的第三至第六层细分（Equal 七等分 / AB 九位
  比例，按同一规则逐层递归；`firdaria_at` 的 `deeper_subperiods` 返回
  第五、六层）；应用法达视图模型与只读 LAP 语义状态由
  ADR-0322 接入（`state.firdaria`/`state.firdaria_periods`，不改变
  视觉；第五、六层后由 ADR-0429 接入，`state.firdaria` 含第三至第六层），
  页面未接入；仍无第七层及以上细分；
- 西洋小限已有独立领域 API（ADR-0162、ADR-0168、ADR-0205、ADR-0209、
  ADR-0278、ADR-0282、ADR-0302、ADR-0308；应用视图见 ADR-0323）：
  年度/月度/每月份十二或十三等分日度、
  每等分日再等分的十二/十三等分时度、可选起点、顺/逆方向，以及独立的
  太阳返照年/太阳 30° 月（月制可选太阳 30° 推进或实际返照年等分
  十二月/十三月）、固定月长（28 天）连续
  月与固定日长（一日一宫）连续日入口；应用小限视图模型与只读 LAP
  语义状态由 ADR-0323 接入（`state.profection`/`state.profection_years`，
  不改变视觉），页面尚未接入，其他
  历史日度法与其他年/月制未实现；中世纪连续度数小限另见 ADR-0198
  （应用视图与只读 LAP 语义状态由 ADR-0326 接入，
  `state.medieval_profection`，不改变视觉；页面未接入），
  精确推进相位搜索由 ADR-0238 提供（应用行星目标精确相位搜索视图与只读
  LAP 语义状态由 ADR-0385 接入，不改变视觉），整盘旋转点列表由 ADR-0239 提供
  （应用整盘旋转点视图与只读 LAP 语义状态由 ADR-0383 接入，不改变
  视觉），上升/中天精确相位搜索由 ADR-0240 提供（应用上升/中天精确相位
  搜索视图与只读 LAP 语义状态由 ADR-0384 接入，不改变视觉），福点/精神点精确相位搜索由
  ADR-0243 提供（应用福点/精神点精确相位搜索视图与只读 LAP 语义状态
  由 ADR-0386 接入，不改变视觉），七赫尔墨斯点精确相位搜索由 ADR-0244 提供（应用七赫尔墨斯点精确相位搜索视图与只读 LAP 语义状态由 ADR-0387 接入，不改变视觉）；起点体系已由 ADR-0432 扩展为上升、中天、福点、精神点、太阳与
  月亮（默认上升），其他起点体系未实现；
- 西洋中世纪小限精确相位搜索已有独立领域 API（ADR-0238）：按连续度数
  小限的 30°/年推进解析求与本命七古典行星五主相位的精确相位年龄与
  TDB 时刻；`max_age_years` 默认 100、`year_days` 默认 365.2422；
  只读取本命时刻、七古典黄经与（默认）上升点；尚未接入盘面或 LAP；
  不包含上升/中天或虚点相位、其他时间键、整宫序号或容许度非零搜索；
- 西洋中世纪小限整盘旋转点列表已有独立领域 API（ADR-0239）：复用
  `medieval_profection_at` 的 `shift_deg`，把本命十曜、上升与中天统一
  旋转并归一到 `[0, 360)`，返回按 `ChartPoint` 枚举序的 12 项；只读取
  本命时刻、十曜黄经、上升/中天与选项；不旋转宫头或其他虚点；应用整盘
  旋转点视图与只读 LAP 语义状态已由 ADR-0383 接入（不改变视觉）；尚未
  接入盘面；不包含其他起点体系、其他时间键或解释文本；
- 西洋中世纪小限上升/中天精确相位搜索已有独立领域 API（ADR-0240）：
  延续 ADR-0238 的解析口径，把目标扩展到本命上升与中天；复用同一选项；
  只读取本命时刻与上升/中天；不要求七古典行星；应用上升/中天精确相位
  搜索视图与只读 LAP 语义状态已由 ADR-0384 接入（不改变视觉）；尚未
  接入盘面；不包含星体目标、其他虚点/中点、其他时间键或容许度非零的
  搜索；
- 西洋中世纪小限福点/精神点精确相位搜索已有独立领域 API（ADR-0243）：
  复用 `MedievalProfectionAspectOptions`，目标为 `part_of_fortune`
  求得的福点与镜像精神点；需太阳/月亮、上升、地球定向、真黄赤交角
  与地点；尚未接入盘面或 LAP；不包含其他赫尔墨斯点、星体/角度目标、
  其他时间键或容许度非零的搜索；
- 西洋中世纪小限七赫尔墨斯点精确相位搜索已有独立领域 API（ADR-0244）：
  目标取 `hermetic_lots` 的七个点；复用同一选项与事件结构；需要七古典
  行星、上升、宫头、地球定向、真黄赤交角与地点；尚未接入盘面或 LAP；
  不包含其他阿拉伯点、其他目标、其他时间键或容许度非零的搜索；
- 西洋黄道释放已有独立领域 API（ADR-0169、ADR-0178、ADR-0179、
  ADR-0180、ADR-0188、ADR-0304；应用视图见 ADR-0324）：显式起运时间/
  黄经的 L1..L4、逐层 LB
  与末段截断、LB 目标可选对宫（默认）或向三角宫位（父星座起第四宫）、
  福点/精神点自动起运与精神点同宫前移、福点锚点的峰值/角宫及
  major/moderate/minor 分级、按盘显式黄经起运、360 天或自定义年长；
  尚未接入 `Chart`、现有相位表或盘面；应用黄道释放视图模型与只读 LAP
  语义状态由 ADR-0324 接入（`state.zodiacal_releasing`/
  `state.zodiacal_releasing_periods`，不改变视觉），页面未接入；不包含
  lot 自动枚举、其他同宫变体、其他小年表或解释文本；
- 西洋希腊十年已有独立领域 API（ADR-0170、ADR-0256、ADR-0259、ADR-0262、
  ADR-0296、ADR-0300、ADR-0431；应用视图见 ADR-0325）：由本命七曜与太阳高度判定
  的昼夜/黄经序列、
  129 个月 L1、L2 小年月数、L3/L4 按小年比例递归再分（默认）或日周期族
  （`DayCycle` L3/L4、`DayCycleFromL2` L2–L4、`DayCycleFromL1` 每个 L1
  129 天且 L2–L4 日周期）、末段截断与
  360 天或自定义分配年、显式起算主星 `first_ruler` 与 `start_rule`
  自动推导（另一光体/上升之后行星/上升主星/受克时改用另一光体）；
  受克判据由 `DecennialsAfflictionOptions` 配置、结果
  `sect_light_afflicted` 与 `subdivision` 回显；应用希腊十年视图模型与
  只读 LAP 语义状态由 ADR-0325 接入（`state.decennials`/
  `state.decennials_periods`，不改变视觉），页面未接入；不包含其他起算
  规则、其他受克定义与连锁、超出上述三种日周期范围的变体、民用历月/
  太阳年换算、其他小年表或解释文本；
- 西洋相位格局已有独立领域 API（ADR-0171、ADR-0182、ADR-0184、
  ADR-0186、ADR-0288、ADR-0293、ADR-0297、ADR-0303、ADR-0307、ADR-0435、
  ADR-0444、ADR-0445、ADR-0446、ADR-0447；应用视图
  见 ADR-0328、ADR-0436、ADR-0445、ADR-0447）：十曜黄经上
  的大三角、T 三角、大十字、Yod、风筝、神秘矩形、同星座星群、摇篮、大六合、
  六合链、小三角、楔形、回旋镖 Yod、雷神之锤、大五分相（可选，
  `quintile_orb_deg` 默认空不检测）、五分相三角与七分相三角（可选，
  `biquintile_orb_deg`、`septile_orb_deg` 默认空不检测）、Huber 格局族
  （可选，`include_huber_patterns` 默认 false；Eye、Irritation Triangle、
  Hard Wedge、Dominant Triangle、三种 Learning Triangle、Search Triangle、
  Irritation Rectangle、Trapeze），含上升/中天的 12 点角点参与
  （`aspect_patterns_with_angles`）、含六个月球虚点的 16 点虚点参与
  （`aspect_patterns_with_lunar_points`）、含十二宫头的 22 点宫头参与
  （`aspect_patterns_with_house_cusps`）与含七赫尔墨斯点的 17 点参与
  （`aspect_patterns_with_hermetic_lots`）与含四辅助点的 14 点参与
  （`aspect_patterns_with_auxiliary_points`）；各相位容许度独立（补八分相
  默认 2°；半六合/半刑默认 2° 仅在 Huber 开启时使用）；尚未接入 `Chart`、
  相位表或盘面；应用相位格局视图与只读 LAP 语义状态由 ADR-0328 接入
  （`state.aspect_patterns`，不改变视觉；宫头参与格局语义视图与
  `state.house_cusp_aspect_patterns` 由 ADR-0436 接入；七赫尔墨斯点参与
  格局语义视图与 `state.hermetic_lot_aspect_patterns` 由 ADR-0445 接入；
  四辅助点参与格局语义视图与 `state.auxiliary_point_aspect_patterns` 由
  ADR-0447 接入），页面未接入；不包含
  Group、
  其余次相位/谐波格局、中点/恒星参与或解释文本；
- 太阳出没与行星时已有独立领域 API（ADR-0172，位于
  `qizheng_ephemeris`）：太阳日出/日落/下一次日出/上中天与 24 行星时
  （含日主与当前时）；尚未接入盘面；应用太阳出没与 24 行星时视图与
  只读 LAP 语义状态由 ADR-0336 接入（不改变视觉；应用按日出时刻 UT1
  民用日期确定星期，未接入时区/DST）；月升落与其他星体升落/中天
  见 ADR-0174；不含极区替代约定或逐时折射/太阳视半径/地形/视差；
  `weekday` 由调用方提供，领域层不处理时区/DST/日期线；
- 月相时刻已有独立领域 API（ADR-0173，位于 `qizheng_core`）：日月视
  黄经差 0°/90°/180°/270° 的新月、上弦、满月、下弦时刻，包含两端、
  0.25 天采样与二分；尚未接入盘面；应用月相时刻视图与只读 LAP 语义
  状态由 ADR-0337 接入（不改变视觉）；月相照明（相位角、照亮比例与
  日月距离）已有独立领域 API（ADR-0409，位于 `qizheng_core`）；应用月相
  照明视图与只读 LAP 语义状态由 ADR-0410 接入（不改变视觉）；月食几何
  由 ADR-0411 提供（应用视图与只读 LAP 语义状态由 ADR-0412 接入，不改变
  视觉）；月食接触时刻由 ADR-0413 提供（应用视图与只读 LAP 语义状态由
  ADR-0414 接入，不改变视觉）；本函数不含食相或民用历换算；
  升落见 ADR-0174；
- 星体升落与中天已有独立领域 API（ADR-0174，位于
  `qizheng_ephemeris`）：太阳、月球与水星至冥王星的升起/落下/上中天/
  下中天，默认阈值按星体区分且可覆盖；固定恒星每日升落/中天由 ADR-0206
  提供；尚未接入盘面；应用星体升落与中天视图与只读 LAP 语义状态由
  ADR-0338 接入（不改变视觉）；不含偕日升落/偕日合、时区/民用日划分、
  地形/逐时折射或行星视半径/视差修正；
- 重置盘已有独立领域 API（ADR-0176）：`build_relocation_chart` 以本命
  请求的同一 TDB/UT1/TT 与 `ChartOptions`、仅换地点重建上升/中天、宫头
  与落宫；应用重置盘视图与只读 LAP 语义状态由 ADR-0402 接入（不改变
  视觉）；尚未接入盘面或输入面板；不含迁移地点的流年/推运/三限/
  返照页面或解释文本；
- 戴维森时空盘已有独立领域 API（ADR-0177，位于
  `qizheng_ephemeris`）：双方显式 UT1 时间中点、纬度算术平均与经度较短
  弧中点重建真实星盘；应用戴维森时空盘视图与只读 LAP 语义状态已由
  ADR-0400 接入（不改变视觉）；尚未接入盘面或输入面板；不含大圆中点、
  校正中天、戴维森推运/流年/返照变体或解释文本；
- 马盘已有独立领域 API（ADR-0181，位于 `qizheng_ephemeris`）：由一方
  本命与戴维森关系盘的请求 UT1/地点再做一次戴维森中点，两方各得一张；
  应用马盘视图与只读 LAP 语义状态由 ADR-0401 接入（不改变视觉）；尚未
  接入盘面或输入面板；不含两方一次返回两张马盘的高级封装、
  时区/DST/城市库、大圆中点、关系盘或马盘的推运/返照、解释文本；
- 三限推运 T I 与 T II/minor 时间键、T I/T II 相位范围搜索与推运盘
  领域构建已有独立领域 API（ADR-0175、ADR-0189、ADR-0193、ADR-0203、
  ADR-0204）：
  `TertiaryProgressionOptions`、`TertiaryProgressionMoment` 与
  `tertiary_progression_moment` 默认 1 天 = 1 回归月（27.321582 天），
  可覆盖月长/推进率并支持逆向；`TertiaryIIProgressionOptions`、
  `TertiaryIIProgressionMoment` 与 `tertiary_ii_progression_moment`
  默认 1 朔望月 = 1 回归年，可覆盖月长/年长并支持逆向；
  `TertiaryProgressionSearchOptions`、`TertiaryProgressionAspectEvent`
  与 `find_tertiary_progression_aspects` 按 T I 时间键复用流年相位搜索；
  `TertiaryIIProgressionSearchOptions`、
  `TertiaryIIProgressionAspectEvent` 与
  `find_tertiary_ii_progression_aspects` 按 T II 时间键复用流年相位
  搜索；
  `build_tertiary_progression_chart` 与
  `build_tertiary_ii_progression_chart` 在推进时刻重建完整星盘；
  应用侧已有三限 T I 视图模型与 LAP 语义状态（ADR-0311，不改变视觉）；
  应用三限 T II/minor 视图模型与只读 LAP 语义状态由 ADR-0407 接入
  （不改变视觉）；尚未接入应用页面/盘种；更多时间键变体未做；
- 西洋古典尊贵已有独立领域 API（ADR-0163）：七古典行星的庙、旺、
  三分、界、十度与陷、弱，三分支持多罗修斯/托勒密体系，界支持埃及/
  托勒密体系；太阳附近状态另有独立领域 API（ADR-0217：日核/焦伤/
  光束下/无，默认 17′/8°30′/17° 可覆盖；应用太阳附近状态视图与只读
  LAP 语义状态已由 ADR-0352 接入，不改变视觉）；月空亡另有独立领域 API
  （ADR-0218：传统/现代范围，按当前黄经速度线性推算离开星座前的
  托勒密入相），并由 ADR-0228 追加 Lilly 容许度变体（后 12°、12.5° 应用
  容许度、另一星座首十度；四星座仅作标记）；ADR-0249 再追加
  `LillySeparating`（8.5° 分离容许度）与 `LillyMoiety`（Lilly 共同
  半容许度）两个模型及 `previous_aspect`；ADR-0305 再为 `LillyMoiety`
  追加逐星容许度覆盖 `lilly_body_orbs_deg`（默认 Lilly 表；应用月空亡
  视图与只读 LAP 语义状态已由 ADR-0353 接入，不改变视觉）；喜乐宫与
  昼夜宗派另有独立
  领域 API（ADR-0219：常见
  喜乐表与按太阳几何高度的宗派，水星为共）；宗派半球与 hayz 另有独立
  领域 API（ADR-0221：al-Biruni 口径的 halb 与按行星自身性别的 hayz，
  水星中性不判定；应用行星宗派半球与 hayz 视图与只读 LAP 语义状态已由
  ADR-0359 接入，不改变视觉）；行星黄经相位（oriental/occidental）另有独立领域
  API（ADR-0222：按黄经序判定东出/西入，合/冲边界未定，只含水、金、
  火、木、土；应用行星黄经相位（东出/西入）视图与只读 LAP 语义状态
  已由 ADR-0360 接入，不改变视觉）；偶然尊贵基础评分另有独立领域 API
  （ADR-0223：宫位、
  顺逆、快慢、太阳距离、月盈亏与东出/西入极性），并由 ADR-0224 追加
  吉/凶星部分相成相与火土夹宫；应用古典行星偶然尊贵评分视图与只读
  LAP 语义状态已由 ADR-0361 接入（不改变视觉）；尊贵合计另有独立领域
  API（ADR-0225：
  必然评分 + 同类型庙/旺互容 + 偶然评分；应用古典行星尊贵合计视图与
  只读 LAP 语义状态已由 ADR-0362 接入，不改变视觉）；任意度数、中天与
  十二宫宫头宫神星另有独立领域 API（ADR-0226：复用同一必然尊贵权重，
  昼夜
  沿用太阳高度）；应用十二宫宫头宫神星视图与只读 LAP 语义状态已由
  ADR-0354 接入（不改变视觉）；应用任意度数（以本命上升接入）与中天
  宫神星视图与只读 LAP 语义状态已由 ADR-0380 接入（不改变视觉）；偶然
  尊贵星历扩展另有独立领域 API（ADR-0227：显式
  节点取法，南北交点与 Regulus/Spica/Algol 合相，追加到偶然分项与
  总分）；应用星历层偶然尊贵扩展视图与只读 LAP 语义状态已由 ADR-0382
  接入（不改变视觉）；星历层尊贵合计另有独立领域 API（ADR-0229：核心必然/互容分
  + 含节点/恒星的偶然分；核心合计仍只含核心偶然）；应用星历层尊贵合计
  视图与只读 LAP 语义状态已由 ADR-0381 接入（不改变视觉）；尚未接入
  `Chart`、相位或盘面；其他围攻口径、偶然
  尊贵其余项（光线围攻、宫位/日主/时主等）、月空亡其他历史变体
  （逐星容许度覆写、其他作者差异等）等尚未实现；特殊度数
  另见 ADR-0190；光线围攻见 ADR-0191；
- 西洋古典特殊度数已有独立领域 API（ADR-0190）：Lilly 度表的陷度、
  慢病与增福，`special_degree_at` 按黄经查表（0-based 度序号），
  `special_degree_positions` 返回十曜、上升、中天的 12 个锚点；应用
  古典特殊度数视图与只读 LAP 语义状态已由 ADR-0379 接入（不改变视觉），
  尚未接入 `Chart`、相位或盘面；不包含现代 critical degrees、anaretic
  29°、其他度表、其他点或解释/评分；
- 西洋尊贵评分与宫神星已有独立领域 API（ADR-0167）：Lilly 评分、
  出生前朔望搜索与太阳/月亮/上升/福点/朔望五处宫神星；应用十二宫宫头
  宫神星视图与只读 LAP 语义状态已由 ADR-0354 接入（不改变视觉），Lilly
  必然尊贵评分视图与只读 LAP 语义状态已由 ADR-0356 接入（不改变视觉），
  尚未接入 `Chart`、现有相位表或盘面；不包含偶然尊贵、宫位/日主/时主、
  中天宫神星或宫神星加重；特殊度数另见 ADR-0190；
- 西洋接纳已有独立领域 API（ADR-0166）：七古典行星之间按五类尊贵的
  有向接纳与互惠接纳，默认不要求相位，可显式开启并接受 `AspectOrbs`；
  应用古典行星接纳视图与只读 LAP 语义状态已由 ADR-0351 接入（不改变
  视觉），尚未接入 `Chart`、现有相位表或盘面；不包含外行星/交点/上升/
  中天接纳、强度评分、入相/出相、光线传递或定位星链；
- 西洋定位星链已有独立领域 API（ADR-0183）：七古典行星传统庙主链、
  自庙终点与闭环（含二元互容）终止、只读七曜黄经；应用古典行星定位
  星链视图与只读 LAP 语义状态已由 ADR-0357 接入（不改变视觉），尚未
  接入盘面；不包含外行星/交点参与、旺/三分/界/十度/宫位/现代守护
  定位、宫位/宫主定位、unresolved 终止或解释文本；
- 西洋光线传递与收集已有独立领域 API（ADR-0185）：七古典行星按迦勒底
  轻重序与当前入相/出相求传递/收集事件，只读七曜黄经与速度；应用光线
  传递与收集视图与只读 LAP 语义状态已由 ADR-0358 接入（不改变视觉），
  尚未接入盘面；不包含提问象征星/宫主判断、历史/未来入相搜索、外行星
  参与或解释文本；
- 西洋夹宫/身体围攻已有独立领域 API（ADR-0187）：七古典行星以火星、
  土星为凶星、目标位于二者黄经两侧且各自在默认 12° 容差内；只读七曜
  黄经；应用夹宫与吉星围合视图与只读 LAP 语义状态已由 ADR-0363 接入
  （不改变视觉），尚未接入盘面；不包含光线围攻（另见 ADR-0191）、吉星解救、同星座/最近邻
  限制、Bonatus 定义、外行星参与或解释文本；
- 西洋光线围攻已有独立领域 API（ADR-0191）：Sahl 口径，目标从一颗凶星
  以合/刑/冲分离并向另一颗以合/刑/冲入相，两边均须在容许度内；只读取
  七古典黄经与速度；应用光线围攻视图与只读 LAP 语义状态已由 ADR-0364
  接入（不改变视觉），尚未接入盘面；不包含身体夹宫、吉星围合、
  Porphyry/al-Biruni 口径、六合/拱相或历史/未来搜索；
- 西洋吉星围合已有独立领域 API（ADR-0230）：以金星、木星为夹持星，
  复用身体夹宫的几何、`Besiegement` 结构、容差与边界；不评分、不并入
  偶然尊贵；应用夹宫与吉星围合视图与只读 LAP 语义状态已由 ADR-0363
  接入（不改变视觉），尚未接入盘面；不包含光线围攻、救应、Porphyry/
  al-Biruni 口径或解释文本；
- 西洋 al-Biruni 围合已有独立领域 API（ADR-0233）：星座层面的身体
  围困（同星座黄经居中或前后相邻星座），夹持星对可选火/土或金/木；
  只读取七古典黄经，不评分、不并入偶然尊贵；应用 al-Biruni 围合视图与
  只读 LAP 语义状态已由 ADR-0365 接入（不改变视觉），尚未接入盘面；
  不包含六合/刑光线围困（另见 ADR-0234）、Porphyry 7° 距离、救应/解除
  或解释文本；
- 西洋 al-Biruni 光线围困已有独立领域 API（ADR-0234）：按 al-Biruni
  §500 公开转述，目标前方与后方各有一颗夹持星以同一六合或刑成相；
  夹持星对可选火/土或金/木，容许度默认 6°/7° 可显式覆盖；只读取
  七古典黄经，不读取速度或相位表，不评分；应用 al-Biruni 光线围困视图
  与只读 LAP 语义状态已由 ADR-0366 接入（不改变视觉），尚未接入盘面；
  不包含入相/出相、合/冲相位、身体围困（见 ADR-0233）、Sahl 口径
  （见 ADR-0191）、救应/解除或解释文本；
- 西洋围困干预已有独立领域 API（ADR-0235）：按 Porphyry 传统求第三颗
  星以合/六合/刑/拱/冲落入目标两侧 `orb_deg`（默认 7°）区间的干预
  光线；`pair` 夹持星与目标自身不参与干预；不判定围困本身、不限定
  干预星为吉星、不评分；只读取七古典黄经，不读取速度/相位表/宫头/
  角度/地点；应用围困干预视图与只读 LAP 语义状态已由 ADR-0367 接入
  （不改变视觉），尚未接入盘面；不包含身体距离、其他相位、其他
  救应/解除变体或解释文本；
- 西洋遏制已有独立领域 API（ADR-0236）：按 Porphyry/Antiochus 传统
  求整宫层面的遏制（单颗包围星向目标星座两侧各发一条六合/刑/拱/冲
  光线）；不限定吉凶、不检查第三星干预、不评分；只读取七古典黄经，
  不读取度数容许度/速度/相位表/宫头/角度/地点；应用遏制视图与只读
  LAP 语义状态已由 ADR-0368 接入（不改变视觉），尚未接入盘面；不包含
  逐度容许度、合相光线或其他围攻口径；
- 西洋未受干预的身体围困（围攻虐待）已有独立领域 API（ADR-0237）：
  按 `pair` 调 `besiegements`/`benefic_besiegements` 求身体围困，再以
  同一 `pair` 调 `enclosure_interventions`；目标在干预结果中出现则过滤；
  `body_orb_deg` 默认 12°、`intervention_orb_deg` 默认 7°；不限定干预
  星为吉星、不处理光线围困/遏制或其他救应、不评分；只读取七古典黄经；
  应用围攻虐待视图与只读 LAP 语义状态已由 ADR-0369 接入（不改变视觉），
  尚未接入盘面；不包含其他围攻口径、救应/解除变体或解释文本；
- 西洋映点与赤纬已有独立领域 API（ADR-0164）：映点/对映点位置与直接
  接触、赤纬位置、平行/反平行；宫头映点/对映点由 ADR-0271 追加，
  映点/对映点相位由 ADR-0272 追加，宫头映点/对映点相位由 ADR-0275
  追加，宫头赤纬与宫头赤纬相位由 ADR-0276 追加；固定恒星与本命锚点、
  恒星之间的赤纬平行/反平行分别由 ADR-0269、ADR-0270 追加（星历层）；
  应用映点与对映点位置视图与只读 LAP 语义状态已由 ADR-0370 接入（不改变
  视觉）；应用映点直接接触视图与只读 LAP 语义状态已由 ADR-0371 接入（不改变
  视觉）；应用赤纬位置视图与只读 LAP 语义状态已由 ADR-0372 接入（不改变
  视觉）；应用赤纬平行/反平行视图与只读 LAP 语义状态已由 ADR-0373 接入
  （不改变视觉）；应用宫头映点与对映点位置视图与只读 LAP 语义状态已由
  ADR-0374 接入（不改变视觉）；应用宫头赤纬位置视图与只读 LAP 语义
  状态已由 ADR-0375 接入（不改变视觉）；应用宫头赤纬相位视图与只读 LAP
  语义状态已由 ADR-0376 接入（不改变视觉）；应用映点/对映点相位视图与
  只读 LAP 语义状态已由 ADR-0377 接入（不改变视觉）；应用宫头映点/
  对映点相位视图与只读 LAP 语义状态已由 ADR-0378 接入（不改变视觉）；
  应用古典特殊度数视图与只读 LAP 语义状态已由 ADR-0379 接入（不改变
  视觉），尚未接入 `Chart`、相位或盘面；不包含宫头映点彼此相位、宫头
  之间赤纬关系等；
- 本地时区与夏令时规则已有独立领域 API（ADR-0277，位于
  `qizheng/local_time.hpp`；实现位于 tyme4cpp 1.4.0 的 `tyme::time`）：
  `local_time_to_utc`/`utc_to_local_time` 按显式标准/夏令时偏移与每年
  重复的月周星期几切换规则换算本地与 UTC 民用时；重复本地时（Reject/
  Earlier/Later）与缺失（Reject/ShiftForward）显式处理；不内置时区
  数据库、历史变更、城市库或闰秒；尚未接入界面或 LAP；
- IANA TZif 时区数据适配已有独立领域 API（ADR-0295，位于
  `qizheng/iana_time.hpp`；解析位于 tyme4cpp 1.5.0 的 `tyme::time`）：
  `IanaTimeZone::load(path)` 按调用方提供的 TZif v1–v4 文件加载，提供
  `utc_to_local`/`local_to_utc` 与 `IanaTimeConversion`（偏移为秒，含历史
  LMT 秒级偏移）；重复/缺失沿用 `LocalTimeOptions`；不内置时区数据、
  不缓存文件、不暴露 tyme 类型；尚未接入界面或 LAP；
- 本地真太阳时已有独立领域 API（ADR-0273）：`ApparentSolarTime` 与
  `apparent_solar_time` 标量/`Chart` 入口；时角与真太阳时按视太阳赤经、
  GAST 与东经求；恒星黄道盘拒绝；尚未接入界面或 LAP；不包含时区、
  夏令时、均时差、平均太阳时、城市库或页面；
- 平太阳时与均时差已有独立领域 API（ADR-0274）：`MeanSolarTime`、
  `EquationOfTime` 与 `mean_solar_time`/`equation_of_time` 标量/`Chart`
  入口；平太阳时由 UT1 与东经求，均时差为真太阳时 − 平太阳时
  （hours/degrees/minutes）；尚未接入界面或 LAP；不包含时区、夏令时、
  民用日期、城市库或页面；
- 西洋固定恒星已有独立领域 API（ADR-0192、ADR-0206、ADR-0207、ADR-0208、
  ADR-0269、ADR-0270、ADR-0279、ADR-0283、ADR-0284、ADR-0285、ADR-0286、
  ADR-0289、ADR-0292、ADR-0294，位于 `qizheng_ephemeris`）：60 颗 BSC5
  子集的目录、名称/Bayer 缩写、视位置（线性自行+太阳引力偏折+周年光行差+
  岁差/章动）、十曜/上升/中天黄经相位与合相接触、恒星之间黄经相位、恒星—
  十曜/上升/中天/十二宫宫头/恒星之间入相/出相、十曜/上升/中天赤纬平行/
  反平行、恒星之间赤纬平行/反平行、十曜/上升/中天与恒星之间及恒星之间的
  黄纬平行/反平行、每日升落/上下中天、偕日升/偕日没（显式太阳高度与时角
  判据）与偕日合；尚未接入盘面；应用固定恒星视位置视图与只读 LAP 语义
  状态由 ADR-0330 接入（`state.fixed_stars`，不改变视觉）；应用固定恒星
  每日升落与中天视图与只读 LAP 语义状态由 ADR-0339 接入（不改变视觉）；
  偕日合视图与只读 LAP 语义状态由 ADR-0340 接入（不改变视觉）；黄经
  相位视图与只读 LAP 语义状态由 ADR-0341 接入（不改变视觉）；入相/出相
  视图与只读 LAP 语义状态由 ADR-0342 接入（不改变视觉）；合相接触视图
  与只读 LAP 语义状态由 ADR-0343 接入（不改变视觉）；上升/中天入相/
  出相视图与只读 LAP 语义状态由 ADR-0344 接入（不改变视觉）；恒星之间
  入相/出相视图与只读 LAP 语义状态由 ADR-0345 接入（不改变视觉）；
  宫头入相/出相视图与只读 LAP 语义状态由 ADR-0346 接入（不改变视觉）；
  固定恒星赤纬/黄纬平行反平行（含恒星之间）视图与只读 LAP 语义状态
  由 ADR-0404 接入（不改变视觉）；
  偕日升/偕日没未接入应用，恒星环未
  接入；
  宫头之间入相/出相由 ADR-0453 提供（领域 API）；应用视图与只读 LAP 状态由 ADR-0454 接入（不改变视觉）；
  不包含更多恒星、视差、透视加速或解释文本；
- 西洋龙首盘与泛音盘已有独立领域 API（ADR-0194）：龙首盘按真/平北交点
  整体平移十曜、上升/中天与十二宫头并保留相位/落宫，泛音盘变换十曜/
  上升/中天（谐波 1..360）并重算相位；应用龙首盘/泛音盘视图与只读
  LAP 语义状态已由 ADR-0388、ADR-0389 接入（不改变视觉）；尚未接入
  盘面；不包含主限、
  矫正、12/13 分盘、南交点起盘、显式节点黄经、泛音宫头或解释文本；
- 七政命身宫度与主星摘要已有独立领域 API（ADR-0195）：命宫/身宫的
  宫支、宫支阴阳、宫主（命主/身主）、命度/身度宿度与度主；应用语义视图
  （`ChartViewModel::life_self_*`）与只读 LAP `state.life_self`/
  `state.life_self_list` 由 ADR-0439 接入（不改变视觉），页面未显示该
  汇总；不包含五行生克/命宫恩用仇难（另见 ADR-0196）、独立“殿”
  状态、现代 360 宿制或其他身宫取法；
- 七政五行生克与命宫恩用仇难已有独立领域 API（ADR-0196）：
  `wuxing_generates`/`wuxing_overcomes` 给出五行相生/相克，
  `chart_body_wuxing`/`life_palace_wuxing` 给出五曜四余与普通十宫五行，
  `life_palace_wuxing_relations` 按公开命宫表给出恩用仇难（午未按日月
  专表）；不回填现有恩难表；应用语义视图（`ChartViewModel::wuxing_*`）
  与只读 LAP `state.wuxing_relations`/`state.wuxing_relations_list` 由
  ADR-0440 接入（不改变视觉），页面未接入；不包含四时宜忌、强弱、
  恩受制等组合判断、变五行或坐山化气五行；
- 七政升殿已有独立领域 API（ADR-0197）：`DignityState::Dian` 与带
  `Mansion` 的 `dignity_set` 重载，按宿度主等于本星判定；两参数查表仍
  只返回六种宫支表状态；应用语义视图（`ChartViewModel::dian_*`）与只读
  LAP `state.dian`/`state.dian_list` 由 ADR-0441 接入（不改变视觉），
  尚未接入 `Chart` 或页面；不包含失殿/
  失躔独立状态、强弱、加权或其他古籍异说；
- 尚未实现天体视位置的 Topocentric 视差、IERS EOP/DUT1、本地时区/DST、
  基于距星另行定义的
  宿制、日落/月出等身宫法、恩难表的用/仇项、
  强弱评价，以及大限虚岁到具体
  历法日期的时间轴（大限提示已显示公历年份，ADR-0144 实现）、按当前
  日期的流年星/now 环、
  顶度/顶星与按当前日期自动取行限（大限年格行限提示
  已由 ADR-0139 实现，飞限与年格年柱/小限由 ADR-0145 实现，童限由
  ADR-0146 实现，出生 UT1 日期与农历日期由 ADR-0147 实现，当前虚岁
  月限由 ADR-0148 实现，当前日期行由 ADR-0151 实现，当前虚岁与当前限
  由 ADR-0152 实现，未选流年时默认当前虚岁高亮大限/年格由 ADR-0153
  实现，当前年柱与农历月日由 ADR-0154 实现）；按当前日期自动切换
  流年虚岁与 now 环尚未实现（输入面板
  “当前”按钮按当前年份填流年虚岁草稿已由
  ADR-0141 实现）；化曜 18 年干化曜、24 表与四规则已在整页显示；
  神煞全部 99 表及十二长生、空亡/孤虚已显示于盘圈神煞环，四煞、隔角、
  干神起止宿度已在左栏显示，卦气已在整页显示，星格命中名已显示于盘圈
  外环；`Chart` 接入、显式
  显式年柱/月支/时支的直接输入（ADR-0085/ADR-0086）、面板步进按钮
  （ADR-0091）与干支下拉选择器（ADR-0123）均已实现，键盘步进与四柱
  用时也已存在；
  星盘/四柱时刻的滚轮日/时步进已由 ADR-0122 实现；四柱/节气月领域历法层与
  应用内四柱用时已实现，但星盘时刻与四柱用时仍独立，统一本地出生时间、
  时区/DST/真太阳时尚未实现；时刻按钮步进、圆盘其余环层交互
  （七政、西洋单/双轮与比较盘双列星曜圆点点击提示、七政星名标签、
  星格外环、神煞环、流年神煞环、大限起岁环、二十八宿带与十二宫环标签
  与中心摘要、西洋与比较盘星座带/宫位环、升/顶标记与相位线提示已由
  ADR-0124/ADR-0125/ADR-0126/ADR-0127/ADR-0128/ADR-0129/ADR-0130/
  ADR-0131/ADR-0132/ADR-0133/ADR-0134/ADR-0135/ADR-0136/ADR-0137/
  ADR-0138/ADR-0139/ADR-0140/ADR-0142/ADR-0143/ADR-0150 实现；比较盘
  两列盘内相位文本表由 ADR-0143 实现，比较盘跨盘相位提示/跨盘表格式
  文本、悬停尚未实现）、应用安装与
  视觉回归也尚未
  实现；盘种菜单、西洋
  本命盘单页与时间/地点输入面板、太阳/太阴返照盘、流年叠盘领域与
  双轮流年页、流年相位范围搜索领域、次限推运时间键与推运双轮页已实现
  （含逆向次限推运与推运→本命相位），流年日期搜索应用层已实现、
  推运日期范围搜索领域与应用层均实现；关系盘与组合中点盘领域已
  实现，组合盘单轮页、双轮关系盘页、第二盘输入面板与组合盘参考地点面板
  已接入，关系盘跨盘相位筛选由 ADR-0095 接入（只筛选相位表/连线，
  互落宫位与两盘升中/宫头不变）；比较盘应用页面由 ADR-0076
  接入，双列星曜点选提示由 ADR-0126 接入；主限尚未实现；太阳弧角方向
  领域（ADR-0047）与双轮页面（ADR-0048）
  已接入；外行星仍用质心段；GoodStar 其余数表待导入。

- 已实现 Meridian、Topocentric 与 Koch 十曜至固定恒星主限（ADR-0570）：领域在 `western_stars.hpp`/
  `western_stars.cpp`（`qizheng_ephemeris`，链接 `Qizheng::Ephemeris`）新增
  `primary_directions_to_fixed_stars_meridian`/`_topocentric`/`_koch(provider, chart, options, star_options)`。
  调研口径：Skyscript 主限黄纬讨论（<https://old.skyscript.co.uk/forums/viewtopic.php?t=4216>）说明 `in mundo`
  = cum latitudine 取实际含黄纬位置、`in zodiaco` = sine latitudine 只取黄经；故方向点 `InMundo` 取恒星视黄经
  与视黄纬、`InZodiaco` 黄纬置 0，位置圈极/斜升公式与 ADR-0551 星体间（Makransky 第 IV、VI、VIII 章公开几何）
  完全一致；跳过/报错规则沿用 ADR-0317/0539（恒星无定义跳过，`fixed_star_position` 失败报错，不碰
  Moira/swisseph/libephemeris 代码或表）。应用新增三组视图与 6 个只读 LAP `state.meridian_fixed_star_directions`
  等（及 `_list`，摘要 `十曜 · 60 固定恒星 · N 条 <方法> 主限弧`，北京纬度下 Meridian 600 条、Topocentric/Koch
  各 490 条）。至此三体系十曜主限方向点族（含虚点与固定恒星）全部补齐；见
  [ADR-0570](docs/adr/0570-western-meridian-topocentric-koch-fixed-star-directions.md)；

- 已实现 IANA 时区名安全解析、时区枚举与本地/天文儒略日桥接（ADR-0571，`qizheng_core` `iana_time.hpp/.cpp`）：
  公开依据 IANA Theory <https://data.iana.org/time-zones/theory.html>（≤14 字符/纯字母建议仅针对新命名，实际库含
  `GMT0`/`Etc/GMT+8`/`EST5EDT` 兼容名，故白名单取兼容超集：段首字母数字、段内字母数字与 `._+-`、段长 ≤64、
  禁 `.` 开头段）与 RFC 8536/9636（`TZif` 4 字节 magic；POSIX TZ 偏移为 `UTC−local`）。新增
  `validate_iana_time_zone_name`、`resolve_iana_time_zone_path`、`list_iana_time_zone_names`（跳过 `posix/`、`right/`、
  `localtime`/`posixrules`；用 `lexically_relative` 纯词法相对路径保留 symlink 别名，`std::filesystem::relative` 会解析
  symlink 导致别名折叠已修正）、`IanaTimeZone::load_named`、`iana_local_to_astro_time` 与 `iana_astro_time_from_tdb`
  （1972 起经不动点迭代精确反解闰秒表 UTC 并保留小数秒；1972 前显式标 `Ut1Approximation` 不冒充 UTC）。应用侧
  `ChartViewModel` 可选字段 `time_zone_astro`（构造函数零 IO，主程序初始+两处重建显式填充）与只读 LAP
  `state.time_zone_astro`/`_list`，启动参数 `--time-zones LIST`（非法名退出码 2 拒绝启动），默认 8 时区；不随附时区库、
  不改视觉；见 [ADR-0571](docs/adr/0571-iana-time-zone-name-and-astro-jd-bridge.md)；

- 已实现四柱多时区/夏令时与地方平/真太阳时基准（ADR-0572，`qizheng_core` `four_pillars.hpp/.cpp`）：
  调研来源：维基百科「八字」换算方法（<https://zh.wikipedia.org/wiki/%E5%85%AB%E5%AD%97>：“四柱不是用同一把尺量出来
  的……立春前后若先把钟面改成真太阳时再去对节气，年柱可能进错一年”）与 Fan Yafu 历法规则论文
  <https://doi.org/10.5281/zenodo.24090180>。核心设计：**年/月柱恒按 `beijing_civil`（绝对瞬间的 UTC+8）对 tyme
  节气表判定**，全球同瞬换柱；**日/时柱按 `pillar_civil`**（`BeijingStandard`/`LocalZoneCivil` 含 DST/
  `LocalMeanSolar`/`ApparentSolar` 含均时差）判定。`four_pillars_from_zone_local` 一步把当地出生钟表时间（带 DST
  消歧）同时解析成建星盘的 `jd_tdb` 与所选基准四柱。`qizheng.four_pillars`（仅链 `Qizheng::Core`）验证：纯 Core
  链接、北京基准与旧函数 100% 一致、立春交界跨经度同瞬翻转、伦敦 fold 辰/巳跨时辰与 LocalZoneCivil 丑时对比。
  应用新增 `--pillar-basis`/`--pillar-zone`/`--pillar-late-zi` 与只读 LAP `state.four_pillars_basis`/`_list`（不改原
  面板四柱用时与视觉）。**重要维护记录**：本轮顺带修复了 ADR-0571 `src/iana_time.cpp` 调用 `qizheng::ut1_jd_from_tdb`
  等符号（其实现在 `qizheng_ephemeris` 的 `src/ephemeris/time.cpp`）导致纯 `Qizheng::Core` 静态链接会 undefined
  reference 的隐患——现 `iana_time.cpp` 直接调 `tyme::time`；凡在 `qizheng_core` 写代码均须注意 `time.hpp` 属于
  `qizheng_ephemeris`；见 [ADR-0572](docs/adr/0572-four-pillars-time-zone-and-solar-time-basis.md)；

- 已实现通用二十四节气精确时刻与节气区间查询（ADR-0573，`qizheng_core` `solar_terms.hpp/.cpp`）：
  口径依据 GB/T 33661-2017 定气法与香港天文台公开说明（<https://www.hko.gov.hk/sc/gts/time/24solarterms.htm>）：
  太阳地心视黄经每 15° 一个（春分 0°、立春 315°、冬至 270°），直接用 `provider.apparent_geocentric_ecliptic`
  求根（与星盘太阳同一归约）。`SolarTermKind` 按公历年内顺序 `XiaoHan`(285°)…`DongZhi`(270°)；`is_jie` 严格指
  十二“节”（立春…小寒），中气非节（注意 HKO 英文把中气叫 `major solar terms`）。求根用公历典型日初值 ±6 天
  单调窗口 + 割线保护二分，收敛到残差 `< 1e-9` 度（实测 DE440s 2025 最大残差 `7.33e-10` 度；立春北京
  `22:10:28`、春分 `17:01:28`、冬至 `23:03:05` 与 NAOJ/HKO 官方分钟吻合）。`solar_term_interval_at` 左闭右开，
  注意立春前上一“节”是小寒（不是中气大寒！）。应用新增 `--solar-term-zone` 与只读 LAP `state.solar_terms`/`_list`；
  见 [ADR-0573](docs/adr/0573-solar-term-moments-and-intervals.md)；
  **⚠️ LAP 大响应过滤必读（ADR-0573 实测）**：本应用已发布大量只读列表状态，`observe.snapshot` **不带 `include`
  的全量快照已超过 libliui LAP 的 4 MiB 单响应上限**（`kSingleResponseLimit = 4u << 20`，错误码 `-32002`
  `response exceeds single response limit`）。后续所有冒烟脚本务必用按需过滤参数拉取：
  `lap call observe.snapshot --socket <sock> --params '{"include": {"node_ids": ["qizheng:object:state.xxx"]}}'`
  （`include` 支持 `node_ids`/`prefixes`/`fields` 等键，源码 `libliui/src/core/detail/agency/protocol.cpp`），
  过滤后响应仅数百字节。

- 已实现八字大运起运折算与干支序列（ADR-0574，`qizheng_core` `dayun.hpp/.cpp`）：原典依据《三命通会·论大运》
  公版（维基文库艺术典卷 598）与《醉醒子》。阳男阴女顺、阴男阳女逆（`forward = (yang_stem == is_male)`，年干
  `Jia=0` 偶索引为阳）；论节不论气，顺取 `interval.next_jie`、逆取 `interval.previous_jie`（来自 ADR-0573）；
  **折算总日数 = `interval_days × 120`**（3 天=360 折算日=1 岁、1 天=120 日=4 月、1 时辰=10 日），用整数部分
  加 `1e-9` 微容差（抵消 double JD ~2.46e6 处 ULP≈40μs 舍入抖动，测试浮点精度断言勿写 1e-12 岁级别硬线）
  做整数除法拆 `岁/月/日`（原典算例：5.25 天→630 日→`1岁9月`，3+1/12 天→370 日→`1岁0月10日`）。干支从月柱
  `sixty_cycle_index` 顺加逆减 mod 60（`stem=c%10, branch=c%12`）。交运 `start_jd_tdb` 仅为参数化比例映射
  （`year_days` 默认 365.2422），**不冒充古法闰月退补实历加日**。应用新增 `--dayun-gender`/`--dayun-year-days`/
  `--dayun-steps` 与只读 LAP `state.dayun`/`_list`（大运四柱基准跟 `--pillar-basis`，与七政大限分开）。
  **LAP 过滤返回键提醒**：带 `include` 的 `observe.snapshot` 返回列表在 `result.nodes` 下，解析写
  `res.get('objects') or res.get('nodes') or []`；见 [ADR-0574](docs/adr/0574-dayun-onset-and-cycles.md)；

- 已实现 Topocentric 地面几何视差改正与观测者高程（ADR-0575，`qizheng_core` `topocentric.hpp/.cpp`）：依据 Meeus
  《Astronomical Algorithms》第 40 章（原书算例数据公开转载于 <https://pkg.go.dev/github.com/jnflint/meeus/v3/parallax>）
  与 WGS84 椭球参数。采用精确三维向量平移（不抄 Meeus 一阶近似式）：`apparent_geocentric_ecliptic` 地心视黄道位置转
  日期真赤道向量后，减去测站向量 `P_obs`（卯酉圈半径 `N` + 高程，绕极轴旋转 `LAST = GAST + 地理经度`），再转回真黄道。
  **不修改地心 `Chart`**，作为独立对照层（占星地心/地面流派不同）。纯坐标函数收 `elevation_m`（米，[-2000,100000]），
  不改 `GeoLocation` 布局。原书算例核对误差均在 **0.05″ 内**（p.282 黄经 0.048″/黄纬 0.039″/半直径 0.039″；Example 40.a
  赤经 0.0584″/赤纬 0.0422″）；真实 LAP 海拔 8848m 时月球视差角 1574.82″→1576.99″（+0.14% 比例合理）。应用新增
  `--topo-elevation` 与只读 LAP `state.topocentric_positions`/`_list`（3 处 view 来源填）；见
  [ADR-0575](docs/adr/0575-topocentric-geometric-parallax-and-elevation.md)；

- 已实现大气折射、周日光行差与地面完整观测链（ADR-0576，扩展 `topocentric.hpp/.cpp`）：
  **前人经验（必记坑）**：① Bennett 公式（16.3）输入是**视高度**（求真高度要减去它），Sæmundsson（16.4）输入是**真高度**
  （求视高度直接加它）——别把真高度喂给 Bennett（地平处会高估约 5.5′）；② Sæmundsson 公式在 **`h = -5.11°` 处发散**，
  JPL Horizons 把公式输入钳到 `-1°`，但直接把 `R(-1°)` 常数加到天底（如高度 -61°）会产生不合理抬升，故本库默认
  `TaperLinearlyToZero`（向天底线性衰减到 0），保留 `ClampConstant`/`Error` 可选；③ 天顶/极点角度用 `asin` 会被导数无穷
  放大 `1e-16` 点积误差到 `1e-6°`，**统一用 `atan2(z, sqrt(x²+y²))`**。折射不改变方位，用局部东/北/天顶三轴重构方向向量。
  周日光行差用精确向量 `u_app = normalize(u + v_obs/c)`（`v_obs = Ω×r_obs`），赤道常数实测 0.32000″。
  原书 Example 16.a 核对：Bennett(0.5°)=28.7537′（原书 28.754′）、Sæmundsson(33.2463′)=24.6181′（原书 24.618′）。
  折射在观测链中默认关闭，应用新增 `--obs-aberration`/`--obs-refraction`/`--obs-pressure`/`--obs-temp` 与只读 LAP
  `state.observed_positions`/`_list`；见 [ADR-0576](docs/adr/0576-refraction-and-diurnal-aberration-chain.md)；

- 已实现八字十神与地支藏干/本气十神（ADR-0577，`qizheng_core` `ten_gods.hpp/.cpp`）：十神用 `wuxing_generates`/
  `wuxing_overcomes` + 天干索引奇偶判阴阳（甲=0 偶为阳，`stem/2` 映射 `WuXing`）。藏干各书存在司事天数与中/余气
  标签异说（《三命通会》司事篇甚至含亥藏戊 5 日说），故**严格采用《渊海子平》歌诀天干集合**（子癸、丑辛癸己、
  寅甲丙戊、卯乙、辰乙戊癸、巳庚丙戊、午丁己、未乙己丁、申庚壬戊、酉辛、戌辛丁戊、亥壬甲），**首项恒为本气**，
  其余项按天干序仅作稳定排列（文档声明不表示中/余气权重）；地支十神按本气干算（如甲见子=癸正印，不能按子支
  阳支当阳水算成偏印！）。应用直接复用 `four_pillars_basis->pillars` 生成 20 条视图与只读 LAP `state.ten_gods`/`_list`。
  **⚠️ LAP 列表格式经验（必守）**：所有 `entries` 条目内部**严禁出现 `" · "`**（会与 `entries_text` 列表连接符冲突，
  导致客户端 `split(" · ")` 切出多余段——本轮冒烟实测 20 条被切出 28 段才发现！统一用括号内嵌格式，并在测试中
  断言每条不含 `" · "`）；见 [ADR-0577](docs/adr/0577-four-pillars-ten-gods-and-hidden-stems.md)；

- 已实现干支基础关系与纳音专名（ADR-0578，`qizheng_core` `ganzhi_relations.hpp/.cpp`）：
  **原典异名/异说核对（重要）**：① 纳音名在《三命通会》（艺术典卷 595）原书作「路傍土/白镴金/井泉水/砂中金/覆灯火/
  砂中土」，现代通行名常作「路旁土/白蜡金/泉中水/沙中金/佛灯火/沙中土」——提供 `nayin_name`（通行）与
  `nayin_sanming_name`（原书）两个函数，用 `cycle_index/2` 索引且测试核对后缀五行字与 `nayin_element` 100% 一致。
  ② 《三命通会》论三刑正文中寅巳申/丑戌未的「无恩/恃势」称号与所引《三车一览》注文互相对调，且天干戊己冲有
  「一云戊己无冲」异说、地支六破有版本异说、午未合原注「午日未月」——故只做无争议配对与**无方向相刑** `branches_punish`
  （寅巳申两两异支、丑戌未两两异支、子卯互刑（子子卯卯不算）、辰午酉亥同支自刑），不实现六破、天干冲或刑名别名。
  六合对称公式 `b' = (13 - b) % 12` 可一行核对六对（子丑、寅亥、卯戌、辰酉、巳申、午未）。应用复用基准四柱生成
  10 条视图与只读 LAP `state.ganzhi_relations`/`_list`；见 [ADR-0578](docs/adr/0578-ganzhi-relations-and-nayin-names.md)；

- 已实现 ACG 地理线交点 Crossings（ADR-0579，`western.hpp/.cpp` `qizheng_core`）：公开概念依据 Hali ACG 指南
  <https://haliknows.com/wanderlines/guide/astrocartography-line-crossings-and-parans>（Crossings 是两颗**不同**行星
  线交汇的精确经纬度点，Parans 是纬度带——与 ADR-0261 互补；仅取公开概念，不碰第三方代码/Swiss Ephemeris）。
  解析曲线 `λ(φ)`（复用 ADR-0201 `astrocartography` 的 RA/δ 与 GAST：ASC 经度 `RA − H − GAST`、DSC 取 `RA + H`）
  粗扫变号（排除 ±180° 回绕）后二分求根。**只计不同星体**线对（`a.body != b.body`，排除同一星在极圈截止边界 MC=AC
  的相切点），最多 720 对；经度值域 `(-180,180]`。测试独立验证交点处两星角点方程成立（用 `sin(H)` 判东西半球避免
  ±180° 归一歧义），闭式算例误差 7e-15°。应用 `make_western_acg_crossings_view_model` + 只读 LAP `state.acg_crossings`/`_list`；
  见 [ADR-0579](docs/adr/0579-western-astrocartography-crossings.md)；

- 已实现干支五行阴阳与十干十二长生双口径（ADR-0580，`qizheng_core` `ganzhi_nature.hpp/.cpp`）：复用 `shensha.hpp` 的
  `LongLifeStage` 枚举（但**不要与 `shensha.long_life` 混用**——后者是按地支索引的神煞纳音长生数组！）。两派显式枚举：
  `YinYangSeparate`（《三命通会》阳生阴死：长生口诀甲亥乙午丙戊寅丁己酉庚巳辛子壬申癸卯，阳顺阴逆）与 `WuXingShared`
  （《滴天髓》任氏五行四长生：甲乙亥、丙丁戊己寅、庚辛巳、壬癸申，全顺行）。好测试不变量：**`YinYangSeparate` 下十干
  「临官」(stage=3) 恒等于本干禄位**（甲寅乙卯丙巳丁午戊巳己午庚申辛酉壬亥癸子），而混用四长生则阴干临官不在禄（原典原话）。
  **区分**：地支本身阴阳（午为阳支）≠ 本气藏干阴阳（午藏丁阴干）！应用 `--long-life-rule` 与只读 LAP
  `state.stem_longevity`/`_list`；见 [ADR-0580](docs/adr/0580-ganzhi-nature-and-stem-longevity.md)；

- 已实现《宿曜经》二十七宿三九关系与农历本命宿/值日宿（ADR-0581，`qizheng_core` `suyao.hpp/.cpp`）：27 宿环（**不含牛宿**：斗7 后接女8）用 `int 0..26` 索引（避免危/胃/尾同音枚举重名）；三九偏移 `k=(t−m)%27` 的 `0/9/18` 为命/业/胎，其余 `k%9=1..8` 为荣衰安危成坏友亲。农历望宿写死 12 项表（正月翼25、二月角0……十二月星23），值日/本命宿 `(W+d−15)%27` 与加十三 `(W+d+12)%27` 恒等。
  **原典红线**：① 原书正文 27 宿略算法与经后附**含牛 28 宿《大唐月建图》**（正月朔虚、二月朔室）是两套不同表，严禁混用；② **闰月**配宿原书正文无统一规则，`is_leap_month=true` 必须显式报错（不可静默按平月）；③ 传本对业宿吉凶记载相反（“所作皆吉祥” vs “所作善恶亦不成就”），**不做吉凶断语**。
  **工程坑（已踩并验证）**：应用 `ChartRequest` 的 `jd_tdb` 与 `jd_ut1` 分别存储——**只传 `--jd-tdb` 时 `request.jd_ut1` 不会自动同步**（保留默认 `2461000.5`=2025-11-21），导致读 `civil_from_ut1_jd(request.jd_ut1)` 的旧代码（如 `view_model.cpp` 的 `birth_lunar_text`）拿到的是默认日期而非 `--jd-tdb` 日期！需要盘时刻公历/农历日期时应像 `fill_suyao_view` 一样用 `ut1_jd_from_tdb(target.chart.request.jd_tdb)` 显式推导 UT1。应用 `--suyao-natal` 与只读 LAP `state.suyao`/`_list`；见 [ADR-0581](docs/adr/0581-suyao-27-mansion-three-nine-and-birth-mansion.md)；

- 已实现子平四柱神煞（ADR-0584，`qizheng_core` `ziping_shensha.hpp/.cpp`）：**与 `shensha.hpp` 七政果老 99 神煞表完全区分**
  （七政 `ShenshaInput` 只有年干/年支/月支/时支，无日干日支，表里存的是宫位序号不是地支！同名神煞如文昌/天乙/咸池不可拿七政表数组当地支索引！）。
  **原典易错点（已排雷）**：① 天乙昼夜表（《命理探源》引曹震圭）：昼贵「甲戊未、乙申、丙酉、丁亥、己子、庚丑、辛寅、壬卯、癸巳」，夜贵「甲戊丑、乙子、丙亥、丁酉、己申、庚未、辛午、壬巳、癸卯」
  （注意甲昼未/夜丑、庚昼丑/夜未相反；昼+夜两支并集恰等于通行通查两支！）；通查另有「甲戊庚牛羊」vs「甲戊兼牛羊」异说。② 天德歌诀是「**五乾**六甲上、**七癸**八艮逢」——**五月午月天德是乾(亥)，不是癸**（网页简表常误写“五癸”）；卦位映射《渊海子平》坤=申乾=亥艮=寅巽=巳，《考原》取墓库未戌丑辰——用 `TiandeRule` 显式枚举，且 `TiandePoint::is_stem` 标明查四干还是查四支（卯/午/酉/子月得的是地支，不能去查天干！）。③ 文昌甲在巳（刻本注文“甲见己”是巳/己讹字）。
  **跨模块黄金不变量（测试已锁死）**：禄神支 == `YinYangSeparate` 临官支；三合系神煞与月德阳干（丙/壬/庚/甲）在 `WuXingShared` 下的十二长生全恒等：长生六冲=驿马、沐浴=咸池、墓=华盖、帝旺=将星、绝=劫煞、临官=亡神。
  **起例不武断**：三合系有传统年支起与今法日支起两派——基础函数吃 `ref_branch`，汇总报告同时给 `year_ref_*` 和 `day_ref_*` 目标支，掩码由 `sanhe_ref_by_day_branch` 选定；月德查四干，红鸾天喜孤辰寡宿专取年支（孤辰寡宿按**三会方**而非三合）。
  应用 `--shensha-*` 参数与只读 LAP `state.ziping_shensha`/`_list`；见 [ADR-0584](docs/adr/0584-ziping-shensha-separate-from-qizheng-99-tables.md)；

- 已实现天干通根与藏干透出查询（ADR-0585，`qizheng_core` `stem_roots.hpp/.cpp`）：基于 `earthly_branch_hidden_stems`（首项本气、其余按干序）做纯集合运算。
  **原典要点与避坑**：① 《子平真诠》明判「**乙逢戌、丁逢丑不作此论，以戌中无藏木、丑中无藏火也**」——通根必须按地支**实际藏干是否含同五行干**判，严禁把戌当木库给乙木直接通根（本气/余气细分因权重异文不打分，用 `exact_stem_root`（含本干字）/`main_qi_root`（首项本气同五行）/`same_wuxing_root`（含同五行藏干）三个客观布尔量无损表达，满足 `exact⊆same`、`main_qi⊆same`）；② 通根强弱与阴长生作根在《子平真诠》原文（“阴长生不作此论”）与徐乐吾评注间有明确异文，**绝不内置根强弱分数**；③ 透干按**藏干字面相等于四柱天干**判（不是透同五行），同时给 `exposed_mask`（四柱全干）与 `other_pillars_exposed_mask`（清掉本柱位 bit `~(1u<<b)`）消歧；④ 藏干顺序首项本气、其余按天干枚举序（所以戌藏干代码输出 `戊、丁、辛` 而非歌诀字序 `戊、辛、丁`——测试断言别按歌诀字序猜）。
  只读 LAP `state.stem_roots_exposure`/`_list`（复用基准四柱，无新参数）；见 [ADR-0585](docs/adr/0585-stem-roots-and-hidden-stem-exposure.md)；

- 已实现行星合日/冲日、内行星上下合与日月朔望搜索（ADR-0582，`qizheng_core` `planetary_sun.hpp/.cpp`）：`find_sun_elongation_events`（支持除太阳外九颗十曜）
  用连续展开相对坐标差 + 二分 60 次；上/下合分类用**黄经相对角速度** `d(λp−λsun)/dt`（`>0` 上合、`<0` 下合，跨坐标口径不变），内行星不搜冲类目标。
  **关键天文/历表口径调研结论（务必记住）**：① `apparent_geocentric_ecliptic` 是含周年光行差（κ≈20.5″）与光行时的**视位置**，In-The-Sky 等预报表多用**几何位置**，两者合冲时刻相差约 **+4~8 分钟**（正常，非 bug！）；② **赤经合≠黄经合**：黄纬投影调制可使赤经差曲线在零轴擦边或偏移，两口径事件数在窗口边界附近可差 1，且大黄纬时时刻可差数日——实测 2025-03 金星下合（黄纬 −8.41°）赤经下合比黄经下合**早 2.30 天**；③ 公开网页抓数据防坑：In-The-Sky 搜索列表存在时区标签与缓存错位的行（如把 BST 标成 GMT 差 1 小时），Gulf 等新闻里的时刻可能是“拍摄时刻”——**只取多个带明确偏移量的时区标注（如 JST/GMT-03/CEST）换算后完全一致的 UTC 值**，外部断言容差设 ±15 分钟，内部残差断言 <1e-8°。
  **Python 写文件脚本纪律**：向待写列表 `out` 追加文件时绝不用 `out[-1] = ...` 覆盖（本轮曾因此把 `main.cpp` 项覆盖成 `app_test` 导致主程序静默漏改）！统一 `out.append(...)`，落盘前 `assert len({p for p,_ in out}) == len(out)`，改完 grep 验证 `main.cpp` 确实含新符号。
  应用 `--sun-elongation-body`/`--sun-elongation-frame` 与只读 LAP `state.sun_elongation`/`_list`；见 [ADR-0582](docs/adr/0582-planetary-sun-conjunctions-elongation-events.md)；

- 已实现行星距角/圆面相位/视直径与内行星大距搜索（ADR-0583，`qizheng_core` `planetary_phase.hpp/.cpp`）：`planetary_phase_at` 算瞬时黄经距角、球面角距、
  相位角（**顶点在行星**，Sun–Planet–Earth：下合 i=180°/照亮 0、上合 i=0°/照亮 1）与赤道视直径 `2·asin(R_eq/d)`；`find_greatest_elongation_events` **仅支持水星/金星**，
  默认黄经距角极值口径（大英百科定义），可选球面角距极值口径。
  **数值经验（实测铁证）**：光滑极大值处**纯函数值比较的黄金分割收敛下限是 `sqrt(ε/|f″|)`（约 `1.8e-7` 天 ≈ 15 毫秒）**，缩进 ulp 噪声平台后函数值相等会抖动卡住！
  正确做法是在粗采样局部峰邻域 `[t_{k-1}, t_{k+1}]` 内直接对**中心差分导数**二分 50 次（对称差分在真极值点严格为 0），精度直达 `<1e-10` 天（测试断言 `<1e-10` 天通过）。
  **实测规律与命名区分**：① 大距是极值点（一阶导数 0），视位置与几何位置口径差仅造成二阶微小偏移——程序大距时刻与 In-The-Sky 官方大距表最大差仅 **0.90 分钟（约 54 秒）**（远小于合冲的 4–8 分钟！），视直径差最大仅 **0.042″**（外测容差收至 ±2 分钟/±0.08″）；② 金星东西大距间隔约 292 天的一半（东到西约 140 天），812 天窗口金星大距可能只有 **2** 次，别拍 `>=3`；③ **LAP 命名区分**：既有 `state.planetary_phases` 是 ADR-0222 的黄经相位（东出/西入），本轮圆面相位（照亮比例）用 `state.planet_disk_phase`，切勿只差一个字母混淆！
  应用 `--elongation-measure`/`--greatest-elongation-days` 与只读 LAP `state.planet_disk_phase`/`_list`、`state.greatest_elongation`/`_list`；见 [ADR-0583](docs/adr/0583-planetary-phase-and-greatest-elongation.md)；

## 工作方式

- 每个可运行里程碑：构建/测试通过 → 更新文档 → `git commit` → `git push origin main`；
- 不在仓库中存放星历数据、密钥或本机绝对路径；
- 需要改变许可证、数据来源、精度口径或架构边界时，先写 ADR 或更新本文件；
- 公开仓库：<https://github.com/wrz1911/qizheng>。

## 调研记录

- **APC 闭式实现与 Placidus 极圈拒绝（2026-12-28，已实现）**：
  APC 剩余高纬差异源于矢量交点几何与 Swiss `apc_sector` 闭式不一致；
  本轮按公开闭式重写 APC（保留极区整体翻转），并为 Placidus 补上
  极圈显式拒绝。验证：APC 1008 组网格与 Swiss 2.10.03 一致
  （2.6e-11°）、22 宫制高纬网格全匹配或双方报错；三套构建、CTest、
  文档链接与 LAP 通过。决定见
  [ADR-0521](docs/adr/0521-western-apc-closed-form-and-placidus-polar.md)。
- **西洋宫制极区收尾（2026-12-28，已实现）**：
  ADR-0519 修正极区上升点后，高纬网格仍显示 C/R/T 与 APC 的极区口径
  差异。本轮为 C/R/T 增加“极区且原始 AC−MC 为负时除 1/7 外全部加 180°”
  的收尾，APC 改为原始轴计算并整体加 180°。验证：新增 C/R/T/APC 六组
  Swiss 2.10.03 参考；22 宫制高纬网格中 C/R/T 全匹配、APC 由 90 降至
  86 例差异且无回退；三套构建、CTest、文档链接与 LAP 通过。决定见
  [ADR-0520](docs/adr/0520-western-polar-house-flips.md)。
- **修正极区上升点（2026-12-28，已实现）**：
  Sunshine 实现中发现 `angles()` 在极区返回下降点而非上升点。本轮保留
  原始公式为内部辅助，公开 `angles()`/`degree_angles` 增加上升点翻转、
  切线东点与边界归零；Sunshine 两解沿用原始角度；Savard-A 按 Swiss 极区
  规则交换 4/10 宫头；Pullen/Sripati/Krusinski/Savard-A 原 240°/70° 报错
  样例改为 Swiss 2.10.03 参考核对。验证：912 组 `angles()` 网格与 Swiss E
  一致（最大差 4.95e-10°）；三套构建、CTest、文档链接与 LAP 通过。决定见
  [ADR-0519](docs/adr/0519-western-polar-ascendant-correction.md)。
- **应用宫制启动选项与宫头相位 provider 视图（2026-12-28，已实现）**：
  领域已有 24 种宫制，但应用 `--house-system` 只解析两种且 LAP 状态把
  非 Placidus 一律报为 `whole_sign`。本轮把 CLI 解析扩展到全部 24 种并
  修正 LAP 状态 id；应用宫头入相/出相视图改用领域 provider 重载，
  Sunshine 两解在该视图可用。验证：app 测试与真实 LAP（Sunshine 与
  Horizontal 的宫制 id、宫头相位摘要 42/42/12 条，非法值退出 2）；
  三套构建、CTest、文档链接与 LAP 通过。决定见
  [ADR-0518](docs/adr/0518-app-house-system-options-and-cusp-view.md)。
- **西洋 Sunshine（Makransky）宫制变体（2026-12-28，已实现）**：
  Sunshine 的两个公开解中只实现了 Treindl；本轮按 Swiss 2.10.03 'i'
  追加 `SunshineMakransky`：半日弧三等分偏移、`a`/`b`/`c`/`f`/`zd`/
  `pole`/`q`/`w` 构造、只翻转上升的轴规则、南纬处理与 `|tanδtanφ| ≥ 1`
  报错；`build_chart`、provider 宫头相位与固定恒星宫头相位均支持两种
  Sunshine。验证：9 组 Swiss 2.10.03 'i' 参考样本与 5040 组网格一致
  （除双方极区错误外最大差 1.0e-10°）；桩 `build_chart` 与真实 DE440s
  集成测试；三套构建、CTest、文档链接与 LAP 通过。决定见
  [ADR-0517](docs/adr/0517-western-sunshine-makransky-house-system.md)。
- **西洋 Sunshine 宫头入相/出相（2026-12-28，已实现）**：
  ADR-0515 接入建盘后，`house_cusp_phased_aspects` 无 provider 仍对
  Sunshine 报错、`fixed_star_cusp_phased_aspects` 仍用四参。本轮新增
  provider 重载并抽取共享内部模板；两处仅在 Sunshine 时于 `jd_tdb ± 0.001`
  天以 provider 太阳视位置求太阳赤纬并走五参 `house_cusps`，其他宫制不
  增加星历调用。验证：桩测试与真实 DE440s（固定恒星宫头相位成功、首条
  application 与独立速度一致）；三套构建、CTest、文档链接与 LAP 通过。
  决定见 [ADR-0516](docs/adr/0516-western-sunshine-cusp-phased-aspects.md)。
- **西洋 Sunshine 宫制接入 build_chart（2026-12-28，已实现）**：
  ADR-0514 提供五参 `house_cusps` 与 Sunshine 几何，但 `build_chart` 仍
  调用四参，ChartOptions 设 Sunshine 会报错。本轮新增内部
  `sun_declination_for_chart`，由 provider 的太阳视黄经/黄纬（`jd_tdb`）与
  真黄赤交角求太阳视赤纬；仅在宫制为 `SunshineTreindl` 时走五参重载，
  其他宫制不增加星历调用；错误带 `houses: sun declination:`；其余四参重算
  路径保持明确报错，应用选择器/LAP/页面不变。验证：桩测试与真实 DE440s
  （太阳视赤纬 −19.917688722° 对 Swiss −19.917688698°，宫头与五参一致）；
  三套构建、CTest、文档链接与 LAP 通过。决定见
  [ADR-0515](docs/adr/0515-western-sunshine-chart-integration.md)。
- **西洋 Sunshine（Treindl）宫制（2026-12-28，已实现）**：
  缺口清单“宫制”仍记更多少见宫制；Sunshine 需要太阳视赤纬，四参
  `house_cusps` 无法表达。本轮追加 `HouseSystem::SunshineTreindl` 与五参
  重载：由升差 `AD = asin(tan δ⊙ tan φ)` 求昼/夜半日弧，各三等分后经球面
  三角投影到黄道；`上升 − 中天` 归一到 `[0, 360)` 后落在 `[180°, 360°)`
  时同时翻转上升与中天，中天在地平线下时 8 个中间宫头各加 180°；
  `c < 1e-6°` 报错；四参调用 Sunshine 报错，五参对非 Sunshine 委托四参。
  开发期以 Swiss Ephemeris 2.10.03 I（`houses_armc_ex2`，太阳赤纬为末参）
  对照：9 组参考样本差 < 1e-6°，网格 5040 组（含 96 组双方退化报错）一致；
  三套构建、CTest、文档链接与 LAP 通过。决定见
  [ADR-0514](docs/adr/0514-western-sunshine-treindl-house-system.md)。
- **应用命名动态 ayanamsa 启动选项与只读 LAP 状态（2026-12-28，已实现）**：
  ADR-0512 提供领域统一入口后，本轮按只读视图模式把 12 个命名动态
  ayanamsa 接入应用：新增视图模型与构建函数、`--dynamic-ayanamsa NAME`
  与 `state.named_dynamic_sidereal_chart`/`_list`。验证：app 测试 12 枚举
  对比与 True Citra/Spica 一致、非法枚举/NaN；真实 LAP 三例（True Citra
  24.199°、Gil Brand 22.832°、Galactic Equator mid-Mula 23.774°，启动
  8.50–8.89 秒）；三套构建、CTest、文档链接与 LAP 通过。决定见
  [ADR-0513](docs/adr/0513-app-named-dynamic-ayanamsa-view-lap-state.md)。
- **命名动态 ayanamsa 统一入口与整盘换算（2026-12-28，已实现）**：
  前几轮已有 12 个独立动态 ayanamsa 函数，但缺统一入口与整盘换算。本轮
  新增 `NamedDynamicAyanamsa` 枚举、名称、`named_dynamic_ayanamsa_deg` 与
  `named_dynamic_sidereal_chart`（含 `NamedDynamicSiderealChart`），并提取
  共享整盘换算辅助 `convert_sidereal_chart` 供 Spica/通用星定义使用（错误
  文本与行为不变）。验证：真实 DE440s 对 12 枚举逐一核对等价与整盘换算、
  非法枚举/NaN/已标记输入；三套构建、CTest、文档链接与 LAP 通过。决定见
  [ADR-0512](docs/adr/0512-western-named-dynamic-ayanamsa-entry.md)。
- **西洋恒星黄道补齐 Swiss 剩余三体系（2026-12-28，已实现）**：
  Swiss 公开 ayanamsa 表 0–46 号共 47 个预定义体系；本库此前覆盖 44 个，
  剩余 Djwhal Khul（J1900 锚点 360°−333.0369024°）、J.N. Bhasin（J1900
  锚点 360°−338.634444°）两个静态体系与 True Sheoran（δ Cnc 在
  103.49264221625° 的动态星位口径）。本轮补齐：静态两者按 P03 传播并接入
  `--ayanamsa-system`；True Sheoran 复用 True Pushya 的内部 BSC5 记录，
  错误上下文 `true sheoran ayanamsa`。验证：领域测试（锚点/名称/J2000/
  对 Lahiri 差恒定；Sheoran J2000 约 25.2306°、与 True Pushya 差
  2.50735778375°、百年变化、NaN）、应用两静态视图与真实 LAP（Djwhal
  Khul 28.721°/首条 210.201°；J.N. Bhasin 23.124°/首条 215.798°）；三套
  构建、CTest、文档链接与 LAP 通过。决定见
  [ADR-0511](docs/adr/0511-western-ayanamsa-final-three.md)。
- **西洋恒星黄道银道面动态 ayanamsa（IAU 1958、2010 银极、Ardra）（2026-12-28，已实现）**：
  Swiss 公开文档第 31/32/33 号以银道面与黄道交点定义 ayanamsa：银极黄经
  − 150°（节点在射手 0°），2010 现代银极再减 6°40′ 得 Ardra。本轮以
  公开 ICRS 银极（IAU 1958：192.85948°/+27.12825°；Liu/Zhu/Zhang 2010：
  192.9029799°/27.1031092°，A&A 2011 doi:10.1051/0004-6361/201014961）
  实现，只做 ICRS→日期真赤道→真黄道换算（无光行差/偏折），并在内部
  reduction 公开 `true_obliquity_rad`。验证：J2000 约
  30.019355°/30.072222°/23.405555°（与 Swiss 2.10.03 差约 0.0038°≈14″，
  章动口径差）；关系与百年变化（约 1.4094°，银极不在黄道上的几何效应）
  与 NaN 路径；三套构建、CTest、文档链接与 LAP 通过。决定见
  [ADR-0510](docs/adr/0510-western-galactic-equator-ayanamsas.md)。
- **西洋恒星黄道银心动态 ayanamsa（四个银心口径）（2026-12-28，已实现）**：
  Swiss 公开文档给出第 17（银心在射手 0°）、40（Cochrane，摩羯 0°）、30
  （Gil Brand，天蝎 0° 与水瓶 0° 之间黄金分割点）、36（Wilhelm，沿日期
  天极时圈把银心极投影到黄道并置于 Mula 中段 246.6667°）四个银心
  ayanamsa。本轮以公开 ICRS 的 Sgr A*（RA 266.4168371°、Dec
  −29.0078106°，0 自行）复用内部星位记录实现，未复制第三方星表；视位置
  含章动与周年光行差，故与 Swiss 的平春分点口径差约 0.004°（≈14″）。
  验证：真实 DE440s J2000 约 26.8422°/356.8422°/22.4653°/20.0352°、
  0 Cap = 0 Sag − 30°、Gil Brand = 0 Sag − 4.37694°、百年变化
  1.4020°/1.4641° 与 NaN 路径；三套构建、CTest、文档链接与 LAP 通过。
  决定见
  [ADR-0509](docs/adr/0509-western-galactic-center-ayanamsas.md)。
- **西洋恒星黄道命名动态 ayanamsa（真 Revati 与真 Pushya）（2026-12-28，已实现）**：
  Swiss 公开文档定义 True Revati（ζ Psc 恰在双鱼 29°50′）与 True Pushya
  （δ Cnc 恰在巨蟹 16°，PVRN Rao）。本库公开 60 颗目录不含这两颗星；直接
  加入会牵动全部固定恒星视图/LAP 计数，故本轮以内部 BSC5 记录（HR 361/
  HR 3461）实现两个命名动态入口，并把 `fixed_star_position` 的视位置核心
  提取为共享内部函数。验证：真实 DE440s J2000 约 20.044°/22.722°、
  百年变化约 1.3972°、本命范围与 NaN 路径；三套构建、CTest、文档链接与
  LAP 通过。决定见
  [ADR-0508](docs/adr/0508-western-true-revati-pushya-ayanamsas.md)。
- **西洋恒星黄道命名动态 ayanamsa（真 Citra 与真 Mula）（2026-12-28，已实现）**：
  ADR-0448 已提供任意固定恒星的动态 ayanamsa，Swiss Ephemeris 公开文档
  另列 “True Citra（Spica 恰在天秤 0°）”与 “True Mula（Chandra Hari，
  Mula/λ Scorpionis 位于射手 0°）”。本库目录已含 Spica 与 Shaula，无需
  新增星表项。本轮新增两个命名入口：真 Citra 等价
  `spica_ayanamsa_deg`；真 Mula 为 `normalize(Shaula 视黄经 − 240°)`，
  与通用 `star_ayanamsa_deg(..., Shaula, 240°)` 等价；错误上下文分别为
  `true citra ayanamsa`/`true mula ayanamsa`。验证：真实 DE440s 等价性、
  Shaula 恒星黄经 240°、速度与 TDB ±0.5 天中心差分、NaN 路径；真实 LAP
  `--star-defined-ayanamsa Shaula:240`（启动 8.00 秒，摘要 `恒星黄道 ·
  Shaula 定义 240.000° · 黄经偏移 24.943° · 12 锚点`，首条 `太阳 本命
  238.922° 恒星 213.979°`）；三套构建、CTest、文档链接与 LAP 通过。
  决定见 [ADR-0507](docs/adr/0507-western-named-true-ayanamsas.md)。
- **西洋恒星黄道新增剩余有锚点体系（2026-12-28，已实现）**：
  ADR-0504 后 `AyanamsaSystem` 已有 23 个体系；Swiss Ephemeris 公开
  ayanamsa 表仍列若干明确给出历元与锚点的体系：`J2000`、`J1900`、`B1950`
  零锚点，`Aryabhata 522`、`Lahiri 1940`、`Lahiri VP285`、
  `Krishnamurti-Senthilathiban`、`Lahiri ICRC`、`Skydram (Mardyks)` 与
  `Galactic Equator (Fiorenza)`。本轮按“公开锚点 + P03”模型批量实现：
  Lahiri 1940/ICRC 不使用 Newcomb 多项式（统一 P03，可能有角秒级差异），
  J2000 参考值约 0°–30.02°；应用接受十个别名。验证：领域表驱动核对锚点
  Mean、名称、J2000 范围与对 Lahiri 差恒定；应用十体系 +Mean 视图；真实
  LAP 十次启动 8.46–8.93 秒（J2000 0.362°、J1900 1.758°、B1950 1.060°、
  Aryabhata 522 20.937°、Lahiri 1940 24.204°、Lahiri VP285 24.225°、
  Krishnamurti-Senthilathiban 24.142°、Lahiri ICRC 24.219°、Skydram
  30.379°、Fiorenza 25.362°，首条太阳本命均为 238.922°）；三套构建、
  CTest、文档链接与 LAP 通过。决定见
  [ADR-0506](docs/adr/0506-western-ayanamsa-remaining-anchors.md)。
- **西洋 Horizontal（Azimuthal）宫制（2026-12-28，已实现）**：
  ADR-0281 后宫制 21 种，缺口仍列 Horizontal/Azimuthal。公开定义（Swiss
  Ephemeris 文档 5.2.9；Ralph William Holden, "The Elements of House
  Division", 1977, ch.10）把地平圈从东点起每 30° 分十二方向，第 1 宫头为
  东点（非上升点），各方向过天顶的垂直圈与黄道交点为宫头。本轮按该几何
  自行推导向量算法（φ ≥ 0 朝北、φ < 0 朝南，赤道按北半球，保证首宫头为
  东点、第 4/10 宫头为天底/中天），并在开发期以 Swiss 2.10.03 H 输出对照：
  lat 40/−30 参考样本差 < 1e-6°；同时记录 Swiss 在低南纬与部分恒星时相对
  公开定义翻转 180° 的边界，本库按定义取东点。验证：网格核对宫头
  1/2/3/5/6 的方位角、对宫与天底/中天；天顶退化与错误路径；三套构建、
  CTest、文档链接与 LAP 通过。决定见
  [ADR-0505](docs/adr/0505-western-horizontal-house-system.md)。
- **西洋恒星黄道新增巴比伦黄道零点六体系（2026-12-28，已实现）**：
  ADR-0503 已加入六个印度体系，缺口清单仍列其他 ayanamsa。Swiss
  Ephemeris 公开 ayanamsa 表还列出巴比伦黄道零点重建：`Babylonian/Kugler
  1/2/3`、`Babylonian/Huber`（Huber 1958）、`Babylonian/Eta Piscium`（η
  Psc 上中天为零点）、`Babylonian/Aldebaran = 15 Tau`（公元前 100 年
  Aldebaran 在金牛 15°），锚点与历元明确。本轮按“公开锚点 + P03”模型
  实现：负值归一化、P03 传播、True 加 IAU 2000B；J2000 约 23.53°–25.78°；
  应用接受六个别名。验证：领域表驱动核对锚点 Mean、名称、J2000 范围
  （Kugler 1 23°..24°、其余 24°..25.5°、Kugler 3 25°..26.5°）与对 Lahiri
  差恒定；应用六体系 +Mean 视图；真实 LAP 六摘要（Kugler 1 23.895°、
  Kugler 2 25.295°、Kugler 3 26.145°、Huber 25.095°、Eta Piscium 24.884°、
  Aldebaran 25.120°，首条太阳本命 238.922°，启动 8.45–9.08 秒）；三套
  构建、CTest、文档链接与 LAP 通过。决定见
  [ADR-0504](docs/adr/0504-western-ayanamsa-babylonian-reconstructions.md)。
- **西洋恒星黄道新增 499 CE 印度六个体系（2026-12-28，已实现）**：
  ADR-0502 已加入 Vettius Valens，缺口清单仍列其他 ayanamsa。Swiss
  Ephemeris 公开 ayanamsa 表给出以 21 Mar 499 CE（mean equinox of date，
  Ujjain）为零点的一组印度体系：`Suryasiddhanta`、`Suryasiddhanta,
  mean Sun`、`Aryabhata`、`Aryabhata, mean Sun`、`SS Revati`、`SS Citra`；
  锚点分别为 0°、−0.21463395°、0°、−0.23763238°、−0.79167046°、
  2.11070444°（历元 JD 1903396.8128654 / 1903396.7895321 TT）。本轮按
  “公开锚点 + P03”模型批量实现：负值归一化、P03 传播、True 加 IAU 2000B；
  J2000 约 20.10°–23.01°；应用接受六个别名。验证：领域表驱动核对锚点
  Mean、名称、J2000 范围（前四者 20°..22°、SS Revati 20°..21°、SS Citra
  22°..24°）与对 Lahiri 差恒定；应用六体系 +Mean 视图；真实 LAP 六摘要
  （Suryasiddhanta 21.257°、Suryasiddhanta, mean Sun 21.042°、Aryabhata
  21.257°、Aryabhata, mean Sun 21.019°、SS Revati 20.465°、SS Citra
  23.367°，首条太阳本命均为 238.922°，启动 8.51–9.10 秒）；三套构建、
  CTest、文档链接与 LAP 通过。决定见
  [ADR-0503](docs/adr/0503-western-ayanamsa-indian-499ce.md)。
- **西洋恒星黄道新增 Vettius Valens 体系（2026-12-28，已实现）**：
  ADR-0501 已加入 Babylonian/Britton，缺口清单仍列其他 ayanamsa。Swiss
  Ephemeris 公开 ayanamsa 表的 `Vettius Valens` 行给出 1 Jan 150 CE（儒略
  历；JD 1775845.5 TT）的锚点 −2.9422°，并注明由 Holden 1995 p.12 的
  Valens 历元导出，取月交点口径。本轮按本库“公开锚点 + P03”模型实现：
  锚点 −2.9422° 经归一化（Mean 为 `357°03′28″`），P03 传播，True 加
  IAU 2000B，J2000 约 22.6°；应用接受 `vettius-valens`/`valens`。
  验证：领域锚点 Mean 精确 360°−2.9422°、名称、J2000 在 20°..30°、与 Lahiri
  差恒定；应用 VettiusValens+Mean 视图；真实 LAP `恒星黄道 · Vettius
  Valens · 平 · 黄经偏移 23.157° · 12 锚点`（首条 `太阳 本命 238.922°
  恒星 215.765°`，启动 8.39 秒）；三套构建、CTest、文档链接与 LAP 通过。
  决定见
  [ADR-0502](docs/adr/0502-western-ayanamsa-vettius-valens.md)。
- **西洋恒星黄道新增 Babylonian/Britton 体系（2026-12-28，已实现）**：
  ADR-0494 已加入 Sassanian，缺口清单仍列其他 ayanamsa。Swiss Ephemeris
  公开 ayanamsa 表的 `Babylonian/Britton` 行给出 1 Jan 1 BCE（儒略历，
  天文年 0；JD 1721057.5 TT）的锚点 −3.2°，并引用 John P. Britton 2010
  （Arch. Hist. Exact Sci. 64:617–663, p.630）。本轮按本库“公开锚点 + P03”
  模型实现：锚点 −3.2° 经归一化（Mean 为 `356°48′`），P03 传播，True 加
  IAU 2000B，J2000 约 24.62°；应用接受 `babylonian-britton`/`britton`。
  验证：领域锚点 Mean 精确 360°−3.2°、名称、J2000 在 20°..30°、与 Lahiri
  差恒定；应用 BabylonianBritton+Mean 视图；真实 LAP `恒星黄道 ·
  Babylonian/Britton · 平 · 黄经偏移 24.977° · 12 锚点`（首条 `太阳 本命
  238.922° 恒星 213.945°`，启动 7.16 秒）；三套构建、CTest、文档链接与
  LAP 通过。决定见
  [ADR-0501](docs/adr/0501-western-ayanamsa-babylonian-britton.md)。
- **应用四辅助点相位语义视图及只读 LAP 状态（2026-12-28，已实现）**：
  ADR-0499 已提供 `auxiliary_point_aspects`，但应用与 LAP 没有对应视图。
  本轮新增 `WesternAuxiliaryPointAspectViewModel` 与
  `make_western_auxiliary_point_aspect_view_model`，每条
  `<第一锚点> <相位中文名> <第二锚点> 分离 …° 容许 …°`、摘要
  `十曜与四辅助点 · N 条黄经相位`；`WesternViewModel` 追加
  `auxiliary_point_aspects`，主程序本命视图初始与每次重建后以默认容许度
  调用（失败打印 `辅助点相位视图失败` 并留空）；LAP 新增
  `state.auxiliary_point_aspects`/`state.auxiliary_point_aspects_list`；
  不改页面或交互搜索面板。验证：app 测试（独立拼装、半六合 8°、错误
  路径）与真实 LAP（47 条、1578 字符，首条 `太阳 合相 月亮 分离 7.779°
  容许 7.779°`，启动 8.96 秒）；三套构建、CTest、文档链接与 LAP 通过。
  决定见
  [ADR-0500](docs/adr/0500-app-auxiliary-point-aspects-view-lap-state.md)。
- **西洋四辅助点参与黄经相位（2026-12-28，已实现）**：
  `Chart::aspects`、`chart_point_aspects`、`house_cusp_aspects`、
  `lunar_point_aspects` 与 `hermetic_lot_aspects` 均不含四辅助点，缺口
  清单仍列“辅助点等参与相位”。本轮新增 `auxiliary_point_aspects`：十曜 +
  四辅助点 14 个 `AspectPatternAuxiliaryPointMember`，复用
  `auxiliary_points` 与 `match_aspect`/`AspectOrbs`，逐对取最佳相位、按
  枚举序排列，回显 `aspect_orbs` 与 GAST/交角/纬度；不写入 `Chart`，不含
  应用/LAP。验证：桩（独立四点核对、半六合 8°、错误路径）与真实 DE440s
  （逐事件独立重算、半六合、错误路径）；`qizheng.western` 2.12 秒、
  `qizheng.chart_jpl` 4.26 秒；三套构建、CTest、文档链接与 LAP 通过。
  决定见 [ADR-0499](docs/adr/0499-western-auxiliary-point-aspects.md)。
- **应用七赫尔墨斯点相位语义视图及只读 LAP 状态（2026-12-28，已实现）**：
  ADR-0497 已提供 `hermetic_lot_aspects`，但应用与 LAP 没有对应视图。本轮
  新增 `WesternHermeticLotAspectViewModel` 与
  `make_western_hermetic_lot_aspect_view_model`，每条
  `<第一锚点> <相位中文名> <第二锚点> 分离 …° 容许 …°`、摘要
  `十曜与七赫尔墨斯点 · 昼/夜盘 · N 条黄经相位`；`WesternViewModel` 追加
  `hermetic_lot_aspects`，主程序本命视图初始与每次重建后以默认容许度调用
  （失败打印 `赫尔墨斯点相位视图失败` 并留空）；LAP 新增
  `state.hermetic_lot_aspects`/`state.hermetic_lot_aspects_list`；不改页面
  或交互搜索面板。验证：app 测试（独立拼装、半六合 8°、错误路径）与真实
  LAP（55 条、1830 字符，首条 `太阳 合相 月亮 分离 7.779° 容许 7.779°`，
  启动 8.88 秒）；三套构建、CTest、文档链接与 LAP 通过。决定见
  [ADR-0498](docs/adr/0498-app-hermetic-lot-aspects-view-lap-state.md)。
- **西洋七赫尔墨斯点参与黄经相位（2026-12-28，已实现）**：`Chart::aspects`、
  `chart_point_aspects`、`house_cusp_aspects` 与 `lunar_point_aspects` 均
  不含七赫尔墨斯点，缺口清单仍列“七赫尔墨斯点等参与相位”。本轮新增
  `hermetic_lot_aspects`：十曜 + 七赫尔墨斯点 17 个
  `AspectPatternLotMember`，复用 `hermetic_lots` 与
  `match_aspect`/`AspectOrbs`，逐对取最佳相位、按枚举序排列，回显
  `aspect_orbs` 与 `day_chart`；不写入 `Chart`，不含应用/LAP。验证：桩
  （独立七点核对、半六合 8°、错误路径）与真实 DE440s（逐事件独立重算、
  半六合、错误路径）；`qizheng.western` 2.17 秒、`qizheng.chart_jpl`
  4.32 秒；三套构建、CTest、文档链接与 LAP 通过。决定见
  [ADR-0497](docs/adr/0497-western-hermetic-lot-aspects.md)。
- **应用月球虚点相位语义视图及只读 LAP 状态（2026-12-28，已实现）**：
  ADR-0495 已提供 `lunar_point_aspects`，但应用与 LAP 没有对应视图。本轮
  新增 `WesternLunarPointAspectViewModel` 与
  `make_western_lunar_point_aspect_view_model`，每条
  `<第一锚点> <相位中文名> <第二锚点> 分离 …° 容许 …°`、摘要
  `十曜与六月球虚点 · 真交点 · N 条黄经相位`；`WesternViewModel` 追加
  `lunar_point_aspects`，主程序本命视图初始与每次重建后以
  `NodeModel::TrueNode` 与默认容许度调用（失败打印 `月球虚点相位视图失败`
  并留空）；LAP 新增 `state.lunar_point_aspects`/
  `state.lunar_point_aspects_list`；不改页面或交互搜索面板。验证：app
  测试（独立拼装、半六合 8°、错误路径）与真实 LAP（65 条、2199 字符，首条
  `太阳 合相 月亮 分离 7.779° 容许 7.779°`，启动 8.55 秒）；三套构建、
  CTest、文档链接与 LAP 通过。决定见
  [ADR-0496](docs/adr/0496-app-lunar-point-aspects-view-lap-state.md)。
- **西洋月球虚点参与黄经相位（2026-12-28，已实现）**：`Chart::aspects`、
  `chart_point_aspects` 与 `house_cusp_aspects` 均不含月球虚点，缺口清单
  仍列“月球虚点等参与相位”。本轮新增 `lunar_point_aspects`：十曜 + 六月球
  虚点 16 个 `AspectPatternMember`，复用 `lunar_point_positions` 与
  `match_aspect`/`AspectOrbs`，逐对取最佳相位、按枚举序排列，回显
  `aspect_orbs` 与 `node_model`；不写入 `Chart`，不含应用/LAP。验证：桩
  （默认 31 条、半六合 37 条含 6 条、错误路径）与真实 DE440s（逐事件
  独立重算、半六合 8° 出现 SemiSextile、错误路径）；`qizheng.western`
  2.17 秒、`qizheng.chart_jpl` 4.26 秒；三套构建、CTest、文档链接与 LAP
  通过。决定见
  [ADR-0495](docs/adr/0495-western-lunar-point-aspects.md)。
- **西洋恒星黄道新增 Sassanian 体系（2026-12-28，已实现）**：ADR-0489 已
  加入 Hipparchos，缺口清单仍列其他 ayanamsa。Swiss Ephemeris 公开
  ayanamsa 表的 `Sassanian` 行给出 JD 1927135.8747793 TT（约公元 564 年
  3 月 18 日）的零 ayanamsa 锚点（0°）。本轮按本库“公开锚点 + P03”模型
  实现：锚点 0°，P03 传播，True 加 IAU 2000B，J2000 约 19.99°；应用接受
  `sassanian`。验证：领域锚点 Mean 精确 0°、名称、J2000 在 15°..25°、
  与 Lahiri 差恒定；应用 Sassanian+Mean 视图；真实 LAP `恒星黄道 ·
  Sassanian · 平 · 黄经偏移 20.355° · 12 锚点`（首条 `太阳 本命 238.922°
  恒星 218.567°`，启动 9.04 秒）；三套构建、CTest、文档链接与 LAP 通过。
  决定见 [ADR-0494](docs/adr/0494-western-ayanamsa-sassanian.md)。
- **应用流年星体之间相位语义视图及只读 LAP 状态（2026-12-28，已实现）**：
  ADR-0492 已提供 `find_transit_pair_aspects`，但应用与 LAP 没有对应
  视图。本轮新增 `WesternTransitPairAspectViewModel` 与
  `make_western_transit_pair_aspect_view_model`，每条
  `<UT1 民用时间> UT1 太阳 相位中文名 月亮 分离 …° 容许 …°`、摘要
  `流年 太阳—月亮 · N 条黄经相位`；`WesternViewModel` 追加
  `transit_pair_aspects`，主程序本命视图初始与每次重建后以流年
  太阳—月亮、本命起 365.2422 天调用（失败打印 `流年星体间相位视图失败`
  并留空）；LAP 新增 `state.transit_pair_aspects`/
  `state.transit_pair_aspects_list`；不改页面或交互搜索面板。验证：
  app 测试（独立拼装、半六合、错误路径）与真实 LAP（99 条、5566 字符，
  首条 `2025-11-25 17:27:32 UT1 太阳 六合 月亮 分离 60.000° 容许
  0.000°`，启动 8.57 秒）；三套构建、CTest、文档链接与 LAP 通过。决定见
  [ADR-0493](docs/adr/0493-app-transit-pair-aspects-view-lap-state.md)。
- **西洋流年星体之间相位范围搜索（2026-12-28，已实现）**：
  `find_transit_aspects`/`find_transit_angle_aspects`/
  `find_transit_house_cusp_aspects` 都覆盖流年→本命；缺口清单仍列流年
  星体之间的相位。本轮新增 `find_transit_pair_aspects`：对
  `first_body - second_body` 的相对黄经展开求根，复用
  `TransitSearchOptions`/`AspectOrbs`，按 `jd_tdb`→`kind` 排序并去重，
  两星须为不同 `kBodyOrder` 十曜，不读取本命盘。验证：桩（太阳—月亮
  30 天 8 条，半六合 10 条含 2 条，错误路径）与真实 DE440s（60 天
  太阳—月亮、独立重算双向黄经/角距/根残差 `1e-4°`、升序与去重、半六合、
  错误路径）；`qizheng.western` 2.17 秒、`qizheng.chart_jpl` 4.32 秒；
  三套构建、CTest、文档链接与 LAP 通过。决定见
  [ADR-0492](docs/adr/0492-western-transit-pair-aspect-search.md)。
- **应用流年宫头相位语义视图及只读 LAP 状态（2026-12-28，已实现）**：
  ADR-0490 已提供 `find_transit_house_cusp_aspects`，但应用与 LAP 没有
  对应视图。本轮新增 `WesternTransitHouseCuspAspectViewModel` 与
  `make_western_transit_house_cusp_aspect_view_model`，每条
  `<UT1 民用时间> UT1 太阳 相位中文名 第N宫头 分离 …° 容许 …°`、摘要
  `流年 太阳 · 十二宫头 · N 条黄经相位`；`WesternViewModel` 追加
  `transit_house_cusp_aspects`，主程序本命视图初始与每次重建后以流年
  太阳、本命起 365.2422 天调用（失败打印 `流年宫头相位视图失败` 并留空）；
  LAP 新增 `state.transit_house_cusp_aspects`/
  `state.transit_house_cusp_aspects_list`；不改页面或交互搜索面板。
  验证：app 测试（独立拼装、半六合、错误路径）与真实 LAP（96 条、5613
  字符，首条 `2025-11-22 08:04:00 UT1 太阳 六合 第2宫头 分离 60.000°
  容许 0.000°`，启动 8.52 秒）；三套构建、CTest、文档链接与 LAP 通过。
  决定见
  [ADR-0491](docs/adr/0491-app-transit-house-cusp-aspects-view-lap-state.md)。
- **西洋流年宫头相位范围搜索（2026-12-28，已实现）**：ADR-0487 只覆盖
  流年→本命上升/中天，缺口清单仍列流年对本命十二宫头。本轮按其根搜索
  模式新增 `find_transit_house_cusp_aspects`：目标为本命十二宫头固定
  黄经，`house` 1..12，复用 `TransitSearchOptions`/`AspectOrbs`，按
  `jd_tdb`→`house`→`kind` 排序并去重；仅读宫头表，不读 `Chart::angles`，
  与角度搜索在 cusp1=asc/cusp10=mc 时交叉一致。验证：桩（北京 2025
  Placidus 10 条、半六合 11 条、0.25 天步长、错误路径）与真实 DE440s
  （400 天太阳、独立重算黄经/角距/根残差 `1e-4°`、覆盖十二宫头、半六合、
  排序与去重、与角度事件交叉一致、错误路径）；`qizheng.western` 2.17 秒、
  `qizheng.chart_jpl` 4.47 秒；三套构建、CTest、文档链接与 LAP 通过。
  决定见
  [ADR-0490](docs/adr/0490-western-transit-house-cusp-aspect-search.md)。
- **西洋恒星黄道新增 Hipparchos 体系（2026-12-28，已实现）**：ADR-0486 已
  加入 De Luce，缺口清单仍列其他 ayanamsa。Swiss Ephemeris 公开 ayanamsa
  表的 `Hipparchos` 行给出 JD 1674484.0 TT（约公元前 128 年）的锚点
  −9°20′（−9.33333°）。本轮按本库“公开锚点 + P03”模型实现：该负值锚点经
  归一化（Mean 为 `350°40′00″`），P03 传播，True 加 IAU 2000B，J2000
  约 20.38°；应用接受 `hipparchos`/`hipparchus`。验证：领域锚点 Mean
  精确、名称、J2000 在 15°..25°、与 Lahiri 差恒定；应用 Hipparchos+Mean
  视图；真实 LAP `恒星黄道 · Hipparchos · 平 · 黄经偏移 20.609° · 12 锚点`
  （首条 `太阳 本命 238.922° 恒星 218.313°`，启动 8.47 秒）；三套构建、
  CTest、文档链接与 LAP 通过。决定见
  [ADR-0489](docs/adr/0489-western-ayanamsa-hipparchos.md)。
- **应用流年角度相位语义视图及只读 LAP 状态（2026-12-28，已实现）**：
  ADR-0487 已提供 `find_transit_angle_aspects`，但应用与 LAP 没有对应
  视图。本轮新增 `WesternTransitAngleAspectViewModel` 与
  `make_western_transit_angle_aspect_view_model`，每条
  `<UT1 民用时间> UT1 太阳 相位中文名 上升/中天 分离 …° 容许 …°`、摘要
  `流年 太阳 · 上升与中天 · N 条黄经相位`；`WesternViewModel` 追加
  `transit_angle_aspects`，主程序本命视图初始与每次重建后以流年太阳、
  本命起 365.2422 天调用（失败打印 `流年角度相位视图失败` 并留空）；LAP
  新增 `state.transit_angle_aspects`/`state.transit_angle_aspects_list`；
  不改页面或交互搜索面板。验证：app 测试（独立拼装、半六合、错误路径）
  与真实 LAP（16 条、897 字符，首条 `2025-11-24 08:51:58 UT1 太阳 冲相
  中天 分离 180.000° 容许 0.000°`，启动 8.61 秒）；三套构建、CTest、
  文档链接与 LAP 通过。决定见
  [ADR-0488](docs/adr/0488-app-transit-angle-aspects-view-lap-state.md)。
- **西洋流年角度相位范围搜索（2026-12-28，已实现）**：
  `find_transit_aspects` 只覆盖流年→本命十曜，缺口清单仍列流年星体对
  本命上升/中天的精确相位。本轮按其根搜索模式新增
  `find_transit_angle_aspects`：目标为本命上升/中天固定黄经，复用
  `TransitSearchOptions`/`AspectOrbs`，按 `jd_tdb`→`angle`→`kind` 排序
  并去重；仅读 `Chart::angles`，不含流年对其余宫头或流年星体间相位。
  验证：桩（上升刑、中天冲、0.25 天步长、零长度、错误路径）与真实
  DE440s（400 天太阳、独立重算黄经/角距/根残差 `1e-4°`、半六合、排序与
  去重、错误路径）；`qizheng.western` 2.16 秒、`qizheng.chart_jpl` 4.31
  秒；三套构建、CTest、文档链接与 LAP 通过。决定见
  [ADR-0487](docs/adr/0487-western-transit-angle-aspect-search.md)。
- **西洋恒星黄道新增 De Luce 体系（2026-12-28，已实现）**：ADR-0481 已加入
  Usha/Shashi，缺口清单仍列其他 ayanamsa。公开资料（Robert DeLuce,
  Constellational Astrology, 1963 p.5；Swiss Ephemeris 公开文档 De Luce
  条目）给出 1 Jan 1 BCE（儒略历，天文年 0）零 ayanamsa 历元，Swiss
  Ephemeris 2.09 版校正为从 JD 1721057.5 零值用标准岁差计算，并指出
  理论与 de facto 用法存在差别。本轮按本库“公开锚点 + P03”模型实现：
  JD 1721057.5 TT 锚点 0°，P03 传播，True 加 IAU 2000B；应用接受
  `de-luce`/`deluce`。验证：领域锚点 Mean 精确、名称、大于 Lahiri、与
  Lahiri 之差恒定；应用 DeLuce+Mean 视图；真实 LAP `恒星黄道 · De Luce ·
  平 · 黄经偏移 28.177° · 12 锚点`（首条 `太阳 本命 238.922° 恒星
  210.745°`，启动 8.34 秒）；三套构建、CTest、文档链接与 LAP 通过。
  决定见
  [ADR-0486](docs/adr/0486-western-ayanamsa-deluce.md)。
- **应用宫头参与黄经相位语义视图及只读 LAP 状态（2026-12-28，已实现）**：
  ADR-0484 已提供 `house_cusp_aspects`，但应用与 LAP 没有对应视图。本轮
  新增 `WesternHouseCuspAspectViewModel` 与
  `make_western_house_cusp_aspect_view_model(chart, orbs = {})`，每条
  `太阳 合相 第1宫头 分离 …° 容许 …°`，摘要 `十曜与十二宫头 · N 条黄经
  相位`；主程序初始/重建构建，LAP 新增只读 `state.house_cusp_aspects` 与
  `state.house_cusp_aspects_list`。验证：app 测试（独立拼装、半六合、
  负容许度）；真实 LAP 119 条 4198 字符（首条 `太阳 合相 月亮 分离 7.779°
  容许 7.779°`，启动 8.49 秒）；三套构建、CTest、文档链接与 LAP 通过。
  决定见
  [ADR-0485](docs/adr/0485-app-house-cusp-aspects-view-lap-state.md)。
- **西洋宫头参与黄经相位（2026-12-28，已实现）**：`Chart::aspects` /
  `chart_point_aspects` 覆盖十曜与上升/中天，`house_cusp_phased_aspects`
  只覆盖宫头之间入相/出相；缺少通用的十曜与十二宫头相位列表。本轮新增
  `HouseCuspAspect`/`Set` 与 `house_cusp_aspects(chart, orbs = {})`：22 个
  `AspectPatternHouseMember`（十曜 + 十二宫头）锚点每对按 `match_aspect`
  与 `AspectOrbs` 取最佳相位（五主相位默认，次相位显式启用、逐项覆盖），
  按枚举序排列；不额外加入 `Chart::angles`；错误带 `house cusp aspects`
  上下文；只读黄经，不读 `Chart::aspects`、黄纬/速度，不调用星历，不改
  `Chart`；不含 `Chart::angles`、恒星、虚点、中点、七点、入相/出相、页面
  或 LAP。验证：桩盘（星体-宫头与宫头-宫头相位、半六合开关、NaN 角度
  不影响、负容许度/NaN 宫头/缺星体报错）与真实 DE440s（独立重算 22 点
  全部相位、体-体条数等于 `natal->aspects.size()`、宫头条目存在、错误
  路径）；`qizheng.western` 2.17 秒、`qizheng.chart_jpl` 4.23 秒；三套
  构建、CTest、文档链接与 LAP 通过。决定见
  [ADR-0484](docs/adr/0484-western-house-cusp-aspects.md)。
- **应用角度参与黄经相位语义视图及只读 LAP 状态（2026-12-28，已实现）**：
  ADR-0482 已提供 `chart_point_aspects`，但应用与 LAP 没有对应视图。本轮
  新增 `WesternChartPointAspectViewModel` 与
  `make_western_chart_point_aspect_view_model(chart, orbs = {})`，每条
  `太阳 刑相 上升 分离 …° 容许 …°`，摘要 `十曜、上升与中天 · N 条黄经
  相位`；主程序初始/重建构建，LAP 新增只读 `state.chart_point_aspects` 与
  `state.chart_point_aspects_list`。验证：app 测试（独立拼装、半六合、
  负容许度）；真实 LAP 34 条 1120 字符（首条 `太阳 合相 月亮 分离 7.779°
  容许 7.779°`，启动 8.49 秒）；三套构建、CTest、文档链接与 LAP 通过。
  决定见
  [ADR-0483](docs/adr/0483-app-chart-point-aspects-view-lap-state.md)。
- **西洋角度参与黄经相位（2026-12-28，已实现）**：`Chart::aspects` 与
  `phased_aspects` 只处理十曜，相位格局已有含上升/中天的参与但缺少通用
  的 12 点相位列表。本轮新增 `ChartPointAspect`/`Set` 与
  `chart_point_aspects(chart, orbs = {})`：十曜、上升、中天 12 个
  `ChartPoint` 每对按 `match_aspect` 与 `AspectOrbs` 取最佳相位（默认五主
  相位，次相位字段显式启用，逐项覆盖），按 `first`/`second` 排序；错误带
  `chart point aspects` 上下文；只读黄经，不读 `Chart::aspects`、黄纬/
  速度，不调用星历，不改 `Chart`；不含其余宫头、恒星、虚点、中点、七点、
  入相/出相、页面或 LAP。验证：桩盘（太阳-上升/中天刑、上升-中天冲、
  半六合开关、负容许度/NaN 上升/缺星体报错）与真实 DE440s（独立重算 12
  锚点全部相位、体-体条数等于 `natal->aspects.size()`、角度条目存在、
  错误路径）；`qizheng.western` 2.17 秒、`qizheng.chart_jpl` 4.24 秒；
  三套构建、CTest、文档链接与 LAP 通过。决定见
  [ADR-0482](docs/adr/0482-western-chart-point-aspects.md)。
- **西洋恒星黄道新增 Usha/Shashi 体系（2026-12-28，已实现）**：ADR-0473 已
  加入 Yukteshwar，缺口清单仍列其他 ayanamsa。公开资料（Swiss Ephemeris
  Hipparchan tradition / Usha-Shashi 条目与 Usha & Shashi, Hindu
  Astrological Calculations, 1978）给出 1900-01-01 的 ayanamsha
  `18°39′39″.46`，零度点与 Hipparchan 传统相近（约相差 11′）。本轮按本库
  “公开锚点 + P03”模型实现：J1900.0（JD 2415020.0 TT）锚点
  `18°39′39″.46`，P03 传播，True 加 IAU 2000B；应用接受
  `usha-shashi`/`ushashashi`。验证：领域锚点 Mean 精确、名称、小于 Lahiri
  与 Yukteshwar、与 Lahiri 之差恒定；应用 UshaShashi+Mean 视图；真实 LAP
  `恒星黄道 · Usha/Shashi · 平 · 黄经偏移 20.419° · 12 锚点`（首条
  `太阳 本命 238.922° 恒星 218.503°`，启动 8.51 秒）；三套构建、CTest、
  文档链接与 LAP 通过。决定见
  [ADR-0481](docs/adr/0481-western-ayanamsa-usha-shashi.md)。
- **应用主限方向汇总加入固定恒星方向族（2026-12-28，已实现）**：已有 15 个
  十曜方向族进入主限方向汇总；2026 年新增的 9 个固定恒星方向族只在各自
  视图/状态中。本轮在 `make_western_primary_directions_view_model` 中追加
  `恒星至角度`、`恒星之间`、`恒星至宫头`、`恒星至七点`、`恒星至辅助点`、
  `恒星至中点`、`恒星至映点`、`恒星至宫头映点`、`恒星至虚点` 9 行（行值
  仍为 `N 条 · 直接弧 min°–max°`），`rows` 15→24，`state.primary_directions`
  自动包含；既有 15 族与四角文本、选项回显、LAP 键不变；任一恒星族失败时
  带其错误上下文返回。验证：app 测试 24 行标签与 9 族条数（分别与领域 API
  独立比较）；真实 LAP 默认启动 7.95 秒，`state.primary_directions` 817
  字符、24 族（恒星族条数 240/3540/720/420/240/7920/1200/1440/360）；三套
  构建、CTest、文档链接与 LAP 通过。决定见
  [ADR-0480](docs/adr/0480-app-primary-directions-summary-fixed-star-families.md)。
- **应用固定恒星至六月球虚点主限语义视图及只读 LAP 状态（2026-12-28，
  已实现）**：ADR-0478 已提供
  `primary_directions_from_fixed_stars_to_lunar_points`，但应用与 LAP 没有
  对应视图。本轮新增 `WesternFixedStarLunarPointDirectionsViewModel` 与
  `make_western_fixed_star_lunar_point_directions_view_model`，每条
  `Achernar→北交点 直接 …`，摘要 `60 颗固定恒星 · 6 月球虚点 · N 条主限
  方向`；主程序初始/重建以 `NodeModel::TrueNode` 构建，LAP 新增只读
  `state.fixed_star_lunar_point_directions` 与
  `state.fixed_star_lunar_point_directions_list`。验证：app 测试（桩
  provider、零速率）；真实 LAP 360 条 19391 字符（首条 `Achernar→北交点
  直接 38.242° 38.242 年 逆向 38.242° 38.242 年`，六种虚点各 60 条，启动
  7.99 秒）；三套构建、CTest、文档链接与 LAP 通过。决定见
  [ADR-0479](docs/adr/0479-app-fixed-star-lunar-point-directions-view-lap-state.md)。
- **西洋主限固定恒星至六月球虚点（2026-12-28，已实现）**：已有十曜至六月球
  虚点（ADR-0316）与固定恒星至宫头映点等，但固定恒星到六月球虚点没有 API。
  本轮新增 `PrimaryDirectionStarLunarPoint`/`Set` 与
  `primary_directions_from_fixed_stars_to_lunar_points(provider, chart,
  node_model, options, star_options)`；方向点取 `lunar_point_positions` 六点
  黄经（黄纬 0，`node_model` 显式选择），恒星取 `fixed_star_position`
  （`InMundo` 真赤道 RA/δ，`InZodiaco` 真黄经 + 0 黄纬按本命真黄赤交角
  换算），按 Placidus 比例半日弧求正逆弧、年数与符号 TDB，按恒星→虚点排列，
  最多 360 条，不可升落/半天弧退化恒星跳过；只读本命 TDB、GAST、交角、
  地点、六虚点与恒星位置，不读十曜黄纬或速度。验证：真实 DE440s 测试独立
  重算 6 个虚点方向点并逐条核对，`InZodiaco` 重算、十曜黄纬 NaN 仍成功、
  零速率与非有限 TDB 报错；`qizheng.chart_jpl` 4.26 秒；三套构建、CTest、
  文档链接与 LAP 通过。决定见
  [ADR-0478](docs/adr/0478-western-primary-direction-fixed-stars-to-lunar-points.md)。
- **应用固定恒星至十二宫头映点与对映点主限语义视图及只读 LAP 状态
  （2026-12-28，已实现）**：ADR-0476 已提供
  `primary_directions_from_fixed_stars_to_house_cusp_antiscia`，但应用与 LAP
  没有对应视图。本轮新增
  `WesternFixedStarHouseCuspAntiscionDirectionsViewModel` 与
  `make_western_fixed_star_house_cusp_antiscion_directions_view_model`，每条
  `Achernar→第1宫 映点 直接 …`，摘要 `60 颗固定恒星 · 24 宫头映点 · N 条
  主限方向`；主程序初始/重建构建，LAP 新增只读
  `state.fixed_star_house_cusp_antiscion_directions` 与
  `state.fixed_star_house_cusp_antiscion_directions_list`。验证：app 测试
  （桩 provider、零速率）；真实 LAP 1440 条 82189 字符（首条 `Achernar→第1宫
  映点 直接 5.069° 5.069 年 逆向 5.069° 5.069 年`，启动 7.85 秒）；三套
  构建、CTest、文档链接与 LAP 通过。决定见
  [ADR-0477](docs/adr/0477-app-fixed-star-house-cusp-antiscion-directions-view-lap-state.md)。
- **西洋主限固定恒星至十二宫头映点与对映点（2026-12-28，已实现）**：已有
  十曜至十二宫头映点与对映点（ADR-0433）与固定恒星至十曜映点，
  但固定恒星到十二宫头映点与对映点没有 API。本轮新增
  `PrimaryDirectionStarHouseCuspAntiscion`/`Set` 与
  `primary_directions_from_fixed_stars_to_house_cusp_antiscia(provider,
  chart, options, star_options)`；方向点取 `house_cusp_antiscia` 十二宫头
  映点与对映点黄经（黄纬 0），恒星取 `fixed_star_position`（`InMundo`
  真赤道 RA/δ，`InZodiaco` 真黄经 + 0 黄纬按本命真黄赤交角换算），按
  Placidus 比例半日弧求正逆弧、年数与符号 TDB，按恒星→宫头→映点/对映点
  排列，最多 1440 条，不可升落/半天弧退化恒星跳过；只读本命 TDB、GAST、
  交角、地点、宫头映点与恒星位置，不读速度或 `Chart::aspects`。验证：
  真实 DE440s 测试独立重算 24 个宫头映点/对映点方向点并逐条核对，
  `InZodiaco` 重算、十曜黄纬 NaN 仍成功、零速率与非有限 TDB 报错；
  `qizheng.chart_jpl` 4.24 秒；三套构建、CTest、文档链接与 LAP 通过。
  决定见
  [ADR-0476](docs/adr/0476-western-primary-direction-fixed-stars-to-house-cusp-antiscia.md)。
- **应用固定恒星至映点与对映点主限语义视图及只读 LAP 状态（2026-12-28，
  已实现）**：ADR-0474 已提供
  `primary_directions_from_fixed_stars_to_antiscia`，但应用与 LAP 没有对应
  视图。本轮新增 `WesternFixedStarAntiscionDirectionsViewModel` 与
  `make_western_fixed_star_antiscion_directions_view_model`，星名用英文、
  来源星用中文曜名、类别用映点/对映点，摘要 `60 颗固定恒星 · 20 映点 · N 条
  主限方向`；主程序初始/重建构建，LAP 新增只读
  `state.fixed_star_antiscion_directions` 与
  `state.fixed_star_antiscion_directions_list`。验证：app 测试（桩 provider、
  零速率）；真实 LAP 1200 条 67273 字符（首条 `Achernar→太阳 映点 直接
  27.483° 27.483 年 逆向 27.483° 27.483 年`，启动 7.94 秒）；三套构建、
  CTest、文档链接与 LAP 通过。决定见
  [ADR-0475](docs/adr/0475-app-fixed-star-antiscion-directions-view-lap-state.md)。
- **西洋主限固定恒星至映点与对映点（2026-12-28，已实现）**：已有十曜至
  映点与对映点（ADR-0426）与固定恒星至四辅助点/本命中点等，但固定恒星到
  十曜映点与对映点没有 API。本轮新增 `PrimaryDirectionStarAntiscion`/`Set`
  与 `primary_directions_from_fixed_stars_to_antiscia(provider, chart,
  options, star_options)`；方向点取 `antiscion_positions` 十曜映点与对映点
  黄经（黄纬 0，不含上升/中天映点；宫头映点是独立方向族），恒星取
  `fixed_star_position`（`InMundo` 真赤道 RA/δ，`InZodiaco` 真黄经 + 0 黄纬
  按本命真黄赤交角换算），按 Placidus 比例半日弧求正逆弧、年数与符号 TDB，
  按恒星→来源星→映点/对映点排列，最多 1200 条，不可升落/半天弧退化恒星
  跳过；只读本命 TDB、GAST、交角、地点、十曜映点与恒星位置，不读速度或
  `Chart::aspects`。验证：真实 DE440s 测试独立重算 20 个映点/对映点方向点
  并逐条核对，`InZodiaco` 重算、十曜黄纬 NaN 仍成功、零速率与非有限 TDB
  报错；`qizheng.chart_jpl` 4.27 秒；三套构建、CTest、文档链接与 LAP 通过。
  决定见
  [ADR-0474](docs/adr/0474-western-primary-direction-fixed-stars-to-antiscia.md)。
- **西洋恒星黄道新增 Yukteshwar 体系（2026-12-28，已实现）**：ADR-0470 已
  加入 Raman，缺口清单仍列 Yukteshwar 等。公开资料（Swami Sri Yukteswar,
  The Holy Science, p. xx；Swiss Ephemeris 公开文档
  <https://github.com/aloistr/swisseph/blob/06678c788c5e944fae05c808113d55b88ece3733/doc/swisseph.md>
  与 LibEphemeris AYANAMSHA 说明
  <https://github.com/g-battaglia/libephemeris/blob/651d49e197b486fc0588c1fc59df9dd620051eb7/docs/AYANAMSHA.md>）
  给出 1894 年春分 ayanamsa `20°54′36″`；Swiss Ephemeris 文档指出
  部分版本记 1893 年、Yukteshwar 使用 499 CE 零点与 54″/年
  Suryasiddhanta 线性岁差，其预设定义取自 Graham Dawson，与本库字面
  锚点口径不同。本轮按本库“公开锚点 + P03”模型实现：1894 年春分（JD
  2412908.124575 TT；Meeus 春分公式与 1894 年天文历/现代历表 14:59 UTC
  一致）锚点 `20°54′36″`，P03 传播，True 加 IAU 2000B。验证：领域锚点
  Mean 精确、名称、小于 Lahiri/Raman、与 Lahiri 之差恒定；应用
  Yukteshwar+Mean 视图；真实 LAP `恒星黄道 · Yukteshwar · 平 · 黄经偏移
  22.749° · 12 锚点`（首条 `太阳 本命 238.922° 恒星 216.173°`，启动
  8.76 秒）；三套构建、CTest、文档链接与 LAP 通过。决定见
  [ADR-0473](docs/adr/0473-western-ayanamsa-yukteshwar.md)。
- **应用固定恒星至本命中点主限语义视图及只读 LAP 状态（2026-12-28，
  已实现）**：ADR-0471 已提供
  `primary_directions_from_fixed_stars_to_midpoints`，但应用与 LAP 没有对应
  视图。本轮新增 `WesternFixedStarMidpointDirectionsViewModel` 与
  `make_western_fixed_star_midpoint_directions_view_model`，按领域顺序生成
  每条含 ` 对点` 标记的文本、摘要与 `entries_text`；主程序初始/重建构建，
  LAP 新增只读 `state.fixed_star_midpoint_directions` 与
  `state.fixed_star_midpoint_directions_list`。验证：app 测试（桩 provider、
  零速率）；真实 LAP `60 颗固定恒星 · 66 对中点 · 7920 条主限方向`，
  列表 7920 条 453601 字符（首条 `Achernar→太阳/月亮 直接 35.063°
  35.063 年 逆向 35.063° 35.063 年`，含 ` 对点 直接 ` 条目），启动
  7.97 秒；三套构建、CTest、文档链接与 LAP 通过。决定见
  [ADR-0472](docs/adr/0472-app-fixed-star-midpoint-directions-view-lap-state.md)。
- **西洋主限固定恒星至本命中点（2026-12-28，已实现）**：已有十曜至本命中
  点（ADR-0318）与固定恒星至四辅助点（ADR-0468）等，但固定恒星到本命中
  点没有 API。本轮新增 `PrimaryDirectionStarMidpoint`/`Set` 与
  `primary_directions_from_fixed_stars_to_midpoints(provider, chart,
  options, star_options)`；方向点取 `chart_midpoints` 66 对中点的
  direct/opposite 黄经（黄纬 0），恒星取 `fixed_star_position`（`InMundo`
  真赤道 RA/δ，`InZodiaco` 真黄经 + 0 黄纬按本命真黄赤交角换算），按
  Placidus 比例半日弧求正逆弧、年数与符号 TDB，按恒星→中点对→
  direct/opposite 排列，最多 7920 条，不可升落/半天弧退化恒星跳过；只读
  本命 TDB、GAST、交角、地点、中点与恒星位置，不读速度或
  `Chart::aspects`。验证：真实 DE440s 测试独立重算 132 个中点极点并逐条
  核对，`InZodiaco` 重算、十曜黄纬 NaN 仍成功、零速率与非有限 TDB 报错；
  `qizheng.chart_jpl` 4.23 秒；三套构建、CTest、文档链接与 LAP 通过。
  决定见
  [ADR-0471](docs/adr/0471-western-primary-direction-fixed-stars-to-midpoints.md)。
- **西洋恒星黄道新增 Raman 体系（2026-12-28，已实现）**：ADR-0467 已加入
  Krishnamurti，缺口清单仍列 Raman/Yukteshwar 等。本轮新增 `Raman`，以
  公开的 1912 年锚点 `21°11′29″`（J1912.0，JD 2419403.0 TT）按既有 P03
  传播（不使用 Raman 自身线性年率，部分软件 2000 年附近可能约 0.3′
  差异），`True` 仍加 IAU 2000B；应用接受 `raman`。验证：领域锚点 Mean
  精确、名称、与 Lahiri 之差恒定；应用 Raman+Mean 视图；真实 LAP
  `恒星黄道 · Raman · 平 · 黄经偏移 22.782° · 12 锚点`（首条 `太阳
  本命 238.922° 恒星 216.140°`，启动 8.61 秒）；三套构建、CTest、
  文档链接与 LAP 通过。决定见
  [ADR-0470](docs/adr/0470-western-ayanamsa-raman.md)。
- **应用固定恒星至四辅助点主限语义视图及只读 LAP 状态（2026-12-28，
  已实现）**：ADR-0468 已提供
  `primary_directions_from_fixed_stars_to_auxiliary_points`，但应用与 LAP
  没有对应视图。本轮新增
  `WesternFixedStarAuxiliaryPointDirectionsViewModel` 与
  `make_western_fixed_star_auxiliary_point_directions_view_model`，按领域
  顺序生成 `Achernar→宿命点 直接 24.681° 24.681 年 逆向 24.681° 24.681
  年` 与 `60 颗固定恒星 · 4 辅助点 · 240 条主限方向`，`WesternViewModel`
  追加可选 `fixed_star_auxiliary_point_directions`，主程序初始/重建构建，
  LAP 新增只读 `state.fixed_star_auxiliary_point_directions`/
  `state.fixed_star_auxiliary_point_directions_list`。验证：app 测试（桩
  provider 与领域独立拼装一致、零速率报错，`qizheng.app` 8.43 秒）；真实
  LAP 启动 7.92 秒，摘要 240 条、列表 12893 字符、首条与预期一致；不改
  既有状态/页面。三套构建零告警、CTest 19/19、20/20、20/20、文档链接与
  LAP 通过。决定见
  [ADR-0469](docs/adr/0469-app-fixed-star-auxiliary-point-directions-view-lap-state.md)。
- **西洋主限固定恒星至四辅助点（2026-12-28，已实现）**：已有十曜至四
  辅助点（ADR-0315）、恒星至四角点/宫头/七赫尔墨斯点等，但固定恒星到
  四辅助点没有 API。本轮新增 `PrimaryDirectionStarAuxiliaryPoint`/`Set`
  与 `primary_directions_from_fixed_stars_to_auxiliary_points(...)`：六十
  BSC5 子集恒星，`InMundo` 用位置真赤道 RA/δ，`InZodiaco` 只用真黄经加
  0 黄纬按本命交角换算；方向点取 `auxiliary_points(chart)` 四点黄经
  （黄纬 0），按 Placidus 比例半日弧，最多 240 条，不可升落/半天弧退化
  跳过；只读本命 TDB、GAST、交角、地点、四点与恒星位置，不读速度或
  `Chart::aspects`。验证：真实 DE440s 用 `auxiliary_points` 与
  `fixed_star_position` 独立重算并逐条核对正逆弧/年数/日期/顺序与跳过、
  InZodiaco、十曜黄纬 NaN 仍成功、零速率/非有限 TDB 报错；
  `qizheng.chart_jpl` 4.23 秒。三套构建零告警、CTest 19/19、20/20、20/20、
  文档链接与 LAP 通过。决定见
  [ADR-0468](docs/adr/0468-western-primary-direction-fixed-stars-to-auxiliary-points.md)。
- **西洋恒星黄道新增 Krishnamurti（KP）体系（2026-12-28，已实现）**：
  `AyanamsaSystem` 此前只有 Fagan/Bradley 与 Lahiri，缺口清单仍列其他
  ayanamsa 体系未做。本轮新增 `Krishnamurti`，以公开的 KP 1900 年锚点
  `22°21′50″`（J1900.0，JD 2415020.0 TT）按既有 P03 传播（不使用 KP 的
  Newcomb 线性年率，与部分 KP 软件 2000 年附近可能约 20″ 差异），
  `True` 仍加 IAU 2000B；应用接受 `krishnamurti`/`kp`。验证：领域锚点
  Mean 精确、名称、与 Lahiri 之差恒定、范围，旧非法枚举 2 改 99；应用
  视图 Krishnamurti+Mean；真实 LAP 摘要 `恒星黄道 · Krishnamurti · 平 ·
  黄经偏移 24.122° · 12 锚点`（首条 `太阳 本命 238.922° 恒星
  214.800°`，启动 8.33 秒）；三套构建、CTest 与 LAP 通过。决定见
  [ADR-0467](docs/adr/0467-western-ayanamsa-krishnamurti.md)。
- **地球定向与恒星时下沉 tyme4cpp 1.6.0（2026-12-28，已迁移）**：
  `qizheng::earth_orientation` 是只依赖 IAU 2006 ERA/GMST、章动（已用
  tyme4cpp 的 `nutation2000b`）与真黄赤交角的纯时间/天文几何组件；
  本轮按 ADR-0295/ADR-0277 的下沉模式把它移入 tyme4cpp 1.6.0 的
  `tyme/time/sidereal.h/.cpp`，新增 `EarthOrientation`、
  `earth_orientation`、`local_apparent_sidereal_time_deg`、测试与 ABI
  断言；qizheng `src/sidereal.cpp` 改为薄适配层，公开头 API/ABI 与错误
  上下文不变。验证：tyme4cpp CTest 6/6；安装到 `tyme4cpp/install` 后
  qizheng 重配/重建通过，`qizheng.chart_jpl` 4.27 秒；三套构建零告警、
  CTest 19/19、20/20、20/20、文档链接与 LAP 冒烟通过。决定见
  [ADR-0466](docs/adr/0466-qizheng-earth-orientation-tyme4cpp.md)。
- **应用固定恒星至七赫尔墨斯点主限语义视图及只读 LAP 状态（2026-12-28，
  已实现）**：ADR-0464 已提供
  `primary_directions_from_fixed_stars_to_hermetic_lots`，但应用与 LAP
  没有对应视图。本轮新增 `WesternFixedStarLotDirectionsViewModel` 与
  `make_western_fixed_star_lot_directions_view_model`，按领域顺序生成
  `Achernar→福点 直接 46.884° 46.884 年 逆向 46.884° 46.884 年` 与
  `60 颗固定恒星 · 7 赫尔墨斯点 · 420 条主限方向`，`WesternViewModel`
  追加可选 `fixed_star_lot_directions`，主程序初始/重建构建，LAP 新增只读
  `state.fixed_star_lot_directions`/`state.fixed_star_lot_directions_list`。
  验证：app 测试（桩 provider 与领域独立拼装一致、零速率报错，
  `qizheng.app` 8.43 秒）；真实 LAP 启动 7.96 秒，摘要 420 条、列表 22290
  字符、首条与预期一致；不改既有状态/页面。三套构建零告警、CTest 19/19、
  20/20、20/20、文档链接与 LAP 通过。决定见
  [ADR-0465](docs/adr/0465-app-fixed-star-lot-primary-directions-view-lap-state.md)。
- **西洋主限固定恒星至七赫尔墨斯点（2026-12-28，已实现）**：已有十曜至
  七赫尔墨斯点（ADR-0314）、恒星至四角点（ADR-0458）、恒星之间
  （ADR-0460）与恒星至十二宫头（ADR-0462），但固定恒星到七点没有 API。
  本轮新增 `PrimaryDirectionStarLot`/`Set` 与
  `primary_directions_from_fixed_stars_to_hermetic_lots(provider, chart,
  options, star_options)`：六十 BSC5 子集恒星，`InMundo` 用位置真赤道
  RA/δ，`InZodiaco` 只用真黄经加 0 黄纬按本命交角换算；方向点取
  `hermetic_lots(chart)` 七点黄经（黄纬 0），按 Placidus 比例半日弧，
  最多 420 条，不可升落/半天弧退化跳过；需要 `hermetic_lots` 前提，只读
  本命 TDB、GAST、交角、地点、七点与恒星位置。验证：真实 DE440s 调用
  `hermetic_lots` 与 `fixed_star_position` 独立重算 RA/δ、SA/MD 并逐条
  核对正逆弧/年数/日期/顺序与跳过、InZodiaco、非太阳星体黄纬 NaN 仍成功、
  零速率/非有限 TDB/缺月球盘报错；`qizheng.chart_jpl` 4.24 秒。三套构建
  零告警、CTest 19/19、20/20、20/20、文档链接与 LAP 通过。决定见
  [ADR-0464](docs/adr/0464-western-primary-direction-fixed-stars-to-hermetic-lots.md)。
- **应用固定恒星至十二宫头主限语义视图及只读 LAP 状态（2026-12-28，
  已实现）**：ADR-0462 已提供
  `primary_directions_from_fixed_stars_to_house_cusps`，但应用与 LAP
  没有对应视图。本轮新增
  `WesternFixedStarCuspDirectionsViewModel` 与
  `make_western_fixed_star_cusp_directions_view_model`，按领域顺序生成
  `Achernar→第1宫 直接 234.431° 234.431 年 逆向 125.569° 125.569 年` 与
  `60 颗固定恒星 · 12 宫头 · 720 条主限方向`，`WesternViewModel` 追加可选
  `fixed_star_cusp_directions`，主程序初始/重建构建，LAP 新增只读
  `state.fixed_star_cusp_directions`/`state.fixed_star_cusp_directions_list`。
  验证：app 测试（桩 provider 与领域独立拼装一致、零速率报错，
  `qizheng.app` 8.44 秒）；真实 LAP 启动 8.02 秒，摘要 720 条、列表 39341
  字符、首条与预期一致；不改既有状态/页面。三套构建零告警、CTest 19/19、
  20/20、20/20、文档链接与 LAP 通过。决定见
  [ADR-0463](docs/adr/0463-app-fixed-star-cusp-primary-directions-view-lap-state.md)。
- **西洋主限固定恒星至十二宫头（2026-12-28，已实现）**：已有十曜至
  十二宫头（ADR-0310）、恒星至四角点（ADR-0458）与恒星之间（ADR-0460），
  但固定恒星到宫头没有 API。本轮新增 `PrimaryDirectionStarCusp`/`Set` 与
  `primary_directions_from_fixed_stars_to_house_cusps(provider, chart,
  options, star_options)`：六十 BSC5 子集恒星，`InMundo` 用位置真赤道
  RA/δ，`InZodiaco` 只用真黄经加 0 黄纬按本命交角换算；角宫头 1/4/7/10
  沿用四角点弧，其余宫头取 `chart.houses.cusp_longitudes_deg` 并黄纬视为 0
  按 Placidus 比例半日弧，最多 720 条，不可升落/半天弧退化跳过；只读
  本命 TDB、GAST、交角、地点、本命宫头与恒星位置，不读十曜等。验证：
  真实 DE440s 按 `fixed_star_position` 的 RA/δ 独立重算每颗星 SA/MD、
  AD/OA/OD，逐条核对角宫头四角弧与其余宫头比例弧、年数/日期、顺序与
  跳过、InZodiaco、十曜黄纬 NaN 仍成功、零速率与非有限 TDB 报错；
  `qizheng.chart_jpl` 4.39 秒。三套构建零告警、CTest 19/19、20/20、20/20、
  文档链接与 LAP 通过。决定见
  [ADR-0462](docs/adr/0462-western-primary-direction-fixed-stars-to-house-cusps.md)。
- **应用固定恒星之间主限语义视图及只读 LAP 状态（2026-12-28，已实现）**：
  ADR-0460 已提供 `primary_directions_between_fixed_stars`，但应用与 LAP
  没有对应视图。本轮新增 `WesternFixedStarPairDirectionsViewModel` 与
  `make_western_fixed_star_pair_directions_view_model`，按领域顺序生成
  `Achernar→Acubens 直接 39.159° 39.159 年 逆向 39.159° 39.159 年` 与
  `60 颗固定恒星 · 3540 条主限弧`，`WesternViewModel` 追加可选
  `fixed_star_pair_directions`，主程序初始/重建构建，LAP 新增只读
  `state.fixed_star_pair_directions`/`state.fixed_star_pair_directions_list`。
  验证：app 测试（桩 provider 独立拼装一致、零速率报错，`qizheng.app`
  8.23 秒）；真实 LAP 启动 7.97 秒，摘要 3540 条、列表 202671 字符、
  首条与预期一致；不改既有状态/页面。三套构建零告警、CTest 19/19、20/20、
  20/20、文档链接与 LAP 通过。决定见
  [ADR-0461](docs/adr/0461-app-fixed-star-pair-primary-directions-view-lap-state.md)。
- **西洋主限固定恒星之间（Placidus 比例半日弧）（2026-12-28，已实现）**：
  已有十曜至固定恒星（ADR-0317）与恒星至四角点（ADR-0458），但恒星两两
  之间没有主限 API。本轮新增 `PrimaryDirectionStarPair`/`Set` 与
  `primary_directions_between_fixed_stars(provider, chart, options,
  star_options)`：六十 BSC5 子集恒星，`InMundo` 用位置真赤道 RA/δ，
  `InZodiaco` 只用真黄经加 0 黄纬按本命交角换算；按 AD、日/夜半弧、
  子午距求 Placidus 比例半日弧，对有序 `(significator, promissor)` 给出
  正逆弧、年数与符号 TDB，最多 3540 条，不可升落/半天弧退化跳过；只读
  本命 TDB、GAST、交角、地点与恒星位置，不读十曜等。验证：真实 DE440s
  按 `fixed_star_position` 的 RA/δ 独立重算每颗星的 SA/MD 并逐对核对
  正逆弧/年数/日期、顺序与跳过、InZodiaco、十曜黄纬 NaN 仍成功、零速率
  与非有限 TDB 报错；`qizheng.chart_jpl` 4.36 秒。三套构建零告警、CTest
  19/19、20/20、20/20、文档链接与 LAP 通过。决定见
  [ADR-0460](docs/adr/0460-western-primary-direction-between-fixed-stars.md)。
- **应用固定恒星至四角点主限语义视图及只读 LAP 状态（2026-12-28，
  已实现）**：ADR-0458 已在 `qizheng_ephemeris` 提供
  `primary_directions_from_fixed_stars`，但应用与 LAP 没有对应视图。
  本轮新增 `WesternFixedStarAngleDirectionsViewModel` 与
  `make_western_fixed_star_angle_directions_view_model`，按领域顺序生成
  `Achernar→中天 直接 324.431° 324.431 年 逆向 35.569° 35.569 年` 与
  `60 颗固定恒星 · 4 角点 · 240 条主限方向`，`WesternViewModel` 追加可选
  `fixed_star_angle_directions`，主程序初始/重建构建，LAP 新增只读
  `state.fixed_star_angle_directions`/`state.fixed_star_angle_directions_list`。
  验证：app 测试（桩 provider 与领域独立拼装一致、零速率报错，
  `qizheng.app` 8.29 秒）；真实 LAP 启动 7.78 秒，摘要 240 条、列表 13409
  字符、首条与预期一致；不改既有状态/页面。三套构建零告警、CTest
  19/19、20/20、20/20、文档链接与 LAP 通过。决定见
  [ADR-0459](docs/adr/0459-app-fixed-star-angle-primary-directions-view-lap-state.md)。
- **西洋主限固定恒星至四角点（2026-12-28，已实现）**：已有主限覆盖
  十曜至固定恒星（ADR-0317，Placidus 比例半日弧）与十曜至四角点
  （ADR-0202），但固定恒星自身到四角点没有 API。本轮新增
  `PrimaryDirectionFromStar`/`Set` 与
  `primary_directions_from_fixed_stars(provider, chart, options,
  star_options)`：六十 BSC5 子集恒星，`InMundo` 用位置真赤道 RA/δ，
  `InZodiaco` 只用真黄经加 0 黄纬按本命交角换算；AD/OA/OD 与 RAMC 求
  四角弧，最多 240 条，不可升落/天球极跳过；只读本命 TDB、GAST、交角、
  地点与恒星位置，不读十曜/宫头/速度/`Chart::aspects`，不调用
  `primary_directions`，不修改 `Chart`。验证：真实 DE440s 按
  `fixed_star_position` 的 RA/δ 独立重算每颗星四角弧、年数与符号日期，
  核对顺序/跳过、InZodiaco、十曜黄纬 NaN 仍成功、零速率与非有限 TDB
  报错；`qizheng.chart_jpl` 4.23 秒。三套构建零告警、CTest 19/19、20/20、
  20/20、文档链接与 LAP 通过。决定见
  [ADR-0458](docs/adr/0458-western-primary-direction-from-fixed-stars.md)。
- **应用主限四角方向年数与符号 TDB 日期视图（2026-12-28，已实现）**：
  ADR-0455/0456 让主限选项可选 Ptolemy/Naibod/Cardan 并回显，但应用
  `angle_directions` 仍只有弧度，时间键不影响任何主限文本。本轮新增
  `WesternPrimaryDirectionsViewModel::angle_years`，在既有四角方向
  40 条循环中生成 `日→中天 直接 176.448 年（JD 2525446.812） 逆向
  183.552 年（JD 2393959.620）`（逆向年数非负），LAP 新增只读
  `state.primary_angle_years`；默认/naibod/cardan 首条分别 176.448/
  179.018/178.833 年，均 40 条 2569 字符；不改既有 `angle_directions`/
  `state.primary_directions`/`state.primary_angle_directions`、页面、
  盘种或布局。验证：app 测试与领域 `primary_directions` 独立格式化一致、
  Naibod/Cardan 与默认不同（qizheng.app 8.49 秒）；真实 LAP 三次启动
  与非法 mars 退出 2。三套构建零告警、CTest 19/19、20/20、20/20、
  文档链接与 LAP 通过。决定见
  [ADR-0457](docs/adr/0457-app-primary-angle-years-view-lap-state.md)。
- **西洋主限 Cardan 时间键（2026-12-28，已实现）**：ADR-0455 已有
  `PrimaryDirectionTimeKey` 的 Ptolemy（1°/年）与 Naibod（360/365.2422 ≈
  0.9856473°/年），但 Cardan 键（1 年 = 59′12″ 弧 = 0.986666…°/年）只能
  手写速率。本轮在枚举追加 `Cardan`，名称函数返回 `Cardan 键`，速率函数
  返回 `(59×60+12)/3600`，选项工厂设置速率并保持
  `year_days=365.2422`/`InMundo`；主程序 `--primary-direction-time-key`
  接受 `cardan`/`Cardan 键`，LAP 按速率回显 `Cardan 键 · 0.986667°/年 ·
  365.2422 天/年 · 实际位置`。调研：Cardan 键 59′12″/年 的公开说明参考
  Moira wiki primary directions time-key doctrine（1 year = 59′12″ of arc，
  0.986666... degrees per year）、Alabe Rate for Primary Directions
  （Cardan 1 year per 59'12"）与 Skyscript 论坛（"Cardan" key of 59' 12"
  of arc = 1 year）；本轮按公开定义自行计算，不复制其代码/表格/字符串。
  验证：桩盘名称/速率/工厂（western 2.17 秒）；应用 Cardan 视图回显与
  15 行/四角文本同默认一致（qizheng.app 8.38 秒）；真实 LAP cardan 启动
  7.88 秒、回显与预期一致、主限汇总 494 字符，默认/naibod 仍正常，非法
  mars 退出 2。三套构建零告警、CTest 19/19、20/20、20/20、文档链接与
  LAP 通过。决定见
  [ADR-0456](docs/adr/0456-western-primary-direction-cardan-time-key.md)。
- **西洋主限时间键具名枚举、选项工厂与应用选项回显（2026-12-28，
  已实现）**：已有 `PrimaryDirectionOptions::arc_deg_per_year` 默认 1.0
  （Ptolemy）与 Naibod 约 0.9856 的手写说明（ADR-0202），但无具名枚举、
  速率查询或选项工厂，应用主限汇总也固定用默认选项。本轮新增
  `PrimaryDirectionTimeKey`（`Ptolemy`/`Naibod`）、
  `primary_direction_time_key_name`、`primary_direction_arc_deg_per_year`
  （Ptolemy 1.0、Naibod 360/365.2422≈0.9856473、未知 0.0）与
  `primary_direction_options_for_time_key`（只设速率，未知键交主限 API
  报错）；`make_western_primary_directions_view_model` 增加 options 参数
  （默认不变）并在视图回显速率/年天数/口径；主程序新增
  `--primary-direction-time-key NAME`（ptolemy 默认/naibod，非法 exit 2），
  LAP 新增只读 `state.primary_direction_options`（默认 `Ptolemy 键 ·
  1.000000°/年 · 365.2422 天/年 · 实际位置`；naibod 为 `Naibod 键 ·
  0.985647°/年 · …`）；不改既有主限弧算法/结果/视图行/既有状态/页面。
  调研：Naibod 键的公开说明参考 Kerykeion primary_directions_factory
  （0.98564°/年，太阳平均日运动）、Caelus MCP directions
  （0.9856473°/年）与 moira keys.py（0.9856473）；本轮按公开定义自行
  计算 360/365.2422，不复制其代码/表格/字符串。验证：桩盘名称/速率/工厂
  与未知枚举（western 2.31 秒）；应用默认与 Naibod 回显、rows 与四角
  文本一致、零速率报错（qizheng.app 8.42 秒）；真实 LAP 默认/naibod
  启动 7.94/7.89 秒，选项回显与预期一致、主限汇总均 494 字符、非法
  mars 退出 2。三套构建零告警、CTest 19/19、20/20、20/20、文档链接与
  LAP 通过。决定见
  [ADR-0455](docs/adr/0455-western-primary-direction-time-key.md)。
- **应用宫头之间入相/出相语义视图及只读 LAP 语义状态（2026-12-28，
  已实现）**：领域 `house_cusp_phased_aspects`（ADR-0453）上轮加入，但
  应用只显示星体/恒星入相出相。本轮新增
  `make_western_house_cusp_phased_aspect_view_model(chart, orbs = {})`：
  复用 `WesternPhasedAspectViewModel`，按 `first < second` 宫头对生成
  `第N宫头 相位名 第M宫头 入相/出相 分离 X° 偏差 Y°` 与
  `12 宫头 · 相位容许度 · N 条入相出相相位` 摘要；`WesternViewModel`
  追加可选 `house_cusp_phased_aspects`，主程序本命视图初始与每次重建后
  构建（失败打印 `宫头之间入相出相视图失败` 并留空）；LAP 新增只读
  `state.house_cusp_phased_aspects` 与
  `state.house_cusp_phased_aspects_list`，既有星体/恒星入相出相视图/状态/
  页面/盘种/布局/绘制/截图不变。验证：app 测试以测试本命盘独立调用领域
  核对逐条 `aspects`、`aspects_text` 与摘要，NaN 宫头与自定义
  `conjunction_deg=30` 覆盖（`qizheng.app` 8.42 秒）；真实 LAP 启动
  7.96 秒，`state.house_cusp_phased_aspects` 为 `12 宫头 · 相位容许度 ·
  42 条入相出相相位`（26 字符），列表 42 条 1668 字符（首条 `第1宫头
  六合 第3宫头 入相 分离 64.362° 偏差 4.362°`）。三套构建零告警、
  CTest 19/19、20/20、20/20、文档链接与 LAP 通过。决定见
  [ADR-0454](docs/adr/0454-app-house-cusp-phased-aspect-view-lap-state.md)。
- **西洋十二宫头之间入相/出相相位（2026-12-28，已实现）**：已有十曜之间
  `phased_aspects`（ADR-0200）与恒星—宫头入相/出相（ADR-0292），但宫头
  彼此之间没有入相/出相 API（AGENTS 恒星条目亦记未实现）。本轮新增
  `HouseCuspPhasedAspect`/`Set` 与
  `house_cusp_phased_aspects(chart, orbs = {})`：对 66 对宫头按
  `AspectOrbs` 匹配最佳主相位（每对至多一条、按对升序），宫头速度由
  `earth_orientation`/`house_cusps` 在 UT1/TT ±0.001 天重算并中心差分，
  恒星黄道时减 ayanamsa 速度（`anchor` 优先），用 `aspect_application`
  判入相/出相；不读取 `Chart::aspects`、不调用星历、不改 `Chart`/既有
  API/应用/LAP。验证：桩盘（J2000、地点 0/0、Placidus 宫头）核对成员
  1..12、`first < second`、按对升序无重复、五主相位、`orb =
  |separation − exact|`、自定义/负 orbs、NaN 宫头/UT1、非法纬度/宫制、
  Lahiri 与相同值锚点模式一致；真实 DE440s 核对成员/顺序/无重复/orb；
  `qizheng.western` 2.29 秒与 `qizheng.chart_jpl` 4.39 秒通过。三套构建
  零告警、CTest 19/19、20/20、20/20、文档链接与 LAP 通过。决定见
  [ADR-0453](docs/adr/0453-western-house-cusp-phased-aspects.md)。
- **应用自定义 ayanamsa 锚点视图、启动选项与只读 LAP 语义状态
  （2026-12-28，已实现）**：ADR-0451 已把 `AyanamsaAnchor` 接入
  `SiderealOptions`/`build_chart`，但应用视图与启动参数/LAP 无法显示
  自定义锚点。本轮新增 `WesternAnchoredSiderealChartViewModel` 与
  `make_western_anchored_sidereal_chart_view_model(chart, anchor,
  kind = True)`（调用 `sidereal_chart(chart, anchor, kind)`，回显
  anchor/kind/ayanamsa/速度，生成 12 条锚点文本与 `恒星黄道 · 自定义锚点
  JD N.NNN N.NNN° · 真/平 · 黄经偏移 N.NNN° · 12 锚点` 摘要）；新增
  启动参数 `--ayanamsa-anchor JD:DEG`（默认关闭，与 `--ayanamsa-kind`
  配合），主程序本命视图初始与每次重建后构建并写入
  `WesternViewModel::anchored_sidereal_chart`（失败打印 `自定义锚点恒星
  黄道视图失败` 并留空）；LAP 新增只读 `state.anchored_sidereal_chart`/
  `state.anchored_sidereal_chart_list`，既有 Spica/system-kind/通用恒星
  定义视图/状态、页面、盘种、布局、绘制/截图不变。验证：app 测试以桩
  provider 核对视图与领域 `sidereal_chart(chart, anchor, True)` 的
  anchor/kind/ayanamsa/速度/12 条/摘要一致、NaN 锚点与已标记盘错误
  （`qizheng.app` 8.45 秒）；真实 LAP 以 `2451545:23.85` 启动（7.91 秒）
  读取摘要 `恒星黄道 · 自定义锚点 JD 2451545.000 23.850° · 真 · 黄经偏移
  24.213° · 12 锚点`、12 条 343 字符（首条 `太阳 本命 238.922° 恒星
  214.709°`）；默认启动（7.92 秒）两状态为空；`abc:def`、
  `2451545:abc`、`2451545` 均退出 2。三套构建零告警、CTest 19/19、20/20、
  20/20、文档链接与 LAP 通过。决定见
  [ADR-0452](docs/adr/0452-app-anchored-sidereal-view-lap-state.md)。
- **恒星黄道自定义锚点接入 `SiderealOptions` 与 `Chart` 构建（2026-12-28，
  已实现）**：ADR-0430 提供 `AyanamsaAnchor` 与三个锚点重载，但
  `SiderealOptions` 只有 system/kind，自定义锚点未接入 `ChartOptions`。
  本轮为 `SiderealOptions` 追加 `std::optional<AyanamsaAnchor> anchor`
  （`enabled=true` 且有值时优先于 `system`，`enabled=false` 忽略），新增
  `AnchoredSiderealChart` 与 `sidereal_chart(chart, anchor, kind)` 重载
  （`ayanamsa_deg(jd_tt, anchor, kind)` 求偏移，按既有规则换算十曜/角度/
  宫头，回显 anchor/kind/速度，结果 `request.options.sidereal` 置
  enabled/kind/anchor），`build_chart` 恒星分支在 anchor 有值时优先调用
  锚点重载；不改既有 system/kind 重载、`SiderealChart`、`Chart` 布局、
  `AyanamsaSystem`、应用或 LAP。验证：桩盘以 Lahiri 锚点值调用锚点重载
  与系统重载一致（1e-12）、回显/标记一致，NaN 锚点与已标记输入报错；
  `build_chart` 锚点选项与直接锚点重载一致、`enabled=false` 保留热带；
  `qizheng.western` 通过（2.09 秒）。三套构建零告警、CTest 19/19、20/20、
  20/20、文档链接与 LAP 通过。决定见
  [ADR-0451](docs/adr/0451-western-sidereal-anchor-chart-options.md)。
- **应用通用恒星定义动态 ayanamsa 启动选项与只读 LAP 语义状态
  （2026-12-28，已实现）**：ADR-0449 提供参数化应用视图但无固定默认定义，
  主程序不自动构建。本轮新增启动参数 `--star-defined-ayanamsa STAR:DEG`
  （默认关闭；`STAR` 按 `fixed_star_catalog()` 英文名归一化匹配，忽略
  大小写/空格/连字符/下划线，`DEG` 须有限）与 `StarDefinedAyanamsaOption`；
  启用时主程序在本命视图初始与每次重建后调用
  `make_western_star_defined_sidereal_chart_view_model` 写入
  `WesternViewModel::star_defined_sidereal_chart`（失败打印
  `通用恒星定义视图失败` 并留空）；LAP 新增只读
  `state.star_defined_sidereal_chart` 与
  `state.star_defined_sidereal_chart_list`（默认关闭时为空）；不改
  Spica/system-kind 视图/状态、页面、盘种、布局、绘制/截图。验证：真实
  LAP 以 `--app-arg=--star-defined-ayanamsa --app-arg=regulus:150` 启动
  （7.93 秒），`state.star_defined_sidereal_chart` 为
  `恒星黄道 · Regulus 定义 150.000° · 黄经偏移 0.190° · 12 锚点`，列表
  12 条 344 字符（首条 `太阳 本命 238.922° 恒星 238.732°`）；默认启动
  （7.92 秒）两状态为空；`bogus:150`、`regulus:abc`、`regulus` 均以退出码
  2 被拒绝。三套构建零告警、CTest 19/19、20/20、20/20、文档链接与 LAP
  通过。决定见
  [ADR-0450](docs/adr/0450-app-star-defined-ayanamsa-option-lap-state.md)。
- **应用通用恒星定义动态 ayanamsa 参数化语义视图（2026-12-28，已实现）**：
  领域通用恒星定义（ADR-0448）已有 `star_ayanamsa_deg`/`star_sidereal_chart`，
  但应用恒星黄道视图只有 system/kind 与固定 Spica 入口。本轮新增
  `WesternStarDefinedSiderealChartViewModel` 与
  `make_western_star_defined_sidereal_chart_view_model(provider, chart,
  star, sidereal_longitude_deg)`：调用 `star_sidereal_chart` 换算整盘、
  回显 `star`/指定黄经/ayanamsa/速度，生成 12 条 `锚点 本命 X° 恒星 Y°`
  文本与 `恒星黄道 · <星名> 定义 N.NNN° · 黄经偏移 N.NNN° · 12 锚点`
  摘要。该视图参数化、无固定默认恒星/黄经，主程序不自动构建，不新增 LAP
  状态；不改 Spica/system-kind 视图、页面、盘种、布局、绘制/截图。验证：
  app 测试以桩 provider 核对 Spica+180 与 Spica 视图的 ayanamsa/速度/
  entries 等价、Regulus+150 与领域 `star_sidereal_chart` 一致、非法
  `FixedStar`/NaN 指定黄经/已标记恒星盘错误（`qizheng.app` 8.53 秒）。
  三套构建零告警、CTest 19/19、20/20、20/20、文档链接与 LAP 通过。决定见
  [ADR-0449](docs/adr/0449-app-star-defined-sidereal-view.md)。
- **恒星黄道通用恒星定义动态 ayanamsa（2026-12-28，已实现）**：ADR-0442
  只支持 Spica 一个星位定义；本轮将其泛化为任意固定恒星 + 指定恒星黄经：
  新增 `star_ayanamsa_deg(provider, star, sidereal_longitude_deg, jd_tdb)`
  （`normalize(star 视黄经 − 指定黄经)`，星须在 `FixedStar` 目录内）、
  `StarDefinedSiderealChart`（`chart`/`star`/`sidereal_longitude_deg`/
  `ayanamsa_deg`/`ayanamsa_speed_deg_per_day`）与
  `star_sidereal_chart(provider, star, sidereal_longitude_deg, chart)`，
  仿 `sidereal_chart` 换算十曜/上升/中天/宫头与速度；输入须未标记恒星黄道，
  结果 `request.options.sidereal` 保持关闭；不改 Spica 特例、
  `AyanamsaSystem`/`SiderealOptions`/`Chart` 布局/应用/LAP。验证：真实
  DE440s（`chart_jpl_test`）核对 Spica+180 与 `spica_ayanamsa_deg` 及
  Spica 整盘等价（1e-12）、Spica 视黄经减 ayanamsa 归一到 180°；Regulus+
  150° 的自星黄经 150°、整盘十曜/上升/中天/宫头换算与回显；错误路径
  覆盖非法 `FixedStar`、NaN 指定黄经、NaN TDB、NaN 体黄经与已标记恒星
  输入。`qizheng.chart_jpl` 通过。三套构建零告警、CTest 19/19、20/20、
  20/20、文档链接与 LAP 通过。决定见
  [ADR-0448](docs/adr/0448-western-star-defined-ayanamsa.md)。
- **应用四辅助点参与相位格局语义视图及只读 LAP 语义状态（2026-12-28，
  已实现）**：领域 `aspect_patterns_with_auxiliary_points`（ADR-0446）
  上轮加入，但应用只接入十曜、宫头参与与七赫尔墨斯点参与格局。本轮新增
  `make_western_auxiliary_point_aspect_pattern_view_model(chart,
  options = {})`：调用 `aspect_patterns_with_auxiliary_points`，按领域
  顺序生成 14 点格局文本（辅助点成员用 `auxiliary_point_name` 名称），
  `summary` 为 `N 条相位格局：…` 或 `无相位格局`；`WesternViewModel`
  追加可选 `auxiliary_point_aspect_patterns`，主程序本命视图初始与每次
  重建后构建（失败打印 `辅助点参与相位格局视图失败` 并留空）；LAP 新增
  只读 `state.auxiliary_point_aspect_patterns`，既有十曜/宫头/七赫尔墨斯
  点参与视图与状态/页面/盘种/布局/绘制/截图不变。验证：app 测试 14 点
  桩盘核对 `大三角 太阳、火星、海王星` 与摘要、NaN 宫头/GAST 错误
  （`qizheng.app` 8.53 秒）；真实 LAP 启动 7.96 秒，
  `state.auxiliary_point_aspect_patterns` 为 `109 条相位格局`（2091 字符，
  含 `大三角 太阳、木星、宿命点`、`大十字 太阳、天王星、东升点、西降点`）。
  三套构建零告警、CTest 19/19、20/20、20/20、文档链接与 LAP 通过。决定见
  [ADR-0447](docs/adr/0447-app-auxiliary-point-aspect-pattern-view-lap-state.md)。
- **西洋相位格局四辅助点参与（2026-12-28，已实现）**：相位格局已有角点/
  虚点/宫头/七赫尔墨斯点参与；缺口第 19 域仍记“中点/宫头/恒星参与未
  实现”，本轮以四辅助点（宿命/反宿命/东升/西降）作为第 5 个额外点集新增
  `AspectPatternAuxiliaryPointMember`（十曜 + 四点，14 值）、
  `AspectPatternWithAuxiliaryPoints`/`Set` 与
  `aspect_patterns_with_auxiliary_points(chart, options = {})`：点位 = 十曜 +
  `auxiliary_points` 四点（继承其前提并回显当地恒星时/真黄赤交角/纬度），
  几何/容许度沿用 `aspect_patterns`，星群按 14 点、`min_stellium_bodies`
  3..14；用 22 个 10 点覆盖子集（离线验证覆盖全部 C(14,5)=2002 个 5 点
  子集）复用 `aspect_patterns` 映射去重，星群在 14 点单独计算；结果按
  类型/星座/points 排序，不调用星历、不改 `Chart`/既有格局 API/盘种/界面/
  LAP。验证：桩盘（`{Sun, Mars, Neptune}` 大三角、回显一致、纯十曜非星群
  与 `aspect_patterns` 双向一致、min 14 与 2/15、负拱容许度、NaN 体、
  NaN GAST）与真实 DE440s（纯十曜双向一致、回显、min 14/15、NaN 体/GAST）；
  `qizheng.western` 与 `qizheng.chart_jpl` 通过。三套构建零告警、CTest
  19/19、20/20、20/20、文档链接与 LAP 通过。决定见
  [ADR-0446](docs/adr/0446-western-aspect-patterns-with-auxiliary-points.md)。
- **应用七赫尔墨斯点参与相位格局语义视图及只读 LAP 语义状态
  （2026-12-28，已实现）**：领域 `aspect_patterns_with_hermetic_lots`
  （ADR-0444）上轮加入，但应用只接入十曜与宫头参与格局。本轮新增
  `make_western_hermetic_lot_aspect_pattern_view_model(chart,
  options = {})`：调用 `aspect_patterns_with_hermetic_lots`，按领域顺序
  生成 17 点格局文本（七点成员用 `lot_name` 名称），`summary` 为
  `N 条相位格局：…` 或 `无相位格局`；`WesternViewModel` 追加可选
  `hermetic_lot_aspect_patterns`，主程序本命视图初始与每次重建后构建
  （失败打印 `赫尔墨斯点参与相位格局视图失败` 并留空）；LAP 新增只读
  `state.hermetic_lot_aspect_patterns`，既有十曜/宫头参与视图与状态/
  页面/盘种/布局/绘制/截图不变。验证：app 测试 17 点桩盘核对
  `大三角 太阳、月亮、水星`、白羊 8 成员星群与狮子 `月亮、爱欲点、
  胜利点` 星群、摘要与 NaN 宫头/体错误（`qizheng.app` 8.41 秒）；真实
  LAP 启动 7.91 秒，`state.hermetic_lot_aspect_patterns` 为
  `51 条相位格局`（922 字符，含 `大三角 太阳、木星、土星`、
  `星群（射手） 月亮、火星、必然点、勇气点`）。三套构建零告警、CTest
  19/19、20/20、20/20、文档链接与 LAP 通过。决定见
  [ADR-0445](docs/adr/0445-app-hermetic-lot-aspect-pattern-view-lap-state.md)。
- **西洋相位格局七赫尔墨斯点参与（2026-12-28，已实现）**：相位格局已有
  角点/虚点/宫头参与；缺口第 19 域仍记“中点/宫头/恒星参与未实现”，本轮
  以七赫尔墨斯点作为第 4 个额外点集新增 `AspectPatternLotMember`（十曜 +
  七点，17 值）、`AspectPatternWithHermeticLots`/`Set` 与
  `aspect_patterns_with_hermetic_lots(chart, options = {})`：点位 = 十曜 +
  `hermetic_lots` 七点（继承其全部前提），几何/容许度沿用
  `aspect_patterns`，星群按 17 点、`min_stellium_bodies` 3..17；用 66 个
  10 点覆盖子集（离线验证覆盖全部 C(17,5)=6188 个 5 点子集）复用
  `aspect_patterns` 映射去重，星群在 17 点单独计算；结果按类型/星座/
  points 排序，不调用星历、不改 `Chart`/既有格局 API/盘种/界面/LAP。
  验证：桩盘（`{Sun, Moon, Mercury}` 大三角、星群、纯十曜非星群与
  `aspect_patterns` 双向一致、min 16/17 与 2/18、负容许度、NaN 体、缺
  星曜）与真实 DE440s（纯十曜双向一致、`day_chart` 回显、min 17 与
  18/NaN/缺星曜）；`qizheng.western` 与 `qizheng.chart_jpl` 通过。三套
  构建零告警、CTest 19/19、20/20、20/20、文档链接与 LAP 通过。决定见
  [ADR-0444](docs/adr/0444-western-aspect-patterns-with-hermetic-lots.md)。
- **应用 Spica 定义动态 ayanamsa 恒星黄道视图及只读 LAP 语义状态
  （2026-12-28，已实现）**：领域 `spica_ayanamsa_deg`/`spica_sidereal_chart`
  （ADR-0442）上轮加入但应用恒星黄道视图只支持 system/kind。本轮新增
  `WesternSpicaSiderealChartViewModel` 与
  `make_western_spica_sidereal_chart_view_model(provider, chart)`：调用
  `spica_sidereal_chart` 生成 12 条 `锚点 本命 X° 恒星 Y°` 文本与
  `恒星黄道 · Spica 定义 · 黄经偏移 N.NNN° · 12 锚点` 摘要；
  `WesternViewModel` 追加可选 `spica_sidereal_chart`，主程序本命视图初始
  与每次重建后构建（失败打印 `Spica 恒星黄道视图失败` 并留空）；LAP 新增
  只读 `state.spica_sidereal_chart` 与 `state.spica_sidereal_chart_list`，
  既有恒星黄道（system/kind）视图/状态/页面/盘种/布局/绘制/截图不变。
  验证：app 测试以桩 provider 核对 ayanamsa 字段、12 条文本/摘要与错误
  路径（`qizheng.app` 8.40 秒）；真实 LAP 启动 7.91 秒，
  `state.spica_sidereal_chart` 为
  `恒星黄道 · Spica 定义 · 黄经偏移 24.199° · 12 锚点`，
  `state.spica_sidereal_chart_list` 为 12 条 343 字符（首条
  `太阳 本命 238.922° 恒星 214.723°`）。三套构建零告警、CTest 19/19、
  20/20、20/20、文档链接与 LAP 通过。决定见
  [ADR-0443](docs/adr/0443-app-spica-sidereal-view-lap-state.md)。
- **恒星黄道角宿一（Spica）定义动态 ayanamsa 与 Spica 恒星黄道盘
  （2026-12-28，已实现）**：缺口第 25 域仍记“星位定义动态 ayanamsa 未
  实现”。本仓库固定恒星表（BSC5 子集，ADR-0192）已含 Spica，本轮在
  `qizheng_ephemeris` 新增 `spica_ayanamsa_deg(provider, jd_tdb)`：调用
  `fixed_star_position(provider, FixedStar::Spica, jd_tdb)` 后取
  `normalize(Spica 视黄经 − 180°)`，使 Spica 恒星黄经恒为 180°（天秤 0°）；
  新增 `SpicaSiderealChart` 与 `spica_sidereal_chart(provider, chart)`，
  按 `sidereal_chart` 规则换算十曜黄经/星座/速度、上升/中天与十二宫宫头
  （速度减 ayanamsa 的 TDB ±0.5 天中心差分），黄纬/落宫/相位保留；输入
  须未标记恒星黄道，结果 `request.options.sidereal` 保持关闭；不改
  `AyanamsaSystem`、`SiderealOptions`、核心 `ayanamsa` 函数、自定义锚点、
  应用或 LAP。验证：真实 DE440s（`chart_jpl_test`）核对 ayanamsa、
  Spica 恒星黄经 180°（1e-12°）、整盘换算与相位/落宫、速度、错误路径；
  `qizheng.chart_jpl` 通过。三套构建零告警、CTest 19/19、20/20、20/20、
  文档链接与 LAP 通过。决定见
  [ADR-0442](docs/adr/0442-western-spica-defined-ayanamsa.md)。
- **应用七政升殿语义视图及只读 LAP 语义状态（2026-12-28，已实现）**：
  领域升殿（ADR-0197）此前应用只显示六种宫支表状态。本轮为
  `ChartViewModel` 追加 `dian_summary`、`dian_bodies` 与 `dian_text`，
  `make_chart_view_model` 对每颗星调用三参数
  `dignity_set(body, palace, mansion)` 筛选 `DignityState::Dian` 并按
  `ChartBody` 顺序生成 `星曜单字 宿名` 条目（如 `木 井`）；摘要
  `升殿 N 曜` 或 `无升殿`（查表失败留空、不影响排盘）；`BodyRow::dignity`
  仍只显示六种宫支表状态；LAP 新增只读 `state.dian` 与 `state.dian_list`，
  既有状态/页面/盘种/布局/绘制/截图不变。验证：app 测试独立筛选核对
  （`qizheng.app` 8.53 秒）；真实 LAP 启动 7.91 秒，
  `state.dian` 为 `升殿 1 曜`，`state.dian_list` 为 `木 井`。三套构建
  零告警、CTest 19/19、20/20、20/20、文档链接与 LAP 通过。决定见
  [ADR-0441](docs/adr/0441-app-dian-dignity-view-lap-state.md)。
- **应用七政五行生克与命宫恩用仇难语义视图及只读 LAP 语义状态
  （2026-12-28，已实现）**：七政领域 `life_palace_wuxing_relations`
  （ADR-0196）此前应用与 LAP 未使用。本轮为 `ChartViewModel` 追加
  `wuxing_summary`、`wuxing_relations`（4 条）与 `wuxing_text`，由
  `make_chart_view_model` 调用 `life_palace_wuxing_relations(chart.life.palace)`
  并按 `ChartBody` 顺序生成恩、用、仇、难星曜文本（失败留空、不影响
  排盘）；摘要如 `命宫 申 水 · 恩 金 · 用 木、炁 · 仇 火、罗 · 难 土、计`
  （午/未命宫五行项记作太阳/太阴）；LAP 新增只读 `state.wuxing_relations`
  与 `state.wuxing_relations_list`，既有状态/页面/盘种/布局/绘制/截图
  不变。验证：app 测试独立拼装四条文本与摘要核对（`qizheng.app` 8.47
  秒）；真实 LAP 启动 8.03 秒，`state.wuxing_relations` 为
  `命宫 申 水 · 恩 金 · 用 木、炁 · 仇 火、罗 · 难 土、计`，
  `state.wuxing_relations_list` 为 `恩 金 · 用 木、炁 · 仇 火、罗 · 难 土、计`。
  三套构建零告警、CTest 19/19、20/20、20/20、文档链接与 LAP 通过。
  决定见 [ADR-0440](docs/adr/0440-app-wuxing-relations-view-lap-state.md)。
- **应用命宫/身宫宫度摘要语义视图及只读 LAP 语义状态（2026-12-28，
  已实现）**：七政领域 `life_self_summary`（ADR-0195）此前只在页面零散
  文本中出现。本轮为 `ChartViewModel` 追加 `life_self_summary`、
  `life_self_lines`（2 条）与 `life_self_text`，`make_chart_view_model`
  调用 `life_self_summary(chart)` 填充（查表失败留空、不影响排盘）；摘要
  如 `命宫 申 · 宫主 水 · 度主 水 · 身宫 卯 · 宫主 火 · 度主 日`，两条
  完整文本如 `命宫 申 阳 宫主 水 度主 水 参水 1.86 古度`；LAP 新增只读
  `state.life_self` 与 `state.life_self_list`，既有状态/页面/盘种/布局/
  绘制/截图不变。验证：app 测试独立拼装两条文本与摘要核对（`qizheng.app`
  8.52 秒）；真实 LAP 启动 7.90 秒，`state.life_self` 为
  `命宫 申 · 宫主 水 · 度主 水 · 身宫 卯 · 宫主 火 · 度主 日`，
  `state.life_self_list` 为 `命宫 申 阳 宫主 水 度主 水 参水 1.86 古度 ·
  身宫 卯 阴 宫主 火 度主 日 房日 4.74 古度`。三套构建零告警、CTest
  19/19、20/20、20/20、文档链接与 LAP 通过。决定见
  [ADR-0439](docs/adr/0439-app-life-self-view-lap-state.md)。
- **应用七赫尔墨斯点与自定义阿拉伯点语义视图及只读 LAP 语义状态
  （2026-12-28，已实现）**：领域七赫尔墨斯点（ADR-0159）与自定义 Lot 公式
  （ADR-0437）此前未进入应用语义视图/LAP。本轮新增
  `WesternHermeticLotViewModel`、`WesternCustomLotViewModel`、
  `make_western_hermetic_lot_view_model(chart)` 与
  `make_western_custom_lot_view_model(chart, formula)`：七点生成中文名、
  星座/度数与落宫文本与 `昼盘/夜盘 · 7 个赫尔墨斯点` 摘要；自定义点以
  调用方公式生成昼夜、黄经三位小数、星座/度数与落宫摘要（主程序固定福点
  公式 `{上升, 月亮, 太阳}`、`sect_flip=true`）；`WesternViewModel` 追加
  可选 `hermetic_lots`/`custom_lot`，主程序初始与每次重建后构建（失败
  打印并留空）；LAP 新增只读 `state.hermetic_lots`、
  `state.hermetic_lots_list` 与 `state.custom_lot`，既有状态不变。验证：
  app 测试（7 条文本与汇总、福点与自定义 `{上升, 金星, 土星}` 公式、
  NaN 宫头错误，`qizheng.app` 8.43 秒）；真实 LAP 启动 7.91 秒，
  `state.hermetic_lots` 为 `夜盘 · 7 个赫尔墨斯点`，
  `state.hermetic_lots_list` 为 7 条 127 字符，`state.custom_lot` 为
  `夜盘 · 自定义阿拉伯点 140.300° 狮子 20°18′ 12宫`。三套构建零告警、
  CTest 19/19、20/20、20/20、文档链接与 LAP 通过。决定见
  [ADR-0438](docs/adr/0438-app-hermetic-custom-lot-view-lap-state.md)。
- **西洋自定义阿拉伯点（Lot）公式（2026-12-28，已实现）**：
  缺口第 17 域仍记“无其他传统变体、177 项全表或完整系统列表”。本轮新增
  `LotOperandKind`、`LotOperand`、`CustomLotFormula`、`CustomLotResult` 与
  `custom_lot(chart, formula)`：操作数可为 `ChartPoint`（十曜/上升/中天）
  或 `LotKind`（七赫尔墨斯点，按需调用 `hermetic_lots` 并继承其前提）；
  公式日生 `first + second − third`，`sect_flip=true` 且夜生改为
  `first + third − second`，`sect_flip=false` 昼夜同式；结果归一
  `[0, 360)` 并给出昼夜判定、星座与落宫；昼夜判定沿用太阳几何高度，始终
  需要太阳黄经/黄纬、真黄赤交角 `(0, 90)`、GAST 与地点；`ChartPoint`
  操作数要求该星曜存在且黄经有限或上升/中天有限，结果落宫需十二宫头有限
  并覆盖；不调用星历、不改 `Chart`、既有 API、相位、盘种、界面或 LAP；
  不复制固定 177 项表。验证：桩盘（Fortune/Spirit 与 `hermetic_lots`
  一致、`{Asc, Venus, Saturn}` 昼 70°/夜 130°、无翻转、`Lot` 操作数与
  错误路径）与真实 DE440s（七点黄经 1e-9/落宫/昼夜一致、自定义公式、
  `Lot` 操作数）。`qizheng.western` 与 `qizheng.chart_jpl` 通过。三套
  构建零告警、CTest 19/19、20/20、20/20、文档链接与 LAP 通过。决定见
  [ADR-0437](docs/adr/0437-western-custom-lot-formula.md)。
- **应用宫头参与相位格局语义视图及只读 LAP 语义状态（2026-12-28，已实现）**：
  领域 22 点宫头参与格局（ADR-0435）上轮加入；本轮沿用应用格局视图/
  只读 LAP 模式（ADR-0328）新增
  `make_western_house_cusp_aspect_pattern_view_model(chart, options = {})`：
  调用 `aspect_patterns_with_house_cusps`，文本中十曜用中文星体名、宫头用
  `第N宫头`，`summary` 为 `N 条相位格局：…` 或 `无相位格局`；`WesternViewModel`
  追加 `house_cusp_aspect_patterns`，主程序初始与每次重建后构建（失败打印
  `宫头参与相位格局视图失败` 并留空）；LAP 新增只读
  `state.house_cusp_aspect_patterns`，既有 `state.aspect_patterns` 不变。
  验证：app 测试（22 点桩盘 `大三角 太阳、月亮、第1宫头`、白羊
  `星群（白羊） 太阳、月亮、第1宫头`、NaN 宫头错误，`qizheng.app` 8.49
  秒）；真实 LAP 启动 7.99 秒 `state.house_cusp_aspect_patterns` 为
  `557 条相位格局`（长度 12739 字符，含 `大三角 第1宫头、第5宫头、第9宫头`
  等）。三套构建零告警、CTest 19/19、20/20、20/20、文档链接与 LAP 通过。
  决定见 [ADR-0436](docs/adr/0436-app-house-cusp-aspect-pattern-view-lap-state.md)。
- **西洋相位格局十二宫头参与（2026-12-28，已实现）**：
  缺口第 19 域仍记“宫头参与未实现”。相位格局已有十曜、角点参与
  （ADR-0293）与月球虚点参与（ADR-0297）；本轮新增
  `AspectPatternHouseMember`（十曜 + 十二宫头）、
  `AspectPatternWithHouseCusps`/`Set` 与
  `aspect_patterns_with_house_cusps(chart, options)`：点位 = 十曜 +
  `chart.houses.cusp_longitudes_deg[0..11]`，不读取 `Chart::angles`；
  `min_stellium_bodies` 3..22，几何/容许度沿用 `aspect_patterns`；用
  307 个 10 点覆盖子集（离线验证覆盖全部 C(22,5)）复用
  `aspect_patterns` 后映射去重，星群在 22 点单独计算；结果按类型/星座/
  points 排序。验证：桩盘 `{Sun, Moon, House1}` 大三角与白羊星群、
  `point_count=22`、最小 2/23、负容许度、NaN 宫头/星体错误；真实 DE440s
  纯十曜非星群与 `aspect_patterns` 双向一致、无重复、成员合法、
  `min_stellium_bodies=22` 可接受与 23/NaN 宫头报错。三套构建零告警、
  CTest 19/19、20/20、20/20、文档链接与 LAP 通过。决定见
  [ADR-0435](docs/adr/0435-western-aspect-patterns-with-house-cusps.md)。
- **应用主限方向汇总加入宫头映点与对映点（第 15 族）（2026-12-28，已实现）**：
  领域宫头映点主限（ADR-0433）上轮加入；本轮沿用应用主限汇总与只读 LAP
  模式（ADR-0319/0327/0416/0427）把它接入：在“映点”之后插入调用
  `primary_directions_to_house_cusp_antiscia(chart, options)`，压入
  “宫头映点”行（`row_value` 汇总 240 条与直接弧 0.313°–86.562°）；
  `rows` 固定 15 行，既有 14 族顺序/文本与四角/`state.primary_angle_directions`
  不变；`state.primary_directions` 含第 15 族；app 测试（桩 provider）核对
  15 条标签与固定条数（宫头映点 240）、宫头映点条数同领域、四角文本与上升
  非有限报错；真实 LAP 启动 7.79 秒含 `辅助点 40 条 · 直接弧
  0.063°–87.062° · 映点 200 条 · 直接弧 0.074°–71.646° · 宫头映点 240 条
  · 直接弧 0.313°–86.562° · 月虚点（真交点） 60 条`。三套构建零告警、
  CTest 19/19、20/20、20/20、文档链接与 LAP 通过。决定见
  [ADR-0434](docs/adr/0434-app-primary-direction-summary-house-cusp-antiscia.md)。
- **西洋主限十曜至十二宫头映点与对映点（2026-12-28，已实现）**：
  缺口第 24 域仍记“其他方向点未完成”。十二宫头映点/对映点已由
  ADR-0271（`house_cusp_antiscia`）提供，十曜映点方向点由 ADR-0426
  接入；本轮把宫头映点作为方向点：取十二宫头（1..12）映点/对映点黄经
  并视为黄纬 0，沿用非角宫头 Placidus 比例半日弧（ADR-0310），固定
  240 条（`body`→`house`→`kind`）；校验继承 `primary_directions` 与
  `house_cusp_antiscia`，错误带 `primary directions to house cusp
  antiscia` 上下文；宫头 1/10 与 `antiscion` 族同黄经时按宫头来源分别
  报告。验证：桩盘（40°N/30°E、GAST 100°、30° 等宫）独立映点公式与
  RA/δ、DSA/NSA、H、MD、比例半日弧重算全部 240 条；`InZodiaco` 全部
  十曜黄纬 NaN 按 0 重算、`InMundo` 报错；宫头 NaN、零速率与缺曜错误；
  真实 DE440s 逐条独立重算。三套构建零告警、CTest 19/19、20/20、20/20、
  文档链接与 LAP 通过。决定见
  [ADR-0433](docs/adr/0433-western-primary-direction-house-cusp-antiscia.md)。
- **西洋中世纪连续度数小限命名起点（2026-12-28，已实现）**：
  缺口第 16 域仍记“其他起点体系未实现”。`medieval_profection_at` 已有
  默认上升与任意显式黄经入口，本轮新增 `MedievalProfectionOrigin`
  （`Ascendant` 默认、`Midheaven`、`Fortune`、`Spirit`、`Sun`、`Moon`）
  与 `medieval_profection_origin_name`；`MedievalProfectionOptions`
  追加 `origin`、结果追加 `origin` 回显；未给显式黄经时按 `origin`
  取上升/中天（须有限）、福点/精神点（`hermetic_lots`，继承其前提）或
  太阳/月亮（本命黄经）；显式 `origin_longitude_deg` 保留但与非默认
  `origin` 冲突报错。验证：桩盘（上升 100°、中天 10°、太阳 123.45°、
  月亮 234.56°、七古典星与 30° 等宫）核对六种起点黄经与结果回显、
  福点/精神点与 `hermetic_lots` 一致、冲突/非法 origin/缺中天/缺太阳/
  缺福点前提错误与名称表；真实 DE440s 核对六种起点。三套构建零告警、
  CTest 19/19、20/20、20/20、文档链接与 LAP 通过。决定见
  [ADR-0432](docs/adr/0432-western-medieval-profection-origins.md)。
- **西洋希腊十年 L1/L2 日周期变体（2026-12-28，已实现）**：
  缺口第 15 域仍记“L1/L2 日周期变体未实现”。既有 `DayCycle`（ADR-0300）
  只在 L3/L4 使用各曜小年天数循环，本轮把起始层扩到 L2 与 L1：
  `DecennialsSubdivision` 追加 `DayCycleFromL2`/`DayCycleFromL1`，
  `DayCycleFromL2` 保持 L1 129 个月、L2–L4 日周期；`DayCycleFromL1` 每个
  L1 改为 129 天、L2–L4 日周期；日周期层子周期长度 = 各曜小年天数
  （19/25/20/8/15/12/30，合计 129 天）从父主星按同一 `sequence` 循环
  到父终点并截断，子周期数上限 1000；`DayCycleFromL1` 的主周期数估算改
  用 `129/year_days`。验证：桩盘 `DayCycleFromL2` 40 年首个 L1 3870 天
  与 210 个 L2、`max_level=4` 退化 L3/L4；`DayCycleFromL1` 2 年 6 个 L1
  （5×129 + 75）、首个 L1 七项 L2 合计 129、末个 L1 月亮 25/土星 30/
  太阳 19/水星 1、`max_level=1` 只 3 个 L1；名称表；真实 DE440s 30 年
  `DayCycleFromL2` 首个 L1 210 个 L2 与 1 年 `DayCycleFromL1` 首个 L1
  129 天/7 个 L2。三套构建零告警、CTest 19/19、20/20、20/20、文档链接
  与 LAP 通过。决定见
  [ADR-0431](docs/adr/0431-western-decennials-day-cycle-l1-l2.md)。
- **恒星黄道用户自定义 ayanamsa 锚点（2026-12-28，已实现）**：
  缺口第 25 域仍记“用户自定义锚点未实现”。P03 总进动黄经与 IAU 2000B
  章动已由 ADR-0216 引入，本轮新增 `AyanamsaAnchor` 与
  `ayanamsa_deg`/`sidereal_longitude_deg`/`tropical_longitude_deg` 的锚点
  重载：`normalize(anchor + P03(jd_tt) − P03(anchor.jd_tt) + (True 时
  Δψ(jd_tt)))`，锚点值视为平 ayanamsa；不改系统重载、`Chart`、
  `ChartOptions` 或 `sidereal_chart`。验证：桩盘以 Lahiri/Fagan 锚点
  核对 Mean/True 与系统逐位一致、任意 12.5° 锚点 J2100 与 Lahiri 进动差
  一致、双向换算/回绕/往返与错误路径；真实 DE440s 以两套锚点在本命 TT
  与系统差 ≤ 1e-12。三套构建零告警、CTest 19/19、20/20、20/20、文档
  链接与 LAP 通过。决定见
  [ADR-0430](docs/adr/0430-ayanamsa-custom-anchor.md)。
- **应用法达视图与只读 LAP 接入第五、六层（2026-12-28，已实现）**：
  领域第五、六层细分由 ADR-0428 提供后，应用法达视图只回填到第四层，
  主程序默认 `max_level=2`，LAP `state.firdaria` 只到子周期。本轮在
  `WesternFirdariaViewModel` 末尾追加 `subsubsubsubperiod_ruler`/
  `subsubsubsubsubperiod_ruler`，`make_western_firdaria_view_model` 对
  `moment->deeper_subperiods` 追加“第五层”“第六层”摘要；主程序初始与
  每次重建以 `FirdariaOptions{max_level=6}` 构建，只读 LAP 状态自动
  含第三至第六层；`state.firdaria_periods`、页面、盘种、布局、绘制、
  截图不变。验证：app 测试 `max_level=4` 既有断言不变，新增
  `max_level=6` 摘要含第五/六层与新字段、非法 7 报错（`qizheng.app`
  8.25 秒）；真实 LAP 启动 7.80 秒 `state.firdaria` 为 `目标 0.000 岁 ·
  夜生 · 主周期 月亮 0.000–9.000 岁 · … · 第六层 月亮 0.000–0.001 岁`。
  三套构建零告警、CTest 19/19、20/20、20/20、文档链接与 LAP 通过。
  决定见 [ADR-0429](docs/adr/0429-app-firdaria-deep-levels-lap-state.md)。
- **西洋法达第五、六层细分（2026-12-28，已实现）**：
  缺口第 11 域仍记“第五层及以上未实现”。法达 `children` 递归已按
  `max_level` 泛化，第四层由 ADR-0320 提供，本轮把上限扩到 1..6：
  `FirdariaOptions::max_level` 1..6（默认 2），第 5、6 层按父层同一规则
  递归（Equal 7 等分 / AbProportional 9 位比例，首末对齐父周期）；
  `FirdariaMoment` 末尾追加 `deeper_subperiods`，`firdaria_at` 改为
  沿 `children` 从第 3 层逐层下钻至 `max_level`，第 5、6 层匹配子周期
  依次压入，既有 `subperiod`/`subsubperiod`/`subsubsubperiod` 不变；
  `max_level=7` 报 `firdaria max_level must be in 1..6`。验证：桩盘
  Equal 五层（L2..L5 各 7 项、L5 children 空）与六层（L6 非空、L6
  children 空、`deeper_subperiods.size()==2`）、AB 五层每层 9 项与路径、
  第七层报错；真实 DE440s 重复五、六层结构与路径核对；app 测试中法达
  视图旧 `max_level=5` 非法断言改为 7。三套构建零告警、CTest 19/19、
  20/20、20/20、文档链接与 LAP 通过。决定见
  [ADR-0428](docs/adr/0428-western-firdaria-deeper-levels.md)。
- **应用主限方向汇总加入映点与对映点（第 14 族）（2026-12-28，已实现）**：
  领域映点/对映点主限（ADR-0426）上轮加入；本轮沿用应用主限汇总与只读
  LAP 语义状态模式（ADR-0319/ADR-0327/ADR-0416）把它接入汇总：在“辅助点”
  之后插入调用 `primary_directions_to_antiscia(chart, options)`，压入
  “映点”行（`row_value` 汇总 200 条与直接弧 0.074°–71.646°）；`rows`
  固定 14 行，既有 13 族顺序/文本与四角/`state.primary_angle_directions`
  不变；`state.primary_directions` 含第 14 族；app 测试（桩 provider）
  核对 14 条标签与固定条数（映点 200）、映点条数同领域、四角文本与上升
  非有限报错；真实 LAP 启动 7.80 秒含 `辅助点 40 条 · 直接弧
  0.063°–87.062° · 映点 200 条 · 直接弧 0.074°–71.646° · 月虚点（真交点）
  60 条`。三套构建零告警、CTest 19/19、20/20、20/20、文档链接与 LAP
  通过。决定见
  [ADR-0427](docs/adr/0427-app-primary-direction-summary-antiscia.md)。
- **西洋主限十曜至映点与对映点（2026-12-28，已实现）**：
  缺口第 24 域仍记“其他阿拉伯点等方向点未做”。映点/对映点已有独立
  领域 API（ADR-0164），本轮把它们作为主限方向点接入：方向点取
  `antiscion_positions` 中十曜映点 `normalize(180°−L)` 与对映点
  `normalize(360°−L)` 黄经并视为黄纬 0，沿用非角宫头的 Placidus 比例
  半日弧公式（ADR-0310）与 ADR-0315 的接入方式，固定 200 条
  （10 × 10 × 2，含星体到自身映点/对映点），按 body→source→kind 排序；
  校验继承 `primary_directions` 与 `antiscion_positions`。验证：桩盘
  （40°N/30°E、GAST 100°、30° 等宫）以 `antiscion_positions` 与独立公式
  核对源黄经，独立重算 200 条正逆弧、年数与 TDB；`InZodiaco` 全部黄纬
  NaN 按 0 重算、`InMundo` 报错；覆盖宫头 NaN、零速率与缺曜；真实
  DE440s 逐条独立重算。三套构建零告警、CTest 19/19、20/20、20/20、
  文档链接与 LAP 通过。决定见
  [ADR-0426](docs/adr/0426-western-primary-direction-antiscia.md)。
- **应用月食 Danjon 地影口径视图及只读 LAP 语义状态（2026-12-28，已实现）**：
  领域月食地影模型选项（ADR-0422）已加入，但应用月食视图只用默认几何
  口径。本轮把选项接到应用构建入口：`make_western_lunar_eclipse_view_model`
  的两个重载新增 `const western::LunarEclipseOptions& options = {}`，并透传
  到状态、窗口搜索、接触与可见性；`WesternViewModel` 新增可选
  `lunar_eclipse_danjon`，主程序以 Danjon 与星盘地点构建完整对照视图；
  LAP 新增只读 `state.lunar_eclipse_danjon`、`_list`、`_events`、
  `_contacts`、`_visibility`；既有几何 `state.lunar_eclipse*` 不变；不改变
  页面、盘种、布局、绘制或截图。app 测试以桩盘核对 Danjon 视图
  kind/食分/7 行/摘要/事件/接触/可见性及其文本与领域 Danjon 独立拼装一致、
  食分大于几何且事件文本不同；真实 LAP（默认 0°, 0°）启动 8.16 秒，初始
  Danjon `_events` 为 2025-09-07（1.362/2.344）与 2026-03-03（1.151/2.184），
  2025-09-07 接触 P1 15:28:27、U1 16:27:07、U2 17:30:45、U3 18:52:54、
  U4 19:56:33、P4 20:55:07 UT1 与公开目录差 ≤ 7 秒；改时刻
  2025-09-07T18:12:58 后含 2025-03-14（1.179/2.260）等三次。三套构建零
  告警、CTest 19/19、20/20、20/20、文档链接与 LAP 通过。决定见
  [ADR-0425](docs/adr/0425-app-lunar-eclipse-danjon-view-lap-state.md)。
- **应用日食全局接触视图及只读 LAP 语义状态（2026-12-28，已实现）**：
  领域日食全局接触（ADR-0423）上轮加入，应用日食视图（ADR-0418/ADR-0421）
  尚无全局接触。本轮沿用应用月食接触视图模式（ADR-0414）：
  `WesternSolarEclipseViewModel` 追加 `contact_events`/
  `contact_events_text`；`build_western_solar_eclipse_view_model` 在逐事件
  构建 events 的同时调用 `solar_eclipse_contacts`，每条
  `类型 最大食UT1 UT1 · P1 … UT1 · U1 … · U4 … · P4 …`（仅存在接触，
  偏食只有 P1/P4），以 ` · ` 连接；全局接触与地点无关，故二参与三参重载
  都填充，既有 events/local_events 不变；主程序新增只读 LAP
  `state.solar_eclipse_contacts`；不改变页面、盘种、布局、绘制或截图。
  app 测试以桩盘逐事件独立调用 `solar_eclipse_contacts` 拼装并与两重载
  比对；真实 LAP 启动 8.17 秒，初始 `state.solar_eclipse_contacts` 为
  `日偏食 2025-09-21 19:41:55 UT1 · P1 2025-09-21 17:29:43 UT1 · P4
  2025-09-21 21:54:13 UT1 · 日环食 2026-02-17 12:11:57 UT1 · P1
  2026-02-17 09:56:06 UT1 · U1 2026-02-17 11:41:38 UT1 · U4 2026-02-17
  12:42:12 UT1 · P4 2026-02-17 14:27:41 UT1`，改为 2025-09-07T18:12:58 后
  含 2025-03-29（P1 08:50:44、P4 12:44:08）等三次；既有事件文本不变。
  三套构建零告警、CTest 19/19、20/20、20/20、文档链接与 LAP 通过。决定见
  [ADR-0424](docs/adr/0424-app-solar-eclipse-contacts-view-lap-state.md)。
- **西洋日食全局接触时刻（2026-12-28，已实现）**：
  日食几何（ADR-0417）已有最大食与类型，本地见食（ADR-0420）给出单地点
  C1–C4，但缺“全球接触时刻”。NASA/EclipseWise 目录给出 P1（半影第一次
  接触地球）、U1（本影/反本影第一次接触地球，中央食）、U4（中央食最后
  接触）、P4（半影最后接触）。本轮新增 `SolarEclipseContacts` 与
  `solar_eclipse_contacts(provider, maximum_jd_tdb)`（`qizheng_core`）：
  以已有 `solar_eclipse_geometry` 求 `d(t) = R_e + 半影半径(t)`（P1/P4）
  与 `d(t) = R_e + |本影半径(t)|`（U1/U4；本影半径负值表示反本影）的根，
  自最大食 0.005 天步长向两侧扫描（最多 2 天）包围符号变化后二分 60 次；
  P1/P4 对所有日食存在，U1/U4 仅日全食、日环食与全环食存在（偏食为空）。
  验证：真实 DE440s 2024-04-08 日全食 P1 15:42:14、U1 16:38:50、U4
  19:55:50、P4 20:52:29 UT1（Wikipedia 15:42:07/16:38:44/19:55:29/20:52:14，
  差 ≤ 21 秒）；2023-10-14 日环食 P1 15:03:40/U1 16:09:57/U4 19:49:02/P4
  20:55:17（KASI 15:03:38.4/16:09:59.1/19:48:53.5/20:55:06.9，差 ≤ 10 秒）；
  2025-03-29 偏食仅 P1 08:50:44/P4 12:44:08（EclipseWise 08:50:40.6/
  12:43:42.2，差 ≤ 26 秒，u1/u4 为空）；2026-02-17 掠地环食对照 KASI 差
  ≤ 60 秒；各接触处以 `solar_eclipse_state` 复核 `d ≈ R_e + 半径`
  （容差 1e-2 km）；错误路径覆盖非有限最大食与非日食输入。三套构建零
  告警、CTest 19/19、20/20、20/20、文档链接与 LAP 通过。决定见
  [ADR-0423](docs/adr/0423-western-solar-eclipse-global-contacts.md)。
- **西洋月食地影模型选项（2026-12-28，已实现）**：
  缺口第 22 域此前记“未做大气放大”。既有月食几何用纯几何球体影锥，与
  NASA 5MCLE 目录（Danjon 放大）相比食分小约 0.018。NASA “Enlargement of
  Earth's Shadows” 页面给出公开公式：Danjon `Ru = 1.01 × Pm − Ss + Ps`、
  `Rp = 1.01 × Pm + Ss + Ps`（1/85 放大与 1/594 扁率修正合并为 1.01，目录
  采用）；Chauvenet `1.02 × (0.998340 × Pm ∓ Ss + Ps)`（0.998340 为 45°
  平均扁率修正）。本轮新增 `LunarEclipseShadowModel`（Geometric/Danjon/
  Chauvenet）与 `LunarEclipseOptions`（默认 Geometric），并为
  `lunar_eclipse_state`/`find_lunar_eclipses`/`lunar_eclipse_contacts`/
  `lunar_eclipse_visibility` 增加 `options` 尾参（默认不变）。验证：桩盘
  核对 Danjon/Chauvenet 半径与食分对 Pm/Ss/Ps 独立公式、`Chauvenet >
  Danjon > Geometric`、搜索与接触条件；真实 DE440s Danjon 食分 2025-03-14
  1.1789/2.2598、2025-09-07 1.3623/2.3444、2026-03-03 1.1511/2.1842、
  2026-08-28 0.9303/1.9648（NASA 1.1784/2.2595、1.3619/2.3440、
  1.1507/2.1838、0.9299/1.9645，差 ≤ 0.0005），持续期 326.7/209.4/82.1 与
  337.8/198.1 分钟与目录一致（差 ≤ 0.2 分）；默认几何既有断言不变。三套
  构建零告警、CTest 19/19、20/20、20/20、文档链接与 LAP 通过。来源见
  （https://eclipse.gsfc.nasa.gov/LEcat5/shadow.html）；决定见
  [ADR-0422](docs/adr/0422-lunar-eclipse-shadow-model-options.md)。
- **应用食相地点视图及只读 LAP 语义状态（2026-12-28，已实现）**：
  领域月食地点可见性（ADR-0419）与日食本地见食（ADR-0420）已加入，但应用
  月食/日食语义视图只含地心口径。本轮沿用应用食相语义视图模式
  （ADR-0412/ADR-0414/ADR-0418）接入地点口径：`WesternLunarEclipseViewModel`
  追加 `visibility_events`/`visibility_events_text`，
  `WesternSolarEclipseViewModel` 追加 `local_events`/`local_events_text`；
  `make_western_lunar_eclipse_view_model` 与
  `make_western_solar_eclipse_view_model` 各新增接受 `GeoLocation` 的
  三参重载，逐窗口事件调用领域函数拼装文本（月食 `类型 UT1 时刻 ·
  最大食高度 …° · 本地可见/不可见`；日食本地有食 `类型 UT1 时刻 · 本地
  类型 本地UT1时刻 · 食分 … · 遮掩率 …% · 太阳高度 …° · 本地可见/不可见`，
  本地无食 `类型 UT1 时刻 · 本地 无日食`）；二参重载保留且新字段为空；
  主程序以星盘请求地点填充；LAP 新增只读 `state.lunar_eclipse_visibility`
  与 `state.solar_eclipse_local`；不改变页面、盘种、布局、绘制或截图。
  app 测试以桩盘逐事件独立拼装核对并验证二参空字段；真实 LAP（默认地点
  0°, 0°）初始月食可见性 `月全食 2025-09-07 18:11:49 UT1 · 最大食高度
  3.3° · 本地可见 · 月全食 2026-03-03 11:33:43 UT1 · 最大食高度 -78.7° ·
  本地不可见`，日食本地见食两者本地无日食；改为 2025-09-07T18:12:58 后
  月食含 2025-03-14（−12.2° 本地可见）至 2026-03-03 三次，日食含
  2025-03-29、2025-09-21、2026-02-17 本地无日食；启动 8.34 秒。三套构建
  零告警、CTest 19/19、20/20、20/20、文档链接与 LAP 通过。决定见
  [ADR-0421](docs/adr/0421-app-eclipse-location-views-lap-state.md)。
- **西洋日食本地见食（2026-12-28，已实现）**：
  缺口第 22 域此前记“未做日食可见性与大气放大”。日食几何（ADR-0417）只给
  地心口径；公开本地见食表（EclipseWise Solar Eclipse Circumstances
  Calculator、城市表）以 C1/C4 为外切、C2/C3 为内切（全食/环食时存在）、
  最大食为日月中心角距最小、食分 `(r_s+r_m−sep)/(2 r_s)`。本轮自研
  `SolarEclipseLocalCircumstances` 与
  `solar_eclipse_local_circumstances(provider, maximum_jd_tdb, location)`
  （`qizheng_ephemeris`）：按椭球地球（a=6378.14 km、f=1/298.257223563）
  与真赤道视位置求站心日月向量，±0.35 天粗扫 + 60 次黄金分割求本地最大
  食，按站心分离角与视半径判本地类型，给出食分、遮掩率、太阳高度/阈值、
  本地可见性（C1–C4 内太阳升落判据），固定步长包围 + 70 次二分求 C1–C4
  （含本地全食/环食的 C2/C3）。验证：真实 DE440s 的 2024-04-08 日全食：
  Waco（31.5493N,97.1467W）C1 17:20:27/C2 18:38:00/最大 18:40:07/C3
  18:42:13/C4 20:00:44 UTC 与公开表差 ≤ 6 秒、食分 1.01993（公开 1.02）；
  Dallas（32.7767N,96.7970W）差 < 1 分钟、食分 1.0154；New York
  （40.7128N,74.0060W）与 Los Angeles（34.0522N,118.2437W）分本地偏食
  0.91085/0.57993 且只有 C1/C4；Sydney/London 有本地偏食但太阳高度
  −39.82°/−9.71° 不可见；Cape Town 本地无食（食分 −1.0550）、Anchorage
  本地无食但太阳高度 23.55° 仍不可见；错误路径覆盖非有限最大食、非法
  地点与非日食输入。三套构建零告警、CTest 19/19、20/20、20/20、文档
  链接与 LAP 通过。决定见
  [ADR-0420](docs/adr/0420-solar-eclipse-local-circumstances.md)。
- **西洋月食地点可见性（2026-12-28，已实现）**：
  缺口第 22 域此前记“未做可见性与大气放大”。月食几何与接触时刻已给出
  类型/最大食/P1–P4，但没有“某地点能否看见”的接口；NASA 5MCLE 目录给出
  最大食时刻与 “Greatest in Zenith” 坐标（该时刻月球位于天顶的地点），
  可见性图以月食期间月球在地平线上与否划分区域。本轮按地平线口径自研
  `LunarEclipseVisibility` 与
  `lunar_eclipse_visibility(provider, maximum_jd_tdb, location)`（位于
  `qizheng_ephemeris`，planetary_hours.hpp/.cpp）：以 `lunar_eclipse_state`
  确认月食、`lunar_eclipse_contacts` 取 P1/P4，复用文件内的月球赤道视
  位置/几何高度与月球默认阈值（`0.7275 × asin(6378.14 / 月距) − 0.5667°`），
  得 `maximum_altitude_deg`、`threshold_deg`、`visible_at_maximum` 与
  P1–P4 内 `visible_during_eclipse`（`rise_set_events` 查升落，无升落比较
  P1 高度）。验证：桩盘（满月、月黄纬 0.2°）联动赤纬与地方恒星时核对上/
  下中天高度 `±(90° − |δ|)` 与阈值、错误路径；真实 DE440s 核对 2025-03-14
  全食（北京 −34.6345° 不可见、伦敦食期间可见但最大食 −5.3925°、纽约
  44.2276° 可见）、2025-09-07 全食（北京 36.5245° 可见、伦敦 −2.6911°、
  纽约 −51.2097° 不可见）、2026-08-28 偏食（北京 −59.3938° 不可见、伦敦
  8.7735° 可见），并对照 NASA 5MCLE Greatest in Zenith 坐标 2025-03-14
  (3N,102W) 89.5935°、2025-09-07 (6S,87E) 89.6426°、2026-08-28 (9S,63W)
  89.6801° 与对跖点；三套构建零告警、CTest 19/19、20/20、20/20、文档
  链接与 LAP 通过。决定见
  [ADR-0419](docs/adr/0419-lunar-eclipse-location-visibility.md)。
- **应用日食视图及只读 LAP 语义状态（2026-12-28，已实现）**：
  领域日食几何（ADR-0417）上轮加入；本轮沿用应用月食视图模式（ADR-0412/
  ADR-0414）把日食接入应用与只读 LAP。新增 `WesternSolarEclipseViewModel`
  与 `make_western_solar_eclipse_view_model(provider, jd_tdb)`，以
  `solar_eclipse_state` 取当前状态、`find_solar_eclipses` 搜索前后各 180
  天事件，固定 8 行与事件文本（`类型 UT1 时刻 UT1 · gamma … · 轴距 … km`，
  按最大食升序）；`WesternViewModel` 追加可选 `solar_eclipse`，主程序在
  初始与每次重建后填充；LAP 新增只读 `state.solar_eclipse`、
  `state.solar_eclipse_list`、`state.solar_eclipse_events`；不改变页面、
  盘种、布局、绘制或截图；不含共享目标时刻、可见性、局部食分或接触时刻。
  app 测试以桩盘核对当前日环食（384400 km/0.2°）、日全食（360000 km/
  0.0°）、无日食（2.0°）、8 行、摘要、窗口事件独立拼装与非有限 TDB 错误；
  真实 LAP 初始 `当前 无日食 · 前后 180 天 2 次日食`（2025-09-21 日偏食
  19:41:55 UT1、2026-02-17 日环食 12:11:57 UT1），改时刻
  2024-04-08T18:17:20 后 `当前 日全食 · 前后 180 天 3 次日食`（2023-10-14、
  2024-04-08、2024-10-02），启动 8.31 秒。三套构建零告警、CTest 19/19、
  20/20、20/20、文档链接与 LAP 通过。决定见
  [ADR-0418](docs/adr/0418-app-solar-eclipse-view-lap-state.md)。
- **西洋日食几何（2026-12-28，已实现）**：
  缺口第 22 域此前记“未做日食、可见性与大气放大”。NASA 5MCSE 目录口径：
  偏食仅半影触地、环食反本影触地、全食本影触地、全环食本影与反本影在
  不同区域都触地；gamma 为最大食时影轴到地心距离 / 地球赤道半径（影轴
  过地心北侧为正）；最大食为影轴最接近地心的时刻
  （https://eclipse.gsfc.nasa.gov/SEcat5/SE2001-2100.html）。自研球体
  影轴几何：由日月地心视位置求地心到影轴距离、基本平面本影/半影半径，
  `d > R_e + 半影` 无食；`d < R_e` 按影轴与地表两交点处本影半径符号判
  全食/环食/全环食；`d ≥ R_e` 但本影/反本影擦过则全食/环食（非中心食），
  否则偏食。新增 `SolarEclipseKind`、`SolarEclipseState`、
  `SolarEclipseEvent`、`solar_eclipse_name`、`solar_eclipse_state`、
  `find_solar_eclipses`；搜索用 `lunar_phase_times` 的新月 ±1 天 0.05 天
  粗扫 + 60 次黄金分割最小化影轴距。验证：桩盘独立重算全食/环食/全环食/
  偏食/无食；真实 DE440s 与 NASA 目录 8 次事件（2005-04-08 全环食、
  2023-10-14 环食、2024-04-08 全食、2025-03-29 偏食、2025-09-21 偏食、
  2026-02-17 环食、2026-08-12 全食、2027-08-02 全食）类型/gamma/最大食
  时刻吻合（实测 < 1 秒，gamma 4 位小数一致）；三套构建零告警、CTest
  19/19、20/20、20/20、文档链接与 LAP 通过。见
  [ADR-0417](docs/adr/0417-western-solar-eclipse.md)。
- **应用主限方向汇总加入世界反平行（第 13 族）（2026-12-28，已实现）**：
  领域世界反平行（ADR-0415）上轮加入；本轮沿用应用主限汇总与只读 LAP
  语义状态模式（ADR-0319/ADR-0327）把它接入汇总：在“世界”之后插入调用
  `primary_directions_mundane_contra_parallels(chart, options)`，压入
  “世界反平行”行（`row_value` 汇总 90 条与直接弧范围）；`rows` 固定 13 行，
  不新增 LAP 键，不改页面、盘种、布局、绘制或截图。app 测试核对 13 条
  标签、固定条数与世界反平行同领域；真实 LAP `state.primary_directions`
  13 族含 `世界 90 条 · 直接弧 0.122°–301.340° · 世界反平行 90 条 · 直接弧
  0.736°–353.510°`，启动 8.00 秒。三套构建零告警、CTest 19/19、20/20、
  20/20、文档链接与 LAP 通过。决定见
  [ADR-0416](docs/adr/0416-app-primary-direction-summary-mundane-contra-parallels.md)。
- **西洋主限 Placidian mundane contra-parallel（2026-12-28，已实现）**：
  缺口第 24 域此前记“世界反平行（mundane contra-parallel）未做”。
  Makransky《Primary Directions》公开定义：mundane parallel 为两点位于
  子午圈异侧、地平线同侧且 MD/SA 比值相同；mundane contra-parallel 为
  两点位于子午圈同侧、地平线异侧且 MD/SA 比值相同
  （https://astro-zeus.ru/library/files/Makransky_Primary-Directions.pdf）。
  复用 ADR-0313 的带符号归一化子午比例 `f = sign(H)×MD/SA`（上方
  `MD=|H|`、`SA=DSA`；下方 `MD=180°−|H|`、`SA=NSA`）与 90 个有序对；
  新增 `PrimaryDirectionMundaneContraParallel`、
  `PrimaryDirectionMundaneContraParallelSet` 与
  `primary_directions_mundane_contra_parallels(chart, options)`；目标
  `f_promissor = f_significator` 且位于参照星相反地平线侧：参照星在上方
  时 `H_target = signed(180° − f_significator × NSA_promissor)`，下方时
  `H_target = f_significator × DSA_promissor`；直接/逆向弧为沿 H 增减到
  唯一目标的最小非负模 360° 弧；校验继承 mundane parallel（十曜齐全、
  tan φ tan δ ∈ [-1,1]、DSA/NSA > 1e-9、InMundo 黄纬有限），错误带
  `primary directions mundane contra parallels` 上下文；不含 mundane
  parallel 本身、rapt parallel、其他半日弧体系、其他方向点、页面或
  LAP。验证：桩盘与真实 DE440s 独立重算全部 90 条（两套 frame、黄纬
  NaN 行为），InZodiaco 忽略黄纬、InMundo 黄纬 NaN 报错，零速率/缺曜
  错误；三套构建零告警、CTest 19/19、20/20、20/20、文档链接与 LAP 通过。
  来源还有 Alan Leo《Primary Directions》
  （https://archive.org/download/alan-leo-primary-directions/Alan%20Leo%20Primary%20Directions.pdf）；
  决定见
  [ADR-0415](docs/adr/0415-western-primary-direction-mundane-contra-parallels.md)。
- **应用月食接触视图及 LAP 语义状态（2026-12-28，已实现）**：
  领域月食接触时刻（ADR-0413）上轮加入；本轮沿用应用月食视图/月相语义
  视图模式（ADR-0412、ADR-0410）把接触接入应用与只读 LAP。新增
  `WesternLunarEclipseViewModel::contact_events`/`contact_events_text`，
  `make_western_lunar_eclipse_view_model` 对窗口每个事件调用
  `lunar_eclipse_contacts(provider, event.maximum_jd_tdb)`，每条接触文本
  `<类型> <最大食 UT1> UT1 · P1 <UT1> UT1 · U1 … · P4 …`（仅存在接触、
  每项完整 UT1 日期时间），以 ` · ` 连接；已有 events/events_text/rows/
  summary 不变；LAP 新增只读 `state.lunar_eclipse_contacts`；不改变页面、
  盘种、布局、绘制或截图；未接入日食、可见性或共享目标时刻。app 测试桩
  以月黄纬 0.2° 逐事件独立调用 `lunar_eclipse_contacts` 拼装核对
  contact_events/contact_events_text，当前月全食视图 contact_events 数同
  事件数，非有限 TDB 错误；专项 `qizheng.app` 通过 8.26 秒。真实 LAP
  初始 `state.lunar_eclipse_contacts`：`月全食 2025-09-07 18:11:49 UT1 ·
  P1 2025-09-07 15:29:31 UT1 · U1 2025-09-07 16:28:14 UT1 · U2 2025-09-07
  17:32:05 UT1 · U3 2025-09-07 18:51:35 UT1 · U4 2025-09-07 19:55:26 UT1 ·
  P4 2025-09-07 20:54:02 UT1 · 月全食 2026-03-03 11:33:43 UT1 · P1
  2026-03-03 08:45:35 UT1 · U1 2026-03-03 09:51:18 UT1 · U2 2026-03-03
  11:06:30 UT1 · U3 2026-03-03 12:00:54 UT1 · U4 2026-03-03 13:16:04 UT1 ·
  P4 2026-03-03 14:21:56 UT1`；时间面板改为 2025-09-07T18:12:58 后
  前缀为 `月全食 2025-03-14 06:58:47 UT1 · P1 2025-03-14 03:58:42 UT1 ·
  U1 2025-03-14 05:10:54 UT1 · U2 2025-03-14 06:27:57 UT1 · U3 2025-03-14
  07:29:35 UT1 · U4 2025-03-14 08:46:38 UT1 · P4 2025-03-14 09:58:55
  UT1 · …`，窗口 3 次全食；启动到读取 7.99 秒。决定见
  [ADR-0414](docs/adr/0414-app-lunar-eclipse-contacts-view-lap-state.md)。
  三套构建零告警、CTest（19/19、20/20、20/20）、文档链接与 LAP 冒烟通过。
- **西洋月食接触时刻（Lunar Eclipse Contacts）（2026-12-28，已实现）**：
  领域月食几何（ADR-0411）与月食应用视图（ADR-0412）已做，但无接触时刻
  与阶段持续期。公开资料（NASA 5MCLE、NASA RP1398 接触定义与 2025-09-07
  月食页）把 P1/P4 定为月球与半影外缘的外切、U1/U4 为与月球与地球本影
  外缘的外切、U2/U3 为本影内缘的内切；持续期分别为 P4−P1、U4−U1、
  U3−U2。本轮在核心库新增 `LunarEclipseContacts` 与
  `lunar_eclipse_contacts(provider, maximum_jd_tdb)`：按最大食时刻月食
  类型决定接触（半影 P1/P4、偏食 P1/U1/U4/P4、全食六项），在 ±0.5 天内
  以 0.02 天步长向两侧扫描 + 60 次二分，对当时刻半径的
  `d−(ρ_p+ρ_m)`、`d−(ρ_u+ρ_m)`、`d−(ρ_u−ρ_m)` 求根；返回 TDB，缺失
  接触以 `std::nullopt` 表示；不重新求最大食、不依赖地点/地球定向/
  UT1-TT；不含日食、可见性、Danjon 放大、地球椭率、应用视图或 LAP。
  桩测试核对全食（月黄纬 0.2°）六接触顺序与阈值、偏食（0.5°）U2/U3
  缺失、半影（1.2°）仅 P1/P4、无食（1.6°）/非有限/provider 失败/
  非月食时刻错误；真实 DE440s 2025-09-07 月全食 UT1 六接触 P1 15:29:31、
  U1 16:28:14、U2 17:32:05、U3 18:51:35、U4 19:55:26、P4 20:54:02，
  持续期 324.506/207.194/79.495 分钟（NASA 326.7/209.4/82.1；本实现无
  Danjon 放大，故略短）；2026-08-28 月偏食 P1 01:25:12、U1 02:35:12、
  U4 05:50:43、P4 07:00:35 UT1（U2/U3 缺失），持续期 335.375/195.516 分钟
  （NASA 337.8/198.1）。来源：
  [NASA Five Millennium Catalog of Lunar Eclipses](https://eclipse.gsfc.nasa.gov/LEcat5/LE2001-2100.html)、
  [NASA 5MCLE-Text10](https://eclipse.gsfc.nasa.gov/5MCLE/5MCLE-Text10.pdf)、
  [NASA RP1398 接触定义](https://eclipse.gsfc.nasa.gov/SEpubs/19990811/RP1398.pdf)；
  决定见 [ADR-0413](docs/adr/0413-western-lunar-eclipse-contacts.md) 与
  `docs/WESTERN.md`。三套构建零告警、CTest（19/19、20/20、20/20）、文档
  链接与 LAP 冒烟通过。
- **应用月食视图及 LAP 语义状态（2026-12-28，已实现）**：
  领域月食几何（ADR-0411）上轮加入；本轮沿用月相照明/月相时刻语义视图
  模式（ADR-0410、ADR-0337）把月食接入应用与只读 LAP。新增
  `WesternLunarEclipseViewModel` 与
  `make_western_lunar_eclipse_view_model(provider, jd_tdb)`：以星盘 TDB
  时刻调用 `lunar_eclipse_state`，并在 `[jd−180, jd+180]`（总 360 天）
  调用 `find_lunar_eclipses`；输出当前 7 字段、固定 7 行 `rows`（类型、
  轴距、本影/半影角半径、月球角半径、本影/半影食分，食分可为负）、
  `summary`（`当前 无月食 · 前后 180 天 2 次月食`）、`events`（每条
  `月全食 2025-09-07 18:11:49 UT1 · 本影食分 1.344 · 半影食分 2.326`）
  与两个 ` · ` 拼接文本；`WesternViewModel` 追加可选 `lunar_eclipse`，
  主程序在初始与每次重建后以星盘 TDB 填充；LAP 新增只读
  `state.lunar_eclipse`、`state.lunar_eclipse_list` 与
  `state.lunar_eclipse_events`；不改变页面、盘种、布局、绘制或截图；
  未接入共享目标时刻、日食、接触时刻、可见性或页面。app 测试桩 provider
  增加可选日月距离与月黄纬（默认 1.0 km/0.0° 不影响既有测试），以真实
  距离与月黄纬 0.2° 核对当前状态、7 行、摘要与窗口事件文本；以月黄经差
  180° 桩核对当前月全食与正食分；非有限 TDB 错误。真实 LAP 初始
  `当前 无月食 · 前后 180 天 2 次月食`（列表 `类型 无月食 · 轴距
  170.790° · 本影角半径 0.632° · 半影角半径 1.171° · 月球角半径 0.245° ·
  本影食分 -346.876 · 半影食分 -345.774`；事件 `月全食 2025-09-07
  18:11:49 UT1 · 本影食分 1.344 · 半影食分 2.326 · 月全食 2026-03-03
  11:33:43 UT1 · 本影食分 1.133 · 半影食分 2.166`），时间面板改为
  2025-09-07T18:12:58 后 `当前 月全食 · 前后 180 天 3 次月食`（列表
  `类型 月全食 · 轴距 0.272° · 本影角半径 0.727° · 半影角半径 1.256° ·
  月球角半径 0.269° · 本影食分 1.344 · 半影食分 2.326`；事件首条
  `月全食 2025-03-14 06:58:47 UT1 · 本影食分 1.160 · 半影食分 2.242`）。
  启动到读取约 7.98 秒。决定见
  [ADR-0412](docs/adr/0412-app-lunar-eclipse-view-lap-state.md)。
  三套构建零告警、CTest（19/19、20/20、20/20）、文档链接与 LAP 冒烟通过。
- **西洋月食几何（Lunar Eclipse）（2026-12-28，已实现）**：
  缺口第 22 域把“食相”列为未做；公开资料（NASA Five Millennium Catalog
  of Lunar Eclipses，Espenak & Meeus；IAU 2015 Resolution B3 半径常数）
  把月食分为半影食、月偏食、月全食，食分为月面直径被本影/半影遮挡的比例；
  最大食为月球中心距地影轴最近的时刻；NASA 目录使用 Danjon 本影放大。
  本轮按球体影锥几何自行编码：`r_u = R_e − Δ (R_s − R_e) / D_s`、
  `r_p = R_e + Δ (R_s + R_e) / D_s`（地球赤道半径 6378.137 km、太阳
  半径 695700 km），地心角半径 `asin(r/Δ)`、月球角半径 `asin(R_m/Δ)`
  （月球平均半径 1737.4 km）；月心到地影轴角距
  `d = atan2(sin ψ, −cos ψ)`（ψ 为日月地心角距）；`d ≥ ρ_p + ρ_m` 无
  月食，否则 `d ≥ ρ_u + ρ_m` 半影月食，否则 `d > ρ_u − ρ_m` 月偏食，
  否则月全食；食分 `(ρ + ρ_m − d)/(2ρ_m)` 可为负。新增
  `LunarEclipseKind`、`LunarEclipseState`、`LunarEclipseEvent`、
  `lunar_eclipse_name`、`lunar_eclipse_state(provider, jd_tdb)` 与
  `find_lunar_eclipses(provider, start, end)`；搜索先复用
  `lunar_phase_times` 的窗口内满月，在满月 ±1 天内 0.05 天粗扫 + 60 次
  黄金分割求最小月心-影轴角距（最大食）；窗口须为正且 ≤400 天；位于
  `qizheng_core`，不依赖地点/地球定向/UT1-TT；不含日食、接触时刻、
  可见性、Danjon 大气放大、地球椭率、应用视图或 LAP。桩测试核对全食
  （月黄纬 0.2°）、偏食（0.5°）、半影（1.2°）、无食（1.6°）、轴距 10°、
  名称、错误路径及 1/2 事件搜索；真实 DE440s 2025 年窗口命中两次月全食
  （TDB 2460748.79162、2460926.259004），2026 年窗口为 2026-03-03
  月全食（2461102.982548）与 2026-08-28 月偏食（2461280.676439）；与
  NASA 目录（Danjon 放大）类型与最大食时刻一致，食分约小 0.018（如
  2025-03-14 本实现 um=1.160461 vs NASA 1.1784）。来源：
  [NASA Five Millennium Catalog of Lunar Eclipses](https://eclipse.gsfc.nasa.gov/LEcat5/LE2001-2100.html)、
  [NASA 5MCLE-Text10（食分定义）](https://eclipse.gsfc.nasa.gov/5MCLE/5MCLE-Text10.pdf)
  与 [IAU 2015 Resolution B3](https://ar5iv.labs.arxiv.org/html/1510.07674)；
  决定见 [ADR-0411](docs/adr/0411-western-lunar-eclipse.md) 与
  `docs/WESTERN.md`。三套构建零告警、CTest（19/19、20/20、20/20）、
  文档链接与 LAP 冒烟通过。
- **应用月相照明视图及 LAP 语义状态（2026-12-28，已实现）**：
  缺口第 22 域月相照度在 ADR-0409 已有领域 API，本轮补应用语义视图与
  只读 LAP 状态。公开口径与公式见 ADR-0409，本轮不新增领域算法；应用
  沿用月相时刻语义视图模式（ADR-0337）：新增
  `WesternMoonIlluminationViewModel` 与
  `make_western_moon_illumination_view_model(provider, jd_tdb)`，调用
  `western::moon_illumination`，输出六字段数值 + 摘要（`照亮 0.006 ·
  相位角 170.764° · 盈月`）+ 固定 6 行 `rows`（视黄经差/相位角/照亮
  比例/月地距离/日地距离/盈亏）+ `rows_text`；`WesternViewModel` 追加
  可选 `moon_illumination`，主程序在本命视图初始与每次输入重建后以
  星盘 TDB 填充；LAP 新增只读 `state.moon_illumination` 与
  `state.moon_illumination_list`；不改变页面、盘种、布局、绘制或截图；
  未接入共享目标时刻、食相、月升落或民用历。app 测试桩核对视图字段/
  摘要/行文本与领域一致、非有限 TDB 错误；真实 LAP 初始
  `照亮 0.006 · 相位角 170.764° · 盈月`（列表 `视黄经差 7.779° · 相位角
  170.764° · 照亮比例 0.006 · 月地距离 406444.5 km · 日地距离
  147803536.1 km · 盈亏 盈月`），时间面板改为 2025-11-28T06:58:48 后
  `照亮 0.501 · 相位角 89.851° · 盈月`（视黄经差 90.000°、月地距离
  383053.4 km），以 `--utc 2025-12-04T23:14:05` 启动为 `照亮 0.998 ·
  相位角 4.984° · 亏月或朔望`（视黄经差 180.000°、月地距离 357217.9 km）。
  决定见 [ADR-0410](docs/adr/0410-app-moon-illumination-view-lap-state.md)。
  三套构建零告警、CTest（19/19、20/20、20/20）、文档链接与 LAP 冒烟通过。
- **西洋月相照明（Moon Illumination）（2026-12-28，已实现）**：
  缺口第 22 域“行星时/升落”中的月相时刻（ADR-0173）只按视黄经差求相位
  时刻，不输出月面照亮比例。公开天文定义把照亮比例定义为月面圆盘被
  直接阳光照亮的面积比；USNO 文档说明新月 0%、满月 100%；
  Meeus《Astronomical Algorithms》第 48 章给出
  `i = atan2(R sin ψ, Δ − R cos ψ)` 与 `k = (1 + cos i) / 2`，其中
  `i` 是从月球看太阳与地球的夹角（相位角，0° 满月、180° 新月）、
  `ψ` 是日月地心角距、`R`/`Δ` 是太阳/月球地心距离。另有资料把相位角
  写成地心角距（0° 新月），故本仓库用 `elongation_deg` 表示日月视黄经
  差、`phase_angle_deg` 明确采用月球处相位角并写清 0°/180° 对应，避免
  歧义。本轮新增 `MoonIllumination` 与 `moon_illumination(provider,
  jd_tdb)`：先校验 TDB、位置与距离有限且距离为正，再由
  `cos ψ = cos βs cos βm cos(λm − λs) + sin βs sin βm` 求含黄纬的
  地心角距并求相位角与照亮比例，返回日月地心距离与 `waxing`；位于
  `qizheng_core`，不修改 `Chart`、相位表、盘种、界面或 LAP。桩测试
  核对新月（相位角 180°、照亮 0）、满月（0°、1）、上/下弦（约 89.85°、
  约 0.5）、黄纬与距离比的影响以及非有限输入/provider 失败/零负距离
  错误；真实 DE440s 在 `kJd = 2461000.5` 起 70 天窗口核对：上弦 TDB
  2461007.791633 的相位角 89.8513°、照亮 0.501298，满月 2461014.468908
  为 4.9838°、0.998110，下弦 2461021.370029 为 89.8476°、0.501330，
  新月 2461029.572569 为 175.1881°、0.001762；`kJd` 处
  `elongation=7.778957°`、相位角 170.764364°、照亮 0.006482、月距
  406444.5 km、日距 147803536.1 km、`waxing=true`，新月/满月前后
  1 天盈亏翻转。来源：
  [USNO: Phases of the Moon and Percent of the Moon Illuminated](https://www.svsu.edu/library/archives/public/Follett/documents/136_143/KFP136_01.pdf)、
  [Meeus 第 48 章公开整理](https://celestialprogramming.com/meeus-illuminated_fraction_of_the_moon.html)
  与 [Lunar Calculations Deep Dive](https://github.com/funkite/solunatus/blob/322e945bbe1dfd6e06dfc931d87e64295360ab48/docs/development/lunar-calculations.md)；
  决定见 [ADR-0409](docs/adr/0409-western-moon-illumination.md) 与
  `docs/WESTERN.md`。三套构建零警告、CTest（19/19、20/20、20/20）、
  文档链接与 LAP 冒烟通过。
- **应用独立天象单盘（mundane chart）视图及 LAP 语义状态（2026-12-28，
  已实现）**：缺口第 2 域“天象/当前盘”无独立天象单盘；本轮新增
  `make_western_mundane_chart_view_model(provider, base_request, target)`，
  以目标时刻（为空取星盘时刻）与本命地点/选项调用
  `make_western_view_model` 构建该时刻/地点的独立单盘（无本命内圈、无
  跨盘相位），`title` 为 `天象单盘`、`subtitle` 为 `天象单盘 · <宫制>`；
  新增 `build_mundane_chart_view` lambda 与
  `ShellViews::western_mundane_chart`，主程序在初始与每次输入重建后以
  共享目标时刻填充；LAP 新增只读 `state.mundane_chart`、
  `state.mundane_chart_bodies` 与 `state.mundane_chart_aspects`；不改
  页面、盘种或布局。验证：app 测试核对空目标与本命单盘一致、`kJd + 40`
  显式目标与直接单盘对照、非有限目标错误；真实 LAP 初始 `天象单盘 ·
  Placidus · UT1 2025-11-21 00:00:00 · 北纬 0.0000° · 东经 0.0000°`
  （十曜首条 `太阳 天蝎 28°55′ 3宫`、相位首条 `日月 合相 7.8°/7.8°`），
  目标时刻改为 2027-06-01 12:00:00 后 `UT1 2027-06-01 12:00:00`（十曜
  首条 `太阳 双子 10°47′ 9宫`、相位首条 `日火 刑相 86.6°/3.4°`）；启动
  到读取约 7.91 秒（重跑 8.10 秒）。见
  [ADR-0408](docs/adr/0408-app-mundane-chart-view-lap-state.md)。
- **应用三限 T II/minor 推运视图及 LAP 语义状态（2026-12-28，已实现）**：
  缺口第 5 域“三限”已有 T II/minor 时间键与推运盘领域 API（ADR-0203），
  应用只有 T I 视图（ADR-0311）而未接入 T II/minor。本轮新增
  `make_western_tertiary_ii_progression_view_model(provider, natal_request,
  target, allow_converse = false)`，以 `tertiary_ii_progression_moment`
  求推进 TDB，换算 UT1/TT 后复用推运字段生成“年数”行、内圈本命十曜与
  推运→本命跨盘相位；`ShellViews` 追加 `western_tertiary_ii`，主程序在
  初始与每次输入重建后以共享目标时刻填充；LAP 新增只读
  `state.tertiary_ii_progression` 与 `state.tertiary_ii_progression_aspects`；
  不改页面、盘种或布局。验证：app 测试覆盖空目标（`年数 0.000 年`、
  6 行）、30 年目标（`年数 30.000 年`、推进 TDB、跨盘相位与连线）、
  默认拒绝早于本命目标、`allow_converse=true` 得 `-30.000 年（逆向）`；
  真实 LAP 初始 `本命 UT1 2025-11-21 00:00:00 · 目标 UT1 2025-11-21
  00:00:00 · 推运 UT1 2025-11-21 00:00:00 · 年数 0.000 年 · 本命福点
  狮子 20°18′ · 说明 目标时刻留空，取星盘时刻`，目标时刻改为
  2027-06-01T12:00:00 后 `推运 UT1 2026-01-05 01:46:59 · 年数 1.526 年`，
  首条跨盘相位 `三日→日 合相 0.0°/0.0°`；启动到读取约 7.93 秒。见
  [ADR-0407](docs/adr/0407-app-tertiary-ii-progression-view-lap-state.md)。
- **应用恒星黄道（ayanamsa）视图及 LAP 语义状态（2026-12-28，已实现）**：
  缺口“恒星黄道”段已有 ayanamsa 基础与 `sidereal_chart` 领域 API
  （ADR-0216、ADR-0231、ADR-0232）而未接入应用视图或 LAP。本轮新增
  `WesternSiderealChartViewModel` 与
  `make_western_sidereal_chart_view_model(chart, system = FaganBradley,
  kind = True)`，调用 `western::sidereal_chart(chart, system, kind)`；
  `summary` 为 `恒星黄道 · Fagan/Bradley · 真 · 黄经偏移 25.103° · 12
  锚点`，`entries` 如 `太阳 本命 238.922° 恒星 213.819°`；
  `WesternViewModel` 追加可选 `sidereal_chart`；新增启动参数
  `--ayanamsa-system`/`--ayanamsa-kind`，主程序在本命视图初始与每次
  重建后填充；LAP 新增只读 `state.sidereal_chart` 与
  `state.sidereal_chart_list`；主盘仍为热带盘，不改页面、盘种或布局。
  验证：app 测试以测试本命盘独立调用 `sidereal_chart` 核对字段/摘要/
  12 条文本，另以 `Lahiri` + `Mean` 核对摘要与文本，非法体系枚举与已
  标记恒星盘返回错误；真实 LAP 默认 `恒星黄道 · Fagan/Bradley · 真 ·
  黄经偏移 25.103° · 12 锚点`（首条 `太阳 本命 238.922° 恒星 213.819°`），
  `--ayanamsa-system lahiri --ayanamsa-kind mean` 读到 `恒星黄道 ·
  Lahiri · 平 · 黄经偏移 24.219° · 12 锚点`（首条 `太阳 本命 238.922°
  恒星 214.703°`）；启动到读取约 7.93 秒与 8.14 秒。见
  [ADR-0406](docs/adr/0406-app-sidereal-chart-view-lap-state.md)。
- **应用真太阳时/平太阳时/均时差视图及 LAP 语义状态（2026-12-28，已实现）**：
  缺口“输入与观测”段已有真太阳时（ADR-0273）、平太阳时与均时差
  （ADR-0274）领域 API 而未接入应用视图或 LAP。本轮新增
  `WesternSolarTimeViewModel` 与 `make_western_solar_time_view_model(chart)`，
  依次调用 `apparent_solar_time(chart)`、`mean_solar_time(chart)` 与
  `equation_of_time(chart)`（真 − 平，(−12,12]）；`summary` 如 `真太阳时
  0.237 时 · 平太阳时 0.000 时 · 均时差 0.237 时`，三行 `rows` 为
  `真太阳时`（`时角 183.552° · 0.237 时`）、`平太阳时`（`0.000 时`）、
  `均时差`（`0.237 时 · 3.552° · 14.207 分`）；`WesternViewModel` 追加
  可选 `solar_time`，主程序在本命视图初始与每次重建后填充；LAP 新增
  只读 `state.solar_time` 与 `state.solar_time_list`；不改页面、盘种或
  布局。验证：app 测试以测试本命盘独立调用三个领域函数，核对六个数值
  字段、`summary`、三行 `rows` 与 `rows_text`，非有限 GAST 返回错误；
  真实 LAP 初始为 `真太阳时 0.237 时 · 平太阳时 0.000 时 · 均时差 0.237
  时`，通过时间面板把星盘时刻改为 2025-12-01 12:00:00 后更新为 `真太阳时
  12.181 时 · 平太阳时 12.000 时 · 均时差 0.181 时`；启动到读取约
  8.12 秒。见
  [ADR-0405](docs/adr/0405-app-solar-time-view-lap-state.md)。
- **应用固定恒星赤纬/黄纬平行反平行视图及 LAP 语义状态（2026-12-28，
  已实现）**：缺口第 20 域“恒星”已有固定恒星赤纬/黄纬平行反平行领域
  API（ADR-0269、ADR-0270、ADR-0279）而未接入应用视图或 LAP。本轮新增
  `WesternFixedStarDeclinationAspectViewModel`、
  `WesternFixedStarLatitudeAspectViewModel`、
  `WesternFixedStarPairDeclinationAspectViewModel`、
  `WesternFixedStarPairLatitudeAspectViewModel` 与四个视图函数（默认
  `orb_deg=1.2°`），分别调用 `fixed_star_declination_aspects`、
  `fixed_star_latitude_aspects`、`fixed_star_pair_declination_aspects`、
  `fixed_star_pair_latitude_aspects`；`summary` 如 `60 颗固定恒星 · 12
  锚点 · 容许 1.200° · 30 条赤纬平行反平行`、`60 颗固定恒星 · 容许
  1.200° · 74 对赤纬平行反平行`；`aspects` 如 `Acubens 平行 上升 恒星
  赤纬 11.757° 锚点赤纬 12.141° 偏差 0.383°`、`Achernar 反平行 Megrez
  赤纬 -57.107°/56.885° 偏差 0.222°`；`WesternViewModel` 追加四个可选
  字段，主程序在本命视图初始与每次重建后填充；LAP 新增 8 个只读状态
  （四组摘要与列表）；不改页面、盘种或布局。验证：app 测试以
  `orb_deg=30.0` 独立调用四个领域函数拼装逐条文本，核对四个视图的
  `aspects`/`aspects_text`/`summary`，pair 黄纬与恒星赤纬视图对
  `orb_deg=-1.0` 返回错误；真实 LAP 初始赤纬 30 条（首条 `Acubens 平行
  上升 恒星赤纬 11.757° 锚点赤纬 12.141° 偏差 0.383°`）、黄纬 24 条
  （首条 `Acubens 平行 月亮 恒星黄纬 -5.078° 锚点黄纬 -4.947° 偏差
  0.131°`）、恒星之间赤纬 74 对（首条 `Achernar 反平行 Megrez 赤纬
  -57.107°/56.885° 偏差 0.222°`）、恒星之间黄纬 59 对（首条 `Achernar
  反平行 Deneb 黄纬 -59.384°/59.910° 偏差 0.526°`）；通过时间面板把
  星盘时刻改为 2025-12-01 12:00:00 后各列表更新且黄纬变 26 条；启动到
  读取约 7.85 秒。见
  [ADR-0404](docs/adr/0404-app-fixed-star-declination-latitude-views-lap-state.md)。
- **应用星体容许度与入相/出相视图及 LAP 语义状态（2026-12-28，已实现）**：
  缺口第 2.1 节“相位”已有 `phased_aspects` 领域 API（ADR-0200）而未接入
  应用视图或 LAP。本轮新增 `WesternPhasedAspectViewModel` 与
  `make_western_phased_aspect_view_model(chart, options = {})`，以默认
  `PhasedAspectOptions`（Lilly 七政容许度、`Moiety`；三王默认 0 不参与）
  调用 `phased_aspects(chart, options)`，逐条生成 `第一星体中文名 相位
  中文名 第二星体中文名 入相/出相/无 分离 …° 偏差 …° 容许 …°`，`summary`
  为 `十曜 · 星体容许度 · N 条入相出相相位`；`WesternViewModel` 追加可选
  `phased_aspects`，主程序在本命视图初始与每次重建后填充；LAP 新增只读
  `state.phased_aspects` 与 `state.phased_aspects_list`；不改页面、盘种或
  布局。验证：app 测试以测试本命盘独立调用 `phased_aspects(chart)`，按
  星体中文名、相位中文名与三位小数拼装逐条文本，核对 `aspects`、
  `aspects_text` 与 `summary`，默认文本不含三王；`Sum` 组合选项下条数与
  摘要同领域；非有限黄经返回错误；真实 LAP 初始
  `state.phased_aspects` 为 `十曜 · 星体容许度 · 11 条入相出相相位`、首条
  `太阳 合相 月亮 出相 分离 7.779° 偏差 7.779° 容许 13.500°`，通过
  时间面板把星盘时刻改为 2025-12-01 12:00:00 后列表更新（首条 `太阳
  拱相 月亮 出相 分离 131.137° 偏差 11.137° 容许 13.500°`）；启动到
  读取约 8.16 秒。见
  [ADR-0403](docs/adr/0403-app-phased-aspects-view-lap-state.md)。
- **应用重置盘视图及 LAP 语义状态（2026-12-28，已实现）**：缺口第 13 域
  “重置盘”已有重置盘领域 API（ADR-0176）而未接入应用视图或 LAP。本轮新增
  `WesternViewModel::relocation_rows` 与
  `make_western_relocation_view_model(provider, natal, new_location)`，以
  已建本命盘与迁移地点调用 `build_relocation_chart`（保持本命请求的
  TDB/UT1/TT 与 `ChartOptions`，仅换地点重算上升/中天、宫头与落宫），再
  以重置盘自身请求复用 `make_western_view_model`；`title` 为 `重置盘`、
  `subtitle` 为 `重置盘 · <宫制>`，五行信息为本命地点、重置地点、上升与
  中天的本命/重置对照与说明；`ShellViews` 追加 `western_relocation`；
  新增启动参数 `--relocation-latitude`/`--relocation-longitude`（未给出
  时沿用第一盘地点），主程序在初始与输入重建路径重建；LAP 新增只读
  `state.relocation`；不改页面、盘种或布局。验证：app 测试以北京本命盘
  与新地点 10°/20° 独立调用 `build_relocation_chart`，核对标题/副标题、
  五行信息、请求 TDB/UT1 与重置地点、上升/中天与重置盘一致、太阳黄经与
  本命一致、本命地点未被改写，同地点调用与本命上升/中天相同，非法纬度
  95° 返回错误；真实 LAP 带 `--relocation-latitude 10 --relocation-longitude
  20` 启动读到 `本命地点 北纬 0.0000° · 东经 0.0000° · 重置地点 北纬
  10.0000° · 东经 20.0000° · 上升 本命 狮子 28°04′ · 重置 处女 20°08′ ·
  中天 本命 双子 2°19′ · 重置 双子 21°02′ · 说明 同出生时刻与宫制 · 仅换
  地点`，默认启动重置地点 0°/0° 且上升/中天与本命相同；启动到读取约
  7.95 秒与 7.91 秒。见
  [ADR-0402](docs/adr/0402-app-relocation-chart-view-lap-state.md)。
- **应用马盘视图及 LAP 语义状态（2026-12-28，已实现）**：缺口第 10 域
  “组合盘/时空盘/马盘”已有马盘领域 API（ADR-0181）而未接入应用视图或
  LAP。本轮新增 `WesternMarksViewModel`（`first`/`second`/`rows`/`footer`）
  与 `make_western_marks_view_model(provider, base_request, partner_request,
  options = {})`，分别建两张本命盘，以双方显式 UT1 与地点调用
  `build_davison_chart` 得戴维森关系盘，再对两方各调用
  `build_marks_chart(provider, 本命盘, 关系盘, options)`，以马盘自身请求
  复用 `make_western_view_model`；`first`/`second` 标题为 `第一方马盘`/
  `第二方马盘`、副标题为 `马盘 · <宫制>`；`rows` 六行（两方马盘 UT1 与
  马盘地点、关系盘 UT1、地点一/地点二、说明）；主程序在初始、输入重建、
  第二盘面板提交与清除 JD 覆盖等路径重建并登记
  `ShellViews::western_marks`；LAP 新增只读 `state.marks`；不改页面、
  盘种或布局。验证：app 测试以带 10 天与 10°/20° 差异的第二盘请求独立
  调用 `build_chart`、`build_davison_chart` 与 `build_marks_chart`，核对
  标题/副标题、六行信息、两方 `chart.request` 与太阳黄经、两方 UT1 等于
  `0.5 × 本命 + 0.5 × 关系盘`（误差 <1e-9），第二盘 UT1 NaN 返回错误；
  真实 LAP 初始两张马盘 UT1 2025-11-21 00:00:00、地点 0°/0°；通过第二盘
  面板改为第二盘 UT1 2025-12-01 12:00:00、北纬 10.0000°、东经
  20.0000° 后，第一方马盘 UT1 2025-11-23 15:00:00、北纬 2.5000° · 东经
  5.0000°，第二方马盘 UT1 2025-11-28 21:00:00、北纬 7.5000° · 东经
  15.0000°，关系盘 UT1 2025-11-26 06:00:00；启动到读取约 8.02 秒。见
  [ADR-0401](docs/adr/0401-app-marks-chart-view-lap-state.md)。
- **应用戴维森时空盘视图及 LAP 语义状态（2026-12-28，已实现）**：缺口
  第 10 域“组合盘/时空盘/马盘”已有戴维森时空盘领域 API（ADR-0177）而
  未接入应用视图或 LAP。本轮沿用组合盘视图做法：`WesternViewModel` 新增
  `davison_rows`，新增
  `make_western_davison_view_model(provider, base_request,
  partner_request, options = {})`，取双方请求显式 UT1 与地点构造
  `DavisonBirth` 调用 `build_davison_chart`，再以戴维森盘自身请求复用
  `make_western_view_model` 的盘面字段；`title` 为 `戴维森盘`、`subtitle`
  为 `戴维森时空盘 · <宫制>`，五行信息为两盘 UT1、地点一/地点二与
  `说明 UT1 时间中点 · 经纬度中点`；`ShellViews` 追加 `western_davison`，
  `main.cpp` 在初始、输入重建、第二盘面板提交与清除 JD 覆盖等路径重建；
  LAP 新增只读 `state.davison`；不改页面、盘种或布局。验证：app 测试以
  带 10 天与 10°/20° 差异的第二盘请求独立调用 `build_davison_chart`，
  核对标题/副标题、五行信息、`chart.request` 的 TDB/UT1/地点与太阳黄经，
  第二盘 UT1 NaN 返回错误；真实 LAP 初始 `state.davison` 两盘 UT1
  2025-11-21 00:00:00、地点 0°/0°；通过第二盘面板改为第二盘 UT1
  2025-12-01 12:00:00、北纬 10.0000°、东经 20.0000° 后更新；启动到读取
  约 7.92 秒。见
  [ADR-0400](docs/adr/0400-app-davison-chart-view-lap-state.md)。
- **应用扩展 45°/22.5°折叠盘视图及 LAP 语义状态（2026-12-28，已实现）**：
  缺口第 21 域“中点”已有扩展 45°/22.5°折叠盘领域 API（ADR-0248）而未接入
  应用视图或 LAP。本轮沿用只读语义接入做法：新增
  `WesternExtendedFoldedDialViewModel` 与
  `make_western_extended_folded_dial_view_model(chart, dial =
  MidpointDialKind::FortyFive, options = {})`，以默认
  `MidpointDialOptions`（`orb_deg=1.0`）调用
  `midpoint_dial_extended(chart, dial, options)`，经
  `extended_midpoint_anchor_name` 生成 19 锚点盘位、数值精确角接触与
  中点树图像文本；`summary` 如 `扩展 45°折叠盘 19 锚点 · 7 接触 · 135
  图像 · 容许 1.000°`（22.5°盘为 `扩展 22.5°折叠盘`）；`WesternViewModel`
  追加可选 `extended_folded_dial`，`main.cpp` 在本命视图初始与每次重建后
  以 45°盘填充；LAP 新增只读 `state.extended_folded_dial`、
  `state.extended_folded_dial_list`、`state.extended_folded_dial_contacts`
  与 `state.extended_folded_dial_midpoint_tree`；不改页面、盘种或布局。
  验证：app 测试独立调用 `midpoint_dial_extended(chart, FortyFive)`，按
  `extended_midpoint_anchor_name` 与三位小数逐条拼期望，核对 `entries`、
  `entries_text`、`contacts`、`contacts_text`、`midpoint_tree`、
  `midpoint_tree_text` 与 `summary`；另以 `TwentyTwoPointFive` 核对
  `扩展 22.5°折叠盘` 摘要与 19 条锚点，并核对非法盘种、负容许度与上升
  黄经 NaN 错误；真实 LAP 读取 `state.extended_folded_dial`（`扩展
  45°折叠盘 19 锚点 · 7 接触 · 135 图像 · 容许 1.000°`）、19 条锚点、
  7 条接触与 135 条中点树（首条 `太阳 月亮/福点 精确 45.000° 中点
  193.501° 盘位 13.501° 分离 45.421° 容许 0.421°`），启动到读取约
  8.19 秒。见
  [ADR-0399](docs/adr/0399-app-extended-folded-dial-view-lap-state.md)。
- **应用扩展 90°盘与中点树视图及 LAP 语义状态（2026-12-28，已实现）**：
  缺口第 21 域“中点”已有扩展 90°盘与中点树领域 API（ADR-0247）而未接入
  应用视图或 LAP。本轮沿用只读语义接入做法：新增
  `WesternExtendedDial90ViewModel` 与
  `make_western_extended_dial90_view_model(chart, options = {})`，以默认
  `Dial90Options`（`orb_deg=1.0`）调用
  `dial90_extended(chart, options)`，经 `extended_midpoint_anchor_name`、
  `aspect_name` 生成 19 锚点盘位、硬相位接触与中点树图像文本；`summary`
  如 `扩展 90°盘 19 锚点 · 5 接触 · 73 图像 · 容许 1.000°`；
  `WesternViewModel` 追加可选 `extended_dial90`，`main.cpp` 在本命视图
  初始与每次重建后填充；LAP 新增只读 `state.extended_dial90`、
  `state.extended_dial90_list`、`state.extended_dial90_contacts` 与
  `state.extended_dial90_midpoint_tree`；不改页面、盘种或布局。验证：app
  测试独立调用 `dial90_extended(chart)`，按
  `extended_midpoint_anchor_name`、`aspect_name` 与三位小数逐条拼期望，
  核对 `entries`、`entries_text`、`contacts`、`contacts_text`、
  `midpoint_tree`、`midpoint_tree_text` 与 `summary`；以 `orb_deg=2.0`
  核对摘要的容许度与条数，并核对负容许度与上升黄经 NaN 错误；真实 LAP
  读取 `state.extended_dial90`（`扩展 90°盘 19 锚点 · 5 接触 · 73 图像
  · 容许 1.000°`）、19 条锚点、5 条接触与 73 条中点树（首条 `太阳
  水星/天王星 刑相 中点 148.476° 盘位 58.476° 分离 90.446° 容许
  0.446°`），启动到读取约 8.13 秒。见
  [ADR-0398](docs/adr/0398-app-extended-dial90-midpoint-tree-view-lap-state.md)。
- **应用 45°/22.5°折叠盘视图及 LAP 语义状态（2026-12-28，已实现）**：缺口
  第 21 域“中点”已有 45°/22.5°折叠盘领域 API（ADR-0210）而未接入应用
  视图或 LAP。本轮沿用只读语义接入做法：新增 `WesternFoldedDialViewModel`
  与 `make_western_folded_dial_view_model(chart, dial =
  MidpointDialKind::FortyFive, options = {})`，以默认
  `MidpointDialOptions`（`orb_deg=1.0`）调用
  `midpoint_dial(chart, dial, options)`，经 `chart_point_name` 生成 12
  锚点盘位、数值精确角接触与中点树图像文本；`summary` 如 `45°折叠盘 12
  锚点 · 3 接触 · 37 图像 · 容许 1.000°`（22.5°盘为 `22.5°折叠盘`）；
  `WesternViewModel` 追加可选 `folded_dial`，`main.cpp` 在本命视图初始与
  每次重建后以 45°盘填充；LAP 新增只读 `state.folded_dial`、
  `state.folded_dial_list`、`state.folded_dial_contacts` 与
  `state.folded_dial_midpoint_tree`；不改页面、盘种或布局。验证：app 测试
  独立调用 `midpoint_dial(chart, FortyFive)`，按 `chart_point_name` 与
  三位小数逐条拼期望，核对 `entries`、`entries_text`、`contacts`、
  `contacts_text`、`midpoint_tree`、`midpoint_tree_text` 与 `summary`；
  另以 `TwentyTwoPointFive` 核对 `22.5°折叠盘` 摘要与 12 条锚点，并核对
  非法盘种、负容许度与上升黄经 NaN 错误；真实 LAP 读取 `state.folded_dial`
  （`45°折叠盘 12 锚点 · 3 接触 · 37 图像 · 容许 1.000°`）、12 条锚点、
  3 条接触与 37 条中点树（首条 `太阳 水星/天王星 精确 90.000° 中点
  148.476° 盘位 13.476° 分离 90.446° 容许 0.446°`），启动到读取约
  7.93 秒。见
  [ADR-0397](docs/adr/0397-app-folded-dial-view-lap-state.md)。
- **应用 90°盘与中点树视图及 LAP 语义状态（2026-12-28，已实现）**：缺口
  第 21 域“中点”已有 90°盘与中点树领域 API（ADR-0199）而未接入应用视图
  或 LAP。本轮沿用只读语义接入做法：新增 `WesternDial90ViewModel` 与
  `make_western_dial90_view_model(chart, options = {})`，以默认
  `Dial90Options`（`orb_deg=1.0`）调用 `dial90(chart, options)`，经
  `chart_point_name`、`aspect_name` 生成 12 锚点盘位、硬相位接触与中点树
  图像文本；`summary` 如 `90°盘 12 锚点 · 3 接触 · 25 图像 · 容许
  1.000°`；`WesternViewModel` 追加可选 `dial90`，`main.cpp` 在本命视图
  初始与每次重建后填充；LAP 新增只读 `state.dial90`、`state.dial90_list`、
  `state.dial90_contacts` 与 `state.dial90_midpoint_tree`；不改页面、盘种
  或布局。验证：app 测试独立调用 `dial90(chart)`，按 `chart_point_name`、
  `aspect_name` 与三位小数逐条拼期望，核对 `entries`、`entries_text`、
  `contacts`、`contacts_text`、`midpoint_tree`、`midpoint_tree_text` 与
  `summary`；以 `orb_deg=2.0` 核对摘要的容许度与条数，并核对负容许度与
  上升黄经 NaN 错误；真实 LAP 读取 `state.dial90`（`90°盘 12 锚点 · 3
  接触 · 25 图像 · 容许 1.000°`）、12 条锚点、3 条接触与 25 条中点树
  （首条 `太阳 水星/天王星 刑相 中点 148.476° 盘位 58.476° 分离
  90.446° 容许 0.446°`），启动到读取约 7.92 秒。见
  [ADR-0396](docs/adr/0396-app-dial90-midpoint-tree-view-lap-state.md)。
- **应用扩展中点与中点相位视图及 LAP 语义状态（2026-12-28，已实现）**：
  缺口第 21 域“中点”已有扩展中点与中点相位领域 API（ADR-0252、
  ADR-0254）而未接入应用视图或 LAP。本轮沿用只读语义接入做法：新增
  `WesternExtendedMidpointToMidpointAspectViewModel` 与
  `make_western_extended_midpoint_to_midpoint_aspect_view_model(chart,
  options = {})`，以默认 `MidpointToMidpointAspectOptions`
  （`orb_deg=1.5`、`exclude_shared_anchors=false`、
  `include_opposite=false`）调用
  `midpoint_to_midpoint_aspects_extended(chart, options)`，经
  `extended_midpoint_anchor_name`、`aspect_name` 生成两个扩展中点组成
  锚点、相位名、极点、两中点黄经、间隔角与容许度文本；`summary` 如
  `扩展中点间相位 1053 条 · 容许 1.500°`；`WesternViewModel` 追加可选
  `extended_midpoint_to_midpoint_aspects`，`main.cpp` 在本命视图初始与
  每次重建后填充；LAP 新增只读
  `state.extended_midpoint_to_midpoint_aspects` 与
  `state.extended_midpoint_to_midpoint_aspects_list`；不改页面、盘种或
  布局。验证：app 测试独立调用
  `midpoint_to_midpoint_aspects_extended(chart)`，按
  `extended_midpoint_anchor_name`、`aspect_name`、极点标记与三位小数
  逐条拼期望，核对 `entries`、`entries_text` 与 `summary`；另以
  `exclude_shared_anchors=true` 与 `include_opposite=true` 分别核对条目
  与 ` · 排除共锚` / ` · 含对点` 摘要，并核对负容许度与上升黄经 NaN
  错误；真实 LAP 读取 `state.extended_midpoint_to_midpoint_aspects`
  （`扩展中点间相位 1053 条 · 容许 1.500°`）与 1053 条列表（首条
  `太阳/月亮 合相 太阳/必然点 直接 中点 242.811°/242.093° 分离
  0.719° 容许 0.719°`），启动到读取约 7.92 秒。见
  [ADR-0395](docs/adr/0395-app-extended-midpoint-to-midpoint-aspect-view-lap-state.md)。
- **应用中点与中点相位视图及 LAP 语义状态（2026-12-28，已实现）**：缺口第 21
  域“中点”已有点中点相位领域 API（ADR-0250、ADR-0254）而未接入应用视图或
  LAP。本轮沿用只读语义接入做法：新增
  `WesternMidpointToMidpointAspectViewModel` 与
  `make_western_midpoint_to_midpoint_aspect_view_model(chart, options =
  {})`，以默认 `MidpointToMidpointAspectOptions`（`orb_deg=1.5`、
  `exclude_shared_anchors=false`、`include_opposite=false`）调用
  `midpoint_to_midpoint_aspects(chart, options)`，经
  `midpoint_anchor_name`、`aspect_name` 生成两个中点组成锚点、相位名、
  极点、两中点黄经、间隔角与容许度文本；`summary` 如 `中点间相位 219
  条 · 容许 1.500°`；`WesternViewModel` 追加可选
  `midpoint_to_midpoint_aspects`，`main.cpp` 在本命视图初始与每次重建后
  填充；LAP 新增只读 `state.midpoint_to_midpoint_aspects` 与
  `state.midpoint_to_midpoint_aspects_list`；不改页面、盘种或布局。验证：
  app 测试独立调用 `midpoint_to_midpoint_aspects(chart)`，按
  `midpoint_anchor_name`、`aspect_name`、极点标记与三位小数逐条拼期望，
  核对 `entries`、`entries_text` 与 `summary`；另以
  `exclude_shared_anchors=true` 与 `include_opposite=true` 分别核对条目与
  ` · 排除共锚` / ` · 含对点` 摘要，并核对负容许度与上升黄经 NaN 错误；
  真实 LAP 读取 `state.midpoint_to_midpoint_aspects`（`中点间相位 219
  条 · 容许 1.500°`）与 219 条列表（首条 `太阳/月亮 合相 月亮/水星 直接
  中点 242.811°/242.093° 分离 0.719° 容许 0.719°`），启动到读取约
  7.89 秒。见
  [ADR-0394](docs/adr/0394-app-midpoint-to-midpoint-aspect-view-lap-state.md)。
- **应用扩展中点相位视图及 LAP 语义状态（2026-12-28，已实现）**：缺口第 21
  域“中点”已有扩展中点相位领域 API（ADR-0246）而未接入应用视图或 LAP。
  本轮沿用只读语义接入做法：新增 `WesternExtendedMidpointAspectViewModel`
  与 `make_western_extended_midpoint_aspect_view_model(chart, options =
  {})`，以默认 `MidpointAspectOptions`（`orb_deg=1.5`、
  `include_opposite=false`）调用
  `midpoint_aspects_extended(chart, options)`，经
  `extended_midpoint_anchor_name`、`aspect_name` 生成组成锚点、相位名、
  触发锚点、极点、中点黄经、分离角与容许度文本；`summary` 如 `扩展中点
  相位 222 条 · 容许 1.500°`；`WesternViewModel` 追加可选
  `extended_midpoint_aspects`，`main.cpp` 在本命视图初始与每次重建后
  填充；LAP 新增只读 `state.extended_midpoint_aspects` 与
  `state.extended_midpoint_aspects_list`；不改页面、盘种或布局。验证：
  app 测试独立调用 `midpoint_aspects_extended(chart)`，按
  `extended_midpoint_anchor_name`、`aspect_name`、极点标记与三位小数逐条
  拼期望，核对 `entries`、`entries_text` 与 `summary`；另以
  `include_opposite=true` 核对对点条目与 ` · 含对点` 摘要，并核对负
  容许度与上升黄经 NaN 错误；真实 LAP 读取
  `state.extended_midpoint_aspects`（`扩展中点相位 222 条 · 容许
  1.500°`）与 222 条列表（首条 `太阳/月亮 六合 冥王星 直接 中点
  242.811° 分离 58.895° 容许 1.105°`），启动到读取约 7.82 秒。见
  [ADR-0393](docs/adr/0393-app-extended-midpoint-aspect-view-lap-state.md)。
- **应用扩展中点表视图及 LAP 语义状态（2026-12-28，已实现）**：缺口第 21 域
  “中点”已有扩展中点表领域 API（ADR-0245）而未接入应用视图或 LAP。本轮
  沿用只读语义接入做法：新增 `WesternExtendedMidpointViewModel` 与
  `make_western_extended_midpoint_view_model(chart)`，调用
  `chart_midpoints_extended(chart)`，按 `extended_midpoint_anchor_name`、
  `sign_degree_text` 生成十曜、上升、中天与七赫尔墨斯点两两组合的 171 对
  中点轴文本；`summary` 如 `扩展中点表 171 对 · 19 锚点`；
  `WesternViewModel` 追加可选 `extended_midpoints`，`main.cpp` 在本命
  视图初始与每次重建后填充；LAP 新增只读 `state.extended_midpoints` 与
  `state.extended_midpoints_list`；不改页面、盘种或布局。验证：app 测试
  独立调用 `chart_midpoints_extended(chart)`，按
  `extended_midpoint_anchor_name`、`zodiac_position`/`zodiac_sign_name`
  独立复算星座度分与三位小数逐条拼期望，核对 `entries`、`entries_text`、
  171 条计数、摘要与宫头 NaN 错误；真实 LAP 读取 `state.extended_midpoints`
  （`扩展中点表 171 对 · 19 锚点`）与 171 条列表（首条 `太阳/月亮 直接
  242.811° 射手 2°48′ 4宫 对点 62.811° 双子 2°48′ 10宫`），启动到读取
  约 7.90 秒。见
  [ADR-0392](docs/adr/0392-app-extended-midpoint-table-view-lap-state.md)。
- **应用中点相位视图及 LAP 语义状态（2026-12-28，已实现）**：缺口第 21 域
  “中点”已有中点相位领域 API（ADR-0165、ADR-0211）而未接入应用视图或
  LAP。本轮沿用只读语义接入做法：新增 `WesternMidpointAspectViewModel`
  与 `make_western_midpoint_aspect_view_model(chart, options = {})`，以
  默认 `MidpointAspectOptions`（`orb_deg=1.5`、`include_opposite=false`）
  调用 `midpoint_aspects(chart, options)`，经 `midpoint_anchor_name`、
  `aspect_name` 生成组成锚点、相位名、触发锚点、极点、中点黄经、分离角
  与容许度文本；`summary` 如 `中点相位 69 条 · 容许 1.500°`；
  `WesternViewModel` 追加可选 `midpoint_aspects`，`main.cpp` 在本命视图
  初始与每次重建后填充；LAP 新增只读 `state.midpoint_aspects` 与
  `state.midpoint_aspects_list`；不改页面、盘种或布局。验证：app 测试
  独立调用 `midpoint_aspects(chart)`，逐条核对 `entries`、`entries_text`
  与 `summary`，另以 `include_opposite=true` 核对对点标记与 ` · 含对点`
  摘要，并核对负容许度与上升黄经 NaN 错误；真实 LAP 读取
  `state.midpoint_aspects`（`中点相位 69 条 · 容许 1.500°`）与 69 条列表
  （首条 `太阳/月亮 六合 冥王星 直接 中点 242.811° 分离 58.895° 容许
  1.105°`），启动到读取约 7.91 秒。见
  [ADR-0391](docs/adr/0391-app-midpoint-aspect-view-lap-state.md)。
- **应用中点表视图及 LAP 语义状态（2026-12-28，已实现）**：缺口第 21 域
  “中点”已有独立中点表领域 API（ADR-0160）等实现而未接入应用视图或
  LAP。本轮沿用龙首盘/泛音盘做法只做语义接入：新增
  `WesternMidpointViewModel` 与
  `make_western_midpoint_view_model(chart)`，调用
  `chart_midpoints(chart)`，按 `midpoint_anchor_name`、
  `sign_degree_text` 生成 66 对中点轴文本（直接短弧中点与 180° 对点的
  黄经、星座度分与落宫）；`summary` 如 `中点表 66 对 · 12 锚点`；
  `WesternViewModel` 追加可选 `midpoints`，`main.cpp` 在本命视图初始与
  每次重建后填充；LAP 新增只读 `state.midpoints` 与
  `state.midpoints_list`；不改页面、盘种或布局。验证：app 测试独立调用
  `chart_midpoints(chart)`，按 `midpoint_anchor_name`、`zodiac_position`/
  `zodiac_sign_name` 独立复算星座度分与三位小数逐条拼期望，核对
  `entries`、`entries_text`、66 条计数、摘要与宫头 NaN 错误；真实 LAP
  读取 `state.midpoints`（`中点表 66 对 · 12 锚点`）与 66 条列表（首条
  `太阳/月亮 直接 242.811° 射手 2°48′ 4宫 对点 62.811° 双子 2°48′
  10宫`），启动到读取约 7.91 秒。见
  [ADR-0390](docs/adr/0390-app-midpoint-table-view-lap-state.md)。
- **应用泛音盘视图及 LAP 语义状态（2026-12-28，已实现）**：缺口记特殊
  盘型中泛音盘（领域 API ADR-0194）已实现而未接入应用视图或 LAP。本轮
  沿用既有做法只做语义接入：新增 `WesternHarmonicChartViewModel` 与
  `make_western_harmonic_chart_view_model(chart, harmonic = 5, options =
  {})`，以默认 `HarmonicChartOptions` 调用 `build_harmonic_chart`，经
  `chart_point_name`、`aspect_name` 生成 12 条锚点与相位文本；
  `summary` 如 `泛音盘 H5 · 12 锚点 · 22 相位`；`WesternViewModel` 追加
  可选 `harmonic_chart`，`main.cpp` 在本命视图初始与每次重建后以谐波数
  5 填充；LAP 新增只读 `state.harmonic_chart`、
  `state.harmonic_chart_list` 与 `state.harmonic_chart_aspects`；不改
  页面、盘种或布局。验证：app 测试独立调用 `build_harmonic_chart(chart,
  5)`，核对 12 条锚点、`aspects`、`entries_text`、`aspects_text`、摘要
  与谐波数 0/上升黄经 NaN 错误；真实 LAP 读取 `state.harmonic_chart`
  （`泛音盘 H5 · 12 锚点 · 22 相位`）、12 条锚点与 22 条相位，启动到读取
  约 7.90 秒。见
  [ADR-0389](docs/adr/0389-app-harmonic-chart-view-lap-state.md)。
- **应用龙首盘视图及 LAP 语义状态（2026-12-28，已实现）**：缺口记特殊
  盘型中龙首盘（领域 API ADR-0194）已实现而未接入应用视图或 LAP。本轮
  沿用既有做法只做语义接入：新增 `WesternDraconicChartViewModel` 与
  `make_western_draconic_chart_view_model(provider, chart)`，以显式
  `NodeModel::TrueNode` 调用 `build_draconic_chart`，读取节点黄经与平移
  后的十曜、上升/中天黄经，经 `chart_point_name` 生成本命/龙首黄经
  文本；`WesternViewModel` 追加可选 `draconic_chart`，`main.cpp` 在本命
  视图初始与每次重建后填充；LAP 新增只读 `state.draconic_chart` 与
  `state.draconic_chart_list`；不改页面、盘种或布局。验证：app 测试以
  桩 provider 独立调用 `build_draconic_chart(provider, chart,
  NodeModel::TrueNode)`，核对 12 条条目、`entries_text`、摘要与上升黄经
  NaN 错误；真实 LAP 读取 `state.draconic_chart`（`龙首盘 · 真交点 ·
  北交点 345.270° · 12 锚点`）与 12 条列表，启动到读取约 7.87 秒。见
  [ADR-0388](docs/adr/0388-app-draconic-chart-view-lap-state.md)。
- **应用中世纪小限七赫尔墨斯点精确相位搜索视图及 LAP 语义状态
  （2026-12-28，已实现）**：缺口记七赫尔墨斯点精确相位搜索（ADR-0244）
  已有独立领域 API 而未接入应用。本轮沿用既有做法只做语义接入：新增
  `WesternMedievalProfectionHermeticLotAspectViewModel` 与
  `make_western_medieval_profection_hermetic_lot_aspect_view_model(chart,
  options)`（默认 `MedievalProfectionAspectOptions{}`），调用
  `medieval_profection_hermetic_lot_aspects(chart, options)`，经
  `lot_name`、`aspect_name` 生成年龄、目标点、相位名与推进黄经文本；
  `WesternViewModel` 追加可选
  `medieval_profection_hermetic_lot_aspects`，`main.cpp` 在本命视图初始
  与每次重建后填充；LAP 新增只读
  `state.medieval_profection_hermetic_lot_aspects` 与
  `state.medieval_profection_hermetic_lot_aspects_list`；不改页面、盘种
  或布局。验证：app 测试以本命盘独立调用
  `medieval_profection_hermetic_lot_aspects(chart)`，核对 467 条条目、
  `entries_text`、条数/年龄范围摘要与 `max_age_years=0` 错误；真实 LAP
  读取 `state.medieval_profection_hermetic_lot_aspects`（`小限赫尔墨斯点
  相位 467 条 · 年龄 0.239–99.741 岁`）与 467 条列表，启动到读取约
  7.86 秒。见
  [ADR-0387](docs/adr/0387-app-medieval-profection-hermetic-lot-aspect-view-lap-state.md)。
- **应用中世纪小限福点/精神点精确相位搜索视图及 LAP 语义状态
  （2026-12-28，已实现）**：缺口记福点/精神点精确相位搜索（ADR-0243）
  已有独立领域 API 而未接入应用。本轮沿用既有做法只做语义接入：新增
  `WesternMedievalProfectionLotAspectViewModel` 与
  `make_western_medieval_profection_lot_aspect_view_model(chart,
  options)`（默认 `MedievalProfectionAspectOptions{}`），调用
  `medieval_profection_lot_aspects(chart, options)`，经 `lot_name`、
  `aspect_name` 生成年龄、目标点、相位名与推进黄经文本；
  `WesternViewModel` 追加可选 `medieval_profection_lot_aspects`，
  `main.cpp` 在本命视图初始与每次重建后填充；LAP 新增只读
  `state.medieval_profection_lot_aspects` 与
  `state.medieval_profection_lot_aspects_list`；不改页面、盘种或布局。
  验证：app 测试以本命盘独立调用
  `medieval_profection_lot_aspects(chart)`，核对 134 条条目、
  `entries_text`、条数/年龄范围摘要与 `max_age_years=0` 错误；真实 LAP
  读取 `state.medieval_profection_lot_aspects`（`小限福点相位 134 条 ·
  年龄 0.259–99.741 岁`）与 134 条列表，启动到读取约 8.03 秒。见
  [ADR-0386](docs/adr/0386-app-medieval-profection-lot-aspect-view-lap-state.md)。
- **应用中世纪小限行星目标精确相位搜索视图及 LAP 语义状态
  （2026-12-28，已实现）**：缺口记行星星体目标精确相位搜索（ADR-0238）
  已有独立领域 API 而未接入应用。本轮沿用既有做法只做语义接入：新增
  `WesternMedievalProfectionAspectViewModel` 与
  `make_western_medieval_profection_aspect_view_model(chart,
  options)`（默认 `MedievalProfectionAspectOptions{}`），调用
  `medieval_profection_aspects(chart, options)`，经星体中文名与
  `aspect_name` 生成年龄、星体、相位名与推进黄经文本；`WesternViewModel`
  追加可选 `medieval_profection_aspects`，`main.cpp` 在本命视图初始与
  每次重建后填充；LAP 新增只读 `state.medieval_profection_aspects` 与
  `state.medieval_profection_aspects_list`；不改页面、盘种或布局。验证：
  app 测试以本命盘独立调用 `medieval_profection_aspects(chart)`，核对
  467 条条目、`entries_text`、条数/年龄范围摘要与 `max_age_years=0`
  错误；真实 LAP 读取 `state.medieval_profection_aspects`（`小限行星相位
  467 条 · 年龄 0.028–99.904 岁`）与 467 条列表，启动到读取约 7.94 秒。
  见
  [ADR-0385](docs/adr/0385-app-medieval-profection-aspect-view-lap-state.md)。
- **应用中世纪小限上升/中天精确相位搜索视图及 LAP 语义状态
  （2026-12-28，已实现）**：缺口记上升/中天精确相位搜索（ADR-0240）
  已有独立领域 API 而未接入应用。本轮沿用既有做法只做语义接入：新增
  `WesternMedievalProfectionAngleAspectViewModel` 与
  `make_western_medieval_profection_angle_aspect_view_model(chart,
  options)`（默认 `MedievalProfectionAspectOptions{}`），调用
  `medieval_profection_angle_aspects(chart, options)`，经
  `chart_point_name`、`aspect_name` 生成年龄、目标点、相位名与推进黄经
  文本；`WesternViewModel` 追加可选
  `medieval_profection_angle_aspects`，`main.cpp` 在本命视图初始与每次
  重建后填充；LAP 新增只读 `state.medieval_profection_angle_aspects` 与
  `state.medieval_profection_angle_aspects_list`；不改页面、盘种或
  布局。验证：app 测试以本命盘独立调用
  `medieval_profection_angle_aspects(chart)`，核对 135 条条目、
  `entries_text`、条数/年龄范围摘要与 `max_age_years=0` 错误；真实 LAP
  读取 `state.medieval_profection_angle_aspects`（`小限角点相位 135 条 ·
  年龄 0.000–100.000 岁`）与 135 条列表，启动到读取约 8.05 秒。见
  [ADR-0384](docs/adr/0384-app-medieval-profection-angle-aspect-view-lap-state.md)。
- **应用中世纪小限整盘旋转点视图及 LAP 语义状态（2026-12-28，已实现）**：
  缺口记中世纪连续度数小限整盘旋转点列表（ADR-0239）已有独立领域 API
  而未接入应用。本轮沿用既有做法只做语义接入：新增
  `WesternMedievalProfectionPointsViewModel` 与
  `make_western_medieval_profection_points_view_model(chart,
  target_jd_tdb, options)`（默认 `MedievalProfectionOptions{}`），调用
  `medieval_profection_at` 与 `medieval_profection_points`，生成十曜、
  上升与中天旋转点文本；`ShellViews` 追加 `medieval_profection_points`，
  `main.cpp` 与中世纪连续度数小限视图同处按共享目标时刻构建（初始用
  星盘时刻，重建用共享目标时刻，留空取星盘时刻）；LAP 新增只读
  `state.medieval_profection_points` 与
  `state.medieval_profection_points_list`；不改页面、盘种或布局。
  验证：app 测试以本命盘独立调用两 API，核对 12 条条目、`points_text`、
  摘要与时刻字段、早于本命目标错误；真实 LAP 读取
  `state.medieval_profection_points`（`小限旋转点 12 点 · 目标 0.000 岁
  · 位移 0.000°`）与 12 条列表，启动到读取约 8.02 秒。见
  [ADR-0383](docs/adr/0383-app-medieval-profection-points-view-lap-state.md)。
- **应用星历层偶然尊贵扩展视图及 LAP 语义状态（2026-12-28，已实现）**：
  缺口记偶然尊贵星历扩展（ADR-0227：节点与固定恒星合相）已有独立领域
  API 而未单独接入应用（星历层尊贵合计视图 ADR-0381 已依赖其偶然分）。
  本轮沿用既有做法只做语义接入：新增
  `WesternEphemerisAccidentalDignityViewModel` 与
  `make_western_ephemeris_accidental_dignity_view_model(provider,
  chart, options)`（默认 `EphemerisAccidentalDignityOptions{}`），以显式
  `NodeModel::TrueNode` 调用 `accidental_dignities_with_ephemeris`，生成
  七古典行星宫位/总分/分项文本与节点、三颗固定恒星黄经；
  `WesternViewModel` 追加可选 `ephemeris_accidental_dignities`，
  `main.cpp` 在本命视图初始与每次重建后填充；LAP 新增只读
  `state.ephemeris_accidental_dignities`、
  `state.ephemeris_accidental_dignities_list` 与
  `state.ephemeris_accidental_points`；不改页面、盘种或布局。验证：app
  测试以桩 provider 独立调用 `accidental_dignities_with_ephemeris`，核对
  7 条条目、`bodies_text`、摘要、5 点与 `points_text`、负节点容许度错误；
  真实 LAP 读取 `state.ephemeris_accidental_dignities`（`星历偶然 · 最高
  火星 4 分`）、7 条列表与 5 点（`北交点 黄经 345.270°` 起），启动到
  读取约 7.89 秒。见
  [ADR-0382](docs/adr/0382-app-ephemeris-accidental-dignity-view-lap-state.md)。
- **应用星历层尊贵合计视图及 LAP 语义状态（2026-12-28，已实现）**：缺口
  记星历层尊贵合计（ADR-0229，依赖 ADR-0227 星历偶然扩展）已有独立领域
  API 而未接入应用。本轮沿用既有做法只做语义接入：新增
  `WesternEphemerisDignityTotalViewModel` 与
  `make_western_ephemeris_dignity_total_view_model(provider, chart,
  options)`（默认 `EphemerisDignityTotalOptions{}`），以显式
  `NodeModel::TrueNode` 调用 `dignity_totals_with_ephemeris`，生成七古典
  行星必然/互容/偶然/合计文本与最高分行星摘要；`WesternViewModel` 追加
  可选 `ephemeris_dignity_totals`，`main.cpp` 在本命视图初始与每次重建
  后填充；LAP 新增只读 `state.ephemeris_dignity_totals` 与
  `state.ephemeris_dignity_totals_list`；不改页面、盘种或布局。验证：
  app 测试以桩 provider 独立调用
  `dignity_totals_with_ephemeris(provider, chart, NodeModel::TrueNode)`，
  核对 7 条条目、`bodies_text`、摘要与负节点容许度错误；真实 LAP 读取
  `state.ephemeris_dignity_totals`（`星历合计 7 古典行星 · 最高 木星
  15 分`）与 7 条列表，启动到读取约 7.91 秒。见
  [ADR-0381](docs/adr/0381-app-ephemeris-dignity-total-view-lap-state.md)。
- **应用任意度数（以本命上升接入）与中天宫神星视图及 LAP 语义状态
  （2026-12-28，已实现）**：缺口记任意度数、中天与十二宫宫头宫神星
  （ADR-0226）已有独立领域 API，十二宫宫头已由 ADR-0354 接入应用视图，
  但任意度数与中天仍无应用视图或 LAP。本轮沿用既有做法只做语义接入：
  新增 `WesternDegreeAlmutenViewModel` 与
  `make_western_degree_almuten_view_model(chart, options)`（默认
  `DignityOptions{}`），以本命上升黄经调用 `almuten_of_degree` 并调用
  `midheaven_almuten`，经 `sign_degree_text`、`classical_ruler_name`
  生成上升、中天两点的星座/度数与并列宫神星文本；`WesternViewModel`
  追加可选 `degree_almutens`，`main.cpp` 在本命视图初始与每次重建后
  填充；LAP 新增只读 `state.degree_almutens` 与
  `state.degree_almutens_list`；不改页面、盘种或布局。验证：app 测试以
  本命盘独立调用两 API，核对摘要、2 条条目与 `entries_text`、昼夜、
  太阳黄经 NaN 错误；真实 LAP 读取 `state.degree_almutens`（`宫神星
  2 点 · 夜盘`）与 2 条列表（`上升 狮子 28°04′ 太阳 · 中天 双子
  2°19′ 水星`），启动到读取约 7.89 秒。见
  [ADR-0380](docs/adr/0380-app-degree-almuten-view-lap-state.md)。
- **应用古典特殊度数视图及 LAP 语义状态（2026-12-28，已实现）**：缺口
  记古典特殊度数（ADR-0190：陷度/慢病/增福）已有独立领域 API 而未接入
  应用。本轮沿用既有做法只做语义接入：新增
  `WesternSpecialDegreeViewModel` 与
  `make_western_special_degree_view_model(chart)`，调用
  `special_degree_positions(chart)`，按十曜、上升与中天顺序生成源黄经、
  星座名、星座内度数与 `陷度`/`慢病`/`增福` 标记文本；`WesternViewModel`
  追加可选 `special_degrees`，`main.cpp` 在本命视图初始与每次重建后
  填充；LAP 新增只读 `state.special_degrees` 与
  `state.special_degrees_list`；不改页面、盘种或布局。验证：app 测试以
  本命盘独立调用 `special_degree_positions`，核对摘要、12 条条目与
  `entries_text`、上升点黄经 NaN 错误；真实 LAP 读取
  `state.special_degrees`（`特殊度数 12 点`，首条 `太阳 黄经 238.922°
  天蝎 28.922° 无`）与 12 条列表，启动到读取约 7.88 秒。见
  [ADR-0379](docs/adr/0379-app-special-degree-view-lap-state.md)。
- **应用宫头映点/对映点相位视图及 LAP 语义状态（2026-12-28，已实现）**：
  缺口记宫头映点/对映点相位（ADR-0275）已有独立领域 API 而未接入应用。
  本轮沿用既有做法只做语义接入：新增
  `WesternHouseCuspAntiscionAspectViewModel` 与
  `make_western_house_cusp_antiscion_aspect_view_model(chart, options)`
  （默认 `HouseCuspAntiscionAspectOptions{}`：五项主相位默认容许度），
  调用 `house_cusp_antiscion_aspects(chart, options)`，经
  `chart_point_name`、`antiscion_kind_name`、`aspect_name` 生成宫号、
  锚点、`映点`/`对映点`、相位名、反射黄经、精确相位角、实际角距与偏差
  文本；`WesternViewModel` 追加可选
  `house_cusp_antiscion_aspects`，`main.cpp` 在本命视图初始与每次重建
  后填充；LAP 新增只读 `state.house_cusp_antiscion_aspects` 与
  `state.house_cusp_antiscion_aspects_list`；不改页面、盘种或布局。
  验证：app 测试以本命盘独立调用 `house_cusp_antiscion_aspects`，核对
  摘要、146 条条目与 `entries_text`、负 `conjunction_deg` 错误；真实
  LAP 读取 `state.house_cusp_antiscion_aspects`（`宫头映点相位 146 条`，
  首条 `1宫 与 木星 映点 刑相 反射黄经 31.921° 精确 90.000° 角距
  83.087° 容许 6.913°`）与 146 条列表，启动到读取约 7.89 秒。见
  [ADR-0378](docs/adr/0378-app-house-cusp-antiscion-aspect-view-lap-state.md)。
- **应用映点/对映点相位视图及 LAP 语义状态（2026-12-28，已实现）**：
  缺口记映点/对映点相位（ADR-0272）已有独立领域 API 而未接入应用。
  本轮沿用既有做法只做语义接入：新增
  `WesternAntiscionAspectViewModel` 与
  `make_western_antiscion_aspect_view_model(chart, options)`（默认
  `AntiscionAspectOptions{}`：五项主相位默认容许度），调用
  `antiscion_aspects(chart, options)`，经 `chart_point_name`、
  `antiscion_kind_name`、`aspect_name` 生成有序锚点对、`映点`/`对映点`、
  相位名、反射黄经、精确相位角、实际角距与偏差文本；`WesternViewModel`
  追加可选 `antiscion_aspects`，`main.cpp` 在本命视图初始与每次重建后
  填充；LAP 新增只读 `state.antiscion_aspects` 与
  `state.antiscion_aspects_list`；不改页面、盘种或布局。验证：app 测试
  以本命盘独立调用 `antiscion_aspects`，核对摘要、144 条条目与
  `entries_text`、负 `conjunction_deg` 错误；真实 LAP 读取
  `state.antiscion_aspects`（`映点相位 144 条`，首条 `太阳 与 月亮 映点
  六合 反射黄经 301.078° 精确 60.000° 角距 54.377° 容许 5.623°`）与
  144 条列表，启动到读取约 7.88 秒。见
  [ADR-0377](docs/adr/0377-app-antiscion-aspect-view-lap-state.md)。
- **应用宫头赤纬相位视图及 LAP 语义状态（2026-12-28，已实现）**：
  缺口记宫头赤纬与宫头赤纬相位（ADR-0276）已有独立领域 API 而未接入
  应用。本轮沿用既有做法只做语义接入：新增
  `WesternHouseCuspDeclinationAspectViewModel` 与
  `make_western_house_cusp_declination_aspect_view_model(chart, options)`
  （默认 `HouseCuspDeclinationAspectOptions{}`：容许度 1.2°），调用
  `house_cusp_declination_aspects(chart, options)`，经 `chart_point_name`、
  `declination_aspect_kind_name` 生成宫号、锚点、`平行`/`反平行`、两侧
  赤纬与偏差文本；`WesternViewModel` 追加可选
  `house_cusp_declination_aspects`，`main.cpp` 在本命视图初始与每次重建
  后填充；LAP 新增只读 `state.house_cusp_declination_aspects` 与
  `state.house_cusp_declination_aspects_list`；不改页面、盘种或布局。
  验证：app 测试以本命盘独立调用 `house_cusp_declination_aspects`，核对
  摘要、24 条条目与 `entries_text`、负 `orb_deg` 错误；真实 LAP 读取
  `state.house_cusp_declination_aspects`（`宫头赤纬相位 24 条 · 容许
  1.200°`，首条 `1宫 与 上升 平行 赤纬 12.141°/12.141° 容许
  0.000°`）与 24 条列表，启动到读取约 7.89 秒。见
  [ADR-0376](docs/adr/0376-app-house-cusp-declination-aspect-view-lap-state.md)。
- **应用宫头赤纬位置视图及 LAP 语义状态（2026-12-28，已实现）**：
  缺口记宫头赤纬与宫头赤纬相位（ADR-0276）已有独立领域 API 而未接入
  应用。本轮沿用既有做法只做语义接入：新增
  `WesternHouseCuspDeclinationViewModel` 与
  `make_western_house_cusp_declination_view_model(chart)`，调用
  `house_cusp_declinations(chart)`，生成十二宫头的源黄经与赤道赤纬文本；
  `WesternViewModel` 追加可选 `house_cusp_declinations`，`main.cpp`
  在本命视图初始与每次重建后填充；LAP 新增只读
  `state.house_cusp_declinations` 与
  `state.house_cusp_declinations_list`；不改页面、盘种或布局。验证：
  app 测试以本命盘独立调用 `house_cusp_declinations`，核对摘要、12 条
  条目与 `entries_text`、第一宫头黄经 NaN 错误；真实 LAP 读取
  `state.house_cusp_declinations`（`宫头赤纬 12 宫`，首条 `1宫 黄经
  148.079° 赤纬 12.141°`）与 12 条列表，启动到读取约 7.92 秒。见
  [ADR-0375](docs/adr/0375-app-house-cusp-declination-view-lap-state.md)。
- **应用宫头映点与对映点视图及 LAP 语义状态（2026-12-28，已实现）**：
  缺口记宫头映点/对映点（ADR-0271）已有独立领域 API 而未接入应用。
  本轮沿用既有做法只做语义接入：新增
  `WesternHouseCuspAntiscionViewModel` 与
  `make_western_house_cusp_antiscion_view_model(chart)`，调用
  `house_cusp_antiscia(chart)`，经 `zodiac_sign_name` 生成十二宫头的源
  黄经、映点/对映点黄经、星座与落宫文本；`WesternViewModel` 追加可选
  `house_cusp_antiscia`，`main.cpp` 在本命视图初始与每次重建后填充；
  LAP 新增只读 `state.house_cusp_antiscia` 与
  `state.house_cusp_antiscia_list`；不改页面、盘种或布局。验证：app
  测试以本命盘独立调用 `house_cusp_antiscia`，核对摘要、12 条条目与
  `entries_text`、第一宫头黄经 NaN 错误；真实 LAP 读取
  `state.house_cusp_antiscia`（`宫头映点 12 宫`，首条 `1宫 黄经
  148.079° 映点 31.921° 金牛 8宫 对映点 211.921° 天蝎 2宫`）与
  12 条列表，启动到读取约 7.87 秒。见
  [ADR-0374](docs/adr/0374-app-house-cusp-antiscion-view-lap-state.md)。
- **应用赤纬平行/反平行视图及 LAP 语义状态（2026-12-28，已实现）**：
  缺口记赤纬位置与平行/反平行（ADR-0164）已有独立领域 API 而未接入
  应用。本轮沿用既有做法只做语义接入：新增
  `WesternDeclinationAspectViewModel` 与
  `make_western_declination_aspect_view_model(chart, options)`（默认
  `DeclinationAspectOptions{}`：容许度 1.2°），调用
  `declination_aspects(chart, options)`，经 `chart_point_name`、
  `declination_aspect_kind_name` 生成第一/第二锚点、`平行`/`反平行`、
  两侧赤纬与偏差文本；`WesternViewModel` 追加可选
  `declination_aspects`，`main.cpp` 在本命视图初始与每次重建后填充；
  LAP 新增只读 `state.declination_aspects` 与
  `state.declination_aspects_list`；不改页面、盘种或布局。验证：app
  测试以本命盘独立调用 `declination_aspects`，核对摘要、7 条条目与
  `entries_text`、负 `orb_deg` 错误；真实 LAP 读取
  `state.declination_aspects`（`赤纬相位 7 条 · 容许 1.200°`，首条
  `太阳 与 水星 平行 赤纬 -19.918°/-18.872° 容许 1.046°`）与 7 条
  列表，启动到读取约 7.97 秒。见
  [ADR-0373](docs/adr/0373-app-declination-aspect-view-lap-state.md)。
- **应用赤纬位置视图及 LAP 语义状态（2026-12-28，已实现）**：
  缺口记映点/对映点位置与直接接触、赤纬位置与平行/反平行（ADR-0164）
  已有独立领域 API 而未接入应用。本轮沿用既有做法只做语义接入：新增
  `WesternDeclinationPositionViewModel` 与
  `make_western_declination_position_view_model(chart)`，调用
  `declination_positions(chart)`，经 `chart_point_name` 生成十曜、上升、
  中天的源黄经、黄纬与赤道赤纬文本；`WesternViewModel` 追加可选
  `declination_positions`，`main.cpp` 在本命视图初始与每次重建后填充；
  LAP 新增只读 `state.declination_positions` 与
  `state.declination_positions_list`；不改页面、盘种或布局。验证：app
  测试以本命盘独立调用 `declination_positions`，核对摘要、12 条条目与
  `entries_text`、太阳黄经 NaN 错误；真实 LAP 读取
  `state.declination_positions`（`赤纬位置 12 点`，首条 `太阳 黄经
  238.922° 黄纬 -0.000° 赤纬 -19.918°`）与 12 条列表，启动到读取约
  8.02 秒。见
  [ADR-0372](docs/adr/0372-app-declination-position-view-lap-state.md)。
- **应用映点直接接触视图及 LAP 语义状态（2026-12-28，已实现）**：
  缺口记映点/对映点位置与直接接触（ADR-0164）已有独立领域 API 而未
  接入应用。本轮沿用既有做法只做语义接入：新增
  `WesternAntiscionContactViewModel` 与
  `make_western_antiscion_contact_view_model(chart, options)`（默认
  `AntiscionContactOptions{}`：容许度 1°），调用
  `antiscion_contacts(chart, options)`，经 `chart_point_name`、
  `antiscion_kind_name` 生成第一/第二锚点、`映点`/`对映点`、反射黄经与
  圆周偏差文本；`WesternViewModel` 追加可选 `antiscion_contacts`，
  `main.cpp` 在本命视图初始与每次重建后填充；LAP 新增只读
  `state.antiscion_contacts` 与 `state.antiscion_contacts_list`；不改
  页面、盘种或布局。验证：app 测试以本命盘独立调用
  `antiscion_contacts`，核对摘要、2 条条目与 `entries_text`、负
  `orb_deg` 错误；真实 LAP 读取 `state.antiscion_contacts`（`映点接触
  2 条 · 容许 1.000°`，首条 `太阳 与 冥王星 映点 接触 反射 301.078°
  容许 0.628°`）与 2 条列表，启动到读取约 8.02 秒。见
  [ADR-0371](docs/adr/0371-app-antiscion-contact-view-lap-state.md)。
- **应用映点与对映点位置视图及 LAP 语义状态（2026-12-28，已实现）**：
  缺口记映点/对映点位置与直接接触、赤纬位置与平行/反平行（ADR-0164）
  已有独立领域 API 而未接入应用。本轮沿用既有做法只做语义接入：新增
  `WesternAntiscionPositionViewModel` 与
  `make_western_antiscion_position_view_model(chart)`，调用
  `antiscion_positions(chart)`，经 `chart_point_name`/`zodiac_sign_name`
  生成十曜、上升、中天的源黄经、映点/对映点黄经、星座与落宫文本；
  `WesternViewModel` 追加可选 `antiscion_positions`，`main.cpp` 在本命
  视图初始与每次重建后填充；LAP 新增只读 `state.antiscion_positions`
  与 `state.antiscion_positions_list`；不改页面、盘种或布局。验证：app
  测试以本命盘独立调用 `antiscion_positions`，核对摘要、12 条条目与
  `entries_text`、太阳黄经 NaN 错误；真实 LAP 读取
  `state.antiscion_positions`（`映点位置 12 点`，首条 `太阳 黄经
  238.922° 映点 301.078° 水瓶 6宫 对映点 121.078° 狮子 12宫`）与
  12 条列表，启动到读取约 7.87 秒。见
  [ADR-0370](docs/adr/0370-app-antiscion-position-view-lap-state.md)。
- **应用围攻虐待（未受干预的身体围困）视图及 LAP 语义状态（2026-12-28，已实现）**：
  缺口“古典参数”节记围攻虐待（ADR-0237）已有独立领域 API 而未接入
  应用。本轮沿用既有做法只做语义接入：新增
  `WesternUnmitigatedBesiegementViewModel` 与
  `make_western_unmitigated_besiegement_view_model(chart, options)`
  （默认 `UnmitigatedBesiegementOptions{}`：夹持星对为凶星、身体围困
  容许度 12°、干预容许度 7°），调用
  `unmitigated_besiegements(chart, options)`，生成目标、`夹宫`/`围合`、
  前后夹持星与角距文本；`WesternViewModel` 追加可选
  `unmitigated_besiegements`，`main.cpp` 在本命视图初始与每次重建后
  填充；LAP 新增只读 `state.unmitigated_besiegements` 与
  `state.unmitigated_besiegements_list`；不改页面、盘种或布局。验证：
  app 测试以本命盘独立调用 `unmitigated_besiegements`，核对摘要、逐条
  条目与 `entries_text`、负 `body_orb_deg` 错误；真实 LAP 读取
  `state.unmitigated_besiegements`（`围攻虐待 0 条 · 凶星`）与空列表，
  启动到读取约 7.92 秒。见
  [ADR-0369](docs/adr/0369-app-unmitigated-besiegement-view-lap-state.md)。
- **应用遏制（containment，perischesis）视图及 LAP 语义状态（2026-12-28，已实现）**：
  缺口“古典参数”节记遏制（ADR-0236）已有独立领域 API 而未接入应用。
  本轮沿用既有做法只做语义接入：新增 `WesternContainmentViewModel` 与
  `make_western_containment_view_model(chart)`，调用
  `containments(chart)`，经 `zodiac_sign_name`/`aspect_name` 生成目标、
  包围星、目标星座、后/前相邻星座与对应相位文本；`WesternViewModel`
  追加可选 `containments`，`main.cpp` 在本命视图初始与每次重建后填充；
  LAP 新增只读 `state.containments` 与 `state.containments_list`；不改
  页面、盘种或布局。验证：app 测试以本命盘独立调用 `containments`，
  核对摘要、逐条条目与 `entries_text`、太阳黄经 NaN 错误；真实 LAP
  读取 `state.containments`（`遏制 8 条`，首条 `月亮 被 木星 遏制
  目标 射手 后 天蝎 拱相 前 摩羯 冲相`）与 8 条列表，启动到读取约
  7.99 秒。见
  [ADR-0368](docs/adr/0368-app-containment-view-lap-state.md)。
- **应用围困干预（Porphyry 第三星光线）视图及 LAP 语义状态（2026-12-28，已实现）**：
  缺口“古典参数”节记围困干预（ADR-0235）已有独立领域 API 而未接入
  应用。本轮沿用既有做法只做语义接入：新增
  `WesternEnclosureInterventionViewModel` 与
  `make_western_enclosure_intervention_view_model(chart, options)`（默认
  `EnclosureInterventionOptions{}`：夹持星对为凶星、容许度 7°），调用
  `enclosure_interventions(chart, options)`，生成目标、干预星、相位中文
  名、光线落点黄经、有向偏移与绝对偏差文本；`WesternViewModel` 追加
  可选 `enclosure_interventions`，`main.cpp` 在本命视图初始与每次重建后
  填充；LAP 新增只读 `state.enclosure_interventions` 与
  `state.enclosure_interventions_list`；不改页面、盘种或布局。验证：app
  测试以本命盘独立调用 `enclosure_interventions`，核对摘要、逐条条目与
  `entries_text`、负 `orb_deg` 错误；真实 LAP 读取
  `state.enclosure_interventions`（`围困干预 6 条 · 凶星`，首条 `太阳
  水星 合相 干预 落点 237.485° 偏移 -1.437° 容许 1.437°`）与 6 条
  列表，启动到读取约 8.00 秒。见
  [ADR-0367](docs/adr/0367-app-enclosure-intervention-view-lap-state.md)。
- **应用 al-Biruni 光线围困视图及 LAP 语义状态（2026-12-28，已实现）**：
  缺口“古典参数”节记 al-Biruni 光线围困（ADR-0234）已有独立领域 API
  而未接入应用。本轮沿用既有做法只做语义接入：新增
  `WesternAlBiruniRayBesiegementViewModel` 与
  `make_western_al_biruni_ray_besiegement_view_model(chart, options)`
  （默认 `AlBiruniRayBesiegementOptions{}`：夹持星对为凶星、六合 6°、
  刑 7°），调用 `al_biruni_ray_besiegements(chart, options)`，生成目标、
  相位中文名、前/后夹持星与有向黄经差文本；`WesternViewModel` 追加可选
  `al_biruni_ray_besiegements`，`main.cpp` 在本命视图初始与每次重建后
  填充；LAP 新增只读 `state.al_biruni_ray_besiegements` 与
  `state.al_biruni_ray_besiegements_list`；不改页面、盘种或布局。验证：
  app 测试以本命盘独立调用 `al_biruni_ray_besiegements`，核对摘要、逐条
  条目与 `entries_text`、负 `sextile_deg` 错误；真实 LAP 读取
  `state.al_biruni_ray_besiegements`（`al-Biruni 光线围困 0 条 · 凶星`）
  与空列表，启动到读取约 7.97 秒。见
  [ADR-0366](docs/adr/0366-app-al-biruni-ray-besiegement-view-lap-state.md)。
- **应用 al-Biruni 围合（星座层面身体围困）视图及 LAP 语义状态（2026-12-28，已实现）**：
  缺口“古典参数”节记 al-Biruni 围合（ADR-0233）已有独立领域 API 而
  未接入应用。本轮沿用既有做法只做语义接入：新增
  `WesternAlBiruniBesiegementViewModel` 与
  `make_western_al_biruni_besiegement_view_model(chart, options)`（默认
  `AlBiruniBesiegementOptions{}`：夹持星对为凶星），调用
  `al_biruni_besiegements(chart, options)`，生成目标、`同星座`/`相邻星座`、
  前后夹持星与角距文本；`WesternViewModel` 追加可选
  `al_biruni_besiegements`，`main.cpp` 在本命视图初始与每次重建后填充；
  LAP 新增只读 `state.al_biruni_besiegements` 与
  `state.al_biruni_besiegements_list`；不改页面、盘种或布局。验证：app
  测试以本命盘独立调用 `al_biruni_besiegements`，核对摘要、逐条条目与
  `entries_text`、非法 `pair` 错误；真实 LAP 读取
  `state.al_biruni_besiegements`（`al-Biruni 围困 0 条 · 凶星`）与空
  列表，启动到读取约 7.88 秒。见
  [ADR-0365](docs/adr/0365-app-al-biruni-besiegement-view-lap-state.md)。
- **应用古典行星光线围攻（Sahl 口径）视图及 LAP 语义状态（2026-12-28，已实现）**：
  缺口“古典参数”节记光线围攻（ADR-0191）已有独立领域 API 而未接入
  应用。本轮沿用既有做法只做语义接入：新增 `WesternRayBesiegementViewModel`
  与 `make_western_ray_besiegement_view_model(chart, options)`（默认
  `RayBesiegementOptions{}`：合 8°、刑 7°、冲 8°），调用
  `ray_besiegements(chart, options)`，生成目标从凶星分离并向另一凶星
  入相的相位中文名与角距文本；`WesternViewModel` 追加可选
  `ray_besiegements`，`main.cpp` 在本命视图初始与每次重建后填充；LAP
  新增只读 `state.ray_besiegements` 与 `state.ray_besiegements_list`；
  不改页面、盘种或布局。验证：app 测试以本命盘独立调用
  `ray_besiegements`，核对摘要、逐条条目与 `ray_besiegements_text`、
  `conjunction_deg=-1` 错误；真实 LAP 读取 `state.ray_besiegements`
  （`凶星光线围攻 0 条`）与空列表，启动到读取约 7.89 秒。见
  [ADR-0364](docs/adr/0364-app-ray-besiegement-view-lap-state.md)。
- **应用古典行星夹宫与吉星围合视图及 LAP 语义状态（2026-12-28，已实现）**：
  缺口“古典参数”节记夹宫（ADR-0187，默认 12°）与吉星围合（ADR-0230）
  已有独立领域 API 而未接入应用。本轮沿用既有做法只做语义接入：新增
  `WesternBesiegementViewModel` 与
  `make_western_besiegement_view_model(chart, options)`（默认
  `BesiegementOptions{}`），调用 `besiegements(chart, options)` 与
  `benefic_besiegements(chart, options)`，生成目标、前后夹持星与角距
  文本；`WesternViewModel` 追加可选 `besiegements`，`main.cpp` 在本命
  视图初始与每次重建后填充；LAP 新增只读 `state.besiegements`、
  `state.besiegements_list` 与 `state.benefic_besiegements`；不改页面、
  盘种或布局。验证：app 测试以本命盘独立调用两领域函数，核对摘要、两组
  条目与 `_text`、`orb_deg=-1` 错误；真实 LAP 读取
  `state.besiegements`（`凶星夹宫 0 条 · 吉星围合 0 条`）与两个空列表，
  启动到读取约 7.88 秒。见
  [ADR-0363](docs/adr/0363-app-besiegement-view-lap-state.md)。
- **应用古典行星尊贵合计视图及 LAP 语义状态（2026-12-28，已实现）**：
  缺口“古典尊贵”节记尊贵合计已有独立领域 API（ADR-0225）而未接入
  应用。本轮沿用既有做法只做语义接入：新增 `WesternDignityTotalViewModel`
  与 `make_western_dignity_total_view_model(chart, options)`（默认
  `DignityTotalOptions{}`），调用 `dignity_totals(chart, options)`，
  生成七古典行星（日、月、水、金、火、木、土）的必然、互容、偶然与
  合计分数文本；`WesternViewModel` 追加可选 `dignity_totals`，
  `main.cpp` 在本命视图初始与每次重建后填充；LAP 新增只读
  `state.dignity_totals` 与 `state.dignity_totals_list`；不改页面、
  盘种或布局。验证：app 测试以本命盘独立调用 `dignity_totals`，核对
  摘要、7 条星体文本与 `bodies_text`、负 `partile_orb_deg` 错误；真实
  LAP 读取 `state.dignity_totals`（`7 古典行星 · 最高 木星 15 分`）与
  `state.dignity_totals_list`（7 条，首条 `太阳 必然 -5 · 互容 0 ·
  偶然 3 · 合计 -2`，木星 `必然 6 · 互容 5 · 偶然 4 · 合计 15`），
  启动到读取约 7.93 秒。见
  [ADR-0362](docs/adr/0362-app-dignity-total-view-lap-state.md)。
- **应用古典行星偶然尊贵评分视图及 LAP 语义状态（2026-12-28，已实现）**：
  缺口“古典尊贵”节记偶然尊贵已有独立领域 API（ADR-0223/0224）而未接入
  应用。本轮沿用既有做法只做语义接入：新增
  `WesternAccidentalDignityViewModel` 与
  `make_western_accidental_dignity_view_model(chart, options)`（默认
  `AccidentalDignityOptions{}`），调用
  `accidental_dignities(chart, options)`，生成七古典行星的宫位、总分与
  已命中分项（分项名、带符号权重与部分相成相见证星）文本；
  `WesternViewModel` 追加可选 `accidental_dignities`，`main.cpp` 在本命
  视图初始与每次重建后填充；LAP 新增只读 `state.accidental_dignities` 与
  `state.accidental_dignities_list`；不改页面、盘种或布局。验证：app
  测试以本命盘独立调用 `accidental_dignities`，核对摘要、7 条星体文本
  （含分项/见证星）与 `bodies_text`、负 `partile_orb_deg` 错误；真实
  LAP 读取 `state.accidental_dignities`（`古典行星 · 最高 火星 4 分`）与
  `state.accidental_dignities_list`（7 条，首条 `太阳 3宫 总分 3 分
  宫位 +1、快行 +2`，土星 `吉星拱相 +4（木星）`），启动到读取约 8.0
  秒。见
  [ADR-0361](docs/adr/0361-app-accidental-dignity-view-lap-state.md)。
- **应用行星黄经相位（东出/西入）视图及 LAP 语义状态（2026-12-28，已实现）**：
  缺口“古典尊贵”节记行星黄经相位（oriental/occidental）已有独立领域
  API（ADR-0222）而未接入应用。本轮沿用既有做法只做语义接入：新增
  `WesternPlanetaryPhaseViewModel` 与
  `make_western_planetary_phase_view_model(chart)`，调用
  `planetary_phases(chart)`，生成水星、金星、火星、木星、土星相对太阳
  的东出/西入/未定相位、归一黄经与顺行角距文本；`WesternViewModel`
  追加可选 `planetary_phases`，`main.cpp` 在本命视图初始与每次重建后
  填充；LAP 新增只读 `state.planetary_phases` 与
  `state.planetary_phases_list`；不改页面、盘种或布局。验证：app 测试
  以本命盘独立调用 `planetary_phases`，核对摘要、5 条星体文本与
  `bodies_text`、太阳黄经 NaN 错误；真实 LAP 读取
  `state.planetary_phases`（`太阳 黄经 238.922° · 5 曜 · 东出 3 · 西入
  2 · 未定 0`）与 `state.planetary_phases_list`（5 条，首条 `水星 东出
  黄经 237.485° 顺行角距 1.437°`），启动到读取约 7.99 秒。见
  [ADR-0360](docs/adr/0360-app-planetary-phase-view-lap-state.md)。
- **应用行星宗派半球与 hayz 视图及 LAP 语义状态（2026-12-28，已实现）**：
  缺口“古典尊贵”节记宗派半球与 hayz 已有独立领域 API（ADR-0221）而未
  接入应用。本轮沿用既有做法只做语义接入：新增 `WesternHayzViewModel`
  与 `make_western_hayz_view_model(chart)`，调用 `planetary_hayz(chart)`，
  生成七古典行星（日、月、水、金、火、木、土）的宗派归属、性别、所在
  星座、几何高度、地平线上下与 halb/hayz 判定文本（水星 `不判`）；
  `WesternViewModel` 追加可选 `hayz`，`main.cpp` 在本命视图初始与每次
  重建后填充；LAP 新增只读 `state.hayz` 与 `state.hayz_list`；不改页面、
  盘种或布局。验证：app 测试以本命盘独立调用 `planetary_hayz`，核对
  摘要、`day_chart`、7 条星体文本与 `bodies_text`、地点纬度 90° 错误；
  真实 LAP 读取 `state.hayz`（`夜盘 · halb 1 · hayz 0`）与
  `state.hayz_list`（7 条，首条 `太阳 昼生 阳 天蝎 高度 -69.781°
  地平线下 halb 非hayz`，水星 `共 中性 天蝎 高度 -70.534° 地平线下
  不判`），启动到读取约 7.97 秒。见
  [ADR-0359](docs/adr/0359-app-hayz-view-lap-state.md)。
- **应用古典行星光线传递与收集视图及 LAP 语义状态（2026-12-28，已实现）**：
  缺口“古典参数”节记光线传递与收集已有独立领域 API（ADR-0185）而未
  接入应用。本轮沿用既有做法只做语义接入：新增
  `WesternLightTransferViewModel` 与
  `make_western_light_transfer_view_model(chart, orbs)`（默认
  `AspectOrbs{}`），调用 `translations_of_light` 与
  `collections_of_light`，生成七古典行星的传递光线（传递者、源星及相位/
  角距误差、目标星及相位/角距误差）与收集光线（收集者、第一/第二星及
  相位/角距误差）文本；`WesternViewModel` 追加可选 `light_transfer`，
  `main.cpp` 在本命视图初始与每次重建后填充；LAP 新增只读
  `state.light_translations`、`state.light_translations_list` 与
  `state.light_collections`；不改页面、盘种或布局。验证：app 测试以本命
  盘独立调用两个领域函数，核对摘要、逐条文本与连接字段、负
  `opposition_deg` 错误；真实 LAP 读取 `state.light_translations`
  （`传递 3 条 · 收集 0 条`）、`state.light_translations_list` 3 条
  （首条 `月亮 传递 太阳 合相（7.779°）→ 火星 合相（5.221°）`）与空
  收集列表，启动到读取约 7.91 秒。见
  [ADR-0358](docs/adr/0358-app-light-transfer-view-lap-state.md)。
- **应用古典行星定位星链视图及 LAP 语义状态（2026-12-28，已实现）**：
  缺口“古典参数”节记定位星链已有独立领域 API（ADR-0183）而未接入
  应用。本轮沿用既有做法只做语义接入：新增 `WesternDispositorViewModel`
  与 `make_western_dispositor_view_model(chart)`，调用
  `dispositor_chains(chart)`，生成七古典行星（日、月、水、金、火、木、
  土）定位星链文本（自庙为 `星体 自庙`，其余以 ` → ` 连接，闭环追加
  ` 闭环`）；`WesternViewModel` 追加可选 `dispositors`，`main.cpp` 在
  本命视图初始与每次重建后填充；LAP 新增只读 `state.dispositors` 与
  `state.dispositors_list`；不改页面、盘种或布局。验证：app 测试以本命
  盘独立调用 `dispositor_chains`，核对摘要、7 条链文本与 `chains_text`、
  太阳黄经 NaN 错误（初版误用 `std::erase_if` 于 `std::array` 编译失败，
  已改置 NaN）；真实 LAP 读取 `state.dispositors`（`7 古典行星 · 终点
  无 · 闭环 1`）与 `state.dispositors_list`（7 条，首条 `太阳 → 火星 →
  木星 → 月亮 闭环`），启动到读取约 7.84 秒。见
  [ADR-0357](docs/adr/0357-app-dispositor-view-lap-state.md)。
- **应用古典行星必然尊贵评分视图及 LAP 语义状态（2026-12-28，已实现）**：
  缺口“尊贵评分与宫神星”节记 Lilly 权重评分已有独立领域 API（ADR-0167）
  而未接入应用。本轮沿用既有做法只做语义接入：新增
  `WesternDignityScoreViewModel` 与
  `make_western_dignity_score_view_model(chart, options)`（默认
  `DignityOptions{}`），调用 `dignity_scores(chart, options)`，生成七古典
  行星（日、月、水、金、火、木、土）的 Lilly 必然尊贵总分与游走标志
  文本；`WesternViewModel` 追加可选 `dignity_scores`，`main.cpp` 在本命
  视图初始与每次重建后填充；LAP 新增只读 `state.dignity_scores` 与
  `state.dignity_scores_list`；不改页面、盘种或布局。验证：app 测试以
  本命盘独立调用 `dignity_scores`，核对摘要、`day_chart`、7 条星体文本
  与 `bodies_text`、非法三分体系枚举错误；真实 LAP 读取
  `state.dignity_scores`（`夜盘 · 最高 木星 6 分`）与
  `state.dignity_scores_list`（7 条，首条 `太阳 -5 分 游走`，金星 -5 分
  非游走、木星 6 分非游走），启动到读取约 7.67 秒。见
  [ADR-0356](docs/adr/0356-app-dignity-score-view-lap-state.md)。
- **应用行星喜乐宫视图及 LAP 语义状态（2026-12-28，已实现）**：
  缺口“古典尊贵”节记喜乐宫与昼夜宗派已有独立领域 API（ADR-0219）而未
  接入应用。本轮沿用既有做法只做语义接入：新增
  `WesternPlanetaryJoyViewModel` 与
  `make_western_planetary_joy_view_model(chart)`，调用
  `planetary_joys(chart)`，生成七古典行星（日、月、水、金、火、木、土）
  的传统喜乐宫号、按本命宫头判定的实际落宫与是否在喜乐宫文本；
  `WesternViewModel` 追加可选 `planetary_joys`，`main.cpp` 在本命视图
  初始与每次重建后填充；LAP 新增只读 `state.planetary_joys` 与
  `state.planetary_joys_list`；不改页面、盘种或布局。验证：app 测试以
  本命盘独立调用 `planetary_joys`，核对摘要、7 条星体文本与
  `bodies_text`、宫头 NaN 错误；真实 LAP 读取 `state.planetary_joys`
  （`7 古典行星 · 1 颗在喜乐宫`）与 `state.planetary_joys_list`（7 条，
  首条 `太阳 喜乐宫 9宫 实际 3宫 不在喜乐宫`，木星 `木星 喜乐宫 11宫
  实际 11宫 在喜乐宫`），启动到读取约 7.71 秒。见
  [ADR-0355](docs/adr/0355-app-planetary-joy-view-lap-state.md)。
- **应用十二宫宫头宫神星视图及 LAP 语义状态（2026-12-28，已实现）**：
  缺口“尊贵评分与宫神星”节记宫神星已有独立领域 API（ADR-0167/0226）而
  未接入应用。本轮沿用既有做法只做语义接入：新增
  `WesternHouseAlmutenViewModel` 与
  `make_western_house_almuten_view_model(chart, options)`（默认
  `DignityOptions{}`），调用 `house_almutens(chart, options)`，生成
  十二宫宫头的星座/度数与并列宫神星文本，以及昼夜与各行星宫神星计数
  摘要；`WesternViewModel` 追加可选 `house_almutens`，`main.cpp` 在本命
  视图初始与每次重建后填充；LAP 新增只读 `state.house_almutens` 与
  `state.house_almutens_list`；不改页面、盘种或布局。验证：app 测试以
  本命盘独立调用 `house_almutens`，核对摘要、12 条宫头文本（含并列
  顿号）与 `houses_text`、非法三分体系枚举错误；真实 LAP 读取
  `state.house_almutens`（`夜盘 · 12 宫头 · 太阳 1 · 月亮 3 · 水星 1 ·
  金星 1 · 火星 3 · 木星 1 · 土星 3`）与 `state.house_almutens_list`
  （12 条，首条 `第1宫 狮子 28°04′ 太阳`，第9宫并列 `第9宫 金牛 2°26′
  月亮、金星`），启动到读取约 7.15 秒。见
  [ADR-0354](docs/adr/0354-app-house-almuten-view-lap-state.md)。
- **应用月空亡视图及 LAP 语义状态（2026-12-28，已实现）**：
  缺口“古典尊贵”节记月空亡已有独立领域 API（ADR-0218 及
  ADR-0228/0249/0305 模型扩展）而未接入应用。本轮沿用既有做法只做
  语义接入：新增 `WesternVoidOfCourseViewModel` 与
  `make_western_void_of_course_view_model(chart, options)`（默认
  `VoidOfCourseOptions{}`：传统范围、`Perfection` 精确成相口径），调用
  `void_of_course_moon(chart, options)`，生成范围/口径/判定摘要与月亮
  黄经速度、离星座时间、下一/上一相位与标志文本；`WesternViewModel`
  追加可选 `void_of_course`，`main.cpp` 在本命视图初始与每次重建后填充；
  LAP 新增只读 `state.void_of_course` 与 `state.void_of_course_details`；
  不改页面、盘种或布局。验证：app 测试以本命盘独立调用
  `void_of_course_moon`，核对摘要、标志、全部详情文本与连接文本、负
  `moon_applying_orb_deg` 错误；真实 LAP 读取 `state.void_of_course`
  （`传统 · 精确成相 · 非空亡`）与 `state.void_of_course_details`
  （`月亮 黄经 246.701° 速度 11.879°/日 离星座 1.961 天 · 下一相位 火星
  合相 0.468 天 · 星座例外`），启动到读取约 7.72 秒。见
  [ADR-0353](docs/adr/0353-app-void-of-course-view-lap-state.md)。
- **应用太阳附近状态视图及 LAP 语义状态（2026-12-28，已实现）**：
  缺口“古典尊贵”节记太阳附近状态已有独立领域 API（ADR-0217）而未
  接入应用。本轮沿用既有做法只做语义接入：新增
  `WesternSolarProximityViewModel` 与
  `make_western_solar_proximity_view_model(chart, options)`（默认
  `SolarProximityOptions{}`），调用 `solar_proximities(chart, options)`，
  生成太阳黄经与九曜（月、水、金、火、木、土、天、海、冥）的状态名、
  黄经与最短角距文本；`WesternViewModel` 追加可选 `solar_proximity`，
  `main.cpp` 在本命视图初始与每次重建后填充；LAP 新增只读
  `state.solar_proximity` 与 `state.solar_proximity_bodies`；不改页面、
  盘种或布局。验证：app 测试以本命盘独立调用 `solar_proximities`，核对
  `summary`、9 条状态文本与 `bodies_text`、负 `beams_orb_deg` 错误；
  真实 LAP 读取 `state.solar_proximity`（`太阳 黄经 238.922° · 9 曜 ·
  日核 0 · 焦伤 2 · 光束下 2 · 无 5`）与 `state.solar_proximity_bodies`
  （9 条，首条 `月亮 焦伤 黄经 246.701° 距日 7.779°`），启动到读取约
  7.85 秒。见
  [ADR-0352](docs/adr/0352-app-solar-proximity-view-lap-state.md)。
- **应用古典行星接纳视图及 LAP 语义状态（2026-12-28，已实现）**：
  缺口“接纳”节记“尚未接入 `Chart`、现有相位表、盘面或 LAP”（领域 API
  由 ADR-0166 提供）。本轮沿用既有做法只做语义接入：新增
  `WesternReceptionViewModel` 与
  `make_western_reception_view_model(chart, options)`（默认
  `ReceptionOptions{}`，不要求成相），调用 `receptions(chart, options)`，
  生成七古典行星间的有向接纳文本（如 `太阳 接纳 金星 十度`）与互惠
  接纳对文本（如 `太阳 ↔ 金星`）；`WesternViewModel` 追加可选
  `receptions`，`main.cpp` 在本命视图初始与每次重建后填充；LAP 新增
  只读 `state.receptions`、`state.receptions_list` 与
  `state.mutual_receptions`；不改页面、盘种或布局。验证：app 测试以本命
  盘独立调用 `receptions`，核对昼夜、逐条接纳文本、互惠对、`summary`
  与两个连接字段、负 `opposition_deg` 错误；真实 LAP 读取
  `state.receptions`（`夜盘 · 接纳 28 条 · 互惠 4 对`）、
  `state.receptions_list` 28 条（首条 `太阳 接纳 金星 十度`）与
  `state.mutual_receptions`（`太阳 ↔ 金星 · 月亮 ↔ 木星 · 水星 ↔ 金星 ·
  火星 ↔ 木星`），启动到读取约 7.56 秒。见
  [ADR-0351](docs/adr/0351-app-reception-view-lap-state.md)。
- **应用固定恒星偕日升/偕日没视图及 LAP 语义状态（2026-12-27，已实现）**：
  缺口第 22 域“行星时/升落”明确记“固定恒星偕日升/偕日没尚未接入
  应用”（领域 API 由 ADR-0283 提供）。本轮沿用既有做法只做语义接入：
  新增 `WesternHeliacalEventViewModel` 与
  `make_western_heliacal_event_view_model(provider, start_jd_tdb,
  end_jd_tdb, location, options)`，对 60 颗 BSC5 子集恒星调用
  `heliacal_events`（默认太阳高度阈值 -6°、恒星高度沿用 −0.5667°），
  生成恒星英文名、偕日升/偕日没、UT1 时刻、太阳高度与时角文本；
  `WesternViewModel` 追加可选 `heliacal_events`，`main.cpp` 在本命视图
  初始与每次重建后以本命时刻前后各 15 天（30 天窗口）与本命地点填充；
  LAP 新增只读 `state.heliacal_events` 与 `state.heliacal_events_list`；
  不改页面、盘种或布局。验证：app 测试以桩 provider 独立调用
  `heliacal_events`，核对每条事件文本、`summary` 与 `events_text`、空
  窗口与地点纬度 90° 错误；真实 LAP 读取摘要 `地点 纬度 0.000° 经度
  0.000° · 窗口 2025-11-05 23:58:51–2025-12-05 23:58:51 UT1 · 60 颗
  固定恒星 · 4 条偕日升落事件` 与 4 条事件（首条 `Antares 偕日没
  2025-11-25 18:13:45 UT1 太阳高度 -6.212° 时角 96.652°`），启动到
  读取约 7.16 秒。见
  [ADR-0350](docs/adr/0350-app-heliacal-event-view-lap-state.md)。
- **应用辅助点视图及 LAP 语义状态（2026-12-27，已实现）**：
  缺口“星体与点”节的辅助点（宿命点、反宿命点、东升点、西降点，领域
  API 由 ADR-0215 提供）仍无直接应用视图或 LAP（此前仅作为主限方向点
  接入）。本轮沿用既有做法只做语义接入：新增
  `WesternAuxiliaryPointViewModel` 与
  `make_western_auxiliary_point_view_model(chart)`，调用
  `auxiliary_points(chart)`，生成 4 个辅助点的中文名、星座/度数与落宫
  文本；`WesternViewModel` 追加可选 `auxiliary_points`，`main.cpp` 在本命
  视图初始与每次重建后填充；LAP 新增只读 `state.auxiliary_points` 与
  `state.auxiliary_points_list`；不改页面、盘种或布局。验证：app 测试
  以桩 provider 独立调用 `auxiliary_points`，核对 `summary`（地方视
  恒星时/真黄赤交角/纬度）、4 条点文本与 `points_text`、地点纬度 90°
  错误；真实 LAP 读取 `state.auxiliary_points`（`4 个辅助点 · 地方视
  恒星时 60.250° · 真黄赤交角 23.438° · 纬度 0.000°`）与
  `state.auxiliary_points_list`（`宿命点 白羊 0°00′ 7宫 · 反宿命点 天秤
  0°00′ 1宫 · 东升点 狮子 28°04′ 1宫 · 西降点 水瓶 28°04′ 7宫`），启动
  到读取约 3.27 秒。见
  [ADR-0349](docs/adr/0349-app-auxiliary-point-view-lap-state.md)。
- **应用西洋交点与平/真莉莉丝视图及 LAP 语义状态（2026-12-27，已实现）**：
  缺口“星体与点”节的西洋交点与平/真莉莉丝（领域 API 由 ADR-0158/
  ADR-0220 提供）仍无应用视图或 LAP。本轮沿用既有做法只做语义接入：
  新增 `WesternLunarPointViewModel` 与
  `make_western_lunar_point_view_model(provider, chart, node_model)`
  （默认 `NodeModel::TrueNode`），调用
  `lunar_point_positions(provider, chart.request.jd_tdb, chart.houses,
  node_model)`，生成 6 个日月虚点的中文名、星座/度数、落宫与顺逆速度
  文本；`WesternViewModel` 追加可选 `lunar_points`，`main.cpp` 在本命
  视图初始与每次重建后填充；LAP 新增只读 `state.lunar_points` 与
  `state.lunar_points_list`；不改页面、盘种或布局。验证：app 测试以桩
  provider 独立调用 `lunar_point_positions`，核对 `summary`、6 条虚点
  文本与 `points_text`、非有限 `jd_tdb` 错误；真实 LAP 读取
  `state.lunar_points`（`6 个日月虚点 · 真交点`）与
  `state.lunar_points_list` 6 条（首条 `北交点 双鱼 15°16′ 7宫 逆
  0.24°/日`），启动到读取约 3.3 秒。见
  [ADR-0348](docs/adr/0348-app-lunar-point-view-lap-state.md)。
- **应用高奎林 36 扇区视图及 LAP 语义状态（2026-12-27，已实现）**：
  缺口第 21 域的高奎林 36 扇区（领域 API 由 ADR-0287/ADR-0298 提供）
  仍无应用视图或 LAP。本轮沿用既有做法只做语义接入：新增
  `WesternGauquelinViewModel` 与
  `make_western_gauquelin_view_model(chart)`，调用
  `gauquelin_sector_statistics(chart)`，生成正区/中性区计数摘要、十曜
  扇区/分区/黄经文本与 36 扇区星体数文本；`WesternViewModel` 追加可选
  `gauquelin`，`main.cpp` 在本命视图初始与每次重建后填充；LAP 新增
  只读 `state.gauquelin`、`state.gauquelin_bodies` 与
  `state.gauquelin_sectors`；不改页面、盘种或布局。验证：app 测试以
  桩 provider 的本命盘独立调用 `gauquelin_sector_statistics`，核对
  `summary`、10 条星体扇区文本、36 条扇区计数文本与两个连接字段、
  地点纬度 90° 错误；真实 LAP 读取 `state.gauquelin`（`高奎林 36 扇区
  · 正区 5 · 中性区 5`）、`state.gauquelin_bodies` 10 条（首条 `太阳
  扇区 28 正区 黄经 238.922°`）与 `state.gauquelin_sectors` 36 条（非零
  如 `扇区 16 2 颗`），启动到读取约 3.3 秒。见
  [ADR-0347](docs/adr/0347-app-gauquelin-sector-view-lap-state.md)。
- **应用固定恒星与十二宫宫头入相/出相视图及 LAP 语义状态（2026-12-27，已实现）**：
  缺口第 20 域的固定恒星与十二宫宫头入相/出相（领域 API 由 ADR-0292
  提供）仍无应用视图或 LAP。本轮沿用既有做法只做语义接入：新增
  `WesternFixedStarCuspPhasedAspectViewModel` 与
  `make_western_fixed_star_cusp_phased_aspect_view_model(provider,
  chart, options)`，以默认 `FixedStarCuspPhasedAspectOptions`（默认
  `AspectOrbs` 五项主相位容许度）调用
  `fixed_star_cusp_phased_aspects`，对 60 颗 BSC5 子集恒星与十二宫宫头
  （1..12）求最佳黄经相位与入相/出相判定，生成恒星英文名、相位中文名、
  第N宫、入相/出相/无、实际角距与容许度三位小数；
  `WesternViewModel` 追加可选 `fixed_star_cusp_phased_aspects`，
  `main.cpp` 在本命视图初始与每次重建后填充；LAP 新增只读
  `state.fixed_star_cusp_phased_aspects` 与
  `state.fixed_star_cusp_phased_aspects_list`；不改页面、盘种或布局。
  验证：app 测试以桩 provider 独立调用
  `fixed_star_cusp_phased_aspects`，核对 `summary`、逐条文本与
  `aspects_text`、`conjunction_deg = -1.0` 非法选项错误；真实 LAP 读取
  `state.fixed_star_cusp_phased_aspects`（`60 颗固定恒星 · 12 宫头 ·
  236 条入相出相相位`）与
  `state.fixed_star_cusp_phased_aspects_list` 236 条（首条 `Adhara 冲相
  第6宫 出相 分离 172.979° 容许 7.021°`），启动到读取约 3.22 秒。见
  [ADR-0346](docs/adr/0346-app-fixed-star-cusp-phased-aspect-view-lap-state.md)。
- **应用固定恒星之间入相/出相视图及 LAP 语义状态（2026-12-27，已实现）**：
  缺口第 20 域的固定恒星之间入相/出相（领域 API 由 ADR-0294 提供）仍
  无应用视图或 LAP。本轮沿用既有做法只做语义接入：新增
  `WesternFixedStarPairPhasedAspectViewModel` 与
  `make_western_fixed_star_pair_phased_aspect_view_model(provider,
  jd_tdb, options)`，以默认 `FixedStarPairPhasedAspectOptions`（默认
  `AspectOrbs` 五项主相位容许度）调用 `fixed_star_pair_phased_aspects`，
  对 60 颗 BSC5 子集恒星两两（`first < second`）求最佳黄经相位与入相/
  出相判定，生成两颗恒星英文名、相位中文名、入相/出相/无、实际角距与
  容许度三位小数；`WesternViewModel` 追加可选
  `fixed_star_pair_phased_aspects`，`main.cpp` 在本命视图初始与每次重建
  后以本命 `chart.request.jd_tdb` 填充；LAP 新增只读
  `state.fixed_star_pair_phased_aspects` 与
  `state.fixed_star_pair_phased_aspects_list`；不改页面、盘种或布局。
  验证：app 测试以桩 provider 独立调用
  `fixed_star_pair_phased_aspects`，核对 `summary`、逐条文本与
  `aspects_text`、`conjunction_deg = -1.0` 非法选项错误；真实 LAP
  读取 `state.fixed_star_pair_phased_aspects`（`60 颗固定恒星 · 534 对
  入相出相相位`）与 `state.fixed_star_pair_phased_aspects_list` 534 条
  （首条 `Achernar 拱相 Adhara 出相 分离 125.446° 容许 5.446°`），
  启动到读取约 3.46 秒。见
  [ADR-0345](docs/adr/0345-app-fixed-star-pair-phased-aspect-view-lap-state.md)。
- **应用固定恒星与上升/中天入相/出相视图及 LAP 语义状态（2026-12-27，已实现）**：
  缺口第 20 域的固定恒星与上升/中天入相/出相（领域 API 由 ADR-0289
  提供）仍无应用视图或 LAP。本轮沿用既有做法只做语义接入：新增
  `WesternFixedStarAnglePhasedAspectViewModel` 与
  `make_western_fixed_star_angle_phased_aspect_view_model(provider,
  chart, options)`，以默认 `FixedStarAnglePhasedAspectOptions`（默认
  `AspectOrbs` 五项主相位容许度）调用
  `fixed_star_angle_phased_aspects`，生成恒星英文名、相位中文名、角点
  中文名、入相/出相/无、实际角距与容许度三位小数；
  `WesternViewModel` 追加可选 `fixed_star_angle_phased_aspects`，
  `main.cpp` 在本命视图初始与每次重建后填充；LAP 新增只读
  `state.fixed_star_angle_phased_aspects` 与
  `state.fixed_star_angle_phased_aspects_list`；不改页面、盘种或布局。
  验证：app 测试以桩 provider 独立调用
  `fixed_star_angle_phased_aspects`，核对 `summary`、逐条文本与
  `aspects_text`、`conjunction_deg = -1.0` 非法选项错误；真实 LAP
  读取 `state.fixed_star_angle_phased_aspects`（`60 颗固定恒星 · 2 角点
  · 41 条入相出相相位`）与
  `state.fixed_star_angle_phased_aspects_list` 41 条（首条 `Alcyone
  刑相 上升 入相 分离 87.719° 容许 2.281°`），启动到读取约 3.3 秒。见
  [ADR-0344](docs/adr/0344-app-fixed-star-angle-phased-aspect-view-lap-state.md)。
- **应用固定恒星合相接触视图及 LAP 语义状态（2026-12-27，已实现）**：
  缺口第 20 域的固定恒星合相接触（领域 API 由 ADR-0192 提供）仍无应用
  视图或 LAP。本轮沿用既有做法只做语义接入：新增
  `WesternFixedStarContactViewModel` 与
  `make_western_fixed_star_contact_view_model(provider, chart, options)`，
  以默认 `FixedStarContactOptions`（`orb_deg=1.0`）调用
  `fixed_star_contacts`，生成恒星英文名、合相、锚点中文名与角距三位
  小数；`WesternViewModel` 追加可选 `fixed_star_contacts`，`main.cpp`
  在本命视图初始与每次重建后填充；LAP 新增只读
  `state.fixed_star_contacts` 与 `state.fixed_star_contacts_list`；不改
  页面、盘种或布局。验证：app 测试以桩 provider、`orb_deg=5.0` 独立
  调用 `fixed_star_contacts`，核对 `summary`、逐条文本与 `contacts_text`、
  `orb_deg=-1.0` 非法选项错误；真实 LAP 读取 `state.fixed_star_contacts`
  （`60 颗固定恒星 · 12 锚点 · 容许 1.000° · 5 条合相接触`）与
  `state.fixed_star_contacts_list` 5 条（首条 `Alcyone 合相 天王星 角距
  0.893°`），启动到读取约 3.32 秒。见
  [ADR-0343](docs/adr/0343-app-fixed-star-contact-view-lap-state.md)。
- **应用固定恒星与十曜入相/出相视图及 LAP 语义状态（2026-12-27，已实现）**：
  缺口第 20 域的固定恒星入相/出相（领域 API 由 ADR-0285 提供）仍无
  应用视图或 LAP。本轮沿用既有做法只做语义接入：新增
  `WesternFixedStarPhasedAspectViewModel` 与
  `make_western_fixed_star_phased_aspect_view_model(provider, chart,
  options)`，以默认 `FixedStarPhasedAspectOptions`（默认 `AspectOrbs`
  五项主相位容许度）调用 `fixed_star_phased_aspects`，生成恒星英文名、
  相位中文名、星体中文名、入相/出相/无、实际角距与容许度三位小数；
  `WesternViewModel` 追加可选 `fixed_star_phased_aspects`，`main.cpp`
  在本命视图初始与每次重建后填充；LAP 新增只读
  `state.fixed_star_phased_aspects` 与
  `state.fixed_star_phased_aspects_list`；不改页面、盘种或布局。验证：
  app 测试以桩 provider 独立调用 `fixed_star_phased_aspects`，核对
  `summary`、逐条文本与 `aspects_text`、`conjunction_deg = -1.0` 非法
  选项错误；真实 LAP 读取 `state.fixed_star_phased_aspects`（`60 颗固定
  恒星 · 10 星体 · 188 条入相出相相位`）与
  `state.fixed_star_phased_aspects_list` 188 条（首条 `Achernar 拱相
  金星 出相 分离 118.054° 容许 1.946°`），启动到读取约 3.1 秒。见
  [ADR-0342](docs/adr/0342-app-fixed-star-phased-aspect-view-lap-state.md)。
- **应用固定恒星黄经相位视图及 LAP 语义状态（2026-12-27，已实现）**：
  缺口第 20 域的固定恒星黄经相位（领域 API 由 ADR-0207 提供）仍无应用
  视图或 LAP。本轮沿用既有做法只做语义接入：新增
  `WesternFixedStarAspectViewModel` 与
  `make_western_fixed_star_aspect_view_model(provider, chart, options)`，
  以默认 `FixedStarAspectOptions`（默认 `AspectOrbs` 五项主相位容许度）
  调用 `fixed_star_aspects`，生成英文恒星名、相位中文名、锚点中文名、
  实际角距与容许度三位小数；`WesternViewModel` 追加可选
  `fixed_star_aspects`，`main.cpp` 在本命视图初始与每次重建后填充；
  LAP 新增只读 `state.fixed_star_aspects` 与
  `state.fixed_star_aspects_list`；不改页面、盘种或布局。验证：app
  测试以桩 provider 独立调用 `fixed_star_aspects`，核对 `summary`、
  逐条文本与 `aspects_text`、`conjunction_deg = -1.0` 非法选项错误；
  真实 LAP 读取 `state.fixed_star_aspects`（`60 颗固定恒星 · 12 锚点 ·
  229 条黄经相位`）与 `state.fixed_star_aspects_list` 229 条（首条
  `Achernar 拱相 金星 分离 118.054° 容许 1.946°`），启动到读取约 3.4
  秒。见
  [ADR-0341](docs/adr/0341-app-fixed-star-aspect-view-lap-state.md)。
- **应用固定恒星偕日合视图及 LAP 语义状态（2026-12-27，已实现）**：
  缺口第 22 域的固定恒星偕日合（领域 API 由 ADR-0284 提供）仍未接入
  应用或 LAP。本轮沿用既有做法只做语义接入：新增
  `WesternHeliacalConjunctionViewModel` 与
  `make_western_heliacal_conjunction_view_model(provider, start_jd_tdb,
  end_jd_tdb)`，对 60 颗 BSC5 子集恒星调用 `heliacal_conjunctions`（1 天
  采样与过零二分），事件文本为 `恒星英文名 偕日合 UT1 时刻 黄经 …°`；
  `WesternViewModel` 追加可选 `heliacal_conjunctions`，`main.cpp` 在本命
  视图初始与每次重建后以本命时刻前后各 15 天（30 天窗口）填充；LAP
  新增只读 `state.heliacal_conjunctions` 与
  `state.heliacal_conjunctions_list`；不改页面、盘种或布局。验证：app
  测试以桩 provider 在 30 天窗口独立调用 60 颗恒星的
  `heliacal_conjunctions`，核对 `summary`、逐条事件文本与 `events_text`、
  空区间错误；真实 LAP 读取 `state.heliacal_conjunctions`（`窗口
  2025-11-05 23:58:51–2025-12-05 23:58:51 UT1 · 60 颗固定恒星 · 2 次
  偕日合`）与 `state.heliacal_conjunctions_list` 2 条（`Antares 偕日合
  2025-12-02 01:34:07 UT1 黄经 250.119° · Zubeneschamali 偕日合
  2025-11-11 21:02:59 UT1 黄经 229.728°`），真实星历下启动到读取约
  3.43 秒。见
  [ADR-0340](docs/adr/0340-app-heliacal-conjunction-view-lap-state.md)。
- **应用固定恒星每日升落与中天视图及 LAP 语义状态（2026-12-27，已实现）**：
  缺口第 22 域的固定恒星每日升落/中天（领域 API 由 ADR-0206 提供）仍
  未接入应用或 LAP。本轮沿用既有做法只做语义接入：新增
  `WesternFixedStarRiseSetViewModel` 与
  `make_western_fixed_star_rise_set_view_model(provider, start_jd_tdb,
  end_jd_tdb, location, options)`，对 60 颗 BSC5 子集恒星调用
  `fixed_star_rise_set_events`（默认 `RiseSetOptions{}`：恒星阈值
  -0.5667°），事件名映射为升起/落下/上中天/下中天，时间经
  `ut1_jd_from_tdb`/`civil_from_ut1_jd` 转为 UT1 民用时文本；
  `WesternViewModel` 追加可选 `fixed_star_rise_set`，`main.cpp` 在本命
  视图初始与每次重建后以本命时刻前后各 0.5 天（1 天窗口）与本命地点
  填充；LAP 新增只读 `state.fixed_star_rise_set` 与
  `state.fixed_star_rise_set_list`；不改页面、盘种或布局。验证：app
  测试以桩 provider 在 1 天窗口独立调用全部 60 颗恒星的
  `fixed_star_rise_set_events`，核对 `summary`、逐条事件文本与
  `events_text`、空区间错误；真实 LAP 读取 `state.fixed_star_rise_set`
  （`地点 纬度 0.000° 经度 0.000° · 窗口 2025-11-20 11:58:51–2025-11-21
  11:58:51 UT1 · 60 颗固定恒星 · 240 条升落中天事件`）与
  `state.fixed_star_rise_set_list` 240 条（首条 `Achernar 升起
  2025-11-20 15:34:56 UT1`），真实星历下启动到读取约 3.08 秒。见
  [ADR-0339](docs/adr/0339-app-fixed-star-rise-set-view-lap-state.md)。
- **应用星体升落与中天视图及 LAP 语义状态（2026-12-27，已实现）**：
  缺口第 22 域的星体升落与中天（领域 API 由 ADR-0174 提供）仍未接入
  应用或 LAP。本轮沿用既有做法只做语义接入：新增
  `WesternRiseSetViewModel` 与 `make_western_rise_set_view_model(provider,
  start_jd_tdb, end_jd_tdb, location, options)`，对 `kBodyOrder` 十曜
  逐个调用 `rise_set_events`（默认 `RiseSetOptions{}`，按星体采用公开
  阈值），事件名映射为升起/落下/上中天/下中天，时间经
  `ut1_jd_from_tdb`/`civil_from_ut1_jd` 转为 UT1 民用时文本；
  `WesternViewModel` 追加可选 `rise_set`，`main.cpp` 在本命视图初始与
  每次重建后以本命时刻前后各 0.5 天（1 天窗口）与本命地点填充；LAP
  新增只读 `state.rise_set` 与 `state.rise_set_list`；不改页面、盘种或
  布局。验证：app 测试以桩 provider 在 1 天窗口、覆盖阈值 -0.5667°
  （避免桩 provider 距离并非真实值的月球默认阈值）独立调用
  `rise_set_events`，核对 `summary`、逐条事件文本与 `events_text`、
  空区间错误；真实 LAP 读取
  `state.rise_set`（`地点 纬度 0.000° 经度 0.000° · 窗口 2025-11-20
  11:58:51–2025-11-21 11:58:51 UT1 · 10 星体 · 39 条升落中天事件`）与
  `state.rise_set_list` 39 条（首条 `太阳 落下 2025-11-20 17:49:17 UT1`）。
  见 [ADR-0338](docs/adr/0338-app-rise-set-view-lap-state.md)。
- **应用月相时刻视图与 LAP 语义状态（2026-12-27，已实现）**：
  缺口第 22 域的月相时刻（领域 API 由 ADR-0173 提供）仍未接入应用或
  LAP。本轮沿用既有做法只做语义接入：新增 `WesternLunarPhaseViewModel`
  与 `make_western_lunar_phase_view_model(provider, start_jd_tdb,
  end_jd_tdb)`，调用 `lunar_phase_times`，时间经 `ut1_jd_from_tdb`/
  `civil_from_ut1_jd` 转为 UT1 民用时文本；`WesternViewModel` 追加可选
  `lunar_phases`，`main.cpp` 在本命视图初始与每次重建后以本命时刻前后
  各 15 天（30 天窗口）填充；LAP 新增只读 `state.lunar_phases` 与
  `state.lunar_phases_list`；不改页面、盘种或布局。验证：app 测试以桩
  provider 核对 30 天窗口逐条文本/`phases_text`/`summary` 与领域
  `lunar_phase_times` 独立拼装一致、空区间错误；真实 LAP 读取
  `state.lunar_phases`（`窗口 2025-11-05 23:58:51–2025-12-05 23:58:51 UT1 · 4 条月相时刻`）
  与 `state.lunar_phases_list`（`下弦 2025-11-12 05:28:09 UT1 · 新月
  2025-11-20 06:47:16 UT1 · 上弦 2025-11-28 06:58:48 UT1 · 满月
  2025-12-04 23:14:05 UT1`）。见
  [ADR-0337](docs/adr/0337-app-lunar-phase-view-lap-state.md)。
- **应用太阳出没与 24 行星时视图及 LAP 语义状态（2026-12-27，已实现）**：
  缺口第 22 域“行星时/升落”的太阳出没与 24 行星时（领域 API 由
  ADR-0172 提供）仍未接入应用或 LAP。本轮沿用既有做法只做语义接入：
  新增 `WesternPlanetaryHoursViewModel` 与
  `make_western_planetary_hours_view_model(provider, target_jd_tdb,
  location, options)`，以默认 `SolarTimesOptions`（日出/日落高度
  -0.8333°）调用 `solar_day_times`，按日出时刻 UT1 民用日期确定星期
  （未接入时区/DST），再调用 `planetary_hours`，生成摘要与 24 条行星时
  文本；`WesternViewModel` 追加可选 `planetary_hours`，`main.cpp` 在本命
  视图初始与每次重建后以本命 TDB/地点填充；LAP 新增只读
  `state.planetary_hours` 与 `state.planetary_hours_list`；不改页面、
  盘种或布局。验证：app 测试以桩 provider 独立调用 `solar_day_times`
  与 `planetary_hours`，核对摘要/24 条逐条文本/`hours_text` 与极区
  错误；真实 LAP 读取 24 条行星时（摘要 `地点 纬度 0.000° 经度
  0.000° · 日出 2025-11-20 05:42:04 UT1 · 日落 2025-11-20 17:49:17 UT1
  · 下一次日出 2025-11-21 05:42:19 UT1 · 上中天 2025-11-20 11:45:40 UT1
  · 星期四 日主 木星 · 当前 第19时 夜 水星`，首条 `第01时 昼 木星
  2025-11-20 05:42:04–2025-11-20 06:42:40 UT1`）。见
  [ADR-0336](docs/adr/0336-app-planetary-hours-view-lap-state.md)。
- **应用 ACG 本地成角时间窗视图与 LAP 语义状态（2026-12-27，已实现）**：
  缺口第 23 域 ACG 的本地成角时间窗（领域 API 由 ADR-0299 提供）仍未
  接入应用或 LAP。本轮沿用既有做法只做语义接入：新增
  `WesternAcgTimingViewModel` 与
  `make_western_acg_timing_view_model(provider, location, start_jd_tdb,
  end_jd_tdb, options)`，以默认 `AstrocartographyTimingOptions`
  （`orb_deg=1.0`、`scan_step_days=0.02`）调用
  `astrocartography_time_windows`，生成 `summary` 与窗口文本；时间经
  `ut1_jd_from_tdb`/`civil_from_ut1_jd` 转为 UT1 民用时；
  `WesternViewModel` 追加可选 `acg_timing`，`main.cpp` 在本命视图初始与
  每次重建后以本命地点、本命时刻前后 0.5 天（1 天窗口）填充；LAP 新增
  只读 `state.acg_timing` 与 `state.acg_timing_windows`；不改页面、盘种
  或布局。验证：app 测试以桩 provider 核对 1 天窗口逐条文本/
  `windows_text`/`summary` 与领域 `astrocartography_time_windows` 独立
  拼装一致、空区间错误；真实 LAP 读取 `state.acg_timing`
  （`地点 纬度 0.000° 经度 0.000° · 窗口 2025-11-20 11:58:51–2025-11-21 11:58:51 UT1 · 容许度 1.000° · 扫描步长 0.020 天 · 39 条`）
  与 `state.acg_timing_windows` 39 条（首条 `太阳 下降 精确 2025-11-20
  17:45:44 UT1 窗口 2025-11-20 17:41:29–2025-11-20 17:49:59 UT1`）。见
  [ADR-0335](docs/adr/0335-app-acg-timing-view-lap-state.md)。
- **应用 ACG 地图投影视图与 LAP 语义状态（2026-12-27，已实现）**：
  缺口第 23 域 ACG 的地图投影（领域 API 由 ADR-0257 提供）仍未接入应用
  或 LAP。本轮沿用既有做法只做语义接入：新增 `WesternAcgMapViewModel`
  与 `make_western_acg_map_view_model(chart, places, projection,
  viewport)`，调用 `astrocartography` 的 40 条线并以默认等距圆柱与默认
  `MapViewport{}` 调用 `project_map_path`/`project_map_point`，生成
  `summary`、40 条线文本与地点投影文本；`WesternViewModel` 追加可选
  `acg_map`，`main.cpp` 在本命视图初始与每次重建后填充；LAP 新增只读
  `state.acg_map`/`state.acg_map_lines`/`state.acg_map_locations`；
  不改页面、盘种或布局。验证：app 测试核对默认等距 40 条逐条文本/
  `lines_text`/`summary`/地点投影、墨卡托首条与摘要、空地点、非法视口
  错误；真实 LAP 读取摘要
  `等距圆柱 · 视口 经度 -180.000°–180.000° 纬度 -80.000°–80.000° · 40 条线 · 1 个地点`、
  40 条线（首条 `太阳 中天 179 点 起点 (0.9901, 1.0562) 终点 (0.9901,
  -0.0563)`）与地点投影 `(0.5000, 0.5000)`。见
  [ADR-0334](docs/adr/0334-app-acg-map-projection-view-lap-state.md)。
- **应用 Parans 纬度带与出生地筛选视图及 LAP 语义状态（2026-12-27，已实现）**：
  缺口第 23 域 ACG 的纬度带与出生地筛选（领域 API 由 ADR-0261/0263 提供）
  仍未接入应用或 LAP。本轮沿用 ADR-0319 至 ADR-0332 的做法只做语义接入：
  新增 `WesternParanLatitudeViewModel` 与
  `make_western_paran_latitude_view_model(chart, places, options)`，以默认
  `ParanLatitudeProximityOptions`（纬度带上限 89°、地点容差 1°）调用
  `paran_latitude_bands` 与 `paran_latitude_proximities`，生成 270 条
  与经度无关的纬度带文本与本命地点匹配文本；`WesternViewModel` 追加可选
  `paran_latitude`，`main.cpp` 在本命视图初始与每次重建后填充；LAP 新增
  只读 `state.paran_latitude_bands` 与 `state.paran_latitude_proximities`；
  不改页面、盘种或布局。验证：app 测试核对 270 条纬度带逐条文本/
  `bands_text`、默认容差下空匹配、`orb_deg=90°` 全 270 条匹配文本、
  空地点列表与非法纬度上限错误；真实 LAP 读取
  `state.paran_latitude_bands` 270 条（首条 `土星 天底 × 海王星 下降
  纬度 -88.544°`）与空的 `state.paran_latitude_proximities`（0°/0°、
  默认 1° 容差内无匹配）。见
  [ADR-0333](docs/adr/0333-app-paran-latitude-view-lap-state.md)。
- **应用 Parans 视图与 LAP 语义状态（2026-12-27，已实现）**：
  缺口第 23 域 ACG 的 Parans（领域 API 由 ADR-0214 提供）仍未接入
  应用或 LAP。本轮沿用 ADR-0319 至 ADR-0331 的做法只做语义接入：新增
  `WesternParanViewModel` 与
  `make_western_paran_view_model(chart, options)`，以默认 `ParanOptions`
  （纬度上限 89°）调用 `parans`，按领域顺序生成十曜地平角×子午角与
  地平角×地平角交点文本（`太阳 上升 × 月亮 中天 纬度 -12.345° 经度
  67.890°`）与 `parans_text`（默认最多 270 条）；`WesternViewModel`
  追加可选 `parans`，`main.cpp` 在本命视图初始与每次重建后填充；LAP
  新增只读 `state.parans`；不改页面、盘种或布局。验证：app 测试核对
  逐条文本/`parans_text` 与领域结果一致、非法纬度上限错误；真实 LAP
  读取 `state.parans` 270 条（首条 `土星 天底 × 海王星 下降 纬度
  -88.544° 经度 116.303°`、`金星 中天 × 海王星 上升 纬度 -87.930°
  经度 165.219°`）；三套构建零告警、CTest 19/19、20/20、20/20、LAP
  通过、文档链接 4694 个、0 缺失。见
  [ADR-0332](docs/adr/0332-app-parans-view-lap-state.md)。
- **应用地方空间线视图与 LAP 语义状态（2026-12-27，已实现）**：
  缺口第 23 域 ACG 的地方空间线（领域 API 由 ADR-0213 提供）仍未接入
  应用或 LAP。本轮沿用 ADR-0319 至 ADR-0330 的做法只做语义接入：新增
  `WesternLocalSpaceViewModel` 与
  `make_western_local_space_view_model(chart, options)`，以默认
  `LocalSpaceOptions`（整圈 360°、步长 1°）调用 `local_space_lines`，
  生成十曜出生地方位角/高度与采样数文本（`太阳 方位 170.298° 高度
  -69.781° 采样 361`）与 `lines_text`；`WesternViewModel` 追加可选
  `local_space`，`main.cpp` 在本命视图初始与每次重建后填充；LAP 新增
  只读 `state.local_space_lines`；不改页面、盘种或布局。验证：app 测试
  核对 10 条逐条/汇总与领域结果一致、出生纬度 90° 错误；真实 LAP 读取
  10 条（开头 `太阳 方位 170.298° 高度 -69.781° 采样 361`、`月亮 方位
  187.387° 高度 -63.462° 采样 361`）；三套构建零告警、CTest 19/19、
  20/20、20/20、LAP 通过、文档链接无缺失。见
  [ADR-0331](docs/adr/0331-app-local-space-view-lap-state.md)。
- **应用固定恒星视位置视图与 LAP 语义状态（2026-12-27，已实现）**：
  缺口第 20 域恒星记“尚未接入盘面、恒星环或 LAP”。本轮沿用
  ADR-0319 至 ADR-0329 的做法只做语义接入：新增
  `WesternFixedStarViewModel` 与
  `make_western_fixed_star_view_model(provider, chart, options)`，以默认
  `FixedStarPositionOptions` 对 60 颗 BSC5 子集恒星调用
  `fixed_star_position`，生成英文常用名与日期真黄道/真赤道视位置文本
  与 `60 颗固定恒星：…` 汇总；`WesternViewModel` 追加可选
  `fixed_stars`，`main.cpp` 在本命视图初始与每次重建后填充；LAP 新增
  只读 `state.fixed_stars`；不改页面、盘种或布局。验证：app 测试核对
  60 颗逐条文本/汇总与非有限时刻错误；真实 LAP 读取 60 颗（如
  `Achernar 黄经 345.683° 黄纬 -59.384° 赤经 24.681° 赤纬 -57.107°`、
  `Acubens 黄经 134.006° 黄纬 -5.078° 赤经 134.978° 赤纬 11.757°`）；
  三套构建零告警、CTest 19/19、20/20、20/20、LAP 通过、文档链接无缺失。
  见 [ADR-0330](docs/adr/0330-app-fixed-star-position-view-lap-state.md)。
- **应用 ACG 视图与 LAP 语义状态（2026-12-27，已实现）**：
  缺口第 23 域 ACG 记“未接入盘面或 LAP”。本轮沿用 ADR-0319/ADR-0328
  的做法只做语义接入：新增 `WesternAcgViewModel`、
  `WesternAcgProximityViewModel` 与
  `make_western_acg_view_model(chart, places, options)`，以默认
  `AstrocartographyOptions` 调用 `astrocartography` 与
  `astrocartography_proximities`，生成 40 条线文本与本命地点最近线
  文本；`WesternViewModel` 追加可选 `acg`，`main.cpp` 在本命视图初始与
  每次重建后以本命地点填充；LAP 新增只读 `state.acg_lines` 与
  `state.acg_proximities`；不改页面、盘种或布局。验证：app 测试核对
  40 条线逐条文本/汇总、地点最近线字段/文本、空地点列表（仍 40 条线）
  与非有限黄经错误；真实 LAP 读取 40 条线（如 `太阳 中天 经度
  176.448° · 月亮 中天 经度 -176.326° · …`）与本命地点最近线（默认
  0°/0° 得 `地点 纬度 0.000° 经度 0.000° · 最近 天王星 中天 · 距离
  2.938° · 最近点 纬度 0.000° 经度 -2.938°`）；三套构建零告警、CTest
  19/19、20/20、20/20、LAP 通过、文档链接无缺失。见
  [ADR-0329](docs/adr/0329-app-acg-view-lap-state.md)。
- **应用相位格局视图与 LAP 语义状态（2026-12-27，已实现）**：
  缺口第 19 域记“格局未接入盘面或 LAP”。本轮沿用 ADR-0319 的做法只做
  语义接入：`app/src/western_view_model.hpp/.cpp` 新增
  `WesternAspectPatternViewModel` 与
  `make_western_aspect_pattern_view_model(chart, options)`，以默认
  `AspectPatternOptions` 调用 `aspect_patterns` 按领域顺序生成每条格局
  文本（`格局名 [（共同星座）] 成员…`）与汇总 `N 条相位格局：…`（无格局
  `无相位格局`）；`WesternViewModel` 追加可选 `aspect_patterns`，
  `main.cpp` 在本命视图初始与每次重建后填充，`state.aspect_patterns`
  为只读 LAP 状态；不改页面、盘种或布局。验证：app 测试核对默认与
  `include_huber_patterns=true` 选项、36° 间隔样例与非有限黄经错误，
  文本/汇总与领域结果独立拼装一致；真实 LAP 读取 26 条格局（如
  `大三角 太阳、木星、土星`、`星群（天蝎） 太阳、水星、金星`、`楔形
  太阳、天王星、木星`）；三套构建零告警、CTest 19/19、20/20、20/20、
  LAP 通过、文档链接无缺失。见
  [ADR-0328](docs/adr/0328-app-aspect-pattern-view-lap-state.md)。
- **应用主限方向汇总加入扩展中点（2026-12-27，已实现）**：
  缺口第 24 域扩展中点领域 API 已由 ADR-0321 提供，但应用主限方向汇总
  （ADR-0319）仍为 11 族。本轮在
  `make_western_primary_directions_view_model` 的“中点”之后追加调用
  `primary_directions_to_extended_midpoints(chart, options)`，压入第 12
  行“扩展中点”，复用 `row_value` 汇总条数与直接弧范围（固定 3420 条）；
  `rows` 固定 12 行，既有 11 族顺序/文本与
  `state.primary_angle_directions` 不变；`state.primary_directions` 末段
  追加 `扩展中点 3420 条 · 直接弧 0.002°–87.062°`；不改页面、盘种或
  视觉。验证：app 测试核对 12 条标签、固定条数与扩展中点同领域（3420
  条）、四角文本与上升非有限报错；真实 LAP 读取 12 族（含扩展中点）与
  四角文本；三套构建零告警、CTest 19/19、20/20、20/20、LAP 通过、文档
  链接无缺失。见
  [ADR-0327](docs/adr/0327-app-primary-direction-summary-extended-midpoints.md)。
- **应用中世纪小限视图与 LAP 语义状态（2026-12-27，已实现）**：
  缺口第 16 域记“中世纪小限未接入盘面或 LAP”。本轮沿用 ADR-0322 至
  ADR-0325 的做法只做语义接入：`app/src/western_view_model.hpp/.cpp`
  新增 `WesternMedievalProfectionViewModel` 与
  `make_western_medieval_profection_view_model`，以默认
  `MedievalProfectionOptions`（365.2422 天/年、从本命上升完整度数起、
  顺行）调用 `medieval_profection_at`，摘要为“目标 N.NNN 岁 · 推进
  星座度数（累计位移） · 年主 星座 守护星”；`ShellViews` 追加
  `medieval_profection`，`main.cpp` 在初始与每次输入重建时构建（目标
  时刻复用共享 `input.target_time`，留空取星盘时刻），目标早于本命/
  失败时视图为空；LAP 新增只读 `state.medieval_profection`；不改页面、
  盘种或布局。验证：app 测试核对出生、1 年（位移 30°）、2.5 年（75°）、
  30 年（900°）的字段/年主/摘要与领域独立拼装一致，Converse（−30°）
  与显式起点、目标早于本命/非有限目标/`year_days=0`/缺有限上升错误；
  真实 LAP 初始读得 `目标 0.000 岁 · 推进 狮子 28°04′（0.000°） · 年主 狮子 太阳`，
  注入 `2027-06-01T12:00:00` 后为
  `目标 1.526 岁 · 推进 天秤 13°52′（45.792°） · 年主 处女 水星`；
  三套构建零告警、CTest 19/19、20/20、20/20、LAP 通过、文档链接无缺失。
  见 [ADR-0326](docs/adr/0326-app-medieval-profection-view-lap-state.md)。
- **应用希腊十年视图与 LAP 语义状态（2026-12-27，已实现）**：
  缺口第 15 域记“希腊十年未接入盘面或 LAP”。本轮沿用 ADR-0322 至
  ADR-0324 的做法只做语义接入：`app/src/western_view_model.hpp/.cpp`
  新增 `WesternDecennialsLevel`、`WesternDecennialsViewModel` 与
  `make_western_decennials_view_model`，以固定 75.25 年（903 个月、7 个
  L1 主周期一完整轮）调用 `decennials`，按左闭右开求目标命中 L1..L4 链
  与 7 个 L1 主周期，摘要用“目标 N.NNN 年 · 昼/夜生 · 起运 主宰（规则）
  · L层 主宰 起–止 年”；`ShellViews` 追加 `decennials`，`main.cpp` 在
  初始与每次输入重建时构建（目标时刻复用共享 `input.target_time`，留空
  取星盘时刻），目标早于本命/达到 75.25 年跨度末端/失败时视图为空；LAP
  新增只读 `state.decennials` 与 `state.decennials_periods`；不改页面、
  盘种或布局。验证：app 测试核对出生（current/summary/7 个 L1 与领域
  独立遍历/拼装一致）、1 年、75 年、75.25 年/早于本命/非有限目标错误、
  `max_level=4` 当前链达 L4、`first_ruler=Saturn` 有效规则显式主星与
  摘要、`DayCycle` 细分回显、非法 `max_level=5` 与土星黄经非有限错误；
  真实 LAP 初始读得
  `目标 0.000 年 · 夜生 · 起运 月亮（宗派光体） · L1 月亮 0.000–10.750 年 · L2 月亮 0.000–2.083 年`
  （7 个 L1 表为月亮 0–10.750 年 … 太阳 64.500–75.250 年），注入
  `2027-06-01T12:00:00` 后为
  `目标 1.549 年 · 夜生 · 起运 月亮（宗派光体） · L1 月亮 0.000–10.750 年 · L2 月亮 0.000–2.083 年`；
  三套构建零告警、CTest 19/19、20/20、20/20、LAP 通过、文档链接无缺失。
  见 [ADR-0325](docs/adr/0325-app-decennials-view-lap-state.md)。
- **应用黄道释放视图与 LAP 语义状态（2026-12-27，已实现）**：
  缺口第 14 域记“黄道释放未接入盘面或 LAP”。本轮沿用 ADR-0322/0323
  的做法只做语义接入：`app/src/western_view_model.hpp/.cpp` 新增
  `WesternZodiacalReleasingLevel`、
  `WesternZodiacalReleasingViewModel` 与
  `make_western_zodiacal_releasing_view_model`，以固定 211 年（一完整
  L1 循环）调用 `zodiacal_releasing_from_chart`（默认福点、精神点可选），
  按左闭右开求目标命中的 L1..L4 链与前 12 个 L1（含 LB/角宫/峰值字段），
  摘要用“目标 N.NNN 年 · 起运 lot 星座 · L层 … 年（标记）”；`ShellViews`
  追加 `zodiacal_releasing`，`main.cpp` 在初始与每次输入重建时构建
  （目标时刻复用共享 `input.target_time`，留空取星盘时刻），目标早于
  本命/达到 211 年跨度末端/失败时视图为空；LAP 新增只读
  `state.zodiacal_releasing` 与 `state.zodiacal_releasing_periods`；
  不改页面、盘种或布局。验证：app 测试核对出生（current/summary/12 个
  L1 与领域独立遍历/拼装一致）、1 年、210 年、211 年/早于本命/非有限
  目标错误、Spirit 与 `max_level=3`、非法 `max_level` 与非有限太阳
  错误；真实 LAP 初始读得
  `目标 0.000 年 · 起运 福点 狮子 · L1 狮子 太阳 0.000–19.000 年（主峰） · L2 狮子 太阳 0.000–1.583 年（主峰）`，
  注入 `2027-06-01T12:00:00` 后为
  `目标 1.549 年 · 起运 福点 狮子 · L1 狮子 太阳 0.000–19.000 年（主峰） · L2 狮子 太阳 0.000–1.583 年（主峰）`；
  三套构建零告警、CTest 19/19、20/20、20/20、LAP 通过、文档链接无缺失。
  见 [ADR-0324](docs/adr/0324-app-zodiacal-releasing-view-lap-state.md)。
- **应用小限视图与 LAP 语义状态（2026-12-27，已实现）**：
  缺口第 12 域记“小限未接入盘面或 LAP”。本轮沿用 ADR-0322 的做法只做
  语义接入：`app/src/western_view_model.hpp/.cpp` 新增
  `WesternProfectionViewModel` 与 `make_western_profection_view_model`，
  以默认 `ProfectionOptions`（十二等分、顺行、365.2422 天/年）调用
  `profection_at` 求目标时刻年度/月度/日度/时度小限摘要与 12 年表
  （每年取中点调用 `profection_at`）；`ShellViews` 追加 `profection`，
  `main.cpp` 在初始视图与每次输入重建时构建（目标时刻复用共享
  `input.target_time`，留空取星盘时刻），目标早于本命/计算失败时视图
  为空；LAP 新增只读 `state.profection` 与 `state.profection_years`；
  不改页面、盘种或布局。验证：app 测试核对出生（四层第1宫与摘要、
  12 年表逐项独立拼装）、1 岁（年度第2宫）、12/13 年周期、十三等分+
  逆行的字段一致、早于本命/零年长/非有限上升错误；真实 LAP 初始读得
  `目标 0.000 岁 · 年度 第1宫 狮子 太阳 · 月度 第1宫 狮子 太阳 · 日度 第1宫 狮子 太阳 · 时度 第1宫 狮子 太阳`，
  注入 `2027-06-01T12:00:00` 后为
  `目标 1.526 岁 · 年度 第2宫 处女 水星 · 月度 第8宫 双鱼 木星 · 日度 第11宫 双子 水星 · 时度 第8宫 双鱼 木星`；
  三套构建零告警、CTest 19/19、20/20、20/20、LAP 通过、文档链接无缺失。
  见 [ADR-0323](docs/adr/0323-app-profection-view-lap-state.md)。
- **应用法达视图与 LAP 语义状态（2026-12-27，已实现）**：
  缺口第 11 域记“法达未接入盘面或 LAP”。本轮按“界面视觉细节需人工
  配合”的约束只做语义接入：`app/src/western_view_model.hpp/.cpp` 新增
  `WesternFirdariaViewModel` 与 `make_western_firdaria_view_model`，以
  默认 `FirdariaOptions` 求目标时刻主/子周期与 9 个主周期表，摘要含
  目标年龄三位小数、昼夜、主周期与子周期区间（`max_level` 3/4 时追加
  第三层/第四层）；`ShellViews` 追加 `firdaria`，`main.cpp` 在初始视图
  与每次输入重建时构建（初始与目标留空用星盘时刻，目标时刻复用共享
  `input.target_time`），目标早于本命/超出默认周期表或计算失败时视图
  为空；LAP 新增只读 `state.firdaria` 与 `state.firdaria_periods`；不改
  页面、盘种或布局。验证：app 测试核对出生（年龄 0）、1 岁、71 岁北
  交点主周期无子周期、越界与非法 `max_level`、`max_level=4` 四层摘要；
  真实 LAP 初始读得
  `目标 0.000 岁 · 夜生 · 主周期 月亮 0.000–9.000 岁 · 子周期 月亮 0.000–1.286 岁`，
  注入 `2027-06-01T12:00:00` 后更新为
  `目标 1.526 岁 · 夜生 · 主周期 月亮 0.000–9.000 岁 · 子周期 土星 1.286–2.571 岁`；
  三套构建零告警、CTest 19/19、20/20、20/20、LAP 通过、文档链接无缺失。
  见 [ADR-0322](docs/adr/0322-app-firdaria-view-lap-state.md)。
- **西洋主限十曜至扩展中点（2026-12-27，已实现）**：
  缺口第 24 域仍记“扩展中点等方向点未做”。本轮沿用 ADR-0318 的构造，
  新增 `PrimaryDirectionExtendedMidpoint`、
  `PrimaryDirectionExtendedMidpointSet` 与
  `primary_directions_to_extended_midpoints`：方向点取
  `chart_midpoints_extended` 的 19 锚点 171 对中点（含七个赫尔墨斯点）
  的 direct/opposite（黄纬 0），十曜按 frame 取实际黄纬（InMundo）或
  0（InZodiaco）；按非角宫头 Placidus 比例半日弧，结果按星体→扩展
  中点对→极点排列，固定 3420 条；校验继承 `primary_directions` 与
  `chart_midpoints_extended`（七赫尔墨斯点前提），`InZodiaco` 的太阳
  黄纬仍须有限。验证：桩盘以扩展表逐条独立重算 3420 条正逆弧/年数/
  TDB，`InZodiaco` 非太阳黄纬 NaN 按 0 重算、`InMundo` 报错，覆盖
  上升/宫头非有限、零速率、缺曜、`InZodiaco` 太阳黄纬非有限；真实
  DE440s 独立重算 3420 条与 `InZodiaco`；三套构建零告警、CTest
  19/19、20/20、20/20、LAP 通过、文档链接无缺失。见
  [ADR-0321](docs/adr/0321-western-primary-direction-extended-midpoints.md)。
- **西洋法达第四层细分（2026-12-27，已实现）**：
  缺口第 11 域仍记“第四层及以上未实现”；本仓库按 ADR-0260 的递归约定
  再推进一层：`FirdariaOptions::max_level` 接受 1..4（非法报
  `firdaria max_level must be in 1..4`），`FirdariaMoment::subsubsubperiod`
  保存第四层命中段，`firdaria_periods` 的既有 `append_children` 递归
  生成 L4 的 `children`，`firdaria_at` 在命中 L3 后继续遍历其 `children`。
  第四层规则沿用父层：`Equal` 从 L3 主星起沿迦勒底顺序七等分，
  `AbProportional` 从 L3 主星起沿本命九位主序列、按各参与者法达年数/75
  的比例分成九段，末段对齐父 L3 终点；节点 L3 同规则。验证：桩盘对
  Equal/AB/节点开启的 `max_level=4` 周期表独立重算每个 L4 段（统治者、
  起止年龄/TDB、末段对齐、L4 无更深 `children`），`firdaria_at` 在 L4
  段起点核对三级统治者，`max_level=5` 报错；真实 DE440s 盘核对 Equal
  L4 结构、逐段重算与查询；三套构建零告警、CTest 19/19、20/20、20/20、
  LAP 通过、文档链接无缺失。见
  [ADR-0320](docs/adr/0320-western-firdaria-fourth-level.md)。
- **应用主限方向汇总与 LAP 语义状态（2026-12-27，已实现）**：
  缺口第 24 域主限领域 API 已覆盖至 ADR-0318，但应用没有主限语义状态。
  本轮按“界面视觉细节需人工配合”的约束只做语义接入：
  `make_western_primary_directions_view_model` 调用十一个主限方向 API，
  汇总每族条数与直接弧 min/max 并另存四角方向 40 条文本；
  `WesternViewModel::primary_directions` 在主程序本命视图初始与重建后
  填充；LAP 新增只读 `state.primary_directions`、
  `state.primary_angle_directions`；不改页面、盘种或布局。验证：app 测试
  核对 11 条族、固定条数、黄道平行/恒星条数（桩 provider 增加圆形地球
  轨道与原点太阳 `barycentric_state`）、四角文本与上升非有限报错；真实
  LAP 读取得 11 族汇总（如 `角度 40 条 · 直接弧 3.674°–357.062°`、
  `恒星 600 条`、`中点 1320 条`）与四角文本；三套构建零告警、CTest
  19/19、20/20、20/20、LAP 通过、文档链接无缺失。见
  [ADR-0319](docs/adr/0319-app-primary-direction-summary-lap-state.md)。
- **西洋主限十曜至本命中点（2026-12-27，已实现）**：
  缺口第 24 域仍记“其他方向点（中点等）未做”。独立中点表已由
  ADR-0160 提供 66 对中点及 direct/opposite 两极点，本轮把它们作为主限
  方向点接入：两极点黄纬视为 0，沿用非角宫头的 Placidus 比例半日弧
  公式（ADR-0310）与 ADR-0314 的接入方式，按星体→中点对→direct/
  opposite 排列，固定 1320 条；校验继承 `primary_directions` 与
  `chart_midpoints`。验证：桩盘（40°N/30°E、GAST 100°、`Angles{100°,10°}`、
  30° 等宫）与真实 DE440s 独立重算 1320 条（两套 `frame`、`InMundo`
  黄纬 NaN 报错、上升/宫头非有限、零速率与缺曜）；三套构建零告警、
  CTest 19/19、20/20、20/20、LAP 通过、文档链接无缺失。见
  [ADR-0318](docs/adr/0318-western-primary-direction-midpoints.md)。
- **西洋主限十曜至六十固定恒星（2026-12-27，已实现）**：
  缺口第 24 域仍记“其他方向点（恒星、交点/莉莉丝/近地点、中点等）
  未做”。六十固定恒星（BSC5 子集）已由 ADR-0269 等提供视位置，本轮
  把它们作为主限方向点接入：`InMundo` 用恒星黄经与黄纬、`InZodiaco`
  只用黄经，沿用非角宫头的 Placidus 比例半日弧公式（ADR-0310），按
  星体→星表顺序最多 600 条；在本命纬度不能升落或半天弧退化的恒星
  跳过（如北京 40°N 的 Achernar）。验证：真实 DE440s 独立按
  `fixed_star_position` 的恒星位置重算每条弧、年数与 TDB，按可升落
  恒星数核对条数；`InZodiaco` 十曜黄纬 NaN 按 0 重算、`InMundo` 报错；
  三套构建零告警、CTest 19/19、20/20、20/20、LAP 通过、文档链接无缺失。
  见
  [ADR-0317](docs/adr/0317-western-primary-direction-fixed-stars.md)。
- **西洋主限十曜至六月球虚点（2026-12-27，已实现）**：
  缺口第 24 域仍记“其他方向点（恒星、交点/莉莉丝/近地点、中点等）
  未做”。六月球虚点已由 ADR-0158/ADR-0220 提供，本轮把它们作为主限
  方向点接入：六点黄经视为黄纬 0，沿用非角宫头的 Placidus 比例半日弧
  公式（ADR-0310）与 ADR-0314 的接入方式，固定 60 条；`node_model`
  显式选择真/平交点，校验继承 `primary_directions` 与
  `lunar_point_positions`（provider 三个时刻）。验证：桩 provider（真/
  平交点、平/真远地点及对宫）与真实 DE440s 独立重算 60 条（两套
  `frame`、`TrueNode`/`MeanNode`、`InMundo` 黄纬 NaN 报错、provider
  失败、宫头未覆盖、零速率与缺曜）；三套构建零告警、CTest 19/19、
  20/20、20/20、LAP 通过、文档链接无缺失。见
  [ADR-0316](docs/adr/0316-western-primary-direction-lunar-points.md)。
- **西洋主限十曜至四辅助点（2026-12-27，已实现）**：
  缺口第 24 域仍记“其他方向点（恒星、虚点、中点、阿拉伯点）未做”。
  四辅助点（宿命点、反宿命点、东升点、西降点）已由 ADR-0215 提供，
  本轮把它们作为主限方向点接入：四点黄经视为黄纬 0，复用非角宫头的
  Placidus 比例半日弧公式（ADR-0310）与 ADR-0314 的接入方式，固定
  40 条；校验继承 `primary_directions` 与 `auxiliary_points`。验证：
  桩盘（40°N/30°E、GAST 100°、30° 等宫）与真实 DE440s 独立重算 40 条
  （两套 `frame`、`InMundo` 黄纬 NaN 报错、宫头 NaN 报错）；三套构建
  零告警、CTest 19/19、20/20、20/20、LAP 通过、文档链接无缺失。见
  [ADR-0315](docs/adr/0315-western-primary-direction-auxiliary-points.md)。
- **西洋主限十曜至七赫尔墨斯点（2026-12-27，已实现）**：
  缺口第 24 域仍记“其他方向点（恒星、虚点、中点、阿拉伯点）未做”，
  第 17 域七赫尔墨斯点已在 ADR-0159 提供但未接入主限。本轮把七点作为
  方向点接入：取 `hermetic_lots` 七个黄经并视为黄纬 0，沿用非角宫头的
  Placidus 比例半日弧公式（ADR-0310），固定 70 条；校验继承
  `primary_directions` 与 `hermetic_lots`。验证：桩盘（赤道、已知昼生
  七点黄经、木星 5°黄纬）与真实 DE440s 独立重算 70 条（两套 `frame`、
  非太阳黄纬 NaN 行为）；三套构建零告警、CTest 19/19、20/20、20/20、
  LAP 通过、文档链接无缺失。见
  [ADR-0314](docs/adr/0314-western-primary-direction-hermetic-lots.md)。
- **西洋主限 Placidian mundane parallel（2026-12-27，已实现）**：
  缺口第 24 域此前记“世界平行（Placidus mundane parallel）未做”。
  公开资料区分 mundane parallel 与 rapt parallel：前者一点固定、另一点
  随日周运动，到子午圈距离与各自半日弧成比例；后者两点同被推动。
  Lilly 的公开表述还要求两星位于子午圈两侧。本轮按
  “`f = sign(H)×MD/SA`、目标 `t = −f_significator`、两个方位解、
  直接/逆向取沿 H 增减的最小非负弧”的窄口径实现，排除世界反平行与
  其他体系。新增 `PrimaryDirectionMundaneParallel`、
  `PrimaryDirectionMundaneParallelSet` 与
  `primary_directions_mundane_parallels`，固定 90 条。验证：桩盘与真实
  DE440s 独立重算全部 90 条（两套 `frame`、黄纬 NaN 行为）；三套构建
  零告警、CTest 19/19、20/20、20/20、LAP 通过、文档链接无缺失。见
  [ADR-0313](docs/adr/0313-western-primary-direction-mundane-parallels.md)。
- **西洋主限 Placidian rapt parallel（2026-12-27，已实现）**：
  缺口第 24 域此前记“世界平行/rapt parallel 未实现”。公开资料把
  rapt parallel 与 mundane parallel 区分开：前者是两星同被日周运动
  推动、距离与各自半日弧成比例时成相；后者固定一星的赤纬而把另一星
  按世界弧移动。本轮采用前者明确的一支：“半日弧之和 : 应用星半日弧
  = 两组赤经差 : 第二距离”，直接弧用两星当前半天弧、半球不同时把
  参照星赤经加 180°，逆向弧用应用星相反半天弧、`180°−MD` 与顺行
  赤经差。新增 `PrimaryDirectionRaptParallel`、
  `PrimaryDirectionRaptParallelSet` 与
  `primary_directions_rapt_parallels`，固定 90 个有序对；不含 mundane
  parallel、Regiomontanus、其他方向点或页面/LAP。验证：桩盘与真实
  DE440s 独立重算全部 90 条（两套 `frame`、黄纬 NaN 行为）；三套构建
  零告警、CTest 19/19、20/20、20/20、LAP 通过、文档链接无缺失。见
  [ADR-0312](docs/adr/0312-western-primary-direction-rapt-parallels.md)。
- **应用三限推运 T I 视图与 LAP 语义状态（2026-12-27，已实现）**：
  缺口第 5 域仍记“无应用三限盘、页面与更多时间键变体”。本轮按“视觉
  细节需人工配合”的约束，只做不改视觉的语义接入：新增
  `make_western_tertiary_progression_view_model`，以
  `tertiary_progression_moment` 求推进 TDB 并复用推运视图字段（含
  “月数”行与推运→本命相位）；`ShellViews` 增加 `western_tertiary`，
  LAP 新增只读 `state.tertiary_progression`、
  `state.tertiary_progression_aspects`；不改变页面、盘种或布局。验证：
  app 测试覆盖空/30 年月数 0 与显式目标/逆向目标与早于本命拒绝；三套
  构建零告警、CTest 19/19、20/20、20/20、LAP 通过、文档链接无缺失。
  见
  [ADR-0311](docs/adr/0311-app-tertiary-progression-view-lap-state.md)。
- **西洋主限十曜至十二宫头（2026-12-27，已实现）**：
  缺口第 24 域仍记“其他方向点未实现”。公开主限资料把 MC/IC 按 RA、
  ASC/DSC 按 OA/OD、非角点按 Placidus 比例半日弧分类；本轮把目标点
  扩展到十二宫头：四角（1/4/7/10）直接复用 `primary_directions` 的
  既有条目，八个非角宫头读取 `houses.cusp_longitudes_deg`（黄纬 0），
  按比例半日弧求正逆弧。新增 `PrimaryDirectionCusp`、
  `PrimaryDirectionCuspSet` 与 `primary_directions_to_house_cusps`，
  固定 120 条；四角宫头黄经不读取，非角宫头须有限且可升落。
  验证：桩盘与真实 DE440s 逐条独立重算、四角与既有 API 一致、
  InMundo/InZodiaco 与错误路径；三套构建零告警、CTest 19/19、
  20/20、20/20、LAP 通过、文档链接无缺失。见
  [ADR-0310](docs/adr/0310-western-primary-direction-house-cusps.md)。
- **西洋主限黄道平行族（2026-12-27，已实现）**：
  缺口第 24 域仍记“平行/反平行未实现”。公开资料把 Zodiacal parallel
  定义为引导星体到与源星同赤纬的黄道度数，世界平行（Mundane parallel）
  另按子午/地平距离与半日弧比例等口径，且不同来源的归一化公式/分支
  命名不完全一致。本轮只实现口径明确的 Ptolemaic 黄道平行/反平行：
  源星赤纬保留/反射 → `sin δ = sin ε · sin λ` 求等赤纬黄道度数
  （两解、至点合并）→ 以该点按 Placidus 比例半日弧求正逆弧；新增
  `PrimaryDirectionParallelKind`、名称、结构体与
  `primary_directions_zodiacal_parallels`，复用
  `PrimaryDirectionOptions`，支持 InMundo/InZodiaco。验证：桩盘按
  独立几何全量核对、真实 DE440s 逐条重算与错误路径；三套构建零告警、
  CTest 19/19、20/20、20/20、LAP 通过、文档链接无缺失。见
  [ADR-0309](docs/adr/0309-western-primary-direction-zodiacal-parallels.md)。
- **太阳返照年小限等分月制（2026-12-27，已实现）**：
  缺口第 12 域仍记“其他历史月制未实现”。本轮为 `solar_profection_at`
  新增可选月制 `SolarProfectionMonthDivision`（`SunAdvance` 默认、
  `TwelveEqual`、`ThirteenEqual`）：等分月制以实际太阳返照年
  `[年起点, 年终点)` 等分 12/13 月，月界按 floor 夹紧后再按相邻月界
  校正、不加容差，十三等分第十三月重复年主星座；结果回显月制，新增
  名称函数；`SunAdvance` 既有结果不变。验证：真实 DE440s 第 1 年等分
  月中点/边界与 `nextafter` 归段、十三等分末月、名称与非法枚举；三套
  构建零告警、CTest 19/19、20/20、20/20、LAP 通过、文档链接无缺失。
  见
  [ADR-0308](docs/adr/0308-western-solar-profection-equal-month-division.md)。
- **西洋相位格局 Huber 格局族（2026-12-27，已实现）**：
  缺口第 19 域仍记“其他次相位/谐波格局未实现”。本轮按 Huber 公开 30°
  刻度几何图与公开格局标准清单（Eye 30/30/60、Irritation Triangle
  30/150/180、Hard Wedge 45/135/180、Dominant Triangle 90/120/150、
  三种 Learning Triangle、Search Triangle、Irritation Rectangle、
  Trapeze）只采用公开几何定义、自写两两角距多重集检测，新增 10 类
  默认关闭格局与半六合/半刑容许度；既有 17 类默认结果不变。验证：桩盘
  10 类图谱、默认关闭、边界与错误路径，真实 DE440s 枚举分支；三套
  构建零告警、CTest 19/19、20/20、20/20、LAP 通过、文档链接无缺失。
  见 [ADR-0307](docs/adr/0307-western-huber-aspect-patterns.md)。
- **七政现代 360° 宿度视图与 LAP 语义状态（2026-12-27，已实现）**：
  缺口第 3 域仍记现代 360° 宿度“待接入页面/宿制选择器”。本轮按
  “界面视觉细节需人工配合”的约束，只做不改视觉的数据接入：在
  `ChartViewModel` 增加 28 起点、可用性与逐曜“宿名 度”字段，
  `make_chart_view_model` 调 ADR-0301 的两个星历层 API；`main.cpp`
  新增只读 LAP 状态 `state.modern_mansion_starts` 与
  `state.modern_mansions`；盘面仍按授时历宿度绘制，选择器待后续。
  验证：app_test 核对起点与逐曜文本（含紫气空值）；三套构建零告警、
  CTest 19/19、20/20、20/20、LAP 通过、文档链接无缺失。见
  [ADR-0306](docs/adr/0306-qizheng-modern-mansion-view-lap-state.md)。
- **西洋月空亡 Lilly 半容许度逐星容许度覆写（2026-12-27，已实现）**：
  缺口第 18 域仍记“月空亡其他历史变体（逐星容许度覆写、其他作者差异
  等）”。本轮为 `LillyMoiety` 增加 `lilly_body_orbs_deg` 逐星覆盖，
  默认即既有 Lilly 七政表（日 15/月 12/水 7/金 7/火 8/木 9/土 9，
  三王 0），每项校验有限、非负且 <180°，只在 `LillyMoiety` 使用。
  验证：桩盘太阳/月亮覆写后 8.5° 分离由非空亡转空亡、只改水星不变、
  负值/180°/NaN 报错；三套构建零告警、CTest 19/19、20/20、20/20、
  LAP 通过、文档链接无缺失。见
  [ADR-0305](docs/adr/0305-western-void-of-course-lilly-body-orb-override.md)。
- **黄道释放 LB 向三角宫位变体（2026-12-27，已实现）**：
  缺口第 14 域仍记“其他同宫变体与其他变体未实现”。公开整理
  （Hellenistic timing techniques 引 Valens《Anthology》IV.4：“some
  astrologers allot the remaining chronocratorships beginning with the
  sign in trine [rather than opposition]”）只写“向三角宫位”，未指明
  两个三角宫位取哪一个；本轮以显式选项 `ZodiacalReleasingLoosingBond::Trine`
  自定取父星座起第四宫（+4），默认 `Opposite`（+6，对宫）不变。验证：
  桩盘处女 20 年下默认 15 个 L2 对宫跳转与 `Trine` 14 个 L2、摩羯/
  双子跳转与次日截断、名称与非法枚举；三套构建零告警、CTest 19/19、
  20/20、20/20、LAP 通过、文档链接无缺失。见
  [ADR-0304](docs/adr/0304-western-zodiacal-releasing-trine-loosing-bond.md)。
- **西洋相位格局五分相三角与七分相三角（2026-12-27，已实现）**：
  缺口第 19 域仍记“其他次相位/谐波格局未实现”。本轮按公开几何口径
  （Moira Patterns Backend Standard 格局清单：Quintile Triangle
  72/144/144、Septile Triangle 1/7、2/7、3/7 周）只采用其几何定义、
  自写检测，新增两个显式可选格局与可选容许度；不改既有 15 类默认结果，
  角点/虚点入口自动获得。验证：桩盘两类检测、边界、乱序、负/NaN 与角点
  映射；真实 DE440s 枚举分支；三套构建零告警、CTest 19/19、20/20、
  20/20、LAP 通过、文档链接无缺失。见
  [ADR-0303](docs/adr/0303-western-quintile-septile-triangles.md)。
- **西洋小限时度（2026-12-27，已实现）**：
  缺口第 12 域仍记“时度等其他历史日度法未实现”。公开整理
  [Hellenistic timing techniques](https://raw.githubusercontent.com/zodiacs-org/engine/main/docs/timing-hellenistic.md)
  把“daily or hourly profections”列为未实现；本轮沿用本仓库既有的固定
  回归年、整宫、等分口径，把年度→月度→日度→时度做成四层等分：每个
  日度按 `division` 再等分 12 或 13 个时度（长度 `year_days/1728` 与
  `year_days/2197`），每份从日度星座起进一宫、第十三个时度重复当日
  星座。实现为 `ProfectionResult` 追加 `hour_index`/`hour`，
  `profection_at` 回填；不改 `Chart`、星历、盘种、界面或 LAP。
  验证：桩盘十二/十三等分时度序号、边界、逆行与既有年/月/日断言；
  三套构建零告警、CTest 19/19、20/20、20/20、LAP 通过、文档链接无
  缺失。见 [ADR-0302](docs/adr/0302-western-hourly-profections.md)。
- **七政现代 360° 宿度（2026-12-27，已实现）**：
  缺口第 3 节仍记第三方“现代 360° 宽度表 + 角宿一岁差锚点”，并建议
  自建。本轮以公开星表（GoodStar/何柏良 28+2 距星，CC BY 4.0）与既有
  距星归约（自行 + IAU 2006 岁差 + IAU 2000B 章动）及 `earth_orientation`
  真黄赤交角，定义“标准今距星日期真黄道视黄经为宿起点”的现代 360° 宿度；
  授时历觜/参异说星序在现代黄经下互换（参 82.72° < 觜 83.97°，J2000 后），
  故不纳入该口径。实现放在 `qizheng_ephemeris`（核心层不依赖时间尺度
  换算），不修改 `MansionScheme`。验证：`mansion_star_test` 三时刻宽度/
  合计/独立重算与归属边界、错误路径；三套构建零告警、CTest 19/19、
  20/20、20/20、LAP 通过、文档链接无缺失。见
  [ADR-0301](docs/adr/0301-qizheng-modern-360-mansion-scheme.md)。
- **西洋希腊十年 L3/L4“重复 129 天周期”细分变体（2026-12-27，已实现）**：
  缺口第 15 域仍记“重复 129 天周期变体”。公开整理（Astrobot.chat
  Decennials 条目：“each sub-period can be divided again, either
  proportionally by the minor years or by a repeating 129-day planetary
  cycle”）与各曜小年月数合计 129 的公开数据；本轮把第三/四级细分独立
  成显式选项：`DayCycle` 下子周期长度 = 各曜小年天数（19/25/20/8/15/
  12/30 天）并按序列循环到父周期终点，末项截断；L4 通常退化为单个
  等于 L3 区间的子周期（已文档说明）。验证：桩盘 570 天 L2 → 32 个 L3、
  默认比例不变、L4 单子周期、非法枚举与名称；真实 DE440s 30 年结构
  核对；三套构建零告警、CTest 19/19、20/20、20/20、LAP 通过、文档链接
  无缺失。见
  [ADR-0300](docs/adr/0300-western-decennials-day-cycle-subdivision.md)。
- **ACG 本地成角时间窗（2026-12-27，已实现）**：
  缺口第 23 域 ACG 仍记“时间窗”未实现。本轮自行定义：对给定地点与
  TDB 时间范围，扫描十曜到达四角（中天/天底按地方时角 0°/180°、上升/
  下降按几何高度 0° 升/落，不修正折射）的精确时刻，并以角距函数二分
  求 `orb_deg`（默认 1°、可 0..90）时间窗，裁剪到请求范围后按星体/
  时刻/角点排序；实现位于 `qizheng_ephemeris`
  （`src/ephemeris/acg_timing.cpp`），需要 provider、TDB↔UT1/TT 与
  `earth_orientation`；新增 CTest `qizheng.acg_timing`，测试目标数
  18→19（应用 19→20）。验证：线性桩 provider 独立重算与 0.002 天细扫描
  计数、边界角距、零容许度与错误路径；真实 DE440s 1 天窗口；见
  [ADR-0299](docs/adr/0299-western-astrocartography-time-windows.md)。
- **西洋高奎林扇区分区与统计（2026-12-27，已实现）**：
  缺口清单“高奎林扇区/Gauquelin”行仍记“无应用层环层/统计”。公开
  Gauquelin 标准把 36 扇区（各 10°）中的 1–3、10–12、19–21、28–30 划为
  正区（各角点后三区），其余 24 个为中性区；本轮新增
  `gauquelin_sector_zone`/`gauquelin_sector_statistics`，由本命盘求 LAST、
  36 扇区边界与十曜扇区归属、逐扇区计数与正区/中性区计数；不含统计
  检验/显著性、其他扇区数或应用环层。验证：桩测试 1..36 全表、10 个
  扇区起点边界、计数与归一、错误路径；真实 DE440s 独立重算；三套构建
  零告警、CTest 18/18、19/19、19/19、LAP 通过、文档链接无缺失。见
  [ADR-0298](docs/adr/0298-western-gauquelin-sector-classification-statistics.md)。
- **西洋相位格局虚点参与（2026-12-27，已实现）**：
  缺口第 19 域仍记“虚点/中点参与未实现”。本轮先做月球虚点：十曜 +
  北/南交点、平/真莉莉丝、平/真近地点共 16 点，
  `aspect_patterns_with_lunar_points(provider, chart, node_model,
  options)`；非星群格局至多 5 成员，用 47 个 10 点子集覆盖全部 5 点子集
  （C(16,5)=4368）复用既有 `aspect_patterns`，性能约 10 ms/次；星群独立
  计算；结果按类型/星座/`points` 排序去重。验证：桩盘十曜一致性、真/平
  交点大三角差异、12 成员星群、北交大五分相、8008 子集暴力枚举对照、
  错误路径；真实 DE440s 真/平交点回显与十曜一致性；三套构建零告警、
  CTest 18/18、19/19、19/19、LAP 通过、文档链接无缺失。见
  [ADR-0297](docs/adr/0297-western-aspect-patterns-with-lunar-points.md)。
- **西洋希腊十年宗派光体受克自动改用另一光体（2026-12-27，已实现）**：
  缺口第 15 域记“自动判断宗派光体受克”未实现；公开整理（Astrobot.chat
  Decennials 条目“Disputed cases”：部分传统在宗派光体受克时改用另一
  光体，起算规则须显式固定）未给出统一“受克”定义。本轮自行定义显式
  判据并作为新起算规则：与火星/土星合/刑/冲 3°（六合/拱不计数）、火土
  两侧夹持 12°（沿用 `besiegements` 口径）、夜生月亮距太阳 17°（光束下），
  均可分别关闭与覆盖；`first_ruler` 按受克与否在宗派光体/另一光体间
  选择，结果 `sect_light_afflicted` 回显。验证：桩盘六种组合与开关/
  容许度错误、名称表与真实 DE440s 独立重算；三套构建零告警、CTest
  18/18、19/19、19/19、LAP 通过、文档链接无缺失。见
  [ADR-0296](docs/adr/0296-western-decennials-sect-light-affliction.md)。
- **IANA TZif 时区数据适配（2026-12-27，已实现）**：
  缺口清单“内置时区数据库/历史变更”未解决；tyme4cpp 1.5.0 已新增 TZif
  v1–v4 解析与 POSIX TZ 尾部规则（公开格式 RFC 8536 / tzfile(5)，不内置
  tzdata）。qizheng 以薄适配层 `IanaTimeZone`（`qizheng/iana_time.hpp`）
  接入：调用方提供 TZif 文件路径，偏移为秒（保留 LMT 秒级偏移），重复/
  缺失沿用 `LocalTimeOptions`，不暴露 tyme 类型；构建要求 tyme4cpp ≥
  1.5.0。验证：`time_test` 自构造 TZif 样本、LMT −17762 秒、纽约
  2024 年重复/缺失、复制与错误路径、系统 tzdata 对照；三套构建零告警、
  CTest 18/18、19/19、19/19、LAP 通过、文档链接无缺失。见
  [ADR-0295](docs/adr/0295-qizheng-iana-tzif-time-zone-adapter.md)。
- **七政罗睺/计都南北互换与月孛真/平远地点选项（2026-12-27，已实现）**：
  ADR-0002 边界中未实现的另外两个四余流派选项由本 ADR 补齐：
  `ChartOptions::swap_luohou_jidu`（默认 false）交换罗睺/计都方向，
  `YuebeiModel::MeanApogee/TrueApogee` 选择月孛平/真远地点（`true_apogee_deg`
  已由既有月球点模型提供），二者独立；`build_chart` 校验并计算，默认结果
  不变，应用无新控件。验证：`chart_test` 核对互换、真月孛、组合与非法枚举；
  三套构建零告警、CTest 18/18、19/19、19/19、LAP 通过、文档链接无缺失。
  见
  [ADR-0291](docs/adr/0291-qizheng-swap-luohou-jidu-and-yuebei-models.md)。
- **七政计都取月远地点流派（2026-12-27，已实现）**：
  缺口第 3 节“计都取月远地点等流派开关”原为“支持真/平均交点；未实现”，
  ADR-0002 亦明确不实现该历史流派。本轮在 `JiduModel` 末尾追加
  `MeanApogee`：计都 = 月球平均远地点（与月孛同度），罗睺 = 计都对宫
  （+180°）；`build_chart` 接受该值，应用 footer 计都文本追加“月远地点”；
  默认 TrueNode、MeanNode 与既有四余结果不变；不新增星历/数据/页面/LAP。
  验证：`chart_test` 桩 provider 核对计都/罗睺/月孛 = kMeanApogee /
  kMeanApogee−180° / kMeanApogee，既有口径与非法枚举仍通过；三套构建
  零告警、CTest 18/18、19/19、19/19、LAP 通过、文档链接无缺失。见
  [ADR-0290](docs/adr/0290-qizheng-jidu-mean-apogee-model.md)。
- **本地时区/夏令时规则下沉 tyme4cpp 1.4.0（2026-12-27，已实现）**：
  将 qizheng 的本地时区/夏令时规则实现（MonthWeekday、LocalTimeRule、
  LocalTimeAmbiguity、LocalTimeGap、LocalTimeOptions、LocalTimeConversion、
  local_time_to_utc、utc_to_local_time 及民用日期算术）下沉到 tyme4cpp
  1.4.0 的 `tyme/time/local_time.h/.cpp`；tyme4cpp 版本 1.3.0→1.4.0，
  聚合头、sources.cmake、测试（含本地时间测试与 ABI 布局断言）、
  README/FORK/CHANGELOG/COMPATIBILITY/TIME-SCALES/AGENTS 同步；qizheng
  保留原公共头与转换适配层（`src/local_time.cpp` 只做类型转换），API、
  错误与数值行为不变；tyme4cpp 4/4 测试与 qizheng 测试均通过；见
  qizheng [ADR-0277](docs/adr/0277-local-time-rule-conversion.md) 与
  tyme4cpp `docs/TIME-SCALES.md`。
- **西洋固定日长（一日一宫）小限（2026-12-27，已实现）**：
  缺口清单 #12 小限仍缺“一日一宫”等历史日度法；既有 `profection_at`
  的日度是年等分月内 12/13 等分（约 2.54/2.16 天一份），固定月长覆盖
  28 天月，故新增连续固定日长入口 `fixed_day_profection_at`（默认
  一日一宫、12 天循环、不使用年界）。边界：`days_per_house` 可覆写；
  日主整宫推进、守护星同既有；目标早于本命/选项非法/缺上升/过大步数
  错误；不调用星历、不修改 `Chart` 与既有小限默认行为。验证：桩盘
  出生/第一天界/逐日 0..12 循环、逆行、显式起点 345°、自定义 2 天、
  旧 `profection_at` 在 +1 天仍日序号 0；错误路径；三套构建零告警、
  CTest 18/18、19/19、19/19、LAP 通过、文档链接无缺失。见
  [ADR-0282](docs/adr/0282-western-fixed-day-profections.md)。
- **西洋固定恒星视位置太阳引力偏折（2026-12-27，已实现）**：
  缺口清单恒星“更多归约修正”；周年视差与透视加速需距离/径向速度数据
  （60 颗 BSC5 子集无），太阳引力偏折仅需 provider 的太阳/地球状态，
  故新增 `FixedStarPositionOptions` 与无穷远源偏折（与行星同公式，在
  周年光行差前），默认开启可关闭；验证：真实 DE440s Sirius 远端差值
  毫角秒级、Regulus 年度合相（|β|≈0.47°）约 1″ 且偏折远离太阳；三套
  构建零告警、CTest 18/18、19/19、19/19、LAP 通过、文档链接无缺失。
  见 [ADR-0286](docs/adr/0286-western-fixed-star-solar-deflection.md)。
- **西洋固定恒星两两入相/出相（2026-12-27，已实现）**：
  固定恒星入相/出相已覆盖十曜、上升/中天与十二宫宫头；本轮补恒星之间
  的静态入相/出相：新增 `fixed_star_pair_phased_aspects`，复用
  `fixed_star_pair_aspects` 的匹配与 `AspectOrbs`，两颗恒星各由
  `fixed_star_position` 在 `jd_tdb ± 0.5` 天中心差分求速度，共用
  `aspect_core::aspect_application`；默认/自定义次相位与静态入口条数字段
  一致，独立重算速度与 `application`；错误路径覆盖负/非有限容许度、
  非有限时间与 provider 失败；三套构建零告警、CTest 18/18、19/19、19/19、
  LAP 通过、文档链接无缺失。见
  [ADR-0294](docs/adr/0294-western-fixed-star-pair-phased-aspects.md)。
- **西洋固定恒星与十二宫宫头入相/出相（2026-12-27，已实现）**：
  缺口清单恒星仍缺宫头入相出相（十曜、上升/中天已由 ADR-0285/ADR-0289
  提供）。新增 `fixed_star_cusp_phased_aspects`：锚点取
  `chart.houses.cusp_longitudes_deg[0..11]`，恒星速度 ±0.5 天中心差分，
  宫头速度按 `house_system` 在 `jd_ut1`/`jd_tt ± 0.001` 天重算
  `earth_orientation`→LAST→`house_cusps` 后中心差分，恒星黄道盘再扣除
  ayanamsa 差分速度，入相/出相共用 `aspect_core::aspect_application`。
  验证：真实 DE440s kJd 北京 Placidus 盘核对 60×12 主相位条数、字段、
  宫头 1/10 与 `fixed_star_angle_phased_aspects` 一致及排序；WholeSign
  盘核对宫头 30° 倍数与分离角；错误路径；三套构建零告警、CTest 18/18、
  19/19、19/19、LAP 通过、文档链接无缺失。见
  [ADR-0292](docs/adr/0292-western-fixed-star-cusp-phased-aspects.md)。
- **西洋固定恒星与上升/中天入相/出相（2026-12-27，已实现）**：
  缺口清单恒星缺上升/中天入相出相（十曜版本已由 ADR-0285 提供）；新入口
  `fixed_star_angle_phased_aspects` 只匹配上升与中天，相位匹配沿用
  `fixed_star_aspects`，恒星速度 ±0.5 天中心差分，上升/中天速度由
  `earth_orientation`/LAST/`angles` 在 `jd_ut1`、`jd_tt ± 0.001` 天重算后
  中心差分，恒星黄道盘再扣除 ayanamsa 差分速度，入相/出相共用
  `aspect_core::aspect_application`。验证：真实 DE440s 北京热带盘与恒星
  黄道盘核对与 `fixed_star_aspects` 的 Asc/MC 条数一致、独立重算速度逐条
  核对 application、排序及错误路径；三套构建零告警、CTest 18/18、19/19、
  19/19、LAP 通过、文档链接无缺失。见
  [ADR-0289](docs/adr/0289-western-fixed-star-angle-phased-aspects.md)。
- **西洋固定恒星入相/出相（2026-12-27，已实现）**：
  缺口清单恒星仍缺入相/出相；相位匹配沿用 `fixed_star_aspects`，恒星
  视黄经速度以 ±0.5 天中心差分取得，入相/出相与 `phased_aspects` 共用
  `aspect_core::aspect_application`；只对十曜锚点，不含上升/中天。验证：
  真实 DE440s Regulus 合成盘核对精确相位 `Neither`、角距减小 `Applying`、
  增大 `Separating`、次相位开关、与 `fixed_star_aspects` 十曜条数一致及
  错误路径；三套构建零告警、CTest 18/18、19/19、19/19、LAP 通过、文档
  链接无缺失。见
  [ADR-0285](docs/adr/0285-western-fixed-star-phased-aspects.md)。
- **西洋固定恒星偕日合（2026-12-27，已实现）**：
  缺口清单恒星仍缺偕日合（升/没已由 ADR-0283 提供）；以恒星与太阳的
  视黄经相等定义偕日合，采样 remainder 差值并在正值转非正处二分求
  零点；窗口 ≤366 天，不读取地点/地球定向/宫头。验证：真实 DE440s
  Sirius/[kJd,kJd+366] 恰 1 条合相、黄经/分离角一致、±10 天窗口同一条、
  +10..+20 天窗口空；错误路径；三套构建零告警、CTest 18/18、19/19、
  19/19、LAP 通过、文档链接无缺失。见
  [ADR-0284](docs/adr/0284-western-fixed-star-heliacal-conjunctions.md)。
- **西洋固定恒星偕日升/偕日没（2026-12-27，已实现）**：
  缺口清单恒星仍缺偕日升落；既有恒星每日升落可复用，故新增
  `heliacal_events`，以显式太阳高度阈值（默认 −6°）与太阳时角正负
  判定晨/昏可见，在升起/落下序列的可见性转变处报告偕日升/没。边界：
  不复制古代 arcus visionis 表、不含偕日合、窗口 ≤366 天、chunk 重叠
  去重；不修改 `Chart`、既有恒星 API、界面或 LAP。验证：真实 DE440s
  Sirius/北京/[kJd,kJd+366] 默认恰 1 次偕日升与 1 次偕日没，核对太阳
  高度 ≤ 阈值、时角符号、事件落在窗口、±0.05 天窗口重查升降类型；另测
  −12°、恒星阈值 0° 与错误路径；三套构建零告警、CTest 18/18、19/19、
  19/19、LAP 通过、文档链接无缺失。见
  [ADR-0283](docs/adr/0283-western-fixed-star-heliacal-events.md)。
- **西洋高奎林 36 扇区（2026-12-27，已实现）**：
  缺口第 3 节“高奎林扇区/Gauquelin”原为“无”；公开定义把圆周分 36 扇区，
  编号沿日周方向从上升点起（1=Asc、10=MC、19=Desc、28=IC），每象限
  昼/夜半弧九分。实现复用 `placidus_cusp` 的九分推广（q1/q2 公式见
  进度条目），不引入新数据或星历；不修改 `HouseSystem`、界面或 LAP。
  验证：18 组 LAST/交角/纬度核对 4 轴、8 个 Placidus 宫头、宽度和 360°、
  扇区归属（起点/中点/两侧）及错误路径；三套构建零告警、CTest 18/18、
  19/19、19/19、LAP 通过、文档链接无缺失。见
  [ADR-0287](docs/adr/0287-western-gauquelin-sectors.md)。
- **西洋宫制 Natural Gradient（2026-12-27，已实现）**：
  缺口清单宫制剩余仍有少见宫制；Natural Gradient 有公开固定口径
  （白羊 0° 起等宫，每 30° 一宫）。边界：宫头固定 0..330、不依赖
  LAST/交角/纬度（仍经过公共校验）、应用仅补名称映射；后续星盘恒星
  黄道化按既有规则整体减去 ayanamsa。验证：多组 LAST/交角/纬度（含
  89°N）核对 12 宫头恒为 0..330 与 0°/30°/359° 落宫；输入错误；三套
  构建零告警、CTest 18/18、19/19、19/19、LAP 通过、文档链接无缺失。见
  [ADR-0281](docs/adr/0281-western-natural-gradient-house-system.md)。
- **西洋 APC 宫制（2026-12-27，已实现）**：
  缺口清单宫制项仍有少见宫制；APC 有公开几何定义（上升点赤纬平行圈
  分六段，经地平南/北点位置圈投影到黄道），按自研向量实现。边界：
  角点 1/4/7/10 取上升/天底/下降/中天；中间 8 宫由时角锚点与位置圈
  交点（同侧分支）；几何退化返回错误、不翻转。验证：Real DE440s 六个
  参考地点 + 多组 LAST/纬度核对角点与 8 宫头在位置圈（法向点积≈0）
  且与锚点同侧；输入错误；三套构建零告警、CTest 18/18、19/19、19/19、
  LAP 通过、文档链接无缺失。见
  [ADR-0280](docs/adr/0280-western-apc-house-system.md)。
- **西洋固定恒星黄纬平行/反平行（2026-12-27，已实现）**：
  缺口清单恒星条目仍缺黄纬相位；赤纬平行/反平行（ADR-0269/0270）已
  就绪，故以其同构方式新增锚点与恒星之间、恒星之间的黄纬平行/反平行。
  边界：恒星取 `fixed_star_position` 日期真黄道黄纬，锚点十曜视黄纬、
  上升/中天按 0°；同号（含 0）平行、严格异号反平行；默认 1.2°；每对
  至多一条；不判断黄经/赤纬/落宫/入相出相；不修改 `Chart`、界面或
  LAP。验证：Regulus 合成平行/反平行；60×12 与 60×59/2 在默认 1.2°、
  0.5°、3.0° 的独立重算；名称与错误路径（负/非有限 orb、黄纬 NaN/91、
  缺曜、非有限上升/时间、provider 失败）；三套构建零告警、CTest
  18/18、19/19、19/19、LAP 通过、文档链接无缺失。见
  [ADR-0279](docs/adr/0279-western-fixed-star-latitude-aspects.md)。
- **西洋固定月长（28 天）小限（2026-12-27，已实现）**：
  缺口清单 #12 小限仍缺固定 28 天月。既有 `profection_at` 年等分月、
  `solar_profection_at` 太阳 30° 月、`medieval_profection_at` 连续度数
  小限都未覆盖固定月长，故新增独立入口 `fixed_month_profection_at`：
  自本命起每 28 天一月、月主整宫推进、月主取传统守护星；连续月长且
  不使用年界。边界：默认 28 天可覆写；月序号 0..11 与宫序 1..12；
  目标早于本命/选项非法/缺上升/过大月数错误；不调用星历、不修改
  `Chart` 与既有小限默认行为。验证：桩盘月界前后与逐月 0..12 循环、
  逆行、显式起点 345°、自定义 30 天、旧 `profection_at` 在 +28 天仍月
  序号 0；错误路径；三套构建零告警、CTest 18/18、19/19、19/19、LAP
  通过、文档链接无缺失。见
  [ADR-0278](docs/adr/0278-western-fixed-month-profections.md)。
- **本地时区与夏令时规则（2026-12-27，已实现）**：
  缺口清单 P0“输入基础”的本地时区/夏令时仍缺；不引入 IANA 数据，
  先做显式规则的内层换算。边界：偏移分钟 [-720,840]、夏令时偏移须
  大于标准偏移、切换月份第 N 个或最后一个星期几的时刻、开始按标准/
  结束按夏令时、重复与缺失显式策略；不处理闰秒/历史变更/城市库/
  界面，不调用星历。验证：固定偏移正逆/跨日/1582 日界；北美 2024 切换
  与南半球 2024 跨年规则的正逆与歧义/缺失；错误路径偏移、规则字段、
  日期、闰秒与年份越界；三套构建零告警、CTest 18/18、19/19、19/19、
  LAP 通过、文档链接无缺失。见
  [ADR-0277](docs/adr/0277-local-time-rule-conversion.md)。
- **西洋宫头赤纬与宫头赤纬相位（2026-12-27，已实现）**：
  缺口清单“映点与赤纬”仍缺宫头赤纬项；既有宫头映点位置/相位与锚点
  赤纬 API 已就绪，故新增 `house_cusp_declinations` 与
  `house_cusp_declination_aspects`。边界：宫头黄纬按 0°；同号（含 0）
  平行、严格异号反平行；默认 1.2°；每 (house, point) 至多一条；不含
  宫头之间赤纬关系，不调用星历、不修改 `Chart`、界面或 LAP。验证：
  等宫十二宫头核对 house、归一黄经与赤纬；独立枚举 12×12 组默认 1.2°、
  0.25°、3.0° 结果；核对宫头 1 对太阳平行偏差 0 与宫头 4 对上升平行；
  错误路径负/非有限容许度、非有限宫头、非法交角与非有限锚点；三套构建
  零告警、CTest 18/18、19/19、19/19、LAP 通过、文档链接无缺失。见
  [ADR-0276](docs/adr/0276-western-house-cusp-declination.md)。
- **西洋宫头映点/对映点相位（2026-12-27，已实现）**：
  缺口清单“映点与赤纬”仍记“宫头映点相位”未实现。既有映点/对映点
  定义（ADR-0164）、宫头映点位置（ADR-0271）与锚点映点相位（ADR-0272）；
  本轮把“锚点对本命十二宫头映点/对映点的相位”补齐：新增
  `HouseCuspAntiscionAspectOptions`、
  `HouseCuspAntiscionAspect`、
  `HouseCuspAntiscionAspectSet` 与
  `house_cusp_antiscion_aspects(chart, options)`（`qizheng_core`）：对
  每个宫头（1..12）× 每个锚点（十曜、上升、中天）× 两种映点类别，用
  `AspectOrbs` 求最佳已启用相位；默认五项主相位、次相位可显式启用；
  同差按 `AspectKind` 顺序；每 (house, point, kind) 至多一条；结果按
  house、point、`AntiscionKind` 枚举序；需要十二宫头与十二锚点黄经
  有限；不判断宫头映点彼此相位、宫头与锚点直接相位或入相/出相。边界：
  仅领域层；不调用星历、不修改 `Chart`、既有映点/赤纬 API、界面或
  LAP。验证：等宫十二宫头与桩盘 12 锚点用独立相位表重算 12×12×2 组
  默认与启用半六合/半刑/补八分相（各 1°）结果；错误路径负/非有限容许
  度、非有限宫头与非有限锚点；三套构建零告警、CTest 18/18、19/19、
  19/19、LAP 通过、文档链接无缺失。见
  [ADR-0275](docs/adr/0275-western-house-cusp-antiscion-aspects.md)。
- **西洋平太阳时与均时差（2026-12-27，已实现）**：
  缺口清单 P0“输入基础”已由 ADR-0273 补真太阳时；平太阳时与均时差原
  未提供。本轮新增 `MeanSolarTime`、`EquationOfTime` 与
  `mean_solar_time`/`equation_of_time` 标量/`Chart` 入口：平太阳时把
  UT1 视作格林尼治平太阳时，`ut1_hours=frac(jd_ut1+0.5)*24`、
  `hours=(ut1_hours+东经/15) mod 24`；`Chart` 入口读取
  `ChartRequest::jd_ut1` 与请求地点东经；均时差正负号约定为真太阳时
  减平太阳时，差值按 24 小时取主值并归一到 (−12,12]（−12 取 +12），
  `degrees=hours*15`、`minutes=hours*60`；`equation_of_time(chart)` 先调
  `apparent_solar_time(chart)` 与 `mean_solar_time(chart)`，恒星黄道盘或
  非法太阳/GAST/交角/经度传播错误。边界：仅领域层，输入须有限；不调用
  星历、不修改 `Chart`；不含时区、夏令时、民用日期、城市库或页面，应用
  与四柱输入口径不变。验证：平太阳时 UT1 12:00 东经 0→12h、东经 120→
  20h、UT1 0:00 东经 −90→18h；均时差零、12→11.5 得
  −0.5h/−7.5°/−30min、23.5→0 得 +0.5h/+7.5°/+30min、−12 归一到 +12；
  以 `earth_orientation(2451545,2451545)` 构盘核对 Chart 平太阳时 14h 与
  均时差接线；标量/Chart 非有限输入与恒星盘拒绝；三套构建零告警、
  CTest 18/18、19/19、19/19、LAP 通过、文档链接无缺失。见
  [ADR-0274](docs/adr/0274-western-mean-solar-time-equation-of-time.md)。
- **西洋真太阳时（2026-12-27，已实现）**：
  缺口清单 P0“输入基础”仍记本地时区、夏令时、真太阳时、城市库未实现；
  应用以显式 UTC/UT1 与经纬度输入，四柱也不做真太阳时换算（ADR-0018/
  0019）。本轮先把领域层真太阳时补齐：新增 `ApparentSolarTime` 与两个
  `apparent_solar_time` 入口。标量入口由视太阳黄经/黄纬与真黄赤交角求
  日期真赤道赤经
  `α=atan2(cos β sin λ cos ε − sin β sin ε, cos β cos λ)`，地方时角
  `H=normalize(GAST+东经−α)`，真太阳时 `hours=(12+H/15) mod 24`；
  `hour_angle_deg`∈[0,360)、`hours`∈[0,24)；黄纬∈[-90,90]、真黄赤交角
  ∈(0,90)、输入有限。`Chart` 入口读取本命太阳视黄经/黄纬、地球定向
  GAST/真黄赤交角与请求地点东经；恒星黄道盘
  （`ChartOptions::sidereal.enabled`）、缺太阳或非有限输入报错；不调用
  星历、不修改 `Chart`。边界：仅领域层，不改变应用/四柱输入口径；不含
  时区、夏令时、均时差、平均太阳时、城市库或页面。验证：标量 λ=0→12h、
  λ=90→H=270/6h、东经 120→14h、λ=30/β=10 独立重算；Chart 入口 H=30/14h；
  恒星盘拒绝、缺太阳与标量/Chart 非法输入；三套构建零告警、CTest
  18/18、19/19、19/19、LAP 通过、文档链接无缺失。见
  [ADR-0273](docs/adr/0273-western-apparent-solar-time.md)。
- **西洋映点/对映点相位（2026-12-27，已实现）**：
  缺口清单“映点与赤纬”仍记“对反射点的其他相位”未实现。既有映点/
  对映点纯公式与 12 锚点位置/直接接触（ADR-0164）、宫头映点（ADR-0271）；
  直接接触只判断合相式接触。本轮新增 `AntiscionAspectOptions`、
  `AntiscionAspect`、`AntiscionAspectSet` 与 `antiscion_aspects(chart,
  options)`（`qizheng_core`）：对每个有序锚点对 `(first, second)`
  （`first != second`）与两种映点类别，取 `second` 与 `first` 的映点/
  对映点之间所有已启用相位中最小 `orb` 的一条；默认 `AspectOrbs` 五项
  主相位、次相位可显式启用；同差按 `AspectKind` 顺序；每 (first, second,
  kind) 至多一条；结果按 first、second、`AntiscionKind` 枚举序；只读
  十曜与上升/中天黄经、不要求宫头；选项非法/缺锚点/黄经非有限报错。
  边界：仅领域层；不含直接接触（另由 `antiscion_contacts` 提供）、宫头
  映点相位、入相/出相或页面。验证：桩盘用独立相位表重算 12×11 有序对
  × 2 类别的默认与启用半六合/半刑/补八分相（各 1°）结果；默认不启用
  次相位、启用后保留；错误路径负/非有限容许度与非有限锚点黄经；三套
  构建零告警、CTest 18/18、19/19、19/19、LAP 通过、文档链接无缺失。见
  [ADR-0272](docs/adr/0272-western-antiscion-aspects.md)。
- **西洋宫头映点与对映点（2026-12-27，已实现）**：
  缺口清单“映点与赤纬”仍记不含宫头映点。既有映点/对映点纯公式
  （ADR-0164：映点 `(180°−λ) mod 360°`、对映点 `(360°−λ) mod 360°`）
  与十二锚点位置/接触 API；本轮把同一反射定义复用到十二宫头，新增
  `HouseCuspAntiscion`、`HouseCuspAntiscionSet` 与
  `house_cusp_antiscia(chart)`（`qizheng_core`）：按
  `Chart::houses.cusp_longitudes_deg` 十二宫头逐一返回源黄经/星座、
  映点/对映点的黄经/星座，并以 `house_of_longitude` 按本命宫头判定
  落宫（`positions[i]` 对应第 i+1 宫头）；需要十二宫头有限且覆盖反射点，
  否则返回错误，未覆盖错误带宫号上下文；不调用星历、不修改 `Chart`、
  相位、盘种、界面或 LAP；不计算宫头与其他锚点的接触或对反射点的其他
  相位。边界：仅领域层。验证：等宫十二宫头桩盘核对源/反射黄经、星座
  与独立等宫公式落宫，错误路径覆盖非有限宫头与全零未覆盖宫头；三套
  构建零告警、CTest 18/18、19/19、19/19、LAP 通过、文档链接无缺失。见
  [ADR-0271](docs/adr/0271-western-house-cusp-antiscia.md)。
- **西洋固定恒星之间赤纬平行/反平行（2026-12-27，已实现）**：
  缺口清单“恒星”仍记恒星之间赤纬相位未实现。已有固定恒星之间黄经相位
  （ADR-0208）与恒星-本命锚点赤纬平行/反平行（ADR-0269）；赤纬约定沿用
  ADR-0164（同号含零判平行、严格异号判反平行，每对至多一条，默认
  1.2°）。本轮新增 `FixedStarPairDeclinationAspectOptions`、
  `FixedStarPairDeclinationAspect`、
  `FixedStarPairDeclinationAspectSet` 与
  `fixed_star_pair_declination_aspects`（`qizheng_ephemeris`）：在目标
  TDB 用 `fixed_star_position` 求全部 60 颗恒星的日期真赤道赤纬，对
  `first < second` 的每一对按同号/异号判定平行/反平行（偏差
  `|d_first−d_second|` 或 `|d_first+d_second|`），不超过默认 1.2°（可
  覆盖，须非负有限）时每对一条，按 first/second 枚举序；只判断恒星之间
  赤纬平行/反平行，不判断黄经相位、黄纬、落宫或与盘点赤纬相位。边界：
  仅领域层（星历目标），不需要 `Chart`，不修改既有 API、界面或 LAP；
  不扩星表。验证：真实 DE440s 在 `kJd` 独立重算全部 60×59/2 对，默认
  1.2° 与自定义 5° 逐项比较数量、排序、类别、两方赤纬与 `orb_deg`；
  负/非有限 orb、非有限时间与 provider 失败；三套构建零告警、
  CTest 18/18、19/19、19/19、LAP 通过、文档链接无缺失。见
  [ADR-0270](docs/adr/0270-western-fixed-star-pair-declination-aspects.md)。
- **西洋固定恒星赤纬平行/反平行（2026-12-27，已实现）**：
  缺口清单“恒星”与“映点与赤纬”均记恒星赤纬未实现。固定恒星视位置已给
  日期真赤道 RA/Dec（ADR-0192），赤纬平行/反平行已有十曜、上升、中天的
  同号/异号约定（ADR-0164：同号含零判平行、严格异号判反平行，每对至多
  一条，默认 1.2°）。本轮新增
  `FixedStarDeclinationAspectOptions`、`FixedStarDeclinationAspect`、
  `FixedStarDeclinationAspectSet` 与 `fixed_star_declination_aspects`
  （`qizheng_ephemeris`）：恒星赤纬取 `fixed_star_position` 的目标 TDB
  日期真赤道赤纬，锚点赤纬取 `declination_positions`（十曜、上升、中天）；
  同号判 `Parallel`、偏差 `|d_star−d_point|`，严格异号判 `Contraparallel`、
  偏差 `|d_star+d_point|`；偏差不超过默认 1.2°（可覆盖，须非负有限）时
  每星-锚点对一条，结果按恒星、锚点枚举序；只判断赤纬平行/反平行，不含
  黄经相位、黄纬、落宫、入相/出相或恒星之间赤纬相位。边界：仅领域层
  （星历目标），不修改 `Chart`、既有恒星/赤纬 API、盘面、界面或 LAP；不
  新增更多恒星、恒星之间赤纬相位、黄纬相位等。验证：真实 DE440s 在
  `kJd` 建本命盘，独立重算默认 1.2° 与自定义 5° 的全部 60×12 对，逐项
  比较排序、类别、两方赤纬与 `orb_deg`；令太阳取 Regulus 的视黄经/黄纬
  得精确平行、月亮取 λ+180° 与反号黄纬得精确反平行（orb≈0）；错误路径
  覆盖负/非有限 orb、非有限本命 TDB、非有限黄纬与 provider 失败；三套
  构建零告警、CTest 18/18、19/19、19/19、LAP 通过、文档链接无缺失。见
  [ADR-0269](docs/adr/0269-western-fixed-star-declination-aspects.md)。
- **西洋宫制 Carter Poli-Equatorial（2026-12-27，已实现）**：
  缺口清单“宫制”仍记更多少见宫制未实现。公开定义：Charles E. O. Carter
  在 *Essays on the Foundations of Astrology* 中描述的 Poly/Poli-Equatorial
  宫制——以上升点赤经 `RA_A=atan2(sin A cos ε, cos A)` 为起点，在天赤道
  按赤经每 30° 分宫，再沿时圈投影到黄道
  `λ_i=normalize(atan2(sin RA_i, cos RA_i cos ε))`；宫头 1 等于上升、
  宫头 7 为其对宫，宫头 10 不一定与中天重合。本轮在 `HouseSystem` 末尾
  追加 `Carter`，宫头 1 直接取上升（避免往返投影的 1e-14° 边界误差），
  其余按赤经等分；不依赖半日弧或迭代。边界：仅领域层；应用只加
  "Carter Poli-Equatorial" 名称映射，选择器仍只提供 Placidus/整宫制，
  不新增页面/LAP；不实现 Horizontal、Sunshine、Gauquelin sectors、APC、
  Natural Gradient 等。验证：六个参考地点与 0°/60°N/89°N/240°/70°N 以
  独立赤经投影公式重算宫头，宫宽和 360°、宫头 1 等于上升、对宫 +180°、
  上升落第 1 宫；既有宫制与 `Chart` 不变；三套构建零告警、CTest 18/18、
  19/19、19/19、LAP 通过、文档链接无缺失。见
  [ADR-0268](docs/adr/0268-western-carter-poli-equatorial-house-system.md)。
- **西洋宫制 Savard-A（2026-12-27，已实现）**：
  缺口清单“宫制”仍记更多少见宫制未实现。公开几何定义：卯酉圈自东点
  （赤纬 0）到天顶（赤纬 = 纬度），赤纬为纬度 1/3、2/3 的两条赤纬圈与
  卯酉圈交点为锚点；过锚点与地平圈南北点的位置圈与黄道相交得宫头
  11/12（东侧）与 3/2（西侧镜像）。设东点 `E=(−sin θ, cos θ, 0)`、
  天顶 `Z=(cos φ cos θ, cos φ sin θ, sin φ)`、北点 `N=Z×E`，卯酉圈上
  自东点起弧长 t 的点 `a±=±cos t E+sin t Z` 满足
  `sin t = sin(kφ/3)/sin φ`（k=1,2；赤道极限 sin t = k/3）。位置圈法向
  `m=N×a` 与黄道的交点满足 `P cos λ+Q sin λ=0`（P=m_x，
  Q=m_y cos ε+m_z sin ε），取 `λ0=atan2(−P, Q)` 并按 `v·a` 正负选择
  锚点所在半圆或对半。本轮在 `HouseSystem` 末尾追加 `SavardA`，实现
  宫头 11/12/3/2、宫头 1/4/7/10 取上升/天底/下降/中天与对宫；先校验
  有序黄道象限（1e-9° 容差），失败返回
  `Savard-A house cusps require ordered ecliptic quadrants`；位置圈与
  黄道重合（`|P|+|Q| ≤ 1e-15`）返回错误。边界：仅领域层；应用只加
  "Savard-A" 名称映射，选择器仍只提供 Placidus/整宫制，不新增页面/LAP；
  不实现 Horizontal、Sunshine、Gauquelin sectors、APC、Carter
  Poli-Equatorial、Natural Gradient 等。验证：六个参考地点与
  0°/60°N/89°N 以独立向量公式重算宫头、宫宽和 360°、1/4/7/10 宫头与
  对宫、上升/中天落第 1/10 宫；240°/70°N 顺序退化报错；既有宫制与
  `Chart` 不变；三套构建零告警、CTest 18/18、19/19、19/19、LAP 通过、
  文档链接无缺失。见
  [ADR-0267](docs/adr/0267-western-savard-a-house-system.md)。
- **西洋宫制 Krusinski（Krusinski-Pisa）（2026-12-27，已实现）**：
  缺口清单“宫制”仍记更多少见宫制未实现。公开几何定义：过上升点与天顶
  的大圆（垂直圈）自上升点起每 30° 分十二段（朝北天顶为正、90° 为
  天顶），各分点沿时圈（保持赤经）投到黄道；上升点→宫头 1、
  +30°/+60°→宫头 12/11、天顶→中天/宫头 10、−30°/−60°→宫头 2/3，
  其余对宫加 180°。本轮在 `HouseSystem` 末尾追加 `Krusinski`，以日期
  真赤道向量 `a=(cos A, sin A cos ε, sin A sin ε)`、
  `z=(cos φ cos θ, cos φ sin θ, sin φ)`、
  `u=normalize(z−(z·a)a)`、`p(t)=cos t a+sin t u` 与
  `λ(t)=normalize(atan2(p_y, p_x cos ε))` 求宫头；先校验有序黄道象限
  （1e-9° 容差），失败返回 `Krusinski house cusps require ordered
  ecliptic quadrants`；上升/天顶方向重合或分点落入天球极也返回错误。
  边界：仅领域层；应用只加 "Krusinski" 名称映射，选择器仍只提供
  Placidus/整宫制，不新增页面/LAP；不实现 Horizontal、Savard、
  Sunshine、Gauquelin sectors、APC 等。验证：六个参考地点与
  0°/60°N/89°N 以独立向量公式重算宫头 2/3/11/12、宫宽和 360°、
  1/4/7/10 宫头与对宫、上升/中天落第 1/10 宫；240°/70°N 顺序退化报错；
  既有宫制与 `Chart` 不变；三套构建零告警、CTest 18/18、19/19、19/19、
  LAP 通过、文档链接无缺失。见
  [ADR-0266](docs/adr/0266-western-krusinski-house-system.md)。
- **西洋宫制 Sripati（2026-12-27，已实现）**：
  缺口清单“宫制”仍记更多少见宫制未实现。公开资料把 Sripati 描述为
  传统印度 bhāva-cakra 宫制：先按 Porphyry 宫头 `P_1..P_12`，再取
  相邻 Porphyry 宫头沿顺行黄道弧的中点
  `S_i = P_{i-1} + ((P_i − P_{i-1}) mod 360°)/2`（`P_0 = P_12`）。
  本轮在 `HouseSystem` 末尾追加 `Sripati`，复用内部 Porphyry 辅助求
  `P` 后计算 `S`；上升与中天分别落在第 1/10 宫内部，宫头 1/10 不等于
  上升/中天；四角点不满足有序象限（`normalize(I−A) +
  normalize(D−I) ≠ 180°`，1e-9° 容差）时返回错误，不静默回退。边界：
  仅领域层；应用只增加 "Sripati" 名称映射，选择器仍只提供
  Placidus/整宫制，不新增页面/LAP；其他 15 种宫制、Porphyry 结果与
  `Chart` 不变。验证：六个参考地点的期望宫头由 Porphyry 参考宫头中点
  独立算出（`kAdditionalHouseReference`，1e-4° 容差），另核对 0°/65°N/
  89°N 的中点、宫宽和 360°、上升/中天落宫，以及 240°/70°N 顺序退化
  报错；三套构建零告警、CTest 18/18、19/19、19/19、LAP 通过、文档链接
  无缺失。见
  [ADR-0265](docs/adr/0265-western-sripati-house-system.md)。
- **西洋主限行星至行星（Placidus 比例半日弧）（2026-12-27，已实现）**：
  缺口第 24 域记“仍无行星至行星主限、半日弧/极球法”。ADR-0202/0255
  只求十曜至四角点的日周弧。公开资料给出 Placidus 比例半日弧规则：
  “As the semi-arc of the significator is to its distance from the meridian,
  so is the semi-arc of the place of the aspect to its second distance”，
  弧为 second/first distance 之差；逆向方向交换两星。本轮新增
  `PrimaryDirectionBetween`、`PrimaryDirectionBetweenSet` 与
  `primary_directions_between_bodies(chart, options)`，复用
  `PrimaryDirectionOptions`（默认 1°/年、365.2422 天/年、`InMundo`）。
  每颗星取所在半球半日弧 `SA`（`|H| < DSA` 取 `DSA = 90° + AD`，否则
  `NSA = 90° − AD`）与到该半球子午线的赤道距离 `MD`（上半 `|H|`、下半
  `180° − |H|`）；正向弧 `|MD_p − SA_p × MD_s / SA_s|`、逆向弧交换两星；
  两弧在 `[0,180]`、不互补；正向年非负、逆向年非正，日期按既有时间键
  映射；有序对按 `kBodyOrder` 计 90 条；`InZodiaco` 黄纬视为 0（可非
  有限）。边界：不含 Regiomontanus 极球法、其他半日弧体系、平行/
  反平行、恒星/虚点参与、其他时间键或页面/LAP；不调用星历、不修改
  `Chart`。验证：桩盘逐对独立重算 90 条、太阳—月亮与 水星—金星零弧、
  太阳→水星直接弧=水星子午距、逆向弧=太阳半日弧、交换恒等式、
  InZodiaco/InMundo 差异与黄纬非有限行为、错误路径；真实 DE440s 对
  InMundo 与 InZodiaco 各 90 条逐条独立重算，黄纬全非有限时 InZodiaco
  成功而 InMundo 失败；三套构建零告警、CTest 18/18、19/19、19/19、LAP
  通过、文档链接无缺失。见
  [ADR-0264](docs/adr/0264-western-primary-direction-between-bodies.md)。
- **西洋 Parans 纬度带出生地筛选（2026-12-27，已实现）**：
  缺口第 23 域仍记“出生地邻域/容许度筛选未实现”；ADR-0261 已提供与
  经度无关的纬度带。公开资料把 Parans 视为约 1°–2° 纬度的带状影响，
  该带宽是解释容差而非带的精确几何。本轮新增
  `ParanLatitudeProximityOptions`（`bands` 与 `orb_deg` 默认 1°）、
  `ParanLatitudeProximity`、`ParanLatitudePlaceProximity`、
  `ParanLatitudeProximitySet` 与
  `paran_latitude_proximities(chart, places, options)`：按
  `|带纬度 - 地点纬度| <= orb_deg`（边界包含）匹配，返回地点、命中带、
  距离、最近点（带纬度 + 地点经度）与 `band_index`；地点与输入同序、
  命中按距离升序（同距保持带序）；空列表仍校验 `Chart`/选项并返回
  `band_count`；`orb_deg` 须有限且在 `[0, 180)`；不读 GAST、不调用
  星历、不修改 `Chart` 或既有接口。边界：不含城市名/库、地图底图、
  时间窗、恒星/虚点/中点或页面/LAP。验证：桩盘赤道地点核对回显/地点、
  命中带数量与 `|lat|<=1` 一致、距离与最近点、Sun–Moon 0° 四条带、
  排序、地平纬度带命中、−1° 边界命中、空列表、多地点顺序，负/180°/
  非有限容差、坏 bands 选项与非法地点错误；真实 DE440s 核对三地点与
  容差 1.5° 的命中数量/距离/最近点/带索引/排序、GAST 非有限结果不变、
  空列表与错误；三套构建零告警、CTest 18/18、19/19、19/19、LAP 通过、
  文档链接无缺失。见
  [ADR-0263](docs/adr/0263-western-paran-latitude-proximities.md)。
- **西洋希腊十年起算规则推导（2026-12-27，已实现）**：
  缺口第 15 域记“自动推导起算变体未实现”；公开资料列出争议起算：宗派
  光体受克时改用另一光体、上升度之后的行星、首年小限主星。本轮把可由
  盘面直接求得的三种规则做成显式选项，不写死“受克”判定：新增
  `DecennialsStartRule`（`SectLight`/`OtherLight`/`PlanetAfterAscendant`/
  `AscendantRuler`/`ExplicitFirstRuler`）与 `decennials_start_rule_name`，
  在 `DecennialsOptions`、`DecennialsSet` 末尾追加 `start_rule`。
  `OtherLight` 只取另一光体；`PlanetAfterAscendant` 要求有限上升度并取
  顺行正弧最小者（恰在上升度不计、并列或没有则报错）；`AscendantRuler`
  取上升星座庙主（整宫首年小限主星）；`first_ruler` 显式给出时有效规则
  为 `ExplicitFirstRuler`，与推导规则冲突报错。默认 `SectLight` 与 L1..L4、
  129 个月周期、序列、`day_chart` 不变；不自动判断宗派光体受克、不实现
  其他起算规则、不调用星历、不修改 `Chart`、盘种、界面或 LAP。验证：
  桩盘核对另一光体（昼盘取月、夜盘取日）、上升之后行星（上升 0° 取水星、
  100° 取木星）、上升主星（白羊取火星、金牛取金星）的七项序列与周期，
  以及非法规则/冲突/缺 first_ruler/非有限上升/并列/无行星在上升之后的
  错误；真实 DE440s 盘核对三种推导的序列与 8 个 L1 起止 TDB 与默认盘
  一致，显式回显 `ExplicitFirstRuler`；三套构建零告警、CTest 18/18、
  19/19、19/19、LAP 通过、文档链接无缺失。见
  [ADR-0262](docs/adr/0262-western-decennials-start-rules.md)。
- **西洋 Parans 纬度带（2026-12-27，已实现）**：
  缺口第 23 域记“与经度无关的 Parans 纬度带未实现”；公开资料指出 Paran
  是整条纬线（horizontal band），求解时经度/GAST 在同时成角条件中消去，
  只剩纬度。本轮新增独立接口而不改既有 `parans` 交点口径：新增
  `ParanLatitudeBand`、`ParanLatitudeBandSet` 与
  `paran_latitude_bands(chart, options)`；只读取十曜视黄经/黄纬与真黄赤
  交角求真赤道视 RA/δ，不读取 GAST、地点、角度、宫头、速度或 GMST，
  也不返回经度；角型组合与求法沿用 `parans`（地平×子午、地平×地平，
  至少一个地平角，`first_body < second_body`），地平高度固定为几何 0°；
  `ParanOptions::max_abs_latitude_deg` 默认 89°，结果按纬度、星体、角型
  排序。边界：不实现城市库/名称、地图底图/页面、时间窗、恒星/虚点/中点
  参与或折射/时区修正（出生地筛选后由 ADR-0263 的
  `paran_latitude_proximities` 提供）；不调用星历、不修改 `Chart` 与既有
  `parans`。验证：桩盘 Sun–Moon 6 条带（四条 0° 地平×子午、两条
  ±asin(sqrt(3/5)) 地平×地平）、与 `parans` 纬度一一对应、GAST/角度/
  宫头/地点/速度设为非有限仍相同、上限 30° 只剩四条 0° 带；真实 DE440s
  核对与 `parans` 的多重集一致、GAST 非有限时本接口成功而 `parans` 报错、
  上限 60° 过滤；三套构建零告警、CTest 18/18、19/19、19/19、LAP 通过、
  文档链接无缺失。见
  [ADR-0261](docs/adr/0261-western-parans-latitude-bands.md)。
- **西洋法达第三层细分（2026-12-27，已实现）**：
  缺口第 11 域记“第三层细分未实现”；公开资料只给 L1/L2 规则，没有
  统一第三层。本轮按既有序列与权重规则自行定义并实现：新增
  `FirdariaOptions::max_level`（默认 2，接受 1..3，非法报
  `firdaria max_level must be in 1..3`）、`FirdariaSet::max_level`、
  `FirdariaSubperiod::children` 与 `FirdariaMoment::subsubperiod`。
  `max_level=1` 只返回主周期（无 L2）；`max_level=2` 与既有结果一致；
  `max_level=3` 为每个 L2 生成第三层：Equal 从 L2 主星起沿迦勒底顺序
  七等分（每段 L2 时长/7）；AB 从 L2 主星起沿本命九位主序列循环、
  按参与者法达年数/75 比例分成九段；首段起点对齐 L2 起点、末段终点
  对齐 L2 终点，年龄/TDB 同式；节点主周期细分出的 L2 与行星 L2 同规则；
  `firdaria_at` 在 max_level=3 时回填命中的 `subsubperiod`。边界：不实现
  第四层、其他序列/权重/年长规则；不调用星历、不修改 `Chart`、盘种、
  界面或 LAP。验证：桩盘核对默认不生成 L3、L1-only、Equal/AB/节点
  Equal/节点 AB 的 L2→L3 结构与长度、`firdaria_at` 三级查询、非法
  max_level；真实 DE440s 盘核对 Equal 与 AB+节点细分的 L3 规则与查询；
  三套构建零告警、CTest 18/18、19/19、19/19、LAP 通过、文档链接无缺失。
  见 [ADR-0260](docs/adr/0260-western-firdaria-third-level.md)。
- **西洋希腊十年显式起算主星（2026-12-27，已实现）**：
  缺口第 15 域记“其他起算约定未实现”；公开资料提到从另一光体、上升点
  之后行星或首年小限主星起算等分歧。本轮不自动推导这些变体，而在
  `DecennialsOptions` 末尾追加 `std::optional<ClassicalRuler> first_ruler`
  （默认 `std::nullopt` 按宗派光体）：给出时必须是七古典主星之一，否则
  报 `decennials first_ruler is invalid`；以其为 `sequence[0]`，其余六曜
  按黄经从它起的顺行弧排序（同经报错文案改为 starting ruler）；
  `day_chart` 仍按太阳几何高度判定并回显；L1..L4、129 个月周期、L2 小年
  月数、L3/L4 比例再分与截断全部沿用既有规则，仅序列起点由该选项决定。
  边界：副光体/上升主星/首年小限主星等由调用方用已有领域 API 求定后
  传入，不自动推导（后由 ADR-0262 的 `start_rule` 提供）；不实现其他固定
  序列、其他年制或 LAP/页面；不修改
  `Chart`。验证：桩盘核对日/夜盘默认结果不变、显式太阳（夜盘序列为
  太阳、水星、金星、火星、木星、月亮、土星且 day_chart 仍为 false）、
  显式月亮（日盘为 月亮、土星、太阳、水星、金星、火星、木星）、显式
  土星（日/夜均为 土星、太阳、水星、金星、火星、木星、月亮）、非法枚举
  与同经冲突；真实 DE440s 盘显式土星起算的七项序列、8 个 L1 统治者与
  起止 TDB 独立核对；三套构建零告警、CTest 18/18、19/19、19/19、LAP
  通过、文档链接无缺失。见
  [ADR-0259](docs/adr/0259-western-decennials-explicit-start-ruler.md)。
- **西洋法达 AB 节点主周期细分（2026-12-27，已实现）**：
  缺口第 11 域记“无节点 AB 版本”；ADR-0251 规定 AB 与
  `include_node_subperiods=true` 互斥并报错。本轮给出显式约定并实现：
  AB 下节点主周期开启节点细分时，也按九位参与者比例分成九个子周期，
  从该节点主星起沿本命九位主序列（七曜加南北交点，按昼夜与
  `node_placement` 排定）循环；每位时长为“节点主周期年数 × 参与者
  法达年数 / 75”，九项之和等于节点主周期年数，首段起点与末段终点
  对齐主周期，年龄/TDB 同式；删除原互斥错误检查。默认 AB（未开节点
  细分）节点主周期仍无子周期；经典七等分节点细分（从火星起）与行星
  主周期 AB 结果均不变；`include_nodes=false` 时 AB 仍报错。边界：不
  实现第三层细分、其他年长/轮数规则；不调用星历、不修改 `Chart`、
  盘种、界面或 LAP。验证：桩盘夜盘 AB+节点细分核对南北节点九位顺序
  （北交点为 北交、南交、月、土、木、火、日、金、水；南交点为 南交、
  月、土、木、火、日、金、水、北交）与每段长度/和、`firdaria_at`
  70.1 年命中；真实 DE440s 盘对 9 个主周期均核对 9 个子周期与节点段
  长度/TDB/首子周期查询；三套构建零告警、CTest 18/18、19/19、19/19、
  LAP 通过、文档链接无缺失。见
  [ADR-0258](docs/adr/0258-western-firdaria-ab-node-subperiods.md)。
- **ACG 地图投影（2026-12-27，已实现）**：
  第 23 域“ACG/幸运地图”已有十曜的 40 条地理线（ADR-0201）、地点最近
  距离（ADR-0253），但缺“地图投影”。本轮在 `qizheng` 命名空间新增通用
  投影：`include/qizheng/map_projection.hpp` 的 `MapProjection`
  （`Equirectangular` 等距圆柱 / `Mercator` 墨卡托）、`MapViewport`、
  `MapPoint`、`map_projection_name`、`project_map_point`、
  `project_map_path`，实现位于 `src/map_projection.cpp`（加入
  `qizheng_core`）。x 向东、y 向南、视口内 [0,1]；经度按 360° 周期归一到
  视口（整圈视口 x∈[0,1)，部分视口外 x≥1），纬度不环绕、视口外 y 可在
  [0,1] 外；墨卡托纵坐标用等价式 `asinh(tan φ)`；折线逐点投影并把相邻
  经度差按最短弧展开（跨 ±180° 连续，x 可超 [0,1]）；空折线返回空结果；
  非法枚举/视口（west<east、跨度≤360°、纬度在 [-90,90]、墨卡托纬度严格
  在 (-90,90)）/非有限坐标显式报错。默认视口 [-180,180]×[-80,80]。
  边界：不做城市库、地图底图、椭球、瓦片、裁剪、页面或 LAP；不修改
  `Chart` 与既有 ACG/地方空间线/Parans；调用方可直接把
  `AstrocartographyLine::points` 传给 `project_map_path`。验证：桩盘核对
  等距圆柱/墨卡托公式、部分与跨日界线视口、经度回绕、视口外坐标、折线
  展开、空折线与错误路径；真实 DE440s 盘对 40 条 ACG 线逐点投影并与单点
  投影按 x 模 1、y 全等比较，MC 线经度恒定；三套构建零告警、CTest 18/18、
  19/19、19/19、LAP 通过、文档链接无缺失。见
  [ADR-0257](docs/adr/0257-map-projection.md)。
- **缩放绘制辅助下沉到 libliui（2026-12-27，已迁移）**：
  `app/src/paint.*` 中的 `PageSurface`（页面坐标按 offset+scale 映射到窗口、
  主题颜色/文字样式、宽度测量、填充与 top/row/baseline 文字锚点）属通用
  绘制辅助，已下沉到 libliui 的 header-only
  `include/libliui/ui/scaled_surface.hpp`（`ui::ScaledSurface`，无新 C ABI
  符号；libliui 提交 `f095687`，含 `ui.scaled_surface` 测试，用轻量
  Painter + 公共绘制观察器核对换算、样式/宽度与文字锚点）。qizheng
  `app/src/paint.*` 改为委托：`PageSurface` 保留原构造与 `libliui_result`
  接口，内部持有 `std::expected<ui::ScaledSurface, Error>`；参数无效时方法
  返回对应错误码；`rgb`、`TextAnchor` 与 `draw_section_heading` 等 app 样式
  留在本仓库。`docs/APP.md` 分层表与 README 构建依赖说明已同步。验证：
  libliui 全量 CTest 184/184、文档链接 921/0 缺失；qizheng 三套构建零告警、
  CTest 18/18、19/19、19/19、LAP 冒烟通过。
- **西洋希腊十年 L3/L4（2026-12-27，已实现）**：
  ADR-0170 只实现 L1/L2 并明确不含 L3/L4；第 15 域仍记“L3/L4 未实现”。
  公开资料（astrobot.chat 的 Decennials 条目）说明第三层可按小年比例
  再分，或另用“重复 129 天周期”。本轮选择比例口径并推广到 L4：
  `DecennialsOptions::max_level` 扩为 1..4；每级子周期从父周期主星起按
  同一 `sequence` 轮转最多 7 个，标称长度 = 父周期标称 × 该曜小年 / 129
  （七份之和等于父标称），实际区间截断到父周期实际终点与分析终点中较早
  者；L2 标称仍为各曜小年月数，默认 `max_level = 2` 与既有 L1/L2 结果
  不变；非法层数（如 5）报错；“重复 129 天周期”变体未采用。边界：
  不改 `Chart`、相位表、盘种、界面或 LAP。验证：桩盘核对 L3/L4 顺序、
  比例长度、标称和、末段逐级截断与默认不生成 L3；真实 DE440s 盘核对
  L3/L4 结构与截断；三套构建零告警、CTest 18/18、19/19、19/19、LAP
  通过、文档链接无缺失。见
  [ADR-0256](docs/adr/0256-western-decennials-l3-l4.md)。
- **西洋主限黄道投影（in zodiaco）（2026-12-27，已实现）**：
  ADR-0202 的十曜→四角点主限只有 in-mundo（使用实际视黄纬），范围明确
  不含黄道投影。本轮新增 `PrimaryDirectionFrame`
  （`InMundo`/`InZodiaco`）与 `primary_direction_frame_name`；
  `PrimaryDirectionOptions` 与 `PrimaryDirectionSet` 末尾追加 `frame`
  （默认 `InMundo`）；`InZodiaco` 以视黄经、黄纬 0 求日期真赤道 RA/δ，
  随后复用 ADR-0202 的斜升差、OA/OD、四角点弧与直接/逆向换算。
  黄纬置非有限值不影响 in-zodiaco 结果，in-mundo 仍拒绝；非法 frame
  返回错误。桩盘 40 条按 β=0 独立重算，黄纬 0 星体两模式一致、5° 木星
  至少一角不同；真实 DE440s 盘同样独立核对；不修改 `Chart`、既有盘种/
  界面/LAP。验证：三套构建零告警、CTest 18/18、19/19、19/19、LAP
  通过、文档链接无缺失。见
  [ADR-0255](docs/adr/0255-western-primary-direction-in-zodiaco.md)。
- **民用日期时间工具下沉到 libliui（2026-12-27，已迁移）**：
  `app/src/time_input.*` 中的解析（`YYYY-MM-DDTHH:MM:SS` 或空格分隔，
  秒可带小数）、格式化（小数秒保留三位）、按小时平移（1582 改历跳跃与
  闰年）与 `current_local_civil` 属通用民用日期时间工具，已下沉到 libliui
  的 `include/libliui/ui/civil_datetime.h`、`civil_datetime.hpp` 与
  `src/ui/public/civil_datetime.cpp`（libliui 提交 `b4031e2`，新增 6 个
  C 符号、C/C++ 测试与 ABI 头快照，ABI 实验性方法论同步更新索引、契约
  与词表）。qizheng `app/src/time_input.*` 改为只做类型转换：解析保持
  “只做语法、不校验字段”，平移保留 `1..3000` 年份边界与原有错误文案
  （输入无效 / 结果越界区分通过 0 小时预校验实现），`resolve_civil_time`
  与时间尺度换算仍由 qizheng 自己提供；`app/src/time_input.hpp` 公共
  API 不变，`docs/APP.md` 分层表与 README 构建说明已同步。验证：libliui
  全量 CTest 183/183、文档链接 921/0 缺失、ABI 符号/头/清单/索引门禁
  通过；qizheng 三套构建零告警、CTest 18/18、19/19、19/19、LAP 冒烟
  通过。
- **公共时间尺度下沉到 tyme4cpp 1.3.0（2026-12-27，已迁移）**：
  qizheng 原 `src/ephemeris/time.cpp` 中的 UTC/UT1/TT/TDB 换算、IERS
  闰秒表、GoodStar `qizheng-data` ΔT 年表（Catmull-Rom 插值）与
  TDB−TT 级数具有通用性，且 GoodStar 数据为 CC BY 4.0 公开许可。本轮在
  tyme4cpp 新增 `tyme::time`（`tyme/time/time.h`），qizheng 的
  `qizheng/time.hpp` 公共 API 与行为保持不变，`src/ephemeris/time.cpp`
  改为只做类型转换；原始 ΔT JSON、生成表与生成器移至 tyme4cpp 的
  `data/goodstar-delta-t.json`、`tyme/time/goodstar_delta_t.inc`、
  `tools/generate_goodstar_delta_t.py`，qizheng 不再保存重复文件。
  tyme4cpp 以 minor 1.3.0 发布，新增 `tests/time_tests.cpp`、
  `tests/abi_tests.cpp`，更新 CMake 版本、README、FORK、NOTICE、
  COMPATIBILITY、`docs/TIME-SCALES.md` 与 `tyme/README.md`；qizheng
  更新 CMake 依赖 `tyme 1.3.0`、NOTICE、README、AGENTS、
  `docs/GOODSTAR-DATA.md`、`docs/ASTRONOMY.md`、`docs/APP.md`、
  `third_party/goodstar/README.md` 与 ADR-0001/ADR-0013 后续说明。
  验证：tyme4cpp CTest 3/3（含时间参考值与 ABI 布局测试），qizheng 三套
  构建零警告、CTest 18/18、19/19、19/19、LAP 冒烟通过，两仓库链接无
  缺失；tyme4cpp 安装 1.3.0 后 qizheng 通过 `find_package(tyme 1.3.0
  CONFIG REQUIRED)`。决定与口径见 tyme4cpp `docs/TIME-SCALES.md` 与
  qizheng `docs/GOODSTAR-DATA.md` 的迁移说明。
- **西洋中点间 opposite 极点选项（2026-12-27，已实现）**：
  ADR-0250/0252 的中点对中点相位只比较 direct 对 direct，文档与缺口
  仍记录 opposite 极点独立行未提供；ADR-0165/ADR-0211 的中点相位已有
  `MidpointPole` 与 `include_opposite` 口径。本轮给
  `MidpointToMidpointAspectOptions` 追加 `include_opposite`（默认
  false），给 12/19 锚点的相位结构追加 `MidpointPole pole`、结果集合
  追加 `include_opposite`；开启时对每对中点先列 direct 对 direct，再列
  第一中点 direct 对第二中点 opposite（第二中点黄经 +180° 归一）的
  独立相位，同一对中点最多两条（direct 先行）；不重复相反的 opposite
  组合与 opposite-opposite；默认关闭时旧结果、数量与顺序不变。桩测试
  核对 12 锚点 296/236、19 锚点 3088/2544 条及首末条目与 direct 子序列
  等于默认；真实 DE440s 两处独立重算增加 `include_opposite=true` 选项
  并核对 `pole`。决定见
  [ADR-0254](docs/adr/0254-western-midpoint-to-midpoint-opposite-pole.md)。
  三套构建零警告、CTest（18/18、19/19、19/19）与应用 LAP 启动/输入
  面板冒烟通过；此前 29 条临时 LAP 脚本在重启后已被清理，本轮未逐条
  重跑；本轮未改动应用代码，界面与截图未改动；本地 Markdown 链接无
  缺失。
- **西洋地理线地点最近距离（2026-12-27，已实现）**：
  缺口第 23 域记录占星地理线已有固定 40 条线、地方空间线与 Parans，
  但“城市沿线”未实现。公开占星地理图的常见用法是把行星四线叠在地图
  上查看城市或地点相对线的位置；本领域库不读取城市名称，也不导入城市
  数据。本轮新增 `AstrocartographyProximity`、
  `AstrocartographyProximitySet` 与 `astrocartography_proximities`，
  以调用方 `GeoLocation` 列表为输入，对 `astrocartography` 的采样
  折线用单位向量投影求点到球面短弧的最近点，返回距离、最近点、星体/
  角点、线与段下标；空线跳过、单点线按点、并列取先。不导入城市库、
  不做地图投影。桩测试以十曜全 0°盘核对 MC 经度与 0°/1°/0.5° 距离；
  真实 DE440s 取线中点和 MC 线偏移 1° 地点核对。决定见
  [ADR-0253](docs/adr/0253-western-astrocartography-place-proximities.md)。
  三套构建零警告、CTest（18/18、19/19、19/19）与应用 LAP 启动/输入
  面板冒烟通过；此前 29 条临时 LAP 脚本在重启后已被清理，本轮未逐条
  重跑；本轮未改动应用代码，界面与截图未改动；本地 Markdown 链接无
  缺失。
- **西洋扩展中点与中点相位（2026-12-27，已实现）**：
  ADR-0250 补齐 12 锚点 66 个中点两两五主相位，但 19 锚点扩展中点之间
  的相位仍缺；ADR-0245 已把七赫尔墨斯点接入扩展中点表、扩展中点相位、
  90°盘与折叠盘。公开中点资料以 `X = Y/Z` 讨论中点图像与中点轴关系，
  本仓库按自身较短弧中点与统一五主相位规则扩展。本轮新增
  `ExtendedMidpointToMidpointAspect`、
  `ExtendedMidpointToMidpointAspectSet` 与
  `midpoint_to_midpoint_aspects_extended`，复用
  `MidpointToMidpointAspectOptions`；19 锚点 171 个 direct 中点按
  `chart_midpoints_extended` 顺序两两比较五主相位，默认包含共享组成
  锚点，可显式排除；需要十曜、上升/中天与 `hermetic_lots` 输入；
  不调用星历、不修改既有 12 锚点 API 或 `Chart`。桩测试以月亮 90.4°
  盘核对默认 1544、排除共享 1272、0.5/0.2/0.1 的 1520/920/451 与
  773/434 条，隔离宫头偏移与速度/非太阳黄纬，并覆盖错误路径；真实
  DE440s 独立重算默认、排除共享与 0.5 三种选项。决定见
  [ADR-0252](docs/adr/0252-western-extended-midpoint-to-midpoint-aspects.md)。
  三套构建零警告、CTest（18/18、19/19、19/19）与应用 LAP 启动/输入
  面板冒烟通过；此前 29 条临时 LAP 脚本在重启后已被清理，本轮未逐条
  重跑；本轮未改动应用代码，界面与截图未改动；本地 Markdown 链接无
  缺失。
- **西洋法达节点主周期细分（2026-12-27，已实现）**：
  ADR-0161/ADR-0212 保持“节点主周期不细分”，缺口清单记录节点细分
  未实现。公开法达资料多数把节点主周期视为单个未细分周期；Moira 的
  公开 `timelords.py`（GPL，仅作行为参考，不复制代码）提供
  `include_node_subperiods`（默认 false），为 true 时南北节点主周期也
  分成七个等长行星子周期，子周期从火星在迦勒底序的位置开始循环。
  本轮新增 `FirdariaOptions::include_node_subperiods` 与
  `FirdariaSet::include_node_subperiods`；仅 `Equal` 支持节点细分，
  顺序为火星、太阳、金星、水星、月亮、土星、木星，北交点每段 3/7 年、
  南交点每段 2/7 年；AB 法与开启选项同时使用返回错误；默认关闭时
  旧结果不变。`firdaria_at` 无需改动即可返回节点子周期。桩测试覆盖
  默认关闭、白盘/夜盘南北节点 7 子周期、AfterMars 位置、行星子周期
  不变、查询与错误路径；真实 DE440s 独立核对子周期。决定见
  [ADR-0251](docs/adr/0251-western-firdaria-node-subperiods.md)。
  三套构建零警告、CTest（18/18、19/19、19/19）与应用 LAP 启动/输入
  面板冒烟通过；此前 29 条临时 LAP 脚本在重启后已被清理，本轮未逐条
  重跑；本轮未改动应用代码，界面与截图未改动；本地 Markdown 链接无
  缺失。
- **西洋中点与中点相位（2026-12-27，已实现）**：
  ADR-0165/ADR-0246 的中点相位是“锚点对中点”，缺口仍记录“中点与
  中点相位”。公开中点/宇宙生物学资料以 `X = Y/Z` 讨论中点图像，并
  讨论两个中点轴之间的关系；本仓库此前的 `chart_midpoints` 只把中点
  作为几何点。本轮新增 `MidpointToMidpointAspectOptions`、
  `MidpointToMidpointAspect`、`MidpointToMidpointAspectSet` 与
  `midpoint_to_midpoint_aspects`，对 12 锚点 66 个 direct 中点两两比较
  五主相位，默认包含共享组成锚点，可显式排除；不另列 opposite 极点。
  只读十曜、上升与中天黄经，不调用星历、不修改 `Chart` 或既有中点 API。
  桩与真实 DE440s 测试。三套构建零警告、CTest（18/18、19/19、19/19）
  与应用 LAP 启动/输入面板冒烟通过；此前 29 条临时 LAP 脚本在重启后
  已被清理，本轮未逐条重跑；本轮未改动应用代码，界面与截图未改动；
  本地 Markdown 链接无缺失。
- **西洋月空亡 Lilly 分离与半容许度模型（2026-12-27，已实现）**：
  ADR-0228 只实现后 12°、12.5° 应用容许度的 Lilly 容许度变体，缺口
  仍记录 8.5° 分离条件与 moiety。公开讨论中一则说明称 Lilly 对月亮
  允许 12.5° 应用与 8.5° 分离容许度，另一类讨论把“apply to”定义为
  进入两星共同半容许度并认为走出上一相位共同半容许度才算 separated。
  本轮新增 `LillySeparating`、`LillyMoiety` 两个 `VoidOfCourseModel`，
  追加 `moon_separating_orb_deg`（默认 8.5°）与结果字段
  `previous_aspect`；`LillySeparating` 沿用 `LillyOrb` 并增加分离
  容许度条件，`LillyMoiety` 用 Lilly 七政容许度共同半容许度判断
  分离与入相（入相以离开星座前进入容许度为准）；旧模型结果与名称
  不变；不调用星历、不修改 `Chart`、盘种、界面或 LAP。桩与真实
  DE440s 测试。三套构建零警告、CTest（18/18、19/19、19/19）与应用 LAP
  启动/输入面板冒烟通过；此前 29 条临时 LAP 脚本在重启后已被清理，本轮
  未逐条重跑；本轮未改动应用代码，界面与截图未改动；本地 Markdown 链接
  无缺失。
- **西洋扩展 45°/22.5° 折叠盘（2026-12-27，已实现）**：
  ADR-0210 的 `midpoint_dial` 只覆盖 12 个基础锚点，ADR-0245 已提供
  19 个扩展锚点并接入中点相位与 90°盘，折叠盘仍是 12 锚点。本轮新增
  `ExtendedMidpointDialPosition`、`ExtendedMidpointDialContact`、
  `ExtendedMidpointDialPicture`、`ExtendedMidpointDialTreeEntry`、
  `ExtendedMidpointDialSet` 与 `midpoint_dial_extended`，复用
  `MidpointDialKind` 与 `MidpointDialOptions`；19 个扩展锚点按
  45°/22.5° 取模，接触与中点树沿用盘面倍数匹配并记录数值精确角；需要
  `hermetic_lots` 的全部输入；不修改 `midpoint_dial`、`dial90_extended`、
  `chart_midpoints_extended`、`midpoint_aspects_extended`、
  `hermetic_lots`、`Chart` 或盘种/界面/LAP。桩与真实 DE440s 测试。
  三套构建零警告、CTest（18/18、19/19、19/19）与应用 LAP 启动/输入
  面板冒烟通过；此前 29 条临时 LAP 脚本在重启后已被清理，本轮未逐条
  重跑；本轮未改动应用代码，界面与截图未改动；本地 Markdown 链接无缺失。
- **西洋扩展 90°盘与中点树（2026-12-27，已实现）**：
  ADR-0199 的 `dial90` 只覆盖 12 个基础锚点，ADR-0245/ADR-0246 已把
  19 个扩展锚点接入中点表与中点相位，但 90°盘与中点树仍是 12 锚点。
  本轮新增 `ExtendedDial90Position`、`ExtendedDial90Contact`、
  `ExtendedDial90MidpointPicture`、`ExtendedDial90TreeEntry`、
  `ExtendedDial90Set` 与 `dial90_extended`，复用 `Dial90Options`；
  盘面位置按黄经对 90°取模、`contacts` 记录合/刑/冲硬相位、中点树按
  19 个焦点对不含焦点的两两锚点对求较短弧中点图像；需要
  `hermetic_lots` 的全部输入；不修改 `dial90`、`chart_midpoints_extended`、
  `midpoint_aspects_extended`、`hermetic_lots`、`Chart` 或盘种/界面/LAP。
  桩与真实 DE440s 测试。三套构建零警告、CTest（18/18、19/19、19/19）
  与应用 LAP 启动/输入面板冒烟通过；此前 29 条临时 LAP 脚本在重启后
  已被清理，本轮未逐条重跑；本轮未改动应用代码，界面与截图未改动；
  本地 Markdown 链接无缺失。
- **西洋扩展中点相位（2026-12-27，已实现）**：
  ADR-0245 已提供 19 锚点 171 对扩展中点表，但只算位置；中点相位仍只
  覆盖 12 锚点的 66 个中点。本轮新增 `ExtendedMidpointAspect`、
  `ExtendedMidpointAspectSet` 与 `midpoint_aspects_extended`，复用
  `MidpointAspectOptions` 与 `MidpointPole`；以 19 个扩展锚点的 171 个
  中点为被相位点，触发点取除组成锚点外的 17 个扩展锚点，检查五主
  相位，direct 用较短弧中点、`include_opposite` 可选对点；需要
  `hermetic_lots` 的全部输入；不修改 `midpoint_aspects`、
  `chart_midpoints_extended`、`hermetic_lots`、`Chart` 或盘种/界面/LAP。
  桩与真实 DE440s 测试。三套构建零警告、CTest（18/18、19/19、19/19）
  与应用 LAP 启动/输入面板冒烟通过；此前 29 条临时 LAP 脚本在重启后
  已被清理，本轮未逐条重跑；本轮未改动应用代码，界面与截图未改动；
  本地 Markdown 链接无缺失。
- **西洋含七赫尔墨斯点的扩展中点表（2026-12-27，已实现）**：
  ADR-0160 的中点表覆盖十曜、上升与中天共 12 个锚点的 66 对，仍缺
  更多锚点；项目已有 ADR-0159 的 `hermetic_lots` 七点。本轮新增
  `ExtendedMidpointAnchor`（19 项）、`ExtendedMidpointPosition`、
  `ExtendedMidpointSet`、`chart_midpoints_extended` 与
  `extended_midpoint_anchor_name`，按 `first < second` 枚举 171 对并
  沿用较短弧中点与对点规则；需要 `hermetic_lots` 的全部输入；不修改
  `chart_midpoints`、`MidpointAnchor`/`ChartPoint`、`hermetic_lots`、
  `Chart` 或盘种/界面/LAP。桩与真实 DE440s 测试。三套构建零警告、
  CTest（18/18、19/19、19/19）与应用 LAP 启动/输入面板冒烟通过；此前
  29 条临时 LAP 脚本在重启后已被清理，本轮未逐条重跑；本轮未改动应用
  代码，界面与截图未改动；本地 Markdown 链接无缺失。
- **西洋中世纪小限七赫尔墨斯点精确相位搜索（2026-12-27，已实现）**：
  ADR-0243 把福点/精神点接入小限精确相位搜索，仍只覆盖两点；项目已有
  ADR-0159 的 `hermetic_lots` 七点。本轮新增
  `medieval_profection_hermetic_lot_aspects(chart, options)`，复用
  `MedievalProfectionAspectOptions` 与 `MedievalProfectionLotAspect`，
  直接调用 `hermetic_lots` 取七个目标并按同一解析式求
  `origin ± 30 × age ≡ lot ± exact (mod 360)`，按年龄、`lot`、`aspect`
  排序；需七古典行星、上升、宫头、地球定向、真黄赤交角与地点；不修改
  `Chart`、既有两点接口、`hermetic_lots` 或盘种/界面/LAP。桩与真实
  DE440s 测试。三套构建零警告、CTest（18/18、19/19、19/19）与应用 LAP
  启动/输入面板冒烟通过；此前 29 条临时 LAP 脚本在重启后已被清理，本轮
  未逐条重跑；本轮未改动应用代码，界面与截图未改动；本地 Markdown 链接
  无缺失。
- **西洋中世纪小限福点/精神点精确相位搜索（2026-12-27，已实现）**：
  ADR-0238 的行星目标与 ADR-0240 的上升/中天目标之后，仍缺福点与
  精神点的精确推进相位。福点沿用 ADR-0064 的昼夜公式，精神点沿用
  ADR-0179 的镜像 `2×上升−福点`。本轮新增
  `MedievalProfectionLotAspect` 与
  `medieval_profection_lot_aspects(chart, options)`：复用
  `MedievalProfectionAspectOptions`，对两目标与五主相位解析求
  `origin ± 30 × age ≡ lot ± exact (mod 360)`，按年龄、`lot`、`aspect`
  排序；需太阳/月亮、上升、地球定向、真黄赤交角与地点；不要求其他
  行星或宫头，不修改 `Chart`、既有小限或盘种/界面/LAP。桩与真实
  DE440s 测试。三套构建零警告、CTest（18/18、19/19、19/19）与应用 LAP
  启动/输入面板冒烟通过；此前 29 条临时 LAP 脚本在重启后已被清理，本轮
  未逐条重跑；本轮未改动应用代码，界面与截图未改动；本地 Markdown 链接
  无缺失。
- **西洋宫制 Pullen SD 与 Pullen SR（2026-12-27，已实现）**：
  ADR-0155/0157/0241 已支持 13 种宫制，缺口仍记“更多少见宫制”。
  Walter Pullen 公开的两套正弦宫宽律把两互补黄道象限中较小者的三宫宽
  设为 `x+n,x,x+n`（SD，`n=(90-q)/4`、`x=(q-30)/2`，`q<30°` 修正为
  `q/2,0,q/2`）或 `rx,x,rx`（SR，`x=q/(2r+1)`，`r` 由
  `q r³(2+r)/(2r+1)=180-q` 数值求解），较大象限相应扩张为
  `x+3n,x+4n,x+3n` 或 `xr³,xr⁴,xr³`。本轮新增 `HouseSystem::PullenSD`
  与 `HouseSystem::PullenSR`，在 `house_cusps` 中从既有上升/中天按上述
  宫宽累计宫头；象限顺序不成立时返回错误。测试核对等宫退化
  `q=90°`、12 宫宽和、对宫相等、象限和、SD 差值与零宽修正、SR 比值与
  定义方程，并覆盖 66°N/89°N 与无序象限错误。来源：
  [Pullen Sinusoidal House Systems](https://www.astrolog.org/astrolog/astsine.htm)、
  [Moira Pullen Sinusoidal Admission Doctrine](https://github.com/TheDaniel166/moira/blob/main/wiki/01_doctrines/houses/pullen_sinusoidal_admission_doctrine.md)、
  [Swiss Ephemeris 文档](https://sources.debian.org/src/libswe/2.10.03-3/doc/swisseph.md/)；
  本仓库按公开数学定义自行实现，不复制其代码、数据表或资源。三套构建零
  警告、CTest（18/18、19/19、19/19）与应用 LAP 启动/输入面板冒烟通过；
  此前 29 条临时 LAP 脚本在重启后已被清理，本轮未逐条重跑；应用仅补
  宫位制名称映射，界面与截图未改动；本地 Markdown 链接无缺失。
- **西洋宫制 Vehlow 与 Meridian（2026-12-27，已实现）**：
  ADR-0155/0157 已支持 Placidus、整宫制、Porphyry、Equal、Alcabitius、
  Campanus、Regiomontanus、Koch、Equal(MC)、Morinus、Topocentric 共 11
  种，缺口仍记“更多少见宫制”。公开说明中 Vehlow 是上升点位于第一宫
  中间的等宫变体（宫头 1 = 上升 − 15°，每宫 30°），Meridian（Axial
  Rotation）把天赤道从本地恒星时起每 30° 分十二段并以时圈投影到黄道
  （宫头 10 为中天、宫头 1 为赤道上升点，不依赖纬度）。本轮新增
  `HouseSystem::Vehlow` 与 `HouseSystem::Meridian`，在 `house_cusps`
  中实现上述几何；以六组参考地点（J2000、北京、赤道、60°N、悉尼、
  65°N）独立生成参考宫头并核对全部 12 宫头，另核对 Vehlow 的 30° 等分
  与上升 15°、Meridian 与纬度无关及中天/天底一致、两者 89°N 可计算；
  应用仅补名称映射，选择器、LAP 与截图不变。参考来源：
  [libephemeris-core Vehlow 文档](https://docs.rs/libephemeris-core/1.0.0-beta.1/libephemeris_core/houses/fn.houses_vehlow.html)、
  [公开宫位制说明](https://aminoapps.com/c/astrology42/page/item/house-systems/VoV3_K3FvI3jKY42aMlRwWmNJQqaVd8jEl#1)、
  [Astrodienst 论坛存档](https://www.astro.com/forarch/pdf/1593564616.pdf)；
  本仓库按公开定义自行实现，不复制其代码、数据表或资源。三套构建零
  警告、CTest（18/18、19/19、19/19）与应用 LAP 启动/输入面板冒烟通过；
  此前 29 条临时 LAP 脚本在重启后已被清理，本轮未逐条重跑；应用仅补
  宫制名称映射，界面与截图未改动；本地 Markdown 链接无缺失。
- **西洋中世纪小限上升/中天精确相位搜索（2026-12-27，已实现）**：
  ADR-0238 的连续度数小限精确相位搜索只覆盖本命七古典行星，并明确
  “上升/中天或其他点的相位”不在该轮范围。本轮沿用同一解析口径，
  新增 `MedievalProfectionAngleAspect` 与
  `medieval_profection_angle_aspects(chart, options)`：复用
  `MedievalProfectionAspectOptions`，对先上升后中天两目标解析求
  `origin ± 30 × age ≡ angle ± exact (mod 360)`，返回
  `[0, max_age_years]` 内全部事件，按年龄、`point`、`aspect` 枚举序；
  事件含 point/aspect/age_years/jd_tdb/progressed_longitude_deg；上升与
  中天均须有限（显式起点不豁免）；不要求七古典行星、宫头、速度、黄纬、
  相位表、地点或地球定向，不调用星历、不修改 `Chart`、既有小限或
  盘种/界面/LAP。桩与真实 DE440s 测试。三套构建零警告、CTest（18/18、
  19/19、19/19）与应用 LAP 启动/输入面板冒烟通过；此前 29 条临时 LAP
  脚本在重启后已被清理，本轮未逐条重跑；本轮未修改应用界面；本地
  Markdown 链接无缺失，应用界面与截图未改动。
- **西洋中世纪小限整盘旋转点列表（2026-12-27，已实现）**：
  ADR-0198 的连续度数小限只返回起点推进后的单一黄经，
  ADR-0238 的相位搜索也只给事件而不给整盘锚点，两者都记明
  “整盘旋转点列表”未实现。本轮复用
  `medieval_profection_at` 的 `shift_deg`，新增
  `MedievalProfectionPoint` 与
  `medieval_profection_points(chart, target_jd_tdb, options)`：把本命
  十曜（含天王、海王、冥王）、上升与中天统一加 `shift_deg` 并归一到
  `[0, 360)`，按 `ChartPoint` 枚举序返回 12 项；十曜须齐全且黄经有限、
  上升/中天须有限；不旋转宫头或其他虚点，不读取宫头/速度/黄纬/相位/
  地点或地球定向，不调用星历、不修改 `Chart`、既有小限或盘种/界面/
  LAP。桩与真实 DE440s 测试。三套构建零警告、CTest（18/18、19/19、
  19/19）与应用 LAP 启动/输入面板冒烟通过；此前 29 条临时 LAP 脚本在
  重启后已被清理，本轮未逐条重跑；本轮未修改应用界面；本地 Markdown
  链接无缺失，应用界面与截图未改动。
- **西洋中世纪小限精确相位搜索（2026-12-27，已实现）**：
  ADR-0198 已实现中世纪连续度数小限的推进位置与年主，并明确不实现
  “推进点与本命星体的精确相位搜索”，但公开资料把该方法主要用于确定
  推进与星体的精确相位时刻。沿用 ADR-0198 的 30°/年连续推进口径，新增
  `MedievalProfectionAspectOptions`、`MedievalProfectionAspect` 与
  `medieval_profection_aspects(chart, options)`：起点默认本命上升（或
  显式 origin），对七古典行星与合/六合/刑/拱/冲五主相位解析求
  `origin ± 30 × age ≡ planet ± exact (mod 360)`，返回
  `[0, max_age_years]` 内事件（`max_age_years` 默认 100、`year_days`
  默认 365.2422）；事件含 body/aspect/age/jd_tdb/progressed_longitude；
  只读取本命时刻、七古典黄经与（默认）上升点，不要求宫头/中天/速度/
  相位表/地点/地球定向，不调用星历、不修改 `Chart`、既有小限或盘种/
  界面/LAP。桩与真实 DE440s 测试。三套构建零警告、CTest（18/18、
  19/19、19/19）与应用 LAP 启动/输入面板冒烟通过；此前 29 条临时 LAP
  脚本在重启后已被清理，本轮未逐条重跑；本轮未修改应用界面；本地
  Markdown 链接无缺失，应用界面与截图未改动。
- **西洋未受干预的身体围困（围攻虐待）（2026-12-27，已实现）**：
  ADR-0187/0230 已有身体围困（火土、金木），ADR-0235 已有第三星干预
  光线，但“身体围困在没有第三星光线介入时才构成围攻虐待”的组合判定
  尚未固化。公开的 Demetra George《Ancient Astrology in Theory and
  Practice》第 49 章中文介绍
  （[古典占星技法｜光线围攻](https://sectastrology.com/enclosure/)）
  指出被两个凶星围攻且无其他行星光线阻挡/干预时构成“围攻虐待”
  （Maltreatment by enclosure）。新增
  `UnmitigatedBesiegementOptions` 与
  `unmitigated_besiegements(chart, options)`：按 `pair` 调
  `besiegements`/`benefic_besiegements` 求身体围困，再以同一 `pair`
  调 `enclosure_interventions`；目标出现在干预结果中则过滤，其余原样
  返回；`body_orb_deg` 默认 12°、`intervention_orb_deg` 默认 7°；不改
  既有 API、不评分、不处理光线围困/遏制/其他救应；只读取七古典黄经。
  桩与真实 DE440s 测试。三套构建零警告、CTest（18/18、19/19、19/19）与
  应用 LAP 启动/输入面板冒烟通过；此前 29 条临时 LAP 脚本在重启后已被
  清理，本轮未逐条重跑；本轮未修改应用界面；本地 Markdown 链接无缺失，
  应用界面与截图未改动。
- **西洋遏制（containment，perischesis）（2026-12-27，已实现）**：
  ADR-0187/0191/0230/0233/0234/0235 已有五种围攻与围困干预，但
  “单颗行星向目标两侧发两条光线”的遏制尚未实现。公开的 Demetra
  George《Ancient Astrology in Theory and Practice》第 49 章中文介绍
  （[古典占星技法｜光线围攻](https://sectastrology.com/enclosure/)）
  与 Porphyry 例子（月亮处女、火星白羊向狮子发三分、向天秤发对冲）
  说明遏制通过整宫/星座相位实现，每个行星发出 7 条光线。新增
  `Containment` 与 `containments(chart)`：包围星光线落点为其星座
  ±2/±3/±4/6 个星座（六合/刑/拱/冲，不含合相）；目标星座前后相邻
  星座都落在落点上即报告，记录两侧星座与相位；只读取七古典黄经，
  不使用度数容许度/速度/相位表，不检查第三星干预，不评分；不修改
  `Chart`、既有五种围攻/干预、盘种、界面或 LAP。桩与真实 DE440s 测试。
  三套构建零警告、CTest（18/18、19/19、19/19）与应用 LAP 启动/输入面板
  冒烟通过；此前 29 条临时 LAP 脚本在重启后已被清理，本轮未逐条重跑；
  本轮未修改应用界面；本地 Markdown 链接无缺失，应用界面与截图未改动。
- **西洋围困干预（enclosure intervention）（2026-12-27，已实现）**：
  ADR-0187/0191/0230/0233/0234 已有五种围攻判定，但“第三颗星的光线
  打破围困”的 Porphyry 传统干预尚未实现。公开的 Porphyry/Antiochus
  摘录（“There is ‘intervention’ when a star casts his ray into the
  intermediate degrees”）与 Demetra George《Ancient Astrology in
  Theory and Practice》第 49 章的转述
  （[古典占星技法｜光线围攻](https://sectastrology.com/enclosure/)）
  说明目标两侧约 7° 区间被第三颗星的光线射入即为干预；Moira Lexicon
  亦概括为“another planet casts a ray into the space between”。新增
  `EnclosureInterventionOptions`、`EnclosureIntervention` 与
  `enclosure_interventions(chart, options)`；只检查合/六合/刑/拱/冲
  五主要相位，误差不超过 `orb_deg`（默认 7°）即记录光线落点/有向偏移/
  绝对偏差；不判定围困本身、不限定干预星为吉星、不评分；只读取七古典
  黄经，不读取速度/相位表/宫头/角度/地点；不修改 `Chart`、既有五种
  围攻、盘种、界面或 LAP。桩与真实 DE440s 测试。三套构建零警告、
  CTest（18/18、19/19、19/19）与应用 LAP 启动/输入面板冒烟通过；此前
  29 条临时 LAP 脚本在重启后已被清理，本轮未逐条重跑；本轮未修改应用
  界面；本地 Markdown 链接无缺失，应用界面与截图未改动。
- **西洋 al-Biruni 光线围困（2026-12-27，已实现）**：
  ADR-0233 已实现 al-Biruni §500 的星座层面身体围困，但同一公开转述的
  “besieged by the rays”尚未实现。公开的
  [Skyscript Astrology Forum](https://skyscript.co.uk/forums/viewtopic.php?t=156)
  引述（al-Biruni《占星学入门》§500，trans. R. Ramsay Wright, 1934）：
  “when in front of it is another in sextile or quartile and another is
  behind it in like aspect”；[Moira Lexicon: Besiegement](https://moira-astro.com/lexicon/besiegement)
  转述相同。与 ADR-0191 的 Sahl 分离—入相口径（合/刑/冲）不同，本条只
  用六合与刑、只看当前前后位置。新增 `AlBiruniRayBesiegementOptions`、
  `AlBiruniRayBesiegement` 与 `al_biruni_ray_besiegements(chart,
  options)`：前后有向黄经差与精确角的绝对差不超过容许度（默认 6°/7°，
  须分别小于 60°/90°）；夹持星可互换、同侧或一六合一刑不报告；
  六合与刑同时满足取两侧误差和较小者；只读取七古典黄经，不读取速度/
  相位表/宫头/角度/地点；不修改 `Chart`、既有四种围攻、盘种、界面或
  LAP。桩与真实 DE440s 测试。三套构建零警告、CTest（18/18、19/19、
  19/19）与应用 LAP 启动/输入面板冒烟通过；此前 29 条临时 LAP 脚本在
  重启后已被清理，本轮未逐条重跑；本轮未修改应用界面；本地 Markdown
  链接无缺失，应用界面与截图未改动。
- **西洋 al-Biruni 围合（2026-12-27，已实现）**：
  ADR-0187/0191/0230 已提供火土身体夹宫（12°）、Sahl 光线围攻与吉星
  围合（12°），但 al-Biruni 的星座层面围困尚未实现。公开的
  [Moira Lexicon: Besiegement](https://moira-astro.com/lexicon/besiegement)
  转述与 [Skyscript Astrology Forum](https://skyscript.co.uk/forums/viewtopic.php?t=156)
  引述（al-Biruni《占星学入门》§500，trans. R. Ramsay Wright, 1934）
  说明：目标在某星座被其前后相邻星座的两颗行星环绕，或三颗同星座时
  黄经居中者为身体围困；双凶之间为凶、双吉之间为吉。新增
  `AlBiruniBesiegementKind`（`SameSign`/`NeighbouringSigns`）、
  `AlBiruniBesiegementPair`（`Malefics`/`Benefics`）、
  `AlBiruniBesiegement`、`AlBiruniBesiegementOptions` 与
  `al_biruni_besiegements`；同星座要求目标严格位于两颗夹持星之间，
  相邻星座要求两颗夹持星分处目标星座前后相邻星座；只读取七古典黄经，
  不检查相位/光线、救应/解除、距离容差、偶然尊贵，不评分、不并入
  偶然尊贵；不修改 `Chart`、既有三种围攻、盘种、界面或 LAP。桩与
  真实 DE440s 测试。三套构建零警告、CTest（18/18、19/19、19/19）与应用
  LAP 启动/输入面板冒烟通过；此前 29 条临时 LAP 脚本在重启后已被清理，
  本轮未逐条重跑；本轮未修改应用界面；本地 Markdown 链接无缺失，应用
  界面与截图未改动。
- **恒星黄道接入 ChartOptions 与 build_chart（2026-12-27，已实现）**：
  ADR-0231 已提供 `sidereal_chart`，但 `ChartOptions`/`build_chart` 尚未
  有恒星模式。为避免 `western.hpp` 与 `ayanamsa.hpp` 的循环包含，先把
  `AyanamsaSystem`/`AyanamsaKind` 拆到共享头
  `qizheng/ayanamsa_types.hpp`；新增 `SiderealOptions` 与
  `ChartOptions::sidereal`（默认 false）；`build_chart` 启用时先建热带
  盘，再清空副本的恒星标记并调用 `sidereal_chart`，输出标记记录实际
  体系/平真；`sidereal_chart` 标记成功结果并拒绝已标记输入，防止重复
  转换。默认关闭保持既有行为；应用界面/LAP 与各盘种选择器仍不提供
  开关。桩与真实 DE440s 测试。三套构建零警告、CTest（18/18、19/19、
  19/19）与应用 LAP 启动/输入面板冒烟通过；此前 29 条临时 LAP 脚本在
  重启后已被清理，本轮未逐条重跑；本轮未修改应用界面；本地 Markdown
  链接无缺失，应用界面与截图未改动。
- **西洋恒星黄道接入 Chart（2026-12-27，已实现）**：
  ADR-0216 的 ayanamsa 只提供独立黄经换算，未接入 `Chart`。新增
  `sidereal_chart` 以 `chart.request.jd_tt` 与显式体系/平真把十曜黄经、
  星座、视黄经速度（减 ayanamsa 中心差分速率并重算逆行）、上升/中天
  与宫头转换为恒星黄经；保留相位、落宫、黄纬、请求与源 Chart。不改
  `Chart` 布局或 `build_chart`，不含 `ChartOptions`/盘种/界面/LAP。
  桩与真实 DE440s 测试。三套构建零警告、CTest（18/18、19/19、19/19）
  与应用 LAP 启动/输入面板冒烟通过；此前 29 条临时 LAP 脚本在重启后
  已被清理，本轮未逐条重跑；本轮未修改应用界面；本地 Markdown 链接
  无缺失，应用界面与截图未改动。
- **西洋吉星围合（benefic besiegement）（2026-12-27，已实现）**：
  公开 Moira Lexicon 说明较广的 Hellenistic 围攻包括两颗吉星（金星、
  木星）围合，作为保护而非凶兆；公开资料还对 Porphyry 7° 距离、
  al-Biruni 同星座/相邻星座及六合/刑光线、救应/解除等分支有不同表述。
  本轮只新增身体夹持的吉星版本 `benefic_besiegements`，复用身体夹宫
  的 `Besiegement`/`BesiegementOptions` 与黄经几何，以金星、木星为
  夹持星；不评分、不并入偶然尊贵；不实现其他围攻口径或解除。真实
  DE440s 与桩测试。三套构建零警告、CTest（18/18、19/19、19/19）与应用
  LAP 启动/输入面板冒烟通过；此前 29 条临时 LAP 脚本在重启后已被清理，
  本轮未逐条重跑；本轮未修改应用界面；本地 Markdown 链接无缺失，应用
  界面与截图未改动。
- **西洋星历层尊贵合计（2026-12-27，已实现）**：
  核心 `dignity_totals` 只含核心偶然分，星历偶然扩展（ADR-0227）的
  节点/恒星分未进入任何合计。新增星历层
  `dignity_totals_with_ephemeris`：必然/互容取核心合计，偶然取
  `accidental_dignities_with_ephemeris` 总分并替换核心偶然；结果保留
  `bodies`、星历偶然明细、选项与节点取法。核心合计不变，仍不调用
  星历。真实 DE440s 测试。三套构建零警告、CTest（18/18、19/19、19/19）
  与应用 LAP 启动/输入面板冒烟通过；此前 29 条临时 LAP 脚本在重启后
  已被清理，本轮未逐条重跑；本轮未修改应用界面；本地 Markdown 链接
  无缺失，应用界面与截图未改动。
- **西洋月空亡 Lilly 容许度变体（2026-12-27，已实现）**：
  现有 ADR-0218 月空亡只按“离开星座前完成精确托勒密相位”。公开讨论
  对 Lilly 口径存在差异：一种解释把月亮星座内前 18° 与后 12° 分开，
  后 12° 用 12.5° 应用容许度对另一星座首十度行星检查应用相位（即使
  精确在换星座后）；同一来源还提到 8.5° 分离条件，Lilly 另称月亮在
  金牛、巨蟹、射手、双鱼空亡时仍“somewhat”实现。另有工具只以精确
  成相结束空亡。新增可选 `VoidOfCourseModel::LillyOrb`，默认
  `Perfection` 保持旧结果；`VoidOfCourseOptions` 增 `model`、
  `moon_applying_orb_deg`（默认 12.5°，<180°），结果增 `model`、
  `next_aspect_after_sign_exit` 与 `sign_mitigation`（四星座仅标记）；
  后 12° 且默认无结果时，按另一星座首十度（<10°）与应用弧距
  ≤容许度（含边界）取最早相位；前 18° 不追加。不含 8.5° 分离条件、
  moiety/半容许度或其他历史变体。桩与真实 DE440s 测试。三套构建零
  警告、CTest（18/18、19/19、19/19）与应用 LAP 启动/输入面板冒烟通过；
  此前 29 条临时 LAP 脚本在重启后已被清理，本轮未逐条重跑；本轮未
  修改应用界面；本地 Markdown 链接无缺失，应用界面与截图未改动。
- **西洋偶然尊贵星历扩展（月球交点与固定恒星合相）（2026-12-27，已实现）**：
  偶然尊贵在 ADR-0224 后仍缺交点与固定恒星。公开 Lilly 1647 表：与
  龙首（北交点）部分相 +4、龙尾（南交点）部分相 -4；与 Regulus（6°
  以内）+6、Spica（5° 以内）+5、Algol（5° 以内）-5。这些项需要月球
  交点与恒星位置，核心 `accidental_dignities` 不调用星历，故新增星历层
  `accidental_dignities_with_ephemeris`，在基础结果上追加五个枚举项；
  节点由显式 `NodeModel` 从 `provider.lunar_points` 取，恒星由既有
  `fixed_star_position` 取日期视黄经；节点使用严格小于、恒星使用不超过
  （含等号），阈值可覆盖且 <180°；不包含黄纬、入相/出相、恒星之间
  相位、其他恒星或更深 Lilly 项。桩与真实 DE440s 测试。三套构建零
  警告、CTest（18/18、19/19、19/19）与应用 LAP 启动/输入面板冒烟通过；
  此前 29 条临时 LAP 脚本在重启后已被清理，本轮未逐条重跑；本轮未修改
  应用界面；本地 Markdown 链接无缺失，应用界面与截图未改动。
- **西洋任意度数、中天与宫头宫神星（2026-12-27，已实现）**：
  Lilly 定义“某宫宫神星是宫头度数上尊贵最多者”，原有五处
  `almuten_figuris` 不含任意黄经、中天或十二宫宫头。新增
  `almuten_of_degree`、`midheaven_almuten`、`house_almutens` 与
  `DegreeAlmuten`、`HouseAlmutenSet`，复用 `score_degree` 的必然
  尊贵权重，并列者按枚举顺序全部返回；中天取
  `Chart::angles.midheaven_deg`，宫头取
  `Chart::houses.cusp_longitudes_deg[0..11]`；昼夜沿用太阳几何高度；
  不要求七曜完整、宫头有序或速度/相位；不包含日主/时主/宫位加权
  （公开 Moira 标准中的日主 +7/时主 +6 标注无法追溯来源）、宫神星
  加重或偶然尊贵，不改变五处 `almuten_figuris`。桩与真实 DE440s
  测试。三套构建零警告、CTest（18/18、19/19、19/19）与应用 LAP 启动/
  输入面板冒烟通过；此前 29 条临时 LAP 脚本在重启后已被清理，本轮未
  逐条重跑；本轮未修改应用界面；本地 Markdown 链接无缺失，应用界面与
  截图未改动。
- **西洋尊贵合计（必然、互容与偶然）（2026-12-27，已实现）**：
  必然评分与偶然评分此前是分开的 API，互容分值未并入任何合计。公开
  Lilly 表与 Moira 标准：互容双方按同类型计分——庙互容每个方向 +5、
  旺互容每个方向 +4；混合庙/旺不构成同类型互容，三分/界/十度互惠
  不计；互容不要求成相。新增 `DignityTotalOptions`、`DignityTotal`、
  `DignityTotalSet` 与 `dignity_totals`，合计
  `dignity_scores`（必然）、同类型庙/旺互容（经 `receptions` 筛选）
  与 `accidental_dignities`（偶然），保留三项分解与总分；可关闭互容
  项。不含宫位/日主/时主、中天宫神星、宫神星加重、交点/固定恒星
  合相及其他 Lilly 项。桩与真实 DE440s 测试。三套构建、CTest、应用
  LAP 冒烟通过。三套构建零警告、CTest（18/18、19/19、19/19）与应用
  LAP 启动/输入面板冒烟通过；此前 29 条临时 LAP 脚本在重启后已被清理，
  本轮未逐条重跑；本轮未修改应用界面；本地 Markdown 链接无缺失，应用
  界面与截图未改动。
- **西洋偶然尊贵：吉凶星部分相成相与火土夹宫（2026-12-27，已实现）**：
  缺口偶然尊贵在 ADR-0223 后仍缺成相与围攻项。公开 Lilly 1647 表：
  与吉星（金星、木星）合/拱/六合分别 +5/+4/+3，与凶星（火星、土星）
  合/冲/刑分别 -5/-4/-3；部分相按与精确相位残差严格小于 1°（可由
  `partile_orb_deg` 覆盖，限制 <30° 以保证每颗见证星至多匹配一个
  角度）。被火星与土星身体夹宫计 -5，沿用项目 `besiegements` 的 12°
  入口默认，由 `besiegement_orb_deg` 覆盖。新增七个枚举项、组件的
  `witness`、选项开关与阈值；自排除、多见证星均可计。不并入互容、
  交点、固定恒星、光线围攻、喜乐/宗派与宫位/日主/时主。桩与真实
  DE440s 测试。三套构建零警告、CTest（18/18、19/19、19/19）与应用
  LAP 启动/输入面板冒烟通过；此前 29 条临时 LAP 脚本在重启后已被清理，
  本轮未逐条重跑；本轮未修改应用界面；本地 Markdown 链接无缺失，应用
  界面与截图未改动。
- **西洋偶然尊贵基础评分（2026-12-27，已实现）**：
  缺口“尊贵评分与宫神星”明确不含偶然尊贵。公开 Lilly 1647 偶然尊贵
  表包含宫位、顺逆、快慢、太阳距离、月盈亏、吉凶星部分相、互容、
  交点、固定恒星与围攻等多类 testimonies，权重相互独立。本轮先实现
  只依赖黄经、速度、宫位与太阳距离的基础六类：宫位 1/10 +5、4/7/11
  +4、2/5 +3、9 +2、3 +1、6/8 -2、12 -5；非日月顺行 +4 逆行 -5
  （留不计）；七曜相对 Lilly 平均日行快 +2 慢 -2（恰等不计）；太阳
  不计，其余六曜日核 +5、焦伤 -5、光束下 -4、远离太阳 +5；月盈 +2
  月亏 -2（朔/望不计）；水金西入 +2 东出 -2、火木土东出 +2 西入 -2
  （合/冲不计）。不并入成相、互容、交点、恒星、围攻、喜乐/宗派与
  宫位/日主/时主，不称为完整 Lilly 总分。新增 `AccidentalDignityKind`、
  `AccidentalDignityComponent`、`AccidentalDignity`、
  `AccidentalDignityOptions`、`AccidentalDignitySet`、
  `accidental_dignity_kind_name` 与 `accidental_dignities`；桩与真实
  DE440s 测试。三套构建零警告、CTest（18/18、19/19、19/19）与应用
  LAP 启动/输入面板冒烟通过；此前 29 条临时 LAP 脚本在重启后已被清理，
  本轮未逐条重跑；本轮未修改应用界面；本地 Markdown 链接无缺失，应用
  界面与截图未改动。
- **西洋行星黄经相位（oriental/occidental）（2026-12-27，已实现）**：
  缺口“其他古典参数”列有 oriental/occidental。公开定义：行星在黄道
  序上先于太阳（从行星到太阳的顺行角距小于 180°）为 oriental/东出/
  晨星，后于太阳（180°–360°）为 occidental/西入/昏星；合与冲无法按
  黄经序判定，记未定。DeVore 与后世资料另有“升起/落下早于或晚于
  太阳”的表述，以及月亮按盈亏的独立定义；Lilly 等对优等/劣等行星给
  相反吉凶极性。本轮固定黄经序口径，只含水、金、火、木、土，不并入
  升落时刻/赤纬、月亮盈亏、吉凶加权或水星有效宗派。新增
  `PlanetaryPhaseKind`、`PlanetaryPhase`、`PlanetaryPhaseSet`、
  `planetary_phase_kind_name`、`planetary_phase_at` 与
  `planetary_phases`；桩与真实 DE440s 测试。三套构建零警告、CTest
  （18/18、19/19、19/19）与应用 LAP 启动/输入面板冒烟通过；此前 29 条
  临时 LAP 脚本在重启后已被清理，本轮未逐条重跑；本轮未修改应用界面；
  本地 Markdown 链接无缺失，应用界面与截图未改动。
- **西洋宗派半球与 hayz（2026-12-27，已实现）**：
  缺口“其他古典参数”列有 hayz。公开资料：halb 为行星位于与其宗派
  相合的半球——al-Biruni/Frawley 口径下昼生星昼盘在上、夜盘在下，
  夜生星相反（与太阳同侧/异侧）；hayz 在 halb 基础上要求所在星座
  性别与行星自身性别一致（阳性星座为火/风六星座，阴性为土/水六星座；
  日、火、木、土为阳性，月、金为阴性）；水星为中性，不取 halb/hayz。
  存在按行星宗派取星座性别、加“星盘宗派一致”第三测试或按晨昏星
  补判水星的差异口径，本轮不并入。新增 `PlanetaryGender`、
  `PlanetaryHayz`、`HayzSet` 与 `planetary_hayz`；把太阳高度几何抽为
  `geometric_altitude_deg` 供共享；桩与真实 DE440s 测试。三套构建零
  警告、CTest（18/18、19/19、19/19）与应用 LAP 启动/输入面板冒烟通过；
  此前 29 条临时 LAP 脚本在重启后已被清理，本轮未逐条重跑；本轮未修改
  应用界面；本地 Markdown 链接无缺失，应用界面与截图未改动。
- **西洋真莉莉丝与月球近地点（2026-12-27，已实现）**：
  缺口“星体与点”只有交点与平莉莉丝，尚无真莉莉丝与近地点。公开
  资料把真莉莉丝定义为主张的月球瞬时轨道密切远地点，而非小行星莉莉丝
  或平远地点；近地点是对应远地点的 180° 对点。本轮在 DE440 地心月球
  状态上用 DE440 地月引力常数求偏心率向量，取反方向为密切远地点，
  经真交点同款岁差/章动归算后投影真黄道；`LunarPoints` 追加
  `true_apogee_deg`，`LunarPointKind` 追加 `TrueLilith`、`MeanPerigee`、
  `TruePerigee`，结果扩展为六点；速度仍为三点中心差分。桩测试与真实
  DE440s 核对六点接线，`jpl_test` 在 J2000 用独立状态公式核对远地点
  黄经。三套构建零警告、CTest（18/18、19/19、19/19）与应用 LAP 启动/
  输入面板冒烟通过；此前 29 条临时 LAP 脚本在重启后已被清理，本轮未
  逐条重跑；本轮未修改应用界面；本地 Markdown 链接无缺失，应用界面与
  截图未改动。
- **西洋古典喜乐宫与昼夜宗派（2026-12-27，已实现）**：
  缺口 P1 古典尊贵与判断的“其他古典参数”尚未覆盖喜乐宫与宗派。
  公开传统喜乐表：太阳 9、月亮 3、水星 1、金星 5、火星 6、木星 11、
  土星 12；宗派：日、木、土为昼生，月、金、火为夜生，水星为共。
  本轮不并入其他喜乐表变体或尊贵加权、hayz、oriental/occidental。
  新增 `PlanetaryJoy`、`PlanetaryJoySet`、`planetary_joy_house`、
  `planetary_joys` 与 `ChartSect`、`SectMembership`、`SectStatus`、
  `PlanetarySect`、`SectSet`、`chart_sect_name`、
  `sect_membership_name`、`sect_status_name`、`planetary_sects`；
  喜乐实际落宫用 `house_of_longitude` 重算，宗派用太阳几何高度；
  两者不调用星历、不修改 `Chart`。桩测试覆盖喜乐表、宫头边界、
  忽略字段与错误路径，以及昼/夜盘的宗派状态；真实 DE440s 用宫头
  重算与古典尊贵昼夜标志交叉核对。三套构建零警告、CTest
  （18/18、19/19、19/19）与应用 LAP 启动/输入面板冒烟通过；此前 29 条
  临时 LAP 脚本在重启后已被清理，本轮未逐条重跑；本轮未修改应用界面；
  本地 Markdown 链接无缺失，应用界面与截图未改动。
- **西洋月空亡（传统/现代范围）（2026-12-27，已实现）**：
  缺口 P1 古典尊贵与判断的“其他古典参数”列有月空亡。公开定义：
  月亮离开当前星座前不再与任何参与星体形成托勒密主要入相，即空亡；
  传统范围为七古典行星，现代范围追加天王、海王、冥王。本轮不合并
  Lilly 的 moiety/半容许度口径与金牛/巨蟹/射手/双鱼例外，也不计
  次相位。新增 `VoidOfCourseScope`、`VoidOfCourseOptions`、
  `VoidOfCourseAspect`、`VoidOfCourseResult`、
  `void_of_course_scope_name` 与 `void_of_course_moon`；用当前黄经与
  速度线性推算未来精确相位，当前精确相位不算入相，精确相位恰落边界
  时不计数。桩测试覆盖空亡/非空亡、现代范围隔离、分离中的精确相位、
  近边界、忽略字段与错误路径；真实 DE440s 对两种范围独立重算最早
  相位。三套构建零警告、CTest（18/18、19/19、19/19）与应用 LAP 启动/
  输入面板冒烟通过；此前 29 条临时 LAP 脚本在重启后已被清理，本轮未
  逐条重跑；本轮未修改应用界面；本地 Markdown 链接无缺失，应用界面与
  截图未改动。
- **西洋太阳附近状态（日核/焦伤/光束下）（2026-12-27，已实现）**：
  缺口 P1 古典尊贵与判断的“其他古典参数”尚无太阳附近状态。公开的
  Lilly 口径以行星与太阳角距区分日核（17′内）、焦伤（8°30′内）、
  光束下（17°内）与无；不同作者的阈值与边界不完全一致，因此把阈值
  暴露为 `SolarProximityOptions` 并明确包含优先级。新增
  `SolarProximityKind`、`SolarProximityOptions`、`SolarProximity`、
  `SolarProximitySet`、`solar_proximity_kind_name`、
  `solar_proximity_at` 与 `solar_proximities`：只按黄经最短角距分类，
  不要求同星座；盘级结果按 `kBodyOrder` 去掉太阳；不读取黄纬、速度、
  宫头、角度、地点、相位、`Chart::aspects` 或 GMST，不调用星历、不修改
  `Chart`、盘种或界面。桩测试覆盖 9 组边界、回绕、盘级顺序、忽略字段、
  自定义阈值与错误路径；真实 DE440s 独立重算角距与分类。三套构建零
  警告、CTest（18/18、19/19、19/19）与应用 LAP 启动/输入面板冒烟通过；
  此前 29 条临时 LAP 脚本在重启后已被清理，本轮未逐条重跑；本轮未修改
  应用界面；本地 Markdown 链接无缺失，应用界面与截图未改动。
- **恒星黄道 ayanamsa（Fagan/Bradley 与 Lahiri）（2026-12-27，已实现）**：
  缺口 P0 指出当前只有热带黄道，恒星黄道与 ayanamsa 会影响全部盘种，
  不能只作为显示选项。本轮先做可独立单测的领域 API：选
  Fagan/Bradley 与 Lahiri 两个常见体系，用公开锚点（B1950.0 的
  SVP 335°57′28″.64、Lahiri 在 J2000.0 的官方值 23°51′25″.53）与
  Capitaine 等 (2003) 的 IAU 2006/P03 总进动黄经传播；`Mean`/`True`
  显式区分，`True` 加 IAU 2000B 黄经章动 Δψ；提供热带↔恒星的黄经
  双向换算。桩测试核对锚点、J2000 公共值、世纪进动、与
  `earth_orientation` 章动一致、回绕往返与错误路径；真实 DE440s 用
  本命 GAST/GMST 与本命太阳视黄经核对。三套构建零警告、CTest
  （18/18、19/19、19/19）与应用 LAP 启动/输入面板冒烟通过；此前 29 条
  临时 LAP 脚本在重启后已被清理，本轮未逐条重跑；本轮未修改应用界面；
  本地 Markdown 链接无缺失，应用界面与截图未改动。
- **西洋辅助点（宿命点、反宿命点、东升点与西降点）（2026-12-27，已实现）**：
  缺口“星体与点”已有南北交点与平莉莉丝虚点，但尚无 Vertex、宿命点、
  东升点等辅助点。公开资料把 Vertex 定义为主垂圈与黄道在西侧的交点，
  其对点为 AntiVertex；EastPoint/东升点是同一地方视恒星时下赤道处的
  上升点（equatorial ascendant），其对点为赤道下降点。本轮新增
  `AuxiliaryPointKind`、`AuxiliaryPointPosition`、`AuxiliaryPointSet`、
  `auxiliary_points` 与 `auxiliary_point_name`：东升点复用 `angles(lst,
  obliquity, 0°)`，宿命点用赤道直角坐标叉积 `K × N` 求主垂圈与黄道
  交点并按 `R·E` 符号选西侧，避免赤道处正切奇异；交点在天顶/天底时
  返回错误；四个点各返回黄经、星座/度数与落宫；不读取行星、角度、
  速度或 GMST，不调用星历、不修改 `Chart`、既有虚点、盘种或界面。
  桩测试核对 40°/赤道特殊角度、星座与落宫、忽略字段与错误路径；真实
  DE440s 用公开公式核对黄经并检查宿命点在西侧主垂圈、东升点在赤道
  地平圈。三套构建零警告、CTest（18/18、19/19、19/19）与应用 LAP 启动/
  输入面板冒烟通过；此前 29 条临时 LAP 脚本在重启后已被清理，本轮未
  逐条重跑；本轮未修改应用界面；本地 Markdown 链接无缺失，应用界面与
  截图未改动。
- **西洋 Parans（同时成角）（2026-12-27，已实现）**：
  缺口第 23 域已有占星地理线与地方空间线，但尚无 Parans。公开资料把
  Parans 解释为同一时刻两星同时成角：一星上升/下降时另一星中天/天底，
  或两星同时在地平线上；地图上对应一颗星地平线与另一颗星子午线，或两条
  地平线的交点。另有“与经度无关的纬度带/出生地邻域”口径，本轮明确只做
  本命时刻角线交点，不混用两种定义（与经度无关的纬度带后由 ADR-0261
  以独立接口 `paran_latitude_bands` 提供）。新增 `ParanOptions`、`Paran`、
  `ParanSet` 与 `parans`：十曜 RA/δ 与 GAST 求地球固定坐标；地平×子午
  用定点时角求合法纬度，地平×地平用子午圈/地平圈交点（叉积）求两个
  对跖点；事件按 `Body` 枚举序规范、至少含一个地平角，结果按纬度/经度/
  星体/角型排序；跳过相同/对跖星体、天球极、地平体恰在子午圈等退化。
  默认纬度上限 89°，不读取地点/角度/宫头/速度/GMST，不调用星历、不修改
  `Chart`、既有地理线、盘种或界面。桩测试核对 Sun–Moon 六个事件与几何
  条件、30° 上限与错误路径；真实 DE440s 核对逐事件高度/时角与对跖配对。
  三套构建零警告、CTest（18/18、19/19、19/19）与应用 LAP 启动/输入面板
  冒烟通过；此前 29 条临时 LAP 脚本在重启后已被清理，本轮未逐条重跑；
  本轮未修改应用界面；本地 Markdown 链接无缺失，应用界面与截图未改动。
- **西洋地方空间线（Local Space Lines）（2026-12-27，已实现）**：
  缺口第 23 域已有占星地理线，但明确尚无地方空间线。公开地方空间资料把
  星体投影到出生地地平坐标：方位角从真北顺时针，高度角以地平为正负界；
  地方空间线是从出生地以该方位角为初始方位的大圆，在地图上为曲线。
  本实现新增 `LocalSpaceOptions`、`LocalSpaceLine`、`LocalSpaceSet` 与
  `local_space_lines`：十曜黄经/黄纬与真黄赤交角求 RA/δ，GAST/地点求
  方位/高度，再采样球面大圆；默认整圈 360°，可显式取 180° 射线；高度
  用 `atan2` 提高天顶稳定性，方位严格归一，天顶/天底退化方位记 0°；
  不包含城市沿线、Parans、地图投影、椭球或页面/LAP，不调用星历、不修改
  `Chart`、既有地理线、盘种或界面。桩测试核对正西/正东/天球极/天顶/
  天底、默认 361 点、跨极与对跖点、赤道正东大圆与错误路径；真实 DE440s
  核对十曜赤道/水平坐标、大圆距离与 180°/30° 对跖点。三套构建、CTest
  零警告、CTest（18/18、19/19、19/19）与应用 LAP 启动/输入面板冒烟
  通过；此前 29 条临时 LAP 脚本在重启后已被清理，本轮未逐条重跑；本轮
  未修改应用界面；本地 Markdown 链接无缺失，应用界面与截图未改动。
- **西洋法达 AB 比例子周期（Firdaria AB Subperiods）（2026-12-27，已实现）**：
  缺口第 11 域已有法达主/子周期，但明确尚无现代 AB 比例法。公开 AB
  资料把行星主周期的子周期改为按各统治者自身法达年数加权：每位时长
  为主周期年数乘参与者年数再除以 75，并让七古典行星与南北交点共九位
  参与；节点主周期仍不细分。公开资料没有唯一规定节点在九位子周期中的
  轮转位置，本项目采用本命九位主序列（受昼夜与节点位置选项影响）从
  主周期统治者处循环的显式约定。新增 `FirdariaSubperiodMethod`、
  `FirdariaOptions::subperiod_method`（默认 `Equal`）与
  `FirdariaSet::subperiod_method`；AB 要求 `include_nodes=true`，
  默认七等分结果不变。未实现节点主周期细分、无节点 AB 版本、第三层
  细分、页面或 LAP；不修改 `Chart`、既有默认法达、盘种或界面。桩测试
  核对日生太阳/金星、夜生月亮与夜生火星后节点的九位顺序、75 年权重、
  连续边界、AB 子周期查询与错误路径；真实 DE440s 核对九子周期顺序、
  权重、连续边界与节点主周期无子周期。三套构建零警告、CTest
  （18/18、19/19、19/19）与全部 29 条 LAP 通过；本地 Markdown 链接无
  缺失，应用界面与截图未改动。
- **西洋中点对点独立相位（Midpoint Opposite Aspects）（2026-12-27，已实现）**：
  缺口第 21 域已有中点相位，但既有 ADR-0165 只检查 direct 短弧中点，
  把对点接触以 direct 冲相表示，明确不设对点独立表。公开中点资料把
  direct 与 180° 对点都视为敏感点；对同一触发锚点另行检查 opposite 会
  产生互补相位（合↔冲、六合↔拱、刑↔刑）。本轮新增 `MidpointPole`，
  在 `MidpointAspectOptions` 增加 `include_opposite`（默认 false），
  在 `MidpointAspect` 记录实际极点黄经与极向，在
  `MidpointAspectSet` 记录启用状态；`midpoint_aspects` 在启用时按
  中点对、触发点、direct 后 opposite 输出两条独立结果。默认 direct-only
  的结果数量/顺序/语义不变；未实现对点次相位、按极向分别设置容许度、
  更多锚点、页面或 LAP；不修改 `Chart`、既有中点表/盘、盘种或界面。
  桩测试核对 Sun/Moon 中点 9 条 direct 不变、启用后 9 组 direct/opposite
  互补行；真实 DE440s 核对结果数恰为两倍、Direct 行与默认逐项一致、
  Opposite 行黄经相差 180°、互补相位/间隔/偏差一致。三套构建零警告、
  CTest（18/18、19/19、19/19）与全部 29 条 LAP 通过；本地
  Markdown 链接无缺失，应用界面与截图未改动。
- **西洋 45°/22.5°折叠中点盘（45°/22.5° Midpoint Dials）（2026-12-27，已实现）**：
  缺口第 21 域已有 90°盘与中点树，明确尚无 45°/22.5°盘。公开的汉堡学派
  盘族按模数折叠黄道：45°盘折成八份、22.5°盘折成十六份，两个锚点在盘上
  接触等价于黄道间隔落在模数倍数内；90°盘只含 0/90/180，而 22.5°盘还含
  22.5/67.5/112.5/157.5 等并非现有 `AspectKind` 的角度。本轮新增
  `MidpointDialKind`、`MidpointDialOptions`、`MidpointDialPosition`、
  `MidpointDialContact`、`MidpointDialPicture`、`MidpointDialTreeEntry`、
  `MidpointDialSet` 与 `midpoint_dial`；以数值精确角表达盘面倍数，同差
  偏好较小角度，复用最短弧中点、焦点排除与排序规则。未实现 360°/其他
  模数、`AspectKind` 映射、对点独立相位、中点与中点相位、更多锚点；不
  修改 `Chart`、既有 `dial90`、盘种、界面或 LAP。桩盘以 12 个 22.5°
  等差锚点核对 45°盘 30 条接触、22.5°盘 66 条接触、位置、中点树与错误
  路径；真实 DE440s 复核位置、接触倍数/偏差与树顺序。三套构建零警告、
  CTest（18/18、19/19、19/19）与全部 29 条 LAP 通过；本地 Markdown
  链接无缺失，应用界面与截图未改动。
- **西洋太阳返照年/月小限（Solar Return Profections）（2026-12-27，已实现）**：
  缺口第 12 域已有固定回归年等分小限，仍缺太阳返照年界/月界。公开整理
  把太阳返照小限定义为：年 n 从第 n 次太阳返照到下一次、年 0 从出生
  开始；“太阳”月制的第一个月从太阳返照开始，后续月份在行运太阳相对
  本命太阳再推进 30° 时切换。本轮新增 `SolarProfectionOptions`、
  `SolarProfectionResult` 与 `solar_profection_at`（核心库），以
  provider 太阳视黄经与 `find_return` 求年界，以 30° 推进求月界；
  `month_index` 0..11、`sun_advance_deg` 记录目标太阳相对本命太阳的
  推进角，复用整宫起点、顺/逆方向与七古典守护星。未实现日度、时度、
  固定 28 天月、夜间月亮月份、其他年/月制、页面或 LAP；不修改既有
  固定回归年小限、`Chart`、盘种或界面。真实 DE440s 以北京本命盘核对
  出生、第一次/第二次太阳返照后、第一次返照后 40 天、年/月界与独立的
  30°/60° `find_return` 一致、起点白羊/逆行与错误路径。三套构建零警告、
  CTest（18/18、19/19、19/19）与全部 29 条 LAP 通过；本地 Markdown
  链接无缺失，应用界面与截图未改动。
- **固定恒星之间相位（Fixed Star Pair Aspects）（2026-12-27，已实现）**：
  缺口第 20 域已有恒星—盘点相位与每日升落，仍缺恒星之间相位。本轮新增
  `FixedStarPairAspectOptions`、`FixedStarPairAspect`、
  `FixedStarPairAspectSet` 与 `fixed_star_pair_aspects`；在目标 TDB
  一次求 60 颗恒星视黄经，对 `first < second` 的每一对按 `AspectOrbs`
  取最佳黄经相位（默认主相位，含合相；次相位可由 `AspectOrbs` 显式
  启用），结果按 first/second 枚举序排列。复用内部
  `western_aspect_core.hpp`，不需要 `Chart`，不修改既有恒星—盘点相位、
  合相接触、`Chart`、盘种、界面或 LAP。未实现更多恒星、黄纬相位、
  入相/出相、偕日升落或页面。真实 DE440s 在 `kJd` 对默认/启用次相位
  两组独立重算全部 60×59/2 对，核对已知 Regulus–Spica 六合、Regulus–
  Vega 补八分相、Antares–Spica 半刑，并覆盖非法容许度、非有限时间与
  provider 失败。三套构建零警告、CTest（18/18、19/19、19/19）与全部
  29 条 LAP 通过；本地 Markdown 链接无缺失，应用界面与截图未改动。
- **固定恒星非合相相位（Fixed Star Aspects）（2026-12-27，已实现）**：
  缺口第 20 域已有固定恒星位置与合相接触，明确不含非合相相位。主盘已
  有 11 种相位、分层 `AspectOrbs` 与每对取最佳相位的规则；本轮新增
  `FixedStarAspectOptions`、`FixedStarAspect`、`FixedStarAspectSet` 与
  `fixed_star_aspects`，默认主相位（含合相）、次相位可由 `AspectOrbs`
  显式启用，每对取最小 `orb` 的启用相位并按恒星/锚点顺序排列。抽取
  内部 `src/western_aspect_core.hpp` 供 `src/western.cpp` 与恒星相位
  共用，保留 `fixed_star_contacts` 的合相专用语义。未实现恒星之间相位
  （后续由 ADR-0208 提供）、黄纬相位、入相/出相、更多恒星、偕日升落、
  恒星环或页面；不修改
  `Chart`、既有相位/接触、盘种、界面或 LAP。真实 DE440s 以 Regulus
  核对主相位和启用的半六合/半刑/补八分相，并用独立相位表重算全部
  60×12 对；错误路径覆盖非法容许度、非有限锚点/时间与 provider 失败。
  三套构建零警告、CTest（18/18、19/19、19/19）与全部 29 条 LAP 通过；
  本地 Markdown 链接无缺失，应用界面与截图未改动。
- **固定恒星每日升落与中天（Fixed Star Rise Set and Transits）（2026-12-27，已实现）**：
  缺口第 20 域与第 22 域指出恒星升落未实现。公开定义把每日升落/中天
  （高度穿越升落阈值、时角穿越 0°/±180°）与偕日升落/偕日合区分开；
  本轮只实现前者。新增 `FixedStarRiseSetResult` 与
  `fixed_star_rise_set_events`（`qizheng_ephemeris`），用
  `fixed_star_position` 的日期真赤道 RA/Dec 与地方视恒星时求高度/时角；
  复用 `RiseSetEvent`/`RiseSetOptions`/`RiseSetWindowState`，默认
  -0.5667° 阈值、窗口不超过 32 天、0.01 天采样与二分/中天补查同
  ADR-0174；新增内部 `src/ephemeris/rise_set_core.hpp` 并让
  `rise_set_events` 复用它，既有星体升落公开行为不变。未实现偕日升落、
  恒星环、页面或 LAP；不修改 `Chart`。真实 DE440s 测试覆盖天狼星默认/
  10° 阈值、升落高度与方向、时角残差、排序去重，北极星/Achernar 的
  极区状态，以及非法输入与 provider 失败；既有星体升落回归全部通过。
  三套构建零警告、CTest（18/18、19/19、19/19）与全部 29 条 LAP 通过；
  本地 Markdown 链接无缺失，应用界面与截图未改动。
- **西洋小限十三等分月/日（Profections: Thirteen Divisions）（2026-12-27，已实现）**：
  缺口第 12 域已有默认十二等分年/月/日与中世纪连续度数小限，缺其他
  日度法。公开资料记录每年十三等分月、每月十三等分日的历史口径，
  第十三月重复年主星座、第十三日重复月主星座；Regiomontanus 与 Lilly
  的公开页分别记载日度月内十三等分与月小限十三等分，公开的
  [Hellenistic timing techniques](https://raw.githubusercontent.com/zodiacs-org/engine/main/docs/timing-hellenistic.md)
  也整理了十三月制并指出日度/时度仍未被其覆盖。本轮新增
  `ProfectionDivision`、`ProfectionOptions::division` 与
  `ProfectionResult::division`，扩展 `profection_at` 支持每年/每月
  十三等分；默认十二等分与旧结果不变。未实现时度、一日一宫等其他历史
  日度法、太阳返照年界/月界（后续由 ADR-0209 提供）、固定 28 天月或
  其他月制；不修改既有
  十二等分、`Chart`、盘种、界面或 LAP。桩与真实 DE440s 测试覆盖默认
  口径不变、十三等分月/日的重复与边界、顺/逆行、自定义年长与非法枚举。
  三套构建零警告、CTest（18/18、19/19、19/19）与全部 29 条 LAP 通过；
  本地 Markdown 链接无缺失，应用界面与截图未改动。
- **西洋 T II/minor 推运相位范围搜索（2026-12-27，已实现）**：
  缺口第 5 域已有 T I/T II 时间键、T I 相位搜索与次限/三限/T II 推运盘，
  缺 T II/minor 相位范围搜索。公开资料把 T II 与 quaternary/minor 常作为
  “一个太阴月代表一年”的同组时间键，部分资料列出逆向 quaternary/minor
  推运；相位日期仍由同一时间键映射。本轮新增
  `TertiaryIIProgressionSearchOptions`、
  `TertiaryIIProgressionAspectEvent` 与
  `find_tertiary_ii_progression_aspects`：先以 T II 时间键映射目标范围，
  按 `sample_days * month_days / year_days` 换算推进步长并复用
  `find_transit_aspects`，再反算目标日期与年龄年数；默认只搜索主要相位，
  可启用次相位，支持自定义月长/年长与逆向。未实现推运星体之间的相位、
  自身宫位/角度、T II 盘角点接触、应用三限盘或页面；不修改既有 T I/
  次限/相位、`Chart`、盘种、界面或 LAP。桩与真实 DE440s 测试覆盖默认/
  自定义/逆向、范围排序、时间键反算、推进黄经与错误路径。三套构建
  零警告、CTest（18/18、19/19、19/19）与全部 29 条 LAP 通过；本地
  Markdown 链接无缺失，应用界面与截图未改动。
- **西洋 T II/minor 推运（Tertiary II / Minor Progression）（2026-12-27，已实现）**：
  缺口第 5 域“三限”已有 T I，缺 T II/minor（“一月代表一年”）。公开资料
  中 T I 为“一天代表一月”，T II 常见为“一个朔望月代表一年”，
  minor/quaternary 也常作同一时间键；月长可有朔望月/恒星月、年长可有
  回归年/恒星年等变体。本轮新增 `TertiaryIIProgressionOptions`/
  `TertiaryIIProgressionMoment`/`tertiary_ii_progression_moment` 与
  `TertiaryIIProgressionChart`/`build_tertiary_ii_progression_chart`：
  默认 `month_days=29.530588`、`year_days=365.2422`，按
  `age_years=(target-natal)/year_days`、
  `progressed=natal+age_years*month_days` 映射；可覆盖月长/年长并支持
  逆向；推运盘零岁沿用本命 UT1/TT，其余反算并以推进时刻、本命地点/
  `ChartOptions` 重建完整盘。未实现 T II 相位搜索、应用三限盘或页面；
  不修改既有 T I/次限/相位、`Chart`、盘种、界面或 LAP。桩与真实
  DE440s 测试覆盖时间键、零岁、逆向、自定义月长、完整盘对照与错误路径。
  三套构建零警告、CTest（18/18、19/19、19/19）与全部 29 条 LAP 通过；
  本地 Markdown 链接无缺失，应用界面与截图未改动。
- **西洋主限：十曜至四角点（Primary Directions: Bodies to Angles）（2026-12-27，已实现）**：
  缺口第 24 域“特殊盘型”原有龙首盘与泛音盘，缺主限。公开主限以日周
  运动推动主星与象征星相遇，并以弧长按时间键换算年龄。公开定义参考
  [Primary direction (astrology)](https://en.wikipedia.org/wiki/Primary_direction_%28astrology%29)、
  Alan Leo 的 [Primary Directions](https://archive.org/download/alan-leo-primary-directions/Alan%20Leo%20Primary%20Directions.pdf)
  与 [The Progressed Horoscope](https://archive.org/stream/bub_gb_OY7ZLx4jQmcC/bub_gb_OY7ZLx4jQmcC_djvu.txt)，
  时间键参考 [Considerations 的主限讨论](http://www.archive.org/download/considerations-21-1/considerations-08-4_text.pdf)。
  本轮新增 `PrimaryDirectionTarget`/`primary_direction_target_name`/
  `PrimaryDirectionOptions`/`PrimaryDirection`/`PrimaryDirectionSet` 与
  `primary_directions`：十曜按 RA/δ、本命纬度 AD、OA/OD 求四角点弧；
  直接/逆向弧、Ptolemy/Naibod/自定义键与 TDB 符号日期；默认 1°/年、
  `year_days=365.2422`，固定 40 条；时间键具名枚举/名称/速率/选项工厂
  与未知枚举行为由 ADR-0455 的桩盘测试覆盖，Cardan 键（59′12″/年 ≈
  0.9866667）由 ADR-0456 追加并于桩盘/应用/真实 LAP 验证；应用主限
  四角方向年数与符号 TDB 日期视图及只读 LAP `state.primary_angle_years`
  由 ADR-0457 接入（app 测试与真实 LAP 验证）；固定恒星至四角点
  （`PrimaryDirectionFromStar`/`Set`）由 ADR-0458 提供并由真实 DE440s
  测试覆盖，应用语义视图与只读 LAP
  `state.fixed_star_angle_directions`/`state.fixed_star_angle_directions_list`
  由 ADR-0459 接入（`qizheng.app` 与真实 LAP 验证）；固定恒星之间
  （`PrimaryDirectionStarPair`/`Set`）由 ADR-0460 提供并由真实 DE440s
  测试覆盖，应用语义视图与只读 LAP
  `state.fixed_star_pair_directions`/`state.fixed_star_pair_directions_list`
  由 ADR-0461 接入（`qizheng.app` 与真实 LAP 验证）；固定恒星至十二宫头
  （`PrimaryDirectionStarCusp`/`Set`）由 ADR-0462 提供并由真实 DE440s
  测试覆盖，应用语义视图与只读 LAP
  `state.fixed_star_cusp_directions`/`state.fixed_star_cusp_directions_list`
  由 ADR-0463 接入（`qizheng.app` 与真实 LAP 验证）；固定恒星至七赫尔
  墨斯点（`PrimaryDirectionStarLot`/`Set`）由 ADR-0464 提供并由真实 DE440s
  测试覆盖，应用语义视图与只读 LAP
  `state.fixed_star_lot_directions`/`state.fixed_star_lot_directions_list`
  由 ADR-0465 接入（`qizheng.app` 与真实 LAP 验证）；固定恒星至四辅助点
  （`PrimaryDirectionStarAuxiliaryPoint`/`Set`）由 ADR-0468 提供并由真实
  DE440s 测试覆盖，应用语义视图与只读 LAP
  `state.fixed_star_auxiliary_point_directions`/
  `state.fixed_star_auxiliary_point_directions_list` 由 ADR-0469 接入
  （`qizheng.app` 与真实 LAP 验证）；固定恒星至本命中点
  （`PrimaryDirectionStarMidpoint`/`Set`）由 ADR-0471 提供并由真实 DE440s
  测试覆盖，应用语义视图与只读 LAP
  `state.fixed_star_midpoint_directions`/
  `state.fixed_star_midpoint_directions_list` 由 ADR-0472 接入（`qizheng.app`
  与真实 LAP 验证）；固定恒星至十曜映点与对映点
  （`PrimaryDirectionStarAntiscion`/`Set`）由 ADR-0474 提供并由真实
  DE440s 测试覆盖，应用语义视图与只读 LAP
  `state.fixed_star_antiscion_directions`/
  `state.fixed_star_antiscion_directions_list` 由 ADR-0475 接入（`qizheng.app`
  与真实 LAP 验证）；固定恒星至十二宫头映点与对映点
  （`PrimaryDirectionStarHouseCuspAntiscion`/`Set`）由 ADR-0476 提供并由真实
  DE440s 测试覆盖，应用语义视图与只读 LAP
  `state.fixed_star_house_cusp_antiscion_directions`/
  `state.fixed_star_house_cusp_antiscion_directions_list` 由 ADR-0477 接入
  （`qizheng.app` 与真实 LAP 验证）；固定恒星至六月球虚点
  （`PrimaryDirectionStarLunarPoint`/`Set`）由 ADR-0478 提供并由真实 DE440s
  测试覆盖，应用语义视图与只读 LAP
  `state.fixed_star_lunar_point_directions`/
  `state.fixed_star_lunar_point_directions_list` 由 ADR-0479 接入（`qizheng.app`
  与真实 LAP 验证）；极轴或极圈外不能升落的星体返回
  错误。不读取宫头、角度、速度、相位或 GMST，不调用星历、不修改
  `Chart`；原本未实现行星至行星主限（后由 ADR-0264 的 Placidus 比例
  半日弧提供）、黄道投影（后由 ADR-0255 提供）、平行/反平行、极球法、
  其他主限时间键或页面。桩与真实 DE440s 测试覆盖四角点零弧、太阳→天底
  180°、含 5°黄纬木星与南赤纬火星、极轴/极圈、选项与输入错误。三套构建、
  CTest（18/18、19/19、19/19）与全部 29 条 LAP 通过；本地 Markdown 链接
  无缺失，应用界面与截图未改动。
- **西洋占星地理线（Astrocartography Lines）（2026-12-27，已实现）**：
  缺口第 23 域原为“缺”：没有星体在某地成为角点的地理线。公开口径把
  给定时刻的星体映射到地球：MC/IC 由赤经与格林尼治视恒星时确定，
  AC/DC 由地平高度为零的时角方程 `cos H = -tan φ tan δ` 确定。
  来源参考 [Locational astrology](https://en.wikipedia.org/wiki/Locational_astrology)、
  [Sidereal time](https://en.wikipedia.org/wiki/Sidereal_time)、
  [Sunrise equation](https://en.wikipedia.org/wiki/Sunrise_equation) 与
  [Hour angle](https://en.wikipedia.org/wiki/Hour_angle)。本轮新增
  `AstrocartographyLineKind`/`AstrocartographyOptions`/
  `AstrocartographyBody`/`AstrocartographyLine`/
  `AstrocartographySet` 与 `astrocartography`：十曜视黄经/黄纬与真黄赤
  交角求 RA/δ；MC/IC 解析经度，AC/DC 按纬度采样并截断到
  `±(90 - |δ|)`；默认上限 89°、步长 1°，40 条线；经度 `(-180, 180]`。
  不要求宫头、本命上升/中天、地点、速度或相位，不调用星历、不修改
  `Chart`；地方空间线后续由 ADR-0213、Parans 后续由 ADR-0214 追加；
  本里程碑未实现城市沿线、地图投影、页面或 LAP。
  桩与真实 DE440s 测试覆盖 RA/δ、恒星时、高度为零、升落分支、极圈
  端点、经度 180 边界、选项与输入错误。三套构建零警告、CTest
  （18/18、19/19、19/19）与全部 29 条 LAP 通过；本地 Markdown 链接无
  缺失，应用界面与截图未改动。
- **西洋星体容许度与入相/出相分析（Phased Aspects and Body Orbs）（2026-12-28，已实现）**：
  缺口第 2.1 节“相位”原为无入相/出相字段、无按星体容许度。公开 Lilly
  七政容许度为日 15°、月 12°、水 7°、金 7°、火 8°、木 9°、土 9°；
  传统 moiety 取双方之和的一半，直接相加为显式变体；入相/出相由较快
  星体接近或离开精确相位判定。本轮将内部 `AspectApplication` 提升为
  公共枚举，新增 `aspect_application_name`、`OrbCombination`、
  `PhasedAspectOptions`/`PhasedAspect`/`PhasedAspectSet` 与
  `phased_aspects`：默认 Lilly 表、moiety，可选 sum；只算五大主相位；
  三王默认 0 不参与，可显式设置；结果含容许度上限与入相/出相状态；
  不读取 `Chart::aspects`，不要求宫头/黄纬/角度/地点，不调用星历、
  不修改 `Chart` 或既有点相位。桩与真实 DE440s 测试覆盖默认表、
  moiety/sum、Applying/Separating/Neither、同速/逆行、外行星显式
  容许度、错误路径。未实现次相位星体容许度、按相位分层、orb 等级、
  按盘种覆写、三王默认容许度、Chart/页面/LAP 接入；来源见 ADR-0200
  与 `docs/WESTERN.md`。三套构建零警告、CTest（18/18、19/19、19/19）与
  全部 29 条 LAP 通过；本地 Markdown 链接无缺失，应用界面与截图未改动。
- **西洋 90°盘与中点树（Dial 90 and Midpoint Tree）（2026-12-28，已实现）**：
  缺口第 21 域“中点”已有独立中点表与中点相位，缺中点树与 90°盘。
  公开 90°盘把黄经对 90°取模，合/刑/冲落到同一盘面位置；汉堡学派
  中点树要求焦点锚点落在另外两锚点较短弧中点的盘上合相容许度内，且
  焦点不能是生成中点的两锚点之一。本轮新增 `Dial90Options`、
  `Dial90Position`、`Dial90Contact`、`Dial90MidpointPicture`、
  `Dial90TreeEntry`、`Dial90Set` 与 `dial90`：默认 1.0°容许度；接触
  按 `first < second` 取最近的合/刑/冲，树按焦点保存图像并按焦点排除
  自身；0/90 边界在 `1e-9°` 内归零；不要求宫头/黄纬，不调用星历、
  不修改 `Chart`、现有点相位或盘种。桩测试覆盖 12 锚点盘面位置、
  合/刑/冲接触、水星/金星/火星在日月中点上的合/刑/冲图像、木星 75°
  被排除、30°容许度、边界归零与错误路径；真实 DE440s 核对位置、
  接触界限与树不变量。未实现 45°/22.5°盘、对点独立相位、半刑/补八分相
  独立处理、
  中点与中点相位、更多锚点、页面或 LAP；来源见 ADR-0199 与
  `docs/WESTERN.md`。三套构建零警告、CTest（18/18、19/19、19/19）与
  全部 29 条 LAP 通过；本地 Markdown 链接无缺失，应用界面与截图未改动。
- **西洋中世纪小限（Medieval Continuous Profections）（2026-12-28，已实现）**：
  西洋缺口第 16 域“中世纪小限”原为缺。公开资料将其定义为波斯-中世纪
  连续度数小限：起点每年连续推进 30°，不同于每年跳一宫的整宫小限；
  典型算例为本命上升双鱼 15°，12.5 岁时推进上升为白羊 0°，但年主仍
  按完成整年处的整宫星座（双鱼/木星）决定；主要用于精确推进相位定时。
  本轮新增 `MedievalProfectionOptions`、`MedievalProfectionResult` 与
  `medieval_profection_at`：默认本命上升为完整度数起点，`shift_deg` 为
  累计位移、`progressed_longitude_deg` 为归一推进黄经，年主按完成整年
  处整宫星座给出；支持自定义起点/年长、显式顺/逆与缺上升但显式起点；
  0° 边界在 `1e-9°` 内归零以吸收儒略日浮点误差。未实现精确推进相位
  搜索、整盘旋转点列表、其他起点体系、太阳返照年界/月界、Chart/页面/
  LAP 接入；不改既有整宫小限或 `Chart`。桩测试与真实 DE440s 校准
  覆盖出生、半年、一周年、双鱼 15°/12.5 岁、逆行、自定义年长、年界
  与错误路径。来源见 ADR-0198 与 `docs/WESTERN.md`。三套构建零警告、
  CTest（18/18、19/19、19/19）与全部 29 条 LAP 通过；
  本地 Markdown 链接无缺失，应用界面与截图未改动。
- **七政升殿（Ascend Dignity）（2026-12-28，已实现）**：
  缺口第 4 节第 8 块原为部分：GoodStar `dignity.json` 只有垣、庙、旺、
  乐、喜、怒六种按宫支查的状态，无独立“殿”。公开规则区分入垣与升殿：
  “入垣只到其宫即是，而升殿须各分度下。如子宫太阴在危度为升殿，在
  虚、女度，即非升殿”；本仓库星格参数化条目也已按“星所在宿的度主
  等于该星”判断升殿。本轮在 `DignityState` 末尾追加 `Dian`，
  `kDignityStateCount` 为 7；新增带 `Mansion` 的 `dignity_set` 重载，
  两参数查表仍只返回六种宫支表状态；四余无宿度主不升殿，日、月各四宿。
  GoodStar 生成表维度与七状态枚举解耦为六行；`Chart`、应用庙旺列、LAP
  与截图不变。测试对 11 曜 × 12 宫 × 28 宿全量核对，并覆盖太阴在子宫
  危宿/虚女宿、日在午宫星宿/角宿、罗睺在午宫星宿及错误路径。未实现
  失殿/失躔独立状态、强弱、加权、其他古籍异说、Chart/页面/LAP 接入；
  来源见 ADR-0197 与 `docs/DIGNITY.md`。三套构建零警告、CTest
  （18/18、19/19、19/19）与全部 29 条 LAP 通过；本地 Markdown 链接
  无缺失，应用界面与截图未改动。
- **七政五行生克与命宫恩用仇难（Wuxing and Life-Palace En/Yong/Chou/Nan）（2026-12-28，已实现）**：
  缺口第 4 节第 9 块原为缺，备注“当前只有恩/难表；不自动从五行生克
  推导恩难”。公开《七政四余天星择日高级班授课讲义》给出“生我者为恩，
  我生者为用，我克者为仇，克我者为难”和十二命宫表：子丑土、寅亥木、
  卯戌火、辰酉金、巳申水按五行生克；午宫属太阳（恩金水、用火罗、
  难木气、仇土计），未宫属太阴（恩金、用木气、难土计、仇火罗）；命宫
  表只用五曜四余，不含日月与同我。本轮新增 `WuXingRelation`、
  `WuXingRelationSet`、五行相生/相克函数、五曜四余五行、命宫五行与
  `life_palace_wuxing_relations`；普通十宫按生克，午未按日月专表；
  `helper_set` 与 GoodStar 恩难表保持原样，不回填、不互推；测试核对
  十二宫全部集合、与恩难表非空项的子集一致性、五行相生相克 25 组元素对
  及错误路径。未实现四时宜忌、恩用仇难强弱、恩受制/仇伤恩等组合、
  变五行/十干化禄、坐山化气五行、页面或 LAP；来源见 ADR-0196 与
  `docs/WUXING.md`。三套构建零警告、CTest（18/18、19/19、19/19）与
  全部 29 条 LAP 通过；本地 Markdown 链接无缺失，应用界面与截图未改动。
- **七政命身宫度与主星摘要（Life-Self Palace Degree Summary）（2026-12-28，已实现）**：
  缺口第 4 节第 6、7 块原为部分：命度/身度/宿度已有，命主/身主只在
  星格参数化上下文中使用，宫支阴阳无独立输出。公开《张果星宗》
  “宫度主论”“身度主论”以宫主、度主分论命身，《儒门崇理折衷堪舆
  完孝录》称“凡太阳所到宫度是命，太阴所到宫度是身”；宫支阴阳按
  子寅辰午申戌为阳、丑卯巳未酉亥为阴，与既有洞微飞限一致。本轮新增
  `BranchYinYang`/`branch_yin_yang`/`branch_yin_yang_name` 与
  `PalaceDegree`/`LifeSelfSummary`/`life_self_summary`：命主/身主取
  宫主、另给度主，阴阳只按宫支奇偶；命度仍取量天尺命度、身度仍取
  太阴授时历宿度，不改变坐标、身宫取法或恩难表。桩与真实 DE440s
  测试覆盖十二支阴阳、摘要字段、生时逆酉身宫与全部错误路径。未实现
  五行生克制化（另见 ADR-0196）、独立“殿”、现代 360 宿制、其他身宫
  取法、页面或 LAP；来源见 ADR-0195 与 `docs/LIFE.md`。三套构建零警告、CTest
  （18/18、19/19、19/19）与全部 29 条 LAP 通过；本地 Markdown 链接
  无缺失，应用界面与截图未改动。
- **龙首盘与泛音盘（Draconic and Harmonic Charts）（2026-12-28，已实现）**：
  缺口第 24 域“特殊盘型”原为缺，列有主限、矫正、龙首、泛音、
  12/13 分盘。公开资料：龙首盘从所有热带黄经（十曜、上升/中天、宫头）
  中减去北交点黄经（默认真交点，可选平交点），整体平移不改变相位与
  落宫编号；泛音盘把绝对黄经乘以谐波整数后对 360° 取模，宫头通常不
  参与或直接不用。本轮新增 `DraconicChart`/`build_draconic_chart` 与
  `HarmonicChartOptions`/`HarmonicPoint`/`HarmonicAspect`/
  `HarmonicChart`/`build_harmonic_chart`：龙首盘读取
  `provider.lunar_points` 的真/平北交点，平移十曜、上升/中天与十二
  宫头，保留黄纬/速度/逆行/落宫/相位/request/orientation；泛音盘变换
  十曜、上升、中天十二锚点（harmonic 1..360），按 `AspectOrbs` 重算
  相位，不使用宫头。桩与真实 DE440s 测试覆盖节点平移、复制、谐波
  变换、独立相位枚举、可选次相位与错误路径。未实现主限、矫正、
  12/13 分盘、南交点起盘、显式节点黄经、泛音宫头/解释、应用盘种/页面
  或 LAP；来源见 ADR-0194 与 `docs/WESTERN.md`。三套构建零警告、CTest
  （18/18、19/19、19/19）与全部 29 条 LAP 通过。
- **次限/三限推运盘领域构建（Progression Charts）（2026-12-28，已实现）**：
  次限已有时间键与应用双轮页，三限已有 T I 时间键与相位搜索，但缺口仍列
  “无三限盘种、页面”。本轮新增 `include/qizheng/western_progressions.hpp`
  与 `src/ephemeris/western_progressions.cpp`，实现
  `SecondaryProgressionChart`/`TertiaryProgressionChart` 与
  `build_secondary_progression_chart`/`build_tertiary_progression_chart`；
  先用既有时间键求推进 TDB；年龄为 0 时沿用本命 UT1/TT，否则由推进 TDB
  经 `ut1_jd_from_tdb`/`tt_jd_from_tdb` 反算；以推进时刻、本命地点与
  本命 `ChartOptions` 调用 `build_chart` 重算星体、速度、角度、宫头、
  落宫与盘内相位；结果保存 `moment` 与 `chart`；不修改既有时间键、
  `Chart`、应用界面或 LAP。真实 DE440s 测试核对推进时刻/UT1/TT、地点/
  选项复制、与直接 `build_chart` 相同；零岁沿用本命 UT1/TT 且与本命盘
  相同；默认拒绝逆向、`allow_converse=true` 得负年龄/更早盘；自定义
  推进率、非法选项、非有限目标与 provider 失败。未实现应用三限盘/
  页面、LAP、主限、太阳弧、T II/minor/quaternary 或地点/盘选项覆盖；
  来源沿用 ADR-0033/0044/0175 与现有星历时间换算。决定见
  [ADR-0193](docs/adr/0193-western-progression-charts.md) 与
  `docs/WESTERN.md`。三套构建零警告、CTest（18/18、19/19、19/19）与全部
  29 条 LAP 通过。
- **固定恒星目录与视位置/合相接触（Fixed Stars）（2026-12-28，已实现）**：
  缺口第 20 域“恒星”原为缺，注明二十八宿距星不算此项。公开的
  Yale Bright Star Catalogue, 5th Revised Ed.（BSC5）含 9,110 条记录，
  提供 J2000 坐标、自行与视星等（HEASARC 公开镜像要求引用）。
  本轮从 BSC5 自行选取 60 颗传统明星（HR 唯一），生成
  `src/fixed_stars.inc`，不复制第三方软件的 134 星表；新增
  `western_stars.hpp` 与 `src/ephemeris/western_stars.cpp`，实现
  `FixedStar`、`FixedStarDefinition`、`fixed_star_catalog`/`name`/
  `designation`、`fixed_star_position` 与 `fixed_star_contacts`。
  位置从 J2000 出发，按线性自行（μα*，含 cos δ）运动，再经新增内部
  `detail::apparent_star_of_date` 应用周年光行差、IAU 2006 岁差与
  IAU 2000B 章动，返回日期真赤道 RA/Dec 与真黄道黄经/黄纬；不做
  光行时、视差、太阳引力偏折或透视加速。接触只判断恒星视黄经与
  十曜/上升/中天黄经合相（默认 1°），按恒星枚举序、锚点枚举序排列；
  只读 chart.request.jd_tdb、十曜黄经与上升/中天黄经，不修改 Chart。
  真实 DE440s 核对 J2000/kJd 的 Regulus、Spica、Aldebaran、Antares、
  Fomalhaut、Sirius、Vega 黄经与 J2000 赤道坐标，并用 Regulus/Spica
  星位核对默认/2°/0.25° 接触与独立枚举、外行星/角度和错误路径。
  BSC5 来源见
  [HEASARC Bright Star Catalog](https://heasarc.gsfc.nasa.gov/W3Browse/star-catalog/bsc5p.html)
  与 `NOTICE.md`；该里程碑未实现更多恒星、非合相/恒星间相位、恒星升落
  （非合相后续由 ADR-0207 提供；恒星间相位后续由 ADR-0208 提供；恒星
  升落后续由 ADR-0206 提供）、恒星环或页面；决定见
  [ADR-0192](docs/adr/0192-western-fixed-stars.md) 与 `docs/WESTERN.md`。
  三套构建零警告、CTest（18/18、19/19、19/19）与全部 29 条 LAP 通过。
- **光线围攻（Ray Besiegement）（2026-12-28，已实现）**：
  缺口第 18 域仍列“光线围攻”。公开资料对 besieged 有身体、相位、
  Bonatus 分离—入相、Porphyry、al-Biruni 等不同口径；本轮选择 Sahl
  口径：目标从一颗凶星以合/刑/冲分离、并向另一颗以合/刑/冲入相，
  两边均须当前在容许度内；六合、拱与其他次相位不参与。新增
  `RayBesiegementOptions`（合 8°、刑 7°、冲 8°，须有限非负）、
  `RayBesiegement` 与 `ray_besiegements`；复用
  `classical_planet_states`/`aspect_application` 与自定义硬相位匹配，
  只读七古典黄经与速度，按 target 枚举序输出。真实 DE440s（TDB
  2461001.5）独立枚举并比较（月亮从火星合相分离、向土星刑相入相），
  并确认夹具至少有一条事件。未实现身体夹宫（已有 ADR-0187）、吉星
  围合、Porphyry/al-Biruni、同星座限制、六合/拱、救应/介入/接收、
  历史/未来搜索或页面/LAP；来源见 ADR-0191 与 `docs/WESTERN.md`。
  三套构建零警告、CTest（18/18、19/19、19/19）与全部 29 条 LAP 通过。
- **古典特殊度数（Special Degrees）（2026-12-28，已实现）**：
  缺口第 18 域把“特殊度”列为未实现。公开古典资料指向 Lilly
  《Christian Astrology》“Two necessary tables of the signs”的三类度数：
  陷度（deep or pitted）、慢病（lame or deficient，亦称 Azimene）与
  增福（increasing fortune）；原表 “Dg. 1” 对应 0°00'–0°59'（1-based），
  本库转为 0-based 星座内度序号（Dg. N 对应 N−1）。本轮新增
  `SpecialDegreeInfo`、`SpecialDegreePosition`、`SpecialDegreeSet`、
  `special_degree_at` 与 `special_degree_positions`；内部以 12 星座 ×
  30 度的三类位掩码查表，同一度可同时命中多类（巨蟹 Dg. 12 为陷度+
  慢病，Dg. 15 为慢病+增福）；纯函数校验有限、归一到 [0, 360) 并返回
  三类布尔，盘函数按 `AntiscionSet` 顺序返回十曜、上升、中天 12 锚点，
  只读取黄经（缺曜或黄经/角度非有限报错），不调用星历、不修改
  `Chart`。数值来自 Lilly 原表，并以两份公开转录交叉核对：
  [Wikisource: Christian Astrology p.127](https://en.wikisource.org/wiki/Page:Christian_Astrology_(Lilly,_1659).djvu/127)、
  [Skyscript: Zodiac Degree Influences](https://www.skyscript.co.uk/deginf1.html)
  与 [Astronomicon: The qualities of the degrees](https://astronomicon.io/en/learn/degree-qualities/)；
  只按公开历史度表自行编码，未复制现代第三方软件代码、数据表、字符串
  或资源。未实现现代 critical degrees、anaretic 29°、单度主星、
  light/dark/smoky/void、其他点、解释/评分/落宫、盘面或 LAP；决定见
  [ADR-0190](docs/adr/0190-western-special-degrees.md) 与
  `docs/WESTERN.md`。三套构建零警告、CTest（18/18、19/19、19/19）与全部
  29 条 LAP 通过。
- **三限推运相位范围搜索（Tertiary Progression Range Search）（2026-12-28，已实现）**：
  缺口第 5 域仍列“无三限相位范围搜索”。次限已有 ADR-0068 的搜索口径：
  目标区间经时间键映射为推进区间，复用 `find_transit_aspects` 求精确
  相位后反算目标日期。本轮新增 `TertiaryProgressionSearchOptions`（目标
  采样步长 10 天、事件上限 1024、T I 选项与相位容许度）、
  `TertiaryProgressionAspectEvent` 与 `find_tertiary_progression_aspects`：
  推进步长为 `sample_days × days_per_month / month_days`（须正且 ≤ 1 天），
  事件反算 `age_months = (progressed − natal) / days_per_month`、
  `target = natal + age_months × month_days`；只支持十曜推运体，逆向由
  `allow_converse` 控制，不按容许度截断。范围、步长、上限、推运体、
  本命时刻、推进步长与结果非有限的错误带 `tertiary progression search`
  上下文；`aspect_orbs` 与 T I 选项错误原样返回；底层流年搜索失败带
  `tertiary progression search:` 前缀。真实 DE440s 测试覆盖本命后 1–30
  年逐事件核对、`days_per_month = 0.5` 自定义推进率、`allow_converse=true`
  本命前 30–1 年逆向事件与错误路径。未实现三限盘、T II/minor/
  quaternary、页面/LAP、主限、太阳弧或推运体自身宫位/角度；来源沿用
  ADR-0175、ADR-0068 与 ADR-0050 的既有公开资料。决定见
  [ADR-0189](docs/adr/0189-western-tertiary-progression-range-search.md) 与
  `docs/WESTERN.md`。三套构建零警告、CTest（18/18、19/19、19/19）与全部
  29 条 LAP 通过。
- **黄道释放角宫分级与任意黄经起运（Zodiacal Releasing Grades and Explicit Start）（2026-12-28，已实现）**：
  缺口第 14 域仍列 major/moderate/minor 细分与任意点自动起运。公开
  资料：峰值以福点为锚（福点起 1/4/7/10），1/10 为 major、7 为
  moderate、4 为 minor；可从任意 lot 或点起运而峰值仍以福点为锚。
  本轮在 `ZodiacalReleasingPeriod` 末尾新增
  `is_major`/`is_moderate`/`is_minor`（`is_angular`=四角、`is_peak`=
  第十宫不变）；新增
  `zodiacal_releasing_from_chart_longitude(chart, start_longitude_deg,
  span_years, options)`，按本命时刻与显式黄经起运、不应用同宫前移；
  两个按盘起运函数递归标记 L1..L4 五个字段，显式 `zodiacal_releasing`
  保持 false。桩测试覆盖八组自动起运树/`max_level=4` 全部字段、日异宫
  100° 与日同宫原始精神点 90° 的任意黄经起运、同宫不前移与错误；真实
  DE440s 核对自动起运全部标记与原始精神点显式起运。未实现 lot 枚举、
  其他同宫变体或解释层。来源：
  [Major Peak Period](https://www.augurine.com/tools/major-peak-period)、
  [ZR: Sources, Reconstruction, and Contested Points](https://github.com/katelouie/stellium/blob/4df853d127b85f9689e0c384ac9c68448f9684f4/docs/methodology/research/zodiacal-releasing.md)
  与 [Moira timelords](https://github.com/TheDaniel166/moira/blob/main/moira/timelords.py)；
  本仓库只按公开规则自行实现，未复制其代码、数据表、字符串表或资源。
  决定见
  [ADR-0188](docs/adr/0188-western-zodiacal-releasing-grades-and-explicit-start.md)
  与 `docs/WESTERN.md`。三套构建零警告、CTest（18/18、19/19、19/19）与
  全部 29 条 LAP 通过。
- **夹宫/身体围攻（Besiegement）（2026-12-28，已实现）**：
  缺口第 18 域列有“夹宫、光线围攻”。公开资料对夹宫有不同表述：
  Skyscript 词条指出 Bonatus 描述为行星从一颗凶星分离并向另一颗入相，
  Lilly 描述为位于火星与土星的身体之间（示例火星 10° 白羊、金星 13°
  白羊、土星 15° 白羊），并称通常也接受相位/光线围攻；有的作者还要求
  同星座、最近邻或吉星解救。本轮只实现身体夹宫：目标位于火星与土星
  黄经两侧、两颗凶星各自间距不超过默认 12° 容差（可覆盖，须小于
  180°），且间距均大于 0；不要求同星座或最近邻，不检查解救/相位/
  Bonatus 定义/吉星夹持。只读七古典行星黄经；结果按 target 枚举序，
  每目标最多一条。桩测试覆盖 Lilly 示例、凶星互换、跨 0°、跨星座、
  容差边界、多目标顺序、与凶星同经排除、隔离与错误；真实 DE440s 独立
  枚举比对。来源：
  [Skyscript Glossary: Besieged](https://www.skyscript.co.uk/glossary/besiegement-1/)、
  [Moira Lexicon: Besiegement](https://moira-astro.com/lexicon/besiegement)
  与 [Malefic planet](https://en.wikipedia.org/wiki/Malefic_planet)；
  本仓库只按公开描述自行实现，未复制其代码、数据表、字符串表或资源。
  决定见 [ADR-0187](docs/adr/0187-western-besiegement.md) 与
  `docs/WESTERN.md`。三套构建零警告、CTest（18/18、19/19、19/19）与
  全部 29 条 LAP 通过。
- **相位格局角点参与（十曜 + 上升/中天）（2026-12-28，已实现）**：
  缺口第 19 域格局仍列角点/虚点/中点参与未实现。新增
  `aspect_patterns_with_angles`，把上升/中天作为额外两个 `ChartPoint`
  加入十曜并沿用既有几何与选项（`min_stellium_bodies` 3..12、星群按
  12 点分组），通过 66 个 10 点子集复用 `aspect_patterns` 后映射/去重，
  星群独立计算；默认行为与既有 `aspect_patterns` 不变。验证：桩盘十曜
  结果一致性、Asc 参与大三角/星群、12 点星群与错误路径；三套构建零
  告警、CTest 18/18、19/19、19/19、LAP 通过、文档链接无缺失。见
  [ADR-0293](docs/adr/0293-western-aspect-patterns-with-angles.md)。
- **相位格局大五分相（Grand Quintile）（2026-12-28，已实现）**：
  缺口第 19 域“格局”仍列其他次相位/谐波格局未实现。公开格局资料把
  大五分相描述为五颗星曜沿黄经约每 72° 一颗、构成闭合五条五分相
  （quintile star / grand quintile）。本轮在 `AspectPatternKind` 末尾
  追加 `GrandQuintile`、在 `AspectPatternOptions` 追加可选
  `quintile_orb_deg`（默认空不检测，有值须有限非负），对十曜每个五曜
  子集按黄经排序检查五个相邻正向差（含首尾回绕）都在 `72° ± orb` 内，
  成员按 `Body` 枚举序、不填 `sign`；名称表加“大五分相”（15 项）。
  验证：桩盘 0/72/144/216/288 默认不报、1.0° 恰 1 条且成员
  `{Sun, Moon, Mercury, Venus, Mars}`；偏移盘 0/73/144/216/288 在 0.5°
  不报；负/NaN 容许度错误；既有格局测试全部通过；三套构建零告警、
  CTest 18/18、19/19、19/19、LAP 通过、文档链接无缺失。见
  [ADR-0288](docs/adr/0288-western-grand-quintile-pattern.md)。
- **相位格局补遗（小三角、楔形、回旋镖 Yod、雷神之锤）（Aspect Pattern Supplement）（2026-12-28，已实现）**：
  缺口第 19 域“格局”仍列 Group、次相位格局与角点/虚点/中点参与未实现。
  公开结构：小三角（Minor Grand Trine）为两曜拱相、第三曜与二者皆六合；
  楔形（Wedge/Arrowhead）为两曜对冲、第三曜与一曜拱相并与另一曜六合；
  回旋镖 Yod（Boomerang Yod）为标准 Yod 加第四曜冲顶点；雷神之锤
  （Thor's Hammer/God's Fist）为两曜刑相、第三曜与二者皆补八分相
  （135°）。本轮追加这四个枚举与 `sesquiquadrate_orb_deg`（默认 2°），
  检测并追加名称；小三角/楔形/雷神之锤成员为基础两曜（枚举序）+顶点，
  回旋镖 Yod 为六合两曜+顶点+冲顶点第四曜；同一三曜/四曜各最多一条；
  只读十曜黄经。桩测试覆盖四个正例、雷神之锤顶点 228° 的默认/放宽
  边界、名称表 14 项与负补八分相容许度错误；真实 DE440s 独立复核扩展
  四类结构分支。未实现 Group、未列出的次相位/谐波格局、角点/虚点/中点
  参与或解释层。来源：
  [moira patterns](https://github.com/TheDaniel166/moira/blob/main/moira/patterns.py)
  与
  [Aspect Configurations: Geometry, Orbs and Practical Interpretation](https://astrobot.chat/en/library/knowledge/reference/configurations/aspect_configurations)；
  本仓库只按公开结构规则自行实现，未复制其代码、数据表、字符串表或资源。
  决定见
  [ADR-0186](docs/adr/0186-western-aspect-pattern-supplement.md) 与
  `docs/WESTERN.md`。三套构建零警告、CTest（18/18、19/19、19/19）与
  全部 29 条 LAP 通过。
- **光线传递与收集（Translation and Collection of Light）（2026-12-28，已实现）**：
  缺口第 18 域把“光线围攻/传递”列为未实现。公开定义：传递光线为一颗
  较轻星曜从较重星曜的身体/相位分离、随即入相另一颗较重星曜；收集
  光线为两颗主要象征星彼此不成相，却都向第三颗更重星曜入相，由该星
  收集两星之光。Middleton 明确说明分离星可“仍在 platick 相位中”，
  轻重采用迦勒底序（土、木、火、日、金、水、月由重到轻）。本轮新增
  `TranslationOfLight`、`CollectionOfLight`、`translations_of_light` 与
  `collections_of_light`：只读七古典行星黄经与视黄经速度，沿用
  `AspectOrbs` 与最佳匹配，由当前速度与角距误差方向判别入相/出相；
  传递要求 translator 比 source/target 都轻且与 source 分离、与 target
  入相；收集要求 collector 比两星都重、两星均向其入相且彼此当前不成相。
  桩测试覆盖传递正例/反向/轻重不符、收集正例与两星成相排除、隔离与
  错误；真实 DE440s 独立枚举并逐项比对。未实现象征星/宫主判断、历史
  与未来入相搜索、外行星参与或解释层。来源：
  [John Middleton, Practical Astrology](https://quod.lib.umich.edu/e/eebo2/A50786.0001.001/1:8.8?print=1;rgn=div2;vid=61484;view=fulltext)、
  [William Ramesey, Astrologia Restaurata](https://quod.lib.umich.edu/e/eebo2/A57689.0001.001/1:15.43?rgn=div2;view=fulltext)
  与 [Lilly Digested, Volume 1](http://www.worldastrology.net/wp-content/uploads/2008/12/lilly-digested-volume-1-by-jane-griscti.pdf)；
  轻重序参考 [Decan](https://en.wikipedia.org/wiki/Decan)；本仓库只按
  公开规则自行实现，未复制其代码、数据表、字符串表或资源。决定见
  [ADR-0185](docs/adr/0185-western-translation-collection-of-light.md)
  与 `docs/WESTERN.md`。三套构建零警告、CTest（18/18、19/19、19/19）与
  全部 29 条 LAP 通过。
- **相位格局六合链（Sextile Chain）（2026-12-28，已实现）**：
  缺口第 19 域“梯形/六合链”仍未实现。公开结构：六合链（Sextile Chain，
  部分资料称 legacy Trapeze）为四曜三条连续六合且两端成冲：A 六合 B、
  B 六合 C、C 六合 D、A 冲 D；不要求两条对角线拱相。与摇篮（1 冲 +
  2 拱 + 3 六合的六边结构）不同，完整 60° 排列时两者同时成立，作为
  子格局分别报告。部分资料把 Trapeze 当作摇篮同义词，本库不单独新增
  `Trapeze` 枚举，而以 `SextileChain` 表示较弱的链。本轮在
  `AspectPatternKind` 末尾追加 `SextileChain`，名称表追加“六合链”；检测
  对每个四曜组合寻找对冲两端，按两种中间顺序检查三条六合；成员顺序为
  对冲两端（枚举较小端在前）加按链序的两个中间星曜；同一四曜最多一条；
  沿用既有六合/冲容许度选项，不新增字段。桩测试覆盖仅六合链（摇篮 0）、
  完整排列时两者同时报告与容许度边界；真实 DE440s 独立复核扩展六合链
  结构分支。未实现 Group、次相位格局、角点/虚点/中点参与或解释层。
  来源：
  [moira patterns](https://github.com/TheDaniel166/moira/blob/main/moira/patterns.py)、
  [Cradle Aspect Pattern](https://astrologist.com/learn/aspects/cradle) 与
  [An Astrologer's Guide To Aspect Patterns](https://www.nylon.com/life/aspect-patterns-in-astrology-explained)；
  本仓库只按公开结构规则自行实现，未复制其代码、数据表、字符串表或
  资源。决定见
  [ADR-0184](docs/adr/0184-western-aspect-sextile-chain.md) 与
  `docs/WESTERN.md`。三套构建零警告、CTest（18/18、19/19、19/19）与
  全部 29 条 LAP 通过。
- **定位星链（Dispositor Chains）（2026-12-28，已实现）**：
  缺口对照第 18 域“古典参数”列有定位星链。公开定义：定位星是某星曜
  所在星座的庙主，反复查询形成有向链；链终止于位于自己庙宫的星曜称
  final dispositor，进入闭环（不含自庙终点）称 terminal cycle，两星
  庙主互容是常见的二元环；公开资料强调参与星曜与守护体系必须显式
  固定，外行星或现代守护不能默认混入。本轮新增
  `DispositorTermination`、`DispositorChain`、`DispositorSet` 与
  `dispositor_chains`：仅七古典行星与传统庙主，只读取七曜黄经；自庙
  星终止为 `FinalDispositor`，闭环为 `TerminalCycle`，`cycle_members`
  按链中从入口起列出，汇总 `final_dispositors` 与 `cycles`（环成员按
  枚举序）。桩测试覆盖全自庙、链到自庙终点、二元/三元环与从尾部入环、
  黄经归一化、隔离与错误路径；真实 DE440s 独立复核链内转移、终止、
  去重与排序。未实现外行星/交点、旺/三分/界/十度/宫位/现代守护定位、
  宫位定位、unresolved、评分或解释层。来源：
  [Dispositorship Doctrine](https://github.com/TheDaniel166/moira/blob/main/wiki/01_doctrines/dispositorship/dispositorship_doctrine.md)；
  本仓库只按公开规则自行实现，未复制其代码、数据表、字符串表或资源。
  决定见 [ADR-0183](docs/adr/0183-western-dispositor-chains.md) 与
  `docs/WESTERN.md`。三套构建零警告、CTest（18/18、19/19、19/19）与
  全部 29 条 LAP 通过。
- **相位格局变体（摇篮与大六合）（Aspect Pattern Variants）（2026-12-28，已实现）**：
  缺口对照把格局列为部分：基础七类已有，摇篮/梯形、Group、大六合与
  次相位格局未做。公开结构：摇篮（Cradle，亦常称 Trapeze）为四曜
  1 冲 + 2 拱 + 3 六合，四点沿半圆约每 60°；大六合（Grand Sextile/
  Star of David）为六曜约每 60°，构成闭合六条六合，几何上另含两个大
  三角与三条对冲。本轮只追加 `Cradle` 与 `GrandSextile`：前者按轴对冲
  与两支撑的六条边逐一核对（沿用六合/拱/冲容许度），后者按黄经排序
  相邻（含回绕）间隔 60° ± 六合容许度；不把大六合的隐含拱/冲作为额外
  门槛，不新增选项字段。成员顺序：摇篮轴两曜 + 支撑两曜（各自 `Body`
  枚举序），大六合按枚举序。桩测试核对两类正例、成员顺序与默认/放宽
  容许度边界；真实 DE440s 独立复核扩展到新增结构分支。未实现梯形/
  六合链、Group、次相位格局、角点/虚点/中点参与或解释层。来源：
  [Cradle Aspect Pattern](https://astrologist.com/learn/aspects/cradle)、
  [Grand sextile (astrology) 定义](http://alexandria.sensagent.com/alexandria-workstation-2011/v2.1/search.main.jsp?w=Grand+sextile+(astrology)&sl=en&tl1=en&dl=en)
  与 [moira patterns](https://github.com/TheDaniel166/moira/blob/main/moira/patterns.py)；
  本仓库只按公开结构规则自行实现，未复制其代码、数据表、字符串表或
  资源。决定见
  [ADR-0182](docs/adr/0182-western-aspect-pattern-variants.md) 与
  `docs/WESTERN.md`。三套构建零警告、CTest（18/18、19/19、19/19）与
  全部 29 条 LAP 通过。
- **马盘（Marks Chart）（2026-12-27，已实现）**：
  缺口对照第 10 域“组合盘/时空盘/马盘”缺马盘。公开定义：先以双方
  出生数据建立戴维森关系盘，再分别取一方本命与该关系盘做第二张戴维森
  盘；一段关系得到两张马盘（各方的本命 + 同一关系盘），时间权重为
  3/4 自身 + 1/4 对方，空间为两次较短弧中点。本轮新增
  `build_marks_chart(provider, natal, relationship, options)`：只读取两盘
  `request.jd_ut1` 与 `location`，复用 `build_davison_chart`；关系盘应
  为戴维森盘结果，函数不验证来源；两方各调用一次。桩测试核对两方马盘
  UT1 2460896.85/2460912.55、地点中点与直接建盘一致，并覆盖输入非 UT1
  字段忽略、非法时间/地点、provider 失败与极区 Placidus；真实 DE440s
  核对两方 UT1 2461139/2461639 与地点中点。来源：
  [Relationship Astrology: The Different Compatibility Charts & How To Read Them](https://www.hercampus.com/school/ucla/relationship-astrology-the-different-compatibility-charts-how-to-read-them/)、
  [Comparing Marks charts](https://astrogarden.proboards.com/thread/1054/comparing-marks-charts?page=1&scrollTo=18270)
  与 [合盘大全：对比盘、组合盘、时空盘和马克思盘之比较](https://www.douban.com/note/859831053/)；
  本仓库只按公开规则自行实现，未复制其代码、数据表、字符串表或资源。
  决定见 [ADR-0181](docs/adr/0181-western-marks-chart.md) 与
  `docs/WESTERN.md`。三套构建零警告、CTest（18/18、19/19、19/19）与
  全部 29 条 LAP 通过。
- **黄道释放峰值/角宫（Zodiacal Releasing Peak/Angular）（2026-12-27，已实现）**：
  公开资料通常以福点起的 1/4/7/10 四角为角宫，但对“峰值（peak）”有
  两种用法：一种把四角统称峰值，另一种把第十宫单列峰值并进一步区分
  1st/10th major、7th moderate、4th minor。本仓库不猜测口径，新增两个
  字段：`is_angular` 表示福点起 1/4/7/10 任一，`is_peak` 表示第十宫；
  福点始终是锚点，不随起运 lot 改变。标记只在
  `zodiacal_releasing_from_chart` 中执行（该函数已有本命福点），对
  L1..L4 每个周期递归设置；显式 `zodiacal_releasing` 不接收福点，字段
  保持 false。桩测试对八组自动起运树与 `max_level=4` 深层递归核对标记，
  并确认显式起运不标记；真实 DE440s 对福点/精神点自动起运树递归核对。
  不实现 major/moderate/minor 细分、任意点自动起运或解释层。来源：
  [Zodiacal Releasing (Aphesis) 文档](https://github.com/g-battaglia/kerykeion/blob/b81527d689991f806f8ea991364b7c3fed4c4c41/site/docs/zodiacal_releasing_factory.md)、
  [stellium CHANGELOG](https://github.com/katelouie/stellium/blob/main/CHANGELOG.md)
  与 [Major Peak Period](https://www.augurine.com/tools/major-peak-period)；
  本仓库只按公开规则自行实现，未复制其代码、数据表、字符串表或资源。
  决定见 [ADR-0180](docs/adr/0180-western-zodiacal-releasing-peak-flags.md)
  与 `docs/WESTERN.md`。三套构建零警告、CTest（18/18、19/19、19/19）与
  全部 29 条 LAP 通过。
- **黄道释放自动起运（Zodiacal Releasing Lot Start）（2026-12-27，已实现）**：
  ADR-0169/0178 的周期接口只接受显式起运时刻与黄经。公开传统从福点或
  精神点起运；福点与精神点互为关于上升点的镜像，`精神点 = 2 × 上升 −
  福点`（与昼/夜公式等价）；另有同宫规则：福点与精神点同星座时，从
  精神点起运需把精神点前移一个星座，福点不动。本轮新增
  `zodiacal_releasing_from_chart(chart, lot, span_years, options)`，起运
  时刻取本命 TDB，`lot` 只接受 Fortune/Spirit，福点沿用
  `part_of_fortune`，精神点用镜像公式；同宫且从精神点起运时生效起点
  前移 30°（保留度数）；其余使用既有 L1..L4 周期与选项。桩测试覆盖
  昼/夜、异宫/同宫四组与错误路径；真实 DE440s 与直接起运比对。
  本 ADR 当时未实现峰值/角宫（公开资料对“四角均为峰值”与“仅第十宫
  为峰值”有不同用法），后由 ADR-0180 增加福点锚点标记。来源：
  [The Lots of Fortune and Spirit in Vettius Valens](https://works.hcommons.org/records/qz3w6-4kr29/files/paper.pdf?download=1)、
  [ZR: Sources, Reconstruction, and Contested Points](https://github.com/katelouie/stellium/blob/4df853d127b85f9689e0c384ac9c68448f9684f4/docs/methodology/research/zodiacal-releasing.md)
  与 [Vettius Valens, Anthology Book IV](https://ia803105.us.archive.org/24/items/livingsignsii/Vettius%20Valens%20Book%20IV_text.pdf)；
  本仓库只按公开规则自行实现，未复制其代码、数据表、字符串表或资源。
  决定见 [ADR-0179](docs/adr/0179-western-zodiacal-releasing-lot-start.md)
  与 `docs/WESTERN.md`。三套构建零警告、CTest（18/18、19/19、19/19）与
  全部 29 条 LAP 通过。
- **黄道释放 L3/L4（Zodiacal Releasing Deeper Levels）（2026-12-27，已实现）**：
  ADR-0169 的基础实现只到 L2。公开资料把黄道释放描述为 L1/L2/L3/L4
  四级递归：L1 以年、L2 以月、L3 以日、L4 更细；每一层从父周期所在
  星座起按黄道顺序，子周期长度为该星座小年数乘该层单位（L2 为
  `year_days / 12`、L3 为 `year_days / 144`、L4 为 `year_days / 1728`）。
  父周期走完 211 个该层单位后跳至父星座对宫，跳转后的首个周期为 LB；
  短父周期的末段子周期截断到父周期终点。本轮把 `zodiacal_releasing`
  的 `max_level` 扩展到 1..4 并改为递归构造；每个父周期最多一次 LB：
  父周期长度最多为子单位的 360 倍，而一圈为 211 个单位，剩余不足第二圈。
  默认仍为 2，L1/L2 结果不变；`max_level` 不在 1..4 时返回错误。
  桩测试以处女 20 年核对水瓶 L2 的 21 个 L3、首个 L3 的 21 个 L4、
  L3 在 527.5 天后的 LB 跳狮子、L4 在 211 个单位后的 LB 跳狮子、末段
  截断与 `max_level=3` 停止；真实 DE440s 以福点起运核对四层嵌套且 L4
  为叶子。来源：
  [Zodiacal Releasing (Aphesis) 文档](https://github.com/g-battaglia/kerykeion/blob/b81527d689991f806f8ea991364b7c3fed4c4c41/site/docs/zodiacal_releasing_factory.md)
  与 ADR-0169 的公开来源；本仓库只按公开规则自行实现，未复制其代码、
  数据表、字符串表或资源。决定见
  [ADR-0178](docs/adr/0178-western-zodiacal-releasing-deeper-levels.md) 与
  `docs/WESTERN.md`。三套构建零警告、CTest（18/18、19/19、19/19）与
  全部 29 条 LAP 通过。
- **戴维森时空盘（Davison Chart）（2026-12-26，已实现）**：
  缺口对照第 10 域“组合盘/时空盘/马盘”缺时空盘（戴维森盘）。公开定义：
  取两人出生时刻（先换算为世界时）的时间中点与出生地点中点，随后以该
  真实时刻/地点起一张星盘；真正戴维森用数据算术平均，大圆中点是关系盘
  变体，另存在校正中天以对齐组合中天的变体。本轮在
  `qizheng/davison.hpp`/`src/ephemeris/davison.cpp`（`qizheng_ephemeris`）
  新增 `DavisonBirth`、`DavisonOptions` 与
  `build_davison_chart(provider, first, second, options)`；时间以双方显式
  UT1 的算术平均，新增 `tt_jd_from_ut1`/`tdb_jd_from_ut1` 反算 TT/TDB；
  空间取纬度算术平均、经度较短弧平均（恰 180° 取归一化算术平均）；
  按 `ChartOptions` 调用 `build_chart` 重建真实中点星盘。仅用双方 UT1 与
  地点，不读取其他时刻字段或各自选项；错误覆盖非有限/越界 UT1、非法
  地点、provider 失败与极区宫制，不静默降级。不处理 UTC/时区/DST/城市库、
  大圆中点、校正中天、马盘、戴维森推运/流年/返照、解释文本、盘种、
  界面或 LAP。桩测试核对北京/纽约中点、时间反算、交换对称、经度跨
  0°/360° 与恰 180°、选项保持与错误路径；真实 DE440s 以 UT1
  2460889/2461889 复核中点盘与直接 build_chart 一致。来源：
  [Overview chart types](https://www.astro.com/cgi/xa.cgi/faq/fq_fh_owtype_e.htm)、
  [Circular charts FAQ](https://www.astro.com/cgi/xa.cgi/faq/fq_fh_round_e.htm)、
  [Skymates（公开档案）](https://archive.org/stream/Book1964LouisMacNeiceAstrology/Book_1949_Jodie%20%26%20Steven%20Forrest_Skymates_djvu.txt)
  与 [astrology-calculators](https://github.com/fahimafrit/astrology-calculators)；
  决定见 [ADR-0177](docs/adr/0177-western-davison-chart.md) 与
  `docs/WESTERN.md`。三套构建零警告、CTest（18/18、19/19、19/19）与
  全部 29 条 LAP 通过。
- **重置盘（Relocation Chart）（2026-12-26，已实现）**：
  缺口对照把“重置盘”列为缺失。公开定义：出生时刻不变，星体在本命盘的
  星座/度数与彼此相位不变，仅按新经纬度重算上升/中天与十二宫头，因而
  落宫可改变；时区/输入层负责先固定同一出生瞬间。本轮在
  `qizheng/western.hpp` 与 `src/western.cpp` 新增
  `build_relocation_chart(provider, natal, new_location)`：复制本命请求的
  TDB/UT1/TT 与 `ChartOptions`，仅替换地点并调用 `build_chart`，不修改
  本命盘。结果保留星体/相位，上升/中天/宫头与落宫按新地点重算；新地点
  非法、provider 失败或极区 Placidus 等排盘错误时返回错误，不静默降级。
  不处理时区/DST/城市库、迁移地点的流年/推运/三限/返照或解释文本；
  不新增盘种、界面或 LAP。桩测试以 Equal 宫制与自定义六合容许度核对
  请求时刻/选项保持、星体/相位不变、角度/宫头与落宫重算并以直接
  `build_chart` 核对，覆盖非法地点/provider 失败/非有限本命时刻；
  真实 DE440s 以北京本命→纽约重置盘复核不变项/差异项及极区 Placidus
  错误。来源：
  [generateRelocationChart](https://pub.dev/documentation/roxyapi/latest/roxyapi/AstrologyApi/generateRelocationChart.html)、
  [Relocated Chart Factory](https://github.com/g-battaglia/kerykeion/blob/b81527d689991f806f8ea991364b7c3fed4c4c41/site/docs/relocated_chart_factory.md)
  与 [US Patent 4,304,554](http://patentimages.storage.googleapis.com/cc/ba/2f/22ae2d35e3d2f6/US4304554.pdf)；
  决定见 [ADR-0176](docs/adr/0176-western-relocation-chart.md) 与
  `docs/WESTERN.md`。三套构建零警告、CTest（18/18、19/19、19/19）与
  全部 29 条 LAP 通过。
- **三限推运时间键（Tertiary Progression T I）（2026-12-26，已实现）**：
  缺口对照把“三限”列为缺失，当时只有次限推运时间键、盘面与相位搜索。
  公开定义：T I 为“一天代表一月”（出生后一天象征生命一个太阴月），
  T II 为“一月代表一年”，后者也常称 minor/quaternary；公开资料对 T I
  的月长有回归月 27.321582 天、恒星月 27.321661 天、朔望月 29.530588
  天以及恒星日/恒星月等变体。本轮新增 `TertiaryProgressionOptions`、
  `TertiaryProgressionMoment` 与 `tertiary_progression_moment`；默认
  `days_per_month = 1.0`、`month_days = 27.321582`（回归月），与次限
  默认采用回归年（365.2422 天）一致；`age_months = (target - natal) /
  month_days`，`progressed = natal + age_months * days_per_month`；
  月长、推进率显式可覆盖（如恒星月/朔望月，或 `days_per_month =
  0.99726966` 的恒星日键）；默认拒绝目标早于本命，`allow_converse=true`
  支持逆向；输入/选项非有限、非正与结果非有限返回错误。函数只做时间键，
  不生成星盘，以 TDB 天为单位，不处理时区/DST；不修改次限、`Chart`、
  盘种、界面或 LAP；不含 T II/minor/quaternary、三限盘种、三限相位
  范围搜索或页面。桩测试覆盖默认 12 月映射、零月、半回归月、自定义
  月长/推进率、恒星日键、逆向与错误路径。来源：
  [Astrological progression](https://en.wikipedia.org/wiki/Astrological_progression)、
  [Astrodienst Forum Archive: Tertiary progressions](https://www.astro.com/forarch/pdf/1462025728.pdf)
  与 [Progressions in astrology](https://archive.org/download/ProgressionsInAstrology/Progressions%20in%20astrology.pdf)；
  决定见 [ADR-0175](docs/adr/0175-western-tertiary-progression-time-key.md)
  与 `docs/WESTERN.md`。三套构建零警告、CTest（18/18、19/19、19/19）与
  全部 29 条 LAP 通过。
- **星体升落与中天（Rise, Set, and Transits）（2026-12-26，已实现）**：
  缺口对照把“行星时/升落”列为缺失；前两轮已补太阳出没/行星时与月相
  时刻，本轮补月亮与其他星体的升落和上下中天，使该域在领域层完整。
  公开定义：升起/落下是星体中心视位置穿过地平线的上下穿越，上中天/
  下中天是时角 0°/±180°；公开阈值约定为太阳 -0.8333°、月球
  `0.7275×水平视差−0.5667°`、其他星体 -0.5667°。本轮在
  `qizheng/planetary_hours.hpp` 与 `src/ephemeris/planetary_hours.cpp`
  （`qizheng_ephemeris`）新增 `RiseSetEventKind`、`RiseSetEvent`、
  `RiseSetOptions`、`RiseSetWindowState`、`RiseSetResult` 与
  `rise_set_events`；支持太阳、月球与水星至冥王星，位置取 provider
  的视黄经/黄纬与距离，经真黄赤交角、地方视恒星时求高度与时角；窗口
  不超过 32 天，按 0.01 天采样并二分，另在上下中天处补查短于采样步长
  的高纬掠地升落；窗口状态显式区分有升落/始终高于/始终低于，采样与
  中天异号而未解析时返回错误。阈值可显式覆盖，覆盖后不依赖月球距离。
  与太阳出没共享赤道/时角/高度内部辅助；不封装恒星、时区/民用日划分、
  地形/逐时折射或行星视半径/视差修正，不接入 `Chart`、盘面或 LAP。
  桩测试覆盖月球/木星/太阳、四类事件与方向/残差、起点边界、极区状态、
  上下中天掠地补查、阈值覆盖与错误路径；真实 DE440s 复核北京月/木/日
  的升落高度、上下中天时角与 `solar_day_times` 一致性。来源：
  [Rise, Set, and Twilight Definitions](https://aa.usno.navy.mil/faq/RST_defs)、
  [AstroRiseSet](https://reference.wolfram.com/language/ref/AstroRiseSet.html)、
  [CAARiseTransitSet_Calculate（skycalc，AA+ 文档）](https://rdrr.io/github/helixcn/skycalc/man/CAARiseTransitSet_Calculate.html)
  与 Meeus *Astronomical Algorithms* 第 15 章；决定见
  [ADR-0174](docs/adr/0174-western-rise-set-transits.md) 与
  `docs/WESTERN.md`。三套构建零警告、CTest（18/18、19/19、19/19）与
  全部 29 条 LAP 通过。
- **月相时刻（Lunar Phases）（2026-12-26，已实现）**：
  缺口对照把“行星时/升落”列为缺失；上轮已实现太阳出没、上中天与 24
  行星时，本轮补月相时刻。公开天文定义：以地心视黄经计，月球视黄经减
  太阳视黄经为 0°、90°、180°、270° 的时刻，依次为新月、上弦、满月、
  下弦。本轮在核心库实现 `LunarPhaseKind`、`LunarPhaseEvent`、
  `lunar_phase_times` 与 `lunar_phase_name`；在包含两端的窗口内以
  0.25 天采样捕捉四个相位的前向穿越，60 次二分细化，窗口上限 400 天，
  事件按时间与相位枚举序排列并合并边界重复；只读取 provider 日月视
  黄经，不需要黄纬、地点、宫头、地球定向或 UT1/TT 换算，因此放在
  `qizheng_core`；不修改 `Chart`、相位表、盘种、界面或 LAP；不包含
  月相照度、食相或民用历换算（月升落与其他星体升落/中天另由 ADR-0174
  提供）。桩测试用
  太阳 0.9856°/天、月亮 13.176°/天的线性模型核对四个相位与下一新月、
  起点边界事件、空窗口与错误；真实 DE440s 核对 70 天窗口的四类相位、
  连续次序、时间间隔与日月视黄经差。来源：
  [USNO: Phases of the Moon](https://aa.usno.navy.mil/faq/moon_phases)
  与 [Sky & Telescope: How is the time of new (or full) Moon defined?](https://skyandtelescope.org/astronomy-resources/astronomy-questions-answers/how-is-the-time-of-new-or-full-moon-defined/)；
  决定见 [ADR-0173](docs/adr/0173-western-lunar-phase-times.md) 与
  `docs/WESTERN.md`。三套构建零警告、CTest（18/18、19/19、19/19）与
  全部 29 条 LAP 通过。
- **太阳出没与行星时（Planetary Hours）（2026-12-26，已实现）**：
  缺口对照把“行星时/升落”列为缺失。公开规则：行星日从日出到下一次
  日出，白昼与黑夜各分十二等分；日主为星期日太阳、星期一月亮、
  星期二火星、星期三水星、星期四木星、星期五金星、星期六土星；第一
  昼时属日主，之后 24 时按迦勒底顺序“太阳、金星、水星、月亮、土星、
  木星、火星”连续循环；日出阈值常取太阳上缘与标准折射约 -0.8333°。
  本轮实现太阳日出/日落/下一次日出/上中天与 24 行星时（含日主、当前
  时与起止 TDB），默认阈值可覆盖、二分求穿越、对太阳时角跨零二分求上中天；
  星期由调用方显式给出，领域层不做时区/DST/日期线。因需要
  `tt_jd_from_tdb`/`ut1_jd_from_tdb` 与 `earth_orientation`，新接口放在
  `include/qizheng/planetary_hours.hpp` 并实现于 `qizheng_ephemeris` 目标，
  不在仅链接 Core 时可用的接口中；极昼极夜、缺少完整日出-日落-日出序列
  或其他边界异常返回错误；月相时刻由 ADR-0173、月升落与其他星体
  升落/中天由 ADR-0174 另提供，本函数不包含极区替代约定、逐时折射或
  界面/LAP。
  桩线性太阳与真实 DE440s 测试都放在
  `chart_jpl_test`（已链接星历目标），因此不改变 CTest 数量；无数据时
  该测试整体跳过。来源：
  [Planetary Hours: Chaldean Order, Calculation for a Date and Place, and Electional Use](https://astrobot.chat/en/library/knowledge/reference/techniques/planetary_hours)
  与 [Approximating the upper limb elevation](https://docs.api.met.no/doc/assets/UpperLimbElevation.pdf)；
  决定见 [ADR-0172](docs/adr/0172-western-planetary-hours.md) 与
  `docs/WESTERN.md`。三套构建零警告、CTest（18/18、19/19、19/19）与
  全部 29 条 LAP 通过。
- **相位格局（Aspect Patterns）（2026-12-26，已实现）**：
  缺口对照把相位格局列为缺失。公开资料把格局定义为三颗以上星曜由多个
  相位闭合的图形，并强调格局容许度通常比普通相位更紧，过宽会产生
  “近似格局”。本轮实现十曜黄经上的大三角（三拱）、T 三角（冲相加
  两刑）、大十字（两冲加四刑）、Yod（六合加两梅花）、风筝（大三角
  加一曜与一顶点对冲、与另两顶点六合）、神秘矩形（两冲加两拱两六合）
  与同星座星群；各相位容许度独立，默认六合 5°、刑/拱/冲 6°、梅花 3°
  （取公开资料工作范围的项目中值），可逐项覆盖；星群按同星座分组、
  默认至少 3 曜且阈值只接受 3..10。只读取 `Chart::bodies` 的十曜黄经，
  不读取 `Chart::aspects`、角点、虚点或中点，不调用星历；成员顺序固定，
  所有可行子格局都会报告（大十字含其 T 三角，风筝连同大三角）。新增
  `AspectPatternKind`、`AspectPattern`、`AspectPatternOptions`、
  `AspectPatternSet`、`aspect_patterns` 与 `aspect_pattern_name`；
  不修改 `Chart`、相位表、盘种、界面或 LAP；本 ADR 当时不包含梯形/
  六合链、Group、大六合、次相位格局、角点/虚点/中点参与或解释文本
  （摇篮与大六合后由 ADR-0182 补充）。桩测试
  逐一构造七类并核对子格局、成员顺序、容许度边界、星群阈值、名称与
  错误路径；真实 DE440s 逐条复核几何、成员顺序、星群星座、去重与排序。
  来源：
  [Aspect Configurations: Geometry, Orbs and Practical Interpretation](https://astrobot.chat/en/library/knowledge/reference/configurations/aspect_configurations)；
  决定见 [ADR-0171](docs/adr/0171-western-aspect-patterns.md) 与
  `docs/WESTERN.md`。三套构建零警告、CTest（18/18、19/19、19/19）与
  全部 29 条 LAP 通过。
- **希腊十年（Decennials）（2026-12-26，已实现）**：
  缺口对照把希腊十年列为缺失。公开规则：七主周期各 129 个月（10 年
  9 个月），共 903 个月（75 年 3 个月）；129 是七曜小年之和（太阳 19、
  月亮 25、水星 20、金星 8、火星 15、木星 12、土星 30）；昼生太阳、
  夜生月亮为起算光体，其余六曜按本命黄经从光体起的顺行黄道弧升序排列；
  每主周期内 L2 从主星起按同一序列循环，长度取各曜小年月数。公开资料
  另有其他起算、年长与月制变体。本轮实现 L1/L2、129 个月主周期、
  360 天分配年（一月 = 年长/12）且可覆写、光体起算序列、七主周期循环、
  末段截断与 `max_level` 1/2；行星黄经并列或与光体同黄经时显式报错；
  预计主周期超过 10000 也报错。新增 `DecennialsOptions`、
  `DecennialsPeriod`、`DecennialsSet` 与 `decennials`；不调用星历、
  不修改 `Chart`、相位表、盘种、界面或 LAP；不包含 L3/L4、其他起算
  约定、民用历月/太阳年换算、其他小年表或解释文本。桩测试核对昼夜序列、
  L1/L2、截断、自定义年长与错误路径；真实 DE440s 以法达的昼夜标志
  交叉核对，并从真实黄经独立重算序列。来源：
  [Decennials: Planetary Periods of Life](https://astrobot.chat/en/library/knowledge/techniques/ancient/decennials)
  与 [Vettius Valens, Anthology（Mark T. Riley 译本整理）](https://github.com/janegca/latex-valens)；
  决定见 [ADR-0170](docs/adr/0170-western-decennials.md) 与
  `docs/WESTERN.md`。三套构建零警告、CTest（18/18、19/19、19/19）与
  全部 29 条 LAP 通过。
- **黄道释放（Zodiacal Releasing）（2026-12-26，已实现）**：
  缺口对照把黄道释放列为缺失。公开规则：十二星座小年依次为白羊 15、
  金牛 8、双子 20、巨蟹 25、狮子 19、处女 20、天秤 8、天蝎 15、
  射手 12、摩羯 27、水瓶 30、双鱼 12，合计 211；L1 从起运黄经所在
  星座起按黄道顺序，每段 `小年 × year_days`，经过双鱼后继续白羊，
  L1 不触发 LB，起运黄经只决定起始星座，不按度数缩短首段；L2 在每个
  L1 内从该 L1 的星座起，每段 `小年 × year_days / 12`，若 L1 超过
  211 个 L2 单位，走完十二星座后跳到该 L1 起始星座的对宫并继续，
  跳转后的首个 L2 标 `is_loosing_of_the_bond`，否则末项截断到父周期
  终点。本轮实现显式起运时间与黄经的 L1/L2，`year_days` 默认 360 天
  古典年且可覆写，`span_years` 为分析跨度，`max_level` 支持 1/2；
  不调用星历、不读取 `Chart`，基础版本当时未实现 L3/L4、峰值/角宫、Fortune/Spirit
  自动起运、同宫精神点前移、其他小年表或解释文本。新增
  `ZodiacalReleasingOptions`、`ZodiacalReleasingPeriod`、
  `ZodiacalReleasingSet` 与 `zodiacal_releasing`。桩测试以处女 20 年
  核对 15 个 L2、LB 与截断，并覆盖 30 年 L1 循环、`max_level=1`、
  起运度数不缩短首段、自定义年长与错误路径；真实 DE440s 用福点作为
  显式起运黄经核对结构。来源：
  [Zodiacal Releasing: The Chapters of Fortune and Spirit](https://astrobot.chat/en/library/knowledge/techniques/ancient/zodiacal_releasing)
  与 [Vettius Valens, Anthology Book IV](https://ia803105.us.archive.org/24/items/livingsignsii/Vettius%20Valens%20Book%20IV_text.pdf)；
  决定见 [ADR-0169](docs/adr/0169-western-zodiacal-releasing.md) 与
  `docs/WESTERN.md`。三套构建零警告、CTest（18/18、19/19、19/19）与
  全部 29 条 LAP 通过。
- **小限日度（Profections Daily）（2026-12-26，已实现）**：
  公开资料记载日度小限有每月份十二等分（平均约 2.5 天）、一日一宫、
  月分十三等分等不同做法。本项目在 ADR-0162 的固定回归年与十二等分
  月度基础上，把每个月再等分为十二份，`day_length = year_days / 144`；
  日度从该月小限星座起每份前进一宫，月界处归零，顺/逆方向沿用同一
  `profected_sign` 序列；不采用太阳返照月长。扩展 `ProfectionResult`
  增加 `day_index` 与 `day`，不新增函数，不改变年度/月度语义。桩测试
  核对年龄 0 内十二份日度、日界/月界/年界、自定义起点与顺/逆行；
  真实 DE440s 核对出生、日度、一周年、自定义太阳起点与逆行。来源：
  有关月度/日度小限的公开讨论（十二等分与约 2.5 天口径、其他日度法
  差异；链接见 [ADR-0168](docs/adr/0168-western-profections-daily.md)）；
  决定见 [ADR-0168](docs/adr/0168-western-profections-daily.md) 与
  `docs/WESTERN.md`。三套构建零警告、CTest（18/18、19/19、19/19）与
  全部 29 条 LAP 通过。
- **尊贵评分与宫神星（Dignity Scores and Almuten Figuris）（2026-12-26，已实现）**：
  缺口对照把“尊贵评分、宫神星”列为古典参数中的缺口。Lilly
  《Christian Astrology》给出庙 5、旺 4、三分 3、界 2、十度 1，
  陷 -5、弱 -4、游走 -5；多项同时成立时相加。宫神星采用太阳、月亮、
  上升、福点与出生前朔望五处，对七古典行星分别评分后合计，总分最高者
  即宫神星；并列时全部返回。出生前朔望为出生前最近一次日月合/冲，
  公开说明有取太阳度或月亮度的差异，本轮采用月亮黄经；目标时刻恰为
  朔望时包含该时刻，搜索窗口为向前 16 天。新增 `DignityScore`、
  `DignityScoreSet`、`dignity_scores`、`SyzygyKind`、`PrenatalSyzygy`、
  `prenatal_syzygy`、`AlmutenPlaceKind`、`AlmutenPlace`、
  `AlmutenFigurisSet` 与 `almuten_figuris`。评分沿用既有尊贵标志与
  `DignityOptions`；参与主星在本项目按一次三分尊贵计 +3，不另设 1 分
  权重；游走仅在既无尊贵也无陷/弱时计 -5。宫神星不要求宫头或其他五颗
  行星，使用 provider 搜索朔望；不修改 `Chart`、既有相位表、盘种、界面
  或 LAP；不包含偶然尊贵、宫位/日主/时主、中天宫神星、特殊度或宫神星
  加重。桩 provider 核对新月、满月、生日恰为满月、无朔望、慢速无朔望、
  provider 失败与非有限目标；桩盘核对日/夜、参与主星、游走、失势与
  五处宫神星（五处合计与并列）；真实 DE440s 以 `classical_dignities`
  标志重算评分，并复算朔望日月黄经与合冲夹角。来源：Lilly
  《Christian Astrology》(1659)、公开宫神星手工说明
  [How to Calculate the Almuten Figuris by Hand](https://traditional-astrology.com/blog/calculate-almuten-figuris.html)
  与 [Almuten figuris: five places and dignity points](https://www.sidusvita.com/almuten)；
  决定见 [ADR-0167](docs/adr/0167-western-dignity-scores-almuten.md) 与
  `docs/WESTERN.md`。三套构建零警告、CTest（18/18、19/19、19/19）与
  全部 29 条 LAP 通过。
- **接纳（Reception）（2026-12-26，已实现）**：
  缺口对照把“接纳”列为古典参数中的缺口。Lilly《Christian Astrology》
  把接纳定义为两颗象征星处于彼此尊贵中，列举庙、旺、三分、界、十度；
  一颗行星位于另一颗的尊贵中时，后者是接收者。互惠接纳是两个方向都
  成立。传统对是否把两星成相作为成立条件分歧明显，因此本轮默认
  `require_aspect=false`（Lilly 的尊贵定义），可由调用方开启并要求
  `AspectOrbs` 匹配；不读取 `Chart::aspects`，相位由七曜黄经计算。
  新增 `ReceptionDignity`、`ReceptionOptions`、`Reception`、
  `MutualReception`、`ReceptionSet`、`receptions` 与
  `reception_dignity_name`；只处理七古典行星，排除自身；五类尊贵都
  参与，三分沿用既有 `DignityOptions`；默认不要求宫头、上升/中天，不
  调用星历，不改 `Chart`、既有相位表、盘种、界面或 LAP；不包含外行星、
  交点、角度接纳，不包含评分、入相/出相、光线传递、定位星链、宫神星
  或特殊度。桩测试核对日/夜生、25 条默认接纳与 4 对互惠、参与主星
  （30 条/5 对）、相位过滤（20 条/3 对）、自定义 sextile 与显式
  quintile、错误路径及外行星无关；真实 DE440s 以尊贵结果和
  `Chart::aspects` 独立重建并逐条核对，确认清空宫头或 `Chart::aspects`
  不改变结果。来源：William Lilly《Christian Astrology》(1659) 的接纳
  章节与 Wikipedia `Mutual reception`；决定见
  [ADR-0166](docs/adr/0166-western-receptions.md) 与
  `docs/WESTERN.md`。三套构建零警告、CTest（18/18、19/19、19/19）与
  全部 29 条 LAP 通过。
- **中点相位（Midpoint Aspects）（2026-12-26，已实现）**：
  缺口对照此前指出独立中点表已有、但中点相位仍缺。公开中点资料把中点视为
  敏感点，其他行星或角度可对其形成相位；常用中点容许度小于普通本命
  相位，常见入口默认约 1.5°（个别作者建议 1.5°–3°），并无所有作者统一
  的硬规则。本轮定义 `midpoint_aspects`：以 `chart_midpoints` 相同的
  较短弧 direct 中点为被相位点，检查除组成锚点外的第三锚点，只算合/
  六合/刑/拱/冲五个主相位；五个主相位共用 `orb_deg`，默认 1.5° 且可
  覆盖；对点接触以冲相出现在 direct 上，不重复输出对点合相；不要求
  宫头、GAST、地点或黄纬。新增 `MidpointAspectOptions`、`MidpointAspect`、
  `MidpointAspectSet` 与 `midpoint_aspects`；结果按中点对顺序再按触发锚点
  顺序排列，每对最多一条最佳匹配；不调用星历、不改 `Chart`、既有相位表、
  盘种、界面或 LAP；不包含对点独立相位（后续由 ADR-0211 提供）、中点与
  中点相位、宫头触发、次相位、按星体容许度或相位搜索（90°盘与中点树由
  后续 ADR-0199 追加，45°/22.5°折叠盘由 ADR-0210 追加）。
  桩测试覆盖全部 12 锚点、
  合/六合/刑/拱/冲、直接对点以冲相出现、排除组成锚点、结果顺序、默认
  1.5° 与自定义 1.0°、缺星曜/非有限输入/非法容许度；真实 DE440s 核对
  与独立中点表一致、五个主相位、角距/偏差与默认 1.5°。来源：
  Wikipedia `Midpoint (astrology)`、公开中点接触/容许度讨论与既有
  ADR-0160；决定见 [ADR-0165](docs/adr/0165-western-midpoint-aspects.md)
  与 `docs/WESTERN.md`。三套构建零警告、CTest（18/18、19/19、19/19）
  与全部 29 条 LAP 通过。
- **映点与赤纬（Antiscia and Declination）（2026-12-26，已实现）**：
  缺口对照把映点、赤纬列为古典参数中的缺口。公开传统中，映点是黄道
  度数关于 0° Cancer 与 0° Capricorn 至点轴的镜像：映点为
  `(180° − λ) mod 360°`，对映点为其 180° 对点即
  `(360° − λ) mod 360°`。映点不是赤纬平行：带黄纬的行星可以落在映点
  上却有不同赤纬；Skyscript 的历史整理明确区分这两套概念。映点接触的
  传统史例以直接合到映点或对映点为主，容许度大小没有统一数值；
  本轮只做直接接触，不判断对反射点的六合/刑/拱/冲，也不计算十二宫宫头。
  赤纬由公开球面天文公式 `sin δ = sin β cos ε + cos β sin ε sin λ`
  求得，平行/反平行按赤纬关系判断；公开资料常见约 1°12′ 容许度，
  本轮默认 1.2° 且可覆写。新增 `ChartPoint`（`MidpointAnchor` 别名）、
  `AntiscionPosition`、`AntiscionSet`、`AntiscionContactOptions`、
  `AntiscionContact`、`AntiscionContactSet`、`DeclinationPosition`、
  `DeclinationSet`、`DeclinationAspectOptions`、`DeclinationAspect`、
  `DeclinationAspectSet`、`antiscion_longitude_deg`、
  `contra_antiscion_longitude_deg`、`antiscion_positions`、
  `antiscion_contacts`、`declination_deg`、`declination_positions`、
  `declination_aspects`、`chart_point_name`、`antiscion_kind_name` 与
  `declination_aspect_kind_name`。映点位置需要宫头覆盖反射点；直接接触
  与赤纬只需要十曜/上升/中天，不要求宫头；十曜赤纬使用各自黄纬，
  上升/中天按黄纬 0°。位置函数不调用星历、不修改 `Chart`、相位、盘种、
  界面或 LAP；不包含宫头映点、接纳、特殊度、恒星赤纬等。桩测试覆盖
  12 锚点名称、映点公式与对合、映点位置/星座/宫位、直接接触与容差边界、
  赤纬公式、黄纬与赤纬位置、平行/反平行的同号/异号及零赤纬约定、
  错误路径；真实 DE440s 核对映点/对映点位置与宫位、接触结构、赤纬
  位置与平行/反平行结构。来源：Deborah Houlding《The Classical Basis
  of Antiscia and Contra-antiscia》（Skyscript）、Wikipedia
  `Astrological aspect` 与 Meeus《Astronomical Algorithms》的坐标转换
  公式；决定见 [ADR-0164](docs/adr/0164-western-antiscia-declination.md)
  与 `docs/WESTERN.md`。三套构建零警告、CTest（18/18、19/19、19/19）与
  全部 29 条 LAP 通过。
- **古典尊贵（Essential Dignities）（2026-12-26，已实现）**：
  缺口对照中西方“古典尊贵/宫神星/古典参数”列为缺失；既有七政庙旺表
  不能用于西方古典体系。公共传统规则：庙（domicile）、旺（exaltation）、
  三分（triplicity）、界（terms/bounds）、十度（face），以及陷（detriment）
  与弱（fall）两项失势。旺、陷、弱按整星座判定，不按旺的精确度数加权。
  三分有体系差异：多罗修斯有昼/夜/参与三位主星；托勒密只有昼/夜两位，
  水象三分昼/夜均为火星（Lilly 亦明确按昼夜取主星与水象例外）。界有
  埃及界与托勒密界两套；埃及界按《Tetrabiblos》的行星度数合计（水 76、
  金 82、火 66、木 79、土 57）核对，公开整理中偶见天蝎/射手异文未采用；
  托勒密界采用 Oxford 星盘术语页列表。十度用迦勒底秩序，从白羊第一段
  火星起循环。新增 `ClassicalRuler`、`TriplicitySystem`、`TermSystem`、
  `DignityOptions`、`TriplicityRulers`、`ClassicalDignity`、
  `ClassicalDignitySet`、`classical_dignities` 与 `classical_ruler_name`；
  结果按日、月、水、金、火、木、土给出庙/旺/三分/界/十度与陷/弱标志、
  界区间、十度序号与各层主星。三分与界体系、是否计入参与主星均显式；
  昼夜沿用 `part_of_fortune` 的太阳几何高度口径。不调用星历、不修改
  `Chart`、相位、盘种、界面或 LAP；不包含评分、宫神星、接纳、映点、
  赤纬、特殊度、夹宫、光线围攻/传递、定位星链或相位格局。桩测试覆盖
  12 星座庙旺陷弱、七曜名称、昼夜与两套三分、界表 12×5 全段/边界/度数
  合计、36 个十度与边界、混合星盘及错误路径；真实 DE440s 核对七曜位置、
  界区间、十度索引、标志与主星、默认/替代选项与昼夜一致性。来源：
  Ptolemy《Tetrabiblos》I.23–24 公开英译、Oxford 星盘术语页、Wikipedia
  `Triplicity` 与 `Decan`、Lilly《Christian Astrology》p.127；决定见
  [ADR-0163](docs/adr/0163-western-essential-dignities.md) 与
  `docs/WESTERN.md`。三套构建零警告、CTest（18/18、19/19、19/19）与
  全部 29 条 LAP 通过。
- **小限（Profections）（2026-12-26，已实现）**：
  缺口对照把小限列为缺失，并注明七政小限是另一体系、不能与西方
  Profections 混算。公开规则：年龄 0 至第一年末为第一宫，此后每完成
  一年前进一个星座，按整宫计；起点通常取上升，也可显式指定其他起点；
  传统按顺行推进，逆行计数作为本轮显式研究选项。月度有太阳度、回归年
  十二等分、十三等分等不同口径，Ptolemy 等文献还记载日度小限。本轮只
  实现年度＋月度：年龄 0 起、整宫计数、默认上升、可选任意黄经起点、
  固定回归年边界（默认 365.2422 TDB 天）、一年十二等分；只用七古典
  行星为星座守护星。新增 `ProfectionRuler`、`ProfectionDirection`、
  `ProfectionOptions`、`ProfectionPeriod`、`ProfectionResult`、
  `profection_at` 与 `profection_ruler_name`。不调用星历、不修改 `Chart`、
  相位、盘种、界面或 LAP；时度、太阳返照年界、十三等分等其他月制与
  中世纪小限当时未实现（太阳返照年/月后续由 ADR-0209 提供；十三等分
  后续由 ADR-0205 提供）；日度小限已由后续
  [ADR-0168](docs/adr/0168-western-profections-daily.md) 以每月份十二
  等分追加。桩测试覆盖年龄 0–13 的整宫循环、月度十二
  等分与边界、自定义起点、顺/逆方向、自定义年长与错误路径；真实
  DE440s 核对出生、一周年、自定义太阳起点、逆行及早于本命错误。来源：
  公开 Hellenistic timing 整理（援引 Vettius Valens、al-Bīrūnī、Ptolemy）
  与年度小限说明；决定见 [ADR-0162](docs/adr/0162-western-profections.md)
  与 `docs/WESTERN.md`。三套构建零警告、CTest（18/18、19/19、19/19）与
  全部 29 条 LAP 通过。
- **法达（Firdaria）（2026-12-26，已实现）**：
  缺口对照把法达列为缺失，并列出主/子周期、昼夜序、节点位与可选两轮。
  公开传统规则：七曜主周期太阳 10、金星 8、水星 13、月亮 9、土星 11、
  木星 12、火星 7 年；北交点 3 年、南交点 2 年；昼生太阳起、夜生月亮起，
  均按迦勒底顺序循环；每颗行星主周期分成七个等长行星子周期，从主周期
  统治者起沿同一顺序循环；节点主周期不细分；75 年后周期重来。夜生
  交点位置存在两派：阿布·马沙尔/比鲁尼置于全部七曜后（70–75 岁），
  博纳蒂/佐勒置于火星后（39–44 岁），昼生两派相同。新增
  `FirdariaRuler`、`FirdariaNodePlacement`、`FirdariaOptions`、
  `FirdariaSubperiod`、`FirdariaMajorPeriod`、`FirdariaSet`、
  `FirdariaMoment`、`firdaria_periods`、`firdaria_at` 与
  `firdaria_ruler_name`；节点位置、是否含节点、1/2 轮重复均在选项中
  显式给出，年长默认 365.2422 天可覆写，昼夜沿用太阳几何高度判定。
  不修改 `Chart`、相位、盘种、界面或 LAP；不实现节点子周期（现代
  AB 比例法后续由 ADR-0212 追加）。桩测试覆盖昼/夜顺序、节点两派、子周期、轮数与自定义年长、
  目标边界和错误路径；真实 DE440s 核对 9 主周期、75 年、子周期结构与
  查询。来源：Wikipedia `Firdaria` 与 AstrologyNew 的节点位置历史综述；
  决定见 [ADR-0161](docs/adr/0161-western-firdaria.md) 与
  `docs/WESTERN.md`。三套构建零警告、CTest（18/18、19/19、19/19）与
  全部 29 条 LAP 通过。
- **独立中点表（2026-12-26，已实现）**：
  缺口对照把“中点”列为缺失，并指出此前只有组合盘内部中点。公开中点
  概念是两黄经在较短弧上的中点，且对宫点同样敏感；为与组合中点盘一致，
  将已有较短弧中点公式抽为内部共用 `shorter_arc_midpoint_deg`，组合盘
  中天与星体调用点不变。新增 `MidpointAnchor`（十曜与上升、中天）、
  `MidpointPosition`、`MidpointSet`、`chart_midpoints` 与
  `midpoint_anchor_name`；固定枚举 66 对，返回 `direct`/`opposite`
  黄经、星座/度数与落宫。要求十曜黄经、上升/中天与宫头有限且宫头覆盖
  两个极点，错误显式返回；不修改 `Chart`、相位、盘种、界面或 LAP；
  不计算中点相位。桩测试覆盖 66 对、跨 0°/恰 180°/跨 180°、名称与
  错误路径；真实 DE440s 核对顺序、对宫、星座/落宫与日月中点。来源：
  `include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`；决定见
  [ADR-0160](docs/adr/0160-western-chart-midpoints.md) 与
  `docs/WESTERN.md`。三套构建零警告、CTest（18/18、19/19、19/19）与
  全部 29 条 LAP 通过。
- **七赫尔墨斯点（2026-12-26，已实现）**：
  缺口对照中阿拉伯点只实现了福点。按 Paulus Alexandrinus 传统的七个
  赫尔墨斯点与公开公式表：福点和精神点互换日/月相减项；爱欲点为
  `Venus - Spirit`（夜生反向）；必然点/勇气点/复仇点分别为
  `Fortune - Mercury/Mars/Saturn`（夜生反向）；胜利点为
  `Jupiter - Spirit`（夜生反向）。昼夜继续由太阳几何高度判定，复用
  `part_of_fortune` 的同一几何实现；新增 `LotKind`、`LotPosition`、
  `LotSet` 与 `hermetic_lots`，结果含 `day_chart` 与固定顺序七个点的
  黄经、星座/度数、落宫，`lot_name` 返回中文名。要求七个古典星曜、
  太阳黄纬、上升点与十二宫头有限且宫头覆盖七点，错误显式返回。
  不修改 `Chart`、相位、既有宫位表、盘种、界面或 LAP；桩测试核对
  昼/夜两组公式、福点与 `part_of_fortune` 一致、名称与错误路径；
  真实 DE440s 核对本命盘七点结果与福点一致性、星座/落宫字段。
  来源：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`；决定见
  [ADR-0159](docs/adr/0159-western-hermetic-lots.md) 与
  `docs/WESTERN.md`。三套构建零警告、CTest（18/18、19/19、19/19）与
  全部 29 条 LAP 通过。
- **西洋交点与平莉莉丝虚点（2026-12-26，已实现）**：
  缺口对照把南北交点与莉莉丝列为 P0“星体与点”缺口；既有
  `provider.lunar_points` 已返回真升交点、平升交点与平远地点，无需
  新星历。公开定义核实：真交点为月球瞬时/振动交点，平交点为平滑平均
  交点；通常所称 Black Moon Lilith 是平月球远地点（Mean Lilith），
  true Lilith 需另算。新增 `NodeModel`（必须显式选择 TrueNode/MeanNode）
  与 `LunarPointKind`（NorthNode/SouthNode/MeanLilith）；函数显式接收
  TDB 与宫头，三次调用 provider 月球点（中心与前后 ±0.5 天）求虚点
  中心差分速度；南交点为所选北交点加 180°，莉莉丝固定取
  `mean_apogee_deg`；星座用 `zodiac_position`，落宫用
  `house_of_longitude`。时间、交点取法、宫头/provider 失败、虚点黄经
  非有限或宫头不覆盖时返回错误，不静默选择交点或宫位。桩测试核对
  真/平两种模式的北/南交点、莉莉丝、速度、逆行、星座与落宫及错误
  路径；真实 DE440s 端到端核对 provider 月球点、速度、星座与落宫。
  不修改 `Chart`、相位、现有盘种、界面或 LAP；三套构建零警告、CTest
  （18/18、19/19、19/19）与全部 29 条 LAP 通过。来源：
  `include/qizheng/western.hpp`、
  `src/western.cpp`、`tests/western_test.cpp`、
  `tests/chart_jpl_test.cpp`；决定见
  [ADR-0158](docs/adr/0158-western-lunar-points.md) 与
  `docs/WESTERN.md`。
- **西洋宫制补齐（2026-12-26，已实现）**：
  第三方缺口对照列出的主要宫制中，Koch、Morinus、Topocentric 与
  Equal(MC) 尚未实现。按公开宫制文献与球面几何独立推导：
  Koch 以中天赤纬 `δ_MC=asin(sin MC·sin ε)` 求半日弧
  `SA=acos(−tan φ·tan δ_MC)`，11/12/2/3 宫头分别取
  `Asc(θ−2SA/3)`、`Asc(θ−SA/3)`、`Asc(θ+SA/3)`、`Asc(θ+2SA/3)`；
  Equal(MC) 以中天为第 10 宫头每 30° 一宫；Morinus 将天赤道按
  `θ+(n−10)·30°` 分段，以 `λ=atan2(sinα·cosε, cosα)` 投影到黄道，
  与纬度无关；Topocentric 用 Polich–Page 极因子 1/3、2/3 与
  H=30/60/120/150 公式。Koch 在 `|φ| ≥ 90°−ε` 或半日弧无定义时返回
  错误，不静默退化；其余宫制保持显式输入校验与错误策略。测试以六组
  地点（含 65°N、南纬 33.9°）核对四种宫制全部 12 宫头（阈值
  `1e-4°`），并核对 Koch 66°N 成功、67°N 报错。三套构建、CTest、
  29 条 LAP 通过；应用仅补名称映射，选择器、LAP 与截图不变。来源：
  `include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`app/src/western_view_model.cpp`；
  决定见
  [ADR-0157](docs/adr/0157-western-house-systems-completion.md) 与
  `docs/WESTERN.md`。
- **西洋次相位与可选容许度（2026-12-26，已实现）**：
  第三方缺口对照把“扩到 11 种相位”列为 P0，原有领域只有五项主相位。
  公开资料给出六种次相位的几何角：半六合 30°、半刑 45°、五分相 72°、
  补八分相 135°、补五分相 144°、梅花相 150°；容许度没有统一标准，
  不同传统与星体口径不同，因此只采用几何角、不设置次相位默认容许度、
  不导入任何软件的相位/容许度表。`AspectKind` 在原有五项后追加六项，
  `AspectOrbs` 新增六个默认空的 `std::optional<double>`；匹配只检查
  已启用项并沿用最小误差规则，默认输出不变，主相位仍先于次相位。
  `TransitSearchOptions`、`ProgressionSearchOptions`、
  `SolarArcSearchOptions` 各追加 `aspect_orbs`，精确搜索只把已启用
  相位加入目标，不用容许度截断事件。应用只补 `aspect_color` 的
  `default` 以避免严格构建警告，不改界面、LAP 或截图。测试核对默认
  6 条、启用后 14 条、六种次相位逐一匹配、三类搜索启用后的结果与
  非法值；三套构建零警告、CTest（18/18、19/19、19/19）与全部 29 条
  LAP 通过。来源：
  `include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`app/src/western_page.cpp`；
  公开定义见
  [Astrological aspect](https://en.wikipedia.org/wiki/Astrological_aspect)、
  [Western astrology](https://en.wikipedia.org/wiki/Western_astrology)
  与 George Wharton（1683）的公开文献；决定见
  [ADR-0156](docs/adr/0156-western-secondary-aspects.md) 与
  `docs/WESTERN.md`。
- **西洋宫制扩展（2026-12-26，已实现）**：
  第三方缺口对照的 P0 基础项先从多宫制开始；现有
  `HouseSystem` 只有 Placidus/整宫制。新增 Porphyry、Equal、Alcabitius、
  Campanus、Regiomontanus 五个值，并按公开宫制定义用本仓库球面几何独立
  推导：Porphyry 四象限三分；Equal 从精确上升每 30°；Alcabitius 按
  上升点半日弧 RA 三分再投影；Campanus 按卯酉圈 30° 分点的位置圈；
  Regiomontanus 按天赤道 30° 分点的位置圈；后两者由闭式交点方程的
  两根按 `Asc→Desc`/`Desc→Asc` 半弧选根。现有 Placidus 极区报错与
  整宫制行为不变；新宫制候选根无法落入对应半弧时同样报错，不静默
  改用他制。应用仅补 `house_system_name` 名称映射；输入面板/CLI/LAP
  仍只提供 Placidus/整宫制，故不改变界面、说明或截图。领域测试新增
  六组地点（J2000、北京、赤道、60°N 10°W、悉尼、65°N）对五种宫制
  全部 12 宫头的参考核对（阈值 `1e-4°`）；参考值来自公开定义的
  开发期计算，不进入运行时。三套构建零警告、CTest（18/18、19/19、
  19/19）、应用测试与既有 29 条 LAP 全部通过；不改星历、依赖、界面
  或数据。来源：`include/qizheng/western.hpp`、
  `src/western.cpp`、`tests/western_test.cpp`、
  `app/src/western_view_model.cpp`；决定见
  [ADR-0155](docs/adr/0155-western-house-systems-extension.md)、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md` 与 `README.md`。
- **第三方功能缺口对照（2026-12-26，仅调研，未改业务代码）**：
  只读梳理三家第三方参照（两家移动端与一家 Java 端；按用户要求不写
  具体名称）的功能域、可见行为、默认值与边界。明确原则：三家的算法、
  数据模型、精度口径与输出 schema 与本仓库完全不同，我们是新架构自研；
  只借功能清单与用户可见能力，不复现其算法/数值/schema，也不以其输出
  作为数值验收真值。结论：按同一 25 个西洋
  功能域，qizheng 现有 7 个完整（本命、行运、次限、太阳/太阴返照、太阳弧、
  比较盘）、8 个部分（天象单盘、组合/时空/马盘、阿拉伯点/lots、中点、法达、
  小限、古典尊贵、恒星黄道与宫制）、10 个缺；两家移动端分别为 16/25 与 25/25。七政 12 块中
  qizheng 为 8 有、3 部分（命/身宫度与命主/身主/阴阳、庙旺中的独立“殿”）
  与 1 缺（五行生克制化）；qizheng 现有授时历宿度、99 表神煞、18+24
  化曜与 144+244 星格比第三方移动端更完整，不回退到其表。Java 端额外
  差异包括主限、高奎林、二十四山、通用恒星、三种宿制、计都远地点流派、
  now 环、顶度/顶星、当前小限环、日级时间轴、次限单轮、SVG 导出、
  信息块拖动/字号、城市库/时区与完整四十星案回归。实现原则：
  这些资料只当功能清单和行为边界，不复制其反编译代码、字符串表、数据表
  或资源；须用公开标准/传统规则/公开星表自实现，沿用无 SWE、JPL DE 与
  现有许可链。优先级建议：P0 宫制、相位/容许度、交点/莉莉丝、时区/城市
  库；P1 小限时度/其他日度法/中世纪、黄道释放其他同宫变体/其他变体、希腊十年扩展、
  其余古典参数（特殊度数、光线围攻已补）；行星时与升落领域已补齐，待接入盘面/LAP 与精化；
  P2 三限盘与页面（T I/T II 时间键、相位搜索与领域盘构建已有）、时空盘页面（戴维森领域 API
  已有）/马盘页面（领域 API 已有）/重置盘页面（领域 API 已有）/独立
  天象/主限、恒星环/页面、ACG 与 Java 盘面补齐。详见
  [docs/THIRD-PARTY-GAP.md](docs/THIRD-PARTY-GAP.md)。
- **七政当前年柱与农历月日（2026-12-26，已实现）**：
  Java `ChartData` 的 `show_now` 当前块含当前年柱、虚岁、农历月日与
  当前限；本应用已在左栏今日行与中心当前块显示当前虚岁/限（ADR-0151、
  ADR-0152），本轮补最后两项。领域新增 `lunar_month_day_text`：复用
  既有 `lunar_day`，返回
  `get_lunar_month().get_name() + get_name()`，不含“农历”与年，如
  “十一月十八”“十二月廿三”“闰二月初一”；支持 2..3000 年，非法日期
  或异常为空。`ChartViewModel` 按传给视图的 `now_local`（本机本地民用
  日期）调用 `four_pillars` 与农历月日，新增 `current_year_pillar` 与
  `current_lunar_month_day_text`；年柱以立春为界、沿用仓库四柱的北京
  时间节气口径，因此可能与农历年不同。2026-02-10 立春后年柱为“丙午”，
  农历仍是“乙巳年十二月廿三”，应用测试固定该边界。中心提示当前块
  改为“当前 丙午年 · 2 岁 · 农历十一月十八 · 童限 未 · 小限 未 ·
  月限 午 · 飞限 申”，年柱、虚岁、月日、当前四限按序拼接、缺项省略；
  仍只在未选流年或所选虚岁不等于当前虚岁时追加，所选虚岁等于当前虚岁
  时整块跳过（也不显示年柱/月日）。左栏今日行保持“今日 公历日期 ·
  农历日期 · 虚岁 N”，不加入年柱。LAP 新增
  `state.current_year_pillar`/`state.current_lunar_month_day`；应用测试
  核对字段、默认/流年 15 当前块与 2026-02-10 边界；`center_tip` 与
  `flow_now` LAP 核对动态年柱/月日与提交出生时刻后不变。只重拍中心
  提示与流年 5 岁童限提示两张截图，其余 16 张七政与西洋/比较盘截图
  不变；三套构建、CTest、29 条 LAP 与链接检查通过。不自动切换流年
  虚岁/now 环、不实现顶度/顶星；当前年柱与月日只在中心当前块中显示。
  来源：`include/qizheng/lunar.hpp`、`src/lunar.cpp`、
  `tests/four_pillars_test.cpp`、`app/src/view_model.*`、
  `app/src/wheel.cpp`、`app/src/main.cpp`、`app/tests/app_test.cpp`；
  决定见
  [ADR-0154](docs/adr/0154-qizheng-current-year-pillar-lunar-month-day.md)、
  `docs/APP.md`、`docs/LAP.md`、`docs/JAVA-RENDERING.md`、
  `docs/SIZHU.md` 与 `README.md`。
- **七政默认当前虚岁高亮（2026-12-26，已实现）**：
  Java `ChartData` 的 `show_now` 当前块显示当前虚岁的童限、小限、月限、
  飞限；当前虚岁已在左栏今日行与中心提示当前块中显示（ADR-0151、
  ADR-0152），但起岁环在未选流年时没有当前大限/年格高亮。新增
  `limit_highlight_age(view)`：已选流年时取 `flow_age`；未选时取
  `current_age`，且仅当它落在某个 `limit_ranges` 区间内；两者均无有效值
  时为空。`draw_limit_age_ring` 用该年龄绘制淡蓝大限宫段与淡粉年格，
  未选流年时按当前虚岁表现、当前虚岁越界时跳过，选流年时仍按所选
  虚岁；不写入 `flow_age`，不改变圆心摘要、流年神煞环、星格环、
  起岁标签、命中区域、LAP 状态或流年文本。左栏说明由三行改为四行，
  新增“大限环数字为虚岁起岁，细刻度为年格；高亮未选时取当前虚岁。”，
  “时间源、星历、身法见页脚。”独立成行。`qizheng.app` 核对无当前
  日期时为空、固定 2026-12-26 未选流年返回 2、流年 15 时返回 15、
  当前虚岁 0 时为空；LAP 状态不变。默认七政页可见当前虚岁 2 的命宫段
  淡蓝高亮与 [2,3) 年格淡粉高亮，流年 15 页面仍为相貌段 [15,25) 与
  [15,16) 年格。重拍全部 18 张含七政盘截图均有变化；西洋与比较盘
  截图不变；三套构建、CTest、29 条 LAP 与链接检查通过。来源：
  `app/src/wheel.cpp`、`app/src/wheel.hpp`、`app/src/page.cpp`、
  `app/tests/app_test.cpp`；决定见
  [ADR-0153](docs/adr/0153-qizheng-current-limit-highlight.md)、
  `docs/APP.md`、`docs/LAP.md`、`docs/JAVA-RENDERING.md` 与
  `README.md`。
- **七政当前虚岁与当前限（2026-12-26，已实现）**：
  Java `ChartData` 的 `show_now` 中心提示块含当前虚岁与当前年龄的童限、
  小限、月限、飞限，并使用当前年柱；本应用复用 ADR-0151 的 `now_local`
  与当前日期字段，新增 `ChartViewModel::current_age`（当前本地年份 −
  星盘 UT1 出生年份 + 1，仅 ≥1 有效）及
  `current_child_limit`/`current_small_limit`/`current_month_limit`/
  `current_fly_limit`。当前月限用本机当前农历月与出生农历月按既有月限
  公式计算，独立于已选流年；当前小限、童限、飞限复用既有
  `small_limit_palace`、`child_limit_text`、`fly_limit_text`。
  `current_date_line` 追加“虚岁 N”；七政中心提示在未选流年或所选虚岁
  不等于当前虚岁时，在末尾追加“当前 N 岁 · 童限… · 小限… · 月限… ·
  飞限…”，所选虚岁等于当前虚岁时不重复追加。LAP 新增
  `state.current_age`/`state.current_limits`；应用测试固定 2026-12-26
  核对当前虚岁 2、当前限“童限 未 · 小限 未 · 月限 午 · 飞限 申”及
  中心提示默认/流年 15/流年 5 的当前块、流年 2 不重复；真实
  `center_tip` 与 `flow_now` LAP 核对动态当前虚岁/当前限。当前年柱尚未
  接入；不自动选择流年虚岁、不自动高亮当前大限/小限，now 环仍未实现；
  提示仍为单行。重拍全部 18 张含七政盘截图，其中输入面板与选择器两张
  因浮层遮住当前行而与上轮相同；西洋与比较盘截图不变；
  三套构建、CTest、29 条 LAP 与链接检查通过。来源：
  `app/src/view_model.*`、`app/src/wheel.cpp`、`app/src/page.cpp`、
  `app/src/main.cpp`、`app/tests/app_test.cpp`；决定见
  [ADR-0152](docs/adr/0152-qizheng-current-age-limits.md)、
  `docs/APP.md`、`docs/LAP.md`、`docs/JAVA-RENDERING.md` 与
  `README.md`。
- **七政左栏当前日期行（2026-12-26，已实现）**：
  Java `ChartData` 在非取盘、非西洋模式下默认启用 `show_now`，资料栏与
  `center_tip` 输出当前年柱、农历月日与当前年龄的童限/小限/月限/飞限；
  本应用已有出生 UT1 日期/农历（ADR-0147）与当前虚岁月限
  （ADR-0148），但盘面没有当前日期。本轮新增
  `ChartViewModel::current_date_text`/`current_lunar_text`：
  `make_chart_view_model` 复用已有 `now_local` 参数，用
  `format_civil_date` 与 `lunar_day_text` 生成；`current_date_line`
  拼成“今日 2026-12-26 · 农历丙午年十一月十八”。`page.cpp` 在七政
  左栏命身块末行（`y=213`）以 10.6 号 dim 色常显该行；未传 `now_local`
  时为空。主程序原本已传 `current_local_civil()`；时间为本机本地日期，
  不是星盘 UT1 日期；仅在视图重建时刷新，不自动选择流年虚岁或显示当前
  年龄的限。LAP 新增 `state.current_date`/`state.current_lunar`；
  `qizheng.app` 核对未传当前日期时为空、固定 2026-12-26 的字段与行
  文本；真实 `flow_now` LAP 核对运行日期的公历/农历状态并确认提交后
  不变。重拍全部 18 张含七政盘截图，西洋与比较盘截图不变；三套构建、
  CTest、29 条 LAP 与链接检查通过。来源：
  `app/src/view_model.*`、`app/src/time_input.*`、`app/src/page.cpp`、
  `app/src/main.cpp`、`app/tests/app_test.cpp`；决定见
  [ADR-0151](docs/adr/0151-qizheng-current-date-line.md)、
  `docs/APP.md`、`docs/LAP.md`、`docs/JAVA-RENDERING.md` 与
  `README.md`。
- **西洋与比较盘中心摘要提示（2026-12-26，已实现）**：
  Java `ChartData` 的 `center_tip` 只用于七政；西洋盘此前中心区域没有
  点击提示。新增 `western_center_tip_at`/`western_comparison_center_tip_at`：
  单轮按中心 `(820,448)`、半径 `372` 的 `0.10R` 小圆命中，比较盘两列
  各按 `(420/1230,330)`、半径 `235` 的 `0.10R` 命中；文本为“中心 ·
  副标题 · 上升 · 中天”，福点可用时追加“· 福点 …”，比较盘带
  “第一盘 · / 第二盘 ·”前缀；副标题为空时不追加空段。外壳派发顺序为
  星曜圆点、圆点命中区域、星座带/宫位环、升/顶标记、中心摘要、相位线，
  因此中心小圆不再被经过圆心的相位线抢占，环层或圆点仍先命中。
  不改变盘面绘制、LAP 状态或既有截图；新增
  `qizheng-western-center-tip-2025.png` 与
  `qizheng-western-comparison-center-tip-2025.png`。应用测试核对中心/
  中心外命中、文本与外壳打开/清除；真实 LAP 核对单轮 (810,458.1) 与
  比较盘两列 (436.7,348.0)/(1192.7,348.0)；环层 LAP 中原先点击圆心
  断言为空的检查改为核对中心摘要，原先比较盘圆心预期相位文本的检查
  改为中心摘要。来源：`app/src/western_page.*`、
  `app/src/shell.cpp`、`app/tests/app_test.cpp`；决定见
  [ADR-0150](docs/adr/0150-western-center-tip.md)、`docs/APP.md`、
  `docs/LAP.md`、`docs/JAVA-RENDERING.md` 与 `README.md`。
- **七政二十八宿带内行度主（2026-12-26，已实现）**：
  Java `full_stellar_signs` 为“婁金”“胃土”等“宿名+度主”全名，
  `half_stellar_signs` 为单字宿名；此前调研确认默认 Java 七政盘不显示
  独立度主环或二十四山层（二十四山属 `compass_` 配置）。本轮不新增
  环带，在 `draw_mansion_band` 的宿带内行显示度主：先按现有两层半径
  放置宿名，若 28 个单字宿名全部落外行，则在内行
  `mansion_label_radii[1]` 用 8.8×scale 显示 `mansion_ruler` 对应的
  `chart_body_name`（角→木、胃→土等）；任一宿名落内行时跳过度主行，
  避免叠字。宿界、1°/5° 刻度、命中扇区、提示文本与星曜标签不变；
  不复制 Java GPL 资源，度主映射沿用仓库 `mansion_ruler`。现有
  `qizheng.chart` 已全量核对 28 宿度主映射；三套构建、CTest 与 29 条
  LAP 通过；重拍全部 18 张含七政盘截图（默认、流年、四柱、盘种菜单、
  输入面板/选择器、中心、童限、当前虚岁月限、流年神煞、大限起岁、
  大限年格、宿带、宫环、神煞环、星格、星名标签、星曜圆点），西洋与
  比较盘截图不变。来源：`app/src/wheel.cpp`、`app/src/wheel.hpp`、
  `tests/chart_test.cpp`；决定见
  [ADR-0149](docs/adr/0149-qizheng-mansion-ruler-row.md)、`docs/APP.md`、
  `docs/JAVA-RENDERING.md` 与 `README.md`。
- **七政当前虚岁月限（2026-12-26，已实现）**：
  Java `ChartData.getMonthLimit(cur_age)` 以当前农历月减出生农历月，负值
  加 12 并改用 `age-2` 位移，否则用 `age-1`，再按每宫 30° 从命宫取宫。
  领域新增 `lunar_month_number`（1..12，闰月按同月数字）与
  `month_limit_palace`；`make_chart_view_model` 增加可选
  `now_local`，应用主程序传 `current_local_civil()`，仅在
  `flow_age == now_local.year - birth_year + 1` 时用本机当前农历月与
  星盘 UT1 出生农历月求 `flow_month_limit`。不自动选择/切换流年虚岁；
  其他流年虚岁为空，年格提示不含月限；左栏与中心提示按“童限、小限、
  月限、飞限”显示。默认盘按固定本地日期 2026-12-26 核对：流年 2 岁
  “月限 午”、童限未、小限未、飞限申；流年 15 岁月限为空。真实
  `flow_now` LAP 用出生 2000-01-01 的当前虚岁核对
  `state.flow_month_limit` 以“月限 ”开头。新增
  `qizheng-current-age-month-limit-2026.png`，抓帧时本机日期
  2026-12-26、当前虚岁 2、当前农历十一月。时间口径：出生农历月取
  星盘 UT1 日期，当前农历月取本机本地日期，当前虚岁取当前本地年份减
  UT1 出生年份加 1，因此跨午夜/跨时区可能与 Java 本地月限不同；不显示
  当前农历日期、now 环或自动定位。来源：`include/qizheng/lunar.hpp`、
  `src/lunar.cpp`、`include/qizheng/limit.hpp`、`src/limit.cpp`、
  `app/src/view_model.*`、`app/src/page.cpp`、`app/src/wheel.cpp`、
  `app/src/main.cpp`、`app/src/time_input.*`、`tests/four_pillars_test.cpp`、
  `tests/limit_test.cpp`、`app/tests/app_test.cpp`；决定见
  [ADR-0148](docs/adr/0148-qizheng-month-limit.md)、`docs/LIMITS.md`、
  `docs/APP.md`、`docs/LAP.md`、`docs/JAVA-RENDERING.md`、
  `docs/SIZHU.md` 与 `README.md`。
- **七政中心提示 UT1 日期与农历日期（2026-12-26，已实现）**：
  领域新增 `qizheng::lunar_day_text(const CivilDateTime&)`
  （`include/qizheng/lunar.hpp`、`src/lunar.cpp`），只用年/月/日经
  tyme4cpp 的 `SolarTime` → `LunarDay` 返回“农历乙巳年十月初二”
  等文本；支持 2..3000 年，非法日期或异常返回空值。函数不做时区、
  夏令时、真太阳时或 UTC/UT1 换算。`ChartViewModel` 由
  `request.jd_ut1` 的 UT1 民用日期保存 `birth_civil_text` 与
  `birth_lunar_text`；点击七政中心的提示在原有内容末尾追加
  “UT1 日期时间 · 农历日期”，默认盘为
  “中心 · 命宫 申 · 身宫 卯 · 起限 15 岁 · UT1 2025-11-21 00:00:00 ·
  农历乙巳年十月初二”。不把 UT1 日期冒充地方时或四柱用时，因此跨午夜
  或跨时区时可能与 Java 的本地农历日期不同。`qizheng.four_pillars`
  核对 2025-11-21、2025-01-28/29、2024-02-10、2023-03-22（闰二月）
  与非法日期；`qizheng.app` 核对默认中心提示；真实 LAP 核对默认、
  流年 15 岁与流年 5 岁中心提示。只重拍中心提示与流年 5 岁童限提示
  两张截图。不显示当前农历日期，月限仍未实现。来源：
  `include/qizheng/lunar.hpp`、`src/lunar.cpp`、`app/src/view_model.*`、
  `app/src/wheel.cpp`、`tests/four_pillars_test.cpp`、
  `app/tests/app_test.cpp`；决定见
  [ADR-0147](docs/adr/0147-qizheng-center-lunar-date.md)、
  `docs/SIZHU.md`、`docs/APP.md`、`docs/LAP.md`、
  `docs/JAVA-RENDERING.md` 与 `README.md`。
- **七政童限（2026-12-26，已实现）**：
  公开《星学大成》童限歌（[维基文库全览](https://zh.wikisource.org/wiki/%E6%98%9F%E5%AD%B8%E5%A4%A7%E6%88%90_(%E5%9B%9B%E5%BA%AB%E5%85%A8%E6%9B%B8%E6%9C%AC)/%E5%85%A8%E8%A6%BD)）
  “一命二财三疾厄，四妻五福顺行流，六岁却从
  官禄起，看看移到命宫休”给出十五宫序列：命、财、疾厄、妻、福、官、
  迁、疾厄、妻、奴、男女、田宅、兄弟、财、命。Java
  `ChartData.getChildLimit(boolean)` 以 `9 + 命宫度/3` 四舍五入求止岁，
  `getChildLimit(cur_age, sep)` 用该序列取宫，`getLimitTip` 与中心提示
  显示；Java 的 `.prop` 表不复制。领域新增
  `child_limit_end_age(degree_in_palace)` 与
  `child_limit_palace(life_palace, age)`；命宫度取本仓库
  `LimitStart::degree_in_palace`（与既有大限起岁同源），不是 Java 的
  `life_sign_pos mod 30`；示例盘命宫度 12.2506° 得童限止岁 13，`age > 15`
  按 Java 继续取命宫。`ChartViewModel` 新增 `flow_child_limit`，左栏
  命身末行与点击中心提示按“童限、小限、飞限”顺序显示，年格提示在
  活动年柱后追加童限；示例 5 岁“童限 戌”、小限辰、飞限子，
  15 岁无童限。真实 LAP 新增 `state.flow_child_limit` 并核对 5 岁中心
  提示“中心 · 命宫 申 · 身宫 卯 · 起限 15 岁 · 童限 戌 · 小限 辰 ·
  飞限 子 · 大限 命宫 · 流年 戊辰 · 5 岁”；应用测试核对 1/5/15 岁与
  5.5 岁年格。新增 `qizheng-child-limit-tip-2025.png`，其余截图不变。
  来源：`include/qizheng/limit.hpp`、`src/limit.cpp`、
  `app/src/view_model.*`、`app/src/wheel.cpp`、`app/src/page.cpp`、
  `app/src/main.cpp`、`tests/limit_test.cpp`、`app/tests/app_test.cpp`；
  决定见 [ADR-0146](docs/adr/0146-qizheng-child-limit.md)、`docs/APP.md`、
  `docs/LIMITS.md`、`docs/LAP.md`、`docs/JAVA-RENDERING.md` 与
  `README.md`。
- **七政飞限与年格提示（2026-12-26，已实现）**：
  公开《洞微飞限歌》与午宫立命算例给出飞限规则：以当前大限宫为本宫，
  本、本、对、对、三合一、三合二各一年，六年循环，阳宫三合按宫支
  枚举序号 +4、+8，阴宫 +8、+4；改大限宫时重新起本宫。详见
  易德轩转载（<https://m.yi958.com/yixuebj/posts/60216>）与《星学大成》
  全览。Java `ChartData.getLimitTip` 的年格提示含年柱、小限、飞限等，
  但 `fly_seq_*` 是固定预计算表（GPL 资源），本项目不复制；改为
  `include/qizheng/limit.hpp` 的 `FlyLimit` 与 `fly_limit_palace`，
  按实际 `limit_ranges` 独立计算，跨半岁交宫时返回两个宫支。默认盘
  起限 15 岁核对 1 申、15 酉、25 戌、81 亥·辰各半年、95 戌·未各半年、
  100 卯；午宫起限 11 岁与公开算例 11、13、15、16、77、86、90 岁一致。
  `ChartViewModel` 新增 `rule_year_cycle` 与 `flow_fly_limit`，年格提示
  按活动年柱推进年柱并追加小限、飞限：
  “行限 · 相貌 · 15 岁 · 2039 年 · 戊寅 · 小限 午 · 飞限 酉 · 宿度”；
  左栏命身末行与点击中心提示追加飞限，圆心常显起限行仍只追加小限。
  应用测试核对 `flow_fly_limit` 与年格文本；真实 LAP 核对
  `state.flow_fly_limit`、年格全文本与中心提示；只重拍流年页、流年神煞
  环提示与大限年格提示三张截图。来源：`include/qizheng/limit.hpp`、
  `src/limit.cpp`、`app/src/view_model.*`、`app/src/wheel.cpp`、
  `app/src/page.cpp`、`app/src/main.cpp`、`tests/limit_test.cpp`、
  `app/tests/app_test.cpp`；决定见
  [ADR-0145](docs/adr/0145-qizheng-fly-limit.md)、`docs/APP.md`、
  `docs/LIMITS.md`、`docs/LAP.md`、`docs/JAVA-RENDERING.md` 与
  `README.md`。
- **七政大限提示公历年份（2026-12-26，已实现）**：
  `ChartViewModel` 增加 `std::optional<int> birth_year`，在
  `make_chart_view_model` 中以 `chart.request.jd_ut1` 经
  `qizheng::civil_from_ut1_jd` 取 UT1 民用年份；无法换算时为空。
  `wheel.cpp` 新增 `limit_year_for_age` 与 `limit_year_range_text`：
  整数虚岁年格 N 对应 `birth_year + N - 1`；起岁标签的公历范围取
  `floor(start_age)` 至 `ceil(end_age) - 1` 的整数年格并换算为
  “首–末 年”；年格行限在“N 岁”后插入“ · YYYY 年”。无
  `birth_year` 时保持旧文本，不显示月日、不依赖当前日期、不改变
  起岁环几何/年格刻度/高亮与命中优先级。测试基准 `jd_ut1=2461000.5`
  的民用年为 2025；`qizheng.app` 核对起岁标签年份范围、15.5/25.5 岁
  年格分别含 2039/2049 年；真实 LAP 默认盘起岁标签为
  “大限 · 相貌 · 15–25 岁 · 2039–2048 年”“大限 · 夫妻 · 66–77 岁 ·
  2090–2100 年”“大限 · 命宫 · 1–15 岁 · 2025–2038 年”，年格为
  “行限 · 相貌 · 15 岁 · 2039 年 · 毕月 6.78°–毕月 3.82°”。
  仅重拍大限起岁与大限年格两张提示截图，其余截图不变。来源：
  `app/src/view_model.*`、`app/src/wheel.cpp`、`app/tests/app_test.cpp`；
  决定见 [ADR-0144](docs/adr/0144-qizheng-limit-year-gregorian.md)、
  `docs/APP.md`、`docs/LIMITS.md`、`docs/LAP.md`、
  `docs/JAVA-RENDERING.md` 与 `README.md`。
- **比较盘盘内相位文本表（2026-12-26，已实现）**：
  ADR-0076 维持比较盘为两张独立本命盘的左右并排页，不改为 Java 的双盘
  跨盘相位布局；每列原只有十曜表与“盘内相位 N 条”摘要。本轮在每列
  右半栏（列内 `x=420`、宽 `350`）增加“盘内相位（N）”表，行文本直接
  取该盘 `WesternViewModel::aspects`；表头与十曜表同高（`y=604`），
  行区 `y=624..786`。条数 ≤12 用 2 列、13..32 用 3 列、≥33 用 4 列；
  行高 `min(18, 162/rows_per_column)`，字号 `min(10.4, 0.62×行高)`。
  原轮盘下方“盘内相位 N 条（盘内连线）”不再单独绘制，计数并入标题；
  本盘 TDB/UT1/TT 仍居中在 `y=796`。LAP 新增
  `state.comparison_aspects`，以“第一盘：… | 第二盘：…”列出两盘全部
  相位行；真实比较盘（第一盘 2025-08-01 04:00 UTC 北京、第二盘
  2010-05-15 08:30 UTC 上海）核对第一盘 22 条、第二盘 16 条，首尾
  行与 36 个“ · ”分隔；“qizheng.app”既有比较盘视图测试继续核对两盘
  aspects 数据。重拍比较盘基础截图与星曜圆点/宫位环/星名标签三张提示
  截图，其余截图不变。来源：`app/src/western_page.cpp`、
  `app/src/main.cpp`、`docs/WESTERN.md`；决定见
  [ADR-0143](docs/adr/0143-western-comparison-aspect-table.md)、
  `docs/APP.md`、`docs/LAP.md`、`docs/JAVA-RENDERING.md` 与 `README.md`。
- **西洋盘相位线点击提示（2026-12-26，已实现）**：
  `western_wheel_aspect_tip_at` 按与绘制相同的来源重建 `0.40R` 相位圆
  内的候选线段：单轮本命/返照/组合盘用 `chart.aspects` + `view.aspects`；
  流年用 `transit->aspects` + `transit_aspects`；推运用
  `chart.aspects` + `view.aspects` 与
  `progression_lines` + `progression_cross_aspects`；太阳弧用
  `solar_arc_lines` + `solar_arc_aspects`；关系盘用筛选后的
  `relationship_lines` + `relationship_aspects`。线段端点为两颗星曜黄经经
  `angle_from_lambda` 投影到 `0.40R` 圆上的点，退化线与绘制同样跳过。
  提示文本为“相位 · ”加右侧相位表原行；比较盘两列复用本盘相位线并
  各用自己的中心 `420/1230, 330`、半径 `235` 与“第一盘 · / 第二盘 ·”
  前缀。命中限定相位圆内，取最近线段，页面命中半径
  `max(6/scale, 0.015R)`；外壳在星曜圆点、标签、环层与升/中天标记之后
  检查，复用 `state.wheel_tip`/浮层/清除规则，不新增对象或状态。
  `qizheng.app` 核对单轮本命、流年跨盘、推运自身与跨盘、太阳弧、关系盘
  跨盘与比较盘两列的相位文本、相位圆外未命中与外壳写入/清空；真实 LAP
  西洋本命 (893.459,405.874)/(824.037,518.873) 得“相位 · 日月 刑相
  89.7°/0.3°”/“相位 · 水海 拱相 126.7°/6.7°”，比较盘第一/第二盘
  (512.856,344.981)/(1254.231,333.757) 得“第一盘 · 相位 · 土天 六合
  59.3°/0.7°”/“第二盘 · 相位 · 金木 刑相 87.8°/2.2°”，空白清空；
  既有七政、西洋与比较盘截图不变，新增西洋相位提示截图。来源：
  `app/src/western_page.*`、`app/src/shell.cpp`、
  `app/tests/app_test.cpp`；决定见
  [ADR-0142](docs/adr/0142-western-aspect-tip.md)、`docs/APP.md`、
  `docs/LAP.md`、`docs/JAVA-RENDERING.md` 与 `README.md`。
- **输入面板按当前日期填流年虚岁（2026-12-26，已实现）**：
  Java `ChartData.java` 以当前年份减出生年份加一得到 `current_age`，并
  用于年龄标签、当前大限/小限/月限等；本轮不把实时日期直接注入盘面。
  应用在输入面板“流年虚岁”右侧新增“当前”按钮（`input.flow_now`）：
  `fill_current_flow_age` 优先取“星盘时刻”草稿去空白文本，为空时回退到
  已提交 `ChartInputCurrent::civil_time_text`，用 `parse_civil_time` 取
  出生年份，以本机 `std::time`/`std::localtime` 的日历年计算
  `当前年份 - 出生年份 + 1`；只写 `input_edits[7]` 并聚焦，不置
  `input_apply_requested`，范围仍由“应用”校验。无民用日期、格式无效、
  当前年份早于出生年份分别写入 `state.input_error` 且不改草稿；
  `flow_age_field` 由 500 收窄为 390，右侧新增
  `flow_age_now_button`（`x+420`、宽 100）。外壳绘制、悬浮与按下；
  `main.cpp` 注册 `input.flow_now` 对象并把对象点击映射到按钮中心的
  按下处理，LAP 与真实点击共用。`qizheng.app` 核对草稿/已提交年份、
  动态本地年份、聚焦、错误与回退；真实 LAP 默认盘先核对无民用日期
  报错，再应用 `2000-01-01T12:00:00`，点击“当前”得当前本地年份 −
  2000 + 1，应用前 `state.flow_age` 仍为空，应用后与草稿一致且流年
  年柱/大限宫/小限宫非空。只重拍输入面板截图，其余七政、西洋与比较盘
  截图逐字节不变。来源：`app/src/shell.*`、`app/src/main.cpp`、
  `app/tests/app_test.cpp`；决定见
  [ADR-0141](docs/adr/0141-app-current-flow-age-button.md)、
  `docs/APP.md`、`docs/LAP.md`、`docs/JAVA-RENDERING.md` 与 `README.md`。
- **西洋盘上升/中天标记点击提示（2026-12-26，已实现）**：
  `western_wheel_angle_tip_at` 以 `angle_from_lambda(角度, 上升)` 定位
  上升/中天，检查标签半径 `0.36R` 与相位圆内缘圆点 `0.40R` 两处，取
  `max(8/scale, 0.02R)` 页面半径内最近者，返回“上升/中天 · 星座度数”
  （取视图 `ascendant`/`midheaven`）。`western_angle_tip_at` 经
  `fit_page_viewport` 换算窗口坐标；`western_comparison_angle_tip_at`
  对两列使用各自中心/半径与本命角度并加“第一盘 · / 第二盘 ·”前缀；
  外壳在圆点、标签、环提示之后检查角度标记，复用
  `state.wheel_tip`/浮层/清除规则。`qizheng.app` 核对本命上升/中天标签
  与上升内缘圆点文本、`0.20R` 与 (10,50) 未命中、外壳点击/清空以及
  比较盘两列前缀；真实 LAP 本命 (685.0,458.1)/(775.1,338.1)/
  (671.1,458.1) 得“上升 · 水瓶 22°17′”/“中天 · 射手 8°29′”/
  “上升 · 水瓶 22°17′”，比较盘 (357.7,348.0)/(1113.7,348.0) 得
  “第一盘 · 上升 · 天秤 29°00′”/“第二盘 · 上升 · 天秤 27°25′”，
  空白清空。既有七政、西洋与比较盘截图不变，新增西洋角度提示截图。
  来源：`app/src/western_page.*`、`app/src/shell.cpp`、
  `app/tests/app_test.cpp`；决定见
  [ADR-0140](docs/adr/0140-western-angle-tip.md)、`docs/APP.md`、
  `docs/LAP.md`、`docs/JAVA-RENDERING.md` 与 `README.md`。
- **七政大限年格行限提示（2026-12-26，已实现）**：
  `wheel_limit_year_tip_at` 只命中 `limit_ring_inner`–`limit_ring_outer`，
  用与 `limit_ring_age_angle` 相同的十二段宫界比例把环上角度反推为连续
  虚岁，取整数年格后以起止虚岁经 `limit_ring_age_angle` 换算黄经
  （`270 - theta`），再用 `mansion_start_longitudes_deg` 找宿并格式化为
  “行限 · 大限宫名 · N 岁 · 宿名度主 起°–宿名度主 止°”；起止按虚岁
  递增方向（黄经递减，与 Java 行限口径一致）。`qizheng_limit_year_tip_at`
  经 `fit_page_viewport` 换算窗口坐标；外壳在起岁标签 `qizheng_limit_tip_at`
  之后、宿带之前检查，起岁标签优先。`qizheng.app` 核对 15.5 岁（相貌）
  与 25.5 岁（福德）年格提示、圆心/空白未命中、外壳点击/清空；真实 LAP
  默认页点击 (727.0,770.2) 得“行限 · 相貌 · 15 岁 · 毕月 6.78°–毕月
  3.82°”，起岁标签 (661.46,735.02) 仍为“大限 · 相貌 · 15–25 岁”，
  空白清空。既有七政、西洋与比较盘截图不变，新增行限提示截图。
  来源：`app/src/wheel.*`、`app/src/page.*`、`app/src/shell.cpp`、
  `app/tests/app_test.cpp`；决定见
  [ADR-0139](docs/adr/0139-qizheng-limit-year-tip.md)、
  `docs/APP.md`、`docs/LIMITS.md`、`docs/LAP.md`、
  `docs/JAVA-RENDERING.md` 与 `README.md`。
- **西洋比较盘双列星名标签点击提示（2026-12-26，已实现）**：
  `draw_western_wheel_at` 增加 `label_prefix`；比较盘列绘制传
  “第一盘 · ”/“第二盘 · ”，`draw_western_page_at` 与双轮路径保持原有
  前缀。`draw_comparison_column`/`draw_western_comparison_page` 输出
  `WheelTipRegion` 列表，星曜与福点标签按各列实际落位与字体度量生成
  矩形；外壳比较盘分支先查圆点、再查 `western_body_regions`、最后查
  环提示，绘制前清空列表。真实 LAP 点击第一盘太阳标签 (412,210) 得
  “第一盘 · 太阳 · 狮子 9°10′ · 10宫 · 顺 0.96°/日”，与第一盘太阳
  圆点相同；第二盘月亮标签 (1295,251) 得“第二盘 · 月亮 · 双子 10°52′ ·
  8宫 · 顺 13.68°/日”；第一/第二盘福点标签 (427,488)/(1058,388) 得
  “第一盘 · 福 · 摩羯 25°03′”/“第二盘 · 福 · 天蝎 13°52′”；空白清空。
  既有七政、西洋与比较盘截图不变，新增比较盘星名标签提示截图。
  来源：`app/src/western_page.*`、`app/src/shell.cpp`；决定见
  [ADR-0138](docs/adr/0138-western-comparison-label-tip.md)、
  `docs/APP.md`、`docs/LAP.md`、`docs/JAVA-RENDERING.md` 与 `README.md`。
- **西洋盘星名标签点击提示（2026-12-26，已实现）**：
  `Marker`/`ExtraBodyMarker` 保存提示文本；星曜行复用
  `western_body_tip_text(row, prefix)`，福点标签为“prefix 福 · 文本”。
  `draw_body_markers` 增加可选 `regions`/`prefix`，绘制标签后按最终
  `label_radius`、实测宽度与 `text_metrics` 高度生成窗口坐标命中矩形
  （边距 `0.5 * scale`）；双轮内圈前缀“内圈”、外圈按盘种为
  “外圈 流年/推运/关系/太阳弧”，与圆点提示一致。`draw_western_wheel_at`
  与 `draw_western_page` 输出列表，`ShellState` 新增
  `western_body_regions` 并在每次绘制前清空；外壳顺序为星曜圆点 →
  星名标签矩形 → 星座带/宫位环。真实 LAP 单轮点击太阳标签
  (1027,507) 得“太阳 · 狮子 9°30′ · 6宫 · 顺 0.96°/日”、月亮标签
  (860,242) 得“月亮 · 天蝎 9°11′ · 8宫 · 顺 11.86°/日”；流年双轮
  内圈月亮标签 (854,269) 得“内圈 月亮 · …”，外圈太阳标签
  (1027,507) 得“外圈 流年 太阳 · …”，内/外圈福点标签
  (809,264)/(809,236) 分别为“内圈 福 · 天蝎 22°36′”与“外圈 流年
  福 · 天蝎 22°36′”；点击空白和标签/圆点间空白均为空。既有七政、西洋
  与比较盘截图不变，新增西洋星名标签提示截图。来源：
  `app/src/western_page.*`、`app/src/shell.*`、`app/src/shell.hpp`；
  决定见 [ADR-0137](docs/adr/0137-western-body-label-tip.md)、
  `docs/APP.md`、`docs/LAP.md`、`docs/JAVA-RENDERING.md` 与 `README.md`。
- **西洋比较盘双列环点击提示（2026-12-26，已实现）**：
  `western_comparison_ring_tip_at` 经 `fit_page_viewport` 换算窗口
  坐标后对两列分别调用 `western_wheel_ring_tip_at`，使用各自中心
  `420/1230, 330`、半径 `235` 与对应视图，命中文本加“第一盘 · ”或
  “第二盘 · ”前缀；比较盘内层绘制缩放 `0.632` 只影响字号/线宽，环带
  半径比例与单轮相同。外壳在 `WesternComparison` 先查双列星曜圆点，
  未命中再查本函数，复用 `state.wheel_tip`/浮层/清除规则。
  `qizheng.app` 核对左列第一宫 `0.77R` 宫位提示带“第一盘 · 宫位 ·
  命宫 · 宫头”、右列 `15°` 星座 `0.925R` 带“第二盘 · 星座 · 白羊”、
  (10,50) 未命中、外壳点击与清空；真实 LAP 点击左列 (639.55,348.0)
  得“第一盘 · 星座 · 白羊 · 宫支 戌 · 宫主 火 · 卦 乾”，点击右列
  (1361.53,348.0) 得“第二盘 · 宫位 · 奴仆 · 宫头 白羊 1°48′ ·
  宫支 戌 · 宫主 火 · 卦 乾”，两列中心与 (10,50) 为空（后续
  ADR-0142 将相位线纳入命中后，中心若落在相位线上会显示相位提示，
  不再保证为空）。既有七政、
  西洋与比较盘截图不变，新增比较盘环提示截图。来源：
  `app/src/western_page.*`、`app/src/shell.cpp`、`app/tests/app_test.cpp`；
  决定见 [ADR-0136](docs/adr/0136-western-comparison-ring-tip.md)、
  `docs/APP.md`、`docs/LAP.md`、`docs/JAVA-RENDERING.md` 与 `README.md`。
- **西洋盘星座带与宫位环点击提示（2026-12-26，已实现）**：
  `western_wheel_ring_tip_at` 只处理 `0.74R–1.0R`：以
  `lambda = normalize_degrees(270 + ascendant - theta)` 换算黄经；
  `0.83R–1.0R` 星座带按 `floor(lambda / 30)` 取星座，用既有
  `kSignBranches`、`branch_ruler`、`branch_trigram` 得宫支/宫主/卦，
  返回“星座 · 星座名 · 宫支 · 宫主 · 卦”；`0.74R–0.83R` 宫位环按
  `cusp_longitudes_deg` 的宫头区间取宫位，返回“宫位 · 宫名 · 宫头 ·
  宫支 · 宫主 · 卦”，宫头文本取 `view.houses[index].value`。公共
  `western_ring_tip_at` 经 `fit_page_viewport` 换算窗口坐标；外壳在
  西洋分支先查星曜圆点/福点，未命中再查环层提示，复用
  `state.wheel_tip`/浮层/清除规则。`qizheng.app` 核对第一宫 `0.77R`
  宫位提示、白羊 `0.925R` 星座提示、`0.50R` 与 (10,50) 未命中、外壳
  写入/清空；真实 LAP 以西洋本命盘 2025-08-01 12:00 UTC 北京点击
  (1077.3,458.1) 得“宫位 · 夫妻 · 宫头 狮子 22°17′ · 宫支 午 ·
  宫主 日 · 卦 离”，点击 (1131.2,458.1) 得“星座 · 狮子 · 宫支 午 ·
  宫主 日 · 卦 离”，圆心与 (10,50) 为空。既有七政、西洋与比较盘截图
  不变，新增西洋环提示截图。来源：`app/src/western_page.*`、
  `app/src/shell.cpp`、`app/tests/app_test.cpp`；决定见
  [ADR-0135](docs/adr/0135-western-ring-tip.md)、`docs/APP.md`、
  `docs/LAP.md`、`docs/JAVA-RENDERING.md` 与 `README.md`。
- **七政中心摘要点击提示（2026-12-26，已实现）**：
  `wheel_center_tip_at` 只命中中心小圆 `0.14R`（`distance <=
  center_disc_radius`），复用 `life_palace`、`self_palace`、`limit_age`
  返回“中心 · 命宫 · 身宫 · 起限”；选中流年时追加非空的小限、大限、
  流年与“N 岁”。`qizheng_center_tip_at` 经 `fit_page_viewport` 换算
  窗口坐标；外壳在七政页最后检查中心小圆，复用
  `state.wheel_tip`/浮层/清除规则。`qizheng.app` 核对中心文本、`0.20R`
  与 (10,50) 未命中、外壳点击/清空及流年 15 岁追加的小限/大限/流年/
  “15 岁”；真实 LAP 默认页点击中心 (810,458.1) 得“中心 · 命宫 申 ·
  身宫 卯 · 起限 15 岁”，流年 15 岁后得“中心 · 命宫 申 · 身宫 卯 ·
  起限 15 岁 · 小限 午 · 大限 相貌 · 流年 戊寅 · 15 岁”，两次点击
  (10,50) 清空。既有七政、西洋与比较盘截图不变，新增中心提示截图。
  来源：`app/src/wheel.*`、`app/src/page.*`、`app/src/shell.cpp`、
  `app/tests/app_test.cpp`；决定见
  [ADR-0134](docs/adr/0134-qizheng-center-tip.md)、
  `docs/APP.md`、`docs/LAP.md`、`docs/JAVA-RENDERING.md` 与 `README.md`。
- **七政星名标签点击提示（2026-12-26，已实现）**：
  抽出 `body_tip_text(BodyRow)`，星曜圆点与星名标签共用同一文本；
  `draw_body_markers` 接收可选 `std::vector<WheelTipRegion>*`，在绘制
  每个星名标签后按最终 `label_radius`、实测宽度与字号高度生成窗口坐标
  命中矩形（边距 `0.5 * scale`），写入与神煞环/流年神煞环相同的列表。
  页面绘制整批清空并存入 `ShellState::shensha_regions`；外壳先检查
  `0.62R` 圆点，再检查命中矩形列表，因此点击星名标签得到与圆点相同
  的提示，点击空白清除。真实 LAP 默认页点击日星名标签 (917,281) 得
  “日 · 奴仆·卯 · 氐土 13.25° · 黄经 238.92°”，点击月星名标签
  (892,268) 得“月 · 奴仆·卯 · 房日 4.74° · 黄经 246.70° · 庙旺 喜”，
  点击 (10,50) 清空；既有七政、西洋与比较盘截图不变，新增星名标签提示
  截图。来源：`app/src/wheel.cpp`、`app/src/shell.hpp`、
  `docs/APP.md`、`docs/LAP.md`、`docs/JAVA-RENDERING.md`；决定见
  [ADR-0133](docs/adr/0133-qizheng-body-label-tip.md)、
  `docs/APP.md`、`docs/LAP.md`、`docs/JAVA-RENDERING.md` 与 `README.md`。
- **七政十二宫环标签点击提示（2026-12-26，已实现）**：
  `wheel_house_ring_tip_at` 只命中宫环 `0.17R–0.34R`，按
  `palace_start_longitudes_deg` 的宫界扇区确定宫支，并以标签半径中点
  区分三排：宫支排返回“宫支 · 宫支 · 宫主 · 卦”，星座排返回“星座 ·
  星座名 · 宫支”，宫位排返回“宫位 · 宫名 · 宫支 · 宫主”；映射使用
  `branch_ruler`、`branch_trigram`、`zodiac_label_for_branch`、
  `house_of` 与 `house_name`。`qizheng_house_ring_tip_at` 经
  `fit_page_viewport` 换算窗口坐标；外壳在七政页面依次检查星曜圆点、
  星格外环、神煞命中矩形、起岁标签、宿带与宫环，复用
  `state.wheel_tip`/浮层/清除规则。`qizheng.app` 对十二宫支在
  `0.215R`、`0.260R`、`0.305R` 分别核对三排提示，圆心 `0.10R`、
  `0.40R` 与 (10,50) 未命中，外壳点击/清空通过；真实 LAP 点击宫支排
  子支 (746.80,418.42) 得“宫支 · 子 · 宫主 土 · 卦 坎”，星座排申支
  (810.84,548.40) 得“星座 · 双子 · 宫支 申”，宫位排命宫
  (810.98,564.02) 得“宫位 · 命宫 · 宫支 申 · 宫主 水”，圆心与
  (10,50) 均为空。既有七政、西洋与比较盘截图不变，新增宫环提示截图。
  来源：`app/src/wheel.*`、`app/src/page.*`、`app/src/shell.cpp`、
  `app/tests/app_test.cpp`；决定见
  [ADR-0132](docs/adr/0132-qizheng-house-ring-tip.md)、
  `docs/APP.md`、`docs/LAP.md`、`docs/JAVA-RENDERING.md` 与 `README.md`。
- **七政二十八宿带点击提示（2026-12-26，已实现）**：
  `wheel_mansion_tip_at` 只命中宿带 `0.36R–0.45R`，把指针屏幕角换算回
  黄经 `normalize_degrees(270 - theta)`，与
  `mansion_start_longitudes_deg` 的宿界区间比较后取宿；返回“二十八宿 ·
  宿名 · 度主 X · 宿界 起°–止°”，度主取 `mansion_ruler`，两端保留
  两位小数。`qizheng_mansion_tip_at` 经 `fit_page_viewport` 换算窗口
  坐标；外壳在七政页面依次检查星曜圆点、星格外环、神煞命中矩形、
  起岁标签与宿带，复用 `state.wheel_tip`/浮层/清除规则；命中不依赖
  字体度量或绘制时缓存。`qizheng.app` 对 28 个宿界逐个取 `0.40R`
  宿中点角核对宿名、“度主”与“宿界”，圆心、`0.20R` 与 (10,50) 未
  命中，外壳点击/清空通过；真实 LAP 点击角宿带 (930.15,388.48) 得
  “二十八宿 · 角 · 度主 木 · 宿界 203.76°–216.44°”，圆心与
  (10,50) 均为空。既有七政、西洋与比较盘截图不变，新增宿带提示截图。
  来源：`app/src/wheel.*`、`app/src/page.*`、`app/src/shell.cpp`、
  `app/tests/app_test.cpp`；决定见
  [ADR-0131](docs/adr/0131-qizheng-mansion-band-tip.md)、
  `docs/APP.md`、`docs/LAP.md`、`docs/JAVA-RENDERING.md` 与 `README.md`。
- **七政大限起岁环标签点击提示（2026-12-26，已实现）**：
  `wheel_limit_tip_at` 复用 `geometry_for` 与 `view.flow_age`：起岁标签
  中心取各宫支扇区中点（`palace_start_longitudes_deg` 起止宽度）与
  `limit_ring_label_radius`（未选流年 `0.905R`、选中流年 `0.915R`），
  命中半径为 `max(8 / scale, 0.02 * radius)` 页面单位，取最近标签；
  不经 `house_of` 与 `limit_ranges` 取宫名与起止虚岁，返回“大限 ·
  宫名 · 起岁–止岁 岁”。`qizheng_limit_tip_at` 经
  `fit_page_viewport` 换算窗口坐标；外壳在七政页面依次检查星曜圆点、
  星格外环、神煞命中矩形与起岁标签，复用 `state.wheel_tip`/浮层/清除
  规则。`qizheng.app` 核对子支起岁标签命中并含“大限”、宫名与
  `limit_start_ages`、空白未命中、外壳点击/清空及流年虚岁 15 的
  `0.915R` 命中；真实 LAP 点击相貌标签 (661.46,735.02) 得
  “大限 · 相貌 · 15–25 岁”，夫妻标签 (807.14,143.93) 得
  “大限 · 夫妻 · 66–77 岁”，命宫标签 (812.91,772.34) 得
  “大限 · 命宫 · 1–15 岁”，圆心与 (10,50) 均为空。既有七政、西洋与
  比较盘截图不变，新增大限环提示截图。来源：`app/src/wheel.*`、
  `app/src/page.*`、`app/src/shell.cpp`、`app/tests/app_test.cpp`；
  决定见
  [ADR-0130](docs/adr/0130-qizheng-limit-ring-tip.md)、
  `docs/APP.md`、`docs/LAP.md`、`docs/JAVA-RENDERING.md` 与 `README.md`。
- **七政流年神煞环标签点击提示（2026-12-26，已实现）**：
  `ChartViewModel` 新增 `flow_shensha_tips`，按宫支与
  `draw_flow_shensha_ring` 的实际绘制顺序（驾前十二、驾后七、补全年支
  十九、年干/甲子六项）排列并在组间按名称去重，文本为“流年神煞 ·
  宫支 · 名称 · 表类”，表类取各 `ShenshaTableEntry.index`。绘制时复用
  实测宽度/文本高度与最终落位生成 `WheelTipRegion`（边距 `0.25 * scale`，
  最少两个标签时弧向间距为 `0.5 * scale`，矩形不重叠），
  与出生神煞环共用 `shensha_regions` 输出参数和
  `ShellState::shensha_regions`；外壳按下继续保持“星曜圆点 → 星格外环
  → 命中矩形列表”的顺序，复用 `state.wheel_tip`/浮层/清除规则。
  `qizheng.app` 核对未选流年时提示全空、流年 15 岁子支 3 项与丑支 5 项
  的精确文本；真实 LAP 打开面板设流年 15 后，流年环 44 个命中矩形，
  点击“太岁”(843,154) 得“流年神煞 · 寅 · 太岁 · 年支表”，点击“太阳”
  (976,202) 得“流年神煞 · 卯 · 太阳 · 年支表”，点击“禄勋”(1111,403)
  得“流年神煞 · 巳 · 禄勋 · 年干表”，点击“吊客”(574,264) 得
  “流年神煞 · 子 · 吊客 · 年支表”，点击 (10,50) 清空。既有七政、西洋
  与比较盘截图不变，新增流年神煞环提示截图。来源：
  `app/src/view_model.*`、`app/src/wheel.cpp`、`app/src/shell.hpp`、
  `app/tests/app_test.cpp`；决定见
  [ADR-0129](docs/adr/0129-qizheng-flow-shensha-ring-tip.md)、
  `docs/APP.md`、`docs/LAP.md`、`docs/JAVA-RENDERING.md` 与 `README.md`。
- **七政神煞环标签点击提示（2026-12-26，已实现）**：
  `ChartViewModel` 新增与 `shensha_ring_labels` 对齐的
  `shensha_ring_tips`，十二长生为“十二长生 · 宫支 · 阶段”，99 表
  神煞为“神煞 · 宫支 · 名称 · 表类”（表类取 `ShenshaTableEntry.index`：
  年干/年支/月支/六十甲子/月支时支），空亡/孤虚为“空亡/孤虚 · 宫支”。
  新增 `WheelTipRegion`，由 `draw_shensha_ring` 按实际字体度量与最终
  落位生成窗口坐标命中矩形（边距 `0.75 * scale`，与无重叠排布间距
  约束一致）；`draw_chart_wheel_at`/`draw_qizheng_page` 增加可选
  `std::vector<WheelTipRegion>*` 输出参数，每帧整批刷新并存入
  `ShellState::shensha_regions`。外壳按下按“星曜圆点 → 星格外环 →
  神煞环矩形”顺序命中，复用 `state.wheel_tip`/浮层/清除规则。
  `qizheng.app` 核对提示向量与标签对齐、首项/第 2 项/末项文本以及
  `handle_shell_pointer` 注入矩形写入与清空；真实 LAP 默认页 119 个命中
  矩形互不重叠，点击“禄勋”(808,196) 得“神煞 · 寅 · 禄勋 · 年干表”，
  点击“岁驾”(597,305) 得“神煞 · 子 · 岁驾 · 年支表”，点击空亡
  (631,606) 得“空亡 · 戌”，点击孤虚 (1024,337) 得“孤虚 · 辰”，点击
  (10,50) 清空。既有七政、西洋与比较盘截图不变，新增神煞环提示截图。
  来源：`app/src/view_model.*`、`app/src/wheel_tip.hpp`、
  `app/src/wheel.*`、`app/src/page.*`、`app/src/shell.*`、
  `app/tests/app_test.cpp`；决定见
  [ADR-0128](docs/adr/0128-qizheng-shensha-ring-tip.md)、
  `docs/APP.md`、`docs/LAP.md`、`docs/JAVA-RENDERING.md` 与 `README.md`。
- **七政星格外环标签点击提示（2026-12-26，已实现）**：
  `ChartViewModel` 新增与 `star_pattern_names` 对齐的
  `star_pattern_rules`，直接取 `StarPatternMatch::rule`。
  `wheel_star_pattern_tip_at` 复用 `geometry_for`，只命中神煞环外缘至
  流年神煞环内缘之间的星格环带（未选流年 `0.775–0.875R`、选中流年
  `0.775–0.865R`），按指针角度取等间距最近标签，文本为
  “星格 · 吉/忌/未分 · 名称 · 规则摘要”。`qizheng_star_pattern_tip_at`
  经 `fit_page_viewport` 换算窗口坐标；外壳在七政页先查星曜圆点、
  未命中再查星格环带，复用 `state.wheel_tip`/浮层/清除规则。`qizheng.app`
  核对规则向量与名称等长、默认标签命中与圆心未命中、外壳点击/清空，
  以及流年虚岁 15 的 `0.820R` 命中；真实 LAP 默认七政页 34 个命中，
  点击“日月并明”得“星格 · 吉 · 日月并明 · 日、月同宫，昼生”，点击
  (10,50) 清空。既有七政、西洋与比较盘截图不变，新增星格提示截图。来源：
  `app/src/view_model.*`、`app/src/wheel.*`、`app/src/page.*`、
  `app/src/shell.cpp`、`app/tests/app_test.cpp`；决定见
  [ADR-0127](docs/adr/0127-qizheng-star-pattern-ring-tip.md)、
  `docs/APP.md`、`docs/LAP.md`、`docs/JAVA-RENDERING.md` 与 `README.md`。
- **西洋比较盘星曜点选提示（2026-12-26，已实现）**：
  `western_comparison_body_tip_at` 按比较盘左右两列的单轮几何
  （中心 `420/1230,330`、半径 235、星曜标记 `0.71R`）经
  `fit_page_viewport` 换算窗口坐标命中，两列各用自己的上升点与本盘
  星曜行；命中文本加“第一盘 · ”或“第二盘 · ”前缀，福点同样以“福”
  参与；外壳在 `WesternComparison` 且无菜单/面板时写入同一
  `state.wheel_tip`。`qizheng.app` 覆盖两列太阳命中、前缀、空白未命中、
  外壳点击/清空；真实 LAP 以比较盘、2025-08-01 04:00 UTC 北京第一盘、
  2010-05-15 08:30 UTC 上海第二盘启动，`state.wheel_tip` 为
  “第一盘 · 太阳 · 狮子 9°10′ · 10宫 · 顺 0.96°/日”与
  “第二盘 · 太阳 · 金牛 24°25′ · 7宫 · 顺 0.96°/日”。既有七政、西洋与
  比较盘截图不变，新增比较盘星曜点选提示截图。来源：
  `app/src/western_page.*`、`app/src/shell.*`、`app/tests/app_test.cpp`；
  决定见
  [ADR-0126](docs/adr/0126-western-comparison-body-tip.md)、
  `docs/APP.md`、`docs/LAP.md`、`docs/JAVA-RENDERING.md` 与 `README.md`。
- **西洋盘星曜点选提示（2026-12-26，已实现）**：`western_body_tip_at`
  按整页缩放与当前西洋轮盘中心/半径命中星曜圆点：单轮 `0.71R`，双轮
  内圈 `0.60R`、外圈 `0.74R`；命中半径约窗口 8 像素，取最近者。
  文本取 `WesternBodyRow` 的星曜名、星座度数、宫位与速度，双轮加
  “内圈”或“外圈 流年/推运/关系/太阳弧”前缀；福点以“福”参与命中。
  外壳按 `ChartKind` 把提示分派给七政或西洋视图，复用 ADR-0124 的
  `state.wheel_tip`/浮层/清除规则；比较盘双列不在本 ADR 范围（后由
  ADR-0126 补齐）。`qizheng.app`
  覆盖单轮太阳命中、空白未命中、外壳点击/清空、流年双轮内外圈文本；
  真实 LAP 以 `--chart-kind western`、2025-08-01 12:00 UTC、北京地点
  点击太阳得到“太阳 · 狮子 9°30′ · 6宫 · 顺 0.96°/日”，点击空白后
  清空。既有七政与西洋截图不变，新增西洋点选提示截图。来源：
  `app/src/western_page.*`、`app/src/shell.*`、`app/tests/app_test.cpp`；
  决定见
  [ADR-0125](docs/adr/0125-western-wheel-body-tip.md)、
  `docs/APP.md`、`docs/LAP.md`、`docs/JAVA-RENDERING.md` 与 `README.md`。
- **七政圆盘星曜点选提示（2026-12-26，已实现）**：七政四余页的星曜
  圆点支持点击提示。`wheel_body_tip_at` 按实际黄经与 `0.62R` 圆点半径
  命中，窗口命中半径约 8 像素，取最近星曜；`qizheng_body_tip_at` 经
  `fit_page_viewport` 把窗口坐标换算为页面坐标。提示文本取
  `ChartViewModel::rows`：星曜名、人事宫·宫支、宿名与古度、黄经，
  有庙旺时追加“庙旺”。`ShellState` 保存 `page_area` 与
  `wheel_tip/x/y`；无菜单或面板时点击圆点写入提示，任意下次按下先清除，
  浮层画在页面上方并在菜单/面板下方。真实 LAP 在默认窗口点击太阳圆点
  得到“日 · 奴仆·卯 · 氐土 13.25° · 黄经 238.92°”，点击其他位置清空；
  `qizheng.app` 覆盖圆点命中/未命中、外壳点选与清空；默认盘等 5 张既有
  截图不重拍，新增星曜点选提示截图。来源：
  `app/src/page.*`、`app/src/wheel.*`、`app/src/shell.*`、
  `app/src/main.cpp`、`app/tests/app_test.cpp`；决定见
  [ADR-0124](docs/adr/0124-qizheng-wheel-body-tip.md)、
  `docs/APP.md`、`docs/LAP.md`、`docs/JAVA-RENDERING.md` 与 `README.md`。
- **应用输入面板干支下拉选择器（2026-12-26，已实现）**：在
  540×672 时间/地点面板中，把显式年柱/月支/时支字段由 122 缩为 104，
  各在步进按钮右侧增加 17 宽的“▾”选择按钮。年柱菜单第一步列十天干，
  选定后第二步只列阴阳相配的六个完整干支（如“甲子”至“甲戌”）；月支、
  时支直接列十二支。选择只改草稿并聚焦字段，仍需应用提交；当前草稿可
  解析时给对应项 checked 标志；四柱用时非空时三个选择按钮与步进按钮
  同样禁用。菜单是临时浮层：选择、外部点击或 Esc 关闭，关闭菜单不关闭
  输入面板；打开时接管指针与键盘；不新增常驻面板、领域数据或盘种。
  `qizheng.app` 覆盖十天干/相配六支标签、年支“甲子”、月支“寅”、时支
  “戌”、禁用、Esc 与外部点击；真实 LAP 选择“乙丑/卯/亥”并应用得到
  “显式 乙丑年 · 卯月 · 亥时”。五张七政截图中仅输入面板更新，另新增
  年柱天干菜单截图。来源：`app/src/shell.*`、`app/src/main.cpp`、
  `app/tests/app_test.cpp`；决定见
  [ADR-0123](docs/adr/0123-app-input-pillar-branch-picker.md)、
  `docs/APP.md`、`docs/LAP.md`、`docs/JAVA-RENDERING.md` 与 `README.md`。
- **应用输入面板时刻滚轮日/时步进（2026-12-26，已实现）**：
  时间/地点面板的“星盘时刻”和“四柱用时”字段现支持鼠标滚轮只改草稿：
  滚轮前后 ±1 小时，Shift+滚轮前后 ±1 日；字段非空用字段文本，空字段
  且有已提交值时用当前文本，步进前后分别按 UTC/UT1 解析和四柱校验，
  成功后焦点落在字段并清除错误，仍需应用提交。标签增加“滚轮：时，
  Shift：日”提示，不新增按钮、浮层、状态字段或面板尺寸。新增
  `shift_civil_time` 做民用日历字面量加减，保留秒和小数、闰日与
  1582-10-04/15 历法切换，年份限定 1..3000。`qizheng.app` 覆盖闰日、
  历法切换、越界、小数秒、两字段滚轮与空字段回退；真实 LAP 以
  pointer/scroll 注入验证草稿与提交（星盘 12:00 不变、四柱 13:00）。
  仅输入面板截图更新，其余 4 张七政截图逐字节不变。来源：
  `app/src/time_input.*`、`app/src/shell.cpp`、`app/tests/app_test.cpp`；
  决定见
  [ADR-0122](docs/adr/0122-app-input-time-wheel-step.md)、
  `docs/APP.md`、`docs/LAP.md`、`docs/JAVA-RENDERING.md` 与 `README.md`。
- **七政星格参数化日月拱夹星主（2026-12-26，已实现）**：
  新增 24 个实例：12 个目标 × 拱/夹，吉 14、忌 10。正例七宫用原典名
  “命主、财星、田主、官星、福星、妻主、嗣星”，忌例五宫沿用 Java 短名
  “奴星、疾星、迁星、兄星、相星”（原典作“奴星、疾主、迁移主、兄弟主、
  相貌主”）。目标取该宫宫主星当前所在宫，即
  `branch_ruler(branch_of_house(house, chart.life.palace))` 所在宫；
  拱/夹仍为日月分居目标宫两侧四位/一位，顺序不限。宫主星为日或月时，
  目标就是日/月自身所在宫，日月不可能拱夹自身所在宫，因此不命中；
  该边界由专项反例覆盖。名称表 144、基础 114、上下文 30 不变；新增
  12 目标 × 12 命宫 × 2 方向 × 拱/夹循环，24 个名称全部覆盖。
  `star_patterns` 当前返回 144 条命名与 244 个参数化展开，共 388 个
  可命中项（参数化吉 124、忌 120）。默认显式示例盘与四柱用时图均不
  命中新增展开，34 条/23 条名单与吉忌序列不变，5 张七政截图保持上一轮
  字节；7 组参数化条目与第一组星/主变体至此全部实现。来源：
  `src/star_pattern.cpp`、`include/qizheng/star_pattern.hpp`、
  `tests/chart_test.cpp`；决定见
  [ADR-0121](docs/adr/0121-qizheng-star-patterns-sun-moon-stars.md)、
  `docs/STAR_PATTERNS.md`、`docs/APP.md`、`docs/LAP.md`、
  `docs/GOODSTAR-DATA.md` 与 `docs/JAVA-RENDERING.md`。公开核对：
  [维基文库·古今图书集成艺术典第571卷](https://zh.wikisource.org/wiki/%E6%AC%BD%E5%AE%9A%E5%8F%A4%E4%BB%8A%E5%9C%96%E6%9B%B8%E9%9B%86%E6%88%90/%E5%8D%9A%E7%89%A9%E5%BD%99%E7%B7%A8/%E8%97%9D%E8%A1%93%E5%85%B8/%E7%AC%AC571%E5%8D%B7)。
- **七政星格参数化六宫宫主殿垣（2026-12-26，已实现）**：
  新增 24 个实例：财、田、官、福、妻、嗣六宫宫主星各升殿、居垣、失躔、
  失垣，吉 12、忌 12。宫主星取
  `branch_ruler(branch_of_house(lord_house, chart.life.palace))`；
  升殿比较星所在宿度主与自身，居垣比较所在宫宫主与自身；失躔、失垣
  比较宿度主/宫宫主是否为克星。五曜按五行相克取克星；日、月沿用既有
  “日月失垣/日月失殿”口径互换光体，日失于月位/月宿、月失于日位/日宿。
  名称取 Java 逐项名（`财星升殿`、`财星居垣`、`财星失躔`、`财星失垣`
  等）；GoodStar 原文的“财星入垣/财星失次/财主失垣”分别对应
  “财星居垣/财星失躔/财星失垣”。名称表 144、基础 114、上下文 30 不变；
  新增 6 宫 × 12 命宫 × 4 种关系专项循环，24 个名称全部覆盖并核对
  升殿与失躔、居垣与失垣互不误触发。`star_patterns` 当前返回 144 条
  命名与 220 个参数化展开，共 364 个可命中项（参数化吉 110、忌 110）。
  默认显式示例盘新增“官星升殿”“福星居垣”“妻星升殿”（吉）与
  “财星失躔”“田星失躔”“嗣星失垣”（忌），28→34 条；四柱用时图新增
  “财星升殿”“妻星升殿”（吉）与“财星失垣”“田星失垣”“福星失垣”
  “妻星失垣”“嗣星失垣”（忌），16→23 条；应用默认名单/吉忌序列/
  七行摘要、流年 LAP 与 5 张七政截图同步更新。7 组参数化条目已全部
  实现，剩余第一组星/主变体。来源：`src/star_pattern.cpp`、
  `include/qizheng/star_pattern.hpp`、`tests/chart_test.cpp`、
  `app/tests/app_test.cpp`；决定见
  [ADR-0120](docs/adr/0120-qizheng-star-patterns-house-lords-dignity.md)、
  `docs/STAR_PATTERNS.md`、`docs/APP.md`、`docs/LAP.md`、
  `docs/GOODSTAR-DATA.md` 与 `docs/JAVA-RENDERING.md`。公开核对：
  [维基文库·古今图书集成艺术典第571卷](https://zh.wikisource.org/wiki/%E6%AC%BD%E5%AE%9A%E5%8F%A4%E4%BB%8A%E5%9C%96%E6%9B%B8%E9%9B%86%E6%88%90/%E5%8D%9A%E7%89%A9%E5%BD%99%E7%B7%A8/%E8%97%9D%E8%A1%93%E5%85%B8/%E7%AC%AC571%E5%8D%B7)、
  [张果星宗·财星合格与财星忌格](https://zh.wikisource.org/wiki/%E6%AC%BD%E5%AE%9A%E5%8F%A4%E4%BB%8A%E5%9C%96%E6%9B%B8%E9%9B%86%E6%88%90/%E5%8D%9A%E7%89%A9%E5%BD%99%E7%B7%A8/%E8%97%9D%E8%A1%93%E5%85%B8/%E7%AC%AC571%E5%8D%B7)。
- **七政星格参数化日月拱夹神煞（2026-12-26，已实现）**：
  新增 48 个实例：24 个神煞目标 × 拱（±4）/夹（±1），吉 18、忌 30。
  正例目标为紫微、禄勋、驿马、岁驾、岁殿、斗杓、唐符、国印、贵人；
  忌例为刃、天雄、的杀、劫杀、飞廉、剑锋、大耗、天耗、地耗、死符、
  病符、孤辰、寡宿、三刑、六害。目标落宫取 GoodStar `shensha.json`；
  紫微按 Java 的“天厄=暴败,紫微,龙德”取 `tiane`，贵人的天贵/玉贵
  对应 `tianyi`/`yutang`（十干落宫与 Java 天干表逐项一致），刃取
  `yangren`，名称沿用 Java 的“日月拱刃/日月夹刃”。读取 Java 实际展开
  确认完整目标表与名称，未复制其代码或资源；Java 规则引擎编译与观测程序
  只放在 /tmp。神煞表需年干和年支，天耗、地耗另需月支，斗杓另需月支和
  时支，贵人需昼夜；缺上下文不命中。名称表 144、基础 114、上下文 30
  不变；新增 24 目标 × 2 顺序 × 拱/夹专项用例与缺昼夜、缺月支、缺时支、
  缺年柱反例。`star_patterns` 当前返回 144 条命名与 196 个参数化展开，
  共 340 个可命中项（参数化吉 98、忌 98）。默认显式示例盘与四柱用时图
  均不命中新增展开，28 条/16 条名单与吉忌序列不变，5 张七政截图保持
  上一轮字节。剩余 GoodStar 参数化 1 组（失躔垣/星殿垣）与第一组
  星/主变体。来源：`src/star_pattern.cpp`、`include/qizheng/star_pattern.hpp`、
  `tests/chart_test.cpp`；决定见
  [ADR-0119](docs/adr/0119-qizheng-star-patterns-sun-moon-shensha.md)、
  `docs/STAR_PATTERNS.md`、`docs/APP.md`、`docs/LAP.md`、
  `docs/GOODSTAR-DATA.md` 与 `docs/JAVA-RENDERING.md`。公开核对：
  [维基文库·古今图书集成艺术典第571卷](https://zh.wikisource.org/wiki/%E6%AC%BD%E5%AE%9A%E5%8F%A4%E4%BB%8A%E5%9C%96%E6%9B%B8%E9%9B%86%E6%88%90/%E5%8D%9A%E7%89%A9%E5%BD%99%E7%B7%A8/%E8%97%9D%E8%A1%93%E5%85%B8/%E7%AC%AC571%E5%8D%B7)、
  [张果星宗·日月合格与日月忌格](https://hhl.cnkgraph.com/Book/%e5%ad%90%e9%83%a8/%e9%a1%9e%e6%9b%b8%e9%a1%9e/%e6%ac%bd%e5%ae%9a%e5%8f%a4%e4%bb%8a%e5%9c%96%e6%9b%b8%e9%9b%86%e6%88%90.%e5%8d%9a%e7%89%a9%e5%bd%99%e7%b7%a8.%e8%97%9d%e8%a1%93%e5%85%b8/14367/KR7a0017_571)。
- **七政星格参数化命临身临神煞（2026-12-26，已实现）**：
  新增 35 个实例：命宫 7 吉 + 11 忌、身宫 6 吉 + 11 忌（吉 13、忌 22）。
  卦气取 `guaqi().lu_palace`，长生/帝旺取 `shensha().long_life`，其余按
  `shensha.json` 表落宫（`luxun`、`yima`、`doushao`、`suijia`、`guoyin`、
  `yangren`、`tianxiong`、`feilian`、`jianfeng`、`dahao`、`tianhao`、
  `dihao`、`sifu`、`bingfu`、`desha`、`jiesha`）；源文合称崇勋=禄勋、
  马地=驿马、刃=阳刃、雄=天雄、劫=劫杀、的=的杀、锋=剑锋、廉=飞廉，
  “命坐刃权”按 Java 的“命坐刃乡”（阳刃）处理，不另立天权。神煞表/长生
  类需年干和年支，天耗地耗另需月支，斗杓另需月支和时支，卦气需年干与
  昼夜；缺上下文不命中。名称表 144、基础 114、上下文 30 不变；新增
  35 个逐神煞用例与缺上下文反例。`star_patterns` 当前返回 144 条命名与
  148 个参数化展开，共 292 个可命中项（参数化吉 80、忌 68）。默认显式
  示例盘新增“命临飞廉”“命坐天雄”“身坐刃乡”（均忌），25→28 条；
  四柱用时图新增“命临病符”“命坐刃乡”“身临病符”“身坐刃乡”（均忌），
  12→16 条；应用默认名单/吉忌序列/七行摘要、流年 LAP 与 5 张七政截图
  同步更新。剩余 GoodStar 参数化 2 组（日月拱某神煞、失躔垣/星殿垣）与
  第一组星/主变体。来源：`src/star_pattern.cpp`、
  `include/qizheng/star_pattern.hpp`、`tests/chart_test.cpp`、
  `app/tests/app_test.cpp`；决定见
  [ADR-0118](docs/adr/0118-qizheng-star-patterns-life-self-shensha.md)、
  `docs/STAR_PATTERNS.md`、`docs/APP.md`、`docs/LAP.md`、
  `docs/GOODSTAR-DATA.md` 与 `docs/JAVA-RENDERING.md`。公开核对：
  [维基文库·古今图书集成艺术典第571卷](https://zh.wikisource.org/wiki/%E6%AC%BD%E5%AE%9A%E5%8F%A4%E4%BB%8A%E5%9C%96%E6%9B%B8%E9%9B%86%E6%88%90/%E5%8D%9A%E7%89%A9%E5%BD%99%E7%B7%A8/%E8%97%9D%E8%A1%93%E5%85%B8/%E7%AC%AC571%E5%8D%B7)、
  [星学大成·命安马地最超群](https://tianjihq.com/zh-TW/learn/books/xingxue-dacheng/630)。
- **七政星格参数化财田官福妻嗣宫主守入宫（2026-12-26，已实现）**：
  新增 67 个实例：财、田、官、福、妻、嗣六宫宫主星入宫，正格 41（吉）、
  忌格 26（忌）。宫主星取
  `branch_ruler(branch_of_house(lord_house, chart.life.palace))`；
  名称按 Java 公开别名与《十二宫定格》，如“官星守命”“禄居福位”
  “财居官禄”“子居福地”，忌格如“禄陷奴宫”“妻居貌位”“子居闲极”等；
  只展开宫主星入宫，不含升殿、入垣、乘旺、秉令、失次、失垣、落九宫等
  条件。名称表 144、基础 114、上下文 30 不变；新增 67 个逐宫用例并核对
  每个名称与分类唯一命中。`star_patterns` 当前返回 144 条命名与 113 个
  参数化展开，共 257 个可命中项（参数化吉 67、忌 46）。默认显式示例盘
  新增“禄守财宫”“妻守财宫”（吉）与“田入奴宫”“福陷奴宫”“子入奴宫”
  （忌），20→25 条；四柱用时图新增“官星守命”“福入禄宫”（吉）与
  “财居相貌”“田入奴宫”“妻居貌位”“子入奴宫”（忌），6→12 条；
  应用默认名单/吉忌序列/六行摘要、流年 LAP 与 5 张七政截图同步更新。
  剩余 GoodStar 参数化 3 组（日月拱某神煞、失躔垣/星殿垣、命临/身临
  某神煞）与第一组星/主变体。来源：`src/star_pattern.cpp`、
  `include/qizheng/star_pattern.hpp`、`tests/chart_test.cpp`、
  `app/tests/app_test.cpp`；决定见
  [ADR-0117](docs/adr/0117-qizheng-star-patterns-house-lords.md)、
  `docs/STAR_PATTERNS.md`、`docs/APP.md`、`docs/LAP.md`、
  `docs/GOODSTAR-DATA.md` 与 `docs/JAVA-RENDERING.md`。公开核对：
  [维基文库·古今图书集成艺术典第571卷](https://zh.wikisource.org/wiki/%E6%AC%BD%E5%AE%9A%E5%8F%A4%E4%BB%8A%E5%9C%96%E6%9B%B8%E9%9B%86%E6%88%90/%E5%8D%9A%E7%89%A9%E5%BD%99%E7%B7%A8/%E8%97%9D%E8%A1%93%E5%85%B8/%E7%AC%AC571%E5%8D%B7)、
  [古今图书集成·艺术典（十二宫定格）](https://www.shidianguji.com/zh/book/GJTS17/chapter/1lpw60dx7ueiy)。
- **七政星格参数化命主星与身主星入宫（2026-12-26，已实现）**：
  新增 22 个实例：命入某宫 11 个、身居某宫 11 个（吉 12、忌 10）。命主星取
  `branch_ruler(chart.life.palace)`，身主星取 `branch_ruler(chart.self.palace)`，
  不取命度主/身度主；目标宫支经 `branch_of_house(house, chart.life.palace)`
  取得。目标为财帛、田宅、官禄、福德、夫妻、男女六吉宫与奴仆、疾厄、
  迁移、兄弟、相貌五忌宫；身主入兄弟宫采用 GoodStar 忌格名“身居兄弟”，
  避免与命名条目 #126“身居闲极”（身宫在兄弟宫，吉）重名。只展开宫主星
  入宫，不判断得经、居垣、乘旺、受克、得令、互容等其余条件。名称表 144、
  基础用例 114、上下文用例 30 不变；基准盘断言改为不命中任何命名星格，
  参数化名称与 144 条命名顺序分开；新增命主/身主各 11 宫专项循环与
  两主星均不移动的反例。`star_patterns` 当前返回 144 条命名与 46 个参数化
  展开，共 190 个可命中项；无命中文本改为“星格：无命中（144 条命名规则与
  参数化展开）”。默认显式示例盘新增“命居奴仆”“身入奴宫”（18→20 条），
  流年 LAP/应用测试名单与摘要同步；四柱用时图（时支午）新增“命居迁移”
  “身居迁移”（4→6 条）；5 张七政截图全部重拍并更新。剩余 GoodStar
  参数化 4 组（日月拱某神煞、财田官福妻嗣守/入某宫、失躔垣/星殿垣、
  命临/身临某神煞）与第一组星/主变体。来源：`src/star_pattern.cpp`、
  `include/qizheng/star_pattern.hpp`、`tests/chart_test.cpp`、
  `app/tests/app_test.cpp`、`app/src/view_model.cpp`、`app/src/wheel.cpp`；
  决定见
  [ADR-0116](docs/adr/0116-qizheng-star-patterns-ruler-houses.md)、
  `docs/STAR_PATTERNS.md`、`docs/APP.md`、`docs/LAP.md`、
  `docs/GOODSTAR-DATA.md` 与 `docs/JAVA-RENDERING.md`。公开核对：
  [维基文库·古今图书集成艺术典第571卷](https://zh.wikisource.org/wiki/%E6%AC%BD%E5%AE%9A%E5%8F%A4%E4%BB%8A%E5%9C%96%E6%9B%B8%E9%9B%86%E6%88%90/%E5%8D%9A%E7%89%A9%E5%BD%99%E7%B7%A8/%E8%97%9D%E8%A1%93%E5%85%B8/%E7%AC%AC571%E5%8D%B7)、
  [古今图书集成·艺术典（命主合格、命主忌格、身星合格、身星忌格）](https://www.shidianguji.com/mid-page/7597555536830627886)。
- **七政星格参数化第一组（日月拱夹十二人事宫）（2026-12-26，已实现）**：
  新增 24 个实例：命、财、田、官、福、妻、嗣各拱/夹（吉 14），奴仆、
  疾厄、迁移、兄弟、相貌各拱/夹（忌 10）。目标宫支经
  `branch_of_house` 取得；拱要求日、月分居目标宫两侧各四位（±4），
  夹要求位于两侧各一位（±1），顺序不限；只展开宫位，星/主变体与
  日月拱夹神煞未计。名称表 144、基础用例 114、上下文用例 30 不变；
  新增十二宫专项循环（12 宫 × 拱/夹 × 2 顺序 = 48 布局）与不相夹拱
  反例；`star_patterns` 返回 168 个可命中项。无命中文本改为
  “星格：无命中（144 条命名规则与日月拱夹展开）”。默认显式示例盘与
  四柱用时图均不命中新增展开，5 张七政截图重拍后逐字节相同。
  来源：`src/star_pattern.cpp`、`include/qizheng/star_pattern.hpp`、
  `tests/chart_test.cpp`、`app/src/view_model.cpp`、`app/src/wheel.cpp`；
  决定见
  [ADR-0115](docs/adr/0115-qizheng-star-patterns-sun-moon-houses.md)、
  `docs/STAR_PATTERNS.md`、`docs/APP.md`、`docs/LAP.md`、
  `docs/GOODSTAR-DATA.md` 与 `docs/JAVA-RENDERING.md`。公开核对：
  [维基文库·古今图书集成艺术典第571卷](https://zh.wikisource.org/wiki/%E6%AC%BD%E5%AE%9A%E5%8F%A4%E4%BB%8A%E5%9C%96%E6%9B%B8%E9%9B%86%E6%88%90/%E5%8D%9A%E7%89%A9%E5%BD%99%E7%B7%A8/%E8%97%9D%E8%A1%93%E5%85%B8/%E7%AC%AC571%E5%8D%B7)、
  [张果星宗·日月合格与日月忌格](https://hhl.cnkgraph.com/Book/%e5%ad%90%e9%83%a8/%e9%a1%9e%e6%9b%b8%e9%a1%9e/%e6%ac%bd%e5%ae%9a%e5%8f%a4%e4%bb%8a%e5%9c%96%e6%9b%b8%e9%9b%86%e6%88%90.%e5%8d%9a%e7%89%a9%e5%bd%99%e7%b7%a8.%e8%97%9d%e8%a1%93%e5%85%b8/14367/KR7a0017_571)。
- **七政星格第二十九批（五星随月与五曜随阳）（2026-12-26，已实现）**：
  新增 #2 五星随月（五曜连续紧接太阴之后，夜生）、#5 五曜随阳（五曜
  连续紧接太阳之后，昼生），均为吉；144 个命名星格条目至此全部实现。
  以公开“五星随日/随月、昼/夜生”释义与 Java 特殊块领星结构实现；
  按本机 Java 源码阅读，`__sp2`/`__sp3` 赋值分支的“前一行星”检查
  取到连续块末位、现有路径下疑似不可达（未运行验证），本仓库采用
  其明确意图并在 ADR 记录可能差异。未计五曜次序、顺度相生；五曜随阳
  可能与五曜环阳同时命中，不去重。名称表 144、吉/忌/未分 58/47/39；
  基础用例保持 114，上下文用例 28→30（`leading_regent_cases=2`）；
  剩余 7 组参数化条目。默认显式示例盘与四柱用时图仍为 18 条命中，
  应用/流年 LAP 不变，5 张七政截图重拍后逐字节相同；无命中文本更新为
  “首批 144 条规则”。来源：`src/star_pattern.cpp`、
  `include/qizheng/star_pattern.hpp`、`tests/chart_test.cpp`、
  `app/src/view_model.cpp`、`app/src/wheel.cpp`；决定见
  [ADR-0114](docs/adr/0114-qizheng-star-patterns-leading-sun-moon.md)、
  `docs/STAR_PATTERNS.md`、`docs/APP.md`、`docs/LAP.md`、
  `docs/GOODSTAR-DATA.md` 与 `docs/JAVA-RENDERING.md`。公开核对：
  [维基文库·古今图书集成艺术典第571卷](https://zh.wikisource.org/wiki/%E6%AC%BD%E5%AE%9A%E5%8F%A4%E4%BB%8A%E5%9C%96%E6%9B%B8%E9%9B%86%E6%88%90/%E5%8D%9A%E7%89%A9%E5%BD%99%E7%B7%A8/%E8%97%9D%E8%A1%93%E5%85%B8/%E7%AC%AC571%E5%8D%B7)、
  [星平会海·政余合格](https://www.suanzhun.net/book/1586.html)。
- **七政星格第二十八批（八杀朝天与金木同宫）（2026-12-26，已实现）**：
  新增 #7 八杀朝天、#131 金木同宫（均未分）。八杀朝天取《张果星宗》
  原典戌/未/辰命与《谈星奥论》注疏/郑氏戌/亥命的并集，条件为疾厄宫
  主星入命（戌命火、亥命金、未命土、辰命金），独守/得时/夜生未计；
  金木同宫按条目名、整理本异文“金木共躔”与 Java 的
  `金木同宫`（金木相克）实现金、木同宫，主来源原文作“金水共躔”；
  分类按主来源篇名维持未分（与太乙抱蟾等主来源分类先例一致）。
  名称表 142、吉/忌/未分 56/47/39；基础用例 112→114，上下文用例
  保持 28；剩余 2 个命名条目（#2 五星随月、#5 五曜随阳）与 7 组
  参数化条目。默认显式示例盘保持 18 条命中，应用/流年 LAP 不变；
  四柱用时图新增“金木同宫”，四柱与输入面板 2 张截图更新，默认盘、
  流年虚岁与盘种菜单 3 张不变；无命中文本更新为“首批 142 条规则”。#2/#5
  暂缓：按 Java 特殊连续块代码阅读，其“五曜之前紧邻日/月”分支与
  五曜连续主分支重叠、现有路径下不可达，尚未运行 Java 验证，不猜。
  来源：`src/star_pattern.cpp`、`include/qizheng/star_pattern.hpp`、
  `tests/chart_test.cpp`、`app/src/view_model.cpp`、`app/src/wheel.cpp`；
  决定见
  [ADR-0113](docs/adr/0113-qizheng-star-patterns-bafang-jinmu.md)、
  `docs/STAR_PATTERNS.md`、`docs/APP.md`、`docs/LAP.md`、
  `docs/GOODSTAR-DATA.md` 与 `docs/JAVA-RENDERING.md`。公开核对：
  [维基文库·古今图书集成艺术典第571卷](https://zh.wikisource.org/wiki/%E6%AC%BD%E5%AE%9A%E5%8F%A4%E4%BB%8A%E5%9C%96%E6%9B%B8%E9%9B%86%E6%88%90/%E5%8D%9A%E7%89%A9%E5%BD%99%E7%B7%A8/%E8%97%9D%E8%A1%93%E5%85%B8/%E7%AC%AC571%E5%8D%B7)、
  [《谈星奥论》简疏（八杀朝天）](https://astro.sohu.com/a/703644904_346963)、
  [豆瓣·品读《谈星奥论》](https://www.douban.com/note/851459150/)。
- **七政星格第二十七批（命坐两歧与身坐两歧）（2026-12-26，已实现）**：
  新增 #15 命坐两歧、#124 身坐两歧（均未分）。“两岐”按公开注疏取
  十二宫宫界与二十八宿宿界；距最近边界严格小于 1° 即命中（容差沿用
  Java）。命度用 `LifePoint::ruler_position_deg` 在量天尺上比较，
  身度用 `SelfPoint::position` 还原到授时历黄道宿度后比较；在
  `star_pattern.cpp` 内部复用既有 GoodStar 宫界/宿度数据，不新增公共
  API。官福等其他星的坐歧未计。名称表 140、吉/忌/未分 56/47/37；
  基础用例 110→112，上下文用例保持 28；剩余 4 个命名条目与 7 组
  参数化条目。中性测试盘重置命/身度到安全位置；默认示例盘身度为房日
  4.74 古度，距房宿末约 0.73°，新增“身坐两歧”，命中 17→18，
  名单、吉忌序列与摘要更新；应用测试与流年 LAP 期望同步；5 张七政
  截图重拍后默认盘、流年虚岁与盘种菜单 3 张更新，四柱与输入面板
  逐字节不变；无命中文本更新为“首批 140 条规则”。来源：
  `src/star_pattern.cpp`、`include/qizheng/star_pattern.hpp`、
  `tests/chart_test.cpp`、`app/src/view_model.cpp`、`app/src/wheel.cpp`、
  `app/tests/app_test.cpp`；决定见
  [ADR-0112](docs/adr/0112-qizheng-star-patterns-two-fork-boundary.md)、
  `docs/STAR_PATTERNS.md`、`docs/APP.md`、`docs/LAP.md`、
  `docs/GOODSTAR-DATA.md` 与 `docs/JAVA-RENDERING.md`。公开核对：
  [维基文库·古今图书集成艺术典第571卷](https://zh.wikisource.org/wiki/%E6%AC%BD%E5%AE%9A%E5%8F%A4%E4%BB%8A%E5%9C%96%E6%9B%B8%E9%9B%86%E6%88%90/%E5%8D%9A%E7%89%A9%E5%BD%99%E7%B7%A8/%E8%97%9D%E8%A1%93%E5%85%B8/%E7%AC%AC571%E5%8D%B7)、
  [儒门崇理折衷堪舆完孝录·两岐隔界](https://www.shidianguji.com/zh/mid-page/7377498085498568730)。
- **七政星格第二十六批（罗月交辉与阴阳俱晦）（2026-12-26，已实现）**：
  新增 #115 罗月交辉（月与罗同宫、晦朔、夜生；吉）与 #139 阴阳俱晦
  （晦朔、夜生；忌）。首次定义“晦朔”项目近似窗口：日月黄经差 ≤60° 或
  ≥300°，约合朔前后五日，作为 Java 以农历日 26–5 判断晦朔的近似；
  与既有弦望（严格 90°–270°）共用抽出后的 `moon_elongation_deg()`，
  不改旧月相条目。名称表 138、吉/忌/未分 56/47/35；基础用例保持 110，
  上下文用例 26→28（`new_moon_cases=2`）；剩余 6 个命名条目与 7 组
  参数化条目。默认昼生示例盘保持 17 条命中；真实卦气 LAP 切换夜生时，
  示例盘移除“日月并明”并新增“阴阳俱晦”，罗月交辉因月罗不同宫不命中；
  应用测试新增夜间星格名单与领域按夜间上下文逐项比对。5 张默认七政
  截图重拍后与上一轮逐字节相同；无命中文本更新为“首批 138 条规则”。
  来源：`src/star_pattern.cpp`、`include/qizheng/star_pattern.hpp`、
  `tests/chart_test.cpp`、`app/src/view_model.cpp`、`app/src/wheel.cpp`、
  `app/tests/app_test.cpp`；决定见
  [ADR-0111](docs/adr/0111-qizheng-star-patterns-new-moon.md)、
  `docs/STAR_PATTERNS.md`、`docs/APP.md`、`docs/LAP.md`、
  `docs/GOODSTAR-DATA.md` 与 `docs/JAVA-RENDERING.md`。公开核对：
  [维基文库·古今图书集成艺术典第571卷](https://zh.wikisource.org/wiki/%E6%AC%BD%E5%AE%9A%E5%8F%A4%E4%BB%8A%E5%9C%96%E6%9B%B8%E9%9B%86%E6%88%90/%E5%8D%9A%E7%89%A9%E5%BD%99%E7%B7%A8/%E8%97%9D%E8%A1%93%E5%85%B8/%E7%AC%AC571%E5%8D%B7)、
  [张果星宗·日月忌格与四余合格](https://book.wiki/v7/reader/?book=gj-001637&ch=2)。
- **七政星格第二十五批（五曜环阳、四余捧月与文武两班）（2026-12-26，已实现）**：
  新增 #3 五曜环阳（日与五曜在黄道顺序连续）、#16 四余捧月（太阴与
  罗计孛炁连续）、#44 文武两班（七政连续，日在东/南/申且罗在寅/申），
  三条均为吉。实现观察 Java `EvalRule` 的特殊连续块（`__sp5`/
  `__sp6`/`__sp1`）：按七政与四余在黄道顺序中的连续窗口判断，可跨
  360°；紫气无实测黄经，排序用黄经由授时历宿与入宿度加日期宿起点还原，
  不改变 `Chart` 的紫气空黄经语义。五曜五行顺序/辅日于东南、四余单行/
  西北、文东武西其余条件未计。名称表 136、吉/忌/未分 55/46/35；基础
  用例 107→110，上下文用例保持 26；剩余 8 个命名条目与 7 组参数化
  条目。示例盘 17 条命中不变；5 张七政截图重拍后与上一轮逐字节相同；
  无命中文本更新为“首批 136 条规则”。#2 五星随月、#5 五曜随阳按 Java
  特殊块判定路径阅读存在分支重叠，未运行 Java 核实，本轮不猜；
  八杀朝天仍因原文/ Java 条件冲突暂缓。来源：`src/star_pattern.cpp`、
  `include/qizheng/star_pattern.hpp`、`tests/chart_test.cpp`、
  `app/src/view_model.cpp`、`app/src/wheel.cpp`、`app/tests/app_test.cpp`；
  决定见
  [ADR-0110](docs/adr/0110-qizheng-star-patterns-linked-regents.md)、
  `docs/STAR_PATTERNS.md`、`docs/APP.md`、`docs/LAP.md`、
  `docs/GOODSTAR-DATA.md` 与 `docs/JAVA-RENDERING.md`。公开核对：
  [维基文库·古今图书集成艺术典第571卷](https://zh.wikisource.org/wiki/%E6%AC%BD%E5%AE%9A%E5%8F%A4%E4%BB%8A%E5%9C%96%E6%9B%B8%E9%9B%86%E6%88%90/%E5%8D%9A%E7%89%A9%E5%BD%99%E7%B7%A8/%E8%97%9D%E8%A1%93%E5%85%B8/%E7%AC%AC571%E5%8D%B7)、
  [张果星宗·政余合格原文](https://book.wiki/v7/reader/?book=gj-001637&ch=2)。
- **七政星格第二十四批（太乙抱蟾与斗杓指禄）（2026-12-26，已实现）**：
  新增 #33 太乙抱蟾（月孛与太阴同宫、日月黄经差 90°–270°、夜生、
  非冬月；未分）与 #45 斗杓指禄（斗杓神煞临官禄宫；未分）。太乙抱蟾
  沿用既有弦望与非冬月口径，原文“未宫、戌亥子丑时”加验未计；斗杓
  按 GoodStar `doushao` 表以节气月支与出生时支定位，`StarPatternContext`
  新增可选 `hour_branch`（追加在末尾，保持既有聚合初始化兼容），应用传入
  `request.hour_branch`；年柱仅用于满足 `shensha()` 的合法年柱校验。
  名称表 133、吉/忌/未分 52/46/35；基础用例保持 107，上下文用例 24→26；
  剩余 11 个命名条目与 7 组参数化条目。默认示例盘不命中两条，保持 17 条
  命中；应用测试上下文补齐时支，5 张七政截图重拍后与上一轮逐字节相同；
  无命中文本更新为“首批 133 条规则”。八杀朝天因公开原文（戌/未/辰命
  与疾厄宫主入命）与 Java 规则（戌/亥命）不一致，暂缓实现。来源：
  `src/star_pattern.cpp`、`include/qizheng/star_pattern.hpp`、
  `tests/chart_test.cpp`、`app/src/view_model.cpp`、`app/src/wheel.cpp`、
  `app/tests/app_test.cpp`；决定见
  [ADR-0109](docs/adr/0109-qizheng-star-patterns-taiyi-doushao.md)、
  `docs/STAR_PATTERNS.md`、`docs/APP.md`、`docs/LAP.md`、
  `docs/GOODSTAR-DATA.md` 与 `docs/JAVA-RENDERING.md`。公开核对：
  [维基文库·古今图书集成艺术典第571卷](https://zh.wikisource.org/wiki/%E6%AC%BD%E5%AE%9A%E5%8F%A4%E4%BB%8A%E5%9C%96%E6%9B%B8%E9%9B%86%E6%88%90/%E5%8D%9A%E7%89%A9%E5%BD%99%E7%B7%A8/%E8%97%9D%E8%A1%93%E5%85%B8/%E7%AC%AC571%E5%8D%B7)、
  [星命溯源·太乙抱蟾](https://www.shidianguji.com/zh/book/SK1603/chapter/1m1emj9q33d4i)、
  [张果星宗·诸星次格与星经杂著](https://book.wiki/v7/reader/?book=gj-001637&ch=2)。
  环层调研：本机 Java 高分辨率观察图与 `full_`/`half_` 环配置确认默认
  七政盘不显示独立度主环或二十四山层（二十四山属 `compass_` 罗盘配置），
  默认层序与现有应用一致，本轮不新增环层。
- **七政星格第二十三批（木炁连枝、木计逢鱼与金水从阳）（2026-12-26，已实现）**：
  新增 #76 木炁连枝（命宫或官禄宫在寅亥且木、炁、孛皆在寅亥；未分）、
  #79 木计逢鱼（木、计同宫且木在亥；未分）、#132 金水从阳（日、金、水
  同宫；吉）。木炁连枝取命宫/官禄宫木垣与三曜各自在寅亥，不要求三曜
  同宫；金水从阳只取日金会与日水会，“居垣殿、昼生者奇”未计；木计逢鱼
  按木计同宫且木在亥。名称数组 131、吉/忌/未分分类为 52/46/33；命盘
  用例 104→107，上下文用例保持 24；剩余 13 个命名条目与 7 组参数化
  条目。示例盘日、金、水同在卯宫，新增“金水从阳”后命中 16→17、
  吉忌序列与四行摘要更新；应用测试与流年 LAP 期望同步；5 张七政截图
  重拍（默认盘、流年虚岁与盘种菜单 3 张更新，四柱与输入面板逐字节
  不变）；无命中文本更新为“首批 131 条规则”。来源：
  `src/star_pattern.cpp`、`tests/chart_test.cpp`、
  `include/qizheng/star_pattern.hpp`、`app/src/view_model.cpp`、
  `app/src/wheel.cpp`、`app/tests/app_test.cpp`；决定见
  [ADR-0108](docs/adr/0108-qizheng-star-patterns-wood-venus-batch.md)、
  `docs/STAR_PATTERNS.md`、`docs/APP.md`、`docs/LAP.md`、
  `docs/GOODSTAR-DATA.md` 与 `docs/JAVA-RENDERING.md`。公开核对：
  [维基文库·古今图书集成艺术典第571卷](https://zh.wikisource.org/wiki/%E6%AC%BD%E5%AE%9A%E5%8F%A4%E4%BB%8A%E5%9C%96%E6%9B%B8%E9%9B%86%E6%88%90/%E5%8D%9A%E7%89%A9%E5%BD%99%E7%B7%A8/%E8%97%9D%E8%A1%93%E5%85%B8/%E7%AC%AC571%E5%8D%B7)、
  [张果星宗·政余合格、诸星次格与分布得经原文](https://book.wiki/v7/reader/?book=gj-001637&ch=2)、
  [古今图书集成·艺术典（政余合格）](https://www.shidianguji.com/mid-page/7597555536830578734)。
- **七政星格第二十二批（众曜拱南、日月并明与群星朝北）（2026-12-26，已实现）**：
  新增 #6 众曜拱南（日、月、金、木、水、火、土七曜皆在巳午未；吉）、
  #59 日月并明（日、月同宫且显式昼生；吉）、#118 群星朝北（七曜皆在
  亥子丑；吉）。众曜拱南“更坐命于此”、群星朝北“宜安命于此”的命宫
  加验未计；日月并明缺少昼夜或夜生时不命中。名称数组扩为 128、吉/忌/
  未分分类为 51/46/31；命盘用例 102→104、上下文用例 23→24（DayCase
  增加期望分类字段并加入“日月并明”）；剩余 16 个命名条目与 7 组
  参数化条目。默认示例盘日月同在卯宫且昼生，新增“日月并明”后命中
  15→16、吉忌序列与四行摘要更新；应用测试与流年 LAP 期望同步，5 张
  七政截图重拍（默认盘、流年虚岁与盘种菜单 3 张更新，四柱与输入面板
  逐字节不变）；无命中文本更新为“首批 128 条规则”。来源：
  `src/star_pattern.cpp`、`tests/chart_test.cpp`、
  `include/qizheng/star_pattern.hpp`、`app/src/view_model.cpp`、
  `app/src/wheel.cpp`、`app/tests/app_test.cpp`；决定见
  [ADR-0107](docs/adr/0107-qizheng-star-patterns-all-regents-direction.md)、
  `docs/STAR_PATTERNS.md`、`docs/APP.md`、`docs/LAP.md`、
  `docs/GOODSTAR-DATA.md` 与 `docs/JAVA-RENDERING.md`。公开核对：
  [维基文库·古今图书集成艺术典第571卷](https://zh.wikisource.org/wiki/%E6%AC%BD%E5%AE%9A%E5%8F%A4%E4%BB%8A%E5%9C%96%E6%9B%B8%E9%9B%86%E6%88%90/%E5%8D%9A%E7%89%A9%E5%BD%99%E7%B7%A8/%E8%97%9D%E8%A1%93%E5%85%B8/%E7%AC%AC571%E5%8D%B7)、
  [古今图书集成·艺术典（政余合格与日月合格）](https://www.shidianguji.com/mid-page/7597555536830578734)、
  [张果星宗·政余合格与日月合格原文](https://book.wiki/v7/reader/?book=gj-001637&ch=2)。
- **七政星格第二十一批（日月失垣、失殿与联辉）（2026-12-26，已实现）**：
  新增 #55 日月失垣（日在未、月在午；忌）、#57 日月失殿（日躔月度
  心张危毕、月躔日宿星虚房昴；忌）、#60 日月联辉（日、月、木、火、土、
  金、水同在宫；未分）。失垣、失殿复用本项目已有的日居月位/月到日宫
  与日躔月度/月躔日宿条件；联辉只要求七曜同宫，“相生”未计。名称数组
  扩为 125、吉/忌分类数组扩为 48/46，未分 31；命盘用例 99→102，
  上下文用例 23 不变；剩余 19 个命名条目与 7 组参数化条目。示例盘仍为
  15 条命中，名单与吉忌序列不变；5 张七政截图重拍后逐字节相同；应用
  无命中文本更新为“首批 125 条规则”。来源：`src/star_pattern.cpp`、
  `tests/chart_test.cpp`、`include/qizheng/star_pattern.hpp`、
  `app/src/view_model.cpp`、`app/src/wheel.cpp`；决定见
  [ADR-0106](docs/adr/0106-qizheng-star-patterns-sun-moon-batch.md)、
  `docs/STAR_PATTERNS.md`、`docs/APP.md`、`docs/LAP.md`、
  `docs/GOODSTAR-DATA.md` 与 `docs/JAVA-RENDERING.md`。公开核对：
  [维基文库·古今图书集成艺术典第571卷（日月失垣、日月失殿、日月联辉）](https://zh.wikisource.org/wiki/%E6%AC%BD%E5%AE%9A%E5%8F%A4%E4%BB%8A%E5%9C%96%E6%9B%B8%E9%9B%86%E6%88%90/%E5%8D%9A%E7%89%A9%E5%BD%99%E7%B7%A8/%E8%97%9D%E8%A1%93%E5%85%B8/%E7%AC%AC571%E5%8D%B7)、
  [古今图书集成·艺术典（日月格局与诸星次格）](https://www.shidianguji.com/mid-page/7597555536830611502)。
- **七政内圈十二星座环（2026-12-26，已实现）**：对照本机 Java 高分辨率
  观察图的内圈层序（宫主+宫支、十二星座 Leo/Can 等、人事宫名），在
  `app/src/wheel.cpp` 的宫支标签 `0.215R` 与人事宫名 `0.305R` 之间新增
  十二星座中文名环，中心 `0.260R`、字号 9.4、`text_dim` 色；宫支固定
  映射（子=水瓶、丑=摩羯、……、亥=双鱼），复用
  `western::zodiac_sign_name`，并新增 `app::zodiac_label_for_branch`
  供应用测试；`qizheng/western.hpp` 仅用于取星座名称，不改领域边界。
  Java 的同层使用 Leo/Can 等缩写，本应用使用中文名。`qizheng.app`
  新增 12 条映射断言与非法宫支空值；默认 18/18、应用 19/19、严格警告
  19/19 零警告；流年/卦气/直接输入 LAP 通过；5 张七政截图重拍后更新，
  检查星座名与宫支、宫名不相交。来源：`app/src/wheel.hpp`、
  `app/src/wheel.cpp`、`app/tests/app_test.cpp`；决定见
  [ADR-0105](docs/adr/0105-qizheng-wheel-zodiac-ring.md)、`docs/APP.md`、
  `docs/JAVA-RENDERING.md`、`README.md`。参考：
  [Java 现代版上游源码](https://github.com/wrz1911/moira-modern)
  与本机临时高分辨率截图观察（不进入仓库）。
- **七政星格再增太阳孤居、水火相射与祥云捧月（2026-12-26，已实现）**：
  新增 #38 孤阳无辅（太阳独居一宫；忌）、#91 水火相射（水在午火在子，
  或水在卯戌而火在巳申；忌）、#113 祥云捧月（夜生、月相上弦至下弦、
  炁与月同宫；吉）。孤阳无辅未计金水拱夹、三方吉星与煞夹；水火相射
  按公开注文实现两组组合；祥云捧月沿用木月清贵的弦望口径，冬月次之
  不排除。名称数组扩为 122、吉/忌分类数组扩为 48/44，未分 30；命盘
  用例 97→99，上下文用例 22→23（月相组 2→3）；剩余 22 个命名条目与
  7 组参数化条目。测试基准盘将水星与太阳同宫，以免孤阳无辅误命中。
  示例盘仍为 15 条命中，名单与吉忌序列不变；5 张七政截图重拍后逐字节
  相同；应用无命中文本更新为“首批 122 条规则”。来源：
  `src/star_pattern.cpp`、`tests/chart_test.cpp`、
  `include/qizheng/star_pattern.hpp`、`app/src/view_model.cpp`、
  `app/src/wheel.cpp`；决定见
  [ADR-0104](docs/adr/0104-qizheng-star-patterns-sun-water-cloud.md)、
  `docs/STAR_PATTERNS.md`、`docs/APP.md`、`docs/LAP.md`、
  `docs/GOODSTAR-DATA.md` 与 `docs/JAVA-RENDERING.md`。公开核对：
  [七政四余太阳论（太阳独守一宫、无金水拱夹）](http://mp.weixin.qq.com/s?__biz=MzYyNTM1NjcyNA==&mid=2247493910&idx=1&sn=49e1ba6806b68d0a541e32ef787b7e7c)、
  [果老星宗全卷（水火相射注）](http://www.360doc.com/content/22/1018/22/15815596_1052253536.shtml)、
  [古今图书集成·艺术典（祥云捧月）](https://www.shidianguji.com/mid-page/7597555536830562350)、
  [七政四余月亮贵格（上弦到满月、炁月同宫）](https://www.douban.com/group/topic/345471148/)。
- **七政星格再增水、炁孛与命度格局（2026-12-26，已实现）**：新增 #88
  水涵蟾魄（太阴在未宫且水星同宫；吉）、#107 炁孛朝斗（紫气、月孛同躔
  斗宿；未分）、#111 玉猿守昆（水星躔参宿、与日同宫且命度主为水；
  未分）。水涵蟾魄取古今图书集成注文，月寒水冷/望前望后未计；炁孛朝斗
  按注文“同躔斗度”只查斗宿；玉猿守昆按现代注文以命度主为水（箕、壁、
  参、轸），不限于参宿，并核对箕水命度正例。名称数组扩为 119、
  吉/忌分类数组扩为 47/42，未分 30；命盘用例 94→97，上下文用例 22
  不变；剩余 25 个命名条目与 7 组参数化条目。示例盘仍为 15 条命中，
  名单与吉忌序列不变；5 张七政截图重拍后逐字节相同；应用无命中文本
  更新为“首批 119 条规则”。来源：`src/star_pattern.cpp`、
  `tests/chart_test.cpp`、`include/qizheng/star_pattern.hpp`、
  `app/src/view_model.cpp`、`app/src/wheel.cpp`；决定见
  [ADR-0103](docs/adr/0103-qizheng-star-patterns-water-qi-ape.md)、
  `docs/STAR_PATTERNS.md`、`docs/APP.md`、`docs/LAP.md`、
  `docs/GOODSTAR-DATA.md` 与 `docs/JAVA-RENDERING.md`。公开核对：
  [古今图书集成·艺术典（水涵蟾魄）](https://www.shidianguji.com/mid-page/7597555537119068210)、
  [七政四余——格局总赋新注（炁孛朝斗）](http://mp.weixin.qq.com/s?__biz=Mzg3OTY2MzUzNA==&mid=2247488085&idx=1&sn=4f5059009b0288ecfdab5c74062b16d8)、
  [七政四余《果老星宗》导读42（玉猿守昆）](http://mp.weixin.qq.com/s?__biz=MzkyMTI0Nzc5MA==&mid=2247571635&idx=1&sn=4ded8d46d42d23a28d7e0c0f8d82fbf7)。
- **七政星格再增年柱神煞（2026-12-26，已实现）**：新增 #11 刃雄守命
  （年干羊刃与年支天雄同在命宫；来源篇名《疾格》，未分）、#30 地雌战室
  （年支地雌在夫妻宫；忌）、#141 雄破禄宫（年支天雄在官禄宫；忌）。
  复用 `shensha()` 的 `yangren`、`tianxiong`、`dici` 表与
  `branch_of_house`；刃雄守命要求两项同在命宫，并在测试中核对单一项
  在命宫时不命中。名称数组扩为 116、吉/忌分类数组扩为 46/42，未分 28；
  命盘用例 94 不变，上下文用例 19→22（年柱正例 3→6）；剩余 28 个
  命名条目与 7 组参数化条目。示例盘新增“地雌战室”（甲子年、命申、
  地雌在寅临夫妻宫），命中 14→15 条，名单、吉忌序列与分组摘要更新；
  5 张七政截图重拍后默认、流年虚岁与盘种菜单 3 张更新，四柱与输入
  面板逐字节不变。来源：`src/star_pattern.cpp`、
  `tests/chart_test.cpp`、`include/qizheng/star_pattern.hpp`、
  `app/src/view_model.cpp`、`app/tests/app_test.cpp`；决定见
  [ADR-0102](docs/adr/0102-qizheng-star-patterns-more-year-shensha.md)、
  `docs/STAR_PATTERNS.md`、`docs/APP.md`、`docs/LAP.md`、
  `docs/GOODSTAR-DATA.md` 与 `docs/JAVA-RENDERING.md`。公开核对：
  [古今图书集成·艺术典（刃雄守命、刃雄并命）](https://www.shidianguji.com/mid-page/7596072374312452147)、
  [张果星宗卷五·妻星忌格（地雌战室、阳刃临妻）](https://guolaoxing.com/archives/4906)、
  [古今图书集成·艺术典（天雄地雌怕居禄位，官禄宫怕见）](https://www.shidianguji.com/book/GJTS17/chapter/1lpfcu0bj3in6)。
- **七政星格与年柱神煞接通（2026-12-26，已实现）**：新增 #10 刃临妻位
  （年干羊刃在夫妻宫；忌）、#32 天狗临儿（年支天狗在子女宫；忌）、
  #114 福宫坐刃（年干羊刃在福德宫；忌）。`StarPatternContext` 新增可选
  `year_stem`/`year_branch`，应用传入当前活动年柱（四柱或显式）；
  `star_patterns` 复用 `shensha()` 的 `yangren`、`tiangou` 表，
  以 `branch_of_house` 反查夫妻/子女/福德宫。三条来源篇名均含“忌格”。
  名称数组扩为 113、吉/忌分类数组扩为 46/40；命盘用例 94 不变，
  上下文用例 16→19；分类为吉 46、忌 40、未分 27，共 113 条，剩余 31 个
  命名条目与 7 组参数化条目。示例盘仍为 14 条命中，名单与吉忌序列不变；
  5 张七政截图重拍后逐字节相同。来源：`src/star_pattern.cpp`、
  `include/qizheng/star_pattern.hpp`、`tests/chart_test.cpp`、
  `app/src/view_model.cpp`、`app/tests/app_test.cpp`；决定见
  [ADR-0101](docs/adr/0101-qizheng-star-patterns-year-shensha.md)、
  `docs/STAR_PATTERNS.md`、`docs/APP.md`、`docs/LAP.md`、
  `docs/GOODSTAR-DATA.md` 与 `docs/JAVA-RENDERING.md`。公开核对：
  [欽定古今圖書集成·羊刃詳解例（年干取羊刃）](https://zh.wikisource.org/wiki/Page:Gujin_Tushu_Jicheng,_Volume_468_%281700-1725%29.djvu/35)、
  [文淵閣四庫全書·天狗臨兒](https://zh.wikisource.org/wiki/Page:%e6%96%87%e6%b7%b5%e9%96%a3%e5%9b%9b%e5%ba%ab%e5%85%a8%e6%9b%b8_0809%e5%86%8a.djvu/543)、
  [七政四余论子息（天狗守男女宫）](https://www.xiaohongshu.com/discovery/item/65dd3e3a0000000007024056)。
- **七政星格规则第十六批（2026-12-26，已实现）**：新增 #22 土孛混杂
  （土、孛同宫；忌）、#40 山泽沉埋（金在寅、木在酉；忌）、#134 金罗同克
  （金、罗同宫；忌）。三条均来源《政餘忌格》；土为用神而力轻、用神失格、
  金为用神则坏等用神条件未计。名称数组扩为 110、吉/忌分类数组扩为
  46/37；命盘用例 91→94，上下文用例 16 不变；分类为吉 46、忌 37、
  未分 27，共 110 条，剩余 34 个命名条目与 7 组参数化条目。示例盘仍为
  14 条命中（含第十五批的火金侍月），名单与吉忌序列不变；5 张七政截图
  重拍后逐字节相同；应用无命中文本更新为“首批 110 条规则”。来源：
  `src/star_pattern.cpp`、`tests/chart_test.cpp`、
  `include/qizheng/star_pattern.hpp`、`app/src/view_model.cpp`、
  `app/src/wheel.cpp`；决定见
  [ADR-0100](docs/adr/0100-qizheng-star-patterns-sixteenth-batch.md)、
  `docs/STAR_PATTERNS.md`、`docs/APP.md`、`docs/LAP.md`、
  `docs/GOODSTAR-DATA.md` 与 `docs/JAVA-RENDERING.md`。公开核对：
  [古今图书集成·艺术典（土孛混杂、金罗同克、山泽沉埋）](https://www.shidianguji.com/mid-page/7597555536830611502)、
  [七政四余论命基础之五（金罗同克等）](http://www.360doc.com/content/16/1219/07/5473201_615900022.shtml)、
  [果老星宗导读41（政余忌格）](http://mp.weixin.qq.com/s?__biz=MzkyMTI0Nzc5MA==&mid=2247571024&idx=1&sn=f061facc04737c843c422d9140238740)。
- **七政星格规则第十五批（2026-12-26，已实现）**：新增 #106 火金侍月
  （火、金、月同宫；吉）、#135 金莺宿柳（金星与命宫同宫且金星躔柳宿；
  未分）、#136 金计同垣（金星与计都同宫；吉）。按 GoodStar 短句与公开
  注文的核心条件实现；火金侍月不计用神、临垣庙、夜生或他星同宫干扰，
  金莺宿柳不计近日，金计同垣不计用神/垣庙/冬生。名称数组扩为 107、
  吉/忌分类数组扩为 46/34；命盘用例 88→91，上下文用例 16 不变；
  分类为吉 46、忌 34、未分 27，共 107 条，剩余 37 个命名条目与 7 组
  参数化条目。示例盘新增“火金侍月”，命中 14 条，名单与吉忌序列随规则
  更新；重拍默认、流年虚岁与盘种菜单 3 张截图，四柱与输入面板逐字节
  不变；应用无命中文本更新为“首批 107 条规则”。来源：
  `src/star_pattern.cpp`、`tests/chart_test.cpp`、
  `include/qizheng/star_pattern.hpp`、`app/src/view_model.cpp`、
  `app/src/wheel.cpp`；决定见
  [ADR-0099](docs/adr/0099-qizheng-star-patterns-fifteenth-batch.md)、
  `docs/STAR_PATTERNS.md`、`docs/APP.md`、`docs/LAP.md`、
  `docs/GOODSTAR-DATA.md` 与 `docs/JAVA-RENDERING.md`。公开核对：
  [古今图书集成·艺术典（火金侍月、金莺宿柳）](https://www.shidianguji.com/mid-page/7597555536830611502)、
  [古今图书集成·艺术典（金计同垣）](https://www.shidianguji.com/mid-page/7597555536830562350)、
  [果老星宗·十一曜定格（金莺宿柳）](https://www.d5168.com/qizhenxing/glxz/15927_8.html)、
  [解读月亮贵格之火金侍月（现代注文）](http://mp.weixin.qq.com/s?__biz=MzUzNTk5MDU1OA==&mid=2247488241&idx=1&sn=5325be7e72c584de9a050909739186d9)。
- **七政星格规则第十四批（2026-12-26，已实现）**：新增 #39 寒月单行
  （冬月月支亥子丑、太阴独居一宫、夜生；忌）与 #119 苍龙入井
  （命度在亢宿且金星躔井，或命度在角宿且木星躔井；未分）。寒月单行
  使用现有 `month_branch`/`day_birth` 上下文，不换算农历月；“昼生者吉”
  按日生不命中该忌格处理；苍龙入井按命度宿选命度主，不要求金星与木星
  同在井宿。名称数组扩为 104、吉/忌分类数组扩为 44/34；命盘用例
  87→88，上下文用例 15→16；分类为吉 44、忌 34、未分 26，共 104 条，
  剩余 40 个命名条目与 7 组参数化条目。示例盘 13 条命中名与吉忌序列
  不变，5 张七政截图重拍后逐字节相同；应用无命中文本更新为
  “首批 104 条规则”。来源：`src/star_pattern.cpp`、`tests/chart_test.cpp`、
  `include/qizheng/star_pattern.hpp`、`app/src/view_model.cpp`、
  `app/src/wheel.cpp`；决定见
  [ADR-0098](docs/adr/0098-qizheng-star-patterns-fourteenth-batch.md)、
  `docs/STAR_PATTERNS.md`、`docs/APP.md`、`docs/LAP.md`、
  `docs/GOODSTAR-DATA.md` 与 `docs/JAVA-RENDERING.md`。公开核对：
  [古今图书集成·艺术典（寒月单行）](https://www.shidianguji.com/mid-page/7597555536830496814)、
  [果老星宗摘录（寒月单行）](http://www.360doc.com/content/10/0901/18/547411_50450544.shtml)、
  [寒月单行讨论（冬生、月独居）](https://www.douban.com/group/topic/116118123/)、
  [古今图书集成·艺术典（苍龙入井）](https://www.shidianguji.com/mid-page/7597555536830611502)、
  [果老星宗导读（苍龙入井注）](http://mp.weixin.qq.com/s?__biz=MzkyMTI0Nzc5MA==&mid=2247571635&idx=1&sn=4ded8d46d42d23a28d7e0c0f8d82fbf7)。
- **七政星格规则第十三批（2026-12-26，已实现）**：新增 #8 出干入坤
  （命宫与太阴同在亥，火星在戌、金星在酉、太阳在申；吉）与 #43 戴天履地
  （命宫在亥，太阴在申或巳；吉）。两条均按 GoodStar 短句“出乾入坤命月亥
  火戌金酉日申”“戴天履地命亥月申命亥月巳”读取；不纳入完整古注的
  日木躔室壁、水申/身宫、四余变体，也不纳入《通玄赋》以寅申巳亥、
  罗计为说的另一解释。名称数组扩为 102、吉/忌分类数组扩为 44/33；
  命盘用例 85→87（新增完整正例、火星不居戌、太阴申/巳两种正例及
  命宫/太阴反例），上下文用例 15 不变；分类为吉 44、忌 33、未分 25，
  共 102 条，剩余 42 个命名条目与 7 组参数化条目。示例盘 13 条命中名与
  吉忌序列不变，5 张七政截图重拍后逐字节相同；应用无命中文本更新为
  “首批 102 条规则”。来源：`src/star_pattern.cpp`、`tests/chart_test.cpp`、
  `include/qizheng/star_pattern.hpp`、`app/src/view_model.cpp`、
  `app/src/wheel.cpp`；决定见
  [ADR-0097](docs/adr/0097-qizheng-star-patterns-thirteenth-batch.md)、
  `docs/STAR_PATTERNS.md`、`docs/APP.md`、`docs/LAP.md`、
  `docs/GOODSTAR-DATA.md` 与 `docs/JAVA-RENDERING.md`。公开核对：
  [古今图书集成·艺术典（短句）](https://www.shidianguji.com/mid-page/7597555536830578734)、
  [典籍原文核对（戴天履地）](https://fortunetellerhk.com/verify/zhangguo-xingzong-01-518?engine=astrology)、
  [果老星宗·十一曜定格（出乾入坤）](http://www.360doc.com/content/24/0111/16/12063888_1110722506.shtml)、
  [通玄赋（另一解释）](http://daxukong.11f.xyidcc.com/html/fuwuxiangmu/1699.html)。
- **七政星格规则第十二批（2026-12-26，已实现）**：在 97 条基础上新增
  3 条：#4 五曜连珠（木、火、土、金、水依次占黄道顺行方向连续宫位；吉）、
  #37 孤月独明（日月黄经差严格在 90°–270°、月独居一宫、夜生且非冬月；
  未分）、#74 木月清贵（木、月同宫，月相区间、夜生且非冬月；吉）。
  首次使用 `Chart` 内已有的太阳/太阴黄经计算月相，不新增上下文或公共
  API；不判断孤月独明的特定宿、五曜连珠的度数间距/速度、木月清贵的
  弦望具体时刻。分类为吉 42、忌 33、未分 25，共 100 条；剩余 44 个
  命名条目与 7 组参数化条目。`qizheng.chart` 名称数组扩为 100、
  吉/忌分类数组扩为 42/33；命盘用例 84→85，上下文用例 13→15，另加
  不连续宫位、昼生、冬月、无月支、月相不在区间、月亮非独居、木月不同宫
  等反例；示例盘 13 条命中与吉忌序列不变，5 张七政截图重拍后逐字节
  相同。来源：`src/star_pattern.cpp`、`tests/chart_test.cpp`、
  `include/qizheng/star_pattern.hpp`、`app/src/view_model.cpp`、
  `app/src/wheel.cpp`；决定见
  [ADR-0096](docs/adr/0096-qizheng-star-patterns-twelfth-batch.md)、
  `docs/STAR_PATTERNS.md`、`docs/APP.md`、`docs/LAP.md`、
  `docs/GOODSTAR-DATA.md` 与 `docs/JAVA-RENDERING.md`。公开核对：
  [古今图书集成·艺术典（五曜连珠）](https://www.shidianguji.com/mid-page/7597555536830578734)、
  [太阴晦朔弦望说（孤月独明）](https://www.shidianguji.com/mid-page/7597555536955670538)、
  [维基文库·第571卷（木月清贵）](https://zh.wikisource.org/zh-hans/%e6%ac%bd%e5%ae%9a%e5%8f%a4%e4%bb%8a%e5%9c%96%e6%9b%b8%e9%9b%86%e6%88%90/%e5%8d%9a%e7%89%a9%e5%bd%99%e7%b7%a8/%e8%97%9d%e8%a1%93%e5%85%b8/%e7%ac%ac571%e5%8d%b7)、
  [七政四余月亮贵格（现代注文：孤月独居、木月清贵取上弦至下弦）](https://www.douban.com/group/topic/345471148/)。
- **应用关系盘跨盘相位筛选（2026-12-26，已实现）**：在关系盘视图新增
  `RelationshipAspectGroup`（全部/合冲刑/六合拱）与 `RelationshipFilter`
  （分组 + 可选单星体，匹配任一侧），`make_western_relationship_view_model`
  增加默认筛选参数；筛选只改 `relationship_aspects`/`relationship_lines`，
  互落宫位、两盘宫头/升中、关系信息不变。页面只在关系盘顶部增加
  “相位筛选”按钮与 540×310 面板（3 段分组、`全部 + 十曜` 11 段、
  应用/取消），打开时用已提交筛选预填，应用/回车重建、取消/Esc 丢弃，
  主盘或第二盘更新后筛选保留；标题显示“跨盘相位（N · 筛选 …）”。
  LAP 增加 `topbar.relationship_filter`、16 个面板对象与
  `state.relationship_filter_open`/`aspect`/`body`/`label`、
  `state.relationship_aspect_count`/`aspects`；示例盘初始 37 条、
  “合冲刑”24 条、“日”4 条，第二盘改为 2011-06-01 后筛选保留，清除后
  恢复 38 条；重拍关系盘主截图并新增面板与筛选后两张截图；`qizheng.app`
  与严格警告构建通过。来源：`app/src/western_view_model.hpp/.cpp`、
  `app/src/shell.hpp/.cpp`、`app/src/main.cpp`、`app/tests/app_test.cpp`；
  决定见 [ADR-0095](docs/adr/0095-app-relationship-aspect-filter.md)、
  `docs/APP.md`、`docs/LAP.md`、`docs/WESTERN.md` 与
  `docs/JAVA-RENDERING.md`。
- **七政星格规则第十一批（2026-12-26，已实现）**：在 94 条基础上新增
  3 条：#14 君臣庆会（日居午、月居未，命宫在午或未）、#36 孛罗交战
  （孛、罗同宫；立命亥者别论）、#122 计孛交战（计、孛同宫；立命亥卯
  者别论）。前两条例外按“例外命宫不命中”处理，不另造同名吉格；
  分类为吉 40、忌 33、未分 24，共 97 条；剩余 47 个命名条目与 7 组
  参数化条目。`qizheng.chart` 名称数组扩为 97，吉/忌分类数组扩为
  40/33，命盘用例扩为 84 条，另 13 条上下文用例不变；并单独验证
  孛罗在亥命、计孛在亥/卯命不命中。示例盘 13 条命中与吉忌序列不变；
  5 张七政截图重拍后与上一轮逐字节相同。来源：
  `src/star_pattern.cpp`、`tests/chart_test.cpp`、
  `app/src/view_model.cpp`、`app/src/wheel.cpp`、
  `app/tests/app_test.cpp`、`include/qizheng/star_pattern.hpp`；决定见
  [ADR-0094](docs/adr/0094-qizheng-star-patterns-eleventh-batch.md)、
  `docs/STAR_PATTERNS.md`、`docs/APP.md`、`docs/LAP.md` 与
  `docs/GOODSTAR-DATA.md`。
- **七政流年神煞补入年干/甲子类（2026-12-26，已实现）**：按 GoodStar
  `shensha.json` 的 `tianchu` 天厨、`luxun` 禄勋、`yangren` 羊刃、
  `youyi` 游奕、`qingtian` 擎天、`tianyi` 天乙六表补齐 Java now 名单
  的非年支项；羊刃与天乙分别对应 Java 的阳刃、天贵（GoodStar 表名保持
  不变）。新增 `ChartViewModel::flow_aux_shensha_labels`，流年环由 38
  个标签增至 44 个，每宫最多 8 个标签，仍用现有环带与字号自适应；
  LAP 新增 `state.flow_aux_shensha`。`qizheng.app` 对甲子/戊寅两例核对
  六项分布；真实 LAP 核对流年 15 岁为“子 游奕 · 丑 天乙 · 巳 禄勋 ·
  午 天厨、羊刃、擎天”、清空与改变时支后为空；另实际捕获流年 5 岁
  （戊辰）每宫 8 标签页面，正常绘制。仅重拍流年虚岁截图，其余 4 张
  七政截图逐字节不变；默认 18/18、应用 19/19、严格警告 19/19 零警告。
  来源：`app/src/view_model.*`、`app/src/wheel.cpp`、
  `app/src/main.cpp`、`app/tests/app_test.cpp`；决定见
  [ADR-0093](docs/adr/0093-qizheng-flow-shensha-stem-cycle.md)、
  `docs/APP.md`、`docs/LAP.md` 与 `docs/JAVA-RENDERING.md`。
- **七政流年神煞补全年支落宫类（2026-12-26，已实现）**：GoodStar
  `shensha.json` 的 `index=yearBranch` 表共 70 张，按十二宫支落宫向量归并
  为 36 类；既有驾前十二与驾后七共 19 个标签只覆盖 17 类（血刃、浮沉、
  解神同类）。本轮为未覆盖的 19 类各取一个代表（`dijie`、`xianchi`、
  `desha`、`guchen`、`guaxiu`、`dasha`、`sanxing`、`huangfan`、`baowei`、
  `yima`、`liuhai`、`huagai`、`jiesha`、`zaisha`、`tiansha`、`disha`、
  `wangshen`、`jiangxing`、`banan`），写入
  `ChartViewModel::flow_extra_shensha_labels`；流年环合计 38 个标签覆盖
  全部 36 个年支落宫类，每宫最多 6 个标签，沿用既有环带与字号自适应。
  LAP 新增 `state.flow_extra_shensha`；`qizheng.app` 对甲子/戊寅两例的
  12 宫补全标签做精确核对；真实 LAP 核对流年 15 岁格式、清空与时支改变
  后复空。只重拍流年虚岁截图，其余 4 张七政截图逐字节不变；默认 18/18、
  应用 19/19、严格警告 19/19 零警告。未照搬 Java 36 项显示表，也不含
  年干/甲子类选项目；来源：`app/src/view_model.*`、`app/src/wheel.cpp`、
  `app/src/main.cpp`、`app/tests/app_test.cpp`；决定见
  [ADR-0092](docs/adr/0092-qizheng-flow-shensha-year-branch-classes.md)、
  `docs/APP.md`、`docs/LAP.md` 与 `docs/JAVA-RENDERING.md`。
- **应用输入面板年柱/月支/时支步进按钮（2026-12-26，已实现）**：
  在 540×672 时间/地点面板中，将显式年柱/月支/时支字段宽度由 156 缩为
  122，各加一对 17×36 的 ghost “‹/›”按钮；字段非空按字段文本步进，
  字段为空以当前活动年柱/月支/时支为起点，只改草稿、不自动应用，步进后
  焦点落到对应字段；四柱用时非空时按钮禁用、点击不生效，与键盘步进
  暂停一致。LAP 新增六个 `input.*.prev/next` 按钮对象，四柱模式下带
  disabled 标志；`qizheng.app` 核对禁用、空字段回退与年柱乙丑/月支丑/
  时支亥，真实 LAP 核对步进后 `state.rule_subtitle` 未变、随后应用仍正确。
  仅重拍输入面板截图，其余 4 张七政截图逐字节不变；默认 18/18、应用
  19/19、严格警告 19/19 零警告。来源：`app/src/chart_input.hpp`、
  `app/src/chart_input.cpp`、`app/src/shell.hpp`、`app/src/shell.cpp`、
  `app/src/main.cpp`、`app/tests/app_test.cpp`；决定见
  [ADR-0091](docs/adr/0091-app-input-step-buttons.md)、`docs/APP.md`、
  `docs/LAP.md` 与 `docs/JAVA-RENDERING.md`。
- **应用七政星格分组摘要（2026-12-26，已实现）**：将左栏两行“星格：”摘要
  改为吉格、忌格、未分三组常显列表，空组不显示；组内按规则表顺序、
  显示宽度 66 换行（省略号后总宽不超过 68），首行带组前缀，续行以
  三个全角空格对齐，最多八行，超出以“…”截断；无命中仍为
  “星格：无命中（首批 94 条规则）”。示例盘
  13 条命中显示为四行：吉格 2 条、忌格 10 条（两行）、未分 1 条。
  星格块顶部 y=522、行高 16；卦气与说明位置随摘要实际行数下移，
  不超过两行时保持原位置。LAP 新增 `state.star_pattern_summary`
  （非空行以换行连接），`state.star_patterns`/`natures` 与领域 94 条规则
  不变。`qizheng.app` 对八行数组做精确断言；流年 LAP 增加分组摘要断言；
  默认 18/18、应用 19/19、严格警告 19/19 零警告。因摘要由两行增至
  四行，重拍默认、流年虚岁、四柱、盘种菜单与输入面板全部 5 张七政
  截图，核对卦气、说明与页脚不相交。来源：`app/src/view_model.hpp`、
  `app/src/view_model.cpp`、`app/src/page.cpp`、`app/src/main.cpp`、
  `app/tests/app_test.cpp`；决定见
  [ADR-0090](docs/adr/0090-app-star-pattern-grouped-summary.md)、
  `docs/STAR_PATTERNS.md`、`docs/APP.md`、`docs/LAP.md` 与
  `docs/JAVA-RENDERING.md`。
- **七政星格规则第十批（2026-12-26，已实现）**：在 91 条基础上新增
  3 条：#53 日帝居阳（太阳在午宫星宿）、#56 日月失所（日居西北、月
  在东南）、#140 阴阳得地（日居东南、月在西北）。东南取东（寅卯辰）
  与南（巳午未）合为寅卯辰巳午未，西北取西（申酉戌）与北（亥子丑）
  合为申酉戌亥子丑；日帝居阳按公开讲义取太阳在午宫星宿，与仅取太阳
  在午的 #51 日居日位区分。分类为吉 39、忌 31、未分 24，共 94 条；
  剩余 50 个命名条目与 7 组参数化条目。`qizheng.chart` 名称数组扩为
  94，吉/忌分类数组扩为 39/31，命盘用例扩为 81 条，另 13 条上下文
  用例不变；分类、顺序与总数核验通过。示例盘与 13 条星格命中、吉忌
  序列均不变；重拍 5 张七政截图后与上一轮逐字节相同。来源：
  `src/star_pattern.cpp`、`tests/chart_test.cpp`、
  `app/src/view_model.cpp`、`app/src/wheel.cpp`、
  `app/tests/app_test.cpp`；公开古籍与词条用于核对条件；决定见
  [ADR-0089](docs/adr/0089-qizheng-star-patterns-tenth-batch.md)、
  `docs/STAR_PATTERNS.md`、`docs/APP.md`、`docs/LAP.md` 与
  `docs/GOODSTAR-DATA.md`。
- **七政星格规则第九批（2026-12-26，已实现）**：在 88 条基础上新增
  3 条：#13 双鱼戏水（命宫在亥、命度在壁，水星同在亥宫壁宿）、
  #92 水计相刑（水、计同宫，居辰地或在命宫尤忌）、#98 火孛擎天
  （火在室且孛在壁，或水在轸且火在翼，按原文两组星宿位置成对判定）。
  三条来源分别为《諸星次格》《玉衡經》，篇名无合格/忌格，均归未分。
  分类为吉 38、忌 30、未分 23，共 91 条；剩余 53 个命名条目与 7 组
  参数化条目。`qizheng.chart` 名称数组扩为 91，命盘用例扩为 78 条，
  另 13 条上下文用例不变；分类、顺序与总数核验通过。示例盘与 13 条
  星格命中、吉忌序列均不变；重拍 5 张七政截图后与上一轮逐字节相同。
  来源：`src/star_pattern.cpp`、`tests/chart_test.cpp`、
  `app/src/view_model.cpp`、`app/src/wheel.cpp`、
  `app/tests/app_test.cpp`；决定见
  [ADR-0088](docs/adr/0088-qizheng-star-patterns-ninth-batch.md)、
  `docs/STAR_PATTERNS.md`、`docs/APP.md`、`docs/LAP.md` 与
  `docs/GOODSTAR-DATA.md`。
- **七政星格规则第八批（2026-12-26，已实现）**：在 84 条基础上新增
  4 条：#47 日出扶桑（太阳在卯宫）、#67 月在沧海（太阴在酉宫）、
  #103 火照天门（火在亥宫室宿）、#129 金助月华（金、月同宫于未或巳申，
  夜生秋令，立命寅亥别论）。日出扶桑、月在沧海按《分布得经》宫支条件；
  火照天门按《十二宫安命论下·戌宫命》与公开讲义的“火星在亥宮室宿”
  条件；金助月华按《五星合格》与公开词条的夜生秋令、宫位条件，立命
  寅亥者不命中正格。分类为吉 38、忌 30、未分 20，共 88 条；剩余 56 个
  命名条目与 7 组参数化条目。`qizheng.chart` 名称数组扩为 88、吉数组
  扩为 38，命盘用例扩为 75 条，另 13 条上下文用例（新增金助月华的夜生/
  秋令/宫位/命宫校验）；分类、顺序与总数核验通过。示例盘太阳在卯宫，
  新增“日出扶桑”（未分），命中由 12 增至 13，吉忌序列在“孛犯太阳”后
  插入“未分”；重拍默认、流年虚岁与盘种菜单 3 张截图，四柱与输入面板
  逐像素不变。来源：`src/star_pattern.cpp`、`tests/chart_test.cpp`、
  `app/src/view_model.cpp`、`app/src/wheel.cpp`、
  `app/tests/app_test.cpp`；公开古籍与词条用于核对条件；决定见
  [ADR-0087](docs/adr/0087-qizheng-star-patterns-eighth-batch.md)、
  `docs/STAR_PATTERNS.md`、`docs/APP.md`、`docs/LAP.md` 与
  `docs/GOODSTAR-DATA.md`。
- **应用输入面板直接输入时支（2026-12-26，已实现）**：在 ADR-0085 的
  年柱/月支两列基础上，将同一行改为“显式年柱 / 月支 / 时支”三列，
  面板保持 540×672、十个文本字段；时支接受中文或拼音，四柱用时留空时
  非空值写入 `ChartRequest::hour_branch`，空值沿用当前时支，四柱用时
  非空时忽略；错误显示“时支格式无效：请输入子、丑等十二支”。LAP 新增
  `input.hour_branch` 与 `state.input_focus` 的 `hour_branch`，Tab 顺序
  time/local_time/year_pillar/month_branch/hour_branch/latitude/longitude/
  flow_age/return_target/target_time；真实 LAP 核对乙丑/卯/亥应用后的
  “显式 乙丑年 · 卯月 · 亥时”、逐项错误与四柱用时优先；输入面板截图
  重拍，其余 4 张七政截图逐像素不变。来源：
  `app/src/chart_input.*`、`app/src/shell.*`、`app/src/main.cpp`、
  `app/tests/app_test.cpp`；不新增外部数据或依赖；决定见
  [ADR-0086](docs/adr/0086-app-input-hour-branch.md)、`docs/APP.md`、
  `docs/LAP.md` 与 `README.md`。
- **应用输入面板直接输入年柱/月支（2026-12-26，已实现）**：时间/地点
  面板原为七个文本字段、540×610；本轮在“四柱用时”后新增“显式年柱”
  “月支”两个字段，面板增高为 540×672，Tab 顺序为
  time/local_time/year_pillar/month_branch/latitude/longitude/flow_age/
  return_target/target_time。四柱用时留空时，年柱接受有效六十甲子
  （中文或拼音），月支接受十二支（中文或拼音），空值沿用当前显式
  年/月柱；四柱用时非空时忽略这两个字段。`parse_chart_input` 增加
  `year_pillar`/`month_branch` 可选结果，错误显示“年柱格式无效”“年柱
  无效：天干地支阴阳不配”“月支格式无效”，保持面板且不改已提交值。
  `qizheng.app` 解析与面板测试扩为九字段并覆盖中文/拼音、错误与四柱
  用时优先；LAP 增加 `input.year_pillar`/`input.month_branch` 节点与
  `state.input_focus` 焦点值，真实 LAP 核对 Tab 顺序、乙丑/卯应用后的
  “显式 乙丑年 · 卯月 · 戌时”、错误提示与四柱优先；重拍九字段输入
  面板截图，其余 4 张七政截图逐像素不变。来源：
  `app/src/chart_input.*`、`app/src/shell.*`、`app/src/main.cpp`、
  `app/tests/app_test.cpp`；不新增外部数据或依赖，复用现有
  `qizheng::sixty_cycle_index` 与干支名称；决定见
  [ADR-0085](docs/adr/0085-app-input-year-pillar-month-branch.md)、
  `docs/APP.md`、`docs/LAP.md` 与 `README.md`。
- **七政星格规则第七批（2026-12-26，已实现）**：在 79 条基础上新增
  5 条：#26 土罗相会（土、罗同在辰宫）、#87 水润金明（水、金同在辰宫）、
  #101 火月同宵（夜生，命宫在子或丑，火、月同在命宫）、#102 火烧牛角
  （火在酉宫胃宿）、#133 金水相涵（金、水同宫）。土罗相会/水润金明/
  火烧牛角按公开讲义与原文；火月同宵按《古今图书集成》“夜生人立命在
  子丑二宫者，遇此二星在命方是”取夜生、命宫与同宫条件；金水相涵取
  金水同宫，冬生只作强弱提示。分类为吉 37、忌 30、未分 17，共 84 条；
  剩余 60 个命名条目与 7 组参数化条目。`qizheng.chart` 名称数组扩为
  84、吉数组扩为 37，命盘用例扩为 72 条，另 12 条上下文用例（含新增
  火月同宵的夜生、命宫与同宫校验）；分类、顺序与总数核验通过。示例盘
  金水同在卯宫，新增“金水相涵”，命中由 11 增至 12，吉忌序列末尾
  追加“吉”；重拍默认、流年虚岁与盘种菜单 3 张截图，四柱与输入面板
  逐像素不变。来源：`src/star_pattern.cpp`、`tests/chart_test.cpp`、
  `app/src/view_model.cpp`、`app/src/wheel.cpp`、
  `app/tests/app_test.cpp`；公开讲义与《古今图书集成》用于核对条件；
  决定见 [ADR-0084](docs/adr/0084-qizheng-star-patterns-seventh-batch.md)、
  `docs/STAR_PATTERNS.md`、`docs/APP.md`、`docs/LAP.md` 与
  `docs/GOODSTAR-DATA.md`。
- **七政星格规则第六批（2026-12-26，已实现）**：在 74 条基础上新增
  5 条：#20 土埋双女（命宫在巳、土在巳宫）、#49 日北月南（日在亥子丑、
  月在巳午未）、#61 日西月东（日在申酉戌、月在寅卯辰）、#73 木打宝瓶
  （命宫在子、木在子宫）、#86 水泛白羊（命宫在戌、水在戌宫，躔娄最紧）。
  土埋双女/木打宝瓶/水泛白羊按《殿駕五星碧玉真經》“非坐命宫则毋论”
  取命宫同宫；木打宝瓶另有《壁奥经》“身命在子宫，又逢木星”异说，
  本轮只取命宫；日北月南/日西月东分别与既有日南月北/日东月西相反，
  按《日月忌格》归忌。分类扩为吉 34、忌 30、未分 15，共 79 条；
  剩余 65 个命名条目与 7 组参数化条目。`qizheng.chart` 名称数组扩为
  79、忌数组扩为 30，命盘用例扩为 68 条（另 11 条上下文用例）；
  分类、顺序与总数核验通过。示例盘命宫申、太阳在卯，五条均不命中，
  仍为 11 个星格名且吉忌序列不变，重拍 5 张七政截图后逐字节相同。
  来源：`src/star_pattern.cpp`、`tests/chart_test.cpp`、
  `app/src/view_model.cpp`、`app/src/wheel.cpp`、`app/tests/app_test.cpp`；
  原文据 GoodStar `styles.json` 的《殿駕五星碧玉真經》《壁奥经》
  《日月忌格》与《十二宫安命论》；决定见
  [ADR-0083](docs/adr/0083-qizheng-star-patterns-sixth-batch.md)、
  `docs/STAR_PATTERNS.md`、`docs/APP.md`、`docs/LAP.md` 与
  `docs/GOODSTAR-DATA.md`。
- **七政星格规则第五批（2026-12-26，已实现）**：在 70 条基础上新增
  4 条：#29 土金坚实（非秋冬月，土、金同宫）、#75 木火文明（冬春月，
  木、火同宫）、#96 火土高强（非夏月，火、土同宫）、#97 火孛共战
  （火、孛同宫）。土金/木火/火土按公开讲义“土星与金星同宫”“木火二者
  同宫”“火星与土星同宫”及原文季节条件判定，需显式
  `StarPatternContext::month_branch`；火孛按《星学大成》“火孛同宫主
  虎狼伤”与改例“火近孛”取同宫。分类按来源篇名扩为吉 34、忌 28、
  未分 12，共 74 条；剩余 70 个命名条目与 7 组参数化条目。为让中立
  命盘不误命中，将月孛从子移到丑；`qizheng.chart` 名称与分类数组扩为
  74/34/28，去重用例 63 条，另 8 条上下文用例与新增 3 条月令同宫用例；
  `qizheng.app` 用同一上下文动态对照。示例盘太阳、太阴、水、金、火、
  孛同在卯，新增“火孛共战”，命中由 10 增至 11，顺序为土在木宫、
  孛犯太阳、日陷奴宫、月躔日宿、水乘火位、水火相刑、火孛共战、
  火罗犯日、火金交战、荧惑居垣、金乘火位，`state.star_pattern_natures`
  为“忌、忌、忌、忌、忌、忌、忌、忌、忌、吉、忌”。重拍默认、流年
  虚岁与盘种菜单 3 张截图，四柱与输入面板逐像素不变。来源：
  `src/star_pattern.cpp`、`tests/chart_test.cpp`、`app/src/view_model.cpp`、
  `app/src/wheel.cpp`、`app/tests/app_test.cpp`；同宫口径参考
  [七政四余天星择日教材](http://www.360doc.com/content/12/0905/22/9742713_234525646.shtml)
  与 [七政四余天星择日讲义](http://www.360doc.com/content/20/0826/19/52669257_932351392.shtml)；
  决定见 [ADR-0082](docs/adr/0082-qizheng-star-patterns-fifth-batch.md)、
  `docs/STAR_PATTERNS.md`、`docs/APP.md`、`docs/LAP.md` 与
  `docs/GOODSTAR-DATA.md`。
- **七政圆心起限行显示小限（2026-12-26，已实现）**：Java 的
  `center_tip` 在 `show_now` 时通过 `getSmallLimit(current_age, ":")`
  给出小限；当前应用此前只在左栏命身块显示“起限 X 岁 · 小限 宫支”，
  圆心仍为命宫/身宫/起限/大限/流年五行。本轮在
  `draw_center_text` 的流年分支把 `view.flow_small_limit` 以“ · ”
  追加到 `view.limit_age`，该行改用 9.2 号 caption，仍保持五行与既有
  位置（`cy-36/-18/0/+18/+36`）；未选流年与 `flow_small_limit` 为空时
  圆心不变。左栏小限文本、`state.flow_small_limit`、大限/流年高亮、
  输入面板与领域公式均不变；真实 LAP 核对圆心“起限 15 岁 · 小限 午”，
  重拍流年虚岁截图，其余 4 张七政截图逐像素不变。仍不按当前日期推算
  年龄，不实现月限/飞限/童限。来源：`app/src/wheel.cpp`；
  决定见 [ADR-0081](docs/adr/0081-qizheng-center-small-limit.md)、
  `docs/APP.md`、`docs/LAP.md`、`docs/LIMITS.md` 与
  `docs/JAVA-RENDERING.md`。
- **七政星格补入身居闲极（2026-12-26，已实现）**：GoodStar
  `styles.json` 的 #126 `身居閑極`（来源《張果星宗五·身命合格》）
  另有异文“身居兄弟”，而《古今图书集成·艺术典》兄弟宫条明确
  “闲极宫，即兄弟宫也，自立命宫第三宫是也”
  （[识典古籍](https://www.shidianguji.com/mid-page/7597555537065377819)）。
  本轮把它与既有 #125 身居福地统一为按
  `house_of(Chart::self.palace, Chart::life.palace)` 判定：
  身宫落兄弟宫即命中，摘要“身宫在兄弟宫（闲极宫）”，来源篇名
  “身命合格”故归吉。插在 #125 与 #127 之间；当前共 70 条
  （吉 31、忌 27、未分 12），剩余 74 个命名条目与 7 组参数化条目。
  `qizheng.chart` 名称与分类数组扩为 70/31/27，去重规则用例扩为
  62 条；新增身居闲极最小命盘；`qizheng.app` 动态对照；无命中文案
  改为“首批 70 条规则”。示例盘自身宫在卯、命宫申，身宫落奴仆宫，
  不新增命中，仍为 10 条与同一吉忌序列；重拍 5 张七政截图后与上一轮
  逐字节相同，流年 12/7 神煞状态也不变。来源：
  `src/star_pattern.cpp`、`tests/chart_test.cpp`、
  `app/src/view_model.cpp`、`app/src/wheel.cpp`、
  `app/tests/app_test.cpp`；决定见
  [ADR-0080](docs/adr/0080-qizheng-star-patterns-self-idle.md)、
  `docs/STAR_PATTERNS.md`、`docs/APP.md` 与 `docs/GOODSTAR-DATA.md`。
- **七政星格规则第四批（2026-12-26，已实现）**：在 60 条基础上再编码
  9 条明确规则：#18 土号太常（土在丑宫）；#25 土水相激、#71 木土相克、
  #90 水火相刑、#105 火金交战（两星同宫）；#31 天地开明（水申木亥、
  命在申亥、罗计分居子午）；#41 山泽通气（木寅金酉、命在酉寅）；
  #110 玉女嫦娥（水躔轸、月躔张、命度在箕）；#121 虎啸猿吟（木躔尾、
  火躔觜、命宫在亥或巳）。成对同宫四条按公开讲义与原文“剋/战”口径；
  天地开明要求罗计在子午任一顺序。木打宝瓶、水泛白羊因原文对命宫
  条件有异说、宿度也有“娄胃度”等附加口径，本轮不纳入。分类随
  GoodStar 来源篇名扩为吉 30、忌 27、未分 12，共 69 条；剩余 75 个
  命名条目与 7 组参数化条目。为让测试中立命盘不误命中，把太白从子
  移到巳、镇星从午移到辰；测试名称与分类数组扩为 69/30/27，九条各
  建最小命盘；`qizheng.app` 用相同上下文动态对照。示例盘太阳、太阴、
  水、金、火、孛同在卯，新增“水火相刑”“火金交战”，命中由 8 增至
  10，星格顺序为土在木宫、孛犯太阳、日陷奴宫、月躔日宿、水乘火位、
  水火相刑、火罗犯日、火金交战、荧惑居垣、金乘火位，`state.star_pattern_natures`
  为“忌、忌、忌、忌、忌、忌、忌、忌、吉、忌”。重拍默认、流年虚岁与
  盘种菜单 3 张截图（核对 10 个星格名与左栏两行摘要），四柱与输入面板
  逐像素不变。来源：`src/star_pattern.cpp`、`tests/chart_test.cpp`、
  `app/src/view_model.cpp`、`app/src/wheel.cpp`、`app/tests/app_test.cpp`；
  决定见 [ADR-0079](docs/adr/0079-qizheng-star-patterns-fourth-batch.md)、
  `docs/STAR_PATTERNS.md`、`docs/APP.md`、`docs/LAP.md` 与
  `docs/GOODSTAR-DATA.md`。
- **七政流年驾后七神煞（2026-12-26，已实现）**：Java 七政有
  birth/now 双环及 `now_master_display_list` 36 项；ADR-0073 明确不照搬
  其 `.prop` 显示名单，因此本轮改从公开典籍取“驾后”口径。《星学大成》
  卷三“总论驾后神煞歌”（[维基文库](https://zh.wikisource.org/wiki/%E6%98%9F%E5%AD%B8%E5%A4%A7%E6%88%90_%28%E5%9B%9B%E5%BA%AB%E5%85%A8%E6%9B%B8%E6%9C%AC%29/%E5%8D%B703)
  列出“子年红鸾卯为首……血刃浮沉及解神……天哭……披头”七项：红鸾、
  天喜、血刃、浮沉、解神、天哭、披头；五鬼与驾前官符同义，当前十二项
  已含官符，本轮不重复加入。七项在 GoodStar `shensha.json` 中分别为
  `hongluan`、`tianxi`、`xueren`、`chenfu`、`jieshen`、`tianku`、`pitou`，
  均为年支表且每项恰落一宫。视图新增
  `flow_after_shensha_labels`（按宫支归组），与既有
  `flow_shensha_labels`（驾前十二）在盘圈流年环合并显示；同宫多标签
  沿宫弧单行等距排布，7.6–6.0 自适应字号，环带仍为
  `0.865–0.895R`。流年 15 岁（戊寅）为丑红鸾、寅披头、辰天哭、
  未天喜、申血刃/浮沉/解神；`qizheng.app` 核对甲子/戊寅两年的
  宫支数组，真实 LAP 核对 `state.flow_after_shensha`；重拍流年虚岁
  截图（流年环共 19 项），其余 4 张七政截图逐像素不变。未实现：Java
  的 66/36 完整显示名单、按实际当前日期/时辰驱动的 now 环；不复制
  其 `.prop` 表。来源：`app/src/view_model.*`、`app/src/wheel.cpp`、
  `app/src/page.cpp`、`app/src/main.cpp`、`app/tests/app_test.cpp`；
  决定见 [ADR-0078](docs/adr/0078-qizheng-flow-after-shensha.md)、
  `docs/SHENSHA.md`、`docs/APP.md`、`docs/LAP.md` 与
  `docs/JAVA-RENDERING.md`。
- **七政星格规则第三批与判定上下文（2026-12-26，已实现）**：GoodStar
  `styles.json` 中五星合格与政余忌格多用生月、昼夜，但原仓库此前只按
  `Chart` 已有宫支/宿度判定。本轮不引入农历换算或天文日出日落，而是
  新增公共 `StarPatternContext{std::optional<EarthlyBranch> month_branch,
  std::optional<bool> day_birth}` 与 `star_patterns(chart, context)`；
  原有单参数重载以空上下文调用，缺失条件的条目不命中，已有调用不变。
  新增 8 条（按 GoodStar 编号插在既有规则之间）：#12 勾陈镇殿（辰戌丑未
  月，土与日同宫）、#28 土计掩月（夜生，月与土或计同宫）、#78 木蔽阳光
  （昼生，日与木或炁同宫）、#80 朱雀衔符（巳午月，火与日同宫）、#104
  火罗犯日（昼生，日与火或罗同宫）、#109 玄武持旗（亥子月，水与日同宫）、
  #112 白虎从驾（申酉月，金与日同宫）、#142 青龙扶砚（寅卯月，木与日
  同宫）；“木/炁”“火/罗”“土/计”按组内任一星与日/月同宫判定，同一条目
  不重复记录。分类随之扩为吉 28、忌 23、未分 9，共 60 条；剩余 84 个
  命名条目与 7 组参数化条目未实现。应用视图模型调用
  `star_patterns(view.chart, StarPatternContext{rule_input.month_branch,
  day_birth})`，月支取当前四柱/节气月支或显式规则输入，不换算农历月；
  昼夜取已提交的“昼生/夜生”，不由地点/升落推算。示例盘太阳与火星同在
  卯宫，新增“火罗犯日”，命中由 7 增至 8，`state.star_pattern_natures`
  为“忌、忌、忌、忌、忌、忌、吉、忌”。`qizheng.chart` 扩展 60 条名称与
  nature 对照，并新增月支匹配/不匹配、昼夜匹配/反向、缺失上下文与
  组内任一同宫的最小命盘验证；`qizheng.app` 与领域一样带上下文对照。
  无命中文案改为“首批 60 条规则”；重拍全部 5 张七政截图，默认、流年虚岁
  与盘种菜单随 8 个星格名更新，四柱与输入面板逐像素不变；核对 8 个星格
  名绕排不重叠。来源：`include/qizheng/star_pattern.hpp`、
  `src/star_pattern.cpp`、`tests/chart_test.cpp`、`app/src/view_model.cpp`、
  `app/src/wheel.cpp`、`app/tests/app_test.cpp`；决定见
  [ADR-0077](docs/adr/0077-qizheng-star-patterns-third-batch.md)、
  `docs/STAR_PATTERNS.md`、`docs/APP.md`、`docs/LAP.md` 与
  `docs/GOODSTAR-DATA.md`。
- **应用西洋比较盘（2026-12-26，已实现）**：Java 的西洋菜单在太阳弧角
  之后列出比较盘（`ChartMode.COMPARISON_MODE`），输入为两张盘；本项目
  不复制其 `.prop` 名称或代码，按“两张本命盘独立比较”独立设计页面。
  新增 `WesternComparisonViewModel`（两个 `WesternViewModel`、四行
  `rows`、页脚）与 `make_western_comparison_view_model`：分别调用
  `make_western_view_model` 建两张本命视图，不计算跨盘相位、互落宫位或
  组合中点；`rows` 为第一盘时间、第一盘角度、第二盘时间、第二盘角度，
  时间含 UT1 民用时与地点，角度含上升/中天与宫制。`ChartKind` 追加
  `WesternComparison`（标签“比较盘”，LAP/CLI `comparison`，菜单第 10
  项），新增 `draw_western_comparison_page`：1640×900 左右并排两张
  完整本命轮盘（中心 x=420/1230、y=330、半径 235，内部比例 235/372），
  各显示自己的宫位、星体、福点与盘内相位；轮盘下各列本盘 UT1/地点、
  上升/中天/宫制、十曜表（曜/星座度数/宫位/速度）、本盘 TDB/UT1/TT、
  盘内相位条数；页脚为两盘共用星历/时间来源。LAP 新增
  `chart_menu.comparison`、`state.comparison`，第二盘提交/清空或第一盘
  提交会重建比较盘；`qizheng.app` 核对两盘数据与本命视图一致、四行
  摘要、非法第二盘及第十项菜单；真实 LAP 核对十项菜单切换、两盘摘要、
  第二盘 2011-06-01 更新与清空跟随第一盘。不显示跨盘相位、互落宫位、组合
  合成、宫头数字表或城市名，不新增比较盘领域 API；关系盘/组合盘/太阳弧
  页面不变。来源：`app/src/western_view_model.*`、
  `app/src/western_page.*`、`app/src/shell.*`、`app/src/main.cpp`、
  `app/tests/app_test.cpp`；决定见
  [ADR-0076](docs/adr/0076-app-western-comparison-chart.md)、
  `docs/WESTERN.md`、`docs/APP.md` 与 `docs/LAP.md`。
- **七政星格吉忌分类与着色（2026-12-26，已实现）**：GoodStar
  `styles.json` 的每个星格带来源篇名；按篇名含“合格”归吉、含“忌格/
  愚格”归忌，既无也不推断的保留未分类。ADR-0075 当时 52 条中吉 23 条、忌 20 条、
  未分 9 条（土好宝瓶、木孛符印、木罗会合、水临双女、水清宝瓶、泉枯
  牛壑、火土会牛、火旺南离、金骑人马）。领域新增
  `StarPatternNature{Auspicious, Inauspicious, Unclassified}`、
  `StarPatternMatch::nature` 与 `star_pattern_nature_name`；`add` 时按
  名称查表归类，不改变规则条件与命中顺序。应用 `ChartViewModel` 新增
  `star_pattern_natures`（与 `star_pattern_names` 对齐）；星格环用主题
  wood/danger/正文色显示吉/忌/未分，左栏两行摘要中的命中名逐段着色，
  说明区新增第三行“星格按来源篇名着色：绿=吉、红=忌、正文=未分。”；
  LAP 新增 `state.star_pattern_natures`（示例盘为
  “忌、忌、忌、忌、忌、吉、忌”）。`qizheng.chart` 的中立盘仍无命中，
  52 条规则最小命盘均核对 nature；`qizheng.app` 核对
  `star_pattern_natures` 与 `star_patterns` 逐项一致；真实 LAP 核对
  7 个命中名及分类，并重拍全部 5 张七政截图（颜色与三行说明）。
  未实现：仍不计算强弱/轻重/权重、详细吉凶或与化曜/神煞/大限的组合；
  未分类 9 条不推断吉凶；当时其余 92 条与 7 组参数化条目仍未实现。来源：
  `include/qizheng/star_pattern.hpp`、`src/star_pattern.cpp`、
  `tests/chart_test.cpp`、`app/src/view_model.*`、`app/src/wheel.cpp`、
  `app/src/page.cpp`、`app/src/main.cpp`、`app/tests/app_test.cpp`；
  决定见
  [ADR-0075](docs/adr/0075-qizheng-star-pattern-nature-colors.md)、
  `docs/STAR_PATTERNS.md`、`docs/APP.md`、`docs/LAP.md` 与
  `docs/JAVA-RENDERING.md`。
- **七政星格规则第二批（2026-12-26，已实现）**：GoodStar `styles.json`
  共 144 个命名星格、7 组参数化条目；此前只实现首批 38 条。本轮按
  “原典条件明确、仅依赖现有 `Chart` 字段”再编码 14 条：#9 出干入巽
  （罗亥计巳）、#35 孛犯太阳（孛与日同宫）、#46 日东月西（日寅卯辰、
  月申酉戌）、#50 日南月北（日巳午未、月亥子丑）、#83 水土朝北（水土
  同子）、#84 水土相会（水土同申）、#93 泉枯牛壑（水金同丑）、#108
  炁日同宫（炁与日同宫）、#116 罗犯太阳（罗与日同宫）、#117 罗计中分
  （罗午计子）、#123 计犯太阳（计与日同宫）、#125 身居福地（身宫在
  福德宫）、#143 风雷相博（水卯火巳命辰）、#144 风雷鼓舞（水巳火卯
  命辰）；当时共 52 条，剩余 92 条命名条目与 7 组参数化条目未实现。
  “四余侵阳”原文按四余与日同宫判定并在规则摘要中写明，不含容许度。
  `qizheng.chart` 的中立盘为避免新规则误命中把太阳从子宫移到酉宫，
  核对中立盘无命中、52 条各建最小命盘命中、顺序、规则非空，并保留
  七政缺一/四余同宫反例。示例命盘新增“孛犯太阳”，命中由 6 条增至
  7 条；无命中文案改为“首批 52 条规则”；`qizheng.app` 与 `star_patterns`
  动态对照仍通过。重拍七政 5 张截图：默认、流年虚岁、盘种菜单更新
  （7 个星格名绕排与左栏摘要），四柱与输入面板截图逐像素不变（该模式
  命盘未命中新规则）。来源：`src/star_pattern.cpp`、
  `include/qizheng/star_pattern.hpp`、`tests/chart_test.cpp`、
  `app/src/view_model.cpp`、`app/src/wheel.cpp`、
  `app/tests/app_test.cpp`；决定见
  [ADR-0074](docs/adr/0074-qizheng-star-patterns-second-batch.md)、
  `docs/STAR_PATTERNS.md`、`docs/APP.md` 与 `docs/GOODSTAR-DATA.md`。
- **七政流年十二神煞环（2026-12-26，已实现）**：Java 七政有
  birth/now 双神煞环，`.prop` 以 `birth_master_display_list` 与
  `now_master_display_list` 分别列出约 66/36 项；按约束不复制这些
  显示名单。GoodStar `shensha.json` 有 99 表，其中绝大多数为
  `yearBranch`/`yearStem`，另有 `monthBranch`、`sixtyCycle` 与
  `monthBranchHourBranch`。本轮从公开年支神煞表独立选十二项：
  `taisui` 太岁、`taiyang` 太阳、`sangmen` 丧门、`taiyin` 太阴、
  `guanfu` 官符、`sifu` 死符、`suipo` 岁破、`longde` 龙德、
  `baihu` 白虎、`tiande` 天德、`diaoke` 吊客、`bingfu` 病符；逐宫
  验证十二项恰各落一宫。第十位按 GoodStar 取天德，部分流派作福德，
  在文档注明。视图 `flow_shensha_labels` 仅在流年虚岁有效时，以流年
  干支与本命月支、时支调用 `shensha()`，只取十二项；缺失、落宫数
  不为 1 或同宫重复时视图构造失败。盘圈几何：未选流年保持星格带
  `0.775–0.875R`（标签半径 `0.825R`）与大限环 `0.875–0.945R`；选中
  流年时星格带收窄为 `0.775–0.865R`（标签 `0.820R`），新增流年
  神煞环 `0.865–0.895R`，大限环 `0.900–0.945R`（标签 `0.915R`）；
  环上按宫支中心以强调色显示一项，内/外缘与宫支分界画出。左栏说明
  在选中流年时改为“选流年时另显十二神煞”，未选时原文案不变。LAP
  新增 `state.flow_shensha`，按子至亥输出“神煞名 宫支 · …”；清空
  或改变时支后为空。`qizheng.app` 核对未选流年时全空，流年 1 岁
  （甲子）子太岁…亥病符，流年 15 岁（戊寅）子吊客…亥天德；真实
  LAP 核对 15 岁状态及清空/时支变化；重拍七政 5 张截图，仅流年虚岁
  图变化（星格环、流年环与大限环不压字，左栏新说明不溢出）。尚未
  实现：Java 完整 66/36 名单、按当前日期/农历日期的第二条 99 表环、
  流年星体位置与日月神煞。来源：`app/src/view_model.*`、
  `app/src/wheel.cpp`、`app/src/page.cpp`、`app/src/main.cpp`、
  `app/tests/app_test.cpp`；决定见
  [ADR-0073](docs/adr/0073-qizheng-flow-year-shensha-ring.md)、
  `docs/APP.md`、`docs/LAP.md`、`docs/SHENSHA.md` 与
  `docs/JAVA-RENDERING.md`。
- **七政小限（2026-12-26，已实现）**：Java 在流年资料与中心提示用
  `ChartData.getSmallLimit` / `getMonthLimit` 给出小限/月限；小限公式为
  `zodiac(normalize(life_sign_pos + (cur_age - 1) * 30°))`，
  `Calculate.getZodiac` 按每 30° 取宫，`zodiac` 宫支顺序为
  戌、酉、申、未、午、巳、辰、卯、寅、丑、子、亥，即黄经每岁加 30°。
  本仓库新增
  `std::optional<EarthlyBranch> small_limit_palace(EarthlyBranch, int)`：
  以命宫为 1 岁，宫支枚举序号每岁减一（本仓库枚举序号与黄经方向相反），
  按 12 取模；命宫申时 1 岁申、2 岁未、3 岁午、13 岁回到申，无效命宫
  或 `age < 1` 返回空值。小限宫序与大限（命宫→相貌→福德……）不同，
  因此不复用 `limit_ranges`，也不改大限数据。应用新增
  `flow_small_limit`（仅流年虚岁有效时非空），左栏“命身”块末行改为
  “起限 X 岁 · 小限 宫支”（示例盘 15 岁为“起限 15 岁 · 小限 午”），
  LAP 新增 `state.flow_small_limit`（示例 15 岁为“小限 午”，清空或
  改变时支后为空）；圆心五行、大限环段/年格高亮与其他页面均不变；
  不按当前日期自动取年龄，
  未实现月限、飞限、童限与小限独立环/点。`qizheng.limit` 核对命宫申
  1–4 岁、13 岁回命宫、age 0/无效命宫；`qizheng.app` 核对未选流年时
  为空及 1/15/25/95/96/100 岁为申/午/申/戌/酉/巳，并核对大限宫断言；
  真实 LAP 核对流年 15 岁、清空、时支变化与面板预填；重拍 5 张七政截图，
  仅流年虚岁图变化（左栏“小限 午”不溢出）。来源：
  `include/qizheng/limit.hpp`、`src/limit.cpp`、`tests/limit_test.cpp`、
  `app/src/view_model.*`、`app/src/page.cpp`、`app/tests/app_test.cpp`；
  决定见 [ADR-0072](docs/adr/0072-qizheng-small-limit.md)、`docs/LIMITS.md`、
  `docs/APP.md` 与 `docs/JAVA-RENDERING.md`；Java 仅查阅行为，不复制
  代码或属性表。
- **西洋占星扩展（2026-12-25，已规划）**：Java 版 `ChartMode` 的顶级
  盘种是七政四余、恒星、选择盘与西洋占星；西洋占星内部再分本命、太阳/
  太阴返照、关系、组合、流年、主限/次限、太阳弧角和比较。Java 默认宫制
  是 Placidus（`moira_s.prop` 的 `house_system_index=0`），依赖
  Swiss Ephemeris，并含凯龙、谷神等小行星；本仓库不照搬。libliui 的
  `MenuBar`/`Menu`/`MenuButton` 与 `hit_menu` 可做 Java 式盘种菜单，Xun
  也支持 tabs/segmented 交互。现有 qizheng `Body`/JPL 已包含天王、海王、
  冥王；规划时没有地点、本地恒星时、上升/中天、宫位与相位。结论：先做
  共享地点/恒星时/宫位基础，再做西洋本命盘领域与盘种菜单页面；地点、
  恒星时、上升/中天与宫位、星座/相位/逆行、本命盘领域与盘种菜单现已
  实现（见下三条）；
  来源：
  [Moira](https://github.com/wrz1911/moira-modern) 的 `ChartMode.java`、
  `ModeDialog.java`、`moira_s.prop`，[libliui](https://github.com/wrz1911/libliui)
  的 `ui/menu.hpp`、`xun.hpp`，以及本仓库 `include/qizheng/astro.hpp`、
  `src/ephemeris/jpl.cpp`。
- **恒星时与 Placidus 宫位（2026-12-25，已实现）**：GMST 采用 IERS
  Conventions (2010) 第 5 章的 ERA 型多项式，章动沿用 tyme4cpp IAU
  2000B；视恒星时包含 Δψ cos ε 与 Ω、2Ω 主导补充项。Placidus 按每个
  宫头黄道点的半日弧三等分迭代求解，宫头 11/12/2/3 的赤经分别为
  RAMC 加该点半日弧的 1/3、2/3、2/3、1/3，再加 0°、0°、60°、120°；
  整宫制从上升所在星座 0° 起。独立参考：ERFA 2.0.1 的 gmst06/gst06a 与
  obl06+nut00b（误差阈值 1e-6°）；Swiss Ephemeris 2.10.03 的
  houses_ex 用于 J2000、北京、赤道、60°N、悉尼、65°N 的 Placidus
  宫头/上升/中天对照（阈值 1e-4°）；70°N Placidus 返回错误。
  来源：[IERS 表 5.2e](https://iers-conventions.obspm.fr/content/chapter5/additional_info/tab5.2e.txt)、
  [ERFA](https://github.com/liberfa/erfa)、
  [Swiss Ephemeris](https://www.astro.com/swisseph/)（仅开发期对照）。
- **西洋本命盘领域（2026-12-25，已实现）**：十曜使用现有 JPL provider
  的视地心黄经；当时五类主要相位为本项目定义，默认容许度合 8°、六合 6°、
  刑 7°、拱 7°、冲 8°，可由 `AspectOrbs` 显式覆盖，不复制 Moira 的
  `aspects_orb` 配置。速度使用 TDB ±0.5 天中心差分；落宫由相邻宫头的
  前向黄道弧判断。桩 provider 测试覆盖顺序/经度/速度/逆行/星座/宫位/
  相位/错误路径；真实星历位置与天王/海王/冥王已有 Skyfield/DE440s 参照。
  六种次相位与可选容许度由 ADR-0156 追加，默认仍只启用原五项。
- **盘种菜单与西洋本命盘单页（2026-12-25，已实现）**：libliui 的
  `MenuButton` 只有 measure/draw，没有公开点击命中；菜单项使用
  `Menu` 的 `measure_menu`、`menu_item_rect` 与 `hit_menu`。因此外壳
  保存按钮矩形并用几何命中触发菜单；菜单在窗口逻辑像素绘制，盘面仍按
  1640×900 缩放，菜单覆盖在页面上方，点击菜单外或 `Esc` 关闭，切换只改
  `ShellState::kind`。西洋圆盘以上升点在左侧定向，相位线画在 0.40R 内；
  十曜和全部主要相位在右侧两列常显；`--chart-kind`、`--latitude`、
  `--longitude`、`--house-system` 提供启动输入；应用内时间/地点输入
  随后由 ADR-0018 实现。应用测试覆盖十曜视图、22 条相位桩盘、菜单
  状态与命中；真实快照见 [docs/APP.md](docs/APP.md)。来源：
  [libliui](https://github.com/wrz1911/libliui) 的
  `include/libliui/ui/menu*.hpp` 与 `app/src/shell.cpp`。
- **LAP 调试接口（2026-12-25，已实现）**：按用户要求先接入 libliui Agency
  Protocol，以便随后输入面板的调试与端到端测试。只有 `--agency SOCKET`
  才创建 agency host、World、CanvasAgency、16ms UI 线程 tick 与 BGRA8
  `render.snapshot` 提供器。World 投影盘种按钮、菜单项与状态节点；
  `chart.set_kind` 命令与菜单选择共用 `select_chart_kind`；`act`/
  `input.inject` 走窗口公开输入路径。用 `scripts/lap probe/run/call/capture/
  stop` 验证握手、动作、命令、pointer/key 注入与 2430×1320 捕获。依赖
  app-only 的 nlohmann_json、xkbcommon；未启用 AT-SPI 或 time 能力。
  来源：[libliui](https://github.com/wrz1911/libliui) 的
  `docs/AGENCY-PROTOCOL.md`、`examples/lap-starter/` 与公开 agency/canvas 头。
- **应用内时间/地点输入面板（2026-12-25，已实现）**：顶部“时间/地点”
  `Button` 打开固定浮层（初版 540×336；四柱用时接入后 540×424；流年
  虚岁接入后 540×486；返照目标接入后 540×548；流年时刻接入后 540×610），
  使用 libliui `TextField`/
  `TextEdit`、`Segmented` 与 `Button`，不引入自绘文本编辑器；字段由
  已提交输入预填（坐标四位小数）。`chart_input.*` 校验经度/纬度范围与
  时刻格式，空时刻保持当前 TDB/UT1；提交重算 TDB/UT1/TT 并重建七政、
  西洋本命、太阳/太阴返照与流年视图，七政失败整体回退、西洋失败则保留七政
  并显示不可用；面板打开时接管
  Tab/Shift+Tab/回车/Esc，取消/外部点击丢弃草稿。保持单页与不增加显示
  模式；星盘时刻侧不推算时支/年柱/月支，没有时区/DST/真太阳时/城市库。
  后续 ADR-0020 在面板增加“四柱用时（北京时间口径）”文本框；填写后
  驱动年/月/时柱并暂停相关快捷键，清空后派生柱保留为显式输入。后续
  ADR-0026 再增加“流年虚岁”文本框，文本字段变为五个、Tab 循环五个
  字段；后续 ADR-0030 再增加“返照目标时刻”文本框，文本字段变为六个、
  Tab 循环六个字段；后续 ADR-0032 再增加“流年时刻”文本框，文本字段变为
  七个、Tab 循环七个字段；后续 ADR-0034 把第七字段升级为流年/推运共享
  “目标时刻”，面板保持 540×610、七字段。LAP 投影
  `topbar.time_location`、`input.*` 与 `state.input_*`，`act`/文本注入走
  真实窗口路径。来源：libliui 的 `ui/text_edit.hpp`、`ui/text_field.hpp`、
  `ui/segmented.hpp`、`ui/button.hpp` 公共头；[ADR-0018](docs/adr/0018-in-app-time-location-input.md)。
- **四柱与节气月历法层（2026-12-25，已实现）**：先用 tyme4cpp 的
  `SixtyCycleHour`/`LunarHour`/`EightChar` 做领域适配；其节气按北京时间
  （UTC+8），四柱支持子初换日与早晚子时两种日界。决定采用不带时区的
  地方民用时输入、不做真太阳时/时区换算（与同机奇门项目既有口径一致）；
  年柱以立春、月柱以十二节为界，月干用五虎遁，时干用五鼠遁。公开
  `four_pillars` 默认 NextDay，可选 SameDay；范围 2..3000（tyme4cpp 在
  公元 1 年 1 月 1–8 日因太阳年 0 报错），秒以下截断，闰秒拒绝。
  验证用公开命例（毛泽东 1893-12-26 辰时：癸巳甲子丁酉甲辰）、2025
  立春 22:10 与惊蛰 16:07（北京时间）附近的分界，以及独立 JDN 公式
  连续 60 天日柱/午时柱，不用 tyme4cpp 自身作为唯一参考。应用后由
  ADR-0020 通过“四柱用时（北京时间口径）”接入，默认仍显式；此次没有
  修改 tyme4cpp。来源：韶山市政府/北大图书馆书目页、央视网 2025 节气报道、
  [tyme4cpp](https://github.com/wrz1911/tyme4cpp) 回归报告；
  [ADR-0019](docs/adr/0019-four-pillars-and-solar-month.md) 与
  [docs/SIZHU.md](docs/SIZHU.md)。
- **应用接入四柱用时（2026-12-25，已实现）**：面板新增独立的“四柱用时
  （北京时间口径）”字段，星盘 UTC/UT1 时刻保留为另一字段，二者不互相
  换算。四柱用时存在时，年柱/节气月支/时柱驱动活动 `RuleInput` 与
  `ChartRequest`，页头显示完整四柱；四柱模式下 ←/→、[ ]、, . 暂停，
  ↑/↓ 身法仍可用。清空并应用后，派生年/月/时柱作为显式输入保留，快捷
  键恢复；不清空而取消面板则保持原活动状态。不增加 CLI 选项，启动仍
  显式。LAP 投影 `input.local_time`、`state.local_time_text`、
  `state.four_pillars_active`、`state.four_pillars`、`state.rule_subtitle`；
  真实 LAP 验证了填写/应用、星盘时刻独立、按键锁（用 `]`/`Left` 后清空
  摘要不变）、非法日期、清空恢复和四字段 Tab。来源：本仓库 ADR-0018/
  0019、libliui 公共控件与 LAP 路径；[ADR-0020](docs/adr/0020-app-four-pillars-integration.md)。
- **大限起岁（2026-12-25，已实现）**：GoodStar `qizheng-data` 的
  `data/limits.json` 给出 `wholeYears = 11 + floor(命度在命宫里的度数 / 3)`
  与命宫以后各宫年数。关键在读印刷星案时，整数古度取该度正中，即
  `(整数度 + 0.5) × 360/365.2575` 进入量天尺；漏加中点会得到另一组岁数。
  公开示例 `examples/forty_charts.py` 用这个口径在 39 张可读星案中得到
  31 张相符、8 张差一岁。本库已实现 `limit_start`/`limit_years`，见
  ADR-0008 与 LIMITS.md。命度因 30 度移位与宫界宽度差落在宫界外时，
  公开示例只取模，不夹取、不报错；本库复现该可见口径，未擅自定义夹取。
  GoodStar 的 `chinese-astrology-mcp` 只含说明/配置/Skill，排盘服务闭源。
  来源：GoodStar `qizheng-data` v1.0.0（见
  [docs/GOODSTAR-DATA.md](docs/GOODSTAR-DATA.md)）。
- **大限虚岁区间与起岁环（2026-12-25，已实现）**：再查 GoodStar 公开
  星案，`zheng-charts.json` 的 `printed.limits` 从“相貌”起列年龄
  （如第 2 盘相貌 12、福德 22、官禄 33……），`examples/forty_charts.py`
  的 `first_age` 注为离开命宫的年龄并与 `limits[0].age` 比较，确认
  `first_age` 是进入相貌的虚岁而非命宫起点。数据未单列命宫段；本库按
  虚岁自 1 起，定义命宫段 `[1, first_age)`，相貌自 `first_age` 起，
  再加十一段年数；4.5 年段保留 `.5`。新增 `LimitRange`/`limit_ranges`
  与视图起岁文本，圆盘加常显的十二宫起岁环，不标当前大限或流年。
  来源：GoodStar `qizheng-data` v1.0.0 的 `limits.json`、
  `zheng-charts.json` 与 `examples/forty_charts.py`；决定见
  [ADR-0021](docs/adr/0021-major-limit-ranges-and-ring.md) 与
  [docs/LIMITS.md](docs/LIMITS.md)。
- **大限起岁环的虚岁年格（2026-12-25，已实现）**：用 `limit_ranges`
  的十二段在各自宫界内线性映射出虚岁角度；实测命宫段自与上一段
  （财帛）共享的边界起、到与相貌共享的边界止，沿屏幕顺时针递增。
  `limit_ring_age_angle` 验证默认盘年龄 1/15/25/36 与末段终点，并
  增加越界错误。起岁环外缘按整数年龄画年格细刻度（年龄 2 至
  `ceil(末段终点)-1`）；4.5 年段的换宫边界仍由原分段线表示。数字仍
  是各宫起岁标签，位于段中央；年格是显示约定，不是行度、顶度或
  流年星。当时的当前流年选择/高亮未实现，后由 ADR-0026 接入。来源：
  本仓库 `limit_ranges`、
  实际宫界角度与 `qizheng.app` 测试；决定见
  [ADR-0025](docs/adr/0025-major-limit-year-ticks.md) 与
  [docs/LIMITS.md](docs/LIMITS.md)。
- **应用的当前流年虚岁与年格高亮（2026-12-25，已实现）**：输入面板
  增加第五个文本字段“流年虚岁（1 岁起；留空不标）”，面板高 486；
  `parse_chart_input` 用 `std::from_chars` 解析正整数，非法/0 显示
  “流年虚岁无效：请输入正整数”。`make_chart_view_model` 增加
  `flow_age` 参数，按 `limit_ranges` 末段终点校验
  `1..ceil(末段终点)-1`（默认盘 1..100），越界显示“流年虚岁须在 1 至
  N 之间”；成功后推 `flow_year`：活动年柱加虚岁减 1 循环
  （甲子年 1/15/100 → 甲子/戊寅/癸卯）。起岁环以淡色高亮
  `[虚岁, min(虚岁+1, 末段终点))` 年格，画在环线、宫界、刻度和数字
  之前；圆心有四行（命宫/身宫/起限/“流年 年柱 · N 岁”，位置
  -33/-11/+11/+33，末行 9.2）。时支改变（←/→）会清除已应用流年；
  身法、年/月步进不清除；面板提交按新盘校验，失败留面板且不添加
  “排盘失败：”前缀。LAP 增加 `input.flow_age`、`state.flow_age`、
  `state.flow_year`，`state.input_focus` 增加 `flow_age`；真实 LAP
  验证了 15→戊寅、101/0 错误、清空、时支改变清除，快照核对了 15 岁、
  71 岁跨 0°、100 岁半岁高亮与圆心四行。来源：本仓库
  `chart_input.*`、`view_model.*`、`wheel.cpp`、`main.cpp`、
  `shell.*`、`app_test.cpp` 与真实 LAP/Wayland 快照；决定见
  [ADR-0026](docs/adr/0026-app-flow-year-age.md)、`docs/LIMITS.md` 与
  `docs/APP.md`。
- **大限环的当前宫段高亮与圆心大限行（2026-12-25，已实现）**：
  `ChartViewModel` 增加 `flow_limit_house`，按 `limit_ranges` 中
  `start_age <= flow_age < end_age` 取宫名；示例 1/15/25/95/96/100 岁
  分别为命宫/相貌/福德/兄弟/财帛/财帛。起岁环带先以淡蓝色
  （`0xdbe8fb`）高亮该大限宫段，再以淡粉色（`0xf9d9e2`）画年格；
  都画在圆线、宫界、刻度和标签之前。有流年时圆心改为五行：
  命宫/身宫/起限/“大限 宫名”/“流年 年柱 · N 岁”，位置
  -36/-18/0/+18/+36（末两行 9.2）；无流年保持原三行。LAP 增加
  `state.flow_limit_house`，与 `state.flow_age`/`state.flow_year` 同
  清除。真实 LAP 验证 15 岁→相貌、100 岁→财帛，快照核对大限段蓝色、
  年格粉色、五行圆心（15/71/100 岁）。本 ADR 取代 ADR-0026 的四行
  圆心布局；输入、校验、年柱与年格口径不变。来源：本仓库
  `view_model.*`、`wheel.cpp`、`main.cpp`、`app_test.cpp` 与真实
  LAP/Wayland 快照；决定见
  [ADR-0027](docs/adr/0027-current-limit-segment-highlight.md)、
  `docs/LIMITS.md` 与 `docs/APP.md`。
- **应用补齐神煞剩余三规则与左栏紧凑布局（2026-12-25，已实现；后由
  ADR-0053 压缩以容纳星格摘要，ADR-0055 改为盘圈神煞环）**：
  领域新增只读 `shensha_stem_ranges()` 与 `ShenshaStemRange`（`value`、
  `from`/`to` 宿位、`placement`），12 段按数据顺序返回，落宫复用
  `shensha_palaces()`；数据仍来自 `goodstar_shensha.inc`。应用视图增加
  `shensha_long_life[2]`（子至亥分两行、完整阶段名）、`shensha_ge_jiao`
  与 `shensha_stem_ranges[3]`（三行、每行 4 项，形如“壬危6→室4”）。
  左栏重排：主规则值列 x=90；六行紧凑规则 428–500、行高 12（标签
  9.2/值 9.4）；分隔线 501；99 表 9 列×11 行、行高 13、列宽 40、值
  偏移 21、起点 505；宽表行高 13；卦气标题/内容 699/729；说明标题/
  两行 759/789（原四行合并）；页脚 838/846 不变。干神块只显示起止
  宿度，经过两宫仍由 99 表“值 → 落宫”和领域 `placement` 提供。
  `qizheng.shensha` 核对 12 段的干/卦名、起止宿度（古度与 360 度）和
  落宫顺序；`qizheng.app` 核对三组格式化文本与 99 表关键项；真实快照
  核对左栏规则、9×11 网格、卦气、两行说明与页脚无重叠。来源：本仓库
  `shensha.hpp/.cpp`、`shensha_test.cpp`、`view_model.*`、`page.cpp`、
  `app_test.cpp` 与真实 Wayland 快照；决定见
  [ADR-0028](docs/adr/0028-app-remaining-shensha-rules.md)、
  `docs/SHENSHA.md` 与 `docs/APP.md`。
- **西洋返照时刻与 TDB→UT1（2026-12-25，已实现）**：领域新增
  `western::ReturnBody`、`ReturnMoment` 与 `find_return`：只支持太阳/
  太阴视黄经回到本命黄经的最近时刻，目标 ±≤30 天，0.25 天采样并以
  `remainder(黄经−本命黄经,360)` 过零+二分求根；多个候选取离目标最近、
  等距取较早者，无返照/非法值/provider 错误返回错误。时间层新增
  `ut1_jd_from_tdb`：`tt_jd_from_tdb` 后按 UT1 历日年份用 GoodStar ΔT
  迭代 `TT−ΔT`，离线模型、年份 1..3000。桩 provider 覆盖太阳/太阴/
  精确过零/多候选最近/无解/边界/错误；真实 DE440s 验证返照时刻黄经
  回到本命（1e-6°）；`qizheng.time` 核对 TDB→UT1 与 UTC→UT1 一致
  （2e-9 天）。当时应用尚未接入返照盘页面/目标时刻输入/盘种菜单；
  后续 ADR-0030 已接入太阳/太阴返照盘。来源：
  `western.hpp/.cpp`、`time.hpp`、`src/ephemeris/time.cpp`、
  `western_test.cpp`、`chart_jpl_test.cpp`、`time_test.cpp`；决定见
  [ADR-0029](docs/adr/0029-western-return-moments.md) 与
  `docs/WESTERN.md`。
- **应用太阳/太阴返照（2026-12-25，已实现）**：`ChartKind` 增加
  `WesternSolarReturn`/`WesternLunarReturn`，盘种菜单固定四项
  （七政四余、西洋占星、太阳返照、太阴返照），LAP/CLI 标识为
  `solar-return`/`lunar-return`；`chart.set_kind` 与 `--chart-kind`
  使用同一解析。输入面板增加第六字段“返照目标时刻”，用所选 UTC/UT1
  基准；空表示取本命后的下一返照（太阳约 365.24 天、太阴约 27.32 天，
  附近 3 天搜索），非空按目标前后 30 天查找；面板高 548。视图模型
  `make_western_return_view_model` 以当前星盘时刻为本命时刻，复用西洋
  本命盘布局、标题/副标题，并在左栏增加“返照”块（本命/返照/目标
  UT1 民用时、相差三位小数、目标留空说明）；UT1 显示由
  `civil_from_ut1_jd` 反算。无返照或排盘失败时返照页显示不可用说明，
  其他盘种不受影响。桩 provider 与真实 LAP/快照均已验证；`qizheng.time`
  增加 UT1 JD 反算民用时测试。来源：
  `app/src/shell.hpp/.cpp`、`chart_input.hpp/.cpp`、`main.cpp`、
  `western_view_model.hpp/.cpp`、`western_page.cpp`、`time.hpp`、
  `src/ephemeris/time.cpp`、`app_test.cpp`、`time_test.cpp`；决定见
  [ADR-0030](docs/adr/0030-app-western-return-charts.md) 与
  `docs/APP.md`。
- **应用西洋流年双轮盘（2026-12-25，已实现）**：`ChartKind` 增加
  `WesternTransit`，菜单固定六项；`ChartInput*` 增加共享目标时刻字段
  （ADR-0032 初名 `transit_time_text`/`transit_time`，ADR-0034 统一改名为
  `target_time_text`/`target_time`），输入面板高 610、七字段，空值取星盘
  时刻。`make_western_transit_view_model` 用 `build_transit_chart` 生成
  流年十曜表、流年→本命相位与流年信息行；页面以内圈本命、外圈流年、
  中心流年→本命相位、右侧流年表/流年相位呈现；相位表在超过 48 条时
  改三列并压缩行高，零长度自合相不画中心线。LAP 增加
  `chart_menu.transit`、共享目标字段（ADR-0034 后为 `input.target_time`、
  `state.target_time_text` 与焦点 `target_time`）、`state.transit`；真实
  LAP/快照验证。
  来源：`app/src/shell.hpp/.cpp`、`chart_input.hpp/.cpp`、
  `western_view_model.hpp/.cpp`、`western_page.cpp`、`main.cpp`、
  `app_test.cpp`；决定见
  [ADR-0032](docs/adr/0032-app-western-transit-chart.md) 与 `docs/APP.md`。
- **西洋流年叠盘领域（2026-12-25，已实现）**：先核对 Java 版
  `ChartMode` 的盘种顺序与 `TransitDialog` 的流年日期/范围搜索语义：
  `TRANSIT_MODE` 是 dual ring mode 起点，`Transit` 数据对象保存时刻、
  黄经与流年→本命相位索引；仅查阅类型与交互语义，不复制源码/资源。
  本项目新增 `TransitOptions`、`TransitBodyPosition`、`TransitAspect`、
  `TransitChart` 与 `build_transit_chart(provider, natal Chart,
  transit_jd_tdb, options)`：在已建本命盘上叠加流年 TDB 时刻的十曜
  视位置、±0.5 天速度/逆行，落宫仍取本命宫头；流年→本命相位按
  10×10 全部组合同五项规则匹配，默认沿用本命容许度并可由选项覆盖；
  不含流年自身角度/宫位、流年星体间相位与日期范围搜索。桩 provider
  测试覆盖 27 条相位、边界 8° 容许度、自定义/全零容许度、错误路径；
  真实 DE440s 覆盖 40 条相位、太阳→海王刑相、木星逆行与落宫。
  来源：`western.hpp/.cpp`、`western_test.cpp`、`chart_jpl_test.cpp`；
  Java 版语义参考（仅查阅）：
  [ChartMode.java](https://raw.githubusercontent.com/wrz1911/moira-modern/main/src/org/athomeprojects/base/ChartMode.java)、
  [Transit.java](https://raw.githubusercontent.com/wrz1911/moira-modern/main/src/org/athomeprojects/base/Transit.java)、
  [TransitDialog.java](https://raw.githubusercontent.com/wrz1911/moira-modern/main/src/org/athomeprojects/moira/TransitDialog.java)；
  决定见 [ADR-0031](docs/adr/0031-western-transit-domain.md) 与
  `docs/WESTERN.md`。
- **西洋次限推运时间键（2026-12-25，已实现）**：核对 Java 版
  `ChartMode` 的 `SECONDARY_PROGRESSION_MODE`/单轮模式与 `TransitDialog`
  的目标日期/推进率语义，并参考公开 API 文档的“一星历日 = 一回归年、
  推运宫位/角度取推运地点”口径；新增 `SecondaryProgressionOptions`
  （`days_per_year` 默认 1.0、`year_days` 默认 365.2422）、
  `SecondaryProgressionMoment` 与 `secondary_progression_moment`。公式为
  `age_years=(target-natal)/year_days`、
  `progressed=natal+age_years*days_per_year`；目标早于本命、非有限输入、
  非正/非有限选项返回错误；只处理顺行，只做时间键，不生成星盘。桩测试
  覆盖默认/自定义/零岁/半岁/错误；真实 DE440s 在 30 年目标重建推运盘，
  核对推进 TDB、太阳黄经与 provider 一致、太阳相对本命前进约 30°。来源：
  `western.hpp/.cpp`、`western_test.cpp`、`chart_jpl_test.cpp`；决定见
  [ADR-0033](docs/adr/0033-western-secondary-progression.md) 与
  `docs/WESTERN.md`。后续 ADR-0044 增加 `allow_converse` 显式开关，
  支持目标早于本命的逆向次限推运（默认仍拒绝）。
- **应用西洋次限推运单轮盘（2026-12-25，已实现）**：`ChartKind` 增加
  `WesternProgression`，菜单扩为六项（推运，LAP/CLI 标识 `progression`）；
  输入面板第七字段改名为流年/推运共享“目标时刻”
  （`target_time_text`/`target_time`），面板保持 540×610、七字段。
  `make_western_progression_view_model` 用 `secondary_progression_moment`
  求推进 TDB、显式换算 UT1/TT，以本命地点/宫制重建单轮 `Chart`，生成
  `progression_rows`（本命/目标/推运 UT1、年龄、留空说明）；空目标年龄 0，
  目标早于本命返回错误。页面复用西洋单轮布局但左栏标题为“推运盘面”
  “推运十二宫宫头”“推运”，右侧为推运十曜/推运相位；不显示本命内圈、
  本命→推运相位或本命相位表。LAP 增加 `chart_menu.progression`、
  `input.target_time`、`state.target_time_text`、`state.progression` 与
  焦点 `target_time`；真实 LAP/快照验证。来源：
  `app/src/shell.hpp/.cpp`、`chart_input.hpp/.cpp`、
  `western_view_model.hpp/.cpp`、`western_page.cpp`、`main.cpp`、
  `app_test.cpp`；决定见
  [ADR-0034](docs/adr/0034-app-western-progression-chart.md) 与
  `docs/APP.md`。后续 ADR-0044 让应用启用逆向次限推运并调整年龄/不可用
  语义；后续 ADR-0049 把该单轮页扩为本命/推运双轮与推运→本命相位。
- **应用逆向次限推运（2026-12-25，已实现）**：领域
  `SecondaryProgressionOptions::allow_converse` 默认 false 保持既有拒绝；
  为 true 时目标早于本命仍按同一公式得到负 `age_years` 与提前推进 TDB。
  app `make_western_progression_view_model` 增加可选第 4 参数
  `allow_converse=false`，主程序传 true；负年龄行显示如
  “-5.583 年（逆向）”，`state.progression` 仍为已构建推运视图；目标早于
  本命不再使推运不可用，仅不可换算/排盘失败时为空；shell 推运不可用文案
  去掉“不得早于星盘时刻”。`qizheng.western` 核对默认拒绝与
  `allow_converse=true` 的 -30 岁/提前 30 天；`qizheng.app` 核对默认三
  参数拒绝、四参数得到“-30.000 年（逆向）”；真实 LAP 填写 2020-01-01 后
  `state.progression` 为“目标 UT1 2020-01-01 · 推运 UT1 2025-07-26
  14:00:24 · 年龄 -5.583 年（逆向）”，清空恢复默认；重拍顺向/逆向推运页
  截图。来源：`include/qizheng/western.hpp`、`src/western.cpp`、
  `app/src/western_view_model.hpp/.cpp`、`main.cpp`、`shell.cpp`、
  `tests/western_test.cpp`、`app/tests/app_test.cpp`；决定见
  [ADR-0044](docs/adr/0044-western-converse-progression.md) 与
  `docs/WESTERN.md`、`docs/APP.md`。
- **西洋关系盘（合盘）领域（2026-12-25，已实现）**：核对 Java 版
  `ChartMode` 的西洋子盘顺序（本命、替代本命、太阳返照、太阴返照、关系、
  组合、流年、主限、次限推运、太阳弧角、比较）；`RELATIONSHIP`、
  `COMPOSITE`、`COMPARISON` 均是多盘类型，`hasSingleWheelMode()` 只对
  次限推运为真。`RelationshipDialog` 只选择 `composite_method`；
  `ChartData` 中组合盘取双方星体黄经较短弧中点，宫头取中点或按组合中天
  重算；比较盘分别显示两盘名称与各自相位；关系盘是两盘之间的关系。
  仅查阅语义，不复制 GPL 源码/资源。本项目先实现关系盘领域：新增
  `RelationshipOptions`、`RelationshipBodyPosition`、
  `RelationshipAspect`、`RelationshipChart` 与
  `build_relationship_chart(const Chart& base, const Chart& partner,
  options)`；双方十曜按 `kBodyOrder` 复制位置/速度/逆行，`other_house`
  记录落入对方本命宫头的宫位；跨盘相位按 base→partner 的 10×10 组合与
  `AspectOrbs` 规则计算，不重复反向；不调用 provider、不修改双方盘。
  桩测试以伙伴盘整体前移 30° 得到 25 条相位，核对顺序、2°/8° 边界、
  全零容许度 4 条精确相位、互落宫位与错误路径；真实 DE440s 以示例盘与
  10 年后同地点本命盘核对互落宫位与相位顺序。应用关系盘页、第二盘输入
  后由 ADR-0038、ADR-0039 接入；太阳弧角方向领域由 ADR-0047 独立实现
  （随后应用页面由 ADR-0048 接入）；比较盘后由 ADR-0076 接入，主限待后续（组合中点盘
  领域已由 ADR-0036 实现，参考地点宫头法领域已由 ADR-0040 实现）。来源：`western.hpp/.cpp`、
  `western_test.cpp`、`chart_jpl_test.cpp`；Java 版语义参考（仅查阅）：
  [ChartMode.java](https://raw.githubusercontent.com/wrz1911/moira-modern/main/src/org/athomeprojects/base/ChartMode.java)、
  [ChartData.java](https://raw.githubusercontent.com/wrz1911/moira-modern/main/src/org/athomeprojects/base/ChartData.java)、
  [RelationshipDialog.java](https://raw.githubusercontent.com/wrz1911/moira-modern/main/src/org/athomeprojects/moira/RelationshipDialog.java)；
  决定见 [ADR-0035](docs/adr/0035-western-relationship-domain.md) 与
  `docs/WESTERN.md`。
- **西洋组合中点盘领域（2026-12-25，已实现）**：再核对 Java 版
  `ChartData` 的 COMPOSITE 分支：星体取两盘黄经平均，角距大于 180° 时
  减 180°（较短弧中点），合成星体状态为 `SPEED_NORMAL`；组合中天为两盘
  中天的较短弧中点；默认 `composite_method_index == 0` 先按宫序解缠两盘
  宫头，再逐宫平均，并用平均后的第十宫与组合中天是否相差超过 1° 决定
  整体减 180°；另一种方法由组合中天按当时地点重算宫头。仅查阅语义，
  不复制源码/资源。本项目先实现中点宫头法：新增 `CompositeOptions`、
  `CompositeBodyPosition`、`CompositeChart` 与
  `build_composite_chart(const Chart& base, const Chart& partner,
  options)`；星体取较短弧中点（180° 角距取归一化平均），宫头解缠后逐宫
  平均并按合成中天对齐 180°，合成星体宫位按合成宫头，内部相位按
  `kBodyOrder` 两两组合与 `AspectOrbs`；不调用 provider、不计算速度/
  逆行、不实现重算宫头。桩测试（伙伴盘整体前移 30°）核对星体/宫头
  base+15°、6 条相位与首尾、全零 1 条精确刑相、同盘自合成、跨 0° 与
  180° 中点及错误路径；真实 DE440s 以示例盘与 10 年后同地点本命盘核对
  宫位/星座/宫头覆盖/相位边界。应用接入由 ADR-0037 完成（组合盘单轮页 +
  `--partner-*` 启动输入）；第二盘界面输入由 ADR-0038 接入；参考地点宫头法
  由 ADR-0040 实现领域、ADR-0041 接入应用面板。来源：`western.hpp/.cpp`、`western_test.cpp`、
  `chart_jpl_test.cpp`；Java 版语义参考（仅查阅）：
  [ChartMode.java](https://raw.githubusercontent.com/wrz1911/moira-modern/main/src/org/athomeprojects/base/ChartMode.java)、
  [ChartData.java](https://raw.githubusercontent.com/wrz1911/moira-modern/main/src/org/athomeprojects/base/ChartData.java)、
  [RelationshipDialog.java](https://raw.githubusercontent.com/wrz1911/moira-modern/main/src/org/athomeprojects/moira/RelationshipDialog.java)；
  决定见 [ADR-0036](docs/adr/0036-western-composite-domain.md) 与
  `docs/WESTERN.md`。
- **应用西洋组合盘（2026-12-25，已实现）**：`ChartKind` 增加
  `WesternComposite`，菜单扩为七项（组合盘，LAP/CLI 标识 `composite`）；
  第二盘输入走 `--partner-utc`/`--partner-ut1`（互斥）或成对的
  `--partner-jd-tdb`/`--partner-jd-ut1`，坐标由 `--partner-latitude`/
  `--partner-longitude` 覆盖，未给出的时刻/坐标取第一盘，两盘共用宫制
  （第二盘界面输入后由 ADR-0038 接入）。
  `make_western_composite_view_model` 分别建两盘后用
  `build_composite_chart` 合成，借用第一盘的 `ChartRequest` 容器替换星体/
  宫头/角度/相位，星体速度显示“—”、逆行 false；`composite_rows` 为
  第一盘/第二盘/地点一/地点二/说明五行。页面复用单轮布局：标题“组合盘”、
  副标题“组合中点盘 · 宫制”，左栏“组合盘面/组合十二宫宫头/说明/组合”，
  右侧“组合十曜（速度 —）/组合相位”，说明标明中点宫头按合成中天对齐
  180°与不合成速度；页脚列出两盘 TDB/UT1。第一盘面板提交只重建第一盘
  相关视图与组合盘，显式第二盘覆盖保持不变（未覆盖字段随第一盘更新）；
  LAP 增加 `chart_menu.composite` 与 `state.composite`，`qizheng.app` 核对
  七项菜单/点击、组合盘视图五行、合成结果与非法第二盘；真实 LAP 从西洋
  占星经菜单切换、修改第一盘后重建并抓图；七盘种菜单重拍。关系盘应用页
  后由 ADR-0039 接入；参考地点宫头法领域由 ADR-0040 实现、应用由 ADR-0041
  接入。来源：`app/src/shell.hpp/.cpp`、
  `western_view_model.hpp/.cpp`、`western_page.cpp`、`main.cpp`、
  `app_test.cpp`；决定见 [ADR-0037](docs/adr/0037-app-western-composite-chart.md) 与
  `docs/APP.md`。
- **应用第二盘输入面板（2026-12-25，已实现）**：顶部在“时间/地点”右侧
  增加“第二盘”`Button`，打开固定 540×310 浮层：第二盘时刻 + UTC/UT1
  分段、第二盘经纬度、应用/取消；Tab 在三个字段间循环，回车应用、Esc/
  外部点击取消，与盘种菜单及第一盘面板互斥。主程序用 `PartnerSettings`
  保存民用时/时间基准、成对 JD、经纬度覆盖；`build_partner_request(base,
  settings)` 以当前第一盘 + 覆盖值构造第二盘请求：未覆盖的时刻/坐标
  取当前第一盘值（修改第一盘时动态跟随），显式覆盖独立保持，宫制随第一盘。
  第二盘面板提交经 `parse_partner_input` 校验（“第二盘时刻/纬度/经度…”
  错误保持面板），同时重建组合盘与关系盘并更新
  `state.composite`/`state.relationship`；相应页面构建失败时覆盖值仍保存、
  页面显示不可用。第一盘面板提交也会按覆盖值重建第二盘
  与组合盘。留空语义：第二盘时刻留空在非 JD 覆盖时清除时刻覆盖（沿用
  第一盘），坐标留空清除对应覆盖；JD 覆盖时时刻字段为空并标注“JD 覆盖；
  留空保持”，留空应用保持 JD，填写民用时才覆盖；面板暂不提供直接清除
  JD 覆盖为沿用第一盘的按钮。`qizheng.app` 核对 `parse_partner_input`、
  面板预填/焦点/Tab/文本/基准/应用/Esc/外部点击/互斥与 JD 预填；真实
  LAP 覆盖填写、显式保持、清空跟随、第一盘变化跟随、错误保持、Esc 取消、
  JD 覆盖保持与民用时覆盖；重拍菜单、第一盘面板、组合盘与第二盘面板
  截图。来源：`app/src/shell.hpp/.cpp`、`chart_input.hpp/.cpp`、
  `main.cpp`、`app_test.cpp`；决定见
  [ADR-0038](docs/adr/0038-app-partner-input-panel.md)。
- **应用西洋关系盘（2026-12-25，已实现）**：`ChartKind` 增加
  `WesternRelationship`，菜单扩为八项（关系盘，LAP/CLI 标识
  `relationship`，另接受 `synastry` 与中文“合盘”）；新增
  `make_western_relationship_view_model`，以第一盘 `Chart` 为内圈/宫头
  容器，`relationship_bodies` 为第二盘外圈十曜（宫位为落第一盘宫头），
  `relationship_table` 为双方互落对方宫位表（双方星座度数与对方宫位），
  `relationship_aspects`/`relationship_lines` 为第一盘→第二盘跨盘相位，
  `relationship_rows` 为第一盘/第二盘 UT1、地点一/地点二与说明五行；
  页面复用双轮布局：内圈第一盘、外圈第二盘、宫头取第一盘，中心画跨盘
  相位（零长度不画线），左栏“关系盘面/第一盘十二宫宫头/说明/关系”，右侧
  “关系十曜/跨盘相位（N）”（>48 条改三列）；标题“关系盘”、副标题
  “跨盘关系 · 宫制”，页脚两盘 TDB/UT1。第二盘面板与启动参数共用；
  第一盘提交同时重建关系盘，第二盘面板提交同时重建组合盘/关系盘；
  LAP 增加 `chart_menu.relationship` 与 `state.relationship`；`qizheng.app`
  核对关系盘视图与八项菜单/点击，真实 LAP 核对菜单切换、第二盘面板修改
  后两页更新、清空时间后跟随第一盘与快照；八盘种菜单重拍。关系盘
  相位筛选由 ADR-0095 接入；第二盘宫头/升中展示（比较盘后由 ADR-0076
  接入）；
  组合中天重算宫头后由
  ADR-0040 领域、ADR-0041 应用接入。来源：
  `app/src/shell.hpp/.cpp`、`western_view_model.hpp/.cpp`、
  `western_page.cpp`、`main.cpp`、`app_test.cpp`；决定见
  [ADR-0039](docs/adr/0039-app-western-relationship-chart.md) 与
  `docs/APP.md`。
- **西洋组合盘参考地点宫头法（2026-12-25，已实现领域）**：Java 版
  `composite_method` 有 `Midpoint`/`Reference place` 两种；`ChartData`
  以两盘第十宫宫头的较短弧中点为合成中天，`Calculate.computeHousesFromMidHeaven`
  在参考地点上反复调整地方恒星时使第十宫宫头等于合成中天，真黄赤交角
  取第二盘时刻。本项目新增 `CompositeReferencePlace { GeoLocation location;
  HouseSystem house_system = Placidus; }` 与
  `CompositeOptions::reference_place`（空值保持中点法）；由合成中天
  `λ` 与真黄赤交角 `ε` 反推地方恒星时 `atan2(sin λ·cos ε, cos λ)`，再用
  公开 `angles`/`house_cusps` 按参考地点纬度与宫制重算；真黄赤交角取
  `partner.orientation.true_obliquity_deg`，参考地点经度只校验有限；
  参考地点法的 `angles` 是参考地点实际上升与合成中天（整宫制第一宫宫头
  仍取上升星座起点）；星体黄经与内部相位不变，宫位按新宫头。桩测试核对
  中天/上升/宫头与公开函数一致、整宫制、同盘恢复本命角度与宫头，以及
  非法纬度/经度、极区 Placidus、未知宫制、无效真黄赤交角；真实 DE440s
  以香港为参考地点核对两种宫制。默认中点法、应用页面、LAP 与截图均未
  改变；应用输入（方法选择与参考地点）随后由 ADR-0041 接入。来源：
  `include/qizheng/western.hpp`、`src/western.cpp`、`tests/western_test.cpp`、
  `tests/chart_jpl_test.cpp`；Java 版语义参考（仅查阅）：
  [ChartData.java](https://raw.githubusercontent.com/wrz1911/moira-modern/main/src/org/athomeprojects/base/ChartData.java)、
  [Calculate.java](https://raw.githubusercontent.com/wrz1911/moira-modern/main/src/org/athomeprojects/base/Calculate.java)；
  决定见 [ADR-0040](docs/adr/0040-western-composite-reference-place.md) 与
  `docs/WESTERN.md`。
- **应用组合盘参考地点宫头法输入（2026-12-25，已实现）**：顶部在“第二盘”
  右侧新增“参考地点”`Button`（LAP `topbar.composite_reference`），打开
  固定 540×310 的“组合盘宫头”面板：中点/参考地点分段
  （`composite_input.method.*`）、参考地点纬度/经度文本框
  （`composite_input.latitude/.longitude`）、应用/取消；Tab 在两字段间
  循环、回车应用、Esc/外部点击取消，与盘种菜单及第一/第二盘面板互斥。
  `CompositeInputCurrent/Draft/ParsedCompositeInput` 与
  `parse_composite_input` 校验经纬度同时为空或同时给出、范围、参考地点法
  必填；中点法可留空但非空字段仍保存；参考地点是独立第三地点，经度只
  保留语义、不参与宫头；设置独立保存，切换盘种或修改第一/第二盘不丢，
  第一盘宫制变化后按新宫制重建。主程序 `CompositeSettings` 构建
  `CompositeOptions`（参考地点宫制取当前第一盘宫制）；
  `make_western_composite_view_model` 增加可选 `CompositeOptions` 参数，
  参考地点法时视图标记 `composite_reference_place`、填充
  `composite_reference_location_text`；组合盘页副标题为“组合中点盘 ·
  参考地点宫头 · 宫制”、“组合”说明行为“参考地点 22.32°,114.17°”、
  说明第 4 行改为“按参考地点重算；上升/中天取该地点实际值”。提交只重建
  组合盘并更新 `state.composite_house_method`、
  `state.composite_reference_latitude/.longitude` 与 `state.composite`；
  面板错误保持打开，领域失败（极区 Placidus）保存设置并显示不可用。
  `qizheng.app` 核对解析、视图、面板交互/互斥/预填；真实 LAP 验证空参考
  地点报错、香港参考地点应用、第一盘变化后保持、重开预填、非法纬度、
  Esc、第二盘面板替换、切回中点与清空；重拍四按钮顶栏的参考地点面板/
  参考地点组合盘页及其它受影响截图。来源：`app/src/shell.hpp/.cpp`、
  `chart_input.hpp/.cpp`、`western_view_model.hpp/.cpp`、
  `western_page.cpp`、`main.cpp`、`app_test.cpp`；决定见
  [ADR-0041](docs/adr/0041-app-composite-reference-place.md)、
  `docs/APP.md` 与 `docs/LAP.md`。
- **应用关系盘并列两盘宫头与升中（2026-12-25，已实现）**：关系盘视图新增
  `relationship_partner_ascendant`、`relationship_partner_midheaven` 与
  `relationship_partner_houses`（12 项 `WesternRow`），值取自关系视图构建
  时已有的第二盘本命视图（`partner_view`）；其他盘种保持为空。关系盘页
  左上上升/中天改为“一 <第一盘> / 二 <第二盘>”，左栏宫头块改为
  “两盘十二宫宫头”，表头“宫/第一盘/第二盘”，12 行并列两盘宫头，行高
  20.2、起点 232；说明第 3 行改为“内圈第一盘（一），外圈第二盘（二）；
  圆盘宫头取第一盘。”；圆盘与中心相位仍取第一盘宫头，右侧两表与关系块
  不变。LAP 增加 `state.relationship_partner_ascendant`/`midheaven`/
  `partner_houses`（后者为 `1宫 … · … · 12宫 …`），`state.relationship`
  仍只对应“关系”块五行。`qizheng.app` 核对三项与第二盘视图一致；真实
  LAP 核对状态非空、12 段宫头、第二盘修改后两页重建；重拍关系盘截图并
  目检左上并列表头与说明无重叠。来源：`western_view_model.hpp/.cpp`、
  `western_page.cpp`、`main.cpp`、`app_test.cpp`；决定见
  [ADR-0042](docs/adr/0042-app-relationship-partner-cusps.md)、
  `docs/APP.md` 与 `docs/LAP.md`。
- **应用清除第二盘 JD 时刻覆盖（2026-12-25，已实现）**：ADR-0038 留下的
  “JD 覆盖只能被民用时覆盖”边界在本轮关闭。第二盘面板打开时若
  `partner_time_jd_override` 为真，在应用/取消右侧绘制“沿用第一盘时刻”
  按钮（layout `clear_button`，x+244,y+254,140×36；不进入 Tab 循环）；
  说明行提示可填写民用时或点该按钮。点击设置
  `ShellState::partner_clear_jd_requested`，主程序
  `apply_partner_clear_jd` 清除 `PartnerSettings::civil_time`/`jd_tdb`/
  `jd_ut1`、保留经纬度覆盖与面板，重建第二盘请求、组合盘/关系盘并刷新
  `partner_input_current`、`state.composite`/`state.relationship`；清空
  时刻框与错误、隐藏按钮、置 `partner_time_jd_override=false`，之后普通
  空时刻语义恢复。若时刻框有未提交草稿，点击清除会丢弃该草稿。LAP 仅在
  面板打开且 JD 覆盖有效时投影 `partner_input.clear_jd`，点击走同一
  指针/主程序路径。`qizheng.app` 核对按钮请求与面板保持；真实 LAP 以
  `--partner-jd-tdb/-ut1 2457800.5` 与上海经纬度启动（第二盘 UT1
  2017-02-16），验证点击后按钮消失、面板保留、时刻框空、组合盘/关系盘
  第二盘 UT1 变为 2025-08-01 04:00:00、坐标覆盖 31.2304/121.4737 保留；
  再应用仍跟随第一盘；重开无清除按钮；填写民用时覆盖、清空恢复跟随；
  重拍带第三按钮的 JD 覆盖面板截图。来源：`app/src/shell.hpp/.cpp`、
  `main.cpp`、`app_test.cpp`；决定见
  [ADR-0043](docs/adr/0043-app-partner-clear-jd.md)、`docs/APP.md` 与
  `docs/LAP.md`。
- **应用组合盘参考地点预设（2026-12-25，已实现）**：`CompositeInputCurrent`
  增加 `first_location`/`second_location`（当前第一/第二盘生效地点）；
  `fill_composite_input_current` 增加两地点参数，主程序在初始构建、第一盘
  提交、第二盘提交、第二盘 JD 清除与参考地点提交后刷新。组合盘宫头面板
  新增“取第一盘地点”“取第二盘地点”按钮（layout
  `first_preset_button`/`second_preset_button`，x+244/x+384,y+254，
  128×36），`ShellState` 保存打开时捕获的地点与按钮 hover；点击为草稿
  动作：将参考地点文本框写成四位小数、把方法切到 `reference_place`、
  清错并将光标移到末尾，不关闭/不提交，仍需应用或回车；不进入 Tab 循环。
  LAP 增加 `composite_input.preset.first/.second`。`qizheng.app` 核对第一/
  第二预设填入 39.9042/116.4074 与 31.2304/121.4737 并选中参考地点法；
  真实 LAP 验证默认中点法下点击第一预设仅改草稿（提交方法仍 midpoint），
  应用后 `state.composite` 含“参考地点 39.90°,116.41°”；重开点击第二
  预设应用后为 31.23°,121.47°；第二盘经度改为 120.0000 后重开点击第二
  预设，字段更新 120.0000、应用后为 31.23°,120.00°；重拍参考地点面板与
  预设面板截图。来源：`app/src/chart_input.hpp`、`shell.hpp/.cpp`、
  `main.cpp`、`app/tests/app_test.cpp`；决定见
  [ADR-0045](docs/adr/0045-app-composite-reference-presets.md)、
  `docs/APP.md` 与 `docs/LAP.md`。
- **应用关系盘圆盘叠加第二盘宫头（2026-12-25，已实现）**：`WesternViewModel`
  增加 `relationship_partner_cusps_deg`（12 个数值黄经，由第二盘
  `Chart::houses.cusp_longitudes_deg` 复制，其他盘种为零）；关系盘圆盘在第一盘
  浅灰宫头线（`rgb(0xc5ccdd)`、0.9×scale）后、黄道线前叠加第二盘细蓝宫头线
  （`rgb(0x5f93b5)`、0.75×scale），从中心相位圆（0.40R）到黄道内缘
  （双轮 0.90R），不新增第二盘宫数；说明第 3 行改为“内圈第一盘（一），
  外圈第二盘（二）；灰线第一盘宫头，蓝线第二盘宫头。”；`qizheng.app`
  核对字段与第二盘宫头逐项相等（容差 0）；真实关系盘 LAP 与截图核对
  蓝线可见、图例不溢出。来源：`app/src/western_view_model.hpp/.cpp`、
  `western_page.cpp`、`app/tests/app_test.cpp`；决定见
  [ADR-0046](docs/adr/0046-app-relationship-wheel-partner-cusps.md)、
  `docs/APP.md`、`docs/WESTERN.md` 与 `docs/LAP.md`。
- **西洋太阳弧角方向领域（2026-12-25，已实现）**：核对 Java 版
  `ChartMode` 的西洋模式与双轮判定：`PRIMARY_DIRECTION_MODE`、
  `SECONDARY_PROGRESSION_MODE`、`SOLAR_ARC_MODE`、`COMPARISON_MODE`
  同组，只有次限推运是单轮模式；太阳弧角为双轮，内圈本命、外圈方向
  十曜、宫位取本命宫头。`ChartData` 对太阳弧与次限共用压缩率，太阳弧
  等于压缩后目标时刻的太阳视黄经减本命太阳（模 360°），再以该总弧把
  本命十曜沿黄道推进。本项目按公开定义独立实现：新增 `SolarArcOptions`
  （`days_per_year` 默认 1.0、`year_days` 默认 365.2422、`aspect_orbs`）、
  `SolarArcBodyPosition`（方向黄经/星座/本命宫位）、`SolarArcAspect`
  与 `SolarArcChart`（`moment`/`arc_deg`/`bodies`/`aspects`）以及
  `build_solar_arc_chart`；先调用 `secondary_progression_moment` 求推进
  TDB，再由 provider 取推进太阳，方向十曜=本命黄经+太阳弧并按本命宫头
  落宫，相位为方向→本命 10×10 最小误差匹配；不支持逆向太阳弧、方向
  自身速度/宫头/角度、方向星体间相位或日期搜索。桩测试核对 30 年目标
  （年龄 30、推进 TDB、太阳弧 28.5°、方向十曜黄经/星座/宫位、23 条
  相位、方向太阴→本命太阳冲相 179.5°/0.5°、零岁同曜合相、自定义压缩
  与错误路径）；真实 DE440s 在示例盘后 30 年核对推进太阳弧、方向十曜
  黄经/星座/本命宫位与相位非空。来源：`include/qizheng/western.hpp`、
  `src/western.cpp`、`tests/western_test.cpp`、
  `tests/chart_jpl_test.cpp`；决定见
  [ADR-0047](docs/adr/0047-western-solar-arc.md) 与 `docs/WESTERN.md`。
- **应用西洋太阳弧角双轮盘（2026-12-25，已实现）**：`ChartKind` 增加
  `WesternSolarArc`，菜单扩为九项（太阳弧角，LAP/CLI 标识 `solar-arc`，
  LAP 对象 `chart_menu.solar_arc`）；输入面板第七字段改名为“流年/推运/
  太阳弧目标时刻”（共享目标、仍七字段）；新增
  `make_western_solar_arc_view_model`：以本命 `Chart` 为容器并调用
  `build_solar_arc_chart`，`solar_arc_bodies`（方向十曜、速度“—”、
  本命宫位）、`solar_arc_aspects`/`solar_arc_lines`（方向→本命相位）、
  `solar_arc_rows`（本命/目标/推进/年龄/太阳弧及留空说明）；页面双轮
  （内圈本命、外圈方向、宫头/角度按本命），左栏“本命盘面/本命十二宫
  宫头/说明/太阳弧”，右侧“太阳弧十曜/太阳弧相位”，说明给出次限压缩、
  方向=本命+太阳弧且不重算速度；目标留空取星盘时刻（弧 0），目标早于
  本命时该盘不可用；`state.solar_arc` 暴露信息；`qizheng.app` 核对空目标
  弧 0/方向与相位对照领域、显式目标年龄 30/太阳弧 28.5°/本命宫位、速度
  “—”、非法目标失败与九项菜单；真实 LAP 核对 `--chart-kind solar-arc`、
  `chart_menu.solar_arc`、目标 2055-08-01 后 `state.solar_arc` 含推进
  UT1 2025-08-31、年龄 29.999 年与太阳弧 28.841°、早于本命目标不可用、
  清空恢复默认；九项菜单截图与太阳弧页截图已重拍。来源：
  `app/src/shell.hpp/.cpp`、`main.cpp`、`western_view_model.hpp/.cpp`、
  `western_page.cpp`、`app/tests/app_test.cpp`；决定见
  [ADR-0048](docs/adr/0048-app-western-solar-arc-chart.md)、`docs/APP.md`、
  `docs/WESTERN.md` 与 `docs/LAP.md`。
- **应用推运双轮与推运→本命相位（2026-12-25，已实现）**：
  `WesternViewModel` 增加 `progression_natal_bodies`、
  `progression_cross_aspects`、`progression_lines`；推运视图模型先建推运盘
  （保持原次限宫位/角度），再建本命视图，并通过
  `build_relationship_chart(推运盘, 本命盘, natal_request.options.aspect_orbs)`
  复用关系盘 10×10 匹配得到推运→本命跨盘相位（匹配本身不调用星历；
  另建本命视图会再建一次本命盘）。页面改为
  双轮：内圈本命、外圈推运，星座/宫头/上升/中天/宫数仍按推运盘；中心在
  原有推运自身相位线外叠加半透明推运→本命连线；右侧“推运相位”合并列出
  自身与跨盘（标题“自身 N · 跨盘 M”，自身行沿用原格式、跨盘行以“推”
  开头并带“→”，>48 条改三列）；说明第 4-6 行改为“内圈本命，外圈推运；
  宫头/角度按推运时刻”“中心线含推运自身与推运→本命相位”“相位表按自身
  与推运→本命分别标出”。空目标（年龄 0）与逆向目标仍可用；目标早于本命
  的拒绝/逆向行为与不可用边界不变。`qizheng.app` 桩测试核对空目标与 30 年
  目标的内圈本命十曜对应本命、跨盘相位/连线数与领域关系盘一致、文本以
  “推”/“→”标记；真实 LAP 重跑并重拍顺向（自身 19 · 跨盘 44）与逆向
  （自身 13 · 跨盘 43）双轮推运页。来源：`app/src/western_view_model.hpp/.cpp`、
  `western_page.cpp`、`app/tests/app_test.cpp`；决定见
  [ADR-0049](docs/adr/0049-app-progression-double-wheel.md)、`docs/APP.md`、
  `docs/WESTERN.md` 与 `docs/LAP.md`。
- **西洋流年相位范围搜索领域（2026-12-25，已实现）**：核对 Java 版
  `ChartData.computeTransitData` 的 TRANSIT 分支：对每颗本命星与其五项
  主要相位构造目标黄经（合/冲各一，六合/刑/拱各两个带符号方向），再求
  流年星体精确经过目标黄经的时刻，按时间排序；这是“日期范围搜索”的
  领域语义。本项目新增 `TransitSearchOptions`（`step_days` 默认 0.5 天且
  须为正、≤1 天；`max_events` 默认 1024 且须为正）、
  `TransitAspectEvent`（时间、流年/本命星体、相位类型、精确角、流年黄经、
  实际角距/残差）与 `find_transit_aspects(provider, natal, transit_body,
  start_jd_tdb, end_jd_tdb, options)`：仅搜索单个流年体；用相邻采样点的
  最短弧解缠黄经并检查目标整数圈跨越，二分细化；起止端点、逆行多次
  过境均纳入，去重并按时间排序；不按容许度截断，返回精确命中。桩测试
  覆盖 30 天太阳 4 事件（起点的日合、海王六合、冥王拱、天王六合）、
  水星逆行 3 事件（含终点）、空区间、起止相同、0.25 天步长、步长超过
  1 天、max_events、非法体/时间/本命黄经/provider 失败；真实 DE440s 在
  30 天内核对事件顺序、区间、provider 黄经、角距与根残差（1e-4°）。
  来源：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`；决定见
  [ADR-0050](docs/adr/0050-western-transit-range-search.md) 与
  `docs/WESTERN.md`。应用层日期范围搜索面板由 ADR-0054 接入。
- **应用流年自身角度/宫位与流年星体间相位（2026-12-25，已实现）**：
  视图模型在既有流年叠盘之外，以目标时刻的 TDB/UT1/TT、本命地点与宫制
  另建自身 `Chart`，提取自身上升/中天、十二宫宫头、十曜自身宫位与星体
  间相位；`WesternViewModel` 增加 `transit_own_ascendant`/
  `transit_own_midheaven`、`transit_own_houses`、`transit_own_body_houses`
  与 `transit_own_aspects`，`transit_rows` 追加“流年上升/流年中天”。
  页面左表改为“宫/本命/流年”三列十二宫宫头，右侧“流年十曜”宫位列
  显示“本命/流年宫”，相位表合并跨盘流年→本命与流年星体自身相位
  （标题“跨盘 N · 自身 M”，跨盘行“流日→月”、自身行“流日→流月”，
  超过 48 条三列）；中心仍只画跨盘相位；说明第 3-6 行同步改为左表
  并列宫头、中心跨盘、十曜双宫位与相位表跨盘/自身。`qizheng.app` 的
  流年测试核对目标时刻自身视图的上升/中天/宫头/自身宫位/自身相位与
  空目标及显式目标行数；真实 LAP 重跑并重拍流年页（跨盘 45 · 自身 15）。
  来源：`app/src/western_view_model.hpp/.cpp`、`western_page.cpp`、
  `app/tests/app_test.cpp`；决定见
  [ADR-0051](docs/adr/0051-app-transit-own-frame-and-aspects.md)、
  `docs/APP.md`、`docs/WESTERN.md` 与 `docs/LAP.md`。
- **七政四余星格首批明确规则与数据导入（2026-12-25，已实现）**：导入
  GoodStar `qizheng-data` 固定提交
  `cca4d5b4c23e5298b96c6f4dbe46bf5dfd566bf3` 的 `data/styles.json`
  （144 个命名星格、7 组参数化条目，SHA-256
  `b67ed8b1e7b6bab310fd35fa5e7dcd5625f76cbe837a473de25b0ebd09271fca`，
  CC BY 4.0）；原文件只提供古籍原文与出处，没有机读规则。首批选择
  38 条可由 `Chart` 已有字段直接判定的条目，新增
  `StarPatternMatch{name, rule}` 与 `star_patterns(chart)`；判定仅使用
  星曜宫支（子…亥）、明确点名的宿度与人事宫（日陷奴宫取奴仆宫、金骑人马
  取命宫在寅）；日月升殿按同组原文取日度=星虚房昴、月度=张危毕心；
  不判断生月/昼夜/命身度/神煞/相位/用神/庙旺加权或吉凶，保留原文顺序
  规则表。`qizheng.chart` 测试以中立命盘核对无命中，38 条规则各建最小
  条件命盘核对名称、顺序、非空规则摘要，并核对七政缺一不命中、四余同宫
  不命中；未新增 CTest 可执行项。应用界面由 ADR-0053 接入；来源：
  `third_party/goodstar/styles.json`、`include/qizheng/star_pattern.hpp`、
  `src/star_pattern.cpp`、`tests/chart_test.cpp`；决定见
  [ADR-0052](docs/adr/0052-qizheng-star-patterns-first-batch.md)、
  [docs/STAR_PATTERNS.md](docs/STAR_PATTERNS.md) 与
  `docs/GOODSTAR-DATA.md`。
- **应用七政星格常显摘要（2026-12-25，已实现）**：`ChartViewModel` 增加
  `star_pattern_names`（按规则表顺序的完整命中名）与 `star_pattern_lines`
  （两行摘要）；摘要以“星格：”开头、名称以“、”连接、按显示宽度限宽 68
  换行，最多两行，超出以“…”截断；无命中时第一行为“星格：无命中（首批
  38 条规则）”。左栏在神煞表与卦气之间以 10.4 号 caption、起点 678、
  行高 16 显示两行；为腾出空间把六行紧凑规则压到 428–494、行高 11，
  分隔线移到 495，99 表起点 499、9 列×11 行、行高 12，宽格行高 12
  （表底约 667），卦气标题/内容移到 714/734，说明 759 与页脚 838/846
  不变。LAP 增加 `state.star_patterns`（完整名单以“、”连接；无命中或
  七政视图不可用时为空）。`qizheng.app` 核对 `star_pattern_names` 与
  `star_patterns(view.chart)` 逐项一致、两行摘要拼接为“星格：”加名称；
  真实 LAP 核对默认 `state.star_patterns` 为“土在木宫、日陷奴宫、月躔
  日宿、水乘火位、荧惑居垣、金乘火位”，并重拍默认、流年虚岁、四柱、
  盘种菜单与输入面板截图确认无重叠。页面只列名称，不显示规则摘要、
  原文、吉凶或权重；该轮领域为 38 条（后续第二批由 ADR-0074 扩充）。
  来源：`app/src/view_model.*`、
  `page.cpp`、`main.cpp`、`app/tests/app_test.cpp`、
  `third_party/goodstar/styles.json`、`src/star_pattern.cpp`；决定见
  [ADR-0053](docs/adr/0053-app-star-pattern-summary.md)、
  [docs/STAR_PATTERNS.md](docs/STAR_PATTERNS.md)、
  `docs/APP.md`、`docs/LAP.md` 与 `docs/images/qizheng-*.png`。
  后续 ADR-0055 调整：99 表移入盘圈神煞环，左栏神煞规则保留并重排；星格块
  起点由 678 移到 522，卦气标题/内容改为 562/582，说明标题/两行改为
  610/640；本 ADR 的星格摘要内容不变。
- **七政神煞环与轮盘环层对齐（2026-12-26，已实现）**：用户指出 Java 版
  神煞实际渲染在盘圈内；核对 Java 的 `birth_table`/`now_table` 与
  `full_birth_star_sign_ring`/`full_now_star_sign_ring` 等行为参考后，
  决定先对齐渲染元素：`ChartViewModel` 新增 `shensha_ring_labels`，按
  `ShenshaPlacement::branches` 将 99 张表名归入十二宫支（同表落两宫各
  出现一次，同宫按表序）；七政轮盘增加神煞环，使用无重叠的二维落位
  检查，左栏删除 99 表网格、保留神煞规则，说明行注明“99 表按落宫显示
  于盘圈内；同宫多煞并排。”；轮盘几何重排为宫环 0.17–0.34、二十八宿
  0.36–0.45、星曜点 0.62、神煞环 0.64–0.866、大限环 0.875–0.945、
  外侧刻度 0.955–1.0。`qizheng.app` 增加十二宫分组计数与跨宫条目断言，
  并用真实 LAP 核对默认与单宫 23 条极端命盘可读、无越界（人工截图）；
  来源：本仓库 `app/src/view_model.*`、`wheel.*`、`page.cpp`、
  `app/tests/app_test.cpp` 与真实 Wayland 快照；Java 行为仅作界面参考，
  不复制 GPL 代码、属性表或截图资源。决定见
  [ADR-0055](docs/adr/0055-qizheng-shensha-ring.md)、
  [docs/JAVA-RENDERING.md](docs/JAVA-RENDERING.md) 与 `docs/APP.md`。
- **神煞环纳入十二长生与空亡/孤虚（2026-12-26，已实现）**：核对 Java
  `ChartData.getStarSigns` 会把 `long_life_signs` 按宫支插入神煞/星曜
  列表、`birth_master_display_list` 含空亡/孤虚，以及神煞环用
  `setFittedFont` 选择字号。`shensha_ring_labels` 每宫按“十二长生阶段
  → 99 表名 → 空亡/孤虚”顺序填充；神煞环每宫以 8.6–5.8 字号逐级重试
  （12 轨道，最小字号档 18 轨道），全部落位成功才采用，失败返回内部
  错误；环层几何不变，左栏规则保留，说明行改为“神煞环显示 99 表、
  十二长生与空亡/孤虚；同宫多煞并排。”。全量扫描 8640 组输入，单宫最大
  25 个标签（丙戌年申月寅时子支）；`qizheng.app` 核对十二宫计数
  （12/6/9/7/9/12/13/9/7/15/14/6）、长生在首位、99 表首项顺延、
  空亡/孤虚在末尾；真实 LAP 默认盘与极端盘截图确认无重叠。另核对
  `showStyles`：Java 把好/忌格局写入左栏资料与 `center_tip`，不是盘圈
  环层；因此星格两行摘要仍保留左栏，完整格局分类/列表待后续。来源：
  `app/src/view_model.*`、`app/src/wheel.cpp`、`app/tests/app_test.cpp`
  与真实 Wayland 截图；决定见
  [ADR-0056](docs/adr/0056-shensha-ring-long-life-and-empty.md)、
  [docs/JAVA-RENDERING.md](docs/JAVA-RENDERING.md)、`docs/APP.md` 与
  `docs/SHENSHA.md`。
- **七政星格外环与神煞环重排（2026-12-26，已实现）**：按用户目标把星格
  命中名加入盘圈；Java `showStyles` 仍只作为左栏资料与中心提示的行为
  参考。为避免改变外圈，神煞环由 `0.64–0.866` 收窄为 `0.63–0.775`，在
  `0.775–0.875`（标签半径 `0.825`，介于神煞环外圆与大限环内圆之间）
  新增星格环；`star_pattern_names` 按规则表顺序从正上方顺时针等距排布，
  正立、不旋转。字号从 8.6 逐级降至 5.8，并同时检查环带半宽与相邻
  中心距；该轮窗口默认 6 条采用 8.2，当时首批 38 条均为四字名，8.2 字号下
  可完整绕排。左栏两行摘要保留；说明行改为“星格绕排外环；神煞按落宫
  显示 99 表、十二长生与空亡/孤虚。”。默认盘与单宫 25 标签神煞极端盘
  经真实 LAP 抓图核对，无新增 CTest。来源：`app/src/wheel.*`、
  `app/src/page.cpp` 与真实 Wayland 截图；决定见
  [ADR-0057](docs/adr/0057-qizheng-star-pattern-ring.md)、
  `docs/STAR_PATTERNS.md`、`docs/APP.md` 与
  `docs/JAVA-RENDERING.md`。
- **十二宫支主星与宫支环标注（2026-12-26，已实现）**：对照 Java
  `full_ring1` 的“金酉、水申、月未、日午”等宫主+宫支组合，在
  `chart.hpp` 新增 `std::optional<ChartBody> branch_ruler(EarthlyBranch)`
  查表（子/丑土、寅/亥木、卯/戌火、辰/酉金、巳/申水、午日、未月；无效
  分支空值）；七政宫支环从单字宫支改为“宫主+宫支”，用
  `chart_body_color` 按主星五行/日月分组着色，字号仍 14 号、几何不变。
  `qizheng.chart` 核对十二映射与无效分支；真实窗口默认盘核对宫支文字
  不压住人事宫名与外环。映射仅按公开守护关系独立编码，不读 Java
  `.prop`；命主/财主/官主派生与宫位强弱仍未实现。来源：
  `include/qizheng/chart.hpp`、`src/chart.cpp`、`app/src/wheel.cpp`、
  `tests/chart_test.cpp` 与真实 Wayland 截图；决定见
  [ADR-0058](docs/adr/0058-branch-rulers-and-ring-labels.md)、
  `docs/CHART.md`、`docs/HOUSES.md`、`docs/APP.md` 与
  `docs/JAVA-RENDERING.md`。
- **应用太阳弧日期范围搜索（2026-12-26，已实现）**：`chart_has_search_panel`
  增加太阳弧页，`chart_search_label`/`chart_search_mode` 给出“太阳弧搜索”
  与 `SolarArc`；共用面板标题、按钮、星体字段标签随盘种切换。
  `TransitSearchMode` 枚举流年/推运/太阳弧，`TransitSearchCurrent::mode`
  替代原布尔标志，结果、预填、分页与 LAP 分页均按当前模式匹配；
  `state.transit_search_mode` 增加 `solar_arc`，历史 `topbar.transit_search`
  与 `transit_search.*` ID 保留。新增
  `make_solar_arc_search_result`：调用 `find_solar_arc_aspects`，摘要以
  “太阳弧”开头，行如
  `2048-03-26 05:26:50 UT1  弧日→天 刑相 90.00° · 弧 21.744°`；目标
  早于本命时显示“太阳弧搜索失败：…”。`qizheng.app` 更新模式辅助/预填
  测试并增加太阳弧结果与预填断言；真实 LAP 以 `--chart-kind solar-arc`
  搜索太阳 2025-08-01T04:00:00 至 2060-08-01T04:00:00 得到 5 条、摘要
  “太阳弧 太阳 · 共 5 条”、页码 1/1、状态模式 `solar_arc`；重拍太阳弧
  页截图并新增 `qizheng-western-solar-arc-search-2025.png`。来源：
  `app/src/transit_search.*`、`app/src/shell.*`、`app/src/main.cpp`、
  `app/tests/app_test.cpp` 与真实 LAP 截图；决定见
  [ADR-0071](docs/adr/0071-app-solar-arc-range-search.md)、`docs/APP.md`、
  `docs/LAP.md` 与 `docs/WESTERN.md`。
- **西洋太阳弧相位范围搜索领域（2026-12-26，已实现）**：Java 的西洋
  搜索菜单有太阳弧项，`computeTransitData` 通过推进太阳到达目标黄经
  求方向星体与本命星体的相位时刻；本仓库新增
  `SolarArcSearchOptions`（`sample_days` 默认 10 天、`max_events`
  1024、`days_per_year` 1.0、`year_days` 365.2422）与
  `SolarArcAspectEvent`（目标/推进 TDB、年龄、方向/本命体、相位、
  精确角、方向黄经、太阳弧、角距与残差）。对固定方向星体 k，本命星
  i 所需太阳弧为 `natal_i ± aspect − natal_k`，对应推进太阳目标
  `natal_sun + arc`；实现把合成十曜黄经设为
  `natal_i + natal_sun − natal_k`，调用 `find_transit_aspects` 搜索
  太阳，再将推进时刻反算为目标日期/年龄，按推进太阳求太阳弧与方向
  黄经并复核角距/残差。只支持单个 `kBodyOrder` 方向体，目标不得早于
  本命；不含主限/次限、方向自身宫位/角度或方向体间相位；目标日期
  误差按压缩率放大（桩测试 1e-3 天）。`qizheng.western` 核对方向太阳
  本命后 10–12 年→海王六合（约 11.579 年、弧 11°、方向黄经 53°）、
  方向月亮 30–31 年→本命太阳冲相（约 30.526 年、弧 29°、方向黄经
  222°）、自定义压缩率 0.5 天/360 天约 23.158 年事件及目标早于本命/
  日期倒置/非有限/采样步长/事件上限/非法体/provider 失败；
  `qizheng.chart_jpl` 在本命后 1–30 年逐事件核对目标范围、目标/推进
  TDB、年龄、太阳弧、方向黄经、角距、精确角与残差。来源：
  `include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`；决定见
  [ADR-0070](docs/adr/0070-western-solar-arc-range-search.md) 与
  `docs/WESTERN.md`。应用层太阳弧搜索面板见下条应用记忆。
- **应用推运日期范围搜索（2026-12-26，已实现）**：推运页顶部新增
  “推运搜索”按钮，与流年搜索共用 540×560 面板和历史
  `transit_search.*` LAP 对象（`topbar.transit_search` 节点名随盘种
  切换）；`chart_has_search_panel`/`chart_search_label` 集中判定，
  `TransitSearchCurrent` 增加 `progression` 标志并把结果、预填、分页与
  LAP 状态按当前搜索模式隔离；切换搜索页不误用旧结果。新增应用辅助
  `make_progression_search_result`，调用
  `find_progression_aspects` 并显式启用逆向次限，摘要以“推运”开头，
  事件行以“推”与年龄标记（如
  `2048-03-26 05:26:46 UT1  推日→天 刑相 90.00° · 22.651 年`）；
  流年页行为与摘要格式保持不变。LAP 新增
  `state.transit_search_mode`（`transit`/`progression`/`none`）并更新
  搜索节点说明；真实 LAP 在推运页搜索太阳 2025-08-01 至 2060-08-01
  得到 5 条、摘要“推运 太阳 · 共 5 条”、页码 1/1。`qizheng.app` 新增
  推运结果/模式隔离与预填测试；重拍推运、逆向推运 2 张截图并新增
  `qizheng-western-progression-search-2025.png`。来源：
  `app/src/transit_search.*`、`app/src/shell.*`、`app/src/main.cpp`、
  `app/tests/app_test.cpp` 与真实 LAP 截图；决定见
  [ADR-0069](docs/adr/0069-app-progression-range-search.md)、
  `docs/APP.md`、`docs/LAP.md` 与 `docs/WESTERN.md`。
- **西洋次限推运相位范围搜索领域（2026-12-26，已实现）**：Java 的西洋
  搜索菜单含流年/主限/次限/太阳弧；本项目流年范围搜索已存在，本轮
  补次限推运搜索领域。`ProgressionSearchOptions` 含 `sample_days`
  （目标日期采样步长，默认 10 天）、`max_events`（默认 1024）与
  `progression`（`SecondaryProgressionOptions`，默认拒绝早于本命）；
  `ProgressionAspectEvent` 保存目标 TDB、推进 TDB、年龄、推运/本命体、
  相位、精确角、推运黄经、角距与残差。实现先用
  `secondary_progression_moment` 把目标起止映射为推进 TDB 范围，再把
  目标采样步长换算为推进星历步长（须 ≤1 天），以该步长调用
  `find_transit_aspects`，最后按
  `age=(progressed-natal)/days_per_year`、`target=natal+age*year_days`
  反算每个事件；不另写相位/根求解，不计算推运星体自身宫位/角度、推运
  星体间相位、主限或太阳弧。目标日期由推进根反算，误差被
  `year_days/days_per_year` 放大，桩测试容差 1e-3 天。`qizheng.western`
  核对顺向（本命后 10–12 年太阳→海王六合约 11.579 年）、逆向
  （本命前 45–43 年太阳→冥王六合约 -44.211 年）、自定义推进率
  （0.5 天/360 天，约 23.158 年）及日期倒置/非有限/采样步长/事件
  上限/非法体/本命时刻与黄经/provider 失败；`qizheng.chart_jpl` 在
  本命后 1–30 年逐事件核对目标范围、目标/推进 TDB、年龄、推进黄经、
  角距、精确角与残差。来源：`include/qizheng/western.hpp`、
  `src/western.cpp`、`tests/western_test.cpp`、
  `tests/chart_jpl_test.cpp`；决定见
  [ADR-0068](docs/adr/0068-western-progression-range-search.md) 与
  `docs/WESTERN.md`。应用层推运搜索面板尚未实现。
- **七政宿度主标注（2026-12-26，已实现）**：核对 Java
  `full_stellar_signs`/`half_stellar_signs` 与 `full_use_half=1`，
  确认其宿环用单字、度数文本用带度主全名。领域 `chart.hpp`/`src/chart.cpp`
  新增 `mansion_ruler(Mansion)`，按角木、亢金、氐土、房日、心月、尾火、
  箕水、斗木、牛金、女土、虚日、危月、室火、壁水、奎木、娄金、胃土、
  昴日、毕月、觜火、参水、井木、鬼金、柳土、星日、张月、翼火、轸水
  返回对应 `ChartBody`，无效宿为空；映射不抄 Java 属性表。应用
  `mansion_label` 把宿名+度主用于命度、身度与十一曜表“宿/古度”列
  （如“命度 参水 1.86 古度”“氐土 13.25”），紫气同样显示；宿环保持
  单字，四煞/神煞文本不变。`qizheng.chart` 核对 28 项与无效宿；
  `qizheng.app` 更新命度/身度/太阳行断言；重拍七政 5 张截图并核对表格
  不溢出。来源：`include/qizheng/chart.hpp`、`src/chart.cpp`、
  `app/src/view_model.cpp`、`tests/chart_test.cpp`、
  `app/tests/app_test.cpp` 与真实 Wayland 截图；决定见
  [ADR-0067](docs/adr/0067-qizheng-mansion-ruler-labels.md)、
  `docs/CHART.md`、`docs/APP.md` 与 `docs/JAVA-RENDERING.md`。
- **七政二十八宿带度数刻度（2026-12-26，已实现）**：对照 Java 七政
  传统盘二十八宿带两侧的密集刻度，`WheelGeometry` 新增宿带内缘
  `0.353R`/`0.346R` 与外缘 `0.457R`/`0.464R` 四个刻度半径；
  `draw_mansion_band` 在宿界线之后、宿名之前，按绝对黄经 `0..359` 在
  宿带内外缘各画一圈刻度（每 5° 长、其余短），颜色与最外圈细刻度同为
  `rgb(0xaab3c6)`、线宽 `0.75 * scale`。宿界、两层宿名标签半径、
  星曜/神煞/星格标签与大限环均不变；不改领域宿度或排盘数据。
  `qizheng.app` 既有 19 项测试通过；重拍七政默认、流年虚岁、四柱、
  盘种菜单与输入面板 5 张 2430×1320 截图，核对刻度和各环标签无压字。
  来源：`app/src/wheel.cpp`、`app/src/wheel.hpp` 与真实 Wayland 截图；
  Java 截图仅作布局参照，不复制资源；决定见
  [ADR-0066](docs/adr/0066-qizheng-mansion-ring-degree-ticks.md)、
  `docs/APP.md` 与 `docs/JAVA-RENDERING.md`。
- **西文双轮福点（2026-12-26，已实现）**：视图模型保存
  `transit_own_fortune_available/longitude/text`、
  `relationship_partner_fortune_available/longitude/text`、
  `progression_natal_fortune_available/longitude/text`，分别由流年
  `own_view`、关系 `partner_view`、推运 `natal_view` 复制；流年“流年”块
  追加“流年福点”，推运“推运”块追加“本命福点”，关系盘“盘面”福点行
  显示“一 <第一盘> / 二 <第二盘>”；`draw_rows_block` 在行数超过 5 时
  行高由 21 降为 18.5（空目标 6 行仍位于页脚上方）。双轮圆盘在第二张盘
  星曜组加入第二个“福”（流年自身/关系第二盘/推运本命；推运内圈为本命、
  外圈为推运），单轮、太阳弧与组合盘不变；福点仍不进入相位/宫位/速度表。
  `qizheng.app` 更新空流年/空推运 6 行、带目标流年/推运 5 行与关系第二盘
  福点断言；重拍流年、流年搜索、推运、逆向推运、关系盘 5 张截图，单轮
  本命截图逐像素不变。来源：`app/src/western_view_model.*`、
  `app/src/western_page.cpp`、`app/tests/app_test.cpp` 与真实 Wayland
  截图；决定见
  [ADR-0065](docs/adr/0065-western-double-wheel-fortune.md)、
  `docs/WESTERN.md`、`docs/APP.md` 与 `docs/JAVA-RENDERING.md`。
- **西文福点（Part of Fortune，2026-12-26，已实现）**：领域
  `western.hpp`/`src/western.cpp` 新增 `part_of_fortune(const Chart&)`：
  查找日月位置并校验真黄赤交角 `(0,90)`、GAST、地点与上升点；用太阳
  视黄经/黄纬和真黄赤交角换算赤经赤纬，再以地方视恒星时求几何高度，
  高度 > 0° 为日生；日生 `asc + moon - sun`、夜生 `asc + sun - moon`，
  归一到 `[0,360)`；不计算视差/折射/太阳上缘。`qizheng.western` 用
  人工盘（升 100°、日 0°、月 90°）核对日生 190°、夜生 10°，并核对
  非法黄赤交角报错。视图模型构造时写入 `fortune_available`、
  `fortune_longitude_deg`、`fortune`（失败显示“—”）；左栏“盘面”块
  增加“福点”行（关系盘加“一 ”前缀，行高 22→19 以容纳四行）；圆盘
  `draw_body_markers` 新增可选 `ExtraBodyMarker`，“福”与星曜共用点/
  引线/13 号粗体与标签避让（强调色），单轮加入 `view.bodies` 组，双轮
  加入主盘所属组（流年/关系/太阳弧内圈，推运外圈）。福点不进入相位、
  宫位、速度表；双轮第二盘福点尚未实现。重拍全部 15 张西文页面/面板
  截图，核对左栏四行与“福”标记不压星曜/宫名/相位线。来源：
  `include/qizheng/western.hpp`、`src/western.cpp`、
  `app/src/western_view_model.*`、`app/src/western_page.cpp`、
  `tests/western_test.cpp` 与真实 Wayland 截图；决定见
  [ADR-0064](docs/adr/0064-western-part-of-fortune.md)、`docs/WESTERN.md`、
  `docs/APP.md`、`docs/JAVA-RENDERING.md` 与 `README.md`。
- **西文盘升/顶盘面标记（2026-12-26，已实现）**：对照 Java
  `help/astro.png` 在内圆边缘显示“升”“顶”的行为，在
  `app/src/western_page.cpp` 新增 `draw_angle_markers`：按
  `view.chart.angles` 的上升/中天黄经，在 `0.40R` 相位圆的对应位置画
  `2.6 * scale` 实心点，并在同一方向 `0.36R` 处用
  `TextRole::label`、`ThemeColor::accent`、10.8 号粗体绘制“升”“顶”。
  单轮与双轮西文页共用；整宫制下不强制与宫头重合；不改左栏数值、宫位、
  相位数据或 LAP 状态。除流年搜索（面板覆盖该区域）外的 14 张西文页面
  与面板截图重拍，核对“升”在左侧、“顶”按中天角度且不压相位线标签。
  来源：`app/src/western_page.cpp` 与真实 Wayland 截图；决定见
  [ADR-0063](docs/adr/0063-western-ascendant-midheaven-markers.md)、
  `docs/APP.md`、`docs/WESTERN.md` 与 `docs/JAVA-RENDERING.md`。
- **西文双轮外圈对齐与两轮星曜内收（2026-12-26，已实现）**：把西文
  双轮页（流年、推运、太阳弧、关系）的外圈改为与单轮相同的
  星座名 `0.925R`、分隔圆 `0.89R`、卦＋宫支＋宫主行 `0.848R`、黄道带
  内缘 `0.83R`、宫名 `0.78R`（单轮宫名仍 `0.77R`）；双轮内圈星曜点
  `0.60R`、标签四层 `0.56/0.52/0.48/0.44R`，外圈星曜点 `0.74R`、标签
  三层 `0.64/0.68/0.72R`，相位圆 `0.40R` 不变；宫头/星座分界也统一到
  `0.83R`。参照 Java 双轮环配置 `astro_dual_ring7:=astro_ring5`、
  `astro_dual_ring8:=astro_ring6`、`astro_dual_cusps=6`，数值未复制。
  重拍流年、流年搜索、推运、逆向推运、太阳弧与关系 6 张双轮截图，
  逐张目视核对外圈三层与两轮星曜间距；单轮本命截图与上一轮逐像素相同；
  领域、宫头表与相位数值未改。来源：`app/src/western_page.cpp` 与真实
  Wayland 截图；决定见
  [ADR-0062](docs/adr/0062-western-double-ring-layout.md)、`docs/APP.md`、
  `docs/WESTERN.md` 与 `docs/JAVA-RENDERING.md`。
- **七政宫支环加入后天八卦（2026-12-26，已实现）**：对照 Java 传统盘
  单盘配置 `half_ring1:=full_twelve_signs` 的“宫主＋卦＋宫支”顺序
  （如“金兑酉”；Java 简化资源以“干”代“乾”），把七政宫支环由
  “宫主＋宫支”改为依次拼接 `chart_body_name(branch_ruler)`、
  `branch_trigram`、`branch_name`，如“土坎子”“金兑酉”；字号由 14 降为
  11，宫支/宫名标签中心由 0.225R/0.295R 调为 0.215R/0.305R，宫主颜色与
  粗体不变。默认盘左右水平最不利位置的“官禄/木乾亥”“田宅/水巽巳”
  经真实 Wayland 截图核对不互压；重拍默认、流年虚岁、四柱、盘种菜单与
  输入面板 5 张七政截图。西洋盘与领域接口未改。来源：
  `app/src/wheel.cpp` 与真实 Wayland 截图；决定见
  [ADR-0061](docs/adr/0061-qizheng-branch-trigram-ring.md)、`docs/APP.md`、
  `README.md` 与 `docs/JAVA-RENDERING.md`。
- **西文单轮盘卦支宫主行与单轮外圈重排（2026-12-26，已实现）**：
  Java 占星盘 `astro_ring5:=aspects_ring6` 且
  `aspects_ring6:=full_twelve_signs_alt`，在星座名（`astro_ring6:=
  ch_house_name`）内侧显示“卦＋宫支＋宫主”（如“巽辰金”）；典籍《易深》
  与《张果星宗一》“卦宫”给出后天八卦配宫支（子坎、丑寅艮、卯震、
  辰巳巽、午离、未申坤、酉兑、戌亥乾）。领域 `life.hpp` 新增
  `branch_trigram(branch)`（无效宫支空值），`qizheng.life` 核对十二映射。
  应用仅在单轮盘（本命、太阳/太阴返照、组合盘）新增
  `draw_sign_branch_labels`：按白羊戌至双鱼亥取宫支，输出八卦＋宫支＋
  宫主，`caption`/`text_dim`、8.0 字号；单轮外圈重排为星座名 `0.925R`、
  分隔圆 `0.89R`、卦支行 `0.848R`、黄道带内缘 `0.83R`、宫名 `0.77R`、
  星曜点 `0.71R`（原 `0.905/0.86/0.80/0.72R`）。双轮盘几何保持原样且
  不显示该行（外圈有既有星曜车道），流年（含搜索）、推运（含逆向）、
  太阳弧与关系盘双轮截图均与上一轮逐像素一致。
  重拍本命、太阳/太阴返照、组合、组合参考地点 5 张页面截图和第二盘、
  第二盘 JD、组合盘宫头、参考地点预设 4 张面板截图；核对左右边缘
  最不利位置、宫名与星曜点、星座名与卦支行间距。来源：
  `include/qizheng/life.hpp`、`src/life.cpp`、`app/src/western_page.cpp`、
  `tests/life_test.cpp` 与真实 Wayland 截图；决定见
  [ADR-0060](docs/adr/0060-western-sign-branch-ruler-ring.md)、`docs/APP.md`、
  `docs/WESTERN.md`、`docs/LIFE.md` 与 `docs/JAVA-RENDERING.md`。
- **应用西洋盘宫名标注（2026-12-26，已实现）**：对照 Java
  `astro_cusps_name`（`astro_basic_cusps_name`/`astro_dual_cusps_name`
  引用之）与帮助图 `help/astro.png`，西洋盘圆环在相邻宫头之间显示
  命宫、财帛、兄弟……相貌；把 `draw_house_numbers` 改为
  `draw_house_labels`，用领域 `House`/`house_name` 输出中文宫名。单轮盘
  位置仍为 `0.80R`，双轮盘仍为 `0.44R`，字号 `10.5 * scale`、颜色
  `caption`/`text_dim` 与宫头线几何均不变；左栏十二宫宫头表与右侧
  “宫位”文本仍为数字。本命、太阳/太阴返照、流年（含搜索面板）、推运、
  逆向推运、太阳弧、组合、组合参考地点、关系盘 11 张页面截图与
  “第二盘”“第二盘 JD”“组合盘宫头”与参考地点预设 4 张面板截图重拍，
  逐像素比较除宫名区域外无变化，确认单/双轮宫名不重叠。来源：
  `app/src/western_page.cpp` 与真实 Wayland 截图；决定见
  [ADR-0059](docs/adr/0059-western-house-name-labels.md)、`docs/APP.md`、
  `docs/WESTERN.md` 与 `docs/JAVA-RENDERING.md`。
- **应用流年日期范围搜索（2026-12-25，已实现）**：流年页顶部新增
  `topbar.transit_search`（其他盘种不创建），打开固定 540×560 面板；
  字段为起始/结束时刻与十曜分段（日…冥），时间基准沿用已提交时间/地点
  设置；`transit_search.apply` 调用 `find_transit_aspects`（默认步长 0.5 天、
  max_events 1024，不按容许度筛选），结果每页 12 行、可按页翻阅并在
  面板保留上次成功结果直到再次成功或第一盘输入提交。视图层新增
  `TransitSearchDraft`/`ParsedTransitSearchInput`/
  `parse_transit_search_input`、`TransitSearchResult`/`TransitSearchCurrent`、
  `make_transit_search_result`（`app/src/transit_search.*`）；LAP 新增
  `transit_search.start/.end/.body.sun…pluto/.apply/.prev/.next/.close` 与
  `state.transit_search_open/_error/_focus/_body/_page`、`state.transit_search`。
  `qizheng.app` 核对解析、UTC/UT1 换算、错误、结果行对照领域以及搜索
  面板预填、分段切换、翻页、键盘、外部点击和盘种切换关闭；真实 LAP
  验证流年页太阳 30 天 6 条、月亮 90 条 8 页、翻页和坏输入保留旧结果；
  重拍流年页与搜索面板截图。决定见
  [ADR-0054](docs/adr/0054-app-transit-range-search.md)、`docs/APP.md`、
  `docs/LAP.md` 与 `docs/WESTERN.md`；默认 18/18、应用 19/19 不变。

## 相关文档

- [README.md](README.md)
- [ADR-0001](docs/adr/0001-license-ephemeris-data.md)
- [docs/ASTRONOMY.md](docs/ASTRONOMY.md)
- [docs/GOODSTAR-DATA.md](docs/GOODSTAR-DATA.md)
- [docs/MANSIONS.md](docs/MANSIONS.md)
- [docs/LIFE.md](docs/LIFE.md)
- [docs/HOUSES.md](docs/HOUSES.md)
- [docs/SELF.md](docs/SELF.md)
- [docs/DIGNITY.md](docs/DIGNITY.md)
- [docs/HELPERS.md](docs/HELPERS.md)
- [docs/WUXING.md](docs/WUXING.md)
- [docs/LIMITS.md](docs/LIMITS.md)
- [docs/HUAYAO.md](docs/HUAYAO.md)
- [docs/SHENSHA.md](docs/SHENSHA.md)
- [docs/SIZHU.md](docs/SIZHU.md)
- [docs/ZIQI.md](docs/ZIQI.md)
- [docs/CHART.md](docs/CHART.md)
- [docs/APP.md](docs/APP.md)
- [docs/JAVA-RENDERING.md](docs/JAVA-RENDERING.md)
- [docs/LAP.md](docs/LAP.md)
- [docs/WESTERN.md](docs/WESTERN.md)
- [ADR-0002](docs/adr/0002-four-remainders.md)
- [ADR-0003](docs/adr/0003-twelve-houses.md)
- [ADR-0004](docs/adr/0004-optional-app-libliui.md)
- [ADR-0005](docs/adr/0005-self-palace-and-degree.md)
- [ADR-0006](docs/adr/0006-dignity-multiple-states.md)
- [ADR-0007](docs/adr/0007-helper-rows-and-inheritance.md)
- [ADR-0008](docs/adr/0008-major-limit-start.md)
- [ADR-0009](docs/adr/0009-huayao-and-nayin.md)
- [ADR-0010](docs/adr/0010-shensha-tables-and-rules.md)
- [ADR-0011](docs/adr/0011-stem-ranges-and-palace-placement.md)
- [ADR-0012](docs/adr/0012-app-rule-summary-and-explicit-pillars.md)
- [ADR-0013](docs/adr/0013-utc-ut1-delta-t-and-civil-time-input.md)
- [ADR-0014](docs/adr/0014-guaqi-counting-and-independent-api.md)
- [ADR-0015](docs/adr/0015-single-page-light-chart-ui.md)
- [ADR-0016](docs/adr/0016-western-astrology-and-chart-menu.md)
- [ADR-0017](docs/adr/0017-lap-debug-and-observation.md)
- [ADR-0018](docs/adr/0018-in-app-time-location-input.md)
- [ADR-0019](docs/adr/0019-four-pillars-and-solar-month.md)
- [ADR-0020](docs/adr/0020-app-four-pillars-integration.md)
- [ADR-0021](docs/adr/0021-major-limit-ranges-and-ring.md)
- [ADR-0022](docs/adr/0022-app-complete-huayao-tables.md)
- [ADR-0023](docs/adr/0023-app-guaqi-and-day-night.md)
- [ADR-0024](docs/adr/0024-app-complete-shensha-tables.md)
- [ADR-0025](docs/adr/0025-major-limit-year-ticks.md)
- [ADR-0026](docs/adr/0026-app-flow-year-age.md)
- [ADR-0027](docs/adr/0027-current-limit-segment-highlight.md)
- [ADR-0028](docs/adr/0028-app-remaining-shensha-rules.md)
- [ADR-0029](docs/adr/0029-western-return-moments.md)
- [ADR-0030](docs/adr/0030-app-western-return-charts.md)
- [ADR-0031](docs/adr/0031-western-transit-domain.md)
- [ADR-0032](docs/adr/0032-app-western-transit-chart.md)
- [ADR-0033](docs/adr/0033-western-secondary-progression.md)
- [ADR-0034](docs/adr/0034-app-western-progression-chart.md)
- [ADR-0035](docs/adr/0035-western-relationship-domain.md)
- [ADR-0036](docs/adr/0036-western-composite-domain.md)
- [ADR-0037](docs/adr/0037-app-western-composite-chart.md)
- [ADR-0038](docs/adr/0038-app-partner-input-panel.md)
- [ADR-0039](docs/adr/0039-app-western-relationship-chart.md)
- [ADR-0040](docs/adr/0040-western-composite-reference-place.md)
- [ADR-0041](docs/adr/0041-app-composite-reference-place.md)
- [ADR-0042](docs/adr/0042-app-relationship-partner-cusps.md)
- [ADR-0043](docs/adr/0043-app-partner-clear-jd.md)
- [ADR-0044](docs/adr/0044-western-converse-progression.md)
- [ADR-0045](docs/adr/0045-app-composite-reference-presets.md)
- [ADR-0046](docs/adr/0046-app-relationship-wheel-partner-cusps.md)
- [ADR-0047](docs/adr/0047-western-solar-arc.md)
- [ADR-0048](docs/adr/0048-app-western-solar-arc-chart.md)
- [ADR-0049](docs/adr/0049-app-progression-double-wheel.md)
- [ADR-0050](docs/adr/0050-western-transit-range-search.md)
- [ADR-0051](docs/adr/0051-app-transit-own-frame-and-aspects.md)
- [ADR-0052](docs/adr/0052-qizheng-star-patterns-first-batch.md)
- [ADR-0053](docs/adr/0053-app-star-pattern-summary.md)
- [ADR-0054](docs/adr/0054-app-transit-range-search.md)
- [ADR-0055](docs/adr/0055-qizheng-shensha-ring.md)
- [ADR-0056](docs/adr/0056-shensha-ring-long-life-and-empty.md)
- [ADR-0057](docs/adr/0057-qizheng-star-pattern-ring.md)
- [ADR-0058](docs/adr/0058-branch-rulers-and-ring-labels.md)
- [ADR-0059](docs/adr/0059-western-house-name-labels.md)
- [ADR-0060](docs/adr/0060-western-sign-branch-ruler-ring.md)
- [ADR-0061](docs/adr/0061-qizheng-branch-trigram-ring.md)
- [ADR-0062](docs/adr/0062-western-double-ring-layout.md)
- [ADR-0063](docs/adr/0063-western-ascendant-midheaven-markers.md)
- [ADR-0064](docs/adr/0064-western-part-of-fortune.md)
- [ADR-0065](docs/adr/0065-western-double-wheel-fortune.md)
- [ADR-0066](docs/adr/0066-qizheng-mansion-ring-degree-ticks.md)
- [ADR-0067](docs/adr/0067-qizheng-mansion-ruler-labels.md)
- [ADR-0068](docs/adr/0068-western-progression-range-search.md)
- [ADR-0069](docs/adr/0069-app-progression-range-search.md)
- [ADR-0070](docs/adr/0070-western-solar-arc-range-search.md)
- [ADR-0071](docs/adr/0071-app-solar-arc-range-search.md)
- [ADR-0072](docs/adr/0072-qizheng-small-limit.md)
- [ADR-0073](docs/adr/0073-qizheng-flow-year-shensha-ring.md)
- [ADR-0074](docs/adr/0074-qizheng-star-patterns-second-batch.md)
- [ADR-0075](docs/adr/0075-qizheng-star-pattern-nature-colors.md)
- [ADR-0076](docs/adr/0076-app-western-comparison-chart.md)
- [ADR-0077](docs/adr/0077-qizheng-star-patterns-third-batch.md)
- [ADR-0078](docs/adr/0078-qizheng-flow-after-shensha.md)
- [ADR-0079](docs/adr/0079-qizheng-star-patterns-fourth-batch.md)
- [ADR-0080](docs/adr/0080-qizheng-star-patterns-self-idle.md)
- [ADR-0081](docs/adr/0081-qizheng-center-small-limit.md)
- [ADR-0082](docs/adr/0082-qizheng-star-patterns-fifth-batch.md)
- [ADR-0083](docs/adr/0083-qizheng-star-patterns-sixth-batch.md)
- [ADR-0084](docs/adr/0084-qizheng-star-patterns-seventh-batch.md)
- [ADR-0085](docs/adr/0085-app-input-year-pillar-month-branch.md)
- [ADR-0086](docs/adr/0086-app-input-hour-branch.md)
- [ADR-0087](docs/adr/0087-qizheng-star-patterns-eighth-batch.md)
- [ADR-0088](docs/adr/0088-qizheng-star-patterns-ninth-batch.md)
- [ADR-0089](docs/adr/0089-qizheng-star-patterns-tenth-batch.md)
- [ADR-0090](docs/adr/0090-app-star-pattern-grouped-summary.md)
- [ADR-0091](docs/adr/0091-app-input-step-buttons.md)
- [ADR-0092](docs/adr/0092-qizheng-flow-shensha-year-branch-classes.md)
- [ADR-0093](docs/adr/0093-qizheng-flow-shensha-stem-cycle.md)
- [ADR-0094](docs/adr/0094-qizheng-star-patterns-eleventh-batch.md)
- [ADR-0095](docs/adr/0095-app-relationship-aspect-filter.md)
- [ADR-0096](docs/adr/0096-qizheng-star-patterns-twelfth-batch.md)
- [ADR-0097](docs/adr/0097-qizheng-star-patterns-thirteenth-batch.md)
- [ADR-0098](docs/adr/0098-qizheng-star-patterns-fourteenth-batch.md)
- [ADR-0099](docs/adr/0099-qizheng-star-patterns-fifteenth-batch.md)
- [ADR-0100](docs/adr/0100-qizheng-star-patterns-sixteenth-batch.md)
- [ADR-0101](docs/adr/0101-qizheng-star-patterns-year-shensha.md)
- [ADR-0102](docs/adr/0102-qizheng-star-patterns-more-year-shensha.md)
- [ADR-0103](docs/adr/0103-qizheng-star-patterns-water-qi-ape.md)
- [ADR-0104](docs/adr/0104-qizheng-star-patterns-sun-water-cloud.md)
- [ADR-0105](docs/adr/0105-qizheng-wheel-zodiac-ring.md)
- [ADR-0106](docs/adr/0106-qizheng-star-patterns-sun-moon-batch.md)
- [ADR-0107](docs/adr/0107-qizheng-star-patterns-all-regents-direction.md)
- [ADR-0108](docs/adr/0108-qizheng-star-patterns-wood-venus-batch.md)
- [ADR-0109](docs/adr/0109-qizheng-star-patterns-taiyi-doushao.md)
- [ADR-0110](docs/adr/0110-qizheng-star-patterns-linked-regents.md)
- [ADR-0111](docs/adr/0111-qizheng-star-patterns-new-moon.md)
- [ADR-0112](docs/adr/0112-qizheng-star-patterns-two-fork-boundary.md)
- [ADR-0113](docs/adr/0113-qizheng-star-patterns-bafang-jinmu.md)
- [ADR-0114](docs/adr/0114-qizheng-star-patterns-leading-sun-moon.md)
- [ADR-0115](docs/adr/0115-qizheng-star-patterns-sun-moon-houses.md)
- [ADR-0116](docs/adr/0116-qizheng-star-patterns-ruler-houses.md)
- [ADR-0117](docs/adr/0117-qizheng-star-patterns-house-lords.md)
- [ADR-0118](docs/adr/0118-qizheng-star-patterns-life-self-shensha.md)
- [ADR-0119](docs/adr/0119-qizheng-star-patterns-sun-moon-shensha.md)
- [ADR-0120](docs/adr/0120-qizheng-star-patterns-house-lords-dignity.md)
- [ADR-0121](docs/adr/0121-qizheng-star-patterns-sun-moon-stars.md)
- [ADR-0122](docs/adr/0122-app-input-time-wheel-step.md)
- [ADR-0123](docs/adr/0123-app-input-pillar-branch-picker.md)
- [ADR-0124](docs/adr/0124-qizheng-wheel-body-tip.md)
- [ADR-0125](docs/adr/0125-western-wheel-body-tip.md)
- [ADR-0126](docs/adr/0126-western-comparison-body-tip.md)
- [ADR-0127](docs/adr/0127-qizheng-star-pattern-ring-tip.md)
- [ADR-0128](docs/adr/0128-qizheng-shensha-ring-tip.md)
- [ADR-0129](docs/adr/0129-qizheng-flow-shensha-ring-tip.md)
- [ADR-0130](docs/adr/0130-qizheng-limit-ring-tip.md)
- [ADR-0131](docs/adr/0131-qizheng-mansion-band-tip.md)
- [ADR-0132](docs/adr/0132-qizheng-house-ring-tip.md)
- [ADR-0133](docs/adr/0133-qizheng-body-label-tip.md)
- [ADR-0134](docs/adr/0134-qizheng-center-tip.md)
- [ADR-0135](docs/adr/0135-western-ring-tip.md)
- [ADR-0136](docs/adr/0136-western-comparison-ring-tip.md)
- [ADR-0137](docs/adr/0137-western-body-label-tip.md)
- [ADR-0138](docs/adr/0138-western-comparison-label-tip.md)
- [ADR-0139](docs/adr/0139-qizheng-limit-year-tip.md)
- [ADR-0140](docs/adr/0140-western-angle-tip.md)
- [ADR-0141](docs/adr/0141-app-current-flow-age-button.md)
- [ADR-0142](docs/adr/0142-western-aspect-tip.md)
- [ADR-0143](docs/adr/0143-western-comparison-aspect-table.md)
- [ADR-0144](docs/adr/0144-qizheng-limit-year-gregorian.md)
- [ADR-0145](docs/adr/0145-qizheng-fly-limit.md)
- [ADR-0146](docs/adr/0146-qizheng-child-limit.md)
- [ADR-0147](docs/adr/0147-qizheng-center-lunar-date.md)
- [ADR-0148](docs/adr/0148-qizheng-month-limit.md)
- [ADR-0149](docs/adr/0149-qizheng-mansion-ruler-row.md)
- [ADR-0150](docs/adr/0150-western-center-tip.md)
- [ADR-0151](docs/adr/0151-qizheng-current-date-line.md)
- [ADR-0152](docs/adr/0152-qizheng-current-age-limits.md)
- [ADR-0153](docs/adr/0153-qizheng-current-limit-highlight.md)
- [ADR-0154](docs/adr/0154-qizheng-current-year-pillar-lunar-month-day.md)
- [ADR-0155](docs/adr/0155-western-house-systems-extension.md)
- [ADR-0156](docs/adr/0156-western-secondary-aspects.md)
- [ADR-0157](docs/adr/0157-western-house-systems-completion.md)
- [ADR-0158](docs/adr/0158-western-lunar-points.md)
- [ADR-0159](docs/adr/0159-western-hermetic-lots.md)
- [ADR-0160](docs/adr/0160-western-chart-midpoints.md)
- [ADR-0161](docs/adr/0161-western-firdaria.md)
- [ADR-0162](docs/adr/0162-western-profections.md)
- [ADR-0163](docs/adr/0163-western-essential-dignities.md)
- [ADR-0164](docs/adr/0164-western-antiscia-declination.md)
- [ADR-0165](docs/adr/0165-western-midpoint-aspects.md)
- [ADR-0166](docs/adr/0166-western-receptions.md)
- [ADR-0167](docs/adr/0167-western-dignity-scores-almuten.md)
- [ADR-0168](docs/adr/0168-western-profections-daily.md)
- [ADR-0169](docs/adr/0169-western-zodiacal-releasing.md)
- [ADR-0170](docs/adr/0170-western-decennials.md)
- [ADR-0171](docs/adr/0171-western-aspect-patterns.md)
- [ADR-0172](docs/adr/0172-western-planetary-hours.md)
- [ADR-0173](docs/adr/0173-western-lunar-phase-times.md)
- [ADR-0174](docs/adr/0174-western-rise-set-transits.md)
- [ADR-0175](docs/adr/0175-western-tertiary-progression-time-key.md)
- [ADR-0176](docs/adr/0176-western-relocation-chart.md)
- [ADR-0177](docs/adr/0177-western-davison-chart.md)
- [ADR-0178](docs/adr/0178-western-zodiacal-releasing-deeper-levels.md)
- [ADR-0179](docs/adr/0179-western-zodiacal-releasing-lot-start.md)
- [ADR-0180](docs/adr/0180-western-zodiacal-releasing-peak-flags.md)
- [ADR-0181](docs/adr/0181-western-marks-chart.md)
- [ADR-0182](docs/adr/0182-western-aspect-pattern-variants.md)
- [ADR-0183](docs/adr/0183-western-dispositor-chains.md)
- [ADR-0184](docs/adr/0184-western-aspect-sextile-chain.md)
- [ADR-0185](docs/adr/0185-western-translation-collection-of-light.md)
- [ADR-0186](docs/adr/0186-western-aspect-pattern-supplement.md)
- [ADR-0187](docs/adr/0187-western-besiegement.md)
- [ADR-0188](docs/adr/0188-western-zodiacal-releasing-grades-and-explicit-start.md)
- [ADR-0189](docs/adr/0189-western-tertiary-progression-range-search.md)
- [ADR-0190](docs/adr/0190-western-special-degrees.md)
- [ADR-0191](docs/adr/0191-western-ray-besiegement.md)
- [ADR-0192](docs/adr/0192-western-fixed-stars.md)
- [ADR-0193](docs/adr/0193-western-progression-charts.md)
- [ADR-0194](docs/adr/0194-western-draconic-harmonic-charts.md)
- [ADR-0195](docs/adr/0195-qizheng-life-self-summary.md)
- [ADR-0196](docs/adr/0196-qizheng-wuxing-life-palace-relations.md)
- [ADR-0197](docs/adr/0197-qizheng-ascend-dignity.md)
- [ADR-0198](docs/adr/0198-western-medieval-profections.md)
- [ADR-0199](docs/adr/0199-western-dial90-midpoint-tree.md)
- [ADR-0200](docs/adr/0200-western-phased-aspects-body-orbs.md)
- [ADR-0201](docs/adr/0201-western-astrocartography-lines.md)
- [ADR-0202](docs/adr/0202-western-primary-direction-arcs.md)
- [ADR-0203](docs/adr/0203-western-tertiary-ii-minor-progressions.md)
- [ADR-0204](docs/adr/0204-western-tertiary-ii-progression-range-search.md)
- [ADR-0205](docs/adr/0205-western-profections-thirteen-divisions.md)
- [ADR-0206](docs/adr/0206-western-fixed-star-rise-set.md)
- [ADR-0207](docs/adr/0207-western-fixed-star-aspects.md)
- [ADR-0208](docs/adr/0208-western-fixed-star-pair-aspects.md)
- [ADR-0209](docs/adr/0209-western-solar-profections.md)
- [ADR-0210](docs/adr/0210-western-midpoint-dials-45-225.md)
- [ADR-0211](docs/adr/0211-western-midpoint-opposite-aspects.md)
- [ADR-0212](docs/adr/0212-western-firdaria-ab-subperiods.md)
- [ADR-0213](docs/adr/0213-western-local-space-lines.md)
- [ADR-0214](docs/adr/0214-western-parans.md)
- [ADR-0215](docs/adr/0215-western-auxiliary-points.md)
- [ADR-0216](docs/adr/0216-ayanamsa-sidereal-zodiac.md)
- [ADR-0217](docs/adr/0217-western-solar-proximity.md)
- [ADR-0218](docs/adr/0218-western-void-of-course-moon.md)
- [ADR-0219](docs/adr/0219-western-planetary-joys-and-sect.md)
- [ADR-0220](docs/adr/0220-western-true-lilith-and-perigee.md)
- [ADR-0221](docs/adr/0221-western-halb-hayz.md)
- [ADR-0222](docs/adr/0222-western-planetary-phases.md)
- [ADR-0223](docs/adr/0223-western-accidental-dignities.md)
- [ADR-0224](docs/adr/0224-western-accidental-aspects-besieging.md)
- [ADR-0225](docs/adr/0225-western-dignity-totals.md)
- [ADR-0226](docs/adr/0226-western-degree-and-house-almutens.md)
- [ADR-0227](docs/adr/0227-western-ephemeris-accidental-dignities.md)
- [ADR-0228](docs/adr/0228-western-void-of-course-lilly-orb.md)
- [ADR-0229](docs/adr/0229-western-ephemeris-dignity-totals.md)
- [ADR-0230](docs/adr/0230-western-benefic-besiegement.md)
- [ADR-0231](docs/adr/0231-western-sidereal-chart.md)
- [ADR-0232](docs/adr/0232-western-chart-options-sidereal-mode.md)
- [ADR-0233](docs/adr/0233-western-al-biruni-besiegement.md)
- [ADR-0234](docs/adr/0234-western-al-biruni-ray-besiegement.md)
- [ADR-0235](docs/adr/0235-western-enclosure-interventions.md)
- [ADR-0236](docs/adr/0236-western-containment.md)
- [ADR-0237](docs/adr/0237-western-unmitigated-besiegements.md)
- [ADR-0238](docs/adr/0238-western-medieval-profection-aspects.md)
- [ADR-0239](docs/adr/0239-western-medieval-profection-points.md)
- [ADR-0240](docs/adr/0240-western-medieval-profection-angle-aspects.md)
- [ADR-0241](docs/adr/0241-western-vehlow-meridian-house-systems.md)
- [ADR-0242](docs/adr/0242-western-pullen-sinusoidal-house-systems.md)
- [ADR-0243](docs/adr/0243-western-medieval-profection-lot-aspects.md)
- [ADR-0244](docs/adr/0244-western-medieval-profection-hermetic-lot-aspects.md)
- [ADR-0245](docs/adr/0245-western-extended-midpoints-with-hermetic-lots.md)
- [ADR-0246](docs/adr/0246-western-extended-midpoint-aspects.md)
- [ADR-0247](docs/adr/0247-western-extended-dial90-midpoint-tree.md)
- [ADR-0248](docs/adr/0248-western-extended-folded-midpoint-dials.md)
- [ADR-0249](docs/adr/0249-western-void-of-course-moiety.md)
- [ADR-0250](docs/adr/0250-western-midpoint-to-midpoint-aspects.md)
- [ADR-0251](docs/adr/0251-western-firdaria-node-subperiods.md)
- [ADR-0252](docs/adr/0252-western-extended-midpoint-to-midpoint-aspects.md)
- [ADR-0253](docs/adr/0253-western-astrocartography-place-proximities.md)
- [ADR-0254](docs/adr/0254-western-midpoint-to-midpoint-opposite-pole.md)
- [NOTICE.md](NOTICE.md)
