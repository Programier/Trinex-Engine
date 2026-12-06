export module Trinex.Core.Archive;
export import Trinex.Core.Stream;
export import Trinex.Core.Memory;

namespace Trinex::detail
{
	template<typename T>
	concept primitive_serializable = etl::arithmetic<T> || etl::is_enum_v<T>;

	template<typename T, typename Ar>
	concept member_serializable = requires(Ar& ar, T& value) { value.serialize(ar); };

	void serialize() = delete;

	template<typename T, typename Ar>
	concept adl_serializable = requires(Ar& ar, T& value) { serialize(ar, value); };

	template<typename Ar, adl_serializable<Ar> T>
	void serialize_adl(Ar& ar, T& value)
	{
		serialize(ar, value);
	}
} // namespace Trinex::detail

export namespace Trinex
{
	enum class ArchiveMode : u8
	{
		Read,
		Write,
	};

	class Archive
	{
	private:
		Ref<Stream> m_stream;
		ArchiveMode m_mode;

	public:
		trinex_non_copyable(Archive);
		trinex_non_moveable(Archive);

		Archive(Ref<Stream> stream, ArchiveMode mode) : m_stream(etl::move(stream)), m_mode(mode)
		{
			Assert::verify(static_cast<bool>(m_stream));
		}

		inline bool is_reading() const { return m_mode == ArchiveMode::Read; }
		inline bool is_writing() const { return m_mode == ArchiveMode::Write; }
		inline Stream* stream() const { return m_stream.value(); }

		void serialize_bytes(void* data, usize size)
		{
			if (size == 0)
				return;

			if (is_reading())
			{
				m_stream->read(data, size);
			}
			else
			{
				m_stream->write(data, size);
			}
		}

		template<typename T>
		    requires(!etl::is_const_v<T> && !etl::is_volatile_v<T>)
		Archive& serialize(T& value)
		{
			if constexpr (detail::primitive_serializable<T>)
			{
				serialize_bytes(&value, sizeof(T));
			}
			else if constexpr (detail::member_serializable<Archive, T>)
			{
				value.serialize(*this);
			}
			else if constexpr (detail::adl_serializable<Archive, T>)
			{
				detail::serialize_adl(*this, value);
			}
			else
			{
				static_assert(detail::member_serializable<Archive, T> || detail::adl_serializable<Archive, T>,
				              "Type does not support serialization");
			}

			return *this;
		}

		template<typename... Ts>
		Archive& operator()(Ts&... values)
		{
			(serialize(values), ...);
			return *this;
		}

		template<typename T>
		Archive& operator&(T& value)
		{
			return serialize(value);
		}
	};
} // namespace Trinex
