# 排盘应用首版（libliui）

`app/` 是 qizheng 仓库内可选的领域应用首版，用 libliui 的 Wayland 窗口与
公开 Canvas 自绘整页命盘；Xun 只承载一个填满窗口的自定义叶子。它不是
领域库的一部分，也不进入
`Qizheng::Core`、`Qizheng::Ephemeris` 或 `Qizheng::Full` 的依赖链；
应用边界见 [ADR-0004](adr/0004-optional-app-libliui.md)。
规则摘要与显式年柱/月支的决定见
[ADR-0012](adr/0012-app-rule-summary-and-explicit-pillars.md)。
UTC→UT1 的 ΔT 模型与民用时输入见
[ADR-0013](adr/0013-utc-ut1-delta-t-and-civil-time-input.md)。
单一整页浅色盘面与不再维护多模式界面的决定见
[ADR-0015](adr/0015-single-page-light-chart-ui.md)。
西洋占星与盘种菜单的范围、顺序见
[ADR-0016](adr/0016-western-astrology-and-chart-menu.md)（共享基础、
本命盘领域、盘种菜单、西洋本命盘单页与应用内基本时间/地点输入均已
实现）。输入面板的交互与提交口径见
[ADR-0018](adr/0018-in-app-time-location-input.md)。
应用可选的 LAP 调试/观察接口见
[ADR-0017](adr/0017-lap-debug-and-observation.md) 与 [LAP.md](LAP.md)。
四柱/节气月的领域历法层见 [SIZHU.md](SIZHU.md) 与
[ADR-0019](adr/0019-four-pillars-and-solar-month.md)；应用尚未接入该层，
当前仍使用显式年柱/月支/时支。

![七政四余整页与盘种菜单](images/qizheng-app-2025.png)

上图由 `qizheng_app --snapshot` 在本机真实 Wayland 会话中捕获：整页为
浅色盘面，顶部是独立的盘种菜单栏（“盘种”菜单与“时间/地点”按钮），
圆环居中，左侧是命身、图例、神煞与
说明，右侧是十一曜、年干化曜、化曜规则与快捷键；所有信息块始终显示。
参数为
TDB = UT1 = JD 2461000.5、时支戌、显式年柱甲子、节气月支寅、计都真交点、
默认身宫法“太阴为身”；窗口逻辑尺寸 1620×880，捕获分辨率 2430×1320
（输出缩放 1.5）。该参数组合是首版的示例输入，不是一组按当地民用时
校准过的出生时间；年柱与节气月支为独立显式输入，不由 TDB/UT1 换算。

![盘种菜单展开](images/qizheng-chart-menu-2025.png)

上图为同一七政四余页面的“盘种”菜单展开状态：选项为七政四余与西洋占星，
当前盘种带选中标记；菜单覆盖在页面上方，不改变页面布局。

![西洋本命盘整页](images/qizheng-western-2025.png)

上图为西洋本命盘页面，参数为 2025-08-01 12:00 UTC、北京
39.9042°N / 116.4074°E、Placidus 宫制；圆盘按上升点定向，左侧为盘面
摘要、十二宫宫头与说明，右侧为十曜与全部主要相位，页脚显示时间来源与
TDB/UT1/TT。西洋页的时间、地点与宫制可由启动参数或顶部“时间/地点”
面板修改；该图由启动参数提供输入，TDB、UT1 由 `--utc` 换算，TT 由
TDB 反演。

![时间/地点输入面板](images/qizheng-input-panel-2025.png)

上图为通过 LAP 在真实窗口打开“时间/地点”面板后的状态：时刻、UTC/UT1、
经纬度与宫制字段由当前已提交输入预填，面板覆盖在西洋本命盘页面上方，
不替换页面。参数为 2025-08-01 12:00 UTC、北京、整宫制；焦点在时刻
字段，显示焦点边框与光标。面板的固定尺寸、字段预填、错误提示与
应用/取消流程由无头测试和 LAP 输入注入核对。

## 当前界面

- 盘种外壳与两个盘种页面仍只由一个自定义 Canvas 叶子
  `qizheng.shell` 绘制；顶部盘种菜单用 libliui 现成的 `MenuButton` 与
  `Menu` 控件，按钮标签为“盘种：当前盘种”，菜单项为“七政四余”和
  “西洋占星”，当前项带选中标记；点击按钮展开/收起，点击菜单项切换，
  点击菜单外或按 `Esc` 关闭。菜单只承担盘种选择；其右侧是使用 libliui
  `Button` 的“时间/地点”按钮，打开输入面板；
- 顶部菜单栏高 40 个窗口逻辑像素，在窗口坐标中绘制，不随盘面缩放；
  当前盘种页面绘制在其下方的页面区域。两个页面都按 1640×900 基准坐标
  排版，区域变化时等比缩放居中，不重排、不增加显示模式或主题切换；
- 盘种之间共用同一组 TDB/UT1 与地理坐标；切换盘种不会重新计算时间，
  也不会改变七政四余页面的时支、身宫法、年柱或节气月支；

### 时间/地点输入面板

- 顶部“时间/地点”按钮打开或收起固定 540×336 逻辑像素面板；面板定位
  在窗口逻辑像素中，不随盘面缩放。盘种菜单与输入面板互斥，点击菜单
  按钮会收起面板；
- 面板字段：时刻文本框、UTC/UT1 分段、纬度与经度文本框、Placidus/
  整宫制分段，以及“应用”“取消”按钮。打开时从当前已提交输入预填，
  经纬度固定显示四位小数；
- 时刻格式为 `YYYY-MM-DDTHH:MM:SS`（解析也接受空格分隔与小数秒）；
  留空保持当前 TDB/UT1。非空时刻按所选 UTC/UT1 经现有 ΔT 模型换算；
  校验失败留在面板内显示中文错误，不清空草稿；
- 经纬度必须是有限十进制度数，纬度满足 −90 < φ < 90，经度在 −180 到
  180 之间。宫制只影响西洋盘，七政四余宫制不变；
- “应用”或回车提交草稿：必要时重算 TDB/UT1/TT，重建七政四余与西洋
  两个视图，更新页脚时间来源与西洋页头经纬度，然后关闭面板。只改
  地点或宫制时不必重填时刻；若七政排盘失败则整体不提交，若七政成功
  而西洋排盘失败（例如极区 Placidus），七政仍提交，西洋页显示不可用；
- 面板打开时接管键盘：Tab/Shift+Tab 在三个文本字段间循环，回车应用，
  Esc 取消；点击面板外也取消。取消或点击外部丢弃未提交草稿；面板
  打开时七政四余快捷键与盘种菜单快捷键不生效；
- 时刻变化只更新 TDB/UT1、星曜位置与页脚时间来源，不自动推算时支、
  年柱或节气月支；身宫法与显式年柱/月支保持原值。领域层
  `four_pillars` 已可独立推算四柱，但尚未接入本面板。没有本地时区、
  夏令时、真太阳时或城市库；
- LAP 把它投影为 `topbar.time_location`、`input.*` 对象与 `state.input_*`
  状态，点击与文本/键盘注入走真实窗口路径；详见 [LAP.md](LAP.md)。

### 七政四余页

- 页头：标题、命盘副标题（时支）与显式年柱/月支/时支；
- 圆环自内向外：
  - 中心小圆显示命宫、身宫与起限摘要；
  - 十二支在内、十二人事宫名在外，均按实际宫界切分；
  - 十一曜按实际黄经落点；密集处使用三层标签半径与引线避让；
  - 二十八宿名按实际宿界排布，窄宿使用两层标签半径避免叠字；
  - 最外圈是 1° 细刻度与每 5° 长刻度；
  - 命宫名用强调色；星曜按五行与四余分组色着色；
- 左侧：
  - 命宫/命度、身宫/身度与起限（命度与身度的完整文本在此显示）；
  - 图例：五行的木火土金水与四余的罗计孛炁；
  - 神煞：空亡、孤虚、四煞，以及天德贵人、月德贵人、月合、
    月空（按生月）、文昌、禄勋、驿马、岁驾八张选表，末尾注明摘要边界；
  - 说明：授时历黄道宿度、显式年柱/月支与页脚索引；
- 右侧：
  - 十一曜表：曜、宫位（人事宫·宫支）、庙旺、黄经、宿 / 古度；
  - 年干化曜：十八项按三列排布；GoodStar `xiong` 标记的天暗、天耗、
    天刑、天囚四行以危险色显示，末尾注明完整 24 表的边界；
  - 化曜四规则：科甲、寿元、禄元、马元；
  - 快捷键；
- 页脚：时间来源、星历文件名、TDB/UT1 儒略日、计都口径与身宫法；
  使用 `--utc`/`--ut1` 时在开头显示民用时间来源；
- 页面不使用大圆角卡片外壳；当前数据没有的喜格/忌格、四柱与节气月、
  地点与升落时刻、大限时间轴和完整 99 表面板不显示。

### 西洋占星页

- 页头：标题“西洋占星”、副标题“本命盘 · 宫制”与页头右侧的经纬度；
- 中央圆盘以上升点为左侧（9 点钟）定向，黄经增加方向在屏幕上为逆时针；
  最外圈是 30° 热带星座扇区、星座中文名与 1°/5° 刻度，内部按所选宫制
  画十二宫宫头与宫号，十曜按实际视黄经落点，密集标签用四层半径与引线
  避让；相位用连接圆内的彩色线段表示，颜色只作类型区分；
- 左侧：上升、中天与宫制；十二宫宫头表；说明（热带黄道、宫制、上升与
  中天的计算基准、相位只看十曜黄经、±0.5 天速度差分与相位表口径）；
- 右侧：十曜表（曜、星座度数、宫位、顺逆与速度；逆行速度用强调色）与
  主要相位表；相位表按两列列出全部相位，最多 45 条，每条显示星曜简称、
  相位名、实际角距与容许度，不折叠或截断；
- 页脚：时间来源、星历、TDB/UT1/TT；西洋页面当前只有本命盘，
  尚未增加返照、流年、推运等盘种；时间、地点与宫制通过顶部
  “时间/地点”面板修改；
- 极区等 Placidus 不可定义时，应用仍启动，控制台报告西洋排盘错误，
  西洋页显示“西洋盘当前不可用，请检查纬度与宫制。”；七政四余仍可使用。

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

盘种菜单或时间/地点面板打开时，七政四余快捷键不生效；菜单按 `Esc`
关闭，面板按 `Esc` 取消。输入面板内 Tab/Shift+Tab 切换三个文本字段、
回车应用、`Esc` 取消。以下快捷键只在七政四余页且面板未打开时生效；
西洋页当前没有页内快捷键，时间、地点与宫制由顶部“时间/地点”面板
修改。

- `←` / `→`：时支按十二支循环后退/前进一位；
- `↑` / `↓`：在“太阴为身”与“生时逆酉”之间切换身宫法；
- `[` / `]`：年柱在六十甲子中循环后退/前进一位；允许按键重复；
- `,` / `.`：节气月支按十二支循环后退/前进一位；允许按键重复；
- 方向键只修改 `ChartRequest` 的时支或身宫法，规则键只修改 `RuleInput` 的
  年柱或月支；另一组输入、星历、TDB/UT1 与计都口径不变；视图会重新
  生成并触发整页重绘，页面叶子回调读取最新视图；
- 时支改变会重算命宫/命度、十二人事宫、庙旺与起限；身宫法改变时身宫
  按所选取法重算，身度仍取太阴宿度；
- 年柱与节气月支由命令行默认/显式给出，也可用规则键在应用内步进；箭头键
  不改变它们。年柱步进按六十甲子连续推进，月支步进不改年柱；规则摘要随
  输入重建，时支改变时命宫相关的化曜规则和时支文本也随之更新；
- 窗口标题显示当前盘种；顶部提示条与 `--help` 显示快捷键；按键重复用于
  时支、年柱与月支，按住 `↑`/`↓` 不会来回翻转。

## 构建

前置条件：

- 本机已构建 libliui，存在 `liblibliui_core.so`、`liblibliui_ui.so`、
  `liblibliui_agency.so`、`liblibliui_agency_host.so`、
  `liblibliui_canvas_agency.so`；
- tyme4cpp 已按仓库构建说明安装；
- libpng 开发包（首版用于窗口快照 PNG）；
- `nlohmann_json` CMake 包与 `xkbcommon` pkg-config 包（仅 LAP 应用构建）；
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

# 西洋本命盘：UTC 时刻、地点与默认 Placidus 宫制
./build-app/app/qizheng_app --ephemeris data/de440s.bsp \
  --chart-kind western --utc "2025-08-01T12:00:00" \
  --latitude 39.9042 --longitude 116.4074

# 西洋本命盘改用整宫制
./build-app/app/qizheng_app --ephemeris data/de440s.bsp \
  --chart-kind western --utc "2025-08-01T12:00:00" \
  --latitude 39.9042 --longitude 116.4074 --house-system whole-sign

# 可选：用 LAP 客户端启动、观察并截取窗口；脚本自动追加 --agency
../libliui/scripts/lap probe \
  --app build-app/app/qizheng_app \
  --capture /tmp/qizheng-lap.png --pretty
```

在普通桌面会话中直接运行即可。若从没有继承会话环境的工具 shell
启动，需要显式提供 `XDG_RUNTIME_DIR`（本机为 `/run/user/1000`）与
`WAYLAND_DISPLAY`（本机为 `wayland-1`）。

### 命令行

| 选项 | 默认值 | 说明 |
|---|---|---|
| `--ephemeris PATH` | 编译时的 `data/de440s.bsp` 绝对路径 | JPL DE SPK 文件 |
| `--jd-tdb VALUE` | `2461000.5` | 七政与西洋星体、月球点、宫界与宿界的 TDB 儒略日 |
| `--jd-ut1 VALUE` | `2461000.5` | 七政紫气与西洋恒星时的 UT1 儒略日 |
| `--utc TIME` | 空 | UTC 民用时 `YYYY-MM-DDTHH:MM:SS`（也接受空格、小数秒）；同时得到两盘共用的 TDB/UT1 |
| `--ut1 TIME` | 空 | UT1 民用时；同时得到两盘共用的 TDB/UT1 |
| `--hour-branch NAME` | `xu` | 时支；接受 `zi`..`hai` 或单字地支 |
| `--year-stem NAME` | `jia` | 显式年干；`jia`..`gui` 或甲..癸；与 `--year-branch` 成对 |
| `--year-branch NAME` | `zi` | 显式年支；`zi`..`hai` 或单字地支；与 `--year-stem` 成对 |
| `--month-branch NAME` | `yin` | 显式节气月支，不是农历月支；接受 `zi`..`hai` 或单字地支 |
| `--self-palace NAME` | `moon` | 七政四余身宫法：`moon` 太阴为身，`hour` 生时逆酉 |
| `--chart-kind NAME` | `qizheng` | 启动盘种：`qizheng`/`western` 或“七政四余”/“西洋占星” |
| `--latitude DEG` | `0` | 西洋盘纬度，北纬为正、南纬为负；必须满足 −90 < φ < 90 |
| `--longitude DEG` | `0` | 西洋盘经度，东经为正、西经为负；必须在 −180 到 180 之间 |
| `--house-system NAME` | `placidus` | 西洋宫制：`placidus` 或 `whole-sign`（整宫制） |
| `--agency SOCKET` | 空 | 启用 LAP host 并监听 Unix socket；不传时不创建 LAP 运行时 |
| `--snapshot PATH` | 空 | 捕获窗口客户端区并写 PNG 后退出 |
| `--help` | | 显示帮助 |

`--utc`/`--ut1` 与 `--jd-tdb`/`--jd-ut1` 是两组互斥的时间输入；
  `--utc` 与 `--ut1` 也只能给一个。民用时只决定天文位置所需的 TDB/UT1，
不推算四柱或节气月。应用内“时间/地点”面板使用同一套民用时解析、换算
与 ΔT 模型；命令行参数仍是启动初始值。领域层的
[four_pillars](SIZHU.md) 是独立的四柱历法 API，应用尚未用它替换显式
年柱/月支/时支。

`--latitude`/`--longitude` 的默认 0°/0° 是显式示例值，会在西洋页头显示，
不是任意城市或隐藏地点；当前只有西洋盘使用地点，七政四余后续的日月升落
等规则再共用。`--chart-kind` 只决定启动时显示哪个盘种，之后可在顶部菜单
切换；西洋盘仍要求能由当前时间、地点和宫制构建，否则只在西洋页显示
不可用说明。`--house-system` 只影响西洋盘，七政四余宫制不变。
`--agency` 只用于开发和验收，具体能力、命令与输入示例见 [LAP.md](LAP.md)。
应用内面板与命令行共用经纬度范围和宫制取值，提交后使用同一视图重建
路径；非法值不会进入领域计算。

## 输入与时间边界

- 七政、月球交点/远地点和宫宿边界使用 TDB；紫气使用 UT1。TDB 与 UT1
  必须来自显式输入：启动参数可用 `--jd-tdb`/`--jd-ut1` 分别给出，或用
  `--utc`/`--ut1` 由一个民用时刻换算；应用内面板用 UTC/UT1 民用时
  换算；两组不可混用。
- 西洋盘复用同一组 TDB/UT1：视位置使用 TDB，恒星时使用 UT1，TT 由
  `tt_jd_from_tdb(jd_tdb)` 反演；地理坐标与宫制来自启动参数或顶部
  “时间/地点”面板。当前没有城市库与时区换算，也不处理夏令时；应用内
  输入的是 UTC/UT1 民用时（或保持当前 TDB/UT1）、显式经纬度与宫制。
- 应用内输入包括盘种菜单与“时间/地点”面板；切换盘种不会修改时间、
  地点与宫制。七政四余的时支、身宫法、年柱与月支仍按原有命令行/
  键盘方式提供，输入面板不会由时刻自动推算它们。领域层
  `four_pillars` 可由地方民用时给出四柱与节气月支，但应用尚未接入。
- 时支是独立输入，首版不在内部处理时区、夏令时或真太阳时。
- 年柱与节气月支是独立显式输入，不由 TDB/UT1 或时支自动换算；年干与
  年支必须组成合法六十甲子，命令行成对校验。页头中的“显式”即指这
  组输入；命宫支取自命盘，时支取自 `ChartRequest`。领域层四柱 API
  的输入口径与年份边界见 [SIZHU.md](SIZHU.md)。
- UTC→UT1 现由 `ut1_jd_from_civil` 按 GoodStar ΔT 年表模型提供；它不是
  IERS DUT1/EOP 的实时值，IERS EOP/DUT1 仍未实现。使用 `--utc`/`--ut1`
  时页脚显示时间来源，例如“UTC 2025-08-01 12:00:00”。
- 首版仍不接受本地时区、夏令时或真太阳时；需要输入 UTC/UT1 民用时、
  显式 JD 或保持当前 TDB/UT1，并单独给出真实时支，因此还不是“输入
  当地出生时间”的完整交互应用。
- 首版固定默认宿制（授时历）与默认计都口径（真交点）；领域库已有的
  平均交点选项尚未暴露为应用选项。身宫法默认太阴为身，可用
  `--self-palace hour` 显式切换；日落/月出两法尚未实现。

## 盘面与显示口径

- 黄经 0° 在圆盘左侧（9 点钟），黄经 90° 在下方，180° 在右侧，270° 在上方；
  黄经增加方向在屏幕上为逆时针。
- 十二宫扇区来自 `palace_start_longitudes_deg`，二十八宿按
  `mansion_start_longitudes_deg` 的实际宿界绘制边界与宿名；最外圈是
  1° 细刻度与每 5° 长刻度，都不是等分 30° 或等分宿度的装饰性布局。
- 二十八宿名放在宿界中点；窄宿与密集星曜分别使用两层、三层标签半径
  和引线避让，标签半径只影响文字位置，不改变实际度数。
- 十一曜中，有实测/可计算黄经的星曜按黄经落点。紫气没有实测黄经，
  其表格黄经显示“—”；轮盘上的位置只用于展示，按所在宿的实际起点加
  360 度制入宿度还原到黄道位置。
- 表格的“古度”是授时历入宿度（一周 365.2575 古度），不是现代 360 度制。
- 圆心只显示命宫、身宫与起限摘要；命度/身度的完整文本在左侧命身区。
  身度固定取太阴宿度，不随命宫或身宫取法改变。
- 庙旺列来自 GoodStar `dignity.json` 的六状态表，按
  垣、庙、旺、乐、喜、怒顺序连接全部匹配项；应用不设优先级。
- 星曜在轮盘上的颜色只是 UI 分组提示：日月与五星使用五行色，
  罗睺、计都以危险色显示，月孛、紫气以强调色显示；颜色不参与领域判断。
- 化曜摘要的星曜名来自 `huayao.json`，多星以“·”连接；四凶行仅按
  GoodStar `xiong` 标记显示危险色，不做吉凶加权或强弱判断。
- 神煞选表保留领域取值类型：地支值直接显示地支，天干/卦名显示
  “值 → 经过的两宫”，空值显示“—”；四煞显示授时历古度，只显示八张
  选表，不代表完整 99 表。
- 西洋盘以上升点为圆盘左侧定位，黄经增加方向在屏幕上为逆时针；星座按
  热带黄道每 30° 等分绘制，星座名取 `zodiac_sign_name`。
- 西洋宫头线来自所选宫制的 `HouseCusps`；宫号放在相邻宫头之间的前向
  黄道弧中点。上升/中天单独显示在左侧信息区；整宫制下它们不强制与
  宫头重合。
- 西洋十曜按视黄经落点；表格同时显示星座度数、宫位、顺逆与视黄经速度。
  逆行判断与速度只来自领域结果，界面不重新计算。
- 西洋主要相位用圆内 0.40R 的彩色线段连接对应十曜位置，颜色按相位类型
  区分；表格按两列列出全部相位，每条显示双方简称、相位名、实际角距与
  容许度。相位只计十曜黄经，不含上升/中天/宫头，也不判断入相/出相。
- 西洋圆盘与表格不显示七政四余的人事宫、宿度或化曜，也不增加第二个
  显示模式；所有当前盘面信息与说明均在单页常显。

## 分层

```text
app/src/view_model.*          七政四余纯值视图数据与化曜/神煞摘要；只依赖 qizheng
app/src/western_view_model.*  西洋本命盘视图数据；只依赖 qizheng
app/src/time_input.*          民用时解析、格式与 UTC/UT1 换算调用
app/src/chart_input.*         输入面板草稿校验、坐标格式与提交数据结构
app/src/interaction.*         七政四余时支/身宫法/年柱/月支键盘映射
app/src/paint.*               页面坐标缩放、文字度量与共享绘制辅助
app/src/page.*                七政四余整页坐标、信息块与手动缩放
app/src/wheel.*               七政四余圆盘多层圆环、宿名、刻度与星曜
app/src/western_page.*        西洋本命盘整页与按上升点定向的圆盘
app/src/shell.*               顶部盘种菜单、时间/地点面板与 qizheng.shell 叶子
app/src/lap_frame.*           LAP render.snapshot 的 BGRA8/artifact 提供器
app/src/lap_input.*           LAP input.inject 到窗口公开输入接口的映射
app/src/scene.*               单个自定义叶子的场景；不生成信息卡片
app/src/main.cpp              参数、libliui 窗口、事件循环、快照、LAP host 与视图装配
```

`make_chart_view_model` 组合 `build_chart`、十二宫界、二十八宿界，并在
显式 `RuleInput` 下调用 `huayao`、`shensha` 生成规则摘要；
`make_western_view_model` 调用 `western::build_chart` 并只做显示格式化。
`build_scene()` 只返回一个填满窗口的 `qizheng.shell` 叶子；
`register_shell_leaf` 注册该叶子，`draw_shell_page` 绘制顶部菜单栏、
菜单与时间/地点面板，再按 `ShellState::kind` 调用 `draw_qizheng_page` 或
`draw_western_page`。页面内容按 1640×900 基准坐标排版，页面区域变化时
由 `fit_page_viewport` 等比缩放；菜单栏与菜单在窗口逻辑像素中绘制，
不随盘面缩放。页面坐标、字号与线宽在绘制前手动换算，不经过 Canvas 的
整体变换路径。七政视图模型重建后，已注册的叶子回调读取最新视图并重绘；
菜单只修改 `ShellState` 中的盘种与开关；输入面板只保存草稿，提交时
由主程序调用 `parse_chart_input` 并重建两盘。领域计算不进入 `app/` 的
界面代码，界面也不改变领域语义。

## 验证

- `qizheng.app`（应用开启时的第 18 项 CTest）使用测试 provider，
  核对命/身摘要、起限、十一曜行、宫位/宿度/庙旺字符串、紫气空黄经与轮盘位置；
  同时核对甲子年、寅月、戌时下的十八化曜、四规则、神煞三规则、八张选表
  与四凶标记，以及癸亥年、午月下的第二组结果和非法年柱错误；
  场景断言核对单页外壳叶子 `qizheng.shell` 与 `fit_page_viewport` 的
  等比缩放（含非法尺寸处理）；再在 1620×880 视口下无头求解 Xun 场景并
  检查无诊断；
- 同一测试以测试 provider 的十曜位置构建西洋本命盘视图，核对十曜名称、
  星座度数、宫位、速度与逆行（如太阳顺 0.95°/日、水星逆 0.60°/日）、
  上升/中天非空、十二宫标签、22 条主要相位与首条“日月 合相 7.8°/7.8°”、
  地点文字与 TDB/UT1/TT 页脚；
- 同一测试核对盘种菜单：`chart_menu_items` 的两项标签与当前项选中标志、
  点击按钮打开菜单、点击“西洋占星”切换盘种并关闭菜单、`Esc` 关闭菜单
  以及点击菜单外关闭菜单；外壳叶子注册与 1620×880 求解也在同一测试中
  覆盖；
- 同一测试核对时间/地点输入：`parse_chart_input` 接受 UTC/地点/整宫制，
  空时刻保持当前时间，拒绝超范围纬度/经度、非法时刻与数值，并核对
  坐标四位格式；面板状态覆盖打开预填、字段聚焦、文本插入/退格、
  Tab/Shift+Tab、UTC/UT1 与宫制分段、应用/回车、取消、`Esc`、点击
  面板外与盘种菜单互斥；
- `qizheng.time` 核对 UTC→TT/TDB、UTC→UT1 参考值、UT1 民用时直通、闰秒
  与非法 UTC/UT1 输入；
- 同一 `qizheng.app` 测试核对 `step_hour_branch`、`toggle_self_palace_model` 与
  `apply_chart_key`：左右键改变时支并重建命宫（申→酉/未），上下键切换
  身宫法（身宫卯→辰），重复的上/下键与释放事件被忽略；
- 同一测试核对 `step_year_pillar`、`step_month_branch` 与 `apply_rule_key`：
  年柱六十甲子步进、月支十二支步进、非法年柱不变、规则键重复与释放处理；
  并核对步进后规则摘要重建（乙丑年天禄为孛；卯月月合为“—”）；
- 本机真实 Wayland 会话中运行默认与 `--self-palace hour` 两次
  `--snapshot`，在 1620×880 窗口下核对整页浅色盘面、所有信息块常显、
  身宫卯/辰、身度房 4.74 古度、起限 15 岁与页脚身法文本；
  默认捕获图见本页顶部；
- 同一会话还运行 `--year-stem gui --year-branch hai --month-branch wu`
  快照，核对规则摘要随显式年柱/月支更新；非法年柱、只给年干或只给年支
  时命令行以退出码 2 拒绝；
- 同一会话运行 `--utc "2000-01-01T12:00:00"` 与
  `--ut1 "2025-08-01T12:00:00"` 快照，页脚分别显示 UTC/UT1 来源；
  非法日期、`--utc` 与 `--jd-tdb` 混用、`--utc` 与 `--ut1` 并用均以
  退出码 2 拒绝；`qizheng.app` 还核对民用时解析、闰秒、格式化与 UTC/UT1
  解析结果；
- 本机真实 Wayland 会话中使用 `--snapshot` 重拍默认七政与西洋本命盘
  （2025-08-01 12:00 UTC、北京、Placidus），并用常驻 LAP 会话打开盘种
  菜单与输入面板后抓帧；默认七政、菜单展开、西洋与输入面板图见本页顶部。
  菜单展开图用于布局验收，按钮打开、菜单项点击与关闭状态由无头测试核对；
  未在自动化真实窗口中注入方向键或规则键，键盘映射、视图重建与测试
  断言由测试 provider 核对；
- 同一会话以 `--chart-kind western --latitude 70 --longitude 20` 生成快照，
  验证 Placidus 在极区不可用时应用不退出、西洋页显示不可用说明；
  非法纬度 `90` 由命令行以退出码 2 拒绝；
- 本机真实 Wayland 会话中用 `../libliui/scripts/lap probe` 验证 LAP 握手、
  `describe`、`observe.snapshot`、`render.snapshot` 与窗口帧捕获；
  用常驻 LAP 会话验证 `act` 打开盘种菜单并选中“西洋占星”、
  `command chart.set_kind` 切回七政四余、`input.inject` 的 pointer 按下
  打开菜单、key `Escape` 关闭菜单；状态节点与语义对象同步更新；
  还通过 `act`/`input.inject` 打开并编辑时间/地点面板（时刻、经纬度、
  UTC/UT1、整宫制）、应用后检查七政与西洋重新构建、切换盘种，核对
  `state.input_*`、时间/地点已提交状态与页脚；非法纬度显示错误并保持
  面板打开，取消、`Esc` 与点击面板外均关闭。`render.snapshot` 按协议
  返回最近缓存帧，动作后的截图在需要时连续抓取并比较 `frame_generation`；
- 应用构建通过 `-Wall -Wextra -Wpedantic`，零警告；
- 领域 `qizheng.four_pillars` 核对 1893-12-26 辰时、2025 立春/惊蛰的
  年/月柱切换与中气不换月、以独立 JDN 公式核对的 60 天日柱/时柱、
  两种晚子时规则、非法输入和年份边界；详见 [SIZHU.md](SIZHU.md)；
- 默认构建为 18/18 测试通过（含 `qizheng.limit`、`qizheng.ganzhi`、
  `qizheng.four_pillars`、`qizheng.huayao`、`qizheng.shensha`、
  `qizheng.dignity`、`qizheng.helper`、`qizheng.western`）；开启应用后为
  19/19。

PNG 快照是人工验收材料，不是自动 CTest 的像素基准。

## 尚未完成

- 时支直接选择与日/时步进、圆盘指针交互（顶部盘种菜单和时间/地点
  面板已支持指针交互）；
- IERS EOP/DUT1、时区/夏令时与真太阳时；UTC→UT1 目前只有 ΔT 年表模型；
- 日落/月出两种身宫法及其观测地点、升落时刻输入；
- 大限时间轴/行限、星格等规则及其界面；化曜与神煞已有领域 API 与整页
  摘要，但尚无应用内年柱/月支直接输入/选择器（已有 `[`/`]`、`,`/`.`
  键盘步进）、完整化曜 24 表与神煞 99 表面板、`Chart` 接入，恩难详情
  面板也尚未接入；
- 应用内本地民用时输入与四柱/节气月展示；领域 `four_pillars` 已实现，
  但应用尚未接入，年柱/月支/时支仍为显式输入；
- 应用摘要尚未显示卦气（需要显式昼夜与太阳/太阴宫输入）；
- 应用安装、桌面入口、发行包与独立应用仓库；
- 西洋返照、流年、推运、太阳弧角、关系、组合、比较等盘种；
- 页面重排式响应式布局（当前只做整页等比缩放，不重排）；窗口最小
  1280×720，按现代高分辨率屏幕设计，不面向旧式小屏重排；
- 紫气以外的其他历史四余口径选择；
- 应用级 CI 和自动视觉回归。

## 依赖与许可

- [libliui](https://github.com/wrz1911/libliui)：MIT，外部依赖，仅在
  开启 `QIZHENG_BUILD_APP` 时链接；本仓库不复制其源码；
- libpng：PNG Reference Library License v2；仅用于应用窗口快照导出，
  许可文本见 [`licenses/libpng.txt`](../licenses/libpng.txt)；
- `nlohmann_json` 3.12：MIT；仅用于应用的 LAP JSON 解析/输出，许可文本见
  [`licenses/nlohmann_json-MIT.txt`](../licenses/nlohmann_json-MIT.txt)；
- `xkbcommon` 1.13：MIT 系列许可；仅用于应用的 LAP 键盘注入，许可文本见
  [`licenses/xkbcommon.txt`](../licenses/xkbcommon.txt)；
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
