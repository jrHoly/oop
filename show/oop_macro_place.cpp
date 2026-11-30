// g++ -o macro_simple macro_simple.cpp
#include <iostream>
#include <memory>
#include <string>
#include <vector>

// Класс 1: макро-блок Инкапсуляция: поля закрыты, доступ через методы
class Macro {
public:
    Macro(std::string name, int w, int h) : name_(name), w_(w), h_(h) {}
    void setPosition(int x, int y) { x_ = x; y_ = y; }
    int w() const { return w_; }
    int h() const { return h_; }
    void print() const { std::cout << "  " << name_ << " -> (" << x_ << ", " << y_ << ")\n"; }
private:
    std::string name_;
    int w_, h_;
    int x_ = 0, y_ = 0;
};

// Класс 2: абстрактный размещатель Общий код + метод, который у каждого свой
class Placer {
public:
    virtual ~Placer() = default;
    virtual std::string name() const = 0;              
    virtual void place(std::vector<Macro>& macros) = 0; 

    void run(std::vector<Macro>& macros) {            
        std::cout << name() << ":\n";
        place(macros);
        for (const auto& m : macros) m.print();
    }
};

// Класс 3: наследник - ставит макросы в ряд
class RowPlacer : public Placer {
public:
    std::string name() const override { return "RowPlacer"; }
    void place(std::vector<Macro>& macros) override {
        int x = 0;
        for (auto& m : macros) { m.setPosition(x, 0); x += m.w(); }
    }
};

// Класс 4: наследник - ставит макросы по диагонали
class DiagonalPlacer : public Placer {
public:
    std::string name() const override { return "DiagonalPlacer"; }
    void place(std::vector<Macro>& macros) override {
        int x = 0, y = 0;
        for (auto& m : macros) { m.setPosition(x, y); x += m.w(); y += m.h(); }
    }
};

int main() {
    std::vector<Macro> design = {{"sram", 40, 30}, {"cpu", 30, 30}, {"dsp", 25, 20}};

    std::vector<std::unique_ptr<Placer>> placers;     
    placers.push_back(std::make_unique<RowPlacer>());
    placers.push_back(std::make_unique<DiagonalPlacer>());

    for (auto& p : placers) {
        auto copy = design;
        p->run(copy);                                  
    }
}
