# Java 版排盘渲染参考

本文记录为“先对齐 Java 版排盘渲染元素”而进行的界面行为调研。参考源是
本机公开检出的 Moira 现代版源码与运行截图；**本仓库不复制其 GPL 代码、
属性表或截图资源**，只记录界面结构与可复核的行为结论，具体绘制全部
在 qizheng 的 libliui 画布中独立实现。

## 参考来源

- 本机检出的 Moira 现代版源码（上游
  <https://github.com/wrz1911/moira-modern>；源码不随本仓库提交）
  - `src/org/athomeprojects/base/ChartData.java`
  - `src/org/athomeprojects/moira/ChartTab.java`
  - `moira_s.prop` / `moira_t.prop`
- 运行参考截图：本机临时高分辨率截图及其裁切图（仅用于观察，不进入
  仓库；不保存本机绝对路径）。
- 关键界面行为：
  - `ChartData.drawDiagram` 绘制同心环、宫位、宿度、星曜与动态标注；
  - `ring_pos`、`ring_draw_type`、`ring_type` 配置环层半径与类型；
  - `birth_star_sign_ring`/`now_star_sign_ring` 使用
    `birth_table`/`now_table`，按十二宫支在环上绘制神煞名；
  - `birth_master_display_list` 与 `now_master_display_list` 分别约
    66 与 36 项，其余神煞不默认出现在盘圈；
  - `full_ring1` 把十二宫支与宫主星合写为“金酉、水申、月未、日午”等，
    并按主星五行着色；
  - 传统盘未显示流年/相位时用 `half_` 环配置，`half_ring1:=full_twelve_signs`
    把宫主、卦与宫支合写为“金兑酉、水坤申、月坤未、日离午……”；
  - 占星盘 `astro_ring5` 引用 `aspects_ring6`（`full_twelve_signs_alt`），
    在星座名内侧显示卦＋宫支＋宫主（如“巽辰金”）；`astro_ring6` 引用
    `ch_house_name` 显示中文星座名，`astro_cusps` 以第 4 环显示宫名；
  - 占星双轮盘沿用同一外侧顺序：
    `astro_dual_ring7:=astro_ring5`、`astro_dual_ring8:=astro_ring6`、
    `astro_dual_cusps=6`，星曜环在更内层；
  - `getStarSigns` 把 `long_life_signs` 的十二长生阶段按宫支插入神煞/星曜
    列表，生年神煞环同时包含长生与“空亡”“孤虚”等名称；
  - `showStyles` 把好/忌格局名写入左侧资料栏及 `center_tip`，没有把
    星格单独绘制为盘圈环层；
  - Java 画布中的神煞名以正立文字按宫支分组、在环带内尽量排布，超过
    容纳量时以省略号截断。

## 观察到的七政盘结构

按 Java 高分辨率截图（非本仓库资源）观察，七政四余盘由内向外大致为：
命/身摘要与命宫信息、十二宫支与人事宫、二十八宿/度主、星曜与星名、
生年及流年神煞环、年格/大限环、外侧度数刻度；左右两侧是文本资料栏。
圆盘内可见的名称包括星曜简称、宫名、二十八宿名、神煞名、宫支与度标。

## 当前 qizheng 对齐状态

- 已实现（ADR-0055、ADR-0056、ADR-0057、ADR-0058、ADR-0061、ADR-0066、
  ADR-0067）：
  - 用 `shensha_ring_labels` 把 99 张神煞表按 `placement` 落宫归组，
    每宫再纳入十二长生阶段及空亡/孤虚标记；
  - 七政轮盘新增神煞环层，按宫支显示全部神煞名，使用无重叠的二维
    落位检查；密集宫支按标签数自适应字号（8.6–5.8）；移除左栏 99 表
    网格，保留神煞规则块；
  - 作为本应用附加层（Java 无此环），在神煞环与大限环之间增加星格命中
    名外环：全部命中名按规则表顺序正立、等距绕排；左栏摘要保留；
  - 宫支环显示宫主、卦与宫支（如“土坎子”“金兑酉”，字号 11、标签中心
    `0.215R`；宫名中心 `0.305R`），颜色按主星五行/日月分组色
    （ADR-0058、ADR-0061）；
  - 轮盘几何为：宫环 0.17–0.34、二十八宿 0.36–0.45、星曜点 0.62、
    神煞环 0.63–0.775、星格环 0.775–0.875（标签半径 0.825）、
    大限环 0.875–0.945、外侧刻度 0.955–1.0。
  - 二十八宿带内外缘另有按实际黄经排布的 1°/5° 刻度，颜色与最外侧
    细刻度一致（ADR-0066）。
  - 左栏命度/身度与十一曜表的宿名带宿度主（如“参水”“氐土”），对应
    Java `full_stellar_signs`/度数文本；宿环仍按 Java 默认 `*_use_half=1`
    使用单字半名（ADR-0067）。
- 暂未对齐：
  - Java 的 birth/now 双神煞环与 66/36 显示名单；当前是单环显示 99 表
    全部落宫标签，并附十二长生与空亡/孤虚；
  - 小限显示位置与完整规则：Java 用 `getSmallLimit` 在中心提示等处
    给出小限（命宫为 1 岁，按黄道宫支每岁一宫）；当前 qizheng 已实现
    同口径的 `small_limit_palace`，仅在选中流年虚岁时于左栏命身块
    追加“小限 宫支”，圆心仍保持五行，且没有按当前日期自动推算年龄，
    月限/飞限/童限也未实现；见
    [ADR-0072](adr/0072-qizheng-small-limit.md)；
  - 流年/当前时刻的独立神煞环与当前时刻星盘；
  - 二十四山/罗盘层与独立的额外度主环层（当前只在左栏/星曜表文本中
    显示度主）；
  - Java 星格/格局通过左栏资料与中心提示呈现，当前应用保留左栏摘要，
    并额外增加星格外环；完整好/忌格局列表与分类尚未接入；
  - Java 左右栏的全部文本资料布局；当前 app 保留自身单页信息与操作
    面板，只对齐用户特别指出的盘圈元素。
- 后续原则：继续按 Java 的盘圈元素逐项对齐，同时补齐功能；每个里程碑
  仍需构建测试、文档、提交与推送。

## 西洋盘标注参考

- `moira_s.prop` 的 `astro_cusps_name` 为“命宫,财帛,兄弟,田宅,男女,
  奴仆,夫妻,疾厄,迁移,官禄,福德,相貌”，`astro_basic_cusps_name` 与
  `astro_dual_cusps_name` 均引用它；繁体资源对应同一组繁体宫名；
- `ChartData` 在西洋盘环层读取 `prefix + "cusps_name"`，把宫名放在相邻
  宫头之间的弧段内；帮助图 `help/astro.png` 同时显示中文星座名、卦支
  宫主行与中文宫名；
- 帮助图 `help/astro.png` 还在相位圆内缘的上升/中天位置显示绿色“升”
  “顶”；当前 qizheng 在西文单/双轮盘的 `0.40R` 相位圆上画强调色点，
  并在圆内 `0.36R` 处标“升”“顶”（ADR-0063），左栏仍显示星座度数；
- Java 占星盘的 `signs` 列表含“福”点（`FORTUNE`），
  `Calculate.computeSpecial(SE_FORTUNE)` 以日/夜生在上升点上加减
  `moon - sun`（`night_fortune_mode=1` 时夜生取反向）；当前 qizheng
  用 `western::part_of_fortune` 按太阳几何高度判日夜，在左栏显示主盘
  “福点”行、盘内显示“福”标记（ADR-0064）；流年自身、关系第二盘与
  推运本命福点由 ADR-0065 接入，双轮圆盘与左栏同时显示两张盘的福点；
- 当前 qizheng 西洋圆盘（单轮与双轮）已用领域 `House`/`house_name`
  显示同一组宫名：单轮 `0.77R`、双轮 `0.78R`；单轮与双轮都在星座名内侧
  显示卦＋宫支＋宫主（ADR-0060、ADR-0062）；双轮两轮星曜已收进内圈
  （内圈点 `0.60R`、外圈点 `0.74R`）；左栏宫头表与右侧“宫位”仍为数字。
  决定见
  [ADR-0059](adr/0059-western-house-name-labels.md) 与
  [ADR-0060](adr/0060-western-sign-branch-ruler-ring.md)；
- 本实现未复制 Java 的 `.prop` 资源或环层配置，宫名与顺序来自本仓库
  既有领域与 GoodStar 口径。
