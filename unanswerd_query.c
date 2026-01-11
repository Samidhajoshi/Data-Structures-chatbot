#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Function to store unanswered user queries in a text file
void storeUnansweredQuery(const char *query) {
    FILE *file = fopen("unanswered_queries.txt", "a"); // open in append mode
    if (file == NULL) {
        printf("Error: Unable to open unanswered_queries.txt\n");
        return;
    }

    fprintf(file, "%s\n", query); // write the query to file
    fclose(file);
    printf("Query has been stored for admin review.\n");
}

// Function for admin to view all unanswered queries
void reviewUnansweredQueries() {
    FILE *file = fopen("unanswered_queries.txt", "r");
    if (file == NULL) {
        printf("No unanswered queries found or file missing.\n");
        return;
    }

    char query[256];
    int count = 0;

    printf("\n=== Unanswered Queries List ===\n");
    while (fgets(query, sizeof(query), file)) {
        // Remove trailing newline for cleaner output
        query[strcspn(query, "\n")] = 0;
        printf("%d. %s\n", ++count, query);
    }

    if (count == 0)
        printf("No unanswered queries found.\n");

    fclose(file);
    printf("===============================\n");
}
