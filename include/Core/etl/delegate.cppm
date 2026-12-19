export module Trinex.Core.ETL:Delegate;
export import :Concepts;
export import :Storage;
export import :Utility;
export import :TypeTraits;
export import :Functional;

export namespace Trinex
{
	template<typename>
	class DelegateRef;

	template<typename R, typename... Args>
	class DelegateRef<R(Args...)>
	{
	private:
		template<typename...>
		struct Types
		{
		};

		using ErasedFunction = void (*)();

		union Storage
		{
			void* object = nullptr;
			ErasedFunction function;
		};

		using Caller = R (*)(Storage, Args&&...);

		Storage m_storage{};
		Caller m_caller = nullptr;

		template<typename F, typename... A>
		static R invoke(F& func, A&&... args)
		{
			if constexpr (etl::is_void_v<R>)
				etl::invoke(func, static_cast<A&&>(args)...);
			else
				return etl::invoke(func, static_cast<A&&>(args)...);
		}

		template<typename F, bool Stateless, typename... Used, typename... Rest>
		static consteval Caller make_caller(Types<Used...>, Types<Rest...>)
		{
			if constexpr (etl::is_invocable_r_v<R, F&, Used...>)
			{
				return +[](Storage storage, Used&&... args, Rest&&...) -> R {
					if constexpr (Stateless)
					{
						F func{};
						return invoke(func, static_cast<Used&&>(args)...);
					}
					else if constexpr (etl::is_function_v<F>)
					{
						return invoke(*reinterpret_cast<F*>(storage.function), static_cast<Used&&>(args)...);
					}
					else
					{
						return invoke(*static_cast<F*>(storage.object), static_cast<Used&&>(args)...);
					}
				};
			}
			else
			{
				return nullptr;
			}
		}

		template<typename F, bool Stateless, typename... Used>
		static consteval Caller find_caller(Types<Used...> used, Types<> rest)
		{
			return make_caller<F, Stateless>(used, rest);
		}

		template<typename F, bool Stateless, typename... Used, typename First, typename... Rest>
		static consteval Caller find_caller(Types<Used...> used, Types<First, Rest...> rest)
		{
			constexpr auto next = find_caller<F, Stateless>(Types<Used..., First>{}, Types<Rest...>{});

			if constexpr (next != nullptr)
				return next;
			else
				return make_caller<F, Stateless>(used, rest);
		}

		template<typename F, bool Stateless = false>
		static constexpr Caller caller = find_caller<F, Stateless>(Types<>{}, Types<Args...>{});

	public:
		template<typename F>
		static constexpr bool is_compatible = caller<F> != nullptr;

		constexpr DelegateRef() noexcept = default;
		constexpr DelegateRef(null) noexcept {}

		// Non-owning callable reference.
		template<typename F>
		    requires(!etl::is_same_v<etl::remove_cvref_t<F>, DelegateRef> && !etl::is_volatile_v<F>
		             && !etl::is_function_v<etl::remove_pointer_t<etl::remove_cv_t<F>>> && caller<F> != nullptr)
		DelegateRef(F& func) noexcept
		    : m_storage{.object = const_cast<void*>(static_cast<const void*>(etl::addressof(func)))}, m_caller(caller<F>)
		{}

		// Free function.
		template<typename F>
		    requires(etl::is_function_v<F> && caller<F> != nullptr)
		DelegateRef(F* func) noexcept
		{
			if (func)
			{
				m_storage.function = reinterpret_cast<ErasedFunction>(func);
				m_caller           = caller<F>;
			}
		}

		// Temporary stateless callable.
		template<typename F>
		    requires(!etl::is_lvalue_reference_v<F> && etl::is_empty_v<etl::remove_cvref_t<F>>
		             && etl::is_trivially_default_constructible_v<etl::remove_cvref_t<F>>
		             && etl::is_trivially_destructible_v<etl::remove_cvref_t<F>>
		             && caller<etl::remove_cvref_t<F>, true> != nullptr)
		DelegateRef(F&&) noexcept : m_caller(caller<etl::remove_cvref_t<F>, true>)
		{}

		R operator()(Args... args) const { return m_caller(m_storage, static_cast<Args&&>(args)...); }
		explicit operator bool() const noexcept { return m_caller != nullptr; }
	};

	template<auto value>
	struct DelegateTag
	{
	};

	class DelegateBase
	{
	public:
	protected:
		using Context = Storage<24, 8>;

		template<typename Method, typename T>
		struct PointerMethodContext
		{
			Method method;
			T* object;

			template<typename... Args>
			    requires requires(Method member, T* instance, Args&&... args) {
				    (instance->*member)(static_cast<Args&&>(args)...);
			    }
			decltype(auto) operator()(Args&&... args) const
			{
				return (object->*method)(static_cast<Args&&>(args)...);
			}
		};

		template<typename F>
		static constexpr bool is_inline_storable = sizeof(F) <= sizeof(Context) && alignof(F) <= alignof(Context);

		mutable Context m_context = {};

	protected:
		template<typename T>
		static void retain_context(T* object) noexcept
		{
			using ObjectType = etl::remove_cvref_t<T>;

			if constexpr (requires(ObjectType* value) { value->add_ref(); })
			{
				const_cast<ObjectType*>(object)->add_ref();
			}
		}

		template<typename T>
		static void release_context(T* object) noexcept
		{
			using ObjectType = etl::remove_cvref_t<T>;

			if constexpr (requires(ObjectType* value) { value->release(); })
			{
				const_cast<ObjectType*>(object)->release();
			}
		}

		template<typename... Args>
		static void dummy(Args...)
		{}

		template<typename T>
		static void static_copy_of(DelegateBase* self, const DelegateBase* src)
		{
			self->m_context.construct<T>(src->m_context.as<T>());
		}

		template<typename T>
		static void static_move_of(DelegateBase* self, DelegateBase* src)
		{
			self->m_context.construct<T>(static_cast<T&&>(src->m_context.as<T>()));
			src->m_context.destroy<T>();
		}

		template<typename T>
		static void static_destroy_of(DelegateBase* self)
		{
			self->m_context.destroy<T>();
		}

		template<typename T>
		static void context_copy_of(DelegateBase* self, const DelegateBase* src)
		{
			T* object = src->m_context.as<T*>();
			self->m_context.construct<T*>(object);
			retain_context(object);
		}

		template<typename T>
		static void context_release_of(DelegateBase* self)
		{
			release_context(self->m_context.as<T*>());
		}

		template<typename Method, typename T>
		static void method_context_copy_of(DelegateBase* self, const DelegateBase* src)
		{
			using MethodContext = PointerMethodContext<Method, T>;
			auto context        = src->m_context.as<MethodContext>();
			self->m_context.construct<MethodContext>(context);
			retain_context(context.object);
		}

		template<typename Method, typename T>
		static void method_context_release_of(DelegateBase* self)
		{
			using MethodContext = PointerMethodContext<Method, T>;
			release_context(self->m_context.as<MethodContext>().object);
		}

		template<typename T>
		static void heap_copy_of(DelegateBase* self, const DelegateBase* src)
		{
			self->m_context.construct<T*>(new T(*(src->m_context.as<T*>())));
		}

		template<typename T>
		static void heap_move_of(DelegateBase* self, DelegateBase* src)
		{
			self->m_context.construct<T*>(src->m_context.as<T*>());
		}

		template<typename T>
		static void heap_destroy_of(DelegateBase* self)
		{
			delete self->m_context.as<T*>();
		}
	};

	template<typename T>
	class Delegate;

	template<typename R, typename... Args>
	class Delegate<R(Args...)> : private DelegateBase
	{
	public:
		using FunctionPtr = R (*)(Args...);

	private:
		template<typename...>
		struct Types
		{
		};

		struct ContextManager
		{
			R (*invoke)(const Delegate*, Args...);
			void (*copy)(DelegateBase*, const DelegateBase*);
			void (*move)(DelegateBase*, DelegateBase*);
			void (*release)(DelegateBase*);
		};

		const ContextManager* m_manager = nullptr;

	private:
		template<typename F>
		static constexpr bool is_compatible = DelegateRef<R(Args...)>::template is_compatible<F>;

		using Invoker = R (*)(const Delegate*, Args...);

		template<typename F, typename... A>
		static R invoke(F& function, A&&... args)
		{
			if constexpr (etl::is_void_v<R>)
				etl::invoke(function, static_cast<A&&>(args)...);
			else
				return etl::invoke(function, static_cast<A&&>(args)...);
		}

		template<typename F>
		struct InlineAccessor
		{
			static F& get(const Delegate* delegate) noexcept { return delegate->m_context.as<F>(); }
		};

		template<typename F>
		struct HeapAccessor
		{
			static F& get(const Delegate* delegate) noexcept { return *delegate->m_context.as<F*>(); }
		};

		template<typename F>
		struct FunctionAccessor
		{
			static F& get(const Delegate* delegate) noexcept { return *delegate->m_context.as<F*>(); }
		};

		template<auto function>
		struct StaticFunctionAccessor
		{
			static constexpr decltype(auto) get(const Delegate*) noexcept { return (function); }
		};

		template<auto method, typename T>
		struct StaticMethodAccessor
		{
			using MethodContext = PointerMethodContext<decltype(method), T>;

			static MethodContext get(const Delegate* delegate) noexcept { return {method, delegate->m_context.as<T*>()}; }
		};

		template<typename Method, typename T>
		struct MethodAccessor
		{
			using MethodContext = PointerMethodContext<Method, T>;

			static MethodContext& get(const Delegate* delegate) noexcept { return delegate->m_context.as<MethodContext>(); }
		};

		template<typename F, typename Accessor, typename... Used, typename... Rest>
		static consteval Invoker make_invoker(Types<Used...>, Types<Rest...>)
		{
			if constexpr (etl::is_invocable_r_v<R, F&, Used...>)
			{
				return +[](const Delegate* delegate, Used... args, Rest...) -> R {
					auto&& function = Accessor::get(delegate);
					return invoke(function, static_cast<Used&&>(args)...);
				};
			}

			return nullptr;
		}

		template<typename F, typename Accessor, typename... Used>
		static consteval Invoker find_invoker(Types<Used...> used, Types<> rest)
		{
			return make_invoker<F, Accessor>(used, rest);
		}

		template<typename F, typename Accessor, typename... Used, typename First, typename... Rest>
		static consteval Invoker find_invoker(Types<Used...> used, Types<First, Rest...> rest)
		{
			constexpr Invoker next = find_invoker<F, Accessor>(Types<Used..., First>{}, Types<Rest...>{});

			if constexpr (next != nullptr)
				return next;
			else
				return make_invoker<F, Accessor>(used, rest);
		}

		template<auto func>
		static const ContextManager* static_function_manager()
		{
			static const ContextManager manager = {
			        .invoke  = find_invoker<decltype(func), StaticFunctionAccessor<func>>(Types<>{}, Types<Args...>{}),
			        .copy    = DelegateBase::dummy,
			        .move    = DelegateBase::dummy,
			        .release = DelegateBase::dummy,
			};

			return &manager;
		}

		template<typename Function>
		static const ContextManager* pointer_function_manager()
		{
			static const ContextManager manager = {
			        .invoke  = find_invoker<Function, FunctionAccessor<Function>>(Types<>{}, Types<Args...>{}),
			        .copy    = DelegateBase::static_copy_of<Function*>,
			        .move    = DelegateBase::static_move_of<Function*>,
			        .release = DelegateBase::dummy,
			};

			return &manager;
		}

		template<auto method, typename T>
		static const ContextManager* static_method_manager()
		{
			static const ContextManager manager = {
			        .invoke = find_invoker<PointerMethodContext<decltype(method), T>, StaticMethodAccessor<method, T>>(
			                Types<>{}, Types<Args...>{}),
			        .copy    = DelegateBase::context_copy_of<T>,
			        .move    = DelegateBase::static_move_of<T*>,
			        .release = DelegateBase::context_release_of<T>,
			};

			return &manager;
		}

		template<typename T, typename Method>
		static const ContextManager* pointer_method_manager()
		{
			using MethodContext = PointerMethodContext<Method, T>;

			static const ContextManager manager = {
			        .invoke  = find_invoker<MethodContext, MethodAccessor<Method, T>>(Types<>{}, Types<Args...>{}),
			        .copy    = DelegateBase::method_context_copy_of<Method, T>,
			        .move    = DelegateBase::static_move_of<MethodContext>,
			        .release = DelegateBase::method_context_release_of<Method, T>,
			};

			return &manager;
		}

		template<typename F>
		static const ContextManager* static_lambda_manager()
		{
			static const ContextManager manager = {
			        .invoke  = find_invoker<F, InlineAccessor<F>>(Types<>{}, Types<Args...>{}),
			        .copy    = DelegateBase::static_copy_of<F>,
			        .move    = DelegateBase::static_move_of<F>,
			        .release = DelegateBase::static_destroy_of<F>,
			};

			return &manager;
		}

		template<typename F>
		static const ContextManager* heap_lambda_manager()
		{
			static const ContextManager manager = {
			        .invoke = find_invoker<F, HeapAccessor<F>>(Types<>{}, Types<Args...>{}),

			        .copy    = DelegateBase::heap_copy_of<F>,
			        .move    = DelegateBase::heap_move_of<F>,
			        .release = DelegateBase::heap_destroy_of<F>,
			};

			return &manager;
		}

	public:
		constexpr Delegate() noexcept = default;
		constexpr Delegate(null) noexcept {}

		template<typename Function>
		    requires(etl::is_function_v<Function> && is_compatible<Function>)
		Delegate(Function* func) noexcept
		{
			bind(func);
		}

		template<auto func>
		    requires(!etl::is_member_function_pointer_v<decltype(func)> && is_compatible<decltype(func)>)
		Delegate(DelegateTag<func>) noexcept
		{
			bind<func>();
		}

		template<auto method, typename T>
		    requires(!etl::is_volatile_v<T> && etl::is_member_function_pointer_v<decltype(method)>
		             && is_compatible<PointerMethodContext<decltype(method), T>>)
		Delegate(T* object, DelegateTag<method>) noexcept
		{
			bind<method>(object);
		}

		template<typename T, typename Method>
		    requires(etl::is_member_function_pointer_v<etl::decay_t<Method>>
		             && is_compatible<PointerMethodContext<etl::decay_t<Method>, T>>)
		Delegate(T* object, Method&& method) noexcept
		{
			bind(object, etl::forward<Method>(method));
		}

		template<typename F>
		    requires(!etl::same_as<etl::decay_t<F>, Delegate> && !etl::is_member_function_pointer_v<etl::decay_t<F>>
		             && etl::is_copy_constructible_v<etl::decay_t<F>> && is_compatible<etl::decay_t<F>>)
		Delegate(F&& func)
		{
			bind(etl::forward<F>(func));
		}

		template<typename Function>
		    requires(etl::is_function_v<Function> && is_compatible<Function>)
		static Delegate from(Function* func) noexcept
		{
			return Delegate(func);
		}

		template<auto func>
		    requires(!etl::is_member_function_pointer_v<decltype(func)> && is_compatible<decltype(func)>)
		static Delegate from() noexcept
		{
			return Delegate(DelegateTag<func>{});
		}

		template<auto method, typename T>
		    requires(!etl::is_volatile_v<T> && etl::is_member_function_pointer_v<decltype(method)>
		             && is_compatible<PointerMethodContext<decltype(method), T>>)
		static Delegate from(T* object) noexcept
		{
			return Delegate(object, DelegateTag<method>{});
		}

		template<typename T, typename Method>
		    requires(etl::is_member_function_pointer_v<etl::decay_t<Method>>
		             && is_compatible<PointerMethodContext<etl::decay_t<Method>, T>>)
		static Delegate from(T* object, Method&& method) noexcept
		{
			return Delegate(object, etl::forward<Method>(method));
		}

		template<typename F>
		    requires(!etl::same_as<etl::decay_t<F>, Delegate> && !etl::is_member_function_pointer_v<etl::decay_t<F>>
		             && etl::is_copy_constructible_v<etl::decay_t<F>> && is_compatible<etl::decay_t<F>>)
		static Delegate from(F&& func)
		{
			return Delegate(etl::forward<F>(func));
		}

		Delegate(const Delegate& other) : m_manager(other.m_manager)
		{
			if (m_manager)
			{
				m_manager->copy(this, &other);
			}
		}

		Delegate(Delegate&& other) : m_manager(other.m_manager)
		{
			if (m_manager)
			{
				m_manager->move(this, &other);
				other.m_manager = nullptr;
			}
		}

		Delegate& operator=(const Delegate& other)
		{
			if (this == &other)
				return *this;

			Delegate tmp(other);

			reset();

			m_manager = tmp.m_manager;

			if (m_manager)
			{
				m_manager->move(this, &tmp);
				tmp.m_manager = nullptr;
			}

			return *this;
		}

		Delegate& operator=(Delegate&& other) noexcept
		{
			if (this == &other)
				return *this;

			reset();
			m_manager = other.m_manager;

			if (m_manager)
			{
				m_manager->move(this, &other);
				other.m_manager = nullptr;
			}

			return *this;
		}

		Delegate& operator=(FunctionPtr func) noexcept
		{
			bind(func);
			return *this;
		}

		Delegate& operator=(null) noexcept
		{
			reset();
			return *this;
		}

		template<typename F>
		    requires(!etl::same_as<etl::remove_cvref_t<F>, Delegate> && etl::is_copy_constructible_v<etl::decay_t<F>>
		             && is_compatible<etl::decay_t<F>>)
		Delegate& operator=(F&& func)
		{
			bind(etl::forward<F>(func));
			return *this;
		}

		template<auto func>
		    requires(!etl::is_member_function_pointer_v<decltype(func)> && is_compatible<decltype(func)>)
		Delegate& operator=(DelegateTag<func>) noexcept
		{
			bind<func>();
			return *this;
		}

		~Delegate() { reset(); }

		void reset() noexcept
		{
			if (m_manager)
			{
				m_manager->release(this);
				m_manager = nullptr;
			}
		}

		void swap(Delegate& other) noexcept
		{
			if (this == &other)
				return;

			Delegate temporary(etl::move(*this));
			*this = etl::move(other);
			other = etl::move(temporary);
		}

		[[nodiscard]]
		explicit operator bool() const noexcept
		{
			return m_manager != nullptr;
		}

		R operator()(Args... args) const { return m_manager->invoke(this, etl::forward<Args>(args)...); }

		template<auto func>
		    requires(!etl::is_member_function_pointer_v<decltype(func)> && is_compatible<decltype(func)>)
		void bind() noexcept
		{
			reset();

			m_manager = static_function_manager<func>();
		}

		template<typename Function>
		    requires(etl::is_function_v<Function> && is_compatible<Function>)
		void bind(Function* func) noexcept
		{
			reset();

			if (func == nullptr)
				return;

			m_context.as<Function*>() = func;
			m_manager                 = pointer_function_manager<Function>();
		}

		template<auto method, typename T>
		    requires(!etl::is_volatile_v<T> && etl::is_member_function_pointer_v<decltype(method)>
		             && is_compatible<PointerMethodContext<decltype(method), T>>)
		void bind(T* object) noexcept
		{
			reset();

			if (!object)
			{
				return;
			}

			retain_context(object);
			m_context.as<T*>() = object;
			m_manager          = static_method_manager<method, T>();
		}

		template<typename T, typename Method>
		    requires(etl::is_member_function_pointer_v<Method> && is_compatible<PointerMethodContext<Method, T>>)
		void bind(T* object, Method method) noexcept
		{
			reset();

			if (!object || !method)
			{
				return;
			}

			retain_context(object);
			m_context.as<PointerMethodContext<Method, T>>() = {method, object};
			m_manager                                       = pointer_method_manager<T, Method>();
		}

		template<typename F>
		    requires(!etl::same_as<etl::remove_cvref_t<F>, Delegate> && etl::is_copy_constructible_v<etl::decay_t<F>>
		             && is_compatible<etl::decay_t<F>> && !etl::is_convertible_v<etl::decay_t<F>, FunctionPtr>)
		void bind(F&& func)
		{
			using Callable = etl::decay_t<F>;

			reset();

			if constexpr (DelegateBase::is_inline_storable<Callable>)
			{
				m_context.construct<Callable>(etl::forward<F>(func));
				m_manager = static_lambda_manager<Callable>();
			}
			else
			{
				m_context.as<Callable*>() = new Callable(etl::forward<F>(func));
				m_manager                 = heap_lambda_manager<Callable>();
			}
		}

		template<typename F>
		    requires(!etl::same_as<etl::remove_cvref_t<F>, Delegate> && etl::is_copy_constructible_v<etl::decay_t<F>>
		             && is_compatible<etl::decay_t<F>> && etl::is_convertible_v<etl::decay_t<F>, FunctionPtr>)
		void bind(F&& func) noexcept
		{
			bind(static_cast<FunctionPtr>(etl::forward<F>(func)));
		}
	};

	class DelegateHandle
	{
		template<typename>
		friend class MulticastDelegate;

	private:
		void* m_node = nullptr;

		constexpr explicit DelegateHandle(void* node) noexcept : m_node(node) {}

	public:
		constexpr DelegateHandle() noexcept = default;

		[[nodiscard]]
		explicit constexpr operator bool() const noexcept
		{
			return m_node != nullptr;
		}

		friend constexpr bool operator==(DelegateHandle, DelegateHandle) noexcept = default;
	};

	template<typename>
	class MulticastDelegate;

	template<typename... Args>
	class MulticastDelegate<void(Args...)>
	{
	public:
		using DelegateType = Delegate<void(Args...)>;
		using FunctionPtr  = typename DelegateType::FunctionPtr;
		using Handle       = DelegateHandle;

	private:
		static_assert((!etl::is_rvalue_reference_v<Args> && ...),
		              "MulticastDelegate does not support rvalue-reference arguments");

	private:
		struct Node
		{
			Node* next;
			DelegateType delegate;

			explicit Node(const DelegateType& delegate) : next(nullptr), delegate(delegate) {}
			explicit Node(DelegateType&& delegate) noexcept(etl::is_nothrow_move_constructible_v<DelegateType>)
			    : next(nullptr), delegate(etl::move(delegate))
			{}
		};

	private:
		static Node* clone(const Node* tail)
		{
			if (!tail)
				return nullptr;

			Node* result = nullptr;

			for (const Node* node = tail->next; node != tail; node = node->next)
			{
				append(result, new Node(node->delegate));
			}

			return result;
		}

		static void append(Node*& tail, Node* node) noexcept
		{
			if (!tail)
			{
				node->next = node;
				tail       = node;
				return;
			}

			node->next = tail->next;
			tail->next = node;
			tail       = node;
		}

		// Concatenates two circular lists in O(1).
		// Source becomes empty.
		static void merge(Node*& destination, Node*& source) noexcept
		{
			if (!source)
				return;

			if (!destination)
			{
				destination = source;
				source      = nullptr;
				return;
			}

			Node* destination_head = destination->next;
			Node* source_head      = source->next;

			destination->next = source_head;
			source->next      = destination_head;

			destination = source;
			source      = nullptr;
		}

		static void unlink(Node*& tail, Node* previous, Node* node) noexcept
		{
			if (node == previous)
			{
				// Only one node.
				tail = nullptr;
			}
			else
			{
				previous->next = node->next;

				if (tail == node)
					tail = previous;
			}

			node->next = nullptr;
		}

		static void destroy(Node*& tail) noexcept
		{
			if (!tail)
				return;

			Node* node = tail->next;

			tail->next = nullptr;
			tail       = nullptr;

			while (node)
			{
				Node* next = node->next;
				delete node;

				node = next;
			}
		}

	private:
		class Broadcast
		{
		private:
			MulticastDelegate* m_owner;
			Broadcast* m_previous;

			// Circular list containing physically unlinked nodes.
			Node* m_garbage = nullptr;

			// Iterator state of this particular broadcast.
			Node* m_next = nullptr;
			Node* m_last = nullptr;

		public:
			explicit Broadcast(MulticastDelegate* owner) noexcept : m_owner(owner), m_previous(owner->m_broadcast)
			{
				if (owner->m_tail)
				{
					m_next = owner->m_tail->next;
					m_last = owner->m_tail;
				}

				owner->m_broadcast = this;
			}

			~Broadcast() noexcept
			{
				m_owner->m_broadcast = m_previous;

				if (m_previous)
				{
					MulticastDelegate::merge(m_previous->m_garbage, m_garbage);
				}
				else
				{
					MulticastDelegate::destroy(m_garbage);
				}
			}

			[[nodiscard]]
			Broadcast* previous() const noexcept
			{
				return m_previous;
			}

			// Transfer an already-unlinked node into garbage.
			void on_node_remove(Node* node) noexcept { append(m_garbage, node); }

			// Transfer an entire circular list into garbage.
			void on_list_remove(Node*& tail) noexcept { merge(m_garbage, tail); }

			void stop() noexcept
			{
				m_next = nullptr;
				m_last = nullptr;
			}

			// Called before a node is physically unlinked from the active list.
			void on_unlink(Node* node, Node* previous, Node* successor) noexcept
			{
				// This broadcast was going to visit this node next.
				if (m_next == node)
				{
					if (node == m_last)
					{
						// Removed node was the final pending callback.
						m_next = nullptr;
					}
					else
					{
						m_next = successor;
					}
				}

				// The removed node was the snapshot boundary.
				if (m_last == node)
				{
					if (m_next)
						m_last = previous;
					else
						m_last = nullptr;
				}
			}

			[[nodiscard]]
			Node* next() noexcept
			{
				Node* node = m_next;

				if (!node)
					return nullptr;

				if (node == m_last)
					m_next = nullptr;
				else
					m_next = node->next;

				return node;
			}
		};

	private:
		// Active circular callback list.
		Node* m_tail = nullptr;

		// Top-most currently active broadcast frame.
		Broadcast* m_broadcast = nullptr;

	private:
		void notify_unlink(Node* node, Node* previous, Node* successor) noexcept
		{
			for (Broadcast* broadcast = m_broadcast; broadcast; broadcast = broadcast->previous())
			{
				broadcast->on_unlink(node, previous, successor);
			}
		}

	public:
		constexpr MulticastDelegate() noexcept = default;
		MulticastDelegate(const MulticastDelegate& other) : m_tail(clone(other.m_tail)) {}

		MulticastDelegate& operator=(const MulticastDelegate& other)
		{
			if (this == &other)
				return *this;

			Node* tail = clone(other.m_tail);
			clear();

			m_tail = tail;
			return *this;
		}

		MulticastDelegate(MulticastDelegate&& other) noexcept
		{
			m_tail       = other.m_tail;
			other.m_tail = nullptr;
		}

		MulticastDelegate& operator=(MulticastDelegate&& other) noexcept
		{
			if (this == &other)
				return *this;

			clear();

			m_tail       = other.m_tail;
			other.m_tail = nullptr;
			return *this;
		}

		~MulticastDelegate() { destroy(m_tail); }

	public:
		Handle add(DelegateType delegate)
		{
			if (!delegate)
				return {};

			Node* node = new Node(delegate);

			// Always append directly.
			//
			// Existing broadcasts have their own m_last snapshot, so they
			// won't see this node. A nested broadcast started afterwards
			// will see it.
			append(m_tail, node);

			return Handle(node);
		}

		Handle add(FunctionPtr function)
		{
			if (!function)
				return {};

			return add(DelegateType(function));
		}

		template<auto Function>
		Handle add()
		{
			return add(DelegateType::template from<Function>());
		}

		template<auto Method, typename T>
		Handle add(T* object)
		{
			return add(DelegateType::template from<Method>(object));
		}

	public:
		bool remove(Handle handle) noexcept
		{
			if (!m_tail || !handle)
				return false;

			Node* target = static_cast<Node*>(handle.m_node);

			Node* previous = m_tail;
			Node* node     = m_tail->next;

			for (;;)
			{
				if (node == target)
				{
					Node* successor = node->next;

					if (m_broadcast)
					{
						// Update every active broadcast before node->next
						// gets reused by the garbage list.
						notify_unlink(node, previous, successor);

						unlink(m_tail, previous, node);

						m_broadcast->on_node_remove(node);
					}
					else
					{
						unlink(m_tail, previous, node);
						delete node;
					}

					return true;
				}

				if (node == m_tail)
					break;

				previous = node;
				node     = node->next;
			}

			return false;
		}

		void clear() noexcept
		{
			if (!m_tail)
				return;

			if (!m_broadcast)
			{
				destroy(m_tail);
				return;
			}

			// No currently active broadcast may continue traversing this list.
			for (Broadcast* broadcast = m_broadcast; broadcast; broadcast = broadcast->previous())
			{
				broadcast->stop();
			}

			// Move the whole active list into the current garbage collector
			// in O(1).
			m_broadcast->on_list_remove(m_tail);
		}

	public:
		[[nodiscard]]
		bool contains(Handle handle) const noexcept
		{
			if (!m_tail || !handle)
				return false;

			Node* target = static_cast<Node*>(handle.m_node);

			Node* node = m_tail->next;

			for (;;)
			{
				if (node == target)
					return true;

				if (node == m_tail)
					break;

				node = node->next;
			}

			return false;
		}

		[[nodiscard]]
		bool empty() const noexcept
		{
			return m_tail == nullptr;
		}

		[[nodiscard]]
		explicit operator bool() const noexcept
		{
			return m_tail != nullptr;
		}

	public:
		void broadcast(Args... args)
		{
			if (!m_tail)
				return;

			Broadcast state(this);
			while (Node* node = state.next())
			{
				node->delegate(args...);
			}
		}

		void operator()(Args... args) { broadcast(args...); }
	};
} // namespace Trinex
