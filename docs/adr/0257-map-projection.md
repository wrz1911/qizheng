# ADR-0257：地图投影（等距圆柱/墨卡托）供 ACG 线使用

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：新增 `MapProjection`、`MapViewport`、`MapPoint`、
  `map_projection_name`、`project_map_point`、`project_map_path`；
  头文件 `include/qizheng/map_projection.hpp`，实现
  `src/map_projection.cpp`（`qizheng_core`）；不修改 `Chart`、既有 ACG/
  地方空间线/Parans/盘种/界面/LAP
- 范围：`include/qizheng/map_projection.hpp`、`src/map_projection.cpp`、
  `CMakeLists.txt`、`tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`；不新增星历、数据文件或依赖
- 承接：[ADR-0201](0201-western-astrocartography-lines.md)、
  [ADR-0253](0253-western-astrocartography-place-proximities.md) 与
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 23 域“ACG/幸运地图”的
  “地图投影”缺口
- 决定：提供通用的经纬度点/折线投影（等距圆柱与墨卡托），不包含城市库、
  页面绘制、地图底图或 LAP

## 背景

占星地理线（`western::astrocartography`）已经给出十曜的 MC/IC/AC/DC
地理线，每条线是 `std::vector<GeoLocation>`（纬度递增、经度在
`(-180, 180]`），地点最近距离接口则消费调用方的经纬度列表。缺口清单指出
尚无地图投影，因而无法把地理线或地点稳定地映射到平面（例如页面坐标或
地图画布）。投影是纯几何换算，不依赖星历、文化数据或第三方地图资源；
把它放在 `qizheng` 命名空间，可同时服务 ACG、地方空间线和未来的城市/地点
叠加。

## 决定

1. 新增 `MapProjection`：`Equirectangular`（等距圆柱）与 `Mercator`
   （墨卡托）；`map_projection_name` 返回“等距圆柱”“墨卡托”，未知枚举
   为空。
2. 新增 `MapViewport`（默认 `[-180, 180] × [-80, 80]`）：要求四个值有限、
   `west < east`、经度跨度不超过 360°、`south < north`、纬度范围在
   `[-90, 90]`；墨卡托要求视口纬度严格在 `(-90, 90)` 内。
3. 新增 `MapPoint`：`x` 向东、`y` 向南（屏幕坐标），视口内为 `[0, 1]`。
   - 经度先按 360° 周期归一到 `[west, west + 360°)` 再映射：
     `x = (wrapped - west) / (east - west)`；整圈视口下 x 在 `[0, 1)`，
     部分视口下视口外经度给出 x ≥ 1，由调用方裁剪；
   - 纬度不环绕：等距圆柱 `y = (north - lat) / (north - south)`；
     墨卡托 `y = (M(north) - M(lat)) / (M(north) - M(south))`，
     `M(φ) = ln(tan(π/4 + φ/2)) = asinh(tan φ)`；视口外纬度给出 `[0, 1]`
     之外的 y；
   - 等距圆柱接受 `[-90, 90]`；墨卡托要求输入纬度在 `(-90, 90)`。
4. 新增 `project_map_point(location, projection, viewport = {})` 与
   `project_map_path(path, projection, viewport = {})`。折线逐点按上述规则
   投影；相邻点经度先按 360° 周期归一，若差超过 180°，把当前点经度调整
   ±360° 使该段走较短弧。因此跨 ±180° 的折线在平面内连续，x 可超出
   `[0, 1]`（不裁剪）。空折线返回空结果。
5. 错误带 `map projection` 上下文：非法枚举、非有限视口或坐标、非法视口
   范围、墨卡托纬度不在 `(-90, 90)` 等均显式返回错误，不静默回绕或夹取。
6. 不实现：城市库/名称、地图底图或海岸线数据、椭球测地线、地图瓦片、
   页面对齐/裁剪、ACG 线专用封装（调用方直接把
   `AstrocartographyLine::points` 传入 `project_map_path`）、页面或 LAP。
7. 测试：
   - 桩盘：默认/部分/跨日界线视口、经度回绕、视口外坐标、等距圆柱与
     墨卡托纬度公式、折线跨 ±180° 展开、空折线、非法枚举/视口/坐标错误；
   - `qizheng.chart_jpl`：对真实 DE440s 本命盘生成的 40 条 ACG 线逐点投影，
     折线与单点在 x 模 1 下一致、y 完全一致；中天线经度恒定，墨卡托投影
     下 x 恒定。
8. 不改 `Chart`、既有 ACG/地方空间线/Parans/地点距离、相位、盘种、应用
   界面或截图；应用侧仍未接入地图页面。

## 依据

- 等距圆柱（plate carrée/equirectangular）与墨卡托投影的公开定义参考
  [Equirectangular projection](https://en.wikipedia.org/wiki/Equirectangular_projection)
  与 [Mercator projection](https://en.wikipedia.org/wiki/Mercator_projection)；
  墨卡托纵坐标为 `ln(tan(π/4 + φ/2))`，本仓库用等价的 `asinh(tan φ)` 计算；
- 归一化 `[0,1]` 坐标、y 向南（屏幕坐标）、经度周期回绕与折线最短弧展开
  是本仓库为绘制宿主自行约定的接口口径，不复制任何第三方地图库代码、
  数据表、瓦片或样式资源；
- ACG 线的线型、采样与经度范围沿用 ADR-0201，地点距离沿用 ADR-0253。

## 后果

- 领域层可直接把任意经纬度折线或 ACG 线投影到归一化平面，ACG 地图页面
  可在此之上绘制；第 23 域仍为“部分”，仍缺城市库/名称、与经度无关的
  Parans 纬度带、地图底图与页面/LAP 接入；
- 25 域计数不变；默认参数与既有接口行为不变，只新增公共头、源文件与
  `qizheng_core` 符号；
- 后续如需其他投影（如正射、圆锥），可在同一 `MapProjection` 与
  `MapViewport` 口径上追加，不改变本 ADR 的既有映射。

## 来源与边界

本文只使用公开地图投影定义与既有几何约定；未引入第三方代码、城市数据、
地图图片、瓦片或运行时依赖，也不声称与任何地图库的坐标原点、裁剪、
标注或视觉呈现一致。
