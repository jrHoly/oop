#include <cstddef>
#include <deque>
#include <iostream>
#include <string>
#include <unordered_set>
#include <utility>
#include <vector>

class SnakeGame {
public:
    SnakeGame(int width, int height, const std::vector<std::vector<int>>& food)
        : width_(width), height_(height) {
        for (const auto& f : food) food_.push_back({f[0], f[1]});
        body_.push_back({0, 0});
        occupied_.insert(encode(0, 0));
    }

    int move(const std::string& direction) {
        auto [row, col] = body_.front();
        if (direction == "U") --row;
        else if (direction == "D") ++row;
        else if (direction == "L") --col;
        else ++col;

        if (row < 0 || row >= height_ || col < 0 || col >= width_) return -1;

        bool eats = nextFood_ < food_.size() &&
                    food_[nextFood_].first == row &&
                    food_[nextFood_].second == col;

        if (!eats) {
            const auto& tail = body_.back();
            occupied_.erase(encode(tail.first, tail.second));
            body_.pop_back();
        }

        int id = encode(row, col);
        if (occupied_.count(id) > 0) return -1;

        body_.push_front({row, col});
        occupied_.insert(id);
        if (eats) {
            ++score_;
            ++nextFood_;
        }
        return score_;
    }

private:
    int encode(int row, int col) const { return row * width_ + col; }

    int width_;
    int height_;
    std::vector<std::pair<int, int>> food_;
    std::size_t nextFood_ = 0;
    int score_ = 0;
    std::deque<std::pair<int, int>> body_;
    std::unordered_set<int> occupied_;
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
    SnakeGame g(3, 2, {{1, 2}, {0, 1}});
    CHECK_EQ(g.move("R"), 0);
    CHECK_EQ(g.move("D"), 0);
    CHECK_EQ(g.move("R"), 1);
    CHECK_EQ(g.move("U"), 1);
    CHECK_EQ(g.move("L"), 2);
    CHECK_EQ(g.move("U"), -1);
}

static void testWallCollision() {
    SnakeGame top(2, 2, {});
    CHECK_EQ(top.move("U"), -1);

    SnakeGame left(2, 2, {});
    CHECK_EQ(left.move("L"), -1);

    SnakeGame right(3, 2, {});
    CHECK_EQ(right.move("R"), 0);
    CHECK_EQ(right.move("R"), 0);
    CHECK_EQ(right.move("R"), -1);
}

static void testSelfCollision() {
    SnakeGame g(5, 5, {{0, 1}, {0, 2}, {0, 3}, {0, 4}});
    CHECK_EQ(g.move("R"), 1);
    CHECK_EQ(g.move("R"), 2);
    CHECK_EQ(g.move("R"), 3);
    CHECK_EQ(g.move("R"), 4);
    CHECK_EQ(g.move("D"), 4);
    CHECK_EQ(g.move("L"), 4);
    CHECK_EQ(g.move("U"), -1);
}

static void testMoveIntoVacatedTailCell() {
    SnakeGame g(2, 2, {{0, 1}, {1, 1}, {1, 0}});
    CHECK_EQ(g.move("R"), 1);
    CHECK_EQ(g.move("D"), 2);
    CHECK_EQ(g.move("L"), 3);
    CHECK_EQ(g.move("U"), 3);
}

static void testFoodAppearsInOrder() {
    SnakeGame g(3, 2, {{0, 2}, {1, 0}});
    CHECK_EQ(g.move("D"), 0);
    CHECK_EQ(g.move("U"), 0);
    CHECK_EQ(g.move("R"), 0);
    CHECK_EQ(g.move("R"), 1);
    CHECK_EQ(g.move("D"), 1);
    CHECK_EQ(g.move("L"), 1);
    CHECK_EQ(g.move("L"), 2);
}

struct TestCase {
    const char* purpose;
    void (*fn)();
};

int main() {
    const TestCase tests[] = {
        {"пример из условия LeetCode: рост змейки и счет", testOfficialExample},
        {"выход за границу поля в каждую сторону возвращает -1", testWallCollision},
        {"укус собственного тела возвращает -1", testSelfCollision},
        {"ход в клетку, которую освобождает хвост, разрешен", testMoveIntoVacatedTailCell},
        {"следующая еда появляется только после съедения предыдущей", testFoodAppearsInOrder},
    };

    for (const auto& t : tests) {
        int before = g_failed;
        t.fn();
        std::cout << (g_failed == before ? "[ok]   " : "[FAIL] ") << t.purpose << "\n";
    }

    std::cout << "\nпроверок: " << g_checks << ", провалено: " << g_failed << "\n";
    return g_failed == 0 ? 0 : 1;
}
