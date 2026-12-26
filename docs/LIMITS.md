# 大限与小限

本文记录大限年数、起岁公式、宫界量法、小限查表、公共 API 与边界。

## 数据与范围

数据来自 GoodStar `qizheng-data` v1.0.0 的
[`limits.json`](../third_party/goodstar/limits.json)（CC BY 4.0），共四项：

- `years`：命宫以后各段的年数，依次为相貌、福德、官禄、迁移、疾厄、
  夫妻、奴仆、男女、田宅、兄弟、财帛；
- `lifeDegree`：命宫一段，命度在命宫里每三度管一岁；
- `wholeYears`：起限取整，走完命宫、进入相貌宫的虚岁为
  `11 + floor(命度在命宫里的度数 / 3)`；不满三度是十一岁，每满三度
  加一岁，满二十七度是二十岁；
- `even`：出命宫后每宫按本段年数匀速走完。

命宫以后各段年数：

| 段 | 年数 |
|---|---:|
| 相貌 | 10 |
| 福德 | 11 |
| 官禄 | 15 |
| 迁移 | 8 |
| 疾厄 | 7 |
| 夫妻 | 11 |
| 奴仆 | 4.5 |
| 男女 | 4.5 |
| 田宅 | 4.5 |
| 兄弟 | 5 |
| 财帛 | 5 |

## 起岁口径

- 输入是命宫与量天尺上的命度，即 `LifePoint`；
- 命宫宫界取 `shoushi-mansions` 的过宫宿度在量天尺上的位置；
  不是把十二宫按每宫 30 度等分；
- 命宫界的量天尺位置 =
  `量天尺起度(宫界宿) + 宫界古度 × 360 / 365.2575`；
- 命度在命宫内的度数 = 命度量天尺位置减去命宫宫界位置，按 360 度取模；
  单位是量天尺的 360 度制；
- 起岁 = `11 + floor(命度在命宫内的度数 / 3)`；
- GoodStar 的 `decided` 字段明确说明“从 shoushi-mansions 的过宫度数在
  量天尺上的位置量起”是它自行定下的口径，古籍没有写明。

### 印刷盘的整数度

GoodStar 的星案校验把图上印的整数古度当作“该古度的正中”：量天尺位置为
`起度 + (整数度 + 0.5) × 360 / 365.2575`。这是读取星案印刷值的约定，
不是排盘 API 的默认行为；`limit_start` 接收已经量好的连续 `LifePoint`，
不会再加 0.5。

按这个约定复算《郑氏星案》四十盘，首段起岁有读数的 39 张中，与印值相同
31 张，其余 8 张差一岁（差一岁的是第 1、8、23、25、31、32、36、39 盘）。
这与 GoodStar README 和 `limits.json` 自报的 31/39、8 张差一岁一致。

测试向量直接取自 GoodStar 的 `zheng-charts.json`；本仓库尚未整表导入
四十盘，只保留了本测试用到的 39 张首段数据。

## 边界说明

命宫之间的宫界在量天尺上并非恰好相差 30 度（各宫宽度约为 29.2 至
30.8 度），而 `life_degree` 按每宫 30 度移位。因此少数由现代星历算出的
命度会落在所得命宫宫界的界外一点点。GoodStar 公开的
`examples/forty_charts.py` 对这种情况只做 `(命度 - 宫界) mod 360`，
不夹取、不报错；命度略在宫界之前时会得到约 359 度，按公式会算出很大的
岁数。生产排盘服务闭源，是否另行处理无法确认。

本库 `limit_start` 复现可见参考实现的取模口径，不另加夹取或错误：
`degree_in_palace` 会按 360 度取模，调用方可以检查它是否超出宫内常见
范围（各宫宽约 29.2–30.8 度）。数据本身只说明了命度在宫内的用法，
没有规定界外岁数。

## 虚岁区间

GoodStar 星案 `printed.limits` 从“相貌”列出年龄，例如第 2 盘相貌 12、
福德 22、官禄 33……；`examples/forty_charts.py` 的 `first_age` 注为
“Age at which the limit leaves the life palace”，并与 `limits[0].age`
比较。可见 `first_age` 是走完命宫、进入相貌宫的虚岁，而不是命宫段的
起点。数据没有单列命宫段的显式年数或起点。本库采用虚岁自出生 1 岁起，
把命宫段记为 `[1, first_age)`；相貌段自 `first_age` 起，之后按
`limit_years()` 的十一项年数累加。这个命宫起点是据“虚岁 1 起”与
“`first_age` 是进入相貌的岁数”作出的项目决定，见
[ADR-0021](adr/0021-major-limit-ranges-and-ring.md)，不是 GoodStar
数据中的独立字段。

`limit_ranges` 返回十二段（含命宫），每段为半开区间
`[start_age, end_age)`，顺序为命宫、相貌、福德、官禄、迁移、疾厄、夫妻、
奴仆、男女、田宅、兄弟、财帛。出命宫后的半岁段不取整；例如示例盘
`first_age = 15` 时，各段起止虚岁为：

| 宫 | 起岁 | 止岁（不含） |
|---|---:|---:|
| 命宫 | 1 | 15 |
| 相貌 | 15 | 25 |
| 福德 | 25 | 36 |
| 官禄 | 36 | 51 |
| 迁移 | 51 | 59 |
| 疾厄 | 59 | 66 |
| 夫妻 | 66 | 77 |
| 奴仆 | 77 | 81.5 |
| 男女 | 81.5 | 86 |
| 田宅 | 86 | 90.5 |
| 兄弟 | 90.5 | 95.5 |
| 财帛 | 95.5 | 100.5 |

这些数仍是虚岁区间，不是公历年份/日期；应用的流年虚岁选择只是按这些
区间标记大限宫段与年格，不把它们变成具体年份。`limit_ranges` 对 `first_age < 2`
的构造返回错误。

## 小限

小限与大限不同：以命宫为 1 岁，按黄道宫支方向每岁移一宫（黄经每岁
加 30°，本仓库宫支枚举序号减一）。宫支经度顺序为
戌、酉、申、未、午、巳、辰、卯、寅、丑、子、亥；因此命宫在申时，
1 岁申、2 岁未、3 岁午、4 岁巳，13 岁回到申。

`small_limit_palace(life_palace, age)` 返回小限宫支；`age < 1` 或无效
命宫返回空值，年龄按 12 取模。小限宫与大限宫序（命宫→相貌→福德……）
不同，本函数不复用 `limit_ranges`，也不改变大限数据；按今天日期
自动取年龄尚未实现。口径见
[ADR-0072](adr/0072-qizheng-small-limit.md)。

## 童限

公开《星学大成》童限歌为“一命二财三疾厄，四妻五福顺行流，六岁却从
官禄起，看看移到命宫休”，十五岁宫序为命、财、疾厄、妻、福、官、
迁移、疾厄、妻、奴仆、男女、田宅、兄弟、财、命。

`child_limit_end_age(degree_in_palace)` 以命宫度按
`lround(9 + degree_in_palace / 3)` 求童限止岁（虚岁，含）；默认盘
命宫度 12.2506° 得到 13 岁。`child_limit_palace(life_palace, age)` 按
上述十五宫序由命宫宫支反推童限宫；`age < 1` 或无效命宫返回空值，
`age > 15` 沿用 Java 的钳制继续取命宫。命宫度取本仓库
`LimitStart::degree_in_palace`，与既有大限起岁同源，不取 Java 的
`life_sign_pos mod 30`；口径见 [ADR-0146](adr/0146-qizheng-child-limit.md)。

## 月限

`month_limit_palace(life_palace, age, birth_lunar_month, current_lunar_month)`
按 Java `getMonthLimit` 的公式求月限宫：当前农历月减出生农历月；若为负，
先加 12 并改用 `age - 2` 作为位移，否则用 `age - 1`，再按黄经每宫 30°
从命宫起取宫支。农历月参数为 1..12，闰月标记忽略；无效命宫、年龄或
月份返回空值。`lunar_month_number` 提供民用日期到该月数字的转换。

应用只在已应用的流年虚岁等于当前虚岁时显示月限：当前虚岁按
当前本地年份减星盘 UT1 出生年份加 1，当前农历月取本机本地日期；其他
虚岁不显示月限，也不自动选择或改变流年虚岁。因此月限只在“当前”按钮
或手动填入当前虚岁并应用后出现，年格提示仍不含月限。口径见
[ADR-0148](adr/0148-qizheng-month-limit.md)。

## 飞限

`fly_limit_palace(life_palace, ranges, age)` 按实际大限区间求某虚岁年的
飞限宫。规则按公开《洞微飞限歌》：以当前大限宫为本宫，依次为
本宫两年、对宫两年、两个三合宫各一年，六年循环；换大限宫时重新起
本宫。按本仓库宫支枚举序号增加方向，阳宫三合依次取 +4、+8，阴宫
依次取 +8、+4。

返回值 `FlyLimit{first, second}` 按该虚岁年 `[age, age+1)` 的顺序给出
一个或两个宫支；年内跨大限半岁边界时 `second` 为后半年的宫支，显示为
“飞限 酉、戌 各半年”。命宫、年龄无效或年龄不在大限区间时返回空值。
本函数只使用现有大限区间与宫支，不依赖星历、当前日期、农历月或 Java
的预计算表；口径与公开算例见 [ADR-0145](adr/0145-qizheng-fly-limit.md)。

## 公共 API

```cpp
inline constexpr std::size_t kLimitSegmentCount = kHouseCount - 1;

inline constexpr std::array<House, kLimitSegmentCount> kLimitHouseOrder = {
    House::Appearance, House::Fortune, House::Career, House::Travel,
    House::Health, House::Spouse, House::Servants, House::Children,
    House::Property, House::Siblings, House::Wealth,
};

struct LimitStart {
    double degree_in_palace = 0.0;
    int first_age = 11;

    friend constexpr bool operator==(LimitStart, LimitStart) noexcept = default;
};

[[nodiscard]] std::array<double, kLimitSegmentCount>
limit_years() noexcept;

[[nodiscard]] std::expected<LimitStart, std::string>
limit_start(const LifePoint& life);

inline constexpr std::size_t kLimitRangeCount = kHouseCount;

struct LimitRange {
    House house = House::Life;
    double start_age = 1.0;
    double end_age = 1.0;

    friend constexpr bool operator==(LimitRange, LimitRange) noexcept = default;
};

[[nodiscard]] std::expected<std::array<LimitRange, kLimitRangeCount>,
                            std::string>
limit_ranges(const LimitStart& start);

[[nodiscard]] std::optional<EarthlyBranch>
small_limit_palace(EarthlyBranch life_palace, int age) noexcept;

[[nodiscard]] std::optional<int>
child_limit_end_age(double degree_in_palace) noexcept;

[[nodiscard]] std::optional<EarthlyBranch>
child_limit_palace(EarthlyBranch life_palace, int age) noexcept;

[[nodiscard]] std::optional<EarthlyBranch>
month_limit_palace(EarthlyBranch life_palace, int age,
                   int birth_lunar_month,
                   int current_lunar_month) noexcept;

struct FlyLimit {
    EarthlyBranch first = EarthlyBranch::Zi;
    std::optional<EarthlyBranch> second;

    friend constexpr bool operator==(FlyLimit, FlyLimit) noexcept = default;
};

[[nodiscard]] std::optional<FlyLimit>
fly_limit_palace(EarthlyBranch life_palace,
                 const std::array<LimitRange, kLimitRangeCount>& ranges,
                 int age) noexcept;
```

`limit_years()` 的数组顺序与 `kLimitHouseOrder` 一致。`limit_start` 对无效
命宫、非有限或不在 `[0, 360)` 的命度量天尺位置返回错误。
`limit_ranges` 的数组顺序为命宫后接 `kLimitHouseOrder`，每个区间为
`[start_age, end_age)`。`Chart::limit` 由 `build_chart` 在命宫/命度确定
后填入。`small_limit_palace` 只做命宫与虚岁到小限宫支的查表，不依赖
星历或大限区间。`fly_limit_palace` 需要传入实际大限区间，按当前大限宫
与虚岁年查飞限宫；不复制 Java 的飞限数值表。`child_limit_end_age` 与
`child_limit_palace` 分别按本仓库命宫度求童限止岁、按公开童限歌查宫，
年龄超过十五时仍取命宫。
`month_limit_palace` 只做宫支查表，输入为出生/当前农历月与虚岁；当前
虚岁的判断、农历月转换和“只在当前虚岁显示”的规则由应用层处理。

## 应用显示

应用圆心在命宫、命度、身宫、身度下方显示“起限 X 岁”；示例盘为
“起限 15 岁”。圆盘宫位环外、星曜标签内另有一圈常显的大限起岁环，
对齐十二宫标出各宫虚岁起岁（格式如“1”“81.5”）：示例盘从命宫 1 岁、
相貌 15 岁，按相貌、福德、官禄……的顺序排到财帛 95.5 岁。环不表示
当前大限，未选择流年时也没有大限高亮；中心“起限 15 岁”仍是相貌段的
起岁。起岁环外缘另有虚岁年格细刻度：从命宫起界按整数岁插入年度
刻度，4.5 年段的换宫边界仍保留；年格是已知年龄区间的显示，不是
行限度数；点击年格时按起止虚岁换算行限宿度范围，口径见
[ADR-0025](adr/0025-major-limit-year-ticks.md) 与
[ADR-0139](adr/0139-qizheng-limit-year-tip.md)。
输入面板可填写“流年虚岁”（留空不标）：提交后按 `limit_ranges` 校验
`1..ceil(末段终点)-1`（示例盘为 100），以淡蓝色高亮该虚岁所在的
大限宫段（示例 15 岁为相貌、100 岁为财帛），以淡粉色高亮
`[虚岁, min(虚岁+1, 末段终点))` 年格；圆心在“起限”下方显示
“大限 宫名”，再追加“流年 年柱 · N 岁”。流年年柱由当前活动年柱加
虚岁减 1 推出；例如甲子年虚岁 15 为“戊寅”，虚岁 100 为“癸卯”。
左侧“命身”块的最后一行按童限（适用时）、小限、月限（仅当前虚岁）、
飞限的顺序追加，如 15 岁为“起限 15 岁 · 小限 午 · 飞限 酉”（命宫申时，
小限按 1 岁申、2 岁未、3 岁午推得 15 岁为午；飞限按相貌宫酉、起岁 15
从本宫起），5 岁为“起限 15 岁 · 童限 戌 · 小限 辰 · 飞限 子”，当前
虚岁 2 岁（本机日期 2026-12-26）为“起限 15 岁 · 童限 未 · 小限 未 ·
月限 午 · 飞限 申”；未选择流年虚岁时不追加；选择后圆心起限行仍只追加
小限，点击中心的提示依次追加童限（适用时）、小限、月限（仅当前虚岁）
与飞限，圆心仍为五行。
时支改变（从而命宫与区间改变）会清除已应用的流年选择。见
[ADR-0026](adr/0026-app-flow-year-age.md) 与
[ADR-0027](adr/0027-current-limit-segment-highlight.md)；圆心小限见
[ADR-0081](adr/0081-qizheng-center-small-limit.md)。输入面板“当前”按钮
按当前年份与出生年份填入流年虚岁草稿（仍需应用），见
[ADR-0141](adr/0141-app-current-flow-age-button.md)。应用尚无由
虚岁换算到公历月日的时间轴、流年星或各段切换；行限年度宿度范围已由
大限年格提示实现（[ADR-0139](adr/0139-qizheng-limit-year-tip.md)），
大限起岁与年格提示的公历年份显示见
[ADR-0144](adr/0144-qizheng-limit-year-gregorian.md)。飞限与年格提示的
活动年柱、小限见 [ADR-0145](adr/0145-qizheng-fly-limit.md)；童限见
[ADR-0146](adr/0146-qizheng-child-limit.md)，当前虚岁月限见
[ADR-0148](adr/0148-qizheng-month-limit.md)。年格提示在活动年柱之后
依次追加童限（适用时）、小限与飞限，如 5.5 岁为
“行限 · 命宫 · 5 岁 · 2029 年 · 戊辰 · 童限 戌 · 小限 辰 · 飞限 子 ·
宿度起止”。

## 验证

- `qizheng.limit` 核对 11 段年数、宫序、3 度取整的边界和非法输入，
  并核对 `limit_ranges` 的十二段宫序、示例盘起止虚岁、半岁起岁、
  命宫起点 1 与 `first_age < 2` 错误；另核对命宫申的 1–4 岁、13 岁
  回命宫与无效年龄/命宫；
- 核对《郑氏星案》39 张首段起岁，与 GoodStar 可见参考实现一致，
  并复现 31 张与印值相同、8 张差一岁；
- `qizheng.chart`、`qizheng.chart_jpl` 核对示例盘起岁为 15 岁；
- `qizheng.app` 核对视图字符串“起限 15 岁”与十二宫的起岁格式化值，
  核对 `limit_ring_age_angle` 的年龄角度与越界错误，并在真实 Wayland
  快照中核对起岁环与年格细刻度的可读性；另核对流年虚岁 1/15/100 的
  年柱与大限宫推导（命宫/相貌/财帛，以及 25/95/96 岁的福德/兄弟/
  财帛）、0/101 的越界错误，以及真实 LAP 输入的流年选择、清除、
  越界/格式错误、大限宫段高亮与年格高亮；核对 1/15/25/95/96/100 岁
  的小限宫为申/午/申/戌/酉/巳；
- 核对童限：命宫度 0/2/3/12.5/13.5/29.9 的止岁分别为
  9/10/10/13/14/19，负数与非有限值为空；命宫申 1–15 岁宫序为
  申/未/丑/寅/戌/亥/子/丑/寅/卯/辰/巳/午/未/申，16 岁仍为申，
  0 岁与无效命宫为空；应用核对 1 岁“童限 申”、5 岁“童限 戌”与
  15 岁无童限；
- 核对飞限：午宫、起限 11 岁与公开算例的 11、13、15、16、77、86、
  90 岁一致（77/86/90 岁含跨半年第二宫）；默认盘起限 15 岁核对
  1/15/25/77/81/90/95/100 岁；无效命宫、年龄 0 与超出区间返回空值；
  应用核对 `flow_fly_limit` 为“飞限 申”“飞限 酉”“飞限 戌”
  “飞限 亥、辰 各半年”“飞限 戌、未 各半年”“飞限 未”“飞限 卯”；
- 核对月限：`lunar_month_number` 对 2025-11-21/2023-03-22（闰二月）/
  2026-12-26 为 10/2/11；`month_limit_palace` 命宫申、虚岁 15、
  出生月 10 时当前月 10/12/2 分别为午/辰/卯；虚岁 2、出生月 10、
  当前月 11 为午；无效命宫、年龄与月份为空；应用以固定本地日期
  2026-12-26 核对流年 2 岁 `flow_month_limit` 为“月限 午”、15 岁为空；
  真实 LAP 当前虚岁应用后 `state.flow_month_limit` 以“月限 ”开头；
- 核对大限年格行限提示：5.5 岁年格显示“行限 · 命宫 · 5 岁 · 2029 年 ·
  戊辰 · 童限 戌 · 小限 辰 · 飞限 子 · 宿度起止”，15.5 岁年格显示
  “行限 · 相貌 · 15 岁 ·
  2039 年 · 戊寅 · 小限 午 · 飞限 酉 · 宿度起止”，25.5 岁年格显示
  “行限 · 福德 · 25 岁 · 2049 年 · 戊子 · 小限 申 · 飞限 戌 ·
  宿度起止”，
  起岁标签含按宫段虚岁换算的公历年份范围；圆心与 (10,50) 未
  命中；真实 LAP 点击年格 (727.0,770.2) 得“行限 · 相貌 · 15 岁 ·
  2039 年 · 戊寅 · 小限 午 · 飞限 酉 · 毕月 6.78°–毕月 3.82°”，
  起岁标签 (661.46,735.02) 仍优先
  返回“大限 · 相貌 · 15–25 岁 · 2039–2048 年”；

## 尚未实现

- 由出生年月日时和历法把虚岁换算到具体公历月日的时间轴（公历年份已由
  大限提示显示，见 [ADR-0144](adr/0144-qizheng-limit-year-gregorian.md)）；
- 不依赖流年虚岁的独立大限选择、流年星体与按当前日期计算的流年
  神煞；按当前日期自动取行限、顶度、顶星等（应用年格的行限宿度提示
  已由 ADR-0139 实现，不依赖当前日期）；
- 根据当前日期自动定位小限年龄（应用“当前”按钮
  只按当前年份填流年虚岁草稿，见
  [ADR-0141](adr/0141-app-current-flow-age-button.md)）；当前农历日期、
  now 环与自动定位；小限的独立圆盘环/点显示；飞限已由
  [ADR-0145](adr/0145-qizheng-fly-limit.md)、童限由
  [ADR-0146](adr/0146-qizheng-child-limit.md)、当前虚岁月限由
  [ADR-0148](adr/0148-qizheng-month-limit.md) 实现，但都不自动切换
  流年虚岁或按当前日期定位；
- 命度落在宫界外时的生产口径；本版只复现 GoodStar 可见参考实现的取模；
- 其他古籍或流派的宫段年数与大限起法。

## 数据与许可

GoodStar `qizheng-data` v1.0.0，文件
[`third_party/goodstar/limits.json`](../third_party/goodstar/limits.json)，
SHA-256
`a820218e4589ed57dd7ab4e0b52d4c2ed5d09e5320d85aab6a2dbd6fe30a832c`，
CC BY 4.0，署名 GoodStar（<https://goodstar.app>）并注明修改。
派生表 [`src/goodstar_limits.inc`](../src/goodstar_limits.inc) 由
[`tools/generate_goodstar_limits.py`](../tools/generate_goodstar_limits.py)
生成；只提取年数数组，数值与顺序未改动。原书出处见该 JSON 的
`items[].sources`，主要引《张果星宗》《星学大成》。版本、修改与第三方
许可见 [GOODSTAR-DATA.md](GOODSTAR-DATA.md) 与
[NOTICE.md](../NOTICE.md)；决定见
[ADR-0008](adr/0008-major-limit-start.md)。
