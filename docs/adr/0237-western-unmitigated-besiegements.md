# ADR-0237：西洋未受干预的身体围困（围攻虐待）

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：新增 `UnmitigatedBesiegementOptions` 与
  `unmitigated_besiegements`；位于 `qizheng::western` 核心库；不修改
  `besiegements`、`benefic_besiegements`、`ray_besiegements`、
  `al_biruni_besiegements`、`al_biruni_ray_besiegements`、
  `enclosure_interventions`、`containments`、`Chart`、星历、盘种、应用
  界面或 LAP
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`、相关 ADR 的后续说明；不新增星历、数据文件、依赖或页面
- 承接：[ADR-0187](0187-western-besiegement.md) 的火土身体夹宫、
  [ADR-0230](0230-western-benefic-besiegement.md) 的吉星身体围合、
  [ADR-0235](0235-western-enclosure-interventions.md) 的围困干预
- 决定：把身体围困与第三星干预光线组合起来，返回未被任何第三星光线
  干预的身体围困；不引入新几何或新容差，不评分

## 背景

本项目已提供两组可组合的领域 API：

- 身体围困：`besiegements`（火/土，`BesiegementOptions::orb_deg`
  默认 12°）与 `benefic_besiegements`（金/木，默认 12°）；
- 围困干预：`enclosure_interventions`（`EnclosureInterventionOptions`
  的 `pair` 与 `orb_deg`，默认 7°）求第三颗星以五主要相位落入目标
  两侧 ±7° 区间的光线。

Demetra George《Ancient Astrology in Theory and Practice》第 49 章的中文
介绍指出：“当行星被两个凶星围攻，而没有其他行星的光线阻挡或干预时，
就会发生‘围攻虐待’（Maltreatment by enclosure）”。即身体围困只有
在没有第三星光线干预时才构成有效的围攻虐待。调用方原可自行组合两个
API，但这一组合判定反复出现且边界容易写错；本轮把它固化为一个显式
API，不改变任何子函数。

## 决定

1. 新增 `UnmitigatedBesiegementOptions`：
   - `pair` 复用 `AlBiruniBesiegementPair`，默认 `Malefics`（火/土），
     可选 `Benefics`（金/木）；
   - `body_orb_deg` 默认 12°，传给 `BesiegementOptions::orb_deg`
     （须有限、非负且小于 180°）；
   - `intervention_orb_deg` 默认 7°，传给
     `EnclosureInterventionOptions::orb_deg`（须有限、非负且小于 90°）。
2. 新增
   `unmitigated_besiegements(chart, options)`：
   - 按 `pair` 调用 `besiegements`（火/土）或
     `benefic_besiegements`（金/木）求身体围困；
   - 以同一 `pair` 与 `intervention_orb_deg` 调用
     `enclosure_interventions`；
   - 对每条身体围困，若其 `target` 在干预结果中出现（任意干涉星），
     视为被缓解，不返回；否则原样保留（含 `behind`/`ahead` 与两侧
     间距）；结果按 `target` 的 `Body` 枚举序排列（即原围困结果的
     顺序）；
   - 不限定干预星为吉星（沿用 `enclosure_interventions` 的口径）；
     不处理光线围困（`ray_besiegements`、`al_biruni_ray_besiegements`）、
     遏制（`containments`）或其他救应/解除；不评分、不并入偶然尊贵；
   - 只读取 `Chart::bodies` 中七古典行星的归一化黄经，不读取
     `Chart::aspects`、速度、宫头、角度、地点或地球定向，不调用星历、
     不修改 `Chart`；
   - `pair` 非法时返回 `unmitigated besiegements: pair is invalid`；
     `body_orb_deg` 非法由 `besiegements`/`benefic_besiegements` 报错，
     `intervention_orb_deg` 非法由 `enclosure_interventions` 报错；七古典
     黄经非有限或缺七古典之一同样报错。外行星、交点与虚点不参与。
3. 不评分，不修改既有围攻、干预、遏制或其他 API。

## 验证

- 桩测试覆盖：
  - 火土身体围困（Moon 100°、Mars 94°、Saturn 107°，间距 6°/7°）且
    无第三星干预时保留 `(Moon, Mars, Saturn)`；
  - 把 Mercury 放在 163°（六合误差 3°）时被过滤；
  - Mercury 放在 168°（六合误差 8°）时默认 `intervention_orb_deg=7`
    保留、放宽到 8° 时过滤；
  - `body_orb_deg` 边界：Mars 88°（间距 12°）保留、Mars 87°（间距 13°）
    不保留；
  - `pair=Benefics` 时 Venus 94°、Jupiter 107° 围困 Moon 并保留，
    默认 `pair=Malefics` 不报告该 Moon；
  - 速度、黄纬、角度、宫头与外行星黄经设为 NaN 后结果不变；
  - 非有限黄经、缺古典行星、非法 `pair`、负/180° `body_orb_deg`、
    负/非有限/90° `intervention_orb_deg` 返回错误；
- 真实 DE440s 对真实本命盘以已验证的
  `besiegements`/`benefic_besiegements` 与 `enclosure_interventions`
  组合过滤结果作为期望，与 `unmitigated_besiegements` 的凶星与吉星
  两对逐条比较；
- 三套构建零警告、CTest（18/18、19/19、19/19）与应用 LAP 启动/输入
  面板状态冒烟通过；此前 29 条临时 LAP 脚本在本机重启后已被清理，本轮
  未逐条重跑；应用 CTest 19/19 覆盖交互，且本轮未修改应用界面；本地
  Markdown 链接无缺失，应用界面与截图未改动。

## 来源

- 围攻虐待（Maltreatment by enclosure）的“没有第三星光线干涉才成立”
  描述参考
  [古典占星技法｜光线围攻（含学习资料推荐）](https://sectastrology.com/enclosure/)
  对 Demetra George《Ancient Astrology in Theory and Practice》第 49 章
  的介绍；
- 身体围困与第三星干预的几何、边界沿用
  [ADR-0187](0187-western-besiegement.md)、
  [ADR-0230](0230-western-benefic-besiegement.md) 与
  [ADR-0235](0235-western-enclosure-interventions.md)；
- 本仓库只按公开描述与自身 `Chart` 做组合过滤，不复制其代码、数据表、
  字符串表或资源；不包含光线围困、遏制、其他救应/解除变体、评分、
  `Chart`/界面/LAP 接入或其他作者的差异表。
