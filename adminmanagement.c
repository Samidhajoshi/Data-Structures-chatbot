#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "unanswerd_query.h"
void addQA(char *filename) {
      FILE *fp;
      char question[500], answer[1000], code[2000], keywords[200];
      fp = fopen(filename, "a");
      if (fp == NULL) {
            printf(" Error opening file %s\n", filename);
            return;
      }
      getchar();
      printf("\nEnter Question: ");
      fgets(question, sizeof(question), stdin);
      question[strcspn(question, "\n")] = '\0';

      printf("Enter Answer: ");
      fgets(answer, sizeof(answer), stdin);
      answer[strcspn(answer, "\n")] = '\0';

      printf("Enter Code Snippet (press Enter to skip): ");
      fgets(code, sizeof(code), stdin);
      code[strcspn(code, "\n")] = '\0';

      printf("Enter Keywords (comma separated): ");
      fgets(keywords, sizeof(keywords), stdin);
      keywords[strcspn(keywords, "\n")] = '\0';

      fprintf(fp, "#Q: %s\n", question);
      fprintf(fp, "#A: %s\n", answer);
      fprintf(fp, "#C: %s\n", code);
      fprintf(fp, "#K: %s\n", keywords);
      fprintf(fp, "---\n");

      fclose(fp);
      printf(" Q/A added successfully to %s\n", filename);
}
void viewQA(char *filename) {
      FILE *fp;
      char line[1000];
      fp = fopen(filename, "r");
      if (fp == NULL) {
            printf(" Error: Could not open file %s\n", filename);
            return;
      }

      printf("\n=== Contents of %s ===\n", filename);
      while (fgets(line, sizeof(line), fp)) {
            printf("%s", line);
      }
      fclose(fp);
      printf("\n=== End of File ===\n");
}
void clearFile(char *filename) {
      char confirm;
      printf("Are you sure you want to clear '%s'? (y/n): ", filename);
      scanf(" %c", &confirm);

      if (confirm == 'y' || confirm == 'Y') {
            FILE *fp = fopen(filename, "w");
            if (fp == NULL) {
                  printf(" Error: Could not open %s\n", filename);
                  return;
            }
            fclose(fp);
            printf(" File '%s' cleared successfully\n", filename);
      } 
      else {
            printf("Operation cancelled.\n");
      }
}
void adminMenu() {
      int choice;
      char filename[50];
      printf("\n==== ADMIN KNOWLEDGE BASE MANAGEMENT ====\n");
      printf("Enter knowledge base filename ");
      scanf("%s", filename);

      while (1) {
            printf("\n--- ADMIN MENU ---\n");
            printf("1. Add New Q/A Entry\n");
            printf("2. View All Q/A Entries\n");
            printf("3. Clear Knowledge Base File\n");
            printf("4. Show unanswered Queries\n");
            printf("5. Exit Admin Mode\n");
            
            printf("Enter your choice: ");
            scanf("%d", &choice);
            switch (choice) {
                  case 1:
                        addQA(filename);
                        break;
                  case 2:
                        viewQA(filename);
                        break;
                  case 3:
                        clearFile(filename);
                        break;
                  case 4:
                        reviewUnansweredQueries();
                        break;
                  case 5:
                        printf("\nExiting Admin Mode...\n");
                        return;
                  default:
                        printf(" Invalid choice! Please enter 1, 2, 3, 4 or 5.\n");
            }
      }
}

