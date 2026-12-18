#include <errno.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>

int main(int argc, char *argv[])
{
    unsigned short int s_i;
    unsigned char *ch;
    size_t i;

    if (argc != 2)
    {
        fprintf(stderr, "Syntaxe = %s entier\n", argv[0]);
        return 1;
    }

    errno = 0;
    char *end = NULL;
    unsigned long val = strtoul(argv[1], &end, 0);
    if (errno != 0 || end == argv[1] || *end != '\0' || val > USHRT_MAX)
    {
        fprintf(stderr, "Valeur invalide : %s\n", argv[1]);
        return 1;
    }

    s_i = (unsigned short int)val;
    ch = (unsigned char *)&s_i;

    fprintf(stdout, "%04x représenté ainsi ", s_i);
    for (i = 0; i < sizeof(s_i); i++)
        fprintf(stdout, "%02x ", ch[i]);
    fprintf(stdout, "\n");
    return 0;
}