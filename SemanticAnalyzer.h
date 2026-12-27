#ifndef SEMANTICANALYZER_H
#define SEMANTICANALYZER_H

#include <cstdio>
#include "Token.h"
#include "ParseNode.h"
#include "ErrorInfo.h"

const int MAX_VARS = 1000;
class SemanticAnalyzer {
public:
    SemanticAnalyzer();

    void analyze(const ParseNode* root);
    int getErrorCount() const { return errorCount; }
    const ErrorInfo& getError(int i) const { return errors[i]; }

    void generatePostfix(const ParseNode* root, FILE* out);

private:

    struct Var {
        char name[MAX_LEN];
        int line, pos;
    };
    int findVar(const char* name) const;
    void declare(const ParseNode* idLeaf);

    void checkDescriptions(const ParseNode* node);
    void checkOperators(const ParseNode* node);
    void checkExpr(const ParseNode* node);
    void checkCondition(const ParseNode* node);
    void checkUse(const ParseNode* idNode);
    void addError(int line, int pos, const char* message);

    void emit(const char* s);
    void endLine();
    void genOperators(const ParseNode* node);
    void genExpr(const ParseNode* node);
    void genSimple(const ParseNode* node);

    Var vars[MAX_VARS];
    int varCount;
    char funcName[MAX_LEN];
    ErrorInfo errors[MAX_ERRORS_LIST];
    int errorCount;

    FILE* pf;
    int labelCount;
    bool lineEmpty;
};

#endif
