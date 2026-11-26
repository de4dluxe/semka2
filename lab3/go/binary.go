package main

import (
	"bytes"
	"encoding/binary"
	"encoding/json"
	"errors"
	"fmt"
	"io"
	"os"
	"sort"
	"strings"
)

// Бинарная сериализация базы. Формат файла тот же, что у версии на C++:
// число занимает 4 байта (младший байт первым), строка записывается как
// длина и затем байты. В начале файла стоят метка формата, версия и число
// структур, дальше для каждой структуры записаны имя, тип и данные.
// Поэтому Go-версия читает файлы C++-версии, и наоборот.

// Метка формата: байты "DSB3".
const fileMagic = 0x33425344

const fileVersion = 1

// Строка длиннее 16 МБ считается признаком испорченного файла.
const maxString = 1 << 24

// Максимальная глубина дерева при чтении файла.
const maxTreeDepth = 64

// Границы ключей при проверке порядка в дереве.
const treeBound = int64(1) << 40

// binError - ошибка записи или разбора бинарных данных. Внутри этого файла
// она передаётся через panic, а на границе функций превращается в error.
type binError string

func binFail(format string, a ...any) {
	panic(binError(fmt.Sprintf(format, a...)))
}

// catchBin превращает panic(binError) в обычную ошибку, остальные паники пробрасывает.
func catchBin(err *error) {
	if r := recover(); r != nil {
		be, ok := r.(binError)
		if !ok {
			panic(r)
		}
		*err = errors.New(string(be))
	}
}

// isBinaryFile: файлы с расширением .bin хранятся в бинарном формате, остальные в JSON.
func isBinaryFile(fileName string) bool {
	return strings.HasSuffix(strings.ToLower(fileName), ".bin")
}

func binWriteInt(buf *bytes.Buffer, v int32) {
	var b [4]byte
	binary.LittleEndian.PutUint32(b[:], uint32(v))
	buf.Write(b[:])
}

func binReadInt(r *bytes.Reader) int32 {
	var b [4]byte
	if _, err := io.ReadFull(r, b[:]); err != nil {
		binFail("файл обрезан: не удалось прочитать число")
	}
	return int32(binary.LittleEndian.Uint32(b[:]))
}

func binReadCount(r *bytes.Reader) int32 {
	n := binReadInt(r)
	if n < 0 {
		binFail("неверное количество элементов в файле")
	}
	return n
}

func binWriteString(buf *bytes.Buffer, s string) {
	binWriteInt(buf, int32(len(s)))
	buf.WriteString(s)
}

func binReadString(r *bytes.Reader) string {
	n := binReadInt(r)
	if n < 0 || n > maxString {
		binFail("неверная длина строки в файле")
	}
	if int(n) > r.Len() {
		binFail("файл обрезан: не удалось прочитать строку")
	}
	b := make([]byte, n)
	if _, err := io.ReadFull(r, b); err != nil {
		binFail("файл обрезан: не удалось прочитать строку")
	}
	return string(b)
}

func binWriteStrings(buf *bytes.Buffer, list []string) {
	binWriteInt(buf, int32(len(list)))
	for _, s := range list {
		binWriteString(buf, s)
	}
}

func binReadStrings(r *bytes.Reader) []string {
	n := binReadCount(r)
	list := make([]string, 0)
	for i := int32(0); i < n; i++ {
		list = append(list, binReadString(r))
	}
	return list
}

func binMarshal(v any) json.RawMessage {
	raw, err := json.Marshal(v)
	if err != nil {
		binFail("не удалось сформировать json: %v", err)
	}
	return raw
}

// binStringsOf достаёт список строк из JSON-данных структуры.
func binStringsOf(data json.RawMessage) []string {
	var items []string
	if err := json.Unmarshal(data, &items); err != nil {
		binFail("неверные данные структуры: %v", err)
	}
	return items
}

// ---- хеш-таблица: количество и пары (ключ, значение) ----

func binWriteHash(buf *bytes.Buffer, data json.RawMessage) {
	table := NewChainTable()
	if err := json.Unmarshal(data, table); err != nil {
		binFail("неверные данные хеш-таблицы: %v", err)
	}
	keys := table.Keys()
	binWriteInt(buf, int32(len(keys)))
	for _, key := range keys {
		value, _ := table.Get(key)
		binWriteString(buf, key)
		binWriteInt(buf, int32(value))
	}
}

func binReadHash(r *bytes.Reader) json.RawMessage {
	n := binReadCount(r)
	table := NewChainTable()
	for i := int32(0); i < n; i++ {
		key := binReadString(r)
		value := binReadInt(r)
		table.Add(key, int(value))
	}
	return binMarshal(table)
}

// ---- АВЛ-дерево: количество узлов и обход в прямом порядке ----
// Для каждого места пишется 0 (пусто) или 1, ключ, левое и правое поддеревья.
// Так форма дерева сохраняется точно.

func countTreeNodes(n *AVLNode) int32 {
	if n == nil {
		return 0
	}
	return 1 + countTreeNodes(n.Left) + countTreeNodes(n.Right)
}

func writeTreeNode(buf *bytes.Buffer, n *AVLNode) {
	if n == nil {
		binWriteInt(buf, 0)
		return
	}
	binWriteInt(buf, 1)
	binWriteInt(buf, int32(n.Key))
	writeTreeNode(buf, n.Left)
	writeTreeNode(buf, n.Right)
}

func binWriteTree(buf *bytes.Buffer, data json.RawMessage) {
	tree := &AVLTree{}
	if err := json.Unmarshal(data, tree); err != nil {
		binFail("неверные данные дерева: %v", err)
	}
	binWriteInt(buf, countTreeNodes(tree.root))
	writeTreeNode(buf, tree.root)
}

func readTreeNode(r *bytes.Reader, depth int, count *int32) *AVLNode {
	if depth > maxTreeDepth {
		binFail("дерево в файле слишком глубокое")
	}
	flag := binReadInt(r)
	if flag == 0 {
		return nil
	}
	if flag != 1 {
		binFail("неверная метка узла в файле")
	}
	n := &AVLNode{Key: int(binReadInt(r)), Height: 1}
	*count++
	n.Left = readTreeNode(r, depth+1, count)
	n.Right = readTreeNode(r, depth+1, count)
	updateHeight(n)
	return n
}

// checkTreeNode проверяет порядок ключей, высоты и баланс; возвращает высоту поддерева.
func checkTreeNode(n *AVLNode, lo, hi int64) (int, bool) {
	if n == nil {
		return 0, true
	}
	key := int64(n.Key)
	if key <= lo || key >= hi {
		return 0, false
	}
	hl, okLeft := checkTreeNode(n.Left, lo, key)
	if !okLeft {
		return 0, false
	}
	hr, okRight := checkTreeNode(n.Right, key, hi)
	if !okRight {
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

func binReadTree(r *bytes.Reader) json.RawMessage {
	expected := binReadCount(r)
	var count int32
	root := readTreeNode(r, 0, &count)
	if count != expected {
		binFail("в файле неверное АВЛ-дерево")
	}
	if _, ok := checkTreeNode(root, -treeBound, treeBound); !ok {
		binFail("в файле неверное АВЛ-дерево")
	}
	return binMarshal(&AVLTree{root: root})
}

// ---- данные одной структуры по её типу ----

func binWritePayload(buf *bytes.Buffer, e *Entry) {
	switch e.Type {
	case "array", "flist", "dlist", "stack", "queue":
		binWriteStrings(buf, binStringsOf(e.Data))
	case "hash":
		binWriteHash(buf, e.Data)
	case "tree":
		binWriteTree(buf, e.Data)
	default:
		binFail("неизвестный тип структуры: %s", e.Type)
	}
}

func binReadPayload(r *bytes.Reader, typ string) json.RawMessage {
	switch typ {
	case "array", "flist", "dlist", "stack", "queue":
		return binMarshal(binReadStrings(r))
	case "hash":
		return binReadHash(r)
	case "tree":
		return binReadTree(r)
	}
	binFail("в файле неизвестный тип структуры: %s", typ)
	return nil
}

// ---- вся база ----

// encodeBinaryBytes превращает базу в байты файла. Имена идут по алфавиту.
func encodeBinaryBytes(db DB) (data []byte, err error) {
	defer catchBin(&err)
	var buf bytes.Buffer
	binWriteInt(&buf, fileMagic)
	binWriteInt(&buf, fileVersion)
	binWriteInt(&buf, int32(len(db)))
	names := make([]string, 0, len(db))
	for name := range db {
		names = append(names, name)
	}
	sort.Strings(names)
	for _, name := range names {
		e := db[name]
		if e == nil {
			binFail("структура %s пуста", name)
		}
		binWriteString(&buf, name)
		binWriteString(&buf, e.Type)
		binWritePayload(&buf, e)
	}
	return buf.Bytes(), nil
}

// decodeBinaryBytes разбирает байты файла; при любой ошибке возвращает error.
func decodeBinaryBytes(data []byte) (db DB, err error) {
	defer catchBin(&err)
	r := bytes.NewReader(data)
	if binReadInt(r) != fileMagic {
		binFail("неверный формат бинарного файла")
	}
	if binReadInt(r) != fileVersion {
		binFail("неподдерживаемая версия файла")
	}
	count := binReadCount(r)
	db = DB{}
	for i := int32(0); i < count; i++ {
		name := binReadString(r)
		typ := binReadString(r)
		if _, dup := db[name]; dup {
			binFail("в файле повторяется имя %s", name)
		}
		db[name] = &Entry{Type: typ, Data: binReadPayload(r, typ)}
	}
	if r.Len() != 0 {
		binFail("лишние данные в конце файла")
	}
	return db, nil
}

// saveBinary записывает базу в файл. Файл не трогается, если база неверная.
func saveBinary(db DB, fileName string) error {
	data, err := encodeBinaryBytes(db)
	if err != nil {
		return err
	}
	if werr := os.WriteFile(fileName, data, 0o644); werr != nil {
		return fmt.Errorf("не удалось записать файл %s", fileName)
	}
	return nil
}

// loadBinary читает базу из файла.
func loadBinary(fileName string) (DB, error) {
	data, err := os.ReadFile(fileName)
	if err != nil {
		return nil, fmt.Errorf("не удалось прочитать файл %s", fileName)
	}
	return decodeBinaryBytes(data)
}
