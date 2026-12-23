module;

#include <vector>

export module index;
import list;
export import search_result;

export class Index {
public:
    Index *left = nullptr;
    Index *right = nullptr;

    explicit Index(const List<int> *list);

    explicit Index(const char *filename);

    Index(const char *filename, const List<int> *list);

    ~Index();

    Index(const Index &other);

    Index &operator=(const Index &other);

    Index(Index &&other) noexcept;

    Index &operator=(Index &&other) noexcept;

    void add(const List<int> *node);

    [[nodiscard]] SearchResult *search(int target) const;

    void rebalance();

    void serialize(const char *filename) const;

    void extractToList(List<int> *list) const;

    [[nodiscard]] bool check_invariant() const;

private:
    int value_ = 0;
    bool has_value_ = false;

    Index() = default;

    void build_balanced(const int *first, const int *last);

    bool check_subtree(const int *lower, const int *upper) const;

    [[nodiscard]] std::vector<int> sorted_values() const;
};
