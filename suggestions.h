#ifndef SUGGESTIONS_H
#define SUGGESTIONS_H

#include <stdio.h>
#include <string.h>
#include <ctype.h>
#include <stdlib.h>

#define MAX_TOPICS 10
#define MAX_EDGES 5

typedef struct {
    char topic[30];
    char roadmap[1000];
    char connections[MAX_EDGES][30];
    int connection_count;
} TopicNode;

// Graph array and topic count
extern TopicNode *graph[MAX_TOPICS];
extern int topic_count;

// Function prototypes
void to_lowercase(char *str);
void add_topic(const char *name, const char *roadmap);
void add_connection(const char *topic1, const char *topic2);
int find_topic_from_query(const char *query);
void show_related_topics(int index);
void build_graph();
void call_suggestions();
#endif

