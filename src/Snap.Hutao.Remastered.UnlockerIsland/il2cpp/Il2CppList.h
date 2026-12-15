#pragma once

#include "Il2CppArray.h"
#include "Il2CppObject.h"

#include <concepts>
#include <functional>

#pragma pack(push, 8)
template<typename T> class Il2CppList
{
    Il2CppObject obj;
    Il2CppArray<T>* array;
    int size;
    int version;

public:
    inline T Get(int index) {
        return array->Get(index);
    }

    inline void Set(int index, T value) {
        array->Set(index, value);
    }

    inline void RemoveAt(int index) {
        if (index < 0 || index >= size) {
            return;
        }

        array->RemoveAt(index);
        --size;
        ++version;
    }

    inline void Remove(T value) {
        array->Remove(value);

        size--;
        version++;
    }

    template<typename Predicate>
        requires std::predicate<Predicate&, T>
    void RemoveAll(Predicate&& predicate)
    {
        if (!array || size <= 0 || static_cast<il2cpp_array_size_t>(size) > array->Count())
            return;

        int destination = 0;
        for (int source = 0; source < size; ++source)
        {
            T value = array->Get(source);
            if (!std::invoke(predicate, value))
            {
                if (destination != source)
                    array->Set(destination, value);
                ++destination;
            }
        }

        if (destination == size)
            return;

        for (int i = destination; i < size; ++i)
            array->Set(i, T{});

        size = destination;
        ++version;
    }

    inline int Count() {
        return size;
    }
};
#pragma pack(pop)
