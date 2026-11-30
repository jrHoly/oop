#include <iostream>
#include <memory>
#include <string>
#include <vector>

class Macro {
    std::string name_; int x_; int y_; int w_; int h_;
    public:
    Macro(std::string name, int x, int y) : name_(name), x_(x), y_(y) {}
    int w() const{return w_;}
    int h() const {return h_;}
    int x() const {return x_;}
    int y() const {return y_;}
    void setPosition(int x, int y) { x_ = x; y_ = y ;}
    void draw() const {std::cout << " имя: "<< name_ << " x: " << x_ << " y: " << y_ << "\n";}
};

class Chip{
int w_; int h_;
    public:
Chip(int w, int h) : w_(w), h_(h) {};
int w() const {return w_;}
int h() const {return h_;}

bool contains(const Macro& macros) const { 
    return macros.x() >= 0 && macros.y() >= 0
    && macros.x() + macros.w() <= w_
    && macros.y() + macros.h() <= h_;
} 
};

class Placer{
    protected:
    Chip chip_;
    public:
    Placer (Chip chip) : chip_(chip) {}
    virtual ~Placer() = default;
    virtual std::string name() const = 0;
    virtual void place(std::vector<Macro>& macro) = 0;
    
    void run(std::vector<Macro>& macro){
        std::cout << name() << "\n";
        place(macro);
        for(const auto& m : macro) {
        m.draw();
        if(!chip_.contains(m)) std::cout << "  ну, не влезло " << "\n"; 
    }
}

};

class RowPlacer : public Placer{
public:
using Placer::Placer;
std::string name() const override {return "RowPlacer";}
void place(std::vector<Macro>& macro) override {
    int x = 0;
    for(auto& m : macro) {
        m.setPosition(x, 0); x +=m.w();
    }
}

};

class DiagonalPlacer : public Placer{
    public:
using Placer::Placer;
std::string name() const override {return "DiagonalPlacer";}
void place(std::vector<Macro>& macro) override {
    int x = 0; int y = 0;
    for(auto& m : macro) {
        m.setPosition(x, y); x +=m.w(); y+= m.h();
    }
}

};

int main(){
Chip chip(100, 100);
std::vector<Macro> a = {
    {"a", 10, 5},
    {"b", 11, 11},
    {"c", 44, 45}
};

std::vector<std::unique_ptr <Placer>> placers;
placers.push_back(std::make_unique<RowPlacer>(chip));
placers.push_back(std::make_unique<DiagonalPlacer>(chip));

for(auto& p : placers) {
auto copy = a;
p -> run(copy);
}

};