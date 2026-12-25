# JPL DE 星历数据

本仓库**不提交** JPL 星历文件。星历数据在本地 `data/` 目录中使用，
该目录已被 `.gitignore` 排除。

## 当前测试文件

开发阶段使用 `de440s.bsp`：

- 范围：1849-12-26 到 2150-01-22；
- 体积：约 32 MB；
- 格式：DAF/SPK，LTL-IEEE，14 个 Type 2 段；
- 本地文件：`data/de440s.bsp`；
- 本地 SHA-256：
  `c1c7feeab882263fc493a9d5a5b2ddd71b54826cdf65d8d17a76126b260a49f2`。

官方发布位置：<https://ssd.jpl.nasa.gov/planets/eph_export.html>。
开发时 JPL 站点不可达，曾从 GitHub 上的镜像取得该文件；使用前请尽量用
JPL 官方文件或可信发布源核对文件头与 SHA-256。不要把镜像内容当作无条件
可信数据。

下载示例（任选可达的来源）：

```sh
mkdir -p data
curl -L --fail -o data/de440s.bsp \
  https://ssd.jpl.nasa.gov/ftp/eph/planets/bsp/de440s.bsp
sha256sum data/de440s.bsp
```

## 后续范围

- 现代盘与测试优先使用 `de440s` 或 `de440`；
- 元代《郑氏星案》年代（1312–1376）需要覆盖该年代的星历，`de440s` /
  `de440` 不足，需 `de441` 或等价长程星历；
- 外行星中心修正、月球质心/中心归一化和恒星表在后续里程碑处理；
- JPL 数据是公开的数值星历；它不等于中国农历的官方历法权威，也不作为
  传统规则真值。

## 测试

```sh
ctest --test-dir build --output-on-failure
```

`qizheng.jpl` 在本机存在 `data/de440s.bsp` 时运行；缺失时返回跳过码 77。
质心状态参考值由独立的 `jplephem 2.24` 读取同一 DE440s 文件生成；视黄经
参考值由 Skyfield 1.55 与同一 DE440s 文件生成；两者都硬编码在
`tests/jpl_test.cpp` 中，不是本项目的运行时依赖。

Skyfield/SWiss Ephemeris 仅用于开发期数值对照；本仓库不复制其代码或数据。
