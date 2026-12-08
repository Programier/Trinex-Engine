module Trinex.Core.Types.UUID;

namespace Trinex
{
	namespace
	{
		static constexpr char hex_digits[] = "0123456789ABCDEF";

		static inline i32 hex_value_of(char ch)
		{
			if (ch >= '0' && ch <= '9')
				return ch - '0';

			if (ch >= 'a' && ch <= 'f')
				return ch - 'a' + 10;

			if (ch >= 'A' && ch <= 'F')
				return ch - 'A' + 10;

			return -1;
		}

	} // namespace

	usize UUID::Hash::operator()(const UUID& uuid) const noexcept
	{
		usize result = 1469598103934665603ull;

		for (usize index = 0; index < UUID::byte_count; ++index)
		{
			const u8 byte = uuid.data()[index];
			result ^= byte;
			result *= 1099511628211ull;
		}

		return result;
	}

	UUID::UUID(u128 uuid) : m_uuid(uuid) {}

	UUID::UUID(u64 high, u64 low) : UUID((u128(high) << 64) | u128(low)) {}

	UUID::UUID(StringView value) : UUID()
	{
		try_parse(value, *this);
	}

	UUID::UUID(const String& value) : UUID(StringView(value)) {}

	UUID::UUID(const char* value) : UUID(value ? StringView(value) : StringView()) {}

	UUID& UUID::operator=(StringView value)
	{
		try_parse(value, *this);
		return *this;
	}

	UUID& UUID::operator=(const String& value)
	{
		return operator=(StringView(value));
	}

	UUID& UUID::operator=(const char* value)
	{
		return operator=(value ? StringView(value) : StringView());
	}

	UUID UUID::generate()
	{
		return {};
	}

	UUID UUID::parse(StringView value)
	{
		UUID uuid;
		try_parse(value, uuid);
		return uuid;
	}

	bool UUID::try_parse(const String& value, UUID& out)
	{
		return try_parse(StringView(value), out);
	}

	bool UUID::try_parse(const char* value, UUID& out)
	{
		return try_parse(value ? StringView(value) : StringView(), out);
	}

	bool UUID::try_parse(StringView value, UUID& out)
	{
		out = UUID();

		if (value.size() == 38 && value[0] == '{' && value[37] == '}')
			value = value.substr(1, 36);

		if (value.size() != 36 || value[8] != '-' || value[13] != '-' || value[18] != '-' || value[23] != '-')
			return false;

		for (usize index = 0; index < byte_count; ++index)
		{
			const usize offset = index * 2 + (index >= 4) + (index >= 6) + (index >= 8) + (index >= 10);
			const i32 high     = hex_value_of(value[offset]);
			const i32 low      = hex_value_of(value[offset + 1]);

			if (high < 0 || low < 0)
			{
				out = UUID();
				return false;
			}

			out.data()[index] = static_cast<u8>((high << 4) | low);
		}

		return true;
	}

	u8 UUID::variant() const
	{
		const u8 octet = data()[8];

		if ((octet & 0x80) == 0x00)
			return 0;

		if ((octet & 0xC0) == 0x80)
			return 1;

		if ((octet & 0xE0) == 0xC0)
			return 2;

		return 3;
	}

	String UUID::to_string() const
	{
		String out;
		out.reserve(36);
		to_string(out);
		return out;
	}

	const UUID& UUID::to_string(String& out) const
	{
		out.reserve(out.size() + 36);

		for (usize index = 0; index < byte_count; ++index)
		{
			if (index == 4 || index == 6 || index == 8 || index == 10)
				out.push_back('-');

			const u8 byte = data()[index];
			out.push_back(hex_digits[(byte >> 4) & 0x0F]);
			out.push_back(hex_digits[byte & 0x0F]);
		}

		return *this;
	}
} // namespace Trinex
