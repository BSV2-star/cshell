#ifdef _WIN32
#include <process.h>
#else
#include <unistd.h>
#include <sys/wait.h>
#endif
#include <stdio.h>
#include <stdlib.h>
#include <ctype.h>
#include <string.h>
#include "cshell.h"
#include "color.h"

Variable vars[] = {
    {"PATH", NULL},
    {"RED", RED},
    {"RESET", RESET},
    {"YELLOW", YELLOW},
    {"BLUE", BLUE},
    {"test", "halo"},
    {"ABC", "12345678901234567890123456789012345678901234567890E"},
    {"?", NULL},
    {"COMMAND", NULL},
    {NULL, NULL},
};

char COMMAND[256];

int tokenizer(char *inp, char *args[]){ // return argc
    int argc = 0;
    char quote = '\0';
    char kw = '\0';
    int b = 0;
    int j = 0;
    int escape = 0;

    int cap = INP_SZ * 4;
    size_t inp_len = strlen(inp);
    while (inp_len + 2 >= (size_t)cap) {
        cap *= 2;
    }

    char *BUF = calloc(cap, sizeof(char));
    char *tmp = calloc(cap, sizeof(char));
    char *line = calloc(cap, sizeof(char)); // salin inp ke buffer dinamis
    if (!tmp || !BUF || !line) {
        free(BUF);
        free(tmp);
        free(line);
        snprintf(COMMAND, sizeof(COMMAND), "cshell");
        return 1;
    }
    strcpy(line, inp);

    for (int i=0; ; i++){ // echo "halo" 
        if (line[i] == '\0'){ // kalo udah sampe ujung input
            if (quote != '\0' || escape){ // tapi backslash/quote ga ditutup
                char inp2[INP_SZ];
                printf("> ");
                if (!fgets(inp2, INP_SZ, stdin)) break;
                inp2[strcspn(inp2, "\r\n")] = '\0';

                // perbesar buffer, tmp dan line 
                while (strlen(line) + strlen(inp2) >= (size_t)cap) {
                    int nw_cap = cap * 2;
                    char *nw_l = realloc(line, (size_t)nw_cap);
                    if (!nw_l) {
                        free(line); free(BUF); free(tmp);
                        return -1;
                    }
                    line = nw_l;

                    char *nw_buf = realloc(BUF, (size_t)nw_cap);
                    if (!nw_buf) {
                        free(line); free(BUF); free(tmp);
                        return -1;
                    }
                    BUF = nw_buf;

                    char *nw_tmp = realloc(tmp, (size_t)nw_cap);
                    if (!nw_tmp) {
                        free(line); free(BUF); free(tmp);
                        return -1;
                    }
                    tmp = nw_tmp;
                    cap = nw_cap;
                }

                if (escape){ // kalo baris sebelumnya diakhiri '\', hapus dan sambung langsung
                    escape = 0;
                    kw = '\0';
                    if (i > 0) i--; // mundur selangkah ke tempat backslash
                    line[i] = '\0';
                } // echo \\0> $ index5
                else { // kutip blom ditutup
                    line[i] = '\n'; 
                    line[i + 1] = '\0';
                }

                strcat(line, inp2); // echo $\0\0 + d = echo $d\0\0 --> tetep diparse karna ada logic nya d
                // solusi: jangan timpa \0, kurangi i sekali saja dan biarkan if (escape) bekerja
                i--;
                continue;
            } else {
                if (j < 1 && kw == '$') {
                    // kalo tmp kosong (yakni diinput hanya $ doang tanpa nama var)
                    BUF[b++] = kw;
                    kw = '\0';
                    BUF[b] = '\0';
                }
                break;
            } 
        }
        else if (quote == '\''){ // ambil apa adanya kalo di quote tunggal
            if (line[i] == '\'')
                quote = '\0';
            else if (b < cap - 1)
                BUF[b++] = line[i];
        }
        else if (escape){
            if (b < cap - 1) BUF[b++] = line[i];
            escape = 0;
        }
        else if (line[i] == '\\'){
            escape = 1;
        }
        else if (kw == '$'){
            // nama var cuman boleh huruf/angka/underscore
            if (isalnum((unsigned char)line[i]) || line[i] == '_') { // return non-zero jika line[i] merupakan representasi tertentu dari karakter alfanumerik
                if (j < cap - 1) tmp[j++] = line[i]; // test\0|
            } else if (j > 0) {
                tmp[j] = '\0';

                for (int k=0; vars[k].key != NULL; k++){
                    if (strcmp(vars[k].key, tmp) == 0){
                        // hitung panjang value variabel
                        size_t vlen = strlen(vars[k].val);

                        while ((size_t)b + vlen + 1 >= (size_t)cap) {
                            cap *= 2; // 4096b*2=8196b (8kb)
                            char *nw_buf = realloc(BUF, (size_t)cap);
                            if (!nw_buf) {
                                free(line); free(BUF); free(tmp);
                                snprintf(COMMAND, sizeof(COMMAND), "cshell");
                                return -1;
                            }
                            BUF = nw_buf;
                        }
                        strcpy(BUF + b, vars[k].val);
                        b += (int)vlen; // tambah b sesuai panjang value variabel
                        break;
                    }
                } 
                j = 0;
                kw = '\0';
                i--; // mundurkan index 1 langkah agar char pembatas (spasi atau ") diproses ulang
            } else { 
                BUF[b++] = '$';
                kw = '\0';
                BUF[b] = '\0';
                i--; // geser pos kursor ke var, lalu bakal dibalikin lagi oleh for i++ dan spasi/kutip ikut masuk
            }
        }
        else if (quote == '"'){  // didalem kutip ganda
            if (line[i] == '"')
                quote = '\0'; // penutup kutip ketemu
            else if (line[i] == '$')
                kw = '$';
            else if (b < cap - 1) 
                BUF[b++] = line[i];
        }
        else {
            if (line[i] == '\'' || line[i] == '"')
                quote = line[i]; 
            else if (line[i] == '$')
                kw = '$';
            else if (isspace((unsigned char)line[i])){  // auto menangani spasi/tab/newline
                //args[argc++] = BUF; // cuman copy pointer!
                if (b > 0) {
                    BUF[b] = '\0';
                    args[argc++] = strdup(BUF); // copy seluruh isi string dan alokasi memori baru
                    b = 0;
                }
                // kalo tmp kosong (yakni diinput hanya $ doang tanpa nama var)
                if (j < 1 && kw == '$') {
                    BUF[b++] = kw;
                    kw = '\0';
                    BUF[b] = '\0';
                }
            } 
            else {
                if (b < cap - 1)
                    BUF[b++] = line[i];
            }
        }
    }

    if (kw == '$') {
        tmp[j] = '\0';

        for (int k = 0; vars[k].key != NULL; k++) {
            if (strcmp(vars[k].key, tmp) == 0) { // echo $test (test=HALO)
                // hitung panjang value variabel
                size_t vlen = strlen(vars[k].val);

                while ((size_t)b + vlen + 1 >= (size_t)cap) {
                    cap *= 2;
                    char *nw_buf = realloc(BUF, (size_t)cap);
                    if (!nw_buf) {
                        free(line); free(BUF); free(tmp);
                        return -1;
                    }

                    BUF = nw_buf;
                }
                strcpy(BUF + b, vars[k].val);
                b += (int)vlen;
                break;
            }
        }
        j = 0;
        kw = '\0';
    }

    // debug
    printf("BUF: %s\n", BUF);
    printf("var: %s\n", tmp);

    if (b > 0) {
        BUF[b] = '\0';
        args[argc++] = strdup(BUF);
    }
    
    free(BUF);
    free(tmp);
    free(line);

    args[argc] = NULL; // tandai sebagai akhir array
    if (args[0] == NULL) {
        snprintf(COMMAND, sizeof(COMMAND), "cshell:");
        return -1;
    }
    return argc;
}


void print_args(char *args[], int argc){
    for (int i=0; i < argc; i++)
        printf("%s,\n", args[i]);
    return;
}

void tolowerz(char* inp){
    
    for (int i=0; inp[i] != '\0'; i++){
        inp[i] = tolower(inp[i]); // kecilkan smua huruf
    }
}

int shell(char *inp, size_t cap){
    // minta input dari stdin dan simpan ke buffer inp
    if (fgets(inp, (int)cap, stdin) == NULL) return 2; // keluar kalo terdeteksi EOF

    if (inp[0] == '\n') return 0;// kalo inp kosong
    inp[strcspn(inp, "\r\n")] = '\0'; // timpa \n dengan NUL (pake strcspn untuk return index dari char spesifik)

    char cmd[128];
    char *args[MAX_ARGS] = {0};
    int argc = tokenizer(inp, args);
    if (argc == -1 || argc < 1) return 0;

    snprintf(cmd, sizeof(cmd), "%s", args[0]); // salin args[0] ke cmd dngan batas size dan auto selpin \0
    #ifdef _WIN32 // karna win case-insensitive jadi tolower kecuali linux
    tolowerz(cmd);
    #endif

    vars[5].val = COMMAND; // isi variabel command name yg dijalankan terakhir
    
    return execute(cmd, args, argc);
}

int execute(char *cmd, char *args[], int argc){
    // ganti ke struct karna ga ribet
    for (int i=0; builtins[i].name != NULL; i++){
        if (strcmp(builtins[i].name, cmd) == 0) { // bandingkan isi string pake strcmp
            int ret = builtins[i].fn(argc, args); // FIXME betulkan error incompatible pointer to integer
            for (int j = 0; j < argc; j++) free(args[j]);
            vars[4].val = (void *)ret;
            return ret;
            // cast ke type func pointer
        }
    }

    #ifdef _WIN32
    char *argw[50] = {0};
    for (int i=0; i < argc; i++){
        argw[i] = tokenizerw(args[i]);
    }
    argw[argc] = NULL;

    errno = 0; // reset errno
    // _P_WAIT parent menunggu sampai child selesai
    intptr_t st = _spawnvp(_P_WAIT, cmd, (const char * const *)argw); // alt exec+fork 

    for (int i=0; i < argc; i++){
        free(argw[i]);
        free(args[i]);
    }

    if (st == -1){
        // kalo _spawnvp gagal
        snprintf(COMMAND, sizeof(COMMAND), "cshell");
        return -1;
    }

    vars[4].val = (void *)st;
    #else
    pid_t pid = fork(); // salinan persis dari proc parent, return pid child kalo brhasil dan 0 di child
    int status;
    if (pid == -1) {
        snprintf(COMMAND, sizeof(COMMAND), "cshell");
        return -1;
    }

    else if (pid == 0){ // proc child brhasil dibuat
        execvp(cmd, args); // ganti isi child dengan program dari cmd (cari diPATH)
        return -1; // execvp return -1 kalo error
    } else {
        if (waitpid(pid, &status, 0) > 0){ // pid_t pid, int *_Nullable wstatus, int options
            // jeda parent smpai child return
            vars[4].val = (void *)status;
            if (WIFEXITED(status) && !WEXITSTATUS(status)) return 0;
            // WIFEXITED: return code program
            // WEXITSTATUS: ambil angka return sebenarnya (rentang 0 sampai 255) dengan menggeser bit pada status
            
            else if (WIFEXITED(status) && WEXITSTATUS(status)) { // status exit gagal (selain 0)
                if (WEXITSTATUS(status) == 127) { // execvp gagal
                    snprintf(COMMAND, sizeof(COMMAND), "cshell");
                    return -1;
                }
                else { // program return non-nol exit code
                    return 1;
                }
            }
            else { // program tidak diberhntikan dengan normal
                printf("%sprogram stopped incorrectly%s", RED, RESET);
                return 1;
            }
        }
    }
    #endif

    return 0;
}


// helper untuk membungkus argumen yang punya spasi dengan tanda kutip ganda (WINDOWS)
char *tokenizerw(const char *arg) {
    // kalo gaada spasi atau tab, kembalikan salinan biasa
    if (strchr(arg, ' ') == NULL && strchr(arg, '\t') == NULL) { // strchr untuk return pointer ke posisi char
        return strdup(arg);
    }

    size_t len = strlen(arg);
    char *quoted = malloc(len + 3); // +2 buat tanda kutip awal & akhir, +1 buat '\0'
    if (!quoted) return NULL;

    sprintf(quoted, "\"%s\"", arg);
    return quoted;
}
