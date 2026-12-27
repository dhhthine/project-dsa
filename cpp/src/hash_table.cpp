// hash_table.cpp - hash table with chaining. Owner: A.

#include "hash_table.h"

#include <cstdint>

// Time O(1), Space O(1) (+ the chains).
HashTable::HashTable(std::size_t initialBuckets, double maxLoadFactor)
    : buckets_(initialBuckets < 1 ? 1 : initialBuckets, nullptr),
      size_(0),
      maxLoad_(maxLoadFactor > 0 ? maxLoadFactor : 0.75) {}

// Time O(n + m) for n keys and m buckets, Space O(1).
HashTable::~HashTable() {
    for (Node* head : buckets_) {
        while (head != nullptr) {
            Node* next = head->next;
            delete head;
            head = next;
        }
    }
}

// Time O(L) for a key of L characters, Space O(1).
// FNV-1a: for every character, mix it in with XOR and multiply by a big odd prime.
// Mixing the characters this way spreads similar keys ("01000123", "01000124") over different buckets.
std::size_t HashTable::hashOf(const std::string& key) {
    std::uint64_t h = 14695981039346656037ULL;        // FNV offset basis
    for (unsigned char c : key) {
        h ^= c;
        h *= 1099511628211ULL;                        // FNV prime
    }
    return static_cast<std::size_t>(h);
}

// Time O(1 + alpha) on average (alpha = load factor), O(n) in the worst case (one long chain).
// Space O(1).
const int* HashTable::find(const std::string& key) const {
    const std::size_t h = hashOf(key);
    for (Node* p = buckets_[h % buckets_.size()]; p != nullptr; p = p->next)
        if (p->hash == h && p->key == key) return &p->value;   // compare the cheap number first
    return nullptr;
}

// Time O(1 + alpha) on average to look for the key; amortised O(1) overall, because the occasional
// rehash costs O(n) but happens only after the table has doubled. Worst case O(n). Space O(1).
bool HashTable::insert(const std::string& key, int value) {
    const std::size_t h = hashOf(key);
    for (Node* p = buckets_[h % buckets_.size()]; p != nullptr; p = p->next)
        if (p->hash == h && p->key == key) return false;       // already there

        while (static_cast<double>(size_ + 1) > maxLoad_ * static_cast<double>(buckets_.size()))
        rehash(buckets_.size() * 2);                           // too full: double the buckets (repeat if still too full)
    const std::size_t idx = h % buckets_.size();               // recompute: the size may have changed
    buckets_[idx] = new Node{key, value, h, buckets_[idx]};    // new node goes to the FRONT of the chain: O(1)
    ++size_;
    return true;
}

// Time O(n + m) for n keys and m buckets (every node is moved once; no node is copied), Space O(m).
void HashTable::rehash(std::size_t newBucketCount) {
    std::vector<Node*> fresh(newBucketCount, nullptr);
    for (Node* head : buckets_) {
        while (head != nullptr) {
            Node* next = head->next;
            const std::size_t idx = head->hash % newBucketCount;
            head->next = fresh[idx];                           // relink the same node into its new chain
            fresh[idx] = head;
            head = next;
        }
    }
    buckets_.swap(fresh);
}

// Time O(n + m) when it has to grow (otherwise O(1)), Space O(m).
void HashTable::reserve(std::size_t expected) {
    // smallest bucket count so that `expected` keys stay within the maximum load factor
    std::size_t needed = static_cast<std::size_t>(static_cast<double>(expected) / maxLoad_) + 1;
    if (needed > buckets_.size()) rehash(needed);
}

// Time O(1), Space O(1).
double HashTable::loadFactor() const {
    return static_cast<double>(size_) / static_cast<double>(buckets_.size());
}

// Time O(n + m), Space O(1).
std::size_t HashTable::longestChain() const {
    std::size_t best = 0;
    for (Node* head : buckets_) {
        std::size_t len = 0;
        for (Node* p = head; p != nullptr; p = p->next) ++len;
        if (len > best) best = len;
    }
    return best;
}

// Time O(n + m), Space O(m).
std::vector<int> HashTable::chainLengths() const {
    std::vector<int> lengths(buckets_.size(), 0);
    for (std::size_t i = 0; i < buckets_.size(); ++i)
        for (Node* p = buckets_[i]; p != nullptr; p = p->next) ++lengths[i];
    return lengths;
}

// Time O(n) on average for n records (each insert is O(1) on average), Space O(n) for the table.
std::size_t buildSbdIndex(const std::vector<Record>& records, HashTable& table) {
    table.reserve(table.size() + records.size());              // one rehash up front instead of many
    std::size_t duplicates = 0;
    for (std::size_t i = 0; i < records.size(); ++i)
        if (!table.insert(records[i].sbd, static_cast<int>(i))) ++duplicates;
    return duplicates;
}