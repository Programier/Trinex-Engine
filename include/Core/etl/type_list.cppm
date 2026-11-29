export module Trinex.Core.ETL:TypeList;
export import Trinex.Core.Types;
export import :TypeTraits;
export import :Utility;
export import :Tuple;

namespace Trinex
{
	export template<class... Ts>
	struct TypeList;

	template<class... Lists>
	struct concat;

	template<>
	struct concat<>
	{
		using type = TypeList<>;
	};

	template<class... Ts>
	struct concat<TypeList<Ts...>>
	{
		using type = TypeList<Ts...>;
	};

	template<class... A, class... B, class... Rest>
	struct concat<TypeList<A...>, TypeList<B...>, Rest...> : concat<TypeList<A..., B...>, Rest...>
	{
	};

	template<class... Lists>
	using concat_t = typename concat<Lists...>::type;

	template<class List, usize... I>
	using select_t = TypeList<typename List::template type_at<I>...>;

	template<class List, usize Begin, usize End>
	struct slice
	{
		static_assert(Begin <= End && End <= List::size_v, "TypeList: slice out of bounds");

		template<usize... I>
		static auto make(etl::index_sequence<I...>) -> select_t<List, (Begin + I)...>;

		using type = decltype(make(etl::make_index_sequence<(Begin <= End ? End - Begin : 0)>{}));
	};

	template<class List>
	struct reverse
	{
		template<usize... I>
		static auto make(etl::index_sequence<I...>) -> select_t<List, (List::size_v - 1 - I)...>;

		using type = decltype(make(etl::make_index_sequence<List::size_v>{}));
	};

	template<class List, usize A, usize B>
	struct swap
	{
		static_assert(A < List::size_v && B < List::size_v, "TypeList: swap indices out of bounds");

		template<usize... I>
		static auto make(etl::index_sequence<I...>) -> select_t<List, (I == A ? B : (I == B ? A : I))...>;

		using type = decltype(make(etl::make_index_sequence<List::size_v>{}));
	};

	template<class List, class T>
	struct remove;

	template<class... Ts, class T>
	struct remove<TypeList<Ts...>, T>
	{
		using type = concat_t<etl::conditional_t<etl::is_same_v<Ts, T>, TypeList<>, TypeList<Ts>>...>;
	};

	template<class Left, class Right, bool Include>
	struct set_filter;

	template<class... A, class... B, bool Include>
	struct set_filter<TypeList<A...>, TypeList<B...>, Include>
	{
		using type =
		        concat_t<etl::conditional_t<(TypeList<B...>::template contains_v<A> == Include), TypeList<A>, TypeList<>>...>;
	};

	template<class Left, class Right>
	using intersection = set_filter<Left, Right, true>;

	template<class Left, class Right>
	using difference = set_filter<Left, Right, false>;

	template<class Acc, class T, class... Remaining>
	struct remove_first;

	template<class... Seen, class T>
	struct remove_first<TypeList<Seen...>, T>
	{
		using type = TypeList<Seen...>;
	};

	template<class... Seen, class T, class Head, class... Tail>
	struct remove_first<TypeList<Seen...>, T, Head, Tail...>
	{
		using type = etl::conditional_t<etl::is_same_v<Head, T>, TypeList<Seen..., Tail...>,
		                                typename remove_first<TypeList<Seen..., Head>, T, Tail...>::type>;
	};

	template<class List, usize Count>
	struct repeat
	{
		template<usize>
		using element = List;

		template<usize... I>
		static auto make(etl::index_sequence<I...>) -> concat_t<element<I>...>;

		using type = decltype(make(etl::make_index_sequence<Count>{}));
	};

	template<class List, class Other>
	struct is_subset : etl::bool_constant<false>
	{
	};

	template<class... A, class... B>
	struct is_subset<TypeList<A...>, TypeList<B...>> : etl::bool_constant<(TypeList<B...>::template contains_v<A> && ...)>
	{
	};

	template<class List, template<class> class Pred, bool Include>
	struct predicate_filter;

	template<class... Ts, template<class> class Pred, bool Include>
	struct predicate_filter<TypeList<Ts...>, Pred, Include>
	{
		using type = concat_t<etl::conditional_t<(bool(Pred<Ts>::value) == Include), TypeList<Ts>, TypeList<>>...>;
	};

	template<class List, template<class> class Pred>
	using filter = predicate_filter<List, Pred, true>;

	template<class List, template<class> class Pred>
	using reject = predicate_filter<List, Pred, false>;

	template<class Acc, class... Remaining>
	struct unique_acc;

	template<class... Seen>
	struct unique_acc<TypeList<Seen...>>
	{
		using type = TypeList<Seen...>;
	};

	template<class... Seen, class Head, class... Tail>
	struct unique_acc<TypeList<Seen...>, Head, Tail...>
	    : unique_acc<etl::conditional_t<(etl::is_same_v<Head, Seen> || ...), TypeList<Seen...>, TypeList<Seen..., Head>>, Tail...>
	{
	};

	template<class List>
	struct unique_list;

	template<class... U>
	struct unique_list<TypeList<U...>>
	{
		using type = typename unique_acc<TypeList<>, U...>::type;
	};

	template<class Acc, template<class, class> class Fn, class... Ts>
	struct fold;

	template<class Acc, template<class, class> class Fn>
	struct fold<Acc, Fn>
	{
		using type = Acc;
	};

	template<class Acc, template<class, class> class Fn, class Head, class... Tail>
	struct fold<Acc, Fn, Head, Tail...> : fold<typename Fn<Acc, Head>::type, Fn, Tail...>
	{
	};

	template<class Head, class List>
	struct prepend;

	template<class Head, class... Ts>
	struct prepend<Head, TypeList<Ts...>>
	{
		using type = TypeList<Head, Ts...>;
	};

	template<class Sorted, class T, template<class, class> class Less>
	struct sorted_insert;

	template<class T, template<class, class> class Less>
	struct sorted_insert<TypeList<>, T, Less>
	{
		using type = TypeList<T>;
	};

	template<class Head, class... Tail, class T, template<class, class> class Less>
	struct sorted_insert<TypeList<Head, Tail...>, T, Less>
	{
		using with_tail = typename sorted_insert<TypeList<Tail...>, T, Less>::type;
		using type      = etl::conditional_t<bool(Less<T, Head>::value), TypeList<T, Head, Tail...>,
		                                     typename prepend<Head, with_tail>::type>;
	};

	template<class Acc, template<class, class> class Less, class... Ts>
	struct sort_acc;

	template<class Acc, template<class, class> class Less>
	struct sort_acc<Acc, Less>
	{
		using type = Acc;
	};

	template<class Acc, template<class, class> class Less, class Head, class... Tail>
	struct sort_acc<Acc, Less, Head, Tail...> : sort_acc<typename sorted_insert<Acc, Head, Less>::type, Less, Tail...>
	{
	};

	template<class Left, class Right>
	struct zip;

	template<class... L, class... R>
	struct zip<TypeList<L...>, TypeList<R...>>
	{
		static_assert(sizeof...(L) == sizeof...(R), "TypeList: zip requires lists of equal size");
		using type = TypeList<TypeList<L, R>...>;
	};

	template<class Left, class Right>
	struct cartesian_product;

	template<class... L, class... R>
	struct cartesian_product<TypeList<L...>, TypeList<R...>>
	{
		template<class A>
		using row  = TypeList<TypeList<A, R>...>;
		using type = concat_t<row<L>...>;
	};

	// Defer creation of function signatures: a type list may contain void,
	// but a requested function signature may not accept those types.
	template<class List, class Return>
	struct function_forms;

	template<class... Args, class Return>
	struct function_forms<TypeList<Args...>, Return>
	{
		using pointer   = Return (*)(Args...);
		using signature = Return(Args...);
	};

	template<class List, class Object, class Return>
	struct method_forms;

	template<class... Args, class Object, class Return>
	struct method_forms<TypeList<Args...>, Object, Return>
	{
		using normal          = Return (Object::*)(Args...);
		using constant        = Return (Object::*)(Args...) const;
		using noexcept_method = Return (Object::*)(Args...) noexcept;
		using lvalue          = Return (Object::*)(Args...) &;
		using rvalue          = Return (Object::*)(Args...) &&;
	};

	template<class List, class Deferred>
	struct flatten;

	template<class... SubLists, class Deferred>
	struct flatten<TypeList<SubLists...>, Deferred>
	{
		using type = concat_t<SubLists...>;
	};
} // namespace Trinex

namespace Trinex
{
	export template<class... Ts>
	struct TypeList
	{
		using Type                    = TypeList;
		using self                    = TypeList;
		static constexpr usize size_v = sizeof...(Ts);
		static constexpr bool empty_v = size_v == 0;

		// Type-only: no instance of Ts is ever created or stored.
		constexpr TypeList() noexcept = default;

		static consteval usize size() noexcept { return size_v; }
		static consteval bool empty() noexcept { return empty_v; }

		template<usize I>
		using type_at = etl::tuple_element_t<I, Tuple<Ts...>>;

		template<usize I = 0>
		using front_t = type_at<I>;

		template<usize Offset = 0>
		using back_t = type_at<size_v - 1 - Offset>;

		template<class T>
		static constexpr bool contains_v = (etl::is_same_v<T, Ts> || ...);

		template<class T>
		static constexpr usize count_v = (usize{0} + ... + (etl::is_same_v<T, Ts> ? 1U : 0U));

		template<class... U>
		static constexpr bool contains_all_v = (contains_v<U> && ...);

		template<class... U>
		static constexpr bool contains_any_v = (contains_v<U> || ...);

		template<class T>
		static consteval bool contains() noexcept
		{
			return contains_v<T>;
		}

		template<class T>
		static consteval usize count() noexcept
		{
			return count_v<T>;
		}

		template<class T, usize Start = 0>
		static consteval iptr index_of() noexcept
		{
			static_assert(Start <= size_v, "TypeList: index_of start out of bounds");
			constexpr bool matches[size_v + 1] = {etl::is_same_v<T, Ts>..., false};
			for (usize i = Start; i < size_v; ++i)
				if (matches[i])
					return static_cast<iptr>(i);
			return -1;
		}

		template<class T>
		static consteval iptr last_index_of() noexcept
		{
			constexpr bool matches[size_v + 1] = {etl::is_same_v<T, Ts>..., false};
			for (usize i = size_v; i > 0; --i)
				if (matches[i - 1])
					return static_cast<iptr>(i - 1);
			return -1;
		}

		template<template<class> class Pred>
		static constexpr bool all_of_v = (bool(Pred<Ts>::value) && ...);

		template<template<class> class Pred>
		static constexpr bool any_of_v = (bool(Pred<Ts>::value) || ...);

		template<template<class> class Pred>
		static consteval bool all_of() noexcept
		{
			return all_of_v<Pred>;
		}

		template<template<class> class Pred>
		static consteval bool any_of() noexcept
		{
			return any_of_v<Pred>;
		}

		template<template<class> class Pred>
		static consteval bool none_of() noexcept
		{
			return !any_of_v<Pred>;
		}

		template<template<class> class Pred>
		static consteval usize count_if() noexcept
		{
			return (usize{0} + ... + (Pred<Ts>::value ? 1U : 0U));
		}

		template<template<class> class Pred>
		static consteval iptr find_if() noexcept
		{
			constexpr bool matches[size_v + 1] = {bool(Pred<Ts>::value)..., false};
			for (usize i = 0; i < size_v; ++i)
				if (matches[i])
					return static_cast<iptr>(i);
			return -1;
		}

		static constexpr bool unique_v = etl::is_same_v<TypeList, typename unique_acc<TypeList<>, Ts...>::type>;

		template<class Other>
		static constexpr bool is_subset_of_v = is_subset<TypeList, Other>::value;

		// Operations that return TYPES (without constructing any object).
		template<class... U>
		using push_back_t = TypeList<Ts..., U...>;

		template<class... U>
		using push_front_t = TypeList<U..., Ts...>;

		template<class... Lists>
		using concat_t = ::Trinex::concat_t<TypeList, Lists...>;

		// slice [Begin, End) -- End is exclusive.
		template<usize Begin, usize End>
		using slice_t = typename slice<TypeList, Begin, End>::type;

		template<usize N>
		using take_t = slice_t<0, N>;

		template<usize N>
		using drop_t = slice_t<N, size_v>;

		template<usize N = 1>
		using pop_front_t = slice_t<(N <= size_v ? N : size_v + 1), size_v>;

		template<usize N = 1>
		using pop_back_t = slice_t<0, (N <= size_v ? size_v - N : size_v + 1)>;

		template<usize Index, class... U>
		using insert_t = concat_t<slice_t<0, Index>, TypeList<U...>, slice_t<Index, size_v>>;

		template<usize Index, usize Count = 1>
		using erase_t = concat_t<slice_t<0, Index>, slice_t<Index + Count, size_v>>;

		template<usize Index, class U>
		using replace_t = concat_t<slice_t<0, Index>, TypeList<U>, slice_t<Index + 1, size_v>>;

		template<usize A, usize B>
		using swap_t = typename swap<TypeList, A, B>::type;

		using reverse_t = typename reverse<TypeList>::type;

		template<usize N>
		using rotate_left_t =
		        concat_t<slice_t<(size_v == 0 ? 0 : N % size_v), size_v>, slice_t<0, (size_v == 0 ? 0 : N % size_v)>>;

		template<usize N>
		using rotate_right_t = rotate_left_t<(size_v == 0 ? 0 : size_v - N % size_v)>;

		template<class U>
		using remove_t = typename remove<TypeList, U>::type;

		template<class U>
		using remove_first_t = typename remove_first<TypeList<>, U, Ts...>::type;

		// Set-like operations; result order follows the left-hand list.
		// intersection/difference preserve duplicates from the left-hand list.
		template<class Other>
		using intersection_t = typename intersection<TypeList, Other>::type;

		template<class Other>
		using difference_t = typename difference<TypeList, Other>::type;

		// Ordered set union: first occurrence is retained.
		template<class Other>
		using union_t = typename unique_list<concat_t<Other>>::type;

		template<usize N>
		using repeat_t = typename repeat<TypeList, N>::type;

		template<template<class> class Pred>
		using filter_t = typename filter<TypeList, Pred>::type;

		template<template<class> class Pred>
		using reject_t = typename reject<TypeList, Pred>::type;

		template<template<class> class Pred>
		using partition_t = TypeList<filter_t<Pred>, reject_t<Pred>>;

		template<template<class> class Mapper>
		using transform_t = TypeList<typename Mapper<Ts>::type...>;

		template<class Old, class New>
		using replace_all_t = TypeList<etl::conditional_t<etl::is_same_v<Ts, Old>, New, Ts>...>;

		using unique_t = typename unique_acc<TypeList<>, Ts...>::type;

		template<class Init, template<class, class> class Reducer>
		using fold_t = typename fold<Init, Reducer, Ts...>::type;

		template<template<class, class> class Less>
		using sort_t = typename sort_acc<TypeList<>, Less, Ts...>::type;

		template<class Other>
		using zip_t = typename zip<TypeList, Other>::type;

		template<class Other>
		using cartesian_product_t = typename cartesian_product<TypeList, Other>::type;

		template<class Deferred = void>
		using flatten_t = typename flatten<TypeList, Deferred>::type;

		template<template<class...> class Template>
		using rebind = Template<Ts...>;

		template<class Return = void>
		using make_function = typename function_forms<TypeList, Return>::pointer;

		template<class Return = void>
		using make_function_type = typename function_forms<TypeList, Return>::signature;

		template<class Object, class Return = void>
		using make_method = typename method_forms<TypeList, Object, Return>::normal;

		template<class Object, class Return = void>
		using make_const_method = typename method_forms<TypeList, Object, Return>::constant;

		template<class Object, class Return = void>
		using make_noexcept_method = typename method_forms<TypeList, Object, Return>::noexcept_method;

		template<class Object, class Return = void>
		using make_lvalue_method = typename method_forms<TypeList, Object, Return>::lvalue;

		template<class Object, class Return = void>
		using make_rvalue_method = typename method_forms<TypeList, Object, Return>::rvalue;

		// Familiar function-style syntax retained from the original interface.
		template<class... U>
		static consteval auto push_back() -> push_back_t<U...>
		{
			return {};
		}

		template<class... U>
		    requires(sizeof...(U) > 0)
		static constexpr auto push_back(U&&...) -> push_back_t<etl::remove_cvref_t<U>...>
		{
			return {};
		}

		template<class... U>
		static consteval auto push_front() -> push_front_t<U...>
		{
			return {};
		}

		template<class... U>
		    requires(sizeof...(U) > 0)
		static constexpr auto push_front(U&&...) -> push_front_t<etl::remove_cvref_t<U>...>
		{
			return {};
		}

		template<usize N = 1>
		static consteval auto pop_back() -> pop_back_t<N>
		{
			return {};
		}

		template<usize N = 1>
		static consteval auto pop_front() -> pop_front_t<N>
		{
			return {};
		}

		template<class... U>
		static consteval auto merge_back(TypeList<U...> = {}) -> push_back_t<U...>
		{
			return {};
		}

		template<class... U>
		static consteval auto merge_front(TypeList<U...> = {}) -> push_front_t<U...>
		{
			return {};
		}

		// Callable: []<class T>() { ... }.
		// The callable and extra arguments are reused for every invocation.
		template<class Func, class... Extra>
		static constexpr void for_each(Func&& func, Extra&&... extra)
		{
			(func.template operator()<Ts>(extra...), ...);
		}

		// Callable: []<class T, usize I>() { ... }.
		template<class Func>
		static constexpr void for_each_indexed(Func&& func)
		{
			[&]<usize... I>(etl::index_sequence<I...>) {
				(func.template operator()<type_at<I>, I>(), ...);
			}(etl::make_index_sequence<size_v>{});
		}

		// Runtime index dispatch. Returns false when index is out of range.
		// Callable: []<class T, usize I>() { ... }.
		template<class Func>
		static constexpr bool visit_at(usize index, Func&& func)
		{
			return [&]<usize... I>(etl::index_sequence<I...>) {
				return ((index == I ? (static_cast<void>(func.template operator()<type_at<I>, I>()), true) : false) || ...);
			}(etl::make_index_sequence<size_v>{});
		}

		// Callable: []<class... Args>(auto&&... values) { ... }.
		template<class Func, class... Values>
		    requires requires(Func&& func, Values&&... values) {
			    static_cast<Func&&>(func).template operator()<Ts...>(static_cast<Values&&>(values)...);
		    }
		static constexpr decltype(auto) invoke(Func&& func, Values&&... values)
		{
			return static_cast<Func&&>(func).template operator()<Ts...>(static_cast<Values&&>(values)...);
		}
	};
} // namespace Trinex
