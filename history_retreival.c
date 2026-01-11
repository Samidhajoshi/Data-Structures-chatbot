#include <stdio.h>
#include <stdlib.h>
#include <string.h>
void saveHistory(const char *input, const char *res) {
      FILE *fp = fopen("history.txt", "a");  
      if (fp == NULL) {
            printf("Error opening history file!\n");
            return;
      }
      fprintf(fp, "User: %s\nBot: %s\n\n", input, res);
      fclose(fp);
}
void showHistory() {
      FILE *fp = fopen("history.txt", "r");
      char line[200];
      if (fp == NULL) {
            printf("No previous chat history found.\n");
            return;
      }
      printf("\n--- Chat History ---\n");
      while (fgets(line, sizeof(line), fp)) {
            printf("%s", line);
      }
      printf("--------------------\n");
      fclose(fp);
}
