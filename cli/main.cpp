/*
Copyright 2025-2026 ZiYuan Yang

This program is free software: you can redistribute it and/or modify it under the terms of the GNU Lesser General Public License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later version.

This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License along with this program. If not, see <https://www.gnu.org/licenses/>.
*/
#include <iostream>
#include <vector>
#include <string>
#include <map>
#include <cstdlib>
#include <exception>

#include <timediff/timediff.hpp>

#ifndef TIMEDIFF_VERSION
#define TIMEDIFF_VERSION "unknown"
#endif

using namespace std;
using namespace timediff;

namespace {

const char* const kProgram = "timediff-cli";

const char* const kHelp =
    "Calculate the difference between two RFC 3339 timestamps.\n"
    "\n"
    "Usage:\n"
    "  timediff-cli [OPTIONS] <time1> [time2]\n"
    "\n"
    "Arguments:\n"
    "  time1                 Start time in RFC 3339 format\n"
    "  time2                 End time in RFC 3339 format\n"
    "                        (default: current UTC time)\n"
    "\n"
    "Options:\n"
    "  -r, --reverse         Reverse the direction of the difference\n"
    "  -a, --all             Also show the difference in seconds, minutes,\n"
    "                        hours, days and weeks\n"
    "  -u, --unit UNIT       Show only the difference in UNIT\n"
    "                        (seconds, minutes, hours, days or weeks)\n"
    "  -h, --help            Show this help and exit\n"
    "  -V, --version         Show version information and exit\n"
    "\n"
    "Timestamps use the RFC 3339 form YYYY-MM-DDTHH:MM:SS followed by\n"
    "Z or a numeric offset such as +08:00 or -05:00. Fractional seconds\n"
    "are accepted and ignored. Both timestamps are converted to UTC before\n"
    "the difference is calculated.\n"
    "\n"
    "Examples:\n"
    "  timediff-cli 2025-01-01T00:00:00Z 2026-01-01T00:00:00Z\n"
    "  timediff-cli -u days 2025-01-01T00:00:00+08:00 2025-01-01T00:00:00Z\n"
    "  timediff-cli -a 2025-01-01T00:00:00Z\n";

int usage_error(const string& message) {
    cerr << kProgram << ": " << message << "\n";
    cerr << "Try '" << kProgram << " --help' for more information.\n";
    return 2;
}

void print_mixed(const MixedDuration& d) {
    bool printed = false;

    auto add = [&](int64_t value, const char* singular, const char* plural) {
        if (value == 0)
            return;
        const int64_t magnitude = value < 0 ? -value : value;
        cout << magnitude << ' ' << (magnitude == 1 ? singular : plural) << ' ';
        printed = true;
    };

    add(d.years,   "year",   "years");
    add(d.months,  "month",  "months");
    add(d.days,    "day",    "days");
    add(d.hours,   "hour",   "hours");
    add(d.minutes, "minute", "minutes");
    add(d.seconds, "second", "seconds");

    if (!printed)
        cout << "0 seconds";
}

} // namespace

int main(int argc, char** argv) {
    bool reverse = false;
    bool show_all = false;
    string unit_only;
    vector<string> args;
    bool end_of_options = false;

    /* ---------- 参数解析 ---------- */
    for (int i = 1; i < argc; ++i) {
        const string a = argv[i];

        if (!end_of_options) {
            if (a == "--") {
                end_of_options = true;
                continue;
            }
            if (a == "-h" || a == "--help") {
                cout << kHelp;
                return 0;
            }
            if (a == "-V" || a == "--version") {
                cout << kProgram << ' ' << TIMEDIFF_VERSION << "\n";
                return 0;
            }
            if (a == "-r" || a == "--reverse") {
                reverse = true;
                continue;
            }
            if (a == "-a" || a == "--all") {
                show_all = true;
                continue;
            }
            if (a == "-u" || a == "--unit") {
                if (i + 1 >= argc)
                    return usage_error("option '--unit' requires an argument");
                unit_only = argv[++i];
                continue;
            }
            if (a.rfind("--unit=", 0) == 0) {
                unit_only = a.substr(7);
                if (unit_only.empty())
                    return usage_error("option '--unit' requires an argument");
                continue;
            }
            if (a.size() > 1 && a[0] == '-')
                return usage_error("unknown option '" + a + "'");
        }
        args.push_back(a);
    }

    if (args.empty())
        return usage_error("missing <time1>");
    if (args.size() > 2)
        return usage_error("too many arguments");

    static const map<string, int64_t> units = {
        {"seconds", 1},
        {"minutes", 60},
        {"hours",   3600},
        {"days",    86400},
        {"weeks",   604800}
    };

    if (!unit_only.empty() && !units.count(unit_only))
        return usage_error("unsupported unit '" + unit_only + "'");

    /* ---------- 时间解析 ---------- */
    DateTime t1;
    DateTime t2;
    try {
        t1 = parse_rfc3339(args[0]);
        t2 = (args.size() == 2) ? parse_rfc3339(args[1]) : now_utc();
    } catch (const exception& e) {
        cerr << kProgram << ": " << e.what() << "\n";
        return 1;
    }

    /* ---------- -u：独占 ---------- */
    if (!unit_only.empty()) {
        const int64_t sec = diff_seconds(t1, t2, reverse);
        const char sign = sec >= 0 ? '+' : '-';
        cout << sign << llabs(sec) / units.at(unit_only) << "\n";
        return 0;
    }

    const int64_t sec = diff_seconds(t1, t2, reverse);
    const char sign = sec >= 0 ? '+' : '-';
    const int64_t s = llabs(sec);

    /* ---------- -a：等价换算 ---------- */
    if (show_all) {
        cout << sign << "\n";
        cout << "Seconds: " << s << "\n";
        cout << "Minutes: " << s / 60 << "\n";
        cout << "Hours:   " << s / 3600 << "\n";
        cout << "Days:    " << s / 86400 << "\n";
        cout << "Weeks:   " << s / 604800 << "\n";
        cout << "\nMixed:\n";
    }

    /* ---------- 默认：混合历法 ---------- */
    cout << sign;
    print_mixed(diff_mixed(t1, t2, reverse));
    cout << "\n";

    return 0;
}
