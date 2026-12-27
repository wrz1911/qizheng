# ADR-0224：西洋偶然尊贵的吉凶星部分相成相与火土夹宫

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：`AccidentalDignityKind` 追加
  `BeneficConjunction`、`BeneficTrine`、`BeneficSextile`、
  `MaleficConjunction`、`MaleficOpposition`、`MaleficSquare`、
  `Besieged`；`AccidentalDignityComponent` 追加 `witness`；
  `AccidentalDignityOptions` 追加 `include_aspects`、
  `partile_orb_deg`、`include_besiegement`、`besiegement_orb_deg`；
  扩展 `accidental_dignities` 与 `accidental_dignity_kind_name`；位于
  `qizheng::western` 核心库；不修改 `Chart`、星历、宫位/相位、盘种、
  应用界面、LAP 或截图
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`、相关 ADR 的后续说明；不新增星历、数据文件、依赖或页面
- 承接：[ADR-0223](0223-western-accidental-dignities.md) 的偶然尊贵
  基础评分与 [ADR-0187](0187-western-besiegement.md) 的身体夹宫
- 决定：在偶然尊贵基础评分上追加 Lilly 表中的吉/凶星部分相成相
  （金星、木星与火星、土星）与被火星与土星身体夹宫（-5）

## 背景

[ADR-0223](0223-western-accidental-dignities.md) 实现了 Lilly 偶然尊贵
表中的宫位、顺逆、快慢、太阳距离、月盈亏与东出/西入极性，但明确不含
成相、互容、交点、恒星与围攻等其余项。本轮补齐其中只依赖七古典行星
黄经、且项目内已有可复用规则的两类：

- **吉/凶星部分相成相**：Lilly 偶然尊贵表中，与吉星（金星、木星）
  的合相/拱相/六合计 +5/+4/+3；与凶星（火星、土星）的合相/冲相/刑相
  计 -5/-4/-3。传统“部分相（partile）”指与精确相位相差不到 1°；
  公开整理通常按严格小于 1° 的残差判定。目标与同一颗见证星可能同时
  接近多个精确角度的风险，通过约束容许度 `< 30°` 避免（吉星角度间隔
  60°，凶星角度间隔 90°）。
- **被火星与土星夹宫**：表中“besieged by Mars and Saturn”计 -5。项目
  已有 `besiegements` 身体夹宫（ADR-0187）：目标须位于火星与土星之间、
  两侧间距各不超过 `orb_deg`，目标与某颗凶星同经时不报告。该定义与
  本轮所需的“被火土夹持”一致，直接复用而不另造口径。

互容（庙/旺互容）、南北交点合相、Regulus/Spica/Algol 固定恒星合相、
光线围攻（Sahl）与喜乐/宗派等仍不在本轮范围内；其中互容属于必然
尊贵体系（另有独立 `receptions` API），后续再决定如何纳入总分。

## 决定

1. `AccidentalDignityKind` 末尾追加七个枚举值，顺序为
   `BeneficConjunction`、`BeneficTrine`、`BeneficSextile`、
   `MaleficConjunction`、`MaleficOpposition`、`MaleficSquare`、
   `Besieged`；`accidental_dignity_kind_name` 分别返回“吉星合相”
   “吉星拱相”“吉星六合”“凶星合相”“凶星冲相”“凶星刑相”
   “火土夹宫”，原有名称不变。
2. `AccidentalDignityComponent` 追加
   `std::optional<Body> witness`：部分相成相项记录金星、木星、火星或
   土星中的见证星；其余分项为 `nullopt`。原有分项的 `kind`/`weight`
   不变。
3. `AccidentalDignityOptions` 追加：
   - `include_aspects`（默认 true）：是否计入吉/凶星部分相成相；
   - `partile_orb_deg`（默认 1.0）：残差严格小于该值为成相；须有限、
     非负且小于 30°；
   - `include_besiegement`（默认 true）：是否计入火土夹宫；
   - `besiegement_orb_deg`（默认 12.0）：沿用 `BesiegementOptions` 的
     入口默认值；须有限、非负且小于 180°。
   阈值即使对应开关关闭也仍按上述范围校验。
4. `accidental_dignities` 在每个目标的既有基础分项之后，按上述枚举
   顺序追加：
   - 对金星、木星（排除目标自身）：黄经最短角距与合 0°、拱 120°、六合
     60° 的残差严格小于 `partile_orb_deg` 时分别加
     `BeneficConjunction` +5、`BeneficTrine` +4、`BeneficSextile` +3，
     `witness` 为见证星；
   - 对火星、土星（排除目标自身）：与合 0°、冲 180°、刑 90° 的残差
     严格小于 `partile_orb_deg` 时分别加 `MaleficConjunction` -5、
     `MaleficOpposition` -4、`MaleficSquare` -3，`witness` 为见证星；
   - 若目标在 `besiegements(chart, {besiegement_orb_deg})` 的结果中，
     追加 `Besieged` -5（`witness` 为空）；沿用该函数的“目标不含火土
     自身、同经不报告、两侧间距不超过阈值”的规则；
   - 每个目标每颗见证星至多在吉星角度组和凶星角度组各计一项；多个
     见证星可分别计项（如同时与金星合相又与木星拱相时两条都计）。
5. 不读取 `Chart::aspects`、速度、黄纬、宫头以外的宫位来源、角度、地点
   或地球定向；不调用星历、不修改 `Chart`。不包含互容、交点、固定
   恒星、光线围攻、喜乐/宗派、宫位/日主/时主、解释文本、盘面或 LAP。
   关闭上述两个开关时，结果与 ADR-0223 的 15 项基础评分一致；本结果
   仍不是完整 Lilly 偶然尊贵总分。

## 验证

- 桩测试：
  - 构造七曜相位盘，核对金星/木星合拱六合、火星/土星合冲刑的权重、
    `witness`、多项同现与总分；关闭 `include_aspects` 时 15 项基础结果
    不变；
  - 部分相边界：0.5° 残差计成相、恰好 1.0° 在默认 1° 阈值下不计、
    1.5° 阈值下计入；`partile_orb_deg=0` 不产生任何成相项；
  - 夹宫：目标位于火星与土星之间且间距 5°/6° 时（默认 12°）计 -5；
    阈值 5° 不计、6° 计；关闭 `include_besiegement` 时不计；
  - 见证星排除自身；多个见证星可产生多条同类项；其余基础分项的
    `witness` 为空；
  - 非法 `partile_orb_deg`（负数、30、非有限）与
    `besiegement_orb_deg`（负数、180、非有限）错误路径；
  - 真实 DE440s：以基础选项与默认选项两次调用，独立重算七曜的部分相
    成相与 `besiegements`，逐颗核对 `kind`、`weight`、`witness` 与
    总分。
- 三套构建零警告、CTest（18/18、19/19、19/19）与应用 LAP 启动/输入
  面板状态冒烟通过；此前 29 条临时 LAP 脚本在本机重启后已被清理，本轮
  未逐条重跑；应用 CTest 19/19 覆盖交互，且本轮未修改应用界面；本地
  Markdown 链接无缺失，应用界面与截图未改动。

## 后果

- “尊贵评分与宫神星”的偶然尊贵项新增部分相成相与火土夹宫；仍不含
  互容、交点、固定恒星、光线围攻与宫位/日主/时主等，25 域总体计数保持
  **完整 8、部分 17、缺 0**；
- 默认调用会在原有 15 项之外追加新分项，可能改变总分；需要 ADR-0223
  行为时可显式关闭两个开关；既有基础分项、必然尊贵评分、宫神星、太阳
  附近状态、行星黄经相位与其他领域 API 不受影响；
- 部分相容许度上限为 30°，夹宫阈值上限为 180°；传统 1° 与 12° 只是
  默认值，其他口径由调用方显式覆盖。

## 来源与边界

- 吉凶星部分相成相与被火土夹宫的权重参考 William Lilly,
  *Christian Astrology*（1647）ready table of planetary fortitudes and
  debilities 的公开影印本：<https://archive.org/details/b30338724>；
- 权重与 partile 残差 < 1° 的公开整理参考
  [Moira Dignities Backend Standard](https://raw.githubusercontent.com/wiki/TheDaniel166/moira/DIGNITIES_BACKEND_STANDARD.md)
  与 [Horary dignity scoring (Zenodo)](https://zenodo.org/records/24090195)；
- 身体夹宫的目标、边界与同经处理沿用
  [ADR-0187](0187-western-besiegement.md)；
- 本仓库按公开权重与自身 `Chart` 数据独立设计类型、选项、边界与验证，
  不复制其代码、数据表、字符串表或软件资源；不包含上述未实现项目、
  其他作者的差异表或 `Chart`/界面/LAP 接入。

## 后续

- 本 ADR 的偶然分项（含部分相成相与火土夹宫）由
  [ADR-0225](0225-western-dignity-totals.md) 的 `dignity_totals` 与
  必然分、同类型互容分合计；`accidental_dignities` 本身仍不包含互容、
  交点、固定恒星或光线围攻。

## 后续

- 南北交点与固定恒星合相由
  [ADR-0227](0227-western-ephemeris-accidental-dignities.md) 的
  `accidental_dignities_with_ephemeris` 在星历层追加。
