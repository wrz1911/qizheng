# ADR-0220：西洋真莉莉丝与月球近地点

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：`LunarPoints` 新增 `true_apogee_deg`；
  `LunarPointKind` 追加 `TrueLilith`、`MeanPerigee`、`TruePerigee`；
  `LunarPointSet::positions` 扩展为六点；`lunar_point_positions` 与
  `lunar_point_name` 覆盖六点；位于 `qizheng_ephemeris` 与
  `qizheng::western`；不修改 `Chart`、盘种、应用界面、LAP 或截图
- 范围：`include/qizheng/astro.hpp`、`include/qizheng/ephemeris.hpp`、
  `include/qizheng/western.hpp`、`src/ephemeris/reduction.cpp`、
  `src/western.cpp`、`tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `tests/jpl_test.cpp`、`tests/chart_test.cpp`、`app/tests/app_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`；不新增星历、数据文件、依赖或页面
- 承接：[ADR-0158](0158-western-lunar-points.md) 的交点与平莉莉丝虚点，
  以及 [第三方功能缺口对照](../THIRD-PARTY-GAP.md) “星体与点”中的
  “真莉莉丝、近地点”缺口
- 决定：真莉莉丝由月球瞬时地心位置/速度求密切轨道远地点（使用 DE440
  地月引力常数和与真交点相同的岁差/章动归算）；平/真近地点分别由平/
  真远地点加 180° 得到

## 背景

[第三方功能缺口对照](../THIRD-PARTY-GAP.md) 的“星体与点”条目指出，已有
南北交点与平莉莉丝 API，但仍无真莉莉丝（True Lilith）与近地点。公开
资料把真莉莉丝解释为月球瞬时轨道的**密切远地点**（osculating apogee），
而不是小行星莉莉丝，也不是平莉莉丝（平远地点）。近地点（Perigee）是
月球轨道离地球最近的点，传统上作为远地点的 180° 对点；因此有平近地点
与真近地点两种口径，分别对应平远地点与密切远地点。

本仓库已有 `LunarPoints` 的真/平交点与平远地点，并已用 DE440 地心月球
状态计算真交点。本轮在同一状态与同一 date 岁差/章动归算下补充密切
远地点，再派生两种近地点；不引入外部星历、外部星表或解释文本。

## 决定

1. 在 `qizheng::LunarPoints` 追加 `true_apogee_deg`（真黄道/真春分点，
   日期），并在 `EphemerisProvider::lunar_points` 的契约中说明必须
   返回它；字段保留默认初始化以兼容已有聚合构造，但需要真莉莉丝/真
   近地点的 provider 必须正确填充。
2. 在 `src/ephemeris/reduction.cpp` 的 `lunar_points` 中由地心月球状态
   求密切远地点：
   - `r`/`v` 为月球相对地球的位置与速度；
   - `h = r × v`；
   - 取 DE440 地月引力常数 `G(M_Earth + M_Moon) =
     403503.235625 km³ s⁻²`（转换为 `km³ day⁻²`）；
   - 偏心率向量 `e = (v × h)/μ − r/|r|`，指向近地点；取
     `-normalize(e)` 为远地点方向；
   - 与真交点相同，用 ICRF→date 岁差/章动矩阵转到真赤道，再用真黄赤
     交角转到真黄道并取黄经；
   - `h` 或 `e` 退化时返回错误。
3. `LunarPointKind` 追加 `TrueLilith`、`MeanPerigee`、`TruePerigee`；
   `LunarPointSet::positions` 固定为北交点、南交点、莉莉丝、真莉莉丝、
   近地点、真近地点六点；前三点语义与旧实现完全相同。平近地点为
   `mean_apogee_deg + 180°`，真近地点为 `true_apogee_deg + 180°`。
4. 速度沿用已有的三点中心差分：provider 在 `jd_tdb` 与
   `jd_tdb ± 0.5` 天调用，每个虚点分别对中心/前/后黄经求
   `remainder` 差；速度 < 0 标为逆行。六个点都要求三条黄经有限。
5. `lunar_point_name` 返回“北交点”“南交点”“莉莉丝”“真莉莉丝”
   “近地点”“真近地点”，未知枚举为空；`lunar_point_positions` 需要宫头
   有限且覆盖六个点。空间坐标、交点取法、宫头或 provider 非法时返回
   错误，不静默落宫。
6. 不修改 `Chart`、相位、宫位表、盘种、应用界面或 LAP；不包含解释
   “真莉莉丝”的其他算法（如插值/平滑远地点）、其他虚点（凯龙、小行星、
   地球等）、日月中点或页面。

## 验证

- 桩测试：
  - 测试 provider 在基准时刻给出平远地点 236.662567°、速度 0.11°/天，
    真远地点 250°、速度 0.2°/天；核对六点顺序、黄经、速度、逆行、
    星座/度数与宫位，以及六个名称和未知枚举空名称；
  - 核对真/平两种交点取法下前三点不变，新增三点与交点取法无关；
  - 非有限真远地点返回错误；其余时间、宫头、provider 失败与非有限
    黄经路径沿用原有覆盖。
- 真实 DE440s：
  - 在本命盘核对六点与 provider 的平/真远地点、交点黄经一致，速度由
    provider 三点中心差分独立重算，并核对星座与落宫；
- `jpl_test`：
  - 在 J2000 用 `geocentric_state` 的月球位置/速度独立计算
    `h = r × v`、`e = (v × h)/μ − r/|r|` 与远地点方向，转 J2000 黄道
    后与 provider 的 `true_apogee_deg` 对照；允许岁差/章动/框架差的小量
    （阈值 0.2°），用于检查偏心率向量公式与 μ 的符号/数量级。
- 三套构建零警告、CTest（18/18、19/19、19/19）与应用 LAP 启动/输入
  面板状态冒烟通过；此前 29 条临时 LAP 脚本在本机重启后已被清理，本轮
  未逐条重跑；应用 CTest 19/19 覆盖交互，且本轮未修改应用界面。本地
  Markdown 链接无缺失，应用界面与截图未改动。

## 后果

- “星体与点”补入真莉莉丝与平/真近地点；仍为“部分”，因为凯龙、小行星、
  地球、日月中点、真莉莉丝的其他算法与 Chart/盘面/LAP 接入尚未实现；
- 25 域总体计数保持**完整 8、部分 17、缺 0**；既有北/南交点、平莉莉丝
  与辅助点 API 的字段语义和前三个位置不变；
- `LunarPoints`/`LunarPointSet` 的结构大小发生变化，属于源级扩展；
  旧 provider 若仍只填三个字段，其真远地点默认为 0，调用真莉莉丝/真
  近地点会得到错误结果，因此 provider 文档与测试桩已同步更新；
- 真莉莉丝是密切远地点，可能比平滑/插值远地点摆动更大；本结果不声称
  与所有软件的“真莉莉丝”一致。

## 来源与边界

- 真莉莉丝为月球瞬时状态求密切轨道远地点的公开定义，参考
  [Ephemera 指南 — Lunar nodes and Lilith](https://github.com/intellecat/ephemera/blob/0cc1afe8f134359343d98757271a80ffdd64e493/docs/guide.md)
  与 [Interpolated Lunar Apogee and Perigee](https://raw.githubusercontent.com/g-battaglia/libephemeris/12f0d958eb4aa15bfc381ff8cade71e8291b96a8/docs/INTERPOLATED_APOGEE.md)；
- 地月引力常数取 JPL DE440/DE441 论文表 2：Park et al. (2021),
  *The JPL Planetary and Lunar Ephemerides DE440 and DE441*,
  DOI <https://doi.org/10.3847/1538-3881/abd414>；
- 岁差/章动矩阵、真黄道转换与平/真交点沿用本仓库既有归算；
- 本仓库按公开定义自行设计偏心率向量求解、六点 API 与验证，不复制
  其代码、数据表、字符串表或软件资源；其他真莉莉丝算法、凯龙/小行星、
  盘面与 LAP 接入不在本轮范围内。
