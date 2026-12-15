export module Trinex.Core.ETL:DenseTable;
export import :Array;
export import :Functional;
export import :InitializerList;
export import :Limits;
export import :Utility;

export namespace Trinex
{
	template<typename T, typename HashType = Hash<T>, typename Pred = EqualTo<T>,
	         typename AllocatorType = HeapAllocator::Adapter<T>>
	class DenseHashTable
	{
	public:
		using key_type               = T;
		using value_type             = T;
		using hasher                 = HashType;
		using key_equal              = Pred;
		using allocator_type         = AllocatorType;
		using container_type         = Array<T, AllocatorType>;
		using reference              = T&;
		using const_reference        = const T&;
		using pointer                = T*;
		using const_pointer          = const T*;
		using iterator               = typename container_type::iterator;
		using const_iterator         = typename container_type::const_iterator;
		using reverse_iterator       = typename container_type::reverse_iterator;
		using const_reverse_iterator = typename container_type::const_reverse_iterator;
		using size_type              = typename container_type::size_type;
		using difference_type        = typename container_type::difference_type;

	private:
		using IndexArray = Array<size_type>;

		static constexpr size_type npos = etl::numeric_limits<size_type>::max();

		container_type m_values;
		IndexArray m_next;
		IndexArray m_buckets;

		constexpr size_type bucket_for_hash(size_type hash) const { return hash & (m_buckets.size() - 1); }

		template<typename LookupKey>
		constexpr size_type find_index(const LookupKey& key, size_type hash) const
		{
			if (m_buckets.empty())
				return npos;

			Pred equal;
			for (size_type index = m_buckets[bucket_for_hash(hash)]; index != npos; index = m_next[index])
			{
				if (equal(m_values[index], key))
					return index;
			}
			return npos;
		}

		template<typename LookupKey>
		constexpr size_type find_index(const LookupKey& key) const
		{
			return find_index(key, HashType()(key));
		}

		constexpr void rebuild_buckets(size_type bucket_count)
		{
			m_buckets.assign(bucket_count, npos);
			m_next.resize(m_values.size());

			for (size_type index = 0; index < m_values.size(); ++index)
			{
				const size_type bucket = HashType()(m_values[index]) & (bucket_count - 1);
				m_next[index]          = m_buckets[bucket];
				m_buckets[bucket]      = index;
			}
		}

		constexpr void ensure_capacity_for(size_type count)
		{
			if (m_buckets.empty() || count * 8 > m_buckets.size() * 7)
			{
				size_type bucket_count = m_buckets.empty() ? 8 : m_buckets.size() * 2;
				while (count * 8 > bucket_count * 7)
					bucket_count *= 2;
				rebuild_buckets(bucket_count);
			}
		}

		constexpr void erase_at(size_type bucket, size_type previous, size_type index)
		{
			if (previous == npos)
				m_buckets[bucket] = m_next[index];
			else
				m_next[previous] = m_next[index];

			const size_type last = m_values.size() - 1;
			if (index != last)
			{
				const size_type last_bucket = bucket_for_hash(HashType()(m_values[last]));
				size_type last_previous     = npos;
				size_type current           = m_buckets[last_bucket];
				while (current != last)
				{
					last_previous = current;
					current       = m_next[current];
				}

				if (last_previous == npos)
					m_buckets[last_bucket] = index;
				else
					m_next[last_previous] = index;
			}

			m_values.erase_unordered(m_values.begin() + index);
			m_next.erase_unordered(m_next.begin() + index);
		}

	public:
		DenseHashTable() = default;
		constexpr DenseHashTable(const AllocatorType& allocator) noexcept : m_values(allocator) {}

		template<class InputIterator>
		constexpr DenseHashTable(InputIterator first, InputIterator last)
		{
			insert(first, last);
		}

		template<class InputIterator>
		constexpr DenseHashTable(InputIterator first, InputIterator last, const AllocatorType& allocator) : m_values(allocator)
		{
			insert(first, last);
		}

		constexpr DenseHashTable(InitializerList<T> list) { insert(list.begin(), list.end()); }
		constexpr DenseHashTable(InitializerList<T> list, const AllocatorType& allocator) : m_values(allocator)
		{
			insert(list.begin(), list.end());
		}

		constexpr DenseHashTable(const DenseHashTable&)            = default;
		constexpr DenseHashTable(DenseHashTable&&)                 = default;
		constexpr DenseHashTable& operator=(const DenseHashTable&) = default;
		constexpr DenseHashTable& operator=(DenseHashTable&&)      = default;

		constexpr DenseHashTable& operator=(InitializerList<T> list)
		{
			clear();
			insert(list.begin(), list.end());
			return *this;
		}

		constexpr iterator begin() { return m_values.begin(); }
		constexpr const_iterator begin() const { return m_values.cbegin(); }
		constexpr iterator end() { return m_values.end(); }
		constexpr const_iterator end() const { return m_values.cend(); }
		constexpr iterator cbegin() { return begin(); }
		constexpr const_iterator cbegin() const { return begin(); }
		constexpr iterator cend() { return end(); }
		constexpr const_iterator cend() const { return end(); }
		constexpr reverse_iterator rbegin() { return reverse_iterator(end()); }
		constexpr const_reverse_iterator rbegin() const { return const_reverse_iterator(end()); }
		constexpr reverse_iterator rend() { return reverse_iterator(begin()); }
		constexpr const_reverse_iterator rend() const { return const_reverse_iterator(begin()); }
		constexpr reverse_iterator crbegin() { return rbegin(); }
		constexpr const_reverse_iterator crbegin() const { return rbegin(); }
		constexpr reverse_iterator crend() { return rend(); }
		constexpr const_reverse_iterator crend() const { return rend(); }

		constexpr bool empty() const { return m_values.empty(); }
		constexpr size_type size() const { return m_values.size(); }
		constexpr size_type capacity() const { return m_values.capacity(); }
		constexpr size_type max_size() const { return m_values.max_size(); }
		constexpr size_type bucket_count() const { return m_buckets.size(); }
		constexpr void clear()
		{
			m_values.clear();
			m_next.clear();
			m_buckets.clear();
		}

		constexpr void reserve(size_type count)
		{
			m_values.reserve(count);
			m_next.reserve(count);
			if (count != 0 && (m_buckets.empty() || count * 8 > m_buckets.size() * 7))
			{
				size_type bucket_count = 8;
				while (count * 8 > bucket_count * 7)
					bucket_count *= 2;
				rebuild_buckets(bucket_count);
			}
		}

		constexpr void rehash(size_type count)
		{
			if (count == 0 && empty())
			{
				m_buckets.clear();
				return;
			}

			const size_type minimum = (size() * 8 + 6) / 7;
			if (count < minimum)
				count = minimum;

			size_type bucket_count = 8;
			while (bucket_count < count)
				bucket_count *= 2;
			rebuild_buckets(bucket_count);
		}

		template<typename LookupKey>
		    requires requires(const LookupKey& key) {
			    HashType()(key);
			    Pred()(etl::declval<const T&>(), key);
		    }
		constexpr iterator find(const LookupKey& key)
		{
			const size_type index = find_index(key);
			return index == npos ? end() : begin() + index;
		}

		template<typename LookupKey>
		    requires requires(const LookupKey& key) {
			    HashType()(key);
			    Pred()(etl::declval<const T&>(), key);
		    }
		constexpr const_iterator find(const LookupKey& key) const
		{
			const size_type index = find_index(key);
			return index == npos ? end() : begin() + index;
		}

		template<typename LookupKey>
		    requires requires(const LookupKey& key) {
			    HashType()(key);
			    Pred()(etl::declval<const T&>(), key);
		    }
		constexpr bool contains(const LookupKey& key) const
		{
			return find_index(key) != npos;
		}

		template<typename LookupKey>
		    requires requires(const LookupKey& key) {
			    HashType()(key);
			    Pred()(etl::declval<const T&>(), key);
		    }
		constexpr size_type count(const LookupKey& key) const
		{
			return contains(key) ? 1 : 0;
		}

		constexpr Pair<iterator, bool> insert(const T& value)
		{
			const size_type hash     = HashType()(value);
			const size_type existing = find_index(value, hash);
			if (existing != npos)
				return {begin() + existing, false};

			ensure_capacity_for(size() + 1);
			const size_type bucket = bucket_for_hash(hash);
			m_values.push_back(value);
			m_next.push_back(m_buckets[bucket]);
			m_buckets[bucket] = size() - 1;
			return {end() - 1, true};
		}

		constexpr Pair<iterator, bool> insert(T&& value)
		{
			const size_type hash     = HashType()(value);
			const size_type existing = find_index(value, hash);
			if (existing != npos)
				return {begin() + existing, false};

			ensure_capacity_for(size() + 1);
			const size_type bucket = bucket_for_hash(hash);
			m_values.push_back(etl::move(value));
			m_next.push_back(m_buckets[bucket]);
			m_buckets[bucket] = size() - 1;
			return {end() - 1, true};
		}

		template<typename... Args>
		constexpr Pair<iterator, bool> emplace(Args&&... args)
		{
			T value(etl::forward<Args>(args)...);
			return insert(etl::move(value));
		}

		template<class InputIterator>
		constexpr void insert(InputIterator first, InputIterator last)
		{
			for (; first != last; ++first)
				insert(*first);
		}

		template<typename LookupKey>
		    requires requires(const LookupKey& key) {
			    HashType()(key);
			    Pred()(etl::declval<const T&>(), key);
		    }
		constexpr size_type erase(const LookupKey& key)
		{
			if (m_buckets.empty())
				return 0;

			const size_type bucket = bucket_for_hash(HashType()(key));
			Pred equal;
			size_type previous = npos;
			for (size_type index = m_buckets[bucket]; index != npos; previous = index, index = m_next[index])
			{
				if (equal(m_values[index], key))
				{
					erase_at(bucket, previous, index);
					return 1;
				}
			}
			return 0;
		}

		constexpr iterator erase(const_iterator position)
		{
			if (position == end())
				return end();

			const size_type index  = position - begin();
			const size_type bucket = bucket_for_hash(HashType()(*position));
			size_type previous     = npos;
			size_type current      = m_buckets[bucket];
			while (current != index)
			{
				previous = current;
				current  = m_next[current];
			}
			erase_at(bucket, previous, index);
			return index < size() ? begin() + index : end();
		}

		constexpr void swap(DenseHashTable& other)
		{
			m_values.swap(other.m_values);
			m_next.swap(other.m_next);
			m_buckets.swap(other.m_buckets);
		}

		constexpr container_type& container() { return m_values; }
		constexpr const container_type& container() const { return m_values; }
	};
} // namespace Trinex
