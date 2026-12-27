# ADR-0246：西洋含七赫尔墨斯点的扩展中点相位

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：新增 `ExtendedMidpointAspect`、
  `ExtendedMidpointAspectSet` 与 `midpoint_aspects_extended`；复用
  `MidpointAspectOptions` 与 `MidpointPole`；位于 `qizheng::western`
  核心库；不修改 `midpoint_aspects`、`chart_midpoints_extended`、
  `hermetic_lots`、`Chart`、星历、盘种、应用界面或 LAP
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`、[ADR-0165](0165-western-midpoint-aspects.md)、
  [ADR-0211](0211-western-midpoint-opposite-aspects.md) 与
  [ADR-0245](0245-western-extended-midpoints-with-hermetic-lots.md) 的
  后续说明；不新增星历、数据文件、依赖或页面
- 承接：[ADR-0165](0165-western-midpoint-aspects.md) 与
  [ADR-0211](0211-western-midpoint-opposite-aspects.md) 的 12 锚点中点
  相位，[ADR-0159](0159-western-hermetic-lots.md) 的七赫尔墨斯点，以及
  [ADR-0245](0245-western-extended-midpoints-with-hermetic-lots.md) 的
  19 锚点扩展中点表
- 决定：把同一五个主相位与 direct/opposite 检查扩展到 19 个扩展锚点的
  171 个中点，触发点也取 19 个扩展锚点中除组成锚点外的 17 个

## 背景

[ADR-0245](0245-western-extended-midpoints-with-hermetic-lots.md) 已提供
含七赫尔墨斯点的 19 锚点 171 对扩展中点表，但只计算位置与落宫；
[ADR-0165](0165-western-midpoint-aspects.md) 与
[ADR-0211](0211-western-midpoint-opposite-aspects.md) 的中点相位只覆盖
12 个基础锚点的 66 个中点与 12 个触发锚点。缺口对照第 21 域仍未把
扩展锚点与中点相位组合。

本轮新增独立的扩展中点相位入口：既不改变既有 12 锚点中点相位，也不
改变扩展中点表、`hermetic_lots` 或 `Chart`。

## 决定

1. 新增 `ExtendedMidpointAspect`：字段与 `MidpointAspect` 相同
   （`first`、`second`、`trigger`、`kind`、`midpoint_longitude_deg`、
   `exact_angle_deg`、`separation_deg`、`orb_deg`、`pole`），但
   `first`/`second`/`trigger` 改用 `ExtendedMidpointAnchor`。
2. 新增 `ExtendedMidpointAspectSet`（`allowed_orb_deg`、`aspects`、
   `include_opposite`），以及
   `midpoint_aspects_extended(chart, options)`。
3. 选项复用 `MidpointAspectOptions`（`orb_deg` 默认 1.5°、
   `include_opposite` 默认 false）；`MidpointPole` 复用既有
   `Direct`/`Opposite`。
4. 取值与校验：
   - 十曜按 `kBodyOrder` 取黄经，要求齐全且有限；要求上升与中天黄经
     有限；
   - 七个赫尔墨斯点由 `hermetic_lots(chart)` 取得，错误原样传播；因此
     同时要求七古典行星、上升、宫头覆盖七点、地球定向、真黄赤交角与
     地点有效（以及太阳黄纬有限）；七点黄经非有限时另返回
     `extended midpoint aspects require finite hermetic lot longitudes`；
   - 不要求速度、其他星体黄纬或相位表；不要求宫头覆盖全部 171 个
     扩展中点，也不计算落宫。
5. 相位规则：
   - 对 `first < second` 的 19 个锚点按 `ExtendedMidpointAnchor` 枚举序
     两两配对，共 171 个中点；每个中点再检查除组成锚点外的 17 个锚点；
   - direct 采用与 `chart_midpoints` 相同的较短弧中点规则（归一后取
     平均，差值超过 180° 时减 180°，恰为 180° 保留该根）；对点恒为
     `normalize(direct + 180°)`；
   - 只匹配合 0°、六合 60°、刑 90°、拱 120°、冲 180° 五个主相位，五者
     共用 `options.orb_deg`；每个中点/触发锚点对至多返回误差最小的一条；
   - `include_opposite=false` 时只检查 direct；为 true 时对同一触发锚点
     另行检查对点并记录 `MidpointPole::Opposite`；
   - 结果按中点锚点对顺序、再按触发锚点枚举序、同一触发锚点下 direct
     后 opposite 排列；`allowed_orb_deg` 与 `include_opposite` 记录本次
     采用值。
6. 不调用星历、不写入 `Chart`、不修改既有 `midpoint_aspects`、
   `chart_midpoints_extended`、`hermetic_lots`、组合中点盘、盘种、界面
   或 LAP；不包含中点与中点之间的相位、宫头触发、次相位、按极向分别
   设置容许度、按星体容许度、入相/出相、相位搜索或盘面显示。

## 验证

- 桩测试（太阳 0°、月亮 90°、水星 10°、金星 20°、火星 30°、木星 40°、
  土星 50°、天王/海王/冥王 60/70/80°；真黄赤交角 23.4392911°、视线经时
  0°、赤道地点、上升 100°、中天 10°、宫头从 100° 每 30°）：
  - 默认选项返回 310 条 direct 相位、`allowed_orb_deg=1.5`、
    `include_opposite=false`；首条为 Sun/Venus 对 Mercury 的 10° 合相，
    末条为 Courage/Nemesis 对 Victory 的 250° 拱相；
  - 过滤 `first`/`second`/`trigger` 都小于 12 的项，与
    `midpoint_aspects` 的结果逐字段一致；
  - `include_opposite=true` 返回 620 条，direct/opposite 成对交替，对点
    黄经相差 180°、角距之和为 180°、偏差相同；
  - 将月亮改为 90.4° 后核对 `hermetic_lots` 的七点（190.4、9.6、110.4、
    280.4、260.4、130.4、240.4°）；`orb_deg=0.5` 返回 286 条，含
    Moon/Mercury 对 Saturn 的 0.2° 合相；`orb_deg=0.1` 返回 68 条并排除
    该项；
  - 速度与除太阳外的黄纬非有限不影响结果；
  - 错误路径覆盖缺十曜、十曜黄经非有限、上升/中天非有限、太阳黄纬非
    有限、地球定向非有限、非法地点、宫头非有限、宫头不覆盖七点与非法
    容许度。
- 真实 DE440s：
  - 以 `hermetic_lots` 与 `Chart` 的十曜、上升/中天重建 19 个锚点；
  - 对全部 171 个中点 × 17 个触发锚点独立重算 direct 与 opposite 的
    五主相位匹配、精确角、角距、偏差与排序，逐字段比较；默认结果非空。
- 三套构建零警告、CTest（18/18、19/19、19/19）与应用 LAP 启动/输入
  面板状态冒烟通过；此前 29 条临时 LAP 脚本在本机重启后已被清理，本轮
  未逐条重跑；本轮未改动应用代码，界面与截图未改动；本地 Markdown 链接
  无缺失。

## 来源

- 中点定义与较短弧规则沿用
  [ADR-0160](0160-western-chart-midpoints.md)；中点相位与对点独立检查
  沿用 [ADR-0165](0165-western-midpoint-aspects.md) 与
  [ADR-0211](0211-western-midpoint-opposite-aspects.md)；七赫尔墨斯点
  沿用 [ADR-0159](0159-western-hermetic-lots.md)；扩展锚点沿用
  [ADR-0245](0245-western-extended-midpoints-with-hermetic-lots.md)；
- 本仓库按既有公开规则与自身 `Chart` 独立计算，不复制任何软件代码、
  数据表、字符串表或资源；不包含其他阿拉伯点、交点、虚点、其他中点
  锚点或中点相位搜索之外的传统变体。

## 后续

- 扩展 90°盘与中点树由
  [ADR-0247](0247-western-extended-dial90-midpoint-tree.md) 的
  `dial90_extended` 提供；本 ADR 的 19 锚点中点相位不变。
- 12 锚点的中点与中点相位由
  [ADR-0250](0250-western-midpoint-to-midpoint-aspects.md) 的
  `midpoint_to_midpoint_aspects` 提供；本 ADR 的 19 锚点触发口径不变。
- 19 个扩展锚点的中点与中点相位由
  [ADR-0252](0252-western-extended-midpoint-to-midpoint-aspects.md) 的
  `midpoint_to_midpoint_aspects_extended` 提供；本 ADR 的锚点对中点
  相位口径不变。
