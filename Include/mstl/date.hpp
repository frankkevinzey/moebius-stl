#pragma once

#include <mstl/types.hpp>

#include <chrono>
#include <compare>
#include <ctime>
#include <format>
#include <iterator>
#include <ostream>
#include <string>
#include <string_view>

namespace mstl
{
	/// <summary>
	/// Represents a point in time (date and time) based on a Unix timestamp.
	/// </summary>
	/// <remarks>
	/// Optimized for C++23. Supports custom string formatting via <c>str()</c>,
	/// stream output via <c>std::ostream</c>, and native integration with
	/// <c>std::format</c> and <c>std::print</c>.
	/// Thread-safe and cross-platform across Windows, Linux, and macOS.
	/// </remarks>
	class Date final
	{
	public:
		/// <summary>
		/// Initializes a new instance of the <see cref="Date"/> class with the current system time.
		/// </summary>
		Date(void) noexcept :
			_timestamp(std::time(nullptr))
		{}

		/// <summary>
		/// Initializes a new instance of the <see cref="Date"/> class from a specific Unix timestamp.
		/// </summary>
		/// <param name="unix_timestamp">Seconds elapsed since January 1, 1970, 00:00:00 UTC.</param>
		constexpr explicit Date(const std::time_t unix_timestamp) noexcept :
			_timestamp(unix_timestamp)
		{}

		/// <summary>
		/// Initializes a new instance of the <see cref="Date"/> class from calendar date and time components in the local timezone.
		/// </summary>
		/// <param name="year">Full year (e.g., 2026).</param>
		/// <param name="month">Month of the year (1–12).</param>
		/// <param name="day">Day of the month (1–31).</param>
		/// <param name="hour">Hour of the day (0–23). Defaults to 0.</param>
		/// <param name="min">Minute of the hour (0–59). Defaults to 0.</param>
		/// <param name="sec">Second of the minute (0–60). Defaults to 0.</param>
		Date(const s32 year, const s32 month, const s32 day,
			const s32 hour = 0, const s32 min = 0, const s32 sec = 0) noexcept
		{
			std::tm tm_date{};
			tm_date.tm_year = year - 1900;
			tm_date.tm_mon = month - 1;
			tm_date.tm_mday = day;
			tm_date.tm_hour = hour;
			tm_date.tm_min = min;
			tm_date.tm_sec = sec;
			tm_date.tm_isdst = -1;
			_timestamp = std::mktime(&tm_date);
		}

		/// <summary>
		/// Initializes a new instance of the <see cref="Date"/> class from a <c>std::chrono::system_clock::time_point</c>.
		/// </summary>
		/// <param name="tp">Time point object from <c>&lt;chrono&gt;</c>.</param>
		explicit Date(const std::chrono::system_clock::time_point tp) noexcept :
			_timestamp(std::chrono::system_clock::to_time_t(tp))
		{}

		~Date(void) = default;

		/// <summary>
		/// Gets the day of the month.
		/// </summary>
		/// <returns>Day of the month (1–31).</returns>
		[[nodiscard]] s32 DayOfMonth() const noexcept { return get_tm().tm_mday; }

		/// <summary>
		/// Gets the month of the year.
		/// </summary>
		/// <returns>Month of the year (1–12).</returns>
		[[nodiscard]] s32 Month() const noexcept { return get_tm().tm_mon + 1; }

		/// <summary>
		/// Gets the full calendar year.
		/// </summary>
		/// <returns>Full year (e.g., 2026).</returns>
		[[nodiscard]] s32 Year() const noexcept { return get_tm().tm_year + 1900; }

		/// <summary>
		/// Gets the day of the week.
		/// </summary>
		/// <returns>Day of the week (0 = Sunday, 1 = Monday, ..., 6 = Saturday).</returns>
		[[nodiscard]] s32 DayOfWeek() const noexcept { return get_tm().tm_wday; }

		/// <summary>
		/// Gets the day of the year.
		/// </summary>
		/// <returns>Day of the year (1–366).</returns>
		[[nodiscard]] s32 DayOfYear() const noexcept { return get_tm().tm_yday + 1; }

		/// <summary>
		/// Gets the hour component of the date.
		/// </summary>
		/// <returns>Hour of the day (0–23).</returns>
		[[nodiscard]] s32 Hour() const noexcept { return get_tm().tm_hour; }

		/// <summary>
		/// Gets the minute component of the date.
		/// </summary>
		/// <returns>Minute of the hour (0–59).</returns>
		[[nodiscard]] s32 Minute() const noexcept { return get_tm().tm_min; }

		/// <summary>
		/// Gets the second component of the date.
		/// </summary>
		/// <returns>Second of the minute (0–60).</returns>
		[[nodiscard]] s32 Second() const noexcept { return get_tm().tm_sec; }

		/// <summary>
		/// Calculates the ISO-8601 week number of the year.
		/// </summary>
		/// <returns>ISO week number (1–53).</returns>
		[[nodiscard]] s32 WeekNumber() const noexcept
		{
			const std::tm tm_date = get_tm();
			return calc_iso_week(tm_date);
		}

		/// <summary>
		/// Determines whether the current year is a leap year.
		/// </summary>
		/// <returns><c>true</c> if the year is a leap year; otherwise, <c>false</c>.</returns>
		[[nodiscard]] bool IsLeapYear() const noexcept
		{
			const s32 y = Year();

			return (y % 4 == 0 && y % 100 != 0) || (y % 400 == 0);
		}

		/// <summary>
		/// Gets the underlying Unix timestamp.
		/// </summary>
		/// <returns>Seconds elapsed since January 1, 1970, 00:00:00 UTC.</returns>
		[[nodiscard]] constexpr std::time_t Timestamp() const noexcept { return _timestamp; }

		/// <summary>
		/// Converts the date into a <c>std::chrono::system_clock::time_point</c>.
		/// </summary>
		/// <returns>A <c>time_point</c> representing this timestamp.</returns>
		[[nodiscard]] std::chrono::system_clock::time_point ToTimePoint() const noexcept
		{
			return std::chrono::system_clock::from_time_t(_timestamp);
		}

		/// <summary>
		/// Formats the date in the standard <c>asctime</c> representation without a trailing newline.
		/// </summary>
		/// <returns>Formatted date string (e.g., "Tue Dec 29 02:23:00 2026").</returns>
		[[nodiscard]] std::string ToAscTime() const
		{
			const std::tm tm_date = get_tm();
			char buffer[32]{};
			std::strftime(buffer, sizeof(buffer), "%a %b %e %H:%M:%S %Y", &tm_date);
			return std::string(buffer);
		}

		/// <summary>
		/// Formats the date using a custom format specifier string.
		/// </summary>
		/// <remarks>
		/// Supported format specifiers:
		/// <list type="bullet">
		/// <item><description><c>Y</c>: 4-digit year (e.g., 2026)</description></item>
		/// <item><description><c>y</c>: 2-digit year with leading zero (e.g., 26)</description></item>
		/// <item><description><c>m</c>: 2-digit month (01–12)</description></item>
		/// <item><description><c>d</c>: 2-digit day of the month (01–31)</description></item>
		/// <item><description><c>w</c>: 2-digit ISO-8601 week number (01–53)</description></item>
		/// <item><description><c>D</c>: Day of the week (0 = Sunday .. 6 = Saturday)</description></item>
		/// <item><description><c>H</c>: 2-digit hour in 24-hour format (00–23)</description></item>
		/// <item><description><c>i</c>: 2-digit minute (00–59)</description></item>
		/// <item><description><c>s</c>: 2-digit second (00–59)</description></item>
		/// <item><description><c>\</c>: Escape character for literal characters (e.g., <c>\Y</c> outputs <c>Y</c>)</description></item>
		/// </list>
		/// </remarks>
		/// <param name="format_str">The custom format pattern. Defaults to <c>"Y-m-d H:i:s"</c>.</param>
		/// <returns>The formatted date string.</returns>
		[[nodiscard]] std::string str(const std::string_view format_str = "Y-m-d H:i:s") const
		{
			std::string out;
			out.reserve(format_str.size() + 16);

			const std::tm tm_date = get_tm();
			auto it = std::back_inserter(out);

			for (std::size_t i = 0; i < format_str.size(); ++i)
			{
				if (format_str[i] == '\\' && i + 1 < format_str.size())
				{
					out.push_back(format_str[++i]);
					continue;
				}

				switch (format_str[i])
				{
				case 'Y': std::format_to(it, "{}", tm_date.tm_year + 1900); break;
				case 'y': std::format_to(it, "{:02}", (tm_date.tm_year + 1900) % 100); break;
				case 'm': std::format_to(it, "{:02}", tm_date.tm_mon + 1); break;
				case 'd': std::format_to(it, "{:02}", tm_date.tm_mday); break;
				case 'w': std::format_to(it, "{:02}", calc_iso_week(tm_date)); break;
				case 'D': std::format_to(it, "{}", tm_date.tm_wday); break;
				case 'H': std::format_to(it, "{:02}", tm_date.tm_hour); break;
				case 'i': std::format_to(it, "{:02}", tm_date.tm_min); break;
				case 's': std::format_to(it, "{:02}", tm_date.tm_sec); break;
				default:  out.push_back(format_str[i]); break;
				}
			}

			return out;
		}

		/// <summary>
		/// Returns a new <see cref="Date"/> offset by the specified <c>std::chrono::duration</c>.
		/// </summary>
		/// <typeparam name="Rep">Arithmetic type representing the number of ticks.</typeparam>
		/// <typeparam name="Period">A <c>std::ratio</c> representing the tick period.</typeparam>
		/// <param name="duration">The duration to add (may be negative).</param>
		/// <returns>A new <see cref="Date"/> instance offset by <paramref name="duration"/>.</returns>
		template <typename Rep, typename Period>
		[[nodiscard]] constexpr Date Add(const std::chrono::duration<Rep, Period> duration) const noexcept
		{
			const auto secs = std::chrono::duration_cast<std::chrono::seconds>(duration).count();
			return Date(_timestamp + static_cast<std::time_t>(secs));
		}

		/// <summary>
		/// Returns a new <see cref="Date"/> offset by the specified number of days (86,400 seconds per day).
		/// </summary>
		/// <param name="days">Number of days to add (may be negative).</param>
		/// <returns>A new <see cref="Date"/> instance offset by <paramref name="days"/>.</returns>
		[[nodiscard]] constexpr Date AddDays(const s32 days) const noexcept
		{
			return Add(std::chrono::days(days));
		}

		/// <summary>
		/// Calculates the signed difference in seconds between this instance and another <see cref="Date"/>.
		/// </summary>
		/// <param name="other">The <see cref="Date"/> instance to subtract.</param>
		/// <returns>The difference in seconds (<c>this - other</c>).</returns>
		[[nodiscard]] constexpr s64 DiffSeconds(const Date& other) const noexcept
		{
			return static_cast<s64>(_timestamp - other._timestamp);
		}

		constexpr auto operator<=>(const Date& other) const noexcept = default;
		constexpr bool operator==(const Date& other) const noexcept = default;

		/// <summary>
		/// Writes the default string representation of a <see cref="Date"/> to an output stream.
		/// </summary>
		/// <param name="os">The target output stream.</param>
		/// <param name="date">The <see cref="Date"/> instance to output.</param>
		/// <returns>Reference to the output stream <paramref name="os"/>.</returns>
		friend std::ostream& operator<<(std::ostream& os, const Date& date)
		{
			return os << date.str();
		}

	private:
		std::time_t _timestamp;

		/// <summary>
		/// Thread-safe conversion of <c>_timestamp</c> to local broken-down time (Windows / POSIX).
		/// </summary>
		/// <returns>A <c>std::tm</c> structure populated with local time values.</returns>
		[[nodiscard]] std::tm get_tm() const noexcept
		{
			std::tm tm_date{};
#if defined(_WIN32) || defined(_WIN64)
			localtime_s(&tm_date, &_timestamp);
#else
			localtime_r(&_timestamp, &tm_date);
#endif
			return tm_date;
		}

		/// <summary>
		/// Computes the ISO-8601 week number from an existing <c>std::tm</c> structure.
		/// </summary>
		/// <param name="tm_date">Broken-down local time structure.</param>
		/// <returns>Week number (1–53), or 0 on failure.</returns>
		[[nodiscard]] static s32 calc_iso_week(const std::tm& tm_date) noexcept
		{
			char buffer[4]{};
			if (std::strftime(buffer, sizeof(buffer), "%V", &tm_date) > 0)
			{
				return (buffer[0] - '0') * 10 + (buffer[1] - '0');
			}
			return 0;
		}
	};

}

/// <summary>
/// <c>std::formatter</c> specialization for <see cref="mstl::Date"/>.
/// </summary>
/// <remarks>
/// Enables direct formatting in <c>std::format</c> and C++23 <c>std::print</c>:
/// <code language="cpp">
/// std::println("{}", date);       // "2026-12-29 02:23:00"
/// std::println("{:d.m.Y}", date); // "29.12.2026"
/// </code>
/// </remarks>
template <>
struct std::formatter<mstl::Date> : std::formatter<std::string_view>
{
	std::string custom_format = "Y-m-d H:i:s";

	constexpr auto parse(std::format_parse_context& ctx)
	{
		auto it = ctx.begin();
		auto end = ctx.end();

		if (it != end && *it != '}')
		{
			const auto start = it;
			while (it != end && *it != '}')
			{
				++it;
			}
			custom_format.assign(start, it);
		}
		return it;
	}

	auto format(const mstl::Date& date, std::format_context& ctx) const
	{
		return std::formatter<std::string_view>::format(date.str(custom_format), ctx);
	}
};
