#pragma once
#include <vector>
#include "structure.h"

// Очередь на односвязном списке: вход в хвост, выход из головы.
class Queue : public Structure
{
public:
    Queue() = default;
    ~Queue();
    Queue(const Queue&) = delete;
    Queue& operator=(const Queue&) = delete;

    void push(const std::string& v);          // O(1)
    bool pop(std::string& out);               // O(1)
    bool peek(std::string& out) const;        // O(1)
    std::vector<std::string> items() const override;   // от головы к хвосту
    size_t size() const override { return size_; }
    json toJson() const override;
    std::string typeName() const override { return "queue"; }
    void clear() override;
    void fromJson(const json& data) override;
    void save(std::ostream& out) const override;
    void load(std::istream& in) override;


private:
    struct Node
    {
        std::string val;
        Node* next;
    };
    Node* head_ = nullptr;
    Node* tail_ = nullptr;
    size_t size_ = 0;
};

bool handleQueue(Cmd cmd, json& db, const std::string& name, Args& args);
