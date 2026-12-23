# TesseraC Compiler
A compiler for simple programing language Ash (i created it,  god), written in C++ for ARM64 (will support x86_64 in future version)

![Tesserac1](img.png)
![Tesserac2](img2.png)


It tokenizes, parses and compiles  syntax directly into native Apple Silicon (ARM64) assembly

> You can find some code examples at the bottom of this document, the language is really simple so I am not going to write a documentation the examples in the end are enoguh

# Motive
- i built a CHIP-8 Emulator in C++, and i liked it very much it was very different from the Web Development that i have been doing all the time
- so this time i decided to go more into low level, my senior (3rd year CS), gave me his spare book and guess the title, Compiler Design and Operating System
- i gave it a read and i went all in, hail low level



# How to Run/Test

## Run & Test Quickly
- download the executable from the releases section https://github.com/ashish757/tesserac/releases 

### Note
- The downloaded application might not run on your macbook
- this is because this executable was not signed with Apple Developer Licence (which is $100)
- So apple may not let you run this, but there is a workaround for these scenarios, i will explain below but if you dont understand figure it out yourlsef not very difficult
1. Download and run the application once, you wont be able to but still do this step
2. Open System Settings and go in security Tab, in there scroll down you will find the section where it says the apple blocked "Tesserac"
3. form there you will be ablt to run the application anyway
> I checked there is no solution to this problem only thing that can i be down it $100 apple developer certificate, which i am not gogin to buy

## 2. To Run & Build locally
- clone the repo
- cd to root directory
- then run `clang++ *.cpp -o tesserac -std=c++20` to build the code
- then run `./tesserac <file.ash>`

### But if you want further optimization and distribute
- `clang++ *.cpp -o tesserac -std=c++20 -O3` here -03 flag does some LLVM optimization which parse and generates code faster
- If you are on Intel mac then run this instead `clang++ *.cpp -o tesserac -std=c++20 -O3 -arch arm64 -arch x86_64`
- `strip ./tesserac` removes metadata and makes the compiler size significantly smaller 
- You may sign the build but its useless if you dont have an Apple Developer License (100 dollars 💰)

## Flow
- create a file .ash extension and copy paste one of the code examples given at the end of this file or you can write your own code if you spend some time to learn this 
- then run to compile the code and run `./tesserac file.ash`

## Your first Ash program
```ash
    fn sum(int a, int b) {
        return a + b;
    }

    int result = sum(10, 20);
    print result;
```

# Take a look at the Documentation for the language
=> [Ash Language Guide](./ashGuide.md)

## How the compiler works

1. `lexer.cpp` turns the source into tokens.
2. `main.cpp` follows imports. `parser.cpp` builds the abstract syntax tree using the nodes in `ast.h`.
3. `codeGenerator.cpp` collects function signatures, tracks variable types and stack offsets, checks expressions and emits assembly.
4. Clang assembles and links the program. Check the printed diagnostics when testing runtime errors because the launcher currently returns success even if the generated program fails.

# Features 
### Implementation of Compiler Design
- Lexical Analyzer : This basically converts the raw text into separate tokens/chunks for further processing
- Syntax Analyzer : takes the tokens from Lexical Analyzer and builds a Abstract Syntax Tree following the rules of the programing languages
- Semantic Analyzer : Its like grammar check, it checks if the AST is valid or not
- Code Generator : finally assembly code is generated here
- Symbol Table : it stores all the symbol name and map them to corresponding memory address
- Error Handler : This section is not separate but this is about correct and descriptive error display

## Programing Language: Ash
- Static Typed
- Procedural
- operators : Arithmetic, Relational, Increment & decrement, Logical
- Control Flow : scoped if-else ladder and while loop with break and continue keywords
- Data Types: int , float, string, boolean
- local and global Variables scopes
- Functions, return values and arguments
- print keyword for printing to console


# Future
- add a build tool for multiple files and dependencies
- more OS level interaction features
- get a way to fetch some APIs or make a request


## Syntax
```
int a = 5;
print a

int b = a + 10;
print b;
```


```
fn sum(int a, int b) {
    return a+b;
}

print fn(10, 20);
```

## builtin keywords
- int, float, string  --> to create variable of same data type
- fn -> to create a function
```
fn sum(int a, int b) {
  return a +b;
}
```
- print -> for output on console
- if-else, while and break & continue for proper control flow
- other symbols like brackets, semicolon, comma, period etc.



# For Technical Details and my journey while building this 
please read devLog.md,   [Link](devLog.md)



# Future Versions
- Complex Data structures like arrays and maps
- more complex functional programing support
- better error messages display

## Resources
https://en.wikipedia.org/wiki/Tail_call
https://developer.apple.com/documentation/xcode/writing-arm64-code-for-apple-platforms
https://student.cs.uwaterloo.ca/~cs452/docs/rpi4b/aapcs64.pdf
https://en.wikipedia.org/wiki/Application_binary_interface#C++
https://en.wikipedia.org/wiki/Calling_convention#ARM_(A64)
https://www.codermusings.com/resources/calling-conventions-cheat-sheet/


# AI Use
- used to learn and simplify the articles on developer.apple.com & wikipedia
- used some code snippets here and there in code, mainly for print feature's assembly code and function and stack  management
- more details in devLog.md
- used help to implement the memory management thig of the arrays
- to wirte the Ash languare guid (not all of AI of like 60%)

# Some Example Programs

```
string greeting = "Hello from TesseraC!";
print greeting;

int version = 1;
print "Compiler Version:";
print version;

float pi = 3.14159;
print "Float support active:";
print pi;
```


# While loop (FizzBuzz)
```
int limit = 15;
int i = 1;

print "Starting FizzBuzz:";

while (i < limit + 1) {
    if (i % 15 == 0) {
        print "FizzBuzz";
    } else if (i % 3 == 0) {
        print "Fizz";
    } else if (i % 5 == 0) {
        print "Buzz";
    } else {
        print i;
    }
    i++;
}

```

# Recursion (factorial)

```
fn factorial(int n) {
    if (n == 1 || n == 0) {
        return 1;
    }
    return n * factorial(n - 1);
}

print "Factorial of 6 is:";
print factorial(6);
```


# Array

```
int sequence[5];
sequence[0] = 10;
sequence[1] = 20;
sequence[2] = 30;
sequence[3] = 40;
sequence[4] = 50;

int sum = 0;
int idx = 0;

while (idx < 5) {
    sum = sum + sequence[idx];
    idx++;
}

print "The sum of the array is:";
print sum;
```



# Function
```
fn formatUser(int id, int age, string role) {
    print "User Role:";
    print role;
    
    print "Combined ID and Age Metric:";
    return id + age;
}

int result = formatUser(404, 25, "Administrator");
print result;
```

# User Input

`readInt()`, `readFloat()` and `readString()` take no arguments and return an int, float and string respectively. These names are reserved for builtins.

```
print "Enter your age:";
int age = readInt();
print age;

print "Enter a decimal:";
float number = readFloat();
print number;

print "Enter your name:";
string name = readString();
print name;
```

Input skips leading whitespace. `readString()` reads one word, up to 1023 bytes, leaving any remaining input for the next read. Each string has its own allocation which stays valid until the program exits; repeated string reads therefore grow memory usage.

Numeric input uses C scanf conversion rules, so a numeric prefix is accepted and trailing characters remain for the next read. Failed conversions and end of input print a runtime error and terminate the generated program with status 1. The compiler launcher does not currently forward the generated program's exit status.
