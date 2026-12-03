#ifndef XMATH_H
#define XMATH_H

#include <stddef.h>

#ifndef X_E
#define X_E 2.71828182845904523536
#endif
#ifndef X_PI
#define X_PI 3.14159265358979323846
#endif

typedef struct EQ EQ;

typedef enum Xtype{
    X_NEXT_EQ,
    X_NUMBER,
    X_VARIABLE
}Xtype;

typedef enum Xsign{
    X_PLUS,
    X_MINUS,
    X_MUL,
    X_DIV,
    X_POW,
    X_LOG,
    X_ABS,
    X_SIN,
    X_COS,
    X_TG,
    X_ARCSIN,
    X_ARCCOS
}Xsign;

typedef struct XEQ{
    Xtype type;
    union{
        EQ *nexteq;
        double num;
        char *variable;
    }val;
}XEQ;

struct EQ{
    Xsign sign;
    XEQ left;
    XEQ right;
};

typedef struct XVariable{
    char *name;
    double value;
}XVariable;

typedef struct XVariables{
    XVariable *items;
    size_t count;
}XVariables;

XEQ parse(const char *src, int *error);
double calc(XEQ ast, XVariables variables);
void free_ast(XEQ ast);
#define X_VARIABLE(_name, _value) \
    ((XVariable){.name = (char *)(_name), .value = (_value)})

#define X_VARIABLES(...) \
    ((XVariables){ \
        .items = (XVariable[]){__VA_ARGS__}, \
        .count = sizeof((XVariable[]){__VA_ARGS__}) / sizeof(XVariable) \
    })
#endif
