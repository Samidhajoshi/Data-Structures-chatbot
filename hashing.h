#ifndef HASHING_H
#define HASHING_H

#include "Tokenisation.h"

#define HASH_SIZE 101  // prime number for better distribution

typedef struct HashNode {
    char keyword[50];
    KnowledgeEntry* entry;
    struct HashNode* next;
} HashNode;

typedef struct {
    HashNode* table[HASH_SIZE];
} HashTable;

unsigned int hash_function(const char* str);
void init_hash_table(HashTable* ht);
void insert_into_hash(HashTable* ht, const char* keyword, KnowledgeEntry* entry);
KnowledgeEntry** search_by_keyword(HashTable* ht, const char* keyword, int* result_count);
void free_hash_table(HashTable* ht);
void build_hash_from_kb(HashTable* ht, KnowledgeBase* kb);
#endif
