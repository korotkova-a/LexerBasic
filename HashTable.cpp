#include "HashTable.h"
#include <cstring>

HashTable::HashTable() {
    for (int i = 0; i < TABLE_SIZE; i++) {
        cells[i].used = false;
        cells[i].text[0] = '\0';
        cells[i].type = END_OF_FILE;
        cells[i].index = i;
    }
}
int HashTable::hash(const char* text) const {
    unsigned long h = 0;
    for (int i = 0; text[i] != '\0'; i++) {
        h = h * 31 + (unsigned char)text[i];
    }
    return (int)(h % TABLE_SIZE);
}

int HashTable::insert(const char* text, TokenType type) {
    int start = hash(text);
    for (int i = 0; i < TABLE_SIZE; i++) {
        int idx = (start + i) % TABLE_SIZE;
        if (!cells[idx].used) {

            cells[idx].used = true;
            strcpy(cells[idx].text, text);
            cells[idx].type = type;
            return idx;
        }
        if (strcmp(cells[idx].text, text) == 0) {
            return idx;
        }
    }
    return -1;
}
