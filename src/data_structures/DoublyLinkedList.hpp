#pragma once
#include <functional>
#include <optional>

using std::optional;
using std::function;
using UInt = unsigned int;

template <typename T>
class DoublyLinkedList
{
public:
    struct Node
    {
        T data;
        Node* next;
        Node* prev;

        Node(T data, Node* next = nullptr, Node* prev = nullptr) : data(data), next(next), prev(prev) {}
    };

private:
    Node* head;
    Node* tail;
    UInt _length;

    void _forEachFromLast(Node* node, function<void(T&)>& closure)
    {
        if (!node)
        {
            return;
        }

        closure(node->data);

        _forEachFromLast(node->prev, closure);
    }

    static bool ascending(const T& a, const T& b)
    {
        return a > b;
    }

    void rebuildLinks()
    {
        Node* previous = nullptr;
        Node* current = head;

        while (current != nullptr)
        {
            current->prev = previous;
            previous = current;
            current = current->next;
        }

        tail = previous;
    }

public:
    DoublyLinkedList() : head(nullptr), tail(nullptr), _length(0) {}

    ~DoublyLinkedList()
    {
        Node* tmp = head;
        while (tmp != nullptr)
        {
            head = head->next;
            delete tmp;
            tmp = head;
        }
    }

    DoublyLinkedList(const DoublyLinkedList&) = delete;

    DoublyLinkedList& operator=(const DoublyLinkedList&) = delete;

    DoublyLinkedList(DoublyLinkedList&& other) noexcept
        : head(other.head), tail(other.tail), _length(other._length)
    {
        other.head = nullptr;
        other.tail = nullptr;
        other._length = 0;
    }

    DoublyLinkedList& operator=(DoublyLinkedList&& other) noexcept
    {
        if (this != &other)
        {
            while (head != nullptr)
            {
                Node* tmp = head;
                head = head->next;
                delete tmp;
            }

            head = other.head;
            tail = other.tail;
            _length = other._length;

            other.head = nullptr;
            other.tail = nullptr;
            other._length = 0;
        }

        return *this;
    }

    UInt length() const
    {
        return _length;
    }

    bool isEmpty() const
    {
        return _length == 0;
    }

    void append(T data, UInt atPosition)
    {
        if (atPosition > _length)
        {
            return;
        }

        if (atPosition == 0)
        {
            Node* newNode = new Node(data, head);

            if (head)
                head->prev = newNode;

            head = newNode;

            if (_length == 0)
                tail = head;

            _length++;
        }
        else if (atPosition == _length)
        {
            Node* newNode = new Node(data, nullptr, tail);

            if (tail)
                tail->next = newNode;

            tail = newNode;

            if (_length == 0)
                head = tail;

            _length++;
        }
        else
        {
            Node* tmp = head;

            for (UInt i = 1; i < atPosition; i++)
            {
                tmp = tmp->next;
            }

            Node* newNode = new Node(data, tmp->next, tmp);
            tmp->next = newNode;

            if (newNode->next)
                newNode->next->prev = newNode;

            _length++;
        }
    }

    void append(T data)
    {
        append(data, _length);
    }

    void replace(T newContent, UInt atPosition)
    {
        if (atPosition >= _length)
            return;

        Node* tmp = head;

        for (UInt i = 0; i < atPosition; i++)
        {
            tmp = tmp->next;
        }

        tmp->data = newContent;
    }

    optional<T> remove(UInt atPosition)
    {
        if (atPosition >= _length)
        {
            return {};
        }

        Node* tmp = head;

        if (atPosition == 0)
        {
            head = head->next;

            if (head)
                head->prev = nullptr;
        }
        else if (atPosition == _length - 1)
        {
            tmp = tail;
            tail = tail->prev;

            if (tail)
                tail->next = nullptr;
        }
        else
        {
            for (UInt i = 0; i < atPosition; i++)
            {
                tmp = tmp->next;
            }

            tmp->prev->next = tmp->next;

            if (tmp->next)
            {
                tmp->next->prev = tmp->prev;
            }
        }

        T value = tmp->data;

        delete tmp;
        _length--;

        if (_length == 0)
        {
            head = nullptr;
            tail = nullptr;
        }

        return value;
    }

    optional<T> removeFirst()
    {
        return remove(0);
    }

    optional<T> removeLast()
    {
        return remove(_length - 1);
    }

    optional<T> firstValue()
    {
        return value(0);
    }

    optional<T> value(UInt atPosition)
    {
        if (atPosition < _length)
        {
            Node* tmp = head;

            for (UInt i = 0; i < atPosition; i++)
            {
                tmp = tmp->next;
            }

            return tmp->data;
        }

        return {};
    }

    optional<T> lastValue()
    {
        return value(_length - 1);
    }

    bool contains(T data)
    {
        Node* tmp = head;

        while (tmp != nullptr)
        {
            if (tmp->data == data)
            {
                return true;
            }

            tmp = tmp->next;
        }

        return false;
    }

    using Comparator = function<bool(const T&, const T&)>;

    void insertionSort(Comparator predicate = &DoublyLinkedList::ascending)
    {
        if (!head || !head->next)
        {
            return;
        }

        Node* sorted = nullptr;
        Node* current = head;

        while (current != nullptr)
        {
            Node* next = current->next;

            if (sorted == nullptr || predicate(sorted->data, current->data))
            {
                current->next = sorted;
                sorted = current;
            }
            else
            {
                Node* scan = sorted;
                while (scan->next != nullptr && !predicate(scan->next->data, current->data))
                {
                    scan = scan->next;
                }

                current->next = scan->next;
                scan->next = current;
            }

            current = next;
        }

        head = sorted;
        rebuildLinks();
    }

    void selectionSort(Comparator predicate = &DoublyLinkedList::ascending)
    {
        if (!head || !head->next)
        {
            return;
        }

        Node* sortedHead = nullptr;
        Node* sortedTail = nullptr;

        while (head != nullptr)
        {
            Node* minPrev = nullptr;
            Node* min = head;

            Node* prev = head;
            for (Node* cur = head->next; cur != nullptr; prev = cur, cur = cur->next)
            {
                if (predicate(min->data, cur->data))
                {
                    min = cur;
                    minPrev = prev;
                }
            }

            if (minPrev != nullptr)
            {
                minPrev->next = min->next;
            }
            else
            {
                head = min->next;
            }
            min->next = nullptr;

            if (sortedTail != nullptr)
            {
                sortedTail->next = min;
            }
            else
            {
                sortedHead = min;
            }
            sortedTail = min;
        }

        head = sortedHead;
        rebuildLinks();
    }

    void bubbleSort(Comparator predicate = &DoublyLinkedList::ascending)
    {
        if (!head || !head->next)
        {
            return;
        }

        Node* limit = nullptr;
        bool swapped;

        do
        {
            swapped = false;
            Node* previous = nullptr;
            Node* current = head;

            while (current->next != limit)
            {
                Node* next = current->next;

                if (predicate(current->data, next->data))
                {
                    current->next = next->next;
                    next->next = current;

                    if (previous)
                    {
                        previous->next = next;
                    }
                    else
                    {
                        head = next;
                    }

                    previous = next;
                    swapped = true;
                }
                else
                {
                    previous = current;
                    current = next;
                }
            }

            limit = current;
        } while (swapped);

        rebuildLinks();
    }

    void mergeSort(Comparator predicate = &DoublyLinkedList::ascending)
    {
        if (!head || !head->next)
        {
            return;
        }

        head = _mergeSort(head, predicate);
        rebuildLinks();
    }

private:
    static Node* _merge(Node* left, Node* right, const Comparator& predicate)
    {
        Node* result = nullptr;
        Node** last = &result;

        while (left != nullptr && right != nullptr)
        {
            if (predicate(left->data, right->data))
            {
                *last = right;
                right = right->next;
            }
            else
            {
                *last = left;
                left = left->next;
            }
            last = &(*last)->next;
        }

        *last = (left != nullptr) ? left : right;
        return result;
    }

    static Node* _mergeSort(Node* node, const Comparator& predicate)
    {
        if (node == nullptr || node->next == nullptr)
        {
            return node;
        }

        Node* slow = node;
        Node* fast = node->next;
        while (fast != nullptr && fast->next != nullptr)
        {
            slow = slow->next;
            fast = fast->next->next;
        }

        Node* right = slow->next;
        slow->next = nullptr;

        Node* sortedLeft = _mergeSort(node, predicate);
        Node* sortedRight = _mergeSort(right, predicate);

        return _merge(sortedLeft, sortedRight, predicate);
    }

public:
    void sort(Comparator predicate = &DoublyLinkedList::ascending)
    {
        mergeSort(predicate);
    }

    void forEach(function<void(T&)> closure)
    {
        for (Node* node = head; node != nullptr; node = node->next)
        {
            closure(node->data);
        }
    }

    void forEachFromLast(function<void(T&)> closure)
    {
        _forEachFromLast(tail, closure);
    }

    void clear()
    {
        Node* tmp = head;
        while (tmp != nullptr)
        {
            head = head->next;
            delete tmp;
            tmp = head;
        }
    }
};
