#include <gtest/gtest.h>
#include <algorithm>
#include <cstdio>
#include <fstream>
#include <string>
#include <vector>
#include "array.h"
#include "slist.h"
#include "dlist.h"
#include "queue.h"
#include "stack.h"
#include "hash_table.h"
#include "tree.h"
#include "serialization.h"
#include "structure.h"
#include "binary_io.h"
#include "cli_scenario.h"
#include <memory>
#include <sstream>

TEST(DynArrayTest, BasicOperations)
{
    DynArray array;
    array.push("one");
    array.push("three");
    array.insert(1, "two");
    EXPECT_EQ(array.size(), 3);
    EXPECT_EQ(array.get(1), "two");
    array.set(1, "TWO");
    EXPECT_EQ(array.get(1), "TWO");
    array.erase(0);
    EXPECT_EQ(array.get(0), "TWO");
}

TEST(DynArrayTest, InvalidIndex)
{
    DynArray array;
    EXPECT_THROW(array.get(0), DbError);
    EXPECT_THROW(array.insert(1, "x"), DbError);
}

TEST(SListTest, InsertDeleteAndOrder)
{
    SList list;
    list.pushHead("b");
    list.pushTail("d");
    EXPECT_TRUE(list.pushAfter("b", "c"));
    EXPECT_TRUE(list.pushBefore("b", "a"));
    EXPECT_EQ(list.items(), (std::vector<std::string>{"a", "b", "c", "d"}));
    std::string value;
    EXPECT_TRUE(list.delAfter("b", value));
    EXPECT_EQ(value, "c");
    EXPECT_TRUE(list.popTail(value));
    EXPECT_EQ(value, "d");
    EXPECT_FALSE(list.pushAfter("missing", "x"));
}

TEST(DListTest, ForwardAndReverseOrder)
{
    DList list;
    list.pushHead("b");
    list.pushHead("a");
    list.pushTail("c");
    EXPECT_EQ(list.items(), (std::vector<std::string>{"a", "b", "c"}));
    EXPECT_EQ(list.itemsReversed(), (std::vector<std::string>{"c", "b", "a"}));
    std::string value;
    EXPECT_TRUE(list.popHead(value));
    EXPECT_EQ(value, "a");
    EXPECT_TRUE(list.popTail(value));
    EXPECT_EQ(value, "c");
    EXPECT_EQ(list.size(), 1);
}

TEST(QueueTest, FirstInFirstOut)
{
    Queue queue;
    std::string value;
    EXPECT_FALSE(queue.pop(value));
    queue.push("first");
    queue.push("second");
    EXPECT_TRUE(queue.peek(value));
    EXPECT_EQ(value, "first");
    EXPECT_TRUE(queue.pop(value));
    EXPECT_EQ(value, "first");
    EXPECT_TRUE(queue.pop(value));
    EXPECT_EQ(value, "second");
    EXPECT_FALSE(queue.pop(value));
}

TEST(StackTest, LastInFirstOut)
{
    Stack stack;
    std::string value;
    EXPECT_FALSE(stack.peek(value));
    stack.push("first");
    stack.push("second");
    EXPECT_TRUE(stack.pop(value));
    EXPECT_EQ(value, "second");
    EXPECT_TRUE(stack.peek(value));
    EXPECT_EQ(value, "first");
}

TEST(HashTableTest, AddUpdateFindAndRemove)
{
    HashTable table;
    table.add("key", 10);
    ASSERT_NE(table.get("key"), nullptr);
    EXPECT_EQ(*table.get("key"), 10);
    table.add("key", 20);
    EXPECT_EQ(*table.get("key"), 20);
    EXPECT_TRUE(table.search("key"));
    EXPECT_TRUE(table.remove("key"));
    EXPECT_FALSE(table.search("key"));
    EXPECT_FALSE(table.remove("absent"));
}

TEST(HashTableTest, RehashKeepsValues)
{
    HashTable table;
    for (int i = 0; i < 150; ++i)
        table.add("key" + std::to_string(i), i);
    EXPECT_EQ(table.count(), 150);
    for (int i = 0; i < 150; ++i) {
        int* value = table.get("key" + std::to_string(i));
        ASSERT_NE(value, nullptr);
        EXPECT_EQ(*value, i);
    }
}

TEST(HashTableTest, JsonRestore)
{
    HashTable first;
    first.add("alpha", 10);
    first.add("beta", 20);
    HashTable second;
    second.fromJson(first.toJson());
    ASSERT_NE(second.get("alpha"), nullptr);
    EXPECT_EQ(*second.get("alpha"), 10);
    EXPECT_EQ(second.count(), 2);
}

TEST(AvlTreeTest, InsertEraseFindAndTraversal)
{
    AvlTree tree;
    for (int key : {30, 20, 10, 25, 28, 27, 40, 50, 45})
        EXPECT_TRUE(tree.insert(key));
    EXPECT_FALSE(tree.insert(30));
    EXPECT_NE(tree.find(28), nullptr);
    EXPECT_EQ(tree.find(999), nullptr);
    EXPECT_TRUE(tree.height() <= 4);
    EXPECT_TRUE(tree.erase(30));
    EXPECT_FALSE(tree.erase(30));
    EXPECT_EQ(tree.traverse(Order::In).size(), 8);
}

TEST(AvlTreeTest, JsonRestore)
{
    AvlTree first;
    first.insert(8);
    first.insert(4);
    first.insert(12);
    json saved = first.toJson();
    AvlTree second;
    second.fromJson(saved);
    EXPECT_EQ(second.traverse(Order::In), (std::vector<int>{4, 8, 12}));
}

TEST(BinarySerializationTest, SavesAndLoadsData)
{
    json source = {{"sample", {{"type", "array"}, {"data", {"a", "b"}}}}};
    saveBinary(source, "gtest_serialization.bin");
    EXPECT_EQ(loadBinary("gtest_serialization.bin"), source);
    std::remove("gtest_serialization.bin");
}

TEST(BinarySerializationTest, MissingFileThrows)
{
    EXPECT_THROW(loadBinary("file_that_does_not_exist.bin"), DbError);
}

TEST(BinarySerializationTest, WrongSignatureThrows)
{
    const char data[] = "wrong-format";
    std::ofstream file("gtest_bad_serialization.bin", std::ios::binary);
    file.write(data, sizeof(data));
    file.close();
    EXPECT_THROW(loadBinary("gtest_bad_serialization.bin"), DbError);
    std::remove("gtest_bad_serialization.bin");
}

// ---------- общий интерфейс Structure ----------

namespace
{
const std::vector<std::string> kTypes = {"array", "flist", "dlist", "stack", "queue", "hash", "tree"};

json sampleFor(const std::string& type)
{
    if (type == "hash") return json::parse(R"([{"key":"x","value":1},{"key":"y","value":-2}])");
    if (type == "tree") return json::parse(R"({"key":2,"left":{"key":1},"right":{"key":3}})");
    return json::parse(R"(["a","b","c"])");
}
}  // namespace

TEST(StructureTest, FactoryCreatesEveryType)
{
    for (const auto& type : kTypes)
    {
        std::unique_ptr<Structure> s = makeStructure(type);
        ASSERT_TRUE(s != nullptr);
        EXPECT_EQ(s->typeName(), type);
        EXPECT_TRUE(s->empty());
    }
    EXPECT_TRUE(makeStructure("unknown") == nullptr);
}

TEST(StructureTest, WorksThroughBasePointer)
{
    for (const auto& type : kTypes)
    {
        std::unique_ptr<Structure> s = makeStructure(type);
        s->fromJson(sampleFor(type));
        EXPECT_FALSE(s->empty());
        EXPECT_EQ(s->items().size(), s->size());
        s->clear();
        EXPECT_EQ(s->size(), 0u);
    }
}

TEST(StructureTest, FromJsonRejectsWrongData)
{
    DynArray array;
    array.push("keep");
    EXPECT_THROW(array.fromJson(json::parse("5")), DbError);
    EXPECT_THROW(array.fromJson(json::parse("[1]")), DbError);
    EXPECT_EQ(array.size(), 1u);
    HashTable table;
    EXPECT_THROW(table.fromJson(json::parse("[5]")), DbError);
}

// ---------- бинарная сериализация ----------

TEST(BinaryTest, RoundTripOfEveryStructure)
{
    for (const auto& type : kTypes)
    {
        std::unique_ptr<Structure> a = makeStructure(type);
        a->fromJson(sampleFor(type));
        std::stringstream buffer(std::ios::in | std::ios::out | std::ios::binary);
        a->save(buffer);
        std::unique_ptr<Structure> b = makeStructure(type);
        b->load(buffer);
        EXPECT_EQ(b->size(), a->size());
        std::vector<std::string> ia = a->items();
        std::vector<std::string> ib = b->items();
        std::sort(ia.begin(), ia.end());
        std::sort(ib.begin(), ib.end());
        EXPECT_EQ(ia, ib);
    }
}

TEST(BinaryTest, TruncatedDataThrows)
{
    for (const auto& type : kTypes)
    {
        std::unique_ptr<Structure> a = makeStructure(type);
        a->fromJson(sampleFor(type));
        std::ostringstream out(std::ios::binary);
        a->save(out);
        const std::string full = out.str();
        for (size_t len = 0; len < full.size(); len++)
        {
            std::istringstream in(full.substr(0, len), std::ios::binary);
            std::unique_ptr<Structure> b = makeStructure(type);
            EXPECT_THROW(b->load(in), DbError);
        }
    }
}

TEST(BinaryTest, BrokenTreeIsRejected)
{
    std::ostringstream out(std::ios::binary);
    writeInt(out, 2);
    writeInt(out, 1);
    writeInt(out, 5);
    writeInt(out, 1);
    writeInt(out, 9);   // слева лежит число больше корня
    for (int i = 0; i < 3; i++) writeInt(out, 0);
    std::istringstream in(out.str(), std::ios::binary);
    AvlTree tree;
    EXPECT_THROW(tree.load(in), DbError);
    EXPECT_TRUE(tree.empty());
}

TEST(BinaryTest, StringsAndNumbers)
{
    std::stringstream buffer(std::ios::in | std::ios::out | std::ios::binary);
    writeInt(buffer, -123456);
    writeString(buffer, "Привет");
    EXPECT_EQ(readInt(buffer), -123456);
    EXPECT_EQ(readString(buffer), "Привет");
    EXPECT_THROW(readInt(buffer), DbError);
}

// ---------- команды CLI ----------

TEST(CliTest, ScenarioForEveryStructure)
{
    json db = json::object();
    for (const CliStep& step : cliSteps())
    {
        SCOPED_TRACE(step.command);
        EXPECT_EQ(checkStep(db, step), "");
    }
}
