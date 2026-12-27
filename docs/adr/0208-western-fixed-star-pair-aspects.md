# ADR-0208：西洋固定恒星之间相位

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：新增 `FixedStarPairAspectOptions`、
  `FixedStarPairAspect`、`FixedStarPairAspectSet` 与
  `fixed_star_pair_aspects`；复用上一轮抽取的共享相位核心；不修改
  `Chart`、既有恒星/盘点相位、盘种、应用界面、LAP 或截图
- 范围：`include/qizheng/western_stars.hpp`、
  `src/ephemeris/western_stars.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`；不新增星历、数据文件、依赖或页面
- 承接：[ADR-0192](0192-western-fixed-stars.md) 的固定恒星目录/视位置、
  [ADR-0207](0207-western-fixed-star-aspects.md) 的恒星—盘点相位与共享
  相位核心，以及 [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 20 域
  “恒星”的恒星之间相位缺口
- 决定：为 60 颗固定恒星增加两两黄经相位（含合相），默认沿用现有主相位
  容许度；每对只报告一条最佳启用相位

## 背景

[第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 20 域已有固定恒星目录、
日期视位置、恒星—盘点相位与每日升落，但仍缺“恒星之间相位”。上一轮
已把相位表、`AspectOrbs` 校验与“每对取最佳相位”抽成内部
`western_aspect_core.hpp`；本轮直接复用，不引入新的相位定义或数据。

## 决定

1. 新增 `FixedStarPairAspectOptions { AspectOrbs aspect_orbs{}; }`，默认
   沿用 `AspectOrbs` 的五项主相位容许度；次相位在显式赋非负值后参与。
2. 新增 `FixedStarPairAspect`：`first`、`second`（`first < second`，
   恒星枚举序）、`kind`、`exact_angle_deg`、`separation_deg` 与
   `orb_deg`；新增 `FixedStarPairAspectSet`，保存采用的 `AspectOrbs`
   与 `aspects`。
3. 新增
   `fixed_star_pair_aspects(provider, jd_tdb, options)`：
   - 在 `jd_tdb` 一次求全部 60 颗恒星的视黄经并缓存；
   - 对 `first < second` 的每一对，在所有已启用相位中取
     `|实际角距 − 精确相位角|` 最小的一条，且不超过对应容许度；同差按
     `AspectKind` 顺序取前者；
   - 只判断恒星之间黄经相位，不判断黄纬、落宫、恒星与盘点的相位或
     入相/出相；不修改 `Chart`；
   - 结果按 `first`、再按 `second` 的恒星枚举序排列，每对至多一条。
4. 时间非有限、`aspect_orbs` 非法或 provider 失败时返回错误，错误带
   `fixed star pair aspects` 上下文；不要求 `Chart`、宫头、地点、
   地球定向或星体速度。
5. 不实现更多恒星、恒星黄纬相位、入相/出相、恒星—盘点/角度相位
   （另由 `fixed_star_aspects` 提供）、偕日升落/偕日合、恒星环/页面或
   LAP；不修改既有 `fixed_star_contacts`/`fixed_star_aspects`。

## 依据

- 固定恒星的 BSC5 子集、日期视位置沿用
  [ADR-0192](0192-western-fixed-stars.md)；不新增数据或归约模型；
- 11 种相位、`AspectOrbs` 默认值与最佳相位匹配沿用主盘公开相位定义与
  [ADR-0207](0207-western-fixed-star-aspects.md) 抽取的共享内部核心；
  本仓库只按既有相位角与容许度自行实现，不复制第三方代码、星表或相位表。

## 验证

- `qizheng.chart_jpl` 用真实 DE440s 在 `kJd` 核对：
  - 默认与启用半六合/半刑/补八分相两组选项下，独立重算全部
    60×59/2 对恒星的最佳相位，逐项比较排序、`first < second`、类型、
    精确角、实际角距与 `orb_deg`；
  - 已知星对：Regulus–Spica 默认六合（≤6°）、Regulus–Vega 启用补八分相、
    Antares–Spica 启用半刑；
  - 默认不携带次相位容忍度、自定义选项正确记录；错误路径覆盖负次相位
    容忍度、非有限时间与 provider 失败。
- 三套构建零警告、CTest（18/18、19/19、19/19）与全部 29 条 LAP 通过；
  本地 Markdown 链接无缺失，应用界面与截图未改动。

## 后果

- 第 20 域“恒星”增加恒星之间黄经相位，仍为“部分”；仍缺更多恒星、
  黄纬相位、入相/出相、偕日升落/偕日合、恒星环/页面；25 域总体计数
  保持**完整 8、部分 17、缺 0**；
- 恒星—盘点相位、合相专用接触与恒星每日升落接口保持不变；
- 恒星之间相位与盘点相位共享同一相位表/容许度/最佳匹配，后续扩展
  相位表时只改共享核心即可。

## 来源与边界

本 ADR 只使用公开 BSC5 恒星数据与本仓库既有相位定义。没有引入新的
星历、数据表、表格、示例或运行时依赖；不声称与任何商业软件的恒星
相位容许度、排序、相位名称或页面一致。
