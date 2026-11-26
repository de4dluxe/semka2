package main

// Тесты на testify: структуры данных, JSON-сериализация и команды CLI.

import (
	"encoding/json"
	"math"
	"math/rand"
	"os"
	"sort"
	"strconv"
	"testing"

	"github.com/stretchr/testify/assert"
	"github.com/stretchr/testify/require"
)

func TestTestifyDynArray(t *testing.T) {
	a := NewDynArray()
	for i := 0; i < 10; i++ {
		a.Push("v" + strconv.Itoa(i)) // массив несколько раз растёт
	}
	a.Insert(0, "first")
	a.Insert(len(a.Items()), "last")
	a.Insert(5, "mid")
	assert.Len(t, a.Items(), 13)
	assert.Equal(t, "first", a.Get(0))
	assert.Equal(t, "mid", a.Get(5))
	assert.Equal(t, "last", a.Get(12))

	a.Set(5, "MID")
	assert.Equal(t, "MID", a.Get(5))
	a.Erase(5)
	a.Erase(0)
	assert.Len(t, a.Items(), 11)
	assert.Equal(t, "v0", a.Get(0))
	assert.Equal(t, "last", a.Get(10))
}

func TestTestifyDynArrayWrongIndex(t *testing.T) {
	a := NewDynArray()
	assert.Panics(t, func() { a.Get(0) })
	assert.Panics(t, func() { a.Set(0, "x") })
	assert.Panics(t, func() { a.Erase(0) })
	assert.Panics(t, func() { a.Insert(1, "x") })
	a.Push("x")
	assert.Panics(t, func() { a.Get(1) })
	assert.Panics(t, func() { a.Get(-1) })
	assert.NotPanics(t, func() { a.Insert(1, "end") }) // вставка в конец разрешена
}

func TestTestifySList(t *testing.T) {
	l := &SList{}
	_, ok := l.PopHead()
	assert.False(t, ok)
	_, ok = l.PopTail()
	assert.False(t, ok)
	assert.False(t, l.PushBefore("x", "y"))
	assert.False(t, l.PushAfter("x", "y"))

	l.PushHead("b")
	assert.True(t, l.PushBefore("b", "a")) // перед головой
	assert.True(t, l.PushAfter("b", "d"))  // после хвоста
	assert.True(t, l.PushBefore("d", "c")) // в середину
	assert.True(t, l.PushAfter("d", "e"))  // хвост должен обновиться
	l.PushTail("f")
	assert.Equal(t, []string{"a", "b", "c", "d", "e", "f"}, l.Items())
	assert.False(t, l.PushBefore("zzz", "q"))
	assert.True(t, l.Contains("c"))
	assert.False(t, l.Contains("zzz"))
	assert.Equal(t, "c", l.Get(2))
	assert.Panics(t, func() { l.Get(6) })
	assert.Panics(t, func() { l.Get(-1) })
}

func TestTestifySListDelete(t *testing.T) {
	l := &SList{}
	for _, s := range []string{"a", "b", "c", "d", "e"} {
		l.PushTail(s)
	}
	v, ok := l.DelAfter("a")
	assert.True(t, ok)
	assert.Equal(t, "b", v)
	v, ok = l.DelBefore("d")
	assert.True(t, ok)
	assert.Equal(t, "c", v)
	assert.Equal(t, []string{"a", "d", "e"}, l.Items())

	v, ok = l.DelBefore("d") // удаляется голова
	assert.True(t, ok)
	assert.Equal(t, "a", v)
	_, ok = l.DelBefore("d") // перед головой ничего нет
	assert.False(t, ok)
	v, ok = l.DelAfter("d") // удаляется хвост
	assert.True(t, ok)
	assert.Equal(t, "e", v)

	l.PushTail("z") // хвост обновлён правильно
	assert.Equal(t, []string{"d", "z"}, l.Items())
	_, ok = l.DelAfter("z")
	assert.False(t, ok)
	_, ok = l.DelAfter("nope")
	assert.False(t, ok)
	_, ok = l.DelBefore("nope")
	assert.False(t, ok)

	assert.True(t, l.DelValue("z"))
	assert.True(t, l.DelValue("d"))
	assert.False(t, l.DelValue("d"))
	assert.Empty(t, l.Items())
}

func TestTestifyDList(t *testing.T) {
	l := &DList{}
	_, ok := l.PopHead()
	assert.False(t, ok)
	_, ok = l.PopTail()
	assert.False(t, ok)

	l.PushHead("b")
	l.PushHead("a")
	l.PushTail("d")
	assert.True(t, l.PushAfter("b", "c"))
	assert.True(t, l.PushAfter("d", "e"))
	assert.True(t, l.PushBefore("a", "0"))
	assert.False(t, l.PushAfter("zz", "q"))
	assert.False(t, l.PushBefore("zz", "q"))
	assert.Equal(t, []string{"0", "a", "b", "c", "d", "e"}, l.Items())
	assert.Equal(t, []string{"e", "d", "c", "b", "a", "0"}, l.ItemsReversed())
}

func TestTestifyDListDelete(t *testing.T) {
	l := &DList{}
	for _, s := range []string{"a", "b", "c", "d", "e"} {
		l.PushTail(s)
	}
	v, ok := l.DelAfter("a")
	assert.True(t, ok)
	assert.Equal(t, "b", v)
	v, ok = l.DelBefore("d")
	assert.True(t, ok)
	assert.Equal(t, "c", v)
	_, ok = l.DelBefore("a")
	assert.False(t, ok)
	_, ok = l.DelAfter("e")
	assert.False(t, ok)
	_, ok = l.DelAfter("zz")
	assert.False(t, ok)
	_, ok = l.DelBefore("zz")
	assert.False(t, ok)

	v, ok = l.PopHead()
	assert.True(t, ok)
	assert.Equal(t, "a", v)
	v, ok = l.PopTail()
	assert.True(t, ok)
	assert.Equal(t, "e", v)
	assert.True(t, l.DelValue("d"))
	assert.False(t, l.DelValue("d"))
	assert.Empty(t, l.Items())
	assert.Empty(t, l.ItemsReversed())
}

func TestTestifyDListGetFromBothEnds(t *testing.T) {
	l := &DList{}
	for i := 0; i < 7; i++ {
		l.PushTail(strconv.Itoa(i))
	}
	for i := 0; i < 7; i++ {
		assert.Equal(t, strconv.Itoa(i), l.Get(i))
	}
	assert.True(t, l.Contains("3"))
	assert.False(t, l.Contains("9"))
	assert.Panics(t, func() { l.Get(7) })
	assert.Panics(t, func() { l.Get(-1) })
}

func TestTestifyStack(t *testing.T) {
	s := &Stack{}
	_, ok := s.Pop()
	assert.False(t, ok)
	_, ok = s.Peek()
	assert.False(t, ok)

	s.Push("1")
	s.Push("2")
	s.Push("3")
	v, ok := s.Peek()
	assert.True(t, ok)
	assert.Equal(t, "3", v)
	v, ok = s.Pop()
	assert.True(t, ok)
	assert.Equal(t, "3", v)
	assert.Equal(t, []string{"2", "1"}, s.FromTop())
}

func TestTestifyQueue(t *testing.T) {
	q := &Queue{}
	_, ok := q.Pop()
	assert.False(t, ok)
	_, ok = q.Peek()
	assert.False(t, ok)

	q.Push("1")
	q.Push("2")
	q.Push("3")
	v, ok := q.Peek()
	assert.True(t, ok)
	assert.Equal(t, "1", v)
	for _, want := range []string{"1", "2", "3"} {
		v, ok = q.Pop()
		assert.True(t, ok)
		assert.Equal(t, want, v)
	}
	_, ok = q.Pop()
	assert.False(t, ok)

	q.Push("again") // после опустошения очередь работает
	assert.Equal(t, []string{"again"}, q.Items())
}

func TestTestifyChainTable(t *testing.T) {
	var table Table = NewChainTable() // работаем через интерфейс
	table.Add("a", 1)
	table.Add("b", 2)
	table.Add("a", 10) // замена значения
	assert.Equal(t, 2, table.Count())
	v, ok := table.Get("a")
	assert.True(t, ok)
	assert.Equal(t, 10, v)
	_, ok = table.Get("zz")
	assert.False(t, ok)
	assert.True(t, table.Remove("a"))
	assert.False(t, table.Remove("a"))
	assert.Equal(t, 1, table.Count())
	assert.ElementsMatch(t, []string{"b"}, table.Keys())
}

func TestTestifyChainTableRehash(t *testing.T) {
	table := NewChainTable()
	for i := 0; i < 200; i++ {
		table.Add("key"+strconv.Itoa(i), i)
	}
	assert.Equal(t, 200, table.Count())
	for i := 0; i < 200; i++ {
		v, ok := table.Get("key" + strconv.Itoa(i))
		assert.True(t, ok)
		assert.Equal(t, i, v)
	}
	for i := 0; i < 200; i += 2 {
		assert.True(t, table.Remove("key"+strconv.Itoa(i)))
	}
	assert.Equal(t, 100, table.Count())
	assert.Len(t, table.Keys(), 100)
}

func TestTestifyChainTableJSON(t *testing.T) {
	table := NewChainTable()
	for i := 0; i < 50; i++ {
		table.Add("key"+strconv.Itoa(i), i*3)
	}
	data, err := json.Marshal(table)
	require.NoError(t, err)

	restored := NewChainTable()
	require.NoError(t, json.Unmarshal(data, restored))
	assert.Equal(t, table.Count(), restored.Count())
	for i := 0; i < 50; i++ {
		v, ok := restored.Get("key" + strconv.Itoa(i))
		assert.True(t, ok)
		assert.Equal(t, i*3, v)
	}
	assert.Error(t, json.Unmarshal([]byte("{"), restored))
	assert.Error(t, json.Unmarshal([]byte(`"text"`), restored))
}

func TestTestifyAVLRotations(t *testing.T) {
	cases := [][]int{{30, 20, 10}, {10, 20, 30}, {30, 10, 20}, {10, 30, 20}}
	for _, keys := range cases {
		tree := &AVLTree{}
		for _, k := range keys {
			assert.True(t, tree.Insert(k))
		}
		assert.Equal(t, 2, tree.Height())
		assert.Equal(t, []int{20, 10, 30}, tree.Traverse("pre")) // корень всегда 20
	}
}

func TestTestifyAVLOrders(t *testing.T) {
	tree := &AVLTree{}
	for _, k := range []int{50, 30, 70, 20, 40, 60, 80} {
		assert.True(t, tree.Insert(k))
	}
	assert.False(t, tree.Insert(40)) // повтор
	assert.True(t, tree.Find(60))
	assert.False(t, tree.Find(65))
	assert.Equal(t, []int{20, 30, 40, 50, 60, 70, 80}, tree.Traverse("in"))
	assert.Equal(t, []int{50, 30, 20, 40, 70, 60, 80}, tree.Traverse("pre"))
	assert.Equal(t, []int{20, 40, 30, 60, 80, 70, 50}, tree.Traverse("post"))
	assert.Equal(t, []int{50, 30, 70, 20, 40, 60, 80}, tree.Traverse("level"))
}

func TestTestifyAVLErase(t *testing.T) {
	tree := &AVLTree{}
	for _, k := range []int{50, 30, 70, 20, 40, 60, 80, 10} {
		tree.Insert(k)
	}
	assert.False(t, tree.Erase(999))
	assert.True(t, tree.Erase(10)) // лист
	assert.True(t, tree.Erase(20))
	assert.True(t, tree.Erase(30)) // один ребёнок
	assert.True(t, tree.Erase(50)) // корень с двумя детьми
	assert.Equal(t, []int{40, 60, 70, 80}, tree.Traverse("in"))
	for _, k := range []int{40, 60, 70, 80} {
		assert.True(t, tree.Erase(k))
	}
	assert.Empty(t, tree.Traverse("in"))
	assert.Equal(t, 0, tree.Height())
}

// tfCheckAVL проверяет высоты и баланс всех узлов.
func tfCheckAVL(n *AVLNode) (int, bool) {
	if n == nil {
		return 0, true
	}
	hl, okLeft := tfCheckAVL(n.Left)
	hr, okRight := tfCheckAVL(n.Right)
	if !okLeft || !okRight {
		return 0, false
	}
	diff := hl - hr
	if diff > 1 || diff < -1 {
		return 0, false
	}
	h := hl + 1
	if hr > hl {
		h = hr + 1
	}
	return h, n.Height == h
}

func TestTestifyAVLRandomOperations(t *testing.T) {
	rng := rand.New(rand.NewSource(12345))
	tree := &AVLTree{}
	ref := map[int]bool{}
	for step := 0; step < 3000; step++ {
		k := rng.Intn(301)
		if rng.Intn(3) != 0 {
			assert.Equal(t, !ref[k], tree.Insert(k))
			ref[k] = true
		} else {
			assert.Equal(t, ref[k], tree.Erase(k))
			delete(ref, k)
		}
	}
	keys := make([]int, 0, len(ref))
	for k := range ref {
		keys = append(keys, k)
	}
	sort.Ints(keys)
	assert.Equal(t, keys, tree.Traverse("in"))

	_, balanced := tfCheckAVL(tree.root)
	assert.True(t, balanced)
	limit := int(1.45*math.Log2(float64(len(keys)+2))) + 1
	assert.LessOrEqual(t, tree.Height(), limit)
}

func TestTestifyAVLJSON(t *testing.T) {
	tree := &AVLTree{}
	for _, k := range []int{5, 3, 8, 1, 4, 7, 9, 2, 6} {
		tree.Insert(k)
	}
	data, err := json.Marshal(tree)
	require.NoError(t, err)

	restored := &AVLTree{}
	require.NoError(t, json.Unmarshal(data, restored))
	assert.Equal(t, tree.Traverse("pre"), restored.Traverse("pre")) // форма дерева та же
	assert.Equal(t, tree.Height(), restored.Height())

	empty, err := json.Marshal(&AVLTree{})
	require.NoError(t, err)
	again := &AVLTree{}
	require.NoError(t, json.Unmarshal(empty, again))
	assert.Empty(t, again.Traverse("in"))
	assert.Error(t, json.Unmarshal([]byte("[1]"), again))
}

// tfStep - одна команда CLI и признак того, что она должна закончиться ошибкой.
type tfStep struct {
	cmd     string
	wantErr bool
}

func TestTestifyCommandScenario(t *testing.T) {
	steps := []tfStep{
		// массив
		{"MPUSH a one", false}, {"MPUSH a two", false}, {"MINSERT a 0 zero", false},
		{"MGET a 1", false}, {"MSET a 1 changed", false}, {"MLEN a", false},
		{"MPRINT a", false}, {"PRINT a", false}, {"MDEL a 0", false},
		{"MGET a 99", true}, {"MGET a -1", true}, {"MGET a abc", true},
		{"MPUSH a", true}, {"MGET nosuch 0", true}, {"SPUSH a z", true},
		// односвязный список
		{"FPUSHH f b", false}, {"FPUSHT f d", false}, {"FPUSHA f b c", false},
		{"FPUSHB f b a", false}, {"FFIND f c", false}, {"FGET f 1", false},
		{"FPRINT f", false}, {"FPRINTR f", false}, {"PRINT f", false},
		{"FDELA f b", false}, {"FDELB f d", false}, {"FDEL f a", false}, {"FDELH f", false},
		{"FGET f 10", true}, {"FDEL f missing", true}, {"FPUSHA f missing b", true},
		// двусвязный список
		{"LPUSHH l b", false}, {"LPUSHT l d", false}, {"LPUSHA l b c", false},
		{"LPUSHB l b a", false}, {"LFIND l c", false}, {"LGET l 1", false},
		{"LPRINT l", false}, {"LPRINTR l", false}, {"PRINT l", false},
		{"LDELA l b", false}, {"LDELB l d", false}, {"LDEL l a", false}, {"LDELH l", false},
		{"LGET l 10", true}, {"LDEL l missing", true}, {"LPUSHA l missing b", true},
		// стек
		{"SPUSH s x", false}, {"SPUSH s y", false}, {"SPEEK s", false},
		{"SPRINT s", false}, {"PRINT s", false}, {"SPOP s", false}, {"SPOP s", false},
		{"SPOP s", true}, {"SPEEK s", true},
		// очередь
		{"QPUSH q x", false}, {"QPUSH q y", false}, {"QPEEK q", false},
		{"QPRINT q", false}, {"PRINT q", false}, {"QPOP q", false}, {"QPOP q", false},
		{"QPEEK q", true},
		// хеш-таблица
		{"HADD h alpha 10", false}, {"HADD h beta 20", false}, {"HADD h alpha 11", false},
		{"HGET h alpha", false}, {"HDEL h beta", false}, {"HPRINT h", false}, {"PRINT h", false},
		{"HGET h missing", true}, {"HDEL h missing", true}, {"HADD h k notanumber", true},
		// АВЛ-дерево
		{"TINSERT t 10", false}, {"TINSERT t 5", false}, {"TINSERT t 15", false},
		{"TFIND t 10", false}, {"TFIND t 99", false}, {"ISMEMBER t 10", false},
		{"TGET t 10", false}, {"TPRINT t", false}, {"PRINT t", false},
		{"TINSERT t 10", true}, {"TDEL t 5", false}, {"TDEL t 5", true},
		{"TGET t 99", true}, {"TINSERT t abc", true}, {"TINSERT t", true},
		// общие ошибки
		{"PRINT nosuch", true}, {"PRINT", true}, {"UNKNOWN x", true}, {"MPUSH", true}, {"", true},
	}

	file := t.TempDir() + "/db.json"
	db := DB{}
	for _, step := range steps {
		errText := execute(db, file, step.cmd)
		if step.wantErr {
			assert.NotEmpty(t, errText, "ожидалась ошибка: %q", step.cmd)
		} else {
			assert.Empty(t, errText, "команда %q", step.cmd)
		}
	}

	assert.Equal(t, []string{"changed", "two"}, openData(db, "a", "array", false))
	assert.Empty(t, openData(db, "f", "flist", false))
	assert.Empty(t, openData(db, "s", "stack", false))
	assert.Empty(t, openData(db, "q", "queue", false))
	value, ok := openHash(db, "h", false).Get("alpha")
	assert.True(t, ok)
	assert.Equal(t, 11, value)
	assert.Equal(t, []int{10, 15}, openTree(db, "t", false).Traverse("in"))

	// файл с результатом читается обратно (текстовый формат JSON)
	raw, err := os.ReadFile(file)
	require.NoError(t, err)
	restored := DB{}
	require.NoError(t, json.Unmarshal(raw, &restored))
	assert.Equal(t, openData(db, "a", "array", false), openData(restored, "a", "array", false))
	assert.Equal(t, []int{10, 15}, openTree(restored, "t", false).Traverse("in"))
}

func TestTestifyJSONFileErrors(t *testing.T) {
	var db DB
	assert.Error(t, json.Unmarshal([]byte("{broken"), &db))
	assert.Panics(t, func() { openData(DB{"x": {Type: "array", Data: []byte("not-json")}}, "x", "array", false) })
	assert.Panics(t, func() { openTree(DB{"x": {Type: "tree", Data: []byte("[1]")}}, "x", false) })
	assert.Panics(t, func() { openHash(DB{"x": {Type: "hash", Data: []byte("5")}}, "x", false) })
}
