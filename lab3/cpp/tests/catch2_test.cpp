// Тесты на Catch2: структуры данных, общий интерфейс Structure и бинарная сериализация.
#include <catch2/catch_test_macros.hpp>
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <memory>
#include <random>
#include <set>
#include <sstream>
#include <string>
#include <vector>
#include "array.h"
#include "binary_io.h"
#include "cli_scenario.h"
#include "dlist.h"
#include "hash_table.h"
#include "queue.h"
#include "serialization.h"
#include "slist.h"
#include "stack.h"
#include "structure.h"
#include "tree.h"

using Strings = std::vector<std::string>;

namespace
{
const Strings TYPES = {"array", "flist", "dlist", "stack", "queue", "hash", "tree"};

Strings sorted(Strings v)
{
    std::sort(v.begin(), v.end());
    return v;
}

// Тестовые данные в JSON для каждого типа структуры.
json sampleJson(const std::string& type)
{
    if (type == "hash") return json::parse(R"([{"key":"x","value":1},{"key":"y","value":-2}])");
    if (type == "tree") return json::parse(R"({"key":2,"left":{"key":1},"right":{"key":3}})");
    return json::parse(R"(["a","b","c"])");
}

std::string tempPath(const std::string& name)
{
    return (std::filesystem::temp_directory_path() / name).string();
}

std::string saveToString(const Structure& s)
{
    std::ostringstream out(std::ios::binary);
    s.save(out);
    return out.str();
}
}  // namespace

// ---------- массив ----------

TEST_CASE("Array: push, insert, get, set, erase", "[array]")
{
    DynArray a;
    for (int i = 0; i < 10; i++) a.push("v" + std::to_string(i));   // несколько раз растёт
    REQUIRE(a.size() == 10);
    a.insert(0, "first");
    a.insert(a.size(), "last");
    a.insert(5, "mid");
    REQUIRE(a.get(0) == "first");
    REQUIRE(a.get(5) == "mid");
    REQUIRE(a.get(a.size() - 1) == "last");
    a.set(5, "MID");
    REQUIRE(a.get(5) == "MID");
    a.erase(5);
    a.erase(0);
    REQUIRE(a.size() == 11);
    REQUIRE(a.get(0) == "v0");
}

TEST_CASE("Array: wrong index throws", "[array]")
{
    DynArray a;
    REQUIRE_THROWS_AS(a.get(0), DbError);
    REQUIRE_THROWS_AS(a.set(0, "x"), DbError);
    REQUIRE_THROWS_AS(a.erase(0), DbError);
    REQUIRE_THROWS_AS(a.insert(1, "x"), DbError);
    a.push("x");
    REQUIRE_THROWS_AS(a.get(1), DbError);
}

// ---------- односвязный список ----------

TEST_CASE("SList: push and pop", "[slist]")
{
    SList l;
    std::string v;
    REQUIRE_FALSE(l.popHead(v));
    REQUIRE_FALSE(l.popTail(v));
    l.pushTail("b");
    l.pushHead("a");
    l.pushTail("c");
    REQUIRE(l.items() == Strings({"a", "b", "c"}));
    REQUIRE(l.popTail(v));
    REQUIRE(v == "c");
    REQUIRE(l.popHead(v));
    REQUIRE(v == "a");
    REQUIRE(l.popTail(v));        // остался один элемент
    REQUIRE(v == "b");
    REQUIRE(l.size() == 0);
    l.pushTail("x");              // после опустошения список работает
    REQUIRE(l.items() == Strings({"x"}));
}

TEST_CASE("SList: insert after and before", "[slist]")
{
    SList l;
    REQUIRE_FALSE(l.pushBefore("x", "y"));
    REQUIRE_FALSE(l.pushAfter("x", "y"));
    l.pushHead("b");
    REQUIRE(l.pushBefore("b", "a"));      // перед головой
    REQUIRE(l.pushAfter("b", "d"));       // после хвоста
    REQUIRE(l.pushBefore("d", "c"));      // в середину
    REQUIRE(l.pushAfter("d", "e"));       // хвост должен обновиться
    l.pushTail("f");
    REQUIRE(l.items() == Strings({"a", "b", "c", "d", "e", "f"}));
    REQUIRE_FALSE(l.pushBefore("zzz", "q"));
}

TEST_CASE("SList: delete operations", "[slist]")
{
    SList l;
    std::string v;
    for (const char* s : {"a", "b", "c", "d", "e"}) l.pushTail(s);
    REQUIRE(l.delAfter("a", v));          // b
    REQUIRE(v == "b");
    REQUIRE(l.delBefore("d", v));         // c
    REQUIRE(v == "c");
    REQUIRE(l.items() == Strings({"a", "d", "e"}));
    REQUIRE(l.delBefore("d", v));         // удаляется голова
    REQUIRE(v == "a");
    REQUIRE_FALSE(l.delBefore("d", v));   // перед головой ничего нет
    REQUIRE(l.delAfter("d", v));          // удаляется хвост
    REQUIRE(v == "e");
    l.pushTail("z");                      // хвост обновлён правильно
    REQUIRE(l.items() == Strings({"d", "z"}));
    REQUIRE_FALSE(l.delAfter("z", v));
    REQUIRE_FALSE(l.delAfter("nope", v));
    REQUIRE_FALSE(l.delBefore("nope", v));
    REQUIRE(l.delValue("z"));             // хвост
    REQUIRE(l.delValue("d"));             // голова и единственный
    REQUIRE_FALSE(l.delValue("d"));
    REQUIRE(l.size() == 0);
}

TEST_CASE("SList: delValue middle, contains, get", "[slist]")
{
    SList l;
    for (const char* s : {"a", "b", "c"}) l.pushTail(s);
    REQUIRE(l.contains("b"));
    REQUIRE(l.delValue("b"));
    REQUIRE_FALSE(l.contains("b"));
    REQUIRE(l.get(1) == "c");
    REQUIRE_THROWS_AS(l.get(2), DbError);
}

// ---------- двусвязный список ----------

TEST_CASE("DList: forward and reverse order", "[dlist]")
{
    DList l;
    std::string v;
    REQUIRE_FALSE(l.popHead(v));
    REQUIRE_FALSE(l.popTail(v));
    l.pushHead("b");
    l.pushHead("a");
    l.pushTail("d");
    REQUIRE(l.pushAfter("b", "c"));
    REQUIRE(l.pushAfter("d", "e"));
    REQUIRE(l.pushBefore("a", "0"));
    REQUIRE_FALSE(l.pushAfter("zz", "q"));
    REQUIRE_FALSE(l.pushBefore("zz", "q"));
    REQUIRE(l.items() == Strings({"0", "a", "b", "c", "d", "e"}));
    REQUIRE(l.itemsReversed() == Strings({"e", "d", "c", "b", "a", "0"}));
}

TEST_CASE("DList: delete operations", "[dlist]")
{
    DList l;
    std::string v;
    for (const char* s : {"a", "b", "c", "d", "e"}) l.pushTail(s);
    REQUIRE(l.delAfter("a", v));
    REQUIRE(v == "b");
    REQUIRE(l.delBefore("d", v));
    REQUIRE(v == "c");
    REQUIRE_FALSE(l.delBefore("a", v));
    REQUIRE_FALSE(l.delAfter("e", v));
    REQUIRE_FALSE(l.delAfter("zz", v));
    REQUIRE_FALSE(l.delBefore("zz", v));
    REQUIRE(l.popHead(v));
    REQUIRE(v == "a");
    REQUIRE(l.popTail(v));
    REQUIRE(v == "e");
    REQUIRE(l.delValue("d"));
    REQUIRE_FALSE(l.delValue("d"));
    REQUIRE(l.size() == 0);
    REQUIRE(l.itemsReversed().empty());
}

TEST_CASE("DList: get from both ends", "[dlist]")
{
    DList l;
    for (int i = 0; i < 7; i++) l.pushTail(std::to_string(i));
    for (size_t i = 0; i < 7; i++) REQUIRE(l.get(i) == std::to_string(i));
    REQUIRE(l.contains("3"));
    REQUIRE_FALSE(l.contains("9"));
    REQUIRE_THROWS_AS(l.get(7), DbError);
}

// ---------- стек и очередь ----------

TEST_CASE("Stack: last in first out", "[stack]")
{
    Stack s;
    std::string v;
    REQUIRE_FALSE(s.pop(v));
    REQUIRE_FALSE(s.peek(v));
    s.push("1");
    s.push("2");
    s.push("3");
    REQUIRE(s.size() == 3);
    REQUIRE(s.items() == Strings({"1", "2", "3"}));   // от дна к вершине
    REQUIRE(s.peek(v));
    REQUIRE(v == "3");
    REQUIRE(s.pop(v));
    REQUIRE(v == "3");
    REQUIRE(s.size() == 2);
    REQUIRE(s.fromTop() == Strings({"2", "1"}));
}

TEST_CASE("Queue: first in first out", "[queue]")
{
    Queue q;
    std::string v;
    REQUIRE_FALSE(q.pop(v));
    REQUIRE_FALSE(q.peek(v));
    q.push("1");
    q.push("2");
    q.push("3");
    REQUIRE(q.size() == 3);
    REQUIRE(q.peek(v));
    REQUIRE(v == "1");
    REQUIRE(q.pop(v));
    REQUIRE(v == "1");
    REQUIRE(q.pop(v));
    REQUIRE(q.pop(v));
    REQUIRE(v == "3");
    REQUIRE(q.empty());
    q.push("again");              // хвост сброшен правильно
    REQUIRE(q.items() == Strings({"again"}));
}

// ---------- хеш-таблица ----------

TEST_CASE("HashTable: add, update, get, remove", "[hash]")
{
    HashTable h;
    REQUIRE_FALSE(h.search("a"));
    REQUIRE(h.get("a") == nullptr);
    h.add("a", 1);
    h.add("b", 2);
    h.add("a", 10);                       // замена значения
    REQUIRE(h.count() == 2);
    REQUIRE(*h.get("a") == 10);
    REQUIRE(h.search("b"));
    REQUIRE(h.remove("a"));
    REQUIRE_FALSE(h.remove("a"));
    REQUIRE(h.size() == 1);
}

TEST_CASE("HashTable: many keys cause rehash and keep values", "[hash]")
{
    HashTable h;
    for (int i = 0; i < 200; i++) h.add("key" + std::to_string(i), i);
    REQUIRE(h.size() == 200);
    for (int i = 0; i < 200; i++)
    {
        const int* p = h.get("key" + std::to_string(i));
        REQUIRE(p != nullptr);
        REQUIRE(*p == i);
    }
    for (int i = 0; i < 200; i += 2) REQUIRE(h.remove("key" + std::to_string(i)));   // удаляем из цепочек
    REQUIRE(h.size() == 100);
    DynArray keys;
    h.getKeys(keys);
    REQUIRE(keys.size() == 100);
    h.clear();
    REQUIRE(h.empty());
    h.add("again", 5);                    // после clear таблица работает
    REQUIRE(*h.get("again") == 5);
}

// ---------- АВЛ-дерево ----------

TEST_CASE("AvlTree: four kinds of rotation", "[tree]")
{
    const std::vector<std::vector<int>> cases = {{30, 20, 10}, {10, 20, 30}, {30, 10, 20}, {10, 30, 20}};
    for (const auto& keys : cases)
    {
        AvlTree t;
        for (int k : keys) REQUIRE(t.insert(k));
        REQUIRE(t.height() == 2);
        REQUIRE(t.traverse(Order::Pre) == std::vector<int>({20, 10, 30}));   // корень всегда 20
        REQUIRE(t.isValid());
    }
}

TEST_CASE("AvlTree: find, duplicates, traversal orders", "[tree]")
{
    AvlTree t;
    for (int k : {50, 30, 70, 20, 40, 60, 80}) REQUIRE(t.insert(k));
    REQUIRE_FALSE(t.insert(40));
    REQUIRE(t.size() == 7);
    REQUIRE(t.find(60) != nullptr);
    REQUIRE(t.find(65) == nullptr);
    REQUIRE(t.traverse(Order::In) == std::vector<int>({20, 30, 40, 50, 60, 70, 80}));
    REQUIRE(t.traverse(Order::Pre) == std::vector<int>({50, 30, 20, 40, 70, 60, 80}));
    REQUIRE(t.traverse(Order::Post) == std::vector<int>({20, 40, 30, 60, 80, 70, 50}));
    REQUIRE(t.traverse(Order::Level) == std::vector<int>({50, 30, 70, 20, 40, 60, 80}));
    REQUIRE(AvlTree::balanceOf(t.find(50)) == Balance::Even);
    REQUIRE_FALSE(t.draw().empty());
    REQUIRE(std::string(toString(Balance::LeftHeavy)) != std::string(toString(Balance::RightHeavy)));
}

TEST_CASE("AvlTree: balance of unbalanced node", "[tree]")
{
    AvlTree t;
    t.insert(10);
    t.insert(5);
    REQUIRE(AvlTree::balanceOf(t.find(10)) == Balance::LeftHeavy);
    AvlTree r;
    r.insert(10);
    r.insert(15);
    REQUIRE(AvlTree::balanceOf(r.find(10)) == Balance::RightHeavy);
}

TEST_CASE("AvlTree: erase leaf, one child, two children, root", "[tree]")
{
    AvlTree t;
    for (int k : {50, 30, 70, 20, 40, 60, 80, 10}) t.insert(k);
    REQUIRE_FALSE(t.erase(999));
    REQUIRE(t.erase(10));        // лист
    REQUIRE(t.erase(20));        // после удаления 10 лист
    REQUIRE(t.erase(30));        // один ребёнок
    REQUIRE(t.erase(50));        // корень с двумя детьми
    REQUIRE(t.isValid());
    REQUIRE(t.traverse(Order::In) == std::vector<int>({40, 60, 70, 80}));
    for (int k : {40, 60, 70, 80}) REQUIRE(t.erase(k));
    REQUIRE(t.empty());
    REQUIRE(t.draw().empty());
    REQUIRE(t.height() == 0);
}

TEST_CASE("AvlTree: random operations match std::set", "[tree]")
{
    std::mt19937 gen(12345);
    std::uniform_int_distribution<int> keyDist(0, 300);
    AvlTree t;
    std::set<int> ref;
    for (int step = 0; step < 3000; step++)
    {
        int k = keyDist(gen);
        if (gen() % 3 != 0)
            REQUIRE(t.insert(k) == ref.insert(k).second);
        else
            REQUIRE(t.erase(k) == (ref.erase(k) == 1));
        if (step % 100 == 0) REQUIRE(t.isValid());
    }
    REQUIRE(t.isValid());
    REQUIRE(t.traverse(Order::In) == std::vector<int>(ref.begin(), ref.end()));
    REQUIRE(t.size() == ref.size());
}

// ---------- общий интерфейс Structure (полиморфизм) ----------

TEST_CASE("Structure: factory creates every type", "[structure]")
{
    for (const auto& type : TYPES)
    {
        std::unique_ptr<Structure> s = makeStructure(type);
        REQUIRE(s != nullptr);
        REQUIRE(s->typeName() == type);
        REQUIRE(s->empty());
    }
    REQUIRE(makeStructure("unknown") == nullptr);
}

TEST_CASE("Structure: work through base class pointer", "[structure]")
{
    std::vector<std::unique_ptr<Structure>> all;
    for (const auto& type : TYPES) all.push_back(makeStructure(type));
    for (auto& s : all)
    {
        s->fromJson(sampleJson(s->typeName()));
        REQUIRE_FALSE(s->empty());
        REQUIRE(s->items().size() == s->size());
        s->clear();
        REQUIRE(s->size() == 0);
        REQUIRE(s->items().empty());
    }
}

TEST_CASE("Structure: fromJson rejects wrong data and keeps old content", "[structure]")
{
    for (const char* type : {"array", "flist", "dlist", "stack", "queue"})
    {
        std::unique_ptr<Structure> s = makeStructure(type);
        s->fromJson(json::parse(R"(["a","b"])"));
        REQUIRE_THROWS_AS(s->fromJson(json::parse("5")), DbError);
        REQUIRE_THROWS_AS(s->fromJson(json::parse("[1,2]")), DbError);
        REQUIRE(s->size() == 2);
    }
    HashTable h;
    REQUIRE_THROWS_AS(h.fromJson(json::parse("5")), DbError);
    REQUIRE_THROWS_AS(h.fromJson(json::parse("[5]")), DbError);
    REQUIRE_THROWS_AS(h.fromJson(json::parse(R"([{"key":"a"}])")), DbError);
}

TEST_CASE("Stack and Queue keep order through JSON", "[structure]")
{
    Stack s;
    s.fromJson(json::parse(R"(["bottom","middle","top"])"));
    std::string v;
    REQUIRE(s.pop(v));
    REQUIRE(v == "top");
    Queue q;
    q.fromJson(json::parse(R"(["first","second"])"));
    REQUIRE(q.pop(v));
    REQUIRE(v == "first");
}

// ---------- бинарная сериализация ----------

TEST_CASE("Binary: round trip of every structure", "[binary]")
{
    for (const auto& type : TYPES)
    {
        std::unique_ptr<Structure> a = makeStructure(type);
        a->fromJson(sampleJson(type));
        std::stringstream buf(std::ios::in | std::ios::out | std::ios::binary);
        a->save(buf);

        std::unique_ptr<Structure> b = makeStructure(type);
        b->fromJson(json::parse(type == "hash" ? R"([{"key":"old","value":7}])" : (type == "tree" ? R"({"key":99})" : R"(["old"])")));
        b->load(buf);                                  // загрузка заменяет старое содержимое
        REQUIRE(b->size() == a->size());
        REQUIRE(sorted(b->items()) == sorted(a->items()));
        if (type != "hash") REQUIRE(b->toJson() == a->toJson());
    }
}

TEST_CASE("Binary: empty structures round trip", "[binary]")
{
    for (const auto& type : TYPES)
    {
        std::unique_ptr<Structure> a = makeStructure(type);
        std::istringstream in(saveToString(*a), std::ios::binary);
        std::unique_ptr<Structure> b = makeStructure(type);
        b->fromJson(sampleJson(type));
        b->load(in);
        REQUIRE(b->empty());
    }
}

TEST_CASE("Binary: tree keeps its exact shape", "[binary]")
{
    AvlTree a;
    for (int k : {5, 3, 8, 1, 4, 7, 9, 2, 6}) a.insert(k);
    std::istringstream in(saveToString(a), std::ios::binary);
    AvlTree b;
    b.load(in);
    REQUIRE(b.isValid());
    REQUIRE(b.traverse(Order::Pre) == a.traverse(Order::Pre));
    REQUIRE(b.traverse(Order::Level) == a.traverse(Order::Level));
}

TEST_CASE("Binary: any truncated data throws DbError", "[binary]")
{
    for (const auto& type : TYPES)
    {
        std::unique_ptr<Structure> a = makeStructure(type);
        a->fromJson(sampleJson(type));
        const std::string full = saveToString(*a);
        for (size_t len = 0; len < full.size(); len++)
        {
            std::istringstream in(full.substr(0, len), std::ios::binary);
            std::unique_ptr<Structure> b = makeStructure(type);
            REQUIRE_THROWS_AS(b->load(in), DbError);
        }
    }
}

TEST_CASE("Binary: failed load does not change the structure", "[binary]")
{
    DynArray a;
    a.push("keep");
    std::ostringstream out(std::ios::binary);
    writeInt(out, 2);               // обещано 2 строки
    writeString(out, "only one");   // а есть одна
    std::istringstream in(out.str(), std::ios::binary);
    REQUIRE_THROWS_AS(a.load(in), DbError);
    REQUIRE(a.items() == Strings({"keep"}));
}

TEST_CASE("Binary: bad counts and lengths", "[binary]")
{
    {
        std::ostringstream out(std::ios::binary);
        writeInt(out, -1);
        std::istringstream in(out.str(), std::ios::binary);
        DynArray a;
        REQUIRE_THROWS_AS(a.load(in), DbError);
    }
    {
        std::ostringstream out(std::ios::binary);
        writeInt(out, 1);
        writeInt(out, -5);          // отрицательная длина строки
        std::istringstream in(out.str(), std::ios::binary);
        Queue q;
        REQUIRE_THROWS_AS(q.load(in), DbError);
    }
    {
        std::ostringstream out(std::ios::binary);
        writeInt(out, 1);
        writeInt(out, 1 << 30);     // длина больше допустимой
        std::istringstream in(out.str(), std::ios::binary);
        Stack s;
        REQUIRE_THROWS_AS(s.load(in), DbError);
    }
}

TEST_CASE("Binary: broken tree data is rejected", "[binary]")
{
    AvlTree t;
    t.insert(1);
    {   // метка узла не 0 и не 1
        std::ostringstream out(std::ios::binary);
        writeInt(out, 1);
        writeInt(out, 7);
        std::istringstream in(out.str(), std::ios::binary);
        REQUIRE_THROWS_AS(t.load(in), DbError);
    }
    {   // количество в заголовке не совпадает с числом узлов
        std::ostringstream out(std::ios::binary);
        writeInt(out, 5);
        writeInt(out, 1);
        writeInt(out, 10);
        writeInt(out, 0);
        writeInt(out, 0);
        std::istringstream in(out.str(), std::ios::binary);
        REQUIRE_THROWS_AS(t.load(in), DbError);
    }
    {   // нарушен порядок ключей: слева лежит большее число
        std::ostringstream out(std::ios::binary);
        writeInt(out, 2);
        writeInt(out, 1);
        writeInt(out, 5);
        writeInt(out, 1);
        writeInt(out, 9);
        writeInt(out, 0);
        writeInt(out, 0);
        writeInt(out, 0);
        std::istringstream in(out.str(), std::ios::binary);
        REQUIRE_THROWS_AS(t.load(in), DbError);
    }
    {   // слишком глубокое дерево
        std::ostringstream out(std::ios::binary);
        writeInt(out, 100);
        for (int i = 0; i < 100; i++)
        {
            writeInt(out, 1);
            writeInt(out, 1000 - i);
        }
        std::istringstream in(out.str(), std::ios::binary);
        REQUIRE_THROWS_AS(t.load(in), DbError);
    }
    REQUIRE(t.size() == 1);        // после всех ошибок дерево не испортилось
    REQUIRE(t.isValid());
}

TEST_CASE("Binary io: numbers and strings", "[binary]")
{
    std::stringstream buf(std::ios::in | std::ios::out | std::ios::binary);
    for (int v : {0, 1, -1, 255, 256, 65536, 2147483647, -2147483647 - 1}) writeInt(buf, v);
    const std::string odd("a\0b", 3);                  // нулевой байт внутри строки
    writeString(buf, odd);
    writeString(buf, "");
    writeString(buf, "Привет, мир");
    for (int v : {0, 1, -1, 255, 256, 65536, 2147483647, -2147483647 - 1}) REQUIRE(readInt(buf) == v);
    REQUIRE(readString(buf) == odd);
    REQUIRE(readString(buf).empty());
    REQUIRE(readString(buf) == "Привет, мир");
    REQUIRE_THROWS_AS(readInt(buf), DbError);          // данные закончились
}

TEST_CASE("Binary io: number is stored little endian", "[binary]")
{
    std::ostringstream out(std::ios::binary);
    writeInt(out, 0x01020304);
    REQUIRE(out.str() == std::string("\x04\x03\x02\x01", 4));
}

// ---------- файл с набором структур ----------

TEST_CASE("File: save and load database", "[file]")
{
    json db = json::object();
    for (const auto& type : TYPES) db[type + "1"] = {{"type", type}, {"data", sampleJson(type)}};
    const std::string path = tempPath("lr3_catch2_db.bin");
    saveBinary(db, path);
    json back = loadBinary(path);
    REQUIRE(back.size() == db.size());
    for (const auto& type : TYPES)
    {
        REQUIRE(back.contains(type + "1"));
        REQUIRE(back[type + "1"]["type"] == type);
    }
    REQUIRE(back["tree1"]["data"] == db["tree1"]["data"]);
    REQUIRE(back["array1"]["data"] == db["array1"]["data"]);
    std::filesystem::remove(path);
}

TEST_CASE("File: empty database", "[file]")
{
    const std::string path = tempPath("lr3_catch2_empty.bin");
    saveBinary(json::object(), path);
    REQUIRE(loadBinary(path).empty());
    std::filesystem::remove(path);
}

TEST_CASE("File: errors on bad files", "[file]")
{
    REQUIRE_THROWS_AS(loadBinary(tempPath("lr3_no_such_file.bin")), DbError);

    const std::string path = tempPath("lr3_catch2_bad.bin");
    auto writeFile = [&](const std::string& bytes)
    {
        std::ofstream f(path, std::ios::binary);
        f << bytes;
    };

    writeFile("");                                         // пустой файл
    REQUIRE_THROWS_AS(loadBinary(path), DbError);
    writeFile("{\"not\":\"binary\"}");                     // чужой формат
    REQUIRE_THROWS_AS(loadBinary(path), DbError);

    {   // неверная версия
        std::ostringstream out(std::ios::binary);
        writeInt(out, FILE_MAGIC);
        writeInt(out, FILE_VERSION + 1);
        writeInt(out, 0);
        writeFile(out.str());
        REQUIRE_THROWS_AS(loadBinary(path), DbError);
    }
    {   // неизвестный тип структуры
        std::ostringstream out(std::ios::binary);
        writeInt(out, FILE_MAGIC);
        writeInt(out, FILE_VERSION);
        writeInt(out, 1);
        writeString(out, "x");
        writeString(out, "banana");
        writeFile(out.str());
        REQUIRE_THROWS_AS(loadBinary(path), DbError);
    }
    {   // одинаковое имя дважды
        std::ostringstream out(std::ios::binary);
        writeInt(out, FILE_MAGIC);
        writeInt(out, FILE_VERSION);
        writeInt(out, 2);
        for (int i = 0; i < 2; i++)
        {
            writeString(out, "same");
            writeString(out, "queue");
            writeInt(out, 0);
        }
        writeFile(out.str());
        REQUIRE_THROWS_AS(loadBinary(path), DbError);
    }
    {   // лишние байты в конце
        json db = json::object();
        db["q"] = {{"type", "queue"}, {"data", json::array()}};
        saveBinary(db, path);
        std::ofstream f(path, std::ios::binary | std::ios::app);
        f << "junk";
        f.close();
        REQUIRE_THROWS_AS(loadBinary(path), DbError);
    }
    std::filesystem::remove(path);
}

TEST_CASE("File: truncated database file throws", "[file]")
{
    json db = json::object();
    db["a"] = {{"type", "array"}, {"data", json::array({"x", "y"})}};
    db["t"] = {{"type", "tree"}, {"data", sampleJson("tree")}};
    const std::string path = tempPath("lr3_catch2_trunc.bin");
    saveBinary(db, path);
    std::ifstream in(path, std::ios::binary);
    std::string full((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    in.close();
    for (size_t len = 0; len < full.size(); len++)
    {
        std::ofstream f(path, std::ios::binary | std::ios::trunc);
        f.write(full.data(), static_cast<std::streamsize>(len));
        f.close();
        REQUIRE_THROWS_AS(loadBinary(path), DbError);
    }
    std::filesystem::remove(path);
}

TEST_CASE("File: bad database is not written", "[file]")
{
    const std::string path = tempPath("lr3_catch2_keep.bin");
    json good = json::object();
    good["q"] = {{"type", "queue"}, {"data", json::array({"keep"})}};
    saveBinary(good, path);

    json bad = json::object();
    bad["x"] = {{"type", "banana"}, {"data", json::array()}};
    REQUIRE_THROWS_AS(saveBinary(bad, path), DbError);                   // неизвестный тип
    REQUIRE(loadBinary(path)["q"]["data"] == json::array({"keep"}));     // старый файл цел

    REQUIRE_THROWS_AS(saveBinary(good, tempPath("lr3_no_such_dir/db.bin")), DbError);   // нельзя создать файл
    std::filesystem::remove(path);
}

// ---------- команды CLI ----------

TEST_CASE("CLI: scenario for every structure", "[cli]")
{
    json db = json::object();
    for (const CliStep& step : cliSteps())
    {
        INFO(step.command);
        REQUIRE(checkStep(db, step).empty());
    }
}

TEST_CASE("CLI: database survives save and load", "[cli]")
{
    json db = json::object();
    for (const char* c : {"MPUSH a one", "FPUSHT f x", "LPUSHT l y", "SPUSH s p", "QPUSH q z", "HADD h k 5", "TINSERT t 7", "TINSERT t 3"})
        runQuiet(db, c);
    const std::string path = tempPath("lr3_catch2_cli.bin");
    saveBinary(db, path);
    json back = loadBinary(path);
    REQUIRE(back.size() == 7);
    REQUIRE(runQuiet(back, "TINSERT t 9"));
    REQUIRE(back["t"]["data"]["key"] == 7);
    std::filesystem::remove(path);
}
