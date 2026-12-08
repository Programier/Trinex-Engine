export module Trinex.Core.Types.TimePoint;
export import Trinex.Core.ETL;

export namespace Trinex
{
	class trinex_api TimePoint final
	{
	public:
		static inline constexpr u64 invalid_value = ~static_cast<u64>(0);

		struct Hash
		{
			usize operator()(const TimePoint& time_point) const noexcept;
		};

	private:
		u64 m_time_point;

	public:
		TimePoint(u64 time_point = invalid_value);
		TimePoint(const TimePoint&) = default;
		TimePoint(TimePoint&&)      = default;
		explicit TimePoint(StringView value);
		explicit TimePoint(const String& value);
		explicit TimePoint(const char* value);

		TimePoint& operator=(const TimePoint&) = default;
		TimePoint& operator=(TimePoint&&)      = default;
		TimePoint& operator=(u64 time_point);
		TimePoint& operator=(StringView value);
		TimePoint& operator=(const String& value);
		TimePoint& operator=(const char* value);

		static TimePoint now();
		static TimePoint parse(StringView value);
		static bool try_parse(const String& value, TimePoint& out);
		static bool try_parse(const char* value, TimePoint& out);
		static bool try_parse(StringView value, TimePoint& out);

		String to_string() const;
		const TimePoint& to_string(String& out) const;

		inline bool is_valid() const { return m_time_point != invalid_value; }
		inline TimePoint& clear() { trinex_this_return(m_time_point = invalid_value); }
		inline u64 value() const { return m_time_point; }

		inline operator u64() const { return m_time_point; }
		inline bool operator==(const TimePoint& other) const { return m_time_point == other.m_time_point; }
		inline bool operator!=(const TimePoint& other) const { return m_time_point != other.m_time_point; }
		inline bool operator<(const TimePoint& other) const { return m_time_point < other.m_time_point; }
		inline bool operator<=(const TimePoint& other) const { return m_time_point <= other.m_time_point; }
		inline bool operator>(const TimePoint& other) const { return m_time_point > other.m_time_point; }
		inline bool operator>=(const TimePoint& other) const { return m_time_point >= other.m_time_point; }
		inline explicit operator bool() const { return is_valid(); }

		template<typename Ar>
		void serialize(Ar& ar)
		{
			ar(m_time_point);
		}

	};

	template<>
	struct Hash<TimePoint>
	{
		usize operator()(const TimePoint& time_point) const noexcept
		{
			static TimePoint::Hash hash;
			return hash(time_point);
		}
	};
} // namespace Trinex
