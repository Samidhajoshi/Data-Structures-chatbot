#ifndef STUDY_PATH_H
#define STUDY_PATH_H

#include <stdio.h>
#include <string.h>
#include <ctype.h>

#define MAX_LINE 200
#define MAX_TOPIC_NAME 100
#define MAX_PREREQ 100

// Converts a string to lowercase
void toLower(char *str);

// Searches for a topic in the given file and prints its prerequisites
void showPrerequisites(const char *filename, const char *topic);

#endif
