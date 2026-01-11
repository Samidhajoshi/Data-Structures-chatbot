#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#define MAX_CODE 5000

void run_code() {
    char code[MAX_CODE] = "";
    char line[256];

    printf("\nEnter your C code \n");

    while (1) {
        fgets(line, sizeof(line), stdin);
        if (strcmp(line, "END\n") == 0)
            break;
        strcat(code, line);
    }

    // Write code to a temporary file
    FILE *fp = fopen("temp.c", "w");
    if (!fp) {
        printf("Error creating file.\n");
        return;
    }
    fprintf(fp, "%s", code);
    fclose(fp);

    // Compile the code
    int compile_status = system("gcc temp.c -o temp.exe 2> error.txt");
    if (compile_status != 0) {
        // Compilation failed, show errors
        FILE *err = fopen("error.txt", "r");
        if (!err) {
            printf("Compilation failed, but cannot read error file.\n");
            return;
        }
        printf("\nCompilation Errors:\n");
        while (fgets(line, sizeof(line), err))
            printf("%s", line);
        fclose(err);
        return;
    }

    // Run the compiled program
    printf("\nProgram Output:\n");
    system("temp.exe");

    // Cleanup
    remove("temp.c");
    remove("temp.exe");
    remove("error.txt");
}
