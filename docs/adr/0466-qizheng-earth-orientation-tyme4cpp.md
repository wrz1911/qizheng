# ADR-0466：地球定向与恒星时下沉 tyme4cpp 1.6.0

- 状态：已接受（2026-12-28）
- 实现状态（2026-12-28）：tyme4cpp 1.6.0 新增公共模块
  `tyme/time/sidereal.h/.cpp`（`EarthOrientation`、`earth_orientation`、
  `local_apparent_sidereal_time_deg`），登记 `tyme/sources.cmake`、
  `tyme/tyme.h`、CMake 版本、`tests/sidereal_tests.cpp`、ABI 断言与文档；
  qizheng 的 `src/sidereal.cpp` 改为调用 `tyme::time` 的薄适配层，
  `include/qizheng/sidereal.hpp` 的公共 API/ABI 保持不变（仅更新注释）；
  不修改星历、盘种、界面或 LAP
- 范围：tyme4cpp（`tyme/time/sidereal.h/.cpp`、`tyme/sources.cmake`、
  `tyme/tyme.h`、`CMakeLists.txt`、`tests/sidereal_tests.cpp`、
  `tests/CMakeLists.txt`、`tests/abi_tests.cpp`、README/FORK/CHANGELOG/
  COMPATIBILITY/TIME-SCALES/REGRESSION-TEST-REPORT/AGENTS/tyme/README）与
  qizheng（`src/sidereal.cpp`、`include/qizheng/sidereal.hpp`、README、
  AGENTS、本 ADR）；不新增第三方数据、依赖或页面
- 承接：[ADR-0295](0295-qizheng-iana-tzif-time-zone-adapter.md) 的 TZif
  解析下沉模式、[ADR-0277](0277-local-time-rule-conversion.md) 的本地时区
  规则适配模式，以及 tyme4cpp 1.3.0 的 `tyme::time` 时间尺度模块

## 背景

`qizheng::earth_orientation` 由 UT1/TT 求 IAU 2006 ERA/GMST、IAU 2000B
章动与真黄赤交角、格林尼治视恒星时（含 Δψ cos ε 与 Ω/2Ω 主补充项），另
有地方视恒星时 `normalize(gast + 东经)`。它已是纯时间/天文几何组件，且
当前实现直接依赖 tyme4cpp 的 `tyme/core/nutation2000b.h`；qizheng 多个
模块（主限、宫头、恒星、ACG 等）共享它。按公共基础设施分工，将这个
组件下沉到 tyme4cpp 的 `tyme::time`，qizheng 只保留原有公共头与薄适配。

## 决定

1. tyme4cpp 1.6.0 新增 `tyme/time/sidereal.h/.cpp`：
   - `EarthOrientation`（`gmst_deg`、`gast_deg`、`true_obliquity_deg`）；
   - `earth_orientation(jd_ut1, jd_tt)`：GMST 用 IERS/IAU 2006 的 ERA
     多项式，章动调用 `tyme::nutation2000b`（IAU 2000B），视恒星时含
     Δψ cos ε 与 Ω/2Ω 主补充项；显式 UT1/TT，非有限输入返回错误
     `jd_ut1 and jd_tt must be finite`；GMST/GAST 归一到 [0,360)；
   - `local_apparent_sidereal_time_deg(gast_deg, east_longitude_deg)`：
     测站东经（东正西负）与 GAST 相加并归一到 [0,360)。
2. qizheng 的 `src/sidereal.cpp` 不再保留 IAU 多项式与章动实现，只把
   `qizheng::EarthOrientation`/`GeoLocation` 适配到 `tyme::time`；公开头
   `include/qizheng/sidereal.hpp` 的签名、结构布局、错误上下文与行为不变，
   只补一句实现来源说明。
3. tyme4cpp 版本升到 1.6.0；新增 `tests/sidereal_tests.cpp`（J2000/2025
   GMST/GAST/真黄赤交角参考值、地方视恒星时归一化与东西经、非有限输入）
   与 `EarthOrientation` 的 ABI 布局断言；更新 README、FORK、CHANGELOG、
   COMPATIBILITY（4.4 节）、TIME-SCALES、REGRESSION-TEST-REPORT、AGENTS、
   `tyme/README.md` 与聚合头。
4. 不修改 qizheng 的星历、盘种、界面或 LAP，不新增第三方数据或依赖。

## 理由

该组件只依赖标准天文模型与 tyme 既有章动函数，适合作为历法/时间公共库
的天文时间基础；下沉后各项目可共享同一实现，qizheng 保留稳定 API/ABI，
不暴露 tyme 类型，也不改变调用方的语义或错误文本。

## 验证

- tyme4cpp：`ctest --test-dir build --output-on-failure` 6/6 通过（含新增
  `tyme_sidereal_tests`）；`cmake --install build --prefix ../install` 后
  安装头 `tyme/time/sidereal.h` 可见、package version 为 1.6.0；
- qizheng：以新安装的 tyme4cpp 重建三套构建零告警；CTest 19/19、20/20、
  20/20（`qizheng.chart_jpl` 4.27 秒、`qizheng.app` 8.54 秒）；已有
  `earth_orientation` 参考值、`local_apparent_sidereal_time_deg` 与依赖
  它的主限/宫头/恒星/ACG 测试全部通过，证明适配层未改变结果与错误上下文；
- 文档相对链接 0 缺失；`git diff --check` 与 LAP 冒烟通过。

## 来源与边界

- IAU 2006 ERA/GMST 与 IAU 2000B 章动、均取自公开天文标准；章动实现沿用
  tyme4cpp 既有 `tyme/core/nutation2000b.h`，不引入第三方表格、代码或数据。
- 本轮只下沉地球定向/恒星时；不下沉 qizheng 的星历归算、主限、宫头或
  应用功能，不改变 qizheng 公共 API/ABI。
