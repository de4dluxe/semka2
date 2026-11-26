#define BOOST_TEST_MODULE LR3StructuresTest
#include <boost/test/included/unit_test.hpp>
#include <cstdio>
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
#include <algorithm>
#include <memory>
#include <sstream>

BOOST_AUTO_TEST_CASE(DynamicArrayOperations)
{
    DynArray array;
    array.push("one");
    array.push("three");
    array.insert(1, "two");
    BOOST_TEST(array.size() == 3);
    BOOST_TEST(array.get(1) == "two");
    array.set(1, "TWO");
    array.erase(0);
    BOOST_TEST(array.get(0) == "TWO");
    BOOST_CHECK_THROW(array.get(10), DbError);
}

BOOST_AUTO_TEST_CASE(SinglyLinkedListOperations)
{
    SList list;
    std::string value;
    list.pushHead("b");
    list.pushTail("d");
    BOOST_TEST(list.pushAfter("b", "c"));
    BOOST_TEST(list.pushBefore("b", "a"));
    BOOST_TEST(list.items() == std::vector<std::string>({"a", "b", "c", "d"}), boost::test_tools::per_element());
    BOOST_TEST(list.delAfter("b", value));
    BOOST_TEST(value == "c");
    BOOST_TEST(list.popTail(value));
    BOOST_TEST(value == "d");
}

BOOST_AUTO_TEST_CASE(DoublyLinkedListOperations)
{
    DList list;
    std::string value;
    list.pushHead("b");
    list.pushHead("a");
    list.pushTail("c");
    BOOST_TEST(list.items() == std::vector<std::string>({"a", "b", "c"}), boost::test_tools::per_element());
    BOOST_TEST(list.itemsReversed() == std::vector<std::string>({"c", "b", "a"}), boost::test_tools::per_element());
    BOOST_TEST(list.popHead(value));
    BOOST_TEST(value == "a");
    BOOST_TEST(list.popTail(value));
    BOOST_TEST(value == "c");
}

BOOST_AUTO_TEST_CASE(QueueAndStackOperations)
{
    Queue queue;
    Stack stack;
    std::string value;
    BOOST_TEST(!queue.pop(value));
    BOOST_TEST(!stack.pop(value));
    queue.push("first");
    queue.push("second");
    BOOST_TEST(queue.pop(value));
    BOOST_TEST(value == "first");
    stack.push("first");
    stack.push("second");
    BOOST_TEST(stack.pop(value));
    BOOST_TEST(value == "second");
}

BOOST_AUTO_TEST_CASE(ChainingHashTableOperations)
{
    HashTable table;
    table.add("key", 10);
    table.add("key", 20);
    BOOST_TEST(table.search("key"));
    BOOST_TEST(*table.get("key") == 20);
    for (int i = 0; i < 150; ++i) table.add("item" + std::to_string(i), i);
    BOOST_TEST(table.count() == 151);
    HashTable restored;
    restored.fromJson(table.toJson());
    BOOST_TEST(restored.count() == table.count());
    BOOST_TEST(*restored.get("item42") == 42);
    BOOST_TEST(restored.remove("key"));
    BOOST_TEST(!restored.search("key"));
}

BOOST_AUTO_TEST_CASE(AvlTreeOperations)
{
    AvlTree tree;
    for (int key : {30, 20, 10, 25, 28, 27, 40, 50, 45}) BOOST_TEST(tree.insert(key));
    BOOST_TEST(!tree.insert(30));
    BOOST_TEST(tree.find(28) != nullptr);
    BOOST_TEST(tree.find(999) == nullptr);
    BOOST_TEST(tree.height() <= 4);
    BOOST_TEST(tree.erase(30));
    BOOST_TEST(!tree.erase(30));
    BOOST_TEST(tree.traverse(Order::In).size() == 8);
}

BOOST_AUTO_TEST_CASE(BinarySerializationRoundTrip)
{
    const json source = {{"array", {{"type", "array"}, {"data", {"one", "two"}}}}};
    saveBinary(source, "boost_serialization_test.bin");
    BOOST_TEST(loadBinary("boost_serialization_test.bin") == source);
    std::remove("boost_serialization_test.bin");
}

// ---------- общий интерфейс Structure ----------

static const std::vector<std::string> kTypes = {"array", "flist", "dlist", "stack", "queue", "hash", "tree"};

static json sampleFor(const std::string& type)
{
    if (type == "hash") return json::parse(R"([{"key":"x","value":1},{"key":"y","value":-2}])");
    if (type == "tree") return json::parse(R"({"key":2,"left":{"key":1},"right":{"key":3}})");
    return json::parse(R"(["a","b","c"])");
}

BOOST_AUTO_TEST_CASE(FactoryAndBasePointer)
{
    for (const auto& type : kTypes)
    {
        std::unique_ptr<Structure> s = makeStructure(type);
        BOOST_REQUIRE(s != nullptr);
        BOOST_TEST(s->typeName() == type);
        BOOST_TEST(s->empty());
        s->fromJson(sampleFor(type));
        BOOST_TEST(!s->empty());
        BOOST_TEST(s->items().size() == s->size());
        s->clear();
        BOOST_TEST(s->size() == 0u);
    }
    BOOST_TEST(makeStructure("unknown") == nullptr);
}

BOOST_AUTO_TEST_CASE(FromJsonRejectsWrongData)
{
    DynArray array;
    array.push("keep");
    BOOST_CHECK_THROW(array.fromJson(json::parse("5")), DbError);
    BOOST_CHECK_THROW(array.fromJson(json::parse("[1]")), DbError);
    BOOST_TEST(array.size() == 1u);
    HashTable table;
    BOOST_CHECK_THROW(table.fromJson(json::parse("[5]")), DbError);
}

BOOST_AUTO_TEST_CASE(BinaryRoundTripOfEveryStructure)
{
    for (const auto& type : kTypes)
    {
        std::unique_ptr<Structure> a = makeStructure(type);
        a->fromJson(sampleFor(type));
        std::stringstream buffer(std::ios::in | std::ios::out | std::ios::binary);
        a->save(buffer);
        std::unique_ptr<Structure> b = makeStructure(type);
        b->load(buffer);
        std::vector<std::string> ia = a->items();
        std::vector<std::string> ib = b->items();
        std::sort(ia.begin(), ia.end());
        std::sort(ib.begin(), ib.end());
        BOOST_TEST(b->size() == a->size());
        BOOST_TEST(ia == ib, boost::test_tools::per_element());
    }
}

BOOST_AUTO_TEST_CASE(TruncatedBinaryDataThrows)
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
            BOOST_CHECK_THROW(b->load(in), DbError);
        }
    }
}

BOOST_AUTO_TEST_CASE(BrokenTreeIsRejected)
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
    BOOST_CHECK_THROW(tree.load(in), DbError);
    BOOST_TEST(tree.empty());
}

BOOST_AUTO_TEST_CASE(CliScenarioForEveryStructure)
{
    json db = json::object();
    for (const CliStep& step : cliSteps())
    {
        BOOST_TEST_CONTEXT(step.command)
        {
            BOOST_TEST(checkStep(db, step) == "");
        }
    }
}
