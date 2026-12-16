#ifndef SMART_TRAVEL_HASH_TABLE_H
#define SMART_TRAVEL_HASH_TABLE_H

#include "models.h"

#include <cstddef>
#include <string>
#include <vector>

// Node in a separate-chaining bucket linked list for collision handling.
struct HashNode {
    std::string key;
    Destination value;
    HashNode* next = nullptr;

    HashNode(const std::string& k, const Destination& v)
        : key(k), value(v), next(nullptr) {}
};

// Custom Hash Table with separate chaining for fast O(1) average destination lookup
// by destination ID or normalized destination name.
class DestinationHashTable {
public:
    explicit DestinationHashTable(size_t bucket_count = 17);
    ~DestinationHashTable();

    DestinationHashTable(const DestinationHashTable&) = delete;
    DestinationHashTable& operator=(const DestinationHashTable&) = delete;

    // Core Hash Table operations
    void insert(const std::string& key, const Destination& dest);
    bool search(const std::string& key, Destination& out_dest) const;
    bool remove(const std::string& key);
    void clear();

    // Convenience helpers for indexing destinations by both ID and name
    void indexDestination(const Destination& dest);
    bool searchById(int destination_id, Destination& out_dest) const;
    bool searchByName(const std::string& name, Destination& out_dest) const;

    size_t size() const { return count_; }
    size_t bucketCount() const { return buckets_.size(); }
    size_t collisionCount() const;
    std::string displayEntries() const;

    static std::string normalizeKey(const std::string& raw_key);

private:
    size_t hashFunction(const std::string& normalized_key) const;

    std::vector<HashNode*> buckets_;
    size_t count_ = 0;
};

#endif // SMART_TRAVEL_HASH_TABLE_H
