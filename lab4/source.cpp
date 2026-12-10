// Лабораторна: B+ tree (m = 3) та R-tree (M = 3, мінімум 1 запис у вузлі)
// 20 записів: номер, ключ (1..100), точка (x, y), 0..100, точки не повторюються.
//
// Збірка:  g++ -std=c++17 -O2 -o lab lab.cpp
// Запуск:  ./lab

#include <algorithm>
#include <climits>
#include <iostream>
#include <queue>
#include <random>
#include <set>
#include <string>
#include <utility>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#endif

using namespace std;

const int N_RECORDS = 20;
const int BP_MAX_KEYS = 3;  // B+ tree, m = 3: у вузлі не більше 3 ключів (при 4-му вузол ділиться)
const int R_MAX = 3;        // R-tree, M = 3: у вузлі не більше 3 записів
const int R_MIN = 1;        // у вузлі щонайменше 1 запис
const int WINDOW = 20;      // розмір вікна для завдання Б

// ---------------------------------------------------------------------------
// Запис
// ---------------------------------------------------------------------------
struct Record {
    int id;
    int key;
    int x, y;
};

// ---------------------------------------------------------------------------
// B+ tree
// ---------------------------------------------------------------------------
struct BNode {
    bool leaf;
    vector<int> keys;       // у внутрішньому вузлі: ключі-роздільники
    vector<BNode*> ch;      // у внутрішньому вузлі: діти (keys.size() + 1)
    vector<Record> recs;    // у листку: записи, відсортовані за ключем
    BNode* next = nullptr;  // наступний листок
    explicit BNode(bool l) : leaf(l) {}
};

class BPlusTree {
public:
    BNode* root;

    BPlusTree() : root(new BNode(true)) {}

    void insert(const Record& r) {
        int upKey;
        BNode* newNode = nullptr;
        if (insertRec(root, r, upKey, newNode)) {
            BNode* nr = new BNode(false);
            nr->keys.push_back(upKey);
            nr->ch.push_back(root);
            nr->ch.push_back(newNode);
            root = nr;
        }
    }

    // Завдання А: запис із найменшим ключем, не меншим за K
    const Record* lowerBound(int K) const {
        BNode* n = root;
        while (!n->leaf) {
            int i = lower_bound(n->keys.begin(), n->keys.end(), K) - n->keys.begin();
            n = n->ch[i];
        }
        while (n) {
            for (const Record& r : n->recs)
                if (r.key >= K) return &r;
            n = n->next;  // у цьому листку немає, дивимось наступний
        }
        return nullptr;
    }

    void print() const {
        queue<BNode*> q;
        q.push(root);
        int level = 0;
        while (!q.empty()) {
            int cnt = (int)q.size();
            cout << "Рівень " << level++ << ":\n  ";
            for (int i = 0; i < cnt; i++) {
                BNode* n = q.front();
                q.pop();
                if (n->leaf) {
                    cout << "[ ";
                    for (const Record& r : n->recs)
                        cout << "(Key:" << r.key << ", ID:" << r.id << ") ";
                    cout << "]   ";
                }
                else {
                    cout << "[ ";
                    for (int k : n->keys) cout << k << " ";
                    cout << "]   ";
                    for (BNode* c : n->ch) q.push(c);
                }
            }
            cout << "\n";
        }
    }

private:
    // true, якщо вузол розділився; тоді upKey і newNode описують правий вузол
    bool insertRec(BNode* n, const Record& r, int& upKey, BNode*& newNode) {
        if (n->leaf) {
            auto pos = upper_bound(n->recs.begin(), n->recs.end(), r.key,
                [](int k, const Record& a) { return k < a.key; });
            n->recs.insert(pos, r);
            if ((int)n->recs.size() <= BP_MAX_KEYS) return false;

            int mid = (int)n->recs.size() / 2;
            BNode* right = new BNode(true);
            right->recs.assign(n->recs.begin() + mid, n->recs.end());
            n->recs.resize(mid);
            right->next = n->next;
            n->next = right;
            upKey = right->recs[0].key;
            newNode = right;
            return true;
        }

        int i = upper_bound(n->keys.begin(), n->keys.end(), r.key) - n->keys.begin();
        int k;
        BNode* nn = nullptr;
        if (!insertRec(n->ch[i], r, k, nn)) return false;

        n->keys.insert(n->keys.begin() + i, k);
        n->ch.insert(n->ch.begin() + i + 1, nn);
        if ((int)n->keys.size() <= BP_MAX_KEYS) return false;

        int mid = (int)n->keys.size() / 2;
        upKey = n->keys[mid];
        BNode* right = new BNode(false);
        right->keys.assign(n->keys.begin() + mid + 1, n->keys.end());
        right->ch.assign(n->ch.begin() + mid + 1, n->ch.end());
        n->keys.resize(mid);
        n->ch.resize(mid + 1);
        newNode = right;
        return true;
    }
};

// ---------------------------------------------------------------------------
// R-tree
// ---------------------------------------------------------------------------
struct Rect {
    int x1, y1, x2, y2;

    static Rect empty() { return { INT_MAX, INT_MAX, INT_MIN, INT_MIN }; }
    static Rect point(int x, int y) { return { x, y, x, y }; }

    void extend(const Rect& o) {
        x1 = min(x1, o.x1);
        y1 = min(y1, o.y1);
        x2 = max(x2, o.x2);
        y2 = max(y2, o.y2);
    }
    long long area() const { return (long long)(x2 - x1) * (y2 - y1); }
    bool intersects(const Rect& o) const {
        return !(o.x1 > x2 || o.x2 < x1 || o.y1 > y2 || o.y2 < y1);
    }
    bool contains(int x, int y) const { return x >= x1 && x <= x2 && y >= y1 && y <= y2; }
};

static Rect unite(Rect a, const Rect& b) {
    a.extend(b);
    return a;
}
static long long enlargement(const Rect& base, const Rect& add) {
    return unite(base, add).area() - base.area();
}

struct RNode {
    bool leaf;
    Rect mbr = Rect::empty();
    vector<Record> recs;  // у листку
    vector<RNode*> ch;    // у внутрішньому вузлі
    explicit RNode(bool l) : leaf(l) {}

    void recompute() {
        mbr = Rect::empty();
        if (leaf)
            for (const Record& r : recs) mbr.extend(Rect::point(r.x, r.y));
        else
            for (RNode* c : ch) mbr.extend(c->mbr);
    }
};

class RTree {
public:
    RNode* root;

    RTree() : root(new RNode(true)) {}

    void insert(const Record& r) {
        RNode* sib = insertRec(root, r);
        if (sib) {
            RNode* nr = new RNode(false);
            nr->ch.push_back(root);
            nr->ch.push_back(sib);
            nr->recompute();
            root = nr;
        }
    }

    // Завдання Б: усі точки у вікні [x1,x2] x [y1,y2] (межі включно)
    void windowQuery(const Rect& w, vector<Record>& out) const { windowRec(root, w, out); }

    // Завдання В: запис із точкою (x, y)
    const Record* findPoint(int x, int y) const { return findRec(root, x, y); }

    void print() const {
        queue<RNode*> q;
        q.push(root);
        int level = 0;
        while (!q.empty()) {
            int cnt = (int)q.size();
            cout << "Рівень " << level++ << ":\n  ";
            for (int i = 0; i < cnt; i++) {
                RNode* n = q.front();
                q.pop();
                cout << "[MBR: (" << n->mbr.x1 << "," << n->mbr.y1 << ")-(" << n->mbr.x2 << ","
                    << n->mbr.y2 << ") | ";
                if (n->leaf) {
                    cout << "Точки:";
                    for (const Record& r : n->recs)
                        cout << " ID:" << r.id << " (" << r.x << "," << r.y << ")";
                    cout << " ]   ";
                }
                else {
                    cout << "Дітей: " << n->ch.size() << "]   ";
                    for (RNode* c : n->ch) q.push(c);
                }
            }
            cout << "\n";
        }
    }

private:
    RNode* insertRec(RNode* n, const Record& r) {
        Rect pr = Rect::point(r.x, r.y);
        if (n->leaf) {
            n->recs.push_back(r);
        }
        else {
            // вибираємо дитину з мінімальним збільшенням MBR (при рівності: менша площа)
            int best = 0;
            long long bestEnl = LLONG_MAX, bestArea = LLONG_MAX;
            for (int i = 0; i < (int)n->ch.size(); i++) {
                long long e = enlargement(n->ch[i]->mbr, pr);
                long long a = n->ch[i]->mbr.area();
                if (e < bestEnl || (e == bestEnl && a < bestArea)) {
                    best = i;
                    bestEnl = e;
                    bestArea = a;
                }
            }
            RNode* sib = insertRec(n->ch[best], r);
            if (sib) n->ch.push_back(sib);
        }
        n->recompute();

        int size = n->leaf ? (int)n->recs.size() : (int)n->ch.size();
        if (size <= R_MAX) return nullptr;
        return split(n);
    }

    // Квадратичне розбиття переповненого вузла; повертає новий (правий) вузол
    RNode* split(RNode* n) {
        vector<Rect> rs;
        if (n->leaf)
            for (const Record& r : n->recs) rs.push_back(Rect::point(r.x, r.y));
        else
            for (RNode* c : n->ch) rs.push_back(c->mbr);
        int cnt = (int)rs.size();

        // початкові елементи груп: пара з найбільшою "витратою" площі
        int s1 = 0, s2 = 1;
        long long worst = LLONG_MIN;
        for (int i = 0; i < cnt; i++)
            for (int j = i + 1; j < cnt; j++) {
                long long waste = unite(rs[i], rs[j]).area() - rs[i].area() - rs[j].area();
                if (waste > worst) {
                    worst = waste;
                    s1 = i;
                    s2 = j;
                }
            }

        vector<int> g1{ s1 }, g2{ s2 };
        Rect m1 = rs[s1], m2 = rs[s2];
        for (int i = 0; i < cnt; i++) {
            if (i == s1 || i == s2) continue;
            long long e1 = enlargement(m1, rs[i]);
            long long e2 = enlargement(m2, rs[i]);
            bool to1;
            if (e1 != e2) to1 = e1 < e2;
            else if (m1.area() != m2.area()) to1 = m1.area() < m2.area();
            else to1 = g1.size() <= g2.size();
            if (to1) {
                g1.push_back(i);
                m1.extend(rs[i]);
            }
            else {
                g2.push_back(i);
                m2.extend(rs[i]);
            }
        }
        // R_MIN = 1 вже гарантовано: у кожній групі є принаймні початковий елемент

        RNode* right = new RNode(n->leaf);
        if (n->leaf) {
            vector<Record> a, b;
            for (int i : g1) a.push_back(n->recs[i]);
            for (int i : g2) b.push_back(n->recs[i]);
            n->recs = a;
            right->recs = b;
        }
        else {
            vector<RNode*> a, b;
            for (int i : g1) a.push_back(n->ch[i]);
            for (int i : g2) b.push_back(n->ch[i]);
            n->ch = a;
            right->ch = b;
        }
        n->recompute();
        right->recompute();
        return right;
    }

    void windowRec(RNode* n, const Rect& w, vector<Record>& out) const {
        if (!n->mbr.intersects(w)) return;
        if (n->leaf) {
            for (const Record& r : n->recs)
                if (w.contains(r.x, r.y)) out.push_back(r);
        }
        else {
            for (RNode* c : n->ch) windowRec(c, w, out);
        }
    }

    const Record* findRec(RNode* n, int x, int y) const {
        if (!n->mbr.contains(x, y)) return nullptr;
        if (n->leaf) {
            for (const Record& r : n->recs)
                if (r.x == x && r.y == y) return &r;
            return nullptr;
        }
        for (RNode* c : n->ch) {
            const Record* res = findRec(c, x, y);
            if (res) return res;
        }
        return nullptr;
    }
};

// ---------------------------------------------------------------------------
// Введення
// ---------------------------------------------------------------------------
static int readInt(const string& prompt, int lo, int hi) {
    while (true) {
        cout << prompt;
        int v;
        if (cin >> v && v >= lo && v <= hi) return v;
        if (cin.eof()) {
            cout << "\nКінець введення.\n";
            exit(1);
        }
        cin.clear();
        cin.ignore(10000, '\n');
        cout << "  Некоректне значення, потрібно число від " << lo << " до " << hi << ".\n";
    }
}

static vector<Record> generateRecords() {
    mt19937 rng(random_device{}());
    uniform_int_distribution<int> keyD(1, 100), coordD(0, 100);
    set<pair<int, int>> used;
    vector<Record> v;
    while ((int)v.size() < N_RECORDS) {
        int x = coordD(rng), y = coordD(rng);
        if (!used.insert({ x, y }).second) continue;  // точки не повторюються
        v.push_back({ (int)v.size() + 1, keyD(rng), x, y });
    }
    return v;
}

// ---------------------------------------------------------------------------
int main() {
#ifdef _WIN32
    SetConsoleOutputCP(65001);
#endif

    vector<Record> records = generateRecords();

    cout << "Згенеровані записи:\nID\tКлюч\tТочка (X, Y)\n";
    for (const Record& r : records)
        cout << r.id << "\t" << r.key << "\t(" << r.x << ", " << r.y << ")\n";

    BPlusTree bp;
    RTree rt;
    for (const Record& r : records) {
        bp.insert(r);
        rt.insert(r);
    }

    cout << "\nB+ Tree по рівнях (m = 3):\n";
    bp.print();
    cout << "\nR-Tree по рівнях (M = 3, min = 1):\n";
    rt.print();

    do {
        cout << "\nВиконання завдань:\n";

        // Завдання А
        int K = readInt("Завдання А. Введіть K (1..100): ", 1, 100);
        const Record* a = bp.lowerBound(K);
        if (a) cout << "Завдання А (ключ >= " << K << "): Номер = " << a->id << ", Ключ = " << a->key << "\n";
        else cout << "Завдання А (ключ >= " << K << "): запису немає\n";

        // Завдання Б
        int wx = readInt("Завдання Б. Введіть x (0..100): ", 0, 100);
        int wy = readInt("Завдання Б. Введіть y (0..100): ", 0, 100);
        vector<Record> found;
        rt.windowQuery({ wx, wy, wx + WINDOW, wy + WINDOW }, found);
        sort(found.begin(), found.end(), [](const Record& p, const Record& q) { return p.id < q.id; });
        cout << "Завдання Б (вікно [" << wx << "," << wx + WINDOW << "]x[" << wy << "," << wy + WINDOW << "]):\n";
        if (found.empty()) cout << "  точок немає\n";
        for (const Record& r : found)
            cout << "  ID: " << r.id << " (Ключ: " << r.key << "), Точка: (" << r.x << ", " << r.y << ")\n";

        // Завдання В
        int qx = readInt("Завдання В. Введіть x точки q (0..100): ", 0, 100);
        int qy = readInt("Завдання В. Введіть y точки q (0..100): ", 0, 100);
        const Record* c = rt.findPoint(qx, qy);
        if (c) cout << "Завдання В (точка (" << qx << ", " << qy << ")): Номер = " << c->id << ", Ключ = " << c->key << "\n";
        else cout << "Завдання В (точка (" << qx << ", " << qy << ")): запису з такою точкою немає\n";

    } while (readInt("\nПовторити запити? (1 - так, 0 - ні): ", 0, 1) == 1);

    return 0;
}
