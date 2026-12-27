# ADR-0207：西洋固定恒星非合相相位

- 状态：已接受（2026-12-27）
- 实现状态（2026-12-27）：新增 `FixedStarAspectOptions`、
  `FixedStarAspect`、`FixedStarAspectSet` 与 `fixed_star_aspects`；
  新增内部共享 `src/western_aspect_core.hpp`，主盘与恒星相位共用同一
  相位表/容许度/最佳匹配；保留既有 `fixed_star_contacts`；不修改
  `Chart`、既有相位/接触语义、盘种、应用界面、LAP 或截图
- 后续扩展：[ADR-0208](0208-western-fixed-star-pair-aspects.md) 增加固定
  恒星之间黄经相位；共享相位核心继续复用
- 范围：`include/qizheng/western_stars.hpp`、
  `src/ephemeris/western_stars.cpp`、`src/western.cpp`、
  `src/western_aspect_core.hpp`、`tests/chart_jpl_test.cpp`、
  `docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、`README.md`、
  `AGENTS.md`；不新增星历、数据文件、依赖或页面
- 承接：[ADR-0192](0192-western-fixed-stars.md) 的固定恒星目录/视位置/
  合相接触、[ADR-0206](0206-western-fixed-star-rise-set.md) 的恒星每日
  升落，以及 [第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 20 域“恒星”
  的非合相相位缺口
- 决定：为固定恒星与十曜、上升、中天增加黄经相位（含合相），默认沿用
  现有主相位容许度；每对只报告一条最佳启用相位，不改变既有合相接触
  接口

## 背景

[第三方功能缺口对照](../THIRD-PARTY-GAP.md) 第 20 域已有固定恒星目录、
日期视位置、十曜/上升/中天黄经合相接触与每日升落，但明确不含非合相
相位。主盘相位已经有 11 种 `AspectKind`、按相位分层的 `AspectOrbs`
与“每对取最佳相位”的匹配规则；恒星相位没有理由另造一套角度或容许度
语义。

现有 `fixed_star_contacts` 只做合相，使用单一 `orb_deg`，语义清晰且
已有测试。本轮不改变它，而是新增通用 `fixed_star_aspects`；两者并存：
前者是合相专用入口，后者在统一容许度下做最佳相位匹配。

## 决定

1. 新增 `FixedStarAspectOptions { AspectOrbs aspect_orbs{}; }`，默认
   沿用 `AspectOrbs` 的五项主相位容许度；次相位在显式赋非负值后参与。
2. 新增 `FixedStarAspect`，保存恒星、锚点、相位类型、精确相位角、
   实际角距与 `orb_deg`；新增 `FixedStarAspectSet`，保存采用的
   `AspectOrbs` 与 `aspects`。
3. 新增 `fixed_star_aspects(provider, chart, options)`：
   - 恒星位置取 `chart.request.jd_tdb` 的 `fixed_star_position` 视黄经；
   - 锚点为十曜、上升与中天；
   - 对每个恒星/锚点对，在所有已启用相位中取
     `|实际角距 − 精确相位角|` 最小的一条，且不超过对应容许度；同差时
     按 `AspectKind` 的既定顺序取前者；
   - 只判断黄经相位，不判断黄纬、落宫、恒星之间相位或入相/出相；
     不修改 `Chart`；
   - 结果按恒星枚举序、再按锚点枚举序排列。
4. 新增内部 `qizheng::western::aspect_core` 共享头，包含相位表、
   `aspect_orb`、`valid_orb`、`validate_aspect_orbs`、`AspectMatch` 与
   `match_aspect`；`src/western.cpp` 改为引用该头，现有主盘/推运/返照/
   关系盘/相位搜索等调用语义不变；`fixed_star_aspects` 复用同一实现。
5. 非法 `AspectOrbs`、本命 TDB 非有限、十曜/上升/中天缺失或黄经非有限、
   provider 失败时返回错误，错误带 `fixed star aspects` 上下文。
6. 不实现恒星之间相位、更多恒星、恒星黄纬相位、入相/出相、按星等
   分级容许度、偕日升落、恒星环/页面或 LAP；不改变
   `fixed_star_contacts` 的合相语义与默认 1° 选项。

## 依据

- 固定恒星的 BSC5 子集、J2000 坐标/自行与日期视位置沿用
  [ADR-0192](0192-western-fixed-stars.md)，不新增数据；
- 11 种相位、`AspectOrbs` 默认值与最佳相位匹配沿用主盘既有定义
  （[ADR-0156](0156-western-secondary-aspects.md) 与
  `include/qizheng/western.hpp`）；本仓库只按既有公开相位角与容许度
  自行实现，不复制第三方代码、星表或相位表；
- 共用内部相位核心是仓库内重构，不构成新的公开相位 API，也不改变
  `kAspects` 的顺序与比较规则。

## 验证

- `qizheng.chart_jpl` 以真实 DE440s 构造 Regulus 已知相位盘：
  - 默认选项核对 Regulus 与太阳刑、月亮拱、水星六合、金星冲、火星合；
    与木星（30°）、上升（45°）、中天（135°）在默认次相位关闭时不报告；
  - 启用半六合、半刑、补八分相后，核对上述三对分别出现
    `SemiSextile`、`SemiSquare`、`Sesquiquadrate`；
  - 用独立相位表重算全部 60 恒星 × 12 锚点，逐项比较排序、类型、
    精确角、实际角距与 `orb_deg`；
  - 错误路径覆盖负/非有限次相位容忍度、非有限星体/上升/中天/本命 TDB
    与 provider 失败。
- 既有相位相关测试与主盘、推运、返照、关系盘、比较盘测试保持通过；
  共享相位核心抽取不改变 `fixed_star_contacts` 结果。
- 三套构建零警告、CTest（18/18、19/19、19/19）与全部 29 条 LAP 通过；
  本地 Markdown 链接无缺失，应用界面与截图未改动。

## 后果

- 第 20 域“恒星”增加非合相黄经相位（含合相），仍为“部分”；恒星之间
  相位、更多恒星、偕日升落/偕日合、恒星黄纬相位、入相/出相、恒星环/
  页面仍未实现；25 域总体计数保持**完整 8、部分 17、缺 0**；
- `fixed_star_contacts` 仍是合相专用入口，`fixed_star_aspects` 是通用
  相位入口；两者的容许度默认不同，调用方应按需求显式选择；
- 共享相位核心只在仓库内部使用；主盘与恒星相位共享相位表与最佳匹配
  规则，后续扩展相位表时应只改一处。

## 来源与边界

本 ADR 只使用公开 BSC5 恒星数据、既有主盘相位定义与本仓库内部相位
匹配规则。没有引入新的星历、数据表、表格、示例或运行时依赖；不声称与
任何商业软件的恒星相位相位角、容许度、排序或页面一致。
