#pragma once

#include <algorithm>
#include <cstddef>
#include <memory>
#include <utility>

template <typename Key, typename Value>
class AVLTree
{
private:
    struct Node
    {
        Key key;
        Value value;
        int height = 1;
        std::unique_ptr<Node> left;
        std::unique_ptr<Node> right;

        Node(const Key &key, const Value &value) : key(key), value(value) {}
    };

    using NodePtr = std::unique_ptr<Node>;

    NodePtr root;
    std::size_t _size = 0;

    static int heightOf(const NodePtr &node)
    {
        return node ? node->height : 0;
    }

    static void updateHeight(NodePtr &node)
    {
        node->height = 1 + std::max(heightOf(node->left), heightOf(node->right));
    }

    static int balanceOf(const NodePtr &node)
    {
        return heightOf(node->left) - heightOf(node->right);
    }

    static void rotateRight(NodePtr &node)
    {
        NodePtr pivot = std::move(node->left);
        node->left = std::move(pivot->right);
        updateHeight(node);
        pivot->right = std::move(node);
        node = std::move(pivot);
        updateHeight(node);
    }

    static void rotateLeft(NodePtr &node)
    {
        NodePtr pivot = std::move(node->right);
        node->right = std::move(pivot->left);
        updateHeight(node);
        pivot->left = std::move(node);
        node = std::move(pivot);
        updateHeight(node);
    }

    static void rebalance(NodePtr &node)
    {
        updateHeight(node);

        const int balance = balanceOf(node);

        if (balance > 1)
        {
            if (balanceOf(node->left) < 0)
            {
                rotateLeft(node->left);
            }

            rotateRight(node);
        }
        else if (balance < -1)
        {
            if (balanceOf(node->right) > 0)
            {
                rotateRight(node->right);
            }

            rotateLeft(node);
        }
    }

    bool insert(NodePtr &node, const Key &key, const Value &value)
    {
        if (!node)
        {
            node = std::make_unique<Node>(key, value);
            _size++;
            return true;
        }

        bool inserted = false;

        if (key < node->key)
        {
            inserted = insert(node->left, key, value);
        }
        else if (key > node->key)
        {
            inserted = insert(node->right, key, value);
        }

        if (inserted)
        {
            rebalance(node);
        }

        return inserted;
    }

    bool remove(NodePtr &node, const Key &key)
    {
        if (!node)
        {
            return false;
        }

        if (key < node->key)
        {
            if (!remove(node->left, key))
            {
                return false;
            }
        }
        else if (key > node->key)
        {
            if (!remove(node->right, key))
            {
                return false;
            }
        }
        else if (!node->left || !node->right)
        {
            NodePtr child = std::move(node->left ? node->left : node->right);
            node = std::move(child);
            _size--;
        }
        else
        {
            Node *successor = node->right.get();

            while (successor->left)
            {
                successor = successor->left.get();
            }

            node->key = successor->key;
            node->value = successor->value;

            const Key successorKey = successor->key;
            remove(node->right, successorKey);
        }

        if (node)
        {
            rebalance(node);
        }

        return true;
    }

    template <typename Range, typename Visit>
    static void visitRange(const NodePtr &node, const Range &range, Visit &visit)
    {
        if (!node)
        {
            return;
        }

        const int position = range(node->key);

        if (position >= 0)
        {
            visitRange(node->left, range, visit);
        }

        if (position == 0)
        {
            visit(node->key, node->value);
        }

        if (position <= 0)
        {
            visitRange(node->right, range, visit);
        }
    }

public:
    bool insert(const Key &key, const Value &value)
    {
        return insert(root, key, value);
    }

    bool remove(const Key &key)
    {
        return remove(root, key);
    }

    template <typename Range, typename Visit>
    void forEachInRange(const Range &range, Visit visit) const
    {
        visitRange(root, range, visit);
    }

    std::size_t size() const
    {
        return _size;
    }

    int height() const
    {
        return heightOf(root);
    }
};
