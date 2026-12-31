#pragma once

#include <mstl/types.hpp>

#include <chrono>
#include <compare>
#include <ctime>
#include <format>
#include <iterator>
#include <optional>
#include <ostream>
#include <string>
#include <string_view>

namespace mstl
{
	/// <summary>
	/// Represents a point in time based on a Unix timestamp. Calendar values refer to the local timezone.
	/// </summary>
	/// <remarks>
	/// Supports string formatting via <c>str()</c>, stream output and <c>std::format</c>.
	/// If the platform cannot convert a timestamp to local time (e.g., negative values on Windows),
	/// calendar getters return values of a zeroed <c>std::tm</c> and <c>str()</c> returns an empty string.
	/// </remarks>
	class Date final
	{
	public:
		/// <summary>
		/// Initializes the date with the current system time.
		/// </summary>
		inline Date(void) noexcept : _timestamp(std::time(nullptr)) {}

		/// <summary>
		/// Initializes the date from a Unix timestamp.
		/// </summary>
		/// <param name="unix_timestamp">Seconds since January 1, 1970, 00:00:00 UTC.</param>
		constexpr explicit Date(const std::time_t unix_timestamp) noexcept : _timestamp(unix_timestamp) {}

		/// <summary>
		/// Initializes the date from local calendar components.
		/// </summary>
		/// <param name="year">Full year (e.g., 2026).</param>
		/// <param name="month">Month (1–12).</param>
		/// <param name="day">Day of the month (1–31).</param>
		/// <param name="hour">Hour (0–23).</param>
		/// <param name="min">Minute (0–59).</param>
		/// <param name="sec">Second (0–60).</param>
		/// <remarks>
		/// Out-of-range values are normalized (February 30 becomes a day in March).
		/// On failure the timestamp is -1. Use <see cref="TryFromLocal"/> for validation.
		/// </remarks>
		Date(
			const s32 year,
			const s32 month,
			const s32 day,
			const s32 hour = 0,
			const s32 min = 0,
			const s32 sec = 0
		) noexcept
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
		/// Initializes the date from a system clock time point, rounded down to seconds.
		/// </summary>
		/// <param name="tp">Time point.</param>
		explicit Date(const std::chrono::system_clock::time_point tp) noexcept :
			_timestamp(std::chrono::system_clock::to_time_t(std::chrono::floor<std::chrono::seconds>(tp)))
		{}

		/// <summary>
		/// Creates a date from local calendar components without normalization.
		/// </summary>
		/// <param name="year">Full year.</param>
		/// <param name="month">Month (1–12).</param>
		/// <param name="day">Day of the month.</param>
		/// <param name="hour">Hour (0–23).</param>
		/// <param name="min">Minute (0–59).</param>
		/// <param name="sec">Second (0–59).</param>
		/// <returns>The date, or <c>std::nullopt</c> if the local time does not exist.</returns>
		[[nodiscard]] static std::optional<Date> TryFromLocal(
			const s32 year,
			const s32 month,
			const s32 day,
			const s32 hour = 0,
			const s32 min = 0,
			const s32 sec = 0
		) noexcept
		{
			const Date date(year, month, day, hour, min, sec);

			if (date.Year() != year || date.Month() != month || date.DayOfMonth() != day ||
				date.Hour() != hour || date.Minute() != min || date.Second() != sec)
				return std::nullopt;

			return date;
		}

		/// <summary>Gets the day of the month.</summary>
		/// <returns>1–31.</returns>
		[[nodiscard]] s32 DayOfMonth(void) const noexcept { return get_tm().tm_mday; }

		/// <summary>Gets the month.</summary>
		/// <returns>1–12.</returns>
		[[nodiscard]] s32 Month(void) const noexcept { return get_tm().tm_mon + 1; }

		/// <summary>Gets the calendar year.</summary>
		/// <returns>Full year.</returns>
		[[nodiscard]] s32 Year(void) const noexcept { return get_tm().tm_year + 1900; }

		/// <summary>Gets the day of the week.</summary>
		/// <returns>0 = Sunday .. 6 = Saturday.</returns>
		[[nodiscard]] s32 DayOfWeek(void) const noexcept { return get_tm().tm_wday; }

		/// <summary>Gets the day of the year.</summary>
		/// <returns>1–366.</returns>
		[[nodiscard]] s32 DayOfYear(void) const noexcept { return get_tm().tm_yday + 1; }

		/// <summary>Gets the hour.</summary>
		/// <returns>0–23.</returns>
		[[nodiscard]] s32 Hour(void) const noexcept { return get_tm().tm_hour; }

		/// <summary>Gets the minute.</summary>
		/// <returns>0–59.</returns>
		[[nodiscard]] s32 Minute(void) const noexcept { return get_tm().tm_min; }

		/// <summary>Gets the second.</summary>
		/// <returns>0–60.</returns>
		[[nodiscard]] s32 Second(void) const noexcept { return get_tm().tm_sec; }

		/// <summary>Gets the ISO-8601 week number.</summary>
		/// <returns>1–53, or 0 on failure.</returns>
		[[nodiscard]] s32 WeekNumber(void) const noexcept { return iso_value(get_tm(), "%V"); }

		/// <summary>Gets the ISO-8601 week-based year belonging to <see cref="WeekNumber"/>.</summary>
		/// <returns>Week-based year, or 0 on failure.</returns>
		[[nodiscard]] s32 WeekYear(void) const noexcept { return iso_value(get_tm(), "%G"); }

		/// <summary>Determines whether the year is a leap year.</summary>
		/// <returns><c>true</c> for leap years.</returns>
		[[nodiscard]] bool IsLeapYear(void) const noexcept
		{
			return std::chrono::year{ Year() }.is_leap();
		}

		/// <summary>Gets the Unix timestamp.</summary>
		/// <returns>Seconds since the Unix epoch.</returns>
		[[nodiscard]] constexpr std::time_t Timestamp(void) const noexcept { return _timestamp; }

		/// <summary>Converts to a system clock time point.</summary>
		/// <returns>The time point.</returns>
		[[nodiscard]] std::chrono::system_clock::time_point ToTimePoint(void) const noexcept
		{
			return std::chrono::system_clock::from_time_t(_timestamp);
		}

		/// <summary>
		/// Formats in <c>asctime</c> style without newline, always with English names.
		/// </summary>
		/// <returns>E.g., "Tue Dec 29 02:23:00 2026", or an empty string on failure.</returns>
		[[nodiscard]] std::string ToAscTime(void) const
		{
			static constexpr std::string_view days[] = { "Sun", "Mon", "Tue", "Wed", "Thu", "Fri", "Sat" };
			static constexpr std::string_view months[] = { "Jan", "Feb", "Mar", "Apr", "May", "Jun",
				"Jul", "Aug", "Sep", "Oct", "Nov", "Dec" };

			const std::tm tm_date = get_tm();

			if (tm_date.tm_mday == 0)
			{
				return {};
			}

			return std::format("{} {} {:>2} {:02}:{:02}:{:02} {}",
				days[tm_date.tm_wday], months[tm_date.tm_mon], tm_date.tm_mday,
				tm_date.tm_hour, tm_date.tm_min, tm_date.tm_sec, tm_date.tm_year + 1900);
		}

		/// <summary>
		/// Formats the date using a format pattern.
		/// </summary>
		/// <remarks>
		/// Specifiers:
		/// <list type="bullet">
		/// <item><description><c>Y</c>: year, at least 4 digits</description></item>
		/// <item><description><c>y</c>: 2-digit year</description></item>
		/// <item><description><c>o</c>: ISO-8601 week-based year, use with <c>w</c></description></item>
		/// <item><description><c>m</c>: month (01–12)</description></item>
		/// <item><description><c>d</c>: day (01–31)</description></item>
		/// <item><description><c>w</c>: ISO-8601 week (01–53)</description></item>
		/// <item><description><c>D</c>: day of the week (0 = Sunday)</description></item>
		/// <item><description><c>H</c>: hour (00–23)</description></item>
		/// <item><description><c>i</c>: minute (00–59)</description></item>
		/// <item><description><c>s</c>: second (00–60)</description></item>
		/// <item><description><c>\</c>: outputs the next character literally</description></item>
		/// </list>
		/// </remarks>
		/// <param name="format_str">Format pattern.</param>
		/// <returns>Formatted string, or an empty string on failure.</returns>
		[[nodiscard]] std::string str(const std::string_view format_str = "Y-m-d H:i:s") const
		{
			const std::tm tm_date = get_tm();

			if (tm_date.tm_mday == 0)
				return {};

			std::string out;
			out.reserve(format_str.size() + 16);
			auto it = std::back_inserter(out);

			for (usize i = 0; i < format_str.size(); ++i)
			{
				if (format_str[i] == '\\' && i + 1 < format_str.size())
				{
					out.push_back(format_str[++i]);
					continue;
				}

				switch (format_str[i])
				{
				case 'Y': std::format_to(it, "{:04}", tm_date.tm_year + 1900); break;
				case 'y': std::format_to(it, "{:02}", (tm_date.tm_year + 1900) % 100); break;
				case 'o': std::format_to(it, "{:04}", iso_value(tm_date, "%G")); break;
				case 'm': std::format_to(it, "{:02}", tm_date.tm_mon + 1); break;
				case 'd': std::format_to(it, "{:02}", tm_date.tm_mday); break;
				case 'w': std::format_to(it, "{:02}", iso_value(tm_date, "%V")); break;
				case 'D': std::format_to(it, "{}", tm_date.tm_wday); break;
				case 'H': std::format_to(it, "{:02}", tm_date.tm_hour); break;
				case 'i': std::format_to(it, "{:02}", tm_date.tm_min); break;
				case 's': std::format_to(it, "{:02}", tm_date.tm_sec); break;
				default:  out.push_back(format_str[i]); break;
				}
			}

			return out;
		}

		/// <summary>Returns a date offset by a duration, truncated to whole seconds.</summary>
		/// <typeparam name="Rep">Tick type.</typeparam>
		/// <typeparam name="Period">Tick period.</typeparam>
		/// <param name="duration">Duration, may be negative.</param>
		/// <returns>The new date.</returns>
		template <typename Rep, typename Period>
		[[nodiscard]] constexpr Date Add(const std::chrono::duration<Rep, Period> duration) const noexcept
		{
			const auto secs = std::chrono::duration_cast<std::chrono::seconds>(duration).count();
			return Date(_timestamp + static_cast<std::time_t>(secs));
		}

		/// <summary>Returns a date offset by multiples of 86,400 seconds.</summary>
		/// <param name="days">Number of days, may be negative.</param>
		/// <returns>The new date.</returns>
		/// <remarks>The local time of day shifts across daylight saving transitions.</remarks>
		[[nodiscard]] constexpr Date AddDays(const s32 days) const noexcept
		{
			return Add(std::chrono::days(days));
		}

		/// <summary>Calculates <c>this - other</c> in seconds.</summary>
		/// <param name="other">Date to subtract.</param>
		/// <returns>Signed difference.</returns>
		[[nodiscard]] constexpr s64 DiffSeconds(const Date& other) const noexcept
		{
			return static_cast<s64>(_timestamp) - static_cast<s64>(other._timestamp);
		}

		/// <summary>Orders dates by timestamp.</summary>
		constexpr auto operator<=>(const Date& other) const noexcept = default;
		/// <summary>Compares timestamps.</summary>
		constexpr bool operator==(const Date& other) const noexcept = default;

		/// <summary>Writes the default representation to a stream.</summary>
		/// <param name="os">Output stream.</param>
		/// <param name="date">Date to write.</param>
		/// <returns>The stream.</returns>
		friend std::ostream& operator<<(std::ostream& os, const Date& date)
		{
			return os << date.str();
		}

	private:
		/// <summary>Unix timestamp in seconds.</summary>
		std::time_t _timestamp;

		/// <summary>Converts to local broken-down time.</summary>
		/// <returns>The local time, or a zeroed structure on failure.</returns>
		[[nodiscard]] std::tm get_tm() const noexcept
		{
			std::tm tm_date{};
#if defined(_WIN32)
			const bool ok = localtime_s(&tm_date, &_timestamp) == 0;
#else
			const bool ok = localtime_r(&_timestamp, &tm_date) != nullptr;
#endif

			return ok ? tm_date : std::tm{};
		}

		/// <summary>Reads a numeric ISO-8601 field.</summary>
		/// <param name="tm_date">Local time.</param>
		/// <param name="specifier"><c>%V</c> or <c>%G</c>.</param>
		/// <returns>The value, or 0 on failure.</returns>
		[[nodiscard]] static s32 iso_value(const std::tm& tm_date, const char* specifier) noexcept
		{
			if (tm_date.tm_mday == 0)
			{
				return 0;
			}

			char buffer[16]{};
			const usize length = std::strftime(buffer, sizeof(buffer), specifier, &tm_date);
			s32 value = 0;

			for (usize i = 0; i < length; ++i)
			{
				value = value * 10 + (buffer[i] - '0');
			}

			return value;
		}
	};

}

/// <summary>
/// <c>std::formatter</c> specialization for <c>mstl::Date</c>.
/// </summary>
/// <remarks>
/// <code language="cpp">
/// std::format("{}", date);       // "2026-12-29 02:23:00"
/// std::format("{:d.m.Y}", date); // "29.12.2026"
/// </code>
/// </remarks>
template <>
struct std::formatter<mstl::Date>
{
	/// <summary>Format pattern, viewing into the format string.</summary>
	std::string_view custom_format = "Y-m-d H:i:s";

	/// <summary>Reads the pattern up to the closing brace.</summary>
	/// <param name="ctx">Parse context.</param>
	/// <returns>Iterator to the closing brace.</returns>
	constexpr auto parse(std::format_parse_context& ctx)
	{
		auto it = ctx.begin();

		while (it != ctx.end() && *it != '}')
		{
			++it;
		}

		if (it != ctx.begin())
		{
			custom_format = std::string_view(ctx.begin(), it);
		}

		return it;
	}

	/// <summary>Writes the formatted date.</summary>
	/// <param name="date">Date to format.</param>
	/// <param name="ctx">Format context.</param>
	/// <returns>End of the output.</returns>
	template <typename FormatContext>
	auto format(const mstl::Date& date, FormatContext& ctx) const
	{
		return std::format_to(ctx.out(), "{}", date.str(custom_format));
	}
};
