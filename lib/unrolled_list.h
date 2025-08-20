#include <algorithm>
#include <memory>
#include <type_traits>
#include <iterator>

template<typename T, size_t NodeMaxSize = 10, typename Allocator = std::allocator<T>>
class unrolled_list {
static_assert(
    std::is_copy_constructible_v<T>,
    "Type T must be copy constructible"
);

public:
    using value_type = T;
    using reference = T&;
    using const_reference = const T&;
    using allocator_type = Allocator;
    using difference_type = std::ptrdiff_t;
    using size_type = size_t;

    unrolled_list() : end_(nullptr), size_(0), value_allocator_(), node_allocator_() {}

    unrolled_list(const unrolled_list& other)
        : end_(other.end_),
          size_(other.size_),
          value_allocator_(
            value_alloc_traits::select_on_container_copy_construction(
                other.value_allocator_)) {}

    unrolled_list& operator=(const unrolled_list& other) {
        if (value_alloc_traits::propagate_on_container_copy_assignment::value) {
            unrolled_list temp(other);
            this->swap(temp);
        }

        return *this;
    }
    
    ~unrolled_list() {
        Node* current = end_;
        while(current != nullptr) {
            Node* next = current->next;
            clean_node(current);
            current = next;
        }
        end_ = nullptr;
        size_ = 0;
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

        unrolled_list_iterator(Node* node = nullptr) : node_(node), element_num_(0)
        unrolled_list_iterator(const unrolled_list_iterator&) = default;
        unrolled_list_iterator& operator=(const unrolled_list_iterator&) = default;
        ~unrolled_list_iterator() = default;

        // TODO swappable

        bool operator==(const unrolled_list_iterator& other) {
            return this->node_ == other.node_ && this->element_num_ == other.element_num_;
        }

        bool operator!=(const unrolled_list_iterator& other) {
            return !(*this == other);
        }

        reference operator*() {
            return node_->elements[element_num_];
        }

        pointer operator->() {
            return node_;
        }

        // Derefereceable

        // TODO finish?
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

    private:
        Node* node_;
        size_t element_num_;
    };

    using iterator = unrolled_list_iterator<T, T*, T&>;
    using const_iterator = unrolled_list_iterator<T, const T*, const T&>;

    iterator begin() {
        return iterator(end_->next);
    }

    const_iterator begin() const {
        return const_iterator(end_->next);
    }

    iterator end() {
        return iterator(end_);
    }

    const_iterator end() const {
        return const_iterator(end_);
    }

    const_iterator cbegin() const {
        return begin();
    }

    const_iterator cend() const {
        return end();
    }

    bool operator==(const unrolled_list& other) const {
        return std::equal(begin(), end(), other.begin(), other.end());
    }

    bool operator!=(const unrolled_list& other) const {
        return !(*this == other);
    }
    
    void swap(unrolled_list& rhs) {
        if (this == &rhs)
            return;

        if (value_alloc_traits::propagate_on_container_swap::value) {
            std::swap(value_allocator_, rhs.value_allocator_);
            std::swap(node_allocator_, rhs.node_allocator_);
        } else {
            // UB, если разные аллокаторы. Можно кинуть исключение, но это не соответствует стандарту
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

    // TODO more values
    iterator insert(const_iterator pos, value_type value) {
        if (pos.element_num == 0) {
            // Node* temp_node = pos.node->prev;
            // size_t new_index = temp_node->num_of_elements;
            // temp_node->elements  // allocate
        } else {
            if (pos.node_->num_of_elements == NodeMaxSize) {
                Node* before_node = pos.node_;
                Node* after_node = full_node->next;
                Node* new_node = node_alloc_traits::allocate(node_allocator_, 1); // :: because static method
                node_alloc_traits::construct(node_allocator_, new_node);
                before_node->next = new_node;
                new_node->prev = before_node;
                after_node->prev = new_node;
                new_node->next = after_node;
                new_node->elements = value_alloc_traits::allocate(value_allocator_, NodeMaxSize);
                for (size_t i = 0; i < NodeMaxSize / 2; ++i) {
                    value_alloc_traits::construct(value_allocator_, new_node->elements[i], );
                    // move from old and destroy in old
                }
                // value_allocator_.allocate(NodeMaxSize);
            } else {

            }
        }
    }

private:
    using value_alloc_traits = std::allocator_traits<allocator_type>;
    using node_allocator = typename value_alloc_traits::template rebind_alloc<Node>;
    using node_alloc_traits = std::allocator_traits<node_allocator>;
    
    Node* insert_node(Node* prev) {
        Node* next = prev->next;
        Node* new_node = node_alloc_traits::allocate(node_allocator_, 1); // :: because static method
        node_alloc_traits::construct(node_allocator_, new_node);
        prev->next = new_node;
        new_node->prev = prev;
        next->prev = new_node;
        new_node->next = next;
        new_node.elements = value_alloc_traits::allocate(value_allocator_, NodeMaxSize);
    }

    void clean_node(Node* node) {
        for (size_t i = 0; i < node->num_of_elements; ++i) {
            value_alloc_traits::destroy(value_allocator_, node->elements[i]);
        }
        value_alloc_traits::deallocate(value_allocator_, node->elements, NodeMaxSize);
        node_alloc_traits::deallocate(node_allocator_, node, 1);
    }

    Node* end_;
    size_t size_;
    allocator_type value_allocator_;
    node_allocator node_allocator_;
};