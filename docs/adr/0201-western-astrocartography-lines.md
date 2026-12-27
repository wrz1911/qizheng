# ADR-0201：西洋占星地理线

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：新增 `AstrocartographyLineKind`、
  `astrocartography_line_kind_name`、`AstrocartographyOptions`、
  `AstrocartographyBody`、`AstrocartographyLine`、
  `AstrocartographySet` 与 `astrocartography`；实现位于
  `qizheng::western` 核心库；不修改 `Chart`、既有相位表/盘种、
  应用界面、LAP 或截图
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、`docs/WESTERN.md`、
  `docs/THIRD-PARTY-GAP.md`、`README.md`、`AGENTS.md`；不新增星历、
  数据文件、依赖或页面
- 后续扩展：[ADR-0213](0213-western-local-space-lines.md) 增加十曜地方
  空间线与球面大圆；[ADR-0214](0214-western-parans.md) 增加本命时刻
  Parans 角线交点；本 ADR 的占星地理线不变
- 承接：[第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 23 域
  “ACG/幸运地图”及 [ADR-0016](0016-western-astrology-and-chart-menu.md)
  的西洋盘范围
- 决定：实现十曜在给定本命时刻的 MC/IC/上升/下降地理线核心；不做
  城市靠近、地图投影、Parans、地方空间线或界面

## 背景

[第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 23 域原为唯一“缺”项：
qizheng 已有本命、流年、推运、返照、关系/组合/时空/马盘等盘种，但没有
“某颗星体在某地成为角点”的地理线。

公开的占星地理（astrocartography）口径把一个给定时刻的星体位置映射到
地球：中天/天底线由星体赤经与格林尼治视恒星时确定，上升/下降线由
各地纬度处星体恰在东方或西方地平线上的时角确定。这个定义只需要星体的
日期真赤道坐标和地球定向，不需要宫位制、本命地点、宫头或相位。

## 决定

1. 新增 `AstrocartographyLineKind`（`Midheaven`、`ImumCoeli`、
   `Ascendant`、`Descendant`）与
   `astrocartography_line_kind_name`（“中天”“天底”“上升”“下降”，
   未知枚举为空）。
2. 新增 `AstrocartographyOptions { max_abs_latitude_deg = 89.0;
   latitude_step_deg = 1.0; }`：
   - 纬度上限南北对称，须有限且位于 `(0, 90)`；默认 `89°` 是本项目
     的采样约定，不是天文常数；
   - 步长为名义最大值，须有限且大于 0；每条线在自身纬度区间内取不超过
     该步长的等距样本，并始终包含区间两端；
   - 单条线超过 20000 个纬度样本时返回错误，避免极小步长导致无界分配。
3. 由 `Chart::bodies` 的视黄经、视黄纬与
   `Chart::orientation::true_obliquity_deg` 求日期真赤道/真春分点的
   视赤经 `RA`（`[0, 360)`）和视赤纬 `δ`（`[-90, 90]`）；以
   `Chart::orientation::gast_deg` 为格林尼治视恒星时。必须使用黄纬参与
   黄赤转换，不能用黄经直接等同于赤经。
4. 对每颗星体，令地理经度东经为正：
   - 中天线经度 `RA - GAST`；
   - 天底线经度 `RA + 180 - GAST`；
   - 上升线在纬度 φ 处取时角 `-H`，下降线取 `+H`，其中
     `cos H = -tan φ tan δ`（`H ∈ [0, 180]`），经度为
     `RA ± H - GAST`；
   - 中天/天底线在 `[-max_abs_latitude_deg, max_abs_latitude_deg]` 内
     逐纬度生成，经度为常数；
   - 上升/下降线只在星体可升落的纬度范围
     `|latitude| <= 90 - |δ|` 与采样上限的交集内生成；区间两端包含
     在内，极圈外不生成点；`|δ| = 90` 时上升/下降线的 `points` 为空。
5. 地理经度统一输出在 `(-180, 180]`；跨 ±180° 的线在相邻采样点按该
   区间回绕，不承诺连续展开的经度分支。这是输出约定，调用方在地图上
   绘制时自行处理跨日界线连接。
6. 结果 `AstrocartographySet` 保存 `gast_deg`、`true_obliquity_deg`、
   采样选项、`bodies` 与 `lines`：
   - `bodies` 按 `kBodyOrder` 排列，保存星体、日期真赤道视赤经/赤纬、
     中天与天底经度；
   - `lines` 按角点顺序（中天、天底、上升、下降），每个角点内按
     `kBodyOrder` 排列，固定 40 条；
   - 每条线的 `points` 按纬度严格递增；中天/天底线始终有样本，上升/
     下降线在极轴特例下可以为空。
7. 只读取十曜齐全的黄经、黄纬和 `Chart::orientation` 的 GAST、真黄赤
   交角；不读取宫头、本命上升/中天、地点、速度、逆行、`Chart::aspects`
   或 GMST，不调用星历、不修改 `Chart`。错误带 `astrocartography`
   上下文；不做城市沿线、Parans、地方空间线、恒星/虚点/中点地理线、
   地图投影、时区/地形/折射修正或页面/LAP。

## 依据

- “星体在某一地点与中天/天底/上升/下降重合时形成地理线”的功能定义
  参考 [Locational astrology](https://en.wikipedia.org/wiki/Locational_astrology)
  的 Astrocartography 段；本仓库不复制任何软件的地图线算法、城市表、
  投影或资源；
- 地方视恒星时与经度、赤经关系，以及中天时 `LST = RA` 的球面天文
  定义参考 [Sidereal time](https://en.wikipedia.org/wiki/Sidereal_time)；
- 地平高度为零的时角方程 `cos H = -tan φ tan δ` 的公开推导参考
  [Sunrise equation](https://en.wikipedia.org/wiki/Sunrise_equation)
  与 [Hour angle](https://en.wikipedia.org/wiki/Hour_angle)；
  本仓库只使用公开公式，自行实现采样与边界，不复制代码或数据表；
- 黄赤转换、视恒星时与真黄赤交角沿用本仓库既有
  [ADR-0013](0013-utc-ut1-delta-t-and-civil-time-input.md) 与
  `qizheng_ephemeris` 的地球定向实现，保持与现有盘种一致的口径。

## 验证

- `qizheng.western` 桩盘核对：
  - 十曜固定黄经/黄纬（月亮含 10°黄纬）经真黄赤交角得到的日期真赤道
    RA/δ，以及中天/天底经度；
  - 角点名称与未知枚举空值；
  - 默认选项、40 条线、`kBodyOrder`/角点顺序与每条线的纬度网格；
  - 中天/天底线全纬度经度恒定且满足地方视恒星时条件；上升/下降线
    每个采样点满足地平高度为零、赤经/赤纬与升落分支符号；
  - 大采样上限下上升/下降线在 `90 - |δ|` 处截断、中天/天底到采样上限；
  - 经度 `180` 边界归入 `(-180, 180]`；
  - 宫头、上升/中天、地点、GMST 与速度置为非有限/非法值后结果不变；
  - 选项非法、样本过多、缺曜、非有限/越界黄经黄纬、非有限 GAST 与
    非法真黄赤交角均返回错误。
- `qizheng.chart_jpl` 用真实 DE440s 本命盘核对：
  - 默认 40 条线的顺序、十曜 RA/δ 与既有赤纬结果一致、行星/中天实际
    恒星时与地平高度；
  - 每条线在采样上限与 `90 - |δ|` 自然界限之间的端点、纬度单调性与
    经度范围；
  - 每条线最接近赤道的采样点用 provider 独立重算的时角和高度满足
    中天/天底或上升/下降条件。
- 不调用星历、不改变 `Chart` 或既有点相位；三套构建零警告、CTest
  （18/18、19/19、19/19）与全部 29 条 LAP 通过，本地 Markdown 链接
  无缺失，应用界面与截图未改动。

## 后果

- 第 23 域“ACG/幸运地图”由“缺”转为“部分”，25 域计数变为
  **完整 8、部分 17、缺 0**，**8/25 完整、25/25 有入口**；
- 领域层可在没有宫位制、城市库或界面依赖的情况下生成十曜四线；城市
  沿线、Parans、地图投影与地理线页面仍未实现；
- 既有本命盘、相位、盘种、应用界面与 29 条 LAP 不受影响。

## 来源与边界

本 ADR 只使用公开的占星地理概念、球面天文公式与本仓库既有地球定向
口径。没有引入新的第三方星历、数据表、城市表、地图投影库或运行时依赖；
不声称与任何商业软件的线型、采样、城市匹配或地图呈现一致。

## 后续

- 地点到地理线采样折线的最近球面距离、最近点与最近线由
  [ADR-0253](0253-western-astrocartography-place-proximities.md) 的
  `astrocartography_proximities` 提供；本 ADR 的线定义与采样口径不变。
