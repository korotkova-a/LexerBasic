#include "ParseNode.h"
#include <cstring>
//конструктор нетерминала
ParseNode::ParseNode(const char* l) {
    leaf = false;
    strncpy(label, l, MAX_LEN - 1);
    label[MAX_LEN - 1] = '\0';
    type = END_OF_FILE;
    line = 0;
    pos = 0;
    kids = NULL;
    count = 0;
    cap = 0;
}
//конструктор листа-токена
ParseNode::ParseNode(const Token& t) {
    leaf = true;
    strncpy(label, t.text, MAX_LEN - 1);
    label[MAX_LEN - 1] = '\0';
    type = t.type;
    line = t.line;
    pos = t.pos;
    kids = NULL;
    count = 0;
    cap = 0;
}
//деструктор
ParseNode::~ParseNode() {
    for (int i = 0; i < count; i++) delete kids[i];
    delete[] kids;
}
//динамический массив детей
void ParseNode::add(ParseNode* c) {
    if (c == NULL) return;
    if (count == cap) {
        int ncap = (cap == 0) ? 4 : cap * 2;
        ParseNode** nk = new ParseNode*[ncap];
        for (int i = 0; i < count; i++) nk[i] = kids[i];
        delete[] kids;
        kids = nk;
        cap = ncap;
    }
    kids[count] = c;
    count++;
}
//безопасный доступ
ParseNode* ParseNode::child(int i) const {
    if (i < 0 || i >= count) return NULL;
    return kids[i];
}

void ParseNode::print(FILE* out, int depth) const {
    for (int i = 0; i < depth; i++) fprintf(out, "  ");
    if (!leaf) {
        fprintf(out, "%s\n", label);
    } else if (type == IDENTIFIER) {
        fprintf(out, "id_name: %s  (строка %d, позиция %d)\n", label, line, pos);
    } else if (type == CONSTANT) {
        fprintf(out, "int_num: %s  (строка %d, позиция %d)\n", label, line, pos);
    } else {
        fprintf(out, "'%s'\n", label);
    }
    for (int i = 0; i < count; i++) kids[i]->print(out, depth + 1);
}
