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
    using iterator = unrolled_list_iterator;
    // using const_iterator = ;
    using difference_type = std::ptrdiff_t;
    using size_type = size_t;

    class unrolled_list_iterator {
    public:
        using value_type = T;
        using difference_type = std::ptrdiff_t;
        using reference = T&;
        using pointer = T*;
        using iterator_category = std::bidirectional_iterator_tag;

        unrolled_list_iterator(Node* node = nullptr) : node_(node), element_num_(0);
        unrolled_list_iterator(const unrolled_list_iterator&) = default;
        unrolled_list_iterator& operator=(const unrolled_list_iterator&) = default;
        ~unrolled_list_iterator() = default;

        // TODO swappable

        bool operator==(const unrolled_list_iterator& other) {
            return this->node_ = other.node_ && this->element_num_ = other.element_num_;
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

    bool empty();

private:
    // using TAlloc = Allocator;
    // using TAllocTraits = std::allocator_traits<TAlloc>;
    // using NodeAlloc = typename TAllocTraits::template rebind_alloc<Node>;
    // using NodeAllocTraits = std::allocator_traits<NodeAlloc>;

    struct Node {
        Node* next;
        Node* prev;
        size_t num_of_elements;
        value_type* elements;

        explicit Node() 
            : next(nullptr), prev(nullptr), num_of_elements(0), elements(nullptr) {}
    };

    Node* end_;
};