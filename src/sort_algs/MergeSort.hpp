#pragma once

#include <vector>

#include "src/data_structures/LinkedList.hpp"

struct MergeSort
{
    template <typename T, typename Compare>
    static void sort(std::vector<T> &items, Compare before)
    {
        LinkedList<T> list;

        for (auto it = items.rbegin(); it != items.rend(); ++it)
        {
            list.append(*it, 0u);
        }

        list.mergeSort([&before](const T &a, const T &b) { return before(b, a); });

        items.clear();

        for (auto *node = list.head; node != nullptr; node = node->next)
        {
            items.push_back(node->data);
        }
    }
};
