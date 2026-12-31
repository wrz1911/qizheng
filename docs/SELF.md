# 身宫与身度

本文记录身宫、身度的口径、公共 API、排盘集成与边界。命宫/命度见
[LIFE.md](LIFE.md)；十二人事宫见 [HOUSES.md](HOUSES.md)。

## 口径与出处

文献中的“身度”指向太阴所躔之度：

> 身无宫位，明是身星。太阴所泊何度，即身之度主，下加何宫，即身之宫主。

见《[移光七政说例](https://www.shidianguji.com/mid-page/7634293443032793139)》
（明 · 弃全道人）。《[儒门崇理折衷堪舆完孝录](https://ctext.org/wiki.pl?if=gb&chapter=169336)》
卷七也以“月为身星。又月躔某度，即身之度主也”立说。

身宫另有“以生时从太阴宫逆数至酉”的取法。现代讲义
《[七政四余入门课](https://zhuanlan.zhihu.com/p/2003246611132864130)》
举例：

> 以生时加太阴宫，即从生时逆数见酉所临之宫，即为身宫。假如太阴在
> 子宫，寅时生人，即寅加子上，逆数至巳宫见酉，是巳为身宫也。

据此，本库把“身宫”和“身度”分开：

- **身度**固定为太阴所躔之度，即排盘中 Moon 的授时历黄道宿度；
  它不是量天尺位置，也不随命宫或身宫取法改变。
- **身宫**提供两种显式取法：
  - `SelfPalaceModel::Moon`（太阴为身，默认）：身宫直接取太阴所在宫支；
  - `SelfPalaceModel::HourToYou`（太阴起生时逆数至酉）：以生时加太阴宫，
    逆数至酉，所得宫支为身宫。
  - `SelfPalaceModel::Sunset` / `SelfPalaceModel::Moonrise`：太阴起生时逆数至日落/
    月出时支；核心库需由 `horizon_hour_branch` 传入升落时支，星历层
    `horizon_hour_branch`/`self_point_at_horizon`（[ADR-0556](adr/0556-qizheng-sunset-moonrise-self-palace.md)）
    用 `rise_set_events` 求出生前最近一次日落/月出并按当地真太阳时定时支。

## 公式

设宫支序号为子 = 0、丑 = 1、……、亥 = 11：

```text
Moon:        self_palace_index = moon_palace_index
HourToYou:   self_palace_index = (moon_palace_index + hour_branch_index - 9) mod 12
Sunset:      self_palace_index = (moon_palace_index + hour_branch_index - sunset_branch_index) mod 12
Moonrise:    self_palace_index = (moon_palace_index + hour_branch_index - moonrise_branch_index) mod 12
```

`HourToYou` 的 -9 对应“酉”的序号；例如太阴在子、寅时生：
`(0 + 2 - 9) mod 12 = 5`，即身宫在巳。

## 公共 API

```cpp
enum class SelfPalaceModel {
    Moon,
    HourToYou,
};

struct SelfPoint {
    EarthlyBranch palace;       // 身宫
    MansionPosition position;   // 身度：太阴所躔之度
    EarthlyBranch moon_palace;  // 太阴所在宫支
};

[[nodiscard]] std::expected<EarthlyBranch, std::string>
self_palace(EarthlyBranch moon_palace, EarthlyBranch hour_branch,
            SelfPalaceModel model = SelfPalaceModel::Moon);

[[nodiscard]] std::expected<SelfPoint, std::string>
self_point(const MansionPosition& moon_mansion,
           EarthlyBranch moon_palace, EarthlyBranch hour_branch,
           SelfPalaceModel model = SelfPalaceModel::Moon);
```

`SelfPoint::position` 直接保存太阴的 `MansionPosition`；`moon_palace` 保留
太阴原宫支，便于追溯身宫取法。无效宫支、无效宿/宿度或未知取法返回错误。

排盘集成：

- `ChartOptions::self_palace_model` 默认为 `SelfPalaceModel::Moon`；
- `build_chart` 在求得太阴位置后调用 `self_point`，把结果保存到
  `Chart::self`；
- 应用首版在命盘圆心显示命宫/命度与身宫/身度，并在页脚显示身宫取法；
- 桌面命令行可用 `--self-palace moon|hour` 显式切换，默认 `moon`。

## 验证

- `qizheng.self`：
  - 对十二地支检查 `Moon` 法返回太阴本宫；
  - 以太阴在子为例，检查十二时支的 `HourToYou` 结果；
  - 校验《七政四余入门课》的寅时例子（身宫巳）；
  - 校验 `self_point` 的身度等于太阴宿度、太阴宫支与身宫；
  - 校验非法取法、宫支、宿和宿度。
- `qizheng.chart` / `qizheng.chart_jpl`：
  - 默认 `Moon` 法下，身宫等于太阴宫支（2025 示例为卯）；
  - 显式 `HourToYou` 且时支戌时，身宫为辰；
  - 身度与太阴的授时历宿度一致。
- 应用真实窗口用默认（身宫卯、身度房日 4.74 古度、身法太阴为身）和
  `--self-palace hour`（身宫辰、身法生时逆酉）分别验证。

## 尚未实现


- 身主、身宫主星、身宫强弱、身宫大限等派生规则；
- 其他以月孛、紫气等作为身宫或身度的历史变体。

## 数据与许可

本功能不新增数据集；身宫取法与身度定义来自上述公开古籍和现代讲义。
其中现代讲义的例子只用于与公式对照，不复制其表格或代码。GoodStar 数据
及其他外部来源的记录分别见
[GOODSTAR-DATA.md](GOODSTAR-DATA.md) 与 [NOTICE.md](../NOTICE.md)。