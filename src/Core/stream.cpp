module Trinex.Core.Stream;
import Trinex.Core.Math;
import Trinex.Core.Memory;

namespace Trinex
{
	bool BlobStream::readable() const
	{
		return true;
	}

	bool BlobStream::flush()
	{
		return true;
	}

	u64 BlobStream::offset(i64 value, IOWhence whence)
	{
		usize base = 0;

		switch (whence)
		{
			case IOWhence::Begin: base = 0; break;
			case IOWhence::Current: base = m_offset; break;
			case IOWhence::End: base = size(); break;
			default: return m_offset;
		}

		if (value >= 0)
		{
			const usize delta        = static_cast<usize>(value);
			constexpr usize max_value = ~usize{0};
			m_offset                  = base > max_value - delta ? max_value : base + delta;
		}
		else
		{
			const usize delta = static_cast<usize>(-(value + 1)) + 1;
			m_offset          = delta > base ? 0 : base - delta;
		}

		return m_offset;
	}

	u64 BlobStream::offset() const
	{
		return m_offset;
	}

	usize BlobStream::read(void* buffer, usize count)
	{
		if (!buffer || count == 0)
			return 0;

		const usize blob_size = size();

		if (m_offset >= blob_size)
			return 0;

		const usize available = blob_size - m_offset;
		const usize read_size = Math::min(count, available);
		const u8* blob_data   = data();

		if (!blob_data)
			return 0;

		Memory::copy(buffer, blob_data + m_offset, read_size);
		m_offset += read_size;
		return read_size;
	}

	usize BlobStream::write(const void* buffer, usize count)
	{
		if (!writable() || !buffer || count == 0)
			return 0;

		constexpr usize max_value = ~usize{0};

		if (count > max_value - m_offset)
			return 0;

		const usize required = m_offset + count;
		usize blob_size      = size();

		if (required > blob_size)
			resize(required);

		blob_size = size();

		if (m_offset >= blob_size)
			return 0;

		const usize write_size = Math::min(count, blob_size - m_offset);
		u8* blob_data          = data();

		if (!blob_data)
			return 0;

		Memory::copy(blob_data + m_offset, buffer, write_size);
		m_offset += write_size;

		return write_size;
	}

} // namespace Trinex
