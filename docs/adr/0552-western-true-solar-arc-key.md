# ADR-0552：西洋真太阳弧（True Solar Arc in RA）主限时间键

- 状态：已接受（2026-12-31）
- 实现状态（2026-12-31）：新增 `include/qizheng/western_keys.hpp` 与
  `src/ephemeris/western_keys.cpp`（属 `qizheng_ephemeris`），提供
  `TrueSolarArcMapping`、`TrueSolarArcPairMapping` 与
  `true_solar_arc_mapping`（显式参数重载、`Chart` 重载）及
  `true_solar_arc_pair_mapping`；应用新增
  `WesternTrueSolarArcDirectionsViewModel` 与
  `make_western_true_solar_arc_directions_view_model`、只读 LAP 状态
  `state.true_solar_arc_directions`/`_list`；测试见
  `tests/chart_jpl_test.cpp`（真实 DE440s）与 `app/tests/app_test.cpp`；
  同步 `docs/WESTERN.md`、`docs/APP.md`、`docs/LAP.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不改既有
  `PrimaryDirectionOptions`、既有主限函数、`Chart`、页面或视觉
- 范围：上述源文件与文档、`CMakeLists.txt`（把新源文件加入
  `qizheng_ephemeris`）；不新增星历数据或页面
- 关联：主限既有选项见 ADR-0202/ADR-0264，具名静态键 Ptolemy/Naibod/
  Cardan 见 [ADR-0455](0455-western-primary-direction-time-key.md) 与
  [ADR-0456](0456-western-primary-direction-cardan-time-key.md)

## 背景

公开站点功能对照（`docs/THIRD-PARTY-GAP.md` 第 8 节）把“真太阳弧”列为主限
八种换算键之一，而本仓库此前只有固定速率键（Ptolemy 1°/年、Naibod、
Cardan）或自定义固定 `arc_deg_per_year`。按 Makransky《Primary
Directions》第 III 章公开定义（Placidus' method, True Solar Arc in RA），
真太阳弧键以次限推进太阳的真实赤经运动计时：每一天的推进对应人生一年，
不是固定速率除法。既有 `PrimaryDirectionOptions` 只支持固定速率，因此
新增独立的星历时间映射 API，可把任意主限算出的弧转换成年数与日期。

## 决定

1. 公式与符号（自行按定义实现，仅参考公开数学概念）：
   - 基准为 `natal_jd_tdb` 与归一到 `[0,360)` 的本命太阳视赤经 `RA_sun`；
   - 顺向弧 `arc_deg > 0` 的连续目标赤经 `target_ra = RA_sun + |arc_deg|`，
     在 `jd > natal_jd_tdb` 区间求太阳视赤经到达 `target_ra` 的星历时刻
     `reach_jd_tdb`；逆向弧 `arc_deg < 0` 的目标赤经为 `RA_sun − |arc_deg|`，
     在 `jd < natal_jd_tdb` 区间（对应逆向次限推进计时）求 `reach_jd_tdb`；
   - 星历经过天数幅值 `days = |reach_jd_tdb − natal_jd_tdb|`，按 1 星历天
     = 1 岁映射为年龄：`years = sign(arc_deg) * days`（`arc == 0` 时全 0）；
     事件在人生时间轴上的 TDB 为
     `event_jd_tdb = natal_jd_tdb + years * year_days`（`year_days` 默认
     365.2422）；`reach_jd_tdb` 与 `event_jd_tdb` 明确分开；
   - `target_longitude_deg` 取 `reach_jd_tdb` 时刻的太阳实际视黄经
     （`[0,360)`），便于按黄经核对。
2. 单调连续求根：不直接在超宽时间窗内对带 0/360 回绕的黄经二分，而定义
   连续太阳赤经 `ra_cont(jd) = RA_sun + (jd − natal) * (360/365.2422) +
   remainder(ra_eph(jd) − 趋势, 360)`（太阳相对匀速的赤经偏离全年不超过
   约 ±3°，远小于 ±180°，故 `remainder` 恒为偏差本身，函数严格单调连续），
   再在 `[natal + max(0, 0.88A − 2), natal + 1.12A + 2]` 型窗口（逆向镜像）
   内二分至 `≤ 1e-9` 天；未夹住自动扩窗重试，最多 5 次。支持
   `0 ≤ |arc_deg| ≤ 36000` 度（约 100 圈）。
3. 公开 API（`include/qizheng/western_keys.hpp`）：
   - `true_solar_arc_mapping(provider, natal_jd_tdb, natal_sun_ra_deg,
     obliquity_deg, arc_deg, year_days)`；
   - `true_solar_arc_mapping(provider, chart, arc_deg, year_days)`：由
     `Chart` 太阳黄经/黄纬与真黄赤交角求 `RA_sun`；
   - `true_solar_arc_pair_mapping(provider, chart, direct_arc_deg,
     converse_arc_deg, year_days)`：要求输入两弧非负有限，分别用
     `+direct_arc_deg` 与 `-converse_arc_deg` 求顺逆映射；
   - 校验与错误统一带 `true solar arc time key` 上下文；不修改 `Chart`。
4. 应用视图与只读 LAP：
   - `make_western_true_solar_arc_directions_view_model(provider, chart,
     options, year_days)` 先以 `options.frame` 调 Placidus 星体间主限取
     底层弧，再对每条弧调 `true_solar_arc_pair_mapping`；条目
     `太阳→月亮 直接 0.122° 0.117 年 逆向 0.122° 0.117 年`（弧为底层弧
     三位小数，年数为真太阳弧三位小数、逆向取非负），摘要
     `十曜 · 90 条主限真太阳弧方向`；失败前缀
     `True solar arc direction view: `；
   - `WesternViewModel` 新增 `true_solar_arc_directions` 可选字段，主程序
     初始建盘与每次重建后以默认 `year_days` 构建（失败打印
     `真太阳弧主限视图失败` 并留空）；只读 LAP
     `state.true_solar_arc_directions`（`真太阳弧主限`）与 `_list`
     （`真太阳弧主限列表`）。不改页面、盘种或视觉。
5. 验证：真实 DE440s（北京本命）核对每个正逆弧在 `reach_jd_tdb` 处的
   provider 太阳赤经与 `target_ra_deg` 同余（误差 < 1e-5°）、黄经与
   `target_longitude_deg` 一致（< 1e-9°）、正逆符号与 `event_jd_tdb`；
   物理锚点 `arc = 360°` 耗时为 1 回归年（实测 365.240679 天）；16.1° 弧
   实测 15.034667 岁，与固定 1°/年不同；`arc = 0`、自定义 `year_days`、
   两版重载一致性、全套非法输入报错。真实 LAP 读取摘要 `十曜 · 90 条主限
   真太阳弧方向`、90 条 4227 字符（首条 `太阳→月亮 直接 0.122° 0.117 年
   逆向 0.122° 0.117 年`，末条 `冥王星→海王星 直接 4.427° 4.195 年 逆向
   4.427° 4.252 年`），无 `qizheng_app` 残留。
6. 三套构建（含严格告警构建 `-Wall -Wextra -Wpedantic`）零告警；CTest
   19/19、20/20、20/20（`qizheng.western` 2.11 秒、`qizheng.chart_jpl`
   4.28 秒、`qizheng.app` 8.49 秒）；文档相对链接 6748 个 0 缺失；
   `git diff --check` 通过。
7. 兼容性：只新增源文件、符号、可选视图字段与只读 LAP 状态；既有
   `PrimaryDirectionOptions`、静态时间键、主限函数、页面与视觉不变。
   不含黄道黄经口径太阳弧键、其他时间键变体或独立时间键设置页面。

## 参考

- Bob Makransky, *Primary Directions: A Primer of Calculation*, Chapter III
  (Placidus' method / True Solar Arc in RA) 的公开定义（1 星历天 = 1 岁，
  按次限太阳每日真实赤经运动计时）；自行实现，未复制代码、数据或文字。
- ADR-0455、ADR-0456 的静态时间键与本仓库 TDB 映射约定。
