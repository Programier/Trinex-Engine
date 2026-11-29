module Trinex.Core.Reflection:Generated;
import Trinex.Core.ETL;
import :Of;

extern "C++" namespace Trinex::Refl
{
	namespace Injector
	{
		template<unsigned long long>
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
}
