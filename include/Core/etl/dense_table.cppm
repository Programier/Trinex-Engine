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
	private:
		struct Node;
		template<typename NodeType>
		class Iterator;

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
		using iterator               = Iterator<Node>;
		using const_iterator         = Iterator<const Node>;
		using reverse_iterator       = etl::reverse_iterator<iterator>;
		using const_reverse_iterator = etl::reverse_iterator<const_iterator>;
		using size_type              = typename container_type::size_type;
		using difference_type        = typename container_type::difference_type;

	private:
		static constexpr size_type npos = etl::numeric_limits<size_type>::max();

		struct Node
		{
			size_type next = npos;
			T value;

			template<typename... Args>
			constexpr Node(size_type next_index, Args&&... args) : next(next_index), value(etl::forward<Args>(args)...)
			{}
		};

		template<typename NodeType>
		class Iterator
		{
			template<typename>
			friend class Iterator;

			NodeType* m_node = nullptr;

			explicit constexpr Iterator(NodeType* node) : m_node(node) {}
			friend class DenseHashTable;

		public:
			using value_type        = T;
			using difference_type   = typename container_type::difference_type;
			using pointer           = decltype(&etl::declval<NodeType&>().value);
			using reference         = decltype((etl::declval<NodeType&>().value));
			using iterator_category = etl::random_access_iterator_tag;

			constexpr Iterator() = default;

			template<typename OtherNode>
			    requires requires(OtherNode* node) { static_cast<NodeType*>(node); }
			constexpr Iterator(const Iterator<OtherNode>& other) : m_node(other.m_node)
			{}

			constexpr reference operator*() const { return m_node->value; }
			constexpr pointer operator->() const { return &m_node->value; }
			constexpr reference operator[](difference_type offset) const { return (*this + offset).operator*(); }
			constexpr Iterator& operator++()
			{
				++m_node;
				return *this;
			}
			constexpr Iterator operator++(int)
			{
				Iterator copy(*this);
				++(*this);
				return copy;
			}
			constexpr Iterator& operator--()
			{
				--m_node;
				return *this;
			}
			constexpr Iterator operator--(int)
			{
				Iterator copy(*this);
				--(*this);
				return copy;
			}
			constexpr Iterator& operator+=(difference_type offset)
			{
				m_node += offset;
				return *this;
			}
			constexpr Iterator& operator-=(difference_type offset)
			{
				m_node -= offset;
				return *this;
			}
			constexpr Iterator operator+(difference_type offset) const
			{
				Iterator copy(*this);
				return copy += offset;
			}
			constexpr Iterator operator-(difference_type offset) const
			{
				Iterator copy(*this);
				return copy -= offset;
			}
			constexpr difference_type operator-(const Iterator& other) const { return m_node - other.m_node; }
			constexpr bool operator==(const Iterator& other) const { return m_node == other.m_node; }
			constexpr auto operator<=>(const Iterator& other) const { return m_node <=> other.m_node; }
		};

		using IndexAllocator        = typename AllocatorType::template rebind<size_type>::other;
		using NodeAllocator         = typename AllocatorType::template rebind<Node>::other;
		using sparse_container_type = Array<size_type, IndexAllocator>;
		using packed_container_type = Array<Node, NodeAllocator>;

		sparse_container_type m_sparse;
		packed_container_type m_packed;
		[[no_unique_address]] HashType m_hash;
		[[no_unique_address]] Pred m_pred;

		constexpr sparse_container_type& buckets() { return m_sparse; }
		constexpr const sparse_container_type& buckets() const { return m_sparse; }
		constexpr packed_container_type& packed() { return m_packed; }
		constexpr const packed_container_type& packed() const { return m_packed; }
		constexpr HashType& hash_function() { return m_hash; }
		constexpr const HashType& hash_function() const { return m_hash; }
		constexpr Pred& key_equal_function() { return m_pred; }
		constexpr const Pred& key_equal_function() const { return m_pred; }

		constexpr size_type bucket_for_hash(size_type hash) const { return hash & (buckets().size() - 1); }

		template<typename LookupKey>
		constexpr size_type find_index(const LookupKey& key, size_type hash) const
		{
			if (buckets().empty())
				return npos;

			for (size_type index = buckets()[bucket_for_hash(hash)]; index != npos; index = packed()[index].next)
			{
				if (key_equal_function()(packed()[index].value, key))
					return index;
			}
			return npos;
		}

		template<typename LookupKey>
		constexpr size_type find_index(const LookupKey& key) const
		{
			return find_index(key, hash_function()(key));
		}

		constexpr void rebuild_buckets(size_type bucket_count)
		{
			buckets().assign(bucket_count, npos);

			for (size_type index = 0; index < packed().size(); ++index)
			{
				const size_type bucket = hash_function()(packed()[index].value) & (bucket_count - 1);
				packed()[index].next   = buckets()[bucket];
				buckets()[bucket]      = index;
			}
		}

		constexpr void ensure_capacity_for(size_type count)
		{
			if (buckets().empty() || count * 8 > buckets().size() * 7)
			{
				size_type bucket_count = buckets().empty() ? 8 : buckets().size() * 2;
				while (count * 8 > bucket_count * 7)
					bucket_count *= 2;
				rebuild_buckets(bucket_count);
			}
		}

		constexpr void erase_at(size_type bucket, size_type previous, size_type index)
		{
			if (previous == npos)
				buckets()[bucket] = packed()[index].next;
			else
				packed()[previous].next = packed()[index].next;

			const size_type last = packed().size() - 1;
			if (index != last)
			{
				const size_type last_bucket = bucket_for_hash(hash_function()(packed()[last].value));
				size_type last_previous     = npos;
				size_type current           = buckets()[last_bucket];
				while (current != last)
				{
					last_previous = current;
					current       = packed()[current].next;
				}

				if (last_previous == npos)
					buckets()[last_bucket] = index;
				else
					packed()[last_previous].next = index;
			}

			packed().erase_unordered(packed().begin() + index);
		}

	public:
		DenseHashTable() = default;
		constexpr DenseHashTable(const AllocatorType& allocator) noexcept
		    : m_sparse(sparse_container_type(IndexAllocator(allocator)), HashType()),
		      m_packed(packed_container_type(NodeAllocator(allocator)), Pred())
		{}

		template<class InputIterator>
		constexpr DenseHashTable(InputIterator first, InputIterator last)
		{
			insert(first, last);
		}

		template<class InputIterator>
		constexpr DenseHashTable(InputIterator first, InputIterator last, const AllocatorType& allocator)
		    : DenseHashTable(allocator)
		{
			insert(first, last);
		}

		constexpr DenseHashTable(InitializerList<T> list) { insert(list.begin(), list.end()); }
		constexpr DenseHashTable(InitializerList<T> list, const AllocatorType& allocator) : DenseHashTable(allocator)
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

		constexpr iterator begin() { return iterator(packed().begin()); }
		constexpr const_iterator begin() const { return const_iterator(packed().cbegin()); }
		constexpr iterator end() { return iterator(packed().end()); }
		constexpr const_iterator end() const { return const_iterator(packed().cend()); }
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

		constexpr bool empty() const { return packed().empty(); }
		constexpr size_type size() const { return packed().size(); }
		constexpr size_type capacity() const { return packed().capacity(); }
		constexpr size_type max_size() const { return packed().max_size(); }
		constexpr size_type bucket_count() const { return buckets().size(); }
		constexpr void clear()
		{
			packed().clear();
			buckets().clear();
		}

		constexpr void reserve(size_type count)
		{
			packed().reserve(count);
			if (count != 0 && (buckets().empty() || count * 8 > buckets().size() * 7))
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
				buckets().clear();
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
			const size_type hash     = hash_function()(value);
			const size_type existing = find_index(value, hash);
			if (existing != npos)
				return {begin() + existing, false};

			ensure_capacity_for(size() + 1);
			const size_type bucket = bucket_for_hash(hash);
			packed().emplace_back(buckets()[bucket], value);
			buckets()[bucket] = size() - 1;
			return {end() - 1, true};
		}

		constexpr Pair<iterator, bool> insert(T&& value)
		{
			const size_type hash     = hash_function()(value);
			const size_type existing = find_index(value, hash);
			if (existing != npos)
				return {begin() + existing, false};

			ensure_capacity_for(size() + 1);
			const size_type bucket = bucket_for_hash(hash);
			packed().emplace_back(buckets()[bucket], etl::move(value));
			buckets()[bucket] = size() - 1;
			return {end() - 1, true};
		}

		template<typename LookupKey, typename... Args>
		    requires requires(const LookupKey& key) {
			    HashType()(key);
			    Pred()(etl::declval<const T&>(), key);
			    T(etl::declval<Args>()...);
		    }
		trinex_force_inline constexpr Pair<iterator, bool> emplace_with_key(const LookupKey& key, Args&&... args)
		{
			const size_type hash     = hash_function()(key);
			const size_type existing = find_index(key, hash);
			if (existing != npos)
				return {begin() + existing, false};

			ensure_capacity_for(size() + 1);
			const size_type bucket = bucket_for_hash(hash);
			packed().emplace_back(buckets()[bucket], etl::forward<Args>(args)...);
			buckets()[bucket] = size() - 1;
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
			if (buckets().empty())
				return 0;

			const size_type bucket = bucket_for_hash(hash_function()(key));
			size_type previous     = npos;
			for (size_type index = buckets()[bucket]; index != npos; previous = index, index = packed()[index].next)
			{
				if (key_equal_function()(packed()[index].value, key))
				{
					erase_at(bucket, previous, index);
					return 1;
				}
			}
			return 0;
		}

		constexpr iterator erase(const_iterator position)
		{
			if (position == cend())
				return end();

			const size_type index  = position - cbegin();
			const size_type bucket = bucket_for_hash(hash_function()(*position));
			size_type previous     = npos;
			size_type current      = buckets()[bucket];
			while (current != index)
			{
				previous = current;
				current  = packed()[current].next;
			}
			erase_at(bucket, previous, index);
			return index < size() ? begin() + index : end();
		}

		constexpr void swap(DenseHashTable& other)
		{
			m_sparse.swap(other.m_sparse);
			m_packed.swap(other.m_packed);
		}
	};
} // namespace Trinex
