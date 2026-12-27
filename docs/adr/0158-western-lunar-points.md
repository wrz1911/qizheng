# ADR-0158：西洋交点与平莉莉丝虚点领域

- 状态：已接受（2026-12-26）
- 实现状态（2026-12-26）：新增独立 `western::lunar_point_positions`
  领域 API，返回北交点、南交点与平莉莉丝的黄经、中心差分速度、逆行、
  星座与落宫；支持显式选择真/平交点；不修改 `Chart`、相位、应用界面、
  LAP 或截图
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`；不改星历内部算法、依赖、数据、盘种结构或 UI 选择器
- 承接：[ADR-0016](0016-western-astrology-and-chart-menu.md)、既有
  `qizheng::LunarPoints`/`EphemerisProvider::lunar_points` 月球模型与
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 的“星体与点”条目
- 决定：复用现有月球模型，只新增西洋领域的虚点语义、速度与落宫计算；
  不引入外部软件算法、数据表或运行时依赖

## 背景

现有 `provider.lunar_points(jd_tdb)` 已给出真升交点、平升交点与平远地点，
七政四余也据此生成罗睺、计都与月孛。西洋领域此前只有十曜与福点，缺口
对照把南北交点、莉莉丝列为 P0 的“星体与点”缺口。真交点与平交点、
Mean Lilith 与 true Lilith 的口径不同，必须由调用方显式选择，不能把
某一种传统偏好藏在函数内部。

## 决定

1. 新增 `NodeModel`：`TrueNode`（由月球瞬时轨道求出的升交点）与
   `MeanNode`（平升交点）。`lunar_point_positions` 的该参数为必需项，
   不设默认值。
2. 新增 `LunarPointKind`：`NorthNode`、`SouthNode`、`MeanLilith`。
   返回的 `LunarPointSet::positions` 固定按北交点、南交点、莉莉丝顺序；
   南交点恒为所选北交点加 180°，莉莉丝固定取自
   `provider.lunar_points` 的 `mean_apogee_deg`，即平月球远地点
   （Mean Lilith）。本轮不提供 true Lilith。
3. 新增 `LunarPointPosition`：类型、黄经、速度、逆行、星座/度数与宫位。
   速度由 provider 在 `jd_tdb ± 0.5` 天给出的同一虚点黄经中心差分，
   使用 `std::remainder` 处理黄经跨越 360° 的情况；速度小于 0 判为
   逆行。星座由 `zodiac_position` 得到，宫位由调用方提供的 `HouseCusps`
   经 `house_of_longitude` 判定。
4. 调用方显式提供 `jd_tdb` 与 `HouseCusps`；函数先校验时间有限、
   `NodeModel` 合法、十二宫头有限，再三次调用
   `provider.lunar_points`。每次 provider 失败或选中的虚点黄经非有限时
   返回带上下文的错误；宫头未覆盖任一虚点时也返回错误，不静默放到
   某个宫位。
5. `lunar_point_name` 返回“北交点”“南交点”“莉莉丝”，未知枚举值为空。
   不新增 `NodeModel` 的显示名，也不在应用中预置选择。
6. 不修改 `Chart`/`BodyPosition`、不新增 `Aspect` 参与者、不将虚点放入
   现有 `Chart` 的相位/落宫表或现有本命/返照/流年/推运/组合/关系/
   比较盘视图，也不进入 LAP。独立 API 仍可按调用方给定的宫头计算
   虚点自身落宫。
   应用层与所有现有盘种行为保持原样；后续若接入界面或相位，应另行
   设计点轴/相位规则与回归截图。

## 兼容性

- 仅在 `qizheng::western` 增加新枚举、值与函数；不改既有枚举顺序、
  `Chart` 聚合字段或默认行为。现有调用方不需要修改。
- 无新星历、依赖、数据文件或许可变化；不将交点/莉莉丝写入 `Chart`，
  因此现有默认相位计数、宫位表、盘面与 LAP 状态不变。
- 使用既有 provider 接口；不支持的 provider 仍由 `lunar_points` 错误
  路径返回，新函数按显式错误向上传递。

## 验证

- 桩 provider 以固定真交点、平交点、平远地点与线性速度验证：
  真交点、平交点两种模式各自得到北/南交点与莉莉丝，南交点为北交点
  加 180°，速度由 ±0.5 天中心差分得到，逆行标志、星座度数与宫位均
  与预期一致；同时验证三个中文名称与未知枚举名的空值。
- 错误路径覆盖非有限时间、非法交点取法、非有限宫头、中心/前后
  provider 失败、非有限虚点黄经与宫头不覆盖。
- 真实 DE440s 测试在本命盘上核对真/平交点、南交点、平莉莉丝与 provider
  月球点一致，并核对速度、星座、落宫；三套构建零警告、CTest
  （18/18、19/19、19/19）与 29 条 LAP 全部通过。
- 不改应用界面与截图；Markdown 链接与 `git diff --check` 通过。

## 来源与边界

- 既有的月球交点/平远地点计算及其参考：`qizheng_ephemeris` 的 Meeus
  平均要素、月球瞬时轨道真交点与 IAU 2000B 章动实现；
- 真/平交点的定义、Mean Lilith 与 true Lilith 的区别参考公开说明与
  传统月球模型文献；[公开远地点说明](https://github.com/g-battaglia/libephemeris/blob/60cd8e52dad37c55788724612788175877d222f9/docs/methodology/interpolated-apogee.md)
  将平月球远地点列为 Mean Lilith；本仓库只复用自己既有的月球模型，
  不复制该说明对应软件的实现、数据表或资源；
- 不把虚点作为天体加入 JPL/DE 或现有 `Body` 枚举；不引入第三方星历或
  GPL 资源。

## 后续

- 宿命点、反宿命点、东升点与西降点已由
  [ADR-0215](0215-western-auxiliary-points.md) 追加为独立辅助点 API；
  真莉莉丝与平/真近地点已由
  [ADR-0220](0220-western-true-lilith-and-perigee.md) 追加；
  日月中点等仍未实现；
- 可将本 API 接入 `Chart`、相位与界面，但须先确定点轴规则、显示分组
  与兼容回归；
- 本轮不修改 `Chart`、相位、宫位表、现有盘种或 UI。
- 北/南交点由 [ADR-0227](0227-western-ephemeris-accidental-dignities.md)
  的 `accidental_dignities_with_ephemeris` 复用于偶然尊贵合相（按显式
  `NodeModel` 取北交点黄经）；本 ADR 的 `lunar_point_positions` 与
  虚点设置不变。
