# ADR-0211：西洋中点对点独立相位

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：新增 `MidpointPole`；在
  `MidpointAspectOptions` 中新增 `include_opposite`（默认 false）、在
  `MidpointAspect` 中新增 `pole`、在 `MidpointAspectSet` 中记录
  `include_opposite`；扩展现有 `midpoint_aspects`；不修改 `Chart`、默认
  direct-only 结果、既有 `chart_midpoints`/中点盘/相位、盘种、应用界面、
  LAP 或截图
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`；不新增星历、数据文件、依赖或页面
- 承接：[ADR-0165](0165-western-midpoint-aspects.md) 的中点相位、
  [ADR-0160](0160-western-chart-midpoints.md) 的 direct/opposite 极点，以及
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 21 域“中点”的对点独立
  相位缺口
- 决定：在既有 `midpoint_aspects` 上增加显式对点选项；默认仍只检查
  direct 短弧中点，启用后另行检查 opposite 极点并逐条记录极向

## 背景

[第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 21 域在中点表、中点相位、
90°盘与 45°/22.5°盘之外，仍列“对点独立相位”。既有 ADR-0165 只检查
较短弧中点（direct），把对点附近的触发呈现为 direct 上的冲相，并明确
不计算对点独立表，以避免“对点合相 + direct 冲相”的重复输出。

公开中点资料把 direct 中点与 180° 对点都视为敏感点；如果逐点检查两者，
同一触发锚点可能在两处分别形成互补相位：direct 合相对 opposite 冲相、
direct 六合相对 opposite 拱相、direct 刑相对 opposite 刑相。由于这会改变
既有结果数量和语义，本轮用显式 `include_opposite` 选项提供该能力，默认
保持原有 direct-only 行为。

## 决定

1. 新增 `MidpointPole { Direct, Opposite }`，表示被相位极点是较短弧中点
   还是其 180° 对点。
2. `MidpointAspectOptions` 末尾追加 `include_opposite = false`。
   `MidpointAspectSet` 末尾记录 `include_opposite`；`MidpointAspect` 末尾
   追加 `pole`，默认 `Direct`。
3. `midpoint_aspects` 继续按原有 `first < second`、排除组成锚点、
   五个主相位、统一 `orb_deg` 与最佳匹配规则检查 direct。若
   `include_opposite=true`，对同一 `first`/`second`/`trigger` 再检查
   `normalize(direct + 180)` 的 opposite 极点；匹配与允许度规则相同。
4. 排序为：中点锚点对、触发锚点、然后 direct 在 opposite 之前。默认
   `false` 时不产生 opposite 行，结果与排序与既有实现完全一致；启用后
   同一触发可能同时产生 direct 与 opposite 两条互补相位，均视为独立
   结果，不合并也不去重。`midpoint_longitude_deg` 保存实际被相位极点的
   归一化黄经，`pole` 说明其极向。
5. 其余输入校验、错误语义、`allowed_orb_deg` 与不依赖宫头/黄纬的边界
   不变；`chart_midpoints`、`dial90`、`midpoint_dial`、中点树、盘种、
   界面与 LAP 均不变。
6. 不实现除五个主相位之外的对点次相位、按极向分别配置容许度、对点
   进入 90°/45°/22.5°盘、更多中点锚点、页面或 LAP。

## 依据

- direct/opposite 极点与较短弧中点沿用
  [ADR-0160](0160-western-chart-midpoints.md)；direct-only 规则与不让
  对点合相与 direct 冲相重复的原始决定沿用
  [ADR-0165](0165-western-midpoint-aspects.md)；
- “中点与其对点都可作为敏感点”以及主要相位检查的公开说明参考
  [Midpoint (astrology)](https://en.wikipedia.org/wiki/Midpoint_(astrology))、
  [Midpoints: Calculation, Dials and Planetary Pictures](https://astrobot.chat/en/library/knowledge/techniques/modern/midpoint_techniques)
  与公开中点讨论；本仓库只按公开概念与自身统一相位引擎实现，不复制
  任何第三方代码、数据表或字符串表；
- 显式 `include_opposite` 是本项目为兼容旧结果而选择的接口边界；不把它
  描述为所有中点体系都必须输出两套独立相位。

## 验证

- `qizheng.western` 桩盘核对：
  - 默认结果的 `include_opposite=false`，全部行 `pole=Direct`，既有
    Sun/Moon 中点 9 条 direct 相位、顺序与几何不变；
  - 启用 `include_opposite` 后 Sun/Moon 中点每个触发锚点依次产生
    Direct 与 Opposite 两行：极向、相位互补（合↔冲、六合↔拱、刑↔刑）、
    direct 中点 0°/opposite 中点 180°、对点间隔 `180 − direct 间隔`、
    容许度与偏差不变；核对中天触发点 1.5° 边界仍进入两套结果；
  - 默认与启用路径的容许度、排序与错误路径不变。
- `qizheng.chart_jpl` 用真实 DE440s 核对：
  - 启用 `include_opposite` 后结果数恰好为默认结果数的两倍；
  - 每一对相邻行是同一中点/触发锚点的 Direct 行与 Opposite 行，
    Direct 行与默认结果逐项一致，Opposite 行相位互补、中点黄经相差
    180°、间隔为 `180 − direct`、偏差与容许度一致；
  - 结果顺序与 direct-before-opposite 规则一致。
- 三套构建零警告、CTest（18/18、19/19、19/19）与全部 29 条 LAP 通过；
  本地 Markdown 链接无缺失，应用界面与截图未改动。

## 后果

- 第 21 域“中点”在默认 direct-only 之外新增显式 opposite 独立相位；
  仍为“部分”，因为更多中点锚点、对点次相位、对点进入折叠盘等尚未
  实现；25 域总体计数保持**完整 8、部分 17、缺 0**；
- 默认 `midpoint_aspects` 调用、既有测试与所有中点/盘型 API 不受影响；
  启用新选项会得到互补的两套相位，调用方应按 `pole` 区分；
- 后续如需对点独立容许度、次相位或盘面显示，应新增显式选项/接口，
  不改变本 ADR 的默认 direct-only 与显式 opposite 语义。

## 来源与边界

本 ADR 只使用公开中点/对点概念与本仓库既有点几何、匹配引擎。没有引入
新的星历、数据表、依赖或页面；不声称与任何商业软件的“中点相位”
结果数量、对点去重、容许度或界面一致。

## 后续

- 扩展锚点的中点相位由
  [ADR-0246](0246-western-extended-midpoint-aspects.md) 的
  `midpoint_aspects_extended` 提供；本 ADR 的 12 锚点结果不变。
