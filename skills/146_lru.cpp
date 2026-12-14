#include <algorithm>
#include <climits>
#include <cstdlib>
#include <iostream>
#include <map>
#include <memory>
#include <random>
#include <string>
#include <unordered_map>
#include <utility>
#include <vector>
#include <cassert>

class LRUCache {
public:
    explicit LRUCache(int capacity) : capacity_(capacity) {
        head_.next = &tail_;
        tail_.prev = &head_;
        cache_.reserve(capacity);
    }

    ~LRUCache() {
        Node* n = head_.next;
        while (n != &tail_) {
            Node* next = n->next;
            delete n;
            n = next;
        }
    }

    LRUCache(const LRUCache&) = delete;
    LRUCache& operator=(const LRUCache&) = delete;

    int get(int key) {
        auto it = cache_.find(key);
        if (it == cache_.end()) return -1;

        Node* node = it->second;
        moveToFront(node);
        return node->value;
    }

    void put(int key, int value) {
        auto it = cache_.find(key);
        if (it != cache_.end()) {
            Node* node = it->second;
            node->value = value;
            moveToFront(node);
            return;
        }

        if ((int)cache_.size() == capacity_) {
            Node* lru = tail_.prev;
            unlink(lru);
            cache_.erase(lru->key);
            delete lru;
        }

        Node* node = new Node(key, value);
        pushFront(node);
        cache_[key] = node;
    }

private:
    struct Node {
        int key = 0;
        int value = 0;
        Node* prev = nullptr;
        Node* next = nullptr;
        Node() = default;
        Node(int k, int v) : key(k), value(v) {}
    };

    static void unlink(Node* n) {
        n->prev->next = n->next;
        n->next->prev = n->prev;
    }

    void pushFront(Node* n) {
        n->prev = &head_;
        n->next = head_.next;
        head_.next->prev = n;
        head_.next = n;
    }

    void moveToFront(Node* n) {
        unlink(n);
        pushFront(n);
    }

    int capacity_;
    std::unordered_map<int, Node*> cache_;
    Node head_, tail_;
};


static int g_checks = 0;
static int g_failed = 0;

#define CHECK_EQ(actual, expected)                                              \
    do {                                                                        \
        ++g_checks;                                                             \
        auto a_ = (actual);                                                     \
        auto e_ = (expected);                                                   \
        if (a_ != e_) {                                                         \
            ++g_failed;                                                         \
            std::cerr << __FILE__ << ":" << __LINE__ << ": " << #actual         \
                      << " = " << a_ << ", ожидалось " << e_ << "\n";           \
        }                                                                       \
    } while (0)

class NaiveLRU {
    int cap_;
    std::vector<std::pair<int, int>> items_;
public:
    explicit NaiveLRU(int cap) : cap_(cap) {}

    int get(int key) {
        for (size_t i = 0; i < items_.size(); ++i) {
            if (items_[i].first == key) {
                auto kv = items_[i];
                items_.erase(items_.begin() + i);
                items_.insert(items_.begin(), kv);
                return kv.second;
            }
        }
        return -1;
    }

    void put(int key, int value) {
        for (size_t i = 0; i < items_.size(); ++i) {
            if (items_[i].first == key) {
                items_.erase(items_.begin() + i);
                items_.insert(items_.begin(), {key, value});
                return;
            }
        }
        if ((int)items_.size() == cap_) items_.pop_back();
        items_.insert(items_.begin(), {key, value});
    }
};

static void testMissOnEmpty() {
    LRUCache c(2);
    CHECK_EQ(c.get(1), -1);
    CHECK_EQ(c.get(0), -1);
    CHECK_EQ(c.get(-7), -1);
}

static void testPutGet() {
    LRUCache c(2);
    c.put(1, 10);
    c.put(2, 20);
    CHECK_EQ(c.get(1), 10);
    CHECK_EQ(c.get(2), 20);
    CHECK_EQ(c.get(3), -1);
}

static void testUpdateExistingKey() {
    LRUCache c(2);
    c.put(1, 1);
    c.put(1, 10);
    CHECK_EQ(c.get(1), 10);
    c.put(2, 2);
    c.put(3, 3);
    CHECK_EQ(c.get(1), -1);
    CHECK_EQ(c.get(2), 2);
    CHECK_EQ(c.get(3), 3);
}

static void testEvictsLeastRecentlyUsed() {
    LRUCache c(2);
    c.put(1, 1);
    c.put(2, 2);
    c.put(3, 3);
    CHECK_EQ(c.get(1), -1);
    CHECK_EQ(c.get(2), 2);
    CHECK_EQ(c.get(3), 3);
}

static void testGetRefreshesRecency() {
    LRUCache c(2);
    c.put(1, 1);
    c.put(2, 2);
    CHECK_EQ(c.get(1), 1);
    c.put(3, 3);
    CHECK_EQ(c.get(2), -1);
    CHECK_EQ(c.get(1), 1);
    CHECK_EQ(c.get(3), 3);
}

static void testPutOfExistingKeyRefreshesRecency() {
    LRUCache c(2);
    c.put(1, 1);
    c.put(2, 2);
    c.put(1, 100);
    c.put(3, 3);
    CHECK_EQ(c.get(2), -1);
    CHECK_EQ(c.get(1), 100);
    CHECK_EQ(c.get(3), 3);
}

static void testCapacityOne() {
    LRUCache c(1);
    c.put(1, 1);
    CHECK_EQ(c.get(1), 1);
    c.put(2, 2);
    CHECK_EQ(c.get(1), -1);
    CHECK_EQ(c.get(2), 2);
    c.put(2, 20);
    CHECK_EQ(c.get(2), 20);
}

static void testClassicSequence() {
    LRUCache c(2);
    c.put(1, 1);
    c.put(2, 2);
    CHECK_EQ(c.get(1), 1);
    c.put(3, 3);
    CHECK_EQ(c.get(2), -1);
    c.put(4, 4);
    CHECK_EQ(c.get(1), -1);
    CHECK_EQ(c.get(3), 3);
    CHECK_EQ(c.get(4), 4);
}

static void testExtremeKeysAndValues() {
    LRUCache c(4);
    c.put(0, 0);
    c.put(-5, INT_MIN);
    c.put(INT_MIN, INT_MAX);
    c.put(INT_MAX, -2);
    CHECK_EQ(c.get(0), 0);
    CHECK_EQ(c.get(-5), INT_MIN);
    CHECK_EQ(c.get(INT_MIN), INT_MAX);
    CHECK_EQ(c.get(INT_MAX), -2);
}

static void testRepeatedAccessKeepsValue() {
    LRUCache c(2);
    c.put(1, 7);
    for (int i = 0; i < 100; ++i) CHECK_EQ(c.get(1), 7);
    for (int i = 0; i < 100; ++i) c.put(1, i);
    CHECK_EQ(c.get(1), 99);
    c.put(2, 2);
    c.put(3, 3);
    CHECK_EQ(c.get(1), -1);
}

static void testLargeCapacityFillAndEvict() {
    const int N = 1000;
    LRUCache c(N);
    for (int i = 0; i < N; ++i) c.put(i, i * 2);
    for (int i = 0; i < N; ++i) CHECK_EQ(c.get(i), i * 2);
    c.put(N, -3);
    CHECK_EQ(c.get(0), -1);
    for (int i = 1; i <= N - 1; ++i) CHECK_EQ(c.get(i), i * 2);
    CHECK_EQ(c.get(N), -3);
}

static void testManyEvictionsDoNotLeak() {
    LRUCache c(3);
    for (int i = 0; i < 100000; ++i) c.put(i, i);
    CHECK_EQ(c.get(99999), 99999);
    CHECK_EQ(c.get(99998), 99998);
    CHECK_EQ(c.get(99997), 99997);
    CHECK_EQ(c.get(99996), -1);
}

static void testRandomAgainstReference() {
    std::mt19937 rng(12345);
    for (int capacity = 1; capacity <= 8; ++capacity) {
        LRUCache fast(capacity);
        NaiveLRU slow(capacity);
        std::uniform_int_distribution<int> keyDist(0, 12);
        std::uniform_int_distribution<int> valDist(-1000, 1000);
        std::uniform_int_distribution<int> opDist(0, 1);
        for (int step = 0; step < 20000; ++step) {
            int key = keyDist(rng);
            if (opDist(rng) == 0) {
                int value = valDist(rng);
                fast.put(key, value);
                slow.put(key, value);
            } else {
                int got = fast.get(key);
                int want = slow.get(key);
                if (got != want) {
                    CHECK_EQ(got, want);
                    std::cerr << "  capacity=" << capacity << " step=" << step
                              << " key=" << key << "\n";
                    return;
                }
                ++g_checks;
            }
        }
    }
}

struct TestCase {
    const char* name;
    void (*fn)();
};

int main() {
    const TestCase tests[] = {
        {"miss на пустом кэше", testMissOnEmpty},
        {"put и get", testPutGet},
        {"обновление существующего ключа", testUpdateExistingKey},
        {"вытесняется наименее недавний", testEvictsLeastRecentlyUsed},
        {"get обновляет свежесть", testGetRefreshesRecency},
        {"put существующего ключа обновляет свежесть", testPutOfExistingKeyRefreshesRecency},
        {"емкость 1", testCapacityOne},
        {"классическая последовательность", testClassicSequence},
        {"крайние ключи и значения", testExtremeKeysAndValues},
        {"повторные обращения", testRepeatedAccessKeepsValue},
        {"большая емкость", testLargeCapacityFillAndEvict},
        {"много вытеснений", testManyEvictionsDoNotLeak},
        {"случайные операции против эталона", testRandomAgainstReference},
    };

    for (const auto& t : tests) {
        int before = g_failed;
        t.fn();
        std::cout << (g_failed == before ? "[ok]   " : "[FAIL] ") << t.name << "\n";
    }

    std::cout << "\nпроверок: " << g_checks << ", провалено: " << g_failed << "\n";
    return g_failed == 0 ? 0 : 1;
};