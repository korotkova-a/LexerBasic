#ifndef HASHTABLE_H
#define HASHTABLE_H

#include "Token.h"

#ifndef TABLE_SIZE
#define TABLE_SIZE 101
#endif


struct Cell {
    bool used;
    char text[MAX_LEN];
    TokenType type;
    int index;
};

class HashTable {
public:
    HashTable();

    int insert(const char* text, TokenType type);

    int getSize() const { return TABLE_SIZE; }
    const Cell& getCell(int i) const { return cells[i]; }

private:
    int hash(const char* text) const;
    Cell cells[TABLE_SIZE];
};

#endif
