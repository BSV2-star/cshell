#ifndef CSHELL_H
#define CSHELL_H
#define INP_SZ 1024
#define MAX_ARGS 64

typedef int (*func)(int argc, char **args); // alias untuk type yg sudah ada

typedef struct { 
    const char *name;
    func fn;
} Builtin;

typedef struct {
    char *key;
    void *val;
} Variable;

int cd(int argc, char **args);
int exitz(int argc, char **args);
int echo(int argc, char **args);
int lsdir(int argc, char **args);

void print_args(char *args[], int argc);
int execute(char *cmd, char *args[], int argc);
char *tokenizerw(const char *arg);
int tokenizer(char *inp, char *args[]);
void tolowerz(char *inp);

extern const Builtin builtins[];
extern Variable vars[];
extern char COMMAND[256];

int shell(char *inp, size_t cap);

#endif