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

TopicNode *graph[MAX_TOPICS];
int topic_count = 0;

void to_lowercase(char *str) {
    for (int i = 0; str[i]; i++)
        str[i] = tolower(str[i]);
}

void add_topic(const char *name, const char *roadmap) {
    graph[topic_count] = (TopicNode*)malloc(sizeof(TopicNode)); //  allocate memory
    strcpy(graph[topic_count]->topic, name);
    strcpy(graph[topic_count]->roadmap, roadmap);
    graph[topic_count]->connection_count = 0;
    topic_count++;
}

void add_connection(const char *topic1, const char *topic2) {
    for (int i = 0; i < topic_count; i++) {
        if (strcmp(graph[i]->topic, topic1) == 0) {
            strcpy(graph[i]->connections[graph[i]->connection_count++], topic2);
        }
        if (strcmp(graph[i]->topic, topic2) == 0) {
            strcpy(graph[i]->connections[graph[i]->connection_count++], topic1);
        }
    }
}

int find_topic_from_query(const char *query) {
    char lower_query[200];
    strcpy(lower_query, query);
    to_lowercase(lower_query);

    for (int i = 0; i < topic_count; i++) {
        char lower_topic[30];
        strcpy(lower_topic, graph[i]->topic);
        to_lowercase(lower_topic);

        if (strstr(lower_query, lower_topic)) {
            return i;
        }
    }
    return -1;
}

void show_related_topics(int index) {
    printf("\n Related Topics:\n");
    for (int i = 0; i < graph[index]->connection_count; i++) {
        printf(" %s\n", graph[index]->connections[i]);
    }
}

void build_graph() {
    add_topic("array", " Arrays: Learn declaration, indexing, insertion, and sorting. Practice reverse array and rotate array");
    add_topic("linked list", " Linked List: Learn nodes, insertion, deletion, traversal. Implement singly, doubly, and circular lists. Practice reverse, detect loop, merge sorted lists");
    add_topic("stack", " Stack: LIFO concept, push/pop, used in recursion and expression evaluation. Practice balanced parentheses, reverse string and next greater element.");
    add_topic("queue", " Queue: FIFO principle, used in scheduling and graph traversal. Implement queue using stack.");
    add_topic("tree", " Trees: Understand hierarchy, traversal (inorder, preorder, postorder).");
    add_topic("graph", " Graphs: BFS, DFS, shortest path algorithms. Practice detect cycles.");
    add_topic("sorting", " Sorting: Learn Bubble, Merge, Quick sort.");
    add_topic("searching", " Searching: Linear and Binary search algorithms. Practice first and last occurrence and count of occurrences.");
    add_topic("hashing", " Hashing: Hash tables, maps, sets, and collision handling. Practice 2 sum problem, frequency count and detect duplicates.");
    add_topic("recursion", " Recursion: Base and recursive cases, call stack understanding. Practice factorial, fibonacci, tower of Hanoi and generate subsets/permutations.");

    add_connection("array", "linked list");
    add_connection("array", "sorting");
    add_connection("stack", "recursion");
    add_connection("stack", "queue");
    add_connection("queue", "graph");
    add_connection("tree", "graph");
    add_connection("hashing", "searching");
    add_connection("graph", "tree");
}

void call_suggestions() {
    char query[200];
    build_graph();

    printf("Enter your DSA question: ");
    fgets(query, sizeof(query), stdin);
    query[strcspn(query, "\n")] = '\0';

    int index = find_topic_from_query(query);

    if (index != -1) {
        printf("\n%s\n", graph[index]->roadmap);
        show_related_topics(index);
    } else {
        printf(" No direct match found. Try another topic like arrays, stack, queue, etc.\n");
    }

    return ;
}
