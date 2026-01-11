#ifndef AUTOCOMPLETE_H
#define AUTOCOMPLETE_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_SUGGESTIONS 10
#define MAX_WORD_LEN 256

// ------------------ TRIE NODE ------------------
typedef struct TrieNode {
    struct TrieNode* children[128]; // for ASCII characters
    int isEndOfWord;
    char* fullWord; // store complete question at end
} TrieNode;

// ------------------ FUNCTION DECLARATIONS ------------------

// Create a new trie node
TrieNode* createNode();
void collectWords(TrieNode* node, char suggestions[MAX_SUGGESTIONS][MAX_WORD_LEN], int* count);
// Insert a full question into the trie
void insertWord(TrieNode* root, const char* word);

// DFS to collect suggestions
void collectWords(TrieNode* node, char suggestions[MAX_SUGGESTIONS][MAX_WORD_LEN], int* count);

// Autocomplete: return number of suggestions found for a prefix
int autocomplete(TrieNode* root, const char* prefix, char suggestions[MAX_SUGGESTIONS][MAX_WORD_LEN]);

// Free all memory used by trie
void freeTrie(TrieNode* root);

// Build trie from knowledge base file
TrieNode* buildTrieFromKB(const char* filename);

#endif
