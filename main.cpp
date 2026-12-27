#include <cstdio>
#include "Lexer.h"
#include "HashTable.h"
#include "Token.h"
#include "Parser.h"
#include "SemanticAnalyzer.h"

int main(int argc, char* argv[]) {

    const char* inName = "input.txt";
    const char* outName = "output.txt";
    if (argc > 1) inName = argv[1];
    if (argc > 2) outName = argv[2];

    FILE* in = fopen(inName, "r");
    if (in == NULL) {
        printf("Не удалось открыть файл %s\n", inName);
        return 1;
    }
    FILE* out = fopen(outName, "w");
    if (out == NULL) {
        printf("Не удалось создать файл %s\n", outName);
        fclose(in);
        return 1;
    }
    HashTable table;
    Lexer lexer(in, &table);
    lexer.setTokenLog(out);

    fprintf(out, "последовательность токенов\n");
    fprintf(out, "№ | Тип | Лексема | Строка:Позиция | Индекс в хеш-таблице\n");

    Parser parser(&lexer);
    parser.parse();
    fclose(in);

    fprintf(out, "\nХеш-таблица\n");
    fprintf(out, "Тип лексемы | Лексема | Индекс в хеш-таблице\n");
    for (int i = 0; i < table.getSize(); i++) {
        const Cell& c = table.getCell(i);
        if (c.used) fprintf(out, "%s | %s | %d\n", typeName(c.type), c.text, c.index);
    }

    fprintf(out, "\nЛексические ошибки (%d)\n", lexer.getErrorCount());
    if (lexer.getErrorCount() == 0) fprintf(out, "Ошибок нет.\n");
    for (int i = 0; i < lexer.getErrorCount(); i++) {
        const LexError& e = lexer.getError(i);
        fprintf(out, "%s: строка %d, позиция %d: %s\n", e.kind, e.line, e.pos, e.message);
    }

    fprintf(out, "\nСинтаксические ошибки (%d)\n", parser.getErrorCount());
    if (parser.getErrorCount() == 0) fprintf(out, "Ошибок нет.\n");
    for (int i = 0; i < parser.getErrorCount(); i++) {
        const ErrorInfo& e = parser.getError(i);
        fprintf(out, "%s: строка %d, позиция %d: %s\n", e.kind, e.line, e.pos, e.message);
    }

    fprintf(out, "\nДерево разбора\n");
    if (parser.getErrorCount() > 0) {
        fprintf(out, "(есть синтаксические ошибки, дерево может быть неполным)\n");
    }
    if (parser.getRoot() != NULL) parser.getRoot()->print(out, 0);


    fprintf(out, "\nСемантические ошибки\n");
    if (lexer.getErrorCount() > 0 || parser.getErrorCount() > 0) {
        fprintf(out, "сначала исправьте лексические и синтаксические ошибки\n");
    } else {
        SemanticAnalyzer sem;
        sem.analyze(parser.getRoot());

        fprintf(out, "Найдено ошибок: %d\n", sem.getErrorCount());
        if (sem.getErrorCount() == 0) fprintf(out, "Ошибок нет.\n");
        for (int i = 0; i < sem.getErrorCount(); i++) {
            const ErrorInfo& e = sem.getError(i);
            fprintf(out, "%s: строка %d, позиция %d: %s\n", e.kind, e.line, e.pos, e.message);
        }

        fprintf(out, "\nПостфиксная запись программы\n");
        if (sem.getErrorCount() > 0) {
            fprintf(out, "Не построена из-за семантических ошибок.\n");
        } else {
            sem.generatePostfix(parser.getRoot(), out);
        }
    }

    fclose(out);
    return 0;
}
