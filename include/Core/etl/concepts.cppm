module;
#include <Core/etl/std.hpp>
export module Trinex.Core.ETL:Concepts;
export import Trinex.Core.Types;
export import :TypeTraits;

export namespace Trinex
{
	namespace etl
	{
		using std::assignable_from;
		using std::common_reference_with;
		using std::common_with;
		using std::constructible_from;
		using std::convertible_to;
		using std::copy_constructible;
		using std::copyable;
		using std::default_initializable;
		using std::derived_from;
		using std::destructible;
		using std::equality_comparable;
		using std::equality_comparable_with;
		using std::equivalence_relation;
		using std::floating_point;
		using std::integral;
		using std::invocable;
		using std::movable;
		using std::move_constructible;
		using std::predicate;
		using std::regular;
		using std::regular_invocable;
		using std::relation;
		using std::same_as;
		using std::semiregular;
		using std::signed_integral;
		using std::strict_weak_order;
		using std::swappable;
		using std::swappable_with;
		using std::totally_ordered;
		using std::totally_ordered_with;
		using std::unsigned_integral;

		template<typename T>
		concept arithmetic = integral<T> || floating_point<T>;

		template<typename T, typename... Ts>
		concept any_of = is_any_of_v<T, Ts...>;

		template<typename T, template<typename...> typename Template>
		concept specialization_of = is_specialization_of_v<T, Template>;
	} // namespace etl
} // namespace Trinex
