package main

import (
	"encoding/json"
	"fmt"
)

// Хеш-таблица с методом цепочек. Ключ - строка, значение - число.

// Table - то, что умеют обе таблицы.
type Table interface {
	Add(key string, value int)
	Get(key string) (int, bool)
	Remove(key string) bool
	Count() int
	Keys() []string
}

// hashKey считает хеш строки: h = (h*base + символ) % size, начиная с start.
func hashKey(key string, base, start, size int) int {
	h := start
	for i := 0; i < len(key); i++ {
		h = (h*base + int(int8(key[i]))) % size
	}
	if h < 0 {
		h += size
	}
	return h
}

// ---------- метод цепочек ----------

type chainNode struct {
	key   string
	value int
	next  *chainNode
}

type ChainTable struct {
	table []*chainNode
	size  int
	count int
}

func NewChainTable() *ChainTable {
	return &ChainTable{table: make([]*chainNode, 11), size: 11}
}

func (t *ChainTable) find(key string) *chainNode {
	for cur := t.table[hashKey(key, 31, 0, t.size)]; cur != nil; cur = cur.next {
		if cur.key == key {
			return cur
		}
	}
	return nil
}

func (t *ChainTable) Get(key string) (int, bool) {
	node := t.find(key)
	if node == nil {
		return 0, false
	}
	return node.value, true
}

func (t *ChainTable) Add(key string, value int) {
	if node := t.find(key); node != nil {
		node.value = value
		return
	}
	if t.count > t.size*2 { // в среднем больше двух элементов в корзине
		t.rehash()
	}
	index := hashKey(key, 31, 0, t.size)
	t.table[index] = &chainNode{key, value, t.table[index]}
	t.count++
}

func (t *ChainTable) Remove(key string) bool {
	index := hashKey(key, 31, 0, t.size)
	var prev *chainNode
	for cur := t.table[index]; cur != nil; cur = cur.next {
		if cur.key == key {
			if prev == nil {
				t.table[index] = cur.next
			} else {
				prev.next = cur.next
			}
			t.count--
			return true
		}
		prev = cur
	}
	return false
}

// rehash: таблица становится больше, все узлы переносятся на новые места.
func (t *ChainTable) rehash() {
	newSize := t.size*2 + 1
	newTable := make([]*chainNode, newSize)
	for i := 0; i < t.size; i++ {
		cur := t.table[i]
		for cur != nil {
			next := cur.next
			index := hashKey(cur.key, 31, 0, newSize)
			cur.next = newTable[index]
			newTable[index] = cur
			cur = next
		}
	}
	t.table = newTable
	t.size = newSize
}

func (t *ChainTable) Count() int {
	return t.count
}

func (t *ChainTable) Keys() []string {
	var keys []string
	for i := 0; i < t.size; i++ {
		for cur := t.table[i]; cur != nil; cur = cur.next {
			keys = append(keys, cur.key)
		}
	}
	return keys
}

var _ Table = (*ChainTable)(nil)

type chainEntry struct {
	Key   string `json:"key"`
	Value int    `json:"value"`
}

func (t *ChainTable) MarshalJSON() ([]byte, error) {
	entries := make([]chainEntry, 0, t.count)
	for i := 0; i < t.size; i++ {
		for node := t.table[i]; node != nil; node = node.next {
			entries = append(entries, chainEntry{Key: node.key, Value: node.value})
		}
	}
	return json.Marshal(entries)
}

func (t *ChainTable) UnmarshalJSON(data []byte) error {
	var entries []chainEntry
	if err := json.Unmarshal(data, &entries); err != nil {
		return err
	}
	*t = *NewChainTable()
	for _, entry := range entries {
		t.Add(entry.Key, entry.Value)
	}
	return nil
}

func openHash(db DB, name string, create bool) *ChainTable {
	entry, ok := db[name]
	if !ok {
		if !create {
			fail("нет структуры %s", name)
		}
		return NewChainTable()
	}
	if entry.Type != "hash" {
		fail("%s это не hash", name)
	}
	table := &ChainTable{}
	if err := json.Unmarshal(entry.Data, table); err != nil {
		fail("в данных %s ошибка: %v", name, err)
	}
	return table
}

func storeHash(db DB, name string, table *ChainTable) {
	raw, err := json.Marshal(table)
	if err != nil {
		fail("не удалось сохранить хеш-таблицу: %v", err)
	}
	db[name] = &Entry{Data: raw, Type: "hash"}
}

func handleHash(cmd string, db DB, name string, args *Args) bool {
	table := openHash(db, name, cmd == "HADD")
	changed := false
	switch cmd {
	case "HADD":
		key := args.Word("ключ")
		value := args.Int("значение")
		table.Add(key, value)
		fmt.Printf("-> %s: %d\n", key, value)
		changed = true
	case "HGET":
		key := args.Word("ключ")
		value, ok := table.Get(key)
		if !ok {
			fail("ключ %s не найден", key)
		}
		fmt.Println("->", value)
	case "HDEL":
		key := args.Word("ключ")
		if !table.Remove(key) {
			fail("ключ %s не найден", key)
		}
		fmt.Println("->", key)
		changed = true
	case "HPRINT":
		if table.Count() == 0 {
			fmt.Println("(пусто)")
		}
		for _, key := range table.Keys() {
			value, _ := table.Get(key)
			fmt.Printf("%s: %d\n", key, value)
		}
	}
	if changed {
		storeHash(db, name, table)
	}
	return changed
}
