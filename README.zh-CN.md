# timediff

[English](README.md) | 简体中文

`timediff` 是一个小型 C++20 库和命令行工具，用于计算两个
[RFC 3339](https://www.rfc-editor.org/rfc/rfc3339) 时间戳之间的差值。
时间戳可以带 UTC 偏移量；计算前会统一转换为 UTC。

## 功能

- 解析 RFC 3339 时间戳，支持 `Z` 和数字时区偏移（`+08:00`、`-05:30` 等）
- 按日历计算的混合时长：年、月、日、时、分、秒
- 命令行接口带有完整的 `--help`
- 提供 CMake 包配置，其他项目可以使用 `find_package(timediff)`
- 使用 native 源格式的 Debian 打包

## 依赖

- 支持 C++20 的编译器
- CMake 3.16 或更高版本

## 构建

```sh
cmake -S . -B build
cmake --build build
```

默认构建静态库。如需构建共享库，请传入 `-DBUILD_SHARED_LIBS=ON`：

```sh
cmake -S . -B build -DBUILD_SHARED_LIBS=ON
cmake --build build
```

安装：

```sh
cmake --install build --prefix /usr/local
```

安装内容包括 `timediff` 库、头文件、CMake 包配置以及 `timediff-cli`
可执行文件。

## 命令行用法

```text
timediff-cli [OPTIONS] <time1> [time2]
```

两个时间戳都使用 RFC 3339 格式，例如 `2025-01-01T00:00:00Z`、
`2025-01-01T08:00:00+08:00` 或 `2024-12-31T23:30:00-05:00`。
小数秒会被接受但被忽略。如果省略 `time2`，则使用当前 UTC 时间。

| 选项 | 说明 |
| --- | --- |
| `-r`, `--reverse` | 反转差值方向 |
| `-a`, `--all` | 同时输出秒、分、时、天、周单位的差值 |
| `-u`, `--unit UNIT` | 只输出指定单位的差值：`seconds`、`minutes`、`hours`、`days` 或 `weeks` |
| `-h`, `--help` | 显示帮助并退出 |
| `-V`, `--version` | 显示版本信息并退出 |

示例：

```sh
# 两个 UTC 时间戳的差值
timediff-cli 2025-01-01T00:00:00Z 2026-01-01T00:00:00Z

# 时区偏移会先转换为 UTC
timediff-cli 2025-01-01T08:00:00+08:00 2025-01-01T00:00:00Z

# 只输出天数
timediff-cli -u days 2025-01-01T00:00:00Z 2025-01-02T00:00:00Z

# 与当前 UTC 时间比较，输出所有单位
timediff-cli -a 2025-01-01T00:00:00Z
```

退出码：成功为 `0`，时间戳解析失败为 `1`，命令行用法错误为 `2`。

## 作为库使用

```cpp
#include <timediff/timediff.hpp>

int main()
{
    auto start = timediff::parse_rfc3339("2025-01-01T00:00:00Z");
    auto end   = timediff::parse_rfc3339("2025-01-01T08:00:00+08:00");

    auto seconds = timediff::diff_seconds(start, end);
    auto mixed   = timediff::diff_mixed(start, end);
    auto text    = timediff::format_rfc3339(start);
}
```

CMake 用法：

```cmake
find_package(timediff 1.1 REQUIRED)

target_link_libraries(my_app PRIVATE timediff::timediff)
```

公共 API 声明在
[`include/timediff/timediff.hpp`](include/timediff/timediff.hpp)，包括：

- `parse_rfc3339()` - 将 RFC 3339 时间戳解析为 UTC 的 `DateTime`
- `format_rfc3339()` - 将 `DateTime` 格式化为 RFC 3339 UTC 字符串
- `parse_utc_string()` - 旧版解析接口，输入 `YYYYMMDDhhmmss` UTC 时间
- `now_utc()` - 当前 UTC 时间
- `diff_seconds()` - 秒级差值
- `diff_mixed()` - 以年、月、日、时、分、秒表示的差值

## Debian 打包

Debian 打包使用 native 源格式（`3.0 (native)`）：

```sh
dpkg-buildpackage -us -uc
```

会生成：

- `libtimediff1` - 共享库
- `libtimediff-dev` - 头文件和 CMake 配置
- `timediff-cli` - 命令行工具

## 相关项目

- [timediff-qt](https://github.com/YZYMC/timediff-qt) - 基于本库的 Qt 图形界面

## 许可证

`timediff` 使用 GNU Lesser General Public License v3.0 或更高版本授权。
参见 [COPYING.LESSER](COPYING.LESSER) 和 [COPYING](COPYING)。
