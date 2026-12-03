# XAST

**XAST** to lekka biblioteka napisana w języku C, służąca do parsowania i obliczania wyrażeń matematycznych zapisanych w postaci tekstowej.

Biblioteka przekształca wyrażenia tekstowe w abstrakcyjne drzewo składniowe (AST), które następnie może zostać obliczone z uwzględnieniem przekazanych zmiennych.

## Możliwości

- Parsowanie wyrażeń matematycznych z ciągów znaków.
- Reprezentacja wyrażeń w postaci drzewa AST.
- Podstawowe operacje arytmetyczne: `+`, `-`, `*`, `/`, `^`.
- Mnożenie niejawne, np. `2x`, `2(3 + 4)`.
- Funkcje trygonometryczne: `sin`, `cos`, `tg`, `arcsin`, `arccos`.
- Logarytmy: `ln`, `log2`, `log10`, `logN`.
- Wartość bezwzględna: `abs(x)`, `|x|`.
- Stałe matematyczne: `PI`, `e`.
- Obsługa własnych zmiennych.
- Tryb stopni i radianów.

## Przykłady użycia

### Podstawowe wyrażenia

```c
int error = 0;
XEQ ast = parse("2 + 3 * 4", &error);

double result = calc(ast, X_VARIABLES());

// Wynik: 14

free_ast(ast);
```

### Funkcje matematyczne

```c
int error = 0;
XEQ ast = parse("sin(PI / 2) + log2(8)", &error);

double result = calc(ast, X_VARIABLES());

// Wynik: 4

free_ast(ast);
```

### Własne zmienne

Zmienne przekazywane są bezpośrednio do funkcji obliczającej wyrażenie.

```c
int error = 0;

XVariables variables = X_VARIABLES(
    X_VARIABLE("x", 5),
    X_VARIABLE("y", 10)
);

XEQ ast = parse("x * 2 + y", &error);
double result = calc(ast, variables);

// Wynik: 20

free_ast(ast);
```

### Stopnie i radiany

Domyślnie funkcje trygonometryczne korzystają z radianów.

Aby przełączyć bibliotekę na stopnie, wystarczy przekazać zmienną `DEGRAD` o wartości `1`.

```c
int error = 0;

XVariables variables = X_VARIABLES(
    X_VARIABLE("DEGRAD", 1),
    X_VARIABLE("angle", 90)
);

XEQ ast = parse("sin(angle)", &error);
double result = calc(ast, variables);

// Wynik: 1

free_ast(ast);
```

### Wartość bezwzględna i logarytmy

```c
int error = 0;
XEQ ast = parse("abs(-5) + ln(e) + log10(100)", &error);

double result = calc(ast, X_VARIABLES());

// Wynik: 8

free_ast(ast);
```

## API

| Funkcja | Opis |
|---|---|
| `parse(src, &error)` | Parsuje wyrażenie i zwraca jego drzewo AST. |
| `calc(ast, variables)` | Oblicza wyrażenie z uwzględnieniem przekazanych zmiennych. |
| `free_ast(ast)` | Zwalnia pamięć zajmowaną przez drzewo AST. |

## Kompilacja

Wystarczy dołączyć pliki biblioteki do projektu:

```bash
gcc main.c xmath.c -o app -lm
```

W przypadku MinGW:

```bash
gcc main.c xmath.c -o app.exe
```

## Zarządzanie pamięcią

Każde poprawnie sparsowane wyrażenie tworzy drzewo AST wymagające zwolnienia pamięci.

Po zakończeniu korzystania z wyrażenia należy wywołać `free_ast()`.

W przypadku błędu parsowania należy sprawdzić zmienną `error` przed przekazaniem drzewa do obliczeń.
