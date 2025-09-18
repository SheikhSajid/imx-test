#include <stdio.h>

void print_name(char * const argv[])
{
    printf("\n---- Running < %s > test ----\n\n", argv[0]);
}

void print_result(char * const argv[])
{
    printf("\n----  Test < %s > ended  ----\n\n", argv[0]);
}