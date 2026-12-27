# ADR-0235：西洋围困干预（Enclosure Intervention）

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：新增 `EnclosureInterventionOptions`、
  `EnclosureIntervention` 与 `enclosure_interventions`；位于
  `qizheng::western` 核心库；不修改 `besiegements`、
  `benefic_besiegements`、`ray_besiegements`、`al_biruni_besiegements`、
  `al_biruni_ray_besiegements`、`Chart`、星历、盘种、应用界面或 LAP
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`、相关 ADR 的后续说明；不新增星历、数据文件、依赖或页面
- 承接：[ADR-0187](0187-western-besiegement.md) 的身体夹宫、
  [ADR-0191](0191-western-ray-besiegement.md) 的 Sahl 光线围攻、
  [ADR-0230](0230-western-benefic-besiegement.md) 的吉星围合、
  [ADR-0233](0233-western-al-biruni-besiegement.md) 的 al-Biruni 身体
  围困、[ADR-0234](0234-western-al-biruni-ray-besiegement.md) 的
  al-Biruni 光线围困
- 决定：按 Porphyry 传统的“第三颗星向中间度数投射光线”规则，新增独立
  的围困干预光线判定；不重新判定围困、不限定干预星为吉星、不评分

## 背景

本项目已实现五种围攻判定，但都只回答“是否存在围困”，尚未提供
Porphyry 传统所说的“干预”（intervention／mesembolesis）：另一颗行星
把光线投射到被围困行星两侧的中间度数，从而打破或缓冲围困。

公开的 Porphyry／Antiochus 摘录（“On intervention”）记：“There is
‘intervention’ when a star casts his ray into the intermediate
degrees”，并举例：目标在狮子 10°、另一星在狮子 25°，两者之间的 15°
区间可由第三颗星的光线介入。Demetra George 的《Ancient Astrology in
Theory and Practice》第 49 章转述也把“另一行星以光线射入目标两侧约
7° 区间”作为打破围攻的条件；中文介绍页给出的身体围攻例子中，目标两侧
7°（如天秤 13°–27°）被第三颗星的光线射入即构成干预。Moira Lexicon
则概括为“the enclosure is broken if another planet casts a ray into
the space between”。

以上公开描述在身体距离、容许度与哪些相位参与等方面并不完全统一。
本轮只实现其中最明确、可单测的部分：第三颗星以托勒密五主相位的光线
落入目标两侧的区间；区间宽度由调用方显式给出（入口默认 7°）。

## 决定

1. 新增 `EnclosureInterventionOptions`：
   - `pair` 复用 `AlBiruniBesiegementPair`，默认 `Malefics`（火星、
     土星），可选 `Benefics`（金星、木星）；这两颗夹持星与目标自身
     不参与干预；
   - `orb_deg` 默认 7°，须有限、非负且小于 90°；7° 是本项目的入口
     默认值，不是所有传统统一的常数。
2. 新增 `EnclosureIntervention`：
   - `target`：被围困的目标；
   - `intervenor`：除目标与 `pair` 夹持星之外的古典行星；
   - `aspect`：`Conjunction`/`Sextile`/`Square`/`Trine`/`Opposition`
     之一；
   - `point_longitude_deg`：光线落点黄经，归一到 `[0, 360)`；
   - `offset_from_target_deg`：从目标到落点的有向黄经差，范围
     `(-orb_deg, orb_deg)`，正为前方、负为后方、0 为恰落目标；
   - `orb_deg`：落点距目标的绝对偏差。
3. 新增 `enclosure_interventions(chart, options)`：
   - 对每颗目标（`pair` 夹持星之外的五颗古典行星）与每颗干预星
     （除目标与两颗夹持星之外的古典行星），检查五主要相位；
   - `separation` 为两颗星的较短角距（0..180°）；若
     `|separation − exact_angle| <= orb_deg`，则把从干预星朝目标方向
     偏移 `exact_angle` 的光线落点记为一次干预；
   - 同一对目标／干预星取误差最小的相位（误差相同按 `AspectKind`
     枚举序，即合、六合、刑、拱、冲），每对最多一条结果；
   - 结果按 `target` 再按 `intervenor` 的 `Body` 枚举序排列；
   - 不判定围困本身，也不要求目标确实被围困；结果可配合
     `besiegements`、`benefic_besiegements`、`ray_besiegements`、
     `al_biruni_besiegements` 或 `al_biruni_ray_besiegements` 使用；
   - 不限定干预星必须是吉星；调用方可按结果自行筛选。不检查身体
     距离、入相/出相、接纳或偶然尊贵，不评分、不并入偶然尊贵；
   - 只读取 `Chart::bodies` 中七古典行星的归一化黄经；不读取
     `Chart::aspects`、速度、宫头、角度、地点或地球定向，不调用星历、
     不修改 `Chart`；外行星、交点与虚点不参与；
   - 七古典黄经非有限、缺少七古典之一、`pair` 非已定义枚举值，或
     `orb_deg` 非有限/为负/不小于 90° 时返回错误。
4. 不修改既有五种围攻 API 与其他领域函数。

## 验证

- 桩测试覆盖：
  - 六合光线（前方落点 104°、偏移 +4°；后方落点 96°、偏移 −4°）、
    刑（103°、+3°）、冲（103°、+3°）、合（106°、+6°）、精确六合
    （落点 100°、偏移 0°）与超出默认 7° 容差不报告；
  - 误差相同时按合/六合/刑/拱/冲枚举序取先者（75° 间隔在 15° 容差
    下取六合而非刑）；默认容差下同一对不命中；
  - `pair=Benefics` 时夹持星改为金星、木星，火星可作为干预星；
    `pair=Malefics` 时火星被排除；
  - 速度、黄纬、角度、宫头与天王/海王/冥王黄经设为 NaN 后结果不变；
  - 非有限黄经、缺古典行星、非法 `pair`、负/非有限/不小于 90° 的
    `orb_deg` 返回错误；
- 真实 DE440s 对真实本命盘以七古典黄经独立重算凶星与吉星两对的
  干预光线，逐字段比较 `target`/`intervenor`/`aspect`/落点/有向偏移/
  绝对偏差；
- 三套构建零警告、CTest（18/18、19/19、19/19）与应用 LAP 启动/输入
  面板状态冒烟通过；此前 29 条临时 LAP 脚本在本机重启后已被清理，本轮
  未逐条重跑；应用 CTest 19/19 覆盖交互，且本轮未修改应用界面；本地
  Markdown 链接无缺失，应用界面与截图未改动。

## 来源

- Porphyry／Antiochus 摘录的“On intervention”段落（“There is
  ‘intervention’ when a star casts his ray into the intermediate
  degrees”）参考
  [Hellenistic Astrology 的 Porphyry/Antiochus 摘录](https://www.hellenisticastrology.com/translations/porphyry-antiochus-excerpts.pdf)
  的公开引文；
- 围攻、遏制与干预的解释与“目标两侧约 7°”的例子参考
  [古典占星技法｜光线围攻（含学习资料推荐）](https://sectastrology.com/enclosure/)
  对 Demetra George《Ancient Astrology in Theory and Practice》第 49
  章的介绍；
- “the enclosure is broken if another planet casts a ray into the
  space between”的概括另参考
  [Moira Lexicon: Besiegement](https://moira-astro.com/lexicon/besiegement)；
- 既有五种围攻的边界沿用
  [ADR-0187](0187-western-besiegement.md)、
  [ADR-0191](0191-western-ray-besiegement.md)、
  [ADR-0230](0230-western-benefic-besiegement.md)、
  [ADR-0233](0233-western-al-biruni-besiegement.md) 与
  [ADR-0234](0234-western-al-biruni-ray-besiegement.md)；
- 本仓库按上述公开描述与自身 `Chart` 黄经数据独立实现几何与验证，不
  复制其代码、数据表、字符串表或资源；7° 为项目入口默认值，不声称是
  所有传统统一常数；不包含身体距离判定、其他相位、入相/出相、救应/
  解除的其他变体、`Chart`/界面/LAP 接入或其他作者的差异表。

## 后续

- 单颗包围星的两条整宫光线构成的遏制由
  [ADR-0236](0236-western-containment.md) 的 `containments` 提供；本 ADR
  的干预光线规则不变。
- 未被干预的身体围困组合由
  [ADR-0237](0237-western-unmitigated-besiegements.md) 的
  `unmitigated_besiegements` 提供；本 ADR 的干预光线规则不变。
