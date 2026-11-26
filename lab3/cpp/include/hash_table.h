#pragma once
#include <string>
#include "array.h"
#include "structure.h"

// Хеш-таблица, метод цепочек. Ключ - строка, значение - число.
struct HashNode {
    std::string key;
    int value;
    HashNode* next;
};

class HashTable : public Structure {
public:
    HashTable();
    ~HashTable();
    HashTable(const HashTable&) = delete;
    HashTable& operator=(const HashTable&) = delete;

    void add(const std::string& key, int value);
    bool search(const std::string& key);
    int* get(const std::string& key);
    bool remove(const std::string& key);
    int count() const { return count_; }
    void getKeys(DynArray& keys);
    std::string typeName() const override { return "hash"; }
    size_t size() const override { return static_cast<size_t>(count_); }
    void clear() override;
    std::vector<std::string> items() const override;   // "ключ=значение"
    json toJson() const override;
    void fromJson(const json& data) override;
    void save(std::ostream& out) const override;
    void load(std::istream& in) override;

private:
    HashNode** table_;
    int size_;
    int count_;
    int hash(const std::string& key, int size);
    void rehash();
};

bool handleHashTable(Cmd cmd, json& db, const std::string& name, Args& args);
