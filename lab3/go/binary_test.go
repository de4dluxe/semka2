package main

// Тесты бинарной сериализации (testify).

import (
	"bytes"
	"encoding/json"
	"os"
	"testing"

	"github.com/stretchr/testify/assert"
	"github.com/stretchr/testify/require"
)

// tfBinSampleDB собирает базу со всеми семью типами структур.
func tfBinSampleDB(t *testing.T) DB {
	t.Helper()
	table := NewChainTable()
	table.Add("k", 5)
	table.Add("j", -1)
	hashData, err := json.Marshal(table)
	require.NoError(t, err)

	tree := &AVLTree{}
	for _, k := range []int{5, 3, 8, 1, 4} {
		tree.Insert(k)
	}
	treeData, err := json.Marshal(tree)
	require.NoError(t, err)

	return DB{
		"a": {Type: "array", Data: json.RawMessage(`["x","yy"]`)},
		"f": {Type: "flist", Data: json.RawMessage(`["1","2","3"]`)},
		"l": {Type: "dlist", Data: json.RawMessage(`["p"]`)},
		"s": {Type: "stack", Data: json.RawMessage(`["bottom","top"]`)},
		"q": {Type: "queue", Data: json.RawMessage(`[]`)},
		"h": {Type: "hash", Data: hashData},
		"t": {Type: "tree", Data: treeData},
	}
}

// tfBinHeader записывает заголовок файла с заданным числом структур.
func tfBinHeader(count int32) *bytes.Buffer {
	var buf bytes.Buffer
	binWriteInt(&buf, fileMagic)
	binWriteInt(&buf, fileVersion)
	binWriteInt(&buf, count)
	return &buf
}

// tfBinTreeFile собирает файл с одной структурой-деревом; содержимое дерева задаёт build.
func tfBinTreeFile(build func(buf *bytes.Buffer)) []byte {
	buf := tfBinHeader(1)
	binWriteString(buf, "t")
	binWriteString(buf, "tree")
	build(buf)
	return buf.Bytes()
}

func TestTestifyBinaryRoundTrip(t *testing.T) {
	db := tfBinSampleDB(t)
	data, err := encodeBinaryBytes(db)
	require.NoError(t, err)

	back, err := decodeBinaryBytes(data)
	require.NoError(t, err)
	require.Len(t, back, len(db))
	for _, name := range []string{"a", "f", "l", "s", "q"} {
		assert.Equal(t, db[name].Type, back[name].Type)
		assert.JSONEq(t, string(db[name].Data), string(back[name].Data), name)
	}

	assert.Equal(t, "hash", back["h"].Type)
	table := NewChainTable()
	require.NoError(t, json.Unmarshal(back["h"].Data, table))
	assert.Equal(t, 2, table.Count())
	value, ok := table.Get("j")
	assert.True(t, ok)
	assert.Equal(t, -1, value)

	assert.Equal(t, "tree", back["t"].Type)
	restored := &AVLTree{}
	require.NoError(t, json.Unmarshal(back["t"].Data, restored))
	original := &AVLTree{}
	require.NoError(t, json.Unmarshal(db["t"].Data, original))
	assert.Equal(t, original.Traverse("pre"), restored.Traverse("pre")) // форма дерева та же
}

// Файл Go-версии совпадает побайтно с файлом C++-версии (команды SPUSH s a, SPUSH s b).
func TestTestifyBinaryMatchesCppLayout(t *testing.T) {
	db := DB{"s": {Type: "stack", Data: json.RawMessage(`["a","b"]`)}}
	data, err := encodeBinaryBytes(db)
	require.NoError(t, err)
	want := []byte{
		0x44, 0x53, 0x42, 0x33, 0x01, 0x00, 0x00, 0x00, 0x01, 0x00, 0x00, 0x00,
		0x01, 0x00, 0x00, 0x00, 0x73,
		0x05, 0x00, 0x00, 0x00, 0x73, 0x74, 0x61, 0x63, 0x6b,
		0x02, 0x00, 0x00, 0x00,
		0x01, 0x00, 0x00, 0x00, 0x61,
		0x01, 0x00, 0x00, 0x00, 0x62,
	}
	assert.Equal(t, want, data)
}

func TestTestifyBinaryTruncated(t *testing.T) {
	data, err := encodeBinaryBytes(tfBinSampleDB(t))
	require.NoError(t, err)
	for n := 0; n < len(data); n++ {
		_, err := decodeBinaryBytes(data[:n])
		assert.Error(t, err, "обрезано до %d байт", n)
	}
}

func TestTestifyBinaryBadHeader(t *testing.T) {
	_, err := decodeBinaryBytes([]byte("not a database at all"))
	assert.Error(t, err)

	var badVersion bytes.Buffer
	binWriteInt(&badVersion, fileMagic)
	binWriteInt(&badVersion, fileVersion+1)
	binWriteInt(&badVersion, 0)
	_, err = decodeBinaryBytes(badVersion.Bytes())
	assert.Error(t, err)

	_, err = decodeBinaryBytes(tfBinHeader(-1).Bytes())
	assert.Error(t, err)

	empty, err := decodeBinaryBytes(tfBinHeader(0).Bytes())
	require.NoError(t, err)
	assert.Empty(t, empty)
}

func TestTestifyBinaryBadEntries(t *testing.T) {
	unknown := tfBinHeader(1)
	binWriteString(unknown, "x")
	binWriteString(unknown, "banana")
	_, err := decodeBinaryBytes(unknown.Bytes())
	assert.Error(t, err)

	duplicate := tfBinHeader(2)
	for i := 0; i < 2; i++ {
		binWriteString(duplicate, "same")
		binWriteString(duplicate, "queue")
		binWriteInt(duplicate, 0)
	}
	_, err = decodeBinaryBytes(duplicate.Bytes())
	assert.Error(t, err)

	good, err := encodeBinaryBytes(tfBinSampleDB(t))
	require.NoError(t, err)
	_, err = decodeBinaryBytes(append(good, []byte("junk")...))
	assert.Error(t, err)

	tooLong := tfBinHeader(1)
	binWriteInt(tooLong, 1<<30) // длина имени больше допустимой
	_, err = decodeBinaryBytes(tooLong.Bytes())
	assert.Error(t, err)
}

func TestTestifyBinaryBrokenTree(t *testing.T) {
	valid := tfBinTreeFile(func(buf *bytes.Buffer) {
		binWriteInt(buf, 1) // один узел
		binWriteInt(buf, 1)
		binWriteInt(buf, 10)
		binWriteInt(buf, 0)
		binWriteInt(buf, 0)
	})
	_, err := decodeBinaryBytes(valid)
	assert.NoError(t, err)

	badFlag := tfBinTreeFile(func(buf *bytes.Buffer) {
		binWriteInt(buf, 1)
		binWriteInt(buf, 7) // метка узла может быть только 0 или 1
	})
	_, err = decodeBinaryBytes(badFlag)
	assert.Error(t, err)

	wrongCount := tfBinTreeFile(func(buf *bytes.Buffer) {
		binWriteInt(buf, 5) // в заголовке пять узлов, а на самом деле один
		binWriteInt(buf, 1)
		binWriteInt(buf, 10)
		binWriteInt(buf, 0)
		binWriteInt(buf, 0)
	})
	_, err = decodeBinaryBytes(wrongCount)
	assert.Error(t, err)

	wrongOrder := tfBinTreeFile(func(buf *bytes.Buffer) {
		binWriteInt(buf, 2)
		binWriteInt(buf, 1)
		binWriteInt(buf, 5)
		binWriteInt(buf, 1) // слева от корня лежит большее число
		binWriteInt(buf, 9)
		binWriteInt(buf, 0)
		binWriteInt(buf, 0)
		binWriteInt(buf, 0)
	})
	_, err = decodeBinaryBytes(wrongOrder)
	assert.Error(t, err)

	tooDeep := tfBinTreeFile(func(buf *bytes.Buffer) {
		binWriteInt(buf, 100)
		for i := 0; i < 100; i++ {
			binWriteInt(buf, 1)
			binWriteInt(buf, int32(1000-i))
		}
	})
	_, err = decodeBinaryBytes(tooDeep)
	assert.Error(t, err)
}

func TestTestifyBinaryFile(t *testing.T) {
	dir := t.TempDir()
	file := dir + "/db.bin"
	db := tfBinSampleDB(t)
	require.NoError(t, saveBinary(db, file))

	back, err := loadBinary(file)
	require.NoError(t, err)
	assert.Len(t, back, len(db))

	_, err = loadBinary(dir + "/missing.bin")
	assert.Error(t, err)

	require.NoError(t, os.WriteFile(file, []byte("garbage"), 0o644))
	_, err = loadBinary(file)
	assert.Error(t, err)

	assert.Error(t, saveBinary(db, dir+"/no/such/dir/db.bin"))

	bad := DB{"x": {Type: "banana", Data: json.RawMessage(`[]`)}}
	badFile := dir + "/bad.bin"
	assert.Error(t, saveBinary(bad, badFile))
	_, statErr := os.Stat(badFile)
	assert.True(t, os.IsNotExist(statErr)) // неверная база не записывается
}

func TestTestifyBinaryCommandFlow(t *testing.T) {
	file := t.TempDir() + "/db.bin"
	db := DB{}
	for _, cmd := range []string{"SPUSH s hello", "SPUSH s world", "HADD h key 7", "TINSERT t 4", "TINSERT t 2"} {
		assert.Empty(t, execute(db, file, cmd), cmd)
	}

	raw, err := os.ReadFile(file)
	require.NoError(t, err)
	require.GreaterOrEqual(t, len(raw), 4)
	assert.Equal(t, []byte("DSB3"), raw[:4]) // файл бинарный, а не JSON

	loaded := loadFile(file)
	assert.Equal(t, []string{"hello", "world"}, openData(loaded, "s", "stack", false))
	value, ok := openHash(loaded, "h", false).Get("key")
	assert.True(t, ok)
	assert.Equal(t, 7, value)
	assert.Equal(t, []int{2, 4}, openTree(loaded, "t", false).Traverse("in"))

	assert.Empty(t, execute(loaded, file, "SPOP s"))
	assert.Equal(t, []string{"hello"}, openData(loadFile(file), "s", "stack", false))
}
