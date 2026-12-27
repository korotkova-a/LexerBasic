#ifndef TOKEN_H
#define TOKEN_H

const int MAX_LEN = 64;

enum TokenType {
    KEYWORD,
    IDENTIFIER,
    CONSTANT,
    OPERATOR,
    DELIMITER,
    ERROR_TOKEN,
    END_OF_FILE
};

// одна лексема
struct Token {
    TokenType type;
    char text[MAX_LEN];
    int line;
    int pos;
    int hashIndex;
};

inline const char* typeName(TokenType t) {
    switch (t) {
        case KEYWORD:     return "ключевое слово";
        case IDENTIFIER:  return "идентификатор";
        case CONSTANT:    return "константа";
        case OPERATOR:    return "оператор";
        case DELIMITER:   return "разделитель";
        case ERROR_TOKEN: return "ошибка";
        default:          return "конец файла";
    }
}

#endif
