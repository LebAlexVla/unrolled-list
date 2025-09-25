#pragma once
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
        : size_(0),
          value_allocator_(),
          node_allocator_(value_allocator_) {
        init_empty();
    }

    explicit unrolled_list(const Allocator& alloc)
        : size_(0),
          value_allocator_(alloc),
          node_allocator_(value_allocator_) {
        init_empty();
    }

    unrolled_list(const unrolled_list& other)
        : size_(0),
          value_allocator_(value_alloc_traits::select_on_container_copy_construction(other.value_allocator_)),
          node_allocator_(value_allocator_) {
        init_empty();
        try {
            for (auto it = other.cbegin(); it != other.cend(); ++it) {
                append_copy_(*it);
            }
        } catch (...) {
            clear();
            throw;
        }
    }

    unrolled_list(unrolled_list&& other) noexcept(std::allocator_traits<Allocator>::is_always_equal::value)
        : size_(0),
          value_allocator_(std::move(other.value_allocator_)),
          node_allocator_(value_allocator_) {
        init_empty();
        take_from_other(std::move(other));
    }

    unrolled_list(unrolled_list&& other, const Allocator& alloc)
        : size_(0),
          value_allocator_(alloc),
          node_allocator_(value_allocator_) {
        init_empty();
        try {
            for (auto it = other.cbegin(); it != other.cend(); ++it) {
                append_copy_(*it);
            }
        } catch (...) {
            clear();
            throw;
        }
    }

    unrolled_list& operator=(const unrolled_list& other) {
        if (this == &other) {
            return *this;
        }
        if constexpr (value_alloc_traits::propagate_on_container_copy_assignment::value) {
            unrolled_list tmp(other);
            swap(tmp);
        } else {
            unrolled_list tmp(other, value_allocator_);
            swap(tmp);
        }
        return *this;
    }

    unrolled_list& operator=(unrolled_list&& other) noexcept(std::allocator_traits<Allocator>::is_always_equal::value) {
        if (this == &other) {
            return *this;
        }
        clear();
        value_allocator_ = std::move(other.value_allocator_);
        node_allocator_ = node_allocator(value_allocator_);
        take_from_other(std::move(other));
        return *this;
    }

    ~unrolled_list() {
        clear();
    }

    unrolled_list(size_type count, const value_type& value)
        : size_(0),
          value_allocator_(),
          node_allocator_(value_allocator_) {
        init_empty();
        try {
            for (size_type i = 0; i < count; ++i) {
                append_copy_(value);
            }
        } catch (...) {
            clear();
            throw;
        }
    }

    unrolled_list(size_type count, const value_type& value, const Allocator& alloc)
        : size_(0),
          value_allocator_(alloc),
          node_allocator_(value_allocator_) {
        init_empty();
        try {
            for (size_type i = 0; i < count; ++i) {
                append_copy_(value);
            }
        } catch (...) {
            clear();
            throw;
        }
    }

    template <typename I>
    unrolled_list(I first, I last)
        : size_(0),
          value_allocator_(),
          node_allocator_(value_allocator_) {
        init_empty();
        try {
            for (I it = first; it != last; ++it) {
                append_copy_(*it);
            }
        } catch (...) {
            clear();
            throw;
        }
    }

    template <typename I>
    unrolled_list(I first, I last, const Allocator& alloc)
        : size_(0),
          value_allocator_(alloc),
          node_allocator_(value_allocator_) {
        init_empty();
        try {
            for (I it = first; it != last; ++it) {
                append_copy_(*it);
            }
        } catch (...) {
            clear();
            throw;
        }
    }

    unrolled_list(std::initializer_list<value_type> init_list)
        : size_(0),
          value_allocator_(),
          node_allocator_(value_allocator_) {
        init_empty();
        try {
            for (const auto& v : init_list) {
                append_copy_(v);
            }
        } catch (...) {
            clear();
            throw;
        }
    }

    unrolled_list(std::initializer_list<value_type> init_list, const Allocator& alloc)
        : size_(0),
          value_allocator_(alloc),
          node_allocator_(value_allocator_) {
        init_empty();
        try {
            for (const auto& v : init_list) {
                append_copy_(v);
            }
        } catch (...) {
            clear();
            throw;
        }
    }

    unrolled_list& operator=(std::initializer_list<value_type> init_list) {
        clear();
        try {
            for (const auto& v : init_list) {
                append_copy_(v);
            }
        } catch (...) {
            clear();
            throw;
        }
        return *this;
    }

private:
    struct Node {
        Node* next;
        Node* prev;
        size_t num_of_elements;

        union Slot {
            unsigned char dummy;
            T value;
            Slot() : dummy() {}
            ~Slot() {}
        };

        Slot data[NodeMaxSize];

        Node() : next(nullptr), prev(nullptr), num_of_elements(0) {}
    };

    T* ptr_at(Node* node, size_type index) {
        return std::addressof(node->data[index].value);
    }

    const T* ptr_at(const Node* node, size_type index) const {
        return std::addressof(node->data[index].value);
    }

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

        unrolled_list_iterator(const Node* node, size_type element_num = 0)
            : node_(const_cast<Node*>(node)), element_num_(element_num) {}

        unrolled_list_iterator(const unrolled_list_iterator&) = default;
        unrolled_list_iterator& operator=(const unrolled_list_iterator&) = default;
        ~unrolled_list_iterator() = default;

        bool operator==(const unrolled_list_iterator& other) const noexcept {
            return node_ == other.node_ && element_num_ == other.element_num_;
        }

        bool operator!=(const unrolled_list_iterator& other) const noexcept {
            return !(*this == other);
        }

        reference operator*() const {
            return node_->data[element_num_].value;
        }

        pointer operator->() const {
            return std::addressof(node_->data[element_num_].value);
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
            auto tmp = *this;
            ++(*this);
            return tmp;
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
            auto tmp = *this;
            --(*this);
            return tmp;
        }

        template<typename Ptr, typename Ref,
                 typename = std::enable_if_t<
                     std::is_same_v<Pointer, const Value*> &&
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
        size_type element_num_;
    };

    using iterator = unrolled_list_iterator<T, T*, T&>;
    using const_iterator = unrolled_list_iterator<T, const T*, const T&>;
    using reverse_iterator = std::reverse_iterator<iterator>;
    using const_reverse_iterator = std::reverse_iterator<const_iterator>;

    iterator begin() noexcept {
        return iterator(end_.next);
    }

    iterator end() noexcept {
        return iterator(&end_);
    }

    const_iterator begin() const noexcept {
        return const_iterator(end_.next);
    }

    const_iterator end() const noexcept {
        return const_iterator(&end_);
    }

    const_iterator cbegin() const noexcept {
        return const_iterator(end_.next);
    }

    const_iterator cend() const noexcept {
        return const_iterator(&end_);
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
        return *ptr_at(end_.next, 0);
    }

    const_reference front() const {
        assert(!empty());
        return *ptr_at(end_.next, 0);
    }

    reference back() {
        assert(!empty());
        Node* last = end_.prev;
        return *ptr_at(last, last->num_of_elements - 1);
    }

    const_reference back() const {
        assert(!empty());
        Node* last = end_.prev;
        return *ptr_at(last, last->num_of_elements - 1);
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
        if (this == &rhs) {
            return;
        }
        if constexpr (!value_alloc_traits::propagate_on_container_swap::value) {
            assert(value_allocator_ == rhs.value_allocator_);
        } else {
            std::swap(value_allocator_, rhs.value_allocator_);
            std::swap(node_allocator_, rhs.node_allocator_);
        }
        std::swap(size_, rhs.size_);
        swap_rings(rhs);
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
        return size_ == 0;
    }

    void push_back(const value_type& value) {
        Node* tail = end_.prev;
        if (tail == &end_ || tail->num_of_elements == NodeMaxSize) {
            Node* new_node = allocate_node_();
            try {
                construct_at(new_node, 0, value);
            } catch (...) {
                clean_node(new_node);
                throw;
            }
            new_node->num_of_elements = 1;
            link_between_(tail, tail->next, new_node);
            ++size_;
            return;
        }
        construct_at(tail, tail->num_of_elements, value);
        ++tail->num_of_elements;
        ++size_;
    }

    void push_front(const value_type& value) {
        Node* head = end_.next;
        if (head == &end_ || head->num_of_elements == NodeMaxSize) {
            Node* new_node = allocate_node_();
            try {
                construct_at(new_node, 0, value);
            } catch (...) {
                clean_node(new_node);
                throw;
            }
            new_node->num_of_elements = 1;
            link_between_(&end_, end_.next, new_node);
            ++size_;
            return;
        }
        size_type last = head->num_of_elements - 1;
        construct_at(head, last + 1, std::move(*ptr_at(head, last)));
        for (size_type i = last; i > 0; --i) {
            *ptr_at(head, i) = std::move(*ptr_at(head, i - 1));
        }
        *ptr_at(head, 0) = value;
        ++head->num_of_elements;
        ++size_;
    }

    iterator insert(const_iterator pos, const value_type& value) {
        Node* node = pos.node_;
        size_type idx = pos.element_num_;
        if (node == &end_) {
            push_back(value);
            Node* last = end_.prev;
            return iterator(last, last->num_of_elements - 1);
        }
        if (node->num_of_elements == 0) {
            construct_at(node, 0, value);
            ++node->num_of_elements;
            ++size_;
            return iterator(node, 0);
        }
        if (node->num_of_elements == NodeMaxSize) {
            Node* right = split_full_node_(node);
            size_type left_len = node->num_of_elements;
            if (idx >= left_len) {
                idx -= left_len;
                node = right;
            }
        }
        size_type last_index = node->num_of_elements - 1;
        construct_at(node, last_index + 1, std::move(*ptr_at(node, last_index)));
        for (size_type i = last_index; i > idx; --i) {
            *ptr_at(node, i) = std::move(*ptr_at(node, i - 1));
        }
        *ptr_at(node, idx) = value;
        ++node->num_of_elements;
        ++size_;
        return iterator(node, idx);
    }

    iterator insert(const_iterator pos, size_type count, const value_type& value) {
        iterator first_insert(&end_);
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
        iterator first_insert(&end_, 0);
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
            for (size_type i = idx; i < last; ++i) {
                *ptr_at(node, i) = std::move(*ptr_at(node, i + 1));
            }
        }
        destroy_at(node, last);
        --node->num_of_elements;
        --size_;
        if (node != &end_ && node->num_of_elements == 0) {
            Node* next = node->next;
            Node* prev = node->prev;
            prev->next = next;
            next->prev = prev;
            clean_node(node);
            return (next == &end_) ? iterator(&end_) : iterator(next);
        }
        if (idx < node->num_of_elements) {
            return iterator(node, idx);
        }
        return iterator(node->next);
    }

    iterator erase(const_iterator pos_1, const_iterator pos_2) noexcept(std::is_nothrow_move_assignable_v<T>) {
        const_iterator current = pos_1;
        bool erased = false;
        iterator ret(&end_);
        while (current != pos_2) {
            ret = erase(current);
            current = const_iterator(ret.node_, ret.element_num_);
            erased = true;
        }
        return erased ? ret : iterator(pos_2.node_, pos_2.element_num_);
    }

    void pop_front() noexcept(std::is_nothrow_move_assignable_v<T>) {
        assert(!empty());
        Node* first = end_.next;
        size_type last = first->num_of_elements - 1;
        if (last > 0) {
            for (size_type i = 0; i < last; ++i) {
                *ptr_at(first, i) = std::move(*ptr_at(first, i + 1));
            }
        }
        destroy_at(first, last);
        --first->num_of_elements;
        --size_;
        if (first->num_of_elements == 0) {
            Node* next = first->next;
            Node* prev = first->prev;
            prev->next = next;
            next->prev = prev;
            clean_node(first);
        }
    }

    void pop_back() noexcept {
        assert(!empty());
        Node* last = end_.prev;
        size_type idx = last->num_of_elements - 1;
        destroy_at(last, idx);
        --last->num_of_elements;
        --size_;
        if (last->num_of_elements == 0) {
            Node* next = last->next;
            Node* prev = last->prev;
            prev->next = next;
            next->prev = prev;
            clean_node(last);
        }
    }

    allocator_type get_allocator() const noexcept {
        return value_allocator_;
    }

    void clear() noexcept {
        Node* current = end_.next;
        while (current != &end_) {
            Node* next = current->next;
            clean_node(current);
            current = next;
        }
        end_.next = &end_;
        end_.prev = &end_;
        size_ = 0;
    }

private:
    using value_alloc_traits = std::allocator_traits<allocator_type>;
    using node_allocator = typename value_alloc_traits::template rebind_alloc<Node>;
    using node_alloc_traits = std::allocator_traits<node_allocator>;

    void init_empty() {
        end_.next = &end_;
        end_.prev = &end_;
        end_.num_of_elements = 0;
    }

    void take_from_other(unrolled_list&& other) {
        if (other.size_ == 0) {
            return;
        }
        end_.next = other.end_.next;
        end_.prev = other.end_.prev;
        end_.next->prev = &end_;
        end_.prev->next = &end_;
        size_ = other.size_;
        other.end_.next = &other.end_;
        other.end_.prev = &other.end_;
        other.size_ = 0;
    }

    void swap_rings(unrolled_list& rhs) {
        if (end_.next == &end_ && rhs.end_.next == &rhs.end_) {
            return;
        }
        if (end_.next == &end_) {
            end_.next = rhs.end_.next;
            end_.prev = rhs.end_.prev;
            end_.next->prev = &end_;
            end_.prev->next = &end_;
            rhs.end_.next = &rhs.end_;
            rhs.end_.prev = &rhs.end_;
            return;
        }
        if (rhs.end_.next == &rhs.end_) {
            rhs.end_.next = end_.next;
            rhs.end_.prev = end_.prev;
            rhs.end_.next->prev = &rhs.end_;
            rhs.end_.prev->next = &rhs.end_;
            end_.next = &end_;
            end_.prev = &end_;
            return;
        }
        std::swap(end_.next, rhs.end_.next);
        std::swap(end_.prev, rhs.end_.prev);
        end_.next->prev = &end_;
        end_.prev->next = &end_;
        rhs.end_.next->prev = &rhs.end_;
        rhs.end_.prev->next = &rhs.end_;
    }

    void link_between_(Node* prev, Node* next, Node* node) noexcept {
        node->prev = prev;
        node->next = next;
        prev->next = node;
        next->prev = node;
    }

    Node* allocate_node_() {
        Node* n = node_alloc_traits::allocate(node_allocator_, 1);
        node_alloc_traits::construct(node_allocator_, n);
        return n;
    }

    void construct_at(Node* node, size_type index, const value_type& value) {
        ::new (std::addressof(*ptr_at(node, index))) T(value);
    }

    void construct_at(Node* node, size_type index, value_type&& value) {
        ::new (std::addressof(*ptr_at(node, index))) T(std::move(value));
    }

    void destroy_at(Node* node, size_type index) {
        ptr_at(node, index)->~T();
    }

    void clean_node(Node* node) {
        for (size_t i = 0; i < node->num_of_elements; ++i) {
            destroy_at(node, i);
        }
        node_alloc_traits::destroy(node_allocator_, node);
        node_alloc_traits::deallocate(node_allocator_, node, 1);
    }

    Node* split_full_node_(Node* node) {
        const size_type old_count = node->num_of_elements;
        const size_type half = old_count / 2;

        Node* right = allocate_node_();
        size_type constructed = 0;
        try {
            for (size_type i = half; i < old_count; ++i, ++constructed) {
                construct_at(right, constructed, *ptr_at(node, i));
            }
        } catch (...) {
            right->num_of_elements = constructed;
            clean_node(right);
            throw;
        }
        right->num_of_elements = old_count - half;

        link_between_(node, node->next, right);

        for (size_type i = half; i < old_count; ++i) {
            destroy_at(node, i);
        }
        node->num_of_elements = half;
        return right;
    }

    void append_copy_(const value_type& value) {
        push_back(value);
    }

    Node end_;
    size_t size_;
    allocator_type value_allocator_;
    node_allocator node_allocator_;
};