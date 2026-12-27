# ADR-0230：西洋吉星围合（Benefic Besiegement）

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：新增 `benefic_besiegements`；复用
  `Besiegement` 与 `BesiegementOptions`（注释改为通用“夹持星”）；位于
  `qizheng::western` 核心库；不修改 `besiegements`、`ray_besiegements`、
  `Chart`、星历、盘种、应用界面或 LAP
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`、相关 ADR 的后续说明；不新增星历、数据文件、依赖或页面
- 承接：[ADR-0187](0187-western-besiegement.md) 的身体夹宫、
  [ADR-0191](0191-western-ray-besiegement.md) 的 Sahl 光线围攻
- 决定：在身体夹宫的同一几何上增加以金星、木星为夹持星的吉星围合
  识别，不评分、不并入偶然尊贵、不改变火土夹宫

## 背景

围攻（besiegement/enclosure）在传统占星中不限于两颗凶星：

- Lilly 把夹宫收窄为位于火星与土星身体之间；本项目
  [ADR-0187](0187-western-besiegement.md) 以火/土身体与默认 12° 容差
  实现；
- [ADR-0191](0191-western-ray-besiegement.md) 实现 Sahl 的“从一颗凶星
  以合/刑/冲分离并向另一颗入相”光线围攻；
- 公开的 [Moira Lexicon: Besiegement](https://moira-astro.com/lexicon/besiegement)
  说明，在较早期的较广口径中，一颗行星也可被两颗吉星（金星与木星）
  围合，那是一种保护而不是威胁；Hellenistic 资料还列出身体、光线、
  两侧距离（如 Porphyry 的 7°）以及吉星光线解除围合等分支。

本轮只实现“身体围合”的吉星版本，沿用项目已明确的几何与边界；其余
光线、距离、解除、同星座/相邻星座等分支仍不实现。公开资料没有为吉星
围合给出统一的分值，因此本函数只识别事件，不并入偶然尊贵评分。

## 决定

1. 复用 `BesiegementOptions` 与 `Besiegement`：
   - `BesiegementOptions::orb_deg` 默认 12°，须有限、非负且小于 180°；
   - 结果中的 `behind`/`ahead` 表示沿黄经倒退/前进一侧的夹持星；在
     `besiegements` 中为火星/土星，在 `benefic_besiegements` 中为
     金星/木星；间隙字段仍为 `(target − behind) mod 360` 与
     `(ahead − target) mod 360`。
2. 新增 `benefic_besiegements(chart, options)`：
   - 以金星、木星为夹持星，目标为其余五颗（日、月、水、火、土）；
   - 目标位于两颗吉星之间的黄经区段且两侧间距都不超过 `orb_deg`
     时报告一条结果；两吉星可互换 behind/ahead；
   - 目标与某颗吉星同经（间距 0）时不报告；两方向同时满足或同时
     不满足时不报告（与 `besiegements` 的几何边界一致）。
3. 不要求三者同星座，不要求吉星是目标的最近邻居，其他行星可以位于
   目标与吉星之间；不检查相位/光线、吉星解救、Porphyry/al-Biruni
   距离或相位口径、同星座/相邻星座限制、救应/介入、接纳、偶然尊贵、
   分值或解释文本。
4. 只读取 `Chart::bodies` 中七古典行星的归一化黄经；不读取
   `Chart::aspects`、速度、宫头、角度、地点或地球定向，不调用星历、
   不修改 `Chart`。外行星、交点与虚点不参与。结果按 `target` 的
   `Body` 枚举序排列，每个目标最多一条；黄经缺失/非有限、选项非法
   时返回错误，错误带 `benefic besiegements` 上下文。
5. 不评分、不并入 `accidental_dignities` 或 `dignity_totals`；不改变
   既有 `besiegements`（火/土）与 `ray_besiegements`（Sahl）的默认
   结果或语义。

## 验证

- 桩测试覆盖金星/木星顺序互换、黄经环绕、目标位于两吉星之间且另一颗
  行星在中间（仍报告 Moon 与 Mars 两条，按枚举序）、默认 12° 边界与
  自定义 13°、目标与吉星同经不报告、速度/角度/宫头/外行星非有限值
  不影响结果，以及非有限黄经、缺古典行星、负/非有限/180° 容许度错误；
- 真实 DE440s 以七古典黄经独立重算吉星围合，并与
  `benefic_besiegements` 的 target/behind/ahead/gap 逐项比较；
- 三套构建零警告、CTest（18/18、19/19、19/19）与应用 LAP 启动/输入
  面板状态冒烟通过；此前 29 条临时 LAP 脚本在本机重启后已被清理，本轮
  未逐条重跑；应用 CTest 19/19 覆盖交互，且本轮未修改应用界面；本地
  Markdown 链接无缺失，应用界面与截图未改动。

## 来源

- 吉星（金星、木星）围合作为“保护”的较广 Hellenistic 口径参考
  [Moira Lexicon: Besiegement](https://moira-astro.com/lexicon/besiegement)；
- 身体夹持的 Lilly 几何、边界与默认入口容差沿用
  [ADR-0187](0187-western-besiegement.md)；Sahl 光线围攻不被本 ADR
  修改，见 [ADR-0191](0191-western-ray-besiegement.md)；
- 公开来源提到的 Porphyry 7° 距离、al-Biruni 相邻星座/六合-刑光线、
  救应与介入等分支仍未实现；
- 本仓库按公开描述与自身 `Chart` 黄经数据独立实现几何与验证，不复制
  其代码、数据表、字符串表或资源；不包含上述未实现项目、`Chart`/
  界面/LAP 接入或其他作者的差异表。


## 后续

- 星座层面的 al-Biruni 围合（同星座居中与前后相邻星座、火土或
  金木夹持星对）由
  [ADR-0233](0233-western-al-biruni-besiegement.md) 的
  `al_biruni_besiegements` 提供；本 ADR 的 12° 几何不变。