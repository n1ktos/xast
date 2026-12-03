#include "xmath.h"
#include <stdlib.h>
#include <stdbool.h>
#include <ctype.h>
#include <string.h>
#include <math.h>
#include <errno.h>
#include <stdio.h>

// ================================================
// ==================== PRIVATE ===================
// ================================================

typedef enum X_TOKEN_TYPE{
    X_TOKEN_UNDEFINED,
    X_TOKEN_PLUS,
    X_TOKEN_MINUS,
    X_TOKEN_MUL,
    X_TOKEN_POW,
    X_TOKEN_DIV,
    X_TOKEN_LEFTPAR,
    X_TOKEN_RIGHTPAR,
    X_TOKEN_ABS,
    X_TOKEN_NUM,
    X_TOKEN_INDENT,
    X_TOKEN_EOF
}X_TOKEN_TYPE;

typedef struct X_TOKEN{
    X_TOKEN_TYPE type;
    char *value;
}X_TOKEN;

typedef struct X_PARSER{
    const char *src;
    X_TOKEN current;
    int error;
}X_PARSER;

// ================================================
// ================== END PRIVATE =================
// ================================================

static void skipws(const char **src, unsigned int *line, unsigned int *column){
    while(**src && isspace((unsigned char)**src)){
        if(**src == '\n'){
            if(line) (*line)++;
            if(column) *column = 0;
        }else if(column) (*column)++;
        (*src)++;
    }
}

static char *copy_range(const char *start, size_t len){
    char *value = malloc(len + 1);
    if(!value) return NULL;
    memcpy(value, start, len);
    value[len] = '\0';
    return value;
}

static X_TOKEN next(const char **src, unsigned int *line, unsigned int *column){
    skipws(src, line, column);

    X_TOKEN tok = {0};
    switch(**src){
        case '\0': tok.type = X_TOKEN_EOF; return tok;
        case '(': tok.type = X_TOKEN_LEFTPAR; break;
        case ')': tok.type = X_TOKEN_RIGHTPAR; break;
        case '|': tok.type = X_TOKEN_ABS; break;
        case '+': tok.type = X_TOKEN_PLUS; break;
        case '-': tok.type = X_TOKEN_MINUS; break;
        case '*': tok.type = X_TOKEN_MUL; break;
        case '/': tok.type = X_TOKEN_DIV; break;
        case '^': tok.type = X_TOKEN_POW; break;
        default: goto parse_value;
    }

    (*src)++;
    if(column) (*column)++;
    return tok;

parse_value:
    if(**src == '"'){
        (*src)++;
        if(column) (*column)++;
        const char *start = *src;
        size_t len = 0;
        char *value = malloc(strlen(start) + 1);
        if(!value) return tok;

        while(**src && **src != '"'){
            if(**src == '\\' && ((*src)[1] == '\\' || (*src)[1] == '"')) (*src)++;
            value[len++] = **src;
            (*src)++;
            if(column) (*column)++;
        }

        if(**src != '"' || len == 0){
            free(value);
            tok.type = X_TOKEN_UNDEFINED;
            return tok;
        }

        (*src)++;
        if(column) (*column)++;
        value[len] = '\0';
        tok.value = value;
        tok.type = X_TOKEN_INDENT;
        return tok;
    }

    if(isalpha((unsigned char)**src) || **src == '_'){
        const char *start = *src;
        do {
            (*src)++;
            if(column) (*column)++;
        } while(isalnum((unsigned char)**src) || **src == '_');
        tok.value = copy_range(start, (size_t)(*src - start));
        if(!tok.value) return tok;
        tok.type = X_TOKEN_INDENT;
        return tok;
    }

    if(isdigit((unsigned char)**src) || ((**src == '.' || **src == ',') && isdigit((unsigned char)(*src)[1]))){
        const char *start = *src;
        int dot = 0;

        while(isdigit((unsigned char)**src)){
            (*src)++;
            if(column) (*column)++;
        }

        if(**src == '.' || **src == ','){
            dot = 1;
            (*src)++;
            if(column) (*column)++;
            while(isdigit((unsigned char)**src)){
                (*src)++;
                if(column) (*column)++;
            }
        }

        if(**src == 'e' || **src == 'E'){
            const char *exp = *src + 1;
            if(*exp == '+' || *exp == '-') exp++;
            if(isdigit((unsigned char)*exp)){
                (*src)++;
                if(column) (*column)++;
                if(**src == '+' || **src == '-'){
                    (*src)++;
                    if(column) (*column)++;
                }
                while(isdigit((unsigned char)**src)){
                    (*src)++;
                    if(column) (*column)++;
                }
            }
        }

        (void)dot;
        tok.value = copy_range(start, (size_t)(*src - start));
        if(!tok.value) return tok;
        for(char *p = tok.value; *p; p++) if(*p == ',') *p = '.';
        tok.type = X_TOKEN_NUM;
        return tok;
    }

    (*src)++;
    if(column) (*column)++;
    tok.type = X_TOKEN_UNDEFINED;
    return tok;
}

static XEQ side_num(double num){
    return (XEQ){.type = X_NUMBER, .val.num = num};
}

static XEQ side_var(char *name){
    return (XEQ){.type = X_VARIABLE, .val.variable = name};
}

static XEQ side_eq(EQ *eq){
    return (XEQ){.type = X_NEXT_EQ, .val.nexteq = eq};
}

static void free_side(XEQ side);

static void free_eq(EQ *eq){
    if(!eq) return;
    free_side(eq->left);
    free_side(eq->right);
    free(eq);
}

static void free_side(XEQ side){
    switch(side.type){
        case X_NEXT_EQ: free_eq(side.val.nexteq); break;
        case X_VARIABLE: free(side.val.variable); break;
        default: break;
    }
}

void free_ast(XEQ ast){
    free_side(ast);
}

static EQ *make_eq(Xsign sign, XEQ left, XEQ right){
    EQ *eq = malloc(sizeof(*eq));
    if(!eq) return NULL;
    *eq = (EQ){.sign = sign, .left = left, .right = right};
    return eq;
}

static void parser_advance(X_PARSER *p){
    free(p->current.value);
    p->current = next(&p->src, NULL, NULL);
    if(p->current.type == X_TOKEN_UNDEFINED) p->error = 1;
}

static int starts_element(X_TOKEN_TYPE type){
    return type == X_TOKEN_NUM || type == X_TOKEN_INDENT ||
           type == X_TOKEN_LEFTPAR;
}

static XEQ parse_expr(X_PARSER *p);
static XEQ parse_unary(X_PARSER *p);

static XEQ parse_primary(X_PARSER *p){
    if(p->current.type == X_TOKEN_ABS){
        parser_advance(p);
        XEQ argument = parse_expr(p);
        if(p->error){
            free_side(argument);
            return (XEQ){0};
        }
        if(p->current.type != X_TOKEN_ABS){
            p->error = 1;
            free_side(argument);
            return (XEQ){0};
        }
        parser_advance(p);
        EQ *eq = make_eq(X_ABS, argument, side_num(0));
        if(!eq){
            p->error = 1;
            free_side(argument);
            return (XEQ){0};
        }
        return side_eq(eq);
    }

    if(p->current.type == X_TOKEN_NUM){
        char *end = NULL;
        errno = 0;
        double value = strtod(p->current.value, &end);
        if(errno == ERANGE || !end || *end){
            p->error = 1;
            return (XEQ){0};
        }
        parser_advance(p);
        return side_num(value);
    }

    if(p->current.type == X_TOKEN_INDENT){
        char *name = p->current.value;
        p->current.value = NULL;

        if(strcmp(name, "e") == 0){
            free(name);
            parser_advance(p);
            return side_num(X_E);
        }
        if(strcmp(name, "PI") == 0){
            free(name);
            parser_advance(p);
            return side_num(X_PI);
        }

        if(strcmp(name, "abs") == 0){
            free(name);
            parser_advance(p);
            if(p->current.type != X_TOKEN_LEFTPAR){
                p->error = 1;
                return (XEQ){0};
            }
            parser_advance(p);
            XEQ argument = parse_expr(p);
            if(p->error){
                free_side(argument);
                return (XEQ){0};
            }
            if(p->current.type != X_TOKEN_RIGHTPAR){
                p->error = 1;
                free_side(argument);
                return (XEQ){0};
            }
            parser_advance(p);
            EQ *eq = make_eq(X_ABS, argument, side_num(0));
            if(!eq){
                p->error = 1;
                free_side(argument);
                return (XEQ){0};
            }
            return side_eq(eq);
        }

        Xsign trig_sign = X_SIN;
        bool is_trig_function = true;
        if(strcmp(name, "cos") == 0) trig_sign = X_COS;
        else if(strcmp(name, "tg") == 0) trig_sign = X_TG;
        else if(strcmp(name, "arcsin") == 0) trig_sign = X_ARCSIN;
        else if(strcmp(name, "arccos") == 0) trig_sign = X_ARCCOS;
        else if(strcmp(name, "sin") != 0) is_trig_function = false;
        if(is_trig_function) {
            free(name);
            parser_advance(p);
            if(p->current.type != X_TOKEN_LEFTPAR){
                p->error = 1;
                return (XEQ){0};
            }
            parser_advance(p);
            XEQ argument = parse_expr(p);
            if(p->error){
                free_side(argument);
                return (XEQ){0};
            }
            if(p->current.type != X_TOKEN_RIGHTPAR){
                p->error = 1;
                free_side(argument);
                return (XEQ){0};
            }
            parser_advance(p);
            EQ *eq = make_eq(trig_sign, argument, side_num(0));
            if(!eq){
                p->error = 1;
                free_side(argument);
                return (XEQ){0};
            }
            return side_eq(eq);
        }

        if(strcmp(name, "ln") == 0){
            free(name);
            parser_advance(p);
            if(p->current.type != X_TOKEN_LEFTPAR){
                p->error = 1;
                return (XEQ){0};
            }
            parser_advance(p);
            XEQ argument = parse_expr(p);
            if(p->error){
                free_side(argument);
                return (XEQ){0};
            }
            if(p->current.type != X_TOKEN_RIGHTPAR){
                p->error = 1;
                free_side(argument);
                return (XEQ){0};
            }
            parser_advance(p);
            EQ *eq = make_eq(X_LOG, side_num(X_E), argument);
            if(!eq){
                p->error = 1;
                free_side(argument);
                return (XEQ){0};
            }
            return side_eq(eq);
        }

        if(strncmp(name, "log", 3) == 0 &&
           strlen(name) > 3){
            char *end = NULL;
            double base = strtod(name + 3, &end);
            if(end && *end == '\0'){
                free(name);
                parser_advance(p);
                if(p->current.type != X_TOKEN_LEFTPAR){
                    p->error = 1;
                    return (XEQ){0};
                }
                parser_advance(p);
                XEQ argument = parse_expr(p);
                if(p->error){
                    free_side(argument);
                    return (XEQ){0};
                }
                if(p->current.type != X_TOKEN_RIGHTPAR){
                    p->error = 1;
                    free_side(argument);
                    return (XEQ){0};
                }
                parser_advance(p);
                EQ *eq = make_eq(X_LOG, side_num(base), argument);
                if(!eq){
                    p->error = 1;
                    free_side(argument);
                    return (XEQ){0};
                }
                return side_eq(eq);
            }
        }

        parser_advance(p);
        return side_var(name);
    }

    if(p->current.type == X_TOKEN_LEFTPAR){
        parser_advance(p);
        XEQ result = parse_expr(p);
        if(p->error){
            free_side(result);
            return (XEQ){0};
        }
        if(p->current.type != X_TOKEN_RIGHTPAR){
            p->error = 1;
            free_side(result);
            return (XEQ){0};
        }
        parser_advance(p);
        return result;
    }

    p->error = 1;
    return (XEQ){0};
}

static XEQ parse_power(X_PARSER *p){
    XEQ left = parse_primary(p);
    if(p->error) return (XEQ){0};

    if(p->current.type == X_TOKEN_POW){
        parser_advance(p);
        XEQ right = parse_unary(p);
        if(p->error){
            free_side(left);
            free_side(right);
            return (XEQ){0};
        }

        EQ *eq = make_eq(X_POW, left, right);
        if(!eq){
            p->error = 1;
            free_side(left);
            free_side(right);
            return (XEQ){0};
        }
        return side_eq(eq);
    }

    return left;
}

static XEQ parse_unary(X_PARSER *p){
    if(p->current.type == X_TOKEN_PLUS){
        parser_advance(p);
        return parse_unary(p);
    }

    if(p->current.type == X_TOKEN_MINUS){
        parser_advance(p);
        XEQ right = parse_unary(p);
        if(p->error){
            free_side(right);
            return (XEQ){0};
        }
        EQ *eq = make_eq(X_MINUS, side_num(0), right);
        if(!eq){
            p->error = 1;
            free_side(right);
            return (XEQ){0};
        }
        return side_eq(eq);
    }

    return parse_power(p);
}

static XEQ parse_mul(X_PARSER *p){
    XEQ left = parse_unary(p);
    if(p->error) return (XEQ){0};

    while(!p->error){
        Xsign sign;
        int explicit_operator = 1;

        if(p->current.type == X_TOKEN_MUL){
            sign = X_MUL;
            parser_advance(p);
        }else if(p->current.type == X_TOKEN_DIV){
            sign = X_DIV;
            parser_advance(p);
        }else if(starts_element(p->current.type)){
            sign = X_MUL;
            explicit_operator = 0;
        }else break;

        XEQ right = parse_unary(p);
        if(p->error){
            free_side(left);
            free_side(right);
            return (XEQ){0};
        }

        EQ *eq = make_eq(sign, left, right);
        if(!eq){
            p->error = 1;
            free_side(left);
            free_side(right);
            return (XEQ){0};
        }
        left = side_eq(eq);
        (void)explicit_operator;
    }

    return left;
}

static XEQ parse_expr(X_PARSER *p){
    XEQ left = parse_mul(p);
    if(p->error) return (XEQ){0};

    while(!p->error){
        Xsign sign;
        if(p->current.type == X_TOKEN_PLUS){
            sign = X_PLUS;
        }else if(p->current.type == X_TOKEN_MINUS){
            sign = X_MINUS;
        }else break;

        parser_advance(p);
        XEQ right = parse_mul(p);
        if(p->error){
            free_side(left);
            free_side(right);
            return (XEQ){0};
        }

        EQ *eq = make_eq(sign, left, right);
        if(!eq){
            p->error = 1;
            free_side(left);
            free_side(right);
            return (XEQ){0};
        }
        left = side_eq(eq);
    }

    return left;
}

XEQ parse(const char *src, int *error){
    X_PARSER p = {0};
    p.src = src ? src : "";
    p.current = next(&p.src, NULL, NULL);
    if(p.current.type == X_TOKEN_UNDEFINED) p.error = 1;

    XEQ result = {0};
    if(!p.error) result = parse_expr(&p);

    if(p.current.type != X_TOKEN_EOF) p.error = 1;
    free(p.current.value);

    if(error) *error = p.error;
    if(p.error){
        free_side(result);
        return (XEQ){0};
    }
    return result;
}

static int find_variable(const char *name, XVariables variables, double *value){
    for(size_t i = 0; i < variables.count; i++){
        if(variables.items[i].name && strcmp(name, variables.items[i].name) == 0){
            *value = variables.items[i].value;
            return 1;
        }
    }
    return 0;
}

static int eval_side(XEQ side, XVariables variables, double *result){
    if(side.type == X_NUMBER){
        *result = side.val.num;
        return 1;
    }

    if(side.type == X_VARIABLE)
        return find_variable(side.val.variable, variables, result);

    if(side.type != X_NEXT_EQ || !side.val.nexteq) return 0;

    EQ *eq = side.val.nexteq;
    double left, right;
    if(!eval_side(eq->left, variables, &left)) return 0;
    if(eq->sign >= X_SIN && eq->sign <= X_ARCCOS) {
        double degrad = 0.0;
        int degrees = find_variable("DEGRAD", variables, &degrad) &&
                      degrad == 1.0;
        switch(eq->sign) {
            case X_SIN:
                if(degrees) left *= X_PI / 180.0;
                *result = sin(left);
                break;
            case X_COS:
                if(degrees) left *= X_PI / 180.0;
                *result = cos(left);
                break;
            case X_TG:
                if(degrees) left *= X_PI / 180.0;
                *result = tan(left);
                break;
            case X_ARCSIN:
                *result = asin(left);
                if(degrees) *result *= 180.0 / X_PI;
                break;
            case X_ARCCOS:
                *result = acos(left);
                if(degrees) *result *= 180.0 / X_PI;
                break;
            default: return 0;
        }
        return isfinite(*result);
    }
    if(!eval_side(eq->right, variables, &right)) return 0;

    switch(eq->sign){
        case X_PLUS: *result = left + right; break;
        case X_MINUS: *result = left - right; break;
        case X_MUL: *result = left * right; break;
        case X_DIV:
            if(right == 0.0) return 0;
            *result = left / right;
            break;
        case X_POW:
            errno = 0;
            *result = pow(left, right);
            if(errno == EDOM || errno == ERANGE || isnan(*result)) return 0;
            break;
        case X_LOG:
            if(left <= 0.0 || left == 1.0 || right <= 0.0) return 0;
            *result = log(right) / log(left);
            break;
        case X_ABS: *result = fabs(left); break;
        default: return 0;
    }

    return isfinite(*result);
}

double calc(XEQ ast, XVariables variables){
    double result;
    if(!eval_side(ast, variables, &result)) return NAN;
    return result;
}
