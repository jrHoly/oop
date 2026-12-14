#include <algorithm>
#include <climits>
#include <iostream>

class MinStack {
public:
    MinStack() = default;

    ~MinStack() {
        while (top_ != nullptr) {
            Node* next = top_->next;
            delete top_;
            top_ = next;
        }
    }

    MinStack(const MinStack&) = delete;
    MinStack& operator=(const MinStack&) = delete;

    void push(int val) {
        int curMin = (top_ == nullptr) ? val : std::min(val, top_->minSoFar);
        top_ = new Node(val, curMin, top_);
    }

    void pop() {
        Node* old = top_;
        top_ = top_->next;
        delete old;
    }

    int top() const { return top_->value; }

    int getMin() const { return top_->minSoFar; }

private:
    struct Node {
        int value;
        int minSoFar;
        Node* next;
        Node(int v, int m, Node* n) : value(v), minSoFar(m), next(n) {}
    };

    Node* top_ = nullptr;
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
    MinStack s;
    s.push(-2);
    s.push(0);
    s.push(-3);
    CHECK_EQ(s.getMin(), -3);
    s.pop();
    CHECK_EQ(s.top(), 0);
    CHECK_EQ(s.getMin(), -2);
}

static void testDuplicateMinimum() {
    MinStack s;
    s.push(2);
    s.push(1);
    s.push(1);
    CHECK_EQ(s.getMin(), 1);
    s.pop();
    CHECK_EQ(s.getMin(), 1);
    s.pop();
    CHECK_EQ(s.getMin(), 2);
}

static void testMinimumRestoredAfterPop() {
    MinStack s;
    for (int v = 5; v >= 1; --v) s.push(v);
    CHECK_EQ(s.getMin(), 1);
    for (int expected = 2; expected <= 5; ++expected) {
        s.pop();
        CHECK_EQ(s.getMin(), expected);
        CHECK_EQ(s.top(), expected);
    }
}

static void testSingleElement() {
    MinStack s;
    s.push(7);
    CHECK_EQ(s.top(), 7);
    CHECK_EQ(s.getMin(), 7);
    s.pop();
    s.push(3);
    CHECK_EQ(s.top(), 3);
    CHECK_EQ(s.getMin(), 3);
}

static void testExtremeValues() {
    MinStack s;
    s.push(INT_MAX);
    s.push(INT_MIN);
    s.push(INT_MAX);
    CHECK_EQ(s.getMin(), INT_MIN);
    s.pop();
    s.pop();
    CHECK_EQ(s.getMin(), INT_MAX);
    CHECK_EQ(s.top(), INT_MAX);
}

struct TestCase {
    const char* purpose;
    void (*fn)();
};

int main() {
    const TestCase tests[] = {
        {"пример из условия LeetCode", testOfficialExample},
        {"повторяющийся минимум: pop одного дубликата не меняет минимум", testDuplicateMinimum},
        {"минимум восстанавливается после pop при убывающих значениях", testMinimumRestoredAfterPop},
        {"один элемент: top и getMin совпадают, стек пригоден после опустошения", testSingleElement},
        {"крайние значения int: нет переполнения, так как хранится сам минимум", testExtremeValues},
    };

    for (const auto& t : tests) {
        int before = g_failed;
        t.fn();
        std::cout << (g_failed == before ? "[ok]   " : "[FAIL] ") << t.purpose << "\n";
    }

    std::cout << "\nпроверок: " << g_checks << ", провалено: " << g_failed << "\n";
    return g_failed == 0 ? 0 : 1;
}
