export module Trinex.Core.ETL:DenseMap;
export import :DenseTable;

export namespace Trinex
{
	template<typename Key, typename Value, typename HashType>
	struct DenseMapHash
	{
		using is_transparent = void;

		constexpr usize operator()(const Pair<Key, Value>& value) const { return HashType()(value.first); }

		template<typename LookupKey>
		constexpr usize operator()(const LookupKey& key) const
		{
			return HashType()(key);
		}
	};

	template<typename Key, typename Value, typename Pred>
	struct DenseMapEqual
	{
		using is_transparent = void;

		constexpr bool operator()(const Pair<Key, Value>& a, const Pair<Key, Value>& b) const { return Pred()(a.first, b.first); }

		template<typename LookupKey>
		constexpr bool operator()(const Pair<Key, Value>& a, const LookupKey& b) const
		{
			return Pred()(a.first, b);
		}
	};

	template<typename Key, typename Value, typename HashType = Hash<Key>, typename Pred = EqualTo<Key>,
	         typename AllocatorType = HeapAllocator::Adapter<Pair<Key, Value>>>
	class DenseMap
	{
		using table_type = DenseHashTable<Pair<Key, Value>, DenseMapHash<Key, Value, HashType>, DenseMapEqual<Key, Value, Pred>,
		                                  AllocatorType>;

	public:
		using key_type               = Key;
		using mapped_type            = Value;
		using value_type             = Pair<Key, Value>;
		using hasher                 = HashType;
		using key_equal              = Pred;
		using allocator_type         = AllocatorType;
		using container_type         = typename table_type::container_type;
		using reference              = const value_type&;
		using const_reference        = const value_type&;
		using pointer                = const value_type*;
		using const_pointer          = const value_type*;
		using iterator               = typename table_type::const_iterator;
		using const_iterator         = typename table_type::const_iterator;
		using reverse_iterator       = typename table_type::const_reverse_iterator;
		using const_reverse_iterator = typename table_type::const_reverse_iterator;
		using size_type              = typename table_type::size_type;
		using difference_type        = typename table_type::difference_type;

	private:
		table_type m_table;

	public:
		DenseMap() = default;
		constexpr DenseMap(const AllocatorType& allocator) noexcept : m_table(allocator) {}

		template<class InputIterator>
		constexpr DenseMap(InputIterator first, InputIterator last) : m_table(first, last)
		{}

		template<class InputIterator>
		constexpr DenseMap(InputIterator first, InputIterator last, const AllocatorType& allocator)
		    : m_table(first, last, allocator)
		{}

		constexpr DenseMap(InitializerList<value_type> list) : m_table(list) {}
		constexpr DenseMap(InitializerList<value_type> list, const AllocatorType& allocator) : m_table(list, allocator) {}

		constexpr DenseMap(const DenseMap&)            = default;
		constexpr DenseMap(DenseMap&&)                 = default;
		constexpr DenseMap& operator=(const DenseMap&) = default;
		constexpr DenseMap& operator=(DenseMap&&)      = default;
		constexpr DenseMap& operator=(InitializerList<value_type> list)
		{
			m_table = list;
			return *this;
		}

		constexpr const_iterator begin() const { return m_table.begin(); }
		constexpr const_iterator end() const { return m_table.end(); }
		constexpr const_iterator cbegin() const { return m_table.cbegin(); }
		constexpr const_iterator cend() const { return m_table.cend(); }
		constexpr const_reverse_iterator rbegin() const { return m_table.rbegin(); }
		constexpr const_reverse_iterator rend() const { return m_table.rend(); }
		constexpr const_reverse_iterator crbegin() const { return m_table.crbegin(); }
		constexpr const_reverse_iterator crend() const { return m_table.crend(); }
		constexpr bool empty() const { return m_table.empty(); }
		constexpr size_type size() const { return m_table.size(); }
		constexpr size_type capacity() const { return m_table.capacity(); }
		constexpr size_type max_size() const { return m_table.max_size(); }
		constexpr size_type bucket_count() const { return m_table.bucket_count(); }
		constexpr void clear() { m_table.clear(); }
		constexpr void reserve(size_type count) { m_table.reserve(count); }
		constexpr void rehash(size_type count) { m_table.rehash(count); }

		template<typename LookupKey>
		    requires requires(const LookupKey& key) {
			    HashType()(key);
			    Pred()(etl::declval<const Key&>(), key);
		    }
		constexpr const_iterator find(const LookupKey& key) const
		{
			return m_table.find(key);
		}

		template<typename LookupKey>
		    requires requires(const LookupKey& key) {
			    HashType()(key);
			    Pred()(etl::declval<const Key&>(), key);
		    }
		constexpr bool contains(const LookupKey& key) const
		{
			return m_table.contains(key);
		}

		template<typename LookupKey>
		    requires requires(const LookupKey& key) {
			    HashType()(key);
			    Pred()(etl::declval<const Key&>(), key);
		    }
		constexpr size_type count(const LookupKey& key) const
		{
			return m_table.count(key);
		}

		constexpr Pair<const_iterator, bool> insert(const value_type& value) { return m_table.insert(value); }
		constexpr Pair<const_iterator, bool> insert(value_type&& value) { return m_table.insert(etl::move(value)); }

		template<typename... Args>
		constexpr Pair<const_iterator, bool> emplace(Args&&... args)
		{
			return m_table.emplace(etl::forward<Args>(args)...);
		}

		template<class InputIterator>
		constexpr void insert(InputIterator first, InputIterator last)
		{
			m_table.insert(first, last);
		}

		template<typename LookupKey>
		    requires requires(const LookupKey& key) {
			    HashType()(key);
			    Pred()(etl::declval<const Key&>(), key);
		    }
		constexpr size_type erase(const LookupKey& key)
		{
			return m_table.erase(key);
		}

		constexpr const_iterator erase(const_iterator position) { return m_table.erase(position); }

		constexpr mapped_type& operator[](const key_type& key) { return m_table.insert({key, Value()}).first->second; }

		constexpr mapped_type& operator[](key_type&& key) { return m_table.insert({etl::move(key), Value()}).first->second; }

		constexpr void swap(DenseMap& other) { m_table.swap(other.m_table); }
		constexpr const container_type& container() const { return m_table.container(); }
	};
} // namespace Trinex
