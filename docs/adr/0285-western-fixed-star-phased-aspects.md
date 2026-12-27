# ADR-0285：西洋固定恒星与十曜入相/出相相位

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：新增 `FixedStarPhasedAspectOptions`、
  `FixedStarPhasedAspect`、`FixedStarPhasedAspectSet` 与
  `fixed_star_phased_aspects(provider, chart, options)`；把入相/出相
  判定上移到内部 `western_aspect_core.hpp` 的
  `aspect_core::aspect_application` 供 `phased_aspects` 与本入口共用；
  不修改 `Chart`、既有 `fixed_star_aspects`、应用界面、LAP 或截图
- 范围：`include/qizheng/western_stars.hpp`、
  `src/ephemeris/western_stars.cpp`、`src/western_aspect_core.hpp`、
  `src/western.cpp`、`tests/chart_jpl_test.cpp`、`docs/WESTERN.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增星历、
  数据文件、依赖或页面
- 承接：[ADR-0207](0207-western-fixed-star-aspects.md) 的恒星黄经相位
  匹配与 `AspectOrbs` 容许度、[ADR-0200](0200-western-phased-aspects-body-orbs.md)
  的入相/出相分析，以及 [第三方功能缺口对照](../THIRD-PARTY-GAP.md)
  恒星“入相/出相”缺口
- 决定：新增 `fixed_star_phased_aspects`：恒星视黄经取
  `fixed_star_position`，恒星视黄经速度由 `jd_tdb ± 0.5` 天中心差分
  `remainder(λ₊ − λ₋, 360)` 得到，星体速度取
  `BodyPosition::longitude_speed_deg_per_day`；相位匹配与容许度沿用
  `fixed_star_aspects`；入相/出相与 `phased_aspects` 共用同一
  `aspect_core::aspect_application` 判定

## 背景

固定恒星领域已实现视位置、与本命锚点的黄经相位（`fixed_star_aspects`，
ADR-0207）、合相接触、恒星之间相位、赤纬与黄纬平行/反平行、每日升落/
上下中天、偕日升/没（ADR-0283）与偕日合（ADR-0284）。缺口清单仍记录
“不含 … 入相/出相 …”。

既有 `fixed_star_aspects` 只给出星体—锚点的最佳黄经相位与 `orb_deg`，
不判断相位正在接近还是远离；行星之间的 `phased_aspects`（ADR-0200）
已用双方黄经与黄经速度判定入相/出相，但恒星没有速度字段。本决定以
与行星速度相同的 ±0.5 天中心差分求恒星视黄经速度，并沿用既有
`AspectOrbs` 匹配规则，新增恒星—十曜的入相/出相入口；不改既有
`fixed_star_aspects` 的结构与行为。

## 决定

1. 在 `qizheng/western_stars.hpp` 新增（实现位于
   `qizheng_ephemeris`）：
   - `FixedStarPhasedAspectOptions { AspectOrbs aspect_orbs; }`；
   - `FixedStarPhasedAspect { FixedStar star; Body body; AspectKind kind;
     double exact_angle_deg; double separation_deg; double orb_deg;
     AspectApplication application; }`；
   - `FixedStarPhasedAspectSet { AspectOrbs aspect_orbs;
     std::vector<FixedStarPhasedAspect> aspects; }`；
   - `fixed_star_phased_aspects(provider, chart, options)`。
2. 计算口径：
   - 相位匹配对每颗恒星与十曜（`kBodyOrder`）按 `AspectOrbs` 取
     `|实际角距 − 精确相位角|` 最小者（同差按 `AspectKind` 顺序），
     默认五项主相位、次相位仅在显式赋非负值时启用；每对至多一条；
   - 恒星视黄经取 `fixed_star_position(provider, star,
     chart.request.jd_tdb)`；恒星速度取
     `fixed_star_position(provider, star, jd_tdb ± 0.5)` 的黄经差
     `remainder(λ₊ − λ₋, 360)`（度/天）；星体速度取
     `BodyPosition::longitude_speed_deg_per_day`；
   - 入相/出相与 `phased_aspects` 一致：残差在 1e-12° 内或相对速度为
     零时为 `Neither`；残差与相对速度符号相反（角距在减小）为
     `Applying`，同号（角距在增大）为 `Separating`；
   - 结果按恒星枚举序、再按 `kBodyOrder` 排列，不含上升/中天锚点
     （其速度口径未在本入口定义）。
3. 边界：
   - 只读取本命 TDB、十曜黄经与速度；十曜须齐全且黄经/速度有限；
   - 容许度须合法；provider 失败或恒星位置失败时返回错误，错误带
     `fixed star phased aspects` 上下文；
   - 不读取上升/中天、宫头、黄纬、地点或地球定向；不修改 `Chart`、
     既有 `fixed_star_aspects`、`phased_aspects`、盘种、界面或 LAP。
4. 内部共享：把原 `src/western.cpp` 匿名命名空间中的 `aspect_application`
   判定移到 `src/western_aspect_core.hpp` 的 `aspect_core::aspect_application`，
   `phased_aspects` 与本入口共用；`phased_aspects` 的行为与结果不变。
5. 测试（`tests/chart_jpl_test.cpp`，真实 DE440s）：
   - 以 Regulus 视黄经 `r` 构造合成盘：太阳 `r+90`（刑，精确）、月亮
     `r+118`（拱，残差 2°）、水星 `r+62`（六合，残差 2°）、金星
     `r+180`（冲，精确），期望精确者为 `Neither`，月亮（角距减小）为
     `Applying`，水星（角距增大）为 `Separating`；火星 `r+30` 与木星
     `r+32` 在默认主相位下不报告；
   - 显式 `semi_sextile_deg = 1.0` 时火星报告半六合、木星（残差 2°）
     不报告；
   - 与 `fixed_star_aspects` 的十曜锚点（排除上升/中天）条数一致；
   - 错误路径覆盖负/非有限容许度、缺星体、非有限星体黄经/速度、非有限
     本命 TDB 与 provider 失败。
6. 三套构建零告警，CTest 18/18、19/19、19/19，LAP 冒烟通过，文档链接
   扫描无缺失，`git diff --check` 通过。

## 后果

- “入相/出相”在恒星—十曜黄经相位补齐；既有 `fixed_star_aspects` 与
  `phased_aspects` 的输出不变；上升/中天锚点、黄纬/赤纬/黄纬相位的
  入相/出相、恒星之间入相/出相、视差/引力偏折与页面/LAP 仍未实现。
- 恒星速度口径为线性自行+光行差+岁差/章动下的中心差分，不含径向速度
  引起的透视加速或轨道周期项；与恒星位置同源。

## 来源与边界

相位匹配与 `AspectOrbs` 沿用 [ADR-0207](0207-western-fixed-star-aspects.md)；
入相/出相判定沿用 [ADR-0200](0200-western-phased-aspects-body-orbs.md)
的 `phased_aspects`；恒星位置与速度中心差分沿用
[ADR-0192](0192-western-fixed-stars.md) 的 `fixed_star_position`；
不复制第三方代码、数据表或字符串。
