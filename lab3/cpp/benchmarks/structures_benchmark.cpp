#include "array.h"
#include "dlist.h"
#include "hash_table.h"
#include "queue.h"
#include "slist.h"
#include "stack.h"
#include "tree.h"
#include <chrono>
#include <iostream>
#include <string>

template <typename Function>
long long measure(Function function)
{
    const auto start = std::chrono::steady_clock::now();
    function();
    return std::chrono::duration_cast<std::chrono::microseconds>(
        std::chrono::steady_clock::now() - start).count();
}

int main()
{
    constexpr int count = 10000;
    std::cout << "Добавление " << count << " элементов, мкс\n";
    std::cout << "DynArray: " << measure([] {
        DynArray structure;
        for (int i = 0; i < count; ++i) structure.push(std::to_string(i));
    }) << '\n';
    std::cout << "SList: " << measure([] {
        SList structure;
        for (int i = 0; i < count; ++i) structure.pushTail(std::to_string(i));
    }) << '\n';
    std::cout << "DList: " << measure([] {
        DList structure;
        for (int i = 0; i < count; ++i) structure.pushTail(std::to_string(i));
    }) << '\n';
    std::cout << "Queue: " << measure([] {
        Queue structure;
        for (int i = 0; i < count; ++i) structure.push(std::to_string(i));
    }) << '\n';
    std::cout << "Stack: " << measure([] {
        Stack structure;
        for (int i = 0; i < count; ++i) structure.push(std::to_string(i));
    }) << '\n';
    std::cout << "HashTable: " << measure([] {
        HashTable structure;
        for (int i = 0; i < count; ++i) structure.add("key" + std::to_string(i), i);
    }) << '\n';
    std::cout << "AVLTree: " << measure([] {
        AvlTree structure;
        for (int i = 0; i < count; ++i) structure.insert(i);
    }) << '\n';
}
