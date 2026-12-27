# ADR-0229：西洋星历层尊贵合计（必然、互容与星历偶然）

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：新增 `EphemerisDignityTotalOptions`、
  `EphemerisDignityTotalSet` 与 `dignity_totals_with_ephemeris`
  （位于 `qizheng_ephemeris`）；不修改 `Chart`、核心 `dignity_totals`、
  既有 `accidental_dignities_with_ephemeris`、盘种、应用界面或 LAP
- 范围：`include/qizheng/western_stars.hpp`、
  `src/ephemeris/western_stars.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`、相关 ADR 的后续说明；不新增星历、数据文件、依赖或页面
- 承接：[ADR-0225](0225-western-dignity-totals.md) 的核心尊贵合计、
  [ADR-0227](0227-western-ephemeris-accidental-dignities.md) 的星历
  偶然扩展、[ADR-0167](0167-western-dignity-scores-almuten.md) 的必然
  评分
- 决定：新增一步式星历层合计，把核心必然/互容分与含节点、固定恒星的
  偶然分合成；核心 `dignity_totals` 仍只使用核心偶然评分，行为不变

## 背景

ADR-0225 的 `dignity_totals` 把必然评分、同类型庙/旺互容与核心偶然
评分合计，其偶然分不含南北交点与固定恒星。ADR-0227 已在星历层提供
`accidental_dignities_with_ephemeris`，在核心偶然分上追加北/南交点
（+4/-4）与 Regulus/Spica/Algol（+6/+5/-5）合相项，但还没有一个接口
把它们与必然、互容合并。本仓库继续保持核心库不调用星历的分层，因此在
`qizheng_ephemeris` 增加新的合计函数，而不改变核心 API。

## 决定

1. 新增 `EphemerisDignityTotalOptions`：
   - `total`：既有 `DignityTotalOptions`，含必然选项 `essential`、
     基础偶然选项 `accidental` 与 `include_mutual_reception`；其中
     `accidental` 同时传给星历偶然扩展作为基础选项；
   - `node_orb_deg`（默认 1°）、`regulus_orb_deg`（默认 6°）、
     `spica_orb_deg`（默认 5°）、`algol_orb_deg`（默认 5°），含义与
     ADR-0227 的 `EphemerisAccidentalDignityOptions` 相同。
2. 新增 `EphemerisDignityTotalSet`：
   - `options` 回显完整输入；`node_model` 记录本次实际使用的真/平交点；
   - `bodies` 为七颗古典行星的 `DignityTotal`（日、月、水、金、火、
     木、土），其中 `accidental_score` 含节点与固定恒星项；
   - `accidental` 保存完整的 `EphemerisAccidentalDignitySet`，供读取
     节点/恒星黄经与逐行星分项。
3. 新增
   `dignity_totals_with_ephemeris(provider, chart, node_model, options)`：
   - 先调用 `dignity_totals(chart, options.total)` 取得必然分与互容分
     （其核心偶然分不使用、由下一步替换）；
   - 再调用 `accidental_dignities_with_ephemeris(provider, chart,
     node_model, ephemeris_accidental_options)`，其基础偶然选项为
     `options.total.accidental`，四个容许度取本选项；
   - 对每颗行星：`total_score = essential_score +
     mutual_reception_score + accidental_score`，其中 `accidental_score`
     为星历偶然结果的总分；结果写入 `bodies` 并保留 `accidental` 明细；
   - 需要同时满足 `dignity_totals` 与星历偶然扩展的输入要求；
     `node_model` 无默认值，须显式选择；不读取 `Chart::aspects`、不调用
     星历之外的数据、不修改 `Chart`；错误带
     `dignity totals with ephemeris:` 上下文。
4. 不包含：宫位/日主/时主加重、宫神星加重、中天宫神星、光线围攻、
   互容之外的其他尊贵加权、交点/恒星之外的其他 Lilly 项、解释文本、
   盘面或 LAP；结果仍不是完整 Lilly 尊贵总分。核心 `dignity_totals`、
   `accidental_dignities` 与 `accidental_dignities_with_ephemeris` 的
   默认行为均不变。

## 验证

- 真实 DE440s 测试以默认选项核对：核心合计的必然/互容分与星历偶然
  总分均落入 `bodies`，每颗行星的 `total_score` 等于三项之和，
  `accidental` 明细与独立调用 `accidental_dignities_with_ephemeris`
  的节点/恒星黄经、选项与分项一致；
- 核对 `include_mutual_reception=false` 时互容为 0；自定义必然体系、
  基础偶然部分相阈值与星历阈值回显并影响结果；`MeanNode` 路径；
- 错误路径：非法 `node_model`、负交点容许度、非法必然/偶然选项、
  缺太阳、provider 恒星/交点失败（经扩展函数返回）；
- 三套构建零警告、CTest（18/18、19/19、19/19）与应用 LAP 启动/输入
  面板状态冒烟通过；此前 29 条临时 LAP 脚本在本机重启后已被清理，本轮
  未逐条重跑；应用 CTest 19/19 覆盖交互，且本轮未修改应用界面；本地
  Markdown 链接无缺失，应用界面与截图未改动。

## 来源

- 权重与边界沿用
  [ADR-0225](0225-western-dignity-totals.md) 与
  [ADR-0227](0227-western-ephemeris-accidental-dignities.md) 所引的
  Lilly《Christian Astrology》（1647）偶然尊贵表、固定恒星与月球
  交点条目；本轮不新增外部数据或来源；
- 本仓库按自身 `Chart`、核心合计与星历偶然接口组合实现，不复制第三方
  代码、数据表、字符串表或软件资源；不包含上述未实现项目或
  `Chart`/界面/LAP 接入。
