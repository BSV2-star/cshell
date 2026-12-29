#include <sys/stat.h>
#include <dirent.h> 
#include <unistd.h> // chdir di declare disini
#include <stdio.h>
#ifndef _WIN32
#include <stdlib.h> // getenv di linux dideclare disini
#endif
#include <string.h>
#include "color.h"
#include "cshell.h"
#ifdef _WIN32
#include <windows.h>
#endif

const Builtin builtins[] = {
    {"cd", cd},
    {"exit", exitz},
    {"echo", echo},
    {"lsdir", lsdir},
    {NULL, NULL},
};

int exitz(int argc, char **args){
    return 2;
}

int cd(int argc, char **args){ // array of string berisi banyak elm string
    char *home = getenv("HOME");
    if (home == NULL && argc < 2) {
        printf("%svariable HOME not set%s", YELLOW, RESET);
        return 1;
    } else if (argc < 2) {
        chdir(home);
        return 0;
    }
    
    if (chdir(args[1]) == 0){ // ganti cwd
        return 0;
    } else {
        snprintf(COMMAND, sizeof(COMMAND), "%s: %s ", args[0], args[1]); // simpan teks ke variabel pakai format specifier
        return -1;
    }
}

int echo(int argc, char **args){
    for (int i=1; i < argc; i++){
        if (args[i] == NULL)  break;
        

        printf("%s", args[i]);
        // tambahkan spasi jika bukan argumen terakhir
        if (args[i + 1] != NULL)
            printf(" ");
    }

    printf("\n");
    return 0;
}


int lsdir(int argc, char **args){
    struct dirent *entry; // dir entri berisi d_name filname dan d_ino (nomor inode)
    struct stat inf;
    DIR *dir;
    if (argc < 2) dir = opendir(".");
    else dir = opendir(args[1]);

    if (dir == NULL) {
        snprintf(COMMAND, sizeof(COMMAND), "%s: %s", args[0], args[1]);
        return -1;
    }
    
    while ((entry = readdir(dir)) != NULL){
        stat(entry->d_name, &inf); // ambil info metadata entry

        if (S_ISDIR(inf.st_mode)){ // field tipe file dan permission st_mode
            #ifdef _WIN32 
                if (GetFileAttributesA(entry->d_name) == FILE_ATTRIBUTE_HIDDEN) // kalo dir hidden
                    printf("%s[DIR] %s%s\n", GREY, entry->d_name, RESET);
            #else // LINUX
                if (!strcmp(entry->d_name, ".") || !strcmp(entry->d_name, "..")) // filter direktori yg berawalan . (dilinux=hidden)
                    printf("%s[DIR] %s%s\n", GREY, entry->d_name, RESET); 
            #endif
            else if (!strcmp(entry->d_name, ".") || !strcmp(entry->d_name, "..")) printf("%s[DIR] %s%s\n", YELLOW, entry->d_name, RESET);
        } else {
            #ifdef _WIN32
                if (GetFileAttributesA(entry->d_name) == FILE_ATTRIBUTE_HIDDEN) // kalo FILE hidden
                    printf("%s[FILE] %s%s\n", GREY, entry->d_name, RESET);
            #else // LINUX
                if (!strcmp(entry->d_name, ".") || !strcmp(entry->d_name, "..")) 
                    printf("%s[FILE] %s%s\n", GREY, entry->d_name, RESET);
            #endif
            else printf("%s[FILE] %s%s\n", CYAN, entry->d_name, RESET); // pakai -> kalo object adalah pointer
        }
    }

    closedir(dir); // jangan lupa!!
    return 0;
}   