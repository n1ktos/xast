#include "xmath.h"
#include <stdio.h>
#include <math.h>

static int check_expression(const char *expression, XVariables variables,
                            double expected) {
    int error = 0;
    XEQ ast = parse(expression, &error);
    if(error) {
        fprintf(stderr, "Could not parse: %s\n", expression);
        return 0;
    }
    double result = calc(ast, variables);
    free_ast(ast);
    if(!isfinite(result) || fabs(result - expected) > 1e-10) {
        fprintf(stderr, "%s: expected %.12g, got %.12g\n",
                expression, expected, result);
        return 0;
    }
    return 1;
}

int main(void){
    int error = 0;
    XEQ ast = parse("log5(7)", &error);
    if(error) return 1;
    printf("log5(7)=%g\n", calc(ast, X_VARIABLES()));
    free_ast(ast);

    ast = parse("ln(7)", &error);
    if(error) return 2;
    printf("ln(7)=%g\n", calc(ast, X_VARIABLES()));
    free_ast(ast);

    ast = parse("PI+e", &error);
    if(error) return 3;
    printf("PI+e=%g\n", calc(ast, X_VARIABLES()));
    free_ast(ast);

    ast = parse("abs(-5)", &error);
    if(error) return 4;
    printf("abs(-5)=%g\n", calc(ast, X_VARIABLES()));
    free_ast(ast);

    ast = parse("|-5|", &error);
    if(error) return 5;
    printf("|-5|=%g\n", calc(ast, X_VARIABLES()));
    free_ast(ast);

    XVariables radians = X_VARIABLES();
    if(!check_expression("sin(PI/2)", radians, 1.0) ||
       !check_expression("cos(0)", radians, 1.0) ||
       !check_expression("tg(PI/4)", radians, 1.0) ||
       !check_expression("arcsin(1)", radians, X_PI / 2.0) ||
       !check_expression("arccos(0)", radians, X_PI / 2.0))
        return 6;

    XVariables degrees = X_VARIABLES(
        X_VARIABLE("DEGRAD", 1),
        X_VARIABLE("x", 85)
    );
    if(!check_expression("sin(x + 5)", degrees, 1.0) ||
       !check_expression("cos(180)", degrees, -1.0) ||
       !check_expression("tg(45)", degrees, 1.0) ||
       !check_expression("arcsin(1)", degrees, 90.0) ||
       !check_expression("arccos(-1)", degrees, 180.0))
        return 7;

    XVariables explicit_radians = X_VARIABLES(X_VARIABLE("DEGRAD", 0));
    if(!check_expression("sin(PI/2)", explicit_radians, 1.0))
        return 8;
    return 0;
}
