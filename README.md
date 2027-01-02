# qizheng

七政四余（果老星宗）的现代化 C++26 实现工程。目标是以公开天文数据、
独立星表与有出处的传统数表重建排盘链路，**不依赖 Swiss Ephemeris，不移植
Moira/Java，不把 GPL 代码或整表带入 MIT 工程**。

> **Gitee 代码镜像**：本项目的 Gitee 同名仓库 [wrz1911/qizheng](https://gitee.com/wrz1911/qizheng) 仅为**纯代码镜像与托管备份**，代码自动同步自 [GitHub 主仓](https://github.com/wrz1911/qizheng)，以 GitHub 为准。Gitee 侧**不支持 Pull Request（不合并代码）**；Issues 与 Wiki 可照常使用，维护者会定期查看，但**所有问题处理与代码修改均在 GitHub 主仓进行**，完成后自动同步回本镜像仓库。

> 当前状态（2026-12-26）：已完成最小 `Qizheng::Core` 骨架、
> `Qizheng::Ephemeris` 的 JPL DE SPK 读取器、地心视黄经归算、月球交点/
> 远地点，以及 UTC/UT1 到 TT/TDB、UTC 经 ΔT 年表到 UT1 的时间尺度层
> （实现与 ΔT 数据由 tyme4cpp 1.3.0 提供）；
> 已导入 GoodStar
> `qizheng-data` 的授时历宿度、二十八宿距星、量天尺、起法
> （`methods.json`）、庙旺表（`dignity.json`）、恩难表
> （`life-helpers.json`）、大限年数表（`limits.json`）、化曜表
> （`huayao.json`）、神煞表（`shensha.json`）与星格（`styles.json`），
> 并实现授时历黄道宿度、距星真赤道位置、十二宫过宫、命宫与命度、
> 身宫与身度、命身宫度摘要（宫支阴阳、命主/身主与度主；应用语义视图与只读 LAP 状态见 ADR-0439）、庙旺查表与独立升殿（应用语义视图与只读 LAP 状态见 ADR-0441）、恩难查表、五行生克与命宫恩用仇难（应用语义视图与只读 LAP 状态见 ADR-0440）、大限起岁、宫段年数与十二段虚岁区间、
> 化曜查表与六十甲子纳音、神煞查表与七条规则（六条在 `shensha`，卦气由独立
> `guaqi` 计算；含干神起止宿度落宫）、当前 144 条命名星格规则与
> 244 个参数化星格展开（日月拱夹宫、日月拱夹星主、日月拱夹神煞、命主/身主入宫、财田官福妻嗣宫主守入宫、失躔垣/星殿垣、命身临神煞）、紫气推算、
> 十二人事宫，以及十一曜与命身的最小排盘对象。
> 仓库内可选 `app/` 现有七政四余、西洋占星、太阳返照、太阴返照、流年、推运、组合盘、关系盘、太阳弧角与比较盘十个盘种，顶部用 libliui
> `MenuButton`/`Menu` 的“盘种”菜单切换，每个盘种仍是单一整页浅色盘面。
> 七政四余页圆环居中，命身/图例/神煞规则/星格/卦气/说明与十一曜/年干化曜/其余化曜/规则/快捷键
> 常显；左栏命身块下方常显今日公历、农历日期与当前虚岁（如“今日 2026-12-26 · 农历丙午年十一月十八 · 虚岁 2”，取本机本地日期），中心提示在未选中当前虚岁流年时另附当前年柱、农历月日、当前虚岁与童限/小限/月限/飞限，显示真实星历命盘、起限、二十八宿带宿名/度主双行与内外缘 1°/5° 刻度、命度/身度与星曜表宿度主、十二宫大限起岁环与虚岁年格、未选流年时按当前虚岁、选流年时按所选虚岁高亮当前大限宫段与年格、流年虚岁下的童限宫、小限宫、月限宫（仅当前虚岁）、飞限宫与流年神煞环（驾前十二、驾后七、补全年支十九、年干/甲子六项；共 44 标签，覆盖 36 个年支落宫类）、星格吉/忌/未分着色、
> 十一曜表、完整化曜、宫支“宫主+卦+宫支”标注与内圈十二星座环、盘圈神煞环（99 表、十二长生、空亡/孤虚按落宫）与星格外环（命中名）、六条神煞规则、按吉/忌/未分分组的星格摘要、显式年柱/月支下的卦气，支持方向键切换时支与身宫法、点击七政/西洋星曜圆点或七政/西洋星名标签（含比较盘两列）查看宫位/宿度/黄经或星座度数提示、点击西洋星座带或宫位环（含比较盘两列）查看星座/宫支/宫主/卦与宫头、点击西洋升/顶标记查看上升/中天度数（比较盘带第一盘/第二盘前缀）、点击西洋/比较盘中心查看中心摘要（比较盘带第一盘/第二盘前缀）、点击西洋/比较盘相位线查看相位表文本、比较盘两列盘内相位文本表、点击七政星格外环查看吉忌与规则摘要、点击七政神煞环查看神煞名/宫支/表类或十二长生与空亡/孤虚、点击流年神煞环查看流年神煞名/宫支/表类、点击大限起岁环查看宫名、起止虚岁与公历年份、点击大限年格查看行限宿度起止与公历年份、年柱、童限、小限与飞限、点击二十八宿带查看宿名/度主/宿界、点击十二宫环查看宫支/宫主/卦或星座与宫位对应、点击中心查看命宫/身宫/起限与流年信息（流年时含童限、小限与飞限），并显示 UT1 民用日期与农历日期；可在时间/地点面板直接填写、用下拉菜单选择或步进显式年柱/月支/时支、点流年虚岁右侧“当前”按当前年份填入虚岁草稿（仍需应用）、用滚轮步进星盘或四柱时刻（时；Shift 日）、
> `[`/`]` 与 `,`/`.` 步进年柱/月支，并可用 `--utc`/`--ut1` 输入单个民用时刻。
> 顶部“时间/地点”面板另提供“四柱用时”（北京时间口径）：填写后由该时刻
> 驱动七政年/月/时柱并在页头显示完整四柱，留空时沿用显式柱与快捷键。
> 西洋本命盘页显示按上升点定向的圆盘、十曜、十二宫宫头与宫名
> （命宫、财帛、兄弟……）、圆盘的卦＋宫支＋宫主行、盘内的升/顶标记、主盘福点、全部主要相位与
> 说明；时间、地点和宫制可通过顶部“时间/地点”面板或启动参数
> `--utc`/`--ut1`、`--latitude`/`--longitude`、`--house-system` 输入。
> 太阳/太阴返照页复用本命盘布局，由面板“返照目标时刻”指定目标（留空取
> 下一返照），显示本命、返照、目标 UT1 时间与相差天数。流年页以本命盘为
> 参照系画内圈本命、外圈流年双轮与流年→本命相位；左表并列本命/流年宫头，
> 流年块含自身上升/中天，右侧流年十曜并列本命/流年宫位，相位表含跨盘与
> 流年自身相位；流年、推运与太阳弧共用面板“目标时刻”字段（现为第十个文本字段），
> 留空取星盘时刻。推运页画内圈本命、外圈推运双轮与推运自身/推运→本命
> 相位，宫头/角度仍按推运时刻与地点重算，显示本命/目标/推运 UT1 与年龄。
> 太阳弧角页画内圈本命、外圈方向十曜双轮与方向→本命相位，宫位取本命盘，
> 显示太阳弧、年龄与推进 UT1。
> 组合盘页把两盘对应星体/宫头取中点，显示组合十曜
> （速度“—”）、组合相位与两盘 UT1/地点；顶部“第二盘”按钮打开独立面板，
> 可填写第二盘时刻/坐标（留空沿用第一盘，清空恢复沿用），也支持
> `--partner-utc`/`--partner-jd-*`/`--partner-latitude`/`--partner-longitude`
> 启动选项。顶部“参考地点”面板可为组合盘选择中点或参考地点宫头法并
> 填写独立第三地点。关系盘页以双轮显示两盘，中心画跨盘相位，右侧列出
> 双方互落对方宫位与跨盘相位。
> 顶部“相位筛选”按合冲刑/六合拱与单星体筛选跨盘相位表与中心连线。
> 详见 [docs/APP.md](docs/APP.md)。
> 应用可用 `--agency SOCKET` 接入 libliui LAP 调试接口：World 观察、
> 语义动作/命令、真实输入注入与窗口帧捕获；详见 [docs/LAP.md](docs/LAP.md)。
> 四柱/节气月领域历法层已实现：可把地方民用时换算为年/月/日/时柱（年柱
> 以立春、月柱以十二节为界，晚子时可选口径）；应用已通过“四柱用时”
> 接入该层。见 [docs/SIZHU.md](docs/SIZHU.md)。
> 西洋占星共享基础与本命盘领域已实现：地理坐标、IAU 2006 恒星时、
> 上升/中天、二十四种宫制（Placidus、整宫制、Porphyry、Equal、Alcabitius、
> Campanus、Regiomontanus、Koch、Equal(MC)、Morinus、Topocentric、Vehlow、Meridian、
> Pullen SD、Pullen SR、Sripati、Krusinski、Savard-A、Carter Poli-Equatorial、APC、Natural Gradient、Horizontal、Sunshine（Treindl）、Sunshine（Makransky）、
> 高奎林 36 扇区（Gauquelin sectors，边界、归属、正区/中性区分区与盘级统计领域 API；应用高奎林 36 扇区视图与只读 LAP 语义状态见 ADR-0347）；
> 应用选择器暂仍提供 Placidus/整宫制）、
> 十曜位置/速度/逆行、星座、主相位与可选的六种次相位、
> 星体容许度与入相/出相分析领域 API（未接入盘面；应用星体容许度与入相/出相视图与只读 LAP 语义状态见 ADR-0403；宫头之间入相/出相领域 API 见 ADR-0453；应用宫头之间入相/出相视图与只读 LAP 状态见 ADR-0454）、
> 月球交点/平莉莉丝独立虚点 API（未接入盘面；应用交点与平/真莉莉丝视图与只读 LAP 语义状态见 ADR-0348）、
> 七赫尔墨斯点独立领域 API（应用七赫尔墨斯点与自定义阿拉伯点语义视图及只读 LAP 语义状态见 ADR-0438）、
> 自定义阿拉伯点（Lot）公式领域 API（应用七赫尔墨斯点与自定义阿拉伯点语义视图及只读 LAP 语义状态见 ADR-0438）、
> 独立中点表领域 API（未接入盘面）、
> 含七赫尔墨斯点的扩展中点表领域 API（未接入盘面）、
> 扩展中点相位领域 API（未接入盘面）、
> 中点与中点相位领域 API（未接入盘面）、
> 扩展中点与中点相位领域 API（未接入盘面）、
> 中点间 opposite 极点选项领域 API（未接入盘面）、
> 扩展 90°盘与中点树领域 API（未接入盘面）、
> 扩展 45°/22.5°折叠盘领域 API（未接入盘面）、
> 中点相位（含对点独立选项）领域 API（未接入盘面）、
> 90°盘与中点树领域 API（未接入盘面）、
> 45°/22.5°折叠盘与中点树领域 API（未接入盘面）、
> 占星地理线领域 API（未接入盘面；应用 ACG 视图与只读 LAP 语义状态见 ADR-0329）、
> 地理线地点最近距离领域 API（未接入盘面）、
> 地理线本地成角时间窗领域 API（未接入盘面；应用视图与只读 LAP 语义状态见 ADR-0335）、
> 地图投影（等距圆柱/墨卡托）领域 API（未接入盘面；应用视图与只读 LAP 语义状态见 ADR-0334）、
> 地方空间线领域 API（未接入盘面；应用地方空间线视图与只读 LAP 语义状态见 ADR-0331）、
> Parans（同时成角）领域 API（未接入盘面；应用 Parans 视图与只读 LAP 语义状态见 ADR-0332）、
> Parans 纬度带（与经度无关）领域 API（未接入盘面；应用视图与只读 LAP 语义状态见 ADR-0333）、
> Parans 纬度带出生地筛选领域 API（未接入盘面；应用视图与只读 LAP 语义状态见 ADR-0333）、
> 辅助点（宿命点/反宿命点/东升点/西降点）领域 API（未接入盘面；应用辅助点视图与只读 LAP 语义状态见 ADR-0349）、
> 恒星黄道 ayanamsa（Fagan/Bradley、Lahiri、Krishnamurti（ADR-0467）、Raman（ADR-0470）、Yukteshwar（ADR-0473）、Usha/Shashi（ADR-0481）、De Luce（ADR-0486）、Hipparchos（ADR-0489）、Sassanian（ADR-0494）、Babylonian/Britton（ADR-0501）、Vettius Valens（ADR-0502）、Suryasiddhanta、Suryasiddhanta, mean Sun、Aryabhata、Aryabhata, mean Sun、SS Revati、SS Citra（ADR-0503）、Babylonian/Kugler 1/2/3、Babylonian/Huber、Babylonian/Eta Piscium、Babylonian/Aldebaran = 15 Tau（ADR-0504）、J2000、J1900、B1950、Aryabhata 522、Lahiri 1940、Lahiri VP285、Krishnamurti-Senthilathiban、Lahiri ICRC、Skydram (Mardyks)、Galactic Equator (Fiorenza)（ADR-0506）、ADR-0430 自定义锚点（ADR-0451 已接入 ChartOptions）、ADR-0442 Spica 定义动态 ayanamsa、ADR-0448 通用恒星定义与 ADR-0507/ADR-0508/ADR-0509/ADR-0510/ADR-0511 覆盖 Swiss 公开表 0–46 号 47 个预定义体系：静态 35 个（含 Djwhal Khul、J.N. Bhasin）与命名动态 12 个（True Citra、True Mula、True Revati、True Pushya、True Sheoran、银心 0 Sag/0 Cap/Gil Brand/Dhruva 与银道面 IAU 1958/2010 银极/Ardra））领域 API（未接入盘面；应用恒星黄道视图与只读 LAP 语义状态见 ADR-0406；Spica 定义视图与只读 LAP 状态见 ADR-0443；通用恒星定义参数化应用视图见 ADR-0449、启动选项与只读 LAP 状态见 ADR-0450；自定义锚点应用视图与只读 LAP 状态见 ADR-0452）、
> Chart 恒星黄道化领域 API（未接入盘面）、
> 恒星黄道 ChartOptions/build_chart 选项领域 API（未接入盘面）、
> 太阳附近状态（日核/焦伤/光束下/无）领域 API（未接入盘面）、
> 月空亡（传统/现代范围、Lilly 容许度/分离/半容许度变体）领域 API（未接入盘面）、
> 喜乐宫与昼夜宗派领域 API（未接入盘面）、
> 宗派半球与 hayz 领域 API（未接入盘面）、
> 行星黄经相位（oriental/occidental）领域 API（未接入盘面）、
> 偶然尊贵基础评分与扩展领域 API（未接入盘面）、
> 尊贵合计（必然/互容/偶然）领域 API（未接入盘面）、
> 任意度数、中天与宫头宫神星领域 API（未接入盘面）、
> 偶然尊贵星历扩展（节点与固定恒星）领域 API（未接入盘面）、
> 星历层尊贵合计（必然/互容/星历偶然）领域 API（未接入盘面）、
> 真莉莉丝与平/真近地点领域 API（未接入盘面；应用交点与平/真莉莉丝视图与只读 LAP 语义状态见 ADR-0348）、
> 主限（十曜至四角点，in-mundo 与 in-zodiaco；黄道平行/反平行；十曜至十二宫头；Placidian rapt parallel；Placidian mundane parallel；Placidian mundane contra-parallel；十曜至七赫尔墨斯点；十曜至四辅助点；十曜至映点与对映点；十曜至十二宫头映点与对映点；十曜至六月球虚点；十曜至六十固定恒星；十曜至本命中点；十曜至扩展中点（含七赫尔墨斯点 171 对））领域 API（未接入盘面；应用主限方向汇总与 LAP 语义状态见 ADR-0319/ADR-0327/ADR-0416/ADR-0427/ADR-0434；时间键具名枚举与选项工厂见 ADR-0455（Ptolemy/Naibod；Cardan 键见 ADR-0456）；应用主限四角方向年数视图与只读 LAP 状态见 ADR-0457；固定恒星至四角点见 ADR-0458（应用视图与只读 LAP 状态见 ADR-0459）；固定恒星之间见 ADR-0460（应用视图与只读 LAP 状态见 ADR-0461）；固定恒星至十二宫头见 ADR-0462（应用视图与只读 LAP 状态见 ADR-0463）；固定恒星至七赫尔墨斯点见 ADR-0464（应用视图与只读 LAP 状态见 ADR-0465）；固定恒星至四辅助点见 ADR-0468（应用视图与只读 LAP 状态见 ADR-0469））、
> 主限行星至行星（Placidus 比例半日弧）领域 API（未接入盘面）、
> 相位格局（含摇篮、大六合、六合链等变体，及可选大五分相、五分相三角、七分相三角、可选 Huber 格局族、含上升/中天的 12 点角点参与、含虚点的 16 点参与、含十二宫头的 22 点参与、含七赫尔墨斯点的 17 点参与、含四辅助点的 14 点参与）领域 API（未接入盘面）、
> 应用相位格局视图模型与只读 LAP 语义状态（不改变视觉；宫头参与格局语义视图与 LAP 见 ADR-0436；七赫尔墨斯点参与格局语义视图与 LAP 见 ADR-0445；四辅助点参与格局语义视图与 LAP 见 ADR-0447）、
> 太阳出没与行星时领域 API（位于星历目标，未接入盘面；应用太阳出没与 24 行星时视图及只读 LAP 语义状态见 ADR-0336）、
> 月相时刻领域 API（未接入盘面；应用视图与只读 LAP 语义状态见 ADR-0337）、
> 月相照明领域 API（ADR-0409：相位角、照亮比例与日月距离；应用视图与只读 LAP 语义状态见 ADR-0410）、
> 月食几何领域 API（ADR-0411：月食状态、最大食搜索与食分；应用视图与只读 LAP 语义状态见 ADR-0412）、
> 月食地影模型选项（ADR-0422：Geometric/Danjon/Chauvenet，默认 Geometric；作用于状态、搜索、接触时刻与可见性；应用 Danjon 只读对照见 ADR-0425）、
> 月食接触时刻领域 API（ADR-0413：P1/U1/U2/U3/U4/P4；应用视图与只读 LAP 语义状态见 ADR-0414）、
> 日食几何领域 API（ADR-0417：状态、最大食搜索、类型与 gamma；应用视图与只读 LAP 语义状态见 ADR-0418）、
> 日食全局接触时刻领域 API（ADR-0423：P1/U1/U4/P4；应用视图与只读 LAP 语义状态见 ADR-0424）、
> 月食地点可见性领域 API（ADR-0419：最大食高度、月球升落阈值与地平线可见性，位于星历目标；应用视图与只读 LAP 语义状态见 ADR-0421）、
> 日食本地见食领域 API（ADR-0420：本地最大食、类型、食分、遮掩率、太阳高度与 C1–C4，位于星历目标；应用视图与只读 LAP 语义状态见 ADR-0421）、
> 星体升落与中天领域 API（位于星历目标，未接入盘面；应用视图与只读 LAP 语义状态见 ADR-0338）、
> 重置盘领域 API（未接入盘面；应用重置盘视图与只读 LAP 语义状态见 ADR-0402）、
> 戴维森时空盘领域 API（位于星历目标，未接入盘面）、
> 马盘领域 API（位于星历目标，未接入盘面）、
> 三限推运 T I/T II/minor 时间键与 T I/T II 相位范围搜索领域 API（未接入盘面；应用三限 T I 与 T II/minor 视图与只读 LAP 语义状态见 ADR-0311、ADR-0407）、
> 次限/三限/T II 推运盘构建领域 API（位于星历目标；三限 T I 与 T II/minor 已接入应用视图模型与 LAP 语义状态，未改变视觉；见 ADR-0311、ADR-0407）、
> 法达主/子周期（含显式 AB 比例子周期）领域 API（未接入盘面）、
> 法达节点主周期细分（经典七等分与 AB 比例法）领域 API（未接入盘面）、
> 法达第三层细分（L1..L3，Equal 七等分 / AB 九位比例）领域 API（未接入盘面）、
> 法达深层细分（L1..L6，Equal 七等分 / AB 九位比例，第五、六层见 `deeper_subperiods`）领域 API（未接入盘面）、
> 应用法达视图模型与只读 LAP 语义状态（含第三至第六层，不改变视觉）、
> 小限年度/月度/日度/时度（十二/十三等分）、太阳返照年/30°月/等分十二月/十三月、固定月长（28 天）小限、固定日长（一日一宫）小限与中世纪连续度数小限（ADR-0432 命名起点：上升/中天/福点/精神点/太阳/月亮）领域 API（未接入盘面）、
> 应用中世纪小限视图模型与只读 LAP 语义状态（不改变视觉）、
> 应用小限视图模型与只读 LAP 语义状态（不改变视觉）、
> 中世纪小限精确相位搜索领域 API（未接入盘面）、
> 中世纪小限整盘旋转点列表领域 API（未接入盘面）、
> 中世纪小限上升/中天精确相位搜索领域 API（未接入盘面）、
> 中世纪小限福点/精神点精确相位搜索领域 API（未接入盘面）、
> 中世纪小限七赫尔墨斯点精确相位搜索领域 API（未接入盘面）、
> 黄道释放 L1..L4、自动起运、角宫分级与任意黄经起运领域 API（未接入盘面）、
> 应用黄道释放视图模型与只读 LAP 语义状态（不改变视觉）、
> 希腊十年 L1..L4（含起算规则推导、显式起算主星、受克改用另一光体与 L3/L4 的 129 天周期细分，及 ADR-0431 的 L1/L2 日周期变体）领域 API（未接入盘面）、
> 应用希腊十年视图模型与只读 LAP 语义状态（不改变视觉）、
> 古典尊贵领域 API（未接入盘面；应用太阳附近状态视图与只读 LAP 语义状态见 ADR-0352；应用月空亡视图与只读 LAP 语义状态见 ADR-0353；应用十二宫宫头宫神星视图与只读 LAP 语义状态见 ADR-0354；应用行星喜乐宫视图与只读 LAP 语义状态见 ADR-0355；应用古典行星必然尊贵评分视图与只读 LAP 语义状态见 ADR-0356；应用古典行星定位星链视图与只读 LAP 语义状态见 ADR-0357；应用古典行星光线传递与收集视图与只读 LAP 语义状态见 ADR-0358；应用行星宗派半球与 hayz 视图与只读 LAP 语义状态见 ADR-0359；应用行星黄经相位（东出/西入）视图与只读 LAP 语义状态见 ADR-0360；应用古典行星偶然尊贵评分视图与只读 LAP 语义状态见 ADR-0361；应用古典行星尊贵合计视图与只读 LAP 语义状态见 ADR-0362；应用古典行星夹宫与吉星围合视图与只读 LAP 语义状态见 ADR-0363；应用古典行星光线围攻视图与只读 LAP 语义状态见 ADR-0364；应用 al-Biruni 围合视图与只读 LAP 语义状态见 ADR-0365；应用 al-Biruni 光线围困视图与只读 LAP 语义状态见 ADR-0366；应用围困干预视图与只读 LAP 语义状态见 ADR-0367；应用遏制视图与只读 LAP 语义状态见 ADR-0368；应用围攻虐待视图与只读 LAP 语义状态见 ADR-0369；应用映点与对映点位置视图与只读 LAP 语义状态见 ADR-0370；应用映点直接接触视图与只读 LAP 语义状态见 ADR-0371；应用赤纬位置视图与只读 LAP 语义状态见 ADR-0372；应用赤纬平行/反平行视图与只读 LAP 语义状态见 ADR-0373；应用宫头映点与对映点视图与只读 LAP 语义状态见 ADR-0374；应用宫头赤纬位置视图与只读 LAP 语义状态见 ADR-0375；应用宫头赤纬相位视图与只读 LAP 语义状态见 ADR-0376；应用映点/对映点相位视图与只读 LAP 语义状态见 ADR-0377；应用宫头映点/对映点相位视图与只读 LAP 语义状态见 ADR-0378；应用古典特殊度数视图与只读 LAP 语义状态见 ADR-0379；应用任意度数（以本命上升接入）与中天宫神星视图与只读 LAP 语义状态见 ADR-0380；应用星历层尊贵合计视图与只读 LAP 语义状态见 ADR-0381；应用星历层偶然尊贵扩展视图与只读 LAP 语义状态见 ADR-0382；应用中世纪小限整盘旋转点视图与只读 LAP 语义状态见 ADR-0383；应用中世纪小限上升/中天精确相位搜索视图与只读 LAP 语义状态见 ADR-0384；应用中世纪小限行星目标精确相位搜索视图与只读 LAP 语义状态见 ADR-0385；应用中世纪小限福点/精神点精确相位搜索视图与只读 LAP 语义状态见 ADR-0386；应用中世纪小限七赫尔墨斯点精确相位搜索视图与只读 LAP 语义状态见 ADR-0387；应用龙首盘视图与只读 LAP 语义状态见 ADR-0388；应用泛音盘视图与只读 LAP 语义状态见 ADR-0389；应用中点表视图与只读 LAP 语义状态见 ADR-0390；应用中点相位视图与只读 LAP 语义状态见 ADR-0391；应用扩展中点表视图与只读 LAP 语义状态见 ADR-0392；应用扩展中点相位视图与只读 LAP 语义状态见 ADR-0393；应用中点与中点相位视图与只读 LAP 语义状态见 ADR-0394；应用扩展中点与中点相位视图与只读 LAP 语义状态见 ADR-0395；应用 90°盘与中点树视图与只读 LAP 语义状态见 ADR-0396；应用 45°/22.5°折叠盘视图与只读 LAP 语义状态见 ADR-0397；应用扩展 90°盘与中点树视图与只读 LAP 语义状态见 ADR-0398；应用扩展 45°/22.5°折叠盘视图与只读 LAP 语义状态见 ADR-0399；应用戴维森时空盘视图与只读 LAP 语义状态见 ADR-0400；应用马盘视图与只读 LAP 语义状态见 ADR-0401）、
> 接纳领域 API（未接入盘面；应用古典行星接纳视图与只读 LAP 语义状态见 ADR-0351）、
> 定位星链领域 API（未接入盘面）、
> 光线传递与收集领域 API（未接入盘面）、
> 夹宫/身体围攻领域 API（未接入盘面）、
> 古典特殊度数领域 API（未接入盘面）、
> 光线围攻领域 API（未接入盘面）、
> 吉星围合领域 API（未接入盘面）、
> al-Biruni 围合领域 API（未接入盘面）、
> al-Biruni 光线围困领域 API（未接入盘面）、
> 围困干预领域 API（未接入盘面）、
> 遏制领域 API（未接入盘面）、
> 围攻虐待领域 API（未接入盘面）、
> 固定恒星目录、视位置（含太阳引力偏折）、盘点/恒星之间黄经相位与合相接触、盘点与恒星之间赤纬平行/反平行、黄纬平行/反平行（盘点与恒星之间、恒星之间）、每日升落/中天、偕日升/偕日没、偕日合、恒星—十曜、上升/中天、十二宫宫头及恒星之间入相/出相领域 API（位于星历目标，未接入盘面；应用固定恒星视位置视图、黄经相位视图、入相/出相视图、合相接触视图、上升/中天入相/出相视图、恒星之间入相/出相视图、宫头入相/出相视图、每日升落与中天视图、偕日升/偕日没视图、偕日合视图与只读 LAP 语义状态见 ADR-0330/ADR-0341/ADR-0342/ADR-0343/ADR-0344/ADR-0345/ADR-0346/ADR-0339/ADR-0350/ADR-0340；应用固定恒星赤纬/黄纬平行反平行视图与只读 LAP 语义状态见 ADR-0404）、
> 龙首盘与泛音盘领域 API（未接入盘面）、
> 尊贵评分与宫神星领域 API（未接入盘面）、
> 映点与赤纬（含宫头映点与相位）领域 API（未接入盘面）、
> 本地真太阳时、平太阳时、均时差（应用视图与只读 LAP 语义状态见 ADR-0405）、显式时区规则与 IANA TZif 时区换算领域 API（未接入界面或 LAP）、
> 落宫；盘种菜单、西洋本命盘单页、应用内时间/地点输入、太阳/太阴返照
> 与流年双轮页、流年页顶部“流年搜索”日期范围面板（单星体、精确
> 相位、分页结果）、次限推运时间键与推运双轮页、次限推运相位范围搜索
> 领域与推运搜索面板已实现；太阳弧相位范围搜索领域与太阳弧搜索面板已实现；
> 关系盘（合盘）与
> 组合中点盘领域已实现（单轮组合盘页与双轮关系盘页已接入，第二盘支持
> 面板输入）；比较盘页左右并排两张独立本命轮盘，各自显示宫位、星体、
> 盘内相位与盘内相位文本表；其余西洋进阶盘种待后续，范围与顺序见
> [ADR-0016](docs/adr/0016-western-astrology-and-chart-menu.md)。
> 七政四余其余领域算法与其余传统数表尚未实现或导入。
> 决策见
> [ADR-0001](docs/adr/0001-license-ephemeris-data.md)。

## 定位

`qizheng` 是领域库，不是 GUI 框架。它负责：

- 七政与四余的星曜位置输入、命宫/命度、身宫/身度、命身宫度与主星摘要、五行生克与命宫恩用仇难、十二宫、二十八宿；
- 庙旺与升殿、恩难仇用、化曜、神煞、星格、大限与其他七政四余规则；
- 纯值、显式选项、可追溯数据来源的排盘结果；
- 可选的 JPL DE 星历后端。

界面与交互由应用层承担，使用 [libliui](https://github.com/wrz1911/libliui)。
当前应用首版是仓库内可选的 `app/` 目录（`QIZHENG_BUILD_APP`，默认关闭）；
领域库、`Qizheng::Full` 与默认构建不依赖 libliui、Qt 或其他 UI 框架。
应用边界见 [ADR-0004](docs/adr/0004-optional-app-libliui.md)。

## 依赖与数据关系

```text
应用（app/，可选；基于 libliui）
  ├── libliui
  └── qizheng
        ├── tyme4cpp                通用历法、时间与干支
        └── qizheng_ephemeris       仓库内可选星历模块（JPL DE）
```

星历先放在本仓库内，作为 `qizheng` 的可选依赖模块，不单独建设
`libephemeris` 仓库；等出现第二个消费者再决定是否拆出。

领域数据采用 GoodStar `qizheng-data`（CC BY 4.0）；当前已导入
授时历宿度、二十八宿距星、量天尺与起法，其余数表待导入。ΔT 年表由
tyme4cpp 1.3.0 提供（署名 GoodStar）。数据许可与修改记录见
[docs/GOODSTAR-DATA.md](docs/GOODSTAR-DATA.md) 与 tyme4cpp 的
`NOTICE.md`、`docs/TIME-SCALES.md`。

## 当前阶段

- [x] 仓库、许可证与架构决策落盘；
- [x] 最小可编译的 `Qizheng::Core` 目标与烟雾测试；
- [x] JPL DE SPK Type 2 读取器、`EphemerisProvider` 与
  `Qizheng::Ephemeris` 目标（用 `de440s` 与独立参考值验证）；
- [x] 地心视黄经归算（TDB 输入）：光行时、周年光行差、太阳引力偏折、
  IAU 2006 岁差、IAU 2000B 章动与黄道坐标转换；
- [x] 民用时/UTC 到 TT/TDB、UTC 到 UT1 的时间尺度（UTC 闰秒、UT1 的 ΔT、
  TDB−TT 级数与民用历法校验；实现与数据由 tyme4cpp 1.3.0 的 `tyme::time`
  提供）；
- [x] 显式时区/夏令时规则的本地 ↔ UTC 民用时换算：新增 `MonthWeekday`、`LocalTimeRule`、`LocalTimeAmbiguity`、`LocalTimeGap`、`LocalTimeOptions`、`LocalTimeConversion`、`local_time_to_utc` 与 `utc_to_local_time`（`qizheng/local_time.hpp`）；标准/夏令时偏移（分钟，[-720,840]）与每年重复的月周星期几切换规则；重复本地时按 Reject/Earlier/Later 消歧，缺失本地时按 Reject/ShiftForward 处理；不内置时区数据库、历史变更、闰秒、城市库或页面；实现已下沉到 tyme4cpp 1.4.0 的 `tyme::time`（`tyme/time/local_time.h`），本仓库只保留公共头与转换适配层；见 [ADR-0277](docs/adr/0277-local-time-rule-conversion.md)；
- [x] IANA TZif 时区数据适配：新增 `IanaTimeConversion` 与 `IanaTimeZone`（`load`/`utc_to_local`/`local_to_utc`，`qizheng/iana_time.hpp`）；按调用方提供的 TZif v1–v4 文件（如系统 `/usr/share/zoneinfo/...`）做本地 ↔ UTC 民用时换算，偏移为秒（保留历史 LMT 秒级偏移），重复/缺失沿用 `LocalTimeOptions`；不内置时区数据、不缓存文件、不暴露 tyme 类型；解析与换算位于 tyme4cpp 1.5.0 的 `tyme::time`（`tyme/time/tzif.h`）；不修改 `Chart`、既有 `local_time` API、界面或 LAP；见 [ADR-0295](docs/adr/0295-qizheng-iana-tzif-time-zone-adapter.md)；
- [x] 地球定向与恒星时下沉 tyme4cpp 1.6.0：tyme4cpp 新增 `tyme/time/sidereal.h/.cpp`（`EarthOrientation`、`earth_orientation`、`local_apparent_sidereal_time_deg`，IAU 2006 ERA/GMST、IAU 2000B 章动与真黄赤交角）；qizheng 的 `src/sidereal.cpp` 改为调用 `tyme::time` 的薄适配层，`qizheng/sidereal.hpp` 公共 API/ABI 与错误上下文不变；不改星历、盘种、界面或 LAP；见 [ADR-0466](docs/adr/0466-qizheng-earth-orientation-tyme4cpp.md)；
- [x] 授时历二十八宿黄道宿度、宿度边界与距星真赤道位置（自行/岁差/章动）；
- [x] 现代 360° 宿度（星历层独立 API）：新增 `modern_mansion_start_longitudes_deg(jd_tdb)` 与 `locate_modern_mansion(apparent_ecliptic_longitude_deg, jd_tdb)`（`qizheng/mansion_star.hpp`，实现于 `qizheng_ephemeris`）；以标准今距星的日期真黄道视黄经（`mansion_star_position` + `earth_orientation` 真黄赤交角）为各宿起点，核对宿序递增且合计 360°；返回宿、360 度制入宿度与古度；只采用标准今距星集（授时历觜/参异说在现代黄经下次序互换，不适用）；不修改授时历 `locate_mansion`/`MansionScheme`/`Chart`/界面/LAP；见 [ADR-0301](docs/adr/0301-qizheng-modern-360-mansion-scheme.md)；
- [x] 现代 360° 宿度视图与 LAP 语义状态：`ChartViewModel` 追加 `modern_mansion_start_longitudes_deg`、`modern_mansions_available`、`modern_mansion_degrees`（`make_chart_view_model` 调 `modern_mansion_start_longitudes_deg`/`locate_modern_mansion` 填充，紫气等无黄经为空）；LAP 新增只读状态 `state.modern_mansion_starts`（28 起点，三位小数，以 `, ` 分隔）与 `state.modern_mansions`（十一曜逐曜“星名 宿名 度”，紫气 `—`）；不改变盘面绘制、宿制选择器、界面、截图或既有 LAP 对象；app 测试独立核对起点与逐曜文本；见 [ADR-0306](docs/adr/0306-qizheng-modern-mansion-view-lap-state.md)；
- [x] 应用三限推运 T I 视图模型与 LAP 语义状态：新增 `make_western_tertiary_progression_view_model`，以 `tertiary_progression_moment` 求推进 TDB 并复用推运视图字段（本命/目标/推运 UT1、`月数`行、本命十曜、推运→本命跨盘相位）；`ShellViews` 增加 `western_tertiary`，LAP 新增只读 `state.tertiary_progression` 与 `state.tertiary_progression_aspects`；不改变页面、盘种、布局、绘制或截图；app 测试覆盖空/显式/逆向目标；见 [ADR-0311](docs/adr/0311-app-tertiary-progression-view-lap-state.md)；
- [x] 应用三限 T II/minor 推运视图及 LAP 语义状态：新增 `make_western_tertiary_ii_progression_view_model(provider, natal_request, target, allow_converse = false)`，以 `tertiary_ii_progression_moment`（默认朔望月 29.530588、回归年 365.2422，可覆盖；`allow_converse` 逆向）求推进 TDB，换算 UT1/TT 后复用推运 `progression_*` 字段生成“年数”行、内圈本命十曜与推运→本命跨盘相位（前缀“三”）；`title` 为 `三限推运`、`subtitle` 为 `三限推运 T II/minor · <宫制>`；`ShellViews` 追加 `western_tertiary_ii`；主程序在初始与每次输入重建后以共享目标时刻填充；LAP 新增只读 `state.tertiary_ii_progression`/`state.tertiary_ii_progression_aspects`；不改变页面、盘种、布局、绘制或截图；app 测试覆盖空目标（`年数 0.000 年`）、30 年目标（`年数 30.000 年`）、跨盘相位、默认拒绝早于本命与逆向（`-30.000 年（逆向）`）；真实 LAP 初始 `年数 0.000 年`，目标时刻改为 2027-06-01T12:00:00 后为 `推运 UT1 2026-01-05 01:46:59 · 年数 1.526 年`；见 [ADR-0407](docs/adr/0407-app-tertiary-ii-progression-view-lap-state.md)；
- [x] 应用天象单盘（mundane chart）视图及 LAP 语义状态：新增 `make_western_mundane_chart_view_model(provider, base_request, target)`，以目标时刻（为空取星盘时刻）与本命地点/选项调用 `make_western_view_model` 构建该时刻/地点的独立单盘，`title` 为 `天象单盘`、`subtitle` 为 `天象单盘 · <宫制>`；新增 `build_mundane_chart_view` lambda 与 `ShellViews::western_mundane_chart`，主程序在初始与每次输入重建后以共享目标时刻填充；LAP 新增只读 `state.mundane_chart`、`state.mundane_chart_bodies`、`state.mundane_chart_aspects`；不改变页面、盘种、布局、绘制或截图；app 测试核对空目标与本命单盘一致、40 天后显式目标与直接单盘对照、非有限目标错误；真实 LAP 初始 `天象单盘 · Placidus · UT1 2025-11-21 00:00:00 · 北纬 0.0000° · 东经 0.0000°`（十曜首条 `太阳 天蝎 28°55′ 3宫`、相位首条 `日月 合相 7.8°/7.8°`），目标时刻改为 2027-06-01T12:00:00 后 `UT1 2027-06-01 12:00:00`（十曜首条 `太阳 双子 10°47′ 9宫`、相位首条 `日火 刑相 86.6°/3.4°`）；见 [ADR-0408](docs/adr/0408-app-mundane-chart-view-lap-state.md)；
- [x] 应用月相照明视图及 LAP 语义状态：新增 `WesternMoonIlluminationViewModel` 与 `make_western_moon_illumination_view_model(provider, jd_tdb)`，以 `western::moon_illumination` 生成摘要、固定 6 行标签/值与 `rows_text`；`WesternViewModel` 追加可选 `moon_illumination`，主程序在本命视图初始与每次重建后以星盘 TDB 填充；LAP 新增只读 `state.moon_illumination`/`state.moon_illumination_list`；不改变页面、盘种、布局、绘制或截图；app 测试与真实 LAP 覆盖初始/上弦/满月；见 [ADR-0410](docs/adr/0410-app-moon-illumination-view-lap-state.md)；
- [x] 应用月食视图及 LAP 语义状态：新增 `WesternLunarEclipseViewModel` 与 `make_western_lunar_eclipse_view_model(provider, jd_tdb)`，以 `lunar_eclipse_state` 取当前状态、以 `find_lunar_eclipses` 搜索前后 180 天事件，生成摘要、7 行几何、事件列表与拼接文本；`WesternViewModel` 追加可选 `lunar_eclipse`，主程序在初始与每次重建后以星盘 TDB 填充；LAP 新增只读 `state.lunar_eclipse`/`state.lunar_eclipse_list`/`state.lunar_eclipse_events`；不改变页面、盘种、布局、绘制或截图；app 测试与真实 LAP 覆盖无月食/月全食与事件；见 [ADR-0412](docs/adr/0412-app-lunar-eclipse-view-lap-state.md)；
- [x] 应用月食接触视图及 LAP 语义状态：`WesternLunarEclipseViewModel` 追加 `contact_events`/`contact_events_text`；`make_western_lunar_eclipse_view_model` 对窗口每个事件调用 `lunar_eclipse_contacts`，每条为 `<类型> <最大食 UT1> UT1 · P1 <UT1> UT1 · U1 … · P4 …`（仅存在接触、完整 UT1 日期时间），以 ` · ` 连接；已有 events/rows/summary 不变；LAP 新增只读 `state.lunar_eclipse_contacts`；不改变页面、盘种、布局、绘制或截图；app 测试与真实 LAP 覆盖初始 2 次/改时刻后 3 次月全食接触文本；见 [ADR-0414](docs/adr/0414-app-lunar-eclipse-contacts-view-lap-state.md)；
- [x] 应用主限方向汇总加入映点与对映点（第 14 族）：在 `make_western_primary_directions_view_model` 的“辅助点”之后插入 `primary_directions_to_antiscia(chart, options)` 并压入“映点”行，复用 `row_value` 汇总条数与直接弧范围（固定 200 条）；`rows` 固定 14 行，既有 13 族顺序/文本与四角/`state.primary_angle_directions` 不变；`state.primary_directions` 含第 14 族；不新增 LAP 键，不改页面、盘种或视觉；app 测试核对 14 条标签与固定条数、映点条数同领域、四角文本与上升非有限报错；真实 LAP 含 `映点 200 条 · 直接弧 0.074°–71.646°`；见 [ADR-0427](docs/adr/0427-app-primary-direction-summary-antiscia.md)；
- [x] 应用主限方向汇总加入宫头映点与对映点（第 15 族）：在 `make_western_primary_directions_view_model` 的“映点”之后插入 `primary_directions_to_house_cusp_antiscia(chart, options)` 并压入“宫头映点”行，复用 `row_value` 汇总条数与直接弧范围（固定 240 条）；`rows` 固定 15 行，既有 14 族顺序/文本与四角/`state.primary_angle_directions` 不变；`state.primary_directions` 自动含第 15 族；不新增 LAP 键，不改页面、盘种或视觉；app 测试核对 15 条标签与固定条数、宫头映点条数同领域、四角文本与上升非有限报错；真实 LAP 含 `宫头映点 240 条 · 直接弧 0.313°–86.562°`；见 [ADR-0434](docs/adr/0434-app-primary-direction-summary-house-cusp-antiscia.md)；
- [x] 应用主限方向汇总与 LAP 语义状态：新增 `WesternPrimaryDirectionsViewModel` 与 `make_western_primary_directions_view_model`，汇总十五个主限方向族（角度/星对/黄道平行/宫头/联合/世界/世界反平行/赫尔墨斯点/辅助点/映点/宫头映点/月虚点（真交点）/恒星/中点/扩展中点）的条数与直接弧范围，并保存四角方向 40 条逐条文本；`WesternViewModel` 增加可选 `primary_directions`，主程序在本命视图初始与每次重建时填充；LAP 新增只读 `state.primary_directions` 与 `state.primary_angle_directions`；不改变页面、盘种、布局、绘制或截图；app 测试覆盖 13 条族、条数/范围、四角文本与错误路径；扩展中点一族后由 [ADR-0327](docs/adr/0327-app-primary-direction-summary-extended-midpoints.md) 追加、世界反平行一族后由 [ADR-0416](docs/adr/0416-app-primary-direction-summary-mundane-contra-parallels.md) 追加；见 [ADR-0319](docs/adr/0319-app-primary-direction-summary-lap-state.md)；
- [x] 应用相位格局视图模型与 LAP 语义状态：新增 `WesternAspectPatternViewModel` 与 `make_western_aspect_pattern_view_model(chart, options)`，以默认 `AspectPatternOptions` 调用 `aspect_patterns` 按领域顺序生成每条格局文本（`格局名 [（星座）] 成员…`）与汇总 `N 条相位格局：…`（无格局时 `无相位格局`）；`WesternViewModel` 追加可选 `aspect_patterns`，主程序在本命视图初始与每次重建后填充；LAP 新增只读 `state.aspect_patterns`；不改变页面、盘种、布局、绘制或截图；app 测试覆盖默认/Huber 选项、36° 间隔样例与非有限黄经错误；真实 LAP 读取 26 条格局；见 [ADR-0328](docs/adr/0328-app-aspect-pattern-view-lap-state.md)；
- [x] 应用宫头参与相位格局语义视图及只读 LAP 语义状态：新增 `make_western_house_cusp_aspect_pattern_view_model(chart, options = {})`（调用 `aspect_patterns_with_house_cusps`，十曜 + 十二宫头 22 点，宫头成员显示为 `第N宫头`）；`WesternViewModel` 追加可选 `house_cusp_aspect_patterns`；主程序在本命视图初始与每次重建后构建，失败打印并留空；LAP 新增只读 `state.house_cusp_aspect_patterns` （摘要 `N 条相位格局：…`，无格局时 `无相位格局`）；既有 `aspect_patterns`/`state.aspect_patterns` 不变；不改变页面、盘种、布局、绘制或截图；app 测试（大三角/星群文本、NaN 宫头）与真实 LAP（557 条）验证；见 [ADR-0436](docs/adr/0436-app-house-cusp-aspect-pattern-view-lap-state.md)；
- [x] 应用七赫尔墨斯点参与相位格局语义视图及只读 LAP 语义状态：新增 `make_western_hermetic_lot_aspect_pattern_view_model(chart, options = {})`（调用 `aspect_patterns_with_hermetic_lots`，十曜 + 七点 17 点，七点成员显示 `lot_name` 名称）；`WesternViewModel` 追加可选 `hermetic_lot_aspect_patterns`，主程序本命视图初始与每次重建后构建（失败打印 `赫尔墨斯点参与相位格局视图失败` 并留空）；LAP 新增只读 `state.hermetic_lot_aspect_patterns`；既有十曜/宫头参与视图与状态、页面、盘种、布局、绘制和截图不变；app 测试（17 点桩盘大三角/星群/摘要、NaN 宫头/体）与真实 LAP（51 条、922 字符、启动 7.91 秒）验证；见 [ADR-0445](docs/adr/0445-app-hermetic-lot-aspect-pattern-view-lap-state.md)；
- [x] 应用七赫尔墨斯点与自定义阿拉伯点语义视图及只读 LAP 语义状态：新增 `WesternHermeticLotViewModel`、`WesternCustomLotViewModel`、`make_western_hermetic_lot_view_model(chart)` 与 `make_western_custom_lot_view_model(chart, formula)`；`hermetic_lots` 按领域顺序生成 7 个点的中文名、星座/度数与落宫文本（摘要 `昼盘/夜盘 · 7 个赫尔墨斯点`）；`custom_lot` 按调用方公式生成昼夜、黄经、星座/度数与落宫摘要（应用主程序固定福点公式 `{上升, 月亮, 太阳}`、`sect_flip=true`）；`WesternViewModel` 追加可选 `hermetic_lots`/`custom_lot`，主程序本命视图初始与每次重建后填充；LAP 新增只读 `state.hermetic_lots`/`state.hermetic_lots_list`/`state.custom_lot`；不改变页面、盘种、布局、绘制或截图；app 测试（7 条文本、福点与自定义公式、NaN 宫头错误）与真实 LAP（7 条 127 字符、启动 7.91 秒）验证；见 [ADR-0438](docs/adr/0438-app-hermetic-custom-lot-view-lap-state.md)；
- [x] 应用 ACG 视图与 LAP 语义状态：新增 `WesternAcgViewModel`、`WesternAcgProximityViewModel` 与 `make_western_acg_view_model(chart, places, options)`，以默认 `AstrocartographyOptions` 调用 `astrocartography` 与 `astrocartography_proximities`，生成 40 条线文本（中天/天底 `太阳 中天 经度 …`、上升/下降 `太阳 上升 纬度 … 至 …（经度 …→…）`）与本命地点最近线文本；`WesternViewModel` 追加可选 `acg`，主程序在本命视图初始与每次重建后以本命地点填充；LAP 新增只读 `state.acg_lines` 与 `state.acg_proximities`；不改变页面、盘种、布局、绘制或截图；app 测试覆盖 40 条线、地点最近线、空地点与非有限黄经错误；真实 LAP 读取 40 条线与地点最近线；见 [ADR-0329](docs/adr/0329-app-acg-view-lap-state.md)；
- [x] 应用固定恒星视位置视图与 LAP 语义状态：新增 `WesternFixedStarViewModel` 与 `make_western_fixed_star_view_model(provider, chart, options)`，以默认 `FixedStarPositionOptions`（太阳引力偏折开启）对 60 颗 BSC5 子集恒星调用 `fixed_star_position`，生成英文常用名与日期真黄道/真赤道视位置文本（`Achernar 黄经 345.683° 黄纬 -59.384° 赤经 24.681° 赤纬 -57.107°`）与汇总 `60 颗固定恒星：…`；`WesternViewModel` 追加可选 `fixed_stars`，主程序在本命视图初始与每次重建后填充；LAP 新增只读 `state.fixed_stars`；不改变页面、盘种、布局、绘制或截图；app 测试覆盖 60 颗逐条/汇总与非有限时刻错误；真实 LAP 读取 60 颗；见 [ADR-0330](docs/adr/0330-app-fixed-star-position-view-lap-state.md)；
- [x] 应用固定恒星黄经相位视图及 LAP 语义状态：新增 `WesternFixedStarAspectViewModel` 与 `make_western_fixed_star_aspect_view_model(provider, chart, options)`，以默认 `FixedStarAspectOptions`（默认 `AspectOrbs` 五项主相位容许度）调用 `fixed_star_aspects`，生成英文恒星名、相位中文名、锚点中文名、实际角距与容许度三位小数；`summary` 如 `60 颗固定恒星 · 12 锚点 · 229 条黄经相位`，`aspects` 如首条 `Achernar 拱相 金星 118.054° 容许 1.946°`；`WesternViewModel` 追加可选 `fixed_star_aspects`，主程序在本命视图初始与每次重建后填充；LAP 新增只读 `state.fixed_star_aspects`/`state.fixed_star_aspects_list`；不改变页面、盘种、布局、绘制或截图；app 测试覆盖逐条/汇总与非法容许度错误；真实 LAP 读取 229 条黄经相位；见 [ADR-0341](docs/adr/0341-app-fixed-star-aspect-view-lap-state.md)；
- [x] 应用固定恒星与十曜入相/出相视图及 LAP 语义状态：新增 `WesternFixedStarPhasedAspectViewModel` 与 `make_western_fixed_star_phased_aspect_view_model(provider, chart, options)`，以默认 `FixedStarPhasedAspectOptions`（默认 `AspectOrbs` 五项主相位容许度）调用 `fixed_star_phased_aspects`，生成恒星英文名、相位中文名、星体中文名、入相/出相/无、实际角距与容许度三位小数；`summary` 如 `60 颗固定恒星 · 10 星体 · 188 条入相出相相位`，`aspects` 如首条 `Achernar 拱相 金星 出相 分离 118.054° 容许 1.946°`；`WesternViewModel` 追加可选 `fixed_star_phased_aspects`，主程序在本命视图初始与每次重建后填充；LAP 新增只读 `state.fixed_star_phased_aspects`/`state.fixed_star_phased_aspects_list`；不改变页面、盘种、布局、绘制或截图；app 测试覆盖逐条/汇总与非法容许度错误；真实 LAP 读取 188 条入相出相相位；见 [ADR-0342](docs/adr/0342-app-fixed-star-phased-aspect-view-lap-state.md)；
- [x] 应用固定恒星合相接触视图及 LAP 语义状态：新增 `WesternFixedStarContactViewModel` 与 `make_western_fixed_star_contact_view_model(provider, chart, options)`，以默认 `FixedStarContactOptions`（`orb_deg=1.0`）调用 `fixed_star_contacts`，生成恒星英文名、合相、锚点中文名与角距三位小数；`summary` 如 `60 颗固定恒星 · 12 锚点 · 容许 1.000° · 5 条合相接触`，`contacts` 如首条 `Alcyone 合相 天王星 角距 0.893°`；`WesternViewModel` 追加可选 `fixed_star_contacts`，主程序在本命视图初始与每次重建后填充；LAP 新增只读 `state.fixed_star_contacts`/`state.fixed_star_contacts_list`；不改变页面、盘种、布局、绘制或截图；app 测试覆盖逐条/汇总与非法容许度错误；真实 LAP 读取 5 条合相接触；见 [ADR-0343](docs/adr/0343-app-fixed-star-contact-view-lap-state.md)；
- [x] 应用固定恒星与上升/中天入相/出相视图及 LAP 语义状态：新增 `WesternFixedStarAnglePhasedAspectViewModel` 与 `make_western_fixed_star_angle_phased_aspect_view_model(provider, chart, options)`，以默认 `FixedStarAnglePhasedAspectOptions`（默认 `AspectOrbs` 五项主相位容许度）调用 `fixed_star_angle_phased_aspects`，对 60 颗 BSC5 子集恒星与上升/中天求最佳黄经相位与入相/出相判定（恒星速度 ±0.5 天中心差分，角点速度由地球定向与 `angles` 重算），生成恒星英文名、相位中文名、角点中文名、入相/出相/无、实际角距与容许度三位小数；`summary` 如 `60 颗固定恒星 · 2 角点 · 41 条入相出相相位`，`aspects` 如首条 `Alcyone 刑相 上升 入相 分离 87.719° 容许 2.281°`；`WesternViewModel` 追加可选 `fixed_star_angle_phased_aspects`，主程序在本命视图初始与每次重建后填充；LAP 新增只读 `state.fixed_star_angle_phased_aspects`/`state.fixed_star_angle_phased_aspects_list`；不改变页面、盘种、布局、绘制或截图；app 测试覆盖逐条/汇总与非法容许度错误；真实 LAP 读取 41 条入相出相相位；见 [ADR-0344](docs/adr/0344-app-fixed-star-angle-phased-aspect-view-lap-state.md)；
- [x] 应用固定恒星之间入相/出相视图及 LAP 语义状态：新增 `WesternFixedStarPairPhasedAspectViewModel` 与 `make_western_fixed_star_pair_phased_aspect_view_model(provider, jd_tdb, options)`，以默认 `FixedStarPairPhasedAspectOptions`（默认 `AspectOrbs` 五项主相位容许度）调用 `fixed_star_pair_phased_aspects`，对 60 颗 BSC5 子集恒星两两（`first < second`）求最佳黄经相位与入相/出相判定（速度 ±0.5 天中心差分），生成两颗恒星英文名、相位中文名、入相/出相/无、实际角距与容许度三位小数；`summary` 如 `60 颗固定恒星 · 534 对入相出相相位`，`aspects` 如首条 `Achernar 拱相 Adhara 出相 分离 125.446° 容许 5.446°`；`WesternViewModel` 追加可选 `fixed_star_pair_phased_aspects`，主程序在本命视图初始与每次重建后以本命 `chart.request.jd_tdb` 填充；LAP 新增只读 `state.fixed_star_pair_phased_aspects`/`state.fixed_star_pair_phased_aspects_list`；不改变页面、盘种、布局、绘制或截图；app 测试覆盖逐条/汇总与非法容许度错误；真实 LAP 读取 534 对入相出相相位；见 [ADR-0345](docs/adr/0345-app-fixed-star-pair-phased-aspect-view-lap-state.md)；
- [x] 应用固定恒星与十二宫宫头入相/出相视图及 LAP 语义状态：新增 `WesternFixedStarCuspPhasedAspectViewModel` 与 `make_western_fixed_star_cusp_phased_aspect_view_model(provider, chart, options)`，以默认 `FixedStarCuspPhasedAspectOptions`（默认 `AspectOrbs` 五项主相位容许度）调用 `fixed_star_cusp_phased_aspects`，对 60 颗 BSC5 子集恒星与十二宫宫头（1..12）求最佳黄经相位与入相/出相判定（恒星速度 ±0.5 天中心差分，宫头速度按本命宫制重算），生成恒星英文名、相位中文名、第N宫、入相/出相/无、实际角距与容许度三位小数；`summary` 如 `60 颗固定恒星 · 12 宫头 · 236 条入相出相相位`，`aspects` 如首条 `Adhara 冲相 第6宫 出相 分离 172.979° 容许 7.021°`；`WesternViewModel` 追加可选 `fixed_star_cusp_phased_aspects`，主程序在本命视图初始与每次重建后填充；LAP 新增只读 `state.fixed_star_cusp_phased_aspects`/`state.fixed_star_cusp_phased_aspects_list`；不改变页面、盘种、布局、绘制或截图；app 测试覆盖逐条/汇总与非法容许度错误；真实 LAP 读取 236 条入相出相相位；见 [ADR-0346](docs/adr/0346-app-fixed-star-cusp-phased-aspect-view-lap-state.md)；
- [x] 应用高奎林 36 扇区视图及 LAP 语义状态：新增 `WesternGauquelinViewModel` 与 `make_western_gauquelin_view_model(chart)`，调用 `gauquelin_sector_statistics(chart)`，生成正区/中性区计数摘要、十曜扇区/分区/黄经文本与 36 扇区星体数文本；`summary` 如 `高奎林 36 扇区 · 正区 5 · 中性区 5`，`bodies` 如首条 `太阳 扇区 28 正区 黄经 238.922°`，`sectors` 如 `扇区 16 2 颗`；`WesternViewModel` 追加可选 `gauquelin`，主程序在本命视图初始与每次重建后填充；LAP 新增只读 `state.gauquelin`/`state.gauquelin_bodies`/`state.gauquelin_sectors`；不改变页面、盘种、布局、绘制或截图；app 测试覆盖摘要/10 条星体/36 条计数与地点纬度 90° 错误；真实 LAP 读取 10 星体扇区与 36 扇区计数；见 [ADR-0347](docs/adr/0347-app-gauquelin-sector-view-lap-state.md)；
- [x] 应用交点与平/真莉莉丝视图及 LAP 语义状态：新增 `WesternLunarPointViewModel` 与 `make_western_lunar_point_view_model(provider, chart, node_model)`（默认 `NodeModel::TrueNode`），调用 `lunar_point_positions(provider, chart.request.jd_tdb, chart.houses, node_model)`，生成 6 个日月虚点（北/南交点、平/真莉莉丝、平/真近地点）的中文名、星座/度数、落宫与顺逆速度文本；`summary` 为 `6 个日月虚点 · 真交点`，`points` 如首条 `北交点 双鱼 15°16′ 7宫 逆 0.24°/日`；`WesternViewModel` 追加可选 `lunar_points`，主程序在本命视图初始与每次重建后填充；LAP 新增只读 `state.lunar_points`/`state.lunar_points_list`；不改变页面、盘种、布局、绘制或截图；app 测试覆盖 6 点文本/汇总与非有限 `jd_tdb` 错误；真实 LAP 读取 6 个虚点；见 [ADR-0348](docs/adr/0348-app-lunar-point-view-lap-state.md)；
- [x] 应用辅助点视图及 LAP 语义状态：新增 `WesternAuxiliaryPointViewModel` 与 `make_western_auxiliary_point_view_model(chart)`，调用 `auxiliary_points(chart)`，生成宿命点、反宿命点、东升点、西降点 4 个辅助点的中文名、星座/度数与落宫文本；`summary` 如 `4 个辅助点 · 地方视恒星时 60.250° · 真黄赤交角 23.438° · 纬度 0.000°`，`points` 如首条 `宿命点 白羊 0°00′ 7宫`；`WesternViewModel` 追加可选 `auxiliary_points`，主程序在本命视图初始与每次重建后填充；LAP 新增只读 `state.auxiliary_points`/`state.auxiliary_points_list`；不改变页面、盘种、布局、绘制或截图；app 测试覆盖 4 点文本/汇总与地点纬度 90° 错误；真实 LAP 读取 4 个辅助点；见 [ADR-0349](docs/adr/0349-app-auxiliary-point-view-lap-state.md)；
- [x] 应用固定恒星每日升落与中天视图及 LAP 语义状态：新增 `WesternFixedStarRiseSetViewModel` 与 `make_western_fixed_star_rise_set_view_model(provider, start_jd_tdb, end_jd_tdb, location, options)`，对 60 颗 BSC5 子集恒星调用 `fixed_star_rise_set_events`（默认 `RiseSetOptions{}`：恒星阈值 -0.5667°），事件名映射为升起/落下/上中天/下中天，时间经 `ut1_jd_from_tdb`/`civil_from_ut1_jd` 转为 UT1 民用时文本；`summary` 如 `地点 纬度 0.000° 经度 0.000° · 窗口 2025-11-20 11:58:51–2025-11-21 11:58:51 UT1 · 60 颗固定恒星 · 240 条升落中天事件`，`events` 如首条 `Achernar 升起 2025-11-20 15:34:56 UT1`；`WesternViewModel` 追加可选 `fixed_star_rise_set`，主程序在本命视图初始与每次重建后以本命时刻前后各 0.5 天（1 天窗口）与本命地点填充；LAP 新增只读 `state.fixed_star_rise_set`/`state.fixed_star_rise_set_list`；不改变页面、盘种、布局、绘制或截图；app 测试覆盖 1 天窗口逐条/汇总与空区间错误；真实 LAP 读取 240 条升落中天事件；见 [ADR-0339](docs/adr/0339-app-fixed-star-rise-set-view-lap-state.md)；
- [x] 应用固定恒星偕日合视图及 LAP 语义状态：新增 `WesternHeliacalConjunctionViewModel` 与 `make_western_heliacal_conjunction_view_model(provider, start_jd_tdb, end_jd_tdb)`，对 60 颗 BSC5 子集恒星调用 `heliacal_conjunctions`（1 天采样与过零二分），事件文本为 `恒星英文名 偕日合 UT1 时刻 黄经 …°`，时间经 `ut1_jd_from_tdb`/`civil_from_ut1_jd` 转为 UT1 民用时文本；`summary` 如 `窗口 2025-11-05 23:58:51–2025-12-05 23:58:51 UT1 · 60 颗固定恒星 · 2 次偕日合`；`WesternViewModel` 追加可选 `heliacal_conjunctions`，主程序在本命视图初始与每次重建后以本命时刻前后各 15 天（30 天窗口）填充；LAP 新增只读 `state.heliacal_conjunctions`/`state.heliacal_conjunctions_list`；不改变页面、盘种、布局、绘制或截图；app 测试覆盖 30 天窗口逐条/汇总与空区间错误；真实 LAP 读取 2 次偕日合（Antares、Zubeneschamali）；见 [ADR-0340](docs/adr/0340-app-heliacal-conjunction-view-lap-state.md)；
- [x] 应用固定恒星偕日升/偕日没视图及 LAP 语义状态：新增 `WesternHeliacalEventViewModel` 与 `make_western_heliacal_event_view_model(provider, start_jd_tdb, end_jd_tdb, location, options)`（默认 `HeliacalOptions{}`），对 60 颗 BSC5 子集恒星调用 `heliacal_events`，生成恒星英文名、偕日升/偕日没、UT1 时刻、太阳高度与时角文本；`summary` 如 `地点 纬度 0.000° 经度 0.000° · 窗口 2025-11-05 23:58:51–2025-12-05 23:58:51 UT1 · 60 颗固定恒星 · 4 条偕日升落事件`，`events` 如首条 `Antares 偕日没 2025-11-25 18:13:45 UT1 太阳高度 -6.212° 时角 96.652°`；`WesternViewModel` 追加可选 `heliacal_events`，主程序在本命视图初始与每次重建后以本命时刻前后各 15 天（30 天窗口）与本命地点填充；LAP 新增只读 `state.heliacal_events`/`state.heliacal_events_list`；不改变页面、盘种、布局、绘制或截图；app 测试覆盖 30 天窗口逐条/汇总与空窗口、地点纬度 90° 错误；真实 LAP 读取 4 条偕日升落事件；见 [ADR-0350](docs/adr/0350-app-heliacal-event-view-lap-state.md)；
- [x] 应用古典行星接纳视图及 LAP 语义状态：新增 `WesternReceptionViewModel` 与 `make_western_reception_view_model(chart, options)`，以默认 `ReceptionOptions{}`（不要求成相）调用 `receptions(chart, options)`，生成七古典行星间的有向接纳文本（如 `太阳 接纳 金星 十度`）与互惠接纳对文本（如 `太阳 ↔ 金星`）；`summary` 如 `夜盘 · 接纳 28 条 · 互惠 4 对`，`receptions_text` 与 `mutual_text` 分别以 ` · ` 连接；`WesternViewModel` 追加可选 `receptions`，主程序在本命视图初始与每次重建后填充；LAP 新增只读 `state.receptions`/`state.receptions_list`/`state.mutual_receptions`；不改变页面、盘种、布局、绘制或截图；app 测试覆盖逐条/互惠/汇总文本与负 `opposition_deg` 错误；真实 LAP 读取 28 条接纳与 4 对互惠；见 [ADR-0351](docs/adr/0351-app-reception-view-lap-state.md)；
- [x] 应用太阳附近状态视图及 LAP 语义状态：新增 `WesternSolarProximityViewModel` 与 `make_western_solar_proximity_view_model(chart, options)`，以默认 `SolarProximityOptions{}`（日核 17′、焦伤 8°30′、光束下 17°）调用 `solar_proximities(chart, options)`，生成太阳黄经与九曜（月、水、金、火、木、土、天、海、冥）的状态名、黄经与最短角距文本；`summary` 如 `太阳 黄经 238.922° · 9 曜 · 日核 0 · 焦伤 2 · 光束下 2 · 无 5`，`bodies` 如首条 `月亮 焦伤 黄经 246.701° 距日 7.779°`；`WesternViewModel` 追加可选 `solar_proximity`，主程序在本命视图初始与每次重建后填充；LAP 新增只读 `state.solar_proximity`/`state.solar_proximity_bodies`；不改变页面、盘种、布局、绘制或截图；app 测试覆盖 9 条状态文本/汇总与负 `beams_orb_deg` 错误；真实 LAP 读取 9 条太阳附近状态；见 [ADR-0352](docs/adr/0352-app-solar-proximity-view-lap-state.md)；
- [x] 应用月空亡视图及 LAP 语义状态：新增 `WesternVoidOfCourseViewModel` 与 `make_western_void_of_course_view_model(chart, options)`，以默认 `VoidOfCourseOptions{}`（传统范围、`Perfection` 精确成相口径）调用 `void_of_course_moon(chart, options)`，生成范围/口径/判定摘要与月亮黄经速度、离星座时间、下一/上一相位与标志文本；`summary` 如 `传统 · 精确成相 · 非空亡`，`details` 如 `月亮 黄经 246.701° 速度 11.879°/日 离星座 1.961 天 · 下一相位 火星 合相 0.468 天 · 星座例外`；`WesternViewModel` 追加可选 `void_of_course`，主程序在本命视图初始与每次重建后填充；LAP 新增只读 `state.void_of_course`/`state.void_of_course_details`；不改变页面、盘种、布局、绘制或截图；app 测试覆盖摘要/详情/连接文本与负 `moon_applying_orb_deg` 错误；真实 LAP 读取月空亡判定与详情；见 [ADR-0353](docs/adr/0353-app-void-of-course-view-lap-state.md)；
- [x] 应用十二宫宫头宫神星视图及 LAP 语义状态：新增 `WesternHouseAlmutenViewModel` 与 `make_western_house_almuten_view_model(chart, options)`，以默认 `DignityOptions{}` 调用 `house_almutens(chart, options)`，生成十二宫宫头的星座/度数与并列宫神星文本，以及昼夜与各行星宫神星计数摘要；`summary` 如 `夜盘 · 12 宫头 · 太阳 1 · 月亮 3 · 水星 1 · 金星 1 · 火星 3 · 木星 1 · 土星 3`，`houses` 如首条 `第1宫 狮子 28°04′ 太阳`（并列如 `第9宫 金牛 2°26′ 月亮、金星`）；`WesternViewModel` 追加可选 `house_almutens`，主程序在本命视图初始与每次重建后填充；LAP 新增只读 `state.house_almutens`/`state.house_almutens_list`；不改变页面、盘种、布局、绘制或截图；app 测试覆盖 12 条宫头/汇总文本与非法三分体系错误；真实 LAP 读取 12 条宫头宫神星；见 [ADR-0354](docs/adr/0354-app-house-almuten-view-lap-state.md)；
- [x] 应用行星喜乐宫视图及 LAP 语义状态：新增 `WesternPlanetaryJoyViewModel` 与 `make_western_planetary_joy_view_model(chart)`，调用 `planetary_joys(chart)`，生成七古典行星（日、月、水、金、火、木、土）的传统喜乐宫号、按本命宫头判定的实际落宫与是否在喜乐宫文本；`summary` 如 `7 古典行星 · 1 颗在喜乐宫`，`bodies` 如首条 `太阳 喜乐宫 9宫 实际 3宫 不在喜乐宫`（木星 `木星 喜乐宫 11宫 实际 11宫 在喜乐宫`）；`WesternViewModel` 追加可选 `planetary_joys`，主程序在本命视图初始与每次重建后填充；LAP 新增只读 `state.planetary_joys`/`state.planetary_joys_list`；不改变页面、盘种、布局、绘制或截图；app 测试覆盖 7 条星体/汇总文本与宫头 NaN 错误；真实 LAP 读取 7 条喜乐宫状态；见 [ADR-0355](docs/adr/0355-app-planetary-joy-view-lap-state.md)；
- [x] 应用古典行星必然尊贵评分视图及 LAP 语义状态：新增 `WesternDignityScoreViewModel` 与 `make_western_dignity_score_view_model(chart, options)`，以默认 `DignityOptions{}` 调用 `dignity_scores(chart, options)`，生成七古典行星（日、月、水、金、火、木、土）的 Lilly 必然尊贵总分与游走标志文本；`summary` 如 `夜盘 · 最高 木星 6 分`，`bodies` 如首条 `太阳 -5 分 游走`（`金星 -5 分 非游走`、`木星 6 分 非游走`）；`WesternViewModel` 追加可选 `dignity_scores`，主程序在本命视图初始与每次重建后填充；LAP 新增只读 `state.dignity_scores`/`state.dignity_scores_list`；不改变页面、盘种、布局、绘制或截图；app 测试覆盖逐条/汇总文本与非法三分体系错误；真实 LAP 读取 7 条尊贵评分；见 [ADR-0356](docs/adr/0356-app-dignity-score-view-lap-state.md)；
- [x] 应用古典行星定位星链视图及 LAP 语义状态：新增 `WesternDispositorViewModel` 与 `make_western_dispositor_view_model(chart)`，调用 `dispositor_chains(chart)`，生成七古典行星（日、月、水、金、火、木、土）定位星链文本（自庙为 `星体 自庙`，其余以 ` → ` 连接，闭环追加 ` 闭环`）；`summary` 如 `7 古典行星 · 终点 无 · 闭环 1`，`chains` 如首条 `太阳 → 火星 → 木星 → 月亮 闭环`；`WesternViewModel` 追加可选 `dispositors`，主程序在本命视图初始与每次重建后填充；LAP 新增只读 `state.dispositors`/`state.dispositors_list`；不改变页面、盘种、布局、绘制或截图；app 测试覆盖 7 条链文本/汇总与太阳黄经 NaN 错误；真实 LAP 读取 7 条定位星链；见 [ADR-0357](docs/adr/0357-app-dispositor-view-lap-state.md)；
- [x] 应用古典行星光线传递与收集视图及 LAP 语义状态：新增 `WesternLightTransferViewModel` 与 `make_western_light_transfer_view_model(chart, orbs)`，以默认 `AspectOrbs{}` 调用 `translations_of_light` 与 `collections_of_light`，生成七古典行星的传递光线与收集光线文本；`summary` 如 `传递 3 条 · 收集 0 条`，`translations` 如首条 `月亮 传递 太阳 合相（7.779°）→ 火星 合相（5.221°）`；`WesternViewModel` 追加可选 `light_transfer`，主程序在本命视图初始与每次重建后填充；LAP 新增只读 `state.light_translations`/`state.light_translations_list`/`state.light_collections`；不改变页面、盘种、布局、绘制或截图；app 测试覆盖传递/收集逐条文本与汇总、负 `opposition_deg` 错误；真实 LAP 读取 3 条传递、0 条收集；见 [ADR-0358](docs/adr/0358-app-light-transfer-view-lap-state.md)；
- [x] 应用行星宗派半球与 hayz 视图及 LAP 语义状态：新增 `WesternHayzViewModel` 与 `make_western_hayz_view_model(chart)`，调用 `planetary_hayz(chart)`，生成七古典行星（日、月、水、金、火、木、土）的宗派归属、性别、所在星座、几何高度、地平线上下与 halb/hayz 判定文本（水星 `不判`）；`summary` 如 `夜盘 · halb 1 · hayz 0`，`bodies` 如首条 `太阳 昼生 阳 天蝎 高度 -69.781° 地平线下 halb 非hayz`；`WesternViewModel` 追加可选 `hayz`，主程序在本命视图初始与每次重建后填充；LAP 新增只读 `state.hayz`/`state.hayz_list`；不改变页面、盘种、布局、绘制或截图；app 测试覆盖 7 条星体/汇总文本与地点纬度 90° 错误；真实 LAP 读取 7 条 halb/hayz；见 [ADR-0359](docs/adr/0359-app-hayz-view-lap-state.md)；
- [x] 应用行星黄经相位（东出/西入）视图及 LAP 语义状态：新增 `WesternPlanetaryPhaseViewModel` 与 `make_western_planetary_phase_view_model(chart)`，调用 `planetary_phases(chart)`，生成水星、金星、火星、木星、土星相对太阳的东出/西入/未定相位、归一黄经与顺行角距文本；`summary` 如 `太阳 黄经 238.922° · 5 曜 · 东出 3 · 西入 2 · 未定 0`，`bodies` 如首条 `水星 东出 黄经 237.485° 顺行角距 1.437°`；`WesternViewModel` 追加可选 `planetary_phases`，主程序在本命视图初始与每次重建后填充；LAP 新增只读 `state.planetary_phases`/`state.planetary_phases_list`；不改变页面、盘种、布局、绘制或截图；app 测试覆盖 5 条星体/汇总文本与太阳黄经 NaN 错误；真实 LAP 读取 5 条行星黄经相位；见 [ADR-0360](docs/adr/0360-app-planetary-phase-view-lap-state.md)；
- [x] 应用古典行星偶然尊贵评分视图及 LAP 语义状态：新增 `WesternAccidentalDignityViewModel` 与 `make_western_accidental_dignity_view_model(chart, options)`，以默认 `AccidentalDignityOptions{}` 调用 `accidental_dignities(chart, options)`，生成七古典行星的宫位、总分与已命中分项（分项名、带符号权重与部分相成相见证星）文本；`summary` 如 `古典行星 · 最高 火星 4 分`，`bodies` 如首条 `太阳 3宫 总分 3 分 宫位 +1、快行 +2`（土星 `吉星拱相 +4（木星）`）；`WesternViewModel` 追加可选 `accidental_dignities`，主程序在本命视图初始与每次重建后填充；LAP 新增只读 `state.accidental_dignities`/`state.accidental_dignities_list`；不改变页面、盘种、布局、绘制或截图；app 测试覆盖 7 条分项/总分/汇总文本与负 `partile_orb_deg` 错误；真实 LAP 读取 7 条偶然尊贵；见 [ADR-0361](docs/adr/0361-app-accidental-dignity-view-lap-state.md)；
- [x] 应用古典行星尊贵合计视图及 LAP 语义状态：新增 `WesternDignityTotalViewModel` 与 `make_western_dignity_total_view_model(chart, options)`，以默认 `DignityTotalOptions{}` 调用 `dignity_totals(chart, options)`，生成七古典行星的必然、互容、偶然与合计分数文本；`summary` 如 `7 古典行星 · 最高 木星 15 分`，`bodies` 如首条 `太阳 必然 -5 · 互容 0 · 偶然 3 · 合计 -2`（木星 `必然 6 · 互容 5 · 偶然 4 · 合计 15`）；`WesternViewModel` 追加可选 `dignity_totals`，主程序在本命视图初始与每次重建后填充；LAP 新增只读 `state.dignity_totals`/`state.dignity_totals_list`；不改变页面、盘种、布局、绘制或截图；app 测试覆盖 7 条分项/合计文本与负 `partile_orb_deg` 错误；真实 LAP 读取 7 条尊贵合计；见 [ADR-0362](docs/adr/0362-app-dignity-total-view-lap-state.md)；
- [x] 应用古典行星夹宫与吉星围合视图及 LAP 语义状态：新增 `WesternBesiegementViewModel` 与 `make_western_besiegement_view_model(chart, options)`，以默认 `BesiegementOptions{}`（容许度 12°）调用 `besiegements(chart, options)` 与 `benefic_besiegements(chart, options)`，生成目标、前后夹持星与角距文本；`summary` 如 `凶星夹宫 0 条 · 吉星围合 0 条`，`besiegements` 如 `太阳 夹宫 后 火星 12.345° 前 土星 11.000°`，`benefic_besiegements` 如 `太阳 围合 后 金星 12.345° 前 木星 11.000°`（示例仅示格式，默认盘均为空）；`WesternViewModel` 追加可选 `besiegements`，主程序在本命视图初始与每次重建后填充；LAP 新增只读 `state.besiegements`/`state.besiegements_list`/`state.benefic_besiegements`；不改变页面、盘种、布局、绘制或截图；app 测试覆盖两组条目/摘要文本与 `orb_deg=-1` 错误；真实 LAP 读取摘要 0/0 与空列表；见 [ADR-0363](docs/adr/0363-app-besiegement-view-lap-state.md)；
- [x] 应用古典行星光线围攻（Sahl 口径）视图及 LAP 语义状态：新增 `WesternRayBesiegementViewModel` 与 `make_western_ray_besiegement_view_model(chart, options)`，以默认 `RayBesiegementOptions{}`（合 8°、刑 7°、冲 8°）调用 `ray_besiegements(chart, options)`，生成目标从凶星分离并向另一凶星入相的相位中文名与角距文本；`summary` 如 `凶星光线围攻 0 条`，条目如 `太阳 光线围攻 离 火星 合相 5.221° 入 土星 刑相 3.456°`；`WesternViewModel` 追加可选 `ray_besiegements`，主程序在本命视图初始与每次重建后填充；LAP 新增只读 `state.ray_besiegements`/`state.ray_besiegements_list`；不改变页面、盘种、布局、绘制或截图；app 测试覆盖逐条/摘要文本与 `conjunction_deg=-1` 错误；真实 LAP 读取摘要 0 条与空列表；见 [ADR-0364](docs/adr/0364-app-ray-besiegement-view-lap-state.md)；
- [x] 应用 al-Biruni 围合（星座层面身体围困）视图及 LAP 语义状态：新增 `WesternAlBiruniBesiegementViewModel` 与 `make_western_al_biruni_besiegement_view_model(chart, options)`，以默认 `AlBiruniBesiegementOptions{}`（夹持星对为凶星火星/土星）调用 `al_biruni_besiegements(chart, options)`，生成目标、`同星座`/`相邻星座`、前后夹持星与角距文本；`summary` 如 `al-Biruni 围困 0 条 · 凶星`，`entries` 如 `太阳 同星座 后 火星 12.345° 前 土星 11.000°`；`WesternViewModel` 追加可选 `al_biruni_besiegements`，主程序在本命视图初始与每次重建后填充；LAP 新增只读 `state.al_biruni_besiegements`/`state.al_biruni_besiegements_list`；不改变页面、盘种、布局、绘制或截图；app 测试覆盖逐条/摘要文本与非法 `pair` 错误；真实 LAP 读取摘要 0 条与空列表；见 [ADR-0365](docs/adr/0365-app-al-biruni-besiegement-view-lap-state.md)；
- [x] 应用 al-Biruni 光线围困视图及 LAP 语义状态：新增 `WesternAlBiruniRayBesiegementViewModel` 与 `make_western_al_biruni_ray_besiegement_view_model(chart, options)`，以默认 `AlBiruniRayBesiegementOptions{}`（夹持星对为凶星、六合 6°、刑 7°）调用 `al_biruni_ray_besiegements(chart, options)`，生成目标、相位中文名、前/后夹持星与有向黄经差文本；`summary` 如 `al-Biruni 光线围困 0 条 · 凶星`，`entries` 如 `太阳 六合 前 火星 5.221° 后 土星 4.456°`；`WesternViewModel` 追加可选 `al_biruni_ray_besiegements`，主程序在本命视图初始与每次重建后填充；LAP 新增只读 `state.al_biruni_ray_besiegements`/`state.al_biruni_ray_besiegements_list`；不改变页面、盘种、布局、绘制或截图；app 测试覆盖逐条/摘要文本与负 `sextile_deg` 错误；真实 LAP 读取摘要 0 条与空列表；见 [ADR-0366](docs/adr/0366-app-al-biruni-ray-besiegement-view-lap-state.md)；
- [x] 应用围困干预视图及 LAP 语义状态：新增 `WesternEnclosureInterventionViewModel` 与 `make_western_enclosure_intervention_view_model(chart, options)`，以默认 `EnclosureInterventionOptions{}`（夹持星对为凶星、容许度 7°）调用 `enclosure_interventions(chart, options)`，生成目标、干预星、相位中文名、光线落点黄经、有向偏移与绝对偏差文本；`summary` 如 `围困干预 6 条 · 凶星`，`entries` 如首条 `太阳 水星 合相 干预 落点 237.485° 偏移 -1.437° 容许 1.437°`；`WesternViewModel` 追加可选 `enclosure_interventions`，主程序在本命视图初始与每次重建后填充；LAP 新增只读 `state.enclosure_interventions`/`state.enclosure_interventions_list`；不改变页面、盘种、布局、绘制或截图；app 测试覆盖逐条/摘要文本与负 `orb_deg` 错误；真实 LAP 读取 6 条；见 [ADR-0367](docs/adr/0367-app-enclosure-intervention-view-lap-state.md)；
- [x] 应用遏制（containment）视图及 LAP 语义状态：新增 `WesternContainmentViewModel` 与 `make_western_containment_view_model(chart)`，调用 `containments(chart)`，经 `zodiac_sign_name`/`aspect_name` 生成目标、包围星、目标星座、后/前相邻星座与对应相位文本；`summary` 如 `遏制 8 条`，`entries` 如首条 `月亮 被 木星 遏制 目标 射手 后 天蝎 拱相 前 摩羯 冲相`；`WesternViewModel` 追加可选 `containments`，主程序在本命视图初始与每次重建后填充；LAP 新增只读 `state.containments`/`state.containments_list`；不改变页面、盘种、布局、绘制或截图；app 测试覆盖逐条/摘要文本与太阳黄经 NaN 错误；真实 LAP 读取 8 条；见 [ADR-0368](docs/adr/0368-app-containment-view-lap-state.md)；
- [x] 应用围攻虐待（未受干预的身体围困）视图及 LAP 语义状态：新增 `WesternUnmitigatedBesiegementViewModel` 与 `make_western_unmitigated_besiegement_view_model(chart, options)`，以默认 `UnmitigatedBesiegementOptions{}`（夹持星对为凶星、身体围困容许度 12°、干预容许度 7°）调用 `unmitigated_besiegements(chart, options)`，生成目标、`夹宫`/`围合`、前后夹持星与角距文本；`summary` 如 `围攻虐待 0 条 · 凶星`，`entries` 如 `太阳 夹宫 后 火星 12.345° 前 土星 11.000°`；`WesternViewModel` 追加可选 `unmitigated_besiegements`，主程序在本命视图初始与每次重建后填充；LAP 新增只读 `state.unmitigated_besiegements`/`state.unmitigated_besiegements_list`；不改变页面、盘种、布局、绘制或截图；app 测试覆盖逐条/摘要文本与负 `body_orb_deg` 错误；真实 LAP 读取摘要 0 条与空列表；见 [ADR-0369](docs/adr/0369-app-unmitigated-besiegement-view-lap-state.md)；
- [x] 应用映点与对映点位置视图及 LAP 语义状态：新增 `WesternAntiscionPositionViewModel` 与 `make_western_antiscion_position_view_model(chart)`，调用 `antiscion_positions(chart)`，经 `chart_point_name`/`zodiac_sign_name` 生成十曜、上升、中天的源黄经、映点/对映点黄经、星座与落宫文本；`summary` 如 `映点位置 12 点`，`entries` 如首条 `太阳 黄经 238.922° 映点 301.078° 水瓶 6宫 对映点 121.078° 狮子 12宫`；`WesternViewModel` 追加可选 `antiscion_positions`，主程序在本命视图初始与每次重建后填充；LAP 新增只读 `state.antiscion_positions`/`state.antiscion_positions_list`；不改变页面、盘种、布局、绘制或截图；app 测试覆盖逐条/摘要文本与太阳黄经 NaN 错误；真实 LAP 读取 12 条；见 [ADR-0370](docs/adr/0370-app-antiscion-position-view-lap-state.md)；
- [x] 应用映点直接接触视图及 LAP 语义状态：新增 `WesternAntiscionContactViewModel` 与 `make_western_antiscion_contact_view_model(chart, options)`，以默认 `AntiscionContactOptions{}`（容许度 1°）调用 `antiscion_contacts(chart, options)`，经 `chart_point_name`/`antiscion_kind_name` 生成第一/第二锚点、`映点`/`对映点`、反射黄经与圆周偏差文本；`summary` 如 `映点接触 2 条 · 容许 1.000°`，`entries` 如首条 `太阳 与 冥王星 映点 接触 反射 301.078° 容许 0.628°`；`WesternViewModel` 追加可选 `antiscion_contacts`，主程序在本命视图初始与每次重建后填充；LAP 新增只读 `state.antiscion_contacts`/`state.antiscion_contacts_list`；不改变页面、盘种、布局、绘制或截图；app 测试覆盖逐条/摘要文本与负 `orb_deg` 错误；真实 LAP 读取 2 条；见 [ADR-0371](docs/adr/0371-app-antiscion-contact-view-lap-state.md)；
- [x] 应用赤纬位置视图及 LAP 语义状态：新增 `WesternDeclinationPositionViewModel` 与 `make_western_declination_position_view_model(chart)`，调用 `declination_positions(chart)`，经 `chart_point_name` 生成十曜、上升、中天的源黄经、黄纬与赤道赤纬文本；`summary` 如 `赤纬位置 12 点`，`entries` 如首条 `太阳 黄经 238.922° 黄纬 -0.000° 赤纬 -19.918°`；`WesternViewModel` 追加可选 `declination_positions`，主程序在本命视图初始与每次重建后填充；LAP 新增只读 `state.declination_positions`/`state.declination_positions_list`；不改变页面、盘种、布局、绘制或截图；app 测试覆盖逐条/摘要文本与太阳黄经 NaN 错误；真实 LAP 读取 12 条；见 [ADR-0372](docs/adr/0372-app-declination-position-view-lap-state.md)；
- [x] 应用赤纬平行/反平行视图及 LAP 语义状态：新增 `WesternDeclinationAspectViewModel` 与 `make_western_declination_aspect_view_model(chart, options)`，以默认 `DeclinationAspectOptions{}`（容许度 1.2°）调用 `declination_aspects(chart, options)`，经 `chart_point_name`/`declination_aspect_kind_name` 生成第一/第二锚点、`平行`/`反平行`、两侧赤纬与偏差文本；`summary` 如 `赤纬相位 7 条 · 容许 1.200°`，`entries` 如首条 `太阳 与 水星 平行 赤纬 -19.918°/-18.872° 容许 1.046°`；`WesternViewModel` 追加可选 `declination_aspects`，主程序在本命视图初始与每次重建后填充；LAP 新增只读 `state.declination_aspects`/`state.declination_aspects_list`；不改变页面、盘种、布局、绘制或截图；app 测试覆盖逐条/摘要文本与负 `orb_deg` 错误；真实 LAP 读取 7 条；见 [ADR-0373](docs/adr/0373-app-declination-aspect-view-lap-state.md)；
- [x] 应用宫头映点与对映点视图及 LAP 语义状态：新增 `WesternHouseCuspAntiscionViewModel` 与 `make_western_house_cusp_antiscion_view_model(chart)`，调用 `house_cusp_antiscia(chart)`，经 `zodiac_sign_name` 生成十二宫头的源黄经、映点/对映点黄经、星座与落宫文本；`summary` 如 `宫头映点 12 宫`，`entries` 如首条 `1宫 黄经 148.079° 映点 31.921° 金牛 8宫 对映点 211.921° 天蝎 2宫`；`WesternViewModel` 追加可选 `house_cusp_antiscia`，主程序在本命视图初始与每次重建后填充；LAP 新增只读 `state.house_cusp_antiscia`/`state.house_cusp_antiscia_list`；不改变页面、盘种、布局、绘制或截图；app 测试覆盖逐条/摘要文本与第一宫头黄经 NaN 错误；真实 LAP 读取 12 条；见 [ADR-0374](docs/adr/0374-app-house-cusp-antiscion-view-lap-state.md)；
- [x] 应用宫头赤纬位置视图及 LAP 语义状态：新增 `WesternHouseCuspDeclinationViewModel` 与 `make_western_house_cusp_declination_view_model(chart)`，调用 `house_cusp_declinations(chart)`，生成十二宫头的源黄经与赤道赤纬文本；`summary` 如 `宫头赤纬 12 宫`，`entries` 如首条 `1宫 黄经 148.079° 赤纬 12.141°`；`WesternViewModel` 追加可选 `house_cusp_declinations`，主程序在本命视图初始与每次重建后填充；LAP 新增只读 `state.house_cusp_declinations`/`state.house_cusp_declinations_list`；不改变页面、盘种、布局、绘制或截图；app 测试覆盖逐条/摘要文本与第一宫头黄经 NaN 错误；真实 LAP 读取 12 条；见 [ADR-0375](docs/adr/0375-app-house-cusp-declination-view-lap-state.md)；
- [x] 应用宫头赤纬相位视图及 LAP 语义状态：新增 `WesternHouseCuspDeclinationAspectViewModel` 与 `make_western_house_cusp_declination_aspect_view_model(chart, options)`，以默认 `HouseCuspDeclinationAspectOptions{}`（容许度 1.2°）调用 `house_cusp_declination_aspects(chart, options)`，经 `chart_point_name`/`declination_aspect_kind_name` 生成宫号、锚点、`平行`/`反平行`、两侧赤纬与偏差文本；`summary` 如 `宫头赤纬相位 24 条 · 容许 1.200°`，`entries` 如首条 `1宫 与 上升 平行 赤纬 12.141°/12.141° 容许 0.000°`；`WesternViewModel` 追加可选 `house_cusp_declination_aspects`，主程序在本命视图初始与每次重建后填充；LAP 新增只读 `state.house_cusp_declination_aspects`/`state.house_cusp_declination_aspects_list`；不改变页面、盘种、布局、绘制或截图；app 测试覆盖逐条/摘要文本与负 `orb_deg` 错误；真实 LAP 读取 24 条；见 [ADR-0376](docs/adr/0376-app-house-cusp-declination-aspect-view-lap-state.md)；
- [x] 应用映点/对映点相位视图及 LAP 语义状态：新增 `WesternAntiscionAspectViewModel` 与 `make_western_antiscion_aspect_view_model(chart, options)`，以默认 `AntiscionAspectOptions{}`（五项主相位默认容许度）调用 `antiscion_aspects(chart, options)`，经 `chart_point_name`/`antiscion_kind_name`/`aspect_name` 生成有序锚点对、`映点`/`对映点`、相位名、反射黄经、精确相位角、实际角距与偏差文本；`summary` 如 `映点相位 144 条`，`entries` 如首条 `太阳 与 月亮 映点 六合 反射黄经 301.078° 精确 60.000° 角距 54.377° 容许 5.623°`；`WesternViewModel` 追加可选 `antiscion_aspects`，主程序在本命视图初始与每次重建后填充；LAP 新增只读 `state.antiscion_aspects`/`state.antiscion_aspects_list`；不改变页面、盘种、布局、绘制或截图；app 测试覆盖逐条/摘要文本与负 `conjunction_deg` 错误；真实 LAP 读取 144 条；见 [ADR-0377](docs/adr/0377-app-antiscion-aspect-view-lap-state.md)；
- [x] 应用宫头映点/对映点相位视图及 LAP 语义状态：新增 `WesternHouseCuspAntiscionAspectViewModel` 与 `make_western_house_cusp_antiscion_aspect_view_model(chart, options)`，以默认 `HouseCuspAntiscionAspectOptions{}`（五项主相位默认容许度）调用 `house_cusp_antiscion_aspects(chart, options)`，经 `chart_point_name`/`antiscion_kind_name`/`aspect_name` 生成宫号、锚点、`映点`/`对映点`、相位名、反射黄经、精确相位角、实际角距与偏差文本；`summary` 如 `宫头映点相位 146 条`，`entries` 如首条 `1宫 与 木星 映点 刑相 反射黄经 31.921° 精确 90.000° 角距 83.087° 容许 6.913°`；`WesternViewModel` 追加可选 `house_cusp_antiscion_aspects`，主程序在本命视图初始与每次重建后填充；LAP 新增只读 `state.house_cusp_antiscion_aspects`/`state.house_cusp_antiscion_aspects_list`；不改变页面、盘种、布局、绘制或截图；app 测试覆盖逐条/摘要文本与负 `conjunction_deg` 错误；真实 LAP 读取 146 条；见 [ADR-0378](docs/adr/0378-app-house-cusp-antiscion-aspect-view-lap-state.md)；
- [x] 应用古典特殊度数视图及 LAP 语义状态：新增 `WesternSpecialDegreeViewModel` 与 `make_western_special_degree_view_model(chart)`，调用 `special_degree_positions(chart)`，按十曜、上升与中天顺序生成源黄经、星座名、星座内度数与 `陷度`/`慢病`/`增福` 标记文本；`summary` 如 `特殊度数 12 点`，`entries` 如首条 `太阳 黄经 238.922° 天蝎 28.922° 无`；`WesternViewModel` 追加可选 `special_degrees`，主程序在本命视图初始与每次重建后填充；LAP 新增只读 `state.special_degrees`/`state.special_degrees_list`；不改变页面、盘种、布局、绘制或截图；app 测试覆盖逐条/摘要文本与上升点黄经 NaN 错误；真实 LAP 读取 12 条；见 [ADR-0379](docs/adr/0379-app-special-degree-view-lap-state.md)；
- [x] 应用任意度数（以本命上升接入）与中天宫神星视图及 LAP 语义状态：新增 `WesternDegreeAlmutenViewModel` 与 `make_western_degree_almuten_view_model(chart, options)`，以默认 `DignityOptions{}` 用本命上升黄经调用 `almuten_of_degree` 并调用 `midheaven_almuten`，经 `sign_degree_text`/`classical_ruler_name` 生成上升、中天两点的星座/度数与并列宫神星文本；`summary` 如 `宫神星 2 点 · 夜盘`，`entries` 如 `上升 狮子 28°04′ 太阳`、`中天 双子 2°19′ 水星`；`WesternViewModel` 追加可选 `degree_almutens`，主程序在本命视图初始与每次重建后填充；LAP 新增只读 `state.degree_almutens`/`state.degree_almutens_list`；不改变页面、盘种、布局、绘制或截图；app 测试覆盖逐条/摘要文本与太阳黄经 NaN 错误；真实 LAP 读取 2 条；见 [ADR-0380](docs/adr/0380-app-degree-almuten-view-lap-state.md)；
- [x] 应用星历层尊贵合计视图及 LAP 语义状态：新增 `WesternEphemerisDignityTotalViewModel` 与 `make_western_ephemeris_dignity_total_view_model(provider, chart, options)`，以默认 `EphemerisDignityTotalOptions{}` 与显式 `NodeModel::TrueNode` 调用 `dignity_totals_with_ephemeris`，生成七古典行星必然/互容/偶然/合计文本与最高分行星摘要；`summary` 如 `星历合计 7 古典行星 · 最高 木星 15 分`，`bodies` 如 `太阳 必然 -5 · 互容 0 · 偶然 3 · 合计 -2`（偶然含节点与固定恒星项）；`WesternViewModel` 追加可选 `ephemeris_dignity_totals`，主程序在本命视图初始与每次重建后填充；LAP 新增只读 `state.ephemeris_dignity_totals`/`state.ephemeris_dignity_totals_list`；不改变页面、盘种、布局、绘制或截图；app 测试覆盖逐条/摘要文本与负节点容许度错误；真实 LAP 读取 7 条；见 [ADR-0381](docs/adr/0381-app-ephemeris-dignity-total-view-lap-state.md)；
- [x] 应用星历层偶然尊贵扩展视图及 LAP 语义状态：新增 `WesternEphemerisAccidentalDignityViewModel` 与 `make_western_ephemeris_accidental_dignity_view_model(provider, chart, options)`，以默认 `EphemerisAccidentalDignityOptions{}` 与显式 `NodeModel::TrueNode` 调用 `accidental_dignities_with_ephemeris`，生成七古典行星宫位/总分/分项文本与节点、三颗固定恒星黄经；`summary` 如 `星历偶然 · 最高 火星 4 分`，`points` 如 `北交点 黄经 345.270°`（5 点）；`WesternViewModel` 追加可选 `ephemeris_accidental_dignities`，主程序在本命视图初始与每次重建后填充；LAP 新增只读 `state.ephemeris_accidental_dignities`/`state.ephemeris_accidental_dignities_list`/`state.ephemeris_accidental_points`；不改变页面、盘种、布局、绘制或截图；app 测试覆盖逐条/摘要/点文本与负节点容许度错误；真实 LAP 读取 7 条与 5 点；见 [ADR-0382](docs/adr/0382-app-ephemeris-accidental-dignity-view-lap-state.md)；
- [x] 应用中世纪小限整盘旋转点视图及 LAP 语义状态：新增 `WesternMedievalProfectionPointsViewModel` 与 `make_western_medieval_profection_points_view_model(chart, target_jd_tdb, options)`，以默认 `MedievalProfectionOptions` 调用 `medieval_profection_at` 与 `medieval_profection_points`，生成十曜、上升与中天旋转点文本；`summary` 如 `小限旋转点 12 点 · 目标 0.000 岁 · 位移 0.000°`，`points` 如 `太阳 本命 238.922° 推进 238.922°`（12 条）；`ShellViews` 追加 `medieval_profection_points`，主程序与中世纪小限视图同处按共享目标时刻构建；LAP 新增只读 `state.medieval_profection_points`/`state.medieval_profection_points_list`；不改变页面、盘种、布局、绘制或截图；app 测试覆盖逐条/摘要文本与早于本命目标错误；真实 LAP 读取 12 条；见 [ADR-0383](docs/adr/0383-app-medieval-profection-points-view-lap-state.md)；
- [x] 应用中世纪小限上升/中天精确相位搜索视图及 LAP 语义状态：新增 `WesternMedievalProfectionAngleAspectViewModel` 与 `make_western_medieval_profection_angle_aspect_view_model(chart, options)`，以默认 `MedievalProfectionAspectOptions` 调用 `medieval_profection_angle_aspects(chart, options)`，经 `chart_point_name`/`aspect_name` 生成年龄、目标点、相位名与推进黄经文本；`summary` 如 `小限角点相位 135 条 · 年龄 0.000–100.000 岁`（无条目时 `小限角点相位 0 条`），`entries` 如 `年龄 0.000 岁 上升 合相 推进 148.079°`；`WesternViewModel` 追加可选 `medieval_profection_angle_aspects`，主程序在本命视图初始与每次重建后填充；LAP 新增只读 `state.medieval_profection_angle_aspects`/`state.medieval_profection_angle_aspects_list`；不改变页面、盘种、布局、绘制或截图；app 测试覆盖逐条/摘要文本与 `max_age_years=0` 错误；真实 LAP 读取 135 条；见 [ADR-0384](docs/adr/0384-app-medieval-profection-angle-aspect-view-lap-state.md)；
- [x] 应用中世纪小限行星目标精确相位搜索视图及 LAP 语义状态：新增 `WesternMedievalProfectionAspectViewModel` 与 `make_western_medieval_profection_aspect_view_model(chart, options)`，以默认 `MedievalProfectionAspectOptions` 调用 `medieval_profection_aspects(chart, options)`，经星体中文名/`aspect_name` 生成年龄、星体、相位名与推进黄经文本；`summary` 如 `小限行星相位 467 条 · 年龄 0.028–99.904 岁`（无条目时 `小限行星相位 0 条`），`entries` 如 `年龄 0.028 岁 太阳 刑相 推进 148.922°`；`WesternViewModel` 追加可选 `medieval_profection_aspects`，主程序在本命视图初始与每次重建后填充；LAP 新增只读 `state.medieval_profection_aspects`/`state.medieval_profection_aspects_list`；不改变页面、盘种、布局、绘制或截图；app 测试覆盖逐条/摘要文本与 `max_age_years=0` 错误；真实 LAP 读取 467 条；见 [ADR-0385](docs/adr/0385-app-medieval-profection-aspect-view-lap-state.md)；
- [x] 应用中世纪小限福点/精神点精确相位搜索视图及 LAP 语义状态：新增 `WesternMedievalProfectionLotAspectViewModel` 与 `make_western_medieval_profection_lot_aspect_view_model(chart, options)`，以默认 `MedievalProfectionAspectOptions` 调用 `medieval_profection_lot_aspects(chart, options)`，经 `lot_name`/`aspect_name` 生成年龄、目标点、相位名与推进黄经文本；`summary` 如 `小限福点相位 134 条 · 年龄 0.259–99.741 岁`（无条目时 `小限福点相位 0 条`），`entries` 如 `年龄 0.259 岁 精神点 合相 推进 155.858°`；`WesternViewModel` 追加可选 `medieval_profection_lot_aspects`，主程序在本命视图初始与每次重建后填充；LAP 新增只读 `state.medieval_profection_lot_aspects`/`state.medieval_profection_lot_aspects_list`；不改变页面、盘种、布局、绘制或截图；app 测试覆盖逐条/摘要文本与 `max_age_years=0` 错误；真实 LAP 读取 134 条；见 [ADR-0386](docs/adr/0386-app-medieval-profection-lot-aspect-view-lap-state.md)；
- [x] 应用中世纪小限七赫尔墨斯点精确相位搜索视图及 LAP 语义状态：新增 `WesternMedievalProfectionHermeticLotAspectViewModel` 与 `make_western_medieval_profection_hermetic_lot_aspect_view_model(chart, options)`，以默认 `MedievalProfectionAspectOptions` 调用 `medieval_profection_hermetic_lot_aspects(chart, options)`，经 `lot_name`/`aspect_name` 生成年龄、目标点、相位名与推进黄经文本；`summary` 如 `小限赫尔墨斯点相位 467 条 · 年龄 0.239–99.741 岁`（无条目时 `小限赫尔墨斯点相位 0 条`），`entries` 如 `年龄 0.239 岁 必然点 刑相 推进 155.264°`；`WesternViewModel` 追加可选 `medieval_profection_hermetic_lot_aspects`，主程序在本命视图初始与每次重建后填充；LAP 新增只读 `state.medieval_profection_hermetic_lot_aspects`/`state.medieval_profection_hermetic_lot_aspects_list`；不改变页面、盘种、布局、绘制或截图；app 测试覆盖逐条/摘要文本与 `max_age_years=0` 错误；真实 LAP 读取 467 条；见 [ADR-0387](docs/adr/0387-app-medieval-profection-hermetic-lot-aspect-view-lap-state.md)；
- [x] 应用龙首盘视图及 LAP 语义状态：新增 `WesternDraconicChartViewModel` 与 `make_western_draconic_chart_view_model(provider, chart)`，以显式 `NodeModel::TrueNode` 调用 `build_draconic_chart`，读取节点黄经与平移后的十曜、上升/中天黄经，经 `chart_point_name` 生成本命/龙首黄经文本；`summary` 如 `龙首盘 · 真交点 · 北交点 345.270° · 12 锚点`，`entries` 如首条 `太阳 本命 238.922° 龙首 253.652°`（12 条）；`WesternViewModel` 追加可选 `draconic_chart`，主程序在本命视图初始与每次重建后填充；LAP 新增只读 `state.draconic_chart`/`state.draconic_chart_list`；不改变页面、盘种、布局、绘制或截图；app 测试覆盖逐条/摘要文本与上升黄经 NaN 错误；真实 LAP 读取 12 条；见 [ADR-0388](docs/adr/0388-app-draconic-chart-view-lap-state.md)；
- [x] 应用泛音盘视图及 LAP 语义状态：新增 `WesternHarmonicChartViewModel` 与 `make_western_harmonic_chart_view_model(chart, harmonic = 5, options = {})`，以默认 `HarmonicChartOptions` 调用 `build_harmonic_chart(chart, harmonic, options)`，经 `chart_point_name`/`aspect_name` 生成 12 条锚点与相位文本；`summary` 如 `泛音盘 H5 · 12 锚点 · 22 相位`（锚点 `太阳 本命 238.922° 泛音 114.609°`，相位首条 `太阳 合相 水星 分离 7.186° 容许 7.186°`）；`WesternViewModel` 追加可选 `harmonic_chart`，主程序在本命视图初始与每次重建后以谐波数 5 填充；LAP 新增只读 `state.harmonic_chart`/`state.harmonic_chart_list`/`state.harmonic_chart_aspects`；不改变页面、盘种、布局、绘制或截图；app 测试覆盖逐条/摘要文本、谐波数 0 与上升黄经 NaN 错误；真实 LAP 读取 12 条锚点与 22 条相位；见 [ADR-0389](docs/adr/0389-app-harmonic-chart-view-lap-state.md)；
- [x] 应用中点表视图及 LAP 语义状态：新增 `WesternMidpointViewModel` 与 `make_western_midpoint_view_model(chart)`，调用 `chart_midpoints(chart)`，按 `midpoint_anchor_name`/`sign_degree_text` 生成十曜、上升与中天两两组合的 66 对中点轴文本（直接短弧中点与 180° 对点的黄经、星座度分与落宫）；`summary` 如 `中点表 66 对 · 12 锚点`，首条 `太阳/月亮 直接 242.811° 射手 2°48′ 4宫 对点 62.811° 双子 2°48′ 10宫`；`WesternViewModel` 追加可选 `midpoints`，主程序在本命视图初始与每次重建后填充；LAP 新增只读 `state.midpoints`/`state.midpoints_list`；不改变页面、盘种、布局、绘制或截图；app 测试覆盖逐条/摘要文本、66 条计数与宫头 NaN 错误；真实 LAP 读取 66 条；见 [ADR-0390](docs/adr/0390-app-midpoint-table-view-lap-state.md)；
- [x] 应用中点相位视图及 LAP 语义状态：新增 `WesternMidpointAspectViewModel` 与 `make_western_midpoint_aspect_view_model(chart, options = {})`，以默认 `MidpointAspectOptions`（1.5°、direct-only）调用 `midpoint_aspects(chart, options)`，经 `midpoint_anchor_name`/`aspect_name` 生成组成锚点、相位名、触发锚点、极点标记、中点黄经、分离角与容许度文本；`summary` 如 `中点相位 69 条 · 容许 1.500°`（`include_opposite=true` 时追加 ` · 含对点`），首条 `太阳/月亮 六合 冥王星 直接 中点 242.811° 分离 58.895° 容许 1.105°`；`WesternViewModel` 追加可选 `midpoint_aspects`，主程序在本命视图初始与每次重建后填充；LAP 新增只读 `state.midpoint_aspects`/`state.midpoint_aspects_list`；不改变页面、盘种、布局、绘制或截图；app 测试覆盖逐条/摘要文本、对点选项、负容许度与上升黄经 NaN 错误；真实 LAP 读取 69 条；见 [ADR-0391](docs/adr/0391-app-midpoint-aspect-view-lap-state.md)；
- [x] 应用扩展中点表视图及 LAP 语义状态：新增 `WesternExtendedMidpointViewModel` 与 `make_western_extended_midpoint_view_model(chart)`，调用 `chart_midpoints_extended(chart)`，按 `extended_midpoint_anchor_name`/`sign_degree_text` 生成十曜、上升、中天与七赫尔墨斯点两两组合的 171 对中点轴文本；`summary` 如 `扩展中点表 171 对 · 19 锚点`，首条 `太阳/月亮 直接 242.811° 射手 2°48′ 4宫 对点 62.811° 双子 2°48′ 10宫`；`WesternViewModel` 追加可选 `extended_midpoints`，主程序在本命视图初始与每次重建后填充；LAP 新增只读 `state.extended_midpoints`/`state.extended_midpoints_list`；不改变页面、盘种、布局、绘制或截图；app 测试覆盖逐条/摘要文本、171 条计数与宫头 NaN 错误；真实 LAP 读取 171 条；见 [ADR-0392](docs/adr/0392-app-extended-midpoint-table-view-lap-state.md)；
- [x] 应用扩展中点相位视图及 LAP 语义状态：新增 `WesternExtendedMidpointAspectViewModel` 与 `make_western_extended_midpoint_aspect_view_model(chart, options = {})`，以默认 `MidpointAspectOptions`（1.5°、direct-only）调用 `midpoint_aspects_extended(chart, options)`，经 `extended_midpoint_anchor_name`/`aspect_name` 生成组成锚点、相位名、触发锚点、极点标记、中点黄经、分离角与容许度文本；`summary` 如 `扩展中点相位 222 条 · 容许 1.500°`（`include_opposite=true` 时追加 ` · 含对点`），首条 `太阳/月亮 六合 冥王星 直接 中点 242.811° 分离 58.895° 容许 1.105°`；`WesternViewModel` 追加可选 `extended_midpoint_aspects`，主程序在本命视图初始与每次重建后填充；LAP 新增只读 `state.extended_midpoint_aspects`/`state.extended_midpoint_aspects_list`；不改变页面、盘种、布局、绘制或截图；app 测试覆盖逐条/摘要文本、对点选项、负容许度与上升黄经 NaN 错误；真实 LAP 读取 222 条；见 [ADR-0393](docs/adr/0393-app-extended-midpoint-aspect-view-lap-state.md)；
- [x] 应用中点与中点相位视图及 LAP 语义状态：新增 `WesternMidpointToMidpointAspectViewModel` 与 `make_western_midpoint_to_midpoint_aspect_view_model(chart, options = {})`，以默认 `MidpointToMidpointAspectOptions`（1.5°、不排除共锚、direct-only）调用 `midpoint_to_midpoint_aspects(chart, options)`，经 `midpoint_anchor_name`/`aspect_name` 生成两个中点组成锚点、相位名、极点标记、两中点黄经、间隔角与容许度文本；`summary` 如 `中点间相位 219 条 · 容许 1.500°`（`include_opposite=true` 时追加 ` · 含对点`，`exclude_shared_anchors=true` 时追加 ` · 排除共锚`），首条 `太阳/月亮 合相 月亮/水星 直接 中点 242.811°/242.093° 分离 0.719° 容许 0.719°`；`WesternViewModel` 追加可选 `midpoint_to_midpoint_aspects`，主程序在本命视图初始与每次重建后填充；LAP 新增只读 `state.midpoint_to_midpoint_aspects`/`state.midpoint_to_midpoint_aspects_list`；不改变页面、盘种、布局、绘制或截图；app 测试覆盖逐条/摘要文本、共锚排除与对点选项、负容许度与上升黄经 NaN 错误；真实 LAP 读取 219 条；见 [ADR-0394](docs/adr/0394-app-midpoint-to-midpoint-aspect-view-lap-state.md)；
- [x] 应用扩展中点与中点相位视图及 LAP 语义状态：新增 `WesternExtendedMidpointToMidpointAspectViewModel` 与 `make_western_extended_midpoint_to_midpoint_aspect_view_model(chart, options = {})`，以默认 `MidpointToMidpointAspectOptions`（1.5°、不排除共锚、direct-only）调用 `midpoint_to_midpoint_aspects_extended(chart, options)`，经 `extended_midpoint_anchor_name`/`aspect_name` 生成两个扩展中点组成锚点、相位名、极点标记、两中点黄经、间隔角与容许度文本；`summary` 如 `扩展中点间相位 1053 条 · 容许 1.500°`（`include_opposite=true` 时追加 ` · 含对点`，`exclude_shared_anchors=true` 时追加 ` · 排除共锚`），首条 `太阳/月亮 合相 太阳/必然点 直接 中点 242.811°/242.093° 分离 0.719° 容许 0.719°`；`WesternViewModel` 追加可选 `extended_midpoint_to_midpoint_aspects`，主程序在本命视图初始与每次重建后填充；LAP 新增只读 `state.extended_midpoint_to_midpoint_aspects`/`state.extended_midpoint_to_midpoint_aspects_list`；不改变页面、盘种、布局、绘制或截图；app 测试覆盖逐条/摘要文本、共锚排除与对点选项、负容许度与上升黄经 NaN 错误；真实 LAP 读取 1053 条；见 [ADR-0395](docs/adr/0395-app-extended-midpoint-to-midpoint-aspect-view-lap-state.md)；
- [x] 应用 90°盘与中点树视图及 LAP 语义状态：新增 `WesternDial90ViewModel` 与 `make_western_dial90_view_model(chart, options = {})`，以默认 `Dial90Options`（1.0°）调用 `dial90(chart, options)`，经 `chart_point_name`/`aspect_name` 生成 12 锚点盘位、硬相位接触与中点树图像文本；`summary` 如 `90°盘 12 锚点 · 3 接触 · 25 图像 · 容许 1.000°`，首条锚点 `太阳 黄经 238.922° 盘位 58.922°`，首条接触 `太阳 冲相 天王星 分离 179.455° 容许 0.545°`，首条树 `太阳 水星/天王星 刑相 中点 148.476° 盘位 58.476° 分离 90.446° 容许 0.446°`；`WesternViewModel` 追加可选 `dial90`，主程序在本命视图初始与每次重建后填充；LAP 新增只读 `state.dial90`/`state.dial90_list`/`state.dial90_contacts`/`state.dial90_midpoint_tree`；不改变页面、盘种、布局、绘制或截图；app 测试覆盖逐条/摘要文本、宽容许度、负容许度与上升黄经 NaN 错误；真实 LAP 读取 12 锚点、3 接触、25 图像；见 [ADR-0396](docs/adr/0396-app-dial90-midpoint-tree-view-lap-state.md)；
- [x] 应用 45°/22.5°折叠盘视图及 LAP 语义状态：新增 `WesternFoldedDialViewModel` 与 `make_western_folded_dial_view_model(chart, dial = MidpointDialKind::FortyFive, options = {})`，以默认 `MidpointDialOptions`（1.0°）调用 `midpoint_dial(chart, dial, options)`，经 `chart_point_name` 生成 12 锚点盘位、数值精确角接触与中点树图像文本；`summary` 如 `45°折叠盘 12 锚点 · 3 接触 · 37 图像 · 容许 1.000°`（22.5°盘为 `22.5°折叠盘`），首条锚点 `太阳 黄经 238.922° 盘位 13.922°`，首条接触 `太阳 天王星 精确 180.000° 分离 179.455° 容许 0.545°`，首条树 `太阳 水星/天王星 精确 90.000° 中点 148.476° 盘位 13.476° 分离 90.446° 容许 0.446°`；`WesternViewModel` 追加可选 `folded_dial`，主程序在本命视图初始与每次重建后以 45°盘填充；LAP 新增只读 `state.folded_dial`/`state.folded_dial_list`/`state.folded_dial_contacts`/`state.folded_dial_midpoint_tree`；不改变页面、盘种、布局、绘制或截图；app 测试覆盖逐条/摘要文本、22.5°盘、非法盘种、负容许度与上升黄经 NaN 错误；真实 LAP 读取 12 锚点、3 接触、37 图像；见 [ADR-0397](docs/adr/0397-app-folded-dial-view-lap-state.md)；
- [x] 应用扩展 90°盘与中点树视图及 LAP 语义状态：新增 `WesternExtendedDial90ViewModel` 与 `make_western_extended_dial90_view_model(chart, options = {})`，以默认 `Dial90Options`（1.0°）调用 `dial90_extended(chart, options)`，经 `extended_midpoint_anchor_name`/`aspect_name` 生成 19 锚点盘位、硬相位接触与中点树图像文本；`summary` 如 `扩展 90°盘 19 锚点 · 5 接触 · 73 图像 · 容许 1.000°`，首条锚点 `太阳 黄经 238.922° 盘位 58.922°`，首条接触 `太阳 冲相 天王星 分离 179.455° 容许 0.545°`，首条树 `太阳 水星/天王星 刑相 中点 148.476° 盘位 58.476° 分离 90.446° 容许 0.446°`；`WesternViewModel` 追加可选 `extended_dial90`，主程序在本命视图初始与每次重建后填充；LAP 新增只读 `state.extended_dial90`/`state.extended_dial90_list`/`state.extended_dial90_contacts`/`state.extended_dial90_midpoint_tree`；不改变页面、盘种、布局、绘制或截图；app 测试覆盖逐条/摘要文本、宽容许度、负容许度与上升黄经 NaN 错误；真实 LAP 读取 19 锚点、5 接触、73 图像；见 [ADR-0398](docs/adr/0398-app-extended-dial90-midpoint-tree-view-lap-state.md)；
- [x] 应用扩展 45°/22.5°折叠盘视图及 LAP 语义状态：新增 `WesternExtendedFoldedDialViewModel` 与 `make_western_extended_folded_dial_view_model(chart, dial = MidpointDialKind::FortyFive, options = {})`，以默认 `MidpointDialOptions`（1.0°）调用 `midpoint_dial_extended(chart, dial, options)`，经 `extended_midpoint_anchor_name` 生成 19 锚点盘位、数值精确角接触与中点树图像文本；`summary` 如 `扩展 45°折叠盘 19 锚点 · 7 接触 · 135 图像 · 容许 1.000°`（22.5°盘为 `扩展 22.5°折叠盘`），首条锚点 `太阳 黄经 238.922° 盘位 13.922°`，首条接触 `太阳 天王星 精确 180.000° 分离 179.455° 容许 0.545°`，首条树 `太阳 月亮/福点 精确 45.000° 中点 193.501° 盘位 13.501° 分离 45.421° 容许 0.421°`；`WesternViewModel` 追加可选 `extended_folded_dial`，主程序在本命视图初始与每次重建后以 45°盘填充；LAP 新增只读 `state.extended_folded_dial`/`state.extended_folded_dial_list`/`state.extended_folded_dial_contacts`/`state.extended_folded_dial_midpoint_tree`；不改变页面、盘种、布局、绘制或截图；app 测试覆盖逐条/摘要文本、22.5°盘、非法盘种、负容许度与上升黄经 NaN 错误；真实 LAP 读取 19 锚点、7 接触、135 图像；见 [ADR-0399](docs/adr/0399-app-extended-folded-dial-view-lap-state.md)；
- [x] 应用戴维森时空盘视图及 LAP 语义状态：新增 `WesternViewModel::davison_rows` 与 `make_western_davison_view_model(provider, base_request, partner_request, options = {})`，取双方请求的显式 UT1 与地点调用 `build_davison_chart`，再以戴维森盘自身请求复用本命盘视图字段；`title` 为 `戴维森盘`、`subtitle` 为 `戴维森时空盘 · <宫制>`，五行信息为两盘 UT1、地点一/地点二与 `说明 UT1 时间中点 · 经纬度中点`；`ShellViews` 追加 `western_davison`，主程序在初始、输入重建、第二盘面板提交与清除 JD 覆盖等路径重建；LAP 新增只读 `state.davison`；不改变页面、盘种、布局、绘制或截图；app 测试核对标题/五行/请求与太阳黄经、第二盘 UT1 NaN 错误；真实 LAP 初始两盘相同、第二盘面板改为 2025-12-01 12:00:00 与北纬 10°/东经 20° 后 `state.davison` 更新；见 [ADR-0400](docs/adr/0400-app-davison-chart-view-lap-state.md)；
- [x] 应用马盘视图及 LAP 语义状态：新增 `WesternMarksViewModel`（`first`/`second`/`rows`/`footer`）与 `make_western_marks_view_model(provider, base_request, partner_request, options = {})`，分别建两张本命盘，以双方显式 UT1 与地点调用 `build_davison_chart` 得戴维森关系盘，再对两方各调用 `build_marks_chart(provider, 本命盘, 关系盘, options)`，以马盘自身请求复用 `make_western_view_model`；`first`/`second` 标题为 `第一方马盘`/`第二方马盘`、副标题为 `马盘 · <宫制>`，`rows` 六行（两方马盘 UT1 与马盘地点、关系盘 UT1、地点一/地点二、说明）；`ShellViews` 追加 `western_marks`，主程序在初始、输入重建、第二盘面板提交与清除 JD 覆盖等路径重建；LAP 新增只读 `state.marks`；不改变页面、盘种、布局、绘制或截图；app 测试核对标题/六行/请求/太阳黄经/两次中点公式、第二盘 UT1 NaN 错误；真实 LAP 初始两张马盘 UT1 2025-11-21 00:00:00，第二盘面板改为 2025-12-01 12:00:00 与北纬 10°/东经 20° 后第一方马盘 UT1 2025-11-23 15:00:00（北纬 2.5000°/东经 5.0000°）、第二方马盘 UT1 2025-11-28 21:00:00（北纬 7.5000°/东经 15.0000°）、关系盘 UT1 2025-11-26 06:00:00；见 [ADR-0401](docs/adr/0401-app-marks-chart-view-lap-state.md)；
- [x] 应用重置盘视图及 LAP 语义状态：新增 `WesternViewModel::relocation_rows` 与 `make_western_relocation_view_model(provider, natal, new_location)`，以已建本命盘与迁移地点调用 `build_relocation_chart`（保持本命请求的 TDB/UT1/TT 与 `ChartOptions`，仅换地点重算上升/中天、宫头与落宫），再以重置盘自身请求复用 `make_western_view_model`；`title` 为 `重置盘`、`subtitle` 为 `重置盘 · <宫制>`，`relocation_rows` 五行（本命地点、重置地点、上升与中天的本命/重置对照与说明）；`ShellViews` 追加 `western_relocation`；新增启动参数 `--relocation-latitude`/`--relocation-longitude`（未给出时沿用第一盘地点），主程序在初始与输入重建路径重建；LAP 新增只读 `state.relocation`；不改变页面、盘种、布局、绘制或截图；app 测试核对标题/五行/请求/升中与本命未改、同地点退化、非法纬度错误；真实 LAP 带 `--relocation-latitude 10 --relocation-longitude 20` 读到 `重置地点 北纬 10.0000° · 东经 20.0000°`、`上升 本命 狮子 28°04′ · 重置 处女 20°08′`、`中天 本命 双子 2°19′ · 重置 双子 21°02′`，默认启动重置地点 0°/0° 且上升/中天与本命相同；见 [ADR-0402](docs/adr/0402-app-relocation-chart-view-lap-state.md)；
- [x] 应用星体容许度与入相/出相视图及 LAP 语义状态：新增 `WesternPhasedAspectViewModel`（`summary`/`aspects`/`aspects_text`）与 `make_western_phased_aspect_view_model(chart, options = {})`，以默认 `PhasedAspectOptions`（Lilly 七政容许度、`Moiety`；三王默认 0 不参与）调用 `phased_aspects(chart, options)`，逐条生成 `第一星体中文名 相位中文名 第二星体中文名 入相/出相/无 分离 …° 偏差 …° 容许 …°`，`summary` 如 `十曜 · 星体容许度 · 11 条入相出相相位`；`WesternViewModel` 追加可选 `phased_aspects`，主程序在本命视图初始与每次重建后填充；LAP 新增只读 `state.phased_aspects`/`state.phased_aspects_list`；不改变页面、盘种、布局、绘制或截图；app 测试核对逐条文本/摘要、默认不含三王、`Sum` 选项与非有限黄经错误；真实 LAP 初始 11 条（首条 `太阳 合相 月亮 出相 分离 7.779° 偏差 7.779° 容许 13.500°`），星盘时刻改为 2025-12-01 12:00:00 后首条 `太阳 拱相 月亮 出相 分离 131.137° 偏差 11.137° 容许 13.500°`；见 [ADR-0403](docs/adr/0403-app-phased-aspects-view-lap-state.md)；
- [x] 应用宫头之间入相/出相语义视图及只读 LAP 语义状态：新增 `make_western_house_cusp_phased_aspect_view_model(chart, orbs = {})`（复用 `WesternPhasedAspectViewModel`），以 `house_cusp_phased_aspects` 生成 `第N宫头 相位名 第M宫头 入相/出相 分离 X° 偏差 Y°` 文本与 `12 宫头 · 相位容许度 · N 条入相出相相位` 摘要；`WesternViewModel` 追加可选 `house_cusp_phased_aspects`，主程序本命视图初始与每次重建后构建（失败打印 `宫头之间入相出相视图失败` 并留空）；LAP 新增只读 `state.house_cusp_phased_aspects`/`state.house_cusp_phased_aspects_list`；不改既有星体/恒星入相出相视图与状态、页面、盘种、布局、绘制或截图；app 测试（逐条/摘要/NaN 宫头/自定义 orbs）与真实 LAP（42 条、1668 字符、启动 7.96 秒）验证；见 [ADR-0454](docs/adr/0454-app-house-cusp-phased-aspect-view-lap-state.md)；
- [x] 应用固定恒星赤纬/黄纬平行反平行视图及 LAP 语义状态：新增 `WesternFixedStarDeclinationAspectViewModel`、`WesternFixedStarLatitudeAspectViewModel`、`WesternFixedStarPairDeclinationAspectViewModel`、`WesternFixedStarPairLatitudeAspectViewModel` 与四个 `make_western_fixed_star_*_view_model`（恒星-锚点取 `chart`、恒星之间取 `jd_tdb`，默认 `orb_deg=1.2°`），调用 `fixed_star_declination_aspects`、`fixed_star_latitude_aspects`、`fixed_star_pair_declination_aspects`、`fixed_star_pair_latitude_aspects`；`summary` 如 `60 颗固定恒星 · 12 锚点 · 容许 1.200° · 30 条赤纬平行反平行` 与 `60 颗固定恒星 · 容许 1.200° · 74 对赤纬平行反平行`，`aspects` 如 `Acubens 平行 上升 恒星赤纬 11.757° 锚点赤纬 12.141° 偏差 0.383°`、`Achernar 反平行 Megrez 赤纬 -57.107°/56.885° 偏差 0.222°`；`WesternViewModel` 追加四个可选字段；主程序在本命视图初始与每次重建后填充；LAP 新增 8 个只读状态（四组摘要与列表）；不改变页面、盘种、布局、绘制或截图；app 测试以 `orb_deg=30.0` 核对逐条文本/摘要与负 orb 错误；真实 LAP 初始赤纬 30 条、黄纬 24 条、恒星之间赤纬 74 对、恒星之间黄纬 59 对，星盘时刻改为 2025-12-01 12:00:00 后黄纬变 26 条且列表更新；见 [ADR-0404](docs/adr/0404-app-fixed-star-declination-latitude-views-lap-state.md)；
- [x] 应用真太阳时/平太阳时/均时差视图及 LAP 语义状态：新增 `WesternSolarTimeViewModel`（六个数值字段、`summary`/`rows`/`rows_text`）与 `make_western_solar_time_view_model(chart)`，依次调用 `apparent_solar_time(chart)`、`mean_solar_time(chart)` 与 `equation_of_time(chart)`；`summary` 如 `真太阳时 0.237 时 · 平太阳时 0.000 时 · 均时差 0.237 时`，三行 `rows` 为 `真太阳时`（`时角 183.552° · 0.237 时`）、`平太阳时`（`0.000 时`）、`均时差`（`0.237 时 · 3.552° · 14.207 分`）；`WesternViewModel` 追加可选 `solar_time`；主程序在本命视图初始与每次重建后填充；LAP 新增只读 `state.solar_time`/`state.solar_time_list`；不改变页面、盘种、布局、绘制或截图；app 测试核对六个数值字段/摘要/三行与负值非有限 GAST 错误；真实 LAP 初始 `真太阳时 0.237 时 · 平太阳时 0.000 时 · 均时差 0.237 时`，星盘时刻改为 2025-12-01 12:00:00 后 `真太阳时 12.181 时 · 平太阳时 12.000 时 · 均时差 0.181 时`；见 [ADR-0405](docs/adr/0405-app-solar-time-view-lap-state.md)；
- [x] 应用恒星黄道（ayanamsa）视图及 LAP 语义状态：新增 `WesternSiderealChartViewModel`（`system`/`kind`/`ayanamsa_deg`/`ayanamsa_speed_deg_per_day`/`summary`/`entries`/`entries_text`）与 `make_western_sidereal_chart_view_model(chart, system = FaganBradley, kind = True)`，调用 `western::sidereal_chart(chart, system, kind)`；`summary` 如 `恒星黄道 · Fagan/Bradley · 真 · 黄经偏移 25.103° · 12 锚点`，`entries` 如 `太阳 本命 238.922° 恒星 213.819°`；`WesternViewModel` 追加可选 `sidereal_chart`；新增启动参数 `--ayanamsa-system`（`fagan-bradley`/`lahiri`）与 `--ayanamsa-kind`（`true`/`mean`），主程序在本命视图初始与每次重建后填充；LAP 新增只读 `state.sidereal_chart`/`state.sidereal_chart_list`；主盘仍为热带盘；不改变页面、盘种、布局、绘制或截图；app 测试核对字段/摘要/12 条文本、Lahiri + Mean、非法体系与已标记恒星盘错误；真实 LAP 默认 `Fagan/Bradley · 真 · 黄经偏移 25.103°`（首条 `太阳 本命 238.922° 恒星 213.819°`），`--ayanamsa-system lahiri --ayanamsa-kind mean` 读到 `Lahiri · 平 · 黄经偏移 24.219°`（首条 `太阳 本命 238.922° 恒星 214.703°`）；见 [ADR-0406](docs/adr/0406-app-sidereal-chart-view-lap-state.md)；
- [x] 应用 Spica 定义动态 ayanamsa 恒星黄道视图及只读 LAP 语义状态：新增 `WesternSpicaSiderealChartViewModel` 与 `make_western_spica_sidereal_chart_view_model(provider, chart)`，调用 `spica_sidereal_chart`，生成 12 条 `锚点 本命 X° 恒星 Y°` 文本与 `恒星黄道 · Spica 定义 · 黄经偏移 N.NNN° · 12 锚点` 摘要；`WesternViewModel` 追加可选 `spica_sidereal_chart`，主程序本命视图初始与每次重建后构建；LAP 新增只读 `state.spica_sidereal_chart`/`state.spica_sidereal_chart_list`；既有恒星黄道（system/kind）视图/状态、页面、盘种、布局、绘制与截图不变；app 测试（桩 provider）与真实 LAP（启动 7.91 秒，24.199°，12 条 343 字符）验证；见 [ADR-0443](docs/adr/0443-app-spica-sidereal-view-lap-state.md)；
- [x] 应用地方空间线视图与 LAP 语义状态：新增 `WesternLocalSpaceViewModel` 与 `make_western_local_space_view_model(chart, options)`，以默认 `LocalSpaceOptions`（整圈 360°、步长 1°）调用 `local_space_lines`，生成十曜出生地方位角/高度与采样数文本（`太阳 方位 170.298° 高度 -69.781° 采样 361`）与 `lines_text`；`WesternViewModel` 追加可选 `local_space`，主程序在本命视图初始与每次重建后填充；LAP 新增只读 `state.local_space_lines`；不改变页面、盘种、布局、绘制或截图；app 测试覆盖 10 条逐条/汇总与出生纬度 90° 错误；真实 LAP 读取 10 条；见 [ADR-0331](docs/adr/0331-app-local-space-view-lap-state.md)；
- [x] 应用 Parans 视图与 LAP 语义状态：新增 `WesternParanViewModel` 与 `make_western_paran_view_model(chart, options)`，以默认 `ParanOptions`（纬度上限 89°）调用 `parans`，生成十曜地平角×子午角与地平角×地平角交点文本（`太阳 上升 × 月亮 中天 纬度 -12.345° 经度 67.890°`）与 `parans_text`（默认最多 270 条）；`WesternViewModel` 追加可选 `parans`，主程序在本命视图初始与每次重建后填充；LAP 新增只读 `state.parans`；不改变页面、盘种、布局、绘制或截图；app 测试覆盖逐条/汇总与非法纬度上限错误；真实 LAP 读取 `state.parans` 270 条；见 [ADR-0332](docs/adr/0332-app-parans-view-lap-state.md)；
- [x] 应用 Parans 纬度带与出生地筛选视图及 LAP 语义状态：新增 `WesternParanLatitudeViewModel` 与 `make_western_paran_latitude_view_model(chart, places, options)`，以默认 `ParanLatitudeProximityOptions`（纬度带上限 89°、地点容差 1°）调用 `paran_latitude_bands` 与 `paran_latitude_proximities`，生成 270 条与经度无关的纬度带文本（`土星 天底 × 海王星 下降 纬度 -88.544°`）与本命地点匹配文本（`地点 纬度 … 经度 … · 星体 角型 × 星体 角型 纬度 … · 距离 …° · 最近点 纬度 … 经度 …`）；`WesternViewModel` 追加可选 `paran_latitude`，主程序在本命视图初始与每次重建后填充；LAP 新增只读 `state.paran_latitude_bands` 与 `state.paran_latitude_proximities`；不改变页面、盘种、布局、绘制或截图；app 测试覆盖 270 条纬度带、默认空匹配、`orb_deg=90°` 全 270 条匹配、空地点与非法纬度上限错误；真实 LAP 读取 270 条纬度带（首条 `土星 天底 × 海王星 下降 纬度 -88.544°`）与空出生地匹配；见 [ADR-0333](docs/adr/0333-app-paran-latitude-view-lap-state.md)；
- [x] 应用 ACG 地图投影视图与 LAP 语义状态：新增 `WesternAcgMapViewModel` 与 `make_western_acg_map_view_model(chart, places, projection, viewport)`，调用 `astrocartography` 的 40 条线并以默认等距圆柱与默认 `MapViewport{}`（经度 -180°..180°、纬度 -80°..80°）调用 `project_map_path`/`project_map_point`，生成 `summary`、40 条线文本（`太阳 中天 179 点 起点 (0.9901, 1.0562) 终点 (0.9901, -0.0563)`，空线 `无采样点`）与地点投影文本（`地点 纬度 … 经度 … 投影 (x, y)`）；`WesternViewModel` 追加可选 `acg_map`，主程序在本命视图初始与每次重建后填充；LAP 新增只读 `state.acg_map`/`state.acg_map_lines`/`state.acg_map_locations`；不改变页面、盘种、布局、绘制或截图；app 测试覆盖等距/墨卡托、空地点与非法视口错误；真实 LAP 读取摘要、40 条线与地点投影；见 [ADR-0334](docs/adr/0334-app-acg-map-projection-view-lap-state.md)；
- [x] 应用 ACG 本地成角时间窗视图与 LAP 语义状态：新增 `WesternAcgTimingViewModel` 与 `make_western_acg_timing_view_model(provider, location, start_jd_tdb, end_jd_tdb, options)`，以默认 `AstrocartographyTimingOptions`（`orb_deg=1.0`、`scan_step_days=0.02`）调用 `astrocartography_time_windows`，生成 `summary`（如 `地点 纬度 0.000° 经度 0.000° · 窗口 2025-11-20 11:58:51–2025-11-21 11:58:51 UT1 · 容许度 1.000° · 扫描步长 0.020 天 · 39 条`）与窗口文本（`太阳 下降 精确 2025-11-20 17:45:44 UT1 窗口 2025-11-20 17:41:29–2025-11-20 17:49:59 UT1`），时间经 `ut1_jd_from_tdb`/`civil_from_ut1_jd` 转为 UT1 民用时；`WesternViewModel` 追加可选 `acg_timing`，主程序在本命视图初始与每次重建后以本命地点、本命时刻前后 0.5 天（1 天窗口）填充；LAP 新增只读 `state.acg_timing`/`state.acg_timing_windows`；不改变页面、盘种、布局、绘制或截图；app 测试覆盖 1 天窗口逐条/汇总与空区间错误；真实 LAP 读取 39 条时间窗；见 [ADR-0335](docs/adr/0335-app-acg-timing-view-lap-state.md)；
- [x] 应用太阳出没与 24 行星时视图及 LAP 语义状态：新增 `WesternPlanetaryHoursViewModel` 与 `make_western_planetary_hours_view_model(provider, target_jd_tdb, location, options)`，以默认 `SolarTimesOptions`（日出/日落高度 -0.8333°）调用 `solar_day_times`，按日出时刻 UT1 民用日期确定星期（未接入时区/DST）后调用 `planetary_hours`，生成摘要（地点、日出/日落/下一次日出/上中天 UT1、星期与日主、当前行星时）与 24 条行星时文本；`WesternViewModel` 追加可选 `planetary_hours`，主程序在本命视图初始与每次重建后以本命 TDB/地点填充；LAP 新增只读 `state.planetary_hours`/`state.planetary_hours_list`；不改变页面、盘种、布局、绘制或截图；app 测试覆盖摘要/24 条文本与极区错误；真实 LAP 读取 24 条行星时；见 [ADR-0336](docs/adr/0336-app-planetary-hours-view-lap-state.md)；
- [x] 应用月相时刻视图与 LAP 语义状态：新增 `WesternLunarPhaseViewModel` 与 `make_western_lunar_phase_view_model(provider, start_jd_tdb, end_jd_tdb)`，调用 `lunar_phase_times` 并将每个 TDB 时刻经 `ut1_jd_from_tdb`/`civil_from_ut1_jd` 转为 UT1 民用时文本；`summary` 如 `窗口 2025-11-05 23:58:51–2025-12-05 23:58:51 UT1 · 4 条月相时刻`，`phases` 如 `下弦 2025-11-12 05:28:09 UT1` 等；`WesternViewModel` 追加可选 `lunar_phases`，主程序在本命视图初始与每次重建后以本命时刻前后各 15 天（30 天窗口）填充；LAP 新增只读 `state.lunar_phases`/`state.lunar_phases_list`；不改变页面、盘种、布局、绘制或截图；app 测试覆盖 30 天窗口逐条/汇总与空区间错误；真实 LAP 读取 4 条月相时刻；见 [ADR-0337](docs/adr/0337-app-lunar-phase-view-lap-state.md)；
- [x] 应用星体升落与中天视图及 LAP 语义状态：新增 `WesternRiseSetViewModel` 与 `make_western_rise_set_view_model(provider, start_jd_tdb, end_jd_tdb, location, options)`，对 `kBodyOrder` 十曜逐个调用 `rise_set_events`（默认 `RiseSetOptions{}`，按星体采用公开阈值），事件名映射为升起/落下/上中天/下中天，时间经 `ut1_jd_from_tdb`/`civil_from_ut1_jd` 转为 UT1 民用时文本；`summary` 如 `地点 纬度 0.000° 经度 0.000° · 窗口 2025-11-20 11:58:51–2025-11-21 11:58:51 UT1 · 10 星体 · 39 条升落中天事件`，`events` 如首条 `太阳 落下 2025-11-20 17:49:17 UT1`；`WesternViewModel` 追加可选 `rise_set`，主程序在本命视图初始与每次重建后以本命时刻前后各 0.5 天（1 天窗口）填充；LAP 新增只读 `state.rise_set`/`state.rise_set_list`；不改变页面、盘种、布局、绘制或截图；app 测试覆盖 1 天窗口逐条/汇总与空区间错误；真实 LAP 读取 39 条升落事件；见 [ADR-0338](docs/adr/0338-app-rise-set-view-lap-state.md)；
- [x] 十二宫过宫、命宫与命度（量天尺；星案抽样回归）；
- [x] 十二人事宫宫名与由命宫起十二宫（`House` / `house_of` /
  `branch_of_house`）；
- [x] 紫气位置（GoodStar `methods.json` 口径；星案抽样回归）；
- [x] 最小排盘对象 `ChartRequest`/`Chart`：十一曜宿度/宫支/人事宫、命宫/命度与身宫/身度；
- [x] 七政计都取月远地点流派：`JiduModel` 末尾追加 `MeanApogee`；该模型下计都 = 月球平均远地点（与月孛同度）、罗睺 = 计都对宫（+180°），默认 `TrueNode` 与 `MeanNode` 结果不变；`build_chart` 接受该值，应用视图 footer 的计都文本追加“月远地点”；不新增星历、数据、页面或 LAP 字段；桩测试 `chart_test`；见 [ADR-0290](docs/adr/0290-qizheng-jidu-mean-apogee-model.md)；
- [x] 七政四余其余流派开关：`ChartOptions` 追加 `bool swap_luohou_jidu`（默认 false，为真时交换罗睺/计都）与 `YuebeiModel { MeanApogee, TrueApogee }`（月孛平/真远地点，默认 MeanApogee）；`build_chart` 校验并将罗睺/计都按基础点对宫分配、月孛按模型独立取远地点；默认结果不变，不新增星历、数据、页面或 LAP 字段；桩测试 `chart_test`；见 [ADR-0291](docs/adr/0291-qizheng-swap-luohou-jidu-and-yuebei-models.md)；
- [x] 月球真/平交点与平远地点（Meeus/IERS 平均要素、章动与黄道投影）；
- [x] 身宫/身度（默认太阴为身；可选生时逆酉；身度取太阴宿度）；
- [x] 七政命身宫度摘要：`BranchYinYang`/`branch_yin_yang`/`branch_yin_yang_name` 与 `PalaceDegree`/`LifeSelfSummary`/`life_self_summary`；独立输出命宫/身宫的宫支、宫支阴阳、宫主（命主/身主）、命度/身度（宿与入宿度）与宿度主（度主）；命主/身主取宫支主星，阴阳按宫支奇偶，不改变命度/身度坐标、身宫取法或恩难表；桩与真实 DE440s 测试；见 [ADR-0195](docs/adr/0195-qizheng-life-self-summary.md)；
- [x] 应用命宫/身宫宫度摘要视图及只读 LAP 语义状态：`ChartViewModel` 追加 `life_self_summary`、`life_self_lines`（2 条）与 `life_self_text`，由 `make_chart_view_model` 调用 `life_self_summary(chart)` 填充（查表失败留空、不影响排盘）；摘要如 `命宫 申 · 宫主 水 · 度主 水 · 身宫 卯 · 宫主 火 · 度主 日`，两条完整文本如 `命宫 申 阳 宫主 水 度主 水 参水 1.86 古度`；LAP 新增只读 `state.life_self`/`state.life_self_list`；不改变页面、盘种、布局、绘制或截图；app 测试独立拼装核对与真实 LAP（启动 7.90 秒）验证；见 [ADR-0439](docs/adr/0439-app-life-self-view-lap-state.md)；
- [x] 庙旺与升殿：GoodStar `dignity.json` 六状态（垣/庙/旺/乐/喜/怒）与多状态集合；新增 `DignityState::Dian`（殿）与带 `Mansion` 的 `dignity_set` 重载，按“宿度主等于本星”判定升殿（日月各四宿，四余不升殿）；两参数查表与 `Chart`/应用六状态输出不变；见 [ADR-0197](docs/adr/0197-qizheng-ascend-dignity.md)；
- [x] 应用七政升殿语义视图及只读 LAP 语义状态：`ChartViewModel` 追加 `dian_summary`、`dian_bodies` 与 `dian_text`，由 `make_chart_view_model` 对每颗星调用三参数 `dignity_set(body, palace, mansion)` 筛选 `DignityState::Dian`（按 `ChartBody` 顺序，如 `木 井`）；摘要 `升殿 N 曜` 或 `无升殿`；`BodyRow::dignity` 仍只显示六种宫支表状态；LAP 新增只读 `state.dian`/`state.dian_list`；不改变页面、盘种、布局、绘制或截图；app 测试独立筛选核对与真实 LAP（启动 7.91 秒）验证；见 [ADR-0441](docs/adr/0441-app-dian-dignity-view-lap-state.md)；
- [x] 恩难关系（GoodStar `life-helpers.json`；仅数据已有恩/难，四余随正曜）；
- [x] 五行生克与命宫恩用仇难：新增 `WuXingRelation`、`WuXingRelationSet`、`wuxing_relation_name`、`wuxing_generates`、`wuxing_overcomes`、`chart_body_wuxing`、`life_palace_wuxing` 与 `life_palace_wuxing_relations`；普通十宫按宫五行与五曜四余生克，午宫按太阳、未宫按太阴专表；五曜四余五行与四余随正曜，日、月不参与普通五行；不回填、不替换 GoodStar 恩难表；见 [ADR-0196](docs/adr/0196-qizheng-wuxing-life-palace-relations.md)；
- [x] 应用五行生克与命宫恩用仇难语义视图及只读 LAP 语义状态：`ChartViewModel` 追加 `wuxing_summary`、`wuxing_relations`（4 条）与 `wuxing_text`，由 `make_chart_view_model` 调用 `life_palace_wuxing_relations(chart.life.palace)` 生成（失败留空、不影响排盘）；摘要如 `命宫 申 水 · 恩 金 · 用 木、炁 · 仇 火、罗 · 难 土、计`，四条完整文本如 `恩 金` 等；LAP 新增只读 `state.wuxing_relations`/`state.wuxing_relations_list`；不改变页面、盘种、布局、绘制或截图；app 测试独立拼装核对与真实 LAP（启动 8.03 秒）验证；见 [ADR-0440](docs/adr/0440-app-wuxing-relations-view-lap-state.md)；
- [x] 大限起岁、命宫以后十一段年数、含命宫在内的十二段虚岁区间、盘面起岁环与虚岁年格（GoodStar `limits.json`；星案 31/39）；
- [x] 化曜（GoodStar `huayao.json`；18 年干化曜、24 表、四规则；应用整页全部显示；六十甲子纳音）；
- [x] 神煞 99 张表与七条规则（GoodStar `shensha.json`；`shensha` 六条 + 独立 `guaqi`；卦气需昼夜与日/月宫）；
- [x] 星格规则：导入 GoodStar `styles.json`（144 个命名星格、7 组参数化条目、古典出处），当前实现 144 条可由命盘或显式上下文判定的命名规则，以及参数化 7 组共 244 个实例（第一组“日月拱某宫、日月夹某宫”按十二人事宫与某星/某主展开 48 个：宫 24 吉 14、忌 10，星/主 24 吉 14、忌 10，见 [ADR-0115](docs/adr/0115-qizheng-star-patterns-sun-moon-houses.md) 与 [ADR-0121](docs/adr/0121-qizheng-star-patterns-sun-moon-stars.md)；日月拱夹某神煞 48 个（24 个神煞目标 × 拱/夹，吉 18、忌 30，见 [ADR-0119](docs/adr/0119-qizheng-star-patterns-sun-moon-shensha.md)）；命入某宫 11 个、身居某宫 11 个，吉 12、忌 10，见 [ADR-0116](docs/adr/0116-qizheng-star-patterns-ruler-houses.md)；财田官福妻嗣守/入某宫 67 个，吉 41、忌 26，见 [ADR-0117](docs/adr/0117-qizheng-star-patterns-house-lords.md)；财田官福妻嗣失躔垣/星殿垣 24 个，吉 12、忌 12，见 [ADR-0120](docs/adr/0120-qizheng-star-patterns-house-lords-dignity.md)；命临/身临神煞 35 个，吉 13、忌 22，见 [ADR-0118](docs/adr/0118-qizheng-star-patterns-life-self-shensha.md)）；命名规则第二批 14 条见 [ADR-0074](docs/adr/0074-qizheng-star-patterns-second-batch.md)，第三批 8 条见 [ADR-0077](docs/adr/0077-qizheng-star-patterns-third-batch.md)，第四批 9 条见 [ADR-0079](docs/adr/0079-qizheng-star-patterns-fourth-batch.md)，身居闲极补遗见 [ADR-0080](docs/adr/0080-qizheng-star-patterns-self-idle.md)，第五批 4 条见 [ADR-0082](docs/adr/0082-qizheng-star-patterns-fifth-batch.md)，第六批 5 条见 [ADR-0083](docs/adr/0083-qizheng-star-patterns-sixth-batch.md)，第七批 5 条见 [ADR-0084](docs/adr/0084-qizheng-star-patterns-seventh-batch.md)，第八批 4 条见 [ADR-0087](docs/adr/0087-qizheng-star-patterns-eighth-batch.md)，第九批 3 条见 [ADR-0088](docs/adr/0088-qizheng-star-patterns-ninth-batch.md)，第十批 3 条见 [ADR-0089](docs/adr/0089-qizheng-star-patterns-tenth-batch.md)，第十一批 3 条见 [ADR-0094](docs/adr/0094-qizheng-star-patterns-eleventh-batch.md)，第十二批 3 条见 [ADR-0096](docs/adr/0096-qizheng-star-patterns-twelfth-batch.md)，第十三批 2 条见 [ADR-0097](docs/adr/0097-qizheng-star-patterns-thirteenth-batch.md)，第十四批 2 条见 [ADR-0098](docs/adr/0098-qizheng-star-patterns-fourteenth-batch.md)，第十五批 3 条见 [ADR-0099](docs/adr/0099-qizheng-star-patterns-fifteenth-batch.md)，第十六批 3 条见 [ADR-0100](docs/adr/0100-qizheng-star-patterns-sixteenth-batch.md)，第十七批 3 条见 [ADR-0101](docs/adr/0101-qizheng-star-patterns-year-shensha.md)，第十八批 3 条见 [ADR-0102](docs/adr/0102-qizheng-star-patterns-more-year-shensha.md)，第十九批 3 条见 [ADR-0103](docs/adr/0103-qizheng-star-patterns-water-qi-ape.md)，第二十批 3 条见 [ADR-0104](docs/adr/0104-qizheng-star-patterns-sun-water-cloud.md)，第二十一批 3 条见 [ADR-0106](docs/adr/0106-qizheng-star-patterns-sun-moon-batch.md)，第二十二批 3 条见 [ADR-0107](docs/adr/0107-qizheng-star-patterns-all-regents-direction.md)，第二十三批 3 条见 [ADR-0108](docs/adr/0108-qizheng-star-patterns-wood-venus-batch.md)，第二十四批 2 条见 [ADR-0109](docs/adr/0109-qizheng-star-patterns-taiyi-doushao.md)，第二十五批 3 条见 [ADR-0110](docs/adr/0110-qizheng-star-patterns-linked-regents.md)，第二十六批 2 条见 [ADR-0111](docs/adr/0111-qizheng-star-patterns-new-moon.md)，第二十七批 2 条见 [ADR-0112](docs/adr/0112-qizheng-star-patterns-two-fork-boundary.md)，第二十八批 2 条见 [ADR-0113](docs/adr/0113-qizheng-star-patterns-bafang-jinmu.md)，第二十九批 2 条见 [ADR-0114](docs/adr/0114-qizheng-star-patterns-leading-sun-moon.md)；`qizheng::star_patterns(chart, StarPatternContext{月支, 昼夜, 年干, 年支, 时支})` 返回标准名与规则摘要（单参数重载等价于空上下文）；吉/忌/未分按来源篇名标注（144 条命命名为吉 58、忌 47、未分 39；244 个参数化展开实例为吉 124、忌 120），星格环与左栏摘要按绿/红/正文色显示（见 [ADR-0075](docs/adr/0075-qizheng-star-pattern-nature-colors.md)）；第十二批首次使用日月黄经月相判定，孤月独明/木月清贵在缺少月支、昼夜或黄经时不命中；强弱评价待后续；应用摘要见下一条；
- [x] 四柱与节气月历法：由地方民用时推算年/月/日/时柱；年柱以立春、月柱以十二节为界；晚子时 NextDay/SameDay 两种规则；节气沿用 tyme4cpp 北京时间口径，年份 2..3000；应用已通过“四柱用时”接入；
- [x] 西洋占星共享基础：`GeoLocation`、地球定向/IAU 2006 恒星时、真黄赤交角、上升/中天、Placidus、整宫制、Porphyry、Equal、Alcabitius、Campanus、Regiomontanus、Koch、Equal(MC)、Morinus、Topocentric、Vehlow、Meridian、Pullen SD、Pullen SR、Sripati、Krusinski、Savard-A、Carter Poli-Equatorial、APC、Natural Gradient、Horizontal、Sunshine（Treindl）、Sunshine（Makransky）二十四种宫制（Sunshine 需五参太阳赤纬重载；应用输入面板与 LAP 选择器仍只提供 Placidus/整宫制）；
- [x] 西洋高奎林 36 扇区：新增 `GauquelinSectorSet`、`gauquelin_sectors(last, obliquity, latitude)` 与 `gauquelin_sector_of(sectors, longitude)`；扇区 1 起于上升、10 起于中天、19 起于下降、28 起于天底，每象限按 Placidus 比例半日弧九等分（与 Placidus 宫头同一构造），沿黄经递减（日周运动）方向编号 1..36；输入校验与极区错误同 Placidus；不修改 `HouseSystem`、`Chart`、既有宫制、界面或 LAP；非星历桩测试；见 [ADR-0287](docs/adr/0287-western-gauquelin-sectors.md)；
- [x] 西洋高奎林扇区分区与统计：新增 `GauquelinZone`（Neutral/Plus）、`gauquelin_zone_name`、`gauquelin_sector_zone(sector)`（正区 1–3、10–12、19–21、28–30，其余中性区）、`GauquelinBodySector`、`GauquelinSectorStatistics` 与 `gauquelin_sector_statistics(chart)`（由 GAST/地点求 LAST 与 36 扇区边界，十曜扇区/分区、逐扇区计数与正区/中性区计数）；不读相位/宫头/速度、不调用星历、不修改 `Chart`/既有接口/界面/LAP；不含统计检验或应用环层；桩与真实 DE440s 测试；见 [ADR-0298](docs/adr/0298-western-gauquelin-sector-classification-statistics.md)；
- [x] 西洋宫制扩展：`HouseSystem` 新增 Porphyry、Equal、Alcabitius、Campanus、Regiomontanus；按公开宫制文献与球面几何自行推导实现，Campanus/Regiomontanus 由卯酉圈/天赤道 30° 分点的位置圈求黄道交点，Alcabitius 由上升点半日弧三分后按赤经投影；保留原 Placidus/整宫制行为与错误策略；领域测试以六组地点（含 65°N、南纬 33.9°）核对全部 12 宫头，阈值 `1e-4°`；三套构建、CTest 与 29 条 LAP 通过；应用仅增加宫制名称映射，选择器与截图不变；见 [ADR-0155](docs/adr/0155-western-house-systems-extension.md)；
- [x] 西洋本命盘领域：十曜视位置、±0.5 天中心差分速度/逆行、热带星座与度数、主相位与可选次相位、容许度、宫位落宫；
- [x] 西洋交点与平莉莉丝虚点领域：新增 `NodeModel`、`LunarPointKind`、`LunarPointPosition`、`LunarPointSet` 与 `lunar_point_positions`；显式选择真/平交点，返回北/南交点与平莉莉丝的黄经、±0.5 天中心差分速度、逆行、星座/度数与落宫；调用方显式提供 TDB 与 `HouseCusps`，provider 失败、宫头不覆盖或非法输入返回错误；新增 `lunar_point_name`；不改 `Chart`、相位、现有盘种、应用界面、LAP 或截图；桩与真实 DE440s 测试；见 [ADR-0158](docs/adr/0158-western-lunar-points.md)；
- [x] 七赫尔墨斯点领域：新增 `LotKind`、`LotPosition`、`LotSet`、`hermetic_lots` 与 `lot_name`；按公开昼夜公式计算福点、精神点、爱欲点、必然点、勇气点、胜利点、复仇点，返回黄经、星座/度数与落宫；昼夜沿用 `part_of_fortune` 的太阳几何高度判定；要求七颗古典星曜、上升点、宫头与地点有效；不改 `Chart`、相位、现有盘种、应用界面、LAP 或截图；桩与真实 DE440s 测试；见 [ADR-0159](docs/adr/0159-western-hermetic-lots.md)；
- [x] 自定义阿拉伯点（Lot）公式领域：新增 `LotOperandKind`、`LotOperand`、`CustomLotFormula`、`CustomLotResult` 与 `custom_lot(chart, formula)`；按三项公式（日生 `first + second − third`，`sect_flip=true` 且夜生时 `first + third − second`）计算一个自定义 Lot，操作数可为十曜/上升/中天（`ChartPoint`）或七赫尔墨斯点（`LotKind`，按需调用 `hermetic_lots` 并继承其前提）；返回昼夜判定、归一黄经、星座与落宫；昼夜判定沿用太阳几何高度，始终需要太阳黄经/黄纬、真黄赤交角、GAST 与地点；不调用星历、不改 `Chart`、既有 API、相位、盘种、界面或 LAP；不提供固定 177 项表；桩与真实 DE440s 测试；见 [ADR-0437](docs/adr/0437-western-custom-lot-formula.md)；
- [x] 独立中点表领域：新增 `MidpointAnchor`、`MidpointPosition`、`MidpointSet`、`chart_midpoints` 与 `midpoint_anchor_name`；十曜、上升、中天两两组合共 66 对，按与组合中点盘相同的较短弧规则给出 `direct`/`opposite` 极点、星座/度数与落宫；不改 `Chart`、相位、现有盘种、应用界面、LAP 或截图；桩与真实 DE440s 测试；见 [ADR-0160](docs/adr/0160-western-chart-midpoints.md)；
- [x] 含七赫尔墨斯点的扩展中点表：新增 `ExtendedMidpointAnchor`（19 锚点：十曜、上升、中天与七赫尔墨斯点）、`ExtendedMidpointPosition`、`ExtendedMidpointSet`、`chart_midpoints_extended` 与 `extended_midpoint_anchor_name`；按 `first < second` 枚举 171 对，沿用较短弧中点与对点规则，前 12 锚点的 66 对与 `chart_midpoints` 一致；需要 `hermetic_lots` 的全部输入（七古典行星、宫头、地球定向、真黄赤交角与地点）；不改 `MidpointAnchor`/`ChartPoint`、既有中点表、`hermetic_lots`、`Chart`、相位、现有盘种、应用界面、LAP 或截图；桩与真实 DE440s 测试；见 [ADR-0245](docs/adr/0245-western-extended-midpoints-with-hermetic-lots.md)；
- [x] 扩展中点相位：新增 `ExtendedMidpointAspect`、`ExtendedMidpointAspectSet` 与 `midpoint_aspects_extended`；复用 `MidpointAspectOptions` 与 `MidpointPole`；以 19 个扩展锚点的 171 个中点为被相位点，检查除组成锚点外的 17 个扩展锚点，五个主相位共用 `orb_deg`（默认 1.5°），`include_opposite` 可选 direct/opposite；需要 `hermetic_lots` 的输入，不要求宫头覆盖全部 171 个中点；不改 `midpoint_aspects`、`chart_midpoints_extended`、`hermetic_lots`、`Chart`、既有相位表、现有盘种、应用界面、LAP 或截图；桩与真实 DE440s 测试；见 [ADR-0246](docs/adr/0246-western-extended-midpoint-aspects.md)；
- [x] 中点与中点相位：新增 `MidpointToMidpointAspectOptions`、`MidpointToMidpointAspect`、`MidpointToMidpointAspectSet` 与 `midpoint_to_midpoint_aspects`；对 12 锚点 66 个较短弧中点两两求五主相位，`orb_deg` 默认 1.5°，默认包含共享组成锚点，`exclude_shared_anchors=true` 时仅保留四个锚点互异的组合；只读取十曜、上升与中天黄经，不要求宫头/速度/黄纬/定向，不改 `Chart`、既有中点表/中点相位/扩展中点 API、盘种、界面或 LAP；桩与真实 DE440s 测试；见 [ADR-0250](docs/adr/0250-western-midpoint-to-midpoint-aspects.md)；
- [x] 扩展中点与中点相位：新增 `ExtendedMidpointToMidpointAspect`、`ExtendedMidpointToMidpointAspectSet` 与 `midpoint_to_midpoint_aspects_extended`；复用 `MidpointToMidpointAspectOptions`；对 19 个扩展锚点（十曜、上升、中天与七赫尔墨斯点）的 171 个较短弧 direct 中点两两求五主相位，`orb_deg` 默认 1.5°，默认包含共享组成锚点，`exclude_shared_anchors=true` 时仅保留四个锚点互异的组合；需要 `hermetic_lots` 的输入与十曜/上升/中天黄经有限，不改 `Chart`、12 锚点中点间相位、扩展中点表/中点相位、盘种、界面或 LAP；桩与真实 DE440s 测试；见 [ADR-0252](docs/adr/0252-western-extended-midpoint-to-midpoint-aspects.md)；
- [x] 中点间 opposite 极点选项：`MidpointToMidpointAspectOptions` 追加 `include_opposite`（默认 false）；12 与 19 锚点的中点间相位结构追加 `MidpointPole pole`，结果集合追加 `include_opposite`；开启时同一对中点另列第一中点 direct 对第二中点 opposite 的独立相位（direct 先行，每对中点最多两条）；默认关闭时旧结果、数量、顺序与字段值不变；不改 `Chart`、既有中点表/中点相位/扩展中点 API、盘种、界面或 LAP；桩与真实 DE440s 测试；见 [ADR-0254](docs/adr/0254-western-midpoint-to-midpoint-opposite-pole.md)；
- [x] 扩展 90°盘与中点树：新增 `ExtendedDial90Position`、`ExtendedDial90Contact`、`ExtendedDial90MidpointPicture`、`ExtendedDial90TreeEntry`、`ExtendedDial90Set` 与 `dial90_extended`；复用 `Dial90Options`；以 19 个扩展锚点的盘面位置（模 90）、合/刑/冲硬相位接触与按焦点分组的 19×153 对中点树为输出；需要 `hermetic_lots` 的输入，不要求宫头覆盖全部扩展中点；不改 `dial90`、`chart_midpoints_extended`、`midpoint_aspects_extended`、`hermetic_lots`、`Chart`、现有盘种、应用界面、LAP 或截图；桩与真实 DE440s 测试；见 [ADR-0247](docs/adr/0247-western-extended-dial90-midpoint-tree.md)；
- [x] 扩展 45°/22.5°折叠盘：新增 `ExtendedMidpointDialPosition`、`ExtendedMidpointDialContact`、`ExtendedMidpointDialPicture`、`ExtendedMidpointDialTreeEntry`、`ExtendedMidpointDialSet` 与 `midpoint_dial_extended`；复用 `MidpointDialKind` 与 `MidpointDialOptions`；以 19 个扩展锚点的 45°/22.5° 盘面位置、盘面倍数数值接触与按焦点分组的中点树为输出；需要 `hermetic_lots` 的输入，不要求宫头覆盖全部扩展中点；不改 `midpoint_dial`、`dial90_extended`、`chart_midpoints_extended`、`midpoint_aspects_extended`、`hermetic_lots`、`Chart`、现有盘种、应用界面、LAP 或截图；桩与真实 DE440s 测试；见 [ADR-0248](docs/adr/0248-western-extended-folded-midpoint-dials.md)；
- [x] 西洋中点相位领域：新增 `MidpointAspectOptions`、`MidpointAspect`、`MidpointAspectSet` 与 `midpoint_aspects`；第三锚点对 66 个较短弧中点求五个主相位，排除组成锚点，默认容许度 1.5° 且可显式覆盖；不改 `Chart`、既有相位表、现有盘种、应用界面、LAP 或截图；桩与真实 DE440s 测试；见 [ADR-0165](docs/adr/0165-western-midpoint-aspects.md)；
- [x] 西洋中点对点独立相位：新增 `MidpointPole`，`MidpointAspectOptions::include_opposite` 默认 false；`MidpointAspect` 记录 `pole` 与实际的 direct/opposite 黄经，`MidpointAspectSet` 记录是否启用；启用后按中点对、触发点、direct 后 opposite 输出互补相位；不改默认 direct-only 结果、`Chart`、盘种、应用界面、LAP 或截图；桩与真实 DE440s 测试；见 [ADR-0211](docs/adr/0211-western-midpoint-opposite-aspects.md)；
- [x] 西洋 90°盘与中点树领域：新增 `Dial90Options`、`Dial90Position`、`Dial90Contact`、`Dial90MidpointPicture`、`Dial90TreeEntry`、`Dial90Set` 与 `dial90`；十二锚点取模 90°、默认 1.0°容许度的合/刑/冲接触，以及按焦点分组且排除焦点自身的中点图像；不改 `Chart`、既有中点表/中点相位、盘种、应用界面、LAP 或截图；桩与真实 DE440s 测试；见 [ADR-0199](docs/adr/0199-western-dial90-midpoint-tree.md)；
- [x] 西洋 45°/22.5°折叠中点盘：新增 `MidpointDialKind`、`MidpointDialOptions`、`MidpointDialPosition`、`MidpointDialContact`、`MidpointDialPicture`、`MidpointDialTreeEntry`、`MidpointDialSet` 与 `midpoint_dial`；45°/22.5°盘位置、盘面倍数接触（数值精确角）与中点树；不改 `Chart`、既有 `dial90`、盘种、应用界面、LAP 或截图；桩与真实 DE440s 测试；见 [ADR-0210](docs/adr/0210-western-midpoint-dials-45-225.md)；
- [x] 西洋法达（Firdaria）领域：新增 `FirdariaRuler`、`FirdariaNodePlacement`、`FirdariaOptions`、`FirdariaSubperiod`、`FirdariaMajorPeriod`、`FirdariaSet`、`FirdariaMoment`、`firdaria_periods`、`firdaria_at` 与 `firdaria_ruler_name`；实现七曜主周期与七等分子周期、昼夜序、南北交点位置、是否含节点与 1/2 轮选项；年长默认 365.2422 天且可覆写；不改 `Chart`、相位、现有盘种、应用界面、LAP 或截图；桩与真实 DE440s 测试；见 [ADR-0161](docs/adr/0161-western-firdaria.md)；
- [x] 西洋法达 AB 比例子周期：新增 `FirdariaSubperiodMethod`；`FirdariaOptions::subperiod_method` 默认 `Equal`、`FirdariaSet` 记录方法；`AbProportional` 要求含节点，行星主周期按本命九位主序列从主星轮转出九位参与者，每位按“主周期年数 × 参与者年数 / 75”加权；未开启节点细分时节点主周期不细分（开启后的口径见下条）；默认七等分结果不变；不改 `Chart`、相位、盘种、应用界面、LAP 或截图；桩与真实 DE440s 测试；见 [ADR-0212](docs/adr/0212-western-firdaria-ab-subperiods.md)；
- [x] 西洋法达节点主周期细分：新增 `FirdariaOptions::include_node_subperiods`（默认 false）与 `FirdariaSet::include_node_subperiods`；在 `Equal` 且开启时把南北交点主周期各分成七个等长子周期，从火星起沿迦勒底顺序循环（火星、太阳、金星、水星、月亮、土星、木星），北交点每段 3/7 年、南交点每段 2/7 年；当时 AB 与开启选项同时使用会返回错误（后由 ADR-0258 扩展）；旧默认结果与 `firdaria_at` 默认行为不变；不改 `Chart`、星历、盘种、应用界面、LAP 或截图；桩与真实 DE440s 测试；见 [ADR-0251](docs/adr/0251-western-firdaria-node-subperiods.md)；
- [x] 西洋法达 AB 节点主周期细分：`AbProportional` 与 `include_node_subperiods=true` 现在可以同时使用；节点主周期也按九位参与者比例分成九个子周期，从该节点主星起沿本命九位主序列循环，每段为“节点主周期年数 × 参与者法达年数 / 75”，九项之和等于节点主周期年数；经典七等分法的节点细分与默认结果不变；不改 `Chart`、星历、盘种、应用界面、LAP 或截图；桩与真实 DE440s 测试；见 [ADR-0258](docs/adr/0258-western-firdaria-ab-node-subperiods.md)；
- [x] 西洋法达第三层细分：新增 `FirdariaOptions::max_level`（默认 2，接受 1..3）、`FirdariaSet::max_level`、`FirdariaSubperiod::children` 与 `FirdariaMoment::subsubperiod`；`max_level=1` 只返回主周期、`2` 为既有 L1/L2、`3` 为每个 L2 再生成第三层：`Equal` 从 L2 主星起沿迦勒底顺序七等分，`AbProportional` 从 L2 主星起沿九位主序列按 75 年权重比例九等分；`firdaria_at` 返回命中的 `subsubperiod`；默认结果不变；不改 `Chart`、星历、盘种、应用界面、LAP 或截图；桩与真实 DE440s 测试；见 [ADR-0260](docs/adr/0260-western-firdaria-third-level.md)；
- [x] 西洋法达第四层细分：`FirdariaOptions::max_level` 接受 1..4（默认仍 2），`FirdariaMoment` 末尾追加 `subsubsubperiod`；`max_level=4` 时每个 L3 再按与其父层相同的规则递归生成第四层 `children`（`Equal` 七等分 / `AbProportional` 按九位参与者 75 年权重），末段对齐父周期终点；`firdaria_at` 在 L4 段返回 `subperiod`/`subsubperiod`/`subsubsubperiod`；1/2/3 的既有结果不变；不改 `Chart`、星历、盘种、应用界面、LAP 或截图；桩与真实 DE440s 测试；见 [ADR-0320](docs/adr/0320-western-firdaria-fourth-level.md)；
- [x] 西洋法达第五、六层细分：`FirdariaOptions::max_level` 接受 1..6（默认仍 2），`FirdariaMoment` 末尾追加 `deeper_subperiods`；`max_level=5/6` 时每个 L4/L5 按父层同一规则递归生成第五、六层 `children`（`Equal` 七等分 / `AbProportional` 九位比例，首段对齐父起点、末段对齐父终点）；`firdaria_at` 第 3..max_level 层逐层匹配，第三、四层仍写 `subsubperiod`/`subsubsubperiod`，第五、六层依次压入 `deeper_subperiods`；1..4 既有结果不变，`max_level=7` 报错；不改 `Chart`、既有 API 语义、星历、盘种、界面或 LAP；桩盘（Equal/AB 五、六层结构与路径）与真实 DE440s 测试；见 [ADR-0428](docs/adr/0428-western-firdaria-deeper-levels.md)；
- [x] 应用法达视图模型与 LAP 语义状态：新增 `WesternFirdariaViewModel` 与 `make_western_firdaria_view_model(chart, target_jd_tdb, options)`，以默认 `FirdariaOptions` 求目标时刻主/子周期摘要（目标年龄、昼夜、主/子周期区间；开启更高层级时追加第三层/第四层）与 9 个主周期表摘要；`ShellViews` 追加 `firdaria`，主程序在初始视图（星盘时刻，年龄 0）与每次输入重建（共享目标时刻，留空取星盘时刻）时构建，目标越界或失败时视图为空；LAP 新增只读 `state.firdaria` 与 `state.firdaria_periods`；不改变页面、盘种、布局、绘制或截图；app 测试覆盖出生/1 岁/节点主周期/越界/非法层级/`max_level=4`，真实 LAP 验证初始与目标注入后的状态；见 [ADR-0322](docs/adr/0322-app-firdaria-view-lap-state.md)；
- [x] 应用法达视图与只读 LAP 接入第五、六层：`WesternFirdariaViewModel` 追加 `subsubsubsubperiod_ruler`/`subsubsubsubsubperiod_ruler`；`make_western_firdaria_view_model` 对 `firdaria_at` 的 `deeper_subperiods` 追加“第五层”“第六层”摘要；主程序初始与每次重建以 `FirdariaOptions{max_level=6}` 构建法达视图，LAP `state.firdaria` 含第三至第六层；`state.firdaria_periods` 与页面、盘种、布局、绘制、截图不变；app 测试覆盖 `max_level=6`；真实 LAP 启动 7.80 秒含 `… 第五层 月亮 0.000–0.004 岁 · 第六层 月亮 0.000–0.001 岁`；见 [ADR-0429](docs/adr/0429-app-firdaria-deep-levels-lap-state.md)；
- [x] 应用小限视图模型与 LAP 语义状态：新增 `WesternProfectionViewModel` 与 `make_western_profection_view_model(chart, target_jd_tdb, options)`，以默认 `ProfectionOptions`（十二等分、顺行、365.2422 天/年）求目标时刻年度/月度/日度/时度小限摘要与 12 年表；`ShellViews` 追加 `profection`，主程序在初始视图（星盘时刻，年龄 0）与每次输入重建（共享目标时刻，留空取星盘时刻）时构建，目标早于本命或失败时视图为空；LAP 新增只读 `state.profection` 与 `state.profection_years`；不改变页面、盘种、布局、绘制或截图；app 测试覆盖出生/1 岁/12 年循环/十三等分+逆行/错误路径，真实 LAP 验证初始与目标注入后的状态；见 [ADR-0323](docs/adr/0323-app-profection-view-lap-state.md)；
- [x] 应用中世纪小限视图模型与 LAP 语义状态：新增 `WesternMedievalProfectionViewModel` 与 `make_western_medieval_profection_view_model(chart, target_jd_tdb, options)`，以默认 `MedievalProfectionOptions`（365.2422 天/年、从本命上升完整度数起、顺行）调用 `medieval_profection_at`，返回目标年龄、累计位移/推进星座度数与完成整年处的年主；`ShellViews` 追加 `medieval_profection`，主程序在初始视图与每次输入重建（共享目标时刻，留空取星盘时刻）时构建，目标早于本命或失败时视图为空；LAP 新增只读 `state.medieval_profection`；不改变页面、盘种、布局、绘制或截图；app 测试覆盖出生/1 年/2.5 年/30 年/Converse/显式起点/错误路径，真实 LAP 验证初始与目标注入后的状态；见 [ADR-0326](docs/adr/0326-app-medieval-profection-view-lap-state.md)；
- [x] 应用黄道释放视图模型与 LAP 语义状态：新增 `WesternZodiacalReleasingLevel`、`WesternZodiacalReleasingViewModel` 与 `make_western_zodiacal_releasing_view_model(chart, target_jd_tdb, lot, options)`，以固定 211 年调用 `zodiacal_releasing_from_chart`（默认福点起运、精神点可选），求目标时刻命中的 L1..L4 链与前 12 个 L1 周期（含 LB/角宫/峰值标记）；`ShellViews` 追加 `zodiacal_releasing`，主程序在初始视图与每次输入重建（共享目标时刻，留空取星盘时刻）时构建，目标早于本命、达到 211 年跨度末端或失败时视图为空；LAP 新增只读 `state.zodiacal_releasing` 与 `state.zodiacal_releasing_periods`；不改变页面、盘种、布局、绘制或截图；app 测试覆盖出生/1 年/210 年/211 年边界/Spirit/`max_level=3`/错误路径，真实 LAP 验证初始与目标注入后的状态；见 [ADR-0324](docs/adr/0324-app-zodiacal-releasing-view-lap-state.md)；
- [x] 应用希腊十年视图模型与 LAP 语义状态：新增 `WesternDecennialsLevel`、`WesternDecennialsViewModel` 与 `make_western_decennials_view_model(chart, target_jd_tdb, options)`，以固定 75.25 年调用 `decennials`，求目标时刻命中的 L1..L4 链与 7 个 L1 主周期（含起运统治者/起算规则/昼夜/受克标记/细分方式）；`ShellViews` 追加 `decennials`，主程序在初始视图与每次输入重建（共享目标时刻，留空取星盘时刻）时构建，目标早于本命、达到 75.25 年跨度末端或失败时视图为空；LAP 新增只读 `state.decennials` 与 `state.decennials_periods`；不改变页面、盘种、布局、绘制或截图；app 测试覆盖出生/1 年/75 年/75.25 年边界/`max_level=4`/显式起运主星/129 天周期/错误路径，真实 LAP 验证初始与目标注入后的状态；见 [ADR-0325](docs/adr/0325-app-decennials-view-lap-state.md)；
- [x] 西洋小限（Profections）领域：新增 `ProfectionRuler`、`ProfectionDirection`、`ProfectionOptions`、`ProfectionPeriod`、`ProfectionResult`、`profection_at` 与 `profection_ruler_name`；实现年龄 0 起的年度整宫小限、十二等分月度小限、每月份十二等分日度小限、可选起点与顺/逆计数方向；年长默认 365.2422 天且可覆写；不改 `Chart`、相位、现有盘种、应用界面、LAP 或截图；桩与真实 DE440s 测试；见 [ADR-0162](docs/adr/0162-western-profections.md) 与 [ADR-0168](docs/adr/0168-western-profections-daily.md)；
- [x] 西洋小限十三等分月/日：新增 `ProfectionDivision`（`TwelveEqual`/`ThirteenEqual`），`ProfectionOptions::division` 默认十二等分、`ProfectionResult::division` 记录口径；十三等分下一年十三等分月、每月十三等分日，第十三月/日重复年/月主星座，固定回归年与整宫计数不变；不改既有十二等分、`Chart`、应用界面、LAP 或截图；桩与真实 DE440s 测试；见 [ADR-0205](docs/adr/0205-western-profections-thirteen-divisions.md)；
- [x] 西洋小限时度：扩展 `ProfectionResult`（新增 `hour_index`、`hour`）与 `profection_at`，每个日度按 `division` 再等分 12 或 13 个时度（时度长度分别为 `year_days / 1728` 与 `year_days / 2197`），时度星座从日度星座起每份进一宫、第十三个时度重复当日星座，返回星座/守护星/整宫宫序/起止 TDB；默认与既有年/月/日结果不变；不修改 `Chart`、星历、盘种、界面、LAP 或截图；见 [ADR-0302](docs/adr/0302-western-hourly-profections.md)；
- [x] 西洋固定月长（28 天）小限：新增 `FixedMonthProfectionOptions`、`FixedMonthProfectionResult` 与 `fixed_month_profection_at(chart, target_jd_tdb, options)`；自本命起每 `days_per_month`（默认 28）天一月，月主星座从起点星座（默认本命上升）按顺/逆整宫每过一月推进一宫，月主取传统守护星；`completed_months`/`month_index`/`house` 与起止 TDB 明确；不使用年度小限年界，不改既有 `profection_at`；不调用星历、不修改 `Chart`、既有小限 API、应用界面、LAP 或截图；桩盘测试；见 [ADR-0278](docs/adr/0278-western-fixed-month-profections.md)；
- [x] 西洋固定日长（一日一宫）小限：新增 `FixedDayProfectionOptions`、`FixedDayProfectionResult` 与 `fixed_day_profection_at(chart, target_jd_tdb, options)`；自本命起每 `days_per_house`（默认 1）天推进一宫（一日一宫），日主星座从起点星座（默认本命上升）按顺/逆整宫每步推进一宫，日主取传统守护星；`completed_days`/`day_index`/`house` 与起止 TDB 明确；不使用年度小限年界，不改既有 `profection_at`；不调用星历、不修改 `Chart`、既有小限 API、应用界面、LAP 或截图；桩盘测试；见 [ADR-0282](docs/adr/0282-western-fixed-day-profections.md)；
- [x] 西洋太阳返照年/月小限：新增 `SolarProfectionOptions`、`SolarProfectionResult` 与 `solar_profection_at`；以 provider 太阳视黄经和 `find_return` 求太阳返照年界，以太阳相对本命推进 30° 求月界；支持可选起点与顺/逆方向；不修改 `Chart`、既有固定回归年小限、应用界面、LAP 或截图；真实 DE440s 测试；见 [ADR-0209](docs/adr/0209-western-solar-profections.md)；
- [x] 西洋太阳返照年等分月制（十二/十三等分）：`SolarProfectionMonthDivision` 新增 `SunAdvance`（默认）、`TwelveEqual`、`ThirteenEqual`；`SolarProfectionOptions` 末尾追加 `month_division`，`SolarProfectionResult` 末尾回显；`TwelveEqual`/`ThirteenEqual` 将实际太阳返照年等分 12/13 月（十三等分第十三月重复年主星座），月界按 `floor((目标−年起点)/月长)` 后按相邻月界校正、不加容差；新增 `solar_profection_month_division_name`；`SunAdvance` 既有结果不变；不修改 `Chart`、星历、界面或 LAP；真实 DE440s 测试；见 [ADR-0308](docs/adr/0308-western-solar-profection-equal-month-division.md)；
- [x] 西洋中世纪小限（连续度数小限）领域：新增 `MedievalProfectionOptions`、`MedievalProfectionResult` 与 `medieval_profection_at`；默认以本命上升为完整度数起点、每年连续推进 30°，`shift_deg` 为累计位移、`progressed_longitude_deg` 为推进黄经；年主仍按完成整年处的整宫星座与守护星给出，不随年内进入下一星座而改变；支持自定义起点/年长、显式顺/逆与缺上升但显式起点；不改 `Chart`、既有整宫小限、应用界面、LAP 或截图；桩与真实 DE440s 测试；见 [ADR-0198](docs/adr/0198-western-medieval-profections.md)；
- [x] 西洋中世纪连续度数小限命名起点：新增 `MedievalProfectionOrigin`（`Ascendant` 默认/`Midheaven`/`Fortune`/`Spirit`/`Sun`/`Moon`）与 `medieval_profection_origin_name`；`MedievalProfectionOptions` 追加 `origin`、`MedievalProfectionResult` 追加 `origin` 回显；未给显式黄经时按 `origin` 取上升/中天（须有限）、福点/精神点（`hermetic_lots`）或太阳/月亮（本命黄经）；显式 `origin_longitude_deg` 保留，但与 `origin != Ascendant` 冲突报错；不调用星历、不改 `Chart`、既有默认结果、盘种、界面或 LAP；桩盘（六种起点、冲突/缺来源错误、名称表）与真实 DE440s 测试；见 [ADR-0432](docs/adr/0432-western-medieval-profection-origins.md)；
- [x] 中世纪小限精确相位搜索：新增 `MedievalProfectionAspectOptions`、`MedievalProfectionAspect` 与 `medieval_profection_aspects`；沿用中世纪连续度数小限的 30°/年推进（默认本命上升或显式起点，`Converse` 逆行），对七古典行星与合/六合/刑/拱/冲五主相位解析求 `origin ± 30 × age ≡ planet ± exact (mod 360)`；返回 `[0, max_age_years]` 内全部事件（`max_age_years` 默认 100，`year_days` 默认 365.2422），按年龄/body/aspect 排序；事件含 `age_years`/`jd_tdb`/`progressed_longitude_deg`；只读取本命时刻、七古典黄经与（默认）上升点；不修改既有 API/`Chart`；桩与真实 DE440s 测试；见 [ADR-0238](docs/adr/0238-western-medieval-profection-aspects.md)；
- [x] 中世纪小限整盘旋转点列表：新增 `MedievalProfectionPoint` 与 `medieval_profection_points`；复用 `medieval_profection_at` 的 `shift_deg`，把本命十曜（含天王、海王、冥王）、上升与中天统一按连续度数位移旋转并归一到 `[0, 360)`；结果按 `ChartPoint` 枚举序排列共 12 项（前 10 项与 `kBodyOrder` 同序，随后上升、中天），每项含 `natal_longitude_deg` 与 `progressed_longitude_deg`；十曜须齐全且黄经有限、上升/中天须有限，否则返回 `medieval profection points` 上下文错误；只读取本命时刻、十曜黄经、上升/中天与选项，不旋转宫头或其他虚点，不调用星历、不修改 `Chart`；桩与真实 DE440s 测试；见 [ADR-0239](docs/adr/0239-western-medieval-profection-points.md)；
- [x] 中世纪小限上升/中天精确相位搜索：新增 `MedievalProfectionAngleAspect` 与 `medieval_profection_angle_aspects`；复用 `MedievalProfectionAspectOptions`（默认年长 365.2422、上限 100 年、可选起点与顺/逆方向），对本命上升与中天两目标解析求 `origin ± 30 × age ≡ angle ± exact (mod 360)`，合/冲只取一次、六合/刑/拱取 ± 双向；返回 `[0, max_age_years]` 内全部事件，按年龄、`point`、`aspect` 排序；事件含 `point`/`aspect`/`age_years`/`jd_tdb`/`progressed_longitude_deg`；上升与中天均须有限（显式起点不豁免）；不要求七古典行星、宫头、速度、黄纬、相位表、地点或地球定向，不调用星历、不修改 `Chart`；桩与真实 DE440s 测试；见 [ADR-0240](docs/adr/0240-western-medieval-profection-angle-aspects.md)；
- [x] 中世纪小限福点/精神点精确相位搜索：新增 `MedievalProfectionLotAspect` 与 `medieval_profection_lot_aspects`；复用 `MedievalProfectionAspectOptions`，目标为本命福点（`part_of_fortune`）与精神点（镜像 `2×上升−福点`）；对两目标与合/六合/刑/拱/冲五主相位解析求 `origin ± 30 × age ≡ lot ± exact (mod 360)`，返回 `[0, max_age_years]` 事件，按年龄、`lot`、`aspect` 排序；需要太阳/月亮、上升、地球定向、真黄赤交角与地点有效；不修改 `Chart` 与既有 API；桩与真实 DE440s 测试；见 [ADR-0243](docs/adr/0243-western-medieval-profection-lot-aspects.md)；
- [x] 中世纪小限七赫尔墨斯点精确相位搜索：新增 `medieval_profection_hermetic_lot_aspects`，复用 `MedievalProfectionAspectOptions` 与 `MedievalProfectionLotAspect`；目标取 `hermetic_lots` 的七个点，对五主相位解析求 `origin ± 30 × age ≡ lot ± exact (mod 360)`，按年龄/`lot`/`aspect` 排序；需要七古典行星、上升、宫头、地球定向、真黄赤交角与地点；不修改既有两点接口；桩与真实 DE440s 测试；见 [ADR-0244](docs/adr/0244-western-medieval-profection-hermetic-lot-aspects.md)；
- [x] 西洋黄道释放（Zodiacal Releasing）基础领域：新增 `ZodiacalReleasingOptions`、`ZodiacalReleasingPeriod`、`ZodiacalReleasingSet` 与 `zodiacal_releasing`；实现显式起运时间/黄经的 L1/L2、十二星座小年表、211 单位满圈后的 LB、末段截断、`max_level` 1/2 与 360 天或自定义年长；不改 `Chart`、现有盘种、应用界面、LAP 或截图；桩与真实 DE440s 测试；见 [ADR-0169](docs/adr/0169-western-zodiacal-releasing.md)；
- [x] 西洋黄道释放 L3/L4 深层：`max_level` 扩展到 1..4；L2/L3/L4 递归子周期，各层沿用十二星座小年、211 单位 LB、对宫跳转与末段截断；默认仍为 2，L1/L2 结果不变；`max_level=5` 报错；不改 `Chart`、现有盘种、应用界面、LAP 或截图；桩与真实 DE440s 测试；见 [ADR-0178](docs/adr/0178-western-zodiacal-releasing-deeper-levels.md)；
- [x] 西洋黄道释放自动起运：新增 `zodiacal_releasing_from_chart(chart, lot, span_years, options)`；起运时刻取本命 TDB，福点复用 `part_of_fortune`，精神点取福点关于上升点的镜像；福点与精神点同星座且从精神点起运时，生效起点前移 30°；`lot` 只接受 Fortune/Spirit；不改 `Chart`、现有盘种、应用界面、LAP 或截图；桩与真实 DE440s 测试；见 [ADR-0179](docs/adr/0179-western-zodiacal-releasing-lot-start.md)；
- [x] 西洋黄道释放峰值/角宫：`ZodiacalReleasingPeriod` 新增 `is_angular` 与 `is_peak`；`zodiacal_releasing_from_chart` 以本命福点为锚点，对 L1..L4 每个周期标记（1/4/7/10 为角宫，第十宫为 peak）；显式 `zodiacal_releasing` 字段保持 false；不改周期长度/LB/起运、`Chart`、盘种、应用界面、LAP 或截图；桩与真实 DE440s 测试；见 [ADR-0180](docs/adr/0180-western-zodiacal-releasing-peak-flags.md)；
- [x] 西洋黄道释放角宫分级与任意黄经起运：`ZodiacalReleasingPeriod` 末尾追加 `is_major`/`is_moderate`/`is_minor`（福点起 1/10、7、4）；新增 `zodiacal_releasing_from_chart_longitude(chart, start_longitude_deg, span_years, options)`；两个按盘起运函数以福点为锚标记 L1..L4，显式起运保持 false；不改周期长度/LB/起运规则、`Chart`、盘种、应用界面、LAP 或截图；桩与真实 DE440s 测试；见 [ADR-0188](docs/adr/0188-western-zodiacal-releasing-grades-and-explicit-start.md)；
- [x] 西洋黄道释放 LB 跳转目标变体：新增 `ZodiacalReleasingLoosingBond`（`Opposite` 默认 / `Trine`）与 `zodiacal_releasing_loosing_bond_name`；`ZodiacalReleasingOptions` 追加 `loosing_bond`、`ZodiacalReleasingSet` 回显；子周期满十二星座后 `Trine` 跳父星座起第四宫（本仓库自定，公开来源未指明两个三角宫位取哪一个），默认 `Opposite` 仍跳对宫，既有结果不变；L2..L4 生效、L1 无 LB；按盘起运两入口自动继承；不修改 `Chart`、星历、盘种、界面或 LAP；桩测试；见 [ADR-0304](docs/adr/0304-western-zodiacal-releasing-trine-loosing-bond.md)；
- [x] 西洋希腊十年（Decennials）基础领域：新增 `DecennialsOptions`、`DecennialsPeriod`、`DecennialsSet` 与 `decennials`；实现由本命七曜黄经与太阳高度判定的昼夜序列、光体起算、129 个月 L1 主周期、L2 小年月数、七主周期循环与末段截断、`max_level` 1/2 与 360 天或自定义分配年；不改 `Chart`、现有盘种、应用界面、LAP 或截图；桩与真实 DE440s 测试；见 [ADR-0170](docs/adr/0170-western-decennials.md)；
- [x] 西洋希腊十年 L3/L4：`DecennialsOptions::max_level` 扩为 1..4；L3/L4 从父周期主星起按同一 `sequence` 递归、标称长度 = 父周期标称 × 该曜小年 / 129，并截断到父周期实际终点与分析终点；默认 `max_level = 2` 与既有 L1/L2 结果不变；不修改 `Chart`、盘种、界面或 LAP；桩与真实 DE440s 测试；见 [ADR-0256](docs/adr/0256-western-decennials-l3-l4.md)；
- [x] 西洋希腊十年显式起算主星：`DecennialsOptions` 末尾追加 `std::optional<ClassicalRuler> first_ruler`（默认 nullopt 按宗派光体）；给出时以该古典主星为序列第一位、其余六曜按黄经从它起的顺行弧排序，可表达副光体/上升主星/首年小限主星等起算约定；`day_chart` 仍按太阳高度判定；非法枚举值与同经并列报错；默认结果不变；不修改 `Chart`、星历、盘种、界面或 LAP；桩与真实 DE440s 测试；见 [ADR-0259](docs/adr/0259-western-decennials-explicit-start-ruler.md)；
- [x] 西洋希腊十年起算规则推导：新增 `DecennialsStartRule`（`SectLight`/`OtherLight`/`PlanetAfterAscendant`/`AscendantRuler`/`ExplicitFirstRuler`）与 `decennials_start_rule_name`；在 `DecennialsOptions` 与 `DecennialsSet` 末尾追加 `start_rule`；另一光体取非宗派光体（不判断受克）、上升之后行星取上升度之后最小正弧的七古典行星（恰在上升度不计、并列或没有则报错）、上升主星取上升星座庙主（等价整宫首年小限主星）；`first_ruler` 显式给出时有效规则为 `ExplicitFirstRuler`，与推导规则冲突、`ExplicitFirstRuler` 缺 `first_ruler`、规则非法或需要上升度而上升度非有限时报错；默认宗派光体与既有显式结果不变；不修改 `Chart`、星历、盘种、界面或 LAP；桩与真实 DE440s 测试；见 [ADR-0262](docs/adr/0262-western-decennials-start-rules.md)；
- [x] 西洋希腊十年受克改用另一光体：`DecennialsStartRule` 末尾追加 `SectLightOrOtherIfAfflicted`，新增 `DecennialsAfflictionOptions`（与火星/土星合刑冲 3°、火土夹持 12°、夜生月亮太阳光束下 17°，可分别开关与覆盖）、`DecennialsOptions::affliction` 与 `DecennialsSet::sect_light_afflicted`；受克时 `first_ruler` 取另一光体，否则取宗派光体；容许度非法或与 `first_ruler` 并用报错；不读宫头/黄纬/速度/相位表、不调用星历、不修改 `Chart`/既有规则/盘种/界面/LAP；桩与真实 DE440s 测试；见 [ADR-0296](docs/adr/0296-western-decennials-sect-light-affliction.md)；
- [x] 西洋希腊十年 129 天周期细分变体：新增 `DecennialsSubdivision`（`Proportional` 默认 / `DayCycle`）、`decennials_subdivision_name`、`DecennialsOptions::subdivision` 与 `DecennialsSet::subdivision`；`DayCycle` 时 L1/L2 不变、L3/L4 子周期标称长度改为各曜小年天数（19/25/20/8/15/12/30，一周期 129 天）并按序列循环到父周期终点、末项截断（L4 通常为单个等于 L3 区间的子周期）；默认比例法与既有结果不变；非法枚举报错；不调用星历、不修改 `Chart`/盘种/界面/LAP；桩与真实 DE440s 测试；见 [ADR-0300](docs/adr/0300-western-decennials-day-cycle-subdivision.md)；
- [x] 西洋希腊十年 L1/L2 日周期变体：`DecennialsSubdivision` 追加 `DayCycleFromL2` 与 `DayCycleFromL1`；L2 起或 L1 起以各曜小年天数（19/25/20/8/15/12/30 天，合计 129 天）按同一 `sequence` 循环并截断到父周期终点；`DayCycleFromL1` 每个 L1 为 129 天、L2–L4 为日周期，`DayCycleFromL2` 的 L1 仍为 129 个月；既有 `Proportional`、`DayCycle` 与默认结果不变，主周期数上限按 L1 日周期估算；`decennials_subdivision_name` 追加“129 天周期（自 L2）”“129 天周期（自 L1）”；不改 `Chart`、星历、盘种、界面或 LAP；桩与真实 DE440s 测试；见 [ADR-0431](docs/adr/0431-western-decennials-day-cycle-l1-l2.md)；
- [x] 西洋相位格局基础领域：新增 `AspectPatternKind`、`AspectPattern`、`AspectPatternOptions`、`AspectPatternSet`、`aspect_patterns` 与 `aspect_pattern_name`；实现十曜黄经上的大三角、T 三角、大十字、Yod、风筝、神秘矩形与同星座星群，各相位容许度独立（默认六合 5°、刑/拱/冲 6°、梅花 3°）并可覆盖；不改 `Chart`、既有相位表、现有盘种、应用界面、LAP 或截图；桩与真实 DE440s 测试；见 [ADR-0171](docs/adr/0171-western-aspect-patterns.md)；
- [x] 西洋相位格局变体（摇篮与大六合）：`AspectPatternKind` 末尾追加 `Cradle` 与 `GrandSextile`；摇篮按四曜 1 冲 + 2 拱 + 3 六合检测（轴两曜 + 两支撑），大六合按六曜黄经排序相邻（含回绕）间隔 60° ± 六合容许度检测；沿用既有六合/拱/冲容许度选项，不新增字段；不改 `Chart`、既有相位表、现有盘种、应用界面、LAP 或截图；桩与真实 DE440s 测试；见 [ADR-0182](docs/adr/0182-western-aspect-pattern-variants.md)；
- [x] 西洋相位格局六合链（Sextile Chain）：`AspectPatternKind` 末尾追加 `SextileChain`；检测四曜端→中→中→端三条连续六合且两端对冲，不要求两条对角线拱相；完整 60° 排列时与摇篮同时报告；沿用既有六合/冲容许度选项，不新增字段；不改 `Chart`、既有相位表、现有盘种、应用界面、LAP 或截图；桩与真实 DE440s 测试；见 [ADR-0184](docs/adr/0184-western-aspect-sextile-chain.md)；
- [x] 西洋相位格局补遗（小三角、楔形、回旋镖 Yod、雷神之锤）：`AspectPatternKind` 末尾追加 `MinorGrandTrine`、`Wedge`、`BoomerangYod`、`ThorHammer`；`AspectPatternOptions` 末尾追加 `sesquiquadrate_orb_deg`（默认 2°）；检测四类格局并追加名称；不改 `Chart`、既有相位表、现有盘种、应用界面、LAP 或截图；桩与真实 DE440s 测试；见 [ADR-0186](docs/adr/0186-western-aspect-pattern-supplement.md)；
- [x] 西洋相位格局大五分相（Grand Quintile）：`AspectPatternKind` 末尾追加 `GrandQuintile`；`AspectPatternOptions` 追加可选 `quintile_orb_deg`（默认空不检测，有值须非负有限）；五曜黄经排序后相邻差（含首尾回绕 360°）都在 72° ± orb 内即闭合五条五分相，成员按 Body 枚举序；名称表加“大五分相”（15 项）；默认结果与既有 14 类一致；不修改 `Chart`、既有格局默认输出、界面或 LAP；非星历桩测试；见 [ADR-0288](docs/adr/0288-western-grand-quintile-pattern.md)；
- [x] 西洋相位格局谐波三角：`AspectPatternKind` 末尾追加 `QuintileTriangle` 与 `SeptileTriangle`；`AspectPatternOptions` 末尾追加可选 `biquintile_orb_deg` 与 `septile_orb_deg`（默认空不检测，有值须非负有限）；五分相三角为两曜五分相 72°、顶点与二者皆补五分相 144°（需 `quintile_orb_deg` 与 `biquintile_orb_deg` 同时非空），七分相三角为三曜两两相隔 1/7、2/7、3/7 周；同一三曜每类最多一条，成员顺序前者为五分相两曜再顶点、后者按 `Body` 枚举序；角点/虚点入口自动获得；不修改 `Chart`、既有格局默认输出、界面或 LAP；非星历桩测试与真实 DE440s 枚举分支；见 [ADR-0303](docs/adr/0303-western-quintile-septile-triangles.md)；
- [x] 西洋相位格局 Huber 格局族（可选）：`AspectPatternKind` 末尾追加 `Eye`、`IrritationTriangle`、`HardWedge`、`DominantTriangle`、`SmallLearningTriangle`、`MediumLearningTriangle`、`LargeLearningTriangle`、`SearchTriangle`、`IrritationRectangle`、`Trapeze`（名称表 27 项）；`AspectPatternOptions` 末尾追加 `include_huber_patterns`（默认 false）与 `semisextile_orb_deg`/`semisquare_orb_deg`（默认 2°，须有限非负）；开启后按三曜/四曜两两角距多重集检测（30° 用半六合、45° 用半刑、其余用既有容许度），成员按 `Body` 枚举序；默认结果与既有 17 类不变；角点/虚点入口自动获得；不修改 `Chart`、既有相位表、界面或 LAP；桩测试与真实 DE440s 枚举分支；见 [ADR-0307](docs/adr/0307-western-huber-aspect-patterns.md)；
- [x] 西洋相位格局虚点参与：新增 `AspectPatternMember`（十曜 + 六虚点）、`AspectPatternWithLunarPoints`、`AspectPatternWithLunarPointsSet` 与 `aspect_patterns_with_lunar_points(provider, chart, node_model, options)`；十曜 + 北/南交点、平/真莉莉丝、平/真近地点共 16 点，几何与 `AspectPatternOptions` 沿用 `aspect_patterns`，`min_stellium_bodies` 3..16、星群按 16 点分组；用 47 个 10 点子集覆盖设计复用 `aspect_patterns` 后映射成员并去重，星群单独计算；需要有限宫头与节点模型（虚点经 `lunar_point_positions`），不读取 `Chart::aspects`/角点/中点/恒星，不修改 `Chart`/既有格局/界面/LAP；桩盘含 8008 子集暴力枚举对照与真实 DE440s 测试；见 [ADR-0297](docs/adr/0297-western-aspect-patterns-with-lunar-points.md)；
- [x] 西洋相位格局宫头参与：新增 `AspectPatternHouseMember`（十曜 + 十二宫头，共 22 值）、`AspectPatternWithHouseCusps`、`AspectPatternWithHouseCuspsSet` 与 `aspect_patterns_with_house_cusps(chart, options)`；点位取十曜与 `chart.houses.cusp_longitudes_deg[0..11]`，不读取 `Chart::angles`；几何与 `AspectPatternOptions` 沿用 `aspect_patterns`，星群按 22 点分组，`min_stellium_bodies` 3..22；用 307 个 10 点覆盖子集复用 `aspect_patterns` 映射并去重，星群在 22 点单独计算；结果按类型/星座/points 排序；要求黄经与容许度合法；不调用星历、不改 `Chart`、既有格局 API、盘种、界面或 LAP；桩与真实 DE440s 测试；见 [ADR-0435](docs/adr/0435-western-aspect-patterns-with-house-cusps.md)；
- [x] 西洋相位格局七赫尔墨斯点参与：新增 `AspectPatternLotMember`（十曜 + 福点、精神点、爱欲点、必然点、勇气点、胜利点、复仇点，共 17 值）、`AspectPatternWithHermeticLots`、`AspectPatternWithHermeticLotsSet` 与 `aspect_patterns_with_hermetic_lots(chart, options = {})`；点位 = 十曜 + `hermetic_lots` 七点，继承其前提，`day_chart` 回显；几何/容许度沿用 `aspect_patterns`，星群按 17 点、`min_stellium_bodies` 3..17；用 66 个 10 点覆盖子集复用 `aspect_patterns` 映射去重，星群在 17 点单独计算；结果按类型/星座/points 排序；不调用星历、不改 `Chart`、既有格局 API、盘种、界面或 LAP；桩盘（`{Sun, Moon, Mercury}` 大三角、星群、十曜双向一致、错误路径）与真实 DE440s 测试；见 [ADR-0444](docs/adr/0444-western-aspect-patterns-with-hermetic-lots.md)；
- [x] 西洋相位格局四辅助点参与：新增 `AspectPatternAuxiliaryPointMember`（十曜 + 宿命点、反宿命点、东升点、西降点，共 14 值）、`AspectPatternWithAuxiliaryPoints`、`AspectPatternWithAuxiliaryPointsSet` 与 `aspect_patterns_with_auxiliary_points(chart, options = {})`；点位 = 十曜 + `auxiliary_points` 四点，继承其前提并回显当地恒星时/真黄赤交角/纬度；几何/容许度沿用 `aspect_patterns`，星群按 14 点、`min_stellium_bodies` 3..14；用 22 个 10 点覆盖子集复用 `aspect_patterns` 映射去重，星群在 14 点单独计算；结果按类型/星座/points 排序；不调用星历、不改 `Chart`、既有格局 API、盘种、界面或 LAP；桩盘（`{Sun, Mars, Neptune}` 大三角、十曜双向一致、错误路径）与真实 DE440s 测试；见 [ADR-0446](docs/adr/0446-western-aspect-patterns-with-auxiliary-points.md)；
- [x] 应用四辅助点参与相位格局语义视图及只读 LAP 语义状态：新增 `make_western_auxiliary_point_aspect_pattern_view_model(chart, options = {})`（调用 `aspect_patterns_with_auxiliary_points`，十曜 + 四辅助点 14 点，辅助点成员显示 `auxiliary_point_name` 名称）；`WesternViewModel` 追加可选 `auxiliary_point_aspect_patterns`，主程序本命视图初始与每次重建后构建（失败打印 `辅助点参与相位格局视图失败` 并留空）；LAP 新增只读 `state.auxiliary_point_aspect_patterns`；既有十曜/宫头/七赫尔墨斯点参与视图与状态、页面、盘种、布局、绘制和截图不变；app 测试（14 点桩盘大三角/摘要、NaN 宫头/GAST）与真实 LAP（109 条、2091 字符、启动 7.96 秒）验证；见 [ADR-0447](docs/adr/0447-app-auxiliary-point-aspect-pattern-view-lap-state.md)；
- [x] 西洋相位格局角点参与：新增 `AspectPatternWithAngles`、`AspectPatternWithAnglesSet` 与 `aspect_patterns_with_angles(chart, options)`；十曜 + 上升/中天共 12 个 `ChartPoint`，几何与 `AspectPatternOptions` 沿用 `aspect_patterns`（`min_stellium_bodies` 允许 3..12，星群按全部 12 点分组），成员角点排在十曜之后、结果去重并排序；纯十曜结果与 `aspect_patterns` 一致；不读取虚点/中点/宫头/恒星，不修改 `Chart`、既有格局、界面或 LAP；桩测试 `western_test`；见 [ADR-0293](docs/adr/0293-western-aspect-patterns-with-angles.md)；
- [x] 太阳出没与行星时领域：在 `qizheng/planetary_hours.hpp`（`qizheng_ephemeris` 目标）新增 `Weekday`、`SolarTimesOptions`、`SolarDayTimes`、`PlanetaryHour`、`PlanetaryHoursSet`、`weekday_name`、`solar_day_times` 与 `planetary_hours`；实现太阳日出/日落/下一次日出/上中天与 24 个不等长行星时（含日主与当前时）；默认太阳高度阈值 -0.8333° 可覆盖；需链接 `Qizheng::Ephemeris` 或 `Qizheng::Full`；不改 `Chart`、现有盘种、应用界面、LAP 或截图；桩与真实 DE440s 测试；见 [ADR-0172](docs/adr/0172-western-planetary-hours.md)；
- [x] 月相时刻领域：新增 `LunarPhaseKind`、`LunarPhaseEvent`、`lunar_phase_times` 与 `lunar_phase_name`；由日月视黄经差搜索新月 0°、上弦 90°、满月 180°、下弦 270°，按 0.25 天采样并二分细化，范围包含两端且窗口不超过 400 天；位于 `qizheng_core`，不依赖 UT1/TT；不改 `Chart`、相位表、现有盘种、应用界面、LAP 或截图；桩与真实 DE440s 测试；见 [ADR-0173](docs/adr/0173-western-lunar-phase-times.md)；
- [x] 西洋月相照明领域：新增 `MoonIllumination`（`elongation_deg`、`phase_angle_deg`、`illuminated_fraction`、`moon_distance_km`、`sun_distance_km`、`waxing`）与 `moon_illumination(provider, jd_tdb)`；按 Meeus《Astronomical Algorithms》第 48 章公式由日月地心视位置（黄经、黄纬、距离）求月球相位角 `i = atan2(R sin ψ, Δ − R cos ψ)`（0° 满月、180° 新月）与照亮比例 `(1 + cos i) / 2`；视黄经差归一到 `[0, 360)` 判盈亏；非有限 TDB/位置/距离、provider 失败或距离非正返回错误；位于 `qizheng_core`，不修改 `Chart`、相位表、盘种、应用界面或 LAP；桩与真实 DE440s 测试；见 [ADR-0409](docs/adr/0409-western-moon-illumination.md)；
- [x] 西洋月食几何领域：新增 `LunarEclipseKind`、`LunarEclipseState`、`LunarEclipseEvent`、`lunar_eclipse_name`、`lunar_eclipse_state` 与 `find_lunar_eclipses`；按球体影锥几何（地球赤道半径 6378.137 km、太阳半径 695700 km、月球半径 1737.4 km）求本影/半影角半径、月心-地影轴角距与食分（可为负），按半影/偏/全分类；最大食搜索复用 `lunar_phase_times` 的满月并在 ±1 天粗扫+黄金分割；窗口 ≤400 天；初始版本无 Danjon 放大（后续由 ADR-0422 提供模型选项）；无日食、接触时刻或可见性；位于 `qizheng_core`，不修改 `Chart` 等；桩与真实 DE440s（NASA 2025/2026 月食对照）测试；见 [ADR-0411](docs/adr/0411-western-lunar-eclipse.md)；
- [x] 西洋月食地影模型选项：新增 `LunarEclipseShadowModel`（`Geometric`/`Danjon`/`Chauvenet`）与 `LunarEclipseOptions`（默认 `Geometric`）；`lunar_eclipse_state`、`find_lunar_eclipses`、`lunar_eclipse_contacts` 与 `lunar_eclipse_visibility` 新增 `options` 形参（默认几何，结果不变）；`Danjon` 用 `1.01 × Pm ∓ Ss + Ps`、`Chauvenet` 用 `1.02 × (0.998340 × Pm ∓ Ss + Ps)`（Pm/Ss/Ps 为月球地平视差、太阳地心视半径、太阳地平视差），影响类型、食分、接触与可见性；桩盘与真实 DE440s（Danjon 食分与 NASA 5MCLE 差 ≤ 0.0005、持续期一致）测试；见 [ADR-0422](docs/adr/0422-lunar-eclipse-shadow-model-options.md)；
- [x] 西洋月食接触时刻领域：新增 `LunarEclipseContacts`（`kind`、`maximum_jd_tdb` 与 `p1_jd_tdb`/`u1_jd_tdb`/`u2_jd_tdb`/`u3_jd_tdb`/`u4_jd_tdb`/`p4_jd_tdb` 可选）与 `lunar_eclipse_contacts(provider, maximum_jd_tdb)`；在最大食 ±0.5 天内以 0.02 天步长扫描 + 60 次二分求 `d−(ρ_p+ρ_m)`/`d−(ρ_u+ρ_m)`/`d−(ρ_u−ρ_m)` 接触根；半影仅 P1/P4、偏食 P1/U1/U4/P4、全食六项；输入须为最大食时刻、不重新搜索；返回 TDB；位于 `qizheng_core`，不修改 `Chart` 等；桩与真实 DE440s（NASA 持续期对照，容差 5 分钟）测试；见 [ADR-0413](docs/adr/0413-western-lunar-eclipse-contacts.md)；
- [x] 西洋日食几何领域：新增 `SolarEclipseKind`（无日食/日偏食/日环食/日全食/全环食）、`SolarEclipseState`、`SolarEclipseEvent`、`solar_eclipse_name`、`solar_eclipse_state` 与 `find_solar_eclipses`；按日月地心视位置与球体影轴几何（地球赤道半径 6378.137 km、太阳半径 695700 km、月球半径 1737.4 km）求影轴地心距、带符号 gamma（北侧为正）、基本平面本影/半影半径、日月角距与视半直径，按半影不触地/偏食/环食/全食/全环食分类；最大食取影轴最接近地心的时刻，用新月 ±1 天 0.05 天粗扫 + 60 次黄金分割；错误带 `solar eclipse`/`solar eclipse search` 上下文；不依赖地点、地球定向或 UT1/TT，不含可见性、局部食分、接触时刻或椭球地球；桩盘与真实 DE440s 测试（NASA 目录 8 次事件对照）；见 [ADR-0417](docs/adr/0417-western-solar-eclipse.md)；
- [x] 西洋日食全局接触时刻领域：新增 `SolarEclipseContacts` 与 `solar_eclipse_contacts(provider, maximum_jd_tdb)`；由最大食时刻求 P1/P4（`d = R_e + 半影半径`）与 U1/U4（`d = R_e + |本影半径|`，本影半径为负表示反本影）的根，自最大食 0.005 天步长向两侧扫描（最多 2 天）再二分 60 次；P1/P4 对全部日食存在，U1/U4 仅日全食/日环食/全环食存在（偏食为空）；错误带 `solar eclipse contacts` 上下文；位于 `qizheng_core`，不含局部接触、U2/U3、见食地或可见性；真实 DE440s 对照公开表（2024-04-08 差 ≤ 21 秒、2023-10-14 差 ≤ 10 秒、2025-03-29 仅 P1/P4）与接触条件复核；见 [ADR-0423](docs/adr/0423-western-solar-eclipse-global-contacts.md)；
- [x] 应用日食全局接触视图及只读 LAP 语义状态：`WesternSolarEclipseViewModel` 追加 `contact_events`/`contact_events_text`；两个构建重载都逐窗口事件调用 `solar_eclipse_contacts`，每条如 `日全食 2024-04-08 18:17:20 UT1 · P1 2024-04-08 15:42:14 UT1 · U1 2024-04-08 16:38:50 UT1 · U4 2024-04-08 19:55:50 UT1 · P4 2024-04-08 20:52:29 UT1`（日偏食仅 P1/P4）；LAP 新增只读 `state.solar_eclipse_contacts`；不改变页面、盘种、布局、绘制或截图；app 测试桩盘与真实 LAP；见 [ADR-0424](docs/adr/0424-app-solar-eclipse-contacts-view-lap-state.md)；
- [x] 应用日食视图及 LAP 语义状态：新增 `WesternSolarEclipseViewModel` 与 `make_western_solar_eclipse_view_model(provider, jd_tdb)`，以 `solar_eclipse_state` 取当前状态、`find_solar_eclipses` 搜索前后各 180 天事件，固定 8 行与事件文本（`日全食 2024-04-08 18:17:20 UT1 · gamma 0.343 · 轴距 2188.6 km`）；`WesternViewModel` 追加可选 `solar_eclipse`，主程序在初始与每次重建后填充；LAP 新增只读 `state.solar_eclipse`/`state.solar_eclipse_list`/`state.solar_eclipse_events`；不改变页面、盘种、布局、绘制或截图；app 测试覆盖桩盘与真实 LAP；见 [ADR-0418](docs/adr/0418-app-solar-eclipse-view-lap-state.md)；
- [x] 西洋月食地点可见性领域：在 `qizheng/planetary_hours.hpp`（`qizheng_ephemeris` 目标）新增 `LunarEclipseVisibility` 与 `lunar_eclipse_visibility(provider, maximum_jd_tdb, location)`；以 `lunar_eclipse_state`/`lunar_eclipse_contacts` 取类型与 P1–P4，按与 `rise_set_events` 相同的月球赤道视位置、几何高度与月球默认阈值（`0.7275 × 水平视差 − 0.5667°`）求最大食高度 `maximum_altitude_deg`、阈值 `threshold_deg`、`visible_at_maximum` 与 P1–P4 期间 `visible_during_eclipse`；错误带 `lunar eclipse visibility` 上下文；不含天气、地形、月面亮度/食相颜色、局部折射修正、食分可见阈值、大气放大或日食可见性；桩盘与真实 DE440s 测试（含 NASA 5MCLE Greatest in Zenith 坐标 89.6°–89.7° 对照）；见 [ADR-0419](docs/adr/0419-lunar-eclipse-location-visibility.md)；
- [x] 西洋日食本地见食领域：在 `qizheng/planetary_hours.hpp`（`qizheng_ephemeris` 目标）新增 `SolarEclipseLocalCircumstances` 与 `solar_eclipse_local_circumstances(provider, maximum_jd_tdb, location)`；按椭球地球观测者位置求站心日月视位置与角半径，以 ±0.35 天粗扫 + 60 次黄金分割求本地最大食，判本地类型（无食/偏食/环食/全食），给出食分、遮掩率、太阳高度与阈值，C1/C4 外切及本地全食/环食时的 C2/C3 内切，以及本地可见性；错误带 `solar eclipse local circumstances` 上下文；不含天气/地形/折射/月缘修正、时区或页面；真实 DE440s 测试（Waco/Dallas 本地时刻与食分对照、NY/LA 偏食、Sydney/London 地平线下、Cape Town/Anchorage 无本地食）；见 [ADR-0420](docs/adr/0420-solar-eclipse-local-circumstances.md)；
- [x] 应用月食 Danjon 地影口径视图及只读 LAP 语义状态：`make_western_lunar_eclipse_view_model` 的两个重载新增 `LunarEclipseOptions options = {}` 并透传到状态/搜索/接触/可见性；`WesternViewModel` 新增可选 `lunar_eclipse_danjon`，主程序以 `LunarEclipseShadowModel::Danjon` 构建只读对照视图；LAP 新增 `state.lunar_eclipse_danjon`、`_list`、`_events`、`_contacts`、`_visibility`；既有几何状态不变；不改变页面、盘种、布局、绘制或截图；app 测试桩盘与真实 LAP；见 [ADR-0425](docs/adr/0425-app-lunar-eclipse-danjon-view-lap-state.md)；
- [x] 应用食相地点视图及只读 LAP 语义状态：`WesternLunarEclipseViewModel` 追加 `visibility_events`/`visibility_events_text`，`WesternSolarEclipseViewModel` 追加 `local_events`/`local_events_text`；新增接受地点的三参重载，逐窗口事件调用 `lunar_eclipse_visibility`/`solar_eclipse_local_circumstances`（每条如 `月全食 2025-09-07 18:11:49 UT1 · 最大食高度 3.3° · 本地可见`、`日全食 2024-04-08 18:17:20 UT1 · 本地 日全食 2024-04-08 18:40:07 UT1 · 食分 1.020 · 遮掩率 100.0% · 太阳高度 65.9° · 本地可见`）；二参重载字段为空；主程序以星盘地点填充；LAP 新增只读 `state.lunar_eclipse_visibility` 与 `state.solar_eclipse_local`；不改变页面、盘种、布局、绘制或截图；app 测试桩盘逐事件独立拼装与真实 LAP；见 [ADR-0421](docs/adr/0421-app-eclipse-location-views-lap-state.md)；
- [x] 星体升落与中天领域：在 `qizheng/planetary_hours.hpp`（`qizheng_ephemeris` 目标）新增 `RiseSetEventKind`、`RiseSetEvent`、`RiseSetOptions`、`RiseSetWindowState`、`RiseSetResult` 与 `rise_set_events`；实现太阳、月球与水星至冥王星的升起/落下/上中天/下中天，默认阈值按太阳 -0.8333°、月球 0.7275π−0.5667°、其他星体 -0.5667°，可覆盖；窗口不超过 32 天，按 0.01 天采样并对上下中天补查掠地升落；不改 `Chart`、相位表、现有盘种、应用界面、LAP 或截图；桩与真实 DE440s 测试；见 [ADR-0174](docs/adr/0174-western-rise-set-transits.md)；
- [x] 西洋重置盘领域：新增 `build_relocation_chart(provider, natal, new_location)`；以本命请求的同一 TDB/UT1/TT 与 `ChartOptions`、仅替换地点重建盘；星体位置/速度与相位不变，上升/中天、十二宫头与落宫按新地点重算；不修改本命盘、`Chart` 已有字段、盘种、应用界面、LAP 或截图；桩与真实 DE440s 测试；见 [ADR-0176](docs/adr/0176-western-relocation-chart.md)；
- [x] 西洋戴维森时空盘领域：在 `qizheng/davison.hpp`（`qizheng_ephemeris` 目标）新增 `DavisonBirth`、`DavisonOptions` 与 `build_davison_chart`；时间取两侧显式 UT1 平均并由新增 `tt_jd_from_ut1`/`tdb_jd_from_ut1` 反算，空间取纬度算术平均与经度较短弧平均，按 `ChartOptions` 重建真实中点星盘；不改 `Chart`、组合盘/关系盘、盘种、应用界面、LAP 或截图；桩与真实 DE440s 测试；见 [ADR-0177](docs/adr/0177-western-davison-chart.md)；
- [x] 西洋马盘（Marks chart）领域：新增 `build_marks_chart(provider, natal, relationship, options)`；由一方本命与戴维森关系盘的请求 UT1/地点再做一次戴维森中点，按 `ChartOptions` 重建真实星盘；两方各调用一次；不改 `Chart`、组合盘/关系盘、盘种、应用界面、LAP 或截图；桩与真实 DE440s 测试；见 [ADR-0181](docs/adr/0181-western-marks-chart.md)；
- [x] 西洋古典尊贵（Essential Dignities）领域：新增 `ClassicalRuler`、`TriplicitySystem`、`TermSystem`、`DignityOptions`、`TriplicityRulers`、`ClassicalDignity`、`ClassicalDignitySet`、`classical_dignities` 与 `classical_ruler_name`；实现七古典行星的庙、旺、三分、界、十度与陷、弱；三分支持多罗修斯/托勒密体系，界支持埃及/托勒密体系，十度采用迦勒底顺序；不改 `Chart`、相位、现有盘种、应用界面、LAP 或截图；桩与真实 DE440s 测试；见 [ADR-0163](docs/adr/0163-western-essential-dignities.md)；
- [x] 西洋接纳（Reception）领域：新增 `ReceptionDignity`、`ReceptionOptions`、`Reception`、`MutualReception`、`ReceptionSet`、`receptions` 与 `reception_dignity_name`；实现七古典行星之间按庙、旺、三分、界、十度的有向接纳与互惠接纳；默认不要求相位，可由 `require_aspect` 开启并按 `AspectOrbs` 匹配；不改 `Chart`、既有相位表、现有盘种、应用界面、LAP 或截图；桩与真实 DE440s 测试；见 [ADR-0166](docs/adr/0166-western-receptions.md)；
- [x] 西洋定位星链（Dispositor Chains）领域：新增 `DispositorTermination`、`DispositorChain`、`DispositorSet` 与 `dispositor_chains`；仅七古典行星与传统庙主，自庙终点或闭环（含庙主互容）终止；只读取七曜黄经，汇总 `final_dispositors` 与去重排序的 `cycles`；不改 `Chart`、既有相位表、现有盘种、应用界面、LAP 或截图；桩与真实 DE440s 测试；见 [ADR-0183](docs/adr/0183-western-dispositor-chains.md)；
- [x] 西洋光线传递与收集（Translation and Collection of Light）领域：新增 `TranslationOfLight`、`CollectionOfLight`、`translations_of_light` 与 `collections_of_light`；仅七古典行星与迦勒底轻重序，按当前黄经速度判入相/出相；只读取七曜黄经与速度，不读取 `Chart::aspects`；不改 `Chart`、既有相位表、现有盘种、应用界面、LAP 或截图；桩与真实 DE440s 测试；见 [ADR-0185](docs/adr/0185-western-translation-collection-of-light.md)；
- [x] 西洋夹宫/身体围攻（Besiegement）领域：新增 `BesiegementOptions`、`Besiegement` 与 `besiegements`；以火星、土星为凶星，目标位于二者黄经两侧且各自间距不超过默认 12° 容差；只读取七古典黄经，不读取速度/相位/宫头等；不改 `Chart`、既有相位表、现有盘种、应用界面、LAP 或截图；桩与真实 DE440s 测试；见 [ADR-0187](docs/adr/0187-western-besiegement.md)；
- [x] 西洋光线围攻（Ray Besiegement）领域：新增 `RayBesiegementOptions`、`RayBesiegement` 与 `ray_besiegements`；按 Sahl 口径以火星、土星为凶星，目标从一颗凶星以合/刑/冲分离并向另一颗以合/刑/冲入相，两边均须在容许度内；只读取七古典黄经与视黄经速度，不读取 `Chart::aspects`、宫头等；不改 `Chart`、既有相位表、现有盘种、应用界面、LAP 或截图；桩与真实 DE440s 测试；见 [ADR-0191](docs/adr/0191-western-ray-besiegement.md)；
- [x] 西洋吉星围合：新增 `benefic_besiegements`，复用 `Besiegement` 与 `BesiegementOptions`；以金星、木星为夹持星，目标位于两吉星黄经之间且两侧间距都不超过默认 12° 容差（可覆盖）时报告；不要求同星座或最近邻居、不检查光线/救应/偶然尊贵、不评分、不并入偶然尊贵；只读取七古典黄经，不读取速度/相位/宫头等；不修改 `Chart`、`besiegements`、`ray_besiegements`、界面或 LAP；桩与真实 DE440s 测试；见 [ADR-0230](docs/adr/0230-western-benefic-besiegement.md)；
- [x] al-Biruni 围合：新增 `AlBiruniBesiegementKind`、`AlBiruniBesiegementPair`、`AlBiruniBesiegement`、`AlBiruniBesiegementOptions` 与 `al_biruni_besiegements`；按 al-Biruni §500 公开转述实现星座层面身体围困：同星座且目标黄经严格居中，或目标在某星座、两颗夹持星分处其前后相邻星座；`pair` 默认火/土凶星，可选金/木吉星；两种形态互斥；目标与夹持星同经或同侧不报告；不检查相位/光线、救应/解除、距离容差或偶然尊贵，不评分；只读取七古典黄经，不读取速度/宫头/角度/地点或 `Chart::aspects`；不修改既有 `besiegements`/`benefic_besiegements`/`ray_besiegements`；桩与真实 DE440s 测试；见 [ADR-0233](docs/adr/0233-western-al-biruni-besiegement.md)；
- [x] al-Biruni 光线围困：新增 `AlBiruniRayBesiegementOptions`、`AlBiruniRayBesiegement` 与 `al_biruni_ray_besiegements`；按 al-Biruni §500 公开转述，目标前方与后方须各有一颗夹持星以同一六合（60°）或刑（90°）相位成相；`pair` 可选火/土或金/木，六合/刑容许度默认 6°/7°（须分别 <60°/<90°）；同侧或一颗六合一颗刑不报告；六合与刑同时满足取两侧误差和较小者；只读取七古典黄经，不读取速度/相位表/宫头/角度/地点，不评分；不修改 `al_biruni_besiegements`/`ray_besiegements` 等既有围攻；桩与真实 DE440s 测试；见 [ADR-0234](docs/adr/0234-western-al-biruni-ray-besiegement.md)；
- [x] 围困干预：新增 `EnclosureInterventionOptions`、`EnclosureIntervention` 与 `enclosure_interventions`；按 Porphyry 传统的“第三颗星向中间度数投射光线”规则，对 `pair` 夹持星之外的目标与干预星检查合/六合/刑/拱/冲五主要相位，若角距误差不超过 `orb_deg`（默认 7°，须 <90°）则记录光线落点、有向偏移（正前/负后）与绝对偏差；同一对取误差最小相位（相同按枚举序）；不判定围困本身、不限定干预星为吉星、不评分；只读取七古典黄经；不修改既有五种围攻与 `Chart`；桩与真实 DE440s 测试；见 [ADR-0235](docs/adr/0235-western-enclosure-interventions.md)；
- [x] 遏制：新增 `Containment` 与 `containments`；按 Porphyry/Antiochus 传统求整宫（星座）层面的遏制：单颗包围星向目标所在星座的前后相邻星座各发一条六合（±2 星座）、刑（±3）、拱（±4）或冲（6）光线（共 7 条，不含合相）；目标与包围星均为七古典行星、排除自身；结果记录 `target`/`encloser`/`target_sign`/`behind_sign`/`ahead_sign`/`behind_aspect`/`ahead_aspect`，按 `target` 再按 `encloser` 枚举序；不使用 `AspectOrbs`/度数/速度/相位表，不检查第三星干预、不评分；只读取七古典黄经；不修改既有五种围攻/干预与 `Chart`；桩与真实 DE440s 测试；见 [ADR-0236](docs/adr/0236-western-containment.md)；
- [x] 围攻虐待：新增 `UnmitigatedBesiegementOptions` 与 `unmitigated_besiegements`；按 `pair` 调 `besiegements` 或 `benefic_besiegements` 求身体围困，再以同一 `pair` 调 `enclosure_interventions`；目标在干预结果中出现则过滤（视为已缓解），其余原样保留；`body_orb_deg` 默认 12°、`intervention_orb_deg` 默认 7°；不限定干预星为吉星，不处理光线围困/遏制或其他救应，不评分；只读取七古典黄经；不修改既有围攻/干预/遏制与 `Chart`；桩与真实 DE440s 测试；见 [ADR-0237](docs/adr/0237-western-unmitigated-besiegements.md)；
- [x] 西洋古典特殊度数（Special Degrees）领域：新增 `SpecialDegreeInfo`、`SpecialDegreePosition`、`SpecialDegreeSet`、`special_degree_at` 与 `special_degree_positions`；按 Lilly《Christian Astrology》“Two necessary tables of the signs”实现陷度（deep or pitted）、慢病（lame or deficient，亦称 Azimene）与增福（increasing fortune）；星座内度序号按 0-based，原表 Dg. N 对应 N−1；纯黄经版与十曜+上升+中天十二锚点版；不改 `Chart`、既有相位表、现有盘种、应用界面、LAP 或截图；桩与真实 DE440s 测试；见 [ADR-0190](docs/adr/0190-western-special-degrees.md)；
- [x] 西洋尊贵评分与宫神星领域：新增 `DignityScore`、`DignityScoreSet`、`dignity_scores`、`SyzygyKind`、`PrenatalSyzygy`、`prenatal_syzygy`、`AlmutenPlaceKind`、`AlmutenPlace`、`AlmutenFigurisSet` 与 `almuten_figuris`；实现 Lilly 尊贵评分、出生前朔望搜索，以及太阳、月亮、上升、福点、朔望五处宫神星；朔望采用月亮黄经；不改 `Chart`、既有相位表、现有盘种、应用界面、LAP 或截图；桩与真实 DE440s 测试；见 [ADR-0167](docs/adr/0167-western-dignity-scores-almuten.md)；
- [x] 西洋映点与赤纬领域：新增 `ChartPoint` 别名、`AntiscionPosition`、`AntiscionSet`、`AntiscionContact`、`DeclinationPosition`、`DeclinationSet`、`DeclinationAspect`、`antiscion_positions`、`antiscion_contacts`、`declination_positions` 与 `declination_aspects` 等接口；实现映点/对映点及直接接触、赤纬位置与平行/反平行；允许按显式选项覆盖入口默认容许度；不改 `Chart`、相位、现有盘种、应用界面、LAP 或截图；桩与真实 DE440s 测试；见 [ADR-0164](docs/adr/0164-western-antiscia-declination.md)；
- [x] 西洋宫头映点与对映点：新增 `HouseCuspAntiscion`、`HouseCuspAntiscionSet` 与 `house_cusp_antiscia(chart)`；按 `Chart::houses` 十二宫头逐一求源黄经/星座、映点与对映点的黄经/星座/落宫，映点为 `(180°−λ)`、对映点为 `(360°−λ)`，落宫由 `house_of_longitude` 判定；需要十二宫头有限且覆盖反射点，否则报错；不调用星历、不修改 `Chart`、相位、盘种、界面或 LAP；桩盘测试；见 [ADR-0271](docs/adr/0271-western-house-cusp-antiscia.md)；
- [x] 西洋映点/对映点相位：新增 `AntiscionAspectOptions`、`AntiscionAspect`、`AntiscionAspectSet` 与 `antiscion_aspects(chart, options)`；对 12 锚点的每个有序对 `(first, second)`（`first != second`）与两种映点类别，用 `AspectOrbs`（默认五项主相位，次相位可显式启用）求 `second` 与 `first` 映点/对映点的最佳相位；每 (first, second, kind) 至多一条，按 first、second、`AntiscionKind` 枚举序排列；同差按 `AspectKind` 顺序；只读十曜与上升/中天黄经、不要求宫头；不含直接接触（另由 `antiscion_contacts` 提供）、宫头映点相位或入相/出相；不修改 `Chart`、既有映点/赤纬 API、应用界面、LAP 或截图；桩盘测试；见 [ADR-0272](docs/adr/0272-western-antiscion-aspects.md)；
- [x] 西洋宫头映点/对映点相位：新增 `HouseCuspAntiscionAspectOptions`、`HouseCuspAntiscionAspect`、`HouseCuspAntiscionAspectSet` 与 `house_cusp_antiscion_aspects(chart, options)`；对十二宫头 × 十二锚点（十曜、上升、中天）× 两种映点类别，用 `AspectOrbs`（默认主相位，次相位可显式启用）求锚点与宫头映点/对映点的最佳相位；每 (house, point, kind) 至多一条，按 house、point、`AntiscionKind` 枚举序；同差按 `AspectKind` 顺序；需要宫头与锚点黄经有限；不判断宫头映点彼此相位、宫头与锚点直接相位或入相/出相；不调用星历、不修改 `Chart`、既有映点/赤纬 API、应用界面、LAP 或截图；桩盘测试；见 [ADR-0275](docs/adr/0275-western-house-cusp-antiscion-aspects.md)；
- [x] 西洋宫头赤纬与宫头赤纬相位：新增 `HouseCuspDeclination`、`HouseCuspDeclinationSet`、`house_cusp_declinations(chart)`、`HouseCuspDeclinationAspectOptions`、`HouseCuspDeclinationAspect`、`HouseCuspDeclinationAspectSet` 与 `house_cusp_declination_aspects(chart, options)`；宫头黄纬按 0°、黄经归一到 [0,360) 并按 `Chart::orientation` 真黄赤交角求赤纬；宫头与十二锚点按同号（含 0）平行取 |宫头−锚点|、严格异号反平行取 |宫头+锚点|，默认 1.2° 容许度可覆盖；每 (house, point) 至多一条，按 house、point 枚举序；不调用星历、不修改 `Chart`、既有映点/赤纬 API、应用界面或 LAP；桩盘测试；不含宫头之间赤纬关系或页面；见 [ADR-0276](docs/adr/0276-western-house-cusp-declination.md)；
- [x] 西洋真太阳时：新增 `ApparentSolarTime` 与 `apparent_solar_time` 标量/`Chart` 入口；视太阳黄经/黄纬与真黄赤交角求日期真赤道赤经，地方时角 `H=normalize(GAST+东经−α)`，真太阳时 `hours=(12+H/15) mod 24`；`Chart` 入口读取本命太阳与地球定向，恒星黄道盘、缺太阳或非有限输入报错；不调用星历、不修改 `Chart`、既有 API、界面或 LAP；桩盘测试；不含时区、夏令时、均时差、平均太阳时、城市库或页面；见 [ADR-0273](docs/adr/0273-western-apparent-solar-time.md)；
- [x] 西洋平太阳时与均时差：新增 `MeanSolarTime`、`EquationOfTime` 与 `mean_solar_time`/`equation_of_time` 标量/`Chart` 入口；平太阳时按 UT1 当日时刻 + 东经/15° 求（模 24 小时）；均时差为真太阳时 − 平太阳时，差值按 24 小时取主值并归一到 (−12,12]，返回 hours/degrees/minutes；`Chart` 入口读取 `jd_ut1`、请求地点东经与真太阳时；不调用星历、不修改 `Chart`、既有 API、界面或 LAP；桩盘测试；不含时区、夏令时、民用日期、城市库或页面；见 [ADR-0274](docs/adr/0274-western-mean-solar-time-equation-of-time.md)；
- [x] 西洋固定恒星目录与视位置/合相接触：新增 `include/qizheng/western_stars.hpp`、`FixedStar`（60 颗 BSC5 子集，ADR-0192）、`FixedStarDefinition`、`FixedStarPosition` 与 `FixedStarContact*`；实现 `fixed_star_catalog`/`name`/`designation`、`fixed_star_position`（线性自行、周年光行差、IAU 2006 岁差与 IAU 2000B 章动）与 `fixed_star_contacts`（十曜/上升/中天黄经合相）；数据源 BSC5，派生表 `src/fixed_stars.inc`；实现属于 `qizheng_ephemeris`；不改 `Chart`、既有相位表、现有盘种、应用界面、LAP 或截图；真实 DE440s 测试；见 [ADR-0192](docs/adr/0192-western-fixed-stars.md)；
- [x] 西洋固定恒星每日升落与中天：新增 `FixedStarRiseSetResult` 与 `fixed_star_rise_set_events`；复用 `RiseSetEvent`/`RiseSetOptions`/`RiseSetWindowState`，以 `fixed_star_position` 的日期真赤道 RA/Dec 与地方视恒星时求高度/时角；默认 -0.5667° 阈值，窗口不超过 32 天；新增内部 `rise_set_core.hpp` 共享搜索并让 `rise_set_events` 复用；不含偕日升落；不改 `Chart`、既有星体升落语义、应用界面、LAP 或截图；真实 DE440s 测试；见 [ADR-0206](docs/adr/0206-western-fixed-star-rise-set.md)；
- [x] 西洋固定恒星非合相相位：新增 `FixedStarAspectOptions`、`FixedStarAspect`、`FixedStarAspectSet` 与 `fixed_star_aspects`；默认 `AspectOrbs` 主相位（含合相），每对取最小 orb 的启用相位，次相位可显式启用；抽取内部 `western_aspect_core.hpp` 供主盘与恒星共用；保留既有 `fixed_star_contacts`；不改 `Chart`、既有相位/接触语义、应用界面、LAP 或截图；真实 DE440s 测试；见 [ADR-0207](docs/adr/0207-western-fixed-star-aspects.md)；
- [x] 西洋固定恒星入相/出相：新增 `FixedStarPhasedAspectOptions`、`FixedStarPhasedAspect`、`FixedStarPhasedAspectSet` 与 `fixed_star_phased_aspects(provider, chart, options)`；相位匹配与 `AspectOrbs` 沿用 `fixed_star_aspects`（十曜锚点，不含上升/中天），恒星视黄经速度取 ±0.5 天中心差分，入相/出相与 `phased_aspects` 共用 `aspect_core::aspect_application`；结果按恒星枚举序、再按 `kBodyOrder` 排列；不修改 `Chart`、既有 `fixed_star_aspects`、应用界面、LAP 或截图；真实 DE440s 测试；见 [ADR-0285](docs/adr/0285-western-fixed-star-phased-aspects.md)；
- [x] 西洋固定恒星与上升/中天入相/出相：新增 `FixedStarAnglePhasedAspectOptions`、`FixedStarAnglePhasedAspect`、`FixedStarAnglePhasedAspectSet` 与 `fixed_star_angle_phased_aspects(provider, chart, options)`；锚点只取上升点/中天，相位匹配与 `AspectOrbs` 沿用 `fixed_star_aspects`；恒星速度取 ±0.5 天中心差分，上升/中天速度在 `jd_ut1`/`jd_tt ± 0.001` 天重算 `earth_orientation`→LAST→`angles` 后中心差分，恒星黄道盘再扣除 `ayanamsa_deg` 差分速度；入相/出相共用 `aspect_core::aspect_application`；结果按恒星枚举序、先上升后中天；不修改 `Chart`、既有恒星 API、界面或 LAP；真实 DE440s 测试；见 [ADR-0289](docs/adr/0289-western-fixed-star-angle-phased-aspects.md)；
- [x] 西洋固定恒星与十二宫宫头入相/出相：新增 `FixedStarCuspPhasedAspectOptions`、`FixedStarCuspPhasedAspect`（`house` 1..12）、`FixedStarCuspPhasedAspectSet` 与 `fixed_star_cusp_phased_aspects(provider, chart, options)`；锚点取 `chart.houses.cusp_longitudes_deg[0..11]`，相位匹配与 `AspectOrbs` 沿用 `fixed_star_aspects`；恒星速度取 ±0.5 天中心差分，宫头速度按 `house_system` 在 `jd_ut1`/`jd_tt ± 0.001` 天重算 `house_cusps` 后中心差分，恒星黄道盘再扣除 `ayanamsa_deg` 差分速度；入相/出相共用 `aspect_core::aspect_application`；结果按恒星枚举序、宫头 1..12；不修改 `Chart`、既有恒星 API、界面或 LAP；真实 DE440s 测试；见 [ADR-0292](docs/adr/0292-western-fixed-star-cusp-phased-aspects.md)；
- [x] 西洋固定恒星两两入相/出相：新增 `FixedStarPairPhasedAspectOptions`、`FixedStarPairPhasedAspect`、`FixedStarPairPhasedAspectSet` 与 `fixed_star_pair_phased_aspects(provider, jd_tdb, options)`；相位匹配与 `AspectOrbs` 沿用 `fixed_star_pair_aspects`；每颗恒星速度由 `fixed_star_position` 在 `jd_tdb ± 0.5` 天中心差分；入相/出相共用 `aspect_core::aspect_application`；结果按第一、第二恒星枚举序、`first < second`；不读取 `Chart`、地点、地球定向或宫头，不修改既有 API、界面或 LAP；真实 DE440s 测试；见 [ADR-0294](docs/adr/0294-western-fixed-star-pair-phased-aspects.md)；
- [x] 西洋固定恒星视位置太阳引力偏折：新增 `FixedStarPositionOptions`（`solar_deflection = true` 默认）与 `fixed_star_position(provider, star, jd_tdb, options)`；按无穷远源口径 `q = normalize(direction)` 套用与行星相同的太阳引力偏折紧凑公式，在周年光行差之前应用；可关闭复现旧口径；恒星位置与下游恒星相位/升落/偕日自动采用新口径；仍不含光行时、周年视差与径向透视加速；不修改 `Chart`、盘种、界面或 LAP；真实 DE440s 测试；见 [ADR-0286](docs/adr/0286-western-fixed-star-solar-deflection.md)；
- [x] 西洋固定恒星之间相位：新增 `FixedStarPairAspectOptions`、`FixedStarPairAspect`、`FixedStarPairAspectSet` 与 `fixed_star_pair_aspects`；对全部 60 颗恒星两两按 `AspectOrbs` 取最佳黄经相位（默认主相位，含合相；次相位可显式启用），`first < second`、按 first/second 枚举序排列；不改 `Chart`、既有盘点/合相接触、应用界面、LAP 或截图；真实 DE440s 测试；见 [ADR-0208](docs/adr/0208-western-fixed-star-pair-aspects.md)；
- [x] 西洋固定恒星赤纬平行/反平行：新增 `FixedStarDeclinationAspectOptions`、`FixedStarDeclinationAspect`、`FixedStarDeclinationAspectSet` 与 `fixed_star_declination_aspects`；以 `fixed_star_position` 的日期真赤道赤纬与 `declination_positions`（十曜、上升、中天）比较，同号（含任一为 0）判平行、偏差 `|d_star−d_point|`，严格异号判反平行、偏差 `|d_star+d_point|`，默认容许度 1.2°；每星-锚点对至多一条，按恒星、锚点枚枚举序；只判断赤纬平行/反平行，不判断黄经相位、黄纬、落宫或恒星之间赤纬相位；不修改 `Chart`、既有恒星 API、应用界面、LAP 或截图；真实 DE440s 测试；见 [ADR-0269](docs/adr/0269-western-fixed-star-declination-aspects.md)；
- [x] 西洋固定恒星之间赤纬平行/反平行：新增 `FixedStarPairDeclinationAspectOptions`、`FixedStarPairDeclinationAspect`、`FixedStarPairDeclinationAspectSet` 与 `fixed_star_pair_declination_aspects`；在目标 TDB 求全部 60 颗恒星的日期真赤道赤纬，对 `first < second` 每对按同号（含任一为 0）判平行、偏差 `|d_first−d_second|`，严格异号判反平行、偏差 `|d_first+d_second|`，默认容许度 1.2°，每对至多一条，按 first/second 枚举序；只判断赤纬平行/反平行，不判断黄经相位、黄纬、落宫或与盘点的赤纬相位；不需要 `Chart`，不修改 `Chart`、既有恒星 API、应用界面、LAP 或截图；真实 DE440s 测试；见 [ADR-0270](docs/adr/0270-western-fixed-star-pair-declination-aspects.md)；
- [x] 西洋固定恒星黄纬平行/反平行：新增 `LatitudeAspectKind`（`Parallel`/`Contraparallel`）与 `latitude_aspect_kind_name`、`FixedStarLatitudeAspectOptions`、`FixedStarLatitudeAspect`、`FixedStarLatitudeAspectSet`、`fixed_star_latitude_aspects`、`FixedStarPairLatitudeAspectOptions`、`FixedStarPairLatitudeAspect`、`FixedStarPairLatitudeAspectSet` 与 `fixed_star_pair_latitude_aspects`；恒星取 `fixed_star_position` 的日期真黄道黄纬，本命锚点取十曜视黄纬（上升/中天按 0°）；同号（含任一为 0）平行取 |β_star−β_point|、严格异号反平行取 |β_star+β_point|，默认 1.2° 容许度，每对至多一条，按恒星/锚点与 first/second 枚举序；不判断黄经相位、赤纬、落宫或入相/出相；不修改 `Chart`、既有恒星 API、应用界面、LAP 或截图；真实 DE440s 测试；见 [ADR-0279](docs/adr/0279-western-fixed-star-latitude-aspects.md)；
- [x] 西洋固定恒星偕日升/偕日没：新增 `HeliacalEventKind`、`HeliacalOptions`、`HeliacalEvent`、`HeliacalEventSet` 与 `heliacal_events(provider, star, start_jd_tdb, end_jd_tdb, location, options)`；以 `fixed_star_rise_set_events` 的升起/落下为候选（窗口按 ≤31 天分块、重叠 1 天去重），用 provider 太阳视黄经/黄纬、地球定向与地点求太阳几何高度与地方时角；晨见/昏见判据为太阳高度 ≤ 阈值（默认 −6°，恒星阈值默认 −0.5667°）且时角分别在上午/下午侧；升起序列不可见→可见处报告 `HeliacalRising`，落下序列可见→不可见处报告 `HeliacalSetting`；事件按 `jd_tdb` 升序，窗口 ≤366 天；不含偕日合；不修改 `Chart`、既有恒星 API、应用界面、LAP 或截图；真实 DE440s 测试；见 [ADR-0283](docs/adr/0283-western-fixed-star-heliacal-events.md)；
- [x] 西洋固定恒星偕日合：新增 `HeliacalConjunction`、`HeliacalConjunctionSet` 与 `heliacal_conjunctions(provider, star, start_jd_tdb, end_jd_tdb)`；以 1 天步长采样 `remainder(star 视黄经 − sun 视黄经, 360)`，在正值转非正处 60 次二分求零点，返回合时 `jd_tdb`、恒星归一角经与分离角距（近 0）；事件按 `jd_tdb` 升序，窗口 ≤366 天；不读取地点/地球定向/宫头/相位表，不修改 `Chart`、既有恒星 API、应用界面、LAP 或截图；真实 DE440s 测试；见 [ADR-0284](docs/adr/0284-western-fixed-star-heliacal-conjunctions.md)；
- [x] 西洋龙首盘与泛音盘领域：新增 `DraconicChart`/`build_draconic_chart` 与 `HarmonicChartOptions`/`HarmonicPoint`/`HarmonicAspect`/`HarmonicChart`/`build_harmonic_chart`；龙首盘按真/平北交点整体平移十曜、上升/中天与十二宫头并保留相位/落宫；泛音盘变换十二锚点（谐波 1..360）并按 `AspectOrbs` 重算相位、不使用宫头；不改 `Chart`、既有相位表、现有盘种、应用界面、LAP 或截图；桩与真实 DE440s 测试；见 [ADR-0194](docs/adr/0194-western-draconic-harmonic-charts.md)；
- [x] 西洋相位扩展与可选容许度：`AspectKind` 在原有五项后追加半六合 30°、半刑 45°、五分相 72°、补八分相 135°、补五分相 144°、梅花相 150°；`AspectOrbs` 为六种次相位各增一个默认空的 `std::optional<double>` 字段，赋值非负后参与匹配；流年、次限推运与太阳弧的精确相位搜索选项也接受 `aspect_orbs`，默认仍只搜索主相位，启用后按精确命中返回、不按容许度截断；默认相位集合、应用界面、LAP 与截图不变；领域测试核对默认 6 条、启用后 14 条、六种次相位逐一匹配、三类搜索启用后的结果与非法容许度；见 [ADR-0156](docs/adr/0156-western-secondary-aspects.md)；
- [x] 西洋星体容许度与入相/出相分析：新增公共 `AspectApplication`/`aspect_application_name`、`OrbCombination`、`PhasedAspectOptions`、`PhasedAspect`、`PhasedAspectSet` 与 `phased_aspects`；默认采用 Lilly 七政容许度，按星体 moiety（默认）或 sum 组合五大主相位，依双方当前速度判定 Applying/Separating/Neither；三王默认 0、可由调用方显式设置；不改 `Chart`、`Chart::aspects`、既有相位表、盘种、应用界面、LAP 或截图；桩与真实 DE440s 测试；见 [ADR-0200](docs/adr/0200-western-phased-aspects-body-orbs.md)；
- [x] 西洋十二宫头之间入相/出相相位：新增 `HouseCuspPhasedAspect`、`HouseCuspPhasedAspectSet` 与 `house_cusp_phased_aspects(chart, orbs = {})`；对 66 对宫头（`first < second`，1..12）按 `AspectOrbs` 取最佳主相位（每对至多一条，按对升序），宫头速度由 `earth_orientation`/`house_cusps` 在 UT1/TT ±0.001 天重算并中心差分（恒星黄道减 ayanamsa 速度、anchors 优先）；`aspect_application` 判入相/出相；需要 UT1/TT、地点、宫头与宫制合法；不读取 `Chart::aspects`、不调用星历、不改 `Chart`、既有 API、应用或 LAP；桩盘（成员/顺序/无重复/orb 关系、自定义或负 orbs、NaN 宫头/UT1、非法纬度/宫制、Lahiri 与锚点一致）与真实 DE440s 测试；见 [ADR-0453](docs/adr/0453-western-house-cusp-phased-aspects.md)；
- [x] 西洋占星地理线：新增 `AstrocartographyLineKind`、`astrocartography_line_kind_name`、`AstrocartographyOptions`、`AstrocartographyBody`、`AstrocartographyLine`、`AstrocartographySet` 与 `astrocartography`；十曜按视黄经/黄纬与真黄赤交角求日期真赤道 RA/δ，计算中天/天底/上升/下降四条线；默认纬度上限 89°、步长 1°，MC/IC 为解析经度，AC/DC 按 `90 - |δ|` 极圈截断；不修改 `Chart`、相位、盘种、应用界面、LAP 或截图；桩与真实 DE440s 测试；见 [ADR-0201](docs/adr/0201-western-astrocartography-lines.md)；
- [x] 西洋地理线地点最近距离：新增 `AstrocartographyProximity`、`AstrocartographyProximitySet` 与 `astrocartography_proximities(chart, places, options)`；调用方提供 `GeoLocation` 列表，对 `astrocartography` 的固定 40 条采样线求最近球面距离、最近点、线体/角点与采样段下标；需要地点纬度在 (-90,90) 且经度有限，空列表仍校验；不导入城市库、不做地图投影，不改 `Chart`、既有地理线/地方空间线/Parans、盘种、界面或 LAP；桩与真实 DE440s 测试；见 [ADR-0253](docs/adr/0253-western-astrocartography-place-proximities.md)；
- [x] 西洋 ACG 本地成角时间窗：新增 `AstrocartographyTimingOptions`、`AstrocartographyTimeWindow`、`AstrocartographyTimeWindowSet` 与 `astrocartography_time_windows(provider, location, start_jd_tdb, end_jd_tdb, options)`；按步长扫描十曜到达四角（时角 0°/180°、高度 0° 升/落）并以二分求精确时刻与 `orb_deg`（默认 1°）时间窗，窗口裁剪到请求范围并排序；需要地球定向/TDB↔UT1/TT 与 provider 视位置，实现位于 `qizheng_ephemeris`；新增测试目标 `qizheng.acg_timing`；不读 `Chart`/城市库、不修改既有对象、界面或 LAP；桩与真实 DE440s 测试；见 [ADR-0299](docs/adr/0299-western-astrocartography-time-windows.md)；
- [x] 西洋 ACG 地图投影：新增 `MapProjection`（等距圆柱/墨卡托）、`MapViewport`、`MapPoint`、`map_projection_name`、`project_map_point`、`project_map_path`；归一化 [0,1] 坐标（x 向东、y 向南），经度按 360° 回绕、折线跨 ±180° 按最短弧展开，等距圆柱与墨卡托各有显式公式与视口校验；不修改 `Chart`、既有 ACG/地方空间线/Parans、盘种、界面或 LAP；桩与真实 DE440s 测试；见 [ADR-0257](docs/adr/0257-map-projection.md)；
- [x] 西洋地方空间线：新增 `LocalSpaceOptions`、`LocalSpaceLine`、`LocalSpaceSet` 与 `local_space_lines`；由本命十曜视黄经/黄纬、真黄赤交角、GAST 与出生地点求各曜方位角/高度，并以方位角为大圆初始方位采样；默认整圈 360°、步长 1°，可显式取 180° 射线到对跖点；球面模型，不处理椭球、地图投影或城市沿线；不改 `Chart`、既有占星地理线、盘种、应用界面、LAP 或截图；桩与真实 DE440s 测试；见 [ADR-0213](docs/adr/0213-western-local-space-lines.md)；
- [x] 西洋 Parans：新增 `ParanOptions`、`Paran`、`ParanSet` 与 `parans`；由十曜 RA/δ 与 GAST 求本命时刻地平×子午和地平×地平角线交点；至少一个角型为上升/下降，结果按星体枚举序、纬度/经度排序；默认纬度上限 89°，退化配对跳过；不改 `Chart`、既有占星地理线/地方空间线、盘种、应用界面、LAP 或截图；桩与真实 DE440s 测试；见 [ADR-0214](docs/adr/0214-western-parans.md)；
- [x] 西洋 Parans 纬度带：新增 `ParanLatitudeBand`、`ParanLatitudeBandSet` 与 `paran_latitude_bands(chart, options)`；只读取十曜视黄经/黄纬与真黄赤交角求真赤道视 RA/δ，返回地平×子午和地平×地平两类角型组合的整条纬线（星对、角型、纬度），与 GAST/经度无关、不返回经度；默认纬度上限 89°，退化配对跳过；`max_abs_latitude_deg` 与 `parans` 共用 `ParanOptions`；不改 `Chart`、既有 Parans/占星地理线/地方空间线，不接入盘种、应用界面或 LAP；桩与真实 DE440s 测试；见 [ADR-0261](docs/adr/0261-western-parans-latitude-bands.md)；
- [x] 西洋 Parans 纬度带出生地筛选：新增 `ParanLatitudeProximityOptions`、`ParanLatitudeProximity`、`ParanLatitudePlaceProximity`、`ParanLatitudeProximitySet` 与 `paran_latitude_proximities(chart, places, options)`；按 `|带纬度 - 地点纬度| <= orb_deg`（默认 1°、边界包含）筛选，返回每个地点的命中带、最小球面角距、最近点（带纬度/地点经度）与带索引；地点按输入顺序，命中按距离升序；空列表仍校验 `Chart`/选项；不读 GAST、不修改 `Chart`、不接入盘种/界面/LAP；桩与真实 DE440s 测试；见 [ADR-0263](docs/adr/0263-western-paran-latitude-proximities.md)；
- [x] 西洋辅助点（宿命点/反宿命点/东升点/西降点）：新增 `AuxiliaryPointKind`、`AuxiliaryPointPosition`、`AuxiliaryPointSet`、`auxiliary_points` 与 `auxiliary_point_name`；宿命点取主垂圈与黄道在西侧的交点（向量求交并选 `R·E < 0` 分支），东升点取赤道处上升点，两个对点各加 180°；每个点返回黄经、星座/度数与落宫；交点在天顶/天底时返回错误；不改 `Chart`、既有交点/莉莉丝虚点、盘种、应用界面、LAP 或截图；桩与真实 DE440s 测试；见 [ADR-0215](docs/adr/0215-western-auxiliary-points.md)；
- [x] 恒星黄道 ayanamsa：新增 `AyanamsaSystem`、`AyanamsaKind`、`ayanamsa_system_name`、`ayanamsa_kind_name`、`ayanamsa_deg`、`sidereal_longitude_deg` 与 `tropical_longitude_deg`；Fagan/Bradley 取 B1950.0 的 SVP 字面定义，Lahiri 取 J2000.0 官方锚定值，均用 IAU 2006/P03 总进动传播；真值另加 IAU 2000B 黄经章动；双向黄经换算；不改 `Chart`、宫头/角度、相位、盘种、应用界面、LAP 或截图；尚未接入盘种；见 [ADR-0216](docs/adr/0216-ayanamsa-sidereal-zodiac.md)；
- [x] 恒星黄道用户自定义 ayanamsa 锚点：新增 `AyanamsaAnchor{jd_tt, ayanamsa_deg}` 与 `ayanamsa_deg(jd_tt, anchor, kind)`、`sidereal_longitude_deg`/`tropical_longitude_deg` 的锚点重载；锚点值视为参考时刻平 ayanamsa，按 `normalize(anchor + P03(jd_tt) − P03(anchor.jd_tt) + (True 时 Δψ(jd_tt)))` 传播，`True` 只在目标日期加 IAU 2000B 章动；锚点两项须有限、`kind` 已定义；不改既有系统重载、`Chart`、`ChartOptions`、`sidereal_chart`、星历、盘种、界面或 LAP；桩盘（Lahiri/Fagan 锚点与系统一致、任意锚点、双向换算/回绕、错误路径）与真实 DE440s 测试；见 [ADR-0430](docs/adr/0430-ayanamsa-custom-anchor.md)；
- [x] 恒星黄道自定义锚点接入 `SiderealOptions`/`build_chart`：`SiderealOptions` 追加 `std::optional<AyanamsaAnchor> anchor`（有值优先于 `system`，`enabled=false` 忽略）；新增 `AnchoredSiderealChart` 与 `sidereal_chart(chart, anchor, kind)` 重载（按既有规则换算整盘、回显 anchor/kind/速度）；`build_chart` 恒星分支在 anchor 有值时优先调用锚点重载；不改既有 system/kind 重载、`SiderealChart`、`Chart` 布局、`AyanamsaSystem`、应用或 LAP；桩测试（Lahiri 锚点等价、回显、NaN/已标记错误、build_chart 锚点与 `enabled=false` 热带）验证；见 [ADR-0451](docs/adr/0451-western-sidereal-anchor-chart-options.md)；
- [x] 恒星黄道新增 Krishnamurti（KP）体系：`AyanamsaSystem` 追加 `Krishnamurti`，`ayanamsa_system_name` 返回 `Krishnamurti`；以 J1900.0（JD 2415020.0 TT）的公开锚点 `22°21′50″` 按既有 IAU 2006 P03 总进动传播（不使用 KP 的 Newcomb 线性年率；`True` 仍加 IAU 2000B 黄经章动），锚点 Mean 精确回显；应用 `--ayanamsa-system` 接受 `krishnamurti`/`kp`，默认仍 Fagan/Bradley；既有 Fagan/Bradley、Lahiri 值与视图/LAP 格式不变；领域与应用测试及真实 LAP（`恒星黄道 · Krishnamurti · 平 · 黄经偏移 24.122° · 12 锚点`）验证；见 [ADR-0467](docs/adr/0467-western-ayanamsa-krishnamurti.md)；
- [x] 恒星黄道新增 Raman 体系：`AyanamsaSystem` 追加 `Raman`，`ayanamsa_system_name` 返回 `Raman`；以 J1912.0（JD 2419403.0 TT）的公开锚点 `21°11′29″` 按既有 IAU 2006 P03 总进动传播（不使用 Raman 自身线性年率；`True` 仍加 IAU 2000B 黄经章动），锚点 Mean 精确回显；应用 `--ayanamsa-system` 接受 `raman`，默认仍 Fagan/Bradley；既有 Fagan/Bradley、Lahiri、Krishnamurti 值与视图/LAP 格式不变；领域与应用测试及真实 LAP（`恒星黄道 · Raman · 平 · 黄经偏移 22.782° · 12 锚点`）验证；见 [ADR-0470](docs/adr/0470-western-ayanamsa-raman.md)；
- [x] 恒星黄道新增 Yukteshwar 体系：`AyanamsaSystem` 追加 `Yukteshwar`，`ayanamsa_system_name` 返回 `Yukteshwar`；以 1894 年春分（JD 2412908.124575 TT）的公开锚点 `20°54′36″`（《The Holy Science》；部分版本记 1893 年）按既有 IAU 2006 P03 总进动传播（不使用 Yukteshwar 的 54″/年线性岁差；`True` 仍加 IAU 2000B 黄经章动），锚点 Mean 精确回显；应用 `--ayanamsa-system` 接受 `yukteshwar`，默认仍 Fagan/Bradley；既有 Fagan/Bradley、Lahiri、Krishnamurti 与 Raman 值及视图/LAP 格式不变；领域与应用测试及真实 LAP（`恒星黄道 · Yukteshwar · 平 · 黄经偏移 22.749° · 12 锚点`）验证；见 [ADR-0473](docs/adr/0473-western-ayanamsa-yukteshwar.md)；
- [x] 恒星黄道新增 Usha/Shashi 体系：`AyanamsaSystem` 追加 `UshaShashi`，`ayanamsa_system_name` 返回 `Usha/Shashi`；以 J1900.0（JD 2415020.0 TT）的公开锚点 `18°39′39″.46`（Usha & Shashi《Hindu Astrological Calculations》1978，经 Swiss Ephemeris 公开文档转述）按既有 IAU 2006 P03 总进动传播（`True` 仍加 IAU 2000B 黄经章动），锚点 Mean 精确回显；应用 `--ayanamsa-system` 接受 `usha-shashi`，默认仍 Fagan/Bradley；既有 Fagan/Bradley、Lahiri、Krishnamurti、Raman 与 Yukteshwar 值及视图/LAP 格式不变；领域与应用测试及真实 LAP（`恒星黄道 · Usha/Shashi · 平 · 黄经偏移 20.419° · 12 锚点`）验证；见 [ADR-0481](docs/adr/0481-western-ayanamsa-usha-shashi.md)；
- [x] 恒星黄道新增 De Luce 体系：`AyanamsaSystem` 追加 `DeLuce`，`ayanamsa_system_name` 返回 `De Luce`；以 1 Jan 1 BCE（儒略历，天文年 0；JD 1721057.5 TT）的零 ayanamsa 锚点（0°；Robert DeLuce《Constellational Astrology》1963 p.5，Swiss Ephemeris 公开文档说明其 2.09 版按该历元零值 + 标准岁差校正）按既有 IAU 2006 P03 总进动传播（`True` 仍加 IAU 2000B 黄经章动），锚点 Mean 精确回显；应用 `--ayanamsa-system` 接受 `de-luce`，默认仍 Fagan/Bradley；既有体系值及视图/LAP 格式不变；领域与应用测试及真实 LAP（`恒星黄道 · De Luce · 平 · 黄经偏移 28.177° · 12 锚点`）验证；见 [ADR-0486](docs/adr/0486-western-ayanamsa-deluce.md)；
- [x] 恒星黄道新增 Hipparchos 体系：`AyanamsaSystem` 追加 `Hipparchos`，`ayanamsa_system_name` 返回 `Hipparchos`；以 JD 1674484.0 TT 的公开锚点 `−9°20′`（−9.33333°；Swiss Ephemeris 公开 ayanamsa 表的 `Hipparchos` 行）按既有 IAU 2006 P03 总进动传播（`True` 仍加 IAU 2000B 黄经章动），负值经归一化后锚点 Mean 为 `350°40′00″`；应用 `--ayanamsa-system` 接受 `hipparchos`（及 `hipparchus`、`Hipparchos`、`Hipparchus`），默认仍 Fagan/Bradley；既有体系值及视图/LAP 格式不变；领域与应用测试及真实 LAP（`恒星黄道 · Hipparchos · 平 · 黄经偏移 20.609° · 12 锚点`）验证；见 [ADR-0489](docs/adr/0489-western-ayanamsa-hipparchos.md)；
- [x] 恒星黄道新增 Sassanian 体系：`AyanamsaSystem` 追加 `Sassanian`，`ayanamsa_system_name` 返回 `Sassanian`；以 JD 1927135.8747793 TT（约公元 564 年 3 月 18 日）的零 ayanamsa 锚点（0°；Swiss Ephemeris 公开 ayanamsa 表的 `Sassanian` 行）按既有 IAU 2006 P03 总进动传播（`True` 仍加 IAU 2000B 黄经章动）；应用 `--ayanamsa-system` 接受 `sassanian`（及 `Sassanian`），默认仍 Fagan/Bradley；既有体系值及视图/LAP 格式不变；领域与应用测试及真实 LAP（`恒星黄道 · Sassanian · 平 · 黄经偏移 20.355° · 12 锚点`）验证；见 [ADR-0494](docs/adr/0494-western-ayanamsa-sassanian.md)；
- [x] 恒星黄道新增 Babylonian/Britton 体系：`AyanamsaSystem` 追加 `BabylonianBritton`，`ayanamsa_system_name` 返回 `Babylonian/Britton`；以 JD 1721057.5 TT（1 Jan 1 BCE 儒略历）的公开锚点 −3.2°（John P. Britton 2010 论文；Swiss Ephemeris 公开 ayanamsa 表的 `Babylonian/Britton` 行）按既有 IAU 2006 P03 总进动传播（`True` 仍加 IAU 2000B 黄经章动），负值经归一化后锚点 Mean 为 `356°48′`；应用 `--ayanamsa-system` 接受 `babylonian-britton`（及 `babylonian_britton`、`britton`、`Babylonian/Britton`、`BabylonianBritton`），默认仍 Fagan/Bradley；既有体系值及视图/LAP 格式不变；领域与应用测试及真实 LAP（`恒星黄道 · Babylonian/Britton · 平 · 黄经偏移 24.977° · 12 锚点`）验证；见 [ADR-0501](docs/adr/0501-western-ayanamsa-babylonian-britton.md)；
- [x] 恒星黄道新增 Vettius Valens 体系：`AyanamsaSystem` 追加 `VettiusValens`，`ayanamsa_system_name` 返回 `Vettius Valens`；以 JD 1775845.5 TT（1 Jan 150 CE 儒略历）的公开锚点 −2.9422°（Swiss Ephemeris 公开 ayanamsa 表的 `Vettius Valens` 行，注明由 Holden 1995 p.12 的 Valens 历元导出，取月交点口径）按既有 IAU 2006 P03 总进动传播（`True` 仍加 IAU 2000B 黄经章动），负值经归一化后锚点 Mean 为 `357°03′28″`；应用 `--ayanamsa-system` 接受 `vettius-valens`（及 `vettius_valens`、`valens`、`Vettius Valens`、`VettiusValens`），默认仍 Fagan/Bradley；既有体系值及视图/LAP 格式不变；领域与应用测试及真实 LAP（`恒星黄道 · Vettius Valens · 平 · 黄经偏移 23.157° · 12 锚点`）验证；见 [ADR-0502](docs/adr/0502-western-ayanamsa-vettius-valens.md)；
- [x] 恒星黄道新增 499 CE 印度六体系：`AyanamsaSystem` 追加 `Suryasiddhanta`、`SuryasiddhantaMeanSun`、`Aryabhata`、`AryabhataMeanSun`、`SSRevati`、`SSCitra`；以 21 Mar 499 CE（JD 1903396.8128654 TT，mean equinox of date，Ujjain；Aryabhata 为 JD 1903396.7895321 TT）的公开锚点（Suryasiddhanta/Aryabhata 0°、Suryasiddhanta, mean Sun −0.21463395°、Aryabhata, mean Sun −0.23763238°、SS Revati −0.79167046°、SS Citra 2.11070444°；Swiss Ephemeris 公开 ayanamsa 表同名行）按既有 IAU 2006 P03 总进动传播（`True` 仍加 IAU 2000B 黄经章动），负值归一化；应用 `--ayanamsa-system` 接受 `suryasiddhanta`、`suryasiddhanta-mean-sun`、`aryabhata`、`aryabhata-mean-sun`、`ss-revati` 或 `ss-citra`（及下划线与简写别名），默认仍 Fagan/Bradley；既有体系值及视图/LAP 格式不变；领域与应用测试及真实 LAP（六个摘要，如 `恒星黄道 · Suryasiddhanta · 平 · 黄经偏移 21.257° · 12 锚点`）验证；见 [ADR-0503](docs/adr/0503-western-ayanamsa-indian-499ce.md)；
- [x] 恒星黄道新增巴比伦黄道零点六体系：`AyanamsaSystem` 追加 `BabylonianKugler1`、`BabylonianKugler2`、`BabylonianKugler3`、`BabylonianHuber`、`BabylonianEtaPiscium`、`BabylonianAldebaran`；以 Swiss Ephemeris 公开 ayanamsa 表同名行的锚点（Kugler 1/2/3 为 JD 1684532.5 TT 的 −5.66667°/−4.26667°/−3.41667°，Huber 为 −4.46667°，Aldebaran 为 −4.44138598°；Eta Piscium 为 JD 1673941 TT 的 −5.079167°）按既有 IAU 2006 P03 总进动传播（`True` 仍加 IAU 2000B 黄经章动），负值归一化；应用 `--ayanamsa-system` 接受 `babylonian-kugler-1`、`babylonian-kugler-2`、`babylonian-kugler-3`、`babylonian-huber`、`babylonian-eta-piscium` 或 `babylonian-aldebaran`（及下划线与简写别名），默认仍 Fagan/Bradley；既有体系值及视图/LAP 格式不变；领域与应用测试及真实 LAP（六个摘要，如 `恒星黄道 · Babylonian/Kugler 1 · 平 · 黄经偏移 23.895° · 12 锚点`）验证；见 [ADR-0504](docs/adr/0504-western-ayanamsa-babylonian-reconstructions.md)；
- [x] 恒星黄道新增剩余有锚点体系：`AyanamsaSystem` 追加 `J2000`、`J1900`、`B1950`、`Aryabhata522`、`Lahiri1940`、`LahiriVP285`、`KrishnamurtiVP291`、`LahiriICRC`、`SkydramMardyks`、`GalacticEquatorFiorenza`；锚点取 Swiss Ephemeris 公开 ayanamsa 表同名行（J2000/J1900/B1950 零锚点、Aryabhata 522/VP285/VP291 零锚点、Lahiri 1940 22.44597222°、Lahiri ICRC 23.25°−0.00464207°、Skydram 30°、Fiorenza 25°），按既有 IAU 2006 P03 总进动传播；Lahiri 1940/ICRC 不使用 Newcomb 多项式（按 P03，可能有角秒级差异）；应用 `--ayanamsa-system` 接受 `j2000`、`j1900`、`b1950`、`aryabhata-522`、`lahiri-1940`、`lahiri-vp285`、`krishnamurti-vp291`、`lahiri-icrc`、`skydram`、`galactic-equator-fiorenza`（及下划线与名称写法），默认仍 Fagan/Bradley；既有体系值及视图/LAP 格式不变；领域与应用测试及真实 LAP（十个摘要，如 `恒星黄道 · Lahiri 1940 · 平 · 黄经偏移 24.204° · 12 锚点`）验证；见 [ADR-0506](docs/adr/0506-western-ayanamsa-remaining-anchors.md)；
- [x] 恒星黄道新增命名动态 ayanamsa（真 Citra 与真 Mula）：新增 `true_citra_ayanamsa_deg(provider, jd_tdb)`（等价 `spica_ayanamsa_deg`，Spica 恒星黄经恒为 180°）与 `true_mula_ayanamsa_deg(provider, jd_tdb)`（K. Chandra Hari，Shaula/λ Sco 恒星黄经恒为 240°，即 `normalize(Shaula 视黄经 − 240°)`，与 `star_ayanamsa_deg(provider, FixedStar::Shaula, 240.0, jd_tdb)` 等价）；随固定恒星自行与视位置变化；错误带 `true citra ayanamsa`/`true mula ayanamsa` 上下文；不改 `AyanamsaSystem`、核心 `ayanamsa` 函数、`Chart`、应用视图或 LAP（整盘用通用 `star_sidereal_chart`；应用沿用 `--star-defined-ayanamsa Spica:180`/`Shaula:240`）；真实 DE440s 测试与真实 LAP（`恒星黄道 · Shaula 定义 240.000° · 黄经偏移 24.943° · 12 锚点`）验证；True Revati/True Pushya 需补 ζ Psc/δ Cnc 星表；见 [ADR-0507](docs/adr/0507-western-named-true-ayanamsas.md)；
- [x] 恒星黄道新增命名动态 ayanamsa（真 Revati 与真 Pushya）：新增 `true_revati_ayanamsa_deg(provider, jd_tdb)`（ζ Psc 视黄经恒为 359°50′＝双鱼 29°50′）与 `true_pushya_ayanamsa_deg(provider, jd_tdb)`（δ Cnc 视黄经恒为 106°＝巨蟹 16°，PVRN Rao）；ζ Psc 与 δ Cnc 使用内部 BSC5 记录（HR 361：01h13m43.9s +07°34′31″、pm +0.144/−0.056；HR 3461：08h44m41.1s +18°09′15″、pm −0.018/−0.228），不进入公开的 60 颗固定恒星目录（既有固定恒星视图/LAP 计数不变）；`fixed_star_position` 的视位置核心提取为内部共享函数，原行为与错误文本不变；错误分别带 `true revati ayanamsa`/`true pushya ayanamsa` 上下文；不改 `AyanamsaSystem`、`Chart`，未接入 `--star-defined-ayanamsa` 或 LAP；真实 DE440s 测试（J2000 约 20.044°/22.722°、百年变化约 1.3972°、NaN 路径）验证；见 [ADR-0508](docs/adr/0508-western-true-revati-pushya-ayanamsas.md)；
- [x] 恒星黄道新增银心动态 ayanamsa（四个银心口径）：新增 `galactic_center_0_sagittarius_ayanamsa_deg`（Sgr A* 视黄经 − 240°）、`galactic_center_0_capricorn_ayanamsa_deg`（− 270°）、`galactic_center_gil_brand_ayanamsa_deg`（− (210° + 90° × 0.3819660113)）与 `dhruva_galactic_center_ayanamsa_deg`（沿日期真赤道时圈极投影到黄道后 − 246.6667°，Wilhelm）；银心 Sgr A* 使用公开 ICRS 坐标（RA 266.4168371°、Dec −29.0078106°）与 0 自行，视位置链含自行、太阳引力偏折、周年光行差、岁差与章动，`RecordedStarPosition` 增加极投影黄经；不改 `AyanamsaSystem`、`Chart`、公开 60 颗目录、应用或 LAP；真实 DE440s 测试（J2000 约 26.8422°/356.8422°/22.4653°/20.0352°、0 Cap = 0 Sag − 30°、Gil Brand = 0 Sag − 4.37694°、百年变化、NaN 路径）验证；见 [ADR-0509](docs/adr/0509-western-galactic-center-ayanamsas.md)；
- [x] 恒星黄道新增银道面动态 ayanamsa（IAU 1958、2010 银极、Ardra）：新增 `galactic_equator_iau1958_ayanamsa_deg(jd_tdb)`（IAU 1958 银极黄经 − 150°，节点在射手 0°）、`galactic_equator_ayanamsa_deg(jd_tdb)`（Liu/Zhu/Zhang 2010 现代银极 − 150°）与 `galactic_equator_mula_ayanamsa_deg(jd_tdb)`（现代银极 − 150° − 6°40′，Mula 中段/Ardra）；银极取公开 ICRS 坐标（IAU 1958 RA 192.85948°、Dec +27.12825°；2010 RA 192.9029799°、Dec 27.1031092°），只做 ICRS→日期真赤道→真黄道换算（无周年光行差/引力偏折）；内部 `reduction.hpp` 公开 `true_obliquity_rad`；错误带 `galactic equator ayanamsa` 上下文；不改 `AyanamsaSystem`、`Chart`、应用或 LAP；真实 DE440s/纯函数测试（J2000 约 30.0194°/30.0722°/23.4056°、Mula = Galactic Equator − 6°40′、现代 − IAU 1958 约 0.05287°、百年变化（约 1.4094°）、NaN 路径）验证；见 [ADR-0510](docs/adr/0510-western-galactic-equator-ayanamsas.md)；
- [x] 恒星黄道补齐 Swiss 剩余三体系：`AyanamsaSystem` 追加 `DjwhalKhul`（J1900 锚点 360°−333.0369024° = 26.9630976°，按 P03 传播；名称 `Djwhal Khul`）与 `JNBhasin`（J1900 锚点 360°−338.634444° = 21.365556°，按 P03 传播；名称 `J.N. Bhasin`）；新增 `true_sheoran_ayanamsa_deg(provider, jd_tdb)`（δ Cnc 视黄经 − 103.49264221625°，Sunil Sheoran 2017，复用 True Pushya 内部 BSC5 记录，与 True Pushya 之差恒为 2.50735778375°）；应用 `--ayanamsa-system` 接受 `djwhal-khul`、`jn-bhasin`（及别名）；至此 Swiss 公开表 0–46 号 47 个预定义体系在本库均有领域入口（35 个静态 + 12 个动态）；不改既有体系值、视图/LAP 格式、页面、盘种或布局；领域与应用测试及真实 LAP（`恒星黄道 · Djwhal Khul · 平 · 黄经偏移 28.721° · 12 锚点`、`恒星黄道 · J.N. Bhasin · 平 · 黄经偏移 23.124° · 12 锚点`）验证；见 [ADR-0511](docs/adr/0511-western-ayanamsa-final-three.md)；
- [x] 恒星黄道命名动态 ayanamsa 统一入口与整盘换算：新增 `NamedDynamicAyanamsa`（12 值）、`named_dynamic_ayanamsa_name`、`named_dynamic_ayanamsa_deg(provider, ayanamsa, jd_tdb)`（转发既有 12 个独立函数，保留错误上下文；未知枚举 `named dynamic ayanamsa: invalid ayanamsa`）与 `named_dynamic_sidereal_chart(provider, chart, ayanamsa)`（返回 `NamedDynamicSiderealChart`：以 chart.request.jd_tdb 求 ayanamsa 与 TDB ±0.5 天速度，按既有规则换算十曜黄经/速度/星座/逆行、上升/中天与十二宫头，`request.options.sidereal` 保持关闭；错误带 `named dynamic sidereal chart` 上下文）；内部 `convert_sidereal_chart` 同时供 Spica 与通用星定义整盘换算使用（行为与错误文本不变）；不改 `AyanamsaSystem`、`Chart`、应用或 LAP；真实 DE440s 测试（12 枚举等价、整盘换算、非法枚举/NaN/已标记输入）验证；见 [ADR-0512](docs/adr/0512-western-named-dynamic-ayanamsa-entry.md)；
- [x] 应用命名动态 ayanamsa 启动选项与只读 LAP 状态：新增 `WesternNamedDynamicSiderealChartViewModel` 与 `make_western_named_dynamic_sidereal_chart_view_model(provider, chart, ayanamsa)`（`summary` 如 `恒星黄道 · True Citra 定义 · 黄经偏移 N.NNN° · 12 锚点`，12 条 `锚点 本命 X° 恒星 Y°`）；`app/src/main.cpp` 新增 `--dynamic-ayanamsa NAME`（`true-citra`、`true-revati`、`true-pushya`、`true-mula`、`true-sheoran`、`gc-0-sag`、`gc-0-cap`、`gil-brand`、`dhruva`、`gal-equ-iau1958`、`gal-equ`、`gal-equ-mula` 及别名；非法名称退出码 2），本命视图初始与每次重建后构建并写入 `WesternViewModel::named_dynamic_sidereal_chart`（失败打印 `命名动态 ayanamsa 视图失败` 并留空）；LAP 新增只读 `state.named_dynamic_sidereal_chart`/`state.named_dynamic_sidereal_chart_list`；不改既有视图/状态、页面、盘种或视觉；app 测试（12 枚举对比、True Citra 与 Spica 一致、非法枚举/NaN）与真实 LAP（`恒星黄道 · True Citra 定义 · 黄经偏移 24.199° · 12 锚点`、Gil Brand 22.832°、Galactic Equator mid-Mula 23.774°）验证；见 [ADR-0513](docs/adr/0513-app-named-dynamic-ayanamsa-view-lap-state.md)；
- [x] 西洋 Sunshine（Treindl）宫制：`HouseSystem` 末尾追加 `SunshineTreindl`；新增五参 `house_cusps(system, last, true_obliquity, latitude, sun_declination_deg)`，四参对 Sunshine 返回错误（不静默回退），五参对非 Sunshine 委托四参；以太阳视赤纬求升差 AD，昼/夜半日弧三等分后经球面三角投影到黄道，宫头 1/10 为上升/中天、4/7 为对宫；`normalize(上升 − 中天)` 为负时先同时翻转上升与中天，中天在地平线下（`|φ − δ_MC| > 90°`）时 2/3/5/6/8/9/11/12 宫头各加 180°；`c < 1e-6°` 退化、太阳赤纬 NaN/±90°/越界、四参调用均报错；应用仅补宫制名称映射 `Sunshine (Treindl)`，选择器、LAP、页面与视觉不变；9 组 Swiss 2.10.03 I 参考样本差 < 1e-6°（含 80°N 轴交换与中天翻转、89°N、−30°、赤道），并核对五参对 Placidus/整宫制/Porphyry/Horizontal 与四参一致；见 [ADR-0514](docs/adr/0514-western-sunshine-treindl-house-system.md)；
- [x] 西洋 Sunshine 宫制接入 `build_chart`：`build_chart` 在 `ChartOptions::house_system == SunshineTreindl` 时，以 provider 的太阳视黄经/黄纬（`jd_tdb`）与真黄赤交角求太阳视赤纬，再调用五参 `house_cusps`；内部辅助 `sun_declination_for_chart` 检查太阳位置有限与交角合法，错误带 `houses: sun declination:` 上下文；其他宫制保持四参调用、不增加星历调用；透传 `ChartOptions` 的建盘路径自动支持，`house_cusp_phased_aspects`/`fixed_star_cusp_phased_aspects`/组合盘参考地点等仍四参重算的路径对 Sunshine 返回明确错误；不改 `Chart`、`ChartOptions`、应用选择器、LAP、页面或既有宫制行为；桩测试（宫头与直接五参一致、Sun 失败/非有限、相位函数报错）与真实 DE440s 测试（kJd 北京太阳视赤纬 −19.917688722° 对 Swiss −19.917688698°，差 2.4e-8°；宫头一致）验证；见 [ADR-0515](docs/adr/0515-western-sunshine-chart-integration.md)；
- [x] 西洋 Sunshine 宫头入相/出相接入：`house_cusp_phased_aspects` 新增带 provider 重载 `(provider, chart, orbs = {})`，Sunshine 在 `jd_tdb ± 0.001` 天以太阳视黄经/黄纬与该时刻真黄赤交角求太阳视赤纬后走五参 `house_cusps`（宫头速度含太阳视赤纬随时间的变化）；其他宫制不调用 provider、结果与无 provider 重载一致；无 provider 重载对 Sunshine 报错；`fixed_star_cusp_phased_aspects` 的宫头速度重算按同一方式支持 Sunshine；抽取共享内部 `house_cusp_phased_aspects_with` 供两重载复用；不改 `Chart`、应用选择器/LAP/页面或既有宫制结果，组合盘参考地点仍对 Sunshine 返回明确错误；桩测试（Sunshine provider 重载成功、逐条 application 与独立五参宫头速度一致、非 Sunshine 委托一致、Sun 失败）与真实 DE440s 固定恒星宫头相位测试验证；见 [ADR-0516](docs/adr/0516-western-sunshine-cusp-phased-aspects.md)；
- [x] 西洋 Sunshine（Makransky）宫制变体：`HouseSystem` 末尾追加 `SunshineMakransky`；四参 `house_cusps` 对两种 Sunshine 都报需要太阳赤纬，五参按枚举分派；Makransky 按 Swiss Ephemeris 2.10.03 'i' 行为，以昼/夜半日弧三等分偏移求 `a`/`b`/`c`/`f`/`zd`/`pole`/`q`/`w` 后按 `w` 分支投影，`normalize(上升 − 中天)` 为负时只翻转上升（中天不变），南半球按 `180° + rah` 与宫头 `+180°` 规则，`|tan δ⊙ tan φ| ≥ 1` 报错；`build_chart`、`house_cusp_phased_aspects` 的 provider 重载与 `fixed_star_cusp_phased_aspects` 均支持两种 Sunshine；应用仅补名称映射 `Sunshine (Makransky)`，选择器/LAP/页面不变；9 组 Swiss 2.10.03 'i' 参考样本差 < 1e-6°（含 89°S/80°N 轴翻转、58.5°N 的 md=90、89°N、−30° 南纬、赤道），`build_chart` 桩测试、provider 宫头相位路径与真实 DE440s 集成测试验证；见 [ADR-0517](docs/adr/0517-western-sunshine-makransky-house-system.md)；
- [x] 应用宫制启动选项扩展到全部 24 种与宫头相位 provider 视图：`app/src/main.cpp` 的 `--house-system` 解析忽略大小写并忽略连字符/下划线/空格/括号后匹配全部 24 种规范名（保留 Placidus/整宫制中文别名，非法值退出码 2）；新增 `house_system_id` 为 LAP `state.house_system`/`state.input_house_system` 返回规范 id（`whole_sign`、`sunshine_treindl`、`sunshine_makransky` 等）；帮助文本同步；`app/src/western_view_model.hpp/.cpp` 新增带 provider 的 `make_western_house_cusp_phased_aspect_view_model` 重载并抽取共享渲染辅助，主程序初始与重建两处改用该重载，Sunshine 两解在该视图可用；输入面板选择器、页面、布局、绘制与截图不变；app 测试（provider 视图、Sunshine 无 provider 报错/provider 视图与领域一致）与真实 LAP（`sunshine-treindl` 42 条、`sunshine-makransky` 42 条、`horizontal` 12 条，非法 `bogus` 退出 2）验证；见 [ADR-0518](docs/adr/0518-app-house-system-options-and-cusp-view.md)；
- [x] 极区上升点修正：`angles()` 在 `|φ| + ε > 90°` 且原公式交点位于西方地平线（时角 `(0°, 180°)`）时翻转 180° 取上升交点，退化切线取东点（`LAST + 90°`），接近 0°/360° 的极小值归零；中天保持原公式；内部保留原始角度供 Sunshine 两解沿用既有轴线规则；Savard-A 按原始轴判定在极区交换 4/10 宫头；Pullen SD/SR、Sripati、Krusinski、Savard-A 在 LAST 240°/ε 23.4/φ 70° 由“象限顺序报错”改为可计算并与 Swiss 2.10.03 的 12 宫头一致；新增 `angles()` 极区测试与 912 组网格核对（最大差 4.95e-10°）；不改公开签名、非极区结果与 Sunshine 参考值；见 [ADR-0519](docs/adr/0519-western-polar-ascendant-correction.md)；
- [x] 西洋宫制极区收尾（Campanus/Regiomontanus/Topocentric/APC）：新增内部 `polar_house_axis_flip` 与 `flip_polar_house_axes`；极区（`|φ| ≥ 90° − ε`）且原始 `AC−MC` 为负时，Campanus、Regiomontanus、Topocentric 保持 1/7 为校正后的上升/下降、其余宫头加 180°；APC 改用原始轴计算并把 12 宫头整体加 180°；新增六组 Swiss 2.10.03 高纬参考测试（C 在 −89°/−80°、R/T 在 −89°、APC 在 −70°/67°）；开发期 22 宫制高纬网格中 C/R/T 差异清零、APC 由 90 例降至 86 例无回退；不改公开 API、非极区结果与其余宫制；见 [ADR-0520](docs/adr/0520-western-polar-house-flips.md)；
- [x] 西洋 APC 闭式实现与 Placidus 极圈拒绝：APC 改为公开 `apc_sector` 闭式（`κ`/`δ_A`/`a` 与黄道投影公式、`k` 按地平上/下取值），极区按 `|φ| ≥ 90° − ε` 且原始 `AC−MC` 为负把 12 宫头整体加 180°；Placidus 在极圈显式返回错误；现有 APC 独立几何测试继续通过；新增 Placidus 南极圈拒绝测试；开发期 APC 1008 组网格与 Swiss 2.10.03 一致（最大差 2.6e-11°），22 宫制高纬网格 3520 例全部一致或双方报错；见 [ADR-0521](docs/adr/0521-western-apc-closed-form-and-placidus-polar.md)；
- [x] 西洋 Horizontal（Azimuthal）宫制：`HouseSystem` 末尾追加 `Horizontal`；`house_cusps` 由 LAST/真黄赤交角/纬度构造地平框架，宫头 1..6 取方位角 A_h 的过天顶垂直圈与黄道交点（φ≥0 时 A_h = 90°−30°(h−1)、φ<0 时 90°+30°(h−1)；赤道按北半球方向），第 4 宫头为天底，第 7..12 宫头为对应加 180°；黄道过天顶/天底或垂直圈与黄道重合时报错；应用仅补名称映射 `Horizontal`；领域测试网格核对方位角、对宫与天底/中天，Swiss 2.10.03 H 参考样本（lat 40/−30）差 < 1e-6°，并记录 Swiss 在低南纬/部分恒星时与公开定义相差 180° 的边界；见 [ADR-0505](docs/adr/0505-western-horizontal-house-system.md)；
- [x] 西洋角度参与黄经相位：`western.hpp` 新增 `ChartPointAspect`、`ChartPointAspectSet` 与 `chart_point_aspects(chart, orbs = {})`；对十曜（`kBodyOrder`）、上升与中天 12 个 `ChartPoint` 每对 `first < second` 以 `AspectOrbs`（默认五主相位，次相位字段显式启用；逐项覆盖）按 `match_aspect` 取最佳相位，按 `first`/`second` 排序，`ChartPointAspectSet` 回显 `aspect_orbs`；需要十曜、上升/中天黄经有限与容许度合法，不读 `Chart::aspects`、星体黄纬或速度、不调用星历、不改 `Chart`；不含十二宫头其余宫头、恒星、虚点、中点、赫尔墨斯点、入相/出相、页面或 LAP；桩盘与真实 DE440s 测试；见 [ADR-0482](docs/adr/0482-western-chart-point-aspects.md)；
- [x] 西洋宫头参与黄经相位：`western.hpp` 新增 `HouseCuspAspect`、`HouseCuspAspectSet` 与 `house_cusp_aspects(chart, orbs = {})`；十曜（`kBodyOrder`）与十二宫头（`chart.houses.cusp_longitudes_deg`）共 22 个 `AspectPatternHouseMember` 锚点，每对 `first < second` 以 `AspectOrbs`（默认五主相位，次相位字段显式启用、容许度可逐项覆盖）按 `match_aspect` 取最佳相位，按枚举序排序，`HouseCuspAspectSet` 回显 `aspect_orbs`；不额外加入 `Chart::angles` 的上升/中天；需要十曜与十二宫头黄经有限与容许度合法，不读 `Chart::aspects`、星体黄纬或速度、不调用星历、不改 `Chart`；不含 `Chart::angles`、恒星、虚点、中点、赫尔墨斯点、入相/出相、页面或 LAP；桩盘与真实 DE440s 测试；见 [ADR-0484](docs/adr/0484-western-house-cusp-aspects.md)；
- [x] 西洋月球虚点参与黄经相位：`western.hpp` 新增 `LunarPointAspect`、`LunarPointAspectSet` 与 `lunar_point_aspects(provider, chart, node_model, orbs = {})`；十曜（`kBodyOrder`）与六月球虚点（`lunar_point_positions` 顺序：北/南交点、平/真莉莉丝、平/真近地点）共 16 个 `AspectPatternMember` 锚点，每对 `first < second` 以 `AspectOrbs`（默认五主相位，次相位字段显式启用、可逐项覆盖）按 `match_aspect` 取最佳相位，按枚举序排序，`LunarPointAspectSet` 回显 `aspect_orbs` 与 `node_model`；不额外加入上升/中天、十二宫头、恒星、中点或七赫尔墨斯点；需要十曜与六虚点黄经有限、容许度合法、node model 合法与 `lunar_point_positions` 前提，不读 `Chart::aspects`、速度，不调用 `build_chart`、不改 `Chart`；不含入相/出相、页面或 LAP；桩盘与真实 DE440s 测试；见 [ADR-0495](docs/adr/0495-western-lunar-point-aspects.md)；
- [x] 西洋七赫尔墨斯点参与黄经相位：`western.hpp` 新增 `HermeticLotAspect`、`HermeticLotAspectSet` 与 `hermetic_lot_aspects(chart, orbs = {})`；十曜（`kBodyOrder`）与 `hermetic_lots` 七点（福、精神、爱欲、必然、勇气、胜利、复仇）共 17 个 `AspectPatternLotMember` 锚点，每对 `first < second` 以 `AspectOrbs`（默认五主相位，次相位字段显式启用、可逐项覆盖）按 `match_aspect` 取最佳相位，按枚举序排序，`HermeticLotAspectSet` 回显 `aspect_orbs` 与 `day_chart`；不额外加入上升/中天、十二宫头、月球虚点、恒星或中点；需要容许度合法并满足 `hermetic_lots` 前提，不读 `Chart::aspects`/速度，不调用星历、不改 `Chart`；不含入相/出相、页面或 LAP；桩盘与真实 DE440s 测试；见 [ADR-0497](docs/adr/0497-western-hermetic-lot-aspects.md)；
- [x] 西洋四辅助点参与黄经相位：`western.hpp` 新增 `AuxiliaryPointAspect`、`AuxiliaryPointAspectSet` 与 `auxiliary_point_aspects(chart, orbs = {})`；十曜（`kBodyOrder`）与 `auxiliary_points` 四点（宿命点、反宿命点、东升点、西降点）共 14 个 `AspectPatternAuxiliaryPointMember` 锚点，每对 `first < second` 以 `AspectOrbs`（默认五主相位，次相位字段显式启用、可逐项覆盖）按 `match_aspect` 取最佳相位，按枚举序排序，`AuxiliaryPointAspectSet` 回显 `aspect_orbs` 与 GAST/交角/纬度；不额外加入上升/中天、十二宫头、月球虚点、七赫尔墨斯点、恒星或中点；需要容许度合法并满足 `auxiliary_points` 前提，不读 `Chart::aspects`/速度，不调用星历、不改 `Chart`；不含入相/出相、页面或 LAP；桩盘与真实 DE440s 测试；见 [ADR-0499](docs/adr/0499-western-auxiliary-point-aspects.md)；
- [x] 应用四辅助点相位语义视图及只读 LAP 状态：新增 `WesternAuxiliaryPointAspectViewModel`（`summary`/`aspects`/`aspects_text`）与 `make_western_auxiliary_point_aspect_view_model(chart, orbs = {})`；每条行 `<第一锚点> <相位中文名> <第二锚点> 分离 …° 容许 …°`，摘要 `十曜与四辅助点 · N 条黄经相位`；`WesternViewModel` 追加可选 `auxiliary_point_aspects`，主程序在本命视图初始与每次重建后以默认容许度调用（失败打印 `辅助点相位视图失败` 并留空）；LAP 新增只读 `state.auxiliary_point_aspects`/`state.auxiliary_point_aspects_list`；不改页面、盘种、布局、绘制或交互搜索面板；app 测试与真实 LAP（47 条、1578 字符）验证；见 [ADR-0500](docs/adr/0500-app-auxiliary-point-aspects-view-lap-state.md)；
- [x] 应用七赫尔墨斯点相位语义视图及只读 LAP 状态：新增 `WesternHermeticLotAspectViewModel`（`summary`/`aspects`/`aspects_text`）与 `make_western_hermetic_lot_aspect_view_model(chart, orbs = {})`；每条行 `<第一锚点> <相位中文名> <第二锚点> 分离 …° 容许 …°`，摘要 `十曜与七赫尔墨斯点 · 昼/夜盘 · N 条黄经相位`；`WesternViewModel` 追加可选 `hermetic_lot_aspects`，主程序在本命视图初始与每次重建后以默认容许度调用（失败打印 `赫尔墨斯点相位视图失败` 并留空）；LAP 新增只读 `state.hermetic_lot_aspects`/`state.hermetic_lot_aspects_list`；不改页面、盘种、布局、绘制或交互搜索面板；app 测试与真实 LAP（55 条、1830 字符）验证；见 [ADR-0498](docs/adr/0498-app-hermetic-lot-aspects-view-lap-state.md)；
- [x] 应用月球虚点相位语义视图及只读 LAP 状态：新增 `WesternLunarPointAspectViewModel`（`summary`/`aspects`/`aspects_text`）与 `make_western_lunar_point_aspect_view_model(provider, chart, node_model, orbs = {})`；每条行 `<第一锚点> <相位中文名> <第二锚点> 分离 …° 容许 …°`，摘要 `十曜与六月球虚点 · 真交点 · N 条黄经相位`；`WesternViewModel` 追加可选 `lunar_point_aspects`，主程序在本命视图初始与每次重建后以 `NodeModel::TrueNode` 与默认容许度调用（失败打印 `月球虚点相位视图失败` 并留空）；LAP 新增只读 `state.lunar_point_aspects`/`state.lunar_point_aspects_list`；不改页面、盘种、布局、绘制或交互搜索面板；app 测试与真实 LAP（65 条、2199 字符）验证；见 [ADR-0496](docs/adr/0496-app-lunar-point-aspects-view-lap-state.md)；
- [x] 应用宫头参与黄经相位语义视图及只读 LAP 状态：新增 `WesternHouseCuspAspectViewModel`（`summary`/`aspects`/`aspects_text`）与 `make_western_house_cusp_aspect_view_model(chart, orbs = {})`，调用 `house_cusp_aspects` 生成每条 `太阳 合相 第1宫头 分离 123.456° 容许 45.678°`、摘要 `十曜与十二宫头 · N 条黄经相位` 与 `aspects_text`；`WesternViewModel` 追加可选 `house_cusp_aspects`，主程序本命视图初始与每次重建后构建（失败打印 `宫头参与相位视图失败` 并留空）；LAP 新增只读 `state.house_cusp_aspects`/`state.house_cusp_aspects_list`；不改既有相位/格局视图与状态、页面或盘种；app 测试与真实 LAP（119 条、4198 字符）验证；见 [ADR-0485](docs/adr/0485-app-house-cusp-aspects-view-lap-state.md)；
- [x] 应用角度参与黄经相位语义视图及只读 LAP 状态：新增 `WesternChartPointAspectViewModel`（`summary`/`aspects`/`aspects_text`）与 `make_western_chart_point_aspect_view_model(chart, orbs = {})`，调用 `chart_point_aspects` 生成每条 `太阳 刑相 上升 分离 123.456° 容许 45.678°`、摘要 `十曜、上升与中天 · N 条黄经相位` 与 `aspects_text`；`WesternViewModel` 追加可选 `chart_point_aspects`，主程序本命视图初始与每次重建后构建（失败打印 `角度参与相位视图失败` 并留空）；LAP 新增只读 `state.chart_point_aspects`/`state.chart_point_aspects_list`；不改既有相位/格局视图与状态、页面或盘种；app 测试与真实 LAP（34 条、1120 字符）验证；见 [ADR-0483](docs/adr/0483-app-chart-point-aspects-view-lap-state.md)；
- [x] 恒星黄道 Spica 定义动态 ayanamsa：新增 `qizheng::western::spica_ayanamsa_deg(provider, jd_tdb)`（`normalize(Spica 视黄经 − 180°)`）、`SpicaSiderealChart` 与 `spica_sidereal_chart(provider, chart)`；在星历层按固定恒星表 Spica 视位置定义动态 ayanamsa 并换算十曜/上升/中天/宫头与速度，黄纬/落宫/相位保留；输入须未标记恒星黄道，结果 `request.options.sidereal` 保持关闭；不改 `AyanamsaSystem`/`SiderealOptions`/核心函数、应用或 LAP；真实 DE440s 测试（Spica 恒星黄经 180°、换算与错误路径）；见 [ADR-0442](docs/adr/0442-western-spica-defined-ayanamsa.md)；
- [x] 恒星黄道通用恒星定义动态 ayanamsa：新增 `qizheng::western::star_ayanamsa_deg(provider, star, sidereal_longitude_deg, jd_tdb)`（任意 `FixedStar` 视黄经减指定恒星黄经）、`StarDefinedSiderealChart` 与 `star_sidereal_chart(provider, star, sidereal_longitude_deg, chart)`；按 `sidereal_chart` 规则换算整盘并回显定义；输入须未标记恒星黄道、结果 `request.options.sidereal` 保持关闭；不改 Spica 特例、`AyanamsaSystem`/`SiderealOptions`、应用或 LAP；真实 DE440s 测试（Spica+180 等价、Regulus+150、错误路径）；见 [ADR-0448](docs/adr/0448-western-star-defined-ayanamsa.md)；
- [x] 应用通用恒星定义动态 ayanamsa 参数化语义视图：新增 `WesternStarDefinedSiderealChartViewModel` 与 `make_western_star_defined_sidereal_chart_view_model(provider, chart, star, sidereal_longitude_deg)`，以 `star_sidereal_chart` 换算整盘，回显 `star`/指定黄经/ayanamsa/速度并生成 12 条锚点文本与 `恒星黄道 · <星名> 定义 N.NNN° · 黄经偏移 N.NNN° · 12 锚点` 摘要；参数化视图（无固定默认），主程序不自动构建、不新增 LAP 状态；不改 Spica/system-kind 视图、页面、盘种、布局、绘制或截图；app 测试（Spica+180 等价、Regulus+150、错误路径）验证；见 [ADR-0449](docs/adr/0449-app-star-defined-sidereal-view.md)；
- [x] 应用通用恒星定义动态 ayanamsa 启动选项与只读 LAP 语义状态：新增 `--star-defined-ayanamsa STAR:DEG` 启动参数（默认关闭；星名按固定恒星目录英文名归一化匹配，黄经须有限）与 `StarDefinedAyanamsaOption`；启用时主程序在本命视图初始与每次重建后调用 `make_western_star_defined_sidereal_chart_view_model` 写入 `WesternViewModel::star_defined_sidereal_chart`（失败打印 `通用恒星定义视图失败` 并留空）；LAP 新增只读 `state.star_defined_sidereal_chart`/`state.star_defined_sidereal_chart_list`；不改 Spica/system-kind 视图/状态、页面、盘种、布局、绘制或截图；真实 LAP（regulus:150 摘要 `恒星黄道 · Regulus 定义 150.000° · 黄经偏移 0.190° · 12 锚点`、12 条 344 字符；默认空；非法参数退出 2）验证；见 [ADR-0450](docs/adr/0450-app-star-defined-ayanamsa-option-lap-state.md)；
- [x] 应用自定义 ayanamsa 锚点视图、启动选项与只读 LAP 语义状态：新增 `WesternAnchoredSiderealChartViewModel` 与 `make_western_anchored_sidereal_chart_view_model(chart, anchor, kind = True)`，以 `sidereal_chart(chart, anchor, kind)` 换算整盘并回显 anchor/kind/ayanamsa/速度，生成 12 条锚点文本与 `恒星黄道 · 自定义锚点 JD N.NNN N.NNN° · 真/平 · 黄经偏移 N.NNN° · 12 锚点` 摘要；新增启动参数 `--ayanamsa-anchor JD:DEG`（默认关闭，与 `--ayanamsa-kind` 配合），主程序本命视图初始与每次重建后构建并写入 `WesternViewModel::anchored_sidereal_chart`；LAP 新增只读 `state.anchored_sidereal_chart`/`state.anchored_sidereal_chart_list`；不改既有 Spica/system-kind/通用恒星定义视图/状态、页面、盘种、布局、绘制或截图；app 测试（锚点与领域一致、NaN/已标记错误）与真实 LAP（2451545:23.85，摘要黄经偏移 24.213°、12 条 343 字符；默认空；非法参数退出 2）验证；见 [ADR-0452](docs/adr/0452-app-anchored-sidereal-view-lap-state.md)；
- [x] 恒星黄道化 Chart：新增 `western::SiderealChart` 与 `western::sidereal_chart(chart, system, kind)`；以 `chart.request.jd_tt` 与显式 ayanamsa 体系/平真将十曜黄经、星座/度数、视黄经速度（减 ayanamsa 的 ±0.5 天中心差分速率并重算逆行）、上升/中天与十二宫宫头转为恒星黄经；`Chart::request`（除 `options.sidereal` 转换标记）、`orientation`、`aspects`、黄纬与落宫保留；不修改 `Chart` 布局/传入盘，不含盘种、界面或 LAP；桩与真实 DE440s 测试；见 [ADR-0231](docs/adr/0231-western-sidereal-chart.md)；
- [x] 恒星黄道 ChartOptions/build_chart：新增 `SiderealOptions` 与 `ChartOptions::sidereal`（默认关闭，system/kind 显式）；`build_chart` 在 `sidereal.enabled` 时先建热带盘再调用 `sidereal_chart`，输出盘以 `request.options.sidereal` 记录实际体系/平真；`True`/`Mean` 与默认热带行为不变；`sidereal_chart` 标记输出并拒绝已标记盘重复转换；重置、戴维森、马盘、推运等透传 `ChartOptions` 的路径遵循该选项；不修改应用界面/LAP 或既有盘种默认；桩与真实 DE440s 测试；见 [ADR-0232](docs/adr/0232-western-chart-options-sidereal-mode.md)；
- [x] 西洋太阳附近状态：新增 `SolarProximityKind`、`SolarProximityOptions`、`SolarProximity`、`SolarProximitySet`、`solar_proximity_kind_name`、`solar_proximity_at` 与 `solar_proximities`；按星体与太阳的最短黄经角距分为日核/焦伤/光束下/无，默认阈值 17′/8°30′/17° 可由选项覆盖；只读取黄经，不改 `Chart`、相位、盘种、应用界面、LAP 或截图；桩与真实 DE440s 测试；见 [ADR-0217](docs/adr/0217-western-solar-proximity.md)；
- [x] 西洋月空亡：新增 `VoidOfCourseScope`、`VoidOfCourseOptions`、`VoidOfCourseAspect`、`VoidOfCourseResult`、`void_of_course_scope_name` 与 `void_of_course_moon`；按月亮离开当前星座前是否还有托勒密入相判定，传统范围为七古典行星、现代范围含三王；用当前黄经速度线性推算未来精确相位，不读取宫头/角度/容许度/相位表；不改 `Chart`、盘种、应用界面、LAP 或截图；桩与真实 DE440s 测试；见 [ADR-0218](docs/adr/0218-western-void-of-course-moon.md)；
- [x] 西洋月空亡 Lilly 容许度变体：新增 `VoidOfCourseModel`（`Perfection`/`LillyOrb`）与 `void_of_course_model_name`；`VoidOfCourseOptions` 追加 `model`、`moon_applying_orb_deg`（默认 12.5°，须有限、非负且 <180°）；`VoidOfCourseResult` 追加 `model`、`next_aspect_after_sign_exit`、`sign_mitigation`；`LillyOrb` 在月亮星座后 12°（星座内 ≥18°）且无离开星座前精确相位时，若 12.5° 应用容许度内对另一星座首十度行星有应用相位则非空亡，前 18° 仍按精确成相；四星座只作标记，不改变判定；不含 8.5° 分离条件、moiety、次相位或交点；不调用星历、不修改 `Chart`；桩与真实 DE440s 测试；见 [ADR-0228](docs/adr/0228-western-void-of-course-lilly-orb.md)；
- [x] 西洋月空亡分离与半容许度模型：`VoidOfCourseModel` 追加 `LillySeparating` 与 `LillyMoiety`；`VoidOfCourseOptions` 追加 `moon_separating_orb_deg`（默认 8.5°，须有限、非负且 <180°）；`VoidOfCourseResult` 追加 `previous_aspect`；`LillySeparating` 在 `LillyOrb` 上增加 8.5° 分离容许度条件，`LillyMoiety` 以 Lilly 七政容许度的共同半容许度判断分离与入相（入相以离开星座前进入容许度为准，不使用后 12° 首十度规则）；新模型满足 `void_of_course = !next_aspect && !previous_aspect`，旧模型结果与名称不变；不改 `Chart`、盘种、界面或 LAP；桩与真实 DE440s 测试；见 [ADR-0249](docs/adr/0249-western-void-of-course-moiety.md)；
- [x] 西洋月空亡逐星容许度覆写：`VoidOfCourseOptions` 末尾追加 `lilly_body_orbs_deg`（`std::array<double, kBodyCount>`，按 `kBodyOrder`，默认 Lilly 七政表 日 15/月 12/水 7/金 7/火 8/木 9/土 9、三王 0）；`void_of_course_moon` 校验每项有限、非负且 <180° 并只在 `VoidOfCourseModel::LillyMoiety` 使用，月亮或某星为 0 时不参与 moiety 匹配；其余模型与默认结果不变；不改 `Chart`、星历、盘种、界面或 LAP；桩测试；见 [ADR-0305](docs/adr/0305-western-void-of-course-lilly-body-orb-override.md)；
- [x] 西洋喜乐宫与昼夜宗派：新增 `PlanetaryJoy`、`PlanetaryJoySet`、`planetary_joy_house`、`planetary_joys` 与 `ChartSect`、`SectMembership`、`SectStatus`、`PlanetarySect`、`SectSet`、`chart_sect_name`、`sect_membership_name`、`sect_status_name`、`planetary_sects`；喜乐表为日 9/月 3/水 1/金 5/火 6/木 11/土 12，实际落宫由宫头与黄经重算；宗派按太阳几何高度判昼夜，水星为共；不读取速度/黄纬/角度/相位，不调用星历、不修改 `Chart`、宫位/相位、盘种、应用界面、LAP 或截图；桩与真实 DE440s 测试；见 [ADR-0219](docs/adr/0219-western-planetary-joys-and-sect.md)；
- [x] 西洋宗派半球与 hayz：新增 `PlanetaryGender`、`PlanetaryHayz`、`HayzSet` 与 `planetary_hayz`；按 al-Biruni 口径分别判定 halb（昼生星昼盘在上/夜盘在下，夜生星相反）与 hayz（halb 且所在星座性别与行星自身性别一致）；行星高度由黄经/黄纬与当地几何求，水星中性不判定；未接入盘面或 LAP；桩与真实 DE440s 测试；见 [ADR-0221](docs/adr/0221-western-halb-hayz.md)；
- [x] 西洋行星黄经相位（oriental/occidental）：新增 `PlanetaryPhaseKind`（东出/西入/未定）、`PlanetaryPhase`、`PlanetaryPhaseSet`、`planetary_phase_kind_name`、`planetary_phase_at` 与 `planetary_phases`；只对水、金、火、木、土按“行星→太阳顺行角距”判定东出（<180°）/西入（>180°），合/冲边界 1e-12° 内未定；不读取速度/黄纬/宫头/角度/地点/相位，不调用星历、不修改 `Chart`、盘种、应用界面、LAP 或截图；桩与真实 DE440s 测试；见 [ADR-0222](docs/adr/0222-western-planetary-phases.md)；
- [x] 西洋偶然尊贵基础评分：新增 `AccidentalDignityKind`、`AccidentalDignityComponent`、`AccidentalDignity`、`AccidentalDignityOptions`、`AccidentalDignitySet`、`accidental_dignity_kind_name` 与 `accidental_dignities`；按 Lilly 权重计入宫位、顺逆、快慢（平均日行表）、太阳距离（17′/8°30′/17° 可覆盖）、月盈亏与东出/西入极性；成相与火土夹宫由下一条扩展；不含互容、交点、恒星、光线围攻、喜乐/宗派与宫位/日主/时主；不读取黄纬/角度/地点/相位，不调用星历、不修改 `Chart`、盘种、应用界面、LAP 或截图；桩与真实 DE440s 测试；见 [ADR-0223](docs/adr/0223-western-accidental-dignities.md)；
- [x] 西洋偶然尊贵扩展：`AccidentalDignityKind` 追加吉星合相/拱相/六合、凶星合相/冲相/刑相与火土夹宫；`AccidentalDignityComponent` 追加 `witness`；`AccidentalDignityOptions` 追加 `include_aspects`、`partile_orb_deg`（默认 1°，须 <30°）、`include_besiegement`、`besiegement_orb_deg`（默认 12°，须 <180°）；吉星（金、木）合/拱/六合 +5/+4/+3，凶星（火、土）合/冲/刑 -5/-4/-3，火土夹宫 -5；排除自身、支持多见证星；不含互容、交点、恒星与光线围攻；不读取 `Chart::aspects`、不调用星历、不修改 `Chart`、界面或 LAP；桩与真实 DE440s 测试；见 [ADR-0224](docs/adr/0224-western-accidental-aspects-besieging.md)；
- [x] 西洋尊贵合计：新增 `DignityTotalOptions`、`DignityTotal`、`DignityTotalSet` 与 `dignity_totals`；按行星合计必然评分（`dignity_scores`）、同类型双向互容（庙 +5、旺 +4）与偶然评分（`accidental_dignities`）；混合庙/旺、单向与三分/界/十度互惠不计；互容不要求成相；可关闭互容项；不读取 `Chart::aspects`、不调用星历、不修改 `Chart`；桩与真实 DE440s 测试；见 [ADR-0225](docs/adr/0225-western-dignity-totals.md)；
- [x] 西洋宫神星扩展：新增 `DegreeAlmuten`、`HouseAlmutenSet`、`almuten_of_degree`、`midheaven_almuten` 与 `house_almutens`；按必然尊贵权重求任意黄经、中天（`angles.midheaven_deg`）与十二宫宫头（`houses.cusp_longitudes_deg`）的宫神星，供并列者按枚举顺序全部返回；昼夜沿用太阳几何高度；不含日主/时主/宫位加权、宫神星加重或偶然尊贵；不要求其他行星/宫头/角度/速度/相位，不调用星历、不修改 `Chart`；桩与真实 DE440s 测试；见 [ADR-0226](docs/adr/0226-western-degree-and-house-almutens.md)；
- [x] 西洋偶然尊贵星历扩展：`AccidentalDignityKind` 追加北交点合相/南交点合相/轩辕十四合相/角宿一合相/大陵五合相；新增 `EphemerisAccidentalDignityOptions`、`EphemerisAccidentalDignitySet` 与 `accidental_dignities_with_ephemeris(provider, chart, node_model, options)`（星历层）；在基础偶然尊贵上追加节点合相（北 +4、南 -4，默认严格小于 1°）与 Regulus +6（≤6°）、Spica +5（≤5°）、Algol -5（≤5°）；节点取法由调用方显式选择；阈值可覆盖且须有限、非负且 <180°；命中项按枚举顺序追加并重算总分；不修改 `Chart`、既有偶然尊贵或其他星历 API；真实 DE440s 与桩测试；见 [ADR-0227](docs/adr/0227-western-ephemeris-accidental-dignities.md)；
- [x] 西洋星历层尊贵合计：新增 `EphemerisDignityTotalOptions`（`total` 与四个星历容许度）、`EphemerisDignityTotalSet` 与 `dignity_totals_with_ephemeris(provider, chart, node_model, options)`（星历层）；以 `dignity_totals` 取必然与互容分、以 `accidental_dignities_with_ephemeris` 取含节点/恒星的偶然总分，三项相加并保留星历偶然明细；核心 `dignity_totals` 仍只使用核心偶然分；`node_model` 显式；不修改 `Chart`、既有合计或星历偶然 API；真实 DE440s 测试；见 [ADR-0229](docs/adr/0229-western-ephemeris-dignity-totals.md)；
- [x] 西洋真莉莉丝与近地点：`LunarPoints` 新增 `true_apogee_deg`（由 DE440 地心月球状态的密切轨道偏心率向量求远地点）；`LunarPointKind` 追加 `TrueLilith`、`MeanPerigee`、`TruePerigee`，`LunarPointSet` 扩展为六点；平/真近地点为对应远地点加 180°；速度沿用三点中心差分；不改 `Chart`、相位、盘种、应用界面、LAP 或截图；桩、真实 DE440s 与 J2000 独立状态公式核对；见 [ADR-0220](docs/adr/0220-western-true-lilith-and-perigee.md)；
- [x] 西洋主限（十曜至四角点）：新增 `PrimaryDirectionTarget`、`primary_direction_target_name`、`PrimaryDirectionOptions`、`PrimaryDirection`、`PrimaryDirectionSet` 与 `primary_directions`；以视黄经/黄纬、真黄赤交角、本命地点与 GAST 求十曜到中天/天底/上升/下降的 in-mundo 直接/逆向弧；默认 1°/年（Ptolemy 键）与 `year_days = 365.2422`，可用 Naibod/自定义速率；不修改 `Chart`、既有推运/相位、盘种、应用界面、LAP 或截图；桩与真实 DE440s 测试；见 [ADR-0202](docs/adr/0202-western-primary-direction-arcs.md)；
- [x] 西洋主限时间键具名枚举与选项工厂：新增 `PrimaryDirectionTimeKey`（`Ptolemy`/`Naibod`）、`primary_direction_time_key_name`、`primary_direction_arc_deg_per_year`（Ptolemy `1.0`、Naibod `360/365.2422`≈`0.9856473`、未知 `0.0`）与 `primary_direction_options_for_time_key`；`make_western_primary_directions_view_model` 增加 `PrimaryDirectionOptions` 参数并在视图回显速率/年天数/口径；主程序新增 `--primary-direction-time-key NAME`（默认 `ptolemy`，可选 `naibod`，非法值退出 2），LAP 新增只读 `state.primary_direction_options`；不改既有主限弧算法、结果、视图行或状态、页面或盘种；桩盘、应用与真实 LAP 测试；见 [ADR-0455](docs/adr/0455-western-primary-direction-time-key.md)；
- [x] 西洋主限 Cardan 时间键：`PrimaryDirectionTimeKey` 追加 `Cardan`，`primary_direction_time_key_name` 返回 `Cardan 键`，`primary_direction_arc_deg_per_year` 返回 `59′12″`（`(59×60+12)/3600` ≈ `0.9866667`）；`primary_direction_options_for_time_key` 对该键设置速率并保持 `year_days=365.2422`/`InMundo`；主程序 `--primary-direction-time-key` 接受 `cardan` 与 `Cardan 键`，LAP `state.primary_direction_options` 回显 `Cardan 键 · 0.986667°/年 · 365.2422 天/年 · 实际位置`；不改既有 Ptolemy/Naibod 速率、主限弧算法与结果、视图行、页面或盘种；桩盘、应用与真实 LAP 测试；见 [ADR-0456](docs/adr/0456-western-primary-direction-cardan-time-key.md)；
- [x] 应用主限四角方向年数与符号 TDB 日期视图：`WesternPrimaryDirectionsViewModel` 新增 `angle_years`，在既有四角方向 40 条循环中按选项速率/年天数生成 `日→中天 直接 X.XXX 年（JD N.NNN） 逆向 Y.YYY 年（JD M.MMM）`（逆向年数非负）；主程序新增只读 LAP `state.primary_angle_years`；默认 Ptolemy 首条 `日→中天 直接 176.448 年（JD 2525446.812） 逆向 183.552 年（JD 2393959.620）`，Naibod/Cardan 首条分别为 `179.018 年`/`178.833 年`；不改既有 `angle_directions`/`state.primary_directions`/`state.primary_angle_directions`、页面或盘种；app 测试与真实 LAP 验证；见 [ADR-0457](docs/adr/0457-app-primary-angle-years-view-lap-state.md)；
- [x] 西洋主限固定恒星至四角点：`western_stars.hpp` 新增 `PrimaryDirectionFromStar`、`PrimaryDirectionFromStarSet` 与 `primary_directions_from_fixed_stars(provider, chart, options = {}, star_options = {})`；60 颗 BSC5 子集恒星取 `fixed_star_position`（`InMundo` 用真赤道 RA/δ，`InZodiaco` 只用真黄经、黄纬视为 0 并按本命真黄赤交角换算），由 AD/OA/OD 与 RAMC 求中天/天底/上升/下降四角弧，最多 240 条，不可升落/天球极恒星跳过；只读本命 TDB、GAST、交角、地点与恒星位置，不读十曜/宫头/速度/`Chart::aspects`，不调用 `primary_directions`，不改 `Chart`、既有主限 API、盘种或界面；真实 DE440s 测试；见 [ADR-0458](docs/adr/0458-western-primary-direction-from-fixed-stars.md)；
- [x] 西洋主限固定恒星之间：`western_stars.hpp` 新增 `PrimaryDirectionStarPair`、`PrimaryDirectionStarPairSet` 与 `primary_directions_between_fixed_stars(provider, chart, options = {}, star_options = {})`；60 颗 BSC5 子集恒星取 `fixed_star_position`（`InMundo` 用真赤道 RA/δ，`InZodiaco` 只用真黄经、黄纬视为 0 并按本命真黄赤交角换算），按 Placidus 比例半日弧对每对有序 `(significator, promissor)` 求正逆弧、年数与符号 TDB，最多 3540 条，不可升落/半天弧退化的恒星跳过；只读本命 TDB、GAST、交角、地点与恒星位置，不读十曜/宫头/速度/`Chart::aspects`，不调用其他主限 API，不改 `Chart`、既有主限 API、盘种或界面；真实 DE440s 测试；见 [ADR-0460](docs/adr/0460-western-primary-direction-between-fixed-stars.md)；
- [x] 西洋主限固定恒星至十二宫头：`western_stars.hpp` 新增 `PrimaryDirectionStarCusp`、`PrimaryDirectionStarCuspSet` 与 `primary_directions_from_fixed_stars_to_house_cusps(provider, chart, options = {}, star_options = {})`；60 颗 BSC5 子集恒星取 `fixed_star_position`（`InMundo` 用真赤道 RA/δ，`InZodiaco` 只用真黄经、黄纬视为 0 并按本命真黄赤交角换算），角宫头 1/4/7/10 沿用四角点弧，其余宫头按 Placidus 比例半日弧（宫头黄纬视为 0），最多 720 条，不可升落/半弧退化的恒星跳过；只读本命 TDB、GAST、交角、地点、本命宫头与恒星位置，不读十曜/速度/`Chart::aspects`，不调用其他主限 API，不改 `Chart`、既有主限 API、盘种或界面；真实 DE440s 测试；见 [ADR-0462](docs/adr/0462-western-primary-direction-fixed-stars-to-house-cusps.md)；
- [x] 西洋主限固定恒星至七赫尔墨斯点：`western_stars.hpp` 新增 `PrimaryDirectionStarLot`、`PrimaryDirectionStarLotSet` 与 `primary_directions_from_fixed_stars_to_hermetic_lots(provider, chart, options = {}, star_options = {})`；60 颗 BSC5 子集恒星取 `fixed_star_position`（`InMundo` 用真赤道 RA/δ，`InZodiaco` 只用真黄经、黄纬视为 0 并按本命真黄赤交角换算），方向点取 `hermetic_lots(chart)` 的七个黄经（黄纬视为 0），按 Placidus 比例半日弧求正逆弧/年数/符号 TDB，最多 420 条，不可升落/半天弧退化的恒星跳过；需要七赫尔墨斯点前提，只读本命 TDB、GAST、交角、地点、七点与恒星位置，不读速度/`Chart::aspects`，不调用其他主限 API，不改 `Chart`、既有主限 API、盘种或界面；真实 DE440s 测试；见 [ADR-0464](docs/adr/0464-western-primary-direction-fixed-stars-to-hermetic-lots.md)；
- [x] 西洋主限固定恒星至四辅助点：`western_stars.hpp` 新增 `PrimaryDirectionStarAuxiliaryPoint`、`PrimaryDirectionStarAuxiliaryPointSet` 与 `primary_directions_from_fixed_stars_to_auxiliary_points(provider, chart, options = {}, star_options = {})`；60 颗 BSC5 子集恒星取 `fixed_star_position`（`InMundo` 用真赤道 RA/δ，`InZodiaco` 只用真黄经、黄纬视为 0 并按本命真黄赤交角换算），方向点取 `auxiliary_points(chart)` 四点黄经（黄纬视为 0），按 Placidus 比例半日弧求正逆弧/年数/符号 TDB，最多 240 条，不可升落/半天弧退化的恒星跳过；需要辅助点前提，只读本命 TDB、GAST、交角、地点、四点与恒星位置，不读速度/`Chart::aspects`，不调用其他主限 API，不改 `Chart`、既有主限 API、盘种或界面；真实 DE440s 测试；见 [ADR-0468](docs/adr/0468-western-primary-direction-fixed-stars-to-auxiliary-points.md)；
- [x] 应用固定恒星至四辅助点主限语义视图及只读 LAP 状态：新增 `WesternFixedStarAuxiliaryPointDirectionsViewModel`（`summary`/`entries`/`entries_text`）与 `make_western_fixed_star_auxiliary_point_directions_view_model(provider, chart, options = {}, star_options = {})`，调用 `primary_directions_from_fixed_stars_to_auxiliary_points` 生成每条 `Achernar→宿命点 直接 24.681° 24.681 年 逆向 24.681° 24.681 年`、摘要 `60 颗固定恒星 · 4 辅助点 · N 条主限方向` 与 `entries_text`；`WesternViewModel` 追加可选 `fixed_star_auxiliary_point_directions`，主程序本命视图初始与每次重建后构建（失败打印 `固定恒星辅助点主限视图失败` 并留空）；LAP 新增只读 `state.fixed_star_auxiliary_point_directions`/`state.fixed_star_auxiliary_point_directions_list`；不改既有固定恒星/主限视图与状态、页面或盘种；app 测试与真实 LAP（240 条 12893 字符）验证；见 [ADR-0469](docs/adr/0469-app-fixed-star-auxiliary-point-directions-view-lap-state.md)；
- [x] 西洋主限固定恒星至本命中点：`western_stars.hpp` 新增 `PrimaryDirectionStarMidpoint`、`PrimaryDirectionStarMidpointSet` 与 `primary_directions_from_fixed_stars_to_midpoints(provider, chart, options = {}, star_options = {})`；60 颗 BSC5 子集恒星取 `fixed_star_position`（`InMundo` 用真赤道 RA/δ，`InZodiaco` 只用真黄经、黄纬视为 0 并按本命真黄赤交角换算），方向点取 `chart_midpoints(chart)` 66 对中点的 `direct_longitude_deg`/`opposite_longitude_deg`（黄纬视为 0），按 Placidus 比例半日弧求正逆弧/年数/符号 TDB，按恒星→中点对→direct/opposite 排列，最多 60 × 66 × 2 = 7920 条，不可升落/半天弧退化的恒星跳过；需要 `chart_midpoints` 前提，只读本命 TDB、GAST、交角、地点、中点与恒星位置，不读速度/`Chart::aspects`，不调用其他主限 API，不改 `Chart`、既有主限 API、盘种或界面；真实 DE440s 测试；见 [ADR-0471](docs/adr/0471-western-primary-direction-fixed-stars-to-midpoints.md)；
- [x] 西洋主限固定恒星至映点与对映点：`western_stars.hpp` 新增 `PrimaryDirectionStarAntiscion`、`PrimaryDirectionStarAntiscionSet` 与 `primary_directions_from_fixed_stars_to_antiscia(provider, chart, options = {}, star_options = {})`；60 颗 BSC5 子集恒星取 `fixed_star_position`（`InMundo` 用真赤道 RA/δ，`InZodiaco` 只用真黄经、黄纬视为 0 并按本命真黄赤交角换算），方向点取 `antiscion_positions(chart)` 十曜的映点与对映点黄经（黄纬视为 0，不含上升/中天映点），按 Placidus 比例半日弧求正逆弧/年数/符号 TDB，按恒星→来源星→映点/对映点排列，最多 60 × 10 × 2 = 1200 条，不可升落/半天弧退化的恒星跳过；需要 `antiscion_positions` 前提，只读本命 TDB、GAST、交角、地点、十曜映点与恒星位置，不读十曜黄纬/速度（映点所需黄经与宫头除外）、不改 `Chart`、既有主限 API、盘种或界面；真实 DE440s 测试；见 [ADR-0474](docs/adr/0474-western-primary-direction-fixed-stars-to-antiscia.md)；
- [x] 应用固定恒星至映点与对映点主限语义视图及只读 LAP 状态：新增 `WesternFixedStarAntiscionDirectionsViewModel`（`summary`/`entries`/`entries_text`）与 `make_western_fixed_star_antiscion_directions_view_model(provider, chart, options = {}, star_options = {})`，调用 `primary_directions_from_fixed_stars_to_antiscia` 生成每条 `Achernar→太阳 映点 直接 27.483° 27.483 年 逆向 27.483° 27.483 年`、摘要 `60 颗固定恒星 · 20 映点 · N 条主限方向` 与 `entries_text`；`WesternViewModel` 追加可选 `fixed_star_antiscion_directions`，主程序本命视图初始与每次重建后构建（失败打印 `固定恒星映点主限视图失败` 并留空）；LAP 新增只读 `state.fixed_star_antiscion_directions`/`state.fixed_star_antiscion_directions_list`；不改既有固定恒星/主限视图与状态、页面或盘种；app 测试与真实 LAP（1200 条 67273 字符）验证；见 [ADR-0475](docs/adr/0475-app-fixed-star-antiscion-directions-view-lap-state.md)；
- [x] 西洋主限固定恒星至十二宫头映点与对映点：`western_stars.hpp` 新增 `PrimaryDirectionStarHouseCuspAntiscion`、`PrimaryDirectionStarHouseCuspAntiscionSet` 与 `primary_directions_from_fixed_stars_to_house_cusp_antiscia(provider, chart, options = {}, star_options = {})`；60 颗 BSC5 子集恒星取 `fixed_star_position`（`InMundo` 用真赤道 RA/δ，`InZodiaco` 只用真黄经、黄纬视为 0 并按本命真黄赤交角换算），方向点取 `house_cusp_antiscia(chart)` 十二宫头的映点与对映点黄经（黄纬视为 0），按 Placidus 比例半日弧求正逆弧/年数/符号 TDB，按恒星→宫头→映点/对映点排列，最多 60 × 12 × 2 = 1440 条，不可升落/半天弧退化的恒星跳过；需要 `house_cusp_antiscia` 前提，只读本命 TDB、GAST、交角、地点、宫头映点与恒星位置，不读十曜黄纬/速度（宫头前提除外）、不改 `Chart`、既有主限 API、盘种或界面；真实 DE440s 测试；见 [ADR-0476](docs/adr/0476-western-primary-direction-fixed-stars-to-house-cusp-antiscia.md)；
- [x] 应用固定恒星至十二宫头映点与对映点主限语义视图及只读 LAP 状态：新增 `WesternFixedStarHouseCuspAntiscionDirectionsViewModel`（`summary`/`entries`/`entries_text`）与 `make_western_fixed_star_house_cusp_antiscion_directions_view_model(provider, chart, options = {}, star_options = {})`，调用 `primary_directions_from_fixed_stars_to_house_cusp_antiscia` 生成每条 `Achernar→第1宫 映点 直接 5.069° 5.069 年 逆向 5.069° 5.069 年`、摘要 `60 颗固定恒星 · 24 宫头映点 · N 条主限方向` 与 `entries_text`；`WesternViewModel` 追加可选 `fixed_star_house_cusp_antiscion_directions`，主程序本命视图初始与每次重建后构建（失败打印 `固定恒星宫头映点主限视图失败` 并留空）；LAP 新增只读 `state.fixed_star_house_cusp_antiscion_directions`/`state.fixed_star_house_cusp_antiscion_directions_list`；不改既有固定恒星/主限视图与状态、页面或盘种；app 测试与真实 LAP（1440 条 82189 字符）验证；见 [ADR-0477](docs/adr/0477-app-fixed-star-house-cusp-antiscion-directions-view-lap-state.md)；
- [x] 西洋主限固定恒星至六月球虚点：`western_stars.hpp` 新增 `PrimaryDirectionStarLunarPoint`、`PrimaryDirectionStarLunarPointSet` 与 `primary_directions_from_fixed_stars_to_lunar_points(provider, chart, node_model, options = {}, star_options = {})`；60 颗 BSC5 子集恒星取 `fixed_star_position`（`InMundo` 用真赤道 RA/δ，`InZodiaco` 只用真黄经、黄纬视为 0 并按本命真黄赤交角换算），方向点取 `lunar_point_positions` 六点黄经（北/南交点、平/真莉莉丝、平/真近地点，黄纬视为 0，`node_model` 显式选择），按 Placidus 比例半日弧求正逆弧/年数/符号 TDB，按恒星→虚点排列，最多 60 × 6 = 360 条，不可升落/半天弧退化的恒星跳过；需要 `lunar_point_positions` 前提，只读本命 TDB、GAST、交角、地点、六虚点与恒星位置，不读十曜黄纬/速度、不改 `Chart`、既有主限 API、盘种或界面；真实 DE440s 测试；见 [ADR-0478](docs/adr/0478-western-primary-direction-fixed-stars-to-lunar-points.md)；
- [x] 应用固定恒星至六月球虚点主限语义视图及只读 LAP 状态：新增 `WesternFixedStarLunarPointDirectionsViewModel`（`summary`/`entries`/`entries_text`）与 `make_western_fixed_star_lunar_point_directions_view_model(provider, chart, node_model, options = {}, star_options = {})`，调用 `primary_directions_from_fixed_stars_to_lunar_points` 生成每条 `Achernar→北交点 直接 38.242° 38.242 年 逆向 38.242° 38.242 年`、摘要 `60 颗固定恒星 · 6 月球虚点 · N 条主限方向` 与 `entries_text`；`WesternViewModel` 追加可选 `fixed_star_lunar_point_directions`，主程序本命视图初始与每次重建后以 `NodeModel::TrueNode` 构建（失败打印 `固定恒星月球虚点主限视图失败` 并留空）；LAP 新增只读 `state.fixed_star_lunar_point_directions`/`state.fixed_star_lunar_point_directions_list`；不改既有固定恒星/主限视图与状态、页面或盘种；app 测试与真实 LAP（360 条 19391 字符）验证；见 [ADR-0479](docs/adr/0479-app-fixed-star-lunar-point-directions-view-lap-state.md)；
- [x] 应用主限方向汇总加入固定恒星方向族：在 `make_western_primary_directions_view_model` 原有 15 行之后追加 9 个固定恒星方向族行（`恒星至角度`、`恒星之间`、`恒星至宫头`、`恒星至七点`、`恒星至辅助点`、`恒星至中点`、`恒星至映点`、`恒星至宫头映点`、`恒星至虚点`），`rows` 由 15 行变为 24 行，`state.primary_directions` 自动包含新行；既有 15 族顺序/文本、四角方向文本、选项回显与 LAP 键不变，不改页面、盘种或视觉；app 测试与真实 LAP（817 字符、24 族）验证；见 [ADR-0480](docs/adr/0480-app-primary-directions-summary-fixed-star-families.md)；
- [x] 应用固定恒星至本命中点主限语义视图及只读 LAP 状态：新增 `WesternFixedStarMidpointDirectionsViewModel`（`summary`/`entries`/`entries_text`）与 `make_western_fixed_star_midpoint_directions_view_model(provider, chart, options = {}, star_options = {})`，调用 `primary_directions_from_fixed_stars_to_midpoints` 生成每条 `Achernar→太阳/月亮 直接 35.063° 35.063 年 逆向 35.063° 35.063 年`（对点条目在点名后标记 ` 对点`）、摘要 `60 颗固定恒星 · 66 对中点 · N 条主限方向` 与 `entries_text`；`WesternViewModel` 追加可选 `fixed_star_midpoint_directions`，主程序本命视图初始与每次重建后构建（失败打印 `固定恒星中点主限视图失败` 并留空）；LAP 新增只读 `state.fixed_star_midpoint_directions`/`state.fixed_star_midpoint_directions_list`；不改既有固定恒星/主限视图与状态、页面或盘种；app 测试与真实 LAP（7920 条 453601 字符）验证；见 [ADR-0472](docs/adr/0472-app-fixed-star-midpoint-directions-view-lap-state.md)；
- [x] 应用固定恒星至七赫尔墨斯点主限语义视图及只读 LAP 状态：新增 `WesternFixedStarLotDirectionsViewModel`（`summary`/`entries`/`entries_text`）与 `make_western_fixed_star_lot_directions_view_model(provider, chart, options = {}, star_options = {})`，调用 `primary_directions_from_fixed_stars_to_hermetic_lots` 生成每条 `Achernar→福点 直接 46.884° 46.884 年 逆向 46.884° 46.884 年`、摘要 `60 颗固定恒星 · 7 赫尔墨斯点 · N 条主限方向` 与 `entries_text`；`WesternViewModel` 追加可选 `fixed_star_lot_directions`，主程序本命视图初始与每次重建后构建（失败打印 `固定恒星七点主限视图失败` 并留空）；LAP 新增只读 `state.fixed_star_lot_directions`/`state.fixed_star_lot_directions_list`；不改既有固定恒星/主限视图与状态、页面或盘种；app 测试与真实 LAP（420 条 22290 字符）验证；见 [ADR-0465](docs/adr/0465-app-fixed-star-lot-primary-directions-view-lap-state.md)；
- [x] 应用固定恒星至十二宫头主限语义视图及只读 LAP 状态：新增 `WesternFixedStarCuspDirectionsViewModel`（`summary`/`entries`/`entries_text`）与 `make_western_fixed_star_cusp_directions_view_model(provider, chart, options = {}, star_options = {})`，调用 `primary_directions_from_fixed_stars_to_house_cusps` 生成每条 `Achernar→第1宫 直接 234.431° 234.431 年 逆向 125.569° 125.569 年`、摘要 `60 颗固定恒星 · 12 宫头 · N 条主限方向` 与 `entries_text`；`WesternViewModel` 追加可选 `fixed_star_cusp_directions`，主程序本命视图初始与每次重建后构建（失败打印 `固定恒星宫头主限视图失败` 并留空）；LAP 新增只读 `state.fixed_star_cusp_directions`/`state.fixed_star_cusp_directions_list`；不改既有固定恒星/主限视图与状态、页面或盘种；app 测试与真实 LAP（720 条 39341 字符）验证；见 [ADR-0463](docs/adr/0463-app-fixed-star-cusp-primary-directions-view-lap-state.md)；
- [x] 应用固定恒星之间主限语义视图及只读 LAP 状态：新增 `WesternFixedStarPairDirectionsViewModel`（`summary`/`entries`/`entries_text`）与 `make_western_fixed_star_pair_directions_view_model(provider, chart, options = {}, star_options = {})`，调用 `primary_directions_between_fixed_stars` 生成每条 `Achernar→Acubens 直接 39.159° 39.159 年 逆向 39.159° 39.159 年`、摘要 `60 颗固定恒星 · N 条主限弧` 与 `entries_text`；`WesternViewModel` 追加可选 `fixed_star_pair_directions`，主程序本命视图初始与每次重建后构建（失败打印 `固定恒星之间主限视图失败` 并留空）；LAP 新增只读 `state.fixed_star_pair_directions`/`state.fixed_star_pair_directions_list`；不改既有固定恒星/主限视图与状态、页面或盘种；app 测试与真实 LAP（3540 条 202671 字符）验证；见 [ADR-0461](docs/adr/0461-app-fixed-star-pair-primary-directions-view-lap-state.md)；
- [x] 应用固定恒星至四角点主限语义视图及只读 LAP 状态：新增 `WesternFixedStarAngleDirectionsViewModel`（`summary`/`entries`/`entries_text`）与 `make_western_fixed_star_angle_directions_view_model(provider, chart, options = {}, star_options = {})`，调用 `primary_directions_from_fixed_stars` 生成每条 `Achernar→中天 直接 324.431° 324.431 年 逆向 35.569° 35.569 年`、摘要 `60 颗固定恒星 · 4 角点 · N 条主限方向` 与 `entries_text`；`WesternViewModel` 追加可选 `fixed_star_angle_directions`，主程序本命视图初始与每次重建后构建（失败打印 `固定恒星四角主限视图失败` 并留空）；LAP 新增只读 `state.fixed_star_angle_directions`/`state.fixed_star_angle_directions_list`；不改既有固定恒星/主限视图与状态、页面或盘种；app 测试与真实 LAP（240 条 13409 字符）验证；见 [ADR-0459](docs/adr/0459-app-fixed-star-angle-primary-directions-view-lap-state.md)；
- [x] 西洋主限黄道投影（in zodiaco）：新增 `PrimaryDirectionFrame`（`InMundo`/`InZodiaco`）与 `primary_direction_frame_name`；`PrimaryDirectionOptions` 与 `PrimaryDirectionSet` 末尾追加 `frame`（默认 `InMundo`）；`InZodiaco` 只取视黄经、黄纬视为 0 后按同一公式求四角点弧，黄纬置非有限值不影响结果，in-mundo 仍要求黄纬有效；默认 in-mundo 结果与语义不变；不修改 `Chart`、既有盘种、应用界面、LAP 或截图；桩与真实 DE440s 测试；见 [ADR-0255](docs/adr/0255-western-primary-direction-in-zodiaco.md)；
- [x] 西洋主限行星至行星：新增 `PrimaryDirectionBetween`、`PrimaryDirectionBetweenSet` 与 `primary_directions_between_bodies(chart, options)`；复用 `PrimaryDirectionOptions`（默认 1°/年、365.2422 天/年、`InMundo`）；每颗星按所在半球的半日弧 `SA` 与到该半球子午线的赤道距离 `MD`，正向弧 `|MD_p − SA_p × MD_s / SA_s|`、逆向弧交换两星；两弧在 `[0,180]`、不互补；`direct_years` 非负、`converse_years` 非正；`directions` 按 `kBodyOrder` 排 significator/promissor 跳过同一星体，固定 90 条；`InZodiaco` 黄纬视为 0（可非有限），`InMundo` 需要有效黄纬；极圈/天球极/半天弧退化/`MD` 越界报错；不读取宫头/角度/速度/相位/GMST，不调用星历、不修改 `Chart`、盘种/界面/LAP；桩与真实 DE440s 测试；见 [ADR-0264](docs/adr/0264-western-primary-direction-between-bodies.md)；
- [x] 西洋主限行星至行星（Regiomontanus 极球法）：新增 `PrimaryDirectionRegiomontanusBetween`、`PrimaryDirectionRegiomontanusSet` 与 `primary_directions_between_bodies_regiomontanus(chart, options)`；复用 `PrimaryDirectionOptions`（默认 1°/年、365.2422 天/年、`InMundo`）；每颗星按位置圈（过星与南北地平点）的带符号极高度 `P = asin(Q_z/|Q|)`（`Q = S × X`）求 `W_P(x) = normalize(RA_x − asin(tan P · tan δ_x))`，直接弧 `W_{P_s}(prom) − W_{P_s}(sig)`、逆向弧交换两星，两弧在 `[0,360)` 且不必互补；固定 90 条、`direct_years` 非负、`converse_years` 非正；`InZodiaco` 黄纬视为 0；天球极/南北地平点/`tan P · tan δ` 越界/缺曜/非法选项报错；不读取宫头、角度、速度、相位或 GMST，不调用星历、不修改 `Chart`，不含页面/LAP；北/南半球、InMundo/InZodiaco 独立对照与锚点测试；见 [ADR-0522](docs/adr/0522-western-regiomontanus-primary-directions.md)；
- [x] 西洋主限十曜至十二宫头（Regiomontanus 极球法）：新增 `PrimaryDirectionRegiomontanusCusp`、`PrimaryDirectionRegiomontanusCuspSet` 与 `primary_directions_to_house_cusps_regiomontanus(chart, options)`；复用 `PrimaryDirectionOptions`；四角宫头取 `primary_directions`，其余八个宫头以星体为 significator、宫头为 promissor，按带符号位置圈极 `P = asin(Q_z/|Q|)` 与 `W_P(x) = normalize(RA_x − asin(tan P · tan δ_x))` 计算直接弧 `W_{P_body}(cusp) − W_{P_body}(body)`、逆向弧 `W_{P_cusp}(body) − W_{P_cusp}(cusp)`；固定 120 条，非角弧 `[0,360)` 且不必互补；`InZodiaco` 黄纬视为 0；非有限非角宫头、缺曜、非法选项、高纬与天球极/地平点星体报错；四角宫头黄经不读取；不含页面/LAP；北/南半球、黄道帧、Naibod 与锚点测试；见 [ADR-0523](docs/adr/0523-western-regiomontanus-house-cusps.md)；
- [x] 应用 Regiomontanus 主限视图与只读 LAP 状态：新增 `WesternRegiomontanusDirectionsViewModel` 与 `WesternRegiomontanusCuspDirectionsViewModel`（`summary`/`entries`/`entries_text`），`make_western_regiomontanus_directions_view_model`/`make_western_regiomontanus_cusp_directions_view_model` 调用领域 API 生成 90/120 条 `太阳→月亮`/`太阳→第1宫` 文本与摘要；`WesternViewModel` 新增 `regiomontanus_directions`/`regiomontanus_cusp_directions` 可选字段，主程序初始建盘与重建时按 `--primary-direction-time-key` 构建（失败打印日志并留空）；LAP 新增只读 `state.regiomontanus_directions(+_list)` 与 `state.regiomontanus_cusp_directions(+_list)`；app 测试与真实 LAP 验证（4623/6271 字符）；不改页面、盘种、布局或既有 24 族主限汇总；见 [ADR-0524](docs/adr/0524-app-regiomontanus-directions-view-lap-state.md)；
- [x] 西洋主限十曜至七赫尔墨斯点（Regiomontanus 极球法）：新增 `PrimaryDirectionRegiomontanusLot`、`PrimaryDirectionRegiomontanusLotSet` 与 `primary_directions_to_hermetic_lots_regiomontanus(chart, options)`；复用 `PrimaryDirectionOptions`；方向点取 `hermetic_lots(chart)` 七黄经（黄纬 0），星体为 significator、点为 promissor，按带符号位置圈极与斜升坐标求直接/逆向弧（[0,360)、不必互补）；固定 70 条；`InZodiaco` 黄纬视为 0；非有限黄纬/上升点、缺曜与零速率报错；北/南半球、黄道帧与锚点测试；见 [ADR-0525](docs/adr/0525-western-regiomontanus-hermetic-lots.md)；
- [x] 西洋主限十曜至四辅助点（Regiomontanus 极球法）：新增 `PrimaryDirectionRegiomontanusAuxiliaryPoint`、`PrimaryDirectionRegiomontanusAuxiliaryPointSet` 与 `primary_directions_to_auxiliary_points_regiomontanus(chart, options)`；复用 `PrimaryDirectionOptions`；方向点取 `auxiliary_points(chart)` 四黄经（黄纬 0），星体为 significator、点为 promissor，按带符号位置圈极与斜升坐标求直接/逆向弧（[0,360)、不必互补）；固定 40 条；`InZodiaco` 黄纬视为 0；非有限黄纬/宫头、缺曜与零速率报错；北/南半球、黄道帧与锚点测试；见 [ADR-0526](docs/adr/0526-western-regiomontanus-auxiliary-points.md)；
- [x] 西洋主限十曜至映点与对映点（Regiomontanus 极球法）：新增 `PrimaryDirectionRegiomontanusAntiscionPoint`、`PrimaryDirectionRegiomontanusAntiscionPointSet` 与 `primary_directions_to_antiscia_regiomontanus(chart, options)`；复用 `PrimaryDirectionOptions`；方向点取 `antiscion_positions(chart)` 的十曜映点/对映点 20 点（黄纬 0），星体为 significator、点为 promissor，按带符号位置圈极与斜升坐标求直接/逆向弧（[0,360)、不必互补）；固定 200 条（含星体到自身映点/对映点）；`InZodiaco` 黄纬视为 0；非有限黄纬/宫头、缺曜与零速率报错；北/南半球、黄道帧与锚点测试；见 [ADR-0527](docs/adr/0527-western-regiomontanus-antiscia.md)；
- [x] 西洋主限十曜至十二宫头映点与对映点（Regiomontanus 极球法）：新增 `PrimaryDirectionRegiomontanusHouseCuspAntiscion`、`PrimaryDirectionRegiomontanusHouseCuspAntiscionSet` 与 `primary_directions_to_house_cusp_antiscia_regiomontanus(chart, options)`；复用 `PrimaryDirectionOptions`；方向点取 `house_cusp_antiscia(chart)` 的 12 宫头映点/对映点 24 点（黄纬 0），星体为 significator、点为 promissor，按带符号位置圈极与斜升坐标求直接/逆向弧（[0,360)、不必互补）；固定 240 条；`InZodiaco` 黄纬视为 0；非有限黄纬/宫头、缺曜与零速率报错；北/南半球、黄道帧与锚点测试；见 [ADR-0528](docs/adr/0528-western-regiomontanus-house-cusp-antiscia.md)；
- [x] 西洋主限十曜至六月球虚点（Regiomontanus 极球法）：新增 `PrimaryDirectionRegiomontanusLunarPoint`、`PrimaryDirectionRegiomontanusLunarPointSet` 与 `primary_directions_to_lunar_points_regiomontanus(provider, chart, node_model, options)`；复用 `PrimaryDirectionOptions`；方向点取 `lunar_point_positions` 的六黄经（交点、莉莉丝、近地点，黄纬 0），星体为 significator、点为 promissor，按带符号位置圈极与斜升坐标求直接/逆向弧（[0,360)、不必互补）；固定 60 条；`InZodiaco` 黄纬视为 0；`TrueNode`/`MeanNode`、北/南半球与黄道帧测试；provider 失败、非有限虚点、缺曜与零速率报错；见 [ADR-0529](docs/adr/0529-western-regiomontanus-lunar-points.md)；
- [x] 西洋主限十曜至本命中点（含对点）（Regiomontanus 极球法）：新增 `PrimaryDirectionRegiomontanusMidpoint`、`PrimaryDirectionRegiomontanusMidpointSet` 与 `primary_directions_to_midpoints_regiomontanus(chart, options)`；复用 `PrimaryDirectionOptions`；方向点取 `chart_midpoints(chart)` 的 66 对中点 direct/opposite 132 点（黄纬 0），星体为 significator、点为 promissor，按带符号位置圈极与斜升坐标求直接/逆向弧（[0,360)、不必互补）；固定 1320 条；`InZodiaco` 黄纬视为 0；北/南半球、黄道帧与锚点测试；非有限黄纬/上升/宫头、缺曜与零速率报错；见 [ADR-0530](docs/adr/0530-western-regiomontanus-midpoints.md)；
- [x] 西洋主限十曜至扩展中点（含七赫尔墨斯点）（Regiomontanus 极球法）：新增 `PrimaryDirectionRegiomontanusExtendedMidpoint`、`PrimaryDirectionRegiomontanusExtendedMidpointSet` 与 `primary_directions_to_extended_midpoints_regiomontanus(chart, options)`；复用 `PrimaryDirectionOptions`；方向点取 `chart_midpoints_extended(chart)` 的 171 对中点 direct/opposite 342 点（黄纬 0），星体为 significator、点为 promissor，按带符号位置圈极与斜升坐标求直接/逆向弧（[0,360)、不必互补）；固定 3420 条；`InZodiaco` 黄纬视为 0；北/南半球、黄道帧与锚点测试；非有限黄纬/太阳黄纬/上升/宫头、缺曜与零速率报错；见 [ADR-0531](docs/adr/0531-western-regiomontanus-extended-midpoints.md)；
- [x] 应用 Regiomontanus 月球虚点主限视图与只读 LAP 状态：新增 `WesternRegiomontanusLunarPointDirectionsViewModel`（`summary`/`entries`/`entries_text`）与 `make_western_regiomontanus_lunar_point_directions_view_model(provider, chart, options)`，调用 `primary_directions_to_lunar_points_regiomontanus`（显式 `NodeModel::TrueNode`）生成 60 条 `太阳→北交点` 文本与摘要 `十曜 · 6 月球虚点 · 60 条 Regiomontanus 极球法主限弧`；`WesternViewModel` 新增 `regiomontanus_lunar_point_directions` 可选字段，主程序初始建盘与重建时按 `--primary-direction-time-key` 构建（失败打印日志并留空）；LAP 新增只读 `state.regiomontanus_lunar_point_directions(+_list)`；app 测试与真实 LAP 验证（60 条 3135 字符）；不改页面、盘种、布局或既有 24 族主限汇总；见 [ADR-0532](docs/adr/0532-app-regiomontanus-lunar-points-view-lap-state.md)；
- [x] 应用 Regiomontanus 映点与对映点主限视图与只读 LAP 状态：新增 `WesternRegiomontanusAntiscionDirectionsViewModel`（`summary`/`entries`/`entries_text`）与 `make_western_regiomontanus_antiscion_directions_view_model(chart, options)`，调用 `primary_directions_to_antiscia_regiomontanus` 生成 200 条 `太阳→太阳 映点` 文本与摘要 `十曜 · 20 映点 · 200 条 Regiomontanus 极球法主限弧`；`WesternViewModel` 新增 `regiomontanus_antiscion_directions` 可选字段，主程序初始建盘与重建时按 `--primary-direction-time-key` 构建（失败打印日志并留空）；LAP 新增只读 `state.regiomontanus_antiscion_directions(+_list)`；app 测试与真实 LAP 验证（200 条 10969 字符）；不改页面、盘种、布局或既有 24 族主限汇总；见 [ADR-0533](docs/adr/0533-app-regiomontanus-antiscion-view-lap-state.md)；
- [x] 应用 Regiomontanus 宫头映点与对映点主限视图与只读 LAP 状态：新增 `WesternRegiomontanusHouseCuspAntiscionDirectionsViewModel`（`summary`/`entries`/`entries_text`）与 `make_western_regiomontanus_house_cusp_antiscion_directions_view_model(chart, options)`，调用 `primary_directions_to_house_cusp_antiscia_regiomontanus` 生成 240 条 `太阳→第1宫 映点` 文本与摘要 `十曜 · 24 宫头映点 · 240 条 Regiomontanus 极球法主限弧`；`WesternViewModel` 新增 `regiomontanus_house_cusp_antiscion_directions` 可选字段，主程序初始建盘与重建时按 `--primary-direction-time-key` 构建（失败打印日志并留空）；LAP 新增只读 `state.regiomontanus_house_cusp_antiscion_directions(+_list)`；app 测试与真实 LAP 验证（240 条 13385 字符）；不改页面、盘种、布局或既有 24 族主限汇总；见 [ADR-0534](docs/adr/0534-app-regiomontanus-house-cusp-antiscion-view-lap-state.md)；
- [x] 应用 Regiomontanus 七赫尔墨斯点主限视图与只读 LAP 状态：新增 `WesternRegiomontanusLotDirectionsViewModel`（`summary`/`entries`/`entries_text`）与 `make_western_regiomontanus_lot_directions_view_model(chart, options)`，调用 `primary_directions_to_hermetic_lots_regiomontanus` 生成 70 条 `太阳→福点` 文本与摘要 `十曜 · 7 赫尔墨斯点 · 70 条 Regiomontanus 极球法主限弧`；`WesternViewModel` 新增 `regiomontanus_lot_directions` 可选字段，主程序初始建盘与重建时按 `--primary-direction-time-key` 构建（失败打印日志并留空）；LAP 新增只读 `state.regiomontanus_lot_directions(+_list)`；app 测试与真实 LAP 验证（70 条 3628 字符）；不改页面、盘种、布局或既有 24 族主限汇总；见 [ADR-0535](docs/adr/0535-app-regiomontanus-lot-view-lap-state.md)；
- [x] 应用 Regiomontanus 四辅助点主限视图与只读 LAP 状态：新增 `WesternRegiomontanusAuxiliaryPointDirectionsViewModel`（`summary`/`entries`/`entries_text`）与 `make_western_regiomontanus_auxiliary_point_directions_view_model(chart, options)`，调用 `primary_directions_to_auxiliary_points_regiomontanus` 生成 40 条 `太阳→宿命点` 文本与摘要 `十曜 · 4 辅助点 · 40 条 Regiomontanus 极球法主限弧`；`WesternViewModel` 新增 `regiomontanus_auxiliary_point_directions` 可选字段，主程序初始建盘与重建时按 `--primary-direction-time-key` 构建（失败打印日志并留空）；LAP 新增只读 `state.regiomontanus_auxiliary_point_directions(+_list)`；app 测试与真实 LAP 验证（40 条 2087 字符）；不改页面、盘种、布局或既有 24 族主限汇总；见 [ADR-0536](docs/adr/0536-app-regiomontanus-auxiliary-point-view-lap-state.md)；
- [x] 应用 Regiomontanus 本命中点主限视图与只读 LAP 状态：新增 `WesternRegiomontanusMidpointDirectionsViewModel`（`summary`/`entries`/`entries_text`）与 `make_western_regiomontanus_midpoint_directions_view_model(chart, options)`，调用 `primary_directions_to_midpoints_regiomontanus` 生成 1320 条 `太阳→太阳/月亮`（对点标记 ` 对点`）文本与摘要 `十曜 · 66 对中点 · 1320 条 Regiomontanus 极球法主限弧`；`WesternViewModel` 新增 `regiomontanus_midpoint_directions` 可选字段，主程序初始建盘与重建时按 `--primary-direction-time-key` 构建（失败打印日志并留空）；LAP 新增只读 `state.regiomontanus_midpoint_directions(+_list)`；app 测试与真实 LAP 验证（1320 条 73963 字符）；不改页面、盘种、布局或既有 24 族主限汇总；见 [ADR-0537](docs/adr/0537-app-regiomontanus-midpoint-view-lap-state.md)；
- [x] 应用 Regiomontanus 扩展中点主限视图与只读 LAP 状态：新增 `WesternRegiomontanusExtendedMidpointDirectionsViewModel`（`summary`/`entries`/`entries_text`）与 `make_western_regiomontanus_extended_midpoint_directions_view_model(chart, options)`，调用 `primary_directions_to_extended_midpoints_regiomontanus` 生成 3420 条 `太阳→太阳/月亮`（对点标记 ` 对点`）文本与摘要 `十曜 · 171 对扩展中点 · 3420 条 Regiomontanus 极球法主限弧`；`WesternViewModel` 新增 `regiomontanus_extended_midpoint_directions` 可选字段，主程序初始建盘与重建时按 `--primary-direction-time-key` 构建（失败打印日志并留空）；LAP 新增只读 `state.regiomontanus_extended_midpoint_directions(+_list)`；app 测试与真实 LAP 验证（3420 条 193281 字符）；不改页面、盘种、布局或既有 24 族主限汇总；见 [ADR-0538](docs/adr/0538-app-regiomontanus-extended-midpoint-view-lap-state.md)；
- [x] 西洋主限十曜至固定恒星（Regiomontanus 极球法）：新增 `PrimaryDirectionRegiomontanusStar`、`PrimaryDirectionRegiomontanusStarSet` 与 `primary_directions_to_fixed_stars_regiomontanus(provider, chart, options, star_options)`；恒星位置取 `fixed_star_position`（`InMundo` 黄经黄纬、`InZodiaco` 仅黄经），星体为 significator、点为 promissor，按带符号位置圈极与斜升坐标求直接/逆向弧（[0,360)、不必互补）；最多 600 条，位置圈极或斜升坐标无定义的恒星/星对跳过；真实 DE440s 测试（529 条）；见 [ADR-0539](docs/adr/0539-western-regiomontanus-fixed-stars.md)；
- [x] 西洋主限固定恒星至七赫尔墨斯点（Regiomontanus 极球法）：新增 `PrimaryDirectionRegiomontanusStarLot`、`PrimaryDirectionRegiomontanusStarLotSet` 与 `primary_directions_from_fixed_stars_to_hermetic_lots_regiomontanus(provider, chart, options, star_options)`；恒星为 significator、七点为 promissor，按带符号位置圈极与斜升坐标求直接/逆向弧（[0,360)、不必互补）；最多 420 条，恒星/星对无定义时跳过；真实 DE440s 测试（361 条）；见 [ADR-0540](docs/adr/0540-western-regiomontanus-fixed-stars-to-lots.md)；
- [x] 西洋主限固定恒星至四辅助点（Regiomontanus 极球法）：新增 `PrimaryDirectionRegiomontanusStarAuxiliaryPoint`、`PrimaryDirectionRegiomontanusStarAuxiliaryPointSet` 与 `primary_directions_from_fixed_stars_to_auxiliary_points_regiomontanus(provider, chart, options, star_options)`；恒星为 significator、四辅助点为 promissor，按带符号位置圈极与斜升坐标求直接/逆向弧（[0,360)、不必互补）；最多 240 条，恒星/星对无定义时跳过；真实 DE440s 测试（210 条）；见 [ADR-0541](docs/adr/0541-western-regiomontanus-fixed-stars-to-auxiliary-points.md)；
- [x] 西洋主限固定恒星至十曜映点与对映点（Regiomontanus 极球法）：新增 `PrimaryDirectionRegiomontanusStarAntiscion`、`PrimaryDirectionRegiomontanusStarAntiscionSet` 与 `primary_directions_from_fixed_stars_to_antiscia_regiomontanus(provider, chart, options, star_options)`；恒星为 significator、映点/对映点为 promissor，按带符号位置圈极与斜升坐标求直接/逆向弧（[0,360)、不必互补）；最多 1200 条，恒星/星对无定义时跳过；真实 DE440s 测试（1110 条）；见 [ADR-0542](docs/adr/0542-western-regiomontanus-fixed-stars-to-antiscia.md)；
- [x] 西洋主限固定恒星至十二宫头映点与对映点（Regiomontanus 极球法）：新增 `PrimaryDirectionRegiomontanusStarHouseCuspAntiscion`、`PrimaryDirectionRegiomontanusStarHouseCuspAntiscionSet` 与 `primary_directions_from_fixed_stars_to_house_cusp_antiscia_regiomontanus(provider, chart, options, star_options)`；恒星为 significator、宫头映点/对映点为 promissor，按带符号位置圈极与斜升坐标求直接/逆向弧（[0,360)、不必互补）；最多 1440 条，恒星/星对无定义时跳过；真实 DE440s 测试（1340 条）；见 [ADR-0543](docs/adr/0543-western-regiomontanus-fixed-stars-to-house-cusp-antiscia.md)；
- [x] 西洋主限固定恒星至六月球虚点（Regiomontanus 极球法）：新增 `PrimaryDirectionRegiomontanusStarLunarPoint`、`PrimaryDirectionRegiomontanusStarLunarPointSet` 与 `primary_directions_from_fixed_stars_to_lunar_points_regiomontanus(provider, chart, node_model, options, star_options)`；恒星为 significator、虚点为 promissor，按带符号位置圈极与斜升坐标求直接/逆向弧（[0,360)、不必互补）；最多 360 条，恒星/星对无定义时跳过；`TrueNode`/`MeanNode` 与真实 DE440s 测试（各 314 条）；见 [ADR-0544](docs/adr/0544-western-regiomontanus-fixed-stars-to-lunar-points.md)；
- [x] 西洋主限固定恒星至本命中点（Regiomontanus 极球法）：新增 `PrimaryDirectionRegiomontanusStarMidpoint`、`PrimaryDirectionRegiomontanusStarMidpointSet` 与 `primary_directions_from_fixed_stars_to_midpoints_regiomontanus(provider, chart, options, star_options)`；恒星为 significator、本命中点为 promissor，按带符号位置圈极与斜升坐标求直接/逆向弧（[0,360)、不必互补）；最多 7920 条，恒星/星对无定义时跳过；真实 DE440s 测试（7176 条）；见 [ADR-0545](docs/adr/0545-western-regiomontanus-fixed-stars-to-midpoints.md)；
- [x] 西洋主限固定恒星之间（Regiomontanus 极球法）：新增 `PrimaryDirectionRegiomontanusStarPair`、`PrimaryDirectionRegiomontanusStarPairSet` 与 `primary_directions_between_fixed_stars_regiomontanus(provider, chart, options, star_options)`；significator/promissor 均为固定恒星，按带符号位置圈极与斜升坐标求直接/逆向弧（[0,360)、不必互补）；最多 3540 条，恒星/星对无定义时跳过；真实 DE440s 测试（2884 条）；见 [ADR-0546](docs/adr/0546-western-regiomontanus-fixed-stars-between.md)；
- [x] 西洋主限固定恒星至十二宫头（Regiomontanus 极球法）：新增 `PrimaryDirectionRegiomontanusStarCusp`、`PrimaryDirectionRegiomontanusStarCuspSet` 与 `primary_directions_from_fixed_stars_to_house_cusps_regiomontanus(provider, chart, options, star_options)`；角宫头 1/4/7/10 沿用角点弧，其余八个宫头按 Regiomontanus 极球法；最多 720 条，恒星/宫头无定义时跳过；真实 DE440s 测试（588 条）；见 [ADR-0547](docs/adr/0547-western-regiomontanus-fixed-stars-to-house-cusps.md)；
- [x] 应用 Regiomontanus 十曜至固定恒星主限视图与只读 LAP 状态：新增 `WesternRegiomontanusFixedStarDirectionsViewModel`（`summary`/`entries`/`entries_text`）与 `make_western_regiomontanus_fixed_star_directions_view_model(provider, chart, options, star_options)`，调用 `primary_directions_to_fixed_stars_regiomontanus` 生成 600 条 `太阳→Achernar` 文本与摘要 `十曜 · 60 固定恒星 · 600 条 Regiomontanus 极球法主限弧`；`WesternViewModel` 新增 `regiomontanus_fixed_star_directions` 可选字段，主程序初始建盘与重建时按 `--primary-direction-time-key` 构建（失败打印日志并留空）；LAP 新增只读 `state.regiomontanus_fixed_star_directions(+_list)`；app 测试与真实 LAP 验证（600 条 33751 字符）；不改页面、盘种、布局或既有 24 族主限汇总；见 [ADR-0548](docs/adr/0548-app-regiomontanus-fixed-star-view-lap-state.md)；
- [x] 应用 Regiomontanus 固定恒星至七赫尔墨斯点主限视图与只读 LAP 状态：新增 `WesternRegiomontanusFixedStarLotDirectionsViewModel`（`summary`/`entries`/`entries_text`）与 `make_western_regiomontanus_fixed_star_lot_directions_view_model(provider, chart, options, star_options)`，调用 `primary_directions_from_fixed_stars_to_hermetic_lots_regiomontanus` 生成 420 条 `Achernar→福点` 文本与摘要 `60 固定恒星 · 7 赫尔墨斯点 · 420 条 Regiomontanus 极球法主限弧`；`WesternViewModel` 新增 `regiomontanus_fixed_star_lot_directions` 可选字段，主程序初始建盘与重建时按 `--primary-direction-time-key` 构建（失败打印日志并留空）；LAP 新增只读 `state.regiomontanus_fixed_star_lot_directions(+_list)`；app 测试与真实 LAP 验证（420 条 23812 字符）；不改页面、盘种、布局或既有 24 族主限汇总；见 [ADR-0549](docs/adr/0549-app-regiomontanus-fixed-star-lot-view-lap-state.md)；
- [x] 应用 Regiomontanus 固定恒星至四辅助点主限视图与只读 LAP 状态：新增 `WesternRegiomontanusFixedStarAuxiliaryPointDirectionsViewModel`（`summary`/`entries`/`entries_text`）与 `make_western_regiomontanus_fixed_star_auxiliary_point_directions_view_model(provider, chart, options, star_options)`，调用 `primary_directions_from_fixed_stars_to_auxiliary_points_regiomontanus` 生成 240 条 `Achernar→宿命点` 文本与摘要 `60 固定恒星 · 4 辅助点 · 240 条 Regiomontanus 极球法主限弧`；`WesternViewModel` 新增 `regiomontanus_fixed_star_auxiliary_point_directions` 可选字段，主程序初始建盘与重建时按 `--primary-direction-time-key` 构建（失败打印日志并留空）；LAP 新增只读 `state.regiomontanus_fixed_star_auxiliary_point_directions(+_list)`；app 测试与真实 LAP 验证（240 条 13697 字符）；不改页面、盘种、布局或既有 24 族主限汇总；见 [ADR-0550](docs/adr/0550-app-regiomontanus-fixed-star-auxiliary-point-view-lap-state.md)；
- [x] 西洋主限 Meridian、Topocentric 与 Koch 星体间主限及视图/LAP：新增 `primary_directions_between_bodies_meridian`/`_topocentric`/`_koch`（`PrimaryDirectionMeridianBetween`/`Set`、`PrimaryDirectionTopocentricBetween`/`Set`、`PrimaryDirectionKochBetween`/`Set`，各固定 90 条有序对、`InMundo`/`InZodiaco`、正逆弧 [0,360)）——Meridian 取 RA 差、Topocentric 以 `tan P_s = ±tan φ · MD_s/SA_s` 极下 `W` 斜升坐标、Koch 以东 `OA` 西 `OD` 求弧；应用新增三组视图模型与只读 LAP `state.meridian_directions`/`state.topocentric_directions`/`state.koch_directions`（及 `_list`），按 `--primary-direction-time-key` 构建；核心独立重算测试与真实 LAP（北京纬度下三组 90 条两两不同）验证；不改页面、盘种、布局或既有主限汇总；见 [ADR-0551](docs/adr/0551-western-meridian-topocentric-koch-directions.md)；
- [x] 西洋主限真太阳弧（True Solar Arc in RA）时间键：新增 `western_keys.hpp`（`qizheng_ephemeris`）`true_solar_arc_mapping`/`true_solar_arc_pair_mapping` 与 `TrueSolarArcMapping`/`PairMapping`，按次限太阳真实赤经推进逐弧求解（顺向向星历未来、逆向向过去，1 星历天 = 1 岁，事件日期按 `year_days` 映射人生 TDB）；应用新增 Placidus 弧 + 真太阳弧键视图与只读 LAP `state.true_solar_arc_directions(+_list)`；真实 DE440s（360° 弧 = 365.2407 天回归年）与真实 LAP（90 条 4227 字符）验证；不改页面与既有静态时间键；见 [ADR-0552](docs/adr/0552-western-true-solar-arc-key.md)；
- [x] 行星入座与留（station）时刻搜索及视图/LAP：新增 `PlanetaryMotionEventKind`、`PlanetaryMotionEvent` 与 `find_planetary_motion_events`（`planetary_hours.hpp/.cpp`），连续黄经二分 `30°` 入座边界与中心差分速度过零留点；应用新增水星 400 天视图与只读 LAP `state.mercury_motion_events(+_list)`；真实 DE440s（2026 水星 3 留逆/3 留顺/13 入座、木星各 1、火星 0 留逆）与真实 LAP（21 条）验证；不改页面；见 [ADR-0553](docs/adr/0553-western-planetary-motion-events.md)；
- [x] 西洋界限分布（distributions through the bounds）：新增 `TermDistributionOptions`/`Period`/`Set` 与 `term_distribution(chart, options)`（`qizheng_core`），复用埃及界/托勒密界表，支持上升/中天/显式黄经起点、顺/逆黄道方向、自定义每年度数与最大年数，按交集无重叠分段输出界限主星、起止黄经/年龄/TDB；应用新增界限分布视图与只读 LAP `state.term_distribution(+_list)`；核心与真实 LAP 验证；不改页面；见 [ADR-0554](docs/adr/0554-western-term-distributions.md)；
- [x] 西洋 Meridian、Topocentric 与 Koch 十曜至十二宫头主限：新增 `primary_directions_to_house_cusps_meridian`/`_topocentric`/`_koch` 及各自 `Cusp`/`Set`（固定 120 条，宫头黄经黄纬 0 不设角宫特例，`InMundo`/`InZodiaco`）；应用新增三组宫头视图与只读 LAP `state.meridian_cusp_directions`/`state.topocentric_cusp_directions`/`state.koch_cusp_directions`（及 `_list`）；独立公式测试与真实 LAP 验证；不改页面；见 [ADR-0555](docs/adr/0555-western-meridian-topocentric-koch-cusp-directions.md)；
- [x] 七政四余日落身宫法与月出身宫法：新增 `SelfPalaceModel::Sunset`/`Moonrise`，核心 `self_palace`/`self_point` 增加可选 `horizon_hour_branch` 参数与 `ChartOptions::self_horizon_hour_branch` 透传；星历层新增 `horizon_hour_branch` 与 `self_point_at_horizon`（`planetary_hours`，用 `rise_set_events` 求出生前 16 天内最晚日落/月出并按当地真太阳时时角定时支）；测试与真实 DE440s 验证；不改默认身宫与界面；见 [ADR-0556](docs/adr/0556-qizheng-sunset-moonrise-self-palace.md)；
- [x] 七政十二人事宫宫主星与宫主飞入宫派生：新增 `HouseLordInfo`、`house_lord_branch` 与 `house_lords`（`chart.hpp/.cpp`，`qizheng_core`），基于 `branch_of_house` 与 `branch_ruler` 给出 12 宫宫主、所在宫支与飞入人事宫；`ChartViewModel` 新增摘要与 12 行文本，只读 LAP 新增 `state.house_lords`/`_list`；经典寅宫十二宫序锚点与真实 LAP 验证；不改页面；见 [ADR-0557](docs/adr/0557-qizheng-house-lords.md)；
- [x] 授时历古赤道宿度表接入与查询 API：`generate_goodstar_mansions.py` 新增生成 `kShoushiEquatorialDu`（《元史》赤道宿度古度，CC BY 4.0），新增 `mansion_equatorial_width_du`/`_deg` 与 `mansion_equatorial_start_du`/`_deg`（一周 365.2575 古度，换算 360° 制）及只读 LAP `state.equatorial_mansions(+_list)`；不进入 `MansionScheme` 不改变默认宿制；见 [ADR-0558](docs/adr/0558-shoushi-equatorial-mansion-widths.md)；
- [x] 四柱历法层桥接神煞与化曜：领域新增 `shensha_input`/`shensha_at` 与 `huayao_input`/`huayao_at`（取年柱与节气月支，`life_branch` 命宫支显式传入不混同月支；晚子时规则不影响结果），`ShenshaInput`/`HuayaoInput` 与 `Chart` 结构不变；应用四柱用时启用时填充 `ChartViewModel` 桥接摘要与列表及只读 LAP `state.pillars_shensha_bridge(+_list)`/`state.pillars_huayao_bridge(+_list)`；不改视觉；见 [ADR-0559](docs/adr/0559-four-pillars-shensha-huayao-bridge.md)；
- [x] 西洋界限绕行（circumambulations through the bounds）：新增 `CircumambulationOptions`/`Period`/`Set` 与 `circumambulations(chart, options)`（`qizheng_core`），按斜升 OA（Asc/显式起点）或赤经 RA（MC 起点）in zodiaco 量度界边界依次升起的赤道弧并折为时主期间，支持埃及/托勒密界、顺逆、Ptolemy/Naibod/Cardan 及自定义速率；应用视图与只读 LAP `state.circumambulations(+_list)`；另修正 `western_test` 提前返回掩盖后续测试失败的问题；不改页面；见 [ADR-0560](docs/adr/0560-western-circumambulations-through-bounds.md)；
- [x] 固定传统阿拉伯点表（Al-Biruni §476 精选 28 项）：新增 `TraditionalLotKind`/`TraditionalLotSpec`/`TraditionalLotSet` 与 `traditional_lots`、`traditional_lot_formula`、`traditional_lot_specs` 等（`qizheng_core`，复用 `custom_lot` 求值），只取原典纯加减公式事实并标明出处节号与流派，覆盖 S（昼夜同式）/R（夜生翻转）与非上升起算点；应用新增视图模型与只读 LAP `state.traditional_lots(+_list)`；不改 `hermetic_lots` 或页面；见 [ADR-0562](docs/adr/0562-western-traditional-lots-biruni.md)；
- [x] Meridian、Topocentric 与 Koch 十曜至七赫尔墨斯点主限：领域新增 `primary_directions_to_hermetic_lots_meridian`/`_topocentric`/`_koch`（固定 70 条，方向点黄经取 `hermetic_lots` 且黄纬 0，复用三体系宫头版极点/`W` 几何），应用新增三组视图模型与只读 LAP `state.meridian_lot_directions`/`topocentric_lot_directions`/`koch_lot_directions`（及 `_list`）；不改页面；见 [ADR-0563](docs/adr/0563-western-meridian-topocentric-koch-lot-directions.md)；
- [x] Meridian、Topocentric 与 Koch 十曜至四辅助点主限：领域新增 `primary_directions_to_auxiliary_points_meridian`/`_topocentric`/`_koch`（固定 40 条，方向点取 `auxiliary_points` 黄经且黄纬 0，其中东升点按 ADR-0215 为赤道上升点；内部抽取共享目标黄经求值器），应用新增三组视图模型与只读 LAP `state.meridian_auxiliary_point_directions` 等（及 `_list`）；不改页面；见 [ADR-0564](docs/adr/0564-western-meridian-topocentric-koch-auxiliary-point-directions.md)；
- [x] Meridian、Topocentric 与 Koch 十曜至十曜映点与对映点主限：领域新增 `primary_directions_to_antiscia_meridian`/`_topocentric`/`_koch`（固定 200 条，方向点取十曜映点/对映点黄经且黄纬 0；含 InZodiaco 自身映点三法相等的球面不变量验证），应用新增三组视图模型与只读 LAP `state.meridian_antiscion_directions` 等（及 `_list`）；不改页面；见 [ADR-0565](docs/adr/0565-western-meridian-topocentric-koch-antiscia-directions.md)；
- [x] Meridian、Topocentric 与 Koch 十曜至本命中点主限：领域新增 `primary_directions_to_midpoints_meridian`/`_topocentric`/`_koch`（66 对 × direct/opposite 共 132 方向点、固定 1320 条，方向点取 `chart_midpoints` 黄经且黄纬 0），应用新增三组视图模型与只读 LAP `state.meridian_midpoint_directions` 等（及 `_list`）；不改页面；见 [ADR-0566](docs/adr/0566-western-meridian-topocentric-koch-midpoint-directions.md)；
- [x] Meridian、Topocentric 与 Koch 十曜至十二宫头映点与对映点主限：领域新增 `primary_directions_to_house_cusp_antiscia_meridian`/`_topocentric`/`_koch`（固定 240 条，方向点取 `house_cusp_antiscia` 黄经且黄纬 0），应用新增三组视图模型与只读 LAP `state.meridian_house_cusp_antiscion_directions` 等（及 `_list`）；不改页面；见 [ADR-0567](docs/adr/0567-western-meridian-topocentric-koch-house-cusp-antiscia-directions.md)；
- [x] Meridian、Topocentric 与 Koch 十曜至扩展中点主限：领域新增 `primary_directions_to_extended_midpoints_meridian`/`_topocentric`/`_koch`（19 锚点 171 对 direct/opposite 共 342 方向点、固定 3420 条，黄纬 0），应用新增三组视图模型与只读 LAP `state.meridian_extended_midpoint_directions` 等（及 `_list`）；不改页面；见 [ADR-0568](docs/adr/0568-western-meridian-topocentric-koch-extended-midpoint-directions.md)；
- [x] Meridian、Topocentric 与 Koch 十曜至六月球虚点主限：领域新增 `primary_directions_to_lunar_points_meridian`/`_topocentric`/`_koch`（经 `lunar_point_positions` 取六个虚点黄经且黄纬 0，固定 60 条，回显 `node_model`），应用新增三组视图模型与只读 LAP `state.meridian_lunar_point_directions` 等（及 `_list`）；不改页面；见 [ADR-0569](docs/adr/0569-western-meridian-topocentric-koch-lunar-point-directions.md)；
- [x] Meridian、Topocentric 与 Koch 十曜至固定恒星主限：领域在 `western_stars.hpp/.cpp`（`qizheng_ephemeris`）新增 `primary_directions_to_fixed_stars_meridian`/`_topocentric`/`_koch`（`InMundo` 取恒星视黄经与视黄纬，跳过不可升落或位置圈无定义恒星，至多 600 条），应用新增三组视图模型与只读 LAP `state.meridian_fixed_star_directions` 等（及 `_list`）；不改页面；见 [ADR-0570](docs/adr/0570-western-meridian-topocentric-koch-fixed-star-directions.md)；
- [x] IANA 时区名安全解析、时区枚举与本地/天文儒略日桥接：领域新增 `validate_iana_time_zone_name`/`resolve_iana_time_zone_path`/`list_iana_time_zone_names`/`IanaTimeZone::load_named`（canonical 目录不逃逸与 `TZif` magic 校验）及 `iana_local_to_astro_time`/`iana_astro_time_from_tdb`（1972 起走闰秒表、1972 前显式 `Ut1Approximation`，保留小数秒）；应用新增 `--time-zones` 参数、时区对照视图模型与只读 LAP `state.time_zone_astro`/`_list`；不随附时区库、不改视觉；见 [ADR-0571](docs/adr/0571-iana-time-zone-name-and-astro-jd-bridge.md)；
- [x] 四柱多时区/夏令时与地方平/真太阳时基准：领域新增 `four_pillars_for_epoch`/`four_pillars_for_epoch_in_zone`/`four_pillars_from_zone_local`（年月柱按绝对节气瞬时、日/时柱按所选时间基准，支持 DST 消歧并同时给出建盘 `jd_tdb`，纯 `Qizheng::Core` 自包含），应用新增 `--pillar-basis`/`--pillar-zone`/`--pillar-late-zi` 参数、基准四柱视图与只读 LAP `state.four_pillars_basis`/`_list`；不改原面板口径与视觉；见 [ADR-0572](docs/adr/0572-four-pillars-time-zone-and-solar-time-basis.md)；
- [x] 通用二十四节气精确时刻与节气区间查询：新增 `solar_terms.hpp/.cpp`（`qizheng_core`，星历太阳地心视黄经驱动求根）提供 `solar_term_moment`/`year_solar_terms`/`solar_term_interval_at`（左闭右开区间与十二节月支）及节/中气元数据；应用新增 `make_solar_terms_view_model`、`--solar-term-zone` 参数与只读 LAP `state.solar_terms`/`_list`；不改页面视觉；见 [ADR-0573](docs/adr/0573-solar-term-moments-and-intervals.md)；
- [x] 八字大运起运折算与六十甲子干支序列：领域新增 `dayun`（`dayun.hpp/.cpp`，阳男阴女顺/阴男阳女逆、论节不论气取精确节时刻、三日一岁拆岁/月/日及每步折算起止岁与参数化比例 TDB 映射），应用新增 `--dayun-gender`/`--dayun-year-days`/`--dayun-steps` 参数、`make_dayun_view_model` 与只读 LAP `state.dayun`/`_list`（与七政大限分开）；不改视觉；见 [ADR-0574](docs/adr/0574-dayun-onset-and-cycles.md)；
- [x] Topocentric 地面几何视差改正与观测者高程：领域新增 `topocentric_parallax_from_ecliptic`/`_from_equatorial`（精确 WGS84 测站向量平移法）与 `topocentric_body_position(s)`（`topocentric.hpp/.cpp`，`qizheng_core`），应用新增 `--topo-elevation` 参数、十曜地面视位置对照视图与只读 LAP `state.topocentric_positions`/`_list`（不改地心 `Chart`）；见 [ADR-0575](docs/adr/0575-topocentric-geometric-parallax-and-elevation.md)；
- [x] 大气折射、周日光行差与地面完整观测位置链：扩展 `topocentric.hpp/.cpp` 提供 Sæmundsson/Bennett/修正 Bennett/tan z 独立折射函数（含气候因子与地平线下防发散衰减）、`equatorial_to_horizontal` 与三阶段可开关的 `observed_position_from_ecliptic`/`observed_body_positions`，应用新增 `--obs-aberration`/`--obs-refraction`/`--obs-pressure`/`--obs-temp` 与只读 LAP `state.observed_positions`/`_list`（默认关折射、不改地心盘）；见 [ADR-0576](docs/adr/0576-refraction-and-diurnal-aberration-chain.md)；
- [x] 八字十神与地支藏干/本气十神查询：领域新增 `ten_gods.hpp/.cpp`（`qizheng_core`）提供 `ten_god_for_stems`、`earthly_branch_ten_god`（按本气天干）、`earthly_branch_hidden_stems`（《渊海子平》歌诀集合、首项本气）与 `four_pillars_ten_gods`，应用新增十神视图与只读 LAP `state.ten_gods`/`_list`（复用 `--pillar-basis` 基准四柱，不改视觉）；见 [ADR-0577](docs/adr/0577-four-pillars-ten-gods-and-hidden-stems.md)；
- [x] 干支五合/合冲会害刑与六十甲子纳音专名：领域新增 `ganzhi_relations.hpp/.cpp`（`qizheng_core`）提供现代通行与《三命通会》双版本纳音名、天干五合、地支六合/六冲/六害配对、三合/三会归属及无方向相刑与两两标签（不做有争议六破/天干冲与半合权重）；应用新增纳音与柱间关系视图及只读 LAP `state.ganzhi_relations`/`_list`；见 [ADR-0578](docs/adr/0578-ganzhi-relations-and-nayin-names.md)；
- [x] 干支五行阴阳属性与十干十二长生双口径：领域新增 `ganzhi_nature.hpp/.cpp`（`qizheng_core`）提供地支五行/本身阴阳查询及 `YinYangSeparate`（阳生阴死）/`WuXingShared`（五行同生顺行）两派 `stem_long_life_stage_at`/`_branch` 等接口，应用新增 `--long-life-rule` 参数、十干十二长生视图与只读 LAP `state.stem_longevity`/`_list`；不改视觉；见 [ADR-0580](docs/adr/0580-ganzhi-nature-and-stem-longevity.md)；
- [x] ACG 地理线交点（Crossings）精确解析求根：领域新增 `astrocartography_crossings`（`western.hpp/.cpp`，纯 `qizheng_core`）求不同星体两两 ACG 线的解析曲线精确交点，应用新增 `make_western_acg_crossings_view_model` 与只读 LAP `state.acg_crossings`/`_list`；不改页面视觉；见 [ADR-0579](docs/adr/0579-western-astrocartography-crossings.md)；
- [x] 西洋主限黄道平行/反平行（Ptolemaic 等赤纬黄道点）：新增 `PrimaryDirectionParallelKind`（`Parallel`/`ContraParallel`）、`primary_direction_parallel_kind_name`、`PrimaryDirectionParallel`、`PrimaryDirectionParallelSet` 与 `primary_directions_zodiacal_parallels(chart, options)`；复用 `PrimaryDirectionOptions`；源星赤纬保留/反射后按 `sin δ = sin ε · sin λ` 求等效黄道度数（两个解、至点合并），以该点为受推点按 Placidus 比例半日弧求正逆弧；结果按源→目标→类型→黄经排序，每个有序对/类型最多两条；不含世界平行/rapt parallel/其他极球体系、页面或 LAP；不修改 `Chart`、既有主限 API 或界面；桩与真实 DE440s 测试；见 [ADR-0309](docs/adr/0309-western-primary-direction-zodiacal-parallels.md)；
- [x] 西洋主限十曜至十二宫头：新增 `PrimaryDirectionCusp`、`PrimaryDirectionCuspSet` 与 `primary_directions_to_house_cusps(chart, options)`；复用 `PrimaryDirectionOptions`；四角宫头（1/4/7/10）直接沿用 `primary_directions` 对应结果，其余八个宫头读取 `houses.cusp_longitudes_deg`（黄纬 0）按 Placidus 比例半日弧求正逆弧；固定 120 条；四角宫头黄经不读取，非角宫头须有限且可升落；不修改 `Chart`、既有主限 API、盘种、界面或 LAP；桩与真实 DE440s 测试；见 [ADR-0310](docs/adr/0310-western-primary-direction-house-cusps.md)；
- [x] 西洋主限 Placidian rapt parallel：新增 `PrimaryDirectionRaptParallel`、`PrimaryDirectionRaptParallelSet` 与 `primary_directions_rapt_parallels(chart, options)`；复用 `PrimaryDirectionOptions`；`promissor` 按公开公式为被推动/应用星，`significator` 为固定参照；按两星当前半日弧之和、应用星半日弧与赤经差的比例求直接弧，逆向弧用相反半天弧、180°−MD 与顺行赤经差；半球不同时直接弧取 `significator` 赤经对宫；固定 90 个有序对；不修改 `Chart`、既有主限 API、盘种、界面或 LAP；桩与真实 DE440s 测试；见 [ADR-0312](docs/adr/0312-western-primary-direction-rapt-parallels.md)；
- [x] 西洋主限 Placidian mundane parallel：新增 `PrimaryDirectionMundaneParallel`、`PrimaryDirectionMundaneParallelSet` 与 `primary_directions_mundane_parallels(chart, options)`；复用 `PrimaryDirectionOptions`；`promissor` 为沿日周运动被推动星、`significator` 为固定参照星；按带符号归一化子午比例 `f = sign(H)×MD/SA` 取目标 `t = −f_significator`，一个日周内取地平线上 `t×DSA` 与地平线下 `signed(180°−t×NSA)` 两个解，直接/逆向弧各取沿 H 增加/减少方向的最小非负弧；固定 90 个有序对；不含 mundane contra-parallel、其他体系、页面或 LAP；不修改 `Chart`、既有主限 API、盘种或界面；桩与真实 DE440s 测试；见 [ADR-0313](docs/adr/0313-western-primary-direction-mundane-parallels.md)；
- [x] 西洋主限 Placidian mundane contra-parallel（世界反平行）：新增 `PrimaryDirectionMundaneContraParallel`、`PrimaryDirectionMundaneContraParallelSet` 与 `primary_directions_mundane_contra_parallels(chart, options)`；复用 `PrimaryDirectionOptions`；按公开定义两星子午圈同侧、地平线异侧且 MD/SA 比值相等；目标 `f_promissor=f_significator`，参照星在上方时取下方解 `H_target=signed(180°−f_significator×NSA_promissor)`、在下方时取上方解 `f_significator×DSA_promissor`；直接/逆向弧沿 H 增加/减少方向到唯一目标，固定 90 个有序对；校验同 mundane parallel，错误带 `primary directions mundane contra parallels`；不含 mundane parallel/rapt parallel/Regiomontanus 等；位于 `qizheng_core`，不修改 `Chart` 等；桩与真实 DE440s 测试；见 [ADR-0415](docs/adr/0415-western-primary-direction-mundane-contra-parallels.md)；
- [x] 西洋主限十曜至七赫尔墨斯点：新增 `PrimaryDirectionLot`、`PrimaryDirectionLotSet` 与 `primary_directions_to_hermetic_lots(chart, options)`；复用 `PrimaryDirectionOptions`；方向点取 `hermetic_lots` 七个黄经（黄纬视为 0），十曜按 `frame` 取实际黄纬或 0，按非角宫头比例半日弧求 `|MD_点−SA_点×MD_星/SA_星|` 与 `|MD_星−SA_星×MD_点/SA_点|`；固定 70 条（星体 × 七点）；校验继承 `primary_directions` 与 `hermetic_lots`；不含恒星/虚点/中点/其他阿拉伯点、其他体系、页面或 LAP；不修改 `Chart`、既有主限 API、盘种或界面；桩与真实 DE440s 测试；见 [ADR-0314](docs/adr/0314-western-primary-direction-hermetic-lots.md)；
- [x] 西洋主限十曜至四辅助点：新增 `PrimaryDirectionAuxiliaryPoint`、`PrimaryDirectionAuxiliaryPointSet` 与 `primary_directions_to_auxiliary_points(chart, options)`；复用 `PrimaryDirectionOptions`；方向点取 `auxiliary_points` 的宿命点/反宿命点/东升点/西降点黄经（黄纬视为 0），十曜按 `frame` 取实际黄纬或 0，按非角宫头比例半日弧求 `|MD_点−SA_点×MD_星/SA_星|` 与 `|MD_星−SA_星×MD_点/SA_点|`；固定 40 条（星体 × 四点）；校验继承 `primary_directions` 与 `auxiliary_points`；不含恒星/交点/莉莉丝/近地点/七赫尔墨斯点/中点/其他阿拉伯点、其他体系、页面或 LAP；不修改 `Chart`、既有主限 API、盘种或界面；桩与真实 DE440s 测试；见 [ADR-0315](docs/adr/0315-western-primary-direction-auxiliary-points.md)；
- [x] 西洋主限十曜至映点与对映点：新增 `PrimaryDirectionAntiscionPoint`、`PrimaryDirectionAntiscionPointSet` 与 `primary_directions_to_antiscia(chart, options)`；复用 `PrimaryDirectionOptions`；方向点取 `antiscion_positions` 十曜映点 `normalize(180°−L)` 与对映点 `normalize(360°−L)` 黄经（黄纬视为 0），`source` 为映点来源星、`kind` 区分映点/对映点，十曜按 `frame` 取实际黄纬或 0，按非角宫头比例半日弧求正逆弧；固定 200 条（`body`→`source`→`kind`，含星体到自身映点/对映点）；校验继承 `primary_directions` 与 `antiscion_positions`；不含上升/中天映点、恒星、月球虚点、七赫尔墨斯点、中点、其他阿拉伯点、其他体系、页面或 LAP；不修改 `Chart`、既有主限 API、盘种或界面；桩与真实 DE440s 测试；见 [ADR-0426](docs/adr/0426-western-primary-direction-antiscia.md)；
- [x] 西洋主限十曜至十二宫头映点与对映点：新增 `PrimaryDirectionHouseCuspAntiscion`、`PrimaryDirectionHouseCuspAntiscionSet` 与 `primary_directions_to_house_cusp_antiscia(chart, options)`；复用 `PrimaryDirectionOptions`；方向点取 `house_cusp_antiscia` 十二宫头映点/对映点黄经（黄纬 0），`house` 为来源宫头 1..12、`kind` 区分映点/对映点，十曜按 `frame` 取实际黄纬或 0，按比例半日弧求正逆弧；固定 240 条（`body`→`house`→`kind`）；校验继承 `primary_directions` 与 `house_cusp_antiscia`；不含宫头直接黄经、上升/中天映点、恒星、月球虚点、七赫尔墨斯点、中点、其他阿拉伯点、其他体系、页面或 LAP；不修改 `Chart`、既有主限 API、盘种或界面；桩与真实 DE440s 测试；见 [ADR-0433](docs/adr/0433-western-primary-direction-house-cusp-antiscia.md)；
- [x] 西洋主限十曜至六月球虚点：新增 `PrimaryDirectionLunarPoint`、`PrimaryDirectionLunarPointSet` 与 `primary_directions_to_lunar_points(provider, chart, node_model, options)`；复用 `PrimaryDirectionOptions`；方向点取 `lunar_point_positions` 的北/南交点、平/真莉莉丝、平/真近地点黄经（黄纬视为 0），十曜按 `frame` 取实际黄纬或 0，按非角宫头比例半日弧求 `|MD_点−SA_点×MD_星/SA_星|` 与 `|MD_星−SA_星×MD_点/SA_点|`；固定 60 条（星体 × 六点）；校验继承 `primary_directions` 与 `lunar_point_positions`（provider 三个时刻、宫头覆盖、node_model）；不含恒星/七赫尔墨斯点/四辅助点/中点/其他阿拉伯点、其他体系、页面或 LAP；不修改 `Chart`、既有主限 API、盘种或界面；桩 provider 与真实 DE440s 测试；见 [ADR-0316](docs/adr/0316-western-primary-direction-lunar-points.md)；
- [x] 西洋主限十曜至固定恒星：在 `western_stars.hpp` 新增 `PrimaryDirectionStar`、`PrimaryDirectionStarSet` 与 `primary_directions_to_fixed_stars(provider, chart, options, star_options)`；复用 `PrimaryDirectionOptions` 与 `FixedStarPositionOptions`；恒星位置取 `fixed_star_position`（BSC5 子集），`InMundo` 用恒星黄经/黄纬、`InZodiaco` 只用黄经；按非角宫头比例半日弧求解，按星体→星表顺序最多 600 条，在本命纬度不能升落或半天弧退化的恒星跳过；校验继承 `primary_directions` 与 `fixed_star_position`；不含中点/其他阿拉伯点/七赫尔墨斯点/四辅助点/月球虚点作为方向点、其他体系、页面或 LAP；不修改 `Chart`、既有主限 API、盘种或界面；真实 DE440s 测试；见 [ADR-0317](docs/adr/0317-western-primary-direction-fixed-stars.md)；
- [x] 西洋主限十曜至本命中点：新增 `PrimaryDirectionMidpoint`、`PrimaryDirectionMidpointSet` 与 `primary_directions_to_midpoints(chart, options)`；复用 `PrimaryDirectionOptions`；方向点取 `chart_midpoints` 66 对中点的 `direct_longitude_deg` 与 `opposite_longitude_deg`（黄纬视为 0），十曜按 `frame` 取实际黄纬或 0；按非角宫头比例半日弧求解，按星体→中点对→direct/opposite 排列，固定 1320 条；校验继承 `primary_directions` 与 `chart_midpoints`；不含扩展中点（171 对，后由 ADR-0321 提供）/固定恒星/七赫尔墨斯点/四辅助点/月球虚点/其他阿拉伯点作为方向点、其他体系、页面或 LAP；不修改 `Chart`、既有主限 API、盘种或界面；桩与真实 DE440s 测试；见 [ADR-0318](docs/adr/0318-western-primary-direction-midpoints.md)；
- [x] 西洋主限十曜至扩展中点：新增 `PrimaryDirectionExtendedMidpoint`、`PrimaryDirectionExtendedMidpointSet` 与 `primary_directions_to_extended_midpoints(chart, options)`；复用 `PrimaryDirectionOptions`；方向点取 `chart_midpoints_extended` 19 锚点 171 对中点的 `direct_longitude_deg` 与 `opposite_longitude_deg`（黄纬视为 0），十曜按 `frame` 取实际黄纬或 0；按非角宫头比例半日弧求解，按星体→扩展中点对→direct/opposite 排列，固定 3420 条；校验继承 `primary_directions` 与 `chart_midpoints_extended`（含七赫尔墨斯点前提）；不含其他阿拉伯点/方向点、其他体系、页面或 LAP；不修改 `Chart`、既有主限 API、盘种或界面；桩与真实 DE440s 测试；见 [ADR-0321](docs/adr/0321-western-primary-direction-extended-midpoints.md)；
- [x] 西洋宫制补齐：`HouseSystem` 追加 Koch、Equal(MC)、Morinus、Topocentric；Koch 以中天半日弧三分并求各偏移上升点，极圈返回错误；Equal(MC) 以中天为第 10 宫头每 30° 一宫；Morinus 将天赤道 30° 分点投影到黄道且不依赖纬度；Topocentric 按 Polich–Page 极因子公式计算；领域测试以六组地点核对四种宫制全部 12 宫头（阈值 `1e-4°`），并核对 Koch 66°N 成功、67°N 报错；应用仅补名称映射，界面选择器、LAP 与截图不变；见 [ADR-0157](docs/adr/0157-western-house-systems-completion.md)；
- [x] 西洋宫制 Vehlow 与 Meridian：`HouseSystem` 追加 Vehlow 与 Meridian；Vehlow 为等宫变体（宫头 1 = 上升 − 15°，每宫 30°，上升点位于第一宫中间）；Meridian 以天赤道每 30° 分点经时圈投影到黄道（宫头 1 为赤道上升点、宫头 10 为中天、不依赖地理纬度）；以六组参考地点核对两套宫制全部 12 宫头与性质，并核对 89°N 可计算；应用仅补名称映射，界面选择器、LAP 与截图不变；见 [ADR-0241](docs/adr/0241-western-vehlow-meridian-house-systems.md)；
- [x] 西洋宫制 Pullen SD/SR：`HouseSystem` 追加 `PullenSD` 与 `PullenSR`；在上升/中天的黄道象限内按较小象限压缩、较大象限扩张分配三宫宽度；SD 用等差宫宽 `x+n,x,x+n` / `x+3n,x+4n,x+3n`（`q<30°` 压缩改用 `q/2,0,q/2`），SR 数值解 `q·r³(2+r)/(2r+1)=180°−q` 后用 `rx,x,rx` / `xr³,xr⁴,xr³`；宫头 1/4/7/10 仍为上升/天底/下降/中天，象限顺序不成立时返回错误；测试以等宫退化、宽度不变量与 89°N 核对；应用仅补名称映射，界面选择器、LAP 与截图不变；见 [ADR-0242](docs/adr/0242-western-pullen-sinusoidal-house-systems.md)；
- [x] 西洋返照时刻与时间换算：`western::find_return` 查找太阳/太阴视黄经回到本命黄经的最近时刻；`ut1_jd_from_tdb` 按离线 ΔT 年表求 TDB→UT1；
- [x] 西洋流年叠盘领域：`western::build_transit_chart` 在已建本命盘上叠加流年时刻的十曜位置/速度/逆行，按本命宫头落宫并列出流年十曜→本命十曜的主要相位；显式流年相位容许度；不计算流年自身角度/宫位、流年星体间相位或相位搜索表；
- [x] 西洋流年相位范围搜索领域：`western::find_transit_aspects` 对单个流年星体在本命十曜中搜索指定日期范围内的精确主要相位时刻，返回 `TransitAspectEvent`（时间、流年/本命星体、相位、精确角、实际角距与残差）；含起止边界与逆行多次过境，采样步长默认 0.5 天（须不超过 1 天）、事件上限 1024；桩（含水星逆行）与真实 DE440s 测试；不计算流年自身角度/宫位或流年星体间相位；
- [x] 西洋流年角度相位范围搜索：`western::find_transit_angle_aspects` 对单个流年星体在本命上升/中天（`Chart::angles`）中搜索指定日期范围内的精确相位时刻，返回 `TransitAngleAspectEvent`（时间、流年体、`ChartPoint` 角度、相位、精确角、流年黄经、实际角距与残差）；复用 `TransitSearchOptions`（步长默认 0.5 天、须不超过 1 天，`max_events` 默认 1024，次相位显式启用，不按容许度截断）；按 `jd_tdb`→`angle`→`kind` 排序并去重、支持逆行多次过境；不读取本命十曜/宫头，不含流年对其余宫头或流年星体间相位，未接入应用/LAP；桩与真实 DE440s 测试；见 [ADR-0487](docs/adr/0487-western-transit-angle-aspect-search.md)；
- [x] 西洋流年宫头相位范围搜索：`western::find_transit_house_cusp_aspects` 对单个流年星体在本命十二宫头（`Chart::houses.cusp_longitudes_deg`，第 1..12 宫）中搜索指定日期范围内的精确相位时刻，返回 `TransitHouseCuspAspectEvent`（时间、流年体、宫头号 1..12、相位、精确角、流年黄经、实际角距与残差）；复用 `TransitSearchOptions`（步长默认 0.5 天、须不超过 1 天，`max_events` 默认 1024，次相位显式启用，不按容许度截断）；按 `jd_tdb`→`house`→`kind` 排序并去重、支持逆行多次过境；不读取 `Chart::angles` 或本命十曜，不含流年星体间相位、应用/LAP；当第 1/10 宫头等于上升/中天时与角度搜索对应事件一致；桩与真实 DE440s 测试；见 [ADR-0490](docs/adr/0490-western-transit-house-cusp-aspect-search.md)；
- [x] 应用流年宫头相位语义视图及只读 LAP 状态：新增 `WesternTransitHouseCuspAspectViewModel`（`summary`/`aspects`/`aspects_text`）与 `make_western_transit_house_cusp_aspect_view_model(provider, natal, transit_body, start_jd_tdb, end_jd_tdb, options = {})`；每条行 `<UT1 民用时间> UT1 太阳 相位中文名 第N宫头 分离 …° 容许 …°`，摘要 `流年 太阳 · 十二宫头 · N 条黄经相位`；`WesternViewModel` 追加可选 `transit_house_cusp_aspects`，主程序在本命视图初始与每次重建后以流年太阳、本命起 365.2422 天调用（失败打印 `流年宫头相位视图失败` 并留空）；LAP 新增只读 `state.transit_house_cusp_aspects`/`state.transit_house_cusp_aspects_list`；不改页面、盘种、布局、绘制或交互搜索面板；app 测试与真实 LAP（96 条、5613 字符）验证；见 [ADR-0491](docs/adr/0491-app-transit-house-cusp-aspects-view-lap-state.md)；
- [x] 西洋流年星体之间相位范围搜索：`western::find_transit_pair_aspects` 对两颗流年星体之间的相对黄经搜索指定日期范围内的精确相位时刻，返回 `TransitPairAspectEvent`（时间、两颗星体、相位、精确角、双向黄经、实际角距与残差）；复用 `TransitSearchOptions`（步长默认 0.5 天、须不超过 1 天，`max_events` 默认 1024，次相位显式启用，不按容许度截断）；对 `first_body - second_body` 相对黄经连续展开并二分求根，按 `jd_tdb`→`kind` 排序并去重、支持逆行回摆多次过境；两颗星都仅 `kBodyOrder` 十曜且须不同，不读取本命盘，不含对本命星体/角点/宫头相位、应用/LAP；桩与真实 DE440s 测试；见 [ADR-0492](docs/adr/0492-western-transit-pair-aspect-search.md)；
- [x] 应用流年星体之间相位语义视图及只读 LAP 状态：新增 `WesternTransitPairAspectViewModel`（`summary`/`aspects`/`aspects_text`）与 `make_western_transit_pair_aspect_view_model(provider, first_body, second_body, start_jd_tdb, end_jd_tdb, options = {})`；每条行 `<UT1 民用时间> UT1 太阳 相位中文名 月亮 分离 …° 容许 …°`，摘要 `流年 太阳—月亮 · N 条黄经相位`；`WesternViewModel` 追加可选 `transit_pair_aspects`，主程序在本命视图初始与每次重建后以流年太阳—月亮、本命起 365.2422 天调用（失败打印 `流年星体间相位视图失败` 并留空）；LAP 新增只读 `state.transit_pair_aspects`/`state.transit_pair_aspects_list`；不改页面、盘种、布局、绘制或交互搜索面板；app 测试与真实 LAP（99 条、5566 字符）验证；见 [ADR-0493](docs/adr/0493-app-transit-pair-aspects-view-lap-state.md)；
- [x] 应用流年角度相位语义视图及只读 LAP 状态：新增 `WesternTransitAngleAspectViewModel`（`summary`/`aspects`/`aspects_text`）与 `make_western_transit_angle_aspect_view_model(provider, natal, transit_body, start_jd_tdb, end_jd_tdb, options = {})`；每条行 `<UT1 民用时间> UT1 太阳 相位中文名 上升/中天 分离 …° 容许 …°`，摘要 `流年 太阳 · 上升与中天 · N 条黄经相位`；`WesternViewModel` 追加可选 `transit_angle_aspects`，主程序在本命视图初始与每次重建后以流年太阳、本命起 365.2422 天调用（失败打印 `流年角度相位视图失败` 并留空）；LAP 新增只读 `state.transit_angle_aspects`/`state.transit_angle_aspects_list`；不改页面、盘种、布局、绘制或交互搜索面板；app 测试与真实 LAP（16 条、897 字符）验证；见 [ADR-0488](docs/adr/0488-app-transit-angle-aspects-view-lap-state.md)；
- [x] 西洋次限推运时间键：`western::secondary_progression_moment` 按 `days_per_year`/`year_days` 把目标 TDB 映射为推进 TDB（默认 1 天 = 1 回归年）；只做映射，不生成星盘；默认拒绝目标早于本命，`allow_converse=true` 时支持逆向（负年龄与提前推进 TDB）；非法输入/选项返回错误；
- [x] 西洋三限推运时间键（T I）：新增 `TertiaryProgressionOptions`、`TertiaryProgressionMoment` 与 `tertiary_progression_moment`；按 `days_per_month`/`month_days` 把目标 TDB 映射为推进 TDB（默认 1 天 = 1 回归月，27.321582 天；恒星月/朔望月/恒星日键可显式覆盖）；默认拒绝目标早于本命，`allow_converse=true` 时支持逆向（负月数与提前推进 TDB）；只做映射，不生成星盘；不改次限、`Chart`、盘种、应用界面、LAP 或截图；见 [ADR-0175](docs/adr/0175-western-tertiary-progression-time-key.md)；
- [x] 西洋三限推运相位范围搜索领域：`western::find_tertiary_progression_aspects` 在目标日期范围内查找单个三限推运（T I）星体对本命十曜的精确相位；经 T I 时间键映射后复用流年精确搜索并反算目标日期与年龄月数；`TertiaryProgressionSearchOptions` 给出目标采样步长、事件上限、T I 选项与相位容许度，支持自定义推进率与逆向；真实 DE440s 测试（含默认/自定义推进率、逆向与错误路径）；不改次限搜索、`Chart`、盘种、应用界面、LAP 或截图；见 [ADR-0189](docs/adr/0189-western-tertiary-progression-range-search.md)；
- [x] 西洋次限/三限推运盘领域构建：新增 `SecondaryProgressionChart`、`TertiaryProgressionChart`、`build_secondary_progression_chart` 与 `build_tertiary_progression_chart`；先用既有时间键求推进 TDB；零岁沿用本命 UT1/TT，其他由推进 TDB 反算 UT1/TT；以推进时刻、本命地点与 `ChartOptions` 调用 `build_chart` 重算星盘；结果保存 `moment` 与 `chart`；实现属于 `qizheng_ephemeris`；不改既有时间键/相位搜索、`Chart`、应用界面、LAP 或截图；真实 DE440s 测试；见 [ADR-0193](docs/adr/0193-western-progression-charts.md)；
- [x] 西洋 T II/minor 推运：新增 `TertiaryIIProgressionOptions`、`TertiaryIIProgressionMoment`、`tertiary_ii_progression_moment`、`TertiaryIIProgressionChart` 与 `build_tertiary_ii_progression_chart`；默认 1 朔望月 = 1 回归年（`month_days = 29.530588`、`year_days = 365.2422`），可覆盖月长/年长并支持逆向；零岁沿用本命 UT1/TT，其余由推进 TDB 反算 UT1/TT，以本命地点与 `ChartOptions` 重建完整盘；不改既有 T I/次限/相位、`Chart`、应用界面、LAP 或截图；桩与真实 DE440s 测试；见 [ADR-0203](docs/adr/0203-western-tertiary-ii-minor-progressions.md)；
- [x] 西洋 T II/minor 推运相位范围搜索：新增 `TertiaryIIProgressionSearchOptions`、`TertiaryIIProgressionAspectEvent` 与 `find_tertiary_ii_progression_aspects`；先用 T II/minor 时间键把目标范围映射为推进范围，再按 `sample_days * month_days / year_days` 换算步长并复用 `find_transit_aspects` 求精确相位，最后反算目标日期与年龄年数；默认只搜索主相位，可显式启用次相位，支持自定义月长/年长与逆向；不修改 T I/次限/相位、`Chart`、应用界面、LAP 或截图；桩与真实 DE440s 测试；见 [ADR-0204](docs/adr/0204-western-tertiary-ii-progression-range-search.md)；
- [x] 西洋次限推运相位范围搜索领域：`western::find_progression_aspects` 在目标日期范围内查找单个推运星体对本命十曜的精确主要相位，经时间键映射后复用流年精确搜索并反算目标日期/年龄；`ProgressionSearchOptions` 显式给出目标采样步长、事件上限与推运选项，支持逆向；桩（顺向/逆向/自定义推进率/错误路径）与真实 DE440s 测试；应用层面板见下条；
- [x] 西洋太阳弧相位范围搜索领域：`western::find_solar_arc_aspects` 在目标日期范围内查找单个太阳弧方向星体对本命十曜的精确主要相位；把所需太阳弧换算为推进太阳目标黄经，复用流年精确搜索并反算目标日期、年龄、弧与方向黄经；`SolarArcSearchOptions` 给出采样步长、事件上限与压缩率，目标不得早于本命；桩（太阳/月亮方向体、自定义压缩率、错误路径）与真实 DE440s 测试；应用层面板见下条；
- [x] 应用西洋推运单轮盘：盘种菜单新增“推运”，输入面板第七字段改为流年/推运共享“目标时刻”；推运页按次限时间键与推运目标重算单轮盘，显示本命/目标/推运 UT1、年龄、推运十曜与推运相位；共享目标时刻为空取星盘时刻；
- [x] 应用逆向次限推运：推运视图以 `allow_converse=true` 调用时间键，目标早于本命时得到负年龄与提前推进时刻（年龄显示“-5.583 年（逆向）”），仍按推运时刻/本命地点重建推运盘；不可用仅来自排盘/格式错误；`qizheng.app`、真实 LAP 与逆向推运截图验证；
- [x] 应用推运双轮与推运→本命相位：推运页增加内圈本命十曜，外圈仍为推运十曜，宫头/上升/中天继续按推运时刻重算；中心同时画推运自身与推运→本命相位，右侧合并列出“自身 N · 跨盘 M”（自身在前、跨盘行以“推…→…”开头，超过 48 条三列）；视图复用关系盘 10×10 匹配规则生成内圈与跨盘相位；`qizheng.app` 和真实 LAP/截图验证；
- [x] 应用推运日期范围搜索：推运页顶部在共用搜索面板上显示“推运搜索”；`make_progression_search_result` 调用 `find_progression_aspects`（应用启用逆向次限），结果摘要以“推运”开头、事件行以“推”与年龄标记；LAP 节点沿用 `transit_search.*`，新增 `state.transit_search_mode`；搜索模式结果互不预填，重拍推运页与新增推运搜索截图；见 [ADR-0069](docs/adr/0069-app-progression-range-search.md)；
- [x] 应用太阳弧日期范围搜索：太阳弧页顶部在共用搜索面板上显示“太阳弧搜索”；`make_solar_arc_search_result` 调用 `find_solar_arc_aspects`，摘要以“太阳弧”开头、事件行以“弧”与太阳弧度数标记；搜索模式枚举扩展为流年/推运/太阳弧并保持结果隔离；真实 LAP 搜索 5 条、重拍太阳弧页并新增太阳弧搜索截图；见 [ADR-0071](docs/adr/0071-app-solar-arc-range-search.md)；
- [x] 西洋太阳弧角方向领域：`western::build_solar_arc_chart` 按次限压缩率求推进 TDB，再取推进太阳减本命太阳（模 360°）为太阳弧；方向十曜黄经统一为本命黄经 + 太阳弧、按本命宫头落宫，列出方向十曜→本命十曜相位（含同曜组合）；不重算方向星体速度/宫头/角度、不含方向星体间相位或日期搜索；桩与真实 DE440s 测试；
- [x] 应用西洋太阳弧角：盘种菜单扩为九项（太阳弧角，LAP/CLI 标识 `solar-arc`；后续比较盘为第十项，见 ADR-0076）；页面为双轮，内圈本命、外圈方向十曜，宫头/角度取本命盘，中心画方向→本命相位，右侧列太阳弧十曜（速度“—”）与太阳弧相位；共享目标时刻留空取星盘时刻（弧 0），目标早于本命时该盘不可用；左栏“太阳弧”块显示本命/目标/推进 UT1、年龄与太阳弧；LAP 新增 `chart_menu.solar_arc`、`state.solar_arc`；`qizheng.app`、真实 LAP、九项菜单与页面截图验证；
- [x] 应用西洋比较盘：盘种菜单扩为十项并追加“比较盘”（LAP/CLI 标识 `comparison`）；`make_western_comparison_view_model` 将两张本命盘各自独立计算并组成 `WesternComparisonViewModel`；页面左右并排两张完整本命轮盘，各列本盘 UT1/地点、上升/中天/宫制、十曜表、盘内相位文本表与福点；不计算跨盘相位、互落宫位或组合中点；第二盘沿用现有面板；LAP 新增 `chart_menu.comparison`、`state.comparison` 与 `state.comparison_aspects`；真实 LAP、第二盘更新与截图验证；见 [ADR-0076](docs/adr/0076-app-western-comparison-chart.md) 与 [ADR-0143](docs/adr/0143-western-comparison-aspect-table.md)；
- [x] 西洋关系盘（合盘）领域：`western::build_relationship_chart` 由两张已建本命盘派生双方星曜互落对方宫位（`other_house`）与 base→partner 跨盘主要相位（按 base/partner `kBodyOrder` 顺序、显式 `RelationshipOptions::aspect_orbs`）；不调用星历、不含各自盘内相位、组合中点盘或比较盘；
- [x] 应用西洋关系盘：盘种菜单新增“关系盘”（八项）；以双轮显示第一盘内圈/第二盘外圈，中心画第一盘→第二盘跨盘相位，右侧列出双方互落对方宫位表（星座度数与对方宫位）与跨盘相位表；左栏“关系”块列出两盘 UT1/地点；第二盘由 `--partner-*` 启动参数或顶部“第二盘”面板提供，未覆盖字段沿用第一盘；LAP 增加 `state.relationship`、`chart_menu.relationship` 与真实快照验证；
- [x] 应用关系盘并列两盘宫头与升中：左上升/中天与“两盘十二宫宫头”三列表格（宫/第一盘/第二盘）常显第二盘自己的角度与宫头，圆盘宫头仍取第一盘；LAP 增加 `state.relationship_partner_ascendant`/`midheaven`/`partner_houses`；`qizheng.app` 与真实关系盘 LAP/截图验证；
- [x] 应用关系盘圆盘叠加第二盘宫头：视图保存第二盘十二宫宫头数值黄经，圆盘在第一盘浅灰宫头线上叠加细蓝第二盘宫头线，说明给出灰/蓝线图例；`qizheng.app` 核对数值、真实关系盘 LAP/截图验证；
- [x] 应用关系盘跨盘相位筛选：关系盘顶部增加“相位筛选”按钮与固定面板，按相位分组（全部/合冲刑/六合拱）与单星体（全部 + 十曜，匹配跨盘相位任一侧）筛选跨盘相位表与中心连线；互落宫位、两盘宫头/升中、关系信息不筛选；页面标题显示“跨盘相位（N · 筛选 …）”；打开时用已提交筛选预填，应用/回车重建关系盘，取消/Esc 丢弃草稿；主盘或第二盘更新后筛选保留；LAP 增加筛选按钮、16 个面板对象与 6 个状态；`qizheng.app`、真实关系盘 LAP 与三张截图验证；见 [ADR-0095](docs/adr/0095-app-relationship-aspect-filter.md)；
- [x] 西洋组合中点盘领域：`western::build_composite_chart` 由两张已建本命盘合成星体与宫头的较短弧中点并计算合成盘内主要相位；默认中点宫头法（双方宫头解缠、逐宫平均、按合成中天 180° 对齐）；不调用星历、不计算星体速度/逆行；
- [x] 西洋组合盘参考地点宫头法（领域）：`CompositeReferencePlace`/`CompositeOptions::reference_place`，由两盘第十宫宫头较短弧中点反推地方恒星时，再按参考地点纬度、指定宫制与第二盘真黄赤交角重算宫头；默认仍为中点法；整宫制保留实际上升/合成中天；不调用星历；桩与真实 DE440s 测试；
- [x] 应用组合盘参考地点宫头法输入：顶部“参考地点”按钮打开固定 540×310 的“组合盘宫头”面板，中点/参考地点分段 + 参考地点经纬度，回车/应用/取消/Esc/Tab 与浮层互斥；参考地点为独立第三地点，设置独立保存，切盘种或修改两盘不丢失，第一盘宫制变化后按新宫制重建；组合盘页副标题、“组合”说明行与说明栏标出方法；`qizheng.app` 解析/视图/面板测试、真实 LAP 流程与参考地点/面板截图；LAP 新增 `topbar.composite_reference`、`composite_input.*`、`state.composite_*`；
- [x] 应用组合盘参考地点预设：面板新增“取第一盘地点”“取第二盘地点”按钮，把当前生效地点四位小数填入文本框并切到参考地点法（草稿，仍需应用）；预设随第一/第二盘生效地点更新；LAP 增加 `composite_input.preset.first/second`；`qizheng.app`、真实 LAP 与面板截图验证；
- [x] 应用西洋组合盘：盘种菜单新增“组合盘”（现为八项中的一项）；第二盘由 `--partner-utc`/`--partner-jd-*` 与 `--partner-latitude`/`--partner-longitude` 启动选项或顶部“第二盘”面板提供（未覆盖的时间/坐标沿用第一盘）；页面复用西洋单轮布局显示组合十曜（速度“—”）、组合相位、两盘 UT1/地点与说明；面板提交同时重建组合盘与关系盘；LAP 八项菜单与 `state.composite` 验证；参考地点宫头法可由“参考地点”面板选择；
- [x] 应用第二盘输入面板：顶部“第二盘”按钮打开固定 540×310 浮层，可编辑第二盘时刻（UTC/UT1 基准）与经纬度、留空沿用第一盘、清空恢复沿用、非法输入保持面板；显式覆盖值独立保存并随第一盘更新未覆盖字段；LAP 新增 `topbar.partner`、`partner_input.*` 与 `state.partner_*`，真实面板/重建/取消与截图验证；JD 覆盖留空保持；面板“沿用第一盘时刻”按钮可直接清除 JD 时间覆盖（保留坐标覆盖与面板），见下一条；
- [x] 应用清除第二盘 JD 时刻覆盖：JD 覆盖有效时第二盘面板显示“沿用第一盘时刻”按钮，点击立即清除 `civil_time`/`jd_tdb`/`jd_ut1`、恢复跟随第一盘并保留坐标覆盖与已打开面板；组合盘/关系盘同步重建；LAP 增加 `partner_input.clear_jd`；`qizheng.app` 与真实 LAP/截图验证；
- [x] 应用太阳/太阴返照：盘种菜单新增太阳返照、太阴返照；输入面板新增第六字段“返照目标时刻”（留空取下一返照，非空按目标前后 30 天查找）；返照页复用本命盘布局并显示本命/返照/目标 UT1 时间与相差；
- [x] 应用西洋流年双轮盘：盘种菜单新增“流年”，输入面板第七字段改为流年/推运共享“目标时刻”（留空取星盘时刻）；流年页内圈本命、外圈流年，中心只画流年→本命相位，右侧流年十曜与全部流年相位；
- [x] 应用流年自身角度/宫位与流年星体间相位：以目标时刻的 TDB/UT1/TT、本命地点与宫制重建流年自身 `Chart`；左栏三列表格并列本命/流年十二宫宫头，“流年”块追加流年上升/中天，右侧流年十曜并列本命/流年宫位，相位表合并跨盘与流年星体间相位（标题“跨盘 N · 自身 M”，自身行以“流→流”标记，>48 条三列）；中心仍只画跨盘相位；“跨盘/自身”等计数与信息由 `qizheng.app`、真实 LAP/截图验证；
- [x] 应用盘种菜单与西洋本命盘单页：libliui `MenuButton`/`Menu` 切换七政四余/西洋占星，西洋页显示圆盘、十曜、十二宫宫头与全部主要相位；`--chart-kind`、`--latitude`、`--longitude`、`--house-system` 提供启动输入；
- [x] 应用西洋盘宫名标注：西文本命、返照、组合单轮盘与流年、推运、太阳弧、关系双轮盘的圆盘宫位用十二人事宫名（命宫、财帛、兄弟……，复用 `House`/`house_name`）取代数字宫号；单轮外圈排布与卦支宫主行见 [ADR-0060](docs/adr/0060-western-sign-branch-ruler-ring.md)；对照 Java `astro_cusps_name` 行为，不复制其资源；见 [ADR-0059](docs/adr/0059-western-house-name-labels.md)；
- [x] 应用西文单轮盘卦支宫主行：领域 `branch_trigram(branch)` 提供后天八卦查表；本命、太阳/太阴返照、组合盘在星座名内侧显示“卦＋宫支＋宫主”（如“巽辰金”，8.0 字号），宫名半径 `0.77R`、星座名 `0.925R`、黄道带内缘 `0.83R`、星曜点 `0.71R`；见 [ADR-0060](docs/adr/0060-western-sign-branch-ruler-ring.md)；
- [x] 应用西文双轮外圈对齐：流年、推运、太阳弧、关系盘的外圈同样显示“星座名→卦＋宫支＋宫主→宫名”，宫名由 `0.44R` 外移到 `0.78R`；两轮星曜内收为内圈 `0.60R`/标签 `0.56..0.44R`、外圈 `0.74R`/标签 `0.64..0.72R`；单轮布局与截图不变；重拍 6 张双轮截图；见 [ADR-0062](docs/adr/0062-western-double-ring-layout.md)；
- [x] 应用西文盘升/顶标记：所有西文单/双轮盘在 `0.40R` 相位圆的上升与中天黄经位置画强调色点，并在圆内 `0.36R` 处显示 10.8 号粗体强调色“升”“顶”；整宫制下不强制与宫头重合；除流年搜索面板覆盖区域外，14 张西文页面/面板截图已重拍；见 [ADR-0063](docs/adr/0063-western-ascendant-midheaven-markers.md)；
- [x] 应用西文福点：领域 `western::part_of_fortune` 按日生（上升＋月－日）/夜生（上升＋日－月）公式求福点，日夜按太阳几何高度判定；西文左栏“盘面”块增加主盘“福点”行，圆盘按主盘星曜组加入强调色“福”标记（与星曜共用点/引线/标签避让）；流年/关系/太阳弧双轮显示主盘（基盘）福点、推运显示推运主盘福点；重拍全部 15 张西文页面/面板截图；见 [ADR-0064](docs/adr/0064-western-part-of-fortune.md)（第二张盘福点见下条）；
- [x] 应用西文双轮福点：流年自身、关系第二盘与推运本命福点写入视图；流年/推运信息块追加“流年福点”“本命福点”行，关系盘福点行显示“一 <第一盘> / 二 <第二盘>”；双轮圆盘同时显示两张盘的“福”标记；流年/推运空目标时 6 行使用 18.5 行高；重拍流年、流年搜索、推运、逆向推运、关系盘 5 张截图；见 [ADR-0065](docs/adr/0065-western-double-wheel-fortune.md)；
- [x] 应用七政二十八宿带刻度：二十八宿带内外缘各加入一圈按实际黄经排布的 1° 细刻度与每 5° 长刻度，宿界、宿名两层标签与最外圈刻度不变；重拍七政 5 张页面/面板截图；见 [ADR-0066](docs/adr/0066-qizheng-mansion-ring-degree-ticks.md)；
- [x] 七政宿度主：领域 `mansion_ruler` 返回二十八宿的宿度主；命度、身度与十一曜表的宿名显示宿度主（如“参水 1.86 古度”“氐土 13.25”），宿环仍为单字，重拍七政 5 张截图；见 [ADR-0067](docs/adr/0067-qizheng-mansion-ruler-labels.md)；
- [x] 应用 LAP 调试接口：`--agency SOCKET`、agency host/World/CanvasAgency、`render.snapshot`、`input.inject`、盘种菜单语义动作与 `chart.set_kind` 命令；
- [x] 应用内时间/地点输入：顶部“时间/地点”按钮打开固定面板，编辑星盘 UTC/UT1 时刻、四柱用时、经纬度、流年虚岁、返照目标时刻、流年/推运/太阳弧目标时刻、Placidus/整宫制与卦气昼生/夜生；四柱用时驱动七政年/月/时柱并显示完整四柱，留空时沿用显式柱；应用后重建七政、西洋本命、太阳/太阴返照、流年、推运、太阳弧、组合盘与关系盘视图并更新时间来源/页头与卦气，校验错误留在面板；由 LAP 语义对象、点击与输入注入验收；
- [x] 应用卦气：输入面板提供昼夜（卦气）昼生/夜生，整页一行显示起卦、光体宫、步数、推干与禄宫；太阳/太阴宫取自命盘；
- [x] 应用神煞环与规则：全部 99 张神煞表及十二长生、空亡/孤虚按落宫归组到盘圈神煞环，同宫多煞并排并按宫支自适应字号；左栏保留空亡/孤虚/四煞、十二长生、隔角、干神起止宿度（十二段起止宿度），并显示卦气；说明合并为两行；
- [x] 应用宫支主星：领域 `branch_ruler(branch)` 提供十二宫支主星（宫主）查表；七政宫支环显示宫主与宫支（ADR-0058），并由 ADR-0061 扩为“宫主+卦+宫支”（见下条）；
- [x] 应用时间/地点面板直接输入年柱与月支：面板由 540×610 增为 540×672，新增“显式年柱”“月支”字段，支持中文或拼音与六十甲子/十二支校验；四柱用时为空时应用，留空沿用当前值，四柱用时非空时忽略显式输入；LAP 增加 `input.year_pillar`/`input.month_branch` 与焦点值；见 [ADR-0085](docs/adr/0085-app-input-year-pillar-month-branch.md)；
- [x] 应用时间/地点面板直接输入时支：“显式年柱”“月支”“时支”三列共处一行，面板保持 540×672；时支支持中文或拼音，四柱用时为空时驱动 `ChartRequest::hour_branch`，留空沿用当前值、四柱用时非空时忽略；LAP 增加 `input.hour_branch` 与焦点值；见 [ADR-0086](docs/adr/0086-app-input-hour-branch.md)；
- [x] 应用时间/地点面板年柱/月支/时支步进按钮：三个字段右侧各加一对“‹/›”指针按钮，字段为空时以当前活动柱为起点，按六十甲子/十二支步进草稿；只改草稿，需应用；四柱用时非空时按钮禁用；LAP 增加六个 `input.*.prev/next` 对象；仅重拍输入面板截图；见 [ADR-0091](docs/adr/0091-app-input-step-buttons.md)；
- [x] 应用时间/地点面板时刻滚轮步进：星盘时刻与四柱用时字段用滚轮调一小时、Shift+滚轮调一日；只改草稿，空字段回退当前已提交文本，步进后保留格式并校验；标签提示操作方式；LAP 可用 pointer/scroll 注入；仅重拍输入面板截图；见 [ADR-0122](docs/adr/0122-app-input-time-wheel-step.md)；
- [x] 应用时间/地点面板干支下拉选择：年柱“▾”先列十天干、再列六个相配的完整干支，月支/时支“▾”直接列十二支；只改草稿并聚焦，四柱用时非空时禁用；菜单用 Esc/外部点击/选择关闭，不新增常驻面板；LAP 增加 `input.*.pick`、`input.picker.*` 与 `state.input_picker`；见 [ADR-0123](docs/adr/0123-app-input-pillar-branch-picker.md)；
- [x] 应用七政星曜点选提示：点击圆盘星曜圆点显示“星曜 · 人事宫·宫支 · 宿名古度 · 黄经”及庙旺（如有）；按实际黄经命中 `0.62R` 圆点，点击其他位置清除；LAP 增加 `state.wheel_tip`；见 [ADR-0124](docs/adr/0124-qizheng-wheel-body-tip.md)；
- [x] 应用西洋盘星曜点选提示：本命/返照/组合盘单轮 0.71R，本命/流年/推运/关系盘/太阳弧 0.60R/0.74R 内外双轮，按圆点显示星曜名、星座度数、宫位与速度，福点以“福”参与命中；LAP 的 `state.wheel_tip` 复用；见 [ADR-0125](docs/adr/0125-western-wheel-body-tip.md)；
- [x] 应用西洋比较盘星曜点选提示：左右两列各自按单轮 0.71R 命中本盘星曜圆点，提示加“第一盘”或“第二盘”前缀，福点同样参与命中；LAP 的 `state.wheel_tip` 复用；见 [ADR-0126](docs/adr/0126-western-comparison-body-tip.md)；
- [x] 应用西洋盘星座带与宫位环点击提示：星座带 `0.83R–1.0R` 显示“星座 · 星座名 · 宫支 · 宫主 · 卦”，宫位环 `0.74R–0.83R` 按宫头扇区显示“宫位 · 宫名 · 宫头 · 宫支 · 宫主 · 卦”；外壳在星曜圆点未命中后检查，LAP 复用 `state.wheel_tip`；见 [ADR-0135](docs/adr/0135-western-ring-tip.md)；
- [x] 应用西洋比较盘双列环提示：比较盘两列各自按同一星座带/宫位环规则命中，提示带“第一盘”或“第二盘”前缀；外壳在双列星曜圆点未命中后检查，LAP 复用 `state.wheel_tip`；见 [ADR-0136](docs/adr/0136-western-comparison-ring-tip.md)；
- [x] 应用西洋盘星名标签点击提示：单/双轮星曜与福点标签按绘制时最终半径、实测宽度与文本高度生成命中矩形，点击文本与对应圆点相同，双轮带内圈/外圈前缀；LAP 复用 `state.wheel_tip`；见 [ADR-0137](docs/adr/0137-western-body-label-tip.md)；
- [x] 应用西洋比较盘星名标签点击提示：左右两列星曜与福点标签按各自落位与列前缀生成命中矩形，点击文本与对应圆点一致，带“第一盘 · / 第二盘 ·”前缀；LAP 复用 `state.wheel_tip`；见 [ADR-0138](docs/adr/0138-western-comparison-label-tip.md)；
- [x] 应用七政大限年格行限提示：点击大限环的年格按环上角度反推虚岁，显示“行限 · 大限宫名 · N 岁 · 宿名度主 起°–宿名度主 止°”，起岁标签仍优先；LAP 复用 `state.wheel_tip`；见 [ADR-0139](docs/adr/0139-qizheng-limit-year-tip.md)；
- [x] 应用七政大限提示公历年份：`ChartViewModel` 从星盘 UT1 民用时刻保存出生年份，大限起岁标签追加宫段覆盖的公历年份范围，年格行限追加该虚岁对应公历年份（如“大限 · 相貌 · 15–25 岁 · 2039–2048 年”“行限 · 相貌 · 15 岁 · 2039 年 · …”）；LAP 复用 `state.wheel_tip`；仅重拍大限起岁环与大限年格两张提示截图；见 [ADR-0144](docs/adr/0144-qizheng-limit-year-gregorian.md)；
- [x] 应用七政飞限与年格提示：领域 `fly_limit_palace` 按实际大限区间与宫支阴阳求飞限宫，跨半岁交宫时返回前后两宫；选择流年虚岁后左栏与中心提示追加“飞限 宫支/各半年”，大限年格提示追加活动年柱、小限与飞限（如“行限 · 相貌 · 15 岁 · 2039 年 · 戊寅 · 小限 午 · 飞限 酉 · …”）；LAP 新增 `state.flow_fly_limit`；不复制 Java GPL 飞限表；见 [ADR-0145](docs/adr/0145-qizheng-fly-limit.md)；
- [x] 应用七政童限：领域 `child_limit_end_age` 按本仓库命宫度求童限止岁，`child_limit_palace` 按公开童限歌取十五宫序列；选择流年虚岁后左栏与中心提示按“童限、小限、飞限”显示，大限年格提示追加童限（如流年 5 岁“起限 15 岁 · 童限 戌 · 小限 辰 · 飞限 子”）；LAP 新增 `state.flow_child_limit`；新增流年 5 岁童限中心提示截图；见 [ADR-0146](docs/adr/0146-qizheng-child-limit.md)；
- [x] 应用七政中心提示补充 UT1 日期与农历日期：领域 `lunar_day_text` 用 tyme4cpp 由民用日期换算“农历乙巳年十月初二”等文本；视图模型保存星盘 UT1 民用日期时间与农历日期，中心提示末尾显示“UT1 日期时间 · 农历日期”；不把 UT1 日期当作地方时或四柱用时；见 [ADR-0147](docs/adr/0147-qizheng-center-lunar-date.md)；
- [x] 应用七政当前虚岁月限：领域 `lunar_month_number` 与 `month_limit_palace` 按 Java `getMonthLimit` 公式求宫；仅当已应用流年虚岁等于当前虚岁时，左栏与中心提示增加“月限 宫支”（如当前虚岁 2 岁“月限 午”）；LAP 新增 `state.flow_month_limit`；新增当前虚岁月限截图；见 [ADR-0148](docs/adr/0148-qizheng-month-limit.md)；
- [x] 应用七政二十八宿带度主行：二十八宿带外行显示宿名，内行以小字显示对应度主（如角木、亢金）；宿名需要两层避让时不画度主行；不新增独立度主环或二十四山层；重拍全部 18 张含七政盘截图；见 [ADR-0149](docs/adr/0149-qizheng-mansion-ruler-row.md)；
- [x] 应用西洋与比较盘中心提示：单轮与双轮西洋盘的 `0.10R` 中心小圆点击后显示“中心 · 副标题 · 上升 · 中天 · 福点（可用时）”；比较盘左右两列各按自己的轮盘几何命中并带“第一盘 · / 第二盘 ·”前缀；中心提示位于升/顶标记之后、相位线之前；新增两张中心提示截图；见 [ADR-0150](docs/adr/0150-western-center-tip.md)；
- [x] 应用七政当前日期行：左栏命身块下方常显“今日 公历日期 · 农历日期”，如“今日 2026-12-26 · 农历丙午年十一月十八”；取视图重建时的本机本地日期，不是星盘 UT1 日期，不自动选择流年虚岁；LAP 新增 `state.current_date`/`state.current_lunar`；重拍全部 18 张七政截图；见 [ADR-0151](docs/adr/0151-qizheng-current-date-line.md)；
- [x] 应用七政当前虚岁与当前限：左栏今日行追加“虚岁 N”；视图模型按当前本地年份与星盘 UT1 出生年份求当前虚岁及童限、小限、月限、飞限；未选中流年或所选虚岁不等于当前虚岁时，中心提示追加“当前 N 岁”与当前四限，选中当前虚岁时不重复；LAP 新增 `state.current_age`/`state.current_limits`；重拍全部 18 张七政截图；见 [ADR-0152](docs/adr/0152-qizheng-current-age-limits.md)；
- [x] 应用七政默认当前虚岁高亮：未选流年、且当前虚岁落在大限区间内时，按当前虚岁以淡蓝/淡粉高亮大限宫段与年格；选流年时仍按所选虚岁；不写入 `flow_age`，不改变圆心摘要、流年神煞环或 LAP 状态；说明区增加一行高亮说明；应用测试核对 `limit_highlight_age`；重拍全部 18 张七政截图；见 [ADR-0153](docs/adr/0153-qizheng-current-limit-highlight.md)；
- [x] 应用七政当前年柱与农历月日：领域新增 `lunar_month_day_text`，返回不含“农历”与年的月日文本（如“十一月十八”“闰二月初一”）；视图模型按当前本地日期保存 `current_year_pillar` 与 `current_lunar_month_day_text`；中心提示当前块改为“当前 丙午年 · 2 岁 · 农历十一月十八 · 童限 未 …”，所选流年虚岁等于当前虚岁时仍不重复；LAP 新增 `state.current_year_pillar`/`state.current_lunar_month_day`；应用测试补充 2026-12-26 与 2026-02-10 立春/农历年边界；只重拍中心提示与童限提示两张截图；见 [ADR-0154](docs/adr/0154-qizheng-current-year-pillar-lunar-month-day.md)；
- [x] 应用西洋盘升/中天标记点击提示：点击西洋单/双轮与比较盘的“升/顶”标记（标签 `0.36R` 或内缘圆点 `0.40R`）显示“上升/中天 · 星座度数”，比较盘带“第一盘 · / 第二盘 ·”前缀；LAP 复用 `state.wheel_tip`；见 [ADR-0140](docs/adr/0140-western-angle-tip.md)；
- [x] 应用西洋盘相位线点击提示：点击 `0.40R` 相位圆内当前画出的相位线（约 6 窗口像素内取最近线段）显示“相位 · 右侧相位表文本”；覆盖单轮本命/返照/组合盘、流年跨盘、推运自身/跨盘、太阳弧与关系盘筛选后的跨盘相位；比较盘两列按各自盘内相位带“第一盘 · / 第二盘 ·”前缀；LAP 复用 `state.wheel_tip`；见 [ADR-0142](docs/adr/0142-western-aspect-tip.md)；
- [x] 应用比较盘盘内相位文本表：左右两列在十曜表右侧以“盘内相位（N）”列出各自盘内相位表全部行，条数 ≤12 用 2 列、13..32 用 3 列、≥33 用 4 列并自适应字号；LAP 新增 `state.comparison_aspects`；重拍比较盘基础与三张提示截图；见 [ADR-0143](docs/adr/0143-western-comparison-aspect-table.md)；
- [x] 应用七政星格外环标签点击提示：按星格环带（`0.775R` 至未选流年 `0.875R`/选中流年 `0.865R`）内最近等间距标签命中，显示“星格 · 吉/忌/未分 · 名称 · 规则摘要”；视图模型增加对齐的 `star_pattern_rules`，LAP 复用 `state.wheel_tip`；见 [ADR-0127](docs/adr/0127-qizheng-star-pattern-ring-tip.md)；
- [x] 应用七政神煞环标签点击提示：按绘制时真实落位生成窗口命中矩形与提示文本，十二长生显示“十二长生 · 宫支 · 阶段”，99 表神煞显示“神煞 · 宫支 · 名称 · 年干/年支/月支/六十甲子/月支时支表”，空亡/孤虚显示“空亡 · 宫支”“孤虚 · 宫支”；视图模型增加对齐的 `shensha_ring_tips`，LAP 复用 `state.wheel_tip`；见 [ADR-0128](docs/adr/0128-qizheng-shensha-ring-tip.md)；
- [x] 应用七政流年神煞环标签点击提示：选中流年虚岁时，驾前十二、驾后七、补全年支十九与年干/甲子六项标签按绘制时的实际落位矩形命中，提示“流年神煞 · 宫支 · 名称 · 表类”；视图模型增加按绘制顺序去重的 `flow_shensha_tips`，LAP 复用 `state.wheel_tip`；见 [ADR-0129](docs/adr/0129-qizheng-flow-shensha-ring-tip.md)；
- [x] 应用七政大限起岁环标签点击提示：按宫支中点与起岁标签半径（未选流年 `0.905R`、选中流年 `0.915R`）命中十二个起岁标签，提示“大限 · 宫名 · 起岁–止岁 岁”，LAP 复用 `state.wheel_tip`；见 [ADR-0130](docs/adr/0130-qizheng-limit-ring-tip.md)；
- [x] 应用七政二十八宿带点击提示：按宿带 `0.36R–0.45R` 的指针黄经落入宿界命中，提示“二十八宿 · 宿名 · 度主 · 宿界 起°–止°”；LAP 复用 `state.wheel_tip`；见 [ADR-0131](docs/adr/0131-qizheng-mansion-band-tip.md)；
- [x] 应用七政十二宫环标签点击提示：在 `0.17R–0.34R` 宫环内按宫界扇区与半径区分宫支、星座与人事宫三排，分别提示宫支/宫主/卦、星座/宫支、宫位/宫支/宫主；LAP 复用 `state.wheel_tip`；见 [ADR-0132](docs/adr/0132-qizheng-house-ring-tip.md)；
- [x] 应用七政星名标签点击提示：按绘制时最终标签半径、实测宽度与字号高度生成命中矩形，点击星名标签与点击星曜圆点显示同一文本；命中矩形并入 `ShellState::shensha_regions`；见 [ADR-0133](docs/adr/0133-qizheng-body-label-tip.md)；
- [x] 应用七政中心摘要点击提示：中心小圆 `0.14R` 内返回“中心 · 命宫 · 身宫 · 起限”，流年时按顺序追加童限（适用时）、小限、飞限、大限、流年与虚岁；LAP 复用 `state.wheel_tip`；见 [ADR-0134](docs/adr/0134-qizheng-center-tip.md)；
- [x] 应用七政宫支卦象：领域 `branch_trigram(branch)` 提供后天八卦查表；七政宫支环显示“宫主+卦+宫支”（如“土坎子”“金兑酉”），字号 11、宫支/宫名标签中心 `0.215R`/`0.305R`，整行沿用宫主的主星分组色；见 [ADR-0061](docs/adr/0061-qizheng-branch-trigram-ring.md)；
- [x] 应用七政内圈十二星座环：在宫支“宫主+卦+宫支”与人事宫名之间显示十二星座中文名（子=水瓶、丑=摩羯、……、亥=双鱼；中心 `0.260R`、字号 9.4），并提供 `zodiac_label_for_branch` 映射与测试；见 [ADR-0105](docs/adr/0105-qizheng-wheel-zodiac-ring.md)；
- [x] 应用流年虚岁与大限高亮：输入面板第五字段（留空不标），按当前大限区间校验；有效提交后起岁环以淡蓝色高亮所在大限宫段、淡粉色高亮对应年格，圆心按命宫/身宫/起限/大限/流年排成五行（“大限 宫名”与“流年 年柱 · N 岁”），年柱由当前活动年柱按虚岁推进；时支改变时清除已应用的流年选择；
- [x] 应用输入面板“当前”虚岁按钮：流年虚岁字段右侧按钮按“星盘时刻”草稿（草稿为空则已提交民用时刻）的年份与当前本地日历年填入“年份差 + 1”，只写草稿并聚焦，仍需应用；无民用日期时显示错误且不改草稿；LAP 新增 `input.flow_now`；重拍输入面板截图；见 [ADR-0141](docs/adr/0141-app-current-flow-age-button.md)；
- [x] 应用七政小限：领域 `small_limit_palace` 以命宫为 1 岁、按黄道宫支每岁移一宫（命宫申时 1 岁申、2 岁未、3 岁午）；选择流年虚岁时左栏末行与圆心起限行追加“小限 宫支”（如“起限 15 岁 · 小限 午”），圆心仍为五行，圆盘环不变，LAP 新增 `state.flow_small_limit`；重拍流年虚岁截图；见 [ADR-0072](docs/adr/0072-qizheng-small-limit.md)、[ADR-0081](docs/adr/0081-qizheng-center-small-limit.md)；
- [x] 应用七政流年十二神煞环：选中流年虚岁后，以流年干支与本命月支、时支查 GoodStar 年支神煞，选出太岁、太阳、丧门、太阴、官符、死符、岁破、龙德、白虎、天德、吊客、病符，在星格环与大限环之间按宫支各显示一项；未选流年时原环层不变；LAP 新增 `state.flow_shensha`；重拍流年虚岁截图；见 [ADR-0073](docs/adr/0073-qizheng-flow-year-shensha-ring.md)；
- [x] 应用七政流年驾后神煞：按《星学大成》卷三“总论驾后神煞歌”补入红鸾、天喜、血刃、浮沉、解神、天哭、披头七项；流年神煞环由十二项扩为 19 项，同宫多标签沿宫弧排布并用 7.6–6.0 自适应字号；LAP 新增 `state.flow_after_shensha`；未照搬 Java `.prop` 的 36 项显示名单；重拍流年虚岁截图；见 [ADR-0078](docs/adr/0078-qizheng-flow-after-shensha.md)；
- [x] 应用七政流年神煞补全年支类：按 GoodStar 年支表的 36 个落宫等价类，为既有 19 个标签未覆盖的 19 类各补一名代表；驾前十二、驾后七不变，流年环合计 38 个标签；新增 `flow_extra_shensha_labels` 与 LAP `state.flow_extra_shensha`；仅重拍流年虚岁截图；见 [ADR-0092](docs/adr/0092-qizheng-flow-shensha-year-branch-classes.md)；
- [x] 应用七政流年神煞补入非年支项：按 GoodStar 年干/甲子表补入天厨、禄勋、羊刃、游奕、擎天、天乙六项（对应 Java 的天厨、禄勋、阳刃、游奕、擎天、天贵，后两项按 GoodStar 表名显示为羊刃与天乙）；流年环合计 44 个标签；新增 `flow_aux_shensha_labels` 与 LAP `state.flow_aux_shensha`；仅重拍流年虚岁截图；见 [ADR-0093](docs/adr/0093-qizheng-flow-shensha-stem-cycle.md)；
- [x] 应用七政星格常显与分组摘要：左栏神煞规则之后按吉格、忌格、未分分组显示命中名（最多八行，超出以“…”截断），无命中保留“星格：无命中”文本；盘圈外环同时以正立文字绕排全部命中名；完整命中名与分组摘要分别由 LAP `state.star_patterns` 与 `state.star_pattern_summary` 提供；见 [ADR-0090](docs/adr/0090-app-star-pattern-grouped-summary.md)；
- [x] 星格 144 个命名条目已全部实现：涵盖生月、昼夜、月相/晦朔、命/身度两歧、年柱/斗杓神煞、七政/四余黄道连续与七政连续等条件；见 [STAR_PATTERNS.md](docs/STAR_PATTERNS.md)；
- [x] 星格参数化第一组“日月拱某宫、日月夹某宫”宫位展开：按十二人事宫展开 24 个实例（吉 14、忌 10），只判断宫位；见 [ADR-0115](docs/adr/0115-qizheng-star-patterns-sun-moon-houses.md)；
- [x] 星格参数化第一组“某星/某主”变体：命主、财星、田主、官星、福星、妻主、嗣星与奴星、疾星、迁星、兄星、相星，各分拱/夹，共 24 个（吉 14、忌 10）；见 [ADR-0121](docs/adr/0121-qizheng-star-patterns-sun-moon-stars.md)；
- [x] 星格参数化第二组“日月拱某神煞、日月夹某神煞”：24 个目标 × 拱/夹，共 48 个实例（吉 18、忌 30），目标含紫微、禄勋、驿马、岁驾、岁殿、斗杓、唐符、国印、贵人及 15 个忌神煞；见 [ADR-0119](docs/adr/0119-qizheng-star-patterns-sun-moon-shensha.md)；
- [x] 星格参数化命主星与身主星入宫：命入某宫 11 个、身居某宫 11 个（吉 12、忌 10），按命宫、身宫宫支主星判断；见 [ADR-0116](docs/adr/0116-qizheng-star-patterns-ruler-houses.md)；
- [x] 星格参数化财田官福妻嗣守/入某宫：六宫宫主星入宫 67 个（吉 41、忌 26），按财、田、官、福、妻、嗣宫支主星判断；见 [ADR-0117](docs/adr/0117-qizheng-star-patterns-house-lords.md)；
- [x] 星格参数化财田官福妻嗣失躔垣/星殿垣：六宫宫主星各升殿、居垣、失躔、失垣，共 24 个（吉 12、忌 12）；见 [ADR-0120](docs/adr/0120-qizheng-star-patterns-house-lords-dignity.md)；
- [x] 星格参数化命临/身临神煞：命宫 7 吉 + 11 忌、身宫 6 吉 + 11 忌，共 35 个（吉 13、忌 22）；见 [ADR-0118](docs/adr/0118-qizheng-star-patterns-life-self-shensha.md)；
- [ ] Java 原始强弱评价与其余 Java 未对齐功能；
- [x] 应用流年日期范围搜索：流年页顶部“流年搜索”按钮打开 540×560 面板，填写起止时刻并从十曜分段选择单个流年星体；调用 `find_transit_aspects` 按精确相位时刻列出事件，面板每页 12 行、可翻页，结果摘要显示星体/条数/输入基准与事件 UT1；LAP 提供搜索字段、十曜/按钮对象、`state.transit_search*` 与完整结果行；
- [x] 可选 `app/`：单一整页浅色排盘界面、libliui 窗口、DE440s 排盘、多层命盘环、命身、宫支主星、起限、十二宫大限起岁环与虚岁年格、未选流年时按当前虚岁或选流年时按所选虚岁高亮当前大限宫段与年格、十一曜表（含庙旺）、星曜点选提示、方向键切换时支/身宫法、应用内步进年柱/月支、输入面板年/月/时步进按钮、干支下拉选择器与星盘/四柱时刻滚轮日/时步进、完整化曜、神煞落宫环（含十二长生、空亡/孤虚）与规则、星格外环与摘要、卦气、中心提示当前年柱/农历月日/当前限、西洋太阳/太阴返照、流年双轮与流年搜索、`--utc`/`--ut1` 民用时间输入与 PNG 快照；
- [ ] 完整排盘应用（盘面其余环层交互、大限/流年时间轴与完整规则面板；七政/西洋单双轮与比较盘星曜点选、七政星格外环/神煞环/流年神煞环/大限起岁环/大限年格行限/大限公历年份/飞限与年格年柱小限/童限/当前虚岁月限/二十八宿带宿名度主行/十二宫环/星名标签与中心摘要提示、七政当前日期行与当前虚岁、西洋与比较盘星名标签、西洋与比较盘星座带/宫位环提示、西洋与比较盘升/顶标记提示、西洋与比较盘中心提示、西洋与比较盘相位线提示、比较盘盘内相位文本表、干支下拉选择器、面板步进按钮、“当前”虚岁按钮与时刻滚轮步进已实现）。
- [ ] 其余西洋进阶盘种（主限等；太阳/太阴返照与流年双轮页、流年搜索面板、推运双轮页、组合盘页、关系盘页与关系盘相位筛选、比较盘并排页与太阳弧角双轮页、第二盘面板、组合盘参考地点宫头法与取两盘地点预设、组合中点盘与太阳弧角方向领域已实现；参考地点暂无城市库/可搜索地点列表）。

- [x] 《宿曜经》二十七宿（不含牛）三九关系与农历本命宿/值日宿：领域新增 `suyao.hpp/.cpp`（`qizheng_core`）提供 27 宿环序、11 类 `SuyaoRelation` 押宿/三九表、月望宿与农历值日宿（逆顺数与加十三略算恒等）、公历民用日转农历本命宿接口（闰月显式拒绝、不混含牛《大唐月建图》、不断吉凶），应用新增 `--suyao-natal` 参数、11 条三九视图与只读 LAP `state.suyao`/`_list`；不改视觉；见 [ADR-0581](docs/adr/0581-suyao-27-mansion-three-nine-and-birth-mansion.md)；

- [x] 子平四柱神煞查询（独立于七政 99 神煞表）：领域新增 `ziping_shensha.hpp/.cpp`（`qizheng_core`）提供天乙贵人（昼/夜贵与兼牛羊显式版本）、文昌、禄神、天德（渊海/考原显式规则，自动按干或支查）、月德、三合系 6 神煞（驿马/咸池/华盖/将星/劫煞/亡神，支持年支/日支参考起法并列）、年支红鸾天喜与孤辰寡宿及四柱命中掩码汇总；应用新增 `--shensha-*` 参数、16 条神煞视图与只读 LAP `state.ziping_shensha`/`_list`；不改视觉；见 [ADR-0584](docs/adr/0584-ziping-shensha-separate-from-qizheng-99-tables.md)；

- [x] 天干通根与藏干透出结构查询：领域新增 `stem_roots.hpp/.cpp`（`qizheng_core`）按《子平真诠》实际藏干原则给出本干字根/本气同五行根/同五行根三类客观判据（含子集逻辑保证与具体匹配藏干）及藏干十神与字面透出双掩码（含本柱与排除本柱），应用新增固定 8 条通根透出视图与只读 LAP `state.stem_roots_exposure`/`_list`；不改视觉；见 [ADR-0585](docs/adr/0585-stem-roots-and-hidden-stem-exposure.md)；

- [x] 行星合日/冲日、内行星上合/下合与日月朔望精确搜索：领域新增 `planetary_sun.hpp/.cpp`（`qizheng_core`）提供黄经/赤经双口径连续展开二分求根、物理黄经相对角速度上/下合分类与球面角距/地心距参数，应用新增 `--sun-elongation-body`、`--sun-elongation-frame` 参数、合冲事件视图与只读 LAP `state.sun_elongation`/`_list`；不改视觉；见 [ADR-0582](docs/adr/0582-planetary-sun-conjunctions-elongation-events.md)；

- [x] 行星距角/圆面相位/视直径与内行星东西大距搜索：领域新增 `planetary_phase.hpp/.cpp`（`qizheng_core`）提供九颗非太阳星体瞬时黄经距角/角距/相位角/照亮比例/赤道视直径与水星/金星东/西大距搜索（黄经距角/球面角距双口径，局部峰邻域中心差分导数二分），应用新增 `--elongation-measure`、`--greatest-elongation-days` 参数、9 星相位与大距视图及只读 LAP `state.planet_disk_phase`/`_list`、`state.greatest_elongation`/`_list`（区别于 ADR-0222 黄经相位）；不改视觉；见 [ADR-0583](docs/adr/0583-planetary-phase-and-greatest-elongation.md)；

当前已公开的最小 API：

- `qizheng::EphemerisProvider`：质心 ICRF 状态接口；
- `qizheng::ephemeris::JplEphemeris`：读取 JPL DE SPK，返回 TDB 下的
  质心位置与 km/day 速度；
- `qizheng::ephemeris::JplEphemeris::apparent_geocentric_ecliptic(...)`：
  返回地心视黄道经度、纬度与距离（当前输入为 TDB）；
- `qizheng::ephemeris::JplEphemeris::lunar_points(...)`：
  返回真节点、平节点与平远地点（真黄道/真春分点，TDB 输入）；
- `qizheng::tt_jd_from_civil(...)` / `qizheng::tdb_jd_from_civil(...)` /
  `qizheng::ut1_jd_from_civil(...)`：从无时区的 `CivilDateTime` 转换；
  UTC 使用已知闰秒表，UT1 使用 GoodStar ΔT；`ut1_jd_from_civil` 的 UTC
  分支按 ΔT 年表模型求 UT1；`tdb_minus_tt_seconds(...)` 返回 TDB−TT；
  `tt_jd_from_tdb(...)` 由 TDB 反演 TT；`tt_jd_from_ut1(...)` /
  `tdb_jd_from_ut1(...)` 由 UT1 求 TT/TDB（离线 ΔT 年表，年份 1..3000）；
- `qizheng::local_time_to_utc(...)` / `utc_to_local_time(...)`：按显式
  时区/夏令时规则把本地民用时换算为 UTC 民用时（含重复/缺失消歧），
  不内置时区数据库；实现位于 tyme4cpp 1.4.0 的 `tyme::time`；见
  [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::IanaTimeZone::load(path)` / `utc_to_local(utc)` /
  `local_to_utc(local, options)`：解析调用方提供的 IANA TZif 文件并
  换算本地/UTC 民用时（`IanaTimeConversion`，偏移秒、夏令时标志）；
  重复/缺失沿用 `LocalTimeOptions`；不内置时区数据、不暴露 tyme 类型；
  实现位于 tyme4cpp 1.5.0 的 `tyme::time`；见
  [docs/WESTERN.md](docs/WESTERN.md) 与
  [ADR-0295](docs/adr/0295-qizheng-iana-tzif-time-zone-adapter.md)；
- `qizheng::earth_orientation(jd_ut1, jd_tt)`：返回格林尼治平/视恒星时与
  真黄赤交角；`qizheng::local_apparent_sidereal_time_deg(...)` 由东经求
  地方视恒星时；
- `qizheng::western::angles(...)` / `house_cusps(...)`：上升/中天与
  Placidus、整宫制、Porphyry、Equal、Alcabitius、Campanus、
  Regiomontanus、Koch、Equal(MC)、Morinus、Topocentric、Vehlow、Meridian、Pullen SD、Pullen SR、Sripati、Krusinski、Savard-A、Carter Poli-Equatorial、APC、Natural Gradient、Horizontal、Sunshine（Treindl）、Sunshine（Makransky）二十四种宫头；
  见 [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::gauquelin_sectors(last, obliquity, latitude)` /
  `gauquelin_sector_of(sectors, longitude)`：高奎林 36 扇区边界（扇区 1
  起于上升、10 起于中天、19 起于下降、28 起于天底，每象限 Placidus
  比例半日弧九分）与黄经归属（1..36）；不写入 `Chart`，见
  [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::gauquelin_sector_zone(sector)` /
  `gauquelin_sector_statistics(chart)`：高奎林扇区正区/中性区分类与
  盘级统计（十曜扇区归属、逐扇区计数、正区/中性区计数，共 10 颗）；
  不写入 `Chart`，见 [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::ChartRequest` / `Chart` / `build_chart(...)`：
  十曜视位置、速度/逆行、热带星座、主相位与可选次相位、宫头与落宫；
  `ChartOptions` 显式选择宫制与 `AspectOrbs`；见 [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::house_cusp_phased_aspects(chart, orbs)`：对十二宫头
  两两按 `AspectOrbs` 求入相/出相相位，宫头速度由地球定向与宫制重算
  （±0.001 天中心差分，恒星黄道减 ayanamsa 速度）；不写入 `Chart`，见
  [docs/WESTERN.md](docs/WESTERN.md)；
  应用视图 `WesternViewModel::house_cusp_phased_aspects` 与只读 LAP
  `state.house_cusp_phased_aspects`/`state.house_cusp_phased_aspects_list`
  见 [ADR-0454](docs/adr/0454-app-house-cusp-phased-aspect-view-lap-state.md)；
- `qizheng::western::phased_aspects(chart, options)`：按星体容许度
  （`Moiety` 默认、`Sum` 可选）求五大主相位及 `AspectApplication`
  入相/出相；不写入 `Chart`，见 [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::build_relocation_chart(provider, natal, new_location)`：
  保持本命请求的 TDB/UT1/TT 与 `ChartOptions`，仅更换地点重建重置盘；
  星体与相位不变，上升/中天、宫头与落宫按新地点重算；不修改本命盘；
  见 [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::part_of_fortune(chart)`：由已建西文盘求福点黄经；
  日生用上升＋月－日、夜生用上升＋日－月，日夜按太阳几何高度判定；见
  [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::hermetic_lots(chart)`：按昼夜公式求七个赫尔墨斯点，
  返回黄经、星座/度数与落宫；不写入 `Chart` 或相位，见
  [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::custom_lot(chart, formula)`：按三项公式与可选昼夜
  翻转求一个自定义阿拉伯点（操作数为 `ChartPoint` 或七赫尔墨斯点），
  返回昼夜判定、黄经、星座与落宫；不写入 `Chart`，见
  [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::chart_midpoints(chart)`：由已建西文盘求十曜、上升、
  中天两两组合的 66 对独立中点，返回较短弧中点、对点、星座/度数与
  落宫；不写入 `Chart` 或计算中点相位，见
  [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::chart_midpoints_extended(chart)`：由已建西文盘求
  十曜、上升、中天与七赫尔墨斯点共 19 锚点的 171 对扩展中点；需要
  `hermetic_lots` 的输入，不写入 `Chart` 或计算中点相位，见
  [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::midpoint_aspects(chart, options)`：求第三锚点对
  66 个独立中点的五个主相位；默认只检查 direct，`include_opposite`
  可显式追加 opposite 对点独立相位；默认容许度 1.5° 且可覆盖；不写入
  `Chart`，见 [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::midpoint_aspects_extended(chart, options)`：求
  19 个扩展锚点所成 171 个独立中点对第三锚点的五个主相位；复用
  `MidpointAspectOptions` 与 `MidpointPole`，需要 `hermetic_lots` 的
  输入，不写入 `Chart`，见 [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::midpoint_to_midpoint_aspects(chart, options)`：
  求 12 锚点 66 个独立中点之间两两的五主相位；默认容许度 1.5°，
  可排除共享组成锚点、可选 opposite 极点，不写入 `Chart`，见
  [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::midpoint_to_midpoint_aspects_extended(chart,
  options)`：求 19 个扩展锚点 171 个独立中点之间两两的五主相位；复用
  `MidpointToMidpointAspectOptions`（可选 opposite 极点），需要
  `hermetic_lots` 的输入，不写入 `Chart`，见
  [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::dial90(chart, options)`：求十二锚点的 90°盘位置、
  合/刑/冲接触与按焦点分组的中点树；默认容许度 1.0°，不写入 `Chart`，
  见 [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::dial90_extended(chart, options)`：求 19 个扩展锚点
  的 90°盘位置、合/刑/冲接触与按焦点分组的中点树；复用
  `Dial90Options`，需要 `hermetic_lots` 的输入，不写入 `Chart`，见
  [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::midpoint_dial(chart, dial, options)`：求十二锚点在
  45° 或 22.5° 折叠盘上的位置、数值精确角接触与按焦点分组的中点树；
  默认容许度 1.0°，不写入 `Chart`，见 [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::midpoint_dial_extended(chart, dial, options)`：求
  19 个扩展锚点在 45° 或 22.5° 折叠盘上的位置、数值精确角接触与按
  焦点分组的中点树；复用 `MidpointDialKind` 与 `MidpointDialOptions`，
  需要 `hermetic_lots` 的输入，不写入 `Chart`，见
  [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::astrocartography(chart, options)`：求十曜的中天/天底/
  上升/下降地理线；默认纬度上限 89°、步长 1°，MC/IC 解析、AC/DC 按
  极圈截断，返回 40 条线；不写入 `Chart`，见
  [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::astrocartography_proximities(chart, places,
  options)`：对调用方给出的地点坐标列表求每个地点到最近地理线的球面
  距离、最近点与所属线；不写入 `Chart`，见
  [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::astrocartography_time_windows(provider, location,
  start_jd_tdb, end_jd_tdb, options)`：求某地点上十曜到达四角的精确
  时刻与 `orb_deg` 时间窗（默认 1°、扫描步长 0.02 天）；需要
  `Qizheng::Ephemeris`，见 [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::project_map_point(location, projection, viewport)` 与
  `qizheng::project_map_path(path, projection, viewport)`：把经纬度点或
  折线映射到归一化地图坐标（等距圆柱或墨卡托），供 ACG 线或地点使用；
  见 [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::local_space_lines(chart, options)`：求十曜在出生地
  看到的方位角/高度，并沿方位角采样球面大圆；默认整圈 360°、步长 1°，
  可显式指定弧长与步长；不写入 `Chart`，见
  [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::parans(chart, options)`：求本命时刻十曜同时成角的
  角线交点；包含地平×子午与地平×地平事件，默认纬度上限 89°；不写入
  `Chart`，见 [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::paran_latitude_bands(chart, options)`：求与 GAST/
  经度无关的 Parans 纬度带（整条纬线）；返回星对、角型与纬度，不返回
  经度，默认纬度上限 89°；不写入 `Chart`，见
  [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::paran_latitude_proximities(chart, places, options)`：
  对调用方地点列表按纬度容差（默认 1°）筛选命中的 Parans 纬度带，返回
  每个地点的命中带、距离、最近点与带索引；不写入 `Chart`，见
  [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::auxiliary_points(chart)`：求宿命点、反宿命点、
  东升点与西降点；各点含黄经、星座/度数与落宫；不写入 `Chart`，见
  [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::ayanamsa_deg(jd_tt, system, kind)`：求 Fagan/Bradley、Lahiri、
  Krishnamurti 或 Raman 的平/真 ayanamsa；`sidereal_longitude_deg` 与
  `tropical_longitude_deg` 做双向黄经换算；不写入 `Chart`，见
  [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::ayanamsa_deg(jd_tt, anchor, kind)` 等锚点重载：以调用方
  `AyanamsaAnchor{jd_tt, ayanamsa_deg}` 为参考时刻的平 ayanamsa，用
  P03 传播并可选 IAU 2000B 章动；`sidereal_longitude_deg`/
  `tropical_longitude_deg` 另有锚点重载；不写入 `Chart`，见
  [docs/WESTERN.md](docs/WESTERN.md)；
  `SiderealOptions::anchor` 与 `sidereal_chart(chart, anchor, kind)`
  （`AnchoredSiderealChart`）已接入 `build_chart`，见
  [ADR-0451](docs/adr/0451-western-sidereal-anchor-chart-options.md)；
- `qizheng::western::sidereal_chart(chart, system, kind)`：将热带
  `Chart` 的星体、星座、速度、上升/中天与宫头转换为恒星黄经并返回
  `SiderealChart`；不修改传入 `Chart`，见 [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::spica_ayanamsa_deg(provider, jd_tdb)`：以固定恒星表
  Spica 的视黄经减 180° 定义动态 ayanamsa（Spica 恒星黄经恒为 180°）；
  `spica_sidereal_chart(provider, chart)` 返回 `SpicaSiderealChart`，按
  `sidereal_chart` 规则换算整盘；仅 `qizheng_ephemeris` 目标可用；应用视图
  `WesternSpicaSiderealChartViewModel` 与只读 LAP
  `state.spica_sidereal_chart`/`state.spica_sidereal_chart_list` 见
  [ADR-0443](docs/adr/0443-app-spica-sidereal-view-lap-state.md)；见
  [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::star_ayanamsa_deg(provider, star,
  sidereal_longitude_deg, jd_tdb)` 与 `star_sidereal_chart(provider, star,
  sidereal_longitude_deg, chart)`：以任意固定恒星的视黄经与指定恒星黄经
  定义动态 ayanamsa 并换算整盘，返回 `StarDefinedSiderealChart`；仅
  `qizheng_ephemeris` 目标可用，见 [docs/WESTERN.md](docs/WESTERN.md)；
  应用参数化视图 `WesternStarDefinedSiderealChartViewModel` 与
  `make_western_star_defined_sidereal_chart_view_model` 见
  [ADR-0449](docs/adr/0449-app-star-defined-sidereal-view.md)；
  启动参数 `--star-defined-ayanamsa STAR:DEG` 与只读 LAP
  `state.star_defined_sidereal_chart`/`state.star_defined_sidereal_chart_list`
  见 [ADR-0450](docs/adr/0450-app-star-defined-ayanamsa-option-lap-state.md)；
  应用自定义锚点视图 `WesternAnchoredSiderealChartViewModel`、启动参数
  `--ayanamsa-anchor JD:DEG` 与只读 LAP
  `state.anchored_sidereal_chart`/`state.anchored_sidereal_chart_list` 见
  [ADR-0452](docs/adr/0452-app-anchored-sidereal-view-lap-state.md)；
- `qizheng::western::ChartOptions::sidereal`（`SiderealOptions`）：
  `build_chart` 的恒星黄道输出选项（`enabled` 默认 false，`system`/
  `kind` 显式）；默认热带行为不变，见 [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::solar_proximities(chart, options)`：按最短黄经角距
  求九曜的日核/焦伤/光束下/无状态；默认阈值 17′/8°30′/17°；不写入
  `Chart`，见 [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::void_of_course_moon(chart, options)`：求月亮离开
  当前星座前是否仍有托勒密入相；范围可选传统/现代，口径可选精确成相、
  Lilly 容许度、8.5° 分离容许度或 Lilly 半容许度（moiety）；
  `options.lilly_body_orbs_deg` 可覆写 `LillyMoiety` 的逐星容许度（默认
  Lilly 表）；不写入 `Chart`，见 [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::planetary_joys(chart)`：求七古典行星的传统喜乐宫
  与实际落宫；`planetary_joy_house` 返回对应宫号；
- `qizheng::western::planetary_sects(chart)`：求本命昼夜宗派与七曜
  入宗/出宗/共状态；不写入 `Chart`，见
  [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::planetary_hayz(chart)`：求七古典行星的 halb 与
  hayz 状态、行星自身性别、所在星座与几何高度；不写入 `Chart`，见
  [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::planetary_phases(chart)` /
  `planetary_phase_at(...)`：求水、金、火、木、土相对太阳的黄经相位
  （东出/西入/未定）；不写入 `Chart`，见
  [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::accidental_dignities(chart, options)`：求七古典
  行星的偶然尊贵分项与总分（宫位、顺逆、快慢、太阳距离、月盈亏、
  东出/西入极性，以及吉/凶星部分相成相与火土夹宫）；不写入 `Chart`，
  见 [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::dignity_totals(chart, options)`：求必然尊贵、
  同类型庙/旺互容与偶然尊贵的合计（三项分解 + 总分）；不写入 `Chart`，
  见 [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::accidental_dignities_with_ephemeris(provider, chart, node_model, options)`：在基础偶然尊贵上追加月球交点与 Regulus/Spica/Algol 合相项（星历层）；不修改 `Chart`，见 [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::dignity_totals_with_ephemeris(provider, chart, node_model, options)`：求必然、互容与含节点/固定恒星的星历偶然尊贵合计（星历层）；不修改 `Chart`，见 [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::almuten_of_degree(chart, longitude_deg, options)`：求任意
  黄经处的宫神星；`midheaven_almuten(chart, options)` 与
  `house_almutens(chart, options)` 分别求中天与十二宫宫头的宫神星；
  不写入 `Chart`，见 [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::primary_directions(chart, options)`：求十曜至中天/
  天底/上升/下降的直接/逆向主限弧与符号 TDB 日期；`options.frame` 默认
  `InMundo`（实际视黄纬），`InZodiaco` 为黄道投影（黄纬视为 0）；默认
  1°/年（Ptolemy 键），不写入 `Chart`，见
  [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::primary_directions_between_bodies(chart, options)`：
  求十曜两两之间的 Placidus 比例半日弧主限（90 个有序对），返回正/逆
  弧与符号 TDB 日期；`options.frame` 支持 `InMundo`/`InZodiaco`；不写入
  `Chart`，见 [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::primary_directions_zodiacal_parallels(chart,
  options)`：求十曜两两之间的黄道平行/反平行主限（等赤纬黄道点）；
  复用 `PrimaryDirectionOptions`，返回源星、类型、目标黄经/赤纬与正逆
  弧；不写入 `Chart`，见 [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::primary_directions_to_house_cusps(chart, options)`：
  求十曜至十二宫头的主限（固定 120 条）；四角宫头沿用
  `primary_directions`，其余八个宫头按 Placidus 比例半日弧；不写入
  `Chart`，见 [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::primary_directions_rapt_parallels(chart, options)`：
  求十曜两两之间的 Placidian rapt parallel 主限（90 个有序对），返回
  被推动星/参照星与直接/逆向弧；不写入 `Chart`，见
  [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::primary_directions_mundane_parallels(chart, options)`：
  求十曜两两之间的 Placidian mundane parallel 主限（单动点，90 个有序
  对），返回被推动星/参照星与直接/逆向弧；不写入 `Chart`，见
  [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::primary_directions_mundane_contra_parallels(chart, options)`：
  求十曜两两之间的 Placidian mundane contra-parallel 主限（同子午圈侧、
  相反地平线侧等 MD/SA，90 个有序对），返回被推动星/参照星与直接/逆向
  弧；不写入 `Chart`，见 [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::primary_directions_to_hermetic_lots(chart, options)`：
  求十曜至七赫尔墨斯点的主限（固定 70 条，方向点黄纬视为 0）；不写入
  `Chart`，见 [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::primary_directions_to_auxiliary_points(chart, options)`：
  求十曜至宿命点/反宿命点/东升点/西降点的主限（固定 40 条，方向点
  黄纬视为 0）；不写入 `Chart`，见 [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::primary_directions_to_antiscia(chart, options)`：
  求十曜至十曜映点/对映点的主限（固定 200 条，方向点黄纬视为 0，含星体
  到自身映点/对映点）；不写入 `Chart`，见 [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::primary_directions_to_house_cusp_antiscia(chart, options)`：
  求十曜至十二宫头映点/对映点的主限（固定 240 条，方向点黄纬视为 0）；
  不写入 `Chart`，见 [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::primary_directions_to_lunar_points(provider, chart,
  node_model, options)`：
  求十曜至北/南交点、平/真莉莉丝、平/真近地点的主限（固定 60 条，
  方向点黄纬视为 0，需星历目标）；不写入 `Chart`，见
  [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::primary_directions_to_fixed_stars(provider, chart,
  options, star_options)`（`western_stars.hpp`，星历目标）：
  求十曜至六十固定恒星的主限（最多 600 条；不能升落的恒星跳过；`InMundo`
  用恒星黄经与黄纬、`InZodiaco` 只用黄经）；不写入 `Chart`，见
  [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::primary_directions_to_midpoints(chart, options)`：
  求十曜至本命 66 对中点（含 direct/opposite 对点，固定 1320 条）的
  主限；不写入 `Chart`，见 [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::primary_directions_to_extended_midpoints(chart, options)`：
  求十曜至含七赫尔墨斯点的扩展中点（19 锚点 171 对，含 direct/opposite
  对点，固定 3420 条）的主限；不写入 `Chart`，见 [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::aspect_patterns(chart, options)`：由本命十曜黄经
  检测大三角、T 三角、大十字、Yod、风筝、神秘矩形、同星座星群、摇篮、
  大六合、六合链、小三角、楔形、回旋镖 Yod、雷神之锤、大五分相（可选，
  `quintile_orb_deg` 默认空不检测）、五分相三角与七分相三角（可选，
  `biquintile_orb_deg`、`septile_orb_deg` 默认空不检测）及 Huber 格局族
  （可选，`include_huber_patterns` 默认 false，10 类）；各相位容许度
  独立可覆盖；不写入
  `Chart`，见 [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::aspect_patterns_with_angles(chart, options)`：把上升
  与中天加入十曜（12 点）做角点参与的相位格局，返回 `ChartPoint` 标识
  的 `AspectPatternWithAnglesSet`；不写入 `Chart`，见
  [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::aspect_patterns_with_lunar_points(provider, chart,
  node_model, options)`：把六个月球虚点加入十曜（16 点）做虚点参与的
  相位格局，返回 `AspectPatternMember` 标识的
  `AspectPatternWithLunarPointsSet`；不写入 `Chart`，见
  [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::aspect_patterns_with_house_cusps(chart, options)`：
  把十二宫头加入十曜（22 点）做宫头参与的相位格局，返回
  `AspectPatternHouseMember` 标识的 `AspectPatternWithHouseCuspsSet`；
  不写入 `Chart`，见 [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::aspect_patterns_with_hermetic_lots(chart, options)`：
  把七赫尔墨斯点加入十曜（17 点）做七赫尔墨斯点参与的相位格局，返回
  `AspectPatternLotMember` 标识的 `AspectPatternWithHermeticLotsSet`；
  继承 `hermetic_lots` 前提，不写入 `Chart`，见
  [docs/WESTERN.md](docs/WESTERN.md)；
  应用视图 `WesternViewModel::hermetic_lot_aspect_patterns` 与只读 LAP
  `state.hermetic_lot_aspect_patterns` 见
  [ADR-0445](docs/adr/0445-app-hermetic-lot-aspect-pattern-view-lap-state.md)；
- `qizheng::western::aspect_patterns_with_auxiliary_points(chart, options)`：
  把四辅助点加入十曜（14 点）做辅助点参与的相位格局，返回
  `AspectPatternAuxiliaryPointMember` 标识的
  `AspectPatternWithAuxiliaryPointsSet`；继承 `auxiliary_points` 前提，不
  写入 `Chart`，见 [docs/WESTERN.md](docs/WESTERN.md)；
  应用视图 `WesternViewModel::auxiliary_point_aspect_patterns` 与只读 LAP
  `state.auxiliary_point_aspect_patterns` 见
  [ADR-0447](docs/adr/0447-app-auxiliary-point-aspect-pattern-view-lap-state.md)；
- `qizheng/planetary_hours.hpp`（`qizheng_ephemeris` 目标）：
  `qizheng::western::solar_day_times(provider, target_jd_tdb, location, options)`
  求目标太阳日的日出、日落、下一次日出与太阳上中天；
  `qizheng::western::planetary_hours(provider, target_jd_tdb, location,
  day_weekday, options)` 求 24 行星时与当前时；仅链接
  `Qizheng::Core` 时不可用，见 [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::lunar_phase_times(provider, start_jd_tdb, end_jd_tdb)`：
  在 `[start, end]` 内求新月、上弦、满月、下弦时刻，返回按时间排序的
  `LunarPhaseEvent`；位于核心库，见 [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng/planetary_hours.hpp`（`qizheng_ephemeris` 目标）：
  `qizheng::western::rise_set_events(provider, body, start_jd_tdb,
  end_jd_tdb, location, options)` 在窗口内求升起、落下、上中天与下中天；
  默认阈值随太阳/月球/其他星体区分且可覆盖；仅链接 `Qizheng::Core` 时
  不可用，见 [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::firdaria_periods(chart, options)`：求法达主周期和
  子周期表；默认七等分，`subperiod_method` 可显式选用 AB 九位加权比例
  子周期；`include_node_subperiods` 默认 false，为 true 时经典法把节点
  主周期分成七个等长子周期（从火星起），AB 法把节点主周期按九位参与者
  比例分成九个子周期；`max_level` 默认 2，可设 1（只主周期）、3（再加
  第三层 children）、4（再加第四层 children）、5（再加第五层 children）
  或 6（再加第六层 children），每层沿用 Equal 七等分 / AB 九位比例；
  `firdaria_at(chart, target_jd_tdb, options)` 求目标 TDB 所在主/子周期，
  `max_level=3` 时同时返回 `subsubperiod`、`max_level=4` 时同时返回
  `subsubsubperiod`，`max_level=5/6` 时把第五、六层匹配子周期依次放入
  `deeper_subperiods`；不写入 `Chart`，见
  [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::profection_at(chart, target_jd_tdb, options)`：
  求目标时刻的年度、月度、日度与时度小限，返回星座、守护星、宫序与起止
  TDB；`ProfectionOptions::division` 可选默认十二等分或十三等分月/日/时；
  不写入 `Chart`，见 [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::fixed_month_profection_at(chart, target_jd_tdb, options)`：
  求固定月长（默认 28 天）连续小限的月主星座、守护星、宫序与起止
  TDB；不使用年界；不写入 `Chart`，见 [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::fixed_day_profection_at(chart, target_jd_tdb, options)`：
  求固定日长（默认一日一宫）连续小限的日主星座、守护星、宫序与起止
  TDB；不使用年界；不写入 `Chart`，见 [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::solar_profection_at(provider, chart, target_jd_tdb,
  options)`：太阳返照年小限，月制由 `month_division` 选择（默认太阳
  30° 推进，另可选实际返照年等分十二/十三月）；年界/月界随真实太阳，
  需要 provider；不写入 `Chart`，见 [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::medieval_profection_at(chart, target_jd_tdb, options)`：
  求连续度数小限，返回完整起点的累计位移、推进黄经/星座，以及按完成
  整年处整宫星座给出的年主；不写入 `Chart`，见
  [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::medieval_profection_aspects(chart, options)`：按
  连续度数小限的 30°/年推进解析求与七古典行星五主相位的精确相位年龄
  与时刻；不写入 `Chart`，见 [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::medieval_profection_points(chart, target_jd_tdb,
  options)`：把同一连续度数位移应用到本命十曜、上升与中天，返回按
  `ChartPoint` 序的 12 个旋转点；不旋转宫头或其他虚点，不写入 `Chart`，
  见 [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::medieval_profection_angle_aspects(chart, options)`：
  求连续度数小限推进点与本命上升/中天的精确相位年龄与时刻；不要求
  七古典行星，不写入 `Chart`，见 [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::medieval_profection_lot_aspects(chart, options)`：
  求连续度数小限推进点与本命福点/精神点的精确相位年龄与时刻；需要
  太阳/月亮与地点/地球定向，不写入 `Chart`，见
  [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::medieval_profection_hermetic_lot_aspects(chart,
  options)`：求连续度数小限推进点与本命七赫尔墨斯点的精确相位年龄与
  时刻；需要七古典行星、上升与宫头，不写入 `Chart`，见
  [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::zodiacal_releasing(start_jd_tdb,
  start_longitude_deg, span_years, options)`：从显式起运时刻/黄经求
  L1..L4 黄道释放周期，含各层 LB，默认到 L2；`options.loosing_bond`
  可选默认的对宫（`Opposite`）或向三角宫位（`Trine`，父星座起第四宫），
  结果回显；不读取 `Chart`，见
  [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::zodiacal_releasing_from_chart(chart, lot,
  span_years, options)`：由本命时刻与福点/精神点自动起运；福点与精神点
  同星座且从精神点起运时，生效起点前移 30°；每个周期以福点为锚点标记
  `is_angular`（1/4/7/10）、`is_peak`（第十宫）、`is_major`（1/10）、
  `is_moderate`（7）与 `is_minor`（4）；另有
  `zodiacal_releasing_from_chart_longitude(chart, start_longitude_deg,
  span_years, options)` 供任意显式黄经起运；见
  [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::decennials(chart, span_years, options)`：由本命盘
  求 L1..L4 希腊十年周期（默认 L2），含起算主星（`options.start_rule`
  可选宗派光体、另一光体、上升之后行星、上升主星、受克改用另一光体，或
  `options.first_ruler` 显式指定）的七曜序列、129 个月主周期与按小年比例
  的 L3/L4（`options.subdivision` 可选按小年比例（默认）或重复 129 天
  周期）；受克判据由 `options.affliction`（`DecennialsAfflictionOptions`）
  配置，结果 `sect_light_afflicted` 与 `subdivision` 回显；不写入
  `Chart`，见 [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::classical_dignities(chart, options)`：求七古典
  行星的庙、旺、三分、界、十度与陷、弱；`DignityOptions` 显式选择三分
  与界体系；不写入 `Chart`，见 [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::receptions(chart, options)`：求七古典行星之间的
  有向接纳与互惠接纳；默认按五类尊贵，可由 `ReceptionOptions` 显式
  要求相位并配置 `AspectOrbs`；不写入 `Chart`，见
  [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::dispositor_chains(chart)`：由七古典行星黄经按
  传统庙主求定位星链；自庙终点为 `FinalDispositor`，闭环（含庙主
  互容）为 `TerminalCycle`；汇总 `final_dispositors` 与 `cycles`；
  不写入 `Chart`，见 [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::translations_of_light(chart, orbs)` /
  `collections_of_light(chart, orbs)`：七古典行星按迦勒底轻重序与当前
  黄经速度求传递/收集光线；不写入 `Chart`，见
  [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::besiegements(chart, options)`：以火星、土星为凶星，
  目标位于二者黄经两侧且各自在 `BesiegementOptions::orb_deg` 内（默认
  12°）时求夹宫；只读取七曜黄经；不写入 `Chart`，见
  [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::ray_besiegements(chart, options)`：按 Sahl 口径求
  光线围攻；目标从一颗凶星以合/刑/冲分离并向另一颗以合/刑/冲入相，
  两边均须在当前容许度内；只读取七古典黄经与速度；不写入 `Chart`，见
  [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::benefic_besiegements(chart, options)`：以金星、木星
  为夹持星求吉星身体围合（不评分）；只读取七古典黄经；不写入 `Chart`，
  见 [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::al_biruni_besiegements(chart, options)`：按 al-Biruni
  §500 公开转述求星座层面身体围困（同星座黄经居中或前后相邻星座，
  夹持星对可选火/土或金/木，不评分）；只读取七古典黄经；不写入
  `Chart`，见 [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::al_biruni_ray_besiegements(chart, options)`：按
  al-Biruni §500 公开转述求光线围困（前方与后方各一颗夹持星以同一
  六合或刑成相）；只读取七古典黄经；不写入 `Chart`，见
  [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::enclosure_interventions(chart, options)`：按
  Porphyry 传统求围困干预光线（五主要相位落点进入目标两侧默认 7°
  区间）；只读取七古典黄经；不写入 `Chart`，见
  [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::containments(chart)`：按 Porphyry/Antiochus 传统
  求整宫层面的遏制（单颗包围星向目标星座两侧发两条光线）；只读取七
  古典黄经；不写入 `Chart`，见 [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::unmitigated_besiegements(chart, options)`：把身体
  围困与第三星干预组合，返回未被干预的身体围困（围攻虐待）；只读取七
  古典黄经；不写入 `Chart`，见 [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::fixed_star_catalog()` /
  `fixed_star_position(provider, star, jd_tdb, options)` /
  `fixed_star_contacts(provider, chart, options)`：60 颗 BSC5 固定恒星
  目录、名称与 Bayer 缩写、日期视位置（含太阳引力偏折，可关闭）与
  十曜/上升/中天黄经合相接触；需要链接 `Qizheng::Ephemeris`；见
  [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::fixed_star_aspects(provider, chart, options)`：
  固定恒星与十曜/上升/中天的黄经相位（默认主相位，含合相；每对取
  最佳启用相位）；需要链接 `Qizheng::Ephemeris`；见
  [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::fixed_star_phased_aspects(provider, chart, options)`：
  60 颗固定恒星与十曜的入相/出相相位（`AspectOrbs` 匹配，±0.5 天
  中心差分恒星速度）；需要链接 `Qizheng::Ephemeris`；见
  [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::fixed_star_angle_phased_aspects(provider, chart, options)`：
  60 颗固定恒星与上升点/中天的入相/出相相位（`AspectOrbs` 匹配；
  角点速度由 ±0.001 天重算地球定向与角度得到）；需要链接
  `Qizheng::Ephemeris`；见 [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::fixed_star_cusp_phased_aspects(provider, chart, options)`：
  60 颗固定恒星与十二宫宫头的入相/出相相位（`AspectOrbs` 匹配；
  宫头速度由 ±0.001 天重算地球定向与 `house_cusps` 得到）；需要链接
  `Qizheng::Ephemeris`；见 [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::fixed_star_pair_phased_aspects(provider, jd_tdb, options)`：
  60 颗固定恒星两两的入相/出相相位（`AspectOrbs` 匹配，±0.5 天中心
  差分恒星速度）；需要链接 `Qizheng::Ephemeris`；见
  [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::fixed_star_pair_aspects(provider, jd_tdb, options)`：
  60 颗固定恒星两两之间的最佳黄经相位（默认主相位，含合相；
  `first < second`）；不需要 `Chart`；需要链接 `Qizheng::Ephemeris`；
  见 [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::fixed_star_declination_aspects(provider, chart,
  options)`：固定恒星与十曜/上升/中天的赤纬平行/反平行（默认 1.2°
  容许度，同号/异号判定，每对至多一条）；需要链接 `Qizheng::Ephemeris`；
  见 [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::fixed_star_pair_declination_aspects(provider, jd_tdb,
  options)`：60 颗固定恒星两两之间的赤纬平行/反平行（默认 1.2° 容许度，
  同号/异号判定，每对至多一条）；不需要 `Chart`；需要链接
  `Qizheng::Ephemeris`；见 [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::fixed_star_latitude_aspects(provider, chart, options)`
  与 `fixed_star_pair_latitude_aspects(provider, jd_tdb, options)`：固定
  恒星与本命锚点、恒星之间的黄纬平行/反平行（默认 1.2° 容许度，同号/
  异号判定，每对至多一条）；后者不需要 `Chart`；需要链接
  `Qizheng::Ephemeris`；见 [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::fixed_star_rise_set_events(provider, star,
  start_jd_tdb, end_jd_tdb, location, options)`：60 颗固定恒星的每日
  升起/落下/上中天/下中天；默认 -0.5667° 阈值，恒星视为无穷远，不含
  偕日升落；需要链接 `Qizheng::Ephemeris`；见
  [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::heliacal_events(provider, star, start_jd_tdb,
  end_jd_tdb, location, options)`：固定恒星的偕日升/偕日没（显式太阳
  高度与时角判据、可见性转变）；窗口 ≤366 天；需要链接
  `Qizheng::Ephemeris`；见 [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::heliacal_conjunctions(provider, star, start_jd_tdb,
  end_jd_tdb)`：固定恒星的偕日合（恒星与太阳视黄经相等，二分求零点）；
  窗口 ≤366 天；需要链接 `Qizheng::Ephemeris`；见
  [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::build_draconic_chart(provider, natal, node_model)`：
  由本命盘与真/平北交点构建龙首盘（整体平移十曜、上升/中天与十二
  宫头，保留相位/落宫）；`build_harmonic_chart(chart, harmonic,
  options)`：变换十曜/上升/中天十二锚点并重算相位；不写入本命盘，
  见 [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::special_degree_at(longitude_deg)` /
  `special_degree_positions(chart)`：按 Lilly 古典度表求陷度（deep/
  pitted）、慢病（lame/deficient/Azimene）与增福（increasing fortune）
  三类特殊度数；黄经版按 0-based 度序号返回，盘版返回十曜、上升、
  中天的 12 个锚点；不写入 `Chart`，见 [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::dignity_scores(chart, options)`：按 Lilly 权重求
  七古典行星在各自位置的尊贵评分；`prenatal_syzygy(provider, jd_tdb)`
  查找出生前最近一次合/冲；`almuten_figuris(provider, chart, options)`
  求太阳、月亮、上升、福点、朔望五处宫神星；不写入 `Chart`，见
  [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::antiscion_positions(chart)` /
  `antiscion_contacts(chart, options)`：求十二锚点的映点/对映点位置
  与直接接触；
- `qizheng::western::house_cusp_antiscia(chart)`：求十二宫头的映点/
  对映点（含源/反射黄经、星座与落宫）；不写入 `Chart`，见
  [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::antiscion_aspects(chart, options)`：求十二锚点对
  彼此映点/对映点的最佳已启用相位（默认主相位，次相位可显式启用）；
  不写入 `Chart`，见 [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::house_cusp_antiscion_aspects(chart, options)`：求
  十二锚点对十二宫头映点/对映点的最佳已启用相位（默认主相位，次相位
  可显式启用）；不写入 `Chart`，见 [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::house_cusp_declinations(chart)` /
  `house_cusp_declination_aspects(chart, options)`：十二宫头赤纬与宫头对
  十二锚点的赤纬平行/反平行（默认 1.2°）；不写入 `Chart`，见
  [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::apparent_solar_time(...)` /
  `apparent_solar_time(chart)`：本地真太阳时（视太阳地方时角与
  `(12 + H/15) mod 24` 小时）；恒星黄道盘拒绝；不写入 `Chart`，见
  [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::mean_solar_time(...)` /
  `mean_solar_time(chart)`：本地平太阳时（UT1 当日时刻 + 东经/15°，
  模 24 小时）；
- `qizheng::western::equation_of_time(...)` /
  `equation_of_time(chart)`：均时差（真太阳时 − 平太阳时，hours/degrees/
  minutes）；不写入 `Chart`，见 [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::declination_positions(chart)` /
  `declination_aspects(chart, options)`：求十二锚点的赤纬与
  平行/反平行；不写入 `Chart`，见 [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::lunar_point_positions(provider, jd_tdb, houses,
  node_model)`：显式选择真/平交点，返回北/南交点、平/真莉莉丝与平/真
  近地点的黄经、速度/逆行、星座与落宫；不写入 `Chart` 或相位，见
  [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::build_transit_chart(...)` / `TransitChart`：在已建
  本命盘上叠加流年十曜、本命落宫与流年→本命主要相位；`TransitOptions`
  显式提供流年相位容许度；见 [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::find_transit_aspects(...)` / `TransitAspectEvent`：
  搜索单个流年星体与本命十曜在日期范围内的精确主要相位时刻（含逆行
  多次过境、起止边界）；`TransitSearchOptions` 显式给出采样步长与事件
  上限；见 [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::secondary_progression_moment(...)`：把目标 TDB 按
  `days_per_year`/`year_days` 映射为次限推运 TDB（默认 1 天 = 1 回归年）；
  默认拒绝目标早于本命，`allow_converse=true` 时支持逆向；不生成星盘；
  见 [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::tertiary_progression_moment(...)`：把目标 TDB 按
  `days_per_month`/`month_days` 映射为三限推运 T I TDB（默认 1 天 =
  1 回归月 27.321582 天）；默认拒绝目标早于本命，`allow_converse=true` 时
  支持逆向；不生成星盘；见 [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::tertiary_ii_progression_moment(...)`：把目标 TDB 按
  `month_days`/`year_days` 映射为 T II/minor TDB（默认 1 朔望月 =
  1 回归年）；默认拒绝目标早于本命，`allow_converse=true` 时支持逆向；
  不生成星盘；见 [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::find_tertiary_progression_aspects(...)` /
  `TertiaryProgressionAspectEvent`：在目标日期范围内搜索单个三限推运
  星体对本命十曜的精确相位，按 T I 时间键反算目标日期与年龄月数；支持
  自定义月长/推进率与逆向；见 [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::find_tertiary_ii_progression_aspects(...)` /
  `TertiaryIIProgressionAspectEvent`：在目标日期范围内搜索单个
  T II/minor 推运星体对本命十曜的精确相位，按 T II 时间键反算目标日期
  与年龄年数；支持自定义月长/年长与逆向；见 [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::build_secondary_progression_chart(...)` /
  `build_tertiary_progression_chart(...)` /
  `build_tertiary_ii_progression_chart(...)`：由本命盘与目标 TDB 构建推进
  时刻的完整星盘（`SecondaryProgressionChart`/`TertiaryProgressionChart`/
  `TertiaryIIProgressionChart`），
  零岁沿用本命 UT1/TT，其余由推进 TDB 反算 UT1/TT，并保留本命地点与
  `ChartOptions`；需要链接 `Qizheng::Ephemeris`，见
  [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::find_progression_aspects(...)` /
  `ProgressionAspectEvent`：在目标日期范围内搜索单个推运星体对本命十曜
  的精确主要相位，按次限时间键反算目标日期与年龄；支持自定义推进率与
  逆向，应用层推运搜索面板已接入；见 [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::find_solar_arc_aspects(...)` /
  `SolarArcAspectEvent`：在目标日期范围内搜索单个太阳弧方向星体对本命
  十曜的精确主要相位，返回目标/推进时刻、年龄、太阳弧与方向黄经；目标
  不得早于本命，应用层太阳弧搜索面板已接入；见 [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::build_solar_arc_chart(...)` / `SolarArcChart`：
  按次限压缩率求推进太阳与本命太阳之差（太阳弧），方向十曜统一前进该弧
  并按本命宫头落宫，列出方向→本命主要相位；不生成方向自身角度/宫位；
  见 [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::build_relationship_chart(...)` / `RelationshipChart`：
  由两张已建本命盘求双方互落对方宫位与 base→partner 跨盘主要相位；
  `RelationshipOptions` 显式提供关系盘相位容许度；见
  [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::build_composite_chart(...)` / `CompositeChart`：
  由两张已建本命盘合成星体/宫头中点与合成盘内主要相位；
  `CompositeOptions` 显式提供组合盘相位容许度；见
  [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::build_davison_chart(provider, first, second, options)`：
  由两侧显式 UT1 与地点取时间中点、纬度算术平均与经度较短弧中点，
  按 `DavisonOptions::chart_options` 重建真实戴维森星盘；需链接
  `Qizheng::Ephemeris` 或 `Qizheng::Full`；见
  [docs/WESTERN.md](docs/WESTERN.md)；
- `qizheng::western::build_marks_chart(provider, natal, relationship, options)`：
  由一方本命与戴维森关系盘的请求 UT1/地点再做戴维森中点，得到该方
  马盘；两方各调用一次；需链接 `Qizheng::Ephemeris` 或
  `Qizheng::Full`；见 [docs/WESTERN.md](docs/WESTERN.md)；

- `qizheng::locate_mansion(...)` / `qizheng::mansion_start_longitudes_deg(...)`：
  授时历黄道宿度定位与宿度边界；`MansionOptions`/`MansionScheme` 显式选择宿制；
- `qizheng::mansion_star_position(...)`：距星真赤道位置（标准今距星或
  授时历觜、参异说）；
- `qizheng::modern_mansion_start_longitudes_deg(jd_tdb)` /
  `qizheng::locate_modern_mansion(apparent_ecliptic_longitude_deg,
  jd_tdb)`：现代 360° 宿度（标准今距星日期真黄道视黄经定界；需
  `Qizheng::Ephemeris`）；见 [docs/MANSIONS.md](docs/MANSIONS.md)；
- `qizheng::palace_of_longitude(...)` / `palace_start_longitudes_deg(...)`：
  十二宫过宫与宫界；`EarthlyBranch` 表示十二地支宫支；
- `qizheng::life_palace(...)` / `life_degree(...)` / `life_point(...)`：
  命宫与命度（量天尺）；时支由调用方显式输入；
- `qizheng::self_palace(...)` / `self_point(...)`：身宫与身度；
  `SelfPalaceModel` 显式选择太阴为身（默认）或生时逆酉；
  身度取太阴的授时历宿度；
- `qizheng::life_self_summary(chart)` / `PalaceDegree` /
  `LifeSelfSummary`：汇总命宫与身宫的宫支、宫支阴阳、宫主
  （命主/身主）、命度/身度与度主；`branch_yin_yang` 给出宫支阴阳；
  只读 `Chart`，见 [docs/LIFE.md](docs/LIFE.md)；
  应用视图字段 `ChartViewModel::life_self_*` 与只读 LAP
  `state.life_self`/`state.life_self_list` 见 [ADR-0439](docs/adr/0439-app-life-self-view-lap-state.md)；
- `qizheng::house_name(...)` / `house_of(...)` / `branch_of_house(...)`：
  十二人事宫名称与由命宫起宫位；规则见 [docs/HOUSES.md](docs/HOUSES.md)；
- `qizheng::branch_ruler(branch)`：十二宫支主星（宫主）查表，如子/丑为土、
  寅/亥为木、卯/戌为火、辰/酉为金、巳/申为水、午为日、未为月；见
  [docs/CHART.md](docs/CHART.md)；
- `qizheng::mansion_ruler(mansion)`：二十八宿度主查表（角木、亢金、房日、
  心月等）；见 [docs/CHART.md](docs/CHART.md)；
- `qizheng::branch_trigram(branch)`：十二宫支所属后天八卦卦名（坎、艮、
  震、巽、离、坤、兑、乾）；见 [docs/LIFE.md](docs/LIFE.md)；
- `qizheng::dignity_set(...)` / `dignity_name(...)`：两参数返回六种
  庙旺宫支表状态集合与名称（垣/庙/旺/乐/喜/怒）；带 `Mansion` 的三参数
  重载另按宿度主是否等于本星加入“殿”；见 [docs/DIGNITY.md](docs/DIGNITY.md)；
  `DignitySet` 保留全部匹配状态，不设优先级；字段见
  `ChartBodyPosition::dignities`；应用字段 `ChartViewModel::dian_*` 与
  只读 LAP `state.dian`/`state.dian_list` 见
  [ADR-0441](docs/adr/0441-app-dian-dignity-view-lap-state.md)；
- `qizheng::helper_set(...)` / `helper_name(...)`：恩、难星曜集合与关系名称；
  四余随正曜继承，原表未列的恩/难组合为空；数据没有用/仇行；
- `qizheng::life_palace_wuxing_relations(...)` / `WuXingRelationSet`
  与 `WuXingRelation`：按公开命宫口径从五行生克推导恩、用、仇、难星曜
  集合（普通十宫按生克，午、未按太阳、太阴专表）；`wuxing_generates` /
  `wuxing_overcomes` 给出五行相生/相克，`chart_body_wuxing` 与
  `life_palace_wuxing` 给出星曜/命宫五行；不回填现有恩难表；应用字段
  `ChartViewModel::wuxing_*` 与只读 LAP `state.wuxing_relations`/
  `state.wuxing_relations_list` 见 [ADR-0440](docs/adr/0440-app-wuxing-relations-view-lap-state.md)；
  见 [docs/WUXING.md](docs/WUXING.md)；
- `qizheng::nayin_element(...)` / `sixty_cycle_index(...)`：年柱纳音五行与
  六十甲子序号；`HeavenlyStem`、`WuXing` 提供天干与五行类型；
- `qizheng::four_pillars(...)` / `pillar_name(...)`：由不带时区的
  地方民用时推算四柱与节气月支，`LateZiRule` 显式选择晚子时口径；
  见 [docs/SIZHU.md](docs/SIZHU.md)；
- `qizheng::huayao(...)`：按年干、年支、节气月支与命宫支返回 18 个年干
  化曜、24 张表与 4 条规则；多星值保留为 `ChartBodySet`；
- `qizheng::shensha(...)`：按年柱、节气月支与时支返回 99 张神煞表的类型化
  取值与落宫，以及十二长生、隔角、四煞宫度、干神起止宿度、空亡、孤虚；
  卦气不在该结果中；
- `qizheng::star_patterns(chart[, context])` / `star_pattern_nature_name(...)`：
  返回命盘命中的当前 144 条命名星格与 244 个参数化展开
  （标准名、判定摘要与吉/忌/未分）；判断星曜宫支、明确宿度、命/身宫
  与人事宫，月支/昼夜/时支条件由 `StarPatternContext` 显式传入；不含强弱/权重
  或未分类推断；应用通过视图模型显示摘要（见
  ADR-0053 与 ADR-0075）；见
  [docs/STAR_PATTERNS.md](docs/STAR_PATTERNS.md)；
- `qizheng::guaqi(...)`：按年干、昼/夜生与太阳/太阴宫计算卦气，返回起点
  卦宫、逆数步数、推到天干与最终禄宫；
- `qizheng::limit_start(...)` / `limit_years()` / `limit_ranges(...)` /
  `small_limit_palace(...)`：大限起岁、命宫以后十一段年数、含命宫的
  十二段虚岁区间与按虚岁查小限宫支；`Chart::limit` 保存起岁；宫界量法、
  虚岁区间、小限口径与边界见
  [docs/LIMITS.md](docs/LIMITS.md)；
- `qizheng::ziqi_position(...)`：紫气的授时历宿度尺位置、宿度与十二宫宫支；
  输入为 UT1 儒略日；
- `qizheng::build_chart(...)`：由 `EphemerisProvider`、TDB/UT1 儒略日与时支
  生成最小排盘；`Chart` 包含十一曜宿度/宫支/人事宫/庙旺、命宫/命度与
  身宫/身度、大限起岁，`JiduModel`（真/平交点或月远地点）与
  `swap_luohou_jidu`（罗睺/计都互换）、`YuebeiModel`（月孛平/真远地点）、
  `SelfPalaceModel` 显式选择四余口径与身宫法；
- `qizheng::geocentric_state(...)`：由质心状态减去地球状态得到地心状态。

当前 `de440s` 读取器的口径：水星、金星、地球、月亮使用行星中心段，
火星及外行星使用质心段；外行星中心修正是后续工作。

星历接口仍以 TDB 儒略日输入；民用时通过 `qizheng/time.hpp` 转换。
UTC→UT1 现由 ΔT 年表模型提供，IERS EOP/DUT1 仍未实现；视位置归算当前
不含 Topocentric 修正。细节与精度边界见
[docs/ASTRONOMY.md](docs/ASTRONOMY.md)。

## 数据与许可

- 本仓库代码：MIT，见 [LICENSE](LICENSE)；
- JPL DE440/DE441 星历数据：公开星历数据，不提交进 Git，引入时记录来源；
- ERFA：BSD-3-Clause（用于标准天文归算时保留声明）；
- tyme4cpp：MIT（内部历法/纳音、章动与时间尺度（含 GoodStar ΔT 年表）依赖，
  公共头不暴露其类型；安装包通过 CMake 引入，见构建说明；1.3.0 起提供
  `tyme::time`）；
- libliui：MIT（应用首版的外部 UI 依赖；仅 `QIZHENG_BUILD_APP=ON` 时链接）；
- libpng：PNG Reference Library License v2（应用首版窗口快照导出）；
- nlohmann_json：MIT（仅应用 LAP JSON 解析/输出；见 `licenses/nlohmann_json-MIT.txt`）；
- xkbcommon：MIT 系列许可（仅应用 LAP 键盘注入；见 `licenses/xkbcommon.txt`）；
- GoodStar `qizheng-data`：**CC BY 4.0**；当前已导入
  授时历宿度、二十八宿距星、量天尺、起法、庙旺表、恩难表、大限年数表、
  化曜表、神煞表与星格；ΔT 年表由 tyme4cpp 1.3.0 提供（署名 GoodStar，
  <https://goodstar.app>）。记录见
  [docs/GOODSTAR-DATA.md](docs/GOODSTAR-DATA.md)；其余数表待导入；
- 距星数据同时要求署名何柏良《中国古代天文基本参考星表》（CC BY 4.0，
  DOI 10.12149/100877）；其更广泛的星表条目待导入；
- 不使用 Swiss Ephemeris、`.se1` 数据、Moira 代码或 GPL 数表。

完整说明见 [NOTICE.md](NOTICE.md) 与
[ADR-0001](docs/adr/0001-license-ephemeris-data.md)。

## 构建

```sh
# 先构建并安装 tyme4cpp（本机默认布局）
cmake -S ../tyme4cpp -B ../tyme4cpp/build -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build ../tyme4cpp/build
cmake --install ../tyme4cpp/build --prefix ../tyme4cpp/install

cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_PREFIX_PATH=../tyme4cpp/install
cmake --build build
ctest --test-dir build --output-on-failure
```

要求 C++26 编译器（本机构建使用 GCC 16.2.1 / libstdc++）与 CMake 3.25+；
依赖 tyme4cpp ≥ 1.5.0（含 `tyme::time`、本地时区/夏令时规则与 IANA TZif 读取；安装后
通过 `find_package` 引入）；当前包含
`Qizheng::Core`、`Qizheng::Ephemeris` 与组合目标 `Qizheng::Full`。

可选应用：

```sh
cmake -S . -B build-app -G Ninja -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_PREFIX_PATH=../tyme4cpp/install \
  -DQIZHENG_BUILD_APP=ON
cmake --build build-app
ctest --test-dir build-app --output-on-failure
```

应用默认在仓库同级的 `../libliui` 查找源码树与 `build/` 下共享库，
需要先构建 libliui；可用 `QIZHENG_LIBLIUI_ROOT`、`QIZHENG_LIBLIUI_BUILD`
覆盖。应用构建还会查找 libliui 的 agency/agency_host/canvas_agency 库与
log 库（`liblibliui_log.so`，上游下沉日志总线后由 core/ui/canvas_agency
公开依赖；当前适配基线为 libliui `4f08b77d`、LAP `libliui-agency/0.3`，见
[ADR-0561](docs/adr/0561-upstream-libliui-lap03-adaptation.md)）、
`nlohmann_json` 与 `xkbcommon`；民用日期时间输入复用 libliui
`ui/civil_datetime.h/.hpp`（libliui 提交 `b4031e2` 起），缩放绘制辅助复用
`ui/scaled_surface.hpp`（libliui 提交 `f095687` 起），需使用包含这些模块
的 libliui 构建。默认领域构建与测试不查找 libliui（19/19）；
开启应用后 CTest 为 20/20。
构建、运行与界面口径见 [docs/APP.md](docs/APP.md)。

`Qizheng::Ephemeris` 的 JPL 测试需要本地 `data/de440s.bsp`；没有数据文件时
该测试按 `SKIP_RETURN_CODE` 跳过，不会伪装成通过。数据获取与校验见
[docs/EPHEMERIS-DATA.md](docs/EPHEMERIS-DATA.md)。

## 文档

- [AGENTS.md](AGENTS.md)：项目记忆与硬约束
- [ADR-0001](docs/adr/0001-license-ephemeris-data.md)：许可、星历与数据来源决策
- [ADR-0002](docs/adr/0002-four-remainders.md)：四余中罗睺、计都、月孛的默认口径
- [ADR-0290](docs/adr/0290-qizheng-jidu-mean-apogee-model.md)：七政计都取月远地点流派（`JiduModel::MeanApogee`）
- [ADR-0291](docs/adr/0291-qizheng-swap-luohou-jidu-and-yuebei-models.md)：七政罗睺/计都南北互换与月孛真/平远地点选项
- [ADR-0003](docs/adr/0003-twelve-houses.md)：十二人事宫的宫序与方向
- [ADR-0004](docs/adr/0004-optional-app-libliui.md)：应用首版作为仓库内可选目录
- [ADR-0005](docs/adr/0005-self-palace-and-degree.md)：身宫与身度口径
- [ADR-0006](docs/adr/0006-dignity-multiple-states.md)：庙旺六状态与多状态集合
- [ADR-0007](docs/adr/0007-helper-rows-and-inheritance.md)：恩难现有行与四余随正曜
- [ADR-0008](docs/adr/0008-major-limit-start.md)：大限起岁与宫界量法
- [ADR-0009](docs/adr/0009-huayao-and-nayin.md)：化曜、年柱纳音与显式四柱输入
- [ADR-0010](docs/adr/0010-shensha-tables-and-rules.md)：神煞 99 表、五条独立规则与干神/卦气最初暂缓
- [ADR-0011](docs/adr/0011-stem-ranges-and-palace-placement.md)：干神起止宿度与落宫
- [ADR-0012](docs/adr/0012-app-rule-summary-and-explicit-pillars.md)：应用的化曜/神煞摘要与显式年柱/月支
- [ADR-0013](docs/adr/0013-utc-ut1-delta-t-and-civil-time-input.md)：UTC→UT1 的 ΔT 模型与应用民用时输入
- [ADR-0014](docs/adr/0014-guaqi-counting-and-independent-api.md)：卦气逆数口径与独立 API
- [ADR-0015](docs/adr/0015-single-page-light-chart-ui.md)：应用整页浅色排盘界面
- [ADR-0016](docs/adr/0016-western-astrology-and-chart-menu.md)：西洋占星扩展、盘种菜单与推进顺序
- [ADR-0017](docs/adr/0017-lap-debug-and-observation.md)：应用接入 LAP 调试与观察接口
- [ADR-0018](docs/adr/0018-in-app-time-location-input.md)：应用内时间/地点输入面板
- [ADR-0019](docs/adr/0019-four-pillars-and-solar-month.md)：四柱与节气月历法层
- [ADR-0020](docs/adr/0020-app-four-pillars-integration.md)：应用接入四柱历法层
- [ADR-0021](docs/adr/0021-major-limit-ranges-and-ring.md)：大限虚岁区间与起岁环
- [ADR-0022](docs/adr/0022-app-complete-huayao-tables.md)：应用显示完整化曜 24 表
- [ADR-0023](docs/adr/0023-app-guaqi-and-day-night.md)：应用接入卦气与昼夜输入
- [ADR-0024](docs/adr/0024-app-complete-shensha-tables.md)：应用显示完整神煞 99 表
- [ADR-0025](docs/adr/0025-major-limit-year-ticks.md)：大限起岁环的虚岁年格
- [ADR-0026](docs/adr/0026-app-flow-year-age.md)：应用的当前流年虚岁与年格高亮
- [ADR-0027](docs/adr/0027-current-limit-segment-highlight.md)：大限环的当前宫段高亮与圆心大限行
- [ADR-0028](docs/adr/0028-app-remaining-shensha-rules.md)：应用补齐神煞剩余三规则与左栏紧凑布局
- [ADR-0029](docs/adr/0029-western-return-moments.md)：西洋太阳/太阴返照时刻与 TDB→UT1 换算
- [ADR-0030](docs/adr/0030-app-western-return-charts.md)：应用接入西洋太阳/太阴返照盘
- [ADR-0031](docs/adr/0031-western-transit-domain.md)：西洋流年叠盘领域
- [ADR-0032](docs/adr/0032-app-western-transit-chart.md)：应用接入西洋流年双轮盘
- [ADR-0033](docs/adr/0033-western-secondary-progression.md)：西洋次限推运时间键
- [ADR-0034](docs/adr/0034-app-western-progression-chart.md)：应用接入西洋次限推运单轮盘
- [ADR-0035](docs/adr/0035-western-relationship-domain.md)：西洋关系盘（合盘）领域
- [ADR-0036](docs/adr/0036-western-composite-domain.md)：西洋组合中点盘领域
- [ADR-0037](docs/adr/0037-app-western-composite-chart.md)：应用接入西洋组合盘（双盘启动输入）
- [ADR-0038](docs/adr/0038-app-partner-input-panel.md)：应用第二盘输入面板
- [ADR-0039](docs/adr/0039-app-western-relationship-chart.md)：应用接入西洋关系盘
- [ADR-0040](docs/adr/0040-western-composite-reference-place.md)：组合盘参考地点宫头法（领域）
- [ADR-0041](docs/adr/0041-app-composite-reference-place.md)：应用组合盘参考地点宫头法输入
- [ADR-0042](docs/adr/0042-app-relationship-partner-cusps.md)：应用关系盘并列两盘宫头与升中
- [ADR-0043](docs/adr/0043-app-partner-clear-jd.md)：应用清除第二盘 JD 时刻覆盖
- [ADR-0044](docs/adr/0044-western-converse-progression.md)：西洋次限推运支持逆向
- [ADR-0045](docs/adr/0045-app-composite-reference-presets.md)：应用组合盘参考地点预设
- [ADR-0046](docs/adr/0046-app-relationship-wheel-partner-cusps.md)：应用关系盘圆盘叠加第二盘宫头
- [ADR-0047](docs/adr/0047-western-solar-arc.md)：西洋太阳弧角方向领域
- [ADR-0048](docs/adr/0048-app-western-solar-arc-chart.md)：应用接入西洋太阳弧角双轮盘
- [ADR-0049](docs/adr/0049-app-progression-double-wheel.md)：应用推运双轮与推运→本命相位
- [ADR-0050](docs/adr/0050-western-transit-range-search.md)：西洋流年相位范围搜索领域
- [ADR-0051](docs/adr/0051-app-transit-own-frame-and-aspects.md)：应用流年自身角度/宫位与流年星体间相位
- [ADR-0052](docs/adr/0052-qizheng-star-patterns-first-batch.md)：七政四余星格首批明确规则与数据导入
- [ADR-0053](docs/adr/0053-app-star-pattern-summary.md)：应用七政四余星格常显摘要与左栏布局
- [ADR-0054](docs/adr/0054-app-transit-range-search.md)：应用流年日期范围搜索与分页结果面板
- [ADR-0055](docs/adr/0055-qizheng-shensha-ring.md)：七政神煞环与轮盘环层对齐
- [ADR-0056](docs/adr/0056-shensha-ring-long-life-and-empty.md)：神煞环纳入十二长生与空亡/孤虚
- [ADR-0057](docs/adr/0057-qizheng-star-pattern-ring.md)：七政星格外环与神煞环重排
- [ADR-0058](docs/adr/0058-branch-rulers-and-ring-labels.md)：十二宫支主星与宫支环标注
- [ADR-0059](docs/adr/0059-western-house-name-labels.md)：应用西洋盘宫名标注
- [ADR-0060](docs/adr/0060-western-sign-branch-ruler-ring.md)：西文单轮盘卦支宫主行与单轮外圈重排
- [ADR-0061](docs/adr/0061-qizheng-branch-trigram-ring.md)：七政宫支环加入后天八卦
- [ADR-0062](docs/adr/0062-western-double-ring-layout.md)：西文双轮盘外圈对齐与两轮星曜内收
- [ADR-0063](docs/adr/0063-western-ascendant-midheaven-markers.md)：西文盘加入升/顶盘面标记
- [ADR-0064](docs/adr/0064-western-part-of-fortune.md)：西文福点（Part of Fortune）
- [ADR-0065](docs/adr/0065-western-double-wheel-fortune.md)：双轮西文盘的福点
- [ADR-0066](docs/adr/0066-qizheng-mansion-ring-degree-ticks.md)：七政二十八宿环度数刻度
- [ADR-0067](docs/adr/0067-qizheng-mansion-ruler-labels.md)：七政宿度主标注
- [ADR-0068](docs/adr/0068-western-progression-range-search.md)：西洋次限推运相位范围搜索领域
- [ADR-0069](docs/adr/0069-app-progression-range-search.md)：应用推运日期范围搜索
- [ADR-0070](docs/adr/0070-western-solar-arc-range-search.md)：西洋太阳弧相位范围搜索领域
- [ADR-0071](docs/adr/0071-app-solar-arc-range-search.md)：应用太阳弧日期范围搜索
- [ADR-0072](docs/adr/0072-qizheng-small-limit.md)：七政小限
- [ADR-0073](docs/adr/0073-qizheng-flow-year-shensha-ring.md)：七政流年十二神煞环
- [ADR-0074](docs/adr/0074-qizheng-star-patterns-second-batch.md)：七政星格规则第二批
- [ADR-0075](docs/adr/0075-qizheng-star-pattern-nature-colors.md)：七政星格吉忌分类与着色
- [ADR-0076](docs/adr/0076-app-western-comparison-chart.md)：应用西洋比较盘
- [ADR-0077](docs/adr/0077-qizheng-star-patterns-third-batch.md)：七政星格规则第三批与判定上下文
- [ADR-0078](docs/adr/0078-qizheng-flow-after-shensha.md)：七政流年驾后七神煞
- [ADR-0079](docs/adr/0079-qizheng-star-patterns-fourth-batch.md)：七政星格规则第四批
- [ADR-0080](docs/adr/0080-qizheng-star-patterns-self-idle.md)：七政星格补入身居闲极
- [ADR-0081](docs/adr/0081-qizheng-center-small-limit.md)：七政圆心起限行显示小限
- [ADR-0082](docs/adr/0082-qizheng-star-patterns-fifth-batch.md)：七政星格规则第五批
- [ADR-0083](docs/adr/0083-qizheng-star-patterns-sixth-batch.md)：七政星格规则第六批
- [ADR-0084](docs/adr/0084-qizheng-star-patterns-seventh-batch.md)：七政星格规则第七批
- [ADR-0085](docs/adr/0085-app-input-year-pillar-month-branch.md)：应用输入面板直接输入年柱与月支
- [ADR-0086](docs/adr/0086-app-input-hour-branch.md)：应用输入面板直接输入时支
- [ADR-0087](docs/adr/0087-qizheng-star-patterns-eighth-batch.md)：七政星格规则第八批
- [ADR-0088](docs/adr/0088-qizheng-star-patterns-ninth-batch.md)：七政星格规则第九批
- [ADR-0089](docs/adr/0089-qizheng-star-patterns-tenth-batch.md)：七政星格规则第十批
- [ADR-0090](docs/adr/0090-app-star-pattern-grouped-summary.md)：应用七政星格分组摘要
- [ADR-0091](docs/adr/0091-app-input-step-buttons.md)：应用输入面板年柱/月支/时支步进按钮
- [ADR-0092](docs/adr/0092-qizheng-flow-shensha-year-branch-classes.md)：七政流年神煞补全年支落宫类别
- [ADR-0093](docs/adr/0093-qizheng-flow-shensha-stem-cycle.md)：七政流年神煞补入年干/甲子类
- [ADR-0094](docs/adr/0094-qizheng-star-patterns-eleventh-batch.md)：七政星格规则第十一批
- [ADR-0095](docs/adr/0095-app-relationship-aspect-filter.md)：应用关系盘跨盘相位筛选
- [ADR-0096](docs/adr/0096-qizheng-star-patterns-twelfth-batch.md)：七政星格规则第十二批
- [ADR-0097](docs/adr/0097-qizheng-star-patterns-thirteenth-batch.md)：七政星格规则第十三批
- [ADR-0098](docs/adr/0098-qizheng-star-patterns-fourteenth-batch.md)：七政星格规则第十四批
- [ADR-0099](docs/adr/0099-qizheng-star-patterns-fifteenth-batch.md)：七政星格规则第十五批
- [ADR-0100](docs/adr/0100-qizheng-star-patterns-sixteenth-batch.md)：七政星格规则第十六批
- [ADR-0101](docs/adr/0101-qizheng-star-patterns-year-shensha.md)：七政星格与年柱神煞接通
- [ADR-0102](docs/adr/0102-qizheng-star-patterns-more-year-shensha.md)：七政星格再增年柱神煞
- [ADR-0103](docs/adr/0103-qizheng-star-patterns-water-qi-ape.md)：七政星格再增水、炁孛与命度格局
- [ADR-0104](docs/adr/0104-qizheng-star-patterns-sun-water-cloud.md)：七政星格再增太阳孤居、水火相射与祥云捧月
- [ADR-0105](docs/adr/0105-qizheng-wheel-zodiac-ring.md)：七政内圈加入十二星座环
- [ADR-0106](docs/adr/0106-qizheng-star-patterns-sun-moon-batch.md)：七政星格第二十一批
- [ADR-0107](docs/adr/0107-qizheng-star-patterns-all-regents-direction.md)：七政星格第二十二批
- [ADR-0108](docs/adr/0108-qizheng-star-patterns-wood-venus-batch.md)：七政星格第二十三批
- [ADR-0109](docs/adr/0109-qizheng-star-patterns-taiyi-doushao.md)：七政星格第二十四批
- [ADR-0110](docs/adr/0110-qizheng-star-patterns-linked-regents.md)：七政星格第二十五批
- [ADR-0111](docs/adr/0111-qizheng-star-patterns-new-moon.md)：七政星格第二十六批
- [ADR-0112](docs/adr/0112-qizheng-star-patterns-two-fork-boundary.md)：七政星格第二十七批
- [ADR-0113](docs/adr/0113-qizheng-star-patterns-bafang-jinmu.md)：七政星格第二十八批
- [ADR-0114](docs/adr/0114-qizheng-star-patterns-leading-sun-moon.md)：七政星格第二十九批
- [ADR-0115](docs/adr/0115-qizheng-star-patterns-sun-moon-houses.md)：七政星格参数化第一组（日月拱夹十二人事宫）
- [ADR-0116](docs/adr/0116-qizheng-star-patterns-ruler-houses.md)：七政星格参数化条目（命主星与身主星入十二宫）
- [ADR-0117](docs/adr/0117-qizheng-star-patterns-house-lords.md)：七政星格参数化条目（财田官福妻嗣宫主守入宫）
- [ADR-0118](docs/adr/0118-qizheng-star-patterns-life-self-shensha.md)：七政星格参数化条目（命临/身临神煞）
- [ADR-0119](docs/adr/0119-qizheng-star-patterns-sun-moon-shensha.md)：七政星格参数化条目（日月拱夹神煞）
- [ADR-0120](docs/adr/0120-qizheng-star-patterns-house-lords-dignity.md)：七政星格参数化条目（六宫宫主殿垣）
- [ADR-0121](docs/adr/0121-qizheng-star-patterns-sun-moon-stars.md)：七政星格参数化条目（日月拱夹星主）
- [ADR-0122](docs/adr/0122-app-input-time-wheel-step.md)：应用输入面板时刻字段滚轮日/时步进
- [ADR-0123](docs/adr/0123-app-input-pillar-branch-picker.md)：应用输入面板干支下拉选择器
- [ADR-0124](docs/adr/0124-qizheng-wheel-body-tip.md)：七政圆盘星曜点选提示
- [ADR-0125](docs/adr/0125-western-wheel-body-tip.md)：西洋盘星曜点选提示
- [ADR-0126](docs/adr/0126-western-comparison-body-tip.md)：西洋比较盘星曜点选提示
- [ADR-0135](docs/adr/0135-western-ring-tip.md)：西洋盘星座带与宫位环点击提示
- [ADR-0136](docs/adr/0136-western-comparison-ring-tip.md)：西洋比较盘双列星座带与宫位环点击提示
- [ADR-0137](docs/adr/0137-western-body-label-tip.md)：西洋盘星名标签点击提示
- [ADR-0138](docs/adr/0138-western-comparison-label-tip.md)：西洋比较盘双列星名标签点击提示
- [ADR-0139](docs/adr/0139-qizheng-limit-year-tip.md)：七政大限年格行限提示
- [ADR-0140](docs/adr/0140-western-angle-tip.md)：西洋盘上升/中天标记点击提示
- [ADR-0141](docs/adr/0141-app-current-flow-age-button.md)：输入面板按当前日期填流年虚岁
- [ADR-0142](docs/adr/0142-western-aspect-tip.md)：西洋盘相位线点击提示
- [ADR-0143](docs/adr/0143-western-comparison-aspect-table.md)：比较盘盘内相位文本表
- [ADR-0144](docs/adr/0144-qizheng-limit-year-gregorian.md)：七政大限提示加入公历年份
- [ADR-0145](docs/adr/0145-qizheng-fly-limit.md)：七政飞限与年格提示
- [ADR-0146](docs/adr/0146-qizheng-child-limit.md)：七政童限
- [ADR-0147](docs/adr/0147-qizheng-center-lunar-date.md)：七政中心提示补充 UT1 日期与农历日期
- [ADR-0148](docs/adr/0148-qizheng-month-limit.md)：七政当前虚岁月限
- [ADR-0149](docs/adr/0149-qizheng-mansion-ruler-row.md)：七政二十八宿带内行度主
- [ADR-0150](docs/adr/0150-western-center-tip.md)：西洋与比较盘中心摘要点击提示
- [ADR-0151](docs/adr/0151-qizheng-current-date-line.md)：七政左栏当前日期行
- [ADR-0152](docs/adr/0152-qizheng-current-age-limits.md)：七政当前虚岁与当前限
- [ADR-0153](docs/adr/0153-qizheng-current-limit-highlight.md)：七政默认当前虚岁高亮大限与年格
- [ADR-0154](docs/adr/0154-qizheng-current-year-pillar-lunar-month-day.md)：七政当前年柱与农历月日
- [ADR-0155](docs/adr/0155-western-house-systems-extension.md)：西洋宫制扩展
- [ADR-0156](docs/adr/0156-western-secondary-aspects.md)：西洋次相位与可选容许度
- [ADR-0157](docs/adr/0157-western-house-systems-completion.md)：西洋宫制补齐（Koch、Equal(MC)、Morinus、Topocentric）
- [ADR-0158](docs/adr/0158-western-lunar-points.md)：西洋交点与平莉莉丝虚点
- [ADR-0159](docs/adr/0159-western-hermetic-lots.md)：七赫尔墨斯点
- [ADR-0437](docs/adr/0437-western-custom-lot-formula.md)：西洋自定义阿拉伯点（Lot）公式
- [ADR-0160](docs/adr/0160-western-chart-midpoints.md)：独立中点表
- [ADR-0161](docs/adr/0161-western-firdaria.md)：法达（Firdaria）
- [ADR-0162](docs/adr/0162-western-profections.md)：西洋小限（Profections）
- [ADR-0163](docs/adr/0163-western-essential-dignities.md)：西洋古典尊贵（Essential Dignities）
- [ADR-0164](docs/adr/0164-western-antiscia-declination.md)：西洋映点与赤纬
- [ADR-0165](docs/adr/0165-western-midpoint-aspects.md)：西洋中点相位
- [ADR-0166](docs/adr/0166-western-receptions.md)：西洋接纳（Reception）
- [ADR-0167](docs/adr/0167-western-dignity-scores-almuten.md)：西洋尊贵评分与宫神星
- [ADR-0168](docs/adr/0168-western-profections-daily.md)：西洋小限日度（每月份十二等分）
- [ADR-0169](docs/adr/0169-western-zodiacal-releasing.md)：西洋黄道释放基础
- [ADR-0170](docs/adr/0170-western-decennials.md)：西洋希腊十年基础
- [ADR-0256](docs/adr/0256-western-decennials-l3-l4.md)：西洋希腊十年 L3/L4（按小年比例再分）
- [ADR-0259](docs/adr/0259-western-decennials-explicit-start-ruler.md)：西洋希腊十年显式起算主星
- [ADR-0262](docs/adr/0262-western-decennials-start-rules.md)：西洋希腊十年起算规则自动推导
- [ADR-0296](docs/adr/0296-western-decennials-sect-light-affliction.md)：西洋希腊十年宗派光体受克自动改用另一光体
- [ADR-0300](docs/adr/0300-western-decennials-day-cycle-subdivision.md)：西洋希腊十年 L3/L4 的“重复 129 天周期”细分变体
- [ADR-0431](docs/adr/0431-western-decennials-day-cycle-l1-l2.md)：西洋希腊十年 L1/L2 日周期变体
- [ADR-0301](docs/adr/0301-qizheng-modern-360-mansion-scheme.md)：七政现代 360° 宿度（标准今距星日期黄经定界）
- [ADR-0302](docs/adr/0302-western-hourly-profections.md)：西洋小限时度（等分时度）
- [ADR-0303](docs/adr/0303-western-quintile-septile-triangles.md)：西洋相位格局之五分相三角与七分相三角
- [ADR-0304](docs/adr/0304-western-zodiacal-releasing-trine-loosing-bond.md)：黄道释放 LB 的“向三角宫位”跳转变体
- [ADR-0305](docs/adr/0305-western-void-of-course-lilly-body-orb-override.md)：西洋月空亡 Lilly 半容许度的逐星容许度覆写
- [ADR-0306](docs/adr/0306-qizheng-modern-mansion-view-lap-state.md)：七政现代 360° 宿度接入视图模型与 LAP 语义状态
- [ADR-0307](docs/adr/0307-western-huber-aspect-patterns.md)：西洋相位格局的 Huber 格局族（可选）
- [ADR-0308](docs/adr/0308-western-solar-profection-equal-month-division.md)：西洋太阳返照年小限的等分月制（十二/十三等分）
- [ADR-0309](docs/adr/0309-western-primary-direction-zodiacal-parallels.md)：西洋主限黄道平行族（等赤纬黄道点）
- [ADR-0310](docs/adr/0310-western-primary-direction-house-cusps.md)：西洋主限十曜至十二宫头
- [ADR-0312](docs/adr/0312-western-primary-direction-rapt-parallels.md)：西洋主限 Placidian rapt parallel（联合运动）
- [ADR-0313](docs/adr/0313-western-primary-direction-mundane-parallels.md)：西洋主限 Placidian mundane parallel（世界平行）
- [ADR-0415](docs/adr/0415-western-primary-direction-mundane-contra-parallels.md)：西洋主限 Placidian mundane contra-parallel（世界反平行）
- [ADR-0314](docs/adr/0314-western-primary-direction-hermetic-lots.md)：西洋主限十曜至七赫尔墨斯点
- [ADR-0315](docs/adr/0315-western-primary-direction-auxiliary-points.md)：西洋主限十曜至四辅助点
- [ADR-0426](docs/adr/0426-western-primary-direction-antiscia.md)：西洋主限十曜至映点与对映点
- [ADR-0433](docs/adr/0433-western-primary-direction-house-cusp-antiscia.md)：西洋主限十曜至十二宫头映点与对映点
- [ADR-0316](docs/adr/0316-western-primary-direction-lunar-points.md)：西洋主限十曜至六月球虚点
- [ADR-0317](docs/adr/0317-western-primary-direction-fixed-stars.md)：西洋主限十曜至六十固定恒星
- [ADR-0318](docs/adr/0318-western-primary-direction-midpoints.md)：西洋主限十曜至本命中点
- [ADR-0319](docs/adr/0319-app-primary-direction-summary-lap-state.md)：应用主限方向汇总与 LAP 语义状态
- [ADR-0321](docs/adr/0321-western-primary-direction-extended-midpoints.md)：西洋主限十曜至扩展中点（含七赫尔墨斯点）
- [ADR-0322](docs/adr/0322-app-firdaria-view-lap-state.md)：应用法达视图模型与 LAP 语义状态
- [ADR-0323](docs/adr/0323-app-profection-view-lap-state.md)：应用小限视图模型与 LAP 语义状态
- [ADR-0324](docs/adr/0324-app-zodiacal-releasing-view-lap-state.md)：应用黄道释放视图模型与 LAP 语义状态
- [ADR-0325](docs/adr/0325-app-decennials-view-lap-state.md)：应用希腊十年视图模型与 LAP 语义状态
- [ADR-0326](docs/adr/0326-app-medieval-profection-view-lap-state.md)：应用中世纪小限视图模型与 LAP 语义状态
- [ADR-0327](docs/adr/0327-app-primary-direction-summary-extended-midpoints.md)：应用主限汇总加入扩展中点（第 12 族）
- [ADR-0416](docs/adr/0416-app-primary-direction-summary-mundane-contra-parallels.md)：应用主限汇总加入世界反平行（第 13 族）
- [ADR-0427](docs/adr/0427-app-primary-direction-summary-antiscia.md)：应用主限方向汇总加入映点与对映点（第 14 族）
- [ADR-0434](docs/adr/0434-app-primary-direction-summary-house-cusp-antiscia.md)：应用主限方向汇总加入宫头映点与对映点（第 15 族）
- [ADR-0328](docs/adr/0328-app-aspect-pattern-view-lap-state.md)：应用相位格局视图与只读 LAP 语义状态
- [ADR-0436](docs/adr/0436-app-house-cusp-aspect-pattern-view-lap-state.md)：应用宫头参与相位格局语义视图及只读 LAP 语义状态
- [ADR-0445](docs/adr/0445-app-hermetic-lot-aspect-pattern-view-lap-state.md)：应用七赫尔墨斯点参与相位格局语义视图及只读 LAP 语义状态
- [ADR-0446](docs/adr/0446-western-aspect-patterns-with-auxiliary-points.md)：西洋相位格局的四辅助点参与
- [ADR-0447](docs/adr/0447-app-auxiliary-point-aspect-pattern-view-lap-state.md)：应用四辅助点参与相位格局语义视图及只读 LAP 语义状态
- [ADR-0438](docs/adr/0438-app-hermetic-custom-lot-view-lap-state.md)：应用七赫尔墨斯点与自定义阿拉伯点语义视图及只读 LAP 语义状态
- [ADR-0439](docs/adr/0439-app-life-self-view-lap-state.md)：应用命宫/身宫宫度摘要语义视图及只读 LAP 语义状态
- [ADR-0440](docs/adr/0440-app-wuxing-relations-view-lap-state.md)：应用七政五行生克与命宫恩用仇难语义视图及只读 LAP 语义状态
- [ADR-0441](docs/adr/0441-app-dian-dignity-view-lap-state.md)：应用七政升殿语义视图及只读 LAP 语义状态
- [ADR-0329](docs/adr/0329-app-acg-view-lap-state.md)：应用 ACG 视图与只读 LAP 语义状态
- [ADR-0330](docs/adr/0330-app-fixed-star-position-view-lap-state.md)：应用固定恒星视位置视图与只读 LAP 语义状态
- [ADR-0331](docs/adr/0331-app-local-space-view-lap-state.md)：应用地方空间线视图与只读 LAP 语义状态
- [ADR-0332](docs/adr/0332-app-parans-view-lap-state.md)：应用 Parans 视图与只读 LAP 语义状态
- [ADR-0333](docs/adr/0333-app-paran-latitude-view-lap-state.md)：应用 Parans 纬度带与出生地筛选视图及只读 LAP 语义状态
- [ADR-0334](docs/adr/0334-app-acg-map-projection-view-lap-state.md)：应用 ACG 地图投影视图与只读 LAP 语义状态
- [ADR-0335](docs/adr/0335-app-acg-timing-view-lap-state.md)：应用 ACG 本地成角时间窗视图与只读 LAP 语义状态
- [ADR-0336](docs/adr/0336-app-planetary-hours-view-lap-state.md)：应用太阳出没与 24 行星时视图及只读 LAP 语义状态
- [ADR-0337](docs/adr/0337-app-lunar-phase-view-lap-state.md)：应用月相时刻视图与只读 LAP 语义状态
- [ADR-0338](docs/adr/0338-app-rise-set-view-lap-state.md)：应用星体升落与中天视图及只读 LAP 语义状态
- [ADR-0339](docs/adr/0339-app-fixed-star-rise-set-view-lap-state.md)：应用固定恒星每日升落与中天视图及只读 LAP 语义状态
- [ADR-0340](docs/adr/0340-app-heliacal-conjunction-view-lap-state.md)：应用固定恒星偕日合视图及只读 LAP 语义状态
- [ADR-0341](docs/adr/0341-app-fixed-star-aspect-view-lap-state.md)：应用固定恒星黄经相位视图及只读 LAP 语义状态
- [ADR-0342](docs/adr/0342-app-fixed-star-phased-aspect-view-lap-state.md)：应用固定恒星与十曜入相/出相视图及只读 LAP 语义状态
- [ADR-0343](docs/adr/0343-app-fixed-star-contact-view-lap-state.md)：应用固定恒星合相接触视图及只读 LAP 语义状态
- [ADR-0344](docs/adr/0344-app-fixed-star-angle-phased-aspect-view-lap-state.md)：应用固定恒星与上升/中天入相/出相视图及只读 LAP 语义状态
- [ADR-0345](docs/adr/0345-app-fixed-star-pair-phased-aspect-view-lap-state.md)：应用固定恒星之间入相/出相视图及只读 LAP 语义状态
- [ADR-0346](docs/adr/0346-app-fixed-star-cusp-phased-aspect-view-lap-state.md)：应用固定恒星与十二宫宫头入相/出相视图及只读 LAP 语义状态
- [ADR-0347](docs/adr/0347-app-gauquelin-sector-view-lap-state.md)：应用高奎林 36 扇区视图及只读 LAP 语义状态
- [ADR-0348](docs/adr/0348-app-lunar-point-view-lap-state.md)：应用西洋交点与平/真莉莉丝视图及只读 LAP 语义状态
- [ADR-0349](docs/adr/0349-app-auxiliary-point-view-lap-state.md)：应用辅助点视图及只读 LAP 语义状态
- [ADR-0350](docs/adr/0350-app-heliacal-event-view-lap-state.md)：应用固定恒星偕日升/偕日没视图及只读 LAP 语义状态
- [ADR-0351](docs/adr/0351-app-reception-view-lap-state.md)：应用古典行星接纳视图及只读 LAP 语义状态
- [ADR-0352](docs/adr/0352-app-solar-proximity-view-lap-state.md)：应用太阳附近状态视图及只读 LAP 语义状态
- [ADR-0353](docs/adr/0353-app-void-of-course-view-lap-state.md)：应用月空亡视图及只读 LAP 语义状态
- [ADR-0354](docs/adr/0354-app-house-almuten-view-lap-state.md)：应用十二宫宫头宫神星视图及只读 LAP 语义状态
- [ADR-0355](docs/adr/0355-app-planetary-joy-view-lap-state.md)：应用行星喜乐宫视图及只读 LAP 语义状态
- [ADR-0356](docs/adr/0356-app-dignity-score-view-lap-state.md)：应用古典行星必然尊贵评分视图及只读 LAP 语义状态
- [ADR-0357](docs/adr/0357-app-dispositor-view-lap-state.md)：应用古典行星定位星链视图及只读 LAP 语义状态
- [ADR-0358](docs/adr/0358-app-light-transfer-view-lap-state.md)：应用古典行星光线传递与收集视图及只读 LAP 语义状态
- [ADR-0359](docs/adr/0359-app-hayz-view-lap-state.md)：应用行星宗派半球与 hayz 视图及只读 LAP 语义状态
- [ADR-0360](docs/adr/0360-app-planetary-phase-view-lap-state.md)：应用行星黄经相位（东出/西入）视图及只读 LAP 语义状态
- [ADR-0361](docs/adr/0361-app-accidental-dignity-view-lap-state.md)：应用古典行星偶然尊贵评分视图及只读 LAP 语义状态
- [ADR-0362](docs/adr/0362-app-dignity-total-view-lap-state.md)：应用古典行星尊贵合计视图及只读 LAP 语义状态
- [ADR-0363](docs/adr/0363-app-besiegement-view-lap-state.md)：应用古典行星夹宫与吉星围合视图及只读 LAP 语义状态
- [ADR-0364](docs/adr/0364-app-ray-besiegement-view-lap-state.md)：应用古典行星光线围攻（Sahl 口径）视图及只读 LAP 语义状态
- [ADR-0365](docs/adr/0365-app-al-biruni-besiegement-view-lap-state.md)：应用 al-Biruni 围合（星座层面身体围困）视图及只读 LAP 语义状态
- [ADR-0366](docs/adr/0366-app-al-biruni-ray-besiegement-view-lap-state.md)：应用 al-Biruni 光线围困（六合/刑同相夹持）视图及只读 LAP 语义状态
- [ADR-0367](docs/adr/0367-app-enclosure-intervention-view-lap-state.md)：应用围困干预（Porphyry 第三星光线）视图及只读 LAP 语义状态
- [ADR-0368](docs/adr/0368-app-containment-view-lap-state.md)：应用遏制（containment，perischesis）视图及只读 LAP 语义状态
- [ADR-0369](docs/adr/0369-app-unmitigated-besiegement-view-lap-state.md)：应用围攻虐待（未受干预的身体围困）视图及只读 LAP 语义状态
- [ADR-0370](docs/adr/0370-app-antiscion-position-view-lap-state.md)：应用映点与对映点位置视图及只读 LAP 语义状态
- [ADR-0371](docs/adr/0371-app-antiscion-contact-view-lap-state.md)：应用映点直接接触视图及只读 LAP 语义状态
- [ADR-0372](docs/adr/0372-app-declination-position-view-lap-state.md)：应用赤纬位置视图及只读 LAP 语义状态
- [ADR-0373](docs/adr/0373-app-declination-aspect-view-lap-state.md)：应用赤纬平行/反平行视图及只读 LAP 语义状态
- [ADR-0374](docs/adr/0374-app-house-cusp-antiscion-view-lap-state.md)：应用宫头映点与对映点视图及只读 LAP 语义状态
- [ADR-0375](docs/adr/0375-app-house-cusp-declination-view-lap-state.md)：应用宫头赤纬位置视图及只读 LAP 语义状态
- [ADR-0376](docs/adr/0376-app-house-cusp-declination-aspect-view-lap-state.md)：应用宫头赤纬相位视图及只读 LAP 语义状态
- [ADR-0377](docs/adr/0377-app-antiscion-aspect-view-lap-state.md)：应用映点/对映点相位视图及只读 LAP 语义状态
- [ADR-0378](docs/adr/0378-app-house-cusp-antiscion-aspect-view-lap-state.md)：应用宫头映点/对映点相位视图及只读 LAP 语义状态
- [ADR-0379](docs/adr/0379-app-special-degree-view-lap-state.md)：应用古典特殊度数视图及只读 LAP 语义状态
- [ADR-0380](docs/adr/0380-app-degree-almuten-view-lap-state.md)：应用任意度数（以本命上升接入）与中天宫神星视图及只读 LAP 语义状态
- [ADR-0381](docs/adr/0381-app-ephemeris-dignity-total-view-lap-state.md)：应用星历层尊贵合计视图及只读 LAP 语义状态
- [ADR-0382](docs/adr/0382-app-ephemeris-accidental-dignity-view-lap-state.md)：应用星历层偶然尊贵扩展视图及只读 LAP 语义状态
- [ADR-0383](docs/adr/0383-app-medieval-profection-points-view-lap-state.md)：应用中世纪小限整盘旋转点视图及只读 LAP 语义状态
- [ADR-0384](docs/adr/0384-app-medieval-profection-angle-aspect-view-lap-state.md)：应用中世纪小限上升/中天精确相位搜索视图及只读 LAP 语义状态
- [ADR-0385](docs/adr/0385-app-medieval-profection-aspect-view-lap-state.md)：应用中世纪小限行星目标精确相位搜索视图及只读 LAP 语义状态
- [ADR-0386](docs/adr/0386-app-medieval-profection-lot-aspect-view-lap-state.md)：应用中世纪小限福点/精神点精确相位搜索视图及只读 LAP 语义状态
- [ADR-0387](docs/adr/0387-app-medieval-profection-hermetic-lot-aspect-view-lap-state.md)：应用中世纪小限七赫尔墨斯点精确相位搜索视图及只读 LAP 语义状态
- [ADR-0388](docs/adr/0388-app-draconic-chart-view-lap-state.md)：应用龙首盘视图及只读 LAP 语义状态
- [ADR-0389](docs/adr/0389-app-harmonic-chart-view-lap-state.md)：应用泛音盘视图及只读 LAP 语义状态
- [ADR-0390](docs/adr/0390-app-midpoint-table-view-lap-state.md)：应用中点表视图及只读 LAP 语义状态
- [ADR-0391](docs/adr/0391-app-midpoint-aspect-view-lap-state.md)：应用中点相位视图及只读 LAP 语义状态
- [ADR-0392](docs/adr/0392-app-extended-midpoint-table-view-lap-state.md)：应用扩展中点表视图及只读 LAP 语义状态
- [ADR-0393](docs/adr/0393-app-extended-midpoint-aspect-view-lap-state.md)：应用扩展中点相位视图及只读 LAP 语义状态
- [ADR-0394](docs/adr/0394-app-midpoint-to-midpoint-aspect-view-lap-state.md)：应用中点与中点相位视图及只读 LAP 语义状态
- [ADR-0395](docs/adr/0395-app-extended-midpoint-to-midpoint-aspect-view-lap-state.md)：应用扩展中点与中点相位视图及只读 LAP 语义状态
- [ADR-0396](docs/adr/0396-app-dial90-midpoint-tree-view-lap-state.md)：应用 90°盘与中点树视图及只读 LAP 语义状态
- [ADR-0397](docs/adr/0397-app-folded-dial-view-lap-state.md)：应用 45°/22.5°折叠盘视图及只读 LAP 语义状态
- [ADR-0398](docs/adr/0398-app-extended-dial90-midpoint-tree-view-lap-state.md)：应用扩展 90°盘与中点树视图及只读 LAP 语义状态
- [ADR-0399](docs/adr/0399-app-extended-folded-dial-view-lap-state.md)：应用扩展 45°/22.5°折叠盘视图及只读 LAP 语义状态
- [ADR-0400](docs/adr/0400-app-davison-chart-view-lap-state.md)：应用戴维森时空盘视图及只读 LAP 语义状态
- [ADR-0401](docs/adr/0401-app-marks-chart-view-lap-state.md)：应用马盘视图及只读 LAP 语义状态
- [ADR-0402](docs/adr/0402-app-relocation-chart-view-lap-state.md)：应用重置盘视图及只读 LAP 语义状态
- [ADR-0403](docs/adr/0403-app-phased-aspects-view-lap-state.md)：应用星体容许度与入相/出相视图及只读 LAP 语义状态
- [ADR-0404](docs/adr/0404-app-fixed-star-declination-latitude-views-lap-state.md)：应用固定恒星赤纬/黄纬平行反平行视图及只读 LAP 语义状态
- [ADR-0405](docs/adr/0405-app-solar-time-view-lap-state.md)：应用真太阳时/平太阳时/均时差视图及只读 LAP 语义状态
- [ADR-0406](docs/adr/0406-app-sidereal-chart-view-lap-state.md)：应用恒星黄道（ayanamsa）视图及只读 LAP 语义状态
- [ADR-0407](docs/adr/0407-app-tertiary-ii-progression-view-lap-state.md)：应用三限 T II/minor 推运视图及只读 LAP 语义状态
- [ADR-0408](docs/adr/0408-app-mundane-chart-view-lap-state.md)：应用独立天象单盘（mundane chart）视图及只读 LAP 语义状态
- [ADR-0409](docs/adr/0409-western-moon-illumination.md)：西洋月相照明（相位角、照亮比例与日月距离）
- [ADR-0410](docs/adr/0410-app-moon-illumination-view-lap-state.md)：应用月相照明视图及只读 LAP 语义状态
- [ADR-0412](docs/adr/0412-app-lunar-eclipse-view-lap-state.md)：应用月食视图及只读 LAP 语义状态
- [ADR-0414](docs/adr/0414-app-lunar-eclipse-contacts-view-lap-state.md)：应用月食接触视图及只读 LAP 语义状态
- [ADR-0311](docs/adr/0311-app-tertiary-progression-view-lap-state.md)：三限推运 T I 接入应用视图模型与 LAP 语义状态
- [ADR-0297](docs/adr/0297-western-aspect-patterns-with-lunar-points.md)：西洋相位格局的月球虚点参与
- [ADR-0435](docs/adr/0435-western-aspect-patterns-with-house-cusps.md)：西洋相位格局的十二宫头参与
- [ADR-0444](docs/adr/0444-western-aspect-patterns-with-hermetic-lots.md)：西洋相位格局的七赫尔墨斯点参与
- [ADR-0171](docs/adr/0171-western-aspect-patterns.md)：西洋相位格局基础
- [ADR-0172](docs/adr/0172-western-planetary-hours.md)：太阳出没与行星时
- [ADR-0173](docs/adr/0173-western-lunar-phase-times.md)：西洋月相时刻
- [ADR-0409](docs/adr/0409-western-moon-illumination.md)：西洋月相照明（相位角、照亮比例与日月距离）
- [ADR-0411](docs/adr/0411-western-lunar-eclipse.md)：西洋月食几何（状态、最大食搜索与食分）
- [ADR-0413](docs/adr/0413-western-lunar-eclipse-contacts.md)：西洋月食接触时刻（P1/U1/U2/U3/U4/P4）
- [ADR-0417](docs/adr/0417-western-solar-eclipse.md)：西洋日食几何（状态、最大食搜索、类型与 gamma）
- [ADR-0418](docs/adr/0418-app-solar-eclipse-view-lap-state.md)：应用日食视图及只读 LAP 语义状态
- [ADR-0419](docs/adr/0419-lunar-eclipse-location-visibility.md)：月食地点可见性（地平线口径）
- [ADR-0420](docs/adr/0420-solar-eclipse-local-circumstances.md)：日食本地见食（本地最大食、食分、遮掩率与 C1–C4）
- [ADR-0421](docs/adr/0421-app-eclipse-location-views-lap-state.md)：应用食相地点视图及只读 LAP 语义状态
- [ADR-0422](docs/adr/0422-lunar-eclipse-shadow-model-options.md)：月食地影模型选项（Geometric/Danjon/Chauvenet）
- [ADR-0423](docs/adr/0423-western-solar-eclipse-global-contacts.md)：西洋日食全局接触时刻（P1/U1/U4/P4）
- [ADR-0424](docs/adr/0424-app-solar-eclipse-contacts-view-lap-state.md)：应用日食全局接触视图及只读 LAP 语义状态
- [ADR-0425](docs/adr/0425-app-lunar-eclipse-danjon-view-lap-state.md)：应用月食 Danjon 地影口径视图及只读 LAP 语义状态
- [ADR-0174](docs/adr/0174-western-rise-set-transits.md)：西洋星体升落与中天
- [ADR-0175](docs/adr/0175-western-tertiary-progression-time-key.md)：西洋三限推运时间键（T I）
- [ADR-0176](docs/adr/0176-western-relocation-chart.md)：西洋重置盘
- [ADR-0177](docs/adr/0177-western-davison-chart.md)：西洋戴维森时空盘
- [ADR-0178](docs/adr/0178-western-zodiacal-releasing-deeper-levels.md)：西洋黄道释放 L3/L4
- [ADR-0179](docs/adr/0179-western-zodiacal-releasing-lot-start.md)：西洋黄道释放福点/精神点自动起运
- [ADR-0180](docs/adr/0180-western-zodiacal-releasing-peak-flags.md)：西洋黄道释放峰值/角宫标记
- [ADR-0181](docs/adr/0181-western-marks-chart.md)：西洋马盘（Marks chart）
- [ADR-0182](docs/adr/0182-western-aspect-pattern-variants.md)：西洋相位格局变体（摇篮与大六合）
- [ADR-0183](docs/adr/0183-western-dispositor-chains.md)：西洋定位星链（Dispositor Chains）
- [ADR-0184](docs/adr/0184-western-aspect-sextile-chain.md)：西洋相位格局六合链（Sextile Chain）
- [ADR-0185](docs/adr/0185-western-translation-collection-of-light.md)：西洋光线传递与收集（Translation and Collection of Light）
- [ADR-0186](docs/adr/0186-western-aspect-pattern-supplement.md)：西洋相位格局补遗（小三角、楔形、回旋镖 Yod、雷神之锤）
- [ADR-0288](docs/adr/0288-western-grand-quintile-pattern.md)：西洋相位格局大五分相（Grand Quintile）
- [ADR-0293](docs/adr/0293-western-aspect-patterns-with-angles.md)：西洋相位格局角点参与（十曜 + 上升/中天）
- [ADR-0187](docs/adr/0187-western-besiegement.md)：西洋夹宫/身体围攻（Besiegement）
- [ADR-0188](docs/adr/0188-western-zodiacal-releasing-grades-and-explicit-start.md)：西洋黄道释放角宫分级与任意黄经起运
- [ADR-0189](docs/adr/0189-western-tertiary-progression-range-search.md)：西洋三限推运相位范围搜索（T I）
- [ADR-0190](docs/adr/0190-western-special-degrees.md)：西洋古典特殊度数（Special Degrees）
- [ADR-0191](docs/adr/0191-western-ray-besiegement.md)：西洋光线围攻（Ray Besiegement）
- [ADR-0192](docs/adr/0192-western-fixed-stars.md)：西洋固定恒星表与视位置/合相接触
- [ADR-0193](docs/adr/0193-western-progression-charts.md)：西洋次限与三限推运盘领域构建
- [ADR-0194](docs/adr/0194-western-draconic-harmonic-charts.md)：西洋龙首盘与泛音盘领域构建
- [ADR-0195](docs/adr/0195-qizheng-life-self-summary.md)：七政命身宫度与主星摘要
- [ADR-0196](docs/adr/0196-qizheng-wuxing-life-palace-relations.md)：七政五行生克与命宫恩用仇难
- [ADR-0197](docs/adr/0197-qizheng-ascend-dignity.md)：七政升殿（殿）状态
- [ADR-0198](docs/adr/0198-western-medieval-profections.md)：西洋中世纪小限（连续度数小限）
- [ADR-0432](docs/adr/0432-western-medieval-profection-origins.md)：西洋中世纪连续度数小限的其他起点体系
- [ADR-0238](docs/adr/0238-western-medieval-profection-aspects.md)：西洋中世纪小限精确相位搜索
- [ADR-0239](docs/adr/0239-western-medieval-profection-points.md)：西洋中世纪小限整盘旋转点列表
- [ADR-0240](docs/adr/0240-western-medieval-profection-angle-aspects.md)：西洋中世纪小限上升与中天精确相位搜索
- [ADR-0241](docs/adr/0241-western-vehlow-meridian-house-systems.md)：西洋宫制 Vehlow 与 Meridian
- [ADR-0242](docs/adr/0242-western-pullen-sinusoidal-house-systems.md)：西洋宫制 Pullen Sinusoidal Delta 与 Sinusoidal Ratio
- [ADR-0243](docs/adr/0243-western-medieval-profection-lot-aspects.md)：西洋中世纪小限福点与精神点精确相位搜索
- [ADR-0244](docs/adr/0244-western-medieval-profection-hermetic-lot-aspects.md)：西洋中世纪小限七赫尔墨斯点精确相位搜索
- [ADR-0245](docs/adr/0245-western-extended-midpoints-with-hermetic-lots.md)：西洋含七赫尔墨斯点的扩展中点表
- [ADR-0246](docs/adr/0246-western-extended-midpoint-aspects.md)：西洋扩展中点相位
- [ADR-0247](docs/adr/0247-western-extended-dial90-midpoint-tree.md)：西洋扩展 90°盘与中点树
- [ADR-0248](docs/adr/0248-western-extended-folded-midpoint-dials.md)：西洋扩展 45°/22.5° 折叠盘
- [ADR-0249](docs/adr/0249-western-void-of-course-moiety.md)：西洋月空亡的 Lilly 分离与半容许度模型
- [ADR-0250](docs/adr/0250-western-midpoint-to-midpoint-aspects.md)：西洋中点与中点相位
- [ADR-0251](docs/adr/0251-western-firdaria-node-subperiods.md)：西洋法达节点主周期细分
- [ADR-0258](docs/adr/0258-western-firdaria-ab-node-subperiods.md)：西洋法达 AB 比例法的节点主周期细分
- [ADR-0260](docs/adr/0260-western-firdaria-third-level.md)：西洋法达第三层细分（L1..L3）
- [ADR-0320](docs/adr/0320-western-firdaria-fourth-level.md)：西洋法达第四层细分（L1..L4）
- [ADR-0428](docs/adr/0428-western-firdaria-deeper-levels.md)：西洋法达第五、六层细分（L1..L6）
- [ADR-0429](docs/adr/0429-app-firdaria-deep-levels-lap-state.md)：应用法达视图与只读 LAP 语义状态接入第五、六层
- [ADR-0261](docs/adr/0261-western-parans-latitude-bands.md)：西洋 Parans 纬度带（与经度无关）
- [ADR-0263](docs/adr/0263-western-paran-latitude-proximities.md)：西洋 Parans 纬度带出生地筛选
- [ADR-0264](docs/adr/0264-western-primary-direction-between-bodies.md)：西洋主限行星至行星（Placidus 比例半日弧）
- [ADR-0265](docs/adr/0265-western-sripati-house-system.md)：西洋宫制 Sripati
- [ADR-0266](docs/adr/0266-western-krusinski-house-system.md)：西洋宫制 Krusinski（Krusinski-Pisa）
- [ADR-0267](docs/adr/0267-western-savard-a-house-system.md)：西洋宫制 Savard-A
- [ADR-0268](docs/adr/0268-western-carter-poli-equatorial-house-system.md)：西洋宫制 Carter Poli-Equatorial
- [ADR-0269](docs/adr/0269-western-fixed-star-declination-aspects.md)：西洋固定恒星赤纬平行/反平行
- [ADR-0270](docs/adr/0270-western-fixed-star-pair-declination-aspects.md)：西洋固定恒星之间赤纬平行/反平行
- [ADR-0271](docs/adr/0271-western-house-cusp-antiscia.md)：西洋宫头映点与对映点
- [ADR-0272](docs/adr/0272-western-antiscion-aspects.md)：西洋映点/对映点相位
- [ADR-0273](docs/adr/0273-western-apparent-solar-time.md)：西洋真太阳时（视太阳时）
- [ADR-0274](docs/adr/0274-western-mean-solar-time-equation-of-time.md)：西洋平太阳时与均时差
- [ADR-0275](docs/adr/0275-western-house-cusp-antiscion-aspects.md)：西洋宫头映点/对映点相位
- [ADR-0276](docs/adr/0276-western-house-cusp-declination.md)：西洋宫头赤纬与宫头赤纬相位
- [ADR-0277](docs/adr/0277-local-time-rule-conversion.md)：本地时区与夏令时规则的民用时换算
- [ADR-0278](docs/adr/0278-western-fixed-month-profections.md)：西洋固定月长（28 天）小限
- [ADR-0279](docs/adr/0279-western-fixed-star-latitude-aspects.md)：西洋固定恒星黄纬平行/反平行
- [ADR-0280](docs/adr/0280-western-apc-house-system.md)：西洋宫制 APC（Ascendant Parallel Circle）
- [ADR-0281](docs/adr/0281-western-natural-gradient-house-system.md)：西洋宫制 Natural Gradient（自然梯度）
- [ADR-0287](docs/adr/0287-western-gauquelin-sectors.md)：西洋高奎林 36 扇区（Gauquelin sectors）
- [ADR-0298](docs/adr/0298-western-gauquelin-sector-classification-statistics.md)：西洋高奎林 36 扇区的正区/中性区分区与盘级统计
- [ADR-0282](docs/adr/0282-western-fixed-day-profections.md)：西洋固定日长（一日一宫）小限
- [ADR-0283](docs/adr/0283-western-fixed-star-heliacal-events.md)：西洋固定恒星偕日升/偕日没
- [ADR-0284](docs/adr/0284-western-fixed-star-heliacal-conjunctions.md)：西洋固定恒星偕日合
- [ADR-0285](docs/adr/0285-western-fixed-star-phased-aspects.md)：西洋固定恒星入相/出相
- [ADR-0289](docs/adr/0289-western-fixed-star-angle-phased-aspects.md)：西洋固定恒星与上升/中天入相/出相
- [ADR-0292](docs/adr/0292-western-fixed-star-cusp-phased-aspects.md)：西洋固定恒星与十二宫宫头入相/出相
- [ADR-0294](docs/adr/0294-western-fixed-star-pair-phased-aspects.md)：西洋固定恒星两两入相/出相相位
- [ADR-0295](docs/adr/0295-qizheng-iana-tzif-time-zone-adapter.md)：IANA TZif 时区数据适配
- [ADR-0286](docs/adr/0286-western-fixed-star-solar-deflection.md)：西洋固定恒星视位置太阳引力偏折
- [ADR-0252](docs/adr/0252-western-extended-midpoint-to-midpoint-aspects.md)：西洋扩展中点与中点相位
- [ADR-0253](docs/adr/0253-western-astrocartography-place-proximities.md)：西洋占星地理线地点最近距离
- [ADR-0299](docs/adr/0299-western-astrocartography-time-windows.md)：占星地理线本地成角时间窗
- [ADR-0257](docs/adr/0257-map-projection.md)：地图投影（等距圆柱/墨卡托）供 ACG 线使用
- [ADR-0254](docs/adr/0254-western-midpoint-to-midpoint-opposite-pole.md)：西洋中点与中点相位的 opposite 极点
- [ADR-0255](docs/adr/0255-western-primary-direction-in-zodiaco.md)：西洋主限黄道投影（in zodiaco）
- [ADR-0199](docs/adr/0199-western-dial90-midpoint-tree.md)：西洋 90°盘与中点树
- [ADR-0200](docs/adr/0200-western-phased-aspects-body-orbs.md)：西洋星体容许度与入相/出相分析
- [ADR-0201](docs/adr/0201-western-astrocartography-lines.md)：西洋占星地理线
- [ADR-0202](docs/adr/0202-western-primary-direction-arcs.md)：西洋主限：十曜至四角点弧方向
- [ADR-0203](docs/adr/0203-western-tertiary-ii-minor-progressions.md)：西洋 T II/minor 推运
- [ADR-0204](docs/adr/0204-western-tertiary-ii-progression-range-search.md)：西洋 T II/minor 推运相位范围搜索
- [ADR-0205](docs/adr/0205-western-profections-thirteen-divisions.md)：西洋小限十三等分月/日
- [ADR-0206](docs/adr/0206-western-fixed-star-rise-set.md)：西洋固定恒星每日升落与中天
- [ADR-0207](docs/adr/0207-western-fixed-star-aspects.md)：西洋固定恒星非合相相位
- [ADR-0208](docs/adr/0208-western-fixed-star-pair-aspects.md)：西洋固定恒星之间相位
- [ADR-0209](docs/adr/0209-western-solar-profections.md)：西洋太阳返照年/月小限
- [ADR-0210](docs/adr/0210-western-midpoint-dials-45-225.md)：西洋 45°/22.5°折叠中点盘
- [ADR-0211](docs/adr/0211-western-midpoint-opposite-aspects.md)：西洋中点对点独立相位
- [ADR-0212](docs/adr/0212-western-firdaria-ab-subperiods.md)：西洋法达 AB 比例子周期
- [ADR-0213](docs/adr/0213-western-local-space-lines.md)：西洋地方空间线
- [ADR-0214](docs/adr/0214-western-parans.md)：西洋 Parans（同时成角）
- [ADR-0215](docs/adr/0215-western-auxiliary-points.md)：西洋辅助点（宿命点/反宿命点/东升点/西降点）
- [ADR-0216](docs/adr/0216-ayanamsa-sidereal-zodiac.md)：恒星黄道 ayanamsa（Fagan/Bradley、Lahiri）
- [ADR-0430](docs/adr/0430-ayanamsa-custom-anchor.md)：恒星黄道用户自定义 ayanamsa 锚点
- [ADR-0451](docs/adr/0451-western-sidereal-anchor-chart-options.md)：恒星黄道自定义锚点接入 SiderealOptions 与 Chart 构建
- [ADR-0452](docs/adr/0452-app-anchored-sidereal-view-lap-state.md)：应用自定义 ayanamsa 锚点视图、启动选项与只读 LAP 语义状态
- [ADR-0453](docs/adr/0453-western-house-cusp-phased-aspects.md)：西洋十二宫头之间的入相/出相相位
- [ADR-0454](docs/adr/0454-app-house-cusp-phased-aspect-view-lap-state.md)：应用宫头之间入相/出相语义视图及只读 LAP 语义状态
- [ADR-0455](docs/adr/0455-western-primary-direction-time-key.md)：西洋主限时间键具名枚举、选项工厂与应用选项回显
- [ADR-0456](docs/adr/0456-western-primary-direction-cardan-time-key.md)：西洋主限 Cardan 时间键
- [ADR-0457](docs/adr/0457-app-primary-angle-years-view-lap-state.md)：应用主限四角方向年数与符号 TDB 日期视图
- [ADR-0458](docs/adr/0458-western-primary-direction-from-fixed-stars.md)：西洋主限固定恒星至四角点
- [ADR-0459](docs/adr/0459-app-fixed-star-angle-primary-directions-view-lap-state.md)：应用固定恒星至四角点主限语义视图及只读 LAP 状态
- [ADR-0460](docs/adr/0460-western-primary-direction-between-fixed-stars.md)：西洋主限固定恒星之间（Placidus 比例半日弧）
- [ADR-0461](docs/adr/0461-app-fixed-star-pair-primary-directions-view-lap-state.md)：应用固定恒星之间主限语义视图及只读 LAP 状态
- [ADR-0462](docs/adr/0462-western-primary-direction-fixed-stars-to-house-cusps.md)：西洋主限固定恒星至十二宫头
- [ADR-0463](docs/adr/0463-app-fixed-star-cusp-primary-directions-view-lap-state.md)：应用固定恒星至十二宫头主限语义视图及只读 LAP 状态
- [ADR-0464](docs/adr/0464-western-primary-direction-fixed-stars-to-hermetic-lots.md)：西洋主限固定恒星至七赫尔墨斯点
- [ADR-0465](docs/adr/0465-app-fixed-star-lot-primary-directions-view-lap-state.md)：应用固定恒星至七赫尔墨斯点主限语义视图及只读 LAP 状态
- [ADR-0466](docs/adr/0466-qizheng-earth-orientation-tyme4cpp.md)：地球定向与恒星时下沉 tyme4cpp 1.6.0
- [ADR-0467](docs/adr/0467-western-ayanamsa-krishnamurti.md)：西洋恒星黄道新增 Krishnamurti（KP）体系
- [ADR-0468](docs/adr/0468-western-primary-direction-fixed-stars-to-auxiliary-points.md)：西洋主限固定恒星至四辅助点
- [ADR-0469](docs/adr/0469-app-fixed-star-auxiliary-point-directions-view-lap-state.md)：应用固定恒星至四辅助点主限语义视图及只读 LAP 状态
- [ADR-0470](docs/adr/0470-western-ayanamsa-raman.md)：西洋恒星黄道新增 Raman 体系
- [ADR-0471](docs/adr/0471-western-primary-direction-fixed-stars-to-midpoints.md)：西洋主限固定恒星至本命中点
- [ADR-0472](docs/adr/0472-app-fixed-star-midpoint-directions-view-lap-state.md)：应用固定恒星至本命中点主限语义视图及只读 LAP 状态
- [ADR-0473](docs/adr/0473-western-ayanamsa-yukteshwar.md)：西洋恒星黄道新增 Yukteshwar 体系
- [ADR-0474](docs/adr/0474-western-primary-direction-fixed-stars-to-antiscia.md)：西洋主限固定恒星至映点与对映点
- [ADR-0475](docs/adr/0475-app-fixed-star-antiscion-directions-view-lap-state.md)：应用固定恒星至映点与对映点主限语义视图及只读 LAP 状态
- [ADR-0476](docs/adr/0476-western-primary-direction-fixed-stars-to-house-cusp-antiscia.md)：西洋主限固定恒星至十二宫头映点与对映点
- [ADR-0477](docs/adr/0477-app-fixed-star-house-cusp-antiscion-directions-view-lap-state.md)：应用固定恒星至十二宫头映点与对映点主限语义视图及只读 LAP 状态
- [ADR-0478](docs/adr/0478-western-primary-direction-fixed-stars-to-lunar-points.md)：西洋主限固定恒星至六月球虚点
- [ADR-0479](docs/adr/0479-app-fixed-star-lunar-point-directions-view-lap-state.md)：应用固定恒星至六月球虚点主限语义视图及只读 LAP 状态
- [ADR-0480](docs/adr/0480-app-primary-directions-summary-fixed-star-families.md)：应用主限方向汇总加入固定恒星方向族
- [ADR-0481](docs/adr/0481-western-ayanamsa-usha-shashi.md)：西洋恒星黄道新增 Usha/Shashi 体系
- [ADR-0482](docs/adr/0482-western-chart-point-aspects.md)：西洋角度参与黄经相位
- [ADR-0483](docs/adr/0483-app-chart-point-aspects-view-lap-state.md)：应用角度参与黄经相位语义视图及只读 LAP 状态
- [ADR-0484](docs/adr/0484-western-house-cusp-aspects.md)：西洋宫头参与黄经相位
- [ADR-0485](docs/adr/0485-app-house-cusp-aspects-view-lap-state.md)：应用宫头参与黄经相位语义视图及只读 LAP 状态
- [ADR-0486](docs/adr/0486-western-ayanamsa-deluce.md)：西洋恒星黄道新增 De Luce 体系
- [ADR-0487](docs/adr/0487-western-transit-angle-aspect-search.md)：西洋流年角度相位范围搜索
- [ADR-0488](docs/adr/0488-app-transit-angle-aspects-view-lap-state.md)：应用流年角度相位语义视图及只读 LAP 状态
- [ADR-0489](docs/adr/0489-western-ayanamsa-hipparchos.md)：西洋恒星黄道新增 Hipparchos 体系
- [ADR-0494](docs/adr/0494-western-ayanamsa-sassanian.md)：西洋恒星黄道新增 Sassanian 体系
- [ADR-0495](docs/adr/0495-western-lunar-point-aspects.md)：西洋月球虚点参与黄经相位
- [ADR-0496](docs/adr/0496-app-lunar-point-aspects-view-lap-state.md)：应用月球虚点相位语义视图及只读 LAP 状态
- [ADR-0497](docs/adr/0497-western-hermetic-lot-aspects.md)：西洋七赫尔墨斯点参与黄经相位
- [ADR-0498](docs/adr/0498-app-hermetic-lot-aspects-view-lap-state.md)：应用七赫尔墨斯点相位语义视图及只读 LAP 状态
- [ADR-0499](docs/adr/0499-western-auxiliary-point-aspects.md)：西洋四辅助点参与黄经相位
- [ADR-0500](docs/adr/0500-app-auxiliary-point-aspects-view-lap-state.md)：应用四辅助点相位语义视图及只读 LAP 状态
- [ADR-0501](docs/adr/0501-western-ayanamsa-babylonian-britton.md)：西洋恒星黄道新增 Babylonian/Britton 体系
- [ADR-0502](docs/adr/0502-western-ayanamsa-vettius-valens.md)：西洋恒星黄道新增 Vettius Valens 体系
- [ADR-0503](docs/adr/0503-western-ayanamsa-indian-499ce.md)：西洋恒星黄道新增 499 CE 印度六个体系
- [ADR-0504](docs/adr/0504-western-ayanamsa-babylonian-reconstructions.md)：西洋恒星黄道新增巴比伦黄道零点六体系
- [ADR-0505](docs/adr/0505-western-horizontal-house-system.md)：西洋 Horizontal（Azimuthal）宫制
- [ADR-0506](docs/adr/0506-western-ayanamsa-remaining-anchors.md)：西洋恒星黄道新增剩余有锚点体系
- [ADR-0507](docs/adr/0507-western-named-true-ayanamsas.md)：西洋恒星黄道命名动态 ayanamsa（真 Citra 与真 Mula）
- [ADR-0508](docs/adr/0508-western-true-revati-pushya-ayanamsas.md)：西洋恒星黄道命名动态 ayanamsa（真 Revati 与真 Pushya）
- [ADR-0509](docs/adr/0509-western-galactic-center-ayanamsas.md)：西洋恒星黄道银心动态 ayanamsa（四个银心口径）
- [ADR-0510](docs/adr/0510-western-galactic-equator-ayanamsas.md)：西洋恒星黄道银道面动态 ayanamsa（IAU 1958、2010 银极、Ardra）
- [ADR-0511](docs/adr/0511-western-ayanamsa-final-three.md)：西洋恒星黄道补齐 Swiss 剩余三体系（Djwhal Khul、J.N. Bhasin、True Sheoran）
- [ADR-0512](docs/adr/0512-western-named-dynamic-ayanamsa-entry.md)：命名动态 ayanamsa 统一入口与整盘换算
- [ADR-0513](docs/adr/0513-app-named-dynamic-ayanamsa-view-lap-state.md)：应用命名动态 ayanamsa 启动选项与只读 LAP 状态
- [ADR-0514](docs/adr/0514-western-sunshine-treindl-house-system.md)：西洋 Sunshine（Treindl）宫制与带太阳赤纬的宫头重载
- [ADR-0515](docs/adr/0515-western-sunshine-chart-integration.md)：西洋 Sunshine 宫制接入 build_chart（自动求太阳视赤纬）
- [ADR-0516](docs/adr/0516-western-sunshine-cusp-phased-aspects.md)：西洋 Sunshine 宫头入相/出相（provider 重载与固定恒星）
- [ADR-0517](docs/adr/0517-western-sunshine-makransky-house-system.md)：西洋 Sunshine（Makransky）宫制变体
- [ADR-0518](docs/adr/0518-app-house-system-options-and-cusp-view.md)：应用宫制启动选项扩展到全部 24 种与宫头相位 provider 视图
- [ADR-0519](docs/adr/0519-western-polar-ascendant-correction.md)：修正极区上升点与相关宫制轴线
- [ADR-0520](docs/adr/0520-western-polar-house-flips.md)：西洋宫制极区收尾（Campanus、Regiomontanus、Topocentric 与 APC）
- [ADR-0521](docs/adr/0521-western-apc-closed-form-and-placidus-polar.md)：西洋 APC 闭式实现与 Placidus 极圈拒绝
- [ADR-0522](docs/adr/0522-western-regiomontanus-primary-directions.md)：西洋 Regiomontanus 极球法星体间主限
- [ADR-0523](docs/adr/0523-western-regiomontanus-house-cusps.md)：西洋 Regiomontanus 极球法宫头主限
- [ADR-0524](docs/adr/0524-app-regiomontanus-directions-view-lap-state.md)：应用 Regiomontanus 主限视图与只读 LAP 状态
- [ADR-0525](docs/adr/0525-western-regiomontanus-hermetic-lots.md)：西洋 Regiomontanus 极球法七赫尔墨斯点主限
- [ADR-0526](docs/adr/0526-western-regiomontanus-auxiliary-points.md)：西洋 Regiomontanus 极球法四辅助点主限
- [ADR-0527](docs/adr/0527-western-regiomontanus-antiscia.md)：西洋 Regiomontanus 极球法映点与对映点主限
- [ADR-0528](docs/adr/0528-western-regiomontanus-house-cusp-antiscia.md)：西洋 Regiomontanus 极球法宫头映点与对映点主限
- [ADR-0529](docs/adr/0529-western-regiomontanus-lunar-points.md)：西洋 Regiomontanus 极球法月球虚点主限
- [ADR-0530](docs/adr/0530-western-regiomontanus-midpoints.md)：西洋 Regiomontanus 极球法本命中点主限
- [ADR-0531](docs/adr/0531-western-regiomontanus-extended-midpoints.md)：西洋 Regiomontanus 极球法扩展中点主限
- [ADR-0532](docs/adr/0532-app-regiomontanus-lunar-points-view-lap-state.md)：应用 Regiomontanus 月球虚点主限视图与只读 LAP 状态
- [ADR-0533](docs/adr/0533-app-regiomontanus-antiscion-view-lap-state.md)：应用 Regiomontanus 映点与对映点主限视图与只读 LAP 状态
- [ADR-0534](docs/adr/0534-app-regiomontanus-house-cusp-antiscion-view-lap-state.md)：应用 Regiomontanus 宫头映点与对映点主限视图与只读 LAP 状态
- [ADR-0535](docs/adr/0535-app-regiomontanus-lot-view-lap-state.md)：应用 Regiomontanus 七赫尔墨斯点主限视图与只读 LAP 状态
- [ADR-0536](docs/adr/0536-app-regiomontanus-auxiliary-point-view-lap-state.md)：应用 Regiomontanus 四辅助点主限视图与只读 LAP 状态
- [ADR-0537](docs/adr/0537-app-regiomontanus-midpoint-view-lap-state.md)：应用 Regiomontanus 本命中点主限视图与只读 LAP 状态
- [ADR-0538](docs/adr/0538-app-regiomontanus-extended-midpoint-view-lap-state.md)：应用 Regiomontanus 扩展中点主限视图与只读 LAP 状态
- [ADR-0539](docs/adr/0539-western-regiomontanus-fixed-stars.md)：西洋 Regiomontanus 极球法十曜至固定恒星主限
- [ADR-0540](docs/adr/0540-western-regiomontanus-fixed-stars-to-lots.md)：西洋 Regiomontanus 极球法固定恒星至七赫尔墨斯点主限
- [ADR-0541](docs/adr/0541-western-regiomontanus-fixed-stars-to-auxiliary-points.md)：西洋 Regiomontanus 极球法固定恒星至四辅助点主限
- [ADR-0542](docs/adr/0542-western-regiomontanus-fixed-stars-to-antiscia.md)：西洋 Regiomontanus 极球法固定恒星至映点与对映点主限
- [ADR-0543](docs/adr/0543-western-regiomontanus-fixed-stars-to-house-cusp-antiscia.md)：西洋 Regiomontanus 极球法固定恒星至十二宫头映点与对映点主限
- [ADR-0544](docs/adr/0544-western-regiomontanus-fixed-stars-to-lunar-points.md)：西洋 Regiomontanus 极球法固定恒星至六月球虚点主限
- [ADR-0545](docs/adr/0545-western-regiomontanus-fixed-stars-to-midpoints.md)：西洋 Regiomontanus 极球法固定恒星至本命中点主限
- [ADR-0546](docs/adr/0546-western-regiomontanus-fixed-stars-between.md)：西洋 Regiomontanus 极球法固定恒星之间主限
- [ADR-0547](docs/adr/0547-western-regiomontanus-fixed-stars-to-house-cusps.md)：西洋 Regiomontanus 极球法固定恒星至十二宫头主限
- [ADR-0548](docs/adr/0548-app-regiomontanus-fixed-star-view-lap-state.md)：应用 Regiomontanus 十曜至固定恒星主限视图与只读 LAP 状态
- [ADR-0549](docs/adr/0549-app-regiomontanus-fixed-star-lot-view-lap-state.md)：应用 Regiomontanus 固定恒星至七赫尔墨斯点主限视图与只读 LAP 状态
- [ADR-0550](docs/adr/0550-app-regiomontanus-fixed-star-auxiliary-point-view-lap-state.md)：应用 Regiomontanus 固定恒星至四辅助点主限视图与只读 LAP 状态
- [ADR-0551](docs/adr/0551-western-meridian-topocentric-koch-directions.md)：西洋 Meridian、Topocentric 与 Koch 星体间主限及视图/LAP 接入
- [ADR-0552](docs/adr/0552-western-true-solar-arc-key.md)：西洋真太阳弧（True Solar Arc in RA）主限时间键
- [ADR-0553](docs/adr/0553-western-planetary-motion-events.md)：行星入座与留（station）时刻搜索及视图/只读 LAP
- [ADR-0554](docs/adr/0554-western-term-distributions.md)：西洋界限分布（distributions through the bounds）
- [ADR-0555](docs/adr/0555-western-meridian-topocentric-koch-cusp-directions.md)：西洋 Meridian、Topocentric 与 Koch 十曜至十二宫头主限
- [ADR-0556](docs/adr/0556-qizheng-sunset-moonrise-self-palace.md)：七政四余日落身宫法与月出身宫法
- [ADR-0557](docs/adr/0557-qizheng-house-lords.md)：七政十二人事宫宫主星与宫主飞入宫派生 API
- [ADR-0558](docs/adr/0558-shoushi-equatorial-mansion-widths.md)：授时历古赤道宿度表接入与查询 API
- [ADR-0559](docs/adr/0559-four-pillars-shensha-huayao-bridge.md)：四柱历法层桥接神煞与化曜输入 API
- [ADR-0560](docs/adr/0560-western-circumambulations-through-bounds.md)：西洋界限绕行（circumambulations through the bounds）
- [ADR-0561](docs/adr/0561-upstream-libliui-lap03-adaptation.md)：上游 libliui 大改（LAP 0.3、SOVERSION 3 与日志库独立）适配
- [ADR-0562](docs/adr/0562-western-traditional-lots-biruni.md)：固定传统阿拉伯点表（Al-Biruni §476 精选 28 项）
- [ADR-0563](docs/adr/0563-western-meridian-topocentric-koch-lot-directions.md)：Meridian、Topocentric 与 Koch 十曜至七赫尔墨斯点主限
- [ADR-0564](docs/adr/0564-western-meridian-topocentric-koch-auxiliary-point-directions.md)：Meridian、Topocentric 与 Koch 十曜至四辅助点主限
- [ADR-0565](docs/adr/0565-western-meridian-topocentric-koch-antiscia-directions.md)：Meridian、Topocentric 与 Koch 十曜至十曜映点主限
- [ADR-0566](docs/adr/0566-western-meridian-topocentric-koch-midpoint-directions.md)：Meridian、Topocentric 与 Koch 十曜至本命中点主限
- [ADR-0567](docs/adr/0567-western-meridian-topocentric-koch-house-cusp-antiscia-directions.md)：Meridian、Topocentric 与 Koch 十曜至十二宫头映点主限
- [ADR-0568](docs/adr/0568-western-meridian-topocentric-koch-extended-midpoint-directions.md)：Meridian、Topocentric 与 Koch 十曜至扩展中点主限
- [ADR-0569](docs/adr/0569-western-meridian-topocentric-koch-lunar-point-directions.md)：Meridian、Topocentric 与 Koch 十曜至六月球虚点主限
- [ADR-0570](docs/adr/0570-western-meridian-topocentric-koch-fixed-star-directions.md)：Meridian、Topocentric 与 Koch 十曜至固定恒星主限
- [ADR-0571](docs/adr/0571-iana-time-zone-name-and-astro-jd-bridge.md)：IANA 时区名安全解析、时区枚举与本地/儒略日天文时间桥接
- [ADR-0572](docs/adr/0572-four-pillars-time-zone-and-solar-time-basis.md)：四柱多时区/夏令时与地方平/真太阳时时间基准桥
- [ADR-0573](docs/adr/0573-solar-term-moments-and-intervals.md)：通用二十四节气精确时刻与节气区间查询
- [ADR-0574](docs/adr/0574-dayun-onset-and-cycles.md)：八字大运起运折算与六十甲子序列（数节精确时刻驱动）
- [ADR-0575](docs/adr/0575-topocentric-geometric-parallax-and-elevation.md)：Topocentric 地面几何视差改正与观测者高程 API
- [ADR-0576](docs/adr/0576-refraction-and-diurnal-aberration-chain.md)：大气折射、周日光行差与地面完整观测位置链
- [ADR-0577](docs/adr/0577-four-pillars-ten-gods-and-hidden-stems.md)：八字十神与地支本气/藏干十神查询
- [ADR-0578](docs/adr/0578-ganzhi-relations-and-nayin-names.md)：干支五合/合冲会害刑与六十甲子纳音专名查询
- [ADR-0579](docs/adr/0579-western-astrocartography-crossings.md)：ACG 地理线交点（Crossings）精确解析求根与只读 LAP
- [ADR-0580](docs/adr/0580-ganzhi-nature-and-stem-longevity.md)：干支五行阴阳属性与十干十二长生（双显式规则）
- [ADR-0581](docs/adr/0581-suyao-27-mansion-three-nine-and-birth-mansion.md)：《宿曜经》二十七宿（除牛）三九关系与农历本命宿/值日宿
- [ADR-0582](docs/adr/0582-planetary-sun-conjunctions-elongation-events.md)：行星合日/冲日、内行星上合/下合与日月朔望精确搜索（黄经/赤经双口径）
- [ADR-0583](docs/adr/0583-planetary-phase-and-greatest-elongation.md)：行星距角/圆面相位/视直径与内行星东西大距双口径搜索
- [ADR-0584](docs/adr/0584-ziping-shensha-separate-from-qizheng-99-tables.md)：子平四柱神煞（与七政 99 神煞分离）及双口径起查汇总
- [ADR-0585](docs/adr/0585-stem-roots-and-hidden-stem-exposure.md)：天干通根与地支藏干透出客观结构查询
- [ADR-0490](docs/adr/0490-western-transit-house-cusp-aspect-search.md)：西洋流年宫头相位范围搜索
- [ADR-0491](docs/adr/0491-app-transit-house-cusp-aspects-view-lap-state.md)：应用流年宫头相位语义视图及只读 LAP 状态
- [ADR-0492](docs/adr/0492-western-transit-pair-aspect-search.md)：西洋流年星体之间相位范围搜索
- [ADR-0493](docs/adr/0493-app-transit-pair-aspects-view-lap-state.md)：应用流年星体之间相位语义视图及只读 LAP 状态
- [ADR-0442](docs/adr/0442-western-spica-defined-ayanamsa.md)：恒星黄道角宿一（Spica）定义动态 ayanamsa 与 Spica 恒星黄道盘
- [ADR-0448](docs/adr/0448-western-star-defined-ayanamsa.md)：恒星黄道通用恒星定义动态 ayanamsa
- [ADR-0449](docs/adr/0449-app-star-defined-sidereal-view.md)：应用通用恒星定义动态 ayanamsa 的参数化语义视图
- [ADR-0450](docs/adr/0450-app-star-defined-ayanamsa-option-lap-state.md)：应用通用恒星定义动态 ayanamsa 的启动选项与只读 LAP 语义状态
- [ADR-0443](docs/adr/0443-app-spica-sidereal-view-lap-state.md)：应用 Spica 定义动态 ayanamsa 恒星黄道视图及只读 LAP 语义状态
- [ADR-0217](docs/adr/0217-western-solar-proximity.md)：西洋太阳附近状态（日核、焦伤与光束下）
- [ADR-0218](docs/adr/0218-western-void-of-course-moon.md)：西洋月空亡（传统/现代范围）
- [ADR-0219](docs/adr/0219-western-planetary-joys-and-sect.md)：西洋喜乐宫与昼夜宗派
- [ADR-0221](docs/adr/0221-western-halb-hayz.md)：西洋宗派半球与 hayz
- [ADR-0222](docs/adr/0222-western-planetary-phases.md)：西洋行星黄经相位（oriental/occidental）
- [ADR-0223](docs/adr/0223-western-accidental-dignities.md)：西洋偶然尊贵基础评分
- [ADR-0224](docs/adr/0224-western-accidental-aspects-besieging.md)：西洋偶然尊贵的吉凶星部分相成相与火土夹宫
- [ADR-0225](docs/adr/0225-western-dignity-totals.md)：西洋尊贵合计（必然、互容与偶然）
- [ADR-0226](docs/adr/0226-western-degree-and-house-almutens.md)：西洋任意度数、中天与宫头宫神星
- [ADR-0227](docs/adr/0227-western-ephemeris-accidental-dignities.md)：西洋偶然尊贵的星历扩展（月球交点与固定恒星合相）
- [ADR-0228](docs/adr/0228-western-void-of-course-lilly-orb.md)：西洋月空亡的 Lilly 容许度变体
- [ADR-0229](docs/adr/0229-western-ephemeris-dignity-totals.md)：西洋星历层尊贵合计
- [ADR-0230](docs/adr/0230-western-benefic-besiegement.md)：西洋吉星围合
- [ADR-0231](docs/adr/0231-western-sidereal-chart.md)：西洋恒星黄道接入 Chart
- [ADR-0232](docs/adr/0232-western-chart-options-sidereal-mode.md)：恒星黄道选项接入 ChartOptions 与 build_chart
- [ADR-0233](docs/adr/0233-western-al-biruni-besiegement.md)：西洋 al-Biruni 围合
- [ADR-0234](docs/adr/0234-western-al-biruni-ray-besiegement.md)：西洋 al-Biruni 光线围困
- [ADR-0235](docs/adr/0235-western-enclosure-interventions.md)：西洋围困干预
- [ADR-0236](docs/adr/0236-western-containment.md)：西洋遏制
- [ADR-0237](docs/adr/0237-western-unmitigated-besiegements.md)：西洋未受干预的身体围困
- [ADR-0220](docs/adr/0220-western-true-lilith-and-perigee.md)：西洋真莉莉丝与月球近地点
- [ADR-0127](docs/adr/0127-qizheng-star-pattern-ring-tip.md)：七政星格外环标签点击提示
- [ADR-0128](docs/adr/0128-qizheng-shensha-ring-tip.md)：七政神煞环标签点击提示
- [ADR-0129](docs/adr/0129-qizheng-flow-shensha-ring-tip.md)：七政流年神煞环标签点击提示
- [ADR-0130](docs/adr/0130-qizheng-limit-ring-tip.md)：七政大限起岁环标签点击提示
- [ADR-0131](docs/adr/0131-qizheng-mansion-band-tip.md)：七政二十八宿带点击提示
- [ADR-0132](docs/adr/0132-qizheng-house-ring-tip.md)：七政十二宫环标签点击提示
- [ADR-0133](docs/adr/0133-qizheng-body-label-tip.md)：七政星名标签点击提示
- [ADR-0134](docs/adr/0134-qizheng-center-tip.md)：七政中心摘要点击提示
- [docs/EPHEMERIS-DATA.md](docs/EPHEMERIS-DATA.md)：JPL DE 数据的本地获取、范围与校验
- [docs/GOODSTAR-DATA.md](docs/GOODSTAR-DATA.md)：GoodStar 数据（宿度、距星、量天尺、起法、庙旺、恩难、大限、化曜、神煞、星格；ΔT 年表已迁移到 tyme4cpp）的来源、许可与修改记录
- [docs/MANSIONS.md](docs/MANSIONS.md)：二十八宿宿度、距星位置、数据口径与精度边界
- [docs/LIFE.md](docs/LIFE.md)：十二宫过宫、命宫、命度与量天尺、命身宫度摘要口径
- [docs/HOUSES.md](docs/HOUSES.md)：十二人事宫的宫名、宫序与 API
- [docs/SELF.md](docs/SELF.md)：身宫取法、身度口径、公式与验证
- [docs/DIGNITY.md](docs/DIGNITY.md)：庙旺六状态、独立升殿、查表 API 与多状态语义
- [docs/HELPERS.md](docs/HELPERS.md)：恩难表、四余随正曜与 API 边界
- [docs/WUXING.md](docs/WUXING.md)：五行相生/相克、五曜四余五行与命宫恩用仇难
- [docs/LIMITS.md](docs/LIMITS.md)：大限年数、起岁、虚岁区间、小限、宫界边界与 API
- [docs/HUAYAO.md](docs/HUAYAO.md)：化曜、六十甲子纳音与显式四柱输入
- [docs/SHENSHA.md](docs/SHENSHA.md)：神煞 99 表、七条规则、干神/卦气与未实现边界
- [docs/STAR_PATTERNS.md](docs/STAR_PATTERNS.md)：星格数据来源、当前 144 条命名规则与 244 个参数化展开、API 与未实现边界
- [docs/SIZHU.md](docs/SIZHU.md)：四柱、节气月、晚子时口径与验证
- [docs/ZIQI.md](docs/ZIQI.md)：紫气推算、时间尺度与验证边界
- [docs/CHART.md](docs/CHART.md)：最小排盘对象、四余组合与输入边界
- [docs/APP.md](docs/APP.md)：libliui 应用首版、构建运行、界面口径与限制
- [docs/JAVA-RENDERING.md](docs/JAVA-RENDERING.md)：Java 版 Moira 排盘渲染的行为参考与对齐状态
- [docs/LAP.md](docs/LAP.md)：应用 LAP 启动、语义对象、命令、输入注入与截图
- [docs/WESTERN.md](docs/WESTERN.md)：西洋占星共享基础、恒星时、恒星黄道 ayanamsa、Chart 恒星黄道化与 ChartOptions/build_chart 恒星模式、上升/中天、宫位制、本命盘、星体容许度与入相/出相、重置盘、戴维森时空盘、马盘、返照时刻、流年叠盘与相位范围搜索、次限推运时间键与相位搜索、三限推运 T I/T II/minor 时间键与 T I/T II 相位搜索、次限/三限/T II 推运盘构建（星历目标）、主限：十曜至四角点（in-mundo 与 in-zodiaco）、行星至行星（Placidus 比例半日弧）、关系盘与组合中点盘（含参考地点宫头法）、固定恒星目录、视位置、盘点/恒星之间黄经相位与合相接触、每日升落/中天（星历目标）、90°盘与中点树、45°/22.5°折叠盘、扩展 45°/22.5°折叠盘、扩展中点表与扩展中点相位、中点与中点相位（含 opposite 极点选项）、扩展中点与中点相位（含 opposite 极点选项）、扩展 90°盘与中点树、中点对点独立相位、法达（含 AB 比例子周期、节点主周期细分与第三层细分）、占星地理线、地理线地点最近距离、地图投影（等距圆柱/墨卡托）、地方空间线、Parans（同时成角）、Parans 纬度带（与经度无关）、Parans 纬度带地点筛选、辅助点（宿命点/反宿命点/东升点/西降点）、太阳附近状态（日核/焦伤/光束下）、月空亡（传统/现代范围、Lilly 容许度、分离与半容许度变体）、吉星围合（金星/木星）、al-Biruni 围合（同星座/相邻星座）与光线围困、围困干预、遏制、围攻虐待、喜乐宫与昼夜宗派、宗派半球与 hayz、行星黄经相位（oriental/occidental）、偶然尊贵基础评分与扩展、偶然尊贵星历扩展（节点与固定恒星合相）、星历层尊贵合计、尊贵合计、任意度数/中天/宫头宫神星、真莉莉丝与平/真近地点、龙首盘与泛音盘、太阳出没与行星时（星历目标）、月相时刻、月相照明、月食几何（含影锥模型选项与应用 Danjon 只读对照）、月食接触时刻、日食几何（含全局接触）、月食地点可见性（星历目标）、日食本地见食（星历目标）、星体升落与中天（星历目标）、小限（十二/十三等分、太阳返照年/30°月）与中世纪连续小限、精确相位搜索、整盘旋转点列表、上升/中天、福点/精神点与七赫尔墨斯点精确相位搜索领域与应用返照/流年/推运/组合盘/关系盘/比较盘
- [docs/ASTRONOMY.md](docs/ASTRONOMY.md)：当前天文归算范围、公式与精度边界
- [NOTICE.md](NOTICE.md)：第三方来源与许可

## 与 Moira 的关系

Moira 是功能调研与行为对照参考，不是本项目的代码或数据上游。本项目按公共
天文学标准、公开星历与本工程自行定义的接口重新实现；不复制 Moira Java、
`moira_s.prop` 整表或其 GPL 基线数据。

应用整页界面的信息密度与环绕盘面的组织方式参考了 Moira 的“高分辨率用户
界面”排版；界面代码、Canvas 绘制与坐标均由本仓库基于 libliui 重新实现，
未复制其 Java/SWT 代码、GPL 图表资源或数据表。

---

**立场声明：关于 AI 使用与 Anthropic**

本项目欢迎开放地学习、使用、修改与分发，也欢迎作为开放研究与训练材料；现有 MIT 许可证不变。

本项目维护者（wrz1911 / 地天泰）反对 Anthropic 近期成批收购并销毁实体书用于 AI 训练、同时限制外部用户开展 LLM 预训练研究却对自身内部模型豁免的做法，也不欢迎 Anthropic 及其关联方使用本项目内容进行训练、评估、蒸馏或类似用途。相关社区讨论与许可证见 [MITNC（MIT + NO CLAUDE）](https://github.com/the-shop/mitnc)。

> 本段仅为维护者的立场声明，不是许可证的附加条件，也不改变 MIT 许可证授予任何人的权利。
