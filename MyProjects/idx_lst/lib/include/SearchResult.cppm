export module search_result;

export struct SearchResult {
    int exact = 0;
    bool has_exact = false;
    int lower = 0;
    bool has_lower = false;
    int higher = 0;
    bool has_higher = false;
};
