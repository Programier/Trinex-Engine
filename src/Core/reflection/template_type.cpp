module Trinex.Core.Reflection;

extern "C++"
{
	namespace Trinex::Refl
	{
		TemplateType::TemplateType(Name name, const TypeInfo* info, u64 flags, const VTable* vtable, Object* owner)
		    : Type(name, info, flags, vtable)
		{
			if (owner)
			{
				Object::owner(owner);
			}
		}

		usize TemplateType::argument_count() const
		{
			return 0;
		}

		Type* TemplateType::argument(usize index) const
		{
			return nullptr;
		}
	} // namespace Trinex::Refl
}
