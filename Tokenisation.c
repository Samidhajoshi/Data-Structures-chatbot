#include <stdio.h> // standard Input ANd output
#include <stdlib.h> //DMA
#include <string.h> // strcmp,strto,...
#include <ctype.h> // for tolower 

// By Samidha Joshi : 240221347

//I have created a structure for storing  entry from the knowledge base
typedef struct {
char question[300];
char answer[3000];
char code[3000];
char* keywords[20];  // Store kywords extracted from question
int keyword_count; // Number of keywords 
} KnowledgeEntry;

// Sr=tructure to count all KB entries

typedef struct {
KnowledgeEntry* entries; // we have made this to track enteries of KB (it points to KB entry)
int count; // number of entry loaded
int capacity; 
} KnowledgeBase;

//words to ignore during tokenization
const char* STOP_WORDS[] = {
"what", "is", "a","an", "the", "how", "to", "in", "of", "and", "or", "are",NULL
};

// Check if a word is a stop word
int is_stop_word(char* word) {
for (int i = 0; STOP_WORDS[i] != NULL; i++) {
if (strcmp(word, STOP_WORDS[i]) == 0) {
return 1; // return if true
}
}
return 0;
}

// Tokenize a string into keywords (removes stop words, converts to lowercase)

//i have used char*text for string ,char** tokens for array of string
int tokenize(char* text, char** tokens, int max_tokens) {
char temp[300]; // temporray buffer to store text
strncpy(temp, text, 299); // to prevent overflow
temp[255] = '\0';
// Convert to lowercase
for (int i = 0; temp[i]; i++) {
    temp[i] = tolower(temp[i]); 
}

int count = 0;
char* token = strtok(temp, " ?,.\n\t"); // I used this to split user query into tokens using delimiters

while (token != NULL && count < max_tokens) {
    if (!is_stop_word(token) && strlen(token) > 1) {
        tokens[count] = strdup(token);  // Allocate memory for token dynamically
        count++;
    }
    token = strtok(NULL, " ?,.\n\t");
}

return count; // returns the number of tokens
}

// Extract and store keywords from question
void extract_keywords(KnowledgeEntry* entry) {
entry->keyword_count = tokenize(entry->question, entry->keywords, 20); // extracts keywords from question
}

// returns the max score for best match
int calculate_match_score(KnowledgeEntry* entry, char** query_tokens, int query_count) {
    int score = 0;
    int matched = 0;
    
    
    for (int i = 0; i < query_count; i++) {
        for (int j = 0; j < entry->keyword_count; j++) {
            if (strcmp(query_tokens[i], entry->keywords[j]) == 0) {
                matched++;
                score += 10; 
                break;
            }
        }
    }
    
    if (matched == 0) return 0;
    
    // Calculate match percentage for both query and entry
    // here we have calculated this because we want to see how much of query and entry get matched
    float query_coverage = (float)matched / query_count;
    float entry_coverage = (float)matched / entry->keyword_count;
    
    // Prefer entries where both query and entry keywords are well covered
    // This favors exact matches over partial matches
    score = (int)(score * query_coverage * entry_coverage * 100);
    
    // Bonus for matching all query tokens (exact match)
    if (matched == query_count && query_count >= 2) {
        score += 50;
    }
    
    // Penalty for very generic single-word matches
    if (matched == 1 && query_count > 1) {
        score /= 3;
    }
    
    return score;
}