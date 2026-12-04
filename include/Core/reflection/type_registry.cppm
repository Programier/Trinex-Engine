export module Trinex.Core.Reflection:TypeRegistry;
export import Trinex.Core.ETL;
export import :Of;

export extern "C++" namespace Trinex::Refl
{
	class Type;

	class trinex_api TypeRegistry
	{
	private:
		Map<TypeInfo, Delegate<Type*()>> m_types;

	public:
		static TypeRegistry* instance();

		bool bind(const TypeInfo& info, Delegate<Type*()> resolver);
		bool unbind(const TypeInfo& info);

		Type* find(const TypeInfo& info) const;

		template<typename T>
		bool bind(Delegate<Type*()> resolver)
		{
			return bind(TypeInfo::from<T>(), etl::move(resolver));
		}

		template<typename T>
		bool bind()
		{
			return bind<T>(type_of<T>);
		}

		template<typename T>
		bool unbind()
		{
			return unbind(TypeInfo::from<T>());
		}

		template<typename T>
		Type* find() const
		{
			return find(TypeInfo::from<T>());
		}
	};
} // namespace Trinex::Refl
