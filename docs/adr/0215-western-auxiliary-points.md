# ADR-0215：西洋辅助点（宿命点、反宿命点、东升点与西降点）

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：新增 `AuxiliaryPointKind`、
  `AuxiliaryPointPosition`、`AuxiliaryPointSet`、`auxiliary_points` 与
  `auxiliary_point_name`；位于 `qizheng::western` 核心库；不修改
  `Chart`、既有交点/莉莉丝虚点、阿拉伯点、盘种、应用界面、LAP 或截图
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`；不新增星历、数据文件、依赖或页面
- 承接：[ADR-0158](0158-western-lunar-points.md) 的交点与平莉莉丝虚点，
  以及 [第三方功能缺口对照](../THIRD-PARTY-GAP.md) “星体与点”缺口
- 决定：将 Vertex/宿命点定义为主垂圈与黄道在西侧的交点，新增其 180°
  对点、赤道上升点（EastPoint/东升点）及其对点；用球面向量求交避免
  赤道处正切奇异，不扩展 `Chart` 或盘面

## 背景

[第三方功能缺口对照](../THIRD-PARTY-GAP.md) 的“星体与点”一节已有北/
南交点与平莉莉丝的独立虚点 API，但明确还没有 Vertex、宿命点、东升点
等点。公开资料对这几个点的定义如下：

- **Vertex/宿命点**：主垂圈（prime vertical，过天顶、天底、东点与西点
  的竖直大圆）与黄道在西侧的交点；其对点为 **AntiVertex/反宿命点**；
- **EastPoint/东升点**：同一地方视恒星时下，赤道处的上升点，亦称
  equatorial ascendant；其对点为赤道下降点。

这些点都在给定时刻与地点下由地方视恒星时、真黄赤交角和地理纬度确定，
不需要行星位置，也不调用星历。早期中文资料有时把“宿命点”与“东升点”
混称，本仓库按上述公开几何定义区分，名称分别取“宿命点”与“东升点”。

## 决定

1. 新增 `AuxiliaryPointKind`：`Vertex`、`AntiVertex`、`EastPoint`、
   `WestPoint`，顺序固定；`auxiliary_point_name` 返回“宿命点”“反宿命点”
   “东升点”“西降点”，未知枚举值为空。
2. 新增 `AuxiliaryPointPosition`：保存 `kind`、黄经、星座/度数与按本命
   宫头判定的落宫；新增 `AuxiliaryPointSet`：保存实际采用的地方视恒星时、
   真黄赤交角、纬度与四个点的 `positions`，顺序与枚举一致。
3. 新增 `auxiliary_points(chart)`：
   - 地方视恒星时取 `local_apparent_sidereal_time_deg(gast, location)`；
   - 东升点取 `angles(lst, obliquity, 0°).ascendant_deg`，西降点为其
     加 180°；
   - 宿命点用赤道直角坐标求交：本地东向
     `E = (-sin LST, cos LST, 0)`，天顶
     `Z = (cos φ cos LST, cos φ sin LST, sin φ)`，地平圈北点
     `N = (-sin φ cos LST, -sin φ sin LST, cos φ)`，黄道极
     `K = (0, -sin ε, cos ε)`，令 `R = normalize(K × N)`；若
     `R·E > 0` 则取 `-R`，使结果落在西侧。若 `|R·E| ≤ 1e-12`，交点
     恰在天顶/天底、东/西分支不唯一，返回错误；
   - 把 `R` 从赤道坐标转为黄道坐标后取黄经并归一到 `[0, 360)`，得到
     宿命点；反宿命点为其加 180°；
   - 每个点调用 `zodiac_position` 与 `house_of_longitude` 填充星座与落宫。
4. 要求 `orientation.gast_deg` 有限、真黄赤交角在 `(0, 90)`、地点纬度
   严格在 `(-90, 90)`、地点经度有限、宫头有限且覆盖四个点。不要求行星、
   上升/中天、速度或 GMST；不调用星历、不修改 `Chart`、既有虚点/阿拉伯
   点、盘种、界面或 LAP。
5. 纬度 0° 是合法输入；此时东升点与西降点按赤道处上升点正常计算，
   但若主垂圈与黄道恰交于天顶/天底（例如赤道且 `LST = 0°` 或 `180°`），
   宿命点分支不唯一，返回错误，不做近似替代。
6. 不包含真莉莉丝、近地点、凯龙、小行星、地球、Vertex 之外的其他点、
   相位、盘面、页面或 LAP。既有 `lunar_point_positions`、`hermetic_lots`
   与其他领域 API 不变。

## 验证

- 桩测试：
  - 纬度 40°、经度 0°、GAST 0°、真黄赤交角 `23.4392911°`，与公开
    宿命点公式独立计算的结果比较；东升点 90°、西降点 270°；四个点
    星座依次为射手、双子、巨蟹、摩羯，宫头取 0°/30°/…/330° 时落宫
    依次 9、3、4、10；
  - 赤道且 `LST = 90°` 时宿命点 0°、反宿命点 180°、东升点 180°、
    西降点 0°；赤道且 `LST = 0°` 或 `180°` 时返回错误；
  - 确认忽略上升/中天、星体、速度与 GMST；错误路径覆盖非有限 GAST、
    越界真黄赤交角、非有限/极点纬度、非有限经度、非有限宫头与宫头
    不覆盖。
- 真实 DE440s：
  - 用公开公式独立计算宿命点、东升点及两个对点，核对四个黄经、星座
    度数与落宫；
  - 核对宿命点在主垂圈上（`R·N = 0`）且取西侧分支（`R·E < 0`），
    东升点在赤道观测者的地平圈上；
  - 核对返回的地方视恒星时、真黄赤交角与纬度与输入一致。
- 三套构建零警告、CTest（18/18、19/19、19/19）与应用 LAP 启动/输入
  面板状态冒烟通过；此前 29 条临时 LAP 脚本在本机重启后已被清理，本轮
  未逐条重跑；应用 CTest 19/19 覆盖交互，且本轮未修改应用界面。本地
  Markdown 链接无缺失，应用界面与截图未改动。

## 后果

- “星体与点”缺口补入宿命点、反宿命点、东升点与西降点；仍为“部分”，
  因为凯龙、小行星与相位/盘面接入尚未实现（真莉莉丝与近地点已由
  [ADR-0220](0220-western-true-lilith-and-perigee.md) 追加）；25 域
  总体计数保持**完整 8、部分 17、缺 0**；
- 宿命点结果采用“主垂圈与黄道西侧交点”的单一公开口径；不提供东侧
  分支、其他定义或显式轴选择，后续如需其他约定应新增显式选项；
- 辅助点是独立领域 API，不写入 `Chart`，因此不改变既有相位、盘面、
  应用界面与 LAP。

## 来源与边界

宿命点的“主垂圈与黄道西侧交点”定义参考
[Compendium of Astrology](https://archive.org/stream/Book1964LouisMacNeiceAstrology/Book_1984_Rose%20Lineman%20&%20Jan%20Popelka_Book_Compendium%20of%20astrology_djvu.txt)
与 [Vertex (astrology)](https://en.wikipedia.org/wiki/Vertex#Other_uses)；
东升点“赤道处上升点/equatorial ascendant”的定义参考
[Equatorial ascendant](https://en.wikipedia.org/wiki/Equatorial_ascendant)；
地方视恒星时、黄赤交角转换与球面求交采用 Meeus
《Astronomical Algorithms》的标准球面天文学。本仓库按公开定义自行设计
向量求交与落宫计算，不复制其代码、数据表、字符串表或软件资源；其他
软件对 Vertex 的口径差异不在本轮范围内。
