#pragma once

#include <algorithm>
#include <cstddef>
#include <functional>
#include <utility>
#include <vector>

// Arbol binario de busqueda con valores multiples por clave.
// Para el ranking: Key = estrellas y Value = ID del repositorio.
template <typename Key, typename Value>
class ABB
{
private:
    struct Node
    {
        Key key;
        std::vector<Value> values;
        Node *left;
        Node *right;

        Node(const Key &nodeKey, const Value &value)
            : key(nodeKey), values{value}, left(nullptr), right(nullptr)
        {
        }
    };

    Node *root = nullptr;
    std::size_t keyCount = 0;
    std::size_t valueCount = 0;

    static Node *insert(Node *node, const Key &key, const Value &value,
                        bool &newKey, bool &newValue)
    {
        if (node == nullptr)
        {
            newKey = true;
            newValue = true;
            return new Node(key, value);
        }

        if (key < node->key)
        {
            node->left = insert(node->left, key, value, newKey, newValue);
        }
        else if (key > node->key)
        {
            node->right = insert(node->right, key, value, newKey, newValue);
        }
        else if (std::find(node->values.begin(), node->values.end(), value) == node->values.end())
        {
            node->values.push_back(value);
            newValue = true;
        }

        return node;
    }

    static const Node *findNode(const Node *node, const Key &key)
    {
        if (node == nullptr || node->key == key)
        {
            return node;
        }

        return key < node->key ? findNode(node->left, key)
                               : findNode(node->right, key);
    }

    static Node *detachMinimum(Node *node)
    {
        if (node->left == nullptr)
        {
            Node *right = node->right;
            delete node;
            return right;
        }

        node->left = detachMinimum(node->left);
        return node;
    }

    static Node *detachNode(Node *node)
    {
        if (node->left == nullptr)
        {
            Node *right = node->right;
            delete node;
            return right;
        }

        if (node->right == nullptr)
        {
            Node *left = node->left;
            delete node;
            return left;
        }

        Node *successor = node->right;
        while (successor->left != nullptr)
        {
            successor = successor->left;
        }

        node->key = successor->key;
        node->values = std::move(successor->values);
        node->right = detachMinimum(node->right);

        return node;
    }

    static bool removeValue(Node *&node, const Key &key, const Value &value,
                            bool &removedKey)
    {
        if (node == nullptr)
        {
            return false;
        }

        if (key < node->key)
        {
            return removeValue(node->left, key, value, removedKey);
        }

        if (key > node->key)
        {
            return removeValue(node->right, key, value, removedKey);
        }

        auto position = std::find(node->values.begin(), node->values.end(), value);
        if (position == node->values.end())
        {
            return false;
        }

        node->values.erase(position);

        if (node->values.empty())
        {
            node = detachNode(node);
            removedKey = true;
        }

        return true;
    }

    template <typename Visitor>
    static bool inOrder(const Node *node, Visitor &visitor)
    {
        if (node == nullptr)
        {
            return true;
        }

        return inOrder(node->left, visitor)
               && visitor(node->key, node->values)
               && inOrder(node->right, visitor);
    }

    template <typename Visitor>
    static bool reverseOrder(const Node *node, Visitor &visitor)
    {
        if (node == nullptr)
        {
            return true;
        }

        return reverseOrder(node->right, visitor)
               && visitor(node->key, node->values)
               && reverseOrder(node->left, visitor);
    }

    static void destroy(Node *node)
    {
        if (node == nullptr)
        {
            return;
        }

        destroy(node->left);
        destroy(node->right);
        delete node;
    }

public:
    ABB() = default;

    ~ABB()
    {
        destroy(root);
    }

    ABB(const ABB &) = delete;
    ABB &operator=(const ABB &) = delete;

    ABB(ABB &&other) noexcept
        : root(other.root), keyCount(other.keyCount), valueCount(other.valueCount)
    {
        other.root = nullptr;
        other.keyCount = 0;
        other.valueCount = 0;
    }

    ABB &operator=(ABB &&other) noexcept
    {
        if (this != &other)
        {
            destroy(root);
            root = other.root;
            keyCount = other.keyCount;
            valueCount = other.valueCount;

            other.root = nullptr;
            other.keyCount = 0;
            other.valueCount = 0;
        }

        return *this;
    }

    void insert(const Key &key, const Value &value)
    {
        bool newKey = false;
        bool newValue = false;
        root = insert(root, key, value, newKey, newValue);

        if (newKey)
        {
            ++keyCount;
        }

        if (newValue)
        {
            ++valueCount;
        }
    }

    bool remove(const Key &key, const Value &value)
    {
        bool removedKey = false;
        const bool removedValue = removeValue(root, key, value, removedKey);

        if (removedValue)
        {
            --valueCount;
        }

        if (removedKey)
        {
            --keyCount;
        }

        return removedValue;
    }

    bool contains(const Key &key) const
    {
        return findNode(root, key) != nullptr;
    }

    const std::vector<Value> *find(const Key &key) const
    {
        const Node *node = findNode(root, key);
        return node == nullptr ? nullptr : &node->values;
    }

    // El visitante devuelve false para detener el recorrido anticipadamente.
    bool forEachInOrder(
        const std::function<bool(const Key &, const std::vector<Value> &)> &visitor) const
    {
        return inOrder(root, visitor);
    }

    bool forEachReverseOrder(
        const std::function<bool(const Key &, const std::vector<Value> &)> &visitor) const
    {
        return reverseOrder(root, visitor);
    }

    std::size_t countKeys() const
    {
        return keyCount;
    }

    std::size_t countValues() const
    {
        return valueCount;
    }

    void clear()
    {
        destroy(root);
        root = nullptr;
        keyCount = 0;
        valueCount = 0;
    }
};