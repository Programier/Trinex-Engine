module;
#include <chrono>
module Trinex.Core.Types.TimePoint;

namespace Trinex
{
	namespace
	{
		using Clock    = std::chrono::steady_clock;
		using Duration = std::chrono::nanoseconds;

		static auto s_start_point = Clock::now();

	} // namespace

	usize TimePoint::Hash::operator()(const TimePoint& time_point) const noexcept
	{
		return std::hash<u64>()(time_point.value());
	}

	TimePoint::TimePoint(u64 time_point) : m_time_point(time_point) {}

	TimePoint::TimePoint(StringView value) : TimePoint()
	{
		try_parse(value, *this);
	}

	TimePoint::TimePoint(const String& value) : TimePoint(StringView(value)) {}

	TimePoint::TimePoint(const char* value) : TimePoint(value ? StringView(value) : StringView()) {}

	TimePoint& TimePoint::operator=(u64 time_point)
	{
		m_time_point = time_point;
		return *this;
	}

	TimePoint& TimePoint::operator=(StringView value)
	{
		try_parse(value, *this);
		return *this;
	}

	TimePoint& TimePoint::operator=(const String& value)
	{
		return operator=(StringView(value));
	}

	TimePoint& TimePoint::operator=(const char* value)
	{
		return operator=(value ? StringView(value) : StringView());
	}

	TimePoint TimePoint::now()
	{
		return TimePoint(std::chrono::duration_cast<Duration>(Clock::now() - s_start_point).count());
	}

	TimePoint TimePoint::parse(StringView value)
	{
		TimePoint time_point;
		try_parse(value, time_point);
		return time_point;
	}

	bool TimePoint::try_parse(const String& value, TimePoint& out)
	{
		return try_parse(StringView(value), out);
	}

	bool TimePoint::try_parse(const char* value, TimePoint& out)
	{
		return try_parse(value ? StringView(value) : StringView(), out);
	}

	bool TimePoint::try_parse(StringView value, TimePoint& out)
	{
		u64 time_point = 0;

		if (etl::parse(value, time_point) != value.size())
		{
			out = TimePoint();
			return false;
		}

		out = TimePoint(time_point);
		return true;
	}

	String TimePoint::to_string() const
	{
		return etl::format("{}", m_time_point);
	}

	const TimePoint& TimePoint::to_string(String& out) const
	{
		out += etl::format("{}", m_time_point);
		return *this;
	}
} // namespace Trinex
