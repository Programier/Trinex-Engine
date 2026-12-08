export module Trinex.Core.ETL:Any;
export import :Storage;
export import :TypeInfo;
export import :TypeTraits;
export import :Memory;
export import :Utility;

export namespace Trinex
{
	class trinex_api Any
	{
	private:
		using Storage = ::Trinex::Storage<2 * sizeof(void*), alignof(void*)>;

		template<typename T>
		static constexpr inline bool is_stack_type =
		        etl::integral_constant<bool, etl::is_nothrow_move_constructible<etl::decay_t<T>>::value
		                                             && sizeof(etl::decay_t<T>) <= sizeof(Storage)
		                                             && alignof(etl::decay_t<T>) <= alignof(Storage)>::value;

		struct trinex_api Manager
		{
			void (*destroy)(Storage&) noexcept;
			void (*copy)(const Storage& src, Storage& dest);
			void (*move)(Storage& src, Storage& dest) noexcept;
			void* (*address)(Storage& storage) noexcept;
			const void* (*address_const)(const Storage& storage) noexcept;
			const TypeInfo* type_info;

			static void* stack_address(Storage& storage) noexcept { return storage.ptr<void>(); }
			static const void* stack_address(const Storage& storage) noexcept { return storage.ptr<void>(); }
		};

		template<typename T>
		struct StackManager
		{
			static void destroy(Storage& storage) noexcept { etl::destroy_at(storage.ptr<T>()); }
			static void copy(const Storage& src, Storage& dst) { dst.construct<T>(src.as<T>()); }

			static void move(Storage& src, Storage& dst) noexcept
			{
				dst.construct<T>(etl::move(src.as<T>()));
				destroy(src);
			}
		};

		template<typename T>
		struct DynamicManager
		{
			static void destroy(Storage& storage) noexcept { delete storage.value<T*>(); }
			static void copy(const Storage& src, Storage& dst) { dst.construct<T*>(new T(*src.value<T*>())); }
			static void move(Storage& src, Storage& dst) noexcept
			{
				dst.construct<T*>(src.value<T*>());
				src.as<T*>() = nullptr;
			}

			static void* address(Storage& storage) noexcept { return storage.value<T*>(); }
			static const void* address(const Storage& storage) noexcept { return storage.value<T*>(); }
		};

		template<typename Type>
		static const Manager* find_manager_of()
		{
			static const Manager manager = [] {
				if constexpr (is_stack_type<Type>)
				{
					return Manager{StackManager<Type>::destroy, StackManager<Type>::copy, StackManager<Type>::move,
					               Manager::stack_address,      Manager::stack_address,   &TypeInfo::from<Type>()};
				}
				else
				{
					return Manager{DynamicManager<Type>::destroy, DynamicManager<Type>::copy,    DynamicManager<Type>::move,
					               DynamicManager<Type>::address, DynamicManager<Type>::address, &TypeInfo::from<Type>()};
				}
			}();

			return &manager;
		}

		Storage m_storage;
		const Manager* m_manager = nullptr;

		template<typename Value>
		    requires(is_stack_type<Value>)
		void initialize(Value&& value)
		{
			m_storage.construct<etl::decay_t<Value>>(etl::forward<Value>(value));
		}

		template<typename Value>
		    requires(!is_stack_type<Value>)
		void initialize(Value&& value)
		{
			m_storage.construct<etl::decay_t<Value>*>(new etl::decay_t<Value>(etl::forward<Value>(value)));
		}

		template<typename Value>
		void construct(Value&& value)
		{
			using DecayValue = etl::decay_t<Value>;
			m_manager        = find_manager_of<DecayValue>();
			initialize<Value>(etl::forward<Value>(value));
		}

		void move_from(Any& any) noexcept
		{
			if (any.is_valid())
			{
				any.m_manager->move(any.m_storage, m_storage);
				m_manager     = any.m_manager;
				any.m_manager = nullptr;
			}
		}

	public:
		Any() = default;

		Any(const Any& any)
		{
			if (any.is_valid())
			{
				any.m_manager->copy(any.m_storage, m_storage);
				m_manager = any.m_manager;
			}
		}

		Any(Any&& any) noexcept { move_from(any); }

		template<typename ValueType>
		    requires(!etl::is_same_v<etl::decay_t<ValueType>, Any>)
		Any(ValueType&& value)
		{
			static_assert(etl::is_copy_constructible_v<etl::decay_t<ValueType>>, "Type must be copy constructible");
			construct(etl::forward<ValueType>(value));
		}

		template<typename ValueType>
		    requires(!etl::is_same_v<etl::decay_t<ValueType>, Any>)
		Any& operator=(ValueType&& value)
		{
			static_assert(etl::is_copy_constructible_v<etl::decay_t<ValueType>>, "Type must be copy constructible");
			Any(etl::forward<ValueType>(value)).swap(*this);
			return *this;
		}

		template<typename ValueType, typename... Args>
		    requires(!etl::is_same_v<etl::decay_t<ValueType>, Any> && etl::is_constructible_v<etl::decay_t<ValueType>, Args&&...>)
		etl::decay_t<ValueType>& emplace(Args&&... args)
		{
			using DecayValue = etl::decay_t<ValueType>;
			static_assert(etl::is_copy_constructible_v<DecayValue>, "Type must be copy constructible");

			reset();

			DecayValue* result;
			if constexpr (is_stack_type<DecayValue>)
			{
				result = etl::addressof(m_storage.construct<DecayValue>(etl::forward<Args>(args)...));
			}
			else
			{
				result = m_storage.construct<DecayValue*>(new DecayValue(etl::forward<Args>(args)...));
			}

			m_manager = find_manager_of<DecayValue>();
			return *result;
		}

		~Any() { reset(); }

		Any& operator=(const Any& any)
		{
			Any(any).swap(*this);
			return *this;
		}

		Any& operator=(Any&& any) noexcept
		{
			if (this != &any)
			{
				reset();
				move_from(any);
			}
			return *this;
		}

		operator bool() const { return is_valid(); }

		Any& swap(Any& other) noexcept
		{
			if (this != &other)
			{
				Any temporary(etl::move(*this));
				move_from(other);
				other.move_from(temporary);
			}

			return *this;
		}

		Any& reset() noexcept
		{
			if (is_valid())
			{
				m_manager->destroy(m_storage);
				m_manager = nullptr;
			}

			return *this;
		}

		inline bool is_valid() const { return m_manager != nullptr; }
		inline const TypeInfo* type_info() const { return is_valid() ? m_manager->type_info : nullptr; }

		template<typename T>
		bool is_a() const
		{
			return is_valid() && (*m_manager->type_info) == TypeInfo::from<etl::decay_t<T>>();
		}

		template<typename T>
		etl::decay_t<T>* cast()
		{
			if (is_a<T>())
			{
				return static_cast<etl::decay_t<T>*>(m_manager->address(m_storage));
			}

			return nullptr;
		}

		template<typename T>
		const etl::decay_t<T>* cast() const
		{
			if (is_a<T>())
			{
				return static_cast<const etl::decay_t<T>*>(m_manager->address_const(m_storage));
			}

			return nullptr;
		}
	};
} // namespace Trinex
