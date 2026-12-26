# ADR-0166：西洋接纳（Reception）领域

- 状态：已接受（2026-12-26）
- 实现状态（2026-12-26）：新增 `ReceptionDignity`、`ReceptionOptions`、
  `Reception`、`MutualReception`、`ReceptionSet`、`receptions` 与
  `reception_dignity_name`；实现七古典行星之间按庙、旺、三分、界、
  十度的有向接纳与互惠接纳；不修改 `Chart`、既有相位表、应用界面、
  LAP 或截图
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`；不引入星历、依赖、数据文件、盘种结构或 UI 选择器
- 承接：[ADR-0016](0016-western-astrology-and-chart-menu.md)、
  [ADR-0163](0163-western-essential-dignities.md)（七古典行星的五项
  尊贵）与 [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 的“古典尊贵/
  宫神星/古典参数”条目
- 决定：以既有尊贵规则求有向接纳；默认不要求两星成相，可由
  `require_aspect` 显式开启，并复用统一 `AspectOrbs` 计算最佳匹配

> 后续扩展：[ADR-0185](0185-western-translation-collection-of-light.md)
> 提供传递/收集光线领域 API；本 ADR 的接纳语义不变。

## 背景

Lilly 在《Christian Astrology》（1659）中把接纳描述为：两颗象征星
“处于彼此的尊贵中”，并列举庙（house）、旺（exaltation）、三分
（triplicity）、界（term）、面/十度（face）等依据。接纳因此是有向
关系：一颗行星位于另一颗行星拥有尊贵的星座或度数，后者是接收者，
前者是被接收者；两颗行星互相落在对方的尊贵中时构成互惠接纳
（mutual reception）。同一被接收行星可能同时落入接收者的多项尊贵，
例如既在庙又在界内；因此一个行星对之间可能存在多条接纳关系。

公开传统对是否把“两星成相”作为接纳的成立条件有不同处理：Lilly 的
核心叙述按尊贵定义接纳，并另有互惠接纳可在没有相位时促成事情的讨论；
一些作者或流派则把成相、尤其是入相，视为接纳生效的必要条件。把这些
不同传统压成单一默认行为会造成误读，因此本 ADR 明确给出开关。

本轮不计算接纳的强弱、评分、入相/出相、光线传递、定位星链或宫神星；
也不把接纳混入既有 `Chart::aspects` 或 `classical_dignities` 的输出。
先交付七古典行星之间可验证的尊贵关系与可选相位条件。

## 决定

1. 新增 `ReceptionDignity`（庙、旺、三分、界、十度）、
   `ReceptionOptions`、`Reception`、`MutualReception`、`ReceptionSet`、
   `receptions` 与 `reception_dignity_name`。`Reception` 保存接收者、
   被接收者、尊贵类别与可选相位；`ReceptionSet` 同时保存昼夜、实际
   使用的尊贵与相位选项、有向接纳列表和互惠接纳对。
2. 只处理七古典行星之间的接纳，不处理外行星、南北交点、上升点或
   中天。接收者必须是七古典行星之一；被接收者也是七古典行星之一；
   排除行星接纳自身。庙、旺、三分、界、十度五类都参与，旺主星不
   存在时跳过；三分沿用 `DignityOptions` 的昼夜主星与
   `count_participating_triplicity` 规则，不另造一套三分表。
3. 默认 `require_aspect=false`：接纳由尊贵关系本身确定。若调用方要求
   相位成立，则设置 `require_aspect=true`，两星须按 `AspectOrbs` 匹配到
   相位；`AspectOrbs` 默认只启用五个主相位，次相位须由调用方显式给出
   非负容许度。相位从七曜黄经直接计算，不读取 `Chart::aspects`。
   `Reception::aspect` 记录该匹配到的最佳相位，无相位时为 `nullopt`。
   不提供入相/出相、应用/分离、光线传递或相位容许度之外的强度评分。
   默认不要求相位是本项目入口口径，不声称所有作者一致。
4. 结果按接收者、被接收者、尊贵类别（庙、旺、三分、界、十度）的
   枚举顺序排列。互惠接纳对按 `ClassicalRuler` 枚举顺序给出
   `first < second`，且两个方向都存在满足当前选项的接纳。
5. 输入校验沿用 `classical_dignities`：七古典行星齐全、黄经有限、太阳
   黄纬有限、地球定向与真黄赤交角合法、地点合法；同时校验
   `ReceptionOptions::aspect_orbs`。不要求宫头、上升或中天；太阳黄纬、
   地球定向与地点仍用于既有昼夜判定。不调用星历，不修改 `Chart`、
   既有相位表、角点、盘种、界面或 LAP。
6. 本 ADR 不实现：外行星、交点、上升/中天或宫头的接纳；接纳评分与
   强弱等级；庙/旺以外的失势接纳；入相/出相与容许度分层；光线围攻、
   传递、收集或定位星链；宫神星、特殊度、夹宫、相位格局；盘面显示、
   搜索或 LAP 接入。
7. 测试：
   - 桩盘使用日生 `GAST=0°` 与夜生 `GAST=180°` 两种设置，覆盖庙、
     旺、三分、界、十度与全部七曜；核对默认 25 条有向接纳、4 对互惠
     接纳、排序与可选相位字段；
   - 核对夜生三分主星切换、参与主星开关（新增 5 条并新增太阳—土星
     互惠对）、`require_aspect` 过滤（20 条与 3 对互惠）、自定义
     sextile 容许度与显式 quintile 次相位；
   - 错误路径覆盖缺古典行星、非有限黄经、太阳黄纬、GAST、地点、
     非法容许度与非法尊贵选项；确认外行星黄经非有限不影响结果；
   - 真实 DE440s 用 `classical_dignities` 与 `Chart::aspects` 独立重建
     期望接纳表与互惠对并逐条比较；确认清空宫头或清空 `Chart::aspects`
     不改变结果。
8. 不改应用界面；截图不变。三套构建零警告、CTest（18/18、19/19、19/19）
   与全部 29 条 LAP 通过；Markdown 链接与 `git diff --check` 通过。

## 后果

- 领域层现在可以在不要求宫头、不调用星历的情况下，得到七古典行星的
  有向接纳和互惠接纳；相位条件是可选的，不会悄悄改变既有相位表。
- 缺口表中的“古典尊贵/宫神星/古典参数”仍为“部分”：接纳已按尊贵
  关系交付，但宫神星、尊贵评分、特殊度、夹宫、光线围攻/传递、定位
  星链与接纳的强度判断等仍未实现；本轮不改变 25 域总体计数。

## 来源与边界

- William Lilly, *Christian Astrology* (1659), Book I，关于接纳与互惠
  接纳的章节，公开转录见
  <https://en.wikisource.org/wiki/Christian_Astrology>。本仓库只按
  公开传统规则自行编码，不复制该书的表格、字符串或任何软件的代码、
  数据表、资源。
- 互惠接纳的概念参考公开条目
  [Mutual reception](https://en.wikipedia.org/wiki/Mutual_reception)；
  其中也讨论了缺少相位时互惠关系较弱，说明是否以成相为成立条件需要
  由调用方明确选择。
- 尊贵分类、三分与界的选择沿用
  [ADR-0163](0163-western-essential-dignities.md)；相位匹配与可选
  次相位沿用既有 `AspectOrbs` 口径；不新增星历、依赖、数据文件或
  第三方数据。
