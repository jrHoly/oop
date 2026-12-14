#include <cmath>
#include <iostream>
#include <sstream>

#include "macro_v2.hpp"

using namespace mp;

static int g_checks = 0;
static int g_failed = 0;

#define CHECK_TRUE(cond)                                                    \
    do {                                                                    \
        ++g_checks;                                                         \
        if (!(cond)) {                                                      \
            ++g_failed;                                                     \
            std::cerr << __FILE__ << ":" << __LINE__ << ": ложно: "         \
                      << #cond << "\n";                                     \
        }                                                                   \
    } while (0)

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

#define CHECK_NEAR(actual, expected, eps)                                   \
    do {                                                                    \
        ++g_checks;                                                         \
        double a_ = (actual);                                               \
        double e_ = (expected);                                             \
        if (std::fabs(a_ - e_) > (eps)) {                                   \
            ++g_failed;                                                     \
            std::cerr << __FILE__ << ":" << __LINE__ << ": " << #actual     \
                      << " = " << a_ << ", ожидалось " << e_ << "\n";       \
        }                                                                   \
    } while (0)

#define CHECK_THROWS(expr, ExType)                                          \
    do {                                                                    \
        ++g_checks;                                                         \
        bool thrown_ = false;                                               \
        try {                                                               \
            expr;                                                           \
        } catch (const ExType&) {                                           \
            thrown_ = true;                                                 \
        } catch (...) {                                                     \
        }                                                                   \
        if (!thrown_) {                                                     \
            ++g_failed;                                                     \
            std::cerr << __FILE__ << ":" << __LINE__ << ": нет исключения " \
                      << #ExType << " в " << #expr << "\n";                 \
        }                                                                   \
    } while (0)

static void put(Placement& p, int i, int x, int y, Orientation o = Orientation::R0) {
    p[i].x = x;
    p[i].y = y;
    p[i].orient = o;
}

static bool sameRect(const Rect& a, const Rect& b) {
    return a.x == b.x && a.y == b.y && a.w == b.w && a.h == b.h;
}

static int indexOf(const Design& d, const std::string& name) {
    for (std::size_t i = 0; i < d.size(); ++i)
        if (d.macros()[i].name() == name) return static_cast<int>(i);
    return -1;
}

static AnnealingParams quickParams() {
    AnnealingParams params;
    params.t0 = 500.0;
    params.tMin = 5.0;
    params.cooling = 0.9;
    params.itersPerTemp = 100;
    params.seed = 3;
    return params;
}

class StackPlacer : public Placer {
public:
    std::string name() const override { return "Stack"; }
    void place(const Design& d, Placement& p) override {
        for (int i : d.movableIndices()) {
            p[i].x = 0;
            p[i].y = 0;
            p[i].orient = Orientation::R0;
        }
    }
};

static void testOverlapAreaGeometry() {
    Rect a{0, 0, 10, 10};
    CHECK_EQ(overlapArea(a, Rect{10, 0, 10, 10}), 0LL);
    CHECK_EQ(overlapArea(a, Rect{5, 5, 10, 10}), 25LL);
    CHECK_EQ(overlapArea(a, Rect{2, 2, 3, 3}), 9LL);
    CHECK_EQ(overlapArea(a, Rect{50, 50, 5, 5}), 0LL);
    CHECK_EQ(overlapArea(Rect{5, 5, 10, 10}, a), 25LL);
}

static void testInflate() {
    Rect r = inflate(Rect{10, 10, 5, 5}, 2);
    CHECK_TRUE(sameRect(r, Rect{8, 8, 9, 9}));
    CHECK_TRUE(sameRect(inflate(Rect{1, 2, 3, 4}, 0), Rect{1, 2, 3, 4}));
}

static void testRotationOfSizeAndPins() {
    Macro m("m", 40, 20, {{10, 5}, {40, 20}});
    CHECK_EQ(m.width(Orientation::R0), 40);
    CHECK_EQ(m.height(Orientation::R0), 20);
    CHECK_EQ(m.width(Orientation::R90), 20);
    CHECK_EQ(m.height(Orientation::R90), 40);
    Pin a = m.pinOffset(0, Orientation::R90);
    CHECK_EQ(a.x, 15);
    CHECK_EQ(a.y, 10);
    Pin b = m.pinOffset(1, Orientation::R90);
    CHECK_EQ(b.x, 0);
    CHECK_EQ(b.y, 40);
}

static void testMacroValidation() {
    CHECK_THROWS(Macro("bad", 0, 10), std::invalid_argument);
    CHECK_THROWS(Macro("bad", 10, -1), std::invalid_argument);
    CHECK_THROWS(Macro("bad", 10, 10, {{11, 5}}), std::invalid_argument);
    CHECK_THROWS(Macro("bad", 10, 10, {{5, -1}}), std::invalid_argument);
    Macro ok("ok", 10, 10, {{10, 10}});
    CHECK_EQ(ok.pinCount(), 1);
}

static void testDesignValidation() {
    CHECK_THROWS(Design({0, 0, 0, 10}, 0), std::invalid_argument);
    CHECK_THROWS(Design({0, 0, 10, 10}, -1), std::invalid_argument);

    Design d({0, 0, 100, 100}, 0);
    int a = d.addMacro(Macro("a", 10, 10, {{0, 0}}));
    int b = d.addMacro(Macro("b", 10, 10, {{0, 0}}));
    CHECK_THROWS(d.addBlockage({0, 0, 0, 5}), std::invalid_argument);
    CHECK_THROWS(d.addNet({"one", {{a, 0}}, 1.0}), std::invalid_argument);
    CHECK_THROWS(d.addNet({"w", {{a, 0}, {b, 0}}, 0.0}), std::invalid_argument);
    CHECK_THROWS(d.addNet({"m", {{a, 0}, {7, 0}}, 1.0}), std::out_of_range);
    CHECK_THROWS(d.addNet({"p", {{a, 0}, {b, 3}}, 1.0}), std::out_of_range);
    d.addNet({"ok", {{a, 0}, {b, 0}}, 1.0});
    CHECK_EQ(d.nets().size(), static_cast<std::size_t>(1));
}

static void testFixedAndInitialPlacement() {
    Design d({0, 0, 100, 100}, 0);
    d.addMacro(Macro("mov", 10, 10));
    d.addMacro(Macro("fix", 10, 10).setRotatable(true).fixAt(30, 40));
    d.addMacro(Macro("fix2", 10, 10).fixAt(5, 6).setRotatable(true));
    CHECK_TRUE(!d.macros()[1].rotatable());
    CHECK_TRUE(!d.macros()[2].rotatable());
    CHECK_EQ(d.movableIndices().size(), static_cast<std::size_t>(1));
    Placement p = d.initialPlacement();
    CHECK_EQ(p[0].x, 0);
    CHECK_EQ(p[1].x, 30);
    CHECK_EQ(p[1].y, 40);
    CHECK_EQ(p[2].x, 5);
    CHECK_EQ(p[2].y, 6);
}

static void testSizeMismatchRejected() {
    Design d({0, 0, 100, 100}, 0);
    d.addMacro(Macro("a", 10, 10));
    Placement wrong(3);
    CHECK_THROWS(HpwlCost().evaluate(d, wrong), std::invalid_argument);
    CHECK_THROWS(OverlapCost().evaluate(d, wrong), std::invalid_argument);
    CHECK_THROWS(isLegal(d, wrong), std::invalid_argument);
    ShelfPlacer shelf;
    CHECK_THROWS(shelf.place(d, wrong), std::invalid_argument);
}

static void testHpwlTwoPinWeighted() {
    Design d({0, 0, 100, 100}, 0);
    int a = d.addMacro(Macro("a", 10, 10, {{10, 5}}));
    int b = d.addMacro(Macro("b", 10, 10, {{0, 5}}));
    d.addNet({"n", {{a, 0}, {b, 0}}, 2.0});
    Placement p(2);
    put(p, a, 0, 0);
    put(p, b, 30, 20);
    CHECK_NEAR(HpwlCost().evaluate(d, p), 80.0, 1e-9);
}

static void testHpwlThreePinBoundingBox() {
    Design d({0, 0, 100, 100}, 0);
    int a = d.addMacro(Macro("a", 1, 1, {{0, 0}}));
    int b = d.addMacro(Macro("b", 1, 1, {{0, 0}}));
    int c = d.addMacro(Macro("c", 1, 1, {{0, 0}}));
    d.addNet({"n", {{a, 0}, {b, 0}, {c, 0}}, 1.0});
    Placement p(3);
    put(p, a, 0, 0);
    put(p, b, 10, 30);
    put(p, c, 20, 10);
    CHECK_NEAR(HpwlCost().evaluate(d, p), 50.0, 1e-9);
}

static void testHpwlUsesRotatedPins() {
    Design d({0, 0, 200, 200}, 0);
    int a = d.addMacro(Macro("a", 40, 20, {{40, 0}}));
    int b = d.addMacro(Macro("b", 1, 1, {{0, 0}}));
    d.addNet({"n", {{a, 0}, {b, 0}}, 1.0});
    Placement p(2);
    put(p, a, 0, 0, Orientation::R0);
    put(p, b, 0, 0);
    CHECK_NEAR(HpwlCost().evaluate(d, p), 40.0, 1e-9);
    put(p, a, 0, 0, Orientation::R90);
    CHECK_NEAR(HpwlCost().evaluate(d, p), 60.0, 1e-9);
}

static void testOverlapCostWithHalo() {
    Design plain({0, 0, 100, 100}, 0);
    plain.addMacro(Macro("a", 10, 10));
    plain.addMacro(Macro("b", 10, 10));
    Placement p(2);
    put(p, 1, 5, 5);
    CHECK_NEAR(OverlapCost().evaluate(plain, p), 25.0, 1e-9);
    put(p, 1, 10, 0);
    CHECK_NEAR(OverlapCost().evaluate(plain, p), 0.0, 1e-9);

    Design halo({0, 0, 100, 100}, 2);
    halo.addMacro(Macro("a", 10, 10));
    halo.addMacro(Macro("b", 10, 10));
    put(p, 1, 10, 0);
    CHECK_NEAR(OverlapCost().evaluate(halo, p), 56.0, 1e-9);
    put(p, 1, 13, 0);
    CHECK_NEAR(OverlapCost().evaluate(halo, p), 14.0, 1e-9);
    put(p, 1, 14, 0);
    CHECK_NEAR(OverlapCost().evaluate(halo, p), 0.0, 1e-9);
}

static void testOutOfBoundsCost() {
    Design d({0, 0, 100, 100}, 0);
    d.addMacro(Macro("a", 10, 10));
    Placement p(1);
    put(p, 0, 95, 0);
    CHECK_NEAR(OutOfBoundsCost().evaluate(d, p), 50.0, 1e-9);
    put(p, 0, -5, -5);
    CHECK_NEAR(OutOfBoundsCost().evaluate(d, p), 75.0, 1e-9);
    put(p, 0, 200, 200);
    CHECK_NEAR(OutOfBoundsCost().evaluate(d, p), 100.0, 1e-9);
    put(p, 0, 90, 90);
    CHECK_NEAR(OutOfBoundsCost().evaluate(d, p), 0.0, 1e-9);
}

static void testBlockageCost() {
    Design d({0, 0, 100, 100}, 0);
    d.addMacro(Macro("a", 10, 10));
    d.addBlockage({20, 20, 10, 10});
    Placement p(1);
    put(p, 0, 25, 25);
    CHECK_NEAR(BlockageCost().evaluate(d, p), 25.0, 1e-9);
    put(p, 0, 30, 30);
    CHECK_NEAR(BlockageCost().evaluate(d, p), 0.0, 1e-9);
    d.addBlockage({25, 25, 10, 10});
    put(p, 0, 25, 25);
    CHECK_NEAR(BlockageCost().evaluate(d, p), 25.0 + 100.0, 1e-9);
}

static void testCompositeCostWeights() {
    Design d({0, 0, 100, 100}, 0);
    int a = d.addMacro(Macro("a", 10, 10, {{10, 5}}));
    int b = d.addMacro(Macro("b", 10, 10, {{0, 5}}));
    d.addNet({"n", {{a, 0}, {b, 0}}, 1.0});
    Placement p(2);
    put(p, a, 0, 0);
    put(p, b, 5, 0);

    CompositeCost c;
    c.add(std::make_shared<HpwlCost>(), 1.0);
    c.add(std::make_shared<OverlapCost>(), 10.0);
    double expected = HpwlCost().evaluate(d, p) + 10.0 * OverlapCost().evaluate(d, p);
    CHECK_NEAR(c.evaluate(d, p), expected, 1e-9);
    CHECK_TRUE(OverlapCost().evaluate(d, p) > 0);
    CHECK_THROWS(c.add(nullptr, 1.0), std::invalid_argument);
}

static void testLegalityDetectsEachViolation() {
    Design d({0, 0, 100, 100}, 0);
    d.addMacro(Macro("a", 10, 10));
    d.addMacro(Macro("b", 10, 10));
    d.addMacro(Macro("f", 10, 10).fixAt(80, 80));
    d.addBlockage({40, 40, 10, 10});

    Placement p = d.initialPlacement();
    put(p, 0, 0, 0);
    put(p, 1, 20, 0);
    CHECK_TRUE(isLegal(d, p));

    put(p, 1, 5, 5);
    CHECK_TRUE(!isLegal(d, p));
    put(p, 1, 20, 0);

    put(p, 1, 95, 0);
    CHECK_TRUE(!isLegal(d, p));
    put(p, 1, 20, 0);

    put(p, 1, 45, 45);
    CHECK_TRUE(!isLegal(d, p));
    put(p, 1, 20, 0);

    put(p, 2, 70, 80);
    CHECK_TRUE(!isLegal(d, p));
    put(p, 2, 80, 80, Orientation::R90);
    CHECK_TRUE(!isLegal(d, p));
    put(p, 2, 80, 80);
    CHECK_TRUE(isLegal(d, p));
}

static void testUnionFindBasics() {
    UnionFind uf(5);
    CHECK_EQ(uf.count(), 5);
    CHECK_TRUE(uf.unite(0, 1));
    CHECK_TRUE(!uf.unite(1, 0));
    CHECK_EQ(uf.count(), 4);
    CHECK_TRUE(uf.find(0) == uf.find(1));
    CHECK_TRUE(uf.find(0) != uf.find(2));
    uf.unite(2, 3);
    uf.unite(1, 2);
    CHECK_TRUE(uf.find(0) == uf.find(3));
    CHECK_EQ(uf.count(), 2);
    CHECK_TRUE(uf.find(4) != uf.find(0));
}

static void testClusterIds() {
    Design d = demoDesign();
    std::vector<int> ids = clusterIds(d);
    std::vector<int> expected = {0, 0, 0, 0, 0, 0, 1, 1, 1};
    CHECK_TRUE(ids == expected);

    Design lone({0, 0, 100, 100}, 0);
    int a = lone.addMacro(Macro("a", 5, 5, {{0, 0}}));
    int b = lone.addMacro(Macro("b", 5, 5, {{0, 0}}));
    lone.addMacro(Macro("c", 5, 5));
    lone.addNet({"n", {{a, 0}, {b, 0}}, 1.0});
    std::vector<int> ids2 = clusterIds(lone);
    CHECK_EQ(ids2[0], ids2[1]);
    CHECK_TRUE(ids2[2] != ids2[0]);
}

static void testMovesUndoRestoresPlacement() {
    Design d = demoDesign();
    std::mt19937 rng(42);
    for (auto& move : defaultMoves(30)) {
        Placement p = d.initialPlacement();
        RandomPlacer(5).place(d, p);
        for (int k = 0; k < 300; ++k) {
            Placement before = p;
            if (move->apply(d, p, rng)) {
                move->undo(p);
            }
            CHECK_TRUE(p == before);
        }
    }
}

static void testMovesNeverTouchFixedOrLockedOrientation() {
    Design d = demoDesign();
    int io = indexOf(d, "io");
    std::mt19937 rng(11);
    for (auto& move : defaultMoves(30)) {
        Placement p = d.initialPlacement();
        for (int k = 0; k < 300; ++k) {
            move->apply(d, p, rng);
            CHECK_TRUE(fixedStayInPlace(d, p));
            CHECK_TRUE(p[io].orient == Orientation::R0);
        }
    }
}

static void testSwapMoveSwapsCoordinates() {
    Design d({0, 0, 100, 100}, 0);
    d.addMacro(Macro("a", 10, 10));
    d.addMacro(Macro("b", 20, 20));
    Placement p(2);
    put(p, 0, 1, 2, Orientation::R0);
    put(p, 1, 30, 40, Orientation::R90);
    SwapMove swap;
    std::mt19937 rng(1);
    CHECK_TRUE(swap.apply(d, p, rng));
    CHECK_EQ(p[0].x, 30);
    CHECK_EQ(p[0].y, 40);
    CHECK_EQ(p[1].x, 1);
    CHECK_EQ(p[1].y, 2);
    CHECK_TRUE(p[0].orient == Orientation::R0);
    CHECK_TRUE(p[1].orient == Orientation::R90);
    swap.undo(p);
    CHECK_EQ(p[0].x, 1);
    CHECK_EQ(p[1].y, 40);
}

static void testMovesReportNothingToDo() {
    std::mt19937 rng(1);

    Design onlyFixed({0, 0, 100, 100}, 0);
    onlyFixed.addMacro(Macro("f", 10, 10).fixAt(0, 0));
    Placement pf = onlyFixed.initialPlacement();
    ShiftMove shift(5);
    RelocateMove relocate;
    RotateMove rotate;
    SwapMove swap;
    CHECK_TRUE(!shift.apply(onlyFixed, pf, rng));
    CHECK_TRUE(!relocate.apply(onlyFixed, pf, rng));
    CHECK_TRUE(!rotate.apply(onlyFixed, pf, rng));
    CHECK_TRUE(!swap.apply(onlyFixed, pf, rng));

    Design locked({0, 0, 100, 100}, 0);
    locked.addMacro(Macro("m", 10, 10).setRotatable(false));
    Placement pl = locked.initialPlacement();
    CHECK_TRUE(!rotate.apply(locked, pl, rng));
    CHECK_TRUE(!swap.apply(locked, pl, rng));
}

static void testShiftMoveStepBound() {
    Design d({0, 0, 1000, 1000}, 0);
    d.addMacro(Macro("a", 10, 10));
    std::mt19937 rng(9);
    ShiftMove shift(5);
    for (int k = 0; k < 200; ++k) {
        Placement p(1);
        put(p, 0, 500, 500);
        if (shift.apply(d, p, rng)) {
            CHECK_TRUE(std::abs(p[0].x - 500) <= 5);
            CHECK_TRUE(std::abs(p[0].y - 500) <= 5);
            CHECK_TRUE(p[0].x != 500 || p[0].y != 500);
        }
    }
    CHECK_THROWS(ShiftMove(0), std::invalid_argument);
}

static void testRelocateKeepsMacroInsideChip() {
    Design d({0, 0, 100, 100}, 0);
    d.addMacro(Macro("small", 10, 10));
    std::mt19937 rng(4);
    RelocateMove relocate;
    Placement p(1);
    for (int k = 0; k < 200; ++k) {
        relocate.apply(d, p, rng);
        CHECK_NEAR(OutOfBoundsCost().evaluate(d, p), 0.0, 1e-9);
    }

    Design big({0, 0, 100, 100}, 0);
    big.addMacro(Macro("wide", 150, 10));
    Placement pb(1);
    put(pb, 0, 33, 0);
    relocate.apply(big, pb, rng);
    CHECK_EQ(pb[0].x, 0);
}

static void testRandomPlacerReproducible() {
    Design d = demoDesign();
    Placement a = d.initialPlacement();
    Placement b = d.initialPlacement();
    Placement c = d.initialPlacement();
    RandomPlacer(1).place(d, a);
    RandomPlacer(1).place(d, b);
    RandomPlacer(2).place(d, c);
    CHECK_TRUE(a == b);
    CHECK_TRUE(!(a == c));
}

static void testRandomPlacerStaysInsideChip() {
    Design d = demoDesign();
    for (unsigned seed = 1; seed <= 20; ++seed) {
        Placement p = d.initialPlacement();
        RandomPlacer(seed).place(d, p);
        CHECK_NEAR(OutOfBoundsCost().evaluate(d, p), 0.0, 1e-9);
        CHECK_TRUE(fixedStayInPlace(d, p));
    }
}

static void testShelfPlacerPositions() {
    Design d({0, 0, 100, 100}, 1);
    int a = d.addMacro(Macro("a", 40, 30));
    int b = d.addMacro(Macro("b", 40, 20));
    int c = d.addMacro(Macro("c", 40, 10));
    Placement p = d.initialPlacement();
    ShelfPlacer().place(d, p);
    CHECK_EQ(p[a].x, 0);
    CHECK_EQ(p[a].y, 0);
    CHECK_EQ(p[b].x, 42);
    CHECK_EQ(p[b].y, 0);
    CHECK_EQ(p[c].x, 0);
    CHECK_EQ(p[c].y, 32);
    CHECK_TRUE(isLegal(d, p));
}

static void testShelfPlacerOversizedMacro() {
    Design d({0, 0, 100, 100}, 1);
    int wide = d.addMacro(Macro("wide", 150, 20));
    int next = d.addMacro(Macro("next", 10, 10));
    Placement p = d.initialPlacement();
    ShelfPlacer().place(d, p);
    CHECK_EQ(p[wide].x, 0);
    CHECK_EQ(p[wide].y, 0);
    CHECK_EQ(p[next].x, 0);
    CHECK_EQ(p[next].y, 22);
}

static void testClusteredShelfKeepsClustersTogether() {
    Design d({0, 0, 1000, 100}, 0);
    int a = d.addMacro(Macro("a", 10, 40, {{0, 0}}));
    int b = d.addMacro(Macro("b", 10, 30, {{0, 0}}));
    int c = d.addMacro(Macro("c", 10, 20, {{0, 0}}));
    int e = d.addMacro(Macro("e", 10, 10, {{0, 0}}));
    d.addNet({"n1", {{a, 0}, {c, 0}}, 1.0});
    d.addNet({"n2", {{b, 0}, {e, 0}}, 1.0});

    Placement plain = d.initialPlacement();
    ShelfPlacer().place(d, plain);
    CHECK_TRUE(plain[a].x < plain[b].x);
    CHECK_TRUE(plain[b].x < plain[c].x);
    CHECK_TRUE(plain[c].x < plain[e].x);

    Placement clustered = d.initialPlacement();
    ClusteredShelfPlacer().place(d, clustered);
    CHECK_TRUE(clustered[a].x < clustered[c].x);
    CHECK_TRUE(clustered[c].x < clustered[b].x);
    CHECK_TRUE(clustered[b].x < clustered[e].x);
}

static void testPlacerContractForAllImplementations() {
    Design d = demoDesign();
    int io = indexOf(d, "io");
    std::vector<std::unique_ptr<Placer>> placers;
    placers.push_back(std::make_unique<RandomPlacer>(3));
    placers.push_back(std::make_unique<ShelfPlacer>());
    placers.push_back(std::make_unique<ClusteredShelfPlacer>());
    placers.push_back(std::make_unique<AnnealingPlacer>(std::make_unique<RandomPlacer>(3), defaultCost(),
                                                        defaultMoves(30), quickParams()));
    for (auto& placer : placers) {
        Placement p = d.initialPlacement();
        placer->place(d, p);
        CHECK_EQ(p.size(), d.size());
        CHECK_TRUE(fixedStayInPlace(d, p));
        CHECK_TRUE(p[io].orient == Orientation::R0);
        CHECK_TRUE(!placer->name().empty());
    }
}

static void testAnnealingNeverWorseThanStart() {
    Design d = demoDesign();
    auto cost = defaultCost();
    AnnealingPlacer sa(std::make_unique<RandomPlacer>(3), cost, defaultMoves(30), quickParams());
    Placement p = d.initialPlacement();
    sa.place(d, p);
    CHECK_TRUE(sa.stats().bestCost <= sa.stats().initialCost);
    CHECK_NEAR(cost->evaluate(d, p), sa.stats().bestCost, 1e-9);
    CHECK_TRUE(sa.stats().tried > 0);
    CHECK_TRUE(sa.stats().accepted <= sa.stats().tried);
}

static void testAnnealingReproducibleBySeed() {
    Design d = demoDesign();
    auto run = [&d](unsigned seed) {
        AnnealingParams params = quickParams();
        params.seed = seed;
        AnnealingPlacer sa(std::make_unique<ShelfPlacer>(), defaultCost(), defaultMoves(30), params);
        Placement p = d.initialPlacement();
        sa.place(d, p);
        return std::make_pair(p, sa.stats().bestCost);
    };
    auto first = run(5);
    auto second = run(5);
    CHECK_TRUE(first.first == second.first);
    CHECK_NEAR(first.second, second.second, 1e-12);
}

static void testAnnealingSeparatesStackedMacros() {
    Design d({0, 0, 200, 200}, 2);
    d.addMacro(Macro("a", 20, 20));
    d.addMacro(Macro("b", 20, 20));
    d.addMacro(Macro("c", 20, 20));
    AnnealingParams params;
    params.t0 = 2000.0;
    params.tMin = 1.0;
    params.cooling = 0.9;
    params.itersPerTemp = 200;
    params.seed = 8;
    Placement p = d.initialPlacement();
    StackPlacer stack;
    stack.place(d, p);
    CHECK_TRUE(!isLegal(d, p));
    AnnealingPlacer sa(std::make_unique<StackPlacer>(), defaultCost(), defaultMoves(30), params);
    sa.place(d, p);
    CHECK_TRUE(isLegal(d, p));
}

static void testDemoDesignEndToEnd() {
    Design d = demoDesign();
    auto cost = defaultCost();

    Placement shelf = d.initialPlacement();
    ClusteredShelfPlacer().place(d, shelf);
    CHECK_TRUE(!isLegal(d, shelf));

    AnnealingPlacer sa(std::make_unique<ClusteredShelfPlacer>(), cost, defaultMoves(40), AnnealingParams{});
    Placement p = d.initialPlacement();
    sa.place(d, p);
    CHECK_TRUE(isLegal(d, p));
    CHECK_TRUE(cost->evaluate(d, p) < cost->evaluate(d, shelf));
}

static void testAnnealingRejectsBadConfiguration() {
    auto cost = defaultCost();
    CHECK_THROWS(AnnealingPlacer(nullptr, cost, defaultMoves(5), AnnealingParams{}), std::invalid_argument);
    CHECK_THROWS(AnnealingPlacer(std::make_unique<ShelfPlacer>(), nullptr, defaultMoves(5), AnnealingParams{}),
                 std::invalid_argument);
    CHECK_THROWS(AnnealingPlacer(std::make_unique<ShelfPlacer>(), cost, {}, AnnealingParams{}),
                 std::invalid_argument);

    AnnealingParams badT;
    badT.tMin = 5000.0;
    CHECK_THROWS(AnnealingPlacer(std::make_unique<ShelfPlacer>(), cost, defaultMoves(5), badT),
                 std::invalid_argument);
    AnnealingParams badCooling;
    badCooling.cooling = 1.0;
    CHECK_THROWS(AnnealingPlacer(std::make_unique<ShelfPlacer>(), cost, defaultMoves(5), badCooling),
                 std::invalid_argument);
    AnnealingParams badIters;
    badIters.itersPerTemp = 0;
    CHECK_THROWS(AnnealingPlacer(std::make_unique<ShelfPlacer>(), cost, defaultMoves(5), badIters),
                 std::invalid_argument);
}

static void testDefaultCostMatchesWeights() {
    Design d = demoDesign();
    Placement p = d.initialPlacement();
    ShelfPlacer().place(d, p);
    double expected = HpwlCost().evaluate(d, p) +
                      10.0 * (OverlapCost().evaluate(d, p) + OutOfBoundsCost().evaluate(d, p) +
                              BlockageCost().evaluate(d, p));
    CHECK_NEAR(defaultCost()->evaluate(d, p), expected, 1e-9);
}

static void testReporterOutput() {
    Design d = demoDesign();
    Placement p = d.initialPlacement();
    ShelfPlacer().place(d, p);

    std::vector<std::shared_ptr<const CostFunction>> metrics = {std::make_shared<HpwlCost>(),
                                                                std::make_shared<OverlapCost>()};
    std::ostringstream out;
    Reporter reporter(out, metrics);
    reporter.printHeader();
    reporter.printRow("Shelf", d, p);
    reporter.printPositions(d, p);
    std::string text = out.str();
    CHECK_TRUE(text.find("hpwl") != std::string::npos);
    CHECK_TRUE(text.find("overlap") != std::string::npos);
    CHECK_TRUE(text.find("no") != std::string::npos);
    CHECK_TRUE(text.find("pll") != std::string::npos);
    CHECK_TRUE(text.find("fixed") != std::string::npos);
}

struct TestCase {
    const char* purpose;
    void (*fn)();
};

int main() {
    const TestCase tests[] = {
        {"геометрия: площадь пересечения, касание дает 0", testOverlapAreaGeometry},
        {"геометрия: inflate расширяет прямоугольник на все стороны", testInflate},
        {"поворот R90 меняет размеры и переносит пины по формуле", testRotationOfSizeAndPins},
        {"Macro отвергает неверные размеры и пины вне блока", testMacroValidation},
        {"Design отвергает неверные кристалл, halo, блокировку и цепи", testDesignValidation},
        {"fixed макрос стоит на месте, не вращается и не входит в movable", testFixedAndInitialPlacement},
        {"функции стоимости и размещатели отвергают размещение неверного размера", testSizeMismatchRejected},
        {"HPWL двухпиновой цепи с весом считается вручную", testHpwlTwoPinWeighted},
        {"HPWL многопиновой цепи берет габариты по всем пинам", testHpwlThreePinBoundingBox},
        {"HPWL учитывает положение пина после поворота", testHpwlUsesRotatedPins},
        {"OverlapCost: касание, пересечение и зазор 2 * halo", testOverlapCostWithHalo},
        {"OutOfBoundsCost считает площадь вне кристалла", testOutOfBoundsCost},
        {"BlockageCost суммирует пересечения с каждой зоной запрета", testBlockageCost},
        {"CompositeCost дает взвешенную сумму и не принимает null", testCompositeCostWeights},
        {"isLegal ловит каждое из пяти нарушений по отдельности", testLegalityDetectsEachViolation},
        {"UnionFind: объединение, повторное объединение, счетчик, цепочки", testUnionFindBasics},
        {"clusterIds: компоненты связности по цепям, одиночка отдельно", testClusterIds},
        {"undo каждого хода точно возвращает прежнее размещение", testMovesUndoRestoresPlacement},
        {"ходы не двигают fixed и не вращают запрещенные к повороту", testMovesNeverTouchFixedOrLockedOrientation},
        {"SwapMove меняет только координаты, ориентации остаются", testSwapMoveSwapsCoordinates},
        {"ходы сообщают, что делать нечего, если нет подходящих макросов", testMovesReportNothingToDo},
        {"ShiftMove не выходит за maxStep и отвергает maxStep <= 0", testShiftMoveStepBound},
        {"RelocateMove держит макрос внутри кристалла, большой макрос прижимает к краю", testRelocateKeepsMacroInsideChip},
        {"RandomPlacer: тот же seed дает то же размещение, другой seed другое", testRandomPlacerReproducible},
        {"RandomPlacer не выводит макросы за кристалл и не трогает fixed", testRandomPlacerStaysInsideChip},
        {"ShelfPlacer: позиции по рядам посчитаны вручную с учетом halo", testShelfPlacerPositions},
        {"ShelfPlacer: макрос шире кристалла не зацикливает перенос строки", testShelfPlacerOversizedMacro},
        {"ClusteredShelf ставит связанные макросы подряд, а Shelf нет", testClusteredShelfKeepsClustersTogether},
        {"контракт Placer: все наследники подставляются, fixed и запреты соблюдены", testPlacerContractForAllImplementations},
        {"Annealing возвращает не хуже старта, итог совпадает с bestCost", testAnnealingNeverWorseThanStart},
        {"Annealing воспроизводим при одинаковом seed", testAnnealingReproducibleBySeed},
        {"Annealing разводит наложенные макросы до допустимого размещения", testAnnealingSeparatesStackedMacros},
        {"сквозной тест на demoDesign: допустимо и дешевле стартового размещения", testDemoDesignEndToEnd},
        {"Annealing отвергает null, пустые ходы и неверные параметры", testAnnealingRejectsBadConfiguration},
        {"defaultCost равен hpwl плюс 10 штрафов", testDefaultCostMatchesWeights},
        {"Reporter печатает заголовок метрик, строку и позиции", testReporterOutput},
    };

    for (const auto& t : tests) {
        int before = g_failed;
        t.fn();
        std::cout << (g_failed == before ? "[ok]   " : "[FAIL] ") << t.purpose << "\n";
    }

    std::cout << "\nтестов: " << sizeof(tests) / sizeof(tests[0]) << ", проверок: " << g_checks
              << ", провалено: " << g_failed << "\n";
    return g_failed == 0 ? 0 : 1;
}
