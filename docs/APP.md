# 排盘应用首版（libliui）

`app/` 是 qizheng 仓库内可选的领域应用首版，用 libliui 的 Wayland 窗口、
Xun 布局与公开 Canvas 绘制命盘。它不是领域库的一部分，也不进入
`Qizheng::Core`、`Qizheng::Ephemeris` 或 `Qizheng::Full` 的依赖链；
应用边界见 [ADR-0004](adr/0004-optional-app-libliui.md)。
规则摘要与显式年柱/月支的决定见
[ADR-0012](adr/0012-app-rule-summary-and-explicit-pillars.md)。
UTC→UT1 的 ΔT 模型与民用时输入见
[ADR-0013](adr/0013-utc-ut1-delta-t-and-civil-time-input.md)。

![七政四余首版界面](images/qizheng-app-2025.png)

上图由 `qizheng_app --snapshot` 在本机真实 Wayland 会话中捕获，包含
“庙旺”列、圆心“起限”与右侧“化曜 · 神煞”摘要卡；参数为
TDB = UT1 = JD 2461000.5、时支戌、显式年柱甲子、节气月支寅、计都真交点、
默认身宫法“太阴为身”；窗口逻辑尺寸 1520×800，捕获分辨率 2280×1200
（输出缩放 1.5）。该参数组合是首版的示例输入，不是一组按当地民用时
校准过的出生时间；年柱与节气月支为独立显式输入，不由 TDB/UT1 换算。

## 当前界面

- 顶部：标题、命盘副标题；
- 左侧命盘卡片：
  - 外圈是按授时历十二宫界实际度数切分的宫位环，标注宫支与人事宫名；
  - 内圈是按二十八宿实际宿界绘制的刻度；
  - 十一曜按黄经落点；密集处使用三层标签半径与引线避让；
  - 圆心显示命宫/命度（量天尺古度）、身宫/身度（太阴宿度）与起限；
- 中间十一曜表：曜、宫位（人事宫·宫支）、庙旺、黄经、宿 / 古度；
- 右侧“化曜 · 神煞”摘要卡：
  - 标题下显示显式输入摘要，例如“显式 甲子年 · 寅月 · 戌时”；
  - 十八个年干化曜按三列排布；GoodStar `xiong` 标记的天暗、天耗、天刑、
    天囚四行以危险色显示；
  - 化曜四规则：科甲、寿元、禄元、马元；
  - 神煞摘要：空亡、孤虚、四煞，以及天德贵人、月德贵人、月合、
    月空（按生月）、文昌、禄勋、驿马、岁驾八张选表；不含需昼夜与
    日/月宫的卦气；
- 卡片底部注明这是摘要，完整 99 表由领域 API 提供；
- 页脚：星历文件名、TDB/UT1 儒略日、计都口径与身宫法；使用
  `--utc`/`--ut1` 时还会在开头显示民用时间来源。

首版示例中命宫在申，十二人事宫依《果老星宗》宫序逆布：命宫申、财帛未、
兄弟午、田宅巳、男女辰、奴仆卯、夫妻寅、疾厄丑、迁移子、官禄亥、
福德戌、相貌酉。太阳在卯，所以命盘和表格都显示太阳在奴仆宫。
太阴也在卯，默认身宫为卯，身度取太阴的授时历宿度房 4.74 古度。
`--self-palace hour` 时，以太阴宫起生时逆数至酉，示例身宫变为辰，
身度仍取太阴宿度。
庙旺列同宫多状态全部显示：月在卯为喜，金在卯为怒，火在卯为
垣·庙·乐，木在未为旺·喜，计在亥为庙；其余无匹配者显示“—”。
示例盘命宫在申，命度参 1.86 古度，按大限公式起限 15 岁；圆心显示
“起限 15 岁”。
示例显式输入为甲子年、寅月、戌时，命宫申：十八化曜中天禄为火、天暗为
孛、天福为木；四规则为科甲木、寿元金、禄元木、马元木；神煞空亡戌亥、
孤虚辰巳、四煞尾 17、牛 3、危 1、星 4；选表中天德贵人为丁落未、午，
月德贵人为丙落午、巳，月空为壬落子、亥。四凶行使用危险色只是界面
提示，不改变领域结果。

## 键盘交互

- `←` / `→`：时支按十二支循环后退/前进一位；
- `↑` / `↓`：在“太阴为身”与“生时逆酉”之间切换身宫法；
- `[` / `]`：年柱在六十甲子中循环后退/前进一位；允许按键重复；
- `,` / `.`：节气月支按十二支循环后退/前进一位；允许按键重复；
- 方向键只修改 `ChartRequest` 的时支或身宫法，规则键只修改 `RuleInput` 的
  年柱或月支；另一组输入、星历、TDB/UT1 与计都口径不变；视图与 Xun
  场景会重新生成，命盘随后重绘；
- 时支改变会重算命宫/命度、十二人事宫、庙旺与起限；身宫法改变时身宫
  按所选取法重算，身度仍取太阴宿度；
- 年柱与节气月支由命令行默认/显式给出，也可用规则键在应用内步进；箭头键
  不改变它们。年柱步进按六十甲子连续推进，月支步进不改年柱；规则摘要随
  输入重建，时支改变时命宫相关的化曜规则和时支文本也随之更新；
- 窗口标题与 `--help` 显示快捷键；按键重复用于时支、年柱与月支，按住
  `↑`/`↓` 不会来回翻转。

## 构建

前置条件：

- 本机已构建 libliui，存在 `liblibliui_core.so` 与 `liblibliui_ui.so`；
- tyme4cpp 已按仓库构建说明安装；
- libpng 开发包（首版用于窗口快照 PNG）；
- 本地 JPL DE440s 数据，例如 `data/de440s.bsp`。

```sh
cmake -S . -B build-app -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_PREFIX_PATH=../tyme4cpp/install \
  -DQIZHENG_BUILD_APP=ON
cmake --build build-app
ctest --test-dir build-app --output-on-failure
```

默认构建不查找 libliui。只有 `QIZHENG_BUILD_APP=ON` 才会加入 `app/`。
应用默认在仓库同级的 `../libliui` 查找源码树，在 `../libliui/build`
查找共享库；可用 `-DQIZHENG_LIBLIUI_ROOT=...` 和
`-DQIZHENG_LIBLIUI_BUILD=...` 覆盖。libliui 当前不导出 CMake 目标，
因此应用像 `yinpanqimen` 参考实现一样手工声明 imported targets，
并把 libliui 构建目录写入 RPATH。

应用构建与 libliui 构建不使用同一编译器：本机 libliui 预构建库由
Clang 23.1.7 构建，qizheng 当前构建使用 GCC 16.2.1；两者都使用
libstdc++ ABI，真实窗口已验证。libliui 当前公共 ABI 是实验性的，
本应用只按当前签出的头文件与预构建库链接，没有固定版本承诺。

## 运行

```sh
./build-app/app/qizheng_app --ephemeris data/de440s.bsp

# 渲染一帧、保存 PNG 后退出
./build-app/app/qizheng_app --ephemeris data/de440s.bsp \
  --snapshot /tmp/qizheng-app.png

# 显式年柱与节气月支（年干/年支必须成对）
./build-app/app/qizheng_app --ephemeris data/de440s.bsp \
  --year-stem jia --year-branch zi --month-branch yin

# 从 UTC 民用时刻得到 TDB/UT1；时支仍需显式给出
./build-app/app/qizheng_app --ephemeris data/de440s.bsp \
  --utc "2025-08-01T12:00:00" --hour-branch zi
```

在普通桌面会话中直接运行即可。若从没有继承会话环境的工具 shell
启动，需要显式提供 `XDG_RUNTIME_DIR`（本机为 `/run/user/1000`）与
`WAYLAND_DISPLAY`（本机为 `wayland-1`）。

### 命令行

| 选项 | 默认值 | 说明 |
|---|---|---|
| `--ephemeris PATH` | 编译时的 `data/de440s.bsp` 绝对路径 | JPL DE SPK 文件 |
| `--jd-tdb VALUE` | `2461000.5` | 七政、月球点、宫界与宿界的 TDB 儒略日 |
| `--jd-ut1 VALUE` | `2461000.5` | 紫气公式使用的 UT1 儒略日 |
| `--utc TIME` | 空 | UTC 民用时 `YYYY-MM-DDTHH:MM:SS`（也接受空格、小数秒）；同时得到 TDB/UT1 |
| `--ut1 TIME` | 空 | UT1 民用时；同时得到 TDB/UT1 |
| `--hour-branch NAME` | `xu` | 时支；接受 `zi`..`hai` 或单字地支 |
| `--year-stem NAME` | `jia` | 显式年干；`jia`..`gui` 或甲..癸；与 `--year-branch` 成对 |
| `--year-branch NAME` | `zi` | 显式年支；`zi`..`hai` 或单字地支；与 `--year-stem` 成对 |
| `--month-branch NAME` | `yin` | 显式节气月支，不是农历月支；接受 `zi`..`hai` 或单字地支 |
| `--self-palace NAME` | `moon` | 身宫法：`moon` 太阴为身，`hour` 生时逆酉 |
| `--snapshot PATH` | 空 | 捕获窗口客户端区并写 PNG 后退出 |
| `--help` | | 显示帮助 |

`--utc`/`--ut1` 与 `--jd-tdb`/`--jd-ut1` 是两组互斥的时间输入；
`--utc` 与 `--ut1` 也只能给一个。民用时只决定天文位置所需的 TDB/UT1，
不推算四柱或节气月。

## 输入与时间边界

- 七政、月球交点/远地点和宫宿边界使用 TDB；紫气使用 UT1。TDB 与 UT1
  必须来自显式输入：可用 `--jd-tdb`/`--jd-ut1` 分别给出，或用
  `--utc`/`--ut1` 由一个民用时刻换算；两组不可混用。
- 时支是独立输入，首版不在内部处理时区、夏令时或真太阳时。
- 年柱与节气月支是独立显式输入，不由 TDB/UT1 或时支自动换算；年干与
  年支必须组成合法六十甲子，命令行成对校验。规则卡上的“显式”即指这
  组输入；命宫支取自命盘，时支取自 `ChartRequest`。
- UTC→UT1 现由 `ut1_jd_from_civil` 按 GoodStar ΔT 年表模型提供；它不是
  IERS DUT1/EOP 的实时值，IERS EOP/DUT1 仍未实现。使用 `--utc`/`--ut1`
  时页脚显示时间来源，例如“UTC 2025-08-01 12:00:00”。
- 首版仍不接受本地时区、夏令时或真太阳时；需要调用方给出 UTC/UT1 民用时
  或显式 JD，并单独给出真实时支，因此还不是“输入当地出生时间”的交互应用。
- 首版固定默认宿制（授时历）与默认计都口径（真交点）；领域库已有的
  平均交点选项尚未暴露为应用选项。身宫法默认太阴为身，可用
  `--self-palace hour` 显式切换；日落/月出两法尚未实现。

## 盘面与显示口径

- 黄经 0° 在圆盘左侧（9 点钟），黄经 90° 在下方，180° 在右侧，270° 在上方；
  黄经增加方向在屏幕上为逆时针。
- 十二宫扇区来自 `palace_start_longitudes_deg`，二十八宿刻度来自
  `mansion_start_longitudes_deg`，都不是等分 30° 或等分宿度的装饰性布局。
- 十一曜中，有实测/可计算黄经的星曜按黄经落点。紫气没有实测黄经，
  其表格黄经显示“—”；轮盘上的位置只用于展示，按所在宿的实际起点加
  360 度制入宿度还原到黄道位置。
- 表格的“古度”是授时历入宿度（一周 365.2575 古度），不是现代 360 度制。
- 圆心依次显示命宫、命度、身宫、身度与起限五行；身度固定取太阴宿度，
  不随命宫或身宫取法改变。
- 庙旺列来自 GoodStar `dignity.json` 的六状态表，按
  垣、庙、旺、乐、喜、怒顺序连接全部匹配项；应用不设优先级。
- 星曜在轮盘上的颜色只是 UI 分组提示：日月与五星使用五行色，
  罗睺、计都以危险色显示，月孛、紫气以强调色显示；颜色不参与领域判断。
- 化曜摘要的星曜名来自 `huayao.json`，多星以“·”连接；四凶行仅按
  GoodStar `xiong` 标记显示危险色，不做吉凶加权或强弱判断。
- 神煞选表保留领域取值类型：地支值直接显示地支，天干/卦名显示
  “值 → 经过的两宫”，空值显示“—”；四煞显示授时历古度，只显示八张
  选表，不代表完整 99 表。

## 分层

```text
app/src/view_model.*  纯值视图数据与化曜/神煞摘要；只依赖 qizheng，不依赖 libliui
app/src/interaction.*  时支/身宫法键盘映射；依赖 libliui KeyEvent 与 qizheng
app/src/scene.*       Xun 场景（含规则摘要卡）与色点叶子注册；只依赖视图数据与 UI
app/src/wheel.*       命盘环/刻度/星曜的 Canvas 自定义叶子
app/src/main.cpp      参数、libliui 窗口、事件循环与 PNG 快照
```

`make_chart_view_model` 组合 `build_chart`、十二宫界、二十八宿界，并在
显式 `RuleInput` 下调用 `huayao`、`shensha` 生成规则摘要；
`build_scene` 只生成布局场景；命盘绘制在帧回调中完成。领域计算不进入
`app/` 的界面代码，界面也不改变领域语义。

## 验证

- `qizheng.app`（应用开启时的第 17 项 CTest）使用测试 provider，
  核对命/身摘要、起限、十一曜行、宫位/宿度/庙旺字符串、紫气空黄经与轮盘位置；
  同时核对甲子年、寅月、戌时下的十八化曜、四规则、神煞三规则、八张选表
  与四凶标记，以及癸亥年、午月下的第二组结果和非法年柱错误；
  并在 1520×800 视口下无头求解 Xun 场景，检查无诊断、命盘 600×600、
  十一曜表 480×600 与规则摘要 360×600；
- `qizheng.time` 核对 UTC→TT/TDB、UTC→UT1 参考值、UT1 民用时直通、闰秒
  与非法 UTC/UT1 输入；
- 同一 `qizheng.app` 测试核对 `step_hour_branch`、`toggle_self_palace_model` 与
  `apply_chart_key`：左右键改变时支并重建命宫（申→酉/未），上下键切换
  身宫法（身宫卯→辰），重复的上/下键与释放事件被忽略；
- 同一测试核对 `step_year_pillar`、`step_month_branch` 与 `apply_rule_key`：
  年柱六十甲子步进、月支十二支步进、非法年柱不变、规则键重复与释放处理；
  并核对步进后规则摘要重建（乙丑年天禄为孛；卯月月合为“—”）；
- 本机真实 Wayland 会话中运行默认与 `--self-palace hour` 两次
  `--snapshot`，分别核对身宫卯/辰、身度房 4.74 古度、起限 15 岁与页脚
  身法文本；
  默认捕获图见本页顶部；
- 同一会话还运行 `--year-stem gui --year-branch hai --month-branch wu`
  快照，核对规则摘要随显式年柱/月支更新；非法年柱、只给年干或只给年支
  时命令行以退出码 2 拒绝；
- 同一会话运行 `--utc "2000-01-01T12:00:00"` 与
  `--ut1 "2025-08-01T12:00:00"` 快照，页脚分别显示 UTC/UT1 来源；
  非法日期、`--utc` 与 `--jd-tdb` 混用、`--utc` 与 `--ut1` 并用均以
  退出码 2 拒绝；`qizheng.app` 还核对民用时解析、闰秒、格式化与 UTC/UT1
  解析结果；
- 本机合成器不提供 virtual-keyboard 与 screen-capture 协议，无法在自动化
  真实窗口中注入方向键或规则键；真实窗口只验证默认与 `--self-palace hour`
  快照，键盘映射、视图重建与测试断言由 `qizheng.app` 的测试 provider
  无头核对；
- 应用构建通过 `-Wall -Wextra -Wpedantic`，零警告；
- 默认构建为 16/16 测试通过（含 `qizheng.limit`、`qizheng.ganzhi`、
  `qizheng.huayao`、`qizheng.shensha`、`qizheng.dignity`、`qizheng.helper`）；
  开启应用后为 17/17。

PNG 快照是人工验收材料，不是自动 CTest 的像素基准。

## 尚未完成

- 应用内日期/时间编辑、时支直接选择与日/时步进、主题切换与盘面指针交互；
- IERS EOP/DUT1、时区/夏令时与真太阳时；UTC→UT1 目前只有 ΔT 年表模型；
- 日落/月出两种身宫法及其观测地点、升落时刻输入；
- 大限时间轴/行限、星格等规则及其界面；化曜与神煞已有领域 API 与应用
  摘要卡，但尚无应用内年柱/月支直接输入/选择器（已有 `[`/`]`、`,`/`.`
  键盘步进）、完整化曜 24 表与神煞 99 表面板、`Chart` 接入，恩难详情
  面板也尚未接入；
- 应用摘要尚未显示卦气（需要显式昼夜与太阳/太阴宫输入）；
- 应用安装、桌面入口、发行包与独立应用仓库；
- 响应式布局与窄窗口；当前最小窗口为 1520×800；
- 紫气以外的其他历史四余口径选择；
- 应用级 CI 和自动视觉回归。

## 依赖与许可

- [libliui](https://github.com/wrz1911/libliui)：MIT，外部依赖，仅在
  开启 `QIZHENG_BUILD_APP` 时链接；本仓库不复制其源码；
- libpng：PNG Reference Library License v2；仅用于应用窗口快照导出，
  许可文本见 [`licenses/libpng.txt`](../licenses/libpng.txt)；
- libliui 许可文本见 [`licenses/libliui-MIT.txt`](../licenses/libliui-MIT.txt)；
- 庙旺列的六状态数据来自 GoodStar `qizheng-data` 的 `dignity.json`（CC BY 4.0），
  来源与修改记录见 [GOODSTAR-DATA.md](GOODSTAR-DATA.md)；
- 起限数据来自 GoodStar `qizheng-data` 的 `limits.json`（CC BY 4.0），
  口径与边界见 [LIMITS.md](LIMITS.md)；
- 化曜与神煞摘要来自 GoodStar `qizheng-data` 的 `huayao.json` 与
  `shensha.json`（CC BY 4.0），口径与边界见 [HUAYAO.md](HUAYAO.md) 与
  [SHENSHA.md](SHENSHA.md)；
- UTC→UT1/TDB 使用已导入的 GoodStar ΔT 年表（CC BY 4.0）与内置 IERS
  闰秒表；口径见 [ASTRONOMY.md](ASTRONOMY.md) 与 [NOTICE.md](../NOTICE.md)；
- qizheng 领域库与数据许可见 [NOTICE.md](../NOTICE.md)。
