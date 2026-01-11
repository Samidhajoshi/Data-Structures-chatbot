// memory_recall.c
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct MemoryNode {
    char topic[50];
    struct MemoryNode* next;
} MemoryNode;

#define HASH_SIZE 100
typedef struct HashEntry {
    char topic[50];
    struct HashEntry* next;
} HashEntry;

static HashEntry* hashTable[HASH_SIZE];
static MemoryNode* recentHead = NULL;
 
// Simple hash function
unsigned int hash(const char* str) {
    unsigned int h = 0;
    while (*str) h = (h << 5) + h + *str++;
    return h % HASH_SIZE;
}

// Add topic to memory
void add_to_memory(const char* topic) {
    unsigned int idx = hash(topic);

    // Check if topic already exists in hash table
    HashEntry* curr = hashTable[idx];
    while (curr) {
        if (strcmp(curr->topic, topic) == 0) return; // already exists
        curr = curr->next;
    }

    // Add to hash table
    HashEntry* newEntry = (HashEntry*)malloc(sizeof(HashEntry));
    strcpy(newEntry->topic, topic);
    newEntry->next = hashTable[idx];
    hashTable[idx] = newEntry;

    // Add to front of recent list
    MemoryNode* node = (MemoryNode*)malloc(sizeof(MemoryNode));
    strcpy(node->topic, topic);
    node->next = recentHead;
    recentHead = node;
}

// Check if topic was asked before
int has_been_asked(const char* topic) {
    unsigned int idx = hash(topic);
    HashEntry* curr = hashTable[idx];
    while (curr) {
        if (strcmp(curr->topic, topic) == 0)
            return 1;
        curr = curr->next;
    }
    return 0;
}

// Print last N recent topics
void print_recent_memory(int n) {
    printf("\nRecently accessed topics:\n");
    MemoryNode* curr = recentHead;
    int count = 0;
    while (curr && count < n) {
        printf("- %s\n", curr->topic);
        curr = curr->next;
        count++;
    }
}

// Free memory
void free_memory() {
    for (int i = 0; i < HASH_SIZE; i++) {
        HashEntry* curr = hashTable[i];
        while (curr) {
            HashEntry* tmp = curr;
            curr = curr->next;
            free(tmp);
        }
    }
    while (recentHead) {
        MemoryNode* tmp = recentHead;
        recentHead = recentHead->next;
        free(tmp);
    }
}
