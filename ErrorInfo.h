#ifndef ERRORINFO_H
#define ERRORINFO_H

const int MAX_ERRORS_LIST = 1000;

struct ErrorInfo {
    const char* kind;
    int line;
    int pos;
    char message[300];
};

#endif
