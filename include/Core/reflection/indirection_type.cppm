export module Trinex.Core.Reflection:IndirectionType;
export import :Type;
import :Of;

export extern "C++" namespace Trinex::Refl
{
	trinex_reflect()
	class trinex_api IndirectionType : public Type
	{
	public:
		struct VTable : public Type::VTable
		{
		};

	private:
		Ref<Type> m_type;

	public:
		IndirectionType(Name name, Type* type, Object* owner = nullptr);

		static IndirectionType* from(Type* type, bool rvalue = false);
		static const VTable* vtable();

		Object* resolve(const Class* base) override;
		const Object* resolve(const Class* base) const override;
		Class* reflection() const override { return class_of<IndirectionType>(); }

		inline Type* type() const { return m_type.value(); }
	};

	template<typename T>
	struct TypeOf<T*>
	{
		static Type* resolve()
		{
			static Type* const result = IndirectionType::from(Refl::type_of<T>());
			return result;
		}
	};

	template<typename T>
	struct TypeOf<T&>
	{
		static Type* resolve()
		{
			static Type* const result = IndirectionType::from(Refl::type_of<T>());
			return result;
		}
	};

	template<typename T>
	struct TypeOf<T&&>
	{
		static Type* resolve()
		{
			static Type* const result = IndirectionType::from(Refl::type_of<T>(), true);
			return result;
		}
	};
} // namespace Trinex::Refl
