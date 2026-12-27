#include "SemanticAnalyzer.h"
#include <cstring>

//конструктор
SemanticAnalyzer::SemanticAnalyzer() {
    varCount = 0;
    errorCount = 0;
    funcName[0] = '\0';
    pf = NULL;
    labelCount = 0;
    lineEmpty = true;
}
//запись ошибки
void SemanticAnalyzer::addError(int line, int pos, const char* message) {
    if (errorCount >= MAX_ERRORS_LIST) return;
    ErrorInfo& e = errors[errorCount];
    errorCount++;
    e.kind = "Семантическая ошибка";
    e.line = line;
    e.pos = pos;
    strncpy(e.message, message, sizeof(e.message) - 1);
    e.message[sizeof(e.message) - 1] = '\0';
}

//поиск переменной
int SemanticAnalyzer::findVar(const char* name) const {
    for (int i = 0; i < varCount; i++) {
        if (strcmp(vars[i].name, name) == 0) return i;
    }
    return -1;
}

// объявление переменной
void SemanticAnalyzer::declare(const ParseNode* idLeaf) {
    char msg[300];
    const char* name = idLeaf->getLabel();

    if (strcmp(name, funcName) == 0) {
        snprintf(msg, sizeof(msg),
                 "имя переменной '%s' совпадает с именем функции", name);
        addError(idLeaf->getLine(), idLeaf->getPos(), msg);
        return;
    }
    int k = findVar(name);
    if (k >= 0) {
        snprintf(msg, sizeof(msg),
                 "повторное объявление переменной '%s' (первое объявление: строка %d, позиция %d)",
                 name, vars[k].line, vars[k].pos);
        addError(idLeaf->getLine(), idLeaf->getPos(), msg);
        return;
    }
    if (varCount >= MAX_VARS) {
        addError(idLeaf->getLine(), idLeaf->getPos(), "слишком много переменных, таблица переменных заполнена");
        return;
    }
    strncpy(vars[varCount].name, name, MAX_LEN - 1);
    vars[varCount].name[MAX_LEN - 1] = '\0';
    vars[varCount].line = idLeaf->getLine();
    vars[varCount].pos = idLeaf->getPos();
    varCount++;
}

// использование переменной
void SemanticAnalyzer::checkUse(const ParseNode* idNode) {
    const ParseNode* leaf = idNode->child(0);
    const char* name = leaf->getLabel();
    char msg[300];

    if (strcmp(name, funcName) == 0) {
        snprintf(msg, sizeof(msg), "имя функции '%s' нельзя использовать как переменную", name);
        addError(leaf->getLine(), leaf->getPos(), msg);
        return;
    }
    if (findVar(name) < 0) {
        snprintf(msg, sizeof(msg), "переменная '%s' используется, но не объявлена", name);
        addError(leaf->getLine(), leaf->getPos(), msg);
    }
}

//проверки
void SemanticAnalyzer::analyze(const ParseNode* root) {
    const ParseNode* begin = root->child(0);
    const ParseNode* nameLeaf = begin->child(1)->child(0)->child(0);
    strncpy(funcName, nameLeaf->getLabel(), MAX_LEN - 1);
    funcName[MAX_LEN - 1] = '\0';

    checkDescriptions(root->child(1));
    checkOperators(root->child(2));

    checkUse(root->child(3)->child(1));
}

// Descriptions -> Descr | Descr Descriptions
void SemanticAnalyzer::checkDescriptions(const ParseNode* node) {
    while (node != NULL) {
        const ParseNode* descr = node->child(0);
        const ParseNode* list = descr->child(1);   // VarList
        while (list != NULL) {
            declare(list->child(0)->child(0));     // VarList -> Id -> лист
            list = (list->childCount() == 3) ? list->child(2) : NULL;
        }
        node = (node->childCount() == 2) ? node->child(1) : NULL;
    }
}

// Operators -> Op | Op Operators
void SemanticAnalyzer::checkOperators(const ParseNode* node) {
    while (node != NULL) {
        const ParseNode* op = node->child(0);
        if (!op->child(0)->isLeaf()) {
            // Id = Expr ;
            checkUse(op->child(0));
            checkExpr(op->child(2));
        } else {
            // while ( Condition ) { Operators }
            checkCondition(op->child(2));
            checkOperators(op->child(5));
        }
        node = (node->childCount() == 2) ? node->child(1) : NULL;
    }
}

void SemanticAnalyzer::checkCondition(const ParseNode* node) {
    checkExpr(node->child(0));
    checkExpr(node->child(2));
}

// Expr -> SimpleExpr | SimpleExpr + Expr | SimpleExpr - Expr
void SemanticAnalyzer::checkExpr(const ParseNode* node) {
    while (node != NULL) {
        const ParseNode* simple = node->child(0);
        const ParseNode* first = simple->child(0);
        if (first->isLeaf()) {
            checkExpr(simple->child(1));
        } else if (strcmp(first->getLabel(), "Id") == 0) {
            checkUse(first);
        }
        node = (node->childCount() == 3) ? node->child(2) : NULL;
    }
}

void SemanticAnalyzer::emit(const char* s) {
    if (!lineEmpty) fprintf(pf, " ");
    fprintf(pf, "%s", s);
    lineEmpty = false;
}

void SemanticAnalyzer::endLine() {
    fprintf(pf, "\n");
    lineEmpty = true;
}

void SemanticAnalyzer::generatePostfix(const ParseNode* root, FILE* out) {
    pf = out;
    labelCount = 0;
    lineEmpty = true;

    const ParseNode* begin = root->child(0);
    emit(begin->child(1)->child(0)->child(0)->getLabel());
    emit("int");
    emit("FUNC");
    endLine();

    const ParseNode* d = root->child(1);
    while (d != NULL) {
        const ParseNode* list = d->child(0)->child(1);
        while (list != NULL) {
            emit(list->child(0)->child(0)->getLabel());
            list = (list->childCount() == 3) ? list->child(2) : NULL;
        }
        emit("int");
        emit("DECL");
        endLine();
        d = (d->childCount() == 2) ? d->child(1) : NULL;
    }

    genOperators(root->child(2));

    emit(root->child(3)->child(1)->child(0)->getLabel());
    emit("RET");
    endLine();
    emit("END");
    endLine();
}

// Operators -> Op | Op Operators
void SemanticAnalyzer::genOperators(const ParseNode* node) {
    while (node != NULL) {
        const ParseNode* op = node->child(0);
        if (!op->child(0)->isLeaf()) {
            // Id = Expr ;   ->   Id Expr =
            emit(op->child(0)->child(0)->getLabel());
            genExpr(op->child(2));
            emit("=");
            endLine();
        } else {
            labelCount++;
            int m1 = labelCount;
            labelCount++;
            int m2 = labelCount;
            char label1[32], label2[32], text[40];

            snprintf(label1, sizeof(label1), "M%d", m1);
            snprintf(label2, sizeof(label2), "M%d", m2);

            snprintf(text, sizeof(text), "%s:", label1);
            emit(text);
            endLine();

            const ParseNode* cond = op->child(2);
            genExpr(cond->child(0));
            genExpr(cond->child(2));
            emit(cond->child(1)->child(0)->getLabel());
            emit(label2);
            emit("УПЛ");
            endLine();

            genOperators(op->child(5));

            emit(label1);
            emit("БП");
            endLine();

            snprintf(text, sizeof(text), "%s:", label2);
            emit(text);
            endLine();
        }
        node = (node->childCount() == 2) ? node->child(1) : NULL;
    }
}

// выражение в постфиксной форме
void SemanticAnalyzer::genExpr(const ParseNode* node) {
    genSimple(node->child(0));
    const ParseNode* cur = node;
    while (cur->childCount() == 3) {
        const ParseNode* next = cur->child(2);
        genSimple(next->child(0));
        emit(cur->child(1)->getLabel());
        cur = next;
    }
}

// SimpleExpr -> Id | Const | ( Expr )   
void SemanticAnalyzer::genSimple(const ParseNode* node) {
    const ParseNode* first = node->child(0);
    if (first->isLeaf()) {
        genExpr(node->child(1));
    } else {
        emit(first->child(0)->getLabel());
    }
}
