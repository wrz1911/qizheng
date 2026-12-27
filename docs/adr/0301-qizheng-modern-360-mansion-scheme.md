# ADR-0301：七政现代 360° 宿度（以标准今距星日期黄经定界）

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：在 `qizheng/mansion_star.hpp` /
  `src/ephemeris/mansion_star.cpp` 新增
  `modern_mansion_start_longitudes_deg(jd_tdb)` 与
  `locate_modern_mansion(apparent_ecliptic_longitude_deg, jd_tdb)`；
  实现位于 `qizheng_ephemeris` 目标；新增 `tests/mansion_star_test.cpp`
  测试块与文档；不修改既有授时历 `locate_mansion`、
  `mansion_start_longitudes_deg`、`MansionScheme`、`Chart`、盘面或 LAP
- 范围：`include/qizheng/mansion_star.hpp`、
  `src/ephemeris/mansion_star.cpp`、`tests/mansion_star_test.cpp`、
  `docs/MANSIONS.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`
- 承接：[ADR-0001](0001-license-ephemeris-data.md) 的 GoodStar /
  何柏良星表许可链、[docs/MANSIONS.md](../MANSIONS.md) 的授时历宿度与
  距星口径，以及 [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 3 节
  “现代 360 宿度作为可选宿制（须用公开星表与岁差公式重新推导）”
- 决定：以标准今距星（GoodStar 今距星）的日期真黄道视黄经为各宿起点，
  构成独立的现代 360° 宿度领域 API；只采用 `MansionStarSet::Standard`，
  不动 `MansionScheme`，不接入 `Chart`/界面

## 背景

缺口清单第 3 节记 qizheng 宿度为“授时历古度 + GoodStar 宿度”，第三方为
“现代 360° 宽度表 + 角宿一岁差锚点”，并建议若提供现代 360° 宿度应以公开
星表与岁差公式重新推导、不采用第三方表。本库已有 28+2 距星的 ICRS J2000
星表（何柏良 CC BY 4.0，GoodStar 整理，CC BY 4.0）与日期真赤道位置
`mansion_star_position`（年自行 + IAU 2006 岁差 + IAU 2000B 章动），以及
`earth_orientation` 的真黄赤交角；据此可自行定义现代 360° 宿度。

授时历宿度位于 `qizheng_core`（`MansionScheme::Shoushi`），而距星位置与
TDB↔UT1/TT 换算位于 `qizheng_ephemeris`；现代宿度需要后者，因此不扩展
`MansionScheme`，而是作为星历层独立入口提供，保持核心层不依赖时间尺度
换算。

## 决定

1. 在 `qizheng/mansion_star.hpp` 新增（实现位于 `qizheng_ephemeris`）：
   - `modern_mansion_start_longitudes_deg(jd_tdb)`：返回 28 宿起点在日期
     真黄道/真春分点下的视黄经，下标与 `Mansion` 枚举顺序一致：
     - 对每颗**标准今距星**用 `mansion_star_position(..., Standard)` 得
       日期真赤道 RA/δ；
     - 由 `tt_jd_from_tdb`/`ut1_jd_from_tdb` 与 `earth_orientation` 得日期
       真黄赤交角 ε；
     - 用 `λ = atan2(cosδ sinα cosε + sinδ sinε, cosδ cosα)` 转为真黄道
       视黄经，归一 [0,360)；
     - 校验各宿界按宿序递增（每段沿黄经方向宽度为正）且合计 360°，否则
       返回错误（`modern mansion start longitudes` 上下文）；
   - `locate_modern_mansion(apparent_ecliptic_longitude_deg, jd_tdb)`：
     把日期真黄道视黄经归入现代宿度，每宿从本宿距星起点沿黄经递增方向
     到下宿起点，起点属于该宿、终点属于下宿（边界 1e-12° 内归到起点）；
     返回 `MansionPosition`（宿、360 度制入宿度与古度
     `degree × 365.2575 / 360`）；黄经不被任何宿区间覆盖时报错
     （`modern mansion position` 上下文）。
2. 约定与边界：
   - 只采用 `MansionStarSet::Standard`（标准今距星）。授时历觜/参异说
     （`ShoushiHistorical`）的两颗星在现代黄经下排序相反（参先于觜），
     不能按宿序构成正的 360° 宿界，因此本口径不提供该异说变体；
   - 距星位置沿用既有 `mansion_star_position` 口径：J2000 ICRS + 线性
     年自行 + IAU 2006 岁差 + IAU 2000B 章动与框架偏差；不含周年光行差、
     视差、引力偏折与径向速度透视加速；
   - 不修改 `locate_mansion`/`mansion_start_longitudes_deg`、
     `MansionScheme`、`Chart`、星格、界面或 LAP，不新增数据文件或依赖；
   - 需要 `Qizheng::Ephemeris`（仅链接 `Qizheng::Core` 时不可用）。
3. 输入校验：`jd_tdb` 有限、TDB→UT1/TT 与 `earth_orientation` 成功且真
   黄赤交角在 (0,90)、距星位置有限；`locate_modern_mansion` 还要求输入
   黄经有限。

## 验证

- `tests/mansion_star_test.cpp` 新增块：
  - 在 1900、J2000、2025 三个时刻的 28 个起点：每项在 [0,360)、相邻
    宽度为正且合计 360°（1e-9°）；
  - 用以 `mansion_star_position` 与 `earth_orientation` 独立重算的
    RA/δ→λ 公式逐宿核对（1e-10°）；
  - 对 2025 时刻逐宿核对：起点归入本宿且入宿度 0；中点入宿度 =
    宽度/2 且古度 = 度 × 365.2575/360；紧邻下宿起点前 1e-6° 归本宿、
    之后 1e-6° 归下宿且入宿度 1e-6°；黄经 +360° 后结果不变；
  - 错误路径：非有限 `jd_tdb`、非有限黄经；
  - 既有 28 颗距星在 Skyfield 参考值下的赤经/赤纬校验与授时历异说
    校验继续通过；
- 三套构建、CTest（19/19、20/20、20/20）、LAP 冒烟、文档链接与
  `git diff --check` 全部通过。

## 后果

- 七政宿度除授时历黄道宿度外新增“现代 360° 宿度”独立领域 API；不进入
  `MansionScheme`、`Chart`、星格/界面/LAP（应用层环层与输入选择器需人工
  配合视觉细节）。
- 未实现：第三方“角宿一岁差锚点”具体口径、授时历觜/参异说的现代变体、
  其他星表/岁差口径、现代宿度的宿度主/星格接入、页面或 LAP。

## 来源与边界

距星数据为 GoodStar `qizheng-data` v1.0.0 的 `mansion-stars.json`（CC BY
4.0，署名 GoodStar 与何柏良《中国古代天文基本参考星表》，DOI
10.12149/100877）；位置归约沿用 `mansion_star_position` 与
`earth_orientation`；公式为公开球面坐标变换；不采用、不复制第三方现代
360° 宽度表或代码。
