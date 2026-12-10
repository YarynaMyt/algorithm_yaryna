// ============================================================================
//  Лабораторна: LCG + hash table (спрощена FNV-1a, quadratic probing, m=32)
//               + inverted index. Варіант: 25 записів.
//  Компіляція: g++ -std=c++17 -O2 lab.cpp -o lab
// ============================================================================
#include <iostream>
#include <iomanip>
#include <string>
#include <vector>
#include <map>
#include <set>
#include <cstdint>
#include <algorithm>
#include <windows.h>
using namespace std;

// ----------------------------------------------------------------------------
// 1. ГЕНЕРАТОР: лінійний конгруентний метод (linear congruential method)
//    X(n+1) = (a * X(n) + c) mod m,   m = 2^16 = 65536, a = 4005, c = 1, X0 = 101
//    Рівномірне число з [0,1):  U = X / m
// ----------------------------------------------------------------------------
class LCG {
    static const uint32_t M = 65536;   // 2^16
    static const uint32_t A = 4005;
    static const uint32_t C = 1;
    uint32_t x;                        // поточне значення X(n)
public:
    explicit LCG(uint32_t x0 = 101) : x(x0) {}

    uint32_t nextInt() {               // наступне X(n+1)
        x = (A * x + C) % M;
        return x;
    }
    double next01() {                  // число в [0,1)
        return nextInt() / (double)M;
    }
    // ціле число з діапазону [lo, hi] (беремо СТАРШІ біти через U, а не X % k,
    // бо молодші біти LCG з m=2^k мають дуже короткий період)
    int randInt(int lo, int hi) {
        return lo + (int)(next01() * (hi - lo + 1));
    }
};

// ----------------------------------------------------------------------------
// 2. ЗАПИС
// ----------------------------------------------------------------------------
struct Record {
    int number;                // номер запису
    string key;                // ключ: 3..8 малих латинських літер
    vector<string> words;      // текст: 3..6 слів із набору з 15 слів
};

// Набір із 15 слів (кожне 3..8 малих латинських літер)
const vector<string> VOCAB = {
    "apple", "river", "stone", "cloud", "wind",
    "fire",  "moon",  "star",  "sand",  "tree",
    "bird",  "lake",  "snow",  "road",  "wolf"
};

// Генерація одного ключа: довжина 3..8, літери 'a'..'z'
string genKey(LCG& g) {
    int len = g.randInt(3, 8);
    string s;
    for (int i = 0; i < len; i++) s += (char)('a' + g.randInt(0, 25));
    return s;
}

// Генерація N записів; ключі не повторюються (повтор -> генеруємо новий)
vector<Record> generateRecords(LCG& g, int n) {
    vector<Record> recs;
    set<string> usedKeys;
    for (int i = 1; i <= n; i++) {
        Record r;
        r.number = i;
        do { r.key = genKey(g); } while (usedKeys.count(r.key));
        usedKeys.insert(r.key);

        int cnt = g.randInt(3, 6);               // кількість слів у тексті
        set<int> chosen;                         // слова в тексті різні
        while ((int)chosen.size() < cnt) chosen.insert(g.randInt(0, 14));
        for (int idx : chosen) r.words.push_back(VOCAB[idx]);
        recs.push_back(r);
    }
    return recs;
}

// ----------------------------------------------------------------------------
// 3. HASH TABLE: хеш FNV-1a (32 біти), m = 32, квадратичне зондування
//    FNV-1a: h = 2166136261; для кожного байта: h ^= байт; h *= 16777619
//    Адреса: (h mod m + (i + i^2)/2) mod m,  i = 0,1,2,...
//    (трикутні числа 0,1,3,6,10,... при m=2^k перебирають ВСІ комірки,
//     тому вставка завжди знаходить вільне місце, поки таблиця не повна)
// ----------------------------------------------------------------------------
uint32_t fnv1a(const string& s) {
    uint32_t h = 2166136261u;
    for (unsigned char ch : s) {
        h ^= ch;
        h *= 16777619u;
    }
    return h;
}

class HashTable {
    static const int M = 32;
    struct Cell { bool used = false; string key; int recNo = 0; };
    Cell t[M];

    int probe(uint32_t h, int i) const {
        return (int)((h % M + (uint32_t)(i + i * i) / 2) % M);
    }
public:
    // повертає номер комірки або -1, якщо таблиця переповнена
    int insert(const string& key, int recNo) {
        uint32_t h = fnv1a(key);
        for (int i = 0; i < M; i++) {
            int pos = probe(h, i);
            if (!t[pos].used) {
                t[pos].used = true; t[pos].key = key; t[pos].recNo = recNo;
                return pos;
            }
        }
        return -1;
    }
    // пошук ключа: повертає номер комірки або -1; probes — кількість перевірок
    int find(const string& key, int& probes) const {
        uint32_t h = fnv1a(key);
        probes = 0;
        for (int i = 0; i < M; i++) {
            int pos = probe(h, i);
            probes++;
            if (!t[pos].used) return -1;          // порожня комірка -> ключа немає
            if (t[pos].key == key) return pos;
        }
        return -1;
    }
    int recordAt(int pos) const { return t[pos].recNo; }

    void print() const {
        cout << "\n=== HASH TABLE (m = 32) ===\n";
        for (int i = 0; i < M; i++) {
            cout << "[" << setw(2) << i << "] ";
            if (t[i].used) cout << t[i].key << "  (запис №" << t[i].recNo << ")\n";
            else cout << "-\n";
        }
    }
};

// ----------------------------------------------------------------------------
// 4. INVERTED INDEX: слово -> posting list (відсортований список номерів записів)
// ----------------------------------------------------------------------------
class InvertedIndex {
    map<string, vector<int>> idx;       // map => слова виводяться за алфавітом
public:
    void add(const Record& r) {
        for (const string& w : r.words) idx[w].push_back(r.number);
        // записи додаються за зростанням номера => списки вже відсортовані
    }
    // Завдання Б: posting list одного слова
    vector<int> get(const string& w) const {
        auto it = idx.find(w);
        return it == idx.end() ? vector<int>{} : it->second;
    }
    // Завдання В: перетин posting list для кількох слів (AND-запит)
    vector<int> intersect(const vector<string>& ws) const {
        vector<int> res = get(ws[0]);
        for (size_t k = 1; k < ws.size() && !res.empty(); k++) {
            vector<int> other = get(ws[k]), tmp;
            set_intersection(res.begin(), res.end(), other.begin(), other.end(),
                back_inserter(tmp));   // злиття двох відсортованих списків
            res = tmp;
        }
        return res;
    }
    void print() const {
        cout << "\n=== INVERTED INDEX ===\n";
        for (auto& p : idx) {
            cout << setw(6) << left << p.first << " -> { ";
            for (size_t i = 0; i < p.second.size(); i++)
                cout << p.second[i] << (i + 1 < p.second.size() ? ", " : "");
            cout << " }\n";
        }
        cout << right;
    }
};

void printList(const vector<int>& v) {
    if (v.empty()) { cout << "таких записів немає\n"; return; }
    for (size_t i = 0; i < v.size(); i++) cout << v[i] << (i + 1 < v.size() ? ", " : "\n");
}

// ----------------------------------------------------------------------------
// 5. ПЕРЕВІРКА ГЕНЕРАТОРА: середнє, дисперсія, хі-квадрат (10 інтервалів)
//    Для рівномірного U(0,1): M = 1/2, D = 1/12 ≈ 0.08333
//    chi2 = sum (O_j - E_j)^2 / E_j,  E_j = N/10 = 100, df = 10-1 = 9
//    Критичне значення при alpha = 0.05 : 16.919
// ----------------------------------------------------------------------------
void testGenerator() {
    const int N = 1000, K = 10;
    LCG g(101);                           // той самий генератор, старт з X0
    vector<double> u(N);
    double sum = 0;
    int cnt[K] = { 0 };
    for (int i = 0; i < N; i++) {
        u[i] = g.next01();
        sum += u[i];
        int j = (int)(u[i] * K);          // номер інтервалу 0..9
        cnt[j]++;
    }
    double mean = sum / N, var = 0;
    for (double x : u) var += (x - mean) * (x - mean);
    var /= N;

    double E = (double)N / K, chi2 = 0;
    cout << "\n=== ПЕРЕВІРКА ГЕНЕРАТОРА (N = 1000) ===\n";
    for (int j = 0; j < K; j++) {
        cout << "інтервал [" << fixed << setprecision(1) << j / 10.0 << ", "
            << (j + 1) / 10.0 << "): " << cnt[j] << "\n";
        chi2 += (cnt[j] - E) * (cnt[j] - E) / E;
    }
    cout << setprecision(5);
    cout << "Середнє    = " << mean << "   (теорія 0.5)\n";
    cout << "Дисперсія  = " << var << "   (теорія 0.08333)\n";
    cout << "chi^2      = " << chi2 << "   (критичне при alpha=0.05, df=9: 16.919)\n";
    cout << (chi2 < 16.919 ? "chi^2 < критичного: гіпотезу про рівномірність НЕ відхиляємо\n"
        : "chi^2 > критичного: гіпотезу про рівномірність відхиляємо\n");
}

// ----------------------------------------------------------------------------
int main() {
    SetConsoleOutputCP(65001);  
    SetConsoleCP(65001);
    // --- Крок 1: генерація 25 записів ---
    LCG gen(101);
    vector<Record> recs = generateRecords(gen, 25);

    cout << "=== ЗГЕНЕРОВАНІ ЗАПИСИ ===\n";
    for (auto& r : recs) {
        cout << setw(2) << r.number << ") " << setw(8) << left << r.key << right << " : ";
        for (auto& w : r.words) cout << w << " ";
        cout << "\n";
    }

    // --- Крок 2: побудова та виведення структур ---
    HashTable ht;
    InvertedIndex ii;
    for (auto& r : recs) {
        ht.insert(r.key, r.number);
        ii.add(r);
    }
    ht.print();
    ii.print();

    // --- Крок 3: завдання А, Б, В ---
    string K, w, w1, w2, w3;
    cout << "\nВведіть ключ K: ";            cin >> K;
    cout << "Введіть слово w: ";             cin >> w;
    cout << "Введіть слова w1 w2 w3: ";      cin >> w1 >> w2 >> w3;

    cout << "\n--- Завдання А ---\n";
    int probes, pos = ht.find(K, probes);
    if (pos >= 0)
        cout << "Ключ \"" << K << "\" лежить у комірці " << pos
        << " (запис №" << ht.recordAt(pos) << ", перевірок: " << probes << ")\n";
    else
        cout << "Ключа \"" << K << "\" у таблиці немає\n";

    cout << "\n--- Завдання Б (слово \"" << w << "\") ---\nЗаписи: ";
    printList(ii.get(w));

    cout << "\n--- Завдання В (слова " << w1 << ", " << w2 << ", " << w3 << ") ---\nЗаписи: ";
    printList(ii.intersect({ w1, w2, w3 }));

    // --- Крок 4: перевірка генератора ---
    testGenerator();
    return 0;
}
