module;

#include <fstream>
#include <stdexcept>
#include <algorithm>
#include <memory>
#include <string>
#include <utility>
#include <vector>

module index;
import idx_binary_file;
import list;

namespace {
    std::vector<int> unique_values(const List<int> *list) {
        if (list == nullptr) {
            throw std::invalid_argument("List is missing");
        }
        if (!list->check_invariant() || list->head != list) {
            throw std::logic_error("List invariant violated");
        }

        std::vector<int> values;
        values.reserve(list->size());
        for (int value : *list) {
            values.push_back(value);
        }
        std::ranges::sort(values);
        const auto duplicates = std::ranges::unique(values);
        values.erase(duplicates.begin(), duplicates.end());
        return values;
    }
}

Index::Index(const List<int> *list) : Index() {
    if (list == nullptr) {
        throw std::invalid_argument("List is missing");
    }
    if (!list->check_invariant() || list->head != list) {
        throw std::logic_error("List invariant violated");
    }
    for (const List<int> *node = list->head->next; node != nullptr; node = node->next) {
        add(node);
    }
}

Index::Index(const char *filename) : Index() {
    std::ifstream input(filename, std::ios::binary);
    if (!input) {
        throw std::runtime_error("Cannot open index: " + std::string(filename));
    }

    int count;
    if (!binary_file::read_int(input, count) || count < 0) {
        throw std::runtime_error("Invalid index header");
    }
    std::vector<int> values;
    for (int i = 0; i < count; ++i) {
        int value;
        if (!binary_file::read_int(input, value)) {
            throw std::runtime_error("Incomplete index");
        }
        if (!values.empty() && value <= values.back()) {
            throw std::runtime_error("Index values must be strictly increasing");
        }
        values.push_back(value);
    }

    int extra;
    if (binary_file::read_int(input, extra)) {
        throw std::runtime_error("Unexpected data after the index");
    }
    if (!values.empty()) {
        build_balanced(values.data(), values.data() + values.size());
    }
    if (!check_invariant()) {
        throw std::logic_error("Index invariant violated");
    }
}

Index::Index(const char *filename, const List<int> *list) : Index(filename) {
    if (sorted_values() != unique_values(list)) {
        throw std::runtime_error("Index does not match the list");
    }
}

Index::~Index() {
    delete left;
    delete right;
}

Index::Index(const Index &other) : Index() {
    value_ = other.value_;
    has_value_ = other.has_value_;

    if (other.left != nullptr) {
        left = new Index(*other.left);
    }
    if (other.right != nullptr) {
        right = new Index(*other.right);
    }
}

Index &Index::operator=(const Index &other) {
    if (this != &other) {
        Index copy(other);
        *this = std::move(copy);
    }
    return *this;
}

Index::Index(Index &&other) noexcept
    : left(std::exchange(other.left, nullptr)),
      right(std::exchange(other.right, nullptr)),
      value_(std::exchange(other.value_, 0)),
      has_value_(std::exchange(other.has_value_, false)) {
}

Index &Index::operator=(Index &&other) noexcept {
    if (this != &other) {
        Index moved(std::move(other));
        std::swap(left, moved.left);
        std::swap(right, moved.right);
        std::swap(value_, moved.value_);
        std::swap(has_value_, moved.has_value_);
    }
    return *this;
}

void Index::add(const List<int> *node) {
    if (node == nullptr || node->head == node) {
        return;
    }

    Index *current = this;
    while (current->has_value_) {
        if (node->value == current->value_) {
            return;
        }

        Index *&child = node->value < current->value_ ? current->left : current->right;
        if (child == nullptr) {
            child = new Index();
        }
        current = child;
    }
    current->value_ = node->value;
    current->has_value_ = true;
}

SearchResult *Index::search(int target) const {
    if (!check_invariant()) {
        throw std::logic_error("Index invariant violated");
    }

    auto result = std::make_unique<SearchResult>();
    const Index *node = this;
    while (node != nullptr && node->has_value_) {
        if (target == node->value_) {
            *result = SearchResult{.exact = target, .has_exact = true};
            break;
        }
        if (target < node->value_) {
            result->higher = node->value_;
            result->has_higher = true;
            node = node->left;
        } else {
            result->lower = node->value_;
            result->has_lower = true;
            node = node->right;
        }
    }
    return result.release();
}

std::vector<int> Index::sorted_values() const {
    std::vector<int> values;
    std::vector<const Index *> parents;
    const Index *node = has_value_ ? this : nullptr;

    while (node != nullptr || !parents.empty()) {
        while (node != nullptr) {
            parents.push_back(node);
            node = node->left;
        }
        node = parents.back();
        parents.pop_back();
        values.push_back(node->value_);
        node = node->right;
    }
    return values;
}

void Index::build_balanced(const int *first, const int *last) {
    const int *middle = first + (last - first) / 2;
    value_ = *middle;
    has_value_ = true;

    if (first != middle) {
        left = new Index();
        left->build_balanced(first, middle);
    }
    if (middle + 1 != last) {
        right = new Index();
        right->build_balanced(middle + 1, last);
    }
}

void Index::rebalance() {
    if (!check_invariant()) {
        throw std::logic_error("Index invariant violated");
    }
    if (!has_value_) {
        return;
    }
    const auto values = sorted_values();
    Index balanced;
    balanced.build_balanced(values.data(), values.data() + values.size());

    std::swap(value_, balanced.value_);
    std::swap(left, balanced.left);
    std::swap(right, balanced.right);
}

void Index::serialize(const char *filename) const {
    if (!check_invariant()) {
        throw std::logic_error("Index invariant violated");
    }
    const auto values = sorted_values();
    binary_file::save(filename, [&values](std::ostream &output) {
        binary_file::write_int(output, static_cast<int>(values.size()));
        for (int value: values) {
            binary_file::write_int(output, value);
        }
    });
}

void Index::extractToList(List<int> *list) const {
    if (list == nullptr) {
        throw std::invalid_argument("List is missing");
    }
    if (!check_invariant() || !list->check_invariant() || list->head != list) {
        throw std::logic_error("List or index invariant violated");
    }
    for (int value: sorted_values()) {
        list->add(value);
    }
}

bool Index::check_subtree(const int *lower, const int *upper) const {
    if (!has_value_ || (lower != nullptr && value_ <= *lower) ||
        (upper != nullptr && value_ >= *upper)) {
        return false;
    }

    return (left == nullptr || left->check_subtree(lower, &value_)) &&
           (right == nullptr || right->check_subtree(&value_, upper));
}

bool Index::check_invariant() const {
    if (!has_value_) {
        return left == nullptr && right == nullptr;
    }
    return check_subtree(nullptr, nullptr);
}
