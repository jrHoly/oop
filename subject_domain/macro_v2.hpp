#pragma once

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <iomanip>
#include <iostream>
#include <memory>
#include <numeric>
#include <random>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace mp {

struct Point {
    int x = 0;
    int y = 0;
};

using Pin = Point;

struct Rect {
    int x = 0;
    int y = 0;
    int w = 0;
    int h = 0;
    int right() const { return x + w; }
    int top() const { return y + h; }
    long long area() const { return static_cast<long long>(w) * h; }
};

inline Rect inflate(const Rect& r, int d) {
    return {r.x - d, r.y - d, r.w + 2 * d, r.h + 2 * d};
}

inline long long overlapArea(const Rect& a, const Rect& b) {
    int ox = std::min(a.right(), b.right()) - std::max(a.x, b.x);
    int oy = std::min(a.top(), b.top()) - std::max(a.y, b.y);
    if (ox <= 0 || oy <= 0) return 0;
    return static_cast<long long>(ox) * oy;
}

enum class Orientation { R0, R90 };

inline Orientation flipped(Orientation o) {
    return o == Orientation::R0 ? Orientation::R90 : Orientation::R0;
}

inline const char* toString(Orientation o) {
    return o == Orientation::R0 ? "R0" : "R90";
}

struct Slot {
    int x = 0;
    int y = 0;
    Orientation orient = Orientation::R0;
};

inline bool operator==(const Slot& a, const Slot& b) {
    return a.x == b.x && a.y == b.y && a.orient == b.orient;
}

class Placement {
public:
    Placement() = default;
    explicit Placement(std::size_t n) : slots_(n) {}

    Slot& operator[](std::size_t i) { return slots_[i]; }
    const Slot& operator[](std::size_t i) const { return slots_[i]; }
    std::size_t size() const { return slots_.size(); }

    bool operator==(const Placement& other) const { return slots_ == other.slots_; }

private:
    std::vector<Slot> slots_;
};

class Macro {
public:
    Macro(std::string name, int w, int h, std::vector<Pin> pins = {})
        : name_(std::move(name)), w_(w), h_(h), pins_(std::move(pins)) {
        if (w_ <= 0 || h_ <= 0) throw std::invalid_argument("macro size must be positive: " + name_);
        for (const Pin& p : pins_) {
            if (p.x < 0 || p.x > w_ || p.y < 0 || p.y > h_)
                throw std::invalid_argument("pin outside macro: " + name_);
        }
    }

    Macro& fixAt(int x, int y) {
        fixed_ = true;
        fx_ = x;
        fy_ = y;
        rotatable_ = false;
        return *this;
    }

    Macro& setRotatable(bool value) {
        rotatable_ = value && !fixed_;
        return *this;
    }

    const std::string& name() const { return name_; }
    bool fixed() const { return fixed_; }
    bool rotatable() const { return rotatable_; }
    Point fixedPosition() const { return {fx_, fy_}; }
    int pinCount() const { return static_cast<int>(pins_.size()); }

    int width(Orientation o) const { return o == Orientation::R0 ? w_ : h_; }
    int height(Orientation o) const { return o == Orientation::R0 ? h_ : w_; }

    Pin pinOffset(int k, Orientation o) const {
        const Pin& p = pins_[k];
        if (o == Orientation::R0) return p;
        return {h_ - p.y, p.x};
    }

private:
    std::string name_;
    int w_;
    int h_;
    std::vector<Pin> pins_;
    bool fixed_ = false;
    int fx_ = 0;
    int fy_ = 0;
    bool rotatable_ = true;
};

struct PinRef {
    int macro;
    int pin;
};

struct Net {
    std::string name;
    std::vector<PinRef> pins;
    double weight = 1.0;
};

class Design {
public:
    Design(Rect chip, int halo) : chip_(chip), halo_(halo) {
        if (chip_.w <= 0 || chip_.h <= 0) throw std::invalid_argument("chip size must be positive");
        if (halo_ < 0) throw std::invalid_argument("halo must not be negative");
    }

    int addMacro(Macro m) {
        macros_.push_back(std::move(m));
        return static_cast<int>(macros_.size()) - 1;
    }

    void addNet(Net n) {
        if (n.pins.size() < 2) throw std::invalid_argument("net needs at least two pins: " + n.name);
        if (n.weight <= 0) throw std::invalid_argument("net weight must be positive: " + n.name);
        for (const PinRef& r : n.pins) {
            if (r.macro < 0 || r.macro >= static_cast<int>(macros_.size()))
                throw std::out_of_range("net refers to unknown macro: " + n.name);
            if (r.pin < 0 || r.pin >= macros_[r.macro].pinCount())
                throw std::out_of_range("net refers to unknown pin: " + n.name);
        }
        nets_.push_back(std::move(n));
    }

    void addBlockage(Rect r) {
        if (r.w <= 0 || r.h <= 0) throw std::invalid_argument("blockage size must be positive");
        blockages_.push_back(r);
    }

    const Rect& chip() const { return chip_; }
    int halo() const { return halo_; }
    std::size_t size() const { return macros_.size(); }
    const std::vector<Macro>& macros() const { return macros_; }
    const std::vector<Net>& nets() const { return nets_; }
    const std::vector<Rect>& blockages() const { return blockages_; }

    std::vector<int> movableIndices() const {
        std::vector<int> result;
        for (std::size_t i = 0; i < macros_.size(); ++i)
            if (!macros_[i].fixed()) result.push_back(static_cast<int>(i));
        return result;
    }

    Placement initialPlacement() const {
        Placement p(macros_.size());
        for (std::size_t i = 0; i < macros_.size(); ++i) {
            if (macros_[i].fixed()) {
                p[i].x = macros_[i].fixedPosition().x;
                p[i].y = macros_[i].fixedPosition().y;
            }
        }
        return p;
    }

    void requireMatches(const Placement& p) const {
        if (p.size() != macros_.size()) throw std::invalid_argument("placement size does not match design");
    }

    Rect rectOf(int i, const Placement& p) const {
        const Slot& s = p[i];
        const Macro& m = macros_[i];
        return {s.x, s.y, m.width(s.orient), m.height(s.orient)};
    }

    Point pinPosition(const PinRef& r, const Placement& p) const {
        const Slot& s = p[r.macro];
        Pin off = macros_[r.macro].pinOffset(r.pin, s.orient);
        return {s.x + off.x, s.y + off.y};
    }

private:
    Rect chip_;
    int halo_;
    std::vector<Macro> macros_;
    std::vector<Net> nets_;
    std::vector<Rect> blockages_;
};

class CostFunction {
public:
    virtual ~CostFunction() = default;
    virtual std::string name() const = 0;
    virtual double evaluate(const Design& d, const Placement& p) const = 0;
};

class HpwlCost : public CostFunction {
public:
    std::string name() const override { return "hpwl"; }

    double evaluate(const Design& d, const Placement& p) const override {
        d.requireMatches(p);
        double total = 0;
        for (const Net& n : d.nets()) {
            Point first = d.pinPosition(n.pins[0], p);
            int minX = first.x, maxX = first.x, minY = first.y, maxY = first.y;
            for (std::size_t k = 1; k < n.pins.size(); ++k) {
                Point q = d.pinPosition(n.pins[k], p);
                minX = std::min(minX, q.x);
                maxX = std::max(maxX, q.x);
                minY = std::min(minY, q.y);
                maxY = std::max(maxY, q.y);
            }
            total += n.weight * ((maxX - minX) + (maxY - minY));
        }
        return total;
    }
};

class OverlapCost : public CostFunction {
public:
    std::string name() const override { return "overlap"; }

    double evaluate(const Design& d, const Placement& p) const override {
        d.requireMatches(p);
        long long total = 0;
        for (std::size_t i = 0; i < d.size(); ++i) {
            Rect a = inflate(d.rectOf(static_cast<int>(i), p), d.halo());
            for (std::size_t j = i + 1; j < d.size(); ++j) {
                Rect b = inflate(d.rectOf(static_cast<int>(j), p), d.halo());
                total += overlapArea(a, b);
            }
        }
        return static_cast<double>(total);
    }
};

class OutOfBoundsCost : public CostFunction {
public:
    std::string name() const override { return "outside"; }

    double evaluate(const Design& d, const Placement& p) const override {
        d.requireMatches(p);
        long long total = 0;
        for (std::size_t i = 0; i < d.size(); ++i) {
            Rect r = d.rectOf(static_cast<int>(i), p);
            total += r.area() - overlapArea(d.chip(), r);
        }
        return static_cast<double>(total);
    }
};

class BlockageCost : public CostFunction {
public:
    std::string name() const override { return "blockage"; }

    double evaluate(const Design& d, const Placement& p) const override {
        d.requireMatches(p);
        long long total = 0;
        for (std::size_t i = 0; i < d.size(); ++i) {
            Rect r = d.rectOf(static_cast<int>(i), p);
            for (const Rect& b : d.blockages()) total += overlapArea(r, b);
        }
        return static_cast<double>(total);
    }
};

class CompositeCost : public CostFunction {
public:
    CompositeCost& add(std::shared_ptr<const CostFunction> fn, double weight) {
        if (!fn) throw std::invalid_argument("cost function must not be null");
        terms_.push_back({std::move(fn), weight});
        return *this;
    }

    std::string name() const override { return "composite"; }

    double evaluate(const Design& d, const Placement& p) const override {
        double total = 0;
        for (const Term& t : terms_) total += t.weight * t.fn->evaluate(d, p);
        return total;
    }

private:
    struct Term {
        std::shared_ptr<const CostFunction> fn;
        double weight;
    };
    std::vector<Term> terms_;
};

inline bool fixedStayInPlace(const Design& d, const Placement& p) {
    d.requireMatches(p);
    for (std::size_t i = 0; i < d.size(); ++i) {
        const Macro& m = d.macros()[i];
        if (!m.fixed()) continue;
        if (p[i].x != m.fixedPosition().x || p[i].y != m.fixedPosition().y) return false;
        if (p[i].orient != Orientation::R0) return false;
    }
    return true;
}

inline bool isLegal(const Design& d, const Placement& p) {
    return OverlapCost().evaluate(d, p) == 0 && OutOfBoundsCost().evaluate(d, p) == 0 &&
           BlockageCost().evaluate(d, p) == 0 && fixedStayInPlace(d, p);
}

class UnionFind {
public:
    explicit UnionFind(int n) : parent_(n), size_(n, 1), count_(n) {
        std::iota(parent_.begin(), parent_.end(), 0);
    }

    int find(int x) {
        int root = x;
        while (parent_[root] != root) root = parent_[root];
        while (parent_[x] != root) {
            int next = parent_[x];
            parent_[x] = root;
            x = next;
        }
        return root;
    }

    bool unite(int a, int b) {
        int ra = find(a);
        int rb = find(b);
        if (ra == rb) return false;
        if (size_[ra] < size_[rb]) std::swap(ra, rb);
        parent_[rb] = ra;
        size_[ra] += size_[rb];
        --count_;
        return true;
    }

    int count() const { return count_; }

private:
    std::vector<int> parent_;
    std::vector<int> size_;
    int count_;
};

inline std::vector<int> clusterIds(const Design& d) {
    UnionFind uf(static_cast<int>(d.size()));
    for (const Net& n : d.nets())
        for (std::size_t k = 1; k < n.pins.size(); ++k) uf.unite(n.pins[0].macro, n.pins[k].macro);

    std::vector<int> rootToId(d.size(), -1);
    std::vector<int> ids(d.size(), -1);
    int next = 0;
    for (std::size_t i = 0; i < d.size(); ++i) {
        int root = uf.find(static_cast<int>(i));
        if (rootToId[root] < 0) rootToId[root] = next++;
        ids[i] = rootToId[root];
    }
    return ids;
}

inline int randInt(std::mt19937& rng, int lo, int hi) {
    return std::uniform_int_distribution<int>(lo, hi)(rng);
}

class Move {
public:
    virtual ~Move() = default;
    virtual std::string name() const = 0;
    virtual bool apply(const Design& d, Placement& p, std::mt19937& rng) = 0;
    virtual void undo(Placement& p) = 0;
};

class ShiftMove : public Move {
public:
    explicit ShiftMove(int maxStep) : maxStep_(maxStep) {
        if (maxStep_ <= 0) throw std::invalid_argument("maxStep must be positive");
    }

    std::string name() const override { return "shift"; }

    bool apply(const Design& d, Placement& p, std::mt19937& rng) override {
        std::vector<int> movable = d.movableIndices();
        if (movable.empty()) return false;
        int i = movable[randInt(rng, 0, static_cast<int>(movable.size()) - 1)];
        int dx = randInt(rng, -maxStep_, maxStep_);
        int dy = randInt(rng, -maxStep_, maxStep_);
        if (dx == 0 && dy == 0) return false;
        idx_ = i;
        saved_ = p[i];
        p[i].x += dx;
        p[i].y += dy;
        return true;
    }

    void undo(Placement& p) override {
        if (idx_ >= 0) p[idx_] = saved_;
    }

private:
    int maxStep_;
    int idx_ = -1;
    Slot saved_;
};

class SwapMove : public Move {
public:
    std::string name() const override { return "swap"; }

    bool apply(const Design& d, Placement& p, std::mt19937& rng) override {
        std::vector<int> movable = d.movableIndices();
        if (movable.size() < 2) return false;
        int a = randInt(rng, 0, static_cast<int>(movable.size()) - 1);
        int b = randInt(rng, 0, static_cast<int>(movable.size()) - 2);
        if (b >= a) ++b;
        int i = movable[a];
        int j = movable[b];
        if (p[i].x == p[j].x && p[i].y == p[j].y) return false;
        i_ = i;
        j_ = j;
        savedI_ = p[i];
        savedJ_ = p[j];
        std::swap(p[i].x, p[j].x);
        std::swap(p[i].y, p[j].y);
        return true;
    }

    void undo(Placement& p) override {
        if (i_ < 0) return;
        p[i_] = savedI_;
        p[j_] = savedJ_;
    }

private:
    int i_ = -1;
    int j_ = -1;
    Slot savedI_;
    Slot savedJ_;
};

class RotateMove : public Move {
public:
    std::string name() const override { return "rotate"; }

    bool apply(const Design& d, Placement& p, std::mt19937& rng) override {
        std::vector<int> candidates;
        for (int i : d.movableIndices())
            if (d.macros()[i].rotatable()) candidates.push_back(i);
        if (candidates.empty()) return false;
        int i = candidates[randInt(rng, 0, static_cast<int>(candidates.size()) - 1)];
        idx_ = i;
        saved_ = p[i];
        p[i].orient = flipped(p[i].orient);
        return true;
    }

    void undo(Placement& p) override {
        if (idx_ >= 0) p[idx_] = saved_;
    }

private:
    int idx_ = -1;
    Slot saved_;
};

class RelocateMove : public Move {
public:
    std::string name() const override { return "relocate"; }

    bool apply(const Design& d, Placement& p, std::mt19937& rng) override {
        std::vector<int> movable = d.movableIndices();
        if (movable.empty()) return false;
        int i = movable[randInt(rng, 0, static_cast<int>(movable.size()) - 1)];
        Rect r = d.rectOf(i, p);
        const Rect& chip = d.chip();
        int maxX = std::max(chip.x, chip.right() - r.w);
        int maxY = std::max(chip.y, chip.top() - r.h);
        idx_ = i;
        saved_ = p[i];
        p[i].x = randInt(rng, chip.x, maxX);
        p[i].y = randInt(rng, chip.y, maxY);
        return true;
    }

    void undo(Placement& p) override {
        if (idx_ >= 0) p[idx_] = saved_;
    }

private:
    int idx_ = -1;
    Slot saved_;
};

inline std::vector<std::unique_ptr<Move>> defaultMoves(int shiftStep) {
    std::vector<std::unique_ptr<Move>> moves;
    moves.push_back(std::make_unique<ShiftMove>(shiftStep));
    moves.push_back(std::make_unique<SwapMove>());
    moves.push_back(std::make_unique<RotateMove>());
    moves.push_back(std::make_unique<RelocateMove>());
    return moves;
}

class Placer {
public:
    virtual ~Placer() = default;
    virtual std::string name() const = 0;
    virtual void place(const Design& d, Placement& p) = 0;
};

class RandomPlacer : public Placer {
public:
    explicit RandomPlacer(unsigned seed) : seed_(seed) {}

    std::string name() const override { return "Random"; }

    void place(const Design& d, Placement& p) override {
        d.requireMatches(p);
        std::mt19937 rng(seed_);
        const Rect& chip = d.chip();
        for (int i : d.movableIndices()) {
            const Macro& m = d.macros()[i];
            p[i].orient = (m.rotatable() && randInt(rng, 0, 1) == 1) ? Orientation::R90 : Orientation::R0;
            int w = m.width(p[i].orient);
            int h = m.height(p[i].orient);
            p[i].x = randInt(rng, chip.x, std::max(chip.x, chip.right() - w));
            p[i].y = randInt(rng, chip.y, std::max(chip.y, chip.top() - h));
        }
    }

private:
    unsigned seed_;
};

class ShelfPlacer : public Placer {
public:
    std::string name() const override { return "Shelf"; }

    void place(const Design& d, Placement& p) override {
        d.requireMatches(p);
        const Rect& chip = d.chip();
        const int gap = 2 * d.halo();
        int x = chip.x;
        int y = chip.y;
        int rowHeight = 0;
        for (int i : order(d)) {
            const Macro& m = d.macros()[i];
            int w = m.width(Orientation::R0);
            int h = m.height(Orientation::R0);
            if (x + w > chip.right() && x > chip.x) {
                x = chip.x;
                y += rowHeight + gap;
                rowHeight = 0;
            }
            p[i].orient = Orientation::R0;
            p[i].x = x;
            p[i].y = y;
            x += w + gap;
            rowHeight = std::max(rowHeight, h);
        }
    }

protected:
    virtual std::vector<int> order(const Design& d) const {
        std::vector<int> result = d.movableIndices();
        std::stable_sort(result.begin(), result.end(), [&d](int a, int b) {
            return d.macros()[a].height(Orientation::R0) > d.macros()[b].height(Orientation::R0);
        });
        return result;
    }
};

class ClusteredShelfPlacer : public ShelfPlacer {
public:
    std::string name() const override { return "ClusteredShelf"; }

protected:
    std::vector<int> order(const Design& d) const override {
        std::vector<int> ids = clusterIds(d);
        std::vector<int> result = d.movableIndices();
        std::stable_sort(result.begin(), result.end(), [&d, &ids](int a, int b) {
            if (ids[a] != ids[b]) return ids[a] < ids[b];
            return d.macros()[a].height(Orientation::R0) > d.macros()[b].height(Orientation::R0);
        });
        return result;
    }
};

struct AnnealingParams {
    double t0 = 1000.0;
    double tMin = 1.0;
    double cooling = 0.95;
    int itersPerTemp = 300;
    unsigned seed = 1;
};

struct AnnealingStats {
    double initialCost = 0;
    double bestCost = 0;
    long long tried = 0;
    long long accepted = 0;
};

class AnnealingPlacer : public Placer {
public:
    AnnealingPlacer(std::unique_ptr<Placer> initial, std::shared_ptr<const CostFunction> cost,
                    std::vector<std::unique_ptr<Move>> moves, AnnealingParams params)
        : initial_(std::move(initial)), cost_(std::move(cost)), moves_(std::move(moves)), params_(params) {
        if (!initial_) throw std::invalid_argument("initial placer must not be null");
        if (!cost_) throw std::invalid_argument("cost function must not be null");
        if (moves_.empty()) throw std::invalid_argument("at least one move is required");
        if (params_.t0 <= 0 || params_.tMin <= 0 || params_.tMin > params_.t0)
            throw std::invalid_argument("bad temperature range");
        if (params_.cooling <= 0 || params_.cooling >= 1) throw std::invalid_argument("cooling must be in (0, 1)");
        if (params_.itersPerTemp <= 0) throw std::invalid_argument("itersPerTemp must be positive");
    }

    std::string name() const override { return "Annealing(" + initial_->name() + ")"; }

    const AnnealingStats& stats() const { return stats_; }

    void place(const Design& d, Placement& p) override {
        d.requireMatches(p);
        initial_->place(d, p);

        std::mt19937 rng(params_.seed);
        std::uniform_real_distribution<double> unit(0.0, 1.0);

        Placement current = p;
        double currentCost = cost_->evaluate(d, current);
        Placement best = current;
        double bestCost = currentCost;

        stats_ = AnnealingStats{};
        stats_.initialCost = currentCost;

        for (double t = params_.t0; t > params_.tMin; t *= params_.cooling) {
            for (int it = 0; it < params_.itersPerTemp; ++it) {
                Move& move = *moves_[randInt(rng, 0, static_cast<int>(moves_.size()) - 1)];
                if (!move.apply(d, current, rng)) continue;
                ++stats_.tried;

                double candidateCost = cost_->evaluate(d, current);
                double delta = candidateCost - currentCost;
                if (delta <= 0 || unit(rng) < std::exp(-delta / t)) {
                    ++stats_.accepted;
                    currentCost = candidateCost;
                    if (currentCost < bestCost) {
                        bestCost = currentCost;
                        best = current;
                    }
                } else {
                    move.undo(current);
                }
            }
        }

        stats_.bestCost = bestCost;
        p = best;
    }

private:
    std::unique_ptr<Placer> initial_;
    std::shared_ptr<const CostFunction> cost_;
    std::vector<std::unique_ptr<Move>> moves_;
    AnnealingParams params_;
    AnnealingStats stats_;
};

class Reporter {
public:
    Reporter(std::ostream& out, std::vector<std::shared_ptr<const CostFunction>> metrics)
        : out_(out), metrics_(std::move(metrics)) {}

    void printHeader() const {
        out_ << std::left << std::setw(26) << "placer";
        for (const auto& m : metrics_) out_ << std::right << std::setw(10) << m->name();
        out_ << std::right << std::setw(8) << "legal" << "\n";
    }

    void printRow(const std::string& placerName, const Design& d, const Placement& p) const {
        out_ << std::left << std::setw(26) << placerName;
        for (const auto& m : metrics_) out_ << std::right << std::setw(10) << std::fixed << std::setprecision(0) << m->evaluate(d, p);
        out_ << std::right << std::setw(8) << (isLegal(d, p) ? "yes" : "no") << "\n";
    }

    void printPositions(const Design& d, const Placement& p) const {
        for (std::size_t i = 0; i < d.size(); ++i) {
            const Macro& m = d.macros()[i];
            out_ << "  " << std::left << std::setw(8) << m.name() << std::right << " x=" << std::setw(4) << p[i].x
                 << " y=" << std::setw(4) << p[i].y << " " << std::setw(3) << toString(p[i].orient)
                 << (m.fixed() ? "  fixed" : "") << "\n";
        }
    }

private:
    std::ostream& out_;
    std::vector<std::shared_ptr<const CostFunction>> metrics_;
};

inline std::shared_ptr<const CostFunction> defaultCost() {
    auto cost = std::make_shared<CompositeCost>();
    cost->add(std::make_shared<HpwlCost>(), 1.0);
    cost->add(std::make_shared<OverlapCost>(), 10.0);
    cost->add(std::make_shared<OutOfBoundsCost>(), 10.0);
    cost->add(std::make_shared<BlockageCost>(), 10.0);
    return cost;
}

inline Design demoDesign() {
    Design d({0, 0, 260, 260}, 3);

    int cpu0 = d.addMacro(Macro("cpu0", 80, 60, {{0, 30}, {80, 30}, {40, 60}}));
    int cpu1 = d.addMacro(Macro("cpu1", 80, 60, {{0, 30}, {80, 30}, {40, 60}}));
    int l2 = d.addMacro(Macro("l2", 100, 50, {{0, 25}, {100, 25}, {50, 0}}));
    int sram0 = d.addMacro(Macro("sram0", 60, 60, {{0, 30}, {60, 30}}));
    int sram1 = d.addMacro(Macro("sram1", 60, 60, {{0, 30}, {60, 30}}));
    int sram2 = d.addMacro(Macro("sram2", 60, 40, {{0, 20}, {60, 20}}));
    int pll = d.addMacro(Macro("pll", 30, 30, {{15, 30}, {30, 15}}).fixAt(10, 10));
    int phy = d.addMacro(Macro("phy", 90, 55, {{0, 27}, {90, 27}}));
    int io = d.addMacro(Macro("io", 40, 40, {{0, 20}, {40, 20}}).setRotatable(false));

    d.addBlockage({110, 110, 40, 40});

    d.addNet({"cpu_bus", {{cpu0, 1}, {cpu1, 0}, {l2, 0}}, 2.0});
    d.addNet({"l2_mem", {{l2, 1}, {sram0, 0}, {sram1, 0}}, 1.0});
    d.addNet({"mem_chain", {{sram0, 1}, {sram1, 1}, {sram2, 0}}, 1.0});
    d.addNet({"cpu_top", {{cpu0, 2}, {cpu1, 2}, {l2, 2}}, 0.5});
    d.addNet({"clk_io", {{pll, 0}, {phy, 0}, {io, 0}}, 1.5});
    d.addNet({"phy_io", {{phy, 1}, {io, 1}, {pll, 1}}, 1.0});
    return d;
}

}  // namespace mp
