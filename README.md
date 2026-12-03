# XAST

**XAST** is a lightweight mathematical expression parser and evaluator written in C.

It allows you to parse mathematical expressions from strings into an abstract syntax tree (AST), evaluate them, and provide custom variables at runtime.

The library is designed to be simple to integrate into C projects without requiring external dependencies beyond the standard C library and math library.

## Features

- Mathematical expression parsing from strings
- AST-based expression representation
- Arithmetic operations: `+`, `-`, `*`, `/`, `^`
- Implicit multiplication: `2x`, `2(3 + 4)`
- Mathematical functions: `sin`, `cos`, `tg`, `arcsin`, `arccos`
- Logarithms: `ln`, `log2`, `log10`, `logN`
- Absolute values: `abs(x)`, `|x|`
- Built-in constants: `PI`, `e`
- Custom variables
- Degree and radian angle modes

## Usage

Include `xmath.h` and compile `xmath.c` alongside your project.

```c
#include "xmath.h"
#include <stdio.h>
#include <math.h>

int main(void){
    int error = 0;
    XEQ ast = parse("2 + 3 * (4 ^ 2)", &error);

    if(error) return 1;

    double result = calc(ast, X_VARIABLES());

    printf("Result: %g\n", result);

    free_ast(ast);
    return 0;
}
```

## Examples

### Basic expressions

```c
XEQ ast = parse("2 + 3 * 4", &error);
double result = calc(ast, X_VARIABLES());

// Result: 14
free_ast(ast);
```

### Mathematical functions

```c
XEQ ast = parse("sin(PI / 2) + log2(8)", &error);
double result = calc(ast, X_VARIABLES());

// Result: 4
free_ast(ast);
```

### Custom variables

Variables can be passed directly to the evaluator using `X_VARIABLES()` and `X_VARIABLE()`.

```c
XVariables variables = X_VARIABLES(
    X_VARIABLE("x", 5),
    X_VARIABLE("y", 10)
);

XEQ ast = parse("x * 2 + y", &error);
double result = calc(ast, variables);

// Result: 20
free_ast(ast);
```

### Degrees and radians

By default, trigonometric functions use radians.

To use degrees, define the `DEGRAD` variable with a value of `1`.

```c
XVariables variables = X_VARIABLES(
    X_VARIABLE("DEGRAD", 1),
    X_VARIABLE("angle", 90)
);

XEQ ast = parse("sin(angle)", &error);
double result = calc(ast, variables);

// Result: 1
free_ast(ast);
```

### Absolute values and logarithms

```c
XEQ ast = parse("abs(-5) + ln(e) + log10(100)", &error);
double result = calc(ast, X_VARIABLES());

// Result: 8
free_ast(ast);
```

## API

| Function | Description |
|---|---|
| `parse(src, &error)` | Parses an expression and returns its AST |
| `calc(ast, variables)` | Evaluates an AST using the provided variables |
| `free_ast(ast)` | Releases memory allocated for an AST |

## Building

Compile the source files together:

```bash
gcc main.c xmath.c -o app -lm
```

On Windows with MinGW:

```bash
gcc main.c xmath.c -o app.exe
```

## Memory management

Every successfully parsed expression allocates memory for its AST.

Call `free_ast()` when the expression is no longer needed.

If parsing fails, check the `error` flag before evaluating the returned AST.

`calc()` returns `NAN` when evaluation fails, for example when a variable is undefined or an invalid mathematical operation is encountered.

## License

See the repository for license information.
