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

class LRUCache {
public:
    explicit LRUCache(int capacity) : capacity_(capacity) {
        head_.next = &tail_;
        tail_.prev = &head_;
        cache_.reserve(capacity);
    }

    ~LRUCache() {
        Node* n = head_.next;
        while (n != &tail_) {
            Node* next = n->next;   
            delete n;
            n = next;
        }
    }

    LRUCache(const LRUCache&) = delete;
    LRUCache& operator=(const LRUCache&) = delete;

    int get(int key) {
        auto it = cache_.find(key);
        if (it == cache_.end()) return -1;

        Node* node = it->second;
        moveToFront(node);
        return node->value;
    }

    void put(int key, int value) {
        auto it = cache_.find(key);
        if (it != cache_.end()) {                 
            Node* node = it->second;
            node->value = value;
            moveToFront(node);
            return;
        }

        if ((int)cache_.size() == capacity_) {   
            Node* lru = tail_.prev;
            unlink(lru);
            cache_.erase(lru->key);
            delete lru;
        }

        Node* node = new Node(key, value);       
        pushFront(node);
        cache_[key] = node;
    }

private:
    struct Node {
        int key = 0;
        int value = 0;
        Node* prev = nullptr;
        Node* next = nullptr;
        Node() = default;
        Node(int k, int v) : key(k), value(v) {}
    };

    static void unlink(Node* n) {       
        n->prev->next = n->next;
        n->next->prev = n->prev;
    }

    void pushFront(Node* n) {            
        n->prev = &head_;
        n->next = head_.next;
        head_.next->prev = n;
        head_.next = n;
    }

    void moveToFront(Node* n) {
        unlink(n);
        pushFront(n);
    }

    int capacity_;
    std::unordered_map<int, Node*> cache_;  
    Node head_, tail_;                       
};


