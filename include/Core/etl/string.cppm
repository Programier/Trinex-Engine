module;
#include <Core/etl/std.hpp>
export module Trinex.Core.ETL:String;
export import Trinex.Core.Types;

export namespace Trinex
{
	using String     = std::string;
	using StringView = std::string_view;

	using std::operator+;
	using std::operator==;
	using std::operator<=>;
	using std::operator<<;
	using std::operator>>;

	template<typename Ar>
	void serialize(Ar& ar, String& string)
	{
		usize size = string.length();
		ar(size);

		if (ar.is_reading())
		{
			string.resize(size);
			ar.read(string.data(), size);
		}
		else if (ar.is_saving())
		{
			ar.write(string.data(), size);
		}
	}

	template<usize N>
	struct FixedString
	{
		static_assert(N > 0);

		using value_type             = char;
		using size_type              = usize;
		using const_reference        = const char&;
		using const_pointer          = const char*;
		using const_iterator         = const char*;
		using const_reverse_iterator = std::reverse_iterator<const_iterator>;

		static constexpr usize npos = StringView::npos;

		char data[N]{};

		constexpr FixedString() noexcept = default;

		constexpr FixedString(const char (&str)[N]) noexcept
		{
			for (usize i = 0; i < N - 1; ++i)
				data[i] = str[i];
		}

		constexpr usize size() const noexcept { return N - 1; }

		constexpr usize length() const noexcept { return size(); }

		constexpr bool empty() const noexcept { return size() == 0; }

		constexpr const char* c_str() const noexcept { return data; }

		constexpr const char& operator[](usize index) const noexcept { return data[index]; }

		constexpr const char& at(usize index) const { return view().at(index); }

		constexpr const char& front() const noexcept { return data[0]; }

		constexpr const char& back() const noexcept { return data[size() - 1]; }

		constexpr const_iterator begin() const noexcept { return data; }

		constexpr const_iterator end() const noexcept { return data + size(); }

		constexpr const_iterator cbegin() const noexcept { return begin(); }

		constexpr const_iterator cend() const noexcept { return end(); }

		constexpr const_reverse_iterator rbegin() const noexcept { return const_reverse_iterator(end()); }

		constexpr const_reverse_iterator rend() const noexcept { return const_reverse_iterator(begin()); }

		constexpr const_reverse_iterator crbegin() const noexcept { return rbegin(); }

		constexpr const_reverse_iterator crend() const noexcept { return rend(); }

		constexpr StringView view() const noexcept { return StringView(data, size()); }

		constexpr operator StringView() const noexcept { return view(); }

		constexpr String to_string() const { return String(begin(), end()); }

		template<usize M>
		constexpr bool operator==(const FixedString<M>& other) const noexcept
		{
			return view() == other.view();
		}

		template<usize M>
		constexpr bool operator==(const char (&other)[M]) const noexcept
		{
			return *this == FixedString<M>(other);
		}

		constexpr bool operator==(StringView other) const noexcept { return view() == other; }

		template<usize M>
		constexpr auto operator<=>(const FixedString<M>& other) const noexcept
		{
			return view() <=> other.view();
		}

		template<usize M>
		constexpr auto operator<=>(const char (&other)[M]) const noexcept
		{
			return *this <=> FixedString<M>(other);
		}

		constexpr auto operator<=>(StringView other) const noexcept { return view() <=> other; }

		template<usize M>
		constexpr auto operator+(const FixedString<M>& other) const noexcept
		{
			FixedString<N + M - 1> result;

			for (usize i = 0; i < size(); ++i)
				result.data[i] = data[i];

			for (usize i = 0; i < other.size(); ++i)
				result.data[size() + i] = other[i];

			return result;
		}

		template<usize M>
		constexpr auto operator+(const char (&other)[M]) const noexcept
		{
			return *this + FixedString<M>(other);
		}

		constexpr StringView substr(usize pos = 0, usize count = npos) const { return view().substr(pos, count); }

		template<usize Pos, usize Count = npos>
		constexpr auto substr() const noexcept
		{
			static_assert(Pos <= N - 1);

			constexpr usize available = Pos < N ? N - 1 - Pos : 0;
			constexpr usize count     = Count < available ? Count : available;

			FixedString<count + 1> result;

			for (usize i = 0; i < count; ++i)
				result.data[i] = data[Pos + i];

			return result;
		}

		constexpr usize find(StringView value, usize pos = 0) const noexcept
		{
			if (pos > size() || value.size() > size() - pos)
				return npos;

			for (usize i = pos; i <= size() - value.size(); ++i)
			{
				if (view().substr(i, value.size()) == value)
					return i;
			}

			return npos;
		}

		constexpr usize find(char value, usize pos = 0) const noexcept { return find(StringView(&value, 1), pos); }

		constexpr usize rfind(StringView value, usize pos = npos) const noexcept
		{
			if (value.size() > size())
				return npos;

			usize i = size() - value.size();

			if (pos < i)
				i = pos;

			for (;; --i)
			{
				if (view().substr(i, value.size()) == value)
					return i;

				if (i == 0)
					break;
			}

			return npos;
		}

		constexpr usize rfind(char value, usize pos = npos) const noexcept { return rfind(StringView(&value, 1), pos); }
		constexpr bool contains(StringView value) const noexcept { return find(value) != npos; }
		constexpr bool contains(char value) const noexcept { return find(value) != npos; }
		constexpr bool starts_with(StringView value) const noexcept { return view().starts_with(value); }
		constexpr bool starts_with(char value) const noexcept { return view().starts_with(value); }
		constexpr bool ends_with(StringView value) const noexcept { return view().ends_with(value); }
		constexpr bool ends_with(char value) const noexcept { return view().ends_with(value); }
	};

	template<usize N>
	FixedString(const char (&)[N]) -> FixedString<N>;

	template<usize N, usize M>
	constexpr auto operator+(const char (&lhs)[N], const FixedString<M>& rhs) noexcept
	{
		return FixedString<N>(lhs) + rhs;
	}

	template<typename T>
	class StringFormatArgument
	{
	public:
		using value_type = std::remove_cvref_t<T>;
		constexpr StringFormatArgument(const value_type& value) noexcept : m_value(value) {}
		constexpr const value_type& value() const noexcept { return m_value; }

	private:
		const value_type& m_value;
	};

	template<typename... Args>
	using FormatString = std::format_string<StringFormatArgument<Args>...>;

	using StringFormatContext      = std::format_context;
	using StringFormatParseContext = std::format_parse_context;

	template<typename T>
	struct StringFormatter : std::formatter<T, char>
	{
	};

	namespace etl
	{
		trinex_api StringView trim(std::string_view value);
		trinex_api StringView lstrip(const StringView& line, const StringView& chars = " \t\n\r");
		trinex_api StringView rstrip(const StringView& line, const StringView& chars = " \t\n\r");
		trinex_api StringView lstrip(const StringView& line, bool (*callback)(char ch));
		trinex_api StringView rstrip(const StringView& line, bool (*callback)(char ch));

		inline StringView strip(const StringView& line, const StringView& chars = " \t\n\r")
		{
			return lstrip(rstrip(line, chars), chars);
		}

		inline StringView strip(const StringView& line, bool (*callback)(char ch))
		{
			return lstrip(rstrip(line, callback), callback);
		}

		inline StringView split(StringView& input, StringView separator)
		{
			const StringView::size_type position = separator.empty() ? StringView::npos : input.find(separator);
			const StringView result              = input.substr(0, position);

			input = position == StringView::npos ? StringView() : input.substr(position + separator.size());
			return result;
		}

		trinex_api usize parse(StringView text, bool& value);
		trinex_api usize parse(StringView text, i64& value);
		trinex_api usize parse(StringView text, u64& value);
		trinex_api usize parse(StringView text, f64& value);

		trinex_api bool format(String& stream, bool value);
		trinex_api bool format(String& stream, i64 value);
		trinex_api bool format(String& stream, u64 value);
		trinex_api bool format(String& stream, f64 value);

		template<typename... Args>
		bool format_to(String& stream, FormatString<Args...> fmt, Args&&... args)
		{
			std::format_to(std::back_inserter(stream), fmt, StringFormatArgument<Args>(args)...);
			return true;
		}

		template<typename... Args>
		String format(FormatString<Args...> fmt, Args&&... args)
		{
			return std::format(fmt, StringFormatArgument<Args>(args)...);
		}

		template<typename... Args>
		bool vformat_to(String& stream, StringView fmt, Args&&... args)
		{
			std::vformat_to(std::back_inserter(stream), fmt, std::make_format_args(args...));
			return true;
		}

		template<typename... Args>
		String vformat(StringView fmt, Args&&... args)
		{
			return std::vformat(fmt, std::make_format_args(args...));
		}
	} // namespace etl
} // namespace Trinex

namespace std
{
	export template<typename T>
	struct formatter<Trinex::StringFormatArgument<T>, char> : public Trinex::StringFormatter<std::remove_cvref_t<T>>
	{
		using Base = Trinex::StringFormatter<std::remove_cvref_t<T>>;

		constexpr auto format(const Trinex::StringFormatArgument<T>& argument, Trinex::StringFormatContext& context) const
		{
			return Base::format(argument.value(), context);
		}
	};
} // namespace std
