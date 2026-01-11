#include<stdio.h>
#include<stdlib.h>
#include<stdlib.h>
#include<string.h>
#include"Tokenisation.h"
#include"hashing.h"
#include<ctype.h>

KnowledgeEntry* search_knowledge_base(HashTable* ht, KnowledgeBase* kb, char* query) {
    char* query_tokens[20];
    int query_count = tokenize(query, query_tokens, 20);
    if (query_count == 0) return NULL;

    KnowledgeEntry* best_match = NULL;
    int best_score = 0;

    for (int i = 0; i < query_count; i++) {
        int result_count = 0;
        KnowledgeEntry** matches = search_by_keyword(ht, query_tokens[i], &result_count);

        for (int j = 0; j < result_count; j++) {
            int score = calculate_match_score(matches[j], query_tokens, query_count);
            if (score > best_score) {
                best_score = score;
                best_match = matches[j];
            }
        }

        free(matches);
    }

    for (int i = 0; i < query_count; i++) free(query_tokens[i]);

    return (best_score > 0) ? best_match : NULL;
}

