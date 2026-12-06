export module Trinex.Core.Blob;
export import Trinex.Core.RefCounted;
export import Trinex.Core.Assert;

export namespace Trinex
{
	class trinex_api Blob : public RefCounted
	{
	public:
		virtual ~Blob() = default;

		virtual usize size() const     = 0;
		virtual u8* data()             = 0;
		virtual const u8* data() const = 0;

		[[nodiscard]] bool empty() const { return size() == 0; }
		[[nodiscard]] u8* begin() { return data(); }
		[[nodiscard]] u8* end()
		{
			u8* ptr = data();
			return ptr ? ptr + size() : nullptr;
		}
		[[nodiscard]] const u8* begin() const { return data(); }
		[[nodiscard]] const u8* end() const
		{
			const u8* ptr = data();
			return ptr ? ptr + size() : nullptr;
		}

		template<typename T>
		    requires requires { typename T::value_type; } && etl::is_trivially_copyable_v<typename T::value_type>
		T as()
		{
			using Value = typename T::value_type;

			Assert::assertion(size() % sizeof(Value) == 0);
			Assert::assertion(reinterpret_cast<uptr>(data()) % alignof(Value) == 0);
			return T{reinterpret_cast<Value*>(data()), size() / sizeof(Value)};
		}

		template<typename T>
		    requires requires { typename T::value_type; } && etl::is_trivially_copyable_v<typename T::value_type>
		T as() const
		{
			using Value = typename T::value_type;

			Assert::assertion(size() % sizeof(Value) == 0);
			Assert::assertion(reinterpret_cast<uptr>(data()) % alignof(Value) == 0);
			return T{reinterpret_cast<const Value*>(data()), size() / sizeof(Value)};
		}
	};
} // namespace Trinex
