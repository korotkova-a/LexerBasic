#include "Lexer.h"
#include <cstring>

Lexer::Lexer(FILE* f, HashTable* t) {
    file = f;
    table = t;
    log = NULL;
    tokenNo = 0;
    line = 1;
    col = 1;
    len = 0;
    errorCount = 0;
    cur = fgetc(file);
}

bool Lexer::isLetter(int c) const {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

bool Lexer::isDigit(int c) const {
    return c >= '0' && c <= '9';
}

bool Lexer::isSpace(int c) const {
    return c == ' ' || c == '\t' || c == '\n' || c == '\r';
}

bool Lexer::isKeyword(const char* s) const {
    return strcmp(s, "int") == 0 || strcmp(s, "while") == 0 || strcmp(s, "return") == 0;
}

void Lexer::next() {
    if (cur == EOF) return;
    if (cur == '\n') {
        line++;
        col = 1;
    } else {
        col++;
    }
    cur = fgetc(file);
}

void Lexer::take() {
    if (len < MAX_LEN - 1) {
        buf[len] = (char)cur;
        len++;
        buf[len] = '\0';
    }
    next();
}

void Lexer::addError(const char* kind, const char* message) {
    if (errorCount >= MAX_ERRORS) return;
    errors[errorCount].kind = kind;
    errors[errorCount].line = startLine;
    errors[errorCount].pos = startCol;
    strncpy(errors[errorCount].message, message, 199);
    errors[errorCount].message[199] = '\0';
    errorCount++;
}

Token Lexer::make(TokenType type) {
    Token t;
    t.type = type;
    strcpy(t.text, buf);
    t.line = startLine;
    t.pos = startCol;
    t.hashIndex = -1;
    if (type != ERROR_TOKEN && type != END_OF_FILE) {
        t.hashIndex = table->insert(buf, type);
        if (t.hashIndex == -1) {
            addError("Ошибка хеш-таблицы", "хеш-таблица заполнена, лексема не сохранена");
        }
    }
    return t;
}

Token Lexer::makeError(const char* message) {
    addError("Лексическая ошибка", message);
    return make(ERROR_TOKEN);
}

Token Lexer::nextToken() {
    Token t = scan();
    tokenNo++;
    if (log != NULL) {
        fprintf(log, "%d | %s | %s | %d:%d | ", tokenNo, typeName(t.type),
                t.text, t.line, t.pos);
        if (t.hashIndex >= 0) fprintf(log, "%d\n", t.hashIndex);
        else fprintf(log, "-\n");
    }
    return t;
}

Token Lexer::scan() {

    while (isSpace(cur)) next();

    startLine = line;
    startCol = col;
    len = 0;
    buf[0] = '\0';

    if (cur == EOF) {
        strcpy(buf, "EOF");
        return make(END_OF_FILE);
    }

    State state = START;
    char msg[200];

    while (true) {
        switch (state) {

        case START:
            if (isLetter(cur)) {
                take();
                state = IN_WORD;
            } else if (isDigit(cur)) {
                take();
                state = IN_NUMBER;
            } else if (cur == '=') {
                take();
                state = AFTER_EQ;
            } else if (cur == '!') {
                take();
                state = AFTER_BANG;
            } else if (cur == '<') {
                take();
                state = AFTER_LT;
            } else if (cur == '>') {
                take();
                state = AFTER_GT;
            } else if (cur == '+' || cur == '-') {
                take();
                return make(OPERATOR);
            } else if (cur == '(' || cur == ')' || cur == '{' || cur == '}' ||
                       cur == ';' || cur == ',') {
                take();
                return make(DELIMITER);
            } else {

                take();
                if (cur != EOF && (buf[0] & 0x80)) {

                    while (cur != EOF && (cur & 0xC0) == 0x80) take();
                }
                snprintf(msg, sizeof(msg), "недопустимый символ '%s'", buf);
                return makeError(msg);
            }
            break;

        case IN_WORD:
            if (isLetter(cur)) {
                take();
            } else if (isDigit(cur)) {
                take();
                state = BAD_WORD;
            } else {
                if (isKeyword(buf)) return make(KEYWORD);
                return make(IDENTIFIER);
            }
            break;

        case IN_NUMBER:
            if (isDigit(cur)) {
                take();
            } else if (isLetter(cur)) {
                take();
                state = BAD_WORD;
            } else {

                if (buf[0] == '0' && buf[1] != '\0') {
                    snprintf(msg, sizeof(msg),
                             "некорректная константа '%s': целое число не может начинаться с 0", buf);
                    return makeError(msg);
                }
                return make(CONSTANT);
            }
            break;

        case BAD_WORD:

            if (isLetter(cur) || isDigit(cur)) {
                take();
            } else {
                snprintf(msg, sizeof(msg),
                         "некорректная лексема '%s': буквы и цифры нельзя смешивать", buf);
                return makeError(msg);
            }
            break;

        case AFTER_EQ:
        case AFTER_LT:
        case AFTER_GT:
            if (cur == '=') take();
            return make(OPERATOR);

        case AFTER_BANG:
            if (cur == '=') {
                take();
                return make(OPERATOR);
            }
            return makeError("символ '!' допустим только в операторе '!='");
        }
    }
}
