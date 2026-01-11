#ifndef AUTOCOMPLETE_H
#define AUTOCOMPLETE_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>


#define MAX_SUGGESTIONS 10
#define MAX_WORD_LEN 256

typedef struct TrieNode {
    struct TrieNode* children[128]; // ASCII characters
    int isEndOfWord;
    char* fullWord; // store full question at end
} TrieNode;

// ------------------ DFS to COLLECT SUGGESTIONS ------------------
void collectWords(TrieNode* node, char suggestions[MAX_SUGGESTIONS][MAX_WORD_LEN], int* count) {
    if (*count >= MAX_SUGGESTIONS)
        return;

    if (node->isEndOfWord) {
        strncpy(suggestions[*count], node->fullWord, MAX_WORD_LEN - 1);
        suggestions[*count][MAX_WORD_LEN - 1] = '\0'; // safety null-terminate
        (*count)++;
    }

    for (int i = 0; i < 128; i++) {
        if (node->children[i])
            collectWords(node->children[i], suggestions, count);
    }
}

// Create a new trie node
TrieNode* createNode() {
    TrieNode* node = (TrieNode*)malloc(sizeof(TrieNode));
    node->isEndOfWord = 0;
    node->fullWord = NULL;
    for (int i = 0; i < 128; i++)
        node->children[i] = NULL;
    return node;
}
void insertWord(TrieNode* root, const char* word) {
    TrieNode* curr = root;
    for (int i = 0; word[i]; i++) {
        unsigned char ch = tolower(word[i]); // convert to lowercase
        if (!curr->children[ch])
            curr->children[ch] = createNode();
        curr = curr->children[ch];
    }
    curr->isEndOfWord = 1;
    curr->fullWord = strdup(word); // keep original case for display
}

int autocomplete(TrieNode* root, const char* prefix,char suggestions[MAX_SUGGESTIONS][MAX_WORD_LEN]) {
    TrieNode* curr = root;
    char lower_prefix[MAX_WORD_LEN];
    strcpy(lower_prefix, prefix);
    for (int i = 0; lower_prefix[i]; i++)
        lower_prefix[i] = tolower(lower_prefix[i]);

    for (int i = 0; lower_prefix[i]; i++) {
        unsigned char ch = lower_prefix[i];
        if (!curr->children[ch])
            return 0; // no matches
        curr = curr->children[ch];
    }

    int count = 0;
    collectWords(curr, suggestions, &count);
    return count;
}


// Free the trie memory
void freeTrie(TrieNode* root) {
    if (!root) return;

    for (int i = 0; i < 128; i++)
        freeTrie(root->children[i]);

    if (root->fullWord)
        free(root->fullWord);

    free(root);
}

// Build trie from knowledge base file
TrieNode* buildTrieFromKB(const char* filename) {
    FILE* fp = fopen(filename, "r");
    if (!fp) {
        printf("Error: Cannot open %s\n", filename);
        return NULL;
    }

    TrieNode* root = createNode();
    char line[512];

    while (fgets(line, sizeof(line), fp)) {
        if (strncmp(line, "Q:", 2) == 0) {
            line[strcspn(line, "\n")] = 0; // remove newline
            insertWord(root, line + 2);    // skip "Q:" prefix
        }
    }

    fclose(fp);
    return root;
}

#endif
