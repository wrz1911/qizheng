# ADR-0253：西洋占星地理线地点最近距离

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：新增 `AstrocartographyProximity`、
  `AstrocartographyProximitySet` 与 `astrocartography_proximities`；
  位于 `qizheng::western` 核心库；不修改 `astrocartography`、`Chart`、
  星历、盘种、应用界面或 LAP
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`、[ADR-0201](0201-western-astrocartography-lines.md) 的
  后续说明；不新增星历、数据文件、城市库、依赖或页面
- 承接：[ADR-0201](0201-western-astrocartography-lines.md) 的十曜
  中天/天底/上升/下降地理线（固定 40 条）与
  [ADR-0213](0213-western-local-space-lines.md)、
  [ADR-0214](0214-western-parans.md) 的同一领域
- 决定：以占星地理线的采样折线为输入，对调用方提供的地点坐标列表求
  最近球面距离、最近点与所属线；不引入城市库或地图投影

## 背景

缺口第 23 域记录占星地理线已有 40 条线、地方空间线与 Parans 角线交点，
但“城市沿线”与地图投影未实现。公开占星地理图通常把行星四线叠在地图
上，让用户查看城市或任一地点相对这些线的位置；本领域库不读取城市
名称，也不内置城市数据，因此以调用方传入的 `GeoLocation` 列表为输入，
输出每地点到最近地理线的球面角距与最近点。路线与采样完全沿用
[ADR-0201](0201-western-astrocartography-lines.md)，不改变既有线定义。

## 决定

1. 新增 `AstrocartographyProximity`：`location`（原样保留输入地点）、
   `distance_deg`（到最近线的球面角距，[0, 180]）、`body` 与 `kind`
   （最近线的星体与角点类型）、`nearest_point`（纬度 [-90, 90]、经度
   (-180, 180]）、`line_index`（`AstrocartographySet::lines` 下标）与
   `segment_index`（最近点所在 `points` 采样段下标；单点线为 0）。
2. 新增 `AstrocartographyProximitySet`：`line_count`（生成的线条目数，
   含无采样点的极轴上升/下降线）与 `places`（与输入地点同序）。
3. 新增 `astrocartography_proximities(chart, places, options)`：
   - 先以 `astrocartography(chart, options)` 生成地理线，错误原样传播；
     `places` 为空时仍执行该校验并返回空结果；
   - 对每个地点在全部非空地理线的采样折线上，求到每条相邻点之间球面
     短弧的最近点（用单位向量投影到大圆平面并判断投影是否落在短弧内，
     弧外取端点较小距离），取全部线与段中最小距离；单点线按该点计算，
     空线跳过；
   - 并列时保留 `lines` 顺序中先出现的线，再保留先出现的采样段；
   - 地点纬度须有限且在 `(-90, 90)` 内，经度须有限（不限制原始经度
     范围，使用球面单位向量自动处理回绕）；地点可重复，结果逐项保留。
4. 不读取城市名、不导入城市库、不做地图投影或地图坐标换算；不调用
   星历、不修改 `Chart`、既有占星地理线、地方空间线、Parans 或盘种/
   界面/LAP。不包含阈值筛选、解析曲线最近点、恒星/虚点/中点地理线，
   也不把采样折线的最近点解释为连续曲线的精确最近点。

## 测试

- 桩测试（`tests/western_test.cpp`）：构造十曜全部黄经 0°、黄纬 0°、
  GAST 100°、真黄赤交角 23.4392911° 的盘，核对太阳 MC 经度为 −100°、
  其余固定线；空地点列表返回空 `places` 且 `line_count` 为 40；
  地点 (35°, −100°) 距离 0、最近线为太阳中天线（下标 0）、最近点为
  (35°, −100°)；赤道地点 (0°, −99°) 到太阳中天线距离 1°，纬度 60°
  地点 (60°, −99°) 的距离等于 `asin(cos 60° × sin 1°)`；核对多地点
  返回顺序与最近点经度范围；错误路径覆盖南北极、非有限经纬度、非法
  选项、缺曜、非有限 GAST 与空列表仍校验；极轴月亮使两条 AC/DC 线
  为空时仍成功并跳过空线。
- 真实 DE440s（`tests/chart_jpl_test.cpp`）：取太阳四条线（下标
  0/10/20/30）中点作为地点，核对距离约 0 且最近点与地点重合；再取
  赤道地点（太阳 MC 经度 + 1°），核对距离不超过 1°（太阳中天线给出
  上界），并检查 `line_index` 与最近点经纬度范围。
- 三套构建零警告、CTest（18/18、19/19、19/19）与应用 LAP 启动/输入
  面板状态冒烟通过；此前 29 条临时 LAP 脚本在本机重启后已被清理，本轮
  未逐条重跑；本轮未改动应用代码，界面与截图未改动；本地 Markdown 链接
  无缺失。

## 来源与边界

- 地理线定义、采样与极圈截断沿用
  [ADR-0201](0201-western-astrocartography-lines.md) 与其中公开来源
  （[Locational astrology](https://en.wikipedia.org/wiki/Locational_astrology)、
  [Sidereal time](https://en.wikipedia.org/wiki/Sidereal_time)）；本仓库
  只按公开球面几何与自身采样折线独立实现最近点与距离；
- 点到球面短弧的最近点按单位向量、大圆平面投影与短弧判断的标准球面
  几何方法自行实现；不复制任何软件代码、城市数据、字符串表或资源。
