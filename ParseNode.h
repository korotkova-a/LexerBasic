#ifndef PARSENODE_H
#define PARSENODE_H

#include <cstdio>
#include "Token.h"


class ParseNode {
public:
    explicit ParseNode(const char* label);
    explicit ParseNode(const Token& token);
    ~ParseNode();

    ParseNode(const ParseNode&) = delete;
    ParseNode& operator=(const ParseNode&) = delete;

    void add(ParseNode* child);
    ParseNode* child(int i) const;
    int childCount() const { return count; }

    bool isLeaf() const { return leaf; }
    const char* getLabel() const { return label; }
    TokenType getType() const { return type; }
    int getLine() const { return line; }
    int getPos() const { return pos; }

    void print(FILE* out, int depth) const;

private:
    bool leaf;
    char label[MAX_LEN];
    TokenType type;
    int line, pos;
    ParseNode** kids;
    int count, cap;
};

#endif
