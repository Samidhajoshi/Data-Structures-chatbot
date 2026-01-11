#ifndef TOKENISATION_H
#define TOKENISATION_H
typedef struct {
    char question[300];
    char answer[3000];
    char code[3000];
    char* keywords[20];
    int keyword_count;
} KnowledgeEntry;

typedef struct {
    KnowledgeEntry* entries;
    int count;
    int capacity;
} KnowledgeBase;


int is_stop_word(char* word);
int tokenize(char* text, char** tokens, int max_tokens);
void extract_keywords(KnowledgeEntry* entry);
int calculate_match_score( KnowledgeEntry* entry, char** query_tokens, int query_count);
#endif
