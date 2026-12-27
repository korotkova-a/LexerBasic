#ifndef PARSER_H
#define PARSER_H

#include "Token.h"
#include "Lexer.h"
#include "ParseNode.h"
#include "ErrorInfo.h"

class Parser {
public:
    Parser(Lexer* lexer);
    ~Parser();

    Parser(const Parser&) = delete;
    Parser& operator=(const Parser&) = delete;

    void parse();
    ParseNode* getRoot() const { return root; }
    int getErrorCount() const { return errorCount; }
    const ErrorInfo& getError(int i) const { return errors[i]; }

private:
    void readToken();
    const Token& cur() const;
    void advance();
    bool atEnd() const;
    bool isKw(const char* s) const;
    bool isOp(const char* s) const;
    bool isDel(const char* s) const;
    bool isId() const;
    bool isConst() const;
    bool isRelOp() const;
    bool atOpStart() const;


    void report(const char* expected);
    void fail(const char* expected);
    bool expectDel(const char* d, ParseNode* parent, const char* what);
    bool expectOp(const char* o, ParseNode* parent, const char* what);


    void recoverBegin();
    void recoverDescr();
    void recoverOp();
    bool recoverWhileHeader();
    bool syncOperators();


    ParseNode* parseFunction();
    ParseNode* parseBegin();
    ParseNode* parseEnd();
    ParseNode* parseDescriptions();
    ParseNode* parseDescr();
    ParseNode* parseVarList();
    ParseNode* parseOperators();
    ParseNode* parseOp();
    void parseWhile(ParseNode* op);
    ParseNode* parseCondition();
    ParseNode* parseRelOp();
    ParseNode* parseExpr();
    ParseNode* parseSimpleExpr();
    ParseNode* parseType();
    ParseNode* parseId();
    ParseNode* parseConst();
    ParseNode* leafOf(const Token& t);

    Lexer* lexer;
    Token current;
    bool failed;
    bool eofReported;
    ParseNode* root;
    ErrorInfo errors[MAX_ERRORS_LIST];
    int errorCount;
};

#endif
