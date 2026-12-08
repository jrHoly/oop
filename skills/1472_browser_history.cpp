#include <algorithm>
#include <climits>
#include <cstdlib>
#include <iostream>
#include <map>
#include <memory>
#include <random>
#include <string>
#include <vector>
#include <cassert>

class BrowserHistory {
public:
    explicit BrowserHistory(const std::string& homepage)
        : history_{homepage}, cur_(0), end_(1) {}

    void visit(const std::string& url) {
        ++cur_;
        if (cur_ < (int)history_.size())
            history_[cur_] = url; 
        else
            history_.push_back(url);
        end_ = cur_ + 1;         
    }

    std::string back(int steps) {
        cur_ = std::max(0, cur_ - steps);
        return history_[cur_];
    }

    std::string forward(int steps) {
        cur_ = std::min(end_ - 1, cur_ + steps);
        return history_[cur_];
    }

private:
    std::vector<std::string> history_;
    int cur_; 
    int end_;  
};

template <class BH>
void runTests(const char* name) {
    {   //литкод
        BH b("leetcode.com");
        b.visit("google.com");
        b.visit("facebook.com");
        b.visit("youtube.com");
        assert(b.back(1) == "facebook.com");
        assert(b.back(1) == "google.com");
        assert(b.forward(1) == "facebook.com");
        b.visit("linkedin.com");
        assert(b.forward(2) == "linkedin.com");
        assert(b.back(2) == "google.com");
        assert(b.back(7) == "leetcode.com");
    }
    {  
        BH b("home");
        assert(b.back(1) == "home");
        assert(b.forward(1) == "home");
    }
    {   // steps больше доступного
        BH b("a"); b.visit("b"); b.visit("c");
        assert(b.back(100) == "a");
        assert(b.forward(100) == "c");
    }
    {   // visit после back 
        BH b("a"); b.visit("b"); b.back(1); b.visit("c");
        assert(b.forward(1) == "c");
        assert(b.back(1) == "a");
        assert(b.forward(5) == "c");
    }
    {   
        BH b("x"); b.visit("x");
        assert(b.back(1) == "x");
        assert(b.forward(1) == "x");
        assert(b.back(5) == "x");
    }
    {   
        BH b("a"); b.visit("b"); b.visit("c"); b.visit("d");
        b.back(3); b.visit("e");
        assert(b.forward(10) == "e");
        assert(b.back(10) == "a");
    }
    std::cout << name << ": OK\n";
}

int main() {
    runTests<BrowserHistory>("1. vector + logical end");
    runTests<BrowserHistory>("2. vector + resize");
    runTests<BrowserHistory>("3. two stacks");
    runTests<BrowserHistory>("4. doubly linked list");
    runTests<BrowserHistory>("5. std::list");
}