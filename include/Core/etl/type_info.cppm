module;
#include <Core/definitions.hpp>
export module Trinex.Core.ETL:TypeInfo;
export import Trinex.Core.Types;
export import Trinex.Core.Memory;
export import :String;
export import :TypeTraits;
export import :Functional;

export namespace Trinex
{
	struct TypeInfo
	{
		const void* runtime;
		StringView name;
		u64 hash;
		u32 size;
		u32 alignment;

		constexpr bool operator==(const TypeInfo& other) const noexcept;

		template<typename T>
		constexpr bool is() const;

		template<typename T>
		static constexpr const TypeInfo& from();

		template<typename T>
		static consteval auto name_of();

		template<typename T>
		static consteval auto hash_of();

		static constexpr usize hash_of(StringView name);
	};

	template<>
	struct Hash<TypeInfo>
	{
		usize operator()(const TypeInfo& info) const { return info.runtime ? Hash<const void*>()(info.runtime) : info.hash; }
	};

	namespace type_info_detail
	{
		template<typename T>
		inline constexpr auto type_name_storage = TypeInfo::name_of<T>();

		template<typename T>
		inline constexpr TypeInfo info_storage = [] {
			constexpr auto& name = type_name_storage<T>;

			if constexpr (etl::is_void_v<T>)
				return TypeInfo{nullptr, name.view(), TypeInfo::hash_of(name.view()), 0, 0};
			else
				return TypeInfo{nullptr, name.view(), TypeInfo::hash_of(name.view()), sizeof(T), alignof(T)};
		}();
	} // namespace type_info_detail

	constexpr bool TypeInfo::operator==(const TypeInfo& other) const noexcept
	{
		if (runtime || other.runtime)
			return runtime == other.runtime;

		if (hash != other.hash || name != other.name)
			return false;

		return true;
	}

	template<typename T>
	constexpr bool TypeInfo::is() const
	{
		return from<T>() == *this;
	}

	template<typename T>
	constexpr const TypeInfo& TypeInfo::from()
	{
		return type_info_detail::info_storage<T>;
	}

	template<typename T>
	consteval auto TypeInfo::name_of()
	{
#if defined(__clang__)
		constexpr StringView function = trinex_function_signature;
		constexpr StringView prefix   = "[T = ";
		constexpr StringView suffix   = "]";
#elif defined(__GNUC__)
		constexpr StringView function = trinex_function_signature;
		constexpr StringView prefix   = "with T = ";
		constexpr StringView suffix   = "]";
#elif defined(_MSC_VER)
		constexpr StringView function = trinex_function_signature;
		constexpr StringView prefix   = "type_name_array<";
		constexpr StringView suffix   = ">(void)";
#else
	#error Unsupported compiler
#endif

		constexpr usize start = function.find(prefix);
		constexpr usize end   = function.find(suffix);

		static_assert(start != StringView::npos && end != StringView::npos);

		constexpr usize begin = start + prefix.size();
		static_assert(begin < end);

		FixedString<end - begin + 1> result{};

		for (usize i = 0; i < end - begin; ++i)
			result.data[i] = function[begin + i];

		return result;
	}

	template<typename T>
	consteval auto TypeInfo::hash_of()
	{
		return hash_of(name_of<T>());
	}

	constexpr usize TypeInfo::hash_of(StringView name)
	{
		return Memory::fnv1a(name.data(), name.size());
	}
} // namespace Trinex
