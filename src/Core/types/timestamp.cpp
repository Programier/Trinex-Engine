module;
#include <chrono>
module Trinex.Core.Types.Timestamp;

namespace Trinex
{
	namespace
	{
		using Clock    = std::chrono::system_clock;
		using Duration = std::chrono::nanoseconds;

	} // namespace

	usize Timestamp::Hash::operator()(const Timestamp& timestamp) const noexcept
	{
		return std::hash<u64>()(timestamp.value());
	}

	Timestamp::Timestamp(u64 timestamp) : m_timestamp(timestamp) {}

	Timestamp::Timestamp(StringView value) : Timestamp()
	{
		try_parse(value, *this);
	}

	Timestamp::Timestamp(const String& value) : Timestamp(StringView(value)) {}

	Timestamp::Timestamp(const char* value) : Timestamp(value ? StringView(value) : StringView()) {}

	Timestamp& Timestamp::operator=(u64 timestamp)
	{
		m_timestamp = timestamp;
		return *this;
	}

	Timestamp& Timestamp::operator=(StringView value)
	{
		try_parse(value, *this);
		return *this;
	}

	Timestamp& Timestamp::operator=(const String& value)
	{
		return operator=(StringView(value));
	}

	Timestamp& Timestamp::operator=(const char* value)
	{
		return operator=(value ? StringView(value) : StringView());
	}

	Timestamp Timestamp::now()
	{
		return Timestamp(std::chrono::duration_cast<Duration>(Clock::now().time_since_epoch()).count());
	}

	Timestamp Timestamp::parse(StringView value)
	{
		Timestamp timestamp;
		try_parse(value, timestamp);
		return timestamp;
	}

	bool Timestamp::try_parse(const String& value, Timestamp& out)
	{
		return try_parse(StringView(value), out);
	}

	bool Timestamp::try_parse(const char* value, Timestamp& out)
	{
		return try_parse(value ? StringView(value) : StringView(), out);
	}

	bool Timestamp::try_parse(StringView value, Timestamp& out)
	{
		u64 timestamp = 0;

		if (etl::parse(value, timestamp) != value.size())
		{
			out = Timestamp();
			return false;
		}

		out = Timestamp(timestamp);
		return true;
	}

	String Timestamp::to_string() const
	{
		return etl::format("{}", m_timestamp);
	}

	const Timestamp& Timestamp::to_string(String& out) const
	{
		out += etl::format("{}", m_timestamp);
		return *this;
	}
} // namespace Trinex
