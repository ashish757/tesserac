## A first Ash program

```ash
fn sum(int a, int b) {
    return a + b;
}

int result = sum(10, 20);
print result;
```

This prints `30`. Use `fn` when declaring a function and its name when calling it. Without a return type, a function returns an `int`.

### Taking input

```ash
print "Enter your name";
string name = readString();
print "How many items?";
int count = readInt();
print "Price per item?";
float price = readFloat();

print name;
print count;
print price;
```

Each read skips leading whitespace. `readString()` reads one word up to 1,023 bytes. The rest stays available for the next read. Each word has its own allocation that lasts until the program exits.

The numeric reads use C's `scanf` rules. For example, `12abc` gives `readInt()` the value `12` and leaves `abc` for the next read. A failed conversion or end of input stops the program with a runtime error.

### Loops and comparisons

```ash
int i = 0;
while (i < 10) {
    i++;
    if (i == 2) {
        continue;
    }
    if (i >= 5) {
        break;
    }
    print i;
}
```

This prints 1, 3 and 4 on separate lines. In a nested loop, `continue` retests the innermost loop's condition and `break` exits that loop. You can also chain conditions with `else if` and `else`.

- Declare variables with `int`, `float` or `string`. Blocks introduce a local scope.
- Comparisons support `==`, `!=`, `<`, `<=`, `>` and `>=`. They produce integer 1 or 0.
- Use `+`, `-`, `*` and `/` with two integers or two floats. Use `%`, `++` and `--` with integers.
- Logical operators are `&&` and `||`. For now, use nested `if` statements when one condition must guard an array access. The current parser reverses the operands of `&&`.

### Functions and recursion

```ash
fn int factorial(int n) {
    if (n <= 1) {
        return 1;
    }
    return n * factorial(n - 1);
}

print factorial(6);
```

This prints `720`. Put the return type between `fn` and the function name. Functions are declared at the top level and take up to eight typed parameters. The compiler checks the number and types of arguments and the type of each return expression. Pass values into functions as parameters. Accessing a top-level variable from a function can currently read the wrong stack slot.

### Arrays

```ash
int sequence[5];
int i = 0;
int total = 0;

while (i < 5) {
    sequence[i] = (i + 1) * 10;
    total = total + sequence[i];
    i++;
}

print total;
```

This prints `150`. Arrays take a positive, fixed size and hold `int`, `float` or `string` elements. Write a value before reading it. Both reads and writes check the index at runtime. For this array, 0 through 4 are valid and `sequence[5]` stops the program.

### Splitting a program across files

Save this function in `math.ash`.

```ash
fn float average(float a, float b) {
    return (a + b) / 2.0;
}
```

Save the following in `example.ash` alongside it.

```ash
import "math.ash";

float scores[100];
scores[99] = average(6.0, 8.0);
print scores[99];
```

Run `./tesserac example.ash` to get `7.000000`. The `2.0` in the function matters because Ash doesn't convert an `int` to a `float` automatically.

Put imports before any other statements. Each path is relative to the file containing the import. TesseraC loads each file once, reports circular imports, and runs imported top-level statements before the importing file's own statements.

## How the compiler works

1. `lexer.cpp` turns the source into tokens.
2. `main.cpp` follows imports. `parser.cpp` builds the abstract syntax tree using the nodes in `ast.h`.
3. `codeGenerator.cpp` collects function signatures, tracks variable types and stack offsets, checks expressions and emits assembly.
4. Clang assembles and links the program. Check the printed diagnostics when testing runtime errors because the launcher currently returns success even if the generated program fails.

I wrote about the implementation and the bugs along the way in [devLog.md](devLog.md).