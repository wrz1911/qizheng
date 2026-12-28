# ADR-0517：西洋 Sunshine（Makransky）宫制变体

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：`include/qizheng/western.hpp` 的 `HouseSystem`
  末尾追加 `SunshineMakransky`；`src/western.cpp` 的四参重载对
  `SunshineTreindl` 与 `SunshineMakransky` 都返回需要太阳赤纬的错误，
  五参重载增加 Makransky 分支 `sunshine_makransky_house_cusps`（内部辅助
  `sunshine_makransky_cusp_from_w` 与度三角辅助）；`build_chart`、
  `house_cusp_phased_aspects` 的 provider 重载与
  `fixed_star_cusp_phased_aspects` 均把两种 Sunshine 都视为需要太阳赤纬；
  `app/src/western_view_model.cpp` 仅补名称 `Sunshine (Makransky)`；
  `tests/western_test.cpp` 增加 Swiss Ephemeris 2.10.03 'i' 参考样本、
  `build_chart` 桩测试与 provider 宫头相位路径测试，
  `tests/chart_jpl_test.cpp` 增加真实 DE440s 集成测试；不改应用
  `--house-system`、LAP、页面、`Chart`、`ChartOptions` 或既有宫制行为
- 范围：`include/qizheng/western.hpp`、`src/western.cpp`、
  `include/qizheng/western_stars.hpp`、`src/ephemeris/western_stars.cpp`、
  `app/src/western_view_model.cpp`、`tests/western_test.cpp`、
  `tests/chart_jpl_test.cpp`、`docs/WESTERN.md`、`docs/THIRD-PARTY-GAP.md`、
  `README.md`、`AGENTS.md`；不新增公开函数或星历/数据/页面
- 承接：[ADR-0514](0514-western-sunshine-treindl-house-system.md)、
  [ADR-0515](0515-western-sunshine-chart-integration.md) 与
  [ADR-0516](0516-western-sunshine-cusp-phased-aspects.md)

## 背景

Sunshine 宫制（Bob Makransky 1988）有两个公开的数值解：Treindl 解
（`SunshineTreindl`，ADR-0514）与 Makransky 替代解（Swiss Ephemeris 的
'i'，本项目称 `SunshineMakransky`）。两者共享同一套昼/夜半日弧三等分
定义，但在高纬轴翻转、南纬与若干边界情况下结果不同。缺口清单的
“更多少见宫制”仍列该变体；补上它使 Sunshine 两种解在领域 API、
`build_chart` 与宫头入相/出相路径都可用。

## 决定

1. `HouseSystem` 末尾追加 `SunshineMakransky`。四参 `house_cusps` 对
   `SunshineTreindl` 与 `SunshineMakransky` 都返回
   `sunshine house cusps require solar declination`；五参重载按枚举分派
   （Treindl 走既有球面三角解，Makransky 走新实现），仅这两种宫制
   使用太阳赤纬，其余宫制忽略第五参并委托四参。
2. Makransky 解按 Swiss Ephemeris 2.10.03 'i' 的行为实现：
   - `|tan δ⊙ · tan φ| ≥ 1` 时返回错误（太阳在该纬度不升/不落）。
   - 昼/夜半日弧 `90° ± AD` 三等分，得到 2/3/5/6/8/9/11/12 宫头的偏移；
     `md` 为偏移绝对值，南纬时 `rah = 180° + rah`。
   - 对每个中间宫头按公开 Makransky 构造求 `a`/`b`/`c`/`f`/`zd`/`pole`/
     `q`/`w`，再用 `sunshine_makransky_cusp_from_w` 的 `w` 分支（含
     `w == 90°/270°`、`w == 180°`、`z == 90°` 与 `z > 90°`）求黄经。
   - 若 `normalize(上升 − 中天)` 为负，只翻转上升，中天保持不变；
     1/4/7/10 宫头分别为上升、中天+180°、上升+180°、中天。
   - 南半球在非 90°/270° 分支再对宫头加 180°。
3. `build_chart`、`house_cusp_phased_aspects` 的 provider 重载与
   `fixed_star_cusp_phased_aspects` 对两种 Sunshine 都按 provider 的
   太阳视黄经/黄纬与真黄赤交角求太阳视赤纬（`build_chart` 与无 provider
   宫头相位重载之外的情形见 ADR-0515/0516）；无 provider 重载与组合盘
   参考地点仍对二者返回明确错误。
4. 版本口径：以 Swiss Ephemeris 2.10.03 'i' 为开发期 oracle 并验证。
   上游 master 在南纬 `w=90°/270°` 与 `w=180°` 边界有后续修正，会与本
   实现不同；本项目以 2.10.03 为对照。算法依据公开方向与球面几何自行
   实现，不复制 Swiss 源码。
5. 应用仅补宫制名称映射 `Sunshine (Makransky)`；`--house-system`、输入
   面板选择器、LAP、页面仍只提供 Placidus/整宫制，未接入 Sunshine。

## 验证

- `tests/western_test.cpp`：9 组 Swiss 2.10.03 'i' 参考样本（LAST
  0/30/90/123.456/270/280.457，ε 23.4/23.44，纬度 −89/−30/0/40/58.5/80/89，
  太阳视赤纬 −20/0/10/20/23.44）逐项核对 12 宫头（阈值 `1e-6°`）；核对
  1/10/4/7 宫头与上升/中天（轴翻转时仅上升 +180°、中天不变）；四参调用、
  太阳赤纬 NaN/±90° 与 `|tan δ⊙ · tan φ| ≥ 1`（如 ±85°/10°）报错。
  `build_chart` 桩测试的 Makransky 盘与直接五参一致（1e-9°），provider
  宫头相位重载成功。
- `tests/chart_jpl_test.cpp` 真实 DE440s：Makransky 盘构建成功，
  `fixed_star_cusp_phased_aspects` 与 `house_cusp_phased_aspects` 的
  provider 重载均成功。
- 开发期以 5040 组网格（LAST 0..345 步长 15、纬度 −89..89 的 20 档、
  ε {23.44, 15}、太阳赤纬 {0, ±23.4, ±10}）与 pyswisseph 2.10.03 'i'
  对照：除 1344 组双方均报极区错误外全部一致，最大差约 1.0e-10°。
- 三套构建零告警；CTest 19/19、20/20、20/20（`qizheng.western` 2.18 秒、
  `qizheng.chart_jpl` 4.26 秒、`qizheng.app` 8.55 秒）；文档相对链接
  6521 个 0 缺失；`git diff --check` 与 LAP 冒烟通过。
- 兼容性：`HouseSystem` 末尾追加值不改变既有枚举数值与布局；四参对既有
  宫制不变；五参 Treindl 结果不变；仅新增 Makransky 分支。
