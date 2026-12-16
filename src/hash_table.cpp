#include "hash_table.h"

#include <cctype>
#include <sstream>

DestinationHashTable::DestinationHashTable(size_t bucket_count)
    : buckets_(bucket_count > 0 ? bucket_count : 17, nullptr), count_(0) {}

DestinationHashTable::~DestinationHashTable() {
    clear();
}

std::string DestinationHashTable::normalizeKey(const std::string& raw_key) {
    size_t start = 0;
    while (start < raw_key.size() && std::isspace(static_cast<unsigned char>(raw_key[start]))) {
        ++start;
    }
    size_t end = raw_key.size();
    while (end > start && std::isspace(static_cast<unsigned char>(raw_key[end - 1]))) {
        --end;
    }

    std::string out;
    out.reserve(end - start);
    for (size_t i = start; i < end; ++i) {
        out.push_back(static_cast<char>(std::tolower(static_cast<unsigned char>(raw_key[i]))));
    }
    return out;
}

size_t DestinationHashTable::hashFunction(const std::string& normalized_key) const {
    // Polynomial rolling hash (base 31) modulo bucket count
    size_t hash = 0;
    for (unsigned char ch : normalized_key) {
        hash = (hash * 31u + ch) % buckets_.size();
    }
    return hash;
}

void DestinationHashTable::insert(const std::string& key, const Destination& dest) {
    std::string norm = normalizeKey(key);
    if (norm.empty()) return;

    size_t idx = hashFunction(norm);
    HashNode* curr = buckets_[idx];
    while (curr != nullptr) {
        if (curr->key == norm) {
            curr->value = dest;
            return;
        }
        curr = curr->next;
    }

    // Separate chaining: prepend new node to the bucket linked list
    HashNode* node = new HashNode(norm, dest);
    node->next = buckets_[idx];
    buckets_[idx] = node;
    ++count_;
}

bool DestinationHashTable::search(const std::string& key, Destination& out_dest) const {
    std::string norm = normalizeKey(key);
    if (norm.empty()) return false;

    size_t idx = hashFunction(norm);
    HashNode* curr = buckets_[idx];
    while (curr != nullptr) {
        if (curr->key == norm) {
            out_dest = curr->value;
            return true;
        }
        curr = curr->next;
    }
    return false;
}

bool DestinationHashTable::remove(const std::string& key) {
    std::string norm = normalizeKey(key);
    if (norm.empty()) return false;

    size_t idx = hashFunction(norm);
    HashNode* curr = buckets_[idx];
    HashNode* prev = nullptr;

    while (curr != nullptr) {
        if (curr->key == norm) {
            if (prev == nullptr) {
                buckets_[idx] = curr->next;
            } else {
                prev->next = curr->next;
            }
            delete curr;
            --count_;
            return true;
        }
        prev = curr;
        curr = curr->next;
    }
    return false;
}

void DestinationHashTable::clear() {
    for (size_t i = 0; i < buckets_.size(); ++i) {
        HashNode* curr = buckets_[i];
        while (curr != nullptr) {
            HashNode* next_node = curr->next;
            delete curr;
            curr = next_node;
        }
        buckets_[i] = nullptr;
    }
    count_ = 0;
}

void DestinationHashTable::indexDestination(const Destination& dest) {
    insert("id:" + std::to_string(dest.destination_id), dest);
    insert("name:" + normalizeKey(dest.name), dest);
}

bool DestinationHashTable::searchById(int destination_id, Destination& out_dest) const {
    return search("id:" + std::to_string(destination_id), out_dest);
}

bool DestinationHashTable::searchByName(const std::string& name, Destination& out_dest) const {
    return search("name:" + normalizeKey(name), out_dest);
}

size_t DestinationHashTable::collisionCount() const {
    size_t collisions = 0;
    for (HashNode* head : buckets_) {
        size_t chain_len = 0;
        HashNode* curr = head;
        while (curr != nullptr) {
            ++chain_len;
            curr = curr->next;
        }
        if (chain_len > 1) {
            collisions += (chain_len - 1);
        }
    }
    return collisions;
}

std::string DestinationHashTable::displayEntries() const {
    std::ostringstream oss;
    oss << "DestinationHashTable (" << count_ << " entries, "
        << buckets_.size() << " buckets, "
        << collisionCount() << " chaining collisions):\n";

    for (size_t i = 0; i < buckets_.size(); ++i) {
        if (buckets_[i] == nullptr) continue;
        oss << "  Bucket[" << i << "]: ";
        HashNode* curr = buckets_[i];
        bool first = true;
        while (curr != nullptr) {
            if (!first) oss << " -> ";
            oss << "{" << curr->key << " => " << curr->value.name
                << " (#" << curr->value.destination_id << ")}";
            first = false;
            curr = curr->next;
        }
        oss << "\n";
    }
    return oss.str();
}
