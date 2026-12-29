#include <stdlib.h>
#include <stdio.h>
#include <errno.h>
#include <string.h>
#include "color.h"
#include "cshell.h"

int main(void){
    char *inp = calloc(INP_SZ, sizeof(char));
    if (!inp) {
        perror("cshell: input alloc");
        return 1;
    }

    while (1){
        printf("%s$ %s", BLUEB, RESET); // prompt
        int sh = shell(inp, INP_SZ);
        switch (sh) {
            case 0: break;
            case 2: free(inp); return 0;
            case -1: fprintf(stderr, "%s: %s\n", COMMAND, strerror(errno)); break; // pakai fprintf untuk mengatur keluarnya teks
            default: break;
            // 0=OK
            // -1=error saat execute, tokenizer, 
            // 2=exit shell
        }
    }
}