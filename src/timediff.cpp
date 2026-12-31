/*
Copyright 2025-2026 ZiYuan Yang

This program is free software: you can redistribute it and/or modify it under the terms of the GNU Lesser General Public License as published by the Free Software Foundation, either version 3 of the License, or (at your option) any later version.

This program is distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY; without even the implied warranty of MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU Lesser General Public License for more details.

You should have received a copy of the GNU Lesser General Public License along with this program. If not, see <https://www.gnu.org/licenses/>.
*/
#include <timediff/timediff.hpp>

#include <cerrno>
#include <ctime>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <cstdlib>

namespace timediff {

/* ---------- 内部工具函数（不进头文件） ---------- */

static time_t to_time_t(const DateTime& d) {
    std::tm t{};
    t.tm_year = d.year - 1900;
    t.tm_mon  = d.month - 1;
    t.tm_mday = d.day;
    t.tm_hour = d.hour;
    t.tm_min  = d.minute;
    t.tm_sec  = d.second;
    t.tm_isdst = 0;
    return timegm(&t);
}

static DateTime from_time_t(time_t t) {
    std::tm out{};
    gmtime_r(&t, &out);
    return {
        out.tm_year + 1900,
        out.tm_mon + 1,
        out.tm_mday,
        out.tm_hour,
        out.tm_min,
        out.tm_sec
    };
}

namespace {

bool is_leap_year(int year) {
    return (year % 4 == 0 && year % 100 != 0) || (year % 400 == 0);
}

int days_in_month(int year, int month) {
    static constexpr int days[] = {
        31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31
    };
    if (month == 2 && is_leap_year(year))
        return 29;
    return days[month - 1];
}

[[noreturn]] void invalid_rfc3339(const char* reason) {
    throw std::invalid_argument(
        std::string("Invalid RFC 3339 timestamp: ") + reason);
}

int parse_digits(const std::string& s, std::size_t pos, std::size_t count) {
    if (pos + count > s.size())
        invalid_rfc3339("expected a numeric field");

    int value = 0;
    for (std::size_t i = 0; i < count; ++i) {
        const char c = s[pos + i];
        if (c < '0' || c > '9')
            invalid_rfc3339("expected a numeric field");
        value = value * 10 + (c - '0');
    }
    return value;
}

} // namespace

/* ---------- API 实现 ---------- */

DateTime parse_utc_string(const std::string& s) {
    if (s.size() != 14)
        throw std::runtime_error("Invalid time format");

    return {
        std::stoi(s.substr(0, 4)),
        std::stoi(s.substr(4, 2)),
        std::stoi(s.substr(6, 2)),
        std::stoi(s.substr(8, 2)),
        std::stoi(s.substr(10, 2)),
        std::stoi(s.substr(12, 2))
    };
}

DateTime parse_rfc3339(const std::string& s) {
    if (s.size() < 20)
        invalid_rfc3339("expected YYYY-MM-DDTHH:MM:SS followed by Z or ±HH:MM");
    if (s[4] != '-' || s[7] != '-')
        invalid_rfc3339("expected YYYY-MM-DD");
    if (s[10] != 'T' && s[10] != 't' && s[10] != ' ')
        invalid_rfc3339("expected 'T' between date and time");
    if (s[13] != ':' || s[16] != ':')
        invalid_rfc3339("expected HH:MM:SS");

    const int year = parse_digits(s, 0, 4);
    const int month = parse_digits(s, 5, 2);
    const int day = parse_digits(s, 8, 2);
    const int hour = parse_digits(s, 11, 2);
    const int minute = parse_digits(s, 14, 2);
    const int second = parse_digits(s, 17, 2);

    if (month < 1 || month > 12)
        invalid_rfc3339("month out of range");
    if (day < 1 || day > days_in_month(year, month))
        invalid_rfc3339("day out of range");
    if (hour > 23)
        invalid_rfc3339("hour out of range");
    if (minute > 59)
        invalid_rfc3339("minute out of range");
    if (second > 59)
        invalid_rfc3339("second out of range");

    std::size_t pos = 19;
    if (pos < s.size() && s[pos] == '.') {
        ++pos;
        const std::size_t digits_begin = pos;
        while (pos < s.size() && s[pos] >= '0' && s[pos] <= '9')
            ++pos;
        if (pos == digits_begin)
            invalid_rfc3339("expected digits after the decimal point");
    }

    int offset_seconds = 0;
    if (pos >= s.size())
        invalid_rfc3339("missing timezone (Z or ±HH:MM)");
    if (s[pos] == 'Z' || s[pos] == 'z') {
        ++pos;
    } else if (s[pos] == '+' || s[pos] == '-') {
        if (pos + 6 > s.size() || s[pos + 3] != ':')
            invalid_rfc3339("expected ±HH:MM timezone offset");
        const int offset_hour = parse_digits(s, pos + 1, 2);
        const int offset_minute = parse_digits(s, pos + 4, 2);
        if (offset_hour > 23)
            invalid_rfc3339("timezone hour out of range");
        if (offset_minute > 59)
            invalid_rfc3339("timezone minute out of range");
        offset_seconds = (offset_hour * 60 + offset_minute) * 60;
        if (s[pos] == '-')
            offset_seconds = -offset_seconds;
        pos += 6;
    } else {
        invalid_rfc3339("missing timezone (Z or ±HH:MM)");
    }
    if (pos != s.size())
        invalid_rfc3339("unexpected trailing characters");

    std::tm t{};
    t.tm_year = year - 1900;
    t.tm_mon = month - 1;
    t.tm_mday = day;
    t.tm_hour = hour;
    t.tm_min = minute;
    t.tm_sec = second;
    t.tm_isdst = 0;

    errno = 0;
    const time_t local = timegm(&t);
    if (local == static_cast<time_t>(-1) && errno != 0)
        invalid_rfc3339("value out of range");

    return from_time_t(local - offset_seconds);
}

std::string format_rfc3339(const DateTime& d) {
    if (d.year < 0 || d.year > 9999)
        invalid_rfc3339("year out of range");
    if (d.month < 1 || d.month > 12)
        invalid_rfc3339("month out of range");
    if (d.day < 1 || d.day > days_in_month(d.year, d.month))
        invalid_rfc3339("day out of range");
    if (d.hour < 0 || d.hour > 23)
        invalid_rfc3339("hour out of range");
    if (d.minute < 0 || d.minute > 59)
        invalid_rfc3339("minute out of range");
    if (d.second < 0 || d.second > 59)
        invalid_rfc3339("second out of range");

    std::ostringstream oss;
    oss << std::setfill('0')
        << std::setw(4) << d.year << '-'
        << std::setw(2) << d.month << '-'
        << std::setw(2) << d.day << 'T'
        << std::setw(2) << d.hour << ':'
        << std::setw(2) << d.minute << ':'
        << std::setw(2) << d.second << 'Z';
    return oss.str();
}

DateTime now_utc() {
    return from_time_t(std::time(nullptr));
}

int64_t diff_seconds(const DateTime& a,
                     const DateTime& b,
                     bool reverse) {
    int64_t diff = to_time_t(b) - to_time_t(a);
    return reverse ? -diff : diff;
}

/* ---------- 混合历法差值 ---------- */

MixedDuration diff_mixed(const DateTime& a,
                         const DateTime& b,
                         bool reverse) {
    time_t ta = to_time_t(a);
    time_t tb = to_time_t(b);

    bool neg = tb < ta;
    if (reverse) neg = !neg;

    time_t start = neg ? tb : ta;
    time_t end   = neg ? ta : tb;

    std::tm cur{};
    gmtime_r(&start, &cur);
    time_t cur_t = start;

    int64_t years = 0;
    int64_t months = 0;

    /* 年 */
    while (true) {
        std::tm tmp = cur;
        tmp.tm_year += 1;
        time_t nt = timegm(&tmp);
        if (nt > end) break;
        cur = tmp;
        cur_t = nt;
        years++;
    }

    /* 月 */
    while (true) {
        std::tm tmp = cur;
        tmp.tm_mon += 1;
        time_t nt = timegm(&tmp);
        if (nt > end) break;
        cur = tmp;
        cur_t = nt;
        months++;
    }

    int64_t remain = end - cur_t;

    constexpr int64_t DAY  = 86400;
    constexpr int64_t HOUR = 3600;
    constexpr int64_t MIN  = 60;

    MixedDuration d{};
    d.years   = years;
    d.months  = months;
    d.days    = remain / DAY;   remain %= DAY;
    d.hours   = remain / HOUR;  remain %= HOUR;
    d.minutes = remain / MIN;   remain %= MIN;
    d.seconds = remain;

    if (neg) {
        d.years   = -d.years;
        d.months  = -d.months;
        d.days    = -d.days;
        d.hours   = -d.hours;
        d.minutes = -d.minutes;
        d.seconds = -d.seconds;
    }

    return d;
}

} // namespace timediff
