# ADR-0214：西洋 Parans（同时成角）

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：新增 `ParanOptions`、`Paran`、`ParanSet` 与
  `parans`；位于 `qizheng::western` 核心库；不修改 `Chart`、既有占星
  地理线/地方空间线、盘种、应用界面、LAP 或截图
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`；不新增星历、数据文件、依赖或页面
- 后续扩展：[ADR-0261](0261-western-parans-latitude-bands.md) 追加与经度
  无关的 Parans 纬度带（不读 GAST、不返回经度）；本 ADR 的本命时刻角线
  交点语义不变
- 承接：[ADR-0201](0201-western-astrocartography-lines.md) 的占星地理线，
  以及 [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 23 域
  “ACG/幸运地图”的 Parans 缺口
- 决定：采用“给定本命时刻两星同时成角”的角线交点口径，返回地平角与
  子午角、以及两个地平角的交点；不实现与经度无关的纬度带/出生地邻域
  筛选

## 背景

[第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 23 域已有十曜 MC/IC/AC/DC
占星地理线和十曜地方空间线，但明确尚无 Parans。公开资料把 Parans
解释为“同时成角”（simultaneously angular）：在同一时刻，一颗星在
上升或下降，另一颗在中天或天底；或两颗星同时在地平线上。在占星地理
图的口径下，它们就是一颗星的地平角线与另一颗星的子午角线，或两条
地平角线的交点/交点对。

公开资料也把 Parans 描述成纬度带或“出生地附近”的条件。本仓库不在本轮
猜测或合并这些不同定义，而是先实现可精确求交、可独立验证的
**本命时刻角线交点**口径：每个事件都包含两颗星、各自角型和地理
经纬度。与经度无关的纬度带、出生地容许度筛选或时间窗属于后续显式
扩展，不能与本 ADR 的结果混为一谈。

## 决定

1. 新增 `ParanOptions`：`max_abs_latitude_deg` 默认 `89.0`，与既有占星
   地理线默认上限一致；须有限且在 `(0, 90)` 内。只返回
   `|latitude| <= max_abs_latitude_deg` 的事件。调用方可显式缩小范围
   （例如 Brady 常见的 `66°`）。
2. 新增 `Paran`：
   - `first_body`/`second_body` 按 `Body` 枚举顺序保持
     `first_body < second_body`；`first_kind`/`second_kind` 分别对应两颗
     星体；
   - 至少一个角型是地平角（`AstrocartographyLineKind::Ascendant` 或
     `Descendant`）；另一个可以是地平角，也可以是子午角（`Midheaven`/
     `ImumCoeli`）；
   - `latitude_deg` 在 `(-90, 90)`，`longitude_deg` 在东经为正的
     `(-180, 180]`。
3. 新增 `ParanSet`：保存 `gast_deg`、`true_obliquity_deg`、
   `max_abs_latitude_deg` 与 `parans`；结果按纬度、经度、星体枚举、
   角型枚举顺序排列。
4. 由十曜视黄经/黄纬与真黄赤交角求日期真赤道视 RA/δ；再用 GAST 求
   地球固定坐标下的子午圈/地平圈。几何地平高度固定为 0°，不处理折射。
5. 地平角×子午角：设地平星为 A、子午星为 B，B 的中天/天底线经度为
   `RA_B - GAST` 或 `RA_B + 180 - GAST`；在该经度下 A 的时角
   `H = RA_B - RA_A` 或 `RA_B + 180 - RA_A`（归一到 `(-180, 180]`）。
   代 A 的地平高度为零方程求合法纬度（取 `(-90, 90)` 内唯一根）；A 在
   `H < 0` 时记为上升、`H > 0` 时记为下降。`H = 0°` 或 `180°` 时不
   报告，因为此时 A 同时在地平与子午圈上，上升/下降身份不唯一。
6. 地平角×地平角：对两颗星的地球固定单位向量作叉积，得到两条地平大圆
   的交点 `±normalize(v_A × v_B)`；分别转换为地理经纬度并按各自时角
   判定上升/下降。两星位置相同或对跖、或叉积长度近零时不产生事件。
7. 天球极（`|δ| = 90`）没有唯一的上升/下降身份，包含这类星体的配对
   不产生事件。地平角事件即使恰好落在天极附近，也按上述时角分支判定；
   是否接受由调用方的纬度上限决定。
8. 只要求十曜齐全、各曜黄经/黄纬有限且黄纬在 `[-90, 90]`、GAST 有限、
   真黄赤交角在 `(0, 90)`；不读取本命地点、上升/中天、宫头、速度或
   GMST，不调用星历、不修改 `Chart`。选项、缺曜、非有限数据或越界
   输入返回带 `parans` 上下文的错误。
9. 不包含城市沿线、地图投影、出生地容许度/邻域筛选、时间窗搜索、折射、
   恒星/虚点参与、页面或 LAP（与经度无关的 Parans 纬度带由
   [ADR-0261](0261-western-parans-latitude-bands.md) 另设接口）。既有
   `astrocartography`、`local_space_lines` 与其他领域 API 不变。

## 验证

- 桩测试：
  - 以太阳 RA 0°/δ 30°、月亮 RA 90°/δ 30° 构造盘，核对 Sun–Moon 的
    六个事件：
    - 地平-子午四个：Sun Desc + Moon MC 在 (0°, 90°)、Sun Asc + Moon IC
      在 (0°, -90°)、Sun MC + Moon Asc 在 (0°, 0°)、Sun IC + Moon Desc
      在 (0°, 180°)；
    - 地平-地平两个：Sun Asc + Moon Desc 在 (+50.7684795°, -135°)、
      Sun Desc + Moon Asc 在 (-50.7684795°, 45°)；
  - 对全部返回事件独立核对至少含一个地平角、星体顺序、经纬度范围、
    上升/下降高度为零且时角符号正确、中天/天底时角为 0°/180°；
  - 核对全部事件按纬度、经度、星体、角型排序；核对 `max_abs_latitude`
    30° 时 Sun–Moon 只剩四个子午交点；
  - 核对忽略上升/中天、宫头、地点、GMST 与速度；错误路径覆盖非法纬度
    上限、缺曜、非有限黄经/黄纬/GAST、黄纬越界与非法真黄赤交角。
- 真实 DE440s：
  - 核对默认 89° 与显式 60° 结果字段、非空事件、逐事件独立重算
    RA/δ、高度/时角与排序；
  - 核对每个事件的经度/纬度在允许范围，且都至少有一个地平角；
  - 核对每个事件在 `(-lat, lon+180°)` 处存在角型同时翻转的对跖事件。
- 三套构建零警告、CTest（18/18、19/19、19/19）与应用 LAP 启动/输入
  面板状态冒烟通过；此前 29 条临时 LAP 脚本在本机重启后已被清理，本轮
  未逐条重跑；应用 CTest 19/19 覆盖交互，且本轮未修改应用界面。本地
  Markdown 链接无缺失，应用界面与截图未改动。

## 后果

- 第 23 域“ACG/幸运地图”在占星地理线与地方空间线之外新增 Parans 角线
  交点；与经度无关的 Parans 纬度带由 ADR-0261 另设接口提供；仍为“部分”，
  因为城市沿线、出生地筛选、页面/LAP 等尚未实现；25 域总体计数保持
  **完整 8、部分 17、缺 0**；
- 既有占星地理线、地方空间线与其他领域 API 不受影响；
- 本 ADR 的“本命时刻同时成角”是一种公开口径，不等同于所有资料中的
  Parans 纬度带或时间窗实现；后续若采用其他口径，必须新增显式选项或
  接口，而不是改变本结果语义。

## 来源与边界

同时成角的定义与两类角线交点参考
[xalen-maps README](https://github.com/vedika-io/xalen-ephemeris/blob/fad8890ce7eeff32ab1a060bca8bf8ee89d3f1dd/crates/xalen-maps/README.md)
（其注明定义来自 Brady, *The Eagle and the Lark*）以及
[Locational astrology](https://en.wikipedia.org/wiki/Locational_astrology)；
RA/δ、时角、地方视恒星时与球面交点的公式采用 Meeus
《Astronomical Algorithms》的标准球面天文学。本仓库按公开定义与自身既有
赤道转换重新设计求交与排序，不复制其代码、数据表、字符串表或软件资源。
Brady 常见纬度上限、出生地邻域容许度与时间窗不在本轮范围内。
