#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <memory>
#include <random>
#include <string>
#include <vector>

struct Rect {
    int x, y, w, h;
    int overlap(const Rect& o) const {
        int dx = std::min(x + w, o.x + o.w) - std::max(x, o.x);
        int dy = std::min(y + h, o.y + o.h) - std::max(y, o.y);
        return (dx > 0 && dy > 0) ? dx * dy : 0;
    }
    int gap(const Rect& o) const {
        int gx = std::max({0, x - (o.x + o.w), o.x - (x + w)});
        int gy = std::max({0, y - (o.y + o.h), o.y - (y + h)});
        return gx + gy;
    }
};

class Cage {
public:
    Cage(std::string name, char species, Rect r, bool isNew = false)
        : name_(std::move(name)), species_(species), rect_(r), origin_(r), isNew_(isNew) {}
    const std::string& name() const { return name_; }
    char species() const { return species_; }
    const Rect& rect() const { return rect_; }
    const Rect& origin() const { return origin_; }
    bool isNew() const { return isNew_; }
    int displacement() const { return std::abs(rect_.x - origin_.x) + std::abs(rect_.y - origin_.y); }
    void moveTo(int x, int y) { rect_.x = x; rect_.y = y; }
private:
    std::string name_;
    char species_;
    Rect rect_, origin_;
    bool isNew_;
};

class Zoo {
public:
    Zoo(int w, int h) : width_(w), height_(h) {}
    void add(const Cage& c) { cages_.push_back(c); }
    std::vector<Cage>& cages() { return cages_; }
    const std::vector<Cage>& cages() const { return cages_; }
    int width() const { return width_; }
    int height() const { return height_; }
    bool inside(const Rect& r) const { return r.x >= 0 && r.y >= 0 && r.x + r.w <= width_ && r.y + r.h <= height_; }
private:
    int width_, height_;
    std::vector<Cage> cages_;
};

class ICostTerm {
public:
    virtual ~ICostTerm() = default;
    virtual std::string name() const = 0;
    virtual double evaluate(const Zoo& zoo) const = 0;
};

class PairCost : public ICostTerm {
public:
    explicit PairCost(double w) : weight_(w) {}
    double evaluate(const Zoo& zoo) const override {
        const auto& c = zoo.cages();
        double s = 0;
        for (size_t i = 0; i < c.size(); ++i)
            for (size_t j = i + 1; j < c.size(); ++j) s += pair(c[i], c[j]);
        return weight_ * s;
    }
protected:
    virtual double pair(const Cage& a, const Cage& b) const = 0;
    double weight_;
};

class NearnessCost : public PairCost {
public:
    using PairCost::PairCost;
    std::string name() const override { return "близость"; }
protected:
    double pair(const Cage& a, const Cage& b) const override {
        return a.species() == b.species() ? a.rect().gap(b.rect()) : 0;
    }
};

class OverlapCost : public PairCost {
public:
    using PairCost::PairCost;
    std::string name() const override { return "перекрытия"; }
protected:
    double pair(const Cage& a, const Cage& b) const override { return a.rect().overlap(b.rect()); }
};

class MoveCost : public ICostTerm {
public:
    explicit MoveCost(double w) : weight_(w) {}
    std::string name() const override { return "переносы"; }
    double evaluate(const Zoo& zoo) const override {
        double s = 0;
        for (const auto& c : zoo.cages()) if (!c.isNew()) s += c.displacement();
        return weight_ * s;
    }
private:
    double weight_;
};

class CostFunction {
public:
    CostFunction& add(std::unique_ptr<ICostTerm> t) { terms_.push_back(std::move(t)); return *this; }
    double total(const Zoo& zoo) const {
        double s = 0;
        for (const auto& t : terms_) s += t->evaluate(zoo);
        return s;
    }
    const std::vector<std::unique_ptr<ICostTerm>>& terms() const { return terms_; }
private:
    std::vector<std::unique_ptr<ICostTerm>> terms_;
};

class IOptimizer {
public:
    virtual ~IOptimizer() = default;
    virtual Zoo optimize(Zoo zoo, const CostFunction& cost) = 0;
};

class SimulatedAnnealing : public IOptimizer {
public:
    SimulatedAnnealing(unsigned seed, int iters, double t0, double cooling)
        : rng_(seed), iters_(iters), t0_(t0), cooling_(cooling) {}
    Zoo optimize(Zoo zoo, const CostFunction& cost) override {
        Zoo best = zoo;
        double cur = cost.total(zoo), bestCost = cur, T = t0_;
        for (int it = 0; it < iters_; ++it, T *= cooling_) {
            size_t i = (u_(rng_) < 0.5) ? zoo.cages().size() - 1 : rng_() % zoo.cages().size();
            Cage& c = zoo.cages()[i];
            Rect old = c.rect();
            if (!perturb(zoo, c)) { c.moveTo(old.x, old.y); continue; }
            double next = cost.total(zoo);
            if (next <= cur || u_(rng_) < std::exp((cur - next) / T)) {
                cur = next;
                if (cur < bestCost) { bestCost = cur; best = zoo; }
            } else {
                c.moveTo(old.x, old.y);
            }
        }
        return best;
    }
private:
    bool perturb(const Zoo& zoo, Cage& c) {
        const Rect& r = c.rect();
        if (c.isNew() && u_(rng_) < 0.2)
            c.moveTo(rng_() % (zoo.width() - r.w + 1), rng_() % (zoo.height() - r.h + 1));
        else
            c.moveTo(r.x + (int)(rng_() % 3) - 1, r.y + (int)(rng_() % 3) - 1);
        return zoo.inside(c.rect());
    }
    std::mt19937 rng_;
    std::uniform_real_distribution<double> u_{0.0, 1.0};
    int iters_;
    double t0_, cooling_;
};

class IRenderer {
public:
    virtual ~IRenderer() = default;
    virtual void render(const Zoo& zoo, const CostFunction& cost, const std::string& title) const = 0;
};

class AsciiRenderer : public IRenderer {
public:
    void render(const Zoo& zoo, const CostFunction& cost, const std::string& title) const override {
        std::vector<std::string> g(zoo.height(), std::string(zoo.width(), '.'));
        for (const auto& c : zoo.cages())
            for (int y = c.rect().y; y < c.rect().y + c.rect().h; ++y)
                for (int x = c.rect().x; x < c.rect().x + c.rect().w; ++x)
                    g[y][x] = c.isNew() ? (char)std::tolower(c.species()) : c.species();
        std::printf("\n%s:", title.c_str());
        for (const auto& t : cost.terms()) std::printf(" %s=%.0f", t->name().c_str(), t->evaluate(zoo));
        std::printf(" итого=%.0f\n", cost.total(zoo));
        for (const auto& row : g) std::printf("  %s\n", row.c_str());
        for (const auto& c : zoo.cages())
            if (c.isNew() || c.displacement() > 0)
                std::printf("  %-12s (%d,%d) -> (%d,%d)\n", c.name().c_str(),
                            c.origin().x, c.origin().y, c.rect().x, c.rect().y);
    }
};

int main(int argc, char** argv) {
    unsigned seed = argc > 1 ? std::atoi(argv[1]) : 42;
    Zoo zoo(32, 16);
    zoo.add({"Львы-1", 'L', {1, 1, 6, 4}});
    zoo.add({"Львы-2", 'L', {1, 6, 5, 4}});
    zoo.add({"Зебры-1", 'Z', {9, 1, 7, 5}});
    zoo.add({"Зебры-2", 'Z', {24, 10, 6, 5}});
    zoo.add({"Обезьяны-1", 'M', {17, 1, 5, 4}});
    zoo.add({"Обезьяны-2", 'M', {17, 9, 5, 5}});
    zoo.add({"Пингвины", 'P', {9, 9, 6, 5}});
    std::mt19937 rng(seed);
    zoo.add({"Львы-новые", 'L', {(int)(rng() % 28), (int)(rng() % 13), 5, 4}, true});

    CostFunction cost;
    cost.add(std::make_unique<NearnessCost>(1.0))
        .add(std::make_unique<MoveCost>(4.0))
        .add(std::make_unique<OverlapCost>(1000.0));

    std::unique_ptr<IRenderer> renderer = std::make_unique<AsciiRenderer>();
    std::unique_ptr<IOptimizer> optimizer = std::make_unique<SimulatedAnnealing>(seed, 200000, 200.0, 0.99995);

    renderer->render(zoo, cost, "До");
    renderer->render(optimizer->optimize(zoo, cost), cost, "После");
    return 0;
}
