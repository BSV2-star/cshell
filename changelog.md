# CHANGELOG CSHELL 66

changelog of cshell build 66(2026/12/28)

## features <!--list non beraturan-->
features I’ve finished (though they aren’t perfect yet and still have plenty of bugs. like, a whole lot of them) in
this build
1. simple prompt
2. color (Bold and Regular and Light)
3. a few builtin commands (cd, exit, echo, lsdir)
4. execute external binary (via PATH or cwd, compatible in Linux and Windows)
5. quote, space and escape parsing (ofc custom tokenizer)
6. PS2 prompt when escape or quote sintax not completed
7. variable expansion (not parsed in single-quote)

## commands
All built-in command declared in `command.c` and defined in the `cshell.h` header file and command pointer defined within the `builtin[]` array typeof `Builtin` struct.
1. cd: change working directory, if no argument was specified change to HOME environment variable
2. exit: return value 2 (exit the shell)
3. lsdir: list contents of directories with color (dir=yellow file=cyan hidden=grey)
4. echo: print text by adding a space at the end of each word

## bugs
Bugs I encountered during testing on Linux and Windows are grouped in sequential order. Some of there are parsing bug, builtin command bug and read to illegal address.

**Windows**:
- variable not parsed while in PS2 prompt
- crash without message after running `echo $BLUE` or `echo $BLUE <anytext>`. REASON:
Read to a NULL pointer/memory, 
- extra space in start of text if printing color variable
- when moving cursor using the arrow keys right, it brings up the previous input instead
- lsdir command output "n " (cwd dir) when the argument point to actual hidden file
- hidden directory is not colored grey 
- variable $test only normal when the first time echo, after it is just print noting. other variable NORMAL!
- bug on lsdir: directory `.` and `..` failed to filtered
**Linux**:
sejauh ini, belom ada bug yg ditemukan

## fixed bugs
Bugs that have been fixed in this build (some are not included in the bugs list)
- `echo \` then PS2 Prompt `> $` parsed it as a variable instead of just print \$. SOLUTION:
Add logic that checks whether `tmp` is not empty and variable flag is contain `'$'` (covering three conditions: quotation marks, the end of the input, and within spaces). then, add the content to the buffer `*BUF` and increment offset `i` by one. append it to buffer (*BUF)
- `echo $\$` only print \$ instead of \$\$ like in bash. SOLUTION:
- `echo $?` printing '?' instead printing the value (`$?` contain return code of command, and it's must number not char, maybe invalid cast from ```(void *)```c to integer). SOLUTION:
The cause is not an invalid cast, but rather code that involves variable names containing symbols. Remove that logic so that behavior conforms to POSIX standards.
- variable name with `$` is not checked as a variable because of any non-alfanumeric character is rejected. SOLUTION:
don't make reject logic, just allow use of symbol as a variable