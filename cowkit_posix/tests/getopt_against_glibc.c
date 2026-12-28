/*
 * CowKit posix programs -- getopt_compat.c against glibc's getopt, on Linux.
 * Written from scratch for Harvard CS50's course programs with MSVC (CowKit 0.39.07), requested by Forrest Cowcat.
 * Copyright (c) 2026 Forrest Cowcat. MIT License (see CowKit LICENSE).
 */
/* gcc -Dgetopt=ck_getopt -Doptarg=ck_optarg -Doptind=ck_optind -Dopterr=ck_opterr -Doptopt=ck_optopt \
       -I../programs/include -c ../programs/src/getopt_compat.c -o ck.o && gcc getopt_against_glibc.c ck.o && ./a.out */
#include <stdio.h>
#include <stdlib.h>
#include <getopt.h>
extern char *ck_optarg;
extern int ck_optind, ck_opterr, ck_optopt;
int ck_getopt(int argc, char *const argv[], const char *optstring);
int main(void)
{
    static char *words[] = {"-a", "-b", "-n", "-n5", "-abn", "-abn7", "-x", "-ax", "-", "--", "word", "-:", "", "-xa"};
    static const char *strings[][2] = {{"+abn:", "abn:"}, {"+:abn:", ":abn:"}, {"+", ""}, {"+a:b:n", "a:b:n"}};
    long calls = 0;
    int round, i;
    srand(28);
    opterr = ck_opterr = 0;
    for (round = 0; round < 300000; ++round) {
        char *argv[8];
        const int argc = 1 + rand() % 6, s = rand() % 4;
        argv[0] = "test";
        for (i = 1; i < argc; ++i) argv[i] = words[rand() % 14];
        argv[argc] = NULL;
        optind = 0;
        ck_optind = 0;
        for (;;) {
            const int a = getopt(argc, argv, strings[s][0]), b = ck_getopt(argc, argv, strings[s][1]);
            ++calls;
            if (a != b || optind != ck_optind || (a != -1 && optarg != ck_optarg) || ((a == '?' || a == ':') && optopt != ck_optopt)) {
                printf("FAIL \"%s\": glibc %d optind %d, CowKit %d optind %d:", strings[s][1], a, optind, b, ck_optind);
                for (i = 1; i < argc; ++i) printf(" [%s]", argv[i]);
                printf("\n");
                return 1;
            }
            if (a == -1) break;
        }
    }
    printf("PASS %ld calls\n", calls);
    return 0;
}
