#pragma once
#include <vector>
#include "structure.h"

// Стек на односвязном списке: вершина = голова списка.
class Stack : public Structure
{
public:
    Stack() = default;
    ~Stack();
    Stack(const Stack&) = delete;
    Stack& operator=(const Stack&) = delete;

    void push(const std::string& v);          // O(1)
    bool pop(std::string& out);               // O(1)
    bool peek(std::string& out) const;        // O(1)
    std::vector<std::string> fromTop() const; // от вершины к дну
    size_t size() const override { return size_; }
    std::vector<std::string> items() const override;   // от дна к вершине
    json toJson() const override;
    std::string typeName() const override { return "stack"; }
    void clear() override;
    void fromJson(const json& data) override;
    void save(std::ostream& out) const override;
    void load(std::istream& in) override;

private:
    struct Node
    {
        std::string val;
        Node* below;
    };
    Node* top_ = nullptr;
    size_t size_ = 0;
};

bool handleStack(Cmd cmd, json& db, const std::string& name, Args& args);
