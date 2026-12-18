module Trinex.Core.ETL;
import :Array;

namespace Trinex
{
	template<typename T>
	Atomic<T>* LinearHandleBase<T>::allocator() noexcept
	{
		static Atomic<T> counter{0};
		return &counter;
	}

	template Atomic<u8>* LinearHandleBase<u8>::allocator();
	template Atomic<u16>* LinearHandleBase<u16>::allocator();
	template Atomic<u32>* LinearHandleBase<u32>::allocator();
	template Atomic<u64>* LinearHandleBase<u64>::allocator();
	template Atomic<u128>* LinearHandleBase<u128>::allocator();
} // namespace Trinex
