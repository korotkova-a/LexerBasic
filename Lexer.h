#ifndef LEXER_H
#define LEXER_H

#include <cstdio>
#include "Token.h"
#include "HashTable.h"

const int MAX_ERRORS = 1000;


struct LexError {
    const char* kind;
    int line;
    int pos;
    char message[200];
};


class Lexer {
public:
    Lexer(FILE* file, HashTable* table);

    Token nextToken();

    void setTokenLog(FILE* f) { log = f; }

    int getErrorCount() const { return errorCount; }
    const LexError& getError(int i) const { return errors[i]; }

private:

    enum State { START, IN_WORD, IN_NUMBER, BAD_WORD, AFTER_EQ, AFTER_BANG, AFTER_LT, AFTER_GT };

    Token scan();
    void next();
    void take();
    Token make(TokenType type);
    Token makeError(const char* message);
    void addError(const char* kind, const char* message);

    bool isLetter(int c) const;
    bool isDigit(int c) const;
    bool isSpace(int c) const;
    bool isKeyword(const char* s) const;

    FILE* file;
    FILE* log;
    int tokenNo;
    HashTable* table;
    int cur;
    int line, col;
    int startLine, startCol;
    char buf[MAX_LEN];
    int len;
    LexError errors[MAX_ERRORS];
    int errorCount;
};

#endif
