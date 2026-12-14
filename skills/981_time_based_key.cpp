#include <algorithm>
#include <iostream>
#include <iterator>
#include <string>
#include <unordered_map>
#include <vector>

class TimeMap {
public:
    void set(const std::string& key, const std::string& value, int timestamp) {
        store_[key].push_back({timestamp, value});
    }

    std::string get(const std::string& key, int timestamp) const {
        auto found = store_.find(key);
        if (found == store_.end()) return "";

        const auto& history = found->second;
        auto it = std::upper_bound(
            history.begin(), history.end(), timestamp,
            [](int ts, const Entry& e) { return ts < e.timestamp; });

        if (it == history.begin()) return "";
        return std::prev(it)->value;
    }

private:
    struct Entry {
        int timestamp;
        std::string value;
    };

    std::unordered_map<std::string, std::vector<Entry>> store_;
};

static int g_checks = 0;
static int g_failed = 0;

#define CHECK_EQ(actual, expected)                                          \
    do {                                                                    \
        ++g_checks;                                                         \
        auto a_ = (actual);                                                 \
        auto e_ = (expected);                                               \
        if (!(a_ == e_)) {                                                  \
            ++g_failed;                                                     \
            std::cerr << __FILE__ << ":" << __LINE__ << ": " << #actual     \
                      << " = " << a_ << ", ожидалось " << e_ << "\n";       \
        }                                                                   \
    } while (0)

static void testOfficialExample() {
    TimeMap m;
    m.set("foo", "bar", 1);
    CHECK_EQ(m.get("foo", 1), std::string("bar"));
    CHECK_EQ(m.get("foo", 3), std::string("bar"));
    m.set("foo", "bar2", 4);
    CHECK_EQ(m.get("foo", 4), std::string("bar2"));
    CHECK_EQ(m.get("foo", 5), std::string("bar2"));
}

static void testUnknownKey() {
    TimeMap m;
    CHECK_EQ(m.get("nothing", 10), std::string(""));
    m.set("a", "x", 1);
    CHECK_EQ(m.get("b", 1), std::string(""));
}

static void testTimestampBeforeFirstSet() {
    TimeMap m;
    m.set("k", "v", 10);
    CHECK_EQ(m.get("k", 9), std::string(""));
    CHECK_EQ(m.get("k", 1), std::string(""));
    CHECK_EQ(m.get("k", 10), std::string("v"));
}

static void testBinarySearchBoundaries() {
    TimeMap m;
    m.set("k", "a", 10);
    m.set("k", "b", 20);
    m.set("k", "c", 30);
    CHECK_EQ(m.get("k", 10), std::string("a"));
    CHECK_EQ(m.get("k", 15), std::string("a"));
    CHECK_EQ(m.get("k", 20), std::string("b"));
    CHECK_EQ(m.get("k", 29), std::string("b"));
    CHECK_EQ(m.get("k", 30), std::string("c"));
    CHECK_EQ(m.get("k", 1000000), std::string("c"));
}

static void testKeysAreIndependent() {
    TimeMap m;
    m.set("foo", "f1", 5);
    m.set("bar", "b1", 3);
    m.set("foo", "f2", 8);
    CHECK_EQ(m.get("foo", 7), std::string("f1"));
    CHECK_EQ(m.get("bar", 7), std::string("b1"));
    CHECK_EQ(m.get("bar", 2), std::string(""));
    CHECK_EQ(m.get("foo", 8), std::string("f2"));
}

struct TestCase {
    const char* purpose;
    void (*fn)();
};

int main() {
    const TestCase tests[] = {
        {"пример из условия LeetCode", testOfficialExample},
        {"неизвестный ключ возвращает пустую строку", testUnknownKey},
        {"метка времени раньше первой записи возвращает пустую строку", testTimestampBeforeFirstSet},
        {"бинарный поиск: точное совпадение, значение между метками и после последней", testBinarySearchBoundaries},
        {"разные ключи не влияют друг на друга", testKeysAreIndependent},
    };

    for (const auto& t : tests) {
        int before = g_failed;
        t.fn();
        std::cout << (g_failed == before ? "[ok]   " : "[FAIL] ") << t.purpose << "\n";
    }

    std::cout << "\nпроверок: " << g_checks << ", провалено: " << g_failed << "\n";
    return g_failed == 0 ? 0 : 1;
}
