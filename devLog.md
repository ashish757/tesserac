# TesseraC
- my attempt on compiler design

# Devlog 1, 12 oct
- created a C++ executable project in Clion and setup basic project
- a very simple lex analyzer for numbers and end of file detection

# Devlog 2, 14 oct
-  i have create a AST for arithmatic expression 
- so basically the operator is root node and it has two child node on which the operator is to be applied
- for example "5 + 10 - 3"
            -
         /    \
        +     3 
      /   \
    10    5
- its called postorder traversal, same technique is used with stack or queue as well i dont remember which one
- some registry shit is going on in assembly, i dont understand is completely, there is access to two register stack, which is used to execute all the arithmatic operations


# devlog  3, 14 oct
### refactored into three parts
- lexer
- parser
- code generation
### so the pipeline so far
- lexer now analyses a lot more, it looks for
- arithmatic operators (+, - for now)
- parser can now recognize the variable declaration by var keyword and and = sign
- code generator module outputs raw assembly for arm, accessing stack (sp) and registers
- it uses a table to mapoo variable names to permenent memeory slots (x29)

### now you can do like this
- var myVar = 34+23-3;
the expression will be evaluated and stored into the myVar varibale

> whats next, well right now i can only execute only one line, will make it multiline and also the varibales are just beign stored for now and cant be accessed as wished



# devlog 4, 16 oct
- well as promised in last devlog now compiler executes multiple lines, very easy implementation (😭) jsut added a bunch of loops (you believe that).
- well the actual implementation incldued some messing with register and assembly 
- now you can also use a print keyword to print anything (just numbers for now, but everything because text is just bunch of numbers).


# devlog 5, 16 oct
- i think i am  a bit locked in today, 2nd dev log already
- so if else implemented, 
- scopes implemented (basically detected opening and closing curly brackets after if and else keyword)
- the actual scope detections of local or global is my next target
- while loop works now but run only once why? well beacuse i am a fool, i have not implemented the relational operator like > and <, only the equality, it looks like somthign this
```
var counter = 3;
while counter == 3 {
    print counter;
    counter = counter - 1;
}
```
- also the variables created inside a scope exists even in global scope i need to fix this because right now i have a big table which hold all the vars i need to find what is the standard complier way to create local and global scopes
- and i forget one thing the file support for source code, earlier i used to write the source code as string in the main.cpp file directly
- but now the compiler opens the source code file and reads it and give the output just like any other programing language (Hold  your breath Rust, ash is coming, {ash i name of my language})


# devlog 6, 17 oct
Well well well, i have a crazy feature done
- ## SCOPESS
- here goes nothing
```
var a = 10;
{
    print a;
}

print a;
```

> 10

> 10

- updating the var in a scope
```
var a = 10;
{
    a = 20;
    print a;
}

print a;
```

> 20

> 20

- creating a shadow var in local scope
```
var a = 10;
{
    var a = 20;
    print a;
}

print a;
```

> 20

> 10

- And this one throws error
```
{
    var a = 1;

}

print a;
```
>ashish@Mac tesserac % ./tesserac program.ash

>Compilation Error: Undefined Variable


- So how the hell it works?
- so when ever a local var is created with a same identifier as a global one, what we do is we push back a new unorderd map in the table, which is bascially a stack (vector)
- and then we iterate that vector in reverse order so that the newest created comes first
- so technically both the global and local vars exists but the local one is guaranteed to be present after the global one and hence in reverser iteration we find it and return
- and as soon as the block ends we just remove that whole unordered map from the stack clearing out the memary



# Devlog 7, 18 oct

### A lot happened
- functions, data types, arguments, return values, null, string, int, float


- since last time i am so down to write a dev log, i have taken another step towards the control flows and data
- i mean data is all there is , everything in a language revolves around it

## Functions
so this has a lot of technical details
- the syntax
```
fire funName(a, b) {
    return a + b;
}
```
### some bullshit
- fire is used to create the function, why fire? when i started my aim was just a basic compiler and i named is TesseraC, is has that 'C' in last which indicated the c lang family of compilers
- and later i just sort of made a mini programign language, i named the language ASH (after my name Ashish)
- and fire and ash are related so, and also i am thinking of wood to be keyword for maybe creating classes or a dictionary like data type called log
- basically wood, fire and ash themed, idk why but its gonna happen, its my language i can do anything

#### Technicalities
- so in theory implementing function required two things
    - a local scoped stack to manage the local scope of function and clear it when function returns
    - a direction to where the control of execution is supposed to go and where it has to come back to after execution

`stp x29, x30, [sp, #-16]!`
- this is assembly code for arm65, its is called prologue (i dont  know why)
- `stp x29, x30` - this saves the registers data into the memory, x29 and x30 are the two being saved
- [sp, #-16]! -> this basically calculates the memory address and updates the stack pointer

After this as the current state of program is saved and we can safely run the function ans when the function is completed we load this state back into stack and registors

`ldp x29, x30, [sp], 16)`
- now this is referred as the epilogue (now i understand why they are called what they aree called)
- ldp x29 x30 loads the both old data back from stack into the registers
- and sp 16 handles memory address calculation and points to the previous location for continuing executing after function call

# devlog 7 continued - 19 oct
## Data Type
- i also implemented support for data types, null, string, float, int
- not in full action right now, as currently its neither stoically typed not dynamic, i dont knwo what it is i need to read about it.
- if you test i know it will feel like dynamic typed but believe me its not even that, anyways my final goal is to make is static typed anyways

### Technicalities
- in here i basically has zero idea of how to do it
- the float thing was done by i dont know some different hardware level thing by assembly
- but i understood the string and null, string just uses a 64 bit pointer and stores the data into .dat section instead of stack


- In case you are interested, the major problems i faced are the apple hardware bugs for implementing float and ignorance in string department




# Devlog 8 - 30 Oct
took a long break i guess since last coding, i was attending a week long cybersecurity workshop

anyways i am back and i completed some thigs and also implemented the static typing thing


- ### break and continue
- simple just check that these keywords are within the a while loop only
- and then put up labels accordingly `.L_while_start.` , `.L_while_end_`

- ### else if ladder
- i added the support for else if ladder, that is now you can chain the `if else-if else-if else` 
- it was easier to do then it sounds, i was initially confused on how to even start implementing this, i toook some ai help and got to know that a little improvement in my existing logic will support it


- ### Static type and schemantic check -  this is most interesting one
- so earlier i used a `var` keyword to declare and initialize the variables, but it is childish, like a dynamically typed language in 2026, ???
- to change i first defined datatypes and then keyword like `int` `float` `string` 
- then did schemantic checking to ensure a int has only int value if not then throw a error.
- schema checking was the most difficulty part i could not recall everything about it i had to hit the textbook and AI.

## Note
- i saw i hackatime has like tracked a differnet project time into this project time, 
- ran a agent on a different project and then i started working on this while agenet was actively coding in the backend, the agent was working on  a personal project the repo is private to hackatime could not detect it
- as a result i now see about 3hrs of ai code on this project and also typescript in languages, but i never had a typescript file in this project
- just wanted to mention the bug, i dont know if there is some official portal to report this bug, i will look into


# Devlog 9,  1 November
- last night i implemented a data structure for sequential memory access
- it has three major componenets `declaration node`, `assignment node`, `access node`
- it took some basic pointer arithmatic and a new token for `[` and `]`
- as of now this array like structure supports int, strign and float
-  array like because my aim is to transform this into full fledged array implemenetation but right now its nowhere near that like it lacks advnaced builtin memeber function, there is no builtin library supprort ro creatino of custom libraary in this language
- also a struct support is needed to proceed further to implement something like OOPs
- fixed some minor code quality issues and inconsistent variable names

### Whats ahead
- better error reporting, i was gettin an expected '=' error and i could not locate the issue in my compiler code myself so how would a user recognise it 
- some code quality improvement and make it more modular
- built in and custom library support and also support for multiple code files and import export things



# Devlog 10, 6 November
- worked on improving the error messages
- now the error messages include the line and column of error along with the actual source code reference 

- currently its bit unoptimized as upon error i am sercing the code base to find the source but i may cause error if there are two very similar lines of code and its also a bad approach for large codebases
- i will look and read and improve this into version 2, but for now this brutforce is just fine to proceed and geta base redy for the compiler

### after some deep thinking in solitude about the future, here my next steps
## Procedural Programing
- right now the function calls are just an illusion they dont have proper system level solid design, like i am targeting arm64, and as of now nested function calls are a dream because of oversimplification that i did earlier 
- so i will implementing something called `ARM64 Calling Convention`, it will standardize which registors wil be used and how will context be pushed and poped for each function for that proper stack hell.

## some complex datatype 
- like `Dictonary in python` or `Struct on CPP` or `Objects in JavaScript`.


# Devlog 11, 7 November
- just heard the news of pixl.hackclub.com is ending way early from planned date
- so i will be wrapping it up soon

### well i wanted to test some edge cases before sumiting for review
- and guess what everythign breaks, 
- i fixed the print statement just now, the problem was that i wrote the code for ARM64 in general but apple moved from general arm64 to somehtign of its own which is a bit different from arm64
- also the functions are breaking i will fix that as well and do some more testing
- wrote a readme, not complete yet

> hopefully next time you hear form me i will be redy to ship this project, this ending of pixel just saddens me


# Devlog 12, 7 November
## Found Bugs while Testing and fixed them
- Fixed some bugs relted to parsing, basically in one place i was incrementing the char itself rather then the index which tracks the char
- added the missing condition of logical operator in Lexical Analyzer
- there was problem with using the parenthesis around condition in while and if statements, fixed that by parsing accordingly
- Improved the Error Reporting, replaced all the older error with new improved ones

# Devlog 13, 19 December
## here we go again, because Nothign Ever Happens
- implemeted user inputs
- and extended the continue and break keyword to work with more and nested loops


# Devlog 14, 20 December
- implemented the inequality and inclusive comparisons, basically added support for `!=`, `<=` and
- got into a bug that was jsut considering the `a <= b` as somewaht `a < =b` and it F ate my time and then had to take some AI whelp for this shit

## Big thinngy, 20 december
- added typed function repturn like what do you even call this static typed functions (:|)
- it was challenging honestly i wasnt even sure how to implement this, tbh got like 50% of this feture code form AI and other forums.
- but at the end it boiled down to simple flow and the Hell hole of Assemly
- and for Record the unmarked functions return int by defauault, i will change this in future enough madness on this for today

# Devlog 15, 21 december
- so i made like idk more errors then features last time it been eternity of a break, here i fixed them
- more support for float and flaot based arithamtics
- - i used determineDataType() to get the data type and extended it further to set things up for the float like `{"==", "eq"}, {"!=", "ne"}, {"<", "mi"}, {"<=", "ls"}, {">", "gt"}, {">=", "ge"}`

# Devlog 16, 23 December
- just studied about frames and pages i my OS class and implemented some of that here 
- this was the most difficult part of the project since start, the code, the logic and the design every thing was like studying some king of histry of some high iq people who designed these flows and systems
- handled memory management and acces, memory address and offesets and what not, the array is more complex then it seems 
- and i think not just arrays even the strings are way more complex then they seem, imagine claculating memoryo offesets and handling everythign safely then at that low level frames, addresses and offsets

## Bottom line:
- array are kind of way more advanced now, they behave like real, you can create a array of size 100, (it not being filled with garbage values yet also a dynamic array is requried which i think can be implemented with the static araay it self later as a package)
- yes i was thinking to implement this import export system, like a program can have depenecines and a users should be able to cresate soem dependencies and import them.
- there might be need for some build tools then i assume 
- and the bigges hurlders after that is going to be like makeing it  "oficial" you know like how do i interact with the OS like C++ or any other proper langues get to 

#Devlog 17, 23 December
- you now may import another .ash file code into another .ash file and resuse the function and variables deifned in imported files
- there is also a nice circular dependecy detection implemented, i was taught this thing by those web frameorks espicially the DI ones
- also made sure that if onces a file is laoded and its beign importerd soemwhere again down the chain , it wont be loaded again and assume the first impor as soruce of truth, it might have soem downsides but for now doing this kept the implementation simple i will see if its anti-industry and improvise later
- and all of that is managed by out good old friend the fucking ASTs.
- i wil be writing some readme now a lot of work this time