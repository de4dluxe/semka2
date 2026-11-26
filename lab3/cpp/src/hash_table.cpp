#include "hash_table.h"
#include "binary_io.h"
#include <limits>
#include <iostream>

// ---------- метод цепочек ----------

HashTable::HashTable() {
    size_ = 11;
    count_ = 0;
    table_ = new HashNode*[static_cast<size_t>(size_)]();
}

HashTable::~HashTable() {
    for (int i = 0; i < size_; i++) {
        HashNode* current = table_[i];
        while (current != nullptr) {
            HashNode* tmp = current;
            current = current->next;
            delete tmp;
        }
    }
    delete[] table_;
}

int HashTable::hash(const std::string& key, int size) {
    int h = 0;
    for (char c : key) {
        h = (h * 31 + c) % size;
    }
    if (h < 0) {
        h += size;
    }
    return h;
}

int* HashTable::get(const std::string& key) {
    HashNode* current = table_[hash(key, size_)];
    while (current != nullptr) {
        if (current->key == key) {
            return &current->value;
        }
        current = current->next;
    }
    return nullptr;
}

bool HashTable::search(const std::string& key) {
    return get(key) != nullptr;
}

void HashTable::add(const std::string& key, int value) {
    int* old = get(key);
    if (old != nullptr) {
        *old = value;
        return;
    }
    if (count_ > size_ * 2) {
        rehash();
    }
    int index = hash(key, size_);
    table_[index] = new HashNode{key, value, table_[index]};
    count_++;
}

bool HashTable::remove(const std::string& key) {
    int index = hash(key, size_);
    HashNode* current = table_[index];
    HashNode* prev = nullptr;
    while (current != nullptr) {
        if (current->key == key) {
            if (prev == nullptr) {
                table_[index] = current->next;
            } else {
                prev->next = current->next;
            }
            delete current;
            count_--;
            return true;
        }
        prev = current;
        current = current->next;
    }
    return false;
}

void HashTable::rehash() {
    int newSize = size_ * 2 + 1;
    HashNode** newTable = new HashNode*[static_cast<size_t>(newSize)]();
    for (int i = 0; i < size_; i++) {
        HashNode* current = table_[i];
        while (current != nullptr) {
            HashNode* next = current->next;
            int index = hash(current->key, newSize);
            current->next = newTable[index];
            newTable[index] = current;
            current = next;
        }
    }
    delete[] table_;
    table_ = newTable;
    size_ = newSize;
}

void HashTable::getKeys(DynArray& keys) {
    for (int i = 0; i < size_; i++) {
        HashNode* current = table_[i];
        while (current != nullptr) {
            keys.push(current->key);
            current = current->next;
        }
    }
}

json HashTable::toJson() const {
    json data = json::array();
    for (int i = 0; i < size_; ++i) {
        for (HashNode* node = table_[i]; node != nullptr; node = node->next) {
            data.push_back({{"key", node->key}, {"value", node->value}});
        }
    }
    return data;
}

void HashTable::fromJson(const json& data) {
    if (!data.is_array()) throw DbError("неверный формат хеш-таблицы");
    clear();
    for (const auto& item : data) {
        if (!item.is_object() || !item.contains("key") || !item.contains("value"))
            throw DbError("неверная запись хеш-таблицы");
        add(item.at("key").get<std::string>(), item.at("value").get<int>());
    }
}

bool handleHashTable(Cmd cmd, json& db, const std::string& name, Args& args)
{
    json* data = openData(db, name, "hash", cmd == Cmd::HADD);
    HashTable table;
    table.fromJson(*data);
    bool changed = false;
    switch (cmd)
    {
        case Cmd::HADD:
        {
            const std::string key = readWord(args, "ключ");
            const long value = readInt(args, "значение");
            if (value < std::numeric_limits<int>::min() || value > std::numeric_limits<int>::max())
                throw DbError("значение выходит за диапазон int");
            table.add(key, static_cast<int>(value));
            std::cout << "-> " << key << ": " << value << "\n";
            changed = true;
            break;
        }
        case Cmd::HGET:
        {
            const std::string key = readWord(args, "ключ");
            const int* value = table.get(key);
            if (!value) throw DbError("ключ " + key + " не найден");
            std::cout << "-> " << *value << "\n";
            break;
        }
        case Cmd::HDEL:
        {
            const std::string key = readWord(args, "ключ");
            if (!table.remove(key)) throw DbError("ключ " + key + " не найден");
            std::cout << "-> " << key << "\n";
            changed = true;
            break;
        }
        case Cmd::HPRINT:
        {
            const json entries = table.toJson();
            if (entries.empty()) std::cout << "(пусто)\n";
            for (const auto& entry : entries)
                std::cout << entry.at("key").get<std::string>() << ": " << entry.at("value").get<int>() << "\n";
            break;
        }
        default:
            break;
    }
    if (changed) *data = table.toJson();
    return changed;
}

// Удаляет все элементы, размер таблицы остаётся прежним.
void HashTable::clear() {
    for (int i = 0; i < size_; ++i) {
        HashNode* node = table_[i];
        while (node != nullptr) {
            HashNode* next = node->next;
            delete node;
            node = next;
        }
        table_[i] = nullptr;
    }
    count_ = 0;
}

std::vector<std::string> HashTable::items() const {
    std::vector<std::string> result;
    for (int i = 0; i < size_; ++i) {
        for (HashNode* node = table_[i]; node != nullptr; node = node->next) {
            result.push_back(node->key + "=" + std::to_string(node->value));
        }
    }
    return result;
}

void HashTable::save(std::ostream& out) const {
    writeInt(out, count_);
    for (int i = 0; i < size_; ++i) {
        for (HashNode* node = table_[i]; node != nullptr; node = node->next) {
            writeString(out, node->key);
            writeInt(out, node->value);
        }
    }
}

void HashTable::load(std::istream& in) {
    int n = readCount(in);
    std::vector<std::pair<std::string, int> > entries;   // сначала читаем всё
    for (int i = 0; i < n; ++i) {
        std::string key = readString(in);
        int value = readInt(in);
        entries.push_back(std::make_pair(key, value));
    }
    clear();
    for (size_t i = 0; i < entries.size(); ++i) add(entries[i].first, entries[i].second);
}
