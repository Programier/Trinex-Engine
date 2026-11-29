#pragma once
#include <cstdint>
#include <iosfwd>
#include <string>
#include <string_view>
#include <unordered_map>
#include <vector>

namespace Reflector
{
#define trinex_reflector_type(type, super)                                                                                       \
	using This  = type;                                                                                                          \
	using Super = super;                                                                                                         \
	ObjectKind kind() const override;                                                                                            \
	virtual bool is_a(ObjectKind kind) const override;                                                                           \
	virtual void serialize(Archive& ar) override

#define trinex_implement_reflector_type(type, ...)                                                                               \
	ObjectKind type::kind() const                                                                                                \
	{                                                                                                                            \
		return ObjectKind::type;                                                                                                 \
	}                                                                                                                            \
	bool type::is_a(ObjectKind kind) const                                                                                       \
	{                                                                                                                            \
		if (kind == ObjectKind::type)                                                                                            \
			return true;                                                                                                         \
		return Super::is_a(kind);                                                                                                \
	}                                                                                                                            \
	void type::serialize(Archive& ar)                                                                                            \
	{                                                                                                                            \
		Super::serialize(ar);                                                                                                    \
		Object* ctx = ar.context();                                                                                              \
		ar.context(this);                                                                                                        \
		ar(__VA_ARGS__);                                                                                                         \
		ar.context(ctx);                                                                                                         \
	}

	enum class Access : std::uint8_t
	{
		Global,
		Private,
		Protected,
		Public,
	};

	enum class ObjectKind : std::uint8_t
	{
		Object     = 0,
		Enum       = 1,
		Scope      = 2,
		Namespace  = 3,
		Class      = 4,
		Module     = 5,
		Function   = 6,
		Property   = 7,
		EnumStruct = 8,
	};

	class Archive;
	class Object;
	class Enum;
	class EnumStruct;
	class Scope;
	class Namespace;
	class Struct;
	class Class;
	class Module;
	class Function;
	class Property;

	class TypeIndex
	{
		friend void print(std::ostream& stream, const TypeIndex& index);

	public:
		struct Entry
		{
			ObjectKind kind = ObjectKind::Object;
			std::string module;

			template<typename Ar>
			void serialize(Ar& ar)
			{
				ar(kind, module);
			}
		};

	private:
		std::unordered_map<std::string, Entry> m_types;
		std::unordered_map<std::string, std::vector<std::string>> m_modules;

	public:
		bool index_module(const Module* module);
		void remove_module(std::string_view name);
		const Entry* resolve(const Object* context, std::string_view name) const;
		void serialize(Archive& ar);
	};

	struct Metadata
	{
		std::string name;
		std::string value;

		template<typename Ar>
		void serialize(Ar& ar)
		{
			ar(name, value);
		}
	};

	struct TypeInfo
	{
		struct TemplateArgument;

		static constexpr inline std::uint8_t Const           = 1 << 0;
		static constexpr inline std::uint8_t Volatile        = 1 << 1;
		static constexpr inline std::uint8_t Reference       = 1 << 2;
		static constexpr inline std::uint8_t RValueRef       = 1 << 3;
		static constexpr inline std::uint8_t Template        = 1 << 4;
		static constexpr inline std::uint8_t Pointer         = 1 << 5;
		static constexpr inline std::uint8_t PointerConst    = 1 << 6;
		static constexpr inline std::uint8_t PointerVolatile = 1 << 7;

		// Pointer represents exactly one indirection (including a decayed array).
		// Const/Volatile qualify the pointee; PointerConst/PointerVolatile qualify the pointer.

		std::string name;
		std::vector<TemplateArgument> templates;
		std::uint8_t flags = 0;

		template<typename Ar>
		void serialize(Ar& ar)
		{
			ar(name, templates, flags);
		}
	};

	struct TypeInfo::TemplateArgument
	{
		static constexpr inline std::uint8_t Type          = 1 << 0;
		static constexpr inline std::uint8_t Value         = 1 << 1;
		static constexpr inline std::uint8_t Template      = 1 << 2;
		static constexpr inline std::uint8_t PackExpansion = 1 << 3;

		// Exactly one of Type/Value/Template; PackExpansion adds ... after the argument.
		TypeInfo type;     // Type argument, including nested template arguments and qualifiers.
		std::string value; // C++ expression for Value, qualified template name for Template.
		std::uint8_t flags = Type;

		template<typename Ar>
		void serialize(Ar& ar)
		{
			ar(type, value, flags);
		}
	};

	class Object
	{
	public:
		// Non-owning link to the parent scope.
		Object* owner    = nullptr;
		std::string name = "";
		std::vector<Metadata> metadata;
		std::uint32_t line = 0;
		Access access      = Access::Global;

	public:
		static Object* create(ObjectKind kind);
		virtual Object* find(std::string_view name, ObjectKind kind);
		virtual ObjectKind kind() const;
		virtual bool link(const TypeIndex& type_index);
		virtual bool is_a(ObjectKind kind) const;
		virtual void serialize(Archive& ar);
		virtual ~Object();

		inline std::uintptr_t id() const { return reinterpret_cast<std::uintptr_t>(this); }

		template<typename T>
		T* as()
		{
			return static_cast<T*>(this);
		}

		template<typename T>
		const T* as() const
		{
			return static_cast<const T*>(this);
		}
	};

	class Enum : public Object
	{
	public:
		struct Value
		{
			std::string name;
			std::vector<Metadata> metadata;

			template<typename Ar>
			void serialize(Ar& ar)
			{
				ar(name, metadata);
			}
		};

		std::vector<Value> values = {};

	public:
		trinex_reflector_type(Enum, Object);
	};

	class EnumStruct : public Enum
	{
	public:
		std::string enum_name;

	public:
		trinex_reflector_type(EnumStruct, Enum);
	};

	class Scope : public Object
	{
	public:
		std::vector<Object*> objects;

	public:
		trinex_reflector_type(Scope, Object);
		Object* find(std::string_view name, ObjectKind kind) override;
		bool link(const TypeIndex& type_index) override;
		~Scope();
	};

	class Class : public Scope
	{
	public:
		static constexpr inline std::uint8_t Final    = 1 << 0;
		static constexpr inline std::uint8_t IsStruct = 1 << 1;

		struct Base
		{
			TypeInfo type;
			Access access = Access::Public;

			template<typename Ar>
			void serialize(Ar& ar)
			{
				ar(type, access);
			}
		};

		std::vector<Base> bases;
		std::uint8_t flags    = 0;
		std::size_t body_line = 0;

	public:
		trinex_reflector_type(Class, Scope);

		inline bool is_struct() const { return flags & IsStruct; }
		inline bool is_class() const { return !is_struct(); }
	};

	class Namespace : public Scope
	{
	public:
		trinex_reflector_type(Namespace, Scope);
	};

	class Module : public Scope
	{
	public:
		std::string path;

	public:
		trinex_reflector_type(Module, Scope);
	};

	class Function : public Object
	{
	public:
		static constexpr inline std::uint32_t Static      = 1 << 0;
		static constexpr inline std::uint32_t Const       = 1 << 1;
		static constexpr inline std::uint32_t Virtual     = 1 << 2;
		static constexpr inline std::uint32_t Final       = 1 << 3;
		static constexpr inline std::uint32_t PureVirtual = 1 << 4;
		static constexpr inline std::uint32_t Constructor = 1 << 5;
		static constexpr inline std::uint32_t Destructor  = 1 << 6;
		static constexpr inline std::uint32_t Operator    = 1 << 7;
		static constexpr inline std::uint32_t Variadic    = 1 << 8;

		struct Argument
		{
			TypeInfo type;
			std::string name;
			std::string value;

			template<typename Ar>
			void serialize(Ar& ar)
			{
				ar(type, name, value);
			}
		};

		TypeInfo type;
		std::vector<Argument> args;
		std::uint32_t flags = 0;

	public:
		trinex_reflector_type(Function, Object);
		bool link(const TypeIndex& type_index) override;

		inline bool is_method() const
		{
			if (flags & Static)
				return false;

			return owner && owner->is_a(ObjectKind::Class);
		}
	};

	class Property : public Object
	{
	public:
		static constexpr inline std::uint8_t Static    = 1 << 0;
		static constexpr inline std::uint8_t Constexpr = 1 << 1;
		static constexpr inline std::uint8_t Mutable   = 1 << 2;
		static constexpr inline std::uint8_t Inline    = 1 << 3;
		static constexpr inline std::uint8_t Bitfield  = 1 << 4;

		TypeInfo type;
		std::string value;
		std::uint8_t flags = 0;

	public:
		trinex_reflector_type(Property, Object);
		bool link(const TypeIndex& type_index) override;
	};

	void serialize(Archive& ar, Object*& object);
} // namespace Reflector
