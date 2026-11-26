package main

import (
	"encoding/json"
	"os"
	"reflect"
	"testing"
)

func TestDynArray(t *testing.T) {
	a := NewDynArray()
	a.Push("a")
	a.Push("c")
	a.Insert(1, "b")
	a.Set(0, "x")
	a.Erase(2)
	if got := a.Items(); !reflect.DeepEqual(got, []string{"x", "b"}) {
		t.Fatal(got)
	}
}
func TestSList(t *testing.T) {
	var l SList
	l.PushTail("b")
	l.PushHead("a")
	l.PushAfter("b", "c")
	l.PushBefore("b", "x")
	if !reflect.DeepEqual(l.Items(), []string{"a", "x", "b", "c"}) {
		t.Fatal(l.Items())
	}
	if v, ok := l.PopTail(); !ok || v != "c" {
		t.Fatal(v, ok)
	}
	if !l.DelValue("x") || l.Contains("x") {
		t.Fatal(l.Items())
	}
}
func TestDList(t *testing.T) {
	var l DList
	l.PushHead("b")
	l.PushHead("a")
	l.PushTail("c")
	if !reflect.DeepEqual(l.ItemsReversed(), []string{"c", "b", "a"}) {
		t.Fatal(l.ItemsReversed())
	}
	if v, ok := l.PopTail(); !ok || v != "c" {
		t.Fatal(v, ok)
	}
	if !l.DelValue("b") || !reflect.DeepEqual(l.Items(), []string{"a"}) {
		t.Fatal(l.Items())
	}
}
func TestQueueStack(t *testing.T) {
	var q Queue
	q.Push("a")
	q.Push("b")
	if v, _ := q.Pop(); v != "a" {
		t.Fatal(v)
	}
	var s Stack
	s.Push("a")
	s.Push("b")
	if v, _ := s.Pop(); v != "b" {
		t.Fatal(v)
	}
}
func TestChainTable(t *testing.T) {
	h := NewChainTable()
	h.Add("a", 1)
	h.Add("a", 2)
	h.Add("b", 3)
	if v, ok := h.Get("a"); !ok || v != 2 {
		t.Fatal(v, ok)
	}
	for i := 0; i < 100; i++ {
		h.Add(string(rune(1000+i)), i)
	}
	if h.Count() != 102 || !h.Remove("b") || h.Remove("missing") {
		t.Fatal(h.Count())
	}
}
func TestChainTableJSON(t *testing.T) {
	first := NewChainTable()
	first.Add("alpha", 10)
	first.Add("beta", 20)
	raw, err := json.Marshal(first)
	if err != nil {
		t.Fatal(err)
	}
	restored := &ChainTable{}
	if err := json.Unmarshal(raw, restored); err != nil {
		t.Fatal(err)
	}
	if value, ok := restored.Get("alpha"); !ok || value != 10 || restored.Count() != 2 {
		t.Fatal(restored.Keys())
	}
}

func TestAVLTree(t *testing.T) {
	var tr AVLTree
	for _, v := range []int{30, 20, 10, 25, 28, 27, 40, 50, 45} {
		tr.Insert(v)
	}
	if !reflect.DeepEqual(tr.Traverse("in"), []int{10, 20, 25, 27, 28, 30, 40, 45, 50}) {
		t.Fatal(tr.Traverse("in"))
	}
	if tr.Height() > 4 || !tr.Find(28) || tr.Find(999) {
		t.Fatal(tr.Height())
	}
	if !tr.Erase(30) || tr.Erase(30) {
		t.Fatal(tr.Traverse("in"))
	}
}
func BenchmarkDynArrayPush(b *testing.B) {
	for i := 0; i < b.N; i++ {
		a := NewDynArray()
		for j := 0; j < 1000; j++ {
			a.Push("value")
		}
	}
}
func BenchmarkChainTableAdd(b *testing.B) {
	for i := 0; i < b.N; i++ {
		h := NewChainTable()
		for j := 0; j < 1000; j++ {
			h.Add(string(rune(j+1)), j)
		}
	}
}

func TestArrayEdges(t *testing.T) {
	a := NewDynArray()
	for i := 0; i < 12; i++ {
		a.Push(string(rune('a' + i)))
	}
	if a.Get(0) != "a" || a.Get(11) != "l" {
		t.Fatal(a.Items())
	}
	a.Insert(0, "first")
	a.Insert(a.size, "last")
	a.Erase(0)
	a.Erase(a.size - 1)
	if len(a.Items()) != 12 {
		t.Fatal(a.Items())
	}
	mustPanic(t, func() { a.Get(-1) })
	mustPanic(t, func() { a.Insert(a.size+1, "bad") })
}

func TestSListEdges(t *testing.T) {
	var l SList
	if _, ok := l.PopHead(); ok {
		t.Fatal("pop from empty list")
	}
	if _, ok := l.PopTail(); ok {
		t.Fatal("pop tail from empty list")
	}
	if l.PushAfter("missing", "x") || l.PushBefore("missing", "x") {
		t.Fatal("inserted after missing key")
	}
	l.PushHead("a")
	if _, ok := l.PopTail(); !ok || len(l.Items()) != 0 {
		t.Fatal(l.Items())
	}
	l.PushTail("b")
	l.PushTail("c")
	if v, ok := l.DelAfter("b"); !ok || v != "c" {
		t.Fatal(v, ok)
	}
	if v, ok := l.DelBefore("b"); ok {
		t.Fatal(v)
	}
	if l.Get(0) != "b" || l.Contains("missing") {
		t.Fatal(l.Items())
	}
}

func TestDListEdges(t *testing.T) {
	var l DList
	if _, ok := l.PopHead(); ok {
		t.Fatal("pop from empty list")
	}
	if _, ok := l.PopTail(); ok {
		t.Fatal("pop from empty list")
	}
	l.PushTail("a")
	l.PushTail("b")
	if v, ok := l.DelBefore("b"); !ok || v != "a" {
		t.Fatal(v, ok)
	}
	if v, ok := l.DelAfter("b"); ok {
		t.Fatal(v)
	}
	if !reflect.DeepEqual(l.ItemsReversed(), []string{"b"}) {
		t.Fatal(l.ItemsReversed())
	}
}

func TestQueueStackEmpty(t *testing.T) {
	var q Queue
	if _, ok := q.Peek(); ok {
		t.Fatal("peek empty queue")
	}
	if _, ok := q.Pop(); ok {
		t.Fatal("pop empty queue")
	}
	var s Stack
	if _, ok := s.Peek(); ok {
		t.Fatal("peek empty stack")
	}
	if _, ok := s.Pop(); ok {
		t.Fatal("pop empty stack")
	}
}

func TestChainTableEdges(t *testing.T) {
	h := NewChainTable()
	if _, ok := h.Get("none"); ok {
		t.Fatal("found missing key")
	}
	for i := 0; i < 80; i++ {
		h.Add("item", i)
	}
	if v, ok := h.Get("item"); !ok || v != 79 {
		t.Fatal(v, ok)
	}
	keys := h.Keys()
	if len(keys) != 1 || keys[0] != "item" {
		t.Fatal(keys)
	}
	if !h.Remove("item") || h.Count() != 0 {
		t.Fatal(h.Count())
	}
}

func TestAVLOrdersAndEdges(t *testing.T) {
	var tr AVLTree
	if tr.Height() != 0 || tr.Find(1) || tr.Erase(1) {
		t.Fatal("empty tree")
	}
	for _, v := range []int{4, 2, 6, 1, 3, 5, 7} {
		tr.Insert(v)
	}
	if !reflect.DeepEqual(tr.Traverse("pre"), []int{4, 2, 1, 3, 6, 5, 7}) {
		t.Fatal(tr.Traverse("pre"))
	}
	if !reflect.DeepEqual(tr.Traverse("post"), []int{1, 3, 2, 5, 7, 6, 4}) {
		t.Fatal(tr.Traverse("post"))
	}
	if !reflect.DeepEqual(tr.Traverse("level"), []int{4, 2, 6, 1, 3, 5, 7}) {
		t.Fatal(tr.Traverse("level"))
	}
	if !tr.Erase(1) || !tr.Erase(7) || !tr.Erase(4) {
		t.Fatal(tr.Traverse("in"))
	}
}

func TestJSONStorage(t *testing.T) {
	db := DB{}
	store(db, "numbers", "array", []string{"one", "two"})
	got := openData(db, "numbers", "array", false)
	if !reflect.DeepEqual(got, []string{"one", "two"}) {
		t.Fatal(got)
	}
	mustPanic(t, func() { openData(db, "missing", "array", false) })
	mustPanic(t, func() { openData(db, "numbers", "stack", false) })
	mustPanic(t, func() { openData(DB{"bad": {Type: "array", Data: []byte("not-json")}}, "bad", "array", false) })
}

func TestArgs(t *testing.T) {
	a := Args{words: []string{"name", "42"}}
	if a.Word("name") != "name" || a.Int("number") != 42 {
		t.Fatal(a)
	}
	b := Args{words: []string{"-1"}}
	mustPanic(t, func() { b.Index() })
	c := Args{words: []string{"abc"}}
	mustPanic(t, func() { c.Int("number") })
	d := Args{}
	mustPanic(t, func() { d.Word("name") })
}

func mustPanic(t *testing.T, fn func()) {
	t.Helper()
	defer func() {
		if recover() == nil {
			t.Fatal("expected panic")
		}
	}()
	fn()
}

func TestTextSerialization(t *testing.T) {
	db := DB{}
	store(db, "items", "array", []string{"first", "second"})

	data, err := json.MarshalIndent(db, "", "  ")
	if err != nil {
		t.Fatal(err)
	}

	var restored DB
	if err := json.Unmarshal(data, &restored); err != nil {
		t.Fatal(err)
	}
	got := openData(restored, "items", "array", false)
	if !reflect.DeepEqual(got, []string{"first", "second"}) {
		t.Fatal(got)
	}
}

func TestDListOperations(t *testing.T) {
	var l DList
	if l.Contains("x") {
		t.Fatal("empty list contains value")
	}
	if l.PushAfter("x", "a") || l.PushBefore("x", "a") {
		t.Fatal("inserted around missing value")
	}
	l.PushTail("b")
	if !l.PushAfter("b", "d") || !l.PushBefore("b", "a") {
		t.Fatal(l.Items())
	}
	if l.Get(0) != "a" || l.Get(2) != "d" {
		t.Fatal(l.Items())
	}
	if v, ok := l.PopHead(); !ok || v != "a" {
		t.Fatal(v, ok)
	}
	if v, ok := l.DelAfter("b"); !ok || v != "d" {
		t.Fatal(v, ok)
	}
	if !l.Contains("b") || l.Contains("d") {
		t.Fatal(l.Items())
	}
	mustPanic(t, func() { l.Get(-1) })
	mustPanic(t, func() { l.Get(2) })
}

func TestSListOperations(t *testing.T) {
	var l SList
	if l.Contains("x") || l.PushAfter("x", "a") || l.PushBefore("x", "a") {
		t.Fatal("empty list")
	}
	l.PushTail("b")
	l.PushTail("c")
	if v, ok := l.DelBefore("c"); !ok || v != "b" {
		t.Fatal(v, ok)
	}
	l.PushHead("a")
	if v, ok := l.DelAfter("a"); !ok || v != "c" {
		t.Fatal(v, ok)
	}
	if !reflect.DeepEqual(reversed(l.Items()), []string{"a"}) {
		t.Fatal(l.Items())
	}
	if l.Get(0) != "a" {
		t.Fatal(l.Get(0))
	}
	mustPanic(t, func() { l.Get(-1) })
	mustPanic(t, func() { l.Get(1) })
}

func TestQueueItemsAndStackFromTop(t *testing.T) {
	var q Queue
	q.Push("one")
	q.Push("two")
	if !reflect.DeepEqual(q.Items(), []string{"one", "two"}) {
		t.Fatal(q.Items())
	}
	var s Stack
	s.Push("one")
	s.Push("two")
	if !reflect.DeepEqual(s.FromTop(), []string{"two", "one"}) {
		t.Fatal(s.FromTop())
	}
}

func TestArrayPrint(t *testing.T) {
	a := NewDynArray()
	a.Print()
	a.Push("value")
	a.Print()
}

func TestCommandHelpers(t *testing.T) {
	if boolText(true) != "TRUE" || boolText(false) != "FALSE" {
		t.Fatal("boolText")
	}
	db := DB{}
	store(db, "items", "array", []string{"a", "b"})
	if got := openData(db, "items", "array", false); !reflect.DeepEqual(got, []string{"a", "b"}) {
		t.Fatal(got)
	}
	mustPanic(t, func() { openData(db, "missing", "array", false) })
	mustPanic(t, func() { openData(db, "items", "stack", false) })
	mustPanic(t, func() { openData(DB{"bad": {Type: "array", Data: []byte("bad")}}, "bad", "array", false) })
}

func TestCommandHandlers(t *testing.T) {
	file := t.TempDir() + "/db.json"
	db := DB{}
	commandsToRun := []string{
		"MPUSH a one", "MINSERT a 0 zero", "MGET a 0", "MSET a 1 changed", "MLEN a", "MPRINT a", "MDEL a 0",
		"FPUSHH f b", "FPUSHT f d", "FPUSHA f b c", "FPUSHB f b a", "FFIND f c", "FGET f 1", "FPRINT f", "FPRINTR f", "FDELA f b", "FDELB f d", "FDEL f a", "FDELH f",
		"LPUSHH l b", "LPUSHT l d", "LPUSHA l b c", "LPUSHB l b a", "LFIND l c", "LGET l 1", "LPRINT l", "LPRINTR l", "LDELA l b", "LDELB l d", "LDEL l a", "LDELH l",
		"SPUSH s one", "SPUSH s two", "SPEEK s", "SPRINT s", "SPOP s",
		"QPUSH q one", "QPUSH q two", "QPEEK q", "QPRINT q", "QPOP q",
		"HADD h alpha 10", "HADD h beta 20", "HGET h alpha", "HPRINT h", "HDEL h beta", "PRINT h",
		"PRINT a",
	}
	for _, cmd := range commandsToRun {
		if err := execute(db, file, cmd); err != "" {
			t.Fatalf("%q: %s", cmd, err)
		}
	}
	if got := openData(db, "a", "array", false); !reflect.DeepEqual(got, []string{"changed"}) {
		t.Fatal(got)
	}
	if got := openData(db, "f", "flist", false); len(got) != 0 {
		t.Fatal(got)
	}
	if got := openData(db, "l", "dlist", false); len(got) != 0 {
		t.Fatal(got)
	}
	if got := openData(db, "s", "stack", false); !reflect.DeepEqual(got, []string{"one"}) {
		t.Fatal(got)
	}
	if got := openData(db, "q", "queue", false); !reflect.DeepEqual(got, []string{"two"}) {
		t.Fatal(got)
	}
	hash := openHash(db, "h", false)
	if value, ok := hash.Get("alpha"); !ok || value != 10 || hash.Count() != 1 {
		t.Fatal(hash.Keys())
	}
}

func TestCommandErrorsAndStorage(t *testing.T) {
	db := DB{}
	file := t.TempDir() + "/db.json"
	for _, cmd := range []string{"", "UNKNOWN x", "MPUSH", "MGET absent 0", "MGET x -1"} {
		if execute(db, file, cmd) == "" {
			t.Fatalf("expected error for %q", cmd)
		}
	}
	if err := execute(db, file, "MPUSH x value"); err != "" {
		t.Fatal(err)
	}
	if _, err := os.Stat(file); err != nil {
		t.Fatal(err)
	}
	if err := execute(db, file, "PRINT x"); err != "" {
		t.Fatal(err)
	}
	for _, cmd := range []string{"TINSERT tree 30", "TINSERT tree 20", "TINSERT tree 10", "TINSERT tree 25", "TFIND tree 20", "TGET tree 20", "TPRINT tree", "TDEL tree 10", "PRINT tree"} {
		if err := execute(db, file, cmd); err != "" {
			t.Fatalf("%q: %s", cmd, err)
		}
	}
	restored := DB{}
	raw, err := os.ReadFile(file)
	if err != nil || json.Unmarshal(raw, &restored) != nil {
		t.Fatal("tree JSON was not saved")
	}
	tr := openTree(restored, "tree", false)
	if !reflect.DeepEqual(tr.Traverse("in"), []int{20, 25, 30}) {
		t.Fatal(tr.Traverse("in"))
	}
	if err := execute(db, file, "FDELT absent"); err == "" {
		t.Fatal("expected empty-list error")
	}
	if err := execute(db, file, "QPOP absent"); err == "" {
		t.Fatal("expected missing-queue error")
	}
	if err := execute(db, file, "SPOP absent"); err == "" {
		t.Fatal("expected missing-stack error")
	}
}

func TestCommandListAndPrintErrors(t *testing.T) {
	db := DB{}
	file := t.TempDir() + "/db.json"
	if err := execute(db, file, "FPUSHT f a"); err != "" {
		t.Fatal(err)
	}
	if err := execute(db, file, "LPUSHT l a"); err != "" {
		t.Fatal(err)
	}
	if err := execute(db, file, "QPUSH q a"); err != "" {
		t.Fatal(err)
	}
	if err := execute(db, file, "SPUSH s a"); err != "" {
		t.Fatal(err)
	}
	cases := []string{
		"FPUSHA f missing b", "FPUSHA f missing b", "FPUSHB f missing b", "FDELA f missing", "FDELB f a", "FGET f 10", "FDEL f missing",
		"LPUSHA l missing b", "LPUSHB l missing b", "LDELA l missing", "LDELB l a", "LGET l 10", "LDEL l missing",
		"QPEEK q", "SPEEK s", "PRINT missing",
	}
	if err := execute(db, file, "QPOP q"); err != "" {
		t.Fatal(err)
	}
	if err := execute(db, file, "SPOP s"); err != "" {
		t.Fatal(err)
	}
	for _, cmd := range cases {
		if err := execute(db, file, cmd); err == "" {
			t.Errorf("expected error for %q", cmd)
		}
	}
	if err := execute(db, file, "PRINT f"); err != "" {
		t.Fatal(err)
	}
	if err := execute(db, file, "PRINT l"); err != "" {
		t.Fatal(err)
	}
	if err := execute(db, file, "PRINT q"); err != "" {
		t.Fatal(err)
	}
	if err := execute(db, file, "PRINT s"); err != "" {
		t.Fatal(err)
	}
}

func BenchmarkSListPushTail(b *testing.B) {
	for i := 0; i < b.N; i++ {
		var list SList
		for j := 0; j < 1000; j++ {
			list.PushTail("value")
		}
	}
}

func BenchmarkDListPushTail(b *testing.B) {
	for i := 0; i < b.N; i++ {
		var list DList
		for j := 0; j < 1000; j++ {
			list.PushTail("value")
		}
	}
}

func BenchmarkQueuePush(b *testing.B) {
	for i := 0; i < b.N; i++ {
		var q Queue
		for j := 0; j < 1000; j++ {
			q.Push("value")
		}
	}
}

func BenchmarkStackPush(b *testing.B) {
	for i := 0; i < b.N; i++ {
		var stack Stack
		for j := 0; j < 1000; j++ {
			stack.Push("value")
		}
	}
}

func BenchmarkAVLInsert(b *testing.B) {
	for i := 0; i < b.N; i++ {
		var tree AVLTree
		for j := 0; j < 1000; j++ {
			tree.Insert(j)
		}
	}
}
