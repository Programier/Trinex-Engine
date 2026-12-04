module Trinex.Core.Reflection;

extern "C++"
{
	namespace Trinex::Refl
	{
		ContainerType::ContainerType(Name name, const TypeInfo* info, u64 flags, const VTable* vtable, Object* owner)
		    : TemplateType(name, info, flags, vtable)
		{
			if (owner)
			{
				Object::owner(owner);
			}
		}

		bool ContainerType::size(const void* container, usize& result) const
		{
			if (container == nullptr || vtable()->size == nullptr)
				return false;

			result = vtable()->size(this, container);
			return true;
		}

		bool ContainerType::clear(void* container) const
		{
			if (container == nullptr || vtable()->clear == nullptr)
				return false;

			vtable()->clear(this, container);
			return true;
		}
	} // namespace Trinex::Refl
}
