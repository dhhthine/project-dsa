// hash_table.h - hand-written hash table with CHAINING (one linked list per bucket).
// Bang bam tu viet, xu ly dung do bang moc xich.
//
// Maps a text key (the candidate's sbd) to an int (the candidate's POSITION in the vector<Record>),
// so a lookup by sbd does not copy the whole record.
//
// How it works (see the lesson):  bucket = hash(key) % number_of_buckets.
// When the table gets too full (size / buckets > maxLoadFactor) it doubles the number of buckets
// and puts every node into its new bucket (a "rehash"), so the chains stay short.
#pragma once

#include <cstddef>
#include <string>
#include <vector>

#include "record.h"

class HashTable {
public:
    // initialBuckets: how many buckets to start with (at least 1).
    // maxLoadFactor: grow when size / buckets would exceed this (must be > 0, otherwise 0.75 is used).
    explicit HashTable(std::size_t initialBuckets = 16, double maxLoadFactor = 0.75);
    ~HashTable();
    HashTable(const HashTable&) = delete;              // the nodes are owned by one table only
    HashTable& operator=(const HashTable&) = delete;

    // Add key -> value. Returns false (and changes nothing) when the key is already there.
    bool insert(const std::string& key, int value);

    // Pointer to the value of the key, or nullptr when the key is not in the table.
    const int* find(const std::string& key) const;

    // Make room for `expected` keys in total with ONE rehash instead of many small ones.
    void reserve(std::size_t expected);

    std::size_t size() const { return size_; }                 // how many keys
    std::size_t bucketCount() const { return buckets_.size(); }
    double loadFactor() const;                                  // size / bucketCount
    std::size_t longestChain() const;                           // length of the longest chain
    std::vector<int> chainLengths() const;                      // one number per bucket (for histograms)

private:
    struct Node {
        std::string key;
        int value;
        std::size_t hash;     // kept so that a rehash does not need to hash the text again
        Node* next;
    };

    std::vector<Node*> buckets_;   // buckets_[i] = first node of chain i (nullptr = empty bucket)
    std::size_t size_;
    double maxLoad_;

    static std::size_t hashOf(const std::string& key);
    void rehash(std::size_t newBucketCount);
};

// Index all records by sbd: table maps sbd -> position in `records`.
// DUPLICATE sbd: the FIRST record keeps the entry; the later ones are skipped and counted.
// Returns how many records were skipped. (DATA_FORMAT.md: the reader does not reject duplicates.)
std::size_t buildSbdIndex(const std::vector<Record>& records, HashTable& table);