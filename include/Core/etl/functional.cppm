module;
#include <Core/etl/std.hpp>
export module Trinex.Core.ETL:Functional;

export namespace Trinex
{
	template<typename Type>
	struct Hash : std::hash<Type>
	{
	};

	template<typename T>
	struct Less : std::less<T>
	{
	};

	template<typename T>
	struct Greater : std::greater<T>
	{
	};

	template<typename T>
	struct LessEqual : std::less_equal<T>
	{
	};

	template<typename T>
	struct GreaterEqual : std::greater_equal<T>
	{
	};

	template<typename T>
	struct EqualTo : std::equal_to<T>
	{
	};

	template<typename T>
	struct NotEqualTo : std::not_equal_to<T>
	{
	};

	namespace etl
	{
		using std::invoke;
	}
} // namespace Trinex
