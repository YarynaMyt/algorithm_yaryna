#include <iostream>
using namespace std;

static int maxInt(int a, int b) { return a > b ? a : b; }

//AVL-дерево
struct AvlNode { int key, height; AvlNode* left, * right; };

int avlHeight(AvlNode* p) { return p ? p->height : 0; }
void avlUpdate(AvlNode* p) { p->height = 1 + maxInt(avlHeight(p->left), avlHeight(p->right)); }

// Правий поворот навколо y
AvlNode* avlRotateRight(AvlNode* y) {
    AvlNode* x = y->left;
    y->left = x->right; x->right = y;
    avlUpdate(y); avlUpdate(x);
    return x;
}
// Лівий поворот навколо x
AvlNode* avlRotateLeft(AvlNode* x) {
    AvlNode* y = x->right;
    x->right = y->left; y->left = x;
    avlUpdate(x); avlUpdate(y);
    return y;
}
// Балансування вузла після вставляння або видалення
AvlNode* avlBalance(AvlNode* p) {
    avlUpdate(p);
    int diff = avlHeight(p->left) - avlHeight(p->right);
    if (diff > 1) {
        if (avlHeight(p->left->left) < avlHeight(p->left->right)) p->left = avlRotateLeft(p->left);
        return avlRotateRight(p);
    }
    if (diff < -1) {
        if (avlHeight(p->right->right) < avlHeight(p->right->left)) p->right = avlRotateRight(p->right);
        return avlRotateLeft(p);
    }
    return p;
}
AvlNode* avlFind(AvlNode* p, int key) {
    while (p && p->key != key) p = key < p->key ? p->left : p->right;
    return p;
}
AvlNode* avlInsert(AvlNode* p, int key) {
    if (!p) {
        AvlNode* n = new AvlNode;
        n->key = key; n->height = 1; n->left = n->right = nullptr;
        return n;
    }
    if (key == p->key) return p;               // дублікат не вставляємо
    if (key < p->key) p->left = avlInsert(p->left, key);
    else p->right = avlInsert(p->right, key);
    return avlBalance(p);
}
AvlNode* avlMinNode(AvlNode* p) { while (p->left) p = p->left; return p; }
// Видалення найменшого вузла піддерева
AvlNode* avlDeleteMin(AvlNode* p) {
    if (!p->left) { AvlNode* r = p->right; delete p; return r; }
    p->left = avlDeleteMin(p->left);
    return avlBalance(p);
}
AvlNode* avlDelete(AvlNode* p, int key) {
    if (!p) return nullptr;
    if (key < p->key) p->left = avlDelete(p->left, key);
    else if (key > p->key) p->right = avlDelete(p->right, key);
    else {
        if (!p->left || !p->right) {
            AvlNode* r = p->left ? p->left : p->right;
            delete p;
            return r;
        }
        // Два нащадки: замінюємо ключ найменшим ключем правого піддерева
        AvlNode* m = avlMinNode(p->right);
        p->key = m->key;
        p->right = avlDeleteMin(p->right);
    }
    return avlBalance(p);
}
void avlFree(AvlNode* p) {
    if (!p) return;
    avlFree(p->left); avlFree(p->right);
    delete p;
}
AvlNode* avlCopy(AvlNode* p) {
    if (!p) return nullptr;
    AvlNode* n = new AvlNode;
    n->key = p->key; n->height = p->height;
    n->left = avlCopy(p->left); n->right = avlCopy(p->right);
    return n;
}
int avlCount(AvlNode* p) { return p ? 1 + avlCount(p->left) + avlCount(p->right) : 0; }

// Виведення таблицею вузлів за рівнями (обхід у ширину)
void avlPrint(AvlNode* root) {
    cout << "node\tlevel\tparent\tside\tkey\n";
    int n = avlCount(root);
    if (n) {
        AvlNode** queue = new AvlNode * [n];
        int* parent = new int[n], * level = new int[n], * side = new int[n];
        int head = 0, tail = 0;
        queue[tail] = root; parent[tail] = 0; level[tail] = 1; side[tail] = 0; tail++;
        while (head < tail) {
            AvlNode* p = queue[head];
            cout << head + 1 << "\t" << level[head] << "\t";
            if (parent[head]) cout << parent[head] << "\t" << (side[head] == 1 ? "left" : "right");
            else cout << "-\t-";
            cout << "\t" << p->key << "\n";
            if (p->left) { queue[tail] = p->left; parent[tail] = head + 1; level[tail] = level[head] + 1; side[tail] = 1; tail++; }
            if (p->right) { queue[tail] = p->right; parent[tail] = head + 1; level[tail] = level[head] + 1; side[tail] = 2; tail++; }
            head++;
        }
        delete[] queue; delete[] parent; delete[] level; delete[] side;
    }
    cout << "height: " << avlHeight(root) << "\n";
}

// 2-3 дерево 
struct Node23 {
    int count;          // кількість ключів (1..2; тимчасово 3)
    int keys[3];
    Node23* child[4];
};

Node23* makeNode23() {
    Node23* t = new Node23;
    t->count = 0;
    for (int i = 0; i < 3; i++) t->keys[i] = 0;
    for (int i = 0; i < 4; i++) t->child[i] = nullptr;
    return t;
}
bool isLeaf23(Node23* t) { return t->child[0] == nullptr; }

bool find23(Node23* t, int key) {
    while (t) {
        int i = 0;
        while (i < t->count && key > t->keys[i]) i++;
        if (i < t->count && t->keys[i] == key) return true;
        t = t->child[i];
    }
    return false;
}

// Повертає true, якщо вузол t переповнився (3 ключі)
bool insertRec23(Node23* t, int key) {
    if (isLeaf23(t)) {
        int i = t->count;
        while (i > 0 && t->keys[i - 1] > key) { t->keys[i] = t->keys[i - 1]; i--; }
        t->keys[i] = key;
        t->count++;
        return t->count == 3;
    }
    int i = 0;
    while (i < t->count && key > t->keys[i]) i++;
    if (insertRec23(t->child[i], key)) {
        // Розщеплення переповненого нащадка: середній ключ піднімається вгору
        Node23* ch = t->child[i];
        Node23* r = makeNode23();
        r->count = 1; r->keys[0] = ch->keys[2];
        r->child[0] = ch->child[2]; r->child[1] = ch->child[3];
        int mid = ch->keys[1];
        ch->count = 1; ch->child[2] = ch->child[3] = nullptr;
        for (int j = t->count; j > i; j--) t->keys[j] = t->keys[j - 1];
        for (int j = t->count + 1; j > i + 1; j--) t->child[j] = t->child[j - 1];
        t->keys[i] = mid;
        t->child[i + 1] = r;
        t->count++;
        return t->count == 3;
    }
    return false;
}
Node23* insert23(Node23* root, int key) {
    if (find23(root, key)) return root;        // дублікат не вставляємо
    if (!root) {
        root = makeNode23();
        root->count = 1; root->keys[0] = key;
        return root;
    }
    if (insertRec23(root, key)) {
        // Розщеплення кореня: дерево росте на один рівень
        Node23* r = makeNode23();
        r->count = 1; r->keys[0] = root->keys[2];
        r->child[0] = root->child[2]; r->child[1] = root->child[3];
        Node23* newRoot = makeNode23();
        newRoot->count = 1; newRoot->keys[0] = root->keys[1];
        root->count = 1; root->child[2] = root->child[3] = nullptr;
        newRoot->child[0] = root; newRoot->child[1] = r;
        root = newRoot;
    }
    return root;
}

// Видаляє ключ з індексом keyIdx і нащадка з індексом childIdx
void removeKeyChild(Node23* t, int keyIdx, int childIdx) {
    for (int j = keyIdx; j < t->count - 1; j++) t->keys[j] = t->keys[j + 1];
    for (int j = childIdx; j < t->count; j++) t->child[j] = t->child[j + 1];
    t->child[t->count] = nullptr;
    t->count--;
}

// Виправлення нащадка i, у якому 0 ключів
void fix23(Node23* t, int i) {
    Node23* ch = t->child[i];
    if (i > 0 && t->child[i - 1]->count == 2) {                 // позичити зліва
        Node23* s = t->child[i - 1];
        ch->keys[0] = t->keys[i - 1];
        ch->child[1] = ch->child[0];
        ch->child[0] = s->child[2];
        ch->count = 1;
        t->keys[i - 1] = s->keys[1];
        s->count = 1; s->child[2] = nullptr;
    }
    else if (i < t->count && t->child[i + 1]->count == 2) {   // позичити справа
        Node23* s = t->child[i + 1];
        ch->keys[0] = t->keys[i];
        ch->child[1] = s->child[0];
        ch->count = 1;
        t->keys[i] = s->keys[0];
        s->keys[0] = s->keys[1];
        s->child[0] = s->child[1];
        s->child[1] = s->child[2];
        s->child[2] = nullptr;
        s->count = 1;
    }
    else if (i > 0) {                                         // злиття з лівим братом
        Node23* s = t->child[i - 1];
        s->keys[1] = t->keys[i - 1];
        s->child[2] = ch->child[0];
        s->count = 2;
        delete ch;
        removeKeyChild(t, i - 1, i);
    }
    else {                                                    // злиття з правим братом
        Node23* s = t->child[i + 1];
        ch->keys[0] = t->keys[i];
        ch->keys[1] = s->keys[0];
        ch->child[1] = s->child[0];
        ch->child[2] = s->child[1];
        ch->count = 2;
        delete s;
        removeKeyChild(t, i, i + 1);
    }
}

// Ключ гарантовано є в піддереві; повертає true, якщо t лишився без ключів
bool deleteRec23(Node23* t, int key) {
    int i = 0;
    while (i < t->count && key > t->keys[i]) i++;
    bool hit = (i < t->count && t->keys[i] == key);
    if (isLeaf23(t)) {
        for (int j = i; j < t->count - 1; j++) t->keys[j] = t->keys[j + 1];
        t->count--;
        return t->count == 0;
    }
    if (hit) {
        // Внутрішній ключ замінюємо наступником із листка
        Node23* s = t->child[i + 1];
        while (!isLeaf23(s)) s = s->child[0];
        int succ = s->keys[0];
        t->keys[i] = succ;
        key = succ;
        i = i + 1;
    }
    if (deleteRec23(t->child[i], key)) fix23(t, i);
    return t->count == 0;
}
Node23* delete23(Node23* root, int key) {
    if (!find23(root, key)) return root;
    if (deleteRec23(root, key)) {
        // Корінь спорожнів: дерево стає нижчим на один рівень
        Node23* old = root;
        root = root->child[0];
        delete old;
    }
    return root;
}
int min23(Node23* t) {
    while (!isLeaf23(t)) t = t->child[0];
    return t->keys[0];
}
void free23(Node23* t) {
    if (!t) return;
    for (int i = 0; i <= t->count; i++) free23(t->child[i]);
    delete t;
}
Node23* copy23(Node23* t) {
    if (!t) return nullptr;
    Node23* r = makeNode23();
    r->count = t->count;
    for (int i = 0; i < 3; i++) r->keys[i] = t->keys[i];
    for (int i = 0; i <= t->count; i++) r->child[i] = copy23(t->child[i]);
    return r;
}
int count23(Node23* t) {
    if (!t) return 0;
    int s = 1;
    for (int i = 0; i <= t->count; i++) s += count23(t->child[i]);
    return s;
}
// Усі листки 2-3 дерева на одному рівні, тож висоту рахуємо по лівій гілці
int height23(Node23* t) {
    int h = 0;
    while (t) { h++; t = t->child[0]; }
    return h;
}
void print23(Node23* root) {
    cout << "node\tlevel\tparent\tchild\tkeys\n";
    int n = count23(root);
    if (n) {
        Node23** queue = new Node23 * [n];
        int* parent = new int[n], * level = new int[n], * index = new int[n];
        int head = 0, tail = 0;
        queue[tail] = root; parent[tail] = 0; level[tail] = 1; index[tail] = 0; tail++;
        while (head < tail) {
            Node23* p = queue[head];
            cout << head + 1 << "\t" << level[head] << "\t";
            if (parent[head]) cout << parent[head] << "\t" << index[head];
            else cout << "-\t-";
            cout << "\t";
            for (int i = 0; i < p->count; i++) {
                if (i) cout << " ";
                cout << p->keys[i];
            }
            cout << "\n";
            for (int i = 0; i <= p->count; i++)
                if (p->child[i]) {
                    queue[tail] = p->child[i]; parent[tail] = head + 1;
                    level[tail] = level[head] + 1; index[tail] = i + 1; tail++;
                }
            head++;
        }
        delete[] queue; delete[] parent; delete[] level; delete[] index;
    }
    cout << "height: " << height23(root) << "\n";
}

//Ліве червоно-чорне дерево
struct RbNode { int key; bool red; RbNode* left, * right; };

// Перетворення 2-3 дерева: 2-вузол -> чорний вузол,
// 3-вузол (a<b) -> чорний b із червоним лівим нащадком a
RbNode* convertToRb(Node23* t) {
    if (!t) return nullptr;
    if (t->count == 1) {
        RbNode* b = new RbNode;
        b->key = t->keys[0]; b->red = false;
        b->left = convertToRb(t->child[0]);
        b->right = convertToRb(t->child[1]);
        return b;
    }
    RbNode* a = new RbNode;
    a->key = t->keys[0]; a->red = true;
    a->left = convertToRb(t->child[0]);
    a->right = convertToRb(t->child[1]);
    RbNode* b = new RbNode;
    b->key = t->keys[1]; b->red = false;
    b->left = a;
    b->right = convertToRb(t->child[2]);
    return b;
}
int rbHeight(RbNode* p) { return p ? 1 + maxInt(rbHeight(p->left), rbHeight(p->right)) : 0; }
int rbCount(RbNode* p) { return p ? 1 + rbCount(p->left) + rbCount(p->right) : 0; }
void rbFree(RbNode* p) {
    if (!p) return;
    rbFree(p->left); rbFree(p->right);
    delete p;
}
void rbPrint(RbNode* root) {
    cout << "node\tlevel\tparent\tside\tkey\tcolor\n";
    int n = rbCount(root);
    if (n) {
        RbNode** queue = new RbNode * [n];
        int* parent = new int[n], * level = new int[n], * side = new int[n];
        int head = 0, tail = 0;
        queue[tail] = root; parent[tail] = 0; level[tail] = 1; side[tail] = 0; tail++;
        while (head < tail) {
            RbNode* p = queue[head];
            cout << head + 1 << "\t" << level[head] << "\t";
            if (parent[head]) cout << parent[head] << "\t" << (side[head] == 1 ? "left" : "right");
            else cout << "-\t-";
            cout << "\t" << p->key << "\t" << (p->red ? "red" : "black") << "\n";
            if (p->left) { queue[tail] = p->left; parent[tail] = head + 1; level[tail] = level[head] + 1; side[tail] = 1; tail++; }
            if (p->right) { queue[tail] = p->right; parent[tail] = head + 1; level[tail] = level[head] + 1; side[tail] = 2; tail++; }
            head++;
        }
        delete[] queue; delete[] parent; delete[] level; delete[] side;
    }
    cout << "height: " << rbHeight(root) << "\n";
}

//  Допоміжне
void showAll(AvlNode* avl1, AvlNode* avl2, Node23* t1, Node23* t2) {
    cout << "\nAVL tree T1:\n";  avlPrint(avl1);
    cout << "\nAVL tree T2:\n";  avlPrint(avl2);
    cout << "\n2-3 tree T1:\n";  print23(t1);
    cout << "\n2-3 tree T2:\n";  print23(t2);
}

int main() {
    AvlNode* avl1 = nullptr, * avl2 = nullptr;
    Node23* t1 = nullptr, * t2 = nullptr;
    int cnt, x, N;

    // Введення двох наборів ключів, потім числа N
    cin >> cnt;
    for (int i = 0; i < cnt; i++) { cin >> x; avl1 = avlInsert(avl1, x); t1 = insert23(t1, x); }
    cin >> cnt;
    for (int i = 0; i < cnt; i++) { cin >> x; avl2 = avlInsert(avl2, x); t2 = insert23(t2, x); }
    cin >> N;

    cout << "=== Initial trees ===";
    showAll(avl1, avl2, t1, t2);

    // Завдання А 
    cout << "\n=== Task A: smallest key of tree T ===\n";
    cout << "AVL: ";
    if (avl1) cout << avlMinNode(avl1)->key << "\n"; else cout << "none\n";
    cout << "2-3: ";
    if (t1) cout << min23(t1) << "\n"; else cout << "none\n";
    showAll(avl1, avl2, t1, t2);

    // Завдання Б 
    cout << "\n=== Task B: delete the smallest key of the root ===\n";
    cout << "AVL: ";
    if (avl1) {
        int k = avl1->key;
        cout << "deleted " << k << "\n";
        avl1 = avlDelete(avl1, k);
    }
    else cout << "none\n";
    cout << "2-3: ";
    if (t1) {
        int k = t1->keys[0];
        cout << "deleted " << k << "\n";
        t1 = delete23(t1, k);
    }
    else cout << "none\n";
    showAll(avl1, avl2, t1, t2);

    // Завдання В
    cout << "\n=== Task C: N-th smallest key of tree T (N = " << N << ") ===\n";
    AvlNode* avlCopyTree = avlCopy(avl1);
    Node23* copy2 = copy23(t1);
    // З копій видаляємо N-1 найменших ключів; N-й ключ стає найменшим у копії
    for (int i = 1; i < N && avlCopyTree; i++) avlCopyTree = avlDeleteMin(avlCopyTree);
    for (int i = 1; i < N && copy2; i++) copy2 = delete23(copy2, min23(copy2));
    cout << "AVL: ";
    if (N >= 1 && avlCopyTree) cout << avlMinNode(avlCopyTree)->key << "\n"; else cout << "none\n";
    cout << "2-3: ";
    if (N >= 1 && copy2) cout << min23(copy2) << "\n"; else cout << "none\n";
    showAll(avl1, avl2, t1, t2);
    cout << "\nCopy of AVL tree T (after deleting the N-1 smallest keys):\n"; avlPrint(avlCopyTree);
    cout << "\nCopy of 2-3 tree T (after deleting the N-1 smallest keys):\n"; print23(copy2);

    // Завдання Г
    cout << "\n=== Task D: 2-3 tree T -> left-leaning red-black tree ===\n";
    RbNode* rb = convertToRb(t1);
    showAll(avl1, avl2, t1, t2);
    cout << "\nLeft-leaning red-black tree (conversion result):\n";
    rbPrint(rb);

    // Звільнення пам'яті 
    avlFree(avl1); avlFree(avl2); avlFree(avlCopyTree);
    free23(t1); free23(t2); free23(copy2);
    rbFree(rb);
    return 0;
}
