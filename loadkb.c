#include<stdio.h>
#include<stdlib.h>
#include<string.h>
#include"Tokenisation.h"
#include"searching.h"

KnowledgeBase* load_knowledge_base(const char* filename) {
    FILE* fp = fopen(filename, "r");
    if (!fp) {
        printf("Error: Cannot open file %s\n", filename);
        return NULL;
    }

    KnowledgeBase* kb = malloc(sizeof(KnowledgeBase));
    kb->capacity = 100;
    kb->count = 0;
    kb->entries = malloc(sizeof(KnowledgeEntry) * kb->capacity);

    char line[2048];
    KnowledgeEntry current;
    memset(&current, 0, sizeof(KnowledgeEntry));

    char code_buffer[4096] = "";
    int in_code_section = 0;
    int in_answer_section = 0;

    while (fgets(line, sizeof(line), fp)) {
        // Remove trailing newline
        line[strcspn(line, "\n")] = 0;

        if (strncmp(line, "Q:", 2) == 0) {
            strncpy(current.question, line + 2, sizeof(current.question) - 1);
            in_code_section = 0;
            in_answer_section = 0;
        }
        else if (strncmp(line, "A:", 2) == 0) {
            current.answer[0] = '\0';  // start fresh
            strcat(current.answer, line + 2);
            strcat(current.answer, "\n");
            in_answer_section = 1;
            in_code_section = 0;
        }
        else if (strncmp(line, "CODE:", 5) == 0) {
            code_buffer[0] = '\0';
            in_code_section = 1;
            in_answer_section = 0;
        }
        else if (strcmp(line, "---") == 0) {
            // finalize entry
            strcpy(current.code, code_buffer);
            extract_keywords(&current);
            kb->entries[kb->count++] = current;

            if (kb->count >= kb->capacity) {
                kb->capacity *= 2;
                kb->entries = realloc(kb->entries,
                    sizeof(KnowledgeEntry) * kb->capacity);
            }

            memset(&current, 0, sizeof(KnowledgeEntry));
            code_buffer[0] = '\0';
            in_code_section = 0;
            in_answer_section = 0;
        }
        else if (in_code_section) {
            strcat(code_buffer, line);
            strcat(code_buffer, "\n");
        }
        else if (in_answer_section) {
            strcat(current.answer, line);
            strcat(current.answer, "\n");
        }
    }

    fclose(fp);
    printf("Loaded %d entries from knowledge base.\n\n", kb->count);
    return kb;
}

// Free memory
void free_knowledge_base(KnowledgeBase* kb) {
for (int i = 0; i < kb->count; i++) {
for (int j = 0; j < kb->entries[i].keyword_count; j++) {
free(kb->entries[i].keywords[j]);
}
}
free(kb->entries);
free(kb);
}
