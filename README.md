# qizheng

七政四余（果老星宗）的现代化 C++26 实现工程。目标是以公开天文数据、
独立星表与有出处的传统数表重建排盘链路，**不依赖 Swiss Ephemeris，不移植
Moira/Java，不把 GPL 代码或整表带入 MIT 工程**。

> 当前状态：第一阶段（2026-12-25）已完成最小 `Qizheng::Core` 骨架、
> `Qizheng::Ephemeris` 的 JPL DE SPK 读取器及地心视黄经归算；领域算法与
> 传统数表尚未实现或导入。决策见
> [ADR-0001](docs/adr/0001-license-ephemeris-data.md)。

## 定位

`qizheng` 是领域库，不是 GUI 框架。它负责：

- 七政与四余的星曜位置输入、命宫/命度、身宫/身度、十二宫、二十八宿；
- 庙旺、恩难仇用、化曜、神煞、星格、大限与其他七政四余规则；
- 纯值、显式选项、可追溯数据来源的排盘结果；
- 可选的 JPL DE 星历后端。

界面与交互属于另一个应用层，使用 [libliui](https://github.com/wrz1911/libliui)；
本仓库不依赖 libliui、Qt 或其他 UI 框架。

## 计划中的依赖关系

```text
应用（七政四余 GUI，后续基于 libliui）
  ├── libliui
  └── qizheng
        ├── tyme4cpp                通用历法、时间与干支
        └── qizheng_ephemeris       仓库内可选星历模块（JPL DE）
```

星历先放在本仓库内，作为 `qizheng` 的可选依赖模块，不单独建设
`libephemeris` 仓库；等出现第二个消费者再决定是否拆出。

## 当前阶段

- [x] 仓库、许可证与架构决策落盘；
- [x] 最小可编译的 `Qizheng::Core` 目标与烟雾测试；
- [x] JPL DE SPK Type 2 读取器、`EphemerisProvider` 与
  `Qizheng::Ephemeris` 目标（用 `de440s` 与独立参考值验证）；
- [x] 地心视黄经归算（TDB 输入）：光行时、周年光行差、太阳引力偏折、
  IAU 2006 岁差、IAU 2000B 章动与黄道坐标转换；
- [ ] 民用时/UTC 到 TT/TDB 的时间尺度、闰秒与 ΔT 接口；
- [x] 月球真/平交点与平远地点（Meeus/IERS 平均要素、章动与黄道投影）；
- [ ] 二十八宿距星；
- [ ] 七政四余最小垂直切片；
- [ ] 规则、限运与数据导入；
- [ ] 基于 libliui 的应用（独立仓库或独立应用目录）。

当前已公开的最小 API：

- `qizheng::EphemerisProvider`：质心 ICRF 状态接口；
- `qizheng::ephemeris::JplEphemeris`：读取 JPL DE SPK，返回 TDB 下的
  质心位置与 km/day 速度；
- `qizheng::ephemeris::JplEphemeris::apparent_geocentric_ecliptic(...)`：
  返回地心视黄道经度、纬度与距离（当前输入为 TDB）；
- `qizheng::ephemeris::JplEphemeris::lunar_points(...)`：
  返回真节点、平节点与平远地点（真黄道/真春分点，TDB 输入）；
- `qizheng::geocentric_state(...)`：由质心状态减去地球状态得到地心状态。

当前 `de440s` 读取器的口径：水星、金星、地球、月亮使用行星中心段，
火星及外行星使用质心段；外行星中心修正是后续工作。

视位置归算当前不含 Topocentric 修正与 IERS EOP/UT1；
输入为 TDB，尚未接民用时/UTC。细节与精度边界见
[docs/ASTRONOMY.md](docs/ASTRONOMY.md)。

## 数据与许可

- 本仓库代码：MIT，见 [LICENSE](LICENSE)；
- JPL DE440/DE441 星历数据：公开星历数据，不提交进 Git，引入时记录来源；
- ERFA：BSD-3-Clause（用于标准天文归算时保留声明）；
- tyme4cpp：MIT（历法/章动依赖；安装包通过 CMake 引入，见构建说明）；
- 计划中的七政四余数表来源：GoodStar `qizheng-data`（CC BY 4.0）及
  何柏良《中国古代天文基本参考星表》（CC BY 4.0），导入前进行来源与许可核对；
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

要求 C++26 编译器（本机验证环境为 Clang 23 / libstdc++）与 CMake 3.25+；
依赖 tyme4cpp ≥ 1.2.1（安装后通过 `find_package` 引入）；当前包含
`Qizheng::Core`、`Qizheng::Ephemeris` 与组合目标 `Qizheng::Full`。

`Qizheng::Ephemeris` 的 JPL 测试需要本地 `data/de440s.bsp`；没有数据文件时
该测试按 `SKIP_RETURN_CODE` 跳过，不会伪装成通过。数据获取与校验见
[docs/EPHEMERIS-DATA.md](docs/EPHEMERIS-DATA.md)。

## 文档

- [AGENTS.md](AGENTS.md)：项目记忆与硬约束
- [ADR-0001](docs/adr/0001-license-ephemeris-data.md)：许可、星历与数据来源决策
- [docs/EPHEMERIS-DATA.md](docs/EPHEMERIS-DATA.md)：JPL DE 数据的本地获取、范围与校验
- [docs/ASTRONOMY.md](docs/ASTRONOMY.md)：当前天文归算范围、公式与精度边界
- [NOTICE.md](NOTICE.md)：第三方来源与许可

## 与 Moira 的关系

Moira 是功能调研与行为对照参考，不是本项目的代码或数据上游。本项目按公共
天文学标准、公开星历与本工程自行定义的接口重新实现；不复制 Moira Java、
`moira_s.prop` 整表或其 GPL 基线数据。
