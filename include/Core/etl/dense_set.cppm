export module Trinex.Core.ETL:DenseSet;
export import :DenseTable;

export namespace Trinex
{
	template<typename T, typename HashType = Hash<T>, typename Pred = EqualTo<T>,
	         typename AllocatorType = HeapAllocator::Adapter<T>>
	class DenseSet
	{
		using table_type = DenseHashTable<T, HashType, Pred, AllocatorType>;

	public:
		using key_type               = T;
		using value_type             = T;
		using hasher                 = HashType;
		using key_equal              = Pred;
		using allocator_type         = AllocatorType;
		using container_type         = typename table_type::container_type;
		using reference              = const T&;
		using const_reference        = const T&;
		using pointer                = const T*;
		using const_pointer          = const T*;
		using iterator               = typename table_type::const_iterator;
		using const_iterator         = typename table_type::const_iterator;
		using reverse_iterator       = typename table_type::const_reverse_iterator;
		using const_reverse_iterator = typename table_type::const_reverse_iterator;
		using size_type              = typename table_type::size_type;
		using difference_type        = typename table_type::difference_type;

	private:
		template<typename Type, typename Hash, typename Equal, typename Allocator, typename Ar>
		friend bool serialize(Ar& ar, DenseSet<Type, Hash, Equal, Allocator>& set);

		table_type m_table;

	public:
		DenseSet() = default;
		constexpr DenseSet(const AllocatorType& allocator) noexcept : m_table(allocator) {}

		template<class InputIterator>
		constexpr DenseSet(InputIterator first, InputIterator last) : m_table(first, last)
		{}

		template<class InputIterator>
		constexpr DenseSet(InputIterator first, InputIterator last, const AllocatorType& allocator)
		    : m_table(first, last, allocator)
		{}

		constexpr DenseSet(InitializerList<T> list) : m_table(list) {}
		constexpr DenseSet(InitializerList<T> list, const AllocatorType& allocator) : m_table(list, allocator) {}

		constexpr DenseSet(const DenseSet&)            = default;
		constexpr DenseSet(DenseSet&&)                 = default;
		constexpr DenseSet& operator=(const DenseSet&) = default;
		constexpr DenseSet& operator=(DenseSet&&)      = default;
		constexpr DenseSet& operator=(InitializerList<T> list)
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
			    Pred()(etl::declval<const T&>(), key);
		    }
		constexpr const_iterator find(const LookupKey& key) const
		{
			return m_table.find(key);
		}

		template<typename LookupKey>
		    requires requires(const LookupKey& key) {
			    HashType()(key);
			    Pred()(etl::declval<const T&>(), key);
		    }
		constexpr bool contains(const LookupKey& key) const
		{
			return m_table.contains(key);
		}

		template<typename LookupKey>
		    requires requires(const LookupKey& key) {
			    HashType()(key);
			    Pred()(etl::declval<const T&>(), key);
		    }
		constexpr size_type count(const LookupKey& key) const
		{
			return m_table.count(key);
		}

		constexpr Pair<const_iterator, bool> insert(const T& value) { return m_table.insert(value); }
		constexpr Pair<const_iterator, bool> insert(T&& value) { return m_table.insert(etl::move(value)); }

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
			    Pred()(etl::declval<const T&>(), key);
		    }
		constexpr size_type erase(const LookupKey& key)
		{
			return m_table.erase(key);
		}

		constexpr const_iterator erase(const_iterator position) { return m_table.erase(position); }
		constexpr void swap(DenseSet& other) { m_table.swap(other.m_table); }
		constexpr const container_type& container() const { return m_table.container(); }
	};

	template<typename T, typename HashType = Hash<T>, typename Pred = EqualTo<T>,
	         typename AllocatorType = HeapAllocator::Adapter<T>, typename Ar>
	inline bool serialize(Ar& ar, DenseSet<T, HashType, Pred, AllocatorType>& set)
	{
		Array<T, AllocatorType> values(set.begin(), set.end());
		if (!ar.serialize_vector(values))
			return false;
		set.clear();
		set.insert(values.begin(), values.end());
		return true;
	}
} // namespace Trinex
