# ADR-0247：西洋扩展 90°盘与中点树

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：新增 `ExtendedDial90Position`、
  `ExtendedDial90Contact`、`ExtendedDial90MidpointPicture`、
  `ExtendedDial90TreeEntry`、`ExtendedDial90Set` 与 `dial90_extended`；
  复用 `Dial90Options`；位于 `qizheng::western` 核心库；不修改
  `dial90`、`chart_midpoints_extended`、`midpoint_aspects_extended`、
  `hermetic_lots`、`Chart`、星历、盘种、应用界面或 LAP
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`、[ADR-0199](0199-western-dial90-midpoint-tree.md)、
  [ADR-0245](0245-western-extended-midpoints-with-hermetic-lots.md) 与
  [ADR-0246](0246-western-extended-midpoint-aspects.md) 的后续说明；
  不新增星历、数据文件、依赖或页面
- 承接：[ADR-0199](0199-western-dial90-midpoint-tree.md) 的 12 锚点
  90°盘与中点树、[ADR-0159](0159-western-hermetic-lots.md) 的七赫尔墨斯
  点、[ADR-0245](0245-western-extended-midpoints-with-hermetic-lots.md) 的
  19 锚点扩展中点表与
  [ADR-0246](0246-western-extended-midpoint-aspects.md) 的扩展中点相位
- 决定：把 90°盘的盘面位置、合/刑/冲硬相位接触与中点树扩展到 19 个
  扩展锚点，盘面规则、容许度语义与排序保持不变

## 背景

[ADR-0199](0199-western-dial90-midpoint-tree.md) 的 `dial90` 只覆盖十曜、
上升与中天共 12 个锚点；[ADR-0245](0245-western-extended-midpoints-with-hermetic-lots.md)
与 [ADR-0246](0246-western-extended-midpoint-aspects.md) 已把 19 个扩展
锚点接入中点表与中点相位，但 90°盘与中点树仍是 12 锚点。缺口对照第 21
域仍记录“尚无其他更多锚点等变体”。

本轮新增独立的扩展入口：不改变既有 12 锚点 `dial90`，而是把同一盘面
位置、硬相位接触与中点树规则应用到 19 个扩展锚点。

## 决定

1. 新增 `ExtendedDial90Position`（`point`、`longitude_deg`、
   `dial_position_deg`）、`ExtendedDial90Contact`（`first`、`second`、
   `kind`、`exact_angle_deg`、`separation_deg`、`orb_deg`）、
   `ExtendedDial90MidpointPicture`（`focus`、`first`、`second`、`kind`、
   `exact_angle_deg`、`midpoint_longitude_deg`、
   `midpoint_dial_position_deg`、`separation_deg`、`orb_deg`）、
   `ExtendedDial90TreeEntry`（`focus`、`pictures`）与
   `ExtendedDial90Set`（`allowed_orb_deg`、`points`、`contacts`、
   `midpoint_tree`）；`points` 与 `midpoint_tree` 固定为 19 项。
2. 新增 `dial90_extended(chart, options)`；选项复用
   `Dial90Options`（`orb_deg` 默认 1.0°）。
3. 锚点取十曜、上升、中天与 `hermetic_lots(chart)` 的七个赫尔墨斯点；
   要求十曜齐全且本命黄经有限、上升/中天有限，并满足 `hermetic_lots`
   的全部输入要求（七古典行星、上升、宫头覆盖七点、地球定向、真黄赤
   交角与地点；太阳黄纬有限）；`hermetic_lots` 的错误原样传播；七点
   黄经非有限时另返回
   `extended dial 90 require finite hermetic lot longitudes`；不要求速度、
   其他星体黄纬、相位表或宫头覆盖全部扩展中点。
4. 盘面与接触：
   - 每个锚点的归一化黄经对 90° 取模得到盘面位置；距 90° 不足 1e-9°
     时按 0° 处理（与 `dial90` 相同）；
   - `contacts` 对 `first < second` 的 19 个锚点枚举，黄道间隔落在合
     0°、刑 90°、冲 180° 之一的 `orb_deg` 内时记录最近的硬相位；
   - 结果顺序同 `dial90`：`contacts` 按 `first < second` 排列。
5. 中点树：
   - 对每个焦点（19 个锚点）检查不含该焦点的两两锚点对，以较短弧中点
     为被合相点；若焦点与中点的黄道间隔落在合/刑/冲之一的容许度内，
     生成一条 `ExtendedDial90MidpointPicture`；
   - `midpoint_tree` 按 `ExtendedMidpointAnchor` 顺序固定 19 个条目；
     每条目的 `pictures` 按 `first < second` 排列，焦点不会出现在生成
     中点的两个锚点中；
   - 同一焦点/锚点对至多一条图像，`kind` 取最近的硬相位。
6. 不调用星历、不写入 `Chart`、不修改既有 `dial90`、
   `chart_midpoints_extended`、`midpoint_aspects_extended`、
   `hermetic_lots`、组合中点盘、盘种、界面或 LAP；不包含 45°/22.5°
   折叠盘、对点独立相位、中点与中点之间的相位、宫头触发或解释文本。

## 验证

- 桩测试（太阳 0°、月亮 90°、水星 10°、金星 20°、火星 30°、木星 40°、
  土星 50°、天王/海王/冥王 60/70/80°；真黄赤交角 23.4392911°、视线经时
  0°、赤道地点、上升 100°、中天 10°、宫头从 100° 每 30°）：
  - 默认选项返回 19 个盘面位置、20 个接触与 153 条中点树图像；
    首接触为 Sun/Moon 的 90° 刑相，末接触为 Spirit/Necessity 的 90° 刑相；
    首条图像为 Sun 焦点对 Saturn/Victory 的 90° 中点刑相；末条图像为
    Nemesis 焦点对 Spirit/Eros 的 60° 中点冲相；
  - 扩展盘面位置、接触与按焦点过滤的基础 12 锚点树与 `dial90` 逐字段
    一致；
  - 将月亮改为 90.4° 后，`orb_deg=0.5` 返回 18 个接触与 142 条图像，
    Sun/Moon 接触为 90.4° 刑相（偏差 0.4°），Fortune/Spirit 的 0.8° 接触
    被排除；首条图像为 Sun 焦点对 Saturn/Victory 的 90.2° 中点刑相
    （偏差 0.2°）；`orb_deg=0.1` 返回 4 个接触与 39 条图像并排除上述
    0.2°/0.4° 项；
  - 隔离速度与除太阳外黄纬；错误路径覆盖缺十曜、十曜黄经非有限、上升/
    中天非有限、太阳黄纬非有限、地球定向非有限、非法地点、宫头非有限、
    宫头不覆盖七点与非法容许度。
- 真实 DE440s：
  - 以 `hermetic_lots` 与 `Chart` 的十曜、上升/中天重建 19 个锚点；
  - 独立重算 19 个盘面位置、全部接触与 19 个焦点 × 153 个锚点对的
    中点树图像，逐字段比较；默认结果非空。
- 三套构建零警告、CTest（18/18、19/19、19/19）与应用 LAP 启动/输入
  面板状态冒烟通过；此前 29 条临时 LAP 脚本在本机重启后已被清理，本轮
  未逐条重跑；本轮未改动应用代码，界面与截图未改动；本地 Markdown 链接
  无缺失。

## 来源

- 90°盘、硬相位接触与中点树规则沿用
  [ADR-0199](0199-western-dial90-midpoint-tree.md)；七赫尔墨斯点沿用
  [ADR-0159](0159-western-hermetic-lots.md)；19 个扩展锚点沿用
  [ADR-0245](0245-western-extended-midpoints-with-hermetic-lots.md)；
- 本仓库按既有公开规则与自身 `Chart` 独立计算，不复制任何软件代码、
  数据表、字符串表或资源；不包含其他阿拉伯点、交点、虚点、其他中点
  锚点或 45°/22.5° 折叠盘变体。

## 后续

- 扩展 45°/22.5° 折叠盘由
  [ADR-0248](0248-western-extended-folded-midpoint-dials.md) 的
  `midpoint_dial_extended` 提供；本 ADR 的扩展 90°盘与中点树不变。
