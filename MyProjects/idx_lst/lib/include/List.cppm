module;

#include <concepts>
#include <cstddef>
#include <iostream>
#include <iterator>
#include <limits>
#include <memory>
#include <stdexcept>
#include <type_traits>
#include <utility>

export module list;

export template<typename T>
class List {
public:
    using value_type = T;

    template<bool IsConst>
    class BasicIterator {
        using NodePointer = std::conditional_t<IsConst, const List *, List *>;
        NodePointer node_ = nullptr;
        NodePointer owner_ = nullptr;

        BasicIterator(NodePointer node, NodePointer owner)
            : node_(node), owner_(owner) {}

        friend class List;
        template<bool> friend class BasicIterator;

    public:
        using iterator_category = std::bidirectional_iterator_tag;
        using iterator_concept = std::bidirectional_iterator_tag;
        using value_type = T;
        using difference_type = std::ptrdiff_t;
        using reference = std::conditional_t<IsConst, const T &, T &>;
        using pointer = std::conditional_t<IsConst, const T *, T *>;

        BasicIterator() = default;

        template<bool OtherConst> requires (IsConst && !OtherConst)
        BasicIterator(const BasicIterator<OtherConst> &other)
            : node_(other.node_), owner_(other.owner_) {}

        reference operator*() const { return node_->value; }
        pointer operator->() const { return std::addressof(node_->value); }

        BasicIterator &operator++() {
            node_ = node_->next;
            return *this;
        }

        BasicIterator operator++(int) {
            BasicIterator old = *this;
            ++(*this);
            return old;
        }

        BasicIterator &operator--() {
            node_ = node_ == nullptr ? owner_->tail : node_->previous;
            return *this;
        }

        BasicIterator operator--(int) {
            BasicIterator old = *this;
            --(*this);
            return old;
        }

        bool operator==(const BasicIterator &) const = default;
    };

    using iterator = BasicIterator<false>;
    using const_iterator = BasicIterator<true>;

    [[nodiscard]] iterator begin() { return iterator(next, this); }
    [[nodiscard]] iterator end() { return iterator(nullptr, this); }
    [[nodiscard]] const_iterator begin() const { return const_iterator(next, this); }
    [[nodiscard]] const_iterator end() const { return const_iterator(nullptr, this); }
    [[nodiscard]] const_iterator cbegin() const { return begin(); }
    [[nodiscard]] const_iterator cend() const { return end(); }

    T value{};
    List *head = this;
    List *tail = this;
    List *next = nullptr;
    List *previous = nullptr;

    List() = default;

    explicit List(const char *filename) requires std::same_as<T, int>;

    ~List();

    List(const List &other);

    List &operator=(const List &other);

    List(List &&other) noexcept(false);

    List &operator=(List &&other) noexcept(false);

    void add(const T &value);

    void remove(const List *node);

    void serialize(const char *filename) const requires std::same_as<T, int>;

    void push_front(const T &value);

    void push_back(const T &value);

    bool insert(int index, const T &value);

    bool remove_at(int index);

    bool remove_value(const T &value);

    bool get(int index, T &value) const;

    [[nodiscard]] int find(const T &value) const;

    [[nodiscard]] int size() const;

    [[nodiscard]] bool empty() const;

    [[nodiscard]] bool check_invariant() const;

    void clear();

    void print() const;

private:
    int size_ = 0;

    List(const T &value, List *owner);

    void insert_after(List *previous, const T &value);

    [[nodiscard]] List *node_at(int index) const;
};

template<typename T>
List<T>::List(const T &value, List *owner) : value(value), head(owner), tail(nullptr) {
}

template<typename T>
List<T>::~List() {
    if (head == this) {
        clear();
    }
}

template<typename T>
List<T>::List(const List &other) : List() {
    if (other.head != &other) {
        throw std::logic_error("Only a whole list can be copied");
    }

    for (const T &value : other) {
        add(value);
    }
}

template<typename T>
List<T> &List<T>::operator=(const List &other) {
    if (this != &other) {
        List copy(other);
        *this = std::move(copy);
    }
    return *this;
}

template<typename T>
List<T>::List(List &&other) noexcept(false) : List() {
    *this = std::move(other);
}

template<typename T>
List<T> &List<T>::operator=(List &&other) noexcept(false) {
    if (this == &other) {
        return *this;
    }
    if (head != this || other.head != &other) {
        throw std::logic_error("Only whole lists can be moved");
    }

    clear();
    next = other.next;
    tail = other.empty() ? this : other.tail;
    size_ = other.size_;

    if (next != nullptr) {
        next->previous = this;
    }
    for (List *node = next; node != nullptr; node = node->next) {
        node->head = this;
    }

    other.next = nullptr;
    other.tail = &other;
    other.size_ = 0;
    return *this;
}

template<typename T>
void List<T>::insert_after(List *previous, const T &value) {
    if (size_ == std::numeric_limits<int>::max()) {
        throw std::length_error("List is too large");
    }
    List *node = new List(value, this);
    node->previous = previous;
    node->next = previous->next;
    if (node->next != nullptr) {
        node->next->previous = node;
    } else {
        tail = node;
    }
    previous->next = node;
    ++size_;
}

template<typename T>
void List<T>::add(const T &value) {
    insert_after(tail, value);
}

template<typename T>
void List<T>::remove(const List *node) {
    if (node == nullptr || node == this || node->head != this) {
        return;
    }

    node->previous->next = node->next;
    if (node->next != nullptr) {
        node->next->previous = node->previous;
    } else {
        tail = node->previous;
    }

    delete node;
    --size_;
}

template<typename T>
void List<T>::push_front(const T &value) {
    insert_after(this, value);
}

template<typename T>
void List<T>::push_back(const T &value) {
    add(value);
}

template<typename T>
List<T> *List<T>::node_at(int index) const {
    List *node = next;
    for (int i = 0; i < index; ++i) {
        node = node->next;
    }
    return node;
}

template<typename T>
bool List<T>::insert(int index, const T &value) {
    if (index < 0 || index > size_) {
        return false;
    }
    if (index == 0) {
        push_front(value);
    } else if (index == size_) {
        add(value);
    } else {
        insert_after(node_at(index - 1), value);
    }
    return true;
}

template<typename T>
bool List<T>::remove_at(int index) {
    if (index < 0 || index >= size_) {
        return false;
    }
    remove(node_at(index));
    return true;
}

template<typename T>
bool List<T>::remove_value(const T &value) {
    for (List *node = next; node != nullptr; node = node->next) {
        if (node->value == value) {
            remove(node);
            return true;
        }
    }
    return false;
}

template<typename T>
bool List<T>::get(int index, T &value) const {
    if (index < 0 || index >= size_) {
        return false;
    }
    value = node_at(index)->value;
    return true;
}

template<typename T>
int List<T>::find(const T &value) const {
    int index = 0;
    for (const List *node = next; node != nullptr; node = node->next, ++index) {
        if (node->value == value) {
            return index;
        }
    }
    return -1;
}

template<typename T>
int List<T>::size() const {
    return size_;
}

template<typename T>
bool List<T>::empty() const {
    return size_ == 0;
}

template<typename T>
bool List<T>::check_invariant() const {
    const List *owner = head;
    if (owner == nullptr || owner->head != owner ||
        owner->previous != nullptr || owner->size_ < 0) {
        return false;
    }

    const List *previous = owner;
    const List *node = owner->next;
    int count = 0;
    bool found = this == owner;

    while (node != nullptr) {
        if (count == owner->size_ || node->head != owner ||
            node->previous != previous) {
            return false;
        }
        if (node == this) {
            found = true;
        }
        ++count;
        previous = node;
        node = node->next;
    }

    return found && count == owner->size_ && owner->tail == previous;
}

template<typename T>
void List<T>::clear() {
    while (next != nullptr) {
        remove(next);
    }
}

template<typename T>
void List<T>::print() const {
    std::cout << "[";
    for (const List *node = next; node != nullptr; node = node->next) {
        std::cout << node->value;
        if (node->next != nullptr) {
            std::cout << ", ";
        }
    }
    std::cout << "]\n";
}

namespace list_io {
    void load(List<int> &list, const char *filename);
    void save(const List<int> &list, const char *filename);
}

template<typename T>
List<T>::List(const char *filename) requires std::same_as<T, int> : List() {
    list_io::load(*this, filename);
}

template<typename T>
void List<T>::serialize(const char *filename) const requires std::same_as<T, int> {
    list_io::save(*this, filename);
}
