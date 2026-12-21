#include <vector>

template<typename T>

class Stack
{
    std::vector<T> items;
public:
    void push(T item)
    {
        items.push_back(item);
    }

    T pop() 
    {
        T value = items.back(); // obtiene el ultimo item
        items.pop_back();
        return value;
    }

    T peek()
    {
        return items.back();
    }

    bool isEmpty()
    {
        return items.empty();
    }

    int size()
    {
        return items.size();
    }

};
