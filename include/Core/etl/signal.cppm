export module Trinex.Core.ETL:Signal;
export import :Array;
export import :Delegate;
export import :Handle;

export namespace Trinex
{
	using SignalConnection = LinearHandle<struct SignalConnectionHandle>;

	template<typename>
	class Signal;

	template<typename>
	class SignalView;

	template<typename... Args>
	class SignalView<void(Args...)>
	{
	public:
		using SignalType   = Signal<void(Args...)>;
		using DelegateType = typename SignalType::DelegateType;

	private:
		SignalType* m_signal;

	public:
		constexpr explicit SignalView(SignalType& signal) noexcept : m_signal(&signal) {}

		SignalConnection connect(DelegateType callback) const { return m_signal->connect(etl::move(callback)); }

		template<auto Function>
		SignalConnection connect() const
		{
			return m_signal->template connect<Function>();
		}

		template<auto Method, typename T>
		SignalConnection connect(T* object) const
		{
			return m_signal->template connect<Method>(object);
		}

		bool disconnect(SignalConnection connection) const noexcept { return m_signal->disconnect(connection); }

		[[nodiscard]]
		bool contains(SignalConnection connection) const noexcept
		{
			return m_signal->contains(connection);
		}

		[[nodiscard]]
		bool empty() const noexcept
		{
			return m_signal->empty();
		}

		[[nodiscard]]
		explicit operator bool() const noexcept
		{
			return !empty();
		}
	};

	template<typename Signature>
	SignalView(Signal<Signature>&) -> SignalView<Signature>;

	template<typename... Args>
	class Signal<void(Args...)>
	{
	public:
		using DelegateType = Delegate<void(Args...)>;

	private:
		static_assert((!etl::is_rvalue_reference_v<Args> && ...), "Signal does not support rvalue-reference arguments");

		struct Entry
		{
			DelegateType delegate;
			SignalConnection connection;

			Entry(DelegateType&& callback, SignalConnection handle) : delegate(etl::move(callback)), connection(handle) {}
			[[nodiscard]] explicit operator bool() const noexcept { return connection.valid(); }
		};

		struct Broadcast
		{
			struct Add
			{
				Add* next;
				Entry entry;

				Add(Add* next, DelegateType&& callback, SignalConnection connection)
				    : next(next), entry(etl::move(callback), connection)
				{}
			};

			struct Remove
			{
				Remove* next;
				SignalConnection connection;

				Remove(Remove* next, SignalConnection connection) : next(next), connection(connection) {}
			};

			Add* adds       = nullptr;
			Remove* removes = nullptr;

			void add(DelegateType&& callback, SignalConnection connection)
			{
				adds = new Add(adds, etl::move(callback), connection);
			}

			void remove(SignalConnection connection) { removes = new Remove(removes, connection); }
		};

		Array<Entry> m_entries;
		Broadcast* m_broadcast = nullptr;

	private:
		static Entry* find(Array<Entry>& entries, SignalConnection connection) noexcept
		{
			for (Entry& entry : entries)
			{
				if (entry.connection == connection)
					return &entry;
			}

			return nullptr;
		}

		static const Entry* find(const Array<Entry>& entries, SignalConnection connection) noexcept
		{
			for (const Entry& entry : entries)
			{
				if (entry.connection == connection)
					return &entry;
			}

			return nullptr;
		}

		void remove(SignalConnection connection) noexcept
		{
			for (usize index = 0; index < m_entries.size(); ++index)
			{
				if (m_entries[index].connection == connection)
				{
					m_entries.erase_unordered(m_entries.begin() + index);
					return;
				}
			}
		}

		void apply(Broadcast& broadcast) noexcept
		{
			while (broadcast.removes)
			{
				typename Broadcast::Remove* command = broadcast.removes;
				broadcast.removes                   = command->next;
				remove(command->connection);
				delete command;
			}

			while (broadcast.adds)
			{
				typename Broadcast::Add* add = broadcast.adds;
				broadcast.adds               = add->next;

				if (add->entry)
				{
					m_entries.push_back(etl::move(add->entry));
				}

				delete add;
			}
		}

	public:
		constexpr Signal() noexcept      = default;
		Signal(const Signal&)            = delete;
		Signal(Signal&&)                 = delete;
		Signal& operator=(const Signal&) = delete;
		Signal& operator=(Signal&&)      = delete;

		SignalConnection connect(DelegateType callback)
		{
			if (!callback)
			{
				return {};
			}

			SignalConnection connection = SignalConnection::allocate();

			if (m_broadcast)
			{
				m_broadcast->add(etl::move(callback), connection);
			}
			else
			{
				m_entries.emplace_back(etl::move(callback), connection);
			}

			return connection;
		}

		template<auto Function>
		SignalConnection connect()
		{
			return connect(DelegateType::template from<Function>());
		}

		template<auto Method, typename T>
		SignalConnection connect(T* object)
		{
			return connect(DelegateType::template from<Method>(object));
		}

		bool disconnect(SignalConnection connection) noexcept
		{
			if (!connection)
				return false;

			Entry* entry = find(m_entries, connection);

			if (!entry || !*entry)
				return false;

			if (m_broadcast)
			{
				m_broadcast->remove(connection);
			}
			else
			{
				remove(connection);
			}

			return true;
		}

		void clear() noexcept
		{
			if (!m_broadcast)
			{
				m_entries.clear();
				return;
			}

			for (Entry& entry : m_entries)
			{
				if (entry)
				{
					SignalConnection connection = entry.connection;
					m_broadcast->remove(connection);
				}
			}
		}

		[[nodiscard]]
		bool contains(SignalConnection connection) const noexcept
		{
			const Entry* entry = find(m_entries, connection);
			return entry && *entry;
		}

		[[nodiscard]]
		bool empty() const noexcept
		{
			return m_entries.empty();
		}

		[[nodiscard]]
		explicit operator bool() const noexcept
		{
			return !empty();
		}

		[[nodiscard]]
		constexpr auto view() & noexcept
		{
			return SignalView<void(Args...)>{*this};
		}

		void publish(Args... args)
		{
			if (m_entries.empty())
				return;

			Broadcast broadcast;

			if (m_broadcast == nullptr)
			{
				m_broadcast = &broadcast;
			}

			for (auto& entry : m_entries)
			{
				if (entry)
				{
					entry.delegate(args...);
				}
			}

			if (m_broadcast == &broadcast)
			{
				apply(broadcast);
				m_broadcast = nullptr;
			}
		}

		void operator()(Args... args) { publish(args...); }
	};

} // namespace Trinex
