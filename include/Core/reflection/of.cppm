export module Trinex.Core.Reflection:Of;
export import Trinex.Core.Types;

export extern "C++" namespace Trinex::Refl
{
	class Type;
	class Enum;
	class Struct;
	class Class;
	class Function;
	class Property;

	template<typename T>
	struct TypeOf
	{
		static Type* resolve();
	};

	template<typename T>
	struct EnumOf
	{
		static Enum* resolve();
	};

	template<typename T>
	struct StructOf
	{
		static Struct* resolve();
	};

	template<typename T>
	struct ClassOf
	{
		static Class* resolve();
	};

	template<typename T>
	Type* type_of()
	{
		return TypeOf<T>::resolve();
	}

	template<typename T>
	Enum* enum_of()
	{
		return EnumOf<T>::resolve();
	}

	template<typename T>
	Struct* struct_of()
	{
		return StructOf<T>::resolve();
	}

	template<typename T>
	Class* class_of()
	{
		return ClassOf<T>::resolve();
	}

	template<auto value>
	Function* function_of();

	template<auto value>
	Property* property_of();
	
	
	// Builtin types
	extern template Type* TypeOf<void>::resolve();
	extern template Type* TypeOf<bool>::resolve();
	extern template Type* TypeOf<i8>::resolve();
	extern template Type* TypeOf<u8>::resolve();
	extern template Type* TypeOf<i16>::resolve();
	extern template Type* TypeOf<u16>::resolve();
	extern template Type* TypeOf<i32>::resolve();
	extern template Type* TypeOf<u32>::resolve();
	extern template Type* TypeOf<i64>::resolve();
	extern template Type* TypeOf<u64>::resolve();
	extern template Type* TypeOf<f32>::resolve();
	extern template Type* TypeOf<f64>::resolve();
}
