#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "hashing.h"


// Build hash table from all entries in KnowledgeBase
void build_hash_from_kb(HashTable* ht, KnowledgeBase* kb) {
    if (!ht || !kb) return;

    for (int i = 0; i < kb->count; i++) {
        KnowledgeEntry* entry = &(kb->entries[i]);
        for (int j = 0; j < entry->keyword_count; j++) {
            insert_into_hash(ht, entry->keywords[j], entry);
        }
    }
}

unsigned int hash_function(const char* str) {
    unsigned int hash = 0;
    while (*str)
        hash = (hash * 31) + (*str++);  // simple polynomial hash
    return hash % HASH_SIZE;
}

void init_hash_table(HashTable* ht) {
    for (int i = 0; i < HASH_SIZE; i++)
        ht->table[i] = NULL;
}

void insert_into_hash(HashTable* ht, const char* keyword, KnowledgeEntry* entry) {
    unsigned int index = hash_function(keyword);
    HashNode* newNode = (HashNode*)malloc(sizeof(HashNode));
    strcpy(newNode->keyword, keyword);
    newNode->entry = entry;
    newNode->next = ht->table[index];
    ht->table[index] = newNode;
}

KnowledgeEntry** search_by_keyword(HashTable* ht, const char* keyword, int* result_count) {
    unsigned int index = hash_function(keyword);
    HashNode* curr = ht->table[index];

    KnowledgeEntry** results = NULL;
    *result_count = 0;

    while (curr) {
        if (strcmp(curr->keyword, keyword) == 0) {
            results = realloc(results, (*result_count + 1) * sizeof(KnowledgeEntry*));
            results[*result_count] = curr->entry;
            (*result_count)++;
        }
       curr = curr->next;
    }
    return results;
}

void free_hash_table(HashTable* ht) {
    for (int i = 0; i < HASH_SIZE; i++) {
        HashNode* curr = ht->table[i];
        while (curr) {
            HashNode* temp = curr;
            curr = curr->next;
            free(temp);
        }
        ht->table[i] = NULL;
    }
}
