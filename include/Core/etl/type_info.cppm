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
		u64 hash;
		u32 size;
		u32 alignment;

		constexpr bool operator==(const TypeInfo& other) const noexcept;

		template<typename T>
		constexpr bool is() const;

		template<typename T>
		static constexpr const TypeInfo& from();

		template<typename T>
		static consteval auto hash_of();
	};

	template<>
	struct Hash<TypeInfo>
	{
		constexpr u64 operator()(const TypeInfo& info) const
		{
			return info.runtime ? Hash<const void*>()(info.runtime) : info.hash;
		}
	};

	namespace type_info_detail
	{
		template<typename T>
		inline constexpr TypeInfo info_storage = [] {
			if constexpr (etl::is_void_v<T>)
				return TypeInfo{nullptr, TypeInfo::hash_of<T>(), 0, 0};
			else
				return TypeInfo{nullptr, TypeInfo::hash_of<T>(), sizeof(T), alignof(T)};
		}();
	} // namespace type_info_detail

	constexpr bool TypeInfo::operator==(const TypeInfo& other) const noexcept
	{
		if (this == &other)
			return true;

		if (runtime || other.runtime)
			return runtime == other.runtime;

		return hash == other.hash;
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
	consteval auto TypeInfo::hash_of()
	{
		constexpr StringView name = trinex_function_signature;
		return Memory::fnv1a64(name.data(), name.size());
	}
} // namespace Trinex
