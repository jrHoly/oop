

/*
class Chip {
public:
    int size = 5;
    int blocks = 6;
    vector<vector<int>> wires = {{0, 1}, {1, 2}, {2, 3}, {3, 4}, {4, 5}, {5, 0}, {0, 3}};

    int length(const vector<int>& pos) const {      
        int total = 0;
        for (auto& w : wires) {
            int a = pos[w[0]], b = pos[w[1]];
            total += abs(a % size - b % size) + abs(a / size - b / size);
        }
        return total;
    }

    void show(const vector<int>& pos) const {      
        for (int y = size - 1; y >= 0; --y) {
            for (int x = 0; x < size; ++x) {
                auto it = find(pos.begin(), pos.end(), y * size + x);
                if (it == pos.end()) cout << " .";
                else cout << ' ' << (it - pos.begin());
            }
            cout << "\n";
        }
    }
};

class EfficientPlace {
public:
    vector<int> run(const Chip& chip, int blocks, int tries) {
        mt19937 rng(42);
        vector<int> cells(chip.size * chip.size);
        for (int i = 0; i < (int)cells.size(); ++i) cells[i] = i; 

        vector<int> best;
        int best_len = 1000000;
        for (int t = 0; t < tries; ++t) {
            shuffle(cells.begin(), cells.end(), rng);             
            vector<int> pos(cells.begin(), cells.begin() + blocks); 
            int len = chip.length(pos);
            if (len < best_len) { best_len = len; best = pos; }
        }
        return best;
    }
};

int main() {
    Chip chip;
    vector<int> naive = {0, 1, 2, 3, 4, 5};       
    cout << "Подряд: " << chip.length(naive) << "\n";
    chip.show(naive);

    vector<int> best = EfficientPlace().run(chip, 6, 10000);
    cout << "\nПосле поиска: " << chip.length(best) << "\n";
    chip.show(best);
}


*/
/*
#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <random>
#include <vector>
using namespace std;

class Chip {
public:
    int size = 5;                                    // поле 5x5
    int blocks = 3;                                  // блоки 0, 1, 2
    vector<vector<int>> wires = {{0, 1}, {1, 2}};    // провода между блоками

    int length(const vector<int>& pos) const {       // длина проводов
        int total = 0;
        for (auto& w : wires) {
            int a = pos[w[0]], b = pos[w[1]];
            total += abs(a % size - b % size) + abs(a / size - b / size);
        }
        return total;
    }
};

class Random_Placer {
public:
    vector<int> choice(const Chip& chip) const {     // случайная расстановка блоков
        vector<int> cells(chip.size * chip.size);
        for (int i = 0; i < (int)cells.size(); ++i) cells[i] = i;
        shuffle(cells.begin(), cells.end(), mt19937(42));
        return vector<int>(cells.begin(), cells.begin() + chip.blocks);
    }
};

int main() {
    Chip chip;
    Random_Placer placer;
    vector<int> pos = placer.choice(chip);
    for (int b = 0; b < chip.blocks; ++b)
        cout << "блок " << b << " -> клетка " << pos[b] << "\n";
    cout << "длина проводов: " << chip.length(pos) << "\n";
}

*/


#include <algorithm>
#include <cstdlib>
#include <iostream>
#include <random>
#include <vector>
using namespace std;

/* best_sol
class Restroom {
    int grid_ = 15;
    int size_ = 15; 
    int b_ = 5;
    std::vector<std::pair<int, int>> link_ = {{1,2}, {3, 4}, {4, 2}};
    std::vector<int> cell_ = std::vector<int>(b_, 0);
    public:
    Restroom() = default;
    Restroom(int grid, int size, int b, std::vector<std::pair<int, int>> link) : 
            grid_(grid), size_(size), b_(b), link_(link), cell_(b, 0){};
    
    int cells() const {return grid_ * grid_; }
    int cabins() const {return cell_.size(); }
    void setCabin(int cabin, int cell){ cell_[cabin] = cell;}
    
    int length() const{
        int total = 0;
        for (auto [a, b] : link_){
            int rowA = cell_[a] / grid_, colA = cell_[a] % grid_;
            int rowB = cell_[b] / grid_, colB = cell_[b] % grid_;
            total += std::abs(rowA - rowB) + std::abs(colA - colB);
    }
    return total;
    };
};

class Randon_Placer{
//   int random_ = mt19937 rng(42);
    public:
    void place(Restroom& room){
        for(int i = 0; i < room.cabins(); ++i){
            room.setCabin(i, std::rand() % room.cells());
        };
    }
};

int main(){
    Restroom restroom;
    Randon_Placer placer;
    placer.place(restroom);
    std::cout << "длина связей: " << restroom.length() << "\n";

};

*/

class Chip{
int grid_ = 15;
int b_ = 5;
vector<pair<int, int>> wire_ = {{1, 2}, {2, 3}, {3, 1}};
vector<int> cell_ = vector<int>(b_, 0);
public:
Chip() = default;
Chip(int grid, int b, vector<pair<int, int>> wire) : 
            grid_(grid), b_(b), wire_(wire), cell_(b, 0){};

int cells() const{return grid_ * grid_;};
int blocks() const{return cell_.size();};
void setBlocks(int blocks, int cell){ cell_[blocks] = cell;};

int length() const{
    int total = 0;
    for(auto [a, b] : wire_){
        int rowA = cell_[a] / grid_, colA = cell_[a] % grid_;
        int rowB = cell_[b] / grid_, colB = cell_[b] % grid_;
        total = abs(rowA - rowB) + abs(colA - colB);
    }
    return total;
    };
};

class Rand_placer{
    public:
    void place(Chip& c){
        for(int i = 0; i < c.blocks(); ++i){
            c.setBlocks(i, rand() % c.cells());
        }

    }

};

int main(){
    Chip chip;
    Rand_placer placer;
    placer.place(chip);
    cout <<  "длина проводов " << chip.length() << "\n";
};
