module Trinex.Core.Reflection;

extern "C++"
{
	namespace Trinex::Refl
	{
		TypeRegistry* TypeRegistry::instance()
		{
			static TypeRegistry registry;
			return &registry;
		}

		bool TypeRegistry::bind(const TypeInfo& info, Delegate<Type*()> resolver)
		{
			if (!resolver)
			{
				return false;
			}

			auto [it, inserted] = m_types.emplace(info, resolver);
			return inserted;
		}

		bool TypeRegistry::unbind(const TypeInfo& info)
		{
			auto it = m_types.find(info);

			if (it == m_types.end())
				return false;

			m_types.erase(it);
			return true;
		}

		Type* TypeRegistry::find(const TypeInfo& info) const
		{
			auto it = m_types.find(info);
			return it != m_types.end() ? it->second() : nullptr;
		}
	} // namespace Trinex::Refl
}
