# ADR-0254：西洋中点与中点相位的 opposite 极点

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：`MidpointToMidpointAspectOptions` 追加
  `include_opposite`（默认 false）；`MidpointToMidpointAspect` 与
  `ExtendedMidpointToMidpointAspect` 追加 `MidpointPole pole`（默认
  `Direct`）；`MidpointToMidpointAspectSet` 与
  `ExtendedMidpointToMidpointAspectSet` 追加 `include_opposite`；
  `midpoint_to_midpoint_aspects` 与
  `midpoint_to_midpoint_aspects_extended` 在开启时对同一对中点另检查
  第一中点 direct 对第二中点 opposite 的独立相位，direct 先行；默认
  关闭时旧结果、顺序与字段值不变；位于 `qizheng::western` 核心库；
  不修改 `Chart`、星历、盘种、应用界面或 LAP
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`、[ADR-0250](0250-western-midpoint-to-midpoint-aspects.md)
  与 [ADR-0252](0252-western-extended-midpoint-to-midpoint-aspects.md)
  的后续说明；不新增星历、数据文件、依赖或页面
- 承接：[ADR-0250](0250-western-midpoint-to-midpoint-aspects.md) 的
  12 锚点中点与中点相位、[ADR-0252](0252-western-extended-midpoint-to-midpoint-aspects.md)
  的 19 锚点扩展中点与中点相位，以及
  [ADR-0165](0165-western-midpoint-aspects.md) 与
  [ADR-0211](0211-western-midpoint-opposite-aspects.md) 的中点相位
  direct/opposite 口径
- 决定：把 `midpoint_aspects` 的 opposite 独立检查扩展到中点对中点相位，
  以第一中点 direct 对第二中点 opposite 的独立相位表达两中点轴的
  opposite 关系；默认关闭，旧结果不变

## 背景

[ADR-0250](0250-western-midpoint-to-midpoint-aspects.md) 与
[ADR-0252](0252-western-extended-midpoint-to-midpoint-aspects.md) 只比较
两中点的 direct 对 direct。中点轴的对点是 180° 关系，
`midpoint_aspects` 已用 `MidpointPole::Direct`/`Opposite` 与
`include_opposite` 表达“第三锚点对中点及其对点”的相位。中点对中点同样
存在对 opposite 极点关系的查看需求，文档与缺口清单仍记录“opposite 极点
独立行”未提供；为保持旧调用与默认结果不变，本轮把它做成显式选项。

## 决定

1. 复用 `MidpointPole`。`MidpointToMidpointAspectOptions` 追加
   `bool include_opposite = false;`；两个结果集合追加同名
   `include_opposite` 字段记录本次选项；两个相位结构追加
   `MidpointPole pole = MidpointPole::Direct;`。
2. 对每对中点（按原有 `left < right` 中点对顺序）：先以
   `a.longitude` 对 `b.longitude` 匹配五主相位，匹配时追加
   `pole=Direct`；若 `options.include_opposite`，再以
   `a.longitude` 对 `normalize_degrees(b.longitude + 180.0)` 匹配五主
   相位，匹配时追加 `pole=Opposite`。同一对中点最多两条结果，direct
   在 opposite 之前；结果整体仍按第一中点对、第二中点对顺序。
3. 不检查第一中点 opposite 对第二中点 direct（与上面相差 180°，等价），
   也不检查 opposite 对 opposite（与 direct 对 direct 等价）；因此不会
   把同一轴关系重复列出。
4. 相位匹配、`orb_deg` 共用、误差最小与并列规则、共享组成锚点排除与
   输入要求均不变；`include_opposite` 不引入新的错误路径。
5. 默认 `include_opposite=false` 时，两函数的结果数量、顺序、锚点、
   相位、中点黄经、精确角、间隔与偏差逐字段不变；新增的 `pole` 默认
   为 `Direct`。

## 测试

- 桩测试（`tests/western_test.cpp`）：
  - 12 锚点盘（月亮 190.4°）默认结果仍为 148/118 条且集合
    `include_opposite` 为 false；开启后 296 条，首条为 Direct
    Sun/Moon 对 Sun/Mercury 刑（275.2°/5.0°、间隔 89.8°、偏差 0.2°），
    第二条为同一对中点的 Opposite 刑（275.2°/185.0°、间隔 90.2°、
    偏差 0.2°），末条为 Opposite 合（265°/265°）；所有 Direct 条目
    逐字段等于默认结果；排除共享与 opposite 同开为 236 条、首条 Direct
    冲、第二条 Opposite 合（275.2°/275.0°、间隔与偏差 0.2°）；
  - 19 锚点盘（月亮 90.4°）默认仍为 1544/1272 条且字段为 false；
    开启后 3088 条，首条 Direct 拱（45.2°/165.4°、间隔 120.2°、
    偏差 0.2°），第二条 Opposite 六合（45.2°/345.4°、间隔 59.8°、
    偏差 0.2°），末条 Opposite 冲（185.4°/5.4°）；排除共享与 opposite
    同开为 2544 条、首条 Direct 合（45.2°/45.0°）、第二条 Opposite 冲
    （45.2°/225.0°、间隔 179.8°）；Direct 条目逐字段等于默认结果。
- 真实 DE440s（`tests/chart_jpl_test.cpp`）：
  - 12 锚点与 19 锚点两处独立重算均增加
    `MidpointToMidpointAspectOptions{1.5, false, true}` 选项；期望结构
    增加 `pole`，对每对中点先重算 direct、再重算第一中点 direct 对第二
    中点 opposite 的独立相位；逐字段核对 `pole`、锚点、相位、黄经、
    精确角、间隔与偏差，并核对集合 `include_opposite` 字段。
- 三套构建零警告、CTest（18/18、19/19、19/19）与应用 LAP 启动/输入
  面板状态冒烟通过；此前 29 条临时 LAP 脚本在本机重启后已被清理，本轮
  未逐条重跑；本轮未改动应用代码，界面与截图未改动；本地 Markdown 链接
  无缺失。

## 来源与边界

- 中点相位 direct/opposite 口径沿用
  [ADR-0165](0165-western-midpoint-aspects.md) 与
  [ADR-0211](0211-western-midpoint-opposite-aspects.md) 的公开中点概念
  与来源；本仓库按自身较短弧中点、统一五主相位与显式 `pole` 字段独立
  实现，不复制任何软件代码、数据表、字符串表或资源；
- 本 ADR 明确“第一中点 direct 对第二中点 opposite”为本项目表达两中点
  轴对点关系的接口约定，不把它写成唯一的历史做法；相反组合不重复输出。
