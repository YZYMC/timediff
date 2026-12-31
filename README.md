# timediff

[English](README.md) | [简体中文](README.zh-CN.md)

`timediff` is a small C++20 library and command-line tool for calculating the
difference between two [RFC 3339](https://www.rfc-editor.org/rfc/rfc3339)
timestamps. Timestamps may include a UTC offset; they are converted to UTC
before the difference is computed.

## Features

- RFC 3339 parsing with `Z` and numeric timezone offsets (`+08:00`, `-05:30`, ...)
- Calendar-aware mixed durations: years, months, days, hours, minutes, seconds
- Command-line interface with a full `--help`
- CMake package so other projects can use `find_package(timediff)`
- Debian packaging using the native source format

## Requirements

- A C++20 compiler
- CMake 3.16 or newer

## Building

```sh
cmake -S . -B build
cmake --build build
```

By default the library is built as a static library. To build it as a shared
library, pass `-DBUILD_SHARED_LIBS=ON`:

```sh
cmake -S . -B build -DBUILD_SHARED_LIBS=ON
cmake --build build
```

Install it with:

```sh
cmake --install build --prefix /usr/local
```

The install step provides the `timediff` library, its headers, the CMake package
configuration, and the `timediff-cli` executable.

## Command-line usage

```text
timediff-cli [OPTIONS] <time1> [time2]
```

Both timestamps use RFC 3339 format, for example `2025-01-01T00:00:00Z`,
`2025-01-01T08:00:00+08:00`, or `2024-12-31T23:30:00-05:00`. Fractional seconds
are accepted and ignored. If `time2` is omitted, the current UTC time is used.

| Option | Description |
| --- | --- |
| `-r`, `--reverse` | Reverse the direction of the difference |
| `-a`, `--all` | Also print the difference in seconds, minutes, hours, days and weeks |
| `-u`, `--unit UNIT` | Print only the difference in `seconds`, `minutes`, `hours`, `days` or `weeks` |
| `-h`, `--help` | Show help and exit |
| `-V`, `--version` | Show version information and exit |

Examples:

```sh
# Difference between two UTC timestamps
timediff-cli 2025-01-01T00:00:00Z 2026-01-01T00:00:00Z

# Timezone offsets are converted to UTC first
timediff-cli 2025-01-01T08:00:00+08:00 2025-01-01T00:00:00Z

# Only the number of days
timediff-cli -u days 2025-01-01T00:00:00Z 2025-01-02T00:00:00Z

# Compare with the current UTC time, in all units
timediff-cli -a 2025-01-01T00:00:00Z
```

Exit status is `0` on success, `1` when a timestamp cannot be parsed, and `2` for
invalid command-line usage.

## Library usage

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

With CMake:

```cmake
find_package(timediff 1.1 REQUIRED)

target_link_libraries(my_app PRIVATE timediff::timediff)
```

The public API is declared in
[`include/timediff/timediff.hpp`](include/timediff/timediff.hpp). It includes:

- `parse_rfc3339()` - parse an RFC 3339 timestamp into a UTC `DateTime`
- `format_rfc3339()` - format a `DateTime` as an RFC 3339 UTC string
- `parse_utc_string()` - legacy parser for `YYYYMMDDhhmmss` UTC timestamps
- `now_utc()` - current UTC time
- `diff_seconds()` - difference in seconds
- `diff_mixed()` - difference as years, months, days, hours, minutes and seconds

## Debian packaging

The Debian packaging uses the native source format (`3.0 (native)`):

```sh
dpkg-buildpackage -us -uc
```

It produces:

- `libtimediff1` - shared library
- `libtimediff-dev` - headers and CMake configuration
- `timediff-cli` - command-line tool

## Related projects

- [timediff-qt](https://github.com/YZYMC/timediff-qt) - Qt GUI built on this library

## License

`timediff` is licensed under the GNU Lesser General Public License v3.0 or
later. See [COPYING.LESSER](COPYING.LESSER) and [COPYING](COPYING).
