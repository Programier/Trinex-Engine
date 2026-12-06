module Trinex.Core.Reflection:Generated;
import Trinex.Core.RefCounted;
import Trinex.Core.ETL;
import Trinex.Core.Memory;
import :Partitions;

extern "C++" namespace Trinex::Refl
{
	template<typename T, typename U = T>
	concept less_comparable = requires(const T& lhs, const U& rhs) {
		{ lhs < rhs } -> etl::convertible_to<bool>;
	};

	template<typename T, typename U = T>
	concept greater_comparable = requires(const T& lhs, const U& rhs) {
		{ lhs > rhs } -> etl::convertible_to<bool>;
	};

	template<typename T, typename U = T>
	concept equality_comparable = requires(const T& lhs, const U& rhs) {
		{ lhs == rhs } -> etl::convertible_to<bool>;
	};

	template<typename T, typename U = T>
	concept comparable = less_comparable<T, U> || greater_comparable<T, U> || equality_comparable<T, U>;

	template<typename T>
	struct ReflectionBinder
	{
		static const bool bind;
	};

	template<typename T>
	const bool ReflectionBinder<T>::bind = [] {
		TypeRegistry::instance()->bind<T>();
		return true;
	}();

	template<typename T, const bool* = &ReflectionBinder<T>::bind>
	struct ReflectionResolver;

	template<typename T>
	Type* TypeOf<T>::resolve()
	{
		return ReflectionResolver<T>::resolve_type();
	}

	template<typename T>
	Enum* EnumOf<T>::resolve()
	{
		return ReflectionResolver<T>::resolve_enum();
	}

	template<typename T>
	Struct* StructOf<T>::resolve()
	{
		return ReflectionResolver<T>::resolve_struct();
	}

	template<typename T>
	Class* ClassOf<T>::resolve()
	{
		return ReflectionResolver<T>::resolve_class();
	}

	namespace Injector
	{
		template<unsigned long long id, unsigned long long specialization = 0>
		struct ID
		{
			friend constexpr auto load(ID);
		};

		template<auto value>
		struct Value
		{
		};

		template<typename Tag, typename T>
		struct Access
		{
			friend constexpr auto load(Tag) { return etl::type_identity<T>{}; }
		};

		template<typename Tag, auto value>
		struct Access<Tag, Value<value>>
		{
			friend constexpr auto load(Tag) { return value; }
		};
	} // namespace Injector

	namespace Generated
	{
		trinex_api usize parse_struct(const Type* type, void* self, StringView value);
		trinex_api bool format_struct(const Type* type, const void* self, String& value);
		trinex_api usize parse_enum(const Type* type, void* self, StringView value);
		trinex_api bool format_enum(const Type* type, const void* self, String& value);

		template<typename T>
		struct TypeFormatter
		{
			template<typename Self>
			static usize parse(const Self* type, void* self, StringView value)
			{
				return 0;
			}

			template<typename Self>
			static bool format(const Self* type, const void* self, String& value)
			{
				return false;
			}
		};

		template<typename T, typename VTable>
		class TypeVTable : public VTable
		{
		private:
			static constexpr bool has_indirect_parse = requires(StringView input, T*& result) {
				{ IndirectResolver<T>::parse(result, input) } -> etl::same_as<usize>;
			};

			static constexpr bool has_indirect_format = requires(const T* object, String& output) {
				{ IndirectResolver<T>::format(object, output) } -> etl::same_as<bool>;
			};

			static constexpr bool has_indirect_resolver = has_indirect_parse && has_indirect_format;

		public:
			template<typename... Args>
			TypeVTable(Args&&... args) : VTable(etl::forward<Args>(args)...)
			{
				auto& vtable = static_cast<VTable&>(*this);

				if constexpr (etl::is_default_constructible_v<T>)
					vtable.construct = &TypeVTable::construct;

				if constexpr (etl::is_destructible_v<T>)
					vtable.destruct = &TypeVTable::destruct;

				if constexpr (etl::is_copy_constructible_v<T>)
					vtable.copy_construct = &TypeVTable::copy_construct;

				if constexpr (etl::is_move_constructible_v<T>)
					vtable.move_construct = &TypeVTable::move_construct;

				if constexpr (etl::is_copy_assignable_v<T>)
					vtable.copy_assign = &TypeVTable::copy_assign;

				if constexpr (etl::is_move_assignable_v<T>)
					vtable.move_assign = &TypeVTable::move_assign;

				if constexpr (etl::is_swappable_v<T>)
					vtable.swap = &TypeVTable::swap;

				if constexpr ((etl::is_trivially_copyable_v<T> && etl::is_trivially_destructible_v<T>)
				              || (etl::is_move_constructible_v<T> && etl::is_destructible_v<T>) )
					vtable.relocate = &TypeVTable::relocate;

				if constexpr (etl::equality_comparable<T>)
					vtable.equals = &TypeVTable::equals;

				if constexpr (comparable<T>)
				{
					vtable.compare = &TypeVTable::compare;
				}

				vtable.parse  = &TypeFormatter<T>::parse;
				vtable.format = &TypeFormatter<T>::format;

				if constexpr (has_indirect_resolver)
				{
					vtable.parse_indirect  = &TypeVTable::parse_indirect;
					vtable.format_indirect = &TypeVTable::format_indirect;
				}
			}

			template<typename Self>
			static void construct(const Self*, void* dst)
			{
				etl::construct_at(static_cast<T*>(dst));
			}

			template<typename Self>
			static void destruct(const Self*, void* value)
			{
				etl::destroy_at(static_cast<T*>(value));
			}

			template<typename Self>
			static void copy_construct(const Self*, void* dst, const void* src)
			{
				T* destination  = static_cast<T*>(dst);
				const T* source = static_cast<const T*>(src);
				etl::construct_at(destination, *source);
			}

			template<typename Self>
			static void move_construct(const Self*, void* dst, void* src)
			{
				T* destination = static_cast<T*>(dst);
				T* source      = static_cast<T*>(src);
				etl::construct_at(destination, etl::move(*source));
			}

			template<typename Self>
			static void copy_assign(const Self*, void* dst, const void* src)
			{
				(*static_cast<T*>(dst)) = (*static_cast<const T*>(src));
			}

			template<typename Self>
			static void move_assign(const Self*, void* dst, void* src)
			{
				(*static_cast<T*>(dst)) = etl::move(*static_cast<const T*>(src));
			}

			template<typename Self>
			static void swap(const Self*, void* lhs, void* rhs)
			{
				etl::swap(*static_cast<T*>(lhs), *static_cast<T*>(rhs));
			}

			template<typename Self>
			static void relocate(const Self*, void* dst, void* src)
			{
				if constexpr (etl::is_trivially_copyable_v<T> && etl::is_trivially_destructible_v<T>)
				{
					Memory::move(dst, src, sizeof(T));
				}
				else if constexpr (etl::is_move_constructible_v<T> && etl::is_destructible_v<T>)
				{
					T* destination = static_cast<T*>(dst);
					T* source      = static_cast<T*>(src);

					etl::construct_at(destination, etl::move(*source));
					etl::destroy_at(source);
				}
			}

			template<typename Self>
			static bool equals(const Self*, const void* lhs, const void* rhs)
			{
				return *static_cast<const T*>(lhs) == *static_cast<const T*>(rhs);
			}

			template<typename Self>
			static i32 compare(const Self*, const void* lhs, const void* rhs)
			{
				const T& left  = *static_cast<const T*>(lhs);
				const T& right = *static_cast<const T*>(rhs);

				if constexpr (less_comparable<T>)
					return left < right ? -1 : right < left ? 1 : 0;
				else if constexpr (greater_comparable<T>)
					return left > right ? 1 : right > left ? -1 : 0;
				else if constexpr (equality_comparable<T>)
					return left == right ? 0 : 1;
				else
					static_assert(comparable<T>, "Type is not comparable");
			}

			template<typename Self>
			static usize parse_indirect(const Self*, void* result, StringView value)
			{
				T* object          = nullptr;
				const usize parsed = IndirectResolver<T>::parse(object, value);

				if (parsed != 0)
					*static_cast<void**>(result) = object;

				return parsed;
			}

			template<typename Self>
			static bool format_indirect(const Self*, const void* object, String& value)
			{
				return IndirectResolver<T>::format(static_cast<const T*>(object), value);
			}
		};

		template<typename T, typename Parent>
		class EnumVTable : public TypeVTable<T, Parent>
		{
		public:
			using Super = TypeVTable<T, Parent>;

			template<typename... Args>
			EnumVTable(Args&&... args) : Super(etl::forward<Args>(args)...)
			{
				this->parse  = &parse_enum;
				this->format = &format_enum;
			}
		};

		template<typename T, typename Parent>
		class StructVTable : public TypeVTable<T, Parent>
		{
		public:
			using Super = TypeVTable<T, Parent>;

			template<typename... Args>
			StructVTable(Args&&... args) : Super(etl::forward<Args>(args)...)
			{
				this->parse  = &parse_struct;
				this->format = &format_struct;
			}
		};

		template<typename T, typename Parent>
		class ClassVTable : public StructVTable<T, Parent>
		{
		};

		template<auto method>
		struct MethodInvoker;

		template<typename Class, typename Ret, typename... Args, Ret (Class::*method)(Args...)>
		struct MethodInvoker<method>
		{
			static Ret invoke(Class* self, Args... args) { return (self->*method)(etl::forward<Args>(args)...); }
		};

		template<typename Class, typename Ret, typename... Args, Ret (Class::*method)(Args...) const>
		struct MethodInvoker<method>
		{
			static Ret invoke(const Class* self, Args... args) { return (self->*method)(etl::forward<Args>(args)...); }
		};

		template<auto func, typename Parent>
		class Function;

		template<typename Ret, typename... Args, Ret (*func)(Args...), typename Parent>
		class Function<func, Parent>
		{
		private:
			template<typename...>
			struct Types
			{
			};

			template<usize Index, typename... Types>
			struct ArgumentAt;

			template<usize Index, typename Arg, typename... Rest>
			struct ArgumentAt<Index, Arg, Rest...> : ArgumentAt<Index - 1, Rest...>
			{
			};

			template<typename Arg, typename... Rest>
			struct ArgumentAt<0, Arg, Rest...>
			{
				using Type = Arg;
			};

			template<typename Arg>
			using Storage = etl::conditional_t<etl::is_reference_v<Arg>, etl::add_pointer_t<etl::remove_reference_t<Arg>>, Arg>;

			static constexpr u64 align_up(u64 value, u64 alignment) { return (value + alignment - 1) & ~(alignment - 1); }

			static constexpr u64 calculate_alignment()
			{
				u64 result = 1;
				((result = result < alignof(Storage<Args>) ? alignof(Storage<Args>) : result), ...);

				if constexpr (!etl::is_void_v<Ret>)
					result = result < alignof(Storage<Ret>) ? alignof(Storage<Ret>) : result;

				return result;
			}

			static constexpr u64 calculate_return_offset()
			{
				u64 offset = 0;

				((offset = align_up(offset, alignof(Storage<Args>)), offset += sizeof(Storage<Args>)), ...);

				if constexpr (!etl::is_void_v<Ret>)
					offset = align_up(offset, alignof(Storage<Ret>));

				return offset;
			}

			static constexpr u64 calculate_size()
			{
				u64 result = calculate_return_offset();

				if constexpr (!etl::is_void_v<Ret>)
					result += sizeof(Storage<Ret>);

				return align_up(result, calculate_alignment());
			}

			static constexpr u64 calculate_flags()
			{
				u64 result = Parent::IsNative;
				return result;
			}

			template<usize index, typename Arg, typename... Rest>
			static consteval u64 calculate_argument_offset(u64 offset = 0)
			{
				offset = align_up(offset, alignof(Storage<Arg>));

				if constexpr (index == 0)
				{
					return offset;
				}
				else
				{
					return calculate_argument_offset<index - 1, Rest...>(offset + sizeof(Storage<Arg>));
				}
			}

		public:
			using ReturnType = Ret;

			template<usize Index>
			using ArgumentType = typename ArgumentAt<Index, Args...>::Type;

			static constexpr auto address      = func;
			static constexpr u64 alignment     = calculate_alignment();
			static constexpr u64 return_offset = calculate_return_offset();
			static constexpr u64 size          = calculate_size();
			static constexpr u64 flags         = calculate_flags();

			template<usize index>
			static consteval u64 argument_offset()
			{
				static_assert(index < sizeof...(Args));
				return calculate_argument_offset<index, Args...>();
			}

			template<typename Self>
			static constexpr void (*invoker)(void*, Self) = etl::invoker<func, Self>;
		};

		template<typename Class, typename Ret, typename... Args, Ret (Class::*func)(Args...), typename Parent>
		class Function<func, Parent> : public Function<MethodInvoker<func>::invoke, Parent>
		{
		private:
			static constexpr u64 calculate_flags()
			{
				u64 result = Base::flags | Parent::Flags::IsMethod;
				return result;
			}

		public:
			using Base = Function<MethodInvoker<func>::invoke, Parent>;
			using Base::Base;

			static constexpr u64 flags = calculate_flags();
		};

		template<typename Class, typename Ret, typename... Args, Ret (Class::*func)(Args...) const, typename Parent>
		class Function<func, Parent> : public Function<MethodInvoker<func>::invoke, Parent>
		{
		private:
			static constexpr u64 calculate_flags()
			{
				u64 result = Base::flags | Parent::Flags::IsMethod | Parent::Flags::IsConst;
				return result;
			}

		public:
			using Base = Function<MethodInvoker<func>::invoke, Parent>;
			using Base::Base;

			static constexpr u64 flags = calculate_flags();
		};

		template<auto member, typename Base>
		class MemberProperty;

		template<typename Class, typename T, T Class::* member, typename Base>
		class MemberProperty<member, Base> : public Base
		{
		public:
			using Base::Base;
			using Type = T;

			void* address(void* context) override
			{
				if (context == nullptr)
					return nullptr;

				if constexpr (etl::is_const_v<T>)
					return nullptr;

				return &(static_cast<Class*>(context)->*member);
			}

			const void* load(const void* context, void* temporary = nullptr) override
			{
				(void) temporary;
				return context == nullptr ? nullptr : &(static_cast<const Class*>(context)->*member);
			}

			void store(void* context, void* object) override
			{
				if constexpr (!etl::is_const_v<T>)
				{
					if (void* destination = address(context))
						this->type()->copy_assign(destination, object);
				}
			}
		};

		template<typename T, T* property, typename Base>
		class MemberProperty<property, Base> : public Base
		{
		public:
			using Base::Base;
			using Type = T;

			void* address(void*) override
			{
				if constexpr (etl::is_const_v<T>)
					return nullptr;

				return property;
			}

			const void* load(const void*, void* temporary = nullptr) override
			{
				(void) temporary;
				return property;
			}

			void store(void*, void* object) override
			{
				if constexpr (!etl::is_const_v<T>)
					this->type()->copy_assign(property, object);
			}
		};

		template<u64 offset, typename Base>
		class OffsetProperty : public Base
		{
		public:
			using Base::Base;

			void* address(void* context) override
			{
				return context == nullptr ? nullptr : static_cast<void*>(static_cast<u8*>(context) + offset);
			}

			const void* load(const void* context, void* temporary = nullptr) override
			{
				(void) temporary;
				return context == nullptr ? nullptr : static_cast<const void*>(static_cast<const u8*>(context) + offset);
			}

			void store(void* context, void* object) override
			{
				if (void* destination = address(context))
					this->type()->copy_assign(destination, object);
			}
		};

		template<typename T>
		struct ClassReflection
		{
			using Proxy = ReflectionResolver<T>;

			static Struct* resolve_struct()
			{
				using This = typename Proxy::This;

				constexpr bool is_ref_counted = etl::is_base_of_v<::Trinex::RefCounted, This>;
				using StructVTable            = StructVTable<This, Struct::VTable>;
				using ClassVTable             = ClassVTable<This, Class::VTable>;

				using VTable = etl::conditional_t<is_ref_counted, ClassVTable, StructVTable>;
				using Result = etl::conditional_t<is_ref_counted, Class, Struct>;

				static VTable vtable;
				static Result result(Proxy::name(), &TypeInfo::from<This>(), Type::IsNative, Proxy::bases(), &vtable,
				                     Proxy::owner());
				return &result;
			}

			static Class* resolve_class()
			{
				using This = typename Proxy::This;

				if constexpr (etl::is_base_of_v<Trinex::RefCounted, This>)
				{
					return static_cast<Class*>(resolve_struct());
				}
				else
				{
					return nullptr;
				}
			}

			static Type* resolve_type() { return resolve_struct(); }
		};

		auto structs_of = []<typename... Args>() -> Array<Ref<Struct>> {
			Array<Ref<Struct>> result;
			result.reserve(sizeof...(Args));

			auto append = [&]<typename T>() {
				if constexpr (etl::is_class_v<T>)
				{
					if (auto* reflection = static_cast<Struct*>(TypeRegistry::instance()->find<T>()))
					{
						result.emplace_back(retain_ref(reflection));
					}
				}
			};

			(append.template operator()<Args>(), ...);
			return result;
		};
	} // namespace Generated
}
