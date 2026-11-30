#pragma once

#include <cstddef>
#include <utility>
#include <vector>

#include "src/data_structures/Dictionary.hpp"
#include "src/data_structures/Queue.hpp"

template <typename Key>
class Graph
{
private:
    Dictionary<Key, std::vector<Key>> adjacency;
    std::vector<Key> nodes;

    void link(const Key &from, const Key &to)
    {
        std::vector<Key> &list = adjacency[from];

        for (const Key &neighbor : list)
        {
            if (neighbor == to)
            {
                return;
            }
        }

        list.push_back(to);
    }

    std::vector<std::pair<Key, unsigned int>> traverse(const Key &start, Dictionary<Key, bool> &visited) const
    {
        std::vector<std::pair<Key, unsigned int>> order;
        Queue<std::pair<Key, unsigned int>> pending;

        visited.add(start, true);
        pending.enqueue({start, 0});

        while (!pending.isEmpty())
        {
            const std::pair<Key, unsigned int> current = *pending.dequeue();
            order.push_back(current);

            for (const Key &neighbor : neighbors(current.first))
            {
                if (!visited.contains(neighbor))
                {
                    visited.add(neighbor, true);
                    pending.enqueue({neighbor, current.second + 1});
                }
            }
        }

        return order;
    }

public:
    void addNode(const Key &node)
    {
        if (!adjacency.contains(node))
        {
            adjacency.add(node, {});
            nodes.push_back(node);
        }
    }

    void addEdge(const Key &a, const Key &b)
    {
        addNode(a);
        addNode(b);
        link(a, b);
        link(b, a);
    }

    bool contains(const Key &node) const
    {
        return adjacency.contains(node);
    }

    std::vector<Key> neighbors(const Key &node) const
    {
        auto list = adjacency.get(node);
        return list ? *list : std::vector<Key>{};
    }

    std::size_t nodeCount() const
    {
        return nodes.size();
    }

    std::vector<std::pair<Key, unsigned int>> bfs(const Key &start) const
    {
        if (!contains(start))
        {
            return {};
        }

        Dictionary<Key, bool> visited;
        return traverse(start, visited);
    }

    std::vector<std::vector<Key>> connectedComponents() const
    {
        std::vector<std::vector<Key>> components;
        Dictionary<Key, bool> visited;

        for (const Key &node : nodes)
        {
            if (visited.contains(node))
            {
                continue;
            }

            std::vector<Key> component;

            for (const auto &item : traverse(node, visited))
            {
                component.push_back(item.first);
            }

            components.push_back(std::move(component));
        }

        return components;
    }
};
