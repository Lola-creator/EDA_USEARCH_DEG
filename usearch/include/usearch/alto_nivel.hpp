
    public:
        using distance_t = distance_at;
        using vector_key_t = key_at;
        using key_t = vector_key_t;
        using compressed_slot_t = compressed_slot_at;
        using dynamic_allocator_t = dynamic_allocator_at;
        using tape_allocator_t = tape_allocator_at;
        static_assert(sizeof(vector_key_t) >= sizeof(compressed_slot_t), "Having tiny keys doesn't make sense.");
        static_assert(std::is_signed<distance_t>::value, "Distance must be a signed type, as we use the unary minus.");

        using member_cref_t = member_cref_gt<vector_key_t>;
        using member_ref_t = member_ref_gt<vector_key_t>;

        template <typename ref_at, typename index_at> class member_iterator_gt {
            using ref_t = ref_at;
            using index_t = index_at;

            friend class index_gt;
            member_iterator_gt() noexcept {}
            member_iterator_gt(index_t* index, compressed_slot_t slot) noexcept : index_(index), slot_(slot) {}

            template <int> ref_t call_key(std::true_type) const noexcept {
                return ref_t{index_->node_at_(slot_).ckey(), slot_};
            }
            template <int> ref_t call_key(std::false_type) const noexcept {
                return ref_t{index_->node_at_(slot_).key(), slot_};
            }

            index_t* index_{};
            compressed_slot_t slot_{};

        public:
            using iterator_category = std::random_access_iterator_tag;
            using value_type = ref_t;
            using difference_type = std::ptrdiff_t;
            using pointer = void;
            using reference = ref_t;

            reference operator*() const noexcept { return call_key<0>(std::is_const<index_t>()); }
            vector_key_t key() const noexcept { return index_->node_at_(slot_).ckey(); }

            friend inline compressed_slot_t get_slot(member_iterator_gt const& it) noexcept { return it.slot_; }
            friend inline vector_key_t get_key(member_iterator_gt const& it) noexcept { return it.key(); }

            // clang-format off
            member_iterator_gt operator++(int) noexcept { member_iterator_gt old(index_, slot_); ++(*this); return old; }
            member_iterator_gt operator--(int) noexcept { member_iterator_gt old(index_, slot_); --(*this); return old; }
            member_iterator_gt operator+(difference_type d) noexcept { return member_iterator_gt(index_, static_cast<compressed_slot_t>(static_cast<std::size_t>(slot_) + d)); }
            member_iterator_gt operator-(difference_type d) noexcept { return member_iterator_gt(index_, static_cast<compressed_slot_t>(static_cast<std::size_t>(slot_) - d)); }
            member_iterator_gt& operator++() noexcept { slot_ = static_cast<compressed_slot_t>(static_cast<std::size_t>(slot_) + 1); return *this; }
            member_iterator_gt& operator--() noexcept { slot_ = static_cast<compressed_slot_t>(static_cast<std::size_t>(slot_) - 1); return *this; }
            member_iterator_gt& operator+=(difference_type d) noexcept { slot_ = static_cast<compressed_slot_t>(static_cast<std::size_t>(slot_) + d); return *this; }
            member_iterator_gt& operator-=(difference_type d) noexcept { slot_ = static_cast<compressed_slot_t>(static_cast<std::size_t>(slot_) - d); return *this; }
            bool operator==(member_iterator_gt const& other) const noexcept { return index_ == other.index_ && slot_ == other.slot_; }
            bool operator!=(member_iterator_gt const& other) const noexcept { return index_ != other.index_ || slot_ != other.slot_; }
            // clang-format on
        };

        using member_iterator_t = member_iterator_gt<member_ref_t, index_gt>;
        using member_citerator_t = member_iterator_gt<member_cref_t, index_gt const>;

        // STL compatibility:
        using value_type = vector_key_t;
        using allocator_type = dynamic_allocator_t;
        using size_type = std::size_t;
        using difference_type = std::ptrdiff_t;
        using reference = member_ref_t;
        using const_reference = member_cref_t;
        using pointer = void;
        using const_pointer = void;
        using iterator = member_iterator_t;
        using const_iterator = member_citerator_t;
        using reverse_iterator = std::reverse_iterator<member_iterator_t>;
        using reverse_const_iterator = std::reverse_iterator<member_citerator_t>;

        using dynamic_allocator_traits_t = std::allocator_traits<dynamic_allocator_t>;
        using byte_t = typename dynamic_allocator_t::value_type;
        static_assert(           //
            sizeof(byte_t) == 1, //
            "Primary allocator must allocate separate addressable bytes");

        using tape_allocator_traits_t = std::allocator_traits<tape_allocator_t>;
        static_assert(                                                 //
            sizeof(typename tape_allocator_traits_t::value_type) == 1, //
            "Tape allocator must allocate separate addressable bytes");

    private:
        /**
         *  @brief  Integer for the number of node neighbors at a specific level of the
         *          multi-level graph. It's selected to be `std::uint32_t` to improve the
         *          alignment in most common cases.
         */
        using neighbors_count_t = std::uint32_t;
        using level_t = std::int16_t;

        /**
         *  @brief  How many bytes of memory are needed to form the "head" of the node.
         */
        static constexpr std::size_t node_head_bytes_() { return sizeof(vector_key_t) + sizeof(level_t); }

        using nodes_mutexes_t = striped_locks_gt<dynamic_allocator_t>;

        using visits_hash_set_t = growing_hash_set_gt<compressed_slot_t, hash_gt<compressed_slot_t>, dynamic_allocator_t>;

        struct precomputed_constants_t {
            double inverse_log_connectivity{};
            std::size_t neighbors_bytes{};
            std::size_t neighbors_base_bytes{};
        };
        /// @brief A space-efficient internal data-structure used in graph traversal queues.
        struct candidate_t {
            distance_t distance;
            compressed_slot_t slot;
            inline bool operator<(candidate_t other) const noexcept { return distance < other.distance; }
        };

        using candidates_view_t = span_gt<candidate_t const>;
        using candidates_allocator_t = typename dynamic_allocator_traits_t::template rebind_alloc<candidate_t>;
        using top_candidates_t = sorted_buffer_gt<candidate_t, std::less<candidate_t>, candidates_allocator_t>;
        using next_candidates_t = max_heap_gt<candidate_t, std::less<candidate_t>, candidates_allocator_t>;

        /**
         *  @brief  A loosely-structured handle for every node. One such node is created for every member.
         *          To minimize memory usage and maximize the number of entries per cache-line, it only
         *          stores to pointers. The internal tape starts with a `vector_key_t` @b key, then
         *          a `level_t` for the number of graph @b levels in which this member appears,
         *          then the { `neighbors_count_t`, `compressed_slot_t`, `compressed_slot_t` ... } sequences
         *          for @b each-level.
         */
        class node_t {
            byte_t* tape_{};

        public:
            explicit node_t(byte_t* tape) noexcept : tape_(tape) {}
            byte_t* tape() const noexcept { return tape_; }
            byte_t* neighbors_tape() const noexcept { return tape_ + node_head_bytes_(); }
            explicit operator bool() const noexcept { return tape_; }

            node_t() = default;
            node_t(node_t const&) = default;
            node_t& operator=(node_t const&) = default;

            misaligned_ref_gt<vector_key_t const> ckey() const noexcept { return {tape_}; }
            misaligned_ref_gt<vector_key_t const> ckey() noexcept { return {tape_}; }
            misaligned_ref_gt<vector_key_t const> key() const noexcept { return {tape_}; }
            misaligned_ref_gt<vector_key_t> key() noexcept { return {tape_}; }
            misaligned_ref_gt<level_t> level() noexcept { return {tape_ + sizeof(vector_key_t)}; }

            void key(vector_key_t v) noexcept { return misaligned_store<vector_key_t>(tape_, v); }
            void level(level_t v) noexcept { return misaligned_store<level_t>(tape_ + sizeof(vector_key_t), v); }
        };

        static_assert(std::is_trivially_copy_constructible<node_t>::value, "Nodes must be light!");
        static_assert(std::is_trivially_destructible<node_t>::value, "Nodes must be light!");

        /**
         *  @brief  A slice of the node's tape, containing a the list of neighbors
         *          for a node in a single graph level. It's pre-allocated to fit
         *          as many neighbors "slots", as may be needed at the target level,
         *          and starts with a single integer `neighbors_count_t` counter.
         */
        class neighbors_ref_t {
            byte_t* tape_;

            static constexpr std::size_t shift(std::size_t i = 0) noexcept {
                return sizeof(neighbors_count_t) + sizeof(compressed_slot_t) * i;
            }

        public:
            using iterator = misaligned_ptr_gt<compressed_slot_t>;
            using const_iterator = misaligned_ptr_gt<compressed_slot_t const>;
            using value_type = compressed_slot_t;

            neighbors_ref_t(byte_t* tape) noexcept : tape_(tape) {}
            misaligned_ptr_gt<compressed_slot_t> begin() noexcept { return tape_ + 
        /**
         *  @brief  A loosely-structured handle for every node. One such node is created for every member.
         *          To minimize memory usage and maximize the number of entries per cache-line, it only
         *          stores to pointers. The internal tape starts with a `vector_key_t` @b key, then
         *          a `level_t` for the number of graph @b levels in which this member appears,
         *          then the { `neighbors_count_t`, `compressed_slot_t`, `compressed_slot_t` ... } sequences
         *          for @b each-level.
         */
        class node_t {
            byte_t* tape_{};

        public:
            explicit node_t(byte_t* tape) noexcept : tape_(tape) {}
            byte_t* tape() const noexcept { return tape_; }
            byte_t* neighbors_tape() const noexcept { return tape_ + node_head_bytes_(); }
            explicit operator bool() const noexcept { return tape_; }

            node_t() = default;
            node_t(node_t const&) = default;
            node_t& operator=(node_t const&) = default;

            misaligned_ref_gt<vector_key_t const> ckey() const noexcept { return {tape_}; }
            misaligned_ref_gt<vector_key_t const> ckey() noexcept { return {tape_}; }
            misaligned_ref_gt<vector_key_t const> key() const noexcept { return {tape_}; }
            misaligned_ref_gt<vector_key_t> key() noexcept { return {tape_}; }
            misaligned_ref_gt<level_t> level() noexcept { return {tape_ + sizeof(vector_key_t)}; }

            void key(vector_key_t v) noexcept { return misaligned_store<vector_key_t>(tape_, v); }
            void level(level_t v) noexcept { return misaligned_store<level_t>(tape_ + sizeof(vector_key_t), v); }
        };(); }
            misaligned_ptr_gt<compressed_slot_t> end() noexcept { return begin() + size(); }
            misaligned_ptr_gt<compressed_slot_t const> begin() const noexcept { return tape_ + shift(); }
            misaligned_ptr_gt<compressed_slot_t const> end() const noexcept { return begin() + size(); }
            misaligned_ptr_gt<compressed_slot_t const> cbegin() noexcept { return tape_ + shift(); }
            misaligned_ptr_gt<compressed_slot_t const> cend() noexcept { return cbegin() + size(); }
            compressed_slot_t operator[](std::size_t i) const noexcept {
                return misaligned_load<compressed_slot_t>(tape_ + shift(i));
            }
            std::size_t size() const noexcept { return misaligned_load<neighbors_count_t>(tape_); }
            void clear() noexcept {
                neighbors_count_t n = misaligned_load<neighbors_count_t>(tape_);
                std::memset(tape_, 0, shift(n));
                misaligned_store<neighbors_count_t>(tape_, 0);
            }
            void push_back(compressed_slot_t slot) noexcept {
                neighbors_count_t n = misaligned_load<neighbors_count_t>(tape_);
                misaligned_store<compressed_slot_t>(tape_ + shift(n), slot);
                misaligned_store<neighbors_count_t>(tape_, n + 1);
            }
            template <typename allow_slot_at> std::size_t erase_if(allow_slot_at&& allow_slot) noexcept {
                std::size_t old_count = misaligned_load<neighbors_count_t>(tape_);
                std::size_t removed_count = 0;
                for (std::size_t i = 0; i < old_count; ++i) {
                    compressed_slot_t slot = misaligned_load<compressed_slot_t>(tape_ + shift(i));
                    if (allow_slot(slot)) {
                        removed_count++;
                    } else {
                        misaligned_store<compressed_slot_t>(tape_ + shift(i - removed_count), slot);
                    }
                }
                misaligned_store<neighbors_count_t>(tape_, static_cast<neighbors_count_t>(old_count - removed_count));
                return removed_count;
            }
        };

        /**
         *  @brief  A package of all kinds of temporary data-structures, that the threads
         *          would reuse to process requests. Similar to having all of those as
         *          separate `thread_local` global variables.
         */
        struct usearch_align_m context_t {
            top_candidates_t top_candidates{};
            top_candidates_t top_for_refine{};
            next_candidates_t next_candidates{};
            visits_hash_set_t visits{};
            std::default_random_engine level_generator{};
            std::size_t iteration_cycles{};
            std::size_t computed_distances{};
            std::size_t computed_distances_in_refines{};
            std::size_t computed_distances_in_reverse_refines{};

            /// @brief Heterogeneous distance calculation.
            template <typename value_at, typename metric_at, typename entry_at> //
            inline distance_t measure(value_at const& first, entry_at const& second, metric_at&& metric) noexcept {
                static_assert( //
                    std::is_same<entry_at, member_cref_t>::value || std::is_same<entry_at, member_citerator_t>::value,
                    "Unexpected type");

                computed_distances++;
                return metric(first, second);
            }

            /// @brief Homogeneous distance calculation.
            template <typename metric_at, typename entry_at> //
            inline distance_t measure(entry_at const& first, entry_at const& second, metric_at&& metric) noexcept {
                static_assert( //
                    std::is_same<entry_at, member_cref_t>::value || std::is_same<entry_at, member_citerator_t>::value,
                    "Unexpected type");

                computed_distances++;
                return metric(first, second);
            }

            /// @brief Heterogeneous batch distance calculation.
            template <typename value_at, typename metric_at, typename entries_at, typename candidate_allowed_at,
                    typename transform_at,
                    typename callback_at> //
            inline void measure_batch(value_at const& first, entries_at const& second_entries, metric_at&& metric,
                                    candidate_allowed_at&& candidate_allowed, transform_at&& transform,
                                    callback_at&& callback) noexcept {

                using entry_t = typename std::remove_reference<decltype(second_entries[0])>::type;
                metric.batch(first, second_entries, candidate_allowed, transform,
                            [&](entry_t const& entry, distance_t distance) {
                                callback(entry, distance);
                                computed_distances++;
                            });
            }
        };

        /// @brief  Number of "slots" available for `node_t` objects. Equals to @b `limits_.members`.
        mutable std::atomic<std::size_t> nodes_capacity_{};

        /// @brief  Number of "slots" already storing non-null nodes.
        mutable std::atomic<std::size_t> nodes_count_{};

        index_config_t config_{};
        index_limits_t limits_{};

        mutable dynamic_allocator_t dynamic_allocator_{};
        tape_allocator_t tape_allocator_{};

        precomputed_constants_t pre_{};
        memory_mapped_file_t viewed_file_{};

        /// @brief  Controls access to `max_level_` and `entry_slot_`.
        ///         If any thread is updating those values, no other threads can `add()` or `search()`.
        std::mutex global_mutex_{};

        /// @brief  The level of the top-most graph in the index. Grows as the logarithm of size, starts from zero.
        level_t max_level_{};

        /// @brief  The slot in which the only node of the top-level graph is stored.
        std::size_t entry_slot_{};

        using nodes_allocator_t = typename dynamic_allocator_traits_t::template rebind_alloc<node_t>;

        /// @brief  C-style array of `node_t` smart-pointers. Use `compressed_slot_t` for indexing.
        buffer_gt<node_t, nodes_allocator_t> nodes_{};

        /// @brief  Mutex, that limits concurrent access to `nodes_`.
        mutable nodes_mutexes_t nodes_mutexes_{};

        using contexts_allocator_t = typename dynamic_allocator_traits_t::template rebind_alloc<context_t>;

        /// @brief  Array of thread-specific buffers for temporary data.
        mutable buffer_gt<context_t, contexts_allocator_t> contexts_{};

        context_t* context_or_null_(std::size_t thread) noexcept {
            return thread < contexts_.size() ? contexts_.data() + thread : nullptr;
        }

        context_t const* context_or_null_(std::size_t thread) const noexcept {
            return thread < contexts_.size() ? contexts_.data() + thread : nullptr;
        }

    