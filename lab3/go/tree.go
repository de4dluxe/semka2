package main

import (
	"encoding/json"
	"fmt"
	"strconv"
)

type AVLNode struct {
	Key         int
	Height      int
	Left, Right *AVLNode
}

type AVLTree struct{ root *AVLNode }

func nodeHeight(n *AVLNode) int {
	if n == nil {
		return 0
	}
	return n.Height
}
func updateHeight(n *AVLNode) {
	l, r := nodeHeight(n.Left), nodeHeight(n.Right)
	if l > r {
		n.Height = l + 1
	} else {
		n.Height = r + 1
	}
}
func rotateRight(y *AVLNode) *AVLNode {
	x := y.Left
	t := x.Right
	x.Right = y
	y.Left = t
	updateHeight(y)
	updateHeight(x)
	return x
}
func rotateLeft(x *AVLNode) *AVLNode {
	y := x.Right
	t := y.Left
	y.Left = x
	x.Right = t
	updateHeight(x)
	updateHeight(y)
	return y
}
func balanceNode(n *AVLNode) *AVLNode {
	if n == nil {
		return nil
	}
	updateHeight(n)
	b := nodeHeight(n.Left) - nodeHeight(n.Right)
	if b > 1 {
		if nodeHeight(n.Left.Left) < nodeHeight(n.Left.Right) {
			n.Left = rotateLeft(n.Left)
		}
		return rotateRight(n)
	}
	if b < -1 {
		if nodeHeight(n.Right.Right) < nodeHeight(n.Right.Left) {
			n.Right = rotateRight(n.Right)
		}
		return rotateLeft(n)
	}
	return n
}
func insertAVL(n *AVLNode, key int) (*AVLNode, bool) {
	if n == nil {
		return &AVLNode{Key: key, Height: 1}, true
	}
	var ok bool
	if key < n.Key {
		n.Left, ok = insertAVL(n.Left, key)
	} else if key > n.Key {
		n.Right, ok = insertAVL(n.Right, key)
	} else {
		return n, false
	}
	if !ok {
		return n, false
	}
	return balanceNode(n), true
}
func minAVL(n *AVLNode) *AVLNode {
	for n.Left != nil {
		n = n.Left
	}
	return n
}
func eraseAVL(n *AVLNode, key int) (*AVLNode, bool) {
	if n == nil {
		return nil, false
	}
	var ok bool
	if key < n.Key {
		n.Left, ok = eraseAVL(n.Left, key)
	} else if key > n.Key {
		n.Right, ok = eraseAVL(n.Right, key)
	} else {
		ok = true
		if n.Left == nil {
			return n.Right, true
		}
		if n.Right == nil {
			return n.Left, true
		}
		m := minAVL(n.Right)
		n.Key = m.Key
		n.Right, _ = eraseAVL(n.Right, m.Key)
	}
	if !ok {
		return n, false
	}
	return balanceNode(n), true
}
func (t *AVLTree) Insert(key int) bool { var ok bool; t.root, ok = insertAVL(t.root, key); return ok }
func (t *AVLTree) Erase(key int) bool  { var ok bool; t.root, ok = eraseAVL(t.root, key); return ok }
func (t *AVLTree) Find(key int) bool {
	n := t.root
	for n != nil {
		if key == n.Key {
			return true
		}
		if key < n.Key {
			n = n.Left
		} else {
			n = n.Right
		}
	}
	return false
}
func walkAVL(n *AVLNode, order string, out *[]int) {
	if n == nil {
		return
	}
	if order == "pre" {
		*out = append(*out, n.Key)
	}
	walkAVL(n.Left, order, out)
	if order == "in" {
		*out = append(*out, n.Key)
	}
	walkAVL(n.Right, order, out)
	if order == "post" {
		*out = append(*out, n.Key)
	}
}
func (t *AVLTree) Traverse(order string) []int {
	result := []int{}
	if order == "level" {
		queue := []*AVLNode{}
		if t.root != nil {
			queue = append(queue, t.root)
		}
		for i := 0; i < len(queue); i++ {
			node := queue[i]
			result = append(result, node.Key)
			if node.Left != nil {
				queue = append(queue, node.Left)
			}
			if node.Right != nil {
				queue = append(queue, node.Right)
			}
		}
		return result
	}
	walkAVL(t.root, order, &result)
	return result
}
func (t *AVLTree) Height() int { return nodeHeight(t.root) }

type treeJSON struct {
	Key   int       `json:"key"`
	Left  *treeJSON `json:"left,omitempty"`
	Right *treeJSON `json:"right,omitempty"`
}

func treeToJSON(n *AVLNode) *treeJSON {
	if n == nil {
		return nil
	}
	return &treeJSON{Key: n.Key, Left: treeToJSON(n.Left), Right: treeToJSON(n.Right)}
}

func treeFromJSON(n *treeJSON) *AVLNode {
	if n == nil {
		return nil
	}
	r := &AVLNode{Key: n.Key, Left: treeFromJSON(n.Left), Right: treeFromJSON(n.Right)}
	updateHeight(r)
	return r
}

func (t *AVLTree) MarshalJSON() ([]byte, error) { return json.Marshal(treeToJSON(t.root)) }

func (t *AVLTree) UnmarshalJSON(data []byte) error {
	var root *treeJSON
	if err := json.Unmarshal(data, &root); err != nil {
		return err
	}
	t.root = treeFromJSON(root)
	return nil
}

func openTree(db DB, name string, create bool) *AVLTree {
	e, ok := db[name]
	if !ok {
		if !create {
			fail("нет структуры %s", name)
		}
		return &AVLTree{}
	}
	if e.Type != "tree" {
		fail("%s это не tree", name)
	}
	tr := &AVLTree{}
	if err := json.Unmarshal(e.Data, tr); err != nil {
		fail("в данных %s ошибка: %v", name, err)
	}
	return tr
}

func storeTree(db DB, name string, tr *AVLTree) {
	raw, err := json.Marshal(tr)
	if err != nil {
		fail("не удалось сохранить дерево: %v", err)
	}
	db[name] = &Entry{Data: raw, Type: "tree"}
}

func handleTree(cmd string, db DB, name string, args *Args) bool {
	tr := openTree(db, name, cmd == "TINSERT")
	changed := false
	switch cmd {
	case "TINSERT":
		key := args.Int("ключ")
		if !tr.Insert(key) {
			fail("ключ %d уже есть в дереве", key)
		}
		fmt.Println("->", key)
		changed = true
	case "TDEL":
		key := args.Int("ключ")
		if !tr.Erase(key) {
			fail("ключа %d нет в дереве", key)
		}
		fmt.Println("->", key)
		changed = true
	case "TFIND", "ISMEMBER":
		fmt.Println("->", boolText(tr.Find(args.Int("ключ"))))
	case "TGET":
		key := args.Int("ключ")
		n := findAVL(tr.root, key)
		if n == nil {
			fail("ключа %d нет в дереве", key)
		}
		balance := nodeHeight(n.Left) - nodeHeight(n.Right)
		balanceText := "сбалансирован (0)"
		if balance > 0 {
			balanceText = "левое выше (+1)"
		}
		if balance < 0 {
			balanceText = "правое выше (-1)"
		}
		left, right := "-", "-"
		if n.Left != nil {
			left = strconv.Itoa(n.Left.Key)
		}
		if n.Right != nil {
			right = strconv.Itoa(n.Right.Key)
		}
		fmt.Printf("-> %d: высота=%d, баланс=%s, левый=%s, правый=%s\n", n.Key, n.Height, balanceText, left, right)
	case "TPRINT":
		fmt.Println("прямой (pre):      ", tr.Traverse("pre"))
		fmt.Println("симметричный (in): ", tr.Traverse("in"))
		fmt.Println("обратный (post):   ", tr.Traverse("post"))
		fmt.Println("в ширину (bfs):    ", tr.Traverse("level"))
		fmt.Println("высота дерева:", tr.Height())
	default:
		fail("неизвестная команда дерева %s", cmd)
	}
	if changed {
		storeTree(db, name, tr)
	}
	return changed
}

func findAVL(n *AVLNode, key int) *AVLNode {
	for n != nil {
		if key == n.Key {
			return n
		}
		if key < n.Key {
			n = n.Left
		} else {
			n = n.Right
		}
	}
	return nil
}
