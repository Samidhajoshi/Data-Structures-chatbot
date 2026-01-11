#ifndef UNANSWERED_QUERY_H
#define UNANSWERED_QUERY_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Store unanswered user queries in a text file
void storeUnansweredQuery(const char *query);

// Admin function to review all unanswered queries
void reviewUnansweredQueries();

#endif
