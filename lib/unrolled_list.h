#include <algorithm>
#include <memory>
#include <type_traits>
#include <iterator>
#include <cassert>
#include <initializer_list>
#include <utility>

template<typename T, size_t NodeMaxSize = 10, typename Allocator = std::allocator<T>>
class unrolled_list {
    static_assert(std::is_copy_constructible_v<T>, "Type T must be copy constructible");
    static_assert(NodeMaxSize > 0, "NodeMaxSize must be > 0");

public:
    using value_type = T;
    using reference = T&;
    using const_reference = const T&;
    using allocator_type = Allocator;
    using difference_type = std::ptrdiff_t;
    using size_type = size_t;

    unrolled_list()
        : size_(0), value_allocator_(), node_allocator_(value_allocator_) {
        init_empty();
    }

    unrolled_list(const unrolled_list& other)
        : size_(0),
          value_allocator_(
            value_alloc_traits::select_on_container_copy_construction(
                other.value_allocator_)),
            node_allocator_(value_allocator_) {
        init_empty();
        for (auto it = other.cbegin(); it != other.cend(); ++it) {
            push_back(*it);
        }
    }

    unrolled_list& operator=(const unrolled_list& other) {
        if constexpr (value_alloc_traits::propagate_on_container_copy_assignment::value) {
            unrolled_list temp(other);
            swap(temp);
        } else {
            unrolled_list temp(other, value_allocator_);
            swap(temp);
        }

        return *this;
    }
    
    ~unrolled_list() {
       clear();
       destroy_end_();
    }

    unrolled_list(size_type count, const value_type& value)
        : size_(0), value_allocator_(), node_allocator_(value_allocator_) {
        init_empty();
        for (size_type i = 0; i < count; ++i) {
            push_back(value);
        }
    }

    template <typename I>
    unrolled_list(I first, I last) 
        : size_(0), value_allocator_(), node_allocator_(value_allocator_) {
        init_empty();
        for (I i = first; i != last; ++i) {
            push_back(*i);
        }
    }

    unrolled_list(std::initializer_list<value_type> init_list) 
        : size_(0), value_allocator_(), node_allocator_(value_allocator_){
        init_empty();
        for (const auto& value : init_list) {
            push_back(value);
        }
    }

    unrolled_list& operator=(std::initializer_list<value_type> init_list) {
        clear();
        init_empty();
        for (const auto& value : init_list) {
            push_back(value);
        }

        return *this;
    }

    // Перегрузки для аллокатора
    explicit unrolled_list(const Allocator& alloc)
        : size_(0), value_allocator_(alloc), node_allocator_(value_allocator_) {
        init_empty();
    }

    unrolled_list(size_type count, const value_type& value, const Allocator& alloc)
        : size_(0), value_allocator_(alloc), node_allocator_(value_allocator_) {
        init_empty();
        for (size_type i = 0; i < count; ++i) {
            push_back(value);
        }
    }

    template <typename I>
    unrolled_list(I pos_1, I pos_2, const Allocator& alloc)
        : size_(0), value_allocator_(alloc), node_allocator_(value_allocator_) {
        init_empty();
        for (I it = pos_1; it != pos_2; ++it) {
            push_back(*it);
        }
    }

    unrolled_list(std::initializer_list<value_type> init_list, const Allocator& alloc)
        : size_(0), value_allocator_(alloc), node_allocator_(value_allocator_) {
        init_empty();
        for (const auto& value : init_list) push_back(value);
    }

private:
    struct Node {
        Node* next;
        Node* prev;
        size_t num_of_elements; // 4 = 4, not 3
        value_type* elements;

        Node() 
            : next(nullptr), prev(nullptr), num_of_elements(0), elements(nullptr) {}
    };

public:
    template<typename Value, typename Pointer, typename Reference>
    class unrolled_list_iterator {
    public:
        using value_type = Value;
        using difference_type = std::ptrdiff_t;
        using reference = Reference;
        using pointer = Pointer;
        using iterator_category = std::bidirectional_iterator_tag;

        unrolled_list_iterator(Node* node = nullptr, size_type element_num = 0)
            : node_(node), element_num_(element_num) {}
        unrolled_list_iterator(const unrolled_list_iterator&) = default;
        unrolled_list_iterator& operator=(const unrolled_list_iterator&) = default;
        ~unrolled_list_iterator() = default;

        bool operator==(const unrolled_list_iterator& other) const noexcept {
            return this->node_ == other.node_ && this->element_num_ == other.element_num_;
        }

        bool operator!=(const unrolled_list_iterator& other) const noexcept {
            return !(*this == other);
        }

        reference operator*() const {
            return node_->elements[element_num_];
        }

        pointer operator->() const {
            return &node_->elements[element_num_];
        }

        unrolled_list_iterator& operator++() {
            ++element_num_;
            if (element_num_ == node_->num_of_elements) {
                element_num_ = 0;
                node_ = node_->next;
            }
            
            return *this;
        }

        unrolled_list_iterator operator++(int) {
            unrolled_list_iterator temp = *this;
            ++(*this);
            return temp;
        }

        unrolled_list_iterator& operator--() {
            if (element_num_ == 0) {
                node_ = node_->prev;
                element_num_ = node_->num_of_elements - 1;
            } else {
                --element_num_;
            }
            
            return *this;
        }

        unrolled_list_iterator operator--(int) {
            unrolled_list_iterator temp = *this;
            --(*this);
            return temp;
        }

        // Разрешаю каст iterator -> const_iterator
        template<typename Ptr, typename Ref,
                 typename = std::enable_if_t<
                    std::is_same_v<Pointer,   const Value*> &&
                    std::is_same_v<Reference, const Value&> &&
                    std::is_same_v<Ptr, Value*> &&
                    std::is_same_v<Ref, Value&>>>
        unrolled_list_iterator(const unrolled_list_iterator<Value, Ptr, Ref>& other)
            : node_(other.node_), element_num_(other.element_num_) {}

        template<typename, size_t, typename>
        friend class unrolled_list; 

    private:
        template<typename, typename, typename>
        friend class unrolled_list_iterator;

        Node* node_;
        size_type element_num_; // from 0
    };

    using iterator = unrolled_list_iterator<T, T*, T&>;
    using const_iterator = unrolled_list_iterator<T, const T*, const T&>;
    using reverse_iterator = std::reverse_iterator<iterator>;
    using const_reverse_iterator = std::reverse_iterator<const_iterator>;

    iterator begin() noexcept {
        return iterator(end_->next);
    }
    iterator end() noexcept {
        return iterator(end_);
    }

    const_iterator begin() const noexcept {
        return const_iterator(end_->next);
    }
    const_iterator end() const noexcept {
        return const_iterator(end_);
    }

    const_iterator cbegin() const noexcept {
        return const_iterator(end_->next);
    }
    const_iterator cend() const noexcept {
        return const_iterator(end_);
    }

    reverse_iterator rbegin() noexcept {
        return reverse_iterator(end());
    }
    const_reverse_iterator rbegin() const noexcept {
        return const_reverse_iterator(end());
    }
    const_reverse_iterator crbegin() const noexcept {
        return const_reverse_iterator(end());
    }

    reverse_iterator rend() noexcept {
        return reverse_iterator(begin());
    }
    const_reverse_iterator rend() const noexcept {
        return const_reverse_iterator(begin());
    }
    const_reverse_iterator crend() const noexcept { 
        return const_reverse_iterator(begin());
    }

    reference front() {
        assert(!empty());
        return end_->next->elements[0];
    }
    const_reference front() const {
        assert(!empty());
        return end_->next->elements[0];
    }

    reference back() {
        assert(!empty());
        Node* last = end_->prev;
        return last->elements[last->num_of_elements - 1];
    }
    const_reference back() const {
        assert(!empty());
        Node* last = end_->prev;
        return last->elements[last->num_of_elements - 1];
    }

    bool operator==(const unrolled_list& other) const {
        if (size_ != other.size_) {
            return false;
        }

        return std::equal(cbegin(), cend(), other.cbegin());
    }

    bool operator!=(const unrolled_list& other) const {
        return !(*this == other);
    }
    
    void swap(unrolled_list& rhs) {
        if (this == &rhs)
            return;

        if constexpr (!value_alloc_traits::propagate_on_container_swap::value) {
            // UB, если разные аллокаторы. Можно кинуть исключение, но это не соответствует стандарту
            assert(value_allocator_ == rhs.value_allocator_);
        } else {
            std::swap(value_allocator_, rhs.value_allocator_);
            std::swap(node_allocator_, rhs.node_allocator_);
        }

        std::swap(end_, rhs.end_);
        std::swap(size_, rhs.size_);
    }

    friend void swap(unrolled_list& lhs, unrolled_list& rhs) {
        lhs.swap(rhs);
    }

    size_type size() const {
        return size_;
    }

    size_type max_size() const {
        size_type max_node_size = node_alloc_traits::max_size(node_allocator_);
        size_type max_value_size = value_alloc_traits::max_size(value_allocator_);

        return std::min(max_node_size * NodeMaxSize, max_value_size);
    }

    bool empty() const {
        return (size_ == 0);
    }

    void push_back(const value_type& value) {
        Node* current = end_->prev;
        if (current == end_ || current->num_of_elements == NodeMaxSize) {
            current = insert_node(current);
        }

        insert_value(current, current->num_of_elements, value);
        ++size_;
    }

    void push_front(const value_type& value) {
        Node* first = end_->next;
        if (first == end_ || first->num_of_elements == NodeMaxSize) {
            first = insert_node(end_);
        }

        if (first->num_of_elements == 0) {
            insert_value(first, 0, value);
            ++size_;
            return;
        }

        const size_type last = first->num_of_elements - 1;
        insert_value(first, last + 1, first->elements[last]);
        move_elements_right(first->elements, 0, last);
        first->elements[0] = value;
        ++size_;
    }

    iterator insert(const_iterator pos, const value_type& value) {
        Node* node = pos.node_;
        size_type idx = pos.element_num_;
        
        if (node == end_) {
            push_back(value);
            Node* last = end_->prev;
            return iterator(last, last->num_of_elements - 1);
        }

        if (node->num_of_elements == 0) {
            insert_value(node, 0, value);
            ++size_;
            return iterator(node);
        }

        if (node->num_of_elements == NodeMaxSize) {
            Node* new_right = split_full_node(pos.node_);
            size_type left_len = node->num_of_elements;
            if (idx >= left_len) {
                idx -= left_len;
                node = new_right;
            }
        }

        size_type last_index = node->num_of_elements - 1;
        insert_value(node, last_index + 1, node->elements[last_index]);
        move_elements_right(node->elements, idx, last_index);
        node->elements[idx] = value;
        ++size_;

        return iterator(node, idx);
    }

    iterator insert(const_iterator pos, size_type count, const value_type& value) {
        iterator first_insert(end_);
        bool got = false;
        for (size_type i = 0; i < count; ++i) {
            iterator it = insert(pos, value);
            if (!got) {
                first_insert = it;
                got = true;
            }
            pos = const_iterator(it.node_, it.element_num_ + 1);
        }
        return got ? first_insert : iterator(pos.node_, pos.element_num_);
    }

    template<class I>
    iterator insert(const_iterator pos, I first, I last) {
        iterator first_insert(end_, 0);
        bool got = false;
        for (; first != last; ++first) {
            iterator it = insert(pos, *first);
            if (!got) {
                first_insert = it;
                got = true;
            }
            pos = const_iterator(it.node_, it.element_num_ + 1);
        }
        return got ? first_insert : iterator(pos.node_, pos.element_num_);
    }

    iterator insert(const_iterator pos, std::initializer_list<value_type> init_list) {
        return insert(pos, init_list.begin(), init_list.end());
    }
  
    iterator erase(const_iterator pos) noexcept(std::is_nothrow_move_assignable_v<T>) {
        Node* node = pos.node_;
        size_type idx = pos.element_num_;

        size_type last = node->num_of_elements - 1;
        if (idx < last) {
            move_elements_left(node->elements, idx, last);
        }
        destroy_element(node->elements[last]);
        --node->num_of_elements;
        --size_;

        if (node != end_ && node->num_of_elements == 0) {
            Node* next = node->next;
            Node* prev = node->prev;
            prev->next = next; next->prev = prev;
            clean_node(node);

            return (next == end_) ? iterator(end_) : iterator(next);
        }

        if (idx < node->num_of_elements)
            return iterator(node, idx);

        return iterator(node->next);
    }

    iterator erase(const_iterator pos_1, const_iterator pos_2) noexcept(std::is_nothrow_move_assignable_v<T>) {
        const_iterator current = pos_1;
        bool erased = false;
        iterator ret = iterator(end_);
        while (current != pos_2) {
            ret = erase(current);
            current = const_iterator(ret.node_, ret.element_num_);
            erased = true;
        }

        return erased ? ret : iterator(pos_2.node_, pos_2.element_num_);
    }

    void pop_front() noexcept(std::is_nothrow_move_assignable_v<T>) {
        assert(!empty());

        Node* first = end_->next;
        const size_type last = first->num_of_elements - 1;
        if (last > 0) {
            move_elements_left(first->elements, 0, last);
        }
        destroy_element(first->elements[last]);
        --first->num_of_elements;
        --size_;

        if (first->num_of_elements == 0) {
            Node* next = first->next;
            Node* prev = first->prev;
            prev->next = next; next->prev = prev;
            clean_node(first);
        }
    }

    void pop_back() noexcept {
        assert(!empty());

        Node* last = end_->prev;
        const size_type idx = last->num_of_elements - 1;
        destroy_element(last->elements[idx]);
        --last->num_of_elements;
        --size_;

        if (last->num_of_elements == 0) {
            Node* next = last->next;
            Node* prev = last->prev;
            prev->next = next; next->prev = prev;
            clean_node(last);
        }
    }

    allocator_type get_allocator() const noexcept {
        return value_allocator_;
    }

    void clear() noexcept {
        Node* current = end_->next;
        while(current != end_) {
            Node* next = current->next;
            clean_node(current);
            current = next;
        }
        end_->next = end_;
        end_->prev = end_;
        size_ = 0;
    }

private:
    using value_alloc_traits = std::allocator_traits<allocator_type>;
    using node_allocator = typename value_alloc_traits::template rebind_alloc<Node>;
    using node_alloc_traits = std::allocator_traits<node_allocator>;
    
    // Нужно в случае, когда аллокатор не ((скопировать))
    unrolled_list(const unrolled_list& other, const Allocator& allocator)
        : value_allocator_(allocator),
          node_allocator_(value_allocator_) {
        init_empty();
        for (auto it = other.cbegin(); it != other.cend(); ++it) {
            push_back(*it);
        }
    }

    Node* insert_node(Node* prev) {
        Node* next = prev->next;
        Node* new_node = node_alloc_traits::allocate(node_allocator_, 1);
        node_alloc_traits::construct(node_allocator_, new_node);
        new_node->prev = prev;
        new_node->next = next;
        prev->next = new_node;
        next->prev = new_node;
        new_node->num_of_elements = 0;
        new_node->elements = value_alloc_traits::allocate(value_allocator_, NodeMaxSize);

        return new_node;
    }

    void insert_value(Node* node, size_type index, const value_type& value) {
        value_alloc_traits::construct(value_allocator_, node->elements + index, value);
        ++node->num_of_elements;
    }

    void insert_value(Node* node, size_type index, value_type&& value) {
        value_alloc_traits::construct(value_allocator_, node->elements + index, std::move(value));
        ++node->num_of_elements;
    }

    Node* split_full_node(Node* node) {
        Node* new_node = insert_node(node);
        size_type old_count = node->num_of_elements;
        size_type half_of_elements = old_count / 2;

        for (size_type i = half_of_elements; i < old_count; ++i) {
            insert_value(new_node, i - half_of_elements, std::move(node->elements[i]));
            destroy_element(node->elements[i]);
        }
        node->num_of_elements = half_of_elements;

        return new_node;
    }

    void move_elements_right(value_type* elements, size_type left, size_type right) {
        for (size_type i = right + 1; i > left; --i) {
            elements[i] = std::move(elements[i - 1]);
        }
    }

    void move_elements_left(value_type* elements, size_type left, size_type right) {
        for (size_type i = left; i < right; ++i) {
            elements[i] = std::move(elements[i + 1]);
        }
    }

    void destroy_element(value_type& element) {
        value_alloc_traits::destroy(value_allocator_, &element);
    }

    void destroy_end_() noexcept {
        if (!end_)
            return;

        node_alloc_traits::destroy(node_allocator_, end_);
        node_alloc_traits::deallocate(node_allocator_, end_, 1);
        end_ = nullptr;
    }

    void clean_node(Node* node) {
        for (size_t i = 0; i < node->num_of_elements; ++i) {
            destroy_element(node->elements[i]);
        }
        if (node->elements) {
            value_alloc_traits::deallocate(value_allocator_, node->elements, NodeMaxSize);
        }
        node_alloc_traits::deallocate(node_allocator_, node, 1);
    }

    void init_empty() {
        end_ = node_alloc_traits::allocate(node_allocator_, 1);
        node_alloc_traits::construct(node_allocator_, end_);
        end_->next = end_;
        end_->prev = end_;
        end_->num_of_elements = 0;
        end_->elements = nullptr;
    }

    Node* end_;
    size_t size_;
    allocator_type value_allocator_;
    node_allocator node_allocator_;
};