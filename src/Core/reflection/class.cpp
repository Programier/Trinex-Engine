module Trinex.Core.Reflection;

extern "C++"
{
	namespace Trinex::Refl
	{
		Class::Class(Name name, const TypeInfo* info, u64 flags, Array<Ref<Struct>> bases, const VTable* vtable, Object* owner)
		    : Struct(name, info, flags, etl::move(bases), vtable)
		{
			if (owner)
			{
				Object::owner(owner);
			}
		}
	} // namespace Trinex::Refl
}
