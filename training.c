#define _DEFAULT_SOURCE

#include <arpa/inet.h>
#include <errno.h>
#include <netdb.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

#define LG_BUFFER 1024

static int lecture_arguments(int argc, char *argv[],
                             struct sockaddr_in *adresse,
                             const char *protocole)
{
    const char *liste_options = "a:p:h";
    int option;
    const char *hote = "localhost";
    const char *port = "2000";

    if (adresse == NULL || protocole == NULL)
    {
        return -1;
    }

    while ((option = getopt(argc, argv, liste_options)) != -1)
    {
        switch (option)
        {
        case 'a':
            hote = optarg;
            break;
        case 'p':
            port = optarg;
            break;
        case 'h':
        default:
            fprintf(stderr, "Syntaxe : %s [-a adresse] [-p port]\n", argv[0]);
            return -1;
        }
    }

    memset(adresse, 0, sizeof(*adresse));
    adresse->sin_family = AF_INET;

    if (inet_aton(hote, &adresse->sin_addr) == 0)
    {
        struct hostent *host = gethostbyname(hote);
        if (host == NULL || host->h_addr_list[0] == NULL)
        {
            fprintf(stderr, "Hote %s inconnu\n", hote);
            return -1;
        }
        memcpy(&adresse->sin_addr, host->h_addr_list[0], sizeof(adresse->sin_addr));
    }

    char *end = NULL;
    errno = 0;
    long numero = strtol(port, &end, 10);
    if (errno == 0 && end != port && *end == '\0' && numero > 0 && numero <= 65535)
    {
        adresse->sin_port = htons((uint16_t)numero);
        return 0;
    }

    struct servent *serv = getservbyname(port, protocole);
    if (serv == NULL)
    {
        fprintf(stderr, "Service %s inconnu\n", port);
        return -1;
    }
    adresse->sin_port = (in_port_t)serv->s_port;
    return 0;
}

int main(int argc, char *argv[])
{
    int sock;
    struct sockaddr_in adresse;
    char buffer[LG_BUFFER];
    ssize_t nb_lus;

    if (lecture_arguments(argc, argv, &adresse, "tcp") < 0)
    {
        return EXIT_FAILURE;
    }

    sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0)
    {
        perror("socket");
        return EXIT_FAILURE;
    }

    if (connect(sock, (struct sockaddr *)&adresse, sizeof(adresse)) < 0)
    {
        perror("connect");
        close(sock);
        return EXIT_FAILURE;
    }

    setvbuf(stdout, NULL, _IONBF, 0);

    while ((nb_lus = read(sock, buffer, sizeof(buffer))) > 0)
    {
        size_t total = 0;
        while (total < (size_t)nb_lus)
        {
            ssize_t n = write(STDOUT_FILENO, buffer + total, (size_t)nb_lus - total);
            if (n < 0)
            {
                perror("write");
                close(sock);
                return EXIT_FAILURE;
            }
            total += (size_t)n;
        }
    }

    if (nb_lus < 0)
    {
        perror("read");
        close(sock);
        return EXIT_FAILURE;
    }

    close(sock);
    return EXIT_SUCCESS;
}