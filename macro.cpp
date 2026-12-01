#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <memory>
#include <string>
#include <vector>

class Macro {
    std::string name_; int w_; int h_; int x_ = 0; int y_ = 0;
public:
    Macro(std::string name, int w, int h) : name_(name), w_(w), h_(h) {}
    void setPosition(int x, int y) { x_ = x; y_ = y; }
    const std::string& getName() const { return name_; }
    int getW() const { return w_; }
    int getH() const { return h_; }
    int getX() const { return x_; }
    int getY() const { return y_; }
    int centerX() const { return x_ + w_ / 2; }
    int centerY() const { return y_ + h_ / 2; }
};

class Chip {
    int w_; int h_;
public:
    Chip(int w, int h) : w_(w), h_(h) {}
    int getW() const { return w_; }
    int getH() const { return h_; }
    bool contains(const Macro& m) const {
        return m.getX() >= 0 && m.getY() >= 0 &&
               m.getX() + m.getW() <= w_ && m.getY() + m.getH() <= h_;
    }
};

class Net {
    int a_; int b_;
public:
    Net(int a, int b) : a_(a), b_(b) {}
    int length(const std::vector<Macro>& macros) const {
        const Macro& m1 = macros[a_];
        const Macro& m2 = macros[b_];
        return std::abs(m1.centerX() - m2.centerX()) +
               std::abs(m1.centerY() - m2.centerY());
    }
};

class Placer {
protected:
    Chip chip_;
public:
    Placer(Chip chip) : chip_(chip) {}
    virtual ~Placer() = default;
    virtual std::string name() const = 0;
    virtual void place(std::vector<Macro>& macros) = 0;
};

class RowPlacer : public Placer {
public:
    using Placer::Placer;
    std::string name() const override { return "RowPlacer"; }
    void place(std::vector<Macro>& macros) override {
        int x = 0;
        for (auto& m : macros) {
            m.setPosition(x, 0);
            x += m.getW();
        }
    }
};

class DiagonalPlacer : public Placer {
public:
    using Placer::Placer;
    std::string name() const override { return "DiagonalPlacer"; }
    void place(std::vector<Macro>& macros) override {
        int x = 0, y = 0;
        for (auto& m : macros) {
            m.setPosition(x, y);
            x += m.getW();
            y += m.getH();
        }
    }
};

class ShelfPlacer : public Placer {
public:
    using Placer::Placer;
    std::string name() const override { return "ShelfPlacer"; }
    void place(std::vector<Macro>& macros) override {
        int x = 0, y = 0, rowH = 0;
        for (auto& m : macros) {
            if (x + m.getW() > chip_.getW()) {
                x = 0;
                y += rowH;
                rowH = 0;
            }
            m.setPosition(x, y);
            x += m.getW();
            rowH = std::max(rowH, m.getH());
        }
    }
};

class Metric {
public:
    virtual ~Metric() = default;
    virtual std::string name() const = 0;
    virtual int value(const std::vector<Macro>& macros) const = 0;
};

class WirelengthMetric : public Metric {
    std::vector<Net> nets_;
public:
    WirelengthMetric(std::vector<Net> nets) : nets_(nets) {}
    std::string name() const override { return "длина связей"; }
    int value(const std::vector<Macro>& macros) const override {
        int total = 0;
        for (const auto& n : nets_) total += n.length(macros);
        return total;
    }
};

class OutOfBoundsMetric : public Metric {
    Chip chip_;
public:
    OutOfBoundsMetric(Chip chip) : chip_(chip) {}
    std::string name() const override { return "вышло за границы"; }
    int value(const std::vector<Macro>& macros) const override {
        int count = 0;
        for (const auto& m : macros) {
            if (!chip_.contains(m)) ++count;
        }
        return count;
    }
};

class Reporter {
public:
    void print(const std::string& placerName,
               const std::vector<Macro>& macros,
               const std::vector<std::unique_ptr<Metric>>& metrics) const {
        std::cout << placerName << ":\n";
        for (const auto& m : macros) {
            std::cout << "  " << m.getName() << " (" << m.getX() << ", " << m.getY()
                      << ") " << m.getW() << "x" << m.getH() << "\n";
        }
        for (const auto& metric : metrics) {
            std::cout << "  " << metric->name() << ": " << metric->value(macros) << "\n";
        }
        std::cout << "\n";
    }
};

int main() {
    Chip chip(100, 100);

    std::vector<Macro> design = {
        {"a", 10, 20}, {"b", 40, 30}, {"c", 15, 60}, {"d", 50, 25}, {"e", 30, 30}
    };
    std::vector<Net> nets = { {0, 1}, {1, 2}, {2, 3}, {3, 4}, {0, 4} };

    std::vector<std::unique_ptr<Metric>> metrics;
    metrics.push_back(std::make_unique<WirelengthMetric>(nets));
    metrics.push_back(std::make_unique<OutOfBoundsMetric>(chip));

    std::vector<std::unique_ptr<Placer>> placers;
    placers.push_back(std::make_unique<RowPlacer>(chip));
    placers.push_back(std::make_unique<DiagonalPlacer>(chip));
    placers.push_back(std::make_unique<ShelfPlacer>(chip));

    Reporter reporter;
    for (auto& p : placers) {
        auto macros = design;
        p->place(macros);
        reporter.print(p->name(), macros, metrics);
    }
}
