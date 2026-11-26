#include "structure.h"
#include "array.h"
#include "dlist.h"
#include "hash_table.h"
#include "queue.h"
#include "slist.h"
#include "stack.h"
#include "tree.h"

std::unique_ptr<Structure> makeStructure(const std::string& type)
{
    if (type == "array") return std::make_unique<DynArray>();
    if (type == "flist") return std::make_unique<SList>();
    if (type == "dlist") return std::make_unique<DList>();
    if (type == "stack") return std::make_unique<Stack>();
    if (type == "queue") return std::make_unique<Queue>();
    if (type == "hash") return std::make_unique<HashTable>();
    if (type == "tree") return std::make_unique<AvlTree>();
    return nullptr;
}

std::vector<std::string> stringsFromJson(const json& data)
{
    if (!data.is_array()) throw DbError("неверный формат данных: ожидался массив");
    std::vector<std::string> list;
    for (const auto& e : data)
    {
        if (!e.is_string()) throw DbError("неверный формат данных: ожидалась строка");
        list.push_back(e.get<std::string>());
    }
    return list;
}
