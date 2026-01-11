#ifndef LOADKB_H
#define LOADKB_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "Tokenisation.h"

KnowledgeBase* load_knowledge_base(const char* filename);
void free_knowledge_base(KnowledgeBase* kb);

#endif
