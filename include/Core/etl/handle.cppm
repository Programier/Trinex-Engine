export module Trinex.Core.ETL:Handle;
export import Trinex.Core.Types;
export import :Atomic;
export import :Functional;
export import :TypeTraits;

export namespace Trinex
{
	template<typename Value = u64>
	class LinearHandleBase
	{
		static_assert(etl::is_unsigned_v<Value>, "A handle value must be an unsigned integer type.");

	protected:
		static Atomic<Value>* allocator() noexcept;

	public:
		using value_type               = Value;
		static constexpr Value invalid = 0;

		constexpr LinearHandleBase() noexcept = default;
		explicit constexpr LinearHandleBase(Value value) noexcept : m_value(value) {}

		[[nodiscard]] constexpr Value value() const noexcept { return m_value; }
		[[nodiscard]] constexpr bool is_valid() const noexcept { return m_value != invalid; }
		[[nodiscard]] explicit constexpr operator bool() const noexcept { return is_valid(); }
		[[nodiscard]] explicit constexpr operator Value() const noexcept { return m_value; }
		constexpr void reset() noexcept { m_value = invalid; }

		constexpr bool operator==(const LinearHandleBase&) const noexcept = default;
		constexpr bool operator<(const LinearHandleBase& other) const noexcept { return m_value < other.m_value; }
		constexpr bool operator<=(const LinearHandleBase& other) const noexcept { return m_value <= other.m_value; }
		constexpr bool operator>(const LinearHandleBase& other) const noexcept { return m_value > other.m_value; }
		constexpr bool operator>=(const LinearHandleBase& other) const noexcept { return m_value >= other.m_value; }

	protected:
		Value m_value = invalid;
	};

	/** A monotonically allocated, strongly typed handle. Each Tag has its own counter. */
	template<typename Tag, typename Value = u64>
	class LinearHandle : public LinearHandleBase<Value>
	{
		using Base = LinearHandleBase<Value>;

	public:
		using tag_type   = Tag;
		using value_type = typename Base::value_type;

		using Base::Base;
		using Base::invalid;

		[[nodiscard]] static LinearHandle allocate() noexcept
		{
			static Atomic<Value>* counter = LinearHandleBase<Value>::allocator();

			Value value = counter->fetch_add(1, etl::memory_order_relaxed);

			if (value == Base::invalid)
				value = counter->fetch_add(1, etl::memory_order_relaxed);

			return LinearHandle(value);
		}

		[[nodiscard]] static constexpr LinearHandle from_value(Value value) noexcept { return LinearHandle(value); }

		constexpr bool operator==(const LinearHandle&) const noexcept = default;
		constexpr bool operator<(const LinearHandle& other) const noexcept { return this->value() < other.value(); }
		constexpr bool operator<=(const LinearHandle& other) const noexcept { return this->value() <= other.value(); }
		constexpr bool operator>(const LinearHandle& other) const noexcept { return this->value() > other.value(); }
		constexpr bool operator>=(const LinearHandle& other) const noexcept { return this->value() >= other.value(); }
	};

	/** A packed index/generation value holder for stale-handle detection. */
	template<typename Value = u64, usize IndexBits = sizeof(Value) * 4>
	class GenerationHandleBase
	{
		static_assert(etl::is_unsigned_v<Value>, "A handle value must be an unsigned integer type.");
		static_assert(IndexBits > 0 && IndexBits < sizeof(Value) * 8, "IndexBits must leave room for a generation.");

	public:
		using value_type                       = Value;
		static constexpr usize value_bits      = sizeof(Value) * 8;
		static constexpr usize index_bits      = IndexBits;
		static constexpr usize generation_bits = value_bits - index_bits;
		static constexpr Value invalid         = 0;
		static constexpr Value index_mask      = (Value{1} << index_bits) - 1;
		static constexpr Value generation_mask = (Value{1} << generation_bits) - 1;

		constexpr GenerationHandleBase() noexcept = default;
		explicit constexpr GenerationHandleBase(Value value) noexcept : m_value(value) {}
		constexpr GenerationHandleBase(Value index, Value generation) noexcept : m_value(pack(index, generation)) {}

		[[nodiscard]] static constexpr Value pack(Value index, Value generation) noexcept
		{
			return (index & index_mask) | ((generation & generation_mask) << index_bits);
		}

		[[nodiscard]] constexpr Value value() const noexcept { return m_value; }
		[[nodiscard]] constexpr Value index() const noexcept { return m_value & index_mask; }
		[[nodiscard]] constexpr Value generation() const noexcept { return m_value >> index_bits; }
		[[nodiscard]] constexpr bool is_valid() const noexcept { return index() != invalid; }
		[[nodiscard]] explicit constexpr operator bool() const noexcept { return is_valid(); }
		[[nodiscard]] explicit constexpr operator Value() const noexcept { return m_value; }
		constexpr void reset() noexcept { m_value = invalid; }

		constexpr bool operator==(const GenerationHandleBase&) const noexcept = default;
		constexpr bool operator<(const GenerationHandleBase& other) const noexcept { return m_value < other.m_value; }
		constexpr bool operator<=(const GenerationHandleBase& other) const noexcept { return m_value <= other.m_value; }
		constexpr bool operator>(const GenerationHandleBase& other) const noexcept { return m_value > other.m_value; }
		constexpr bool operator>=(const GenerationHandleBase& other) const noexcept { return m_value >= other.m_value; }

	protected:
		Value m_value = invalid;
	};

	/** A strongly typed handle whose index can be reused with a new generation. */
	template<typename Tag, typename Value = u64, usize IndexBits = sizeof(Value) * 4>
	class GenerationHandle : public GenerationHandleBase<Value, IndexBits>
	{
		using Base = GenerationHandleBase<Value, IndexBits>;

	public:
		using tag_type   = Tag;
		using value_type = typename Base::value_type;

		using Base::Base;
		using Base::invalid;

		[[nodiscard]] static constexpr GenerationHandle from(Value value) noexcept { return GenerationHandle(value); }
		[[nodiscard]] static constexpr GenerationHandle make(Value index, Value generation = 0) noexcept
		{
			return GenerationHandle(index, generation);
		}

		[[nodiscard]] constexpr GenerationHandle with(Value generation) const noexcept { return make(this->index(), generation); }
		[[nodiscard]] constexpr GenerationHandle next() const noexcept { return with_generation(this->generation() + 1); }

		constexpr bool operator==(const GenerationHandle&) const noexcept = default;
		constexpr bool operator<(const GenerationHandle& other) const noexcept { return this->value() < other.value(); }
		constexpr bool operator<=(const GenerationHandle& other) const noexcept { return this->value() <= other.value(); }
		constexpr bool operator>(const GenerationHandle& other) const noexcept { return this->value() > other.value(); }
		constexpr bool operator>=(const GenerationHandle& other) const noexcept { return this->value() >= other.value(); }
	};

	// Backward-compatible name for the original linear handle.
	template<typename Tag, typename Value = u64>
	using Handle = LinearHandle<Tag, Value>;

	template<typename Tag, typename Value>
	struct Hash<LinearHandle<Tag, Value>>
	{
		[[nodiscard]] usize operator()(const LinearHandle<Tag, Value>& handle) const noexcept
		{
			return Hash<Value>{}(handle.value());
		}
	};

	template<typename Tag, typename Value, usize IndexBits>
	struct Hash<GenerationHandle<Tag, Value, IndexBits>>
	{
		[[nodiscard]] usize operator()(const GenerationHandle<Tag, Value, IndexBits>& handle) const noexcept
		{
			return Hash<Value>{}(handle.value());
		}
	};
} // namespace Trinex
