#pragma once

#include <vector>
#include <algorithm>
#include <functional>
#include <optional>
#include <string>

using std::function;
using std::nullopt;
using std::optional;
using std::string;
using std::vector;


template <typename T>
class BinarySearchTree
{
private:
    struct Node
    {
        T data;
        Node *left;
        Node *right;

        Node(T data) : data(data), left(nullptr), right(nullptr) {}
    };

    Node *root;

    // Inserta un elemento en el árbol de forma recursiva
    Node *__insert(Node *node, T data)
    {
        if (!node)
        {
            return new Node(data);
        }
        if (data < node->data)
        {
            node->left = __insert(node->left, data);
        }
        else
        {
            node->right = __insert(node->right, data);
        }
        return node;
    }

    // Libera la memoria del árbol de forma recursiva
    void __deleteTree(Node *node)
    {
        if (node)
        {
            __deleteTree(node->left);
            __deleteTree(node->right);
            delete node;
        }
    }

    // Realiza un recorrido pre-order del árbol
    void __preOrder(Node *node, vector<T> &results)
    {
        if (node)
        {
            results.push_back(node->data);
            __preOrder(node->left, results);
            __preOrder(node->right, results);
        }
    }

    // Realiza un recorrido in-order del árbol
    void __inOrder(Node *node, vector<T> &results)
    {
        if (node)
        {
            __inOrder(node->left, results);
            results.push_back(node->data);
            __inOrder(node->right, results);
        }
    }

    // Realiza un recorrido post-order del árbol
    void __postOrder(Node *node, vector<T> &results)
    {
        if (node)
        {
            __postOrder(node->left, results);
            __postOrder(node->right, results);
            results.push_back(node->data);
        }
    }

    // Busca un nodo en base a una condicion externa
    template <typename SearchID>
    T *__search(Node *node, const SearchID &searchID, function<SearchID(const T &)> &searchFunction)
    {
        if (node == nullptr)
        {
            return nullptr;
        }

        auto nodeID = searchFunction(node->data);

        if (nodeID == searchID)
        {
            return &node->data;
        }
        else if (searchID < nodeID)
        {
            return __search(node->left, searchID, searchFunction);
        }
        else
        {
            return __search(node->right, searchID, searchFunction);
        }
    }

    // Busca un nodo
    // `Type: operator ==`
    // `Type: operator <`
    T *__search(Node *node, const T &data)
    {
        if (node == nullptr)
        {
            return nullptr;
        }

        if (node->data == data)
        {
            return &node->data;
        }

        if (node->data < data)
        {
            return __search(node->right, data);
        }

        return __search(node->left, data);
    }

    // Busca el nodo más a la izquierda
    Node *__minValueNode(Node *node)
    {
        Node *current = node;
        while (current && current->left)
        {
            current = current->left;
        }
        return current;
    }

    // Busca el nodo más a la derecha
    Node *__maxValueNode(Node *node)
    {
        Node *current = node;
        while (current && current->right)
        {
            current = current->right;
        }
        return current;
    }

    // Calcula el tamaño del árbol
    int __size(Node *node)
    {
        if (!node)
        {
            return 0;
        }

        return 1 + __size(node->left) + __size(node->right);
    }

    // Calcula la altura del árbol en base a aristas.
    int __heightInEdges(Node *node)
    {
        if (!node)
        {
            return -1;
        }

        int leftHeight = __heightInEdges(node->left);
        int rightHeight = __heightInEdges(node->right);

        return std::max(leftHeight, rightHeight) + 1;
    }

    // Calcula la altura del árbol en base a niveles.
    int __heightInLevels(Node *node)
    {
        if (!node)
        {
            return 0;
        }

        int leftHeight = __heightInLevels(node->left);
        int rightHeight = __heightInLevels(node->right);

        return std::max(leftHeight, rightHeight) + 1;
    }

    // Elimina un elemento del árbol de forma recursiva
    Node *__remove(Node *node, const T &data, bool &success)
    {
        if (!node)
        {
            return nullptr;
        }

        if (data < node->data)
        {
            node->left = __remove(node->left, data, success);
        }
        else if (node->data < data)
        {
            node->right = __remove(node->right, data, success);
        }
        else
        {
            success = true;

            if (!node->left)
            {
                Node *temp = node->right;
                delete node;
                return temp;
            }
            if (!node->right)
            {
                Node *temp = node->left;
                delete node;
                return temp;
            }

            Node *temp = __minValueNode(node->right);
            node->data = temp->data;
            node->right = __remove(node->right, temp->data, success);
        }

        return node;
    }

    // `navigationPredicate`: retorna `true` si se debe visitar al hijo izquierdo y `false` al derecho.
    // Esta funcion nace debido a la busqueda por prefijo, obteniendo como resultado una lista de los valores que empiezan por el valor dado; en otras palabras, sirve como un autocompletado basico.
    void __filter(Node *node, vector<T> &result, const auto &predicate, const auto &navigationPredicate, int n) const
    {
        if (!node || n <= 0)
        {
            return;
        }

        const bool toLeft = navigationPredicate(node->data);

        if (toLeft)
        {
            __filter(node->left, result, predicate, navigationPredicate, n);
        }
        else
        {
            __filter(node->right, result, predicate, navigationPredicate, n);
        }

        if (predicate(node->data))
        {
            result.push_back(node->data);

            n -= 1;

            __filter(node->right, result, predicate, navigationPredicate, n);
        }
    }

public:
    BinarySearchTree() : root(nullptr) {}

    // Destructor
    ~BinarySearchTree()
    {
        __deleteTree(root);
    }

    // Evita copias superficiales del árbol
    BinarySearchTree(const BinarySearchTree &) = delete;
    BinarySearchTree &operator=(const BinarySearchTree &) = delete;

    // Inserta un elemento
    void insert(T data)
    {
        root = __insert(root, data);
    }

    // Recorrido pre-order
    vector<T> preOrder()
    {
        vector<T> results;
        __preOrder(root, results);

        return results;
    }

    // Recorrido in-order
    vector<T> inOrder()
    {
        vector<T> results;
        __inOrder(root, results);

        return results;
    }

    // Recorrido post-order
    vector<T> postOrder()
    {
        vector<T> results;
        __postOrder(root, results);

        return results;
    }

    // Busca un elemento por su identificador de búsqueda
    template <typename SearchID>
    T *search(const SearchID &searchID, function<SearchID(const T &)> searchFunction)
    {
        return __search(root, searchID, searchFunction);
    }

    optional<T> search(const T &data)
    {
        T *r = __search(root, data);

        return r == nullptr ? nullopt : optional<T>(*r);
    }

    bool remove(const T &data)
    {
        bool success = false;
        root = __remove(root, data, success);
        return success;
    }

    // Verifica si el árbol contiene un elemento
    bool contains(const T &data)
    {
        return __search(root, data) != nullptr;
    }

    // Devuelve el valor mínimo
    optional<T> min()
    {
        Node *minNode = __minValueNode(root);
        return minNode == nullptr ? nullopt : optional(minNode->data);
    }

    // Devuelve el valor máximo
    optional<T> max()
    {
        Node *maxNode = __maxValueNode(root);
        return maxNode == nullptr ? nullopt : optional(maxNode->data);
    }

    // Calcula el tamaño del árbol
    int size()
    {
        return __size(root);
    }

    // Calcula la altura del árbol en base a aristas
    int heightInEdges()
    {
        return __heightInEdges(root);
    }

    // Calcula la altura del árbol en base a niveles
    int heightInLevels()
    {
        return __heightInLevels(root);
    }

    // Verifica si el árbol está vacío
    bool isEmpty() const
    {
        return !root;
    }

    // `navigationPredicate`: retorna `true` si se debe visitar al hijo izquierdo y `false` al derecho.
    vector<T> filter(auto predicate, auto navigationPredicate, int n) const
    {
        vector<T> result;

        __filter(root, result, predicate, navigationPredicate, n);

        return result;
    }
};