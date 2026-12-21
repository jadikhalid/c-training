#include <stdio.h>
#include <stdlib.h>
#include <arpa/inet.h>
#include <netinet/in.h>

int main(int argc, char *argv[])
{
    struct in6_addr adresse_6;
    struct in_addr adressse_4;
    int i;
    char buffer[256];
    for (i = 1; i < argc; i++)
    {
        fprintf(stdout, "inet_pton (%s)", argv[i]);
        if (inet_pton(AF_INET6, argv[i], &adresse_6) != 0)
        {
            fprintf(stdout, "IPV6 : ");
            inet_ntop(AF_INET6, &adresse_6, buffer, 256);
            fprintf(stdout, "inet_ntop = %s \n", buffer);
            continue;
        }
        if (inet_pton(AF_INET, argv[i], &adressse_4) != 0)
        {
            fprintf(stdout, "IPv4 : ");
            inet_ntop(AF_INET, &adressse_4, buffer, 256);
            fprintf(stdout, "inet_ntop = %s \n", buffer);
            continue;
        }
        return 0;
    }
}