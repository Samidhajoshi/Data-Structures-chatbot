#include <stdio.h>
#include <string.h>
#include <ctype.h>

#define MAX_LINE 200
void toLower(char *str) {
    for (int i = 0; str[i]; i++)
        str[i] = tolower(str[i]);
}
void showPrerequisites(const char *filename, const char *topic) {
    FILE *fp = fopen(filename, "r");
    if (fp == NULL) {
        printf("Error: Cannot open %s\n", filename);
        return;
    }

    char lowerTopic[100];
    strncpy(lowerTopic, topic, sizeof(lowerTopic));
    toLower(lowerTopic);

    char line[MAX_LINE];
    int found = 0;

    while (fgets(line, sizeof(line), fp)) {
        if (line[0] == '#' || line[0] == '\n') continue;

        char topicName[100] = "", prereq[1000] = "";
        sscanf(line, "%[^:]:%[^\n]", topicName, prereq);
        toLower(topicName);

        if (strcmp(topicName, lowerTopic) == 0) {
            found = 1;
            printf("\nTo learn '%s', first study:\n", topic);
            if (strlen(prereq) == 0)
                printf("  - No prerequisites. You can start directly!\n");
            else {
                // Split prereqs by comma and print each on new line
                char *token = strtok(prereq, ",");
                while (token) {
                    printf("  - %s\n", token);
                    token = strtok(NULL, ",");
                }
            }
            break;
        }
    }

    if (!found)
        printf("\nTopic '%s' not found in %s.\n", topic, filename);

    fclose(fp);
}