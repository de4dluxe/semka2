#include "array.h"
#include "slist.h"
#include "dlist.h"
#include "queue.h"
#include "stack.h"
#include "hash_table.h"
#include "tree.h"
#include "serialization.h"
#include <cassert>
#include <cstdio>
#include <iostream>
#include <stdexcept>

static void testArray() {
    DynArray a;
    for (int i = 0; i < 12; ++i) a.push(std::to_string(i));
    a.insert(0, "first"); a.insert(a.size(), "last"); a.insert(3, "middle");
    a.set(1, "changed");
    assert(a.get(0) == "first" && a.get(1) == "changed");
    a.erase(0); a.erase(a.size() - 1); a.erase(2);
    assert(a.size() == 12 && a.toJson().size() == 12);
    bool failed = false;
    try { a.get(100); } catch (const DbError&) { failed = true; }
    assert(failed);
    failed = false;
    try { a.insert(a.size() + 1, "bad"); } catch (const DbError&) { failed = true; }
    assert(failed);
}

static void testSList() {
    SList l; std::string v;
    assert(!l.popHead(v) && !l.popTail(v));
    l.pushTail("b"); l.pushHead("a"); l.pushTail("d");
    assert(l.pushAfter("b", "c") && l.pushBefore("a", "start"));
    assert(!l.pushAfter("missing", "x") && !l.pushBefore("missing", "x"));
    assert(l.contains("c") && !l.contains("missing"));
    assert(l.items().size() == 5 && l.get(2) == "b");
    assert(l.delAfter("b", v) && v == "c");
    assert(l.delBefore("b", v) && v == "a");
    assert(!l.delAfter("d", v) && !l.delBefore("start", v));
    assert(l.delValue("start") && !l.delValue("missing"));
    assert(l.popHead(v) && v == "b");
    assert(l.popTail(v) && v == "d");
    assert(!l.popTail(v));
}

static void testDList() {
    DList l; std::string v;
    assert(!l.popHead(v) && !l.popTail(v));
    l.pushHead("b"); l.pushHead("a"); l.pushTail("d");
    assert(l.pushAfter("b", "c") && l.pushBefore("a", "start"));
    assert(!l.pushAfter("none", "x") && !l.pushBefore("none", "x"));
    assert(l.items().size() == 5 && l.itemsReversed().front() == "d");
    assert(l.get(0) == "start" && l.get(4) == "d");
    assert(l.delAfter("b", v) && v == "c");
    assert(l.delBefore("b", v) && v == "a");
    assert(!l.delAfter("d", v) && !l.delBefore("start", v));
    assert(l.delValue("start") && !l.delValue("none"));
    assert(l.popHead(v) && v == "b");
    assert(l.popTail(v) && v == "d");
    assert(!l.popHead(v));
}

static void testQueueStack() {
    Queue q; Stack s; std::string v;
    assert(!q.pop(v) && !q.peek(v) && !s.pop(v) && !s.peek(v));
    q.push("a"); q.push("b");
    assert(q.items().size() == 2 && q.peek(v) && v == "a");
    assert(q.pop(v) && v == "a" && q.pop(v) && v == "b" && !q.pop(v));
    s.push("a"); s.push("b");
    assert(s.fromTop().size() == 2 && s.peek(v) && v == "b");
    assert(s.pop(v) && v == "b" && s.pop(v) && v == "a" && !s.pop(v));
    assert(s.toJson().empty());
}

static void testHashTable() {
    HashTable h;
    h.add("same", 1); h.add("same", 2); h.add("other", 3);
    assert(h.search("same") && *h.get("same") == 2);
    assert(!h.search("absent") && h.get("absent") == nullptr);
    assert(h.remove("other") && !h.remove("absent"));
    for (int i = 0; i < 250; ++i) h.add("key" + std::to_string(i), i);
    assert(h.count() == 251);
    DynArray keys; h.getKeys(keys); assert(keys.size() == 251);
    HashTable restored; restored.fromJson(h.toJson());
    assert(restored.count() == h.count() && *restored.get("key42") == 42);
    bool failed = false;
    try { restored.fromJson(json::object()); } catch (const DbError&) { failed = true; }
    assert(failed);
}

static void testTree() {
    AvlTree t;
    for (int x : {30, 20, 10, 25, 28, 27, 40, 50, 45, 60, 55}) assert(t.insert(x));
    assert(!t.insert(30) && t.find(28) && !t.find(999));
    assert(t.height() <= 5);
    assert(t.traverse(Order::In).size() == 11);
    assert(t.traverse(Order::Pre).size() == 11);
    assert(t.traverse(Order::Post).size() == 11);
    assert(t.traverse(Order::Level).size() == 11);
    assert(!t.draw().empty());
    json saved = t.toJson(); AvlTree restored; restored.fromJson(saved);
    assert(restored.traverse(Order::In) == t.traverse(Order::In));
    assert(t.erase(30) && t.erase(10) && t.erase(60));
    assert(!t.erase(999) && t.traverse(Order::In).size() == 8);
    restored.fromJson(nullptr); assert(restored.height() == 0);
}

static void testSerialization() {
    json source = {{"array", {{"type", "array"}, {"data", {"one", "two"}}}}};
    saveBinary(source, "serialization_test.bin");
    assert(loadBinary("serialization_test.bin") == source);
    std::remove("serialization_test.bin");
    bool failed = false;
    try { loadBinary("file_that_does_not_exist.bin"); } catch (const std::exception&) { failed = true; }
    assert(failed);
    { FILE* f = std::fopen("bad_serialization.bin", "wb"); std::fputs("bad", f); std::fclose(f); }
    failed = false;
    try { loadBinary("bad_serialization.bin"); } catch (const std::exception&) { failed = true; }
    assert(failed); std::remove("bad_serialization.bin");
}

static void testCommandParsing() {
    CmdInfo info{};
    assert(lookupCommand("MPUSH", info) && info.family == Family::Array);
    assert(lookupCommand("TINSERT", info) && info.family == Family::Tree);
    assert(lookupCommand("HADD", info) && info.family == Family::Hash);
    assert(!lookupCommand("UNKNOWN", info));
    Args good("123"); assert(readInt(good, "number") == 123);
    Args bad("12x"); bool failed = false;
    try { readInt(bad, "number"); } catch (const DbError&) { failed = true; }
    assert(failed);
    Args empty(""); failed = false;
    try { readWord(empty, "value"); } catch (const DbError&) { failed = true; }
    assert(failed);
    json db = json::object(); openData(db, "a", "array", true);
    failed = false; try { openData(db, "missing", "array", false); } catch (const DbError&) { failed = true; }
    assert(failed);
    failed = false; try { openData(db, "a", "stack", false); } catch (const DbError&) { failed = true; }
    assert(failed);
}


static void testHandlers() {
    json db = json::object();
    Args a1("one"); assert(handleArray(Cmd::MPUSH, db, "a", a1));
    Args a2("0 zero"); assert(handleArray(Cmd::MINSERT, db, "a", a2));
    Args a3("1"); assert(!handleArray(Cmd::MGET, db, "a", a3));
    Args a4("1 changed"); assert(handleArray(Cmd::MSET, db, "a", a4));
    Args a5(""); assert(!handleArray(Cmd::MLEN, db, "a", a5));
    Args a6(""); assert(!handleArray(Cmd::MPRINT, db, "a", a6));
    Args a7("0"); assert(handleArray(Cmd::MDEL, db, "a", a7));
    bool failed = false; Args a8("-1");
    try { handleArray(Cmd::MGET, db, "a", a8); } catch (const DbError&) { failed = true; }
    assert(failed);

    Args f1("b"); assert(handleSList(Cmd::FPUSHH, db, "f", f1));
    Args f2("d"); assert(handleSList(Cmd::FPUSHT, db, "f", f2));
    Args f3("b c"); assert(handleSList(Cmd::FPUSHA, db, "f", f3));
    Args f4("d e"); assert(handleSList(Cmd::FPUSHB, db, "f", f4));
    Args f4b("z"); assert(handleSList(Cmd::FPUSHT, db, "f", f4b));
    Args f5("c"); assert(!handleSList(Cmd::FFIND, db, "f", f5));
    Args f6("1"); assert(!handleSList(Cmd::FGET, db, "f", f6));
    Args f7(""); assert(!handleSList(Cmd::FPRINT, db, "f", f7));
    Args f8(""); assert(!handleSList(Cmd::FPRINTR, db, "f", f8));
    Args f9("b"); assert(handleSList(Cmd::FDELA, db, "f", f9));
    Args f10("e"); assert(handleSList(Cmd::FDELB, db, "f", f10));
    Args f11("e"); assert(handleSList(Cmd::FDEL, db, "f", f11));
    Args f12(""); assert(handleSList(Cmd::FDELT, db, "f", f12));
    Args f13(""); assert(handleSList(Cmd::FDELH, db, "f", f13));
    failed = false; Args f14("");
    try { handleSList(Cmd::FDELT, db, "f", f14); } catch (const DbError&) { failed = true; }
    assert(failed);

    Args l1("b"); assert(handleDList(Cmd::LPUSHH, db, "l", l1));
    Args l2("d"); assert(handleDList(Cmd::LPUSHT, db, "l", l2));
    Args l3("b c"); assert(handleDList(Cmd::LPUSHA, db, "l", l3));
    Args l4("d e"); assert(handleDList(Cmd::LPUSHB, db, "l", l4));
    Args l4b("z"); assert(handleDList(Cmd::LPUSHT, db, "l", l4b));
    Args l5("c"); assert(!handleDList(Cmd::LFIND, db, "l", l5));
    Args l6("1"); assert(!handleDList(Cmd::LGET, db, "l", l6));
    Args l7(""); assert(!handleDList(Cmd::LPRINT, db, "l", l7));
    Args l8(""); assert(!handleDList(Cmd::LPRINTR, db, "l", l8));
    Args l9("b"); assert(handleDList(Cmd::LDELA, db, "l", l9));
    Args l10("e"); assert(handleDList(Cmd::LDELB, db, "l", l10));
    Args l11("e"); assert(handleDList(Cmd::LDEL, db, "l", l11));
    Args l12(""); assert(handleDList(Cmd::LDELT, db, "l", l12));
    Args l13(""); assert(handleDList(Cmd::LDELH, db, "l", l13));

    Args s1("x"); assert(handleStack(Cmd::SPUSH, db, "s", s1));
    Args s2(""); assert(!handleStack(Cmd::SPEEK, db, "s", s2));
    Args s3(""); assert(!handleStack(Cmd::SPRINT, db, "s", s3));
    Args s4(""); assert(handleStack(Cmd::SPOP, db, "s", s4));
    failed = false; Args s5("");
    try { handleStack(Cmd::SPOP, db, "s", s5); } catch (const DbError&) { failed = true; }
    assert(failed);

    Args q1("x"); assert(handleQueue(Cmd::QPUSH, db, "q", q1));
    Args q2(""); assert(!handleQueue(Cmd::QPEEK, db, "q", q2));
    Args q3(""); assert(!handleQueue(Cmd::QPRINT, db, "q", q3));
    Args q4(""); assert(handleQueue(Cmd::QPOP, db, "q", q4));
    failed = false; Args q5("");
    try { handleQueue(Cmd::QPOP, db, "q", q5); } catch (const DbError&) { failed = true; }
    assert(failed);

    Args h1("alpha 10"); assert(handleHashTable(Cmd::HADD, db, "h", h1));
    Args h2("beta 20"); assert(handleHashTable(Cmd::HADD, db, "h", h2));
    Args h3("alpha"); assert(!handleHashTable(Cmd::HGET, db, "h", h3));
    Args h4("beta"); assert(handleHashTable(Cmd::HDEL, db, "h", h4));
    Args h5(""); assert(!handleHashTable(Cmd::HPRINT, db, "h", h5));
    failed = false; Args h6("missing");
    try { handleHashTable(Cmd::HGET, db, "h", h6); } catch (const DbError&) { failed = true; }
    assert(failed);

    Args t1("10"); assert(handleTree(Cmd::TINSERT, db, "t", t1));
    Args t2("5"); assert(handleTree(Cmd::TINSERT, db, "t", t2));
    Args t3("15"); assert(handleTree(Cmd::TINSERT, db, "t", t3));
    Args t4("10"); assert(!handleTree(Cmd::TFIND, db, "t", t4));
    Args t5("99"); assert(!handleTree(Cmd::ISMEMBER, db, "t", t5));
    Args t6("10"); assert(!handleTree(Cmd::TGET, db, "t", t6));
    Args t7(""); assert(!handleTree(Cmd::TPRINT, db, "t", t7));
    failed = false; Args t8("10");
    try { handleTree(Cmd::TINSERT, db, "t", t8); } catch (const DbError&) { failed = true; }
    assert(failed);
    Args t9("5"); assert(handleTree(Cmd::TDEL, db, "t", t9));
    failed = false; Args t10("5");
    try { handleTree(Cmd::TDEL, db, "t", t10); } catch (const DbError&) { failed = true; }
    assert(failed);
}

int main() {
    testArray(); testSList(); testDList(); testQueueStack(); testHashTable();
    testTree(); testSerialization(); testCommandParsing(); testHandlers();
    std::cout << "All structure tests passed\n";
}
