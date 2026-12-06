export module Trinex.Core.Stream;
export import Trinex.Core.RefCounted;
export import Trinex.Core.ETL;

export namespace Trinex
{
	class trinex_api Stream : public RefCounted
	{
	public:
		virtual ~Stream() = default;

		virtual bool readable() const = 0;
		virtual bool writable() const = 0;

		virtual u64 offset(i64 value, IOWhence whence = IOWhence::Current) = 0;
		virtual u64 offset() const                                         = 0;
		virtual usize read(void* buffer, usize size)                       = 0;
		virtual usize write(const void* buffer, usize size)                = 0;
		virtual bool flush()                                               = 0;

		template<typename T>
		    requires etl::is_trivially_copyable_v<T>
		bool read(T& value)
		{
			u8* data = reinterpret_cast<u8*>(&value);
			return read(data, sizeof(T)) == sizeof(T);
		}

		template<typename T>
		    requires etl::is_trivially_copyable_v<T>
		bool write(const T& value)
		{
			const u8* data = reinterpret_cast<const u8*>(&value);
			return write(data, sizeof(T)) == sizeof(T);
		}
	};

	class trinex_api BlobStream : public Stream
	{
	private:
		usize m_offset = 0;

	protected:
		virtual u8* data()              = 0;
		virtual usize size() const      = 0;
		virtual bool resize(usize size) = 0;

	public:
		bool readable() const override;
		bool flush() override;

		u64 offset(i64 value, IOWhence whence = IOWhence::Current) override;
		u64 offset() const override;

		usize read(void* buffer, usize size) override;
		usize write(const void* buffer, usize size) override;

		[[nodiscard]] bool eof() const { return m_offset >= size(); }
		[[nodiscard]] usize remaining() const { return m_offset < size() ? size() - m_offset : 0; }
	};

	template<typename T>
	concept StreamMemoryBlob = requires(T& buffer) {
		typename T::value_type;
		{ buffer.data() } -> etl::convertible_to<typename T::value_type*>;
		{ buffer.size() } -> etl::convertible_to<usize>;
	};

	template<typename T>
	concept StreamResizableBlob = requires(T& buffer, usize size) { buffer.resize(size); };

	class MemoryStream final : public BlobStream
	{
	private:
		u8* m_memory;
		usize m_size;

	public:
		MemoryStream(void* memory, usize size) : m_memory(static_cast<u8*>(memory)), m_size(memory ? size : 0) {}

		bool writable() const override { return true; }
		u8* data() override { return m_memory; }
		usize size() const override { return m_size; }
		bool resize(usize size) override { return false; }
	};

	template<StreamMemoryBlob Buffer>
	class BufferStream final : public BlobStream
	{
		static_assert(etl::is_trivially_copyable_v<typename Buffer::value_type>);

	private:
		Buffer& m_buffer;

	public:
		BufferStream(Buffer& buffer) : m_buffer(buffer) {}

		bool writable() const override { return true; }

		u8* data() override { return reinterpret_cast<u8*>(m_buffer.data()); }

		usize size() const override
		{
			constexpr usize element_size = sizeof(typename Buffer::value_type);
			constexpr usize maximum_size = ~usize{0};
			const usize count            = m_buffer.size();
			return count > maximum_size / element_size ? maximum_size : count * element_size;
		}

		bool resize(usize size) override
		{
			if constexpr (StreamResizableBlob<Buffer>)
			{
				const usize element_size = sizeof(typename Buffer::value_type);
				const usize count        = size / element_size + (size % element_size != 0);

				m_buffer.resize(count);
				return m_buffer.size() >= count;
			}
			else
			{
				return false;
			}
		}
	};

} // namespace Trinex
