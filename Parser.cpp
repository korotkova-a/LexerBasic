#include "Parser.h"
#include <cstring>
Parser::Parser(Lexer* l) {
    lexer = l;
    failed = false;
    eofReported = false;
    root = NULL;
    errorCount = 0;
    readToken();
}

Parser::~Parser() {
    delete root;
}


void Parser::readToken() {
    do {
        current = lexer->nextToken();
    } while (current.type == ERROR_TOKEN);
}

const Token& Parser::cur() const {
    return current;
}

bool Parser::atEnd() const {
    return cur().type == END_OF_FILE;
}

void Parser::advance() {
    if (!atEnd()) readToken();
}

bool Parser::isKw(const char* s) const {
    return cur().type == KEYWORD && strcmp(cur().text, s) == 0;
}

bool Parser::isOp(const char* s) const {
    return cur().type == OPERATOR && strcmp(cur().text, s) == 0;
}

bool Parser::isDel(const char* s) const {
    return cur().type == DELIMITER && strcmp(cur().text, s) == 0;
}

bool Parser::isId() const {
    return cur().type == IDENTIFIER;
}

bool Parser::isConst() const {
    return cur().type == CONSTANT;
}

bool Parser::isRelOp() const {
    return isOp("==") || isOp("!=") || isOp("<") || isOp(">") || isOp("<=") || isOp(">=");
}

bool Parser::atOpStart() const {
    return isId() || isKw("while");
}

ParseNode* Parser::leafOf(const Token& t) {
    return new ParseNode(t);
}



void Parser::report(const char* expected) {
    if (atEnd()) {

        if (eofReported) return;
        eofReported = true;
    }
    if (errorCount >= MAX_ERRORS_LIST) return;

    ErrorInfo& e = errors[errorCount];
    errorCount++;
    e.kind = "Синтаксическая ошибка";
    e.line = cur().line;
    e.pos = cur().pos;
    if (atEnd()) {
        snprintf(e.message, sizeof(e.message), "ожидалось: %s; найдено: конец файла", expected);
    } else {
        snprintf(e.message, sizeof(e.message), "ожидалось: %s; найдено: '%s' (%s)",
                 expected, cur().text, typeName(cur().type));
    }
}


void Parser::fail(const char* expected) {
    report(expected);
    failed = true;
}

bool Parser::expectDel(const char* d, ParseNode* parent, const char* what) {
    if (isDel(d)) {
        parent->add(leafOf(cur()));
        advance();
        return true;
    }
    fail(what);
    return false;
}

bool Parser::expectOp(const char* o, ParseNode* parent, const char* what) {
    if (isOp(o)) {
        parent->add(leafOf(cur()));
        advance();
        return true;
    }
    fail(what);
    return false;
}

void Parser::recoverBegin() {
    while (!atEnd() && !isDel("{") && !isKw("int") && !isKw("return")) advance();
    if (isDel("{")) advance();
}


void Parser::recoverDescr() {
    while (!atEnd() && !isDel(";") && !isKw("int") && !isKw("while") &&
           !isKw("return") && !isDel("}")) {
        advance();
    }
    if (isDel(";")) advance();
}


void Parser::recoverOp() {
    while (!atEnd() && !atOpStart() && !isKw("return") && !isDel("}") && !isDel(";")) {
        advance();
    }
    if (isDel(";")) advance();
}


bool Parser::recoverWhileHeader() {
    while (!atEnd() && !isDel("{") && !isDel(";") && !isDel("}") && !isKw("return")) {
        advance();
    }
    if (isDel("{")) {
        advance();
        return true;
    }
    if (isDel(";")) advance();
    return false;
}


bool Parser::syncOperators() {
    bool reported = false;
    while (!atEnd() && !atOpStart() && !isDel("}") && !isKw("return")) {
        report("оператор (присваивание или while)");
        reported = true;
        advance();
        while (!atEnd() && !atOpStart() && !isDel("}") && !isKw("return") && !isDel(";")) {
            advance();
        }
        if (isDel(";")) advance();
    }
    return reported;
}


void Parser::parse() {
    delete root;
    root = parseFunction();
}

// Function -> Begin Descriptions Operators End
ParseNode* Parser::parseFunction() {
    ParseNode* f = new ParseNode("Function");
    f->add(parseBegin());
    f->add(parseDescriptions());
    f->add(parseOperators());
    f->add(parseEnd());

    if (!atEnd()) {
        report("конец программы после завершающей '}'");
        while (!atEnd()) advance();
    }
    return f;
}

// Begin -> Type FunctionName() {
ParseNode* Parser::parseBegin() {
    failed = false;
    ParseNode* b = new ParseNode("Begin");

    if (isKw("int")) b->add(parseType());
    else fail("тип 'int'");

    if (!failed) {
        if (isId()) {
            ParseNode* fn = new ParseNode("FunctionName");
            fn->add(parseId());
            b->add(fn);
        } else {
            fail("имя функции (идентификатор)");
        }
    }
    if (!failed) expectDel("(", b, "'('");
    if (!failed) expectDel(")", b, "')'");
    if (!failed) expectDel("{", b, "'{'");

    if (failed) {
        recoverBegin();
        failed = false;
    }
    return b;
}

// End -> return Id ; }
ParseNode* Parser::parseEnd() {
    failed = false;
    ParseNode* e = new ParseNode("End");

    if (!isKw("return")) {
        report("'return'");
        while (!atEnd() && !isKw("return")) advance();
        if (atEnd()) return e;
    }
    e->add(leafOf(cur()));
    advance();

    if (isId()) e->add(parseId());
    else fail("идентификатор (возвращаемая переменная)");
    if (!failed) expectDel(";", e, "';'");
    if (!failed) expectDel("}", e, "'}'");

    if (failed) {
        while (!atEnd() && !isDel("}")) advance();
        if (isDel("}")) advance();
        failed = false;
    }
    return e;
}

// Descriptions -> Descr | Descr Descriptions

ParseNode* Parser::parseDescriptions() {
    ParseNode* d = new ParseNode("Descriptions");
    if (!isKw("int")) {
        report("описание переменных (int ...)");
        return d;
    }
    d->add(parseDescr());
    if (isKw("int")) d->add(parseDescriptions());
    return d;
}

// Descr -> Type VarList ;
ParseNode* Parser::parseDescr() {
    failed = false;
    ParseNode* d = new ParseNode("Descr");
    d->add(parseType());
    d->add(parseVarList());
    if (!failed) expectDel(";", d, "',' или ';'");
    if (failed) {
        recoverDescr();
        failed = false;
    }
    return d;
}

// VarList -> Id | Id , VarList
ParseNode* Parser::parseVarList() {
    ParseNode* v = new ParseNode("VarList");
    if (!isId()) {
        fail("имя переменной (идентификатор)");
        return v;
    }
    v->add(parseId());
    if (isDel(",")) {
        v->add(leafOf(cur()));
        advance();
        v->add(parseVarList());
    }
    return v;
}

// Operators -> Op | Op Operators
ParseNode* Parser::parseOperators() {
    ParseNode* o = new ParseNode("Operators");
    bool reported = syncOperators();
    if (!atOpStart()) {
        if (!reported) report("оператор (присваивание или while)");
        return o;
    }
    o->add(parseOp());
    syncOperators();
    if (atOpStart()) o->add(parseOperators());
    return o;
}

// Op -> Id = Expr ; | while ( Condition ) { Operators }
ParseNode* Parser::parseOp() {
    failed = false;
    ParseNode* op = new ParseNode("Op");

    if (isId()) {
        op->add(parseId());
        expectOp("=", op, "'='");
        if (!failed) op->add(parseExpr());
        if (!failed) expectDel(";", op, "'+', '-' или ';'");
        if (failed) recoverOp();
    } else {
        parseWhile(op);
    }
    failed = false;
    return op;
}

// while ( Condition ) { Operators }
void Parser::parseWhile(ParseNode* op) {
    op->add(leafOf(cur()));   // while
    advance();

    expectDel("(", op, "'('");
    if (!failed) op->add(parseCondition());
    if (!failed) expectDel(")", op, "'+', '-' или ')'");
    if (!failed) expectDel("{", op, "'{'");

    if (failed) {
        if (!recoverWhileHeader()) {
            failed = false;
            return;
        }
        failed = false;
    }

    op->add(parseOperators());
    if (isDel("}")) {
        op->add(leafOf(cur()));
        advance();
    } else {
        report("'}'");
    }
    failed = false;
}

// Condition -> Expr RelationOperators Expr
ParseNode* Parser::parseCondition() {
    ParseNode* c = new ParseNode("Condition");
    c->add(parseExpr());
    if (failed) return c;
    c->add(parseRelOp());
    if (failed) return c;
    c->add(parseExpr());
    return c;
}

// RelationOperators -> == | != | < | > | <= | >=
ParseNode* Parser::parseRelOp() {
    ParseNode* r = new ParseNode("RelationOperators");
    if (isRelOp()) {
        r->add(leafOf(cur()));
        advance();
    } else {
        fail("оператор отношения (==, !=, <, >, <=, >=)");
    }
    return r;
}

// Expr -> SimpleExpr | SimpleExpr + Expr | SimpleExpr - Expr
ParseNode* Parser::parseExpr() {
    ParseNode* e = new ParseNode("Expr");
    e->add(parseSimpleExpr());
    if (failed) return e;
    if (isOp("+") || isOp("-")) {
        e->add(leafOf(cur()));
        advance();
        e->add(parseExpr());
    }
    return e;
}

// SimpleExpr -> Id | Const | ( Expr )
ParseNode* Parser::parseSimpleExpr() {
    ParseNode* s = new ParseNode("SimpleExpr");
    if (isId()) {
        s->add(parseId());
    } else if (isConst()) {
        s->add(parseConst());
    } else if (isDel("(")) {
        s->add(leafOf(cur()));
        advance();
        s->add(parseExpr());
        if (!failed) expectDel(")", s, "'+', '-' или ')'");
    } else {
        fail("идентификатор, константа или '('");
    }
    return s;
}

// Type -> int   (текущий токен уже проверен)
ParseNode* Parser::parseType() {
    ParseNode* t = new ParseNode("Type");
    t->add(leafOf(cur()));
    advance();
    return t;
}

// Id -> id_name   (текущий токен уже проверен)
ParseNode* Parser::parseId() {
    ParseNode* i = new ParseNode("Id");
    i->add(leafOf(cur()));
    advance();
    return i;
}

// Const -> int_num   (текущий токен уже проверен)
ParseNode* Parser::parseConst() {
    ParseNode* c = new ParseNode("Const");
    c->add(leafOf(cur()));
    advance();
    return c;
}
