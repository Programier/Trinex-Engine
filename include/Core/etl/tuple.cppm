module;
#include <Core/etl/std.hpp>

export module Trinex.Core.ETL:Tuple;

export namespace Trinex
{
	template<typename... Args>
	using Tuple = std::tuple<Args...>;
	
	namespace etl
	{
		// Element access
		using std::get;
		
		// Type traits
		using std::tuple_size;
		using std::tuple_size_v;
		using std::tuple_element;
		using std::tuple_element_t;
		
		// Construction
		using std::make_tuple;
		using std::forward_as_tuple;
		using std::tie;
		using std::tuple_cat;
		
		// Invocation
		using std::apply;
		using std::make_from_tuple;
		
		// Utilities
		using std::ignore;
	}
} // namespace Trinex
