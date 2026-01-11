
#ifndef MEMORY_RECALL_H
#define MEMORY_RECALL_H

void add_to_memory(const char* topic);
int has_been_asked(const char* topic);
void print_recent_memory(int n);
void free_memory();

#endif
