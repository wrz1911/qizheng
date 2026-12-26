# ADR-0190：西洋古典特殊度数（Special Degrees）

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：新增 `SpecialDegreeInfo`、
  `SpecialDegreePosition`、`SpecialDegreeSet`、`special_degree_at` 与
  `special_degree_positions`；按 William Lilly《Christian Astrology》
  的“Two necessary tables of the signs”实现陷度（deep or pitted）、
  慢病（lame or deficient，亦称 Azimene）与增福（increasing fortune）
  三类；不修改 `Chart`、既有相位表、盘种、应用界面、LAP 或截图
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `tests/western_test.cpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`、[ADR-0163](0163-western-essential-dignities.md)、
  [ADR-0164](0164-western-antiscia-declination.md)、
  [ADR-0187](0187-western-besiegement.md)；不引入星历、依赖、数据文件、
  盘种结构或 UI 选择器
- 承接：[ADR-0163](0163-western-essential-dignities.md)（古典尊贵）、
  [ADR-0164](0164-western-antiscia-declination.md)（十二锚点位置）与
  [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 18 域
  “古典尊贵/宫神星/古典参数”
- 决定：采用 Lilly 度表的三类特殊度数，按原表 1-based “Dg. N” 换算为
  0-based 星座内度序号；公开纯黄经查表函数与十曜、上升、中天十二锚点
  函数，不混入现代 critical degrees（关键度数）或其他度表

## 背景

[第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 18 域把“特殊度”列为
尚未实现。公开古典资料来源指向 William Lilly《Christian Astrology》
（1647/1659）第一册的“Two necessary tables of the signs”：

- 表中列出每个星座的若干度数，分别称为 **Degrees deep or pitted**
  （深陷/坑洼度）、**Degrees lame or deficient**（跛足/缺陷度，亦称
  Azimene）与 **Degrees increasing fortune**（增福度）；
- 原表以 “Dg. 1” 表示星座内 0°00'–0°59'，即 **1-based**；例如白羊的
  deep 为 Dg. 6、11、16、23、29，增福为 Dg. 19；
- 同一度可同时命中多类（如巨蟹 Dg. 12 同时为 deep 与 lame，Dg. 15
  同时为 lame 与增福）；
- Lilly 的说明把三者用于月亮、上升、上升主星、福点、第二宫宫头或木星等
  位置，但本库先提供通用黄经查询与十二锚点结果，不解释吉凶。

“特殊度数”在不同资料中也可能指现代 critical degrees（基本宫 0/13/26、
固定宫 8-9/21-22、变动宫 4/17）或 anaretic 29° 等另一体系；本 ADR
只实现 Lilly 度表的三类，不把两套体系混合。

## 决定

1. 数据表：按 12 星座与 30 个星座内度数编码三类成员关系，内部使用
   30 位掩码；注释保留 Lilly 原表 1-based Dg. 序号，表中数值按
   Dg. 减 1 存放。来源为 Lilly 原表，并与两份公开转录交叉核对。
2. `SpecialDegreeInfo`：保存归一化黄经、`ZodiacPosition`、0-based
   `degree_index`（0..29）与 `deep`、`lame`、`increasing_fortune`
   三个布尔。`special_degree_at(longitude_deg)` 校验黄经有限、归一化到
   [0, 360)，按星座内整数度查表；三类可同时为真，均不命中时为全 false。
3. `SpecialDegreePosition` / `SpecialDegreeSet`：
   `special_degree_positions(chart)` 按 `AntiscionSet` 的顺序返回十曜、
   上升、中天的 12 个锚点结果（日、月、水、金、火、木、土、天、海、
   冥、上升、中天）。
4. 输入与错误：纯函数黄经非有限时返回错误；盘函数要求十曜齐全且黄经
   有限、上升/中天黄经有限，错误带 `special degree positions` 上下文。
   不读取黄纬、宫头、地点、相位或地球定向，不调用星历，不修改 `Chart`。
5. 不实现其他星座度数体系（现代 critical degrees、anaretic 29°、单度
   主星、light/dark/smoky/void、masculine/feminine 等）、其他点
   （福点、宫头等）、解释文本、吉凶评分、落宫、盘面或 LAP。

## 边界

- 度序号为 0-based，0 表示 0°00'–0°59'；Lilly 表的 Dg. N 对应 N−1。
  例如白羊 Dg. 6 对应黄经 5°00'–5°59'，即 `degree_index = 5`；
- 12 星座的三类表固定，不按恒星黄道、现代 ayanamsa 或其他变体调整；
- 只使用 Lilly 表中的 deep/pitted、lame/deficient（Azimene）与
  increasing fortune 三类，不包含其他现代“特殊度”分类；
- 同一度可命中多类，调用方需分别检查三个布尔。

## 验证

1. 桩测试：遍历 12 星座 × 30 个星座内度数，在三处分界（0°00'、中点、
   59'59.4"）逐项核对三类标记、星座、0-based 度序号与归一化黄经；
   覆盖多类重叠（巨蟹 Dg. 12、15）、360° 与负黄经归一化、非有限错误。
2. 桩盘：以含多类标记的十二锚点黄经核对 `special_degree_positions`
   与 `special_degree_at` 一致、锚点顺序与 `ChartPoint`；覆盖缺曜、
   星体黄经非有限、上升/中天非有限的错误路径。
3. 真实 DE440s：由本命盘核对十二锚点结果与纯函数一致。
4. 三套构建零警告、CTest（18/18、19/19、19/19）与全部 29 条 LAP 通过；
   本地 Markdown 链接与 `git diff --check` 通过。

## 来源

- William Lilly, *Christian Astrology* (1647/1659), Book I,
  “Two necessary tables of the signs”（现代引用常作 p.116，1659 版
  pp.115–118）：[Wikisource 页面](https://en.wikisource.org/wiki/Page:Christian_Astrology_(Lilly,_1659).djvu/127)
  与 [Wellcome Collection 扫描](https://wellcomecollection.org/works/s7z7c46y/items?canvas=152)；
- 数值交叉核对（同一 Lilly 表的公开整理）：
  [Skyscript: Zodiac Degree Influences](https://www.skyscript.co.uk/deginf1.html)
  与 [Astronomicon: The qualities of the degrees](https://astronomicon.io/en/learn/degree-qualities/)；
- 本仓库只按公开历史度表自行编码，不复制现代第三方软件或应用的代码、
  数据表、字符串表或资源。
