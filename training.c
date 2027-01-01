#define _POSIX_C_SOURCE 200809L

#include <arpa/inet.h>
#include <netdb.h>
#include <netinet/in.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

#define TAILLE_BUF 4096

static volatile sig_atomic_t arret_demande = 0;

void gestionnaire(int numero)
{
    (void)numero;
    arret_demande = 1;
}

void traite_connexion(int fd)
{
    char chaine[TAILLE_BUF];
    char *fin;
    FILE *fp;

    fp = fdopen(fd, "r+");
    if (fp == NULL)
    {
        perror("fdopen");
        close(fd);
        exit(1);
    }

    if (!isatty(fd))
    {
        const char *msg = "Vous n'etes pas connecte sur un terminal !\n";
        (void)write(fd, msg, strlen(msg));
    }

    if (dup2(fd, STDIN_FILENO) < 0 ||
        dup2(fd, STDOUT_FILENO) < 0 ||
        dup2(fd, STDERR_FILENO) < 0)
    {
        perror("dup2");
        fclose(fp);
        exit(1);
    }

    while (fgets(chaine, sizeof(chaine), fp) != NULL)
    {
        fin = strpbrk(chaine, "\n\r");
        if (fin != NULL)
            *fin = '\0';

        if (strcasecmp(chaine, "fin") == 0)
            break;

        if (system(chaine) == -1)
            perror("system");
    }

    fclose(fp);
    exit(0);
}

int main(void)
{
    int sock;
    int sock_2;
    struct sockaddr_in adresse;
    socklen_t longueur;
    struct sigaction sa;

    memset(&sa, 0, sizeof(sa));
    sa.sa_handler = gestionnaire;
    sigemptyset(&sa.sa_mask);
    if (sigaction(SIGINT, &sa, NULL) < 0)
    {
        perror("sigaction");
        return 1;
    }

    signal(SIGCHLD, SIG_IGN);

    sock = socket(AF_INET, SOCK_STREAM, 0);
    if (sock < 0)
    {
        perror("socket");
        return 1;
    }

    memset(&adresse, 0, sizeof(adresse));
    adresse.sin_family = AF_INET;
    adresse.sin_addr.s_addr = htonl(INADDR_ANY);
    adresse.sin_port = 0;

    if (bind(sock, (struct sockaddr *)&adresse, sizeof(adresse)) < 0)
    {
        perror("bind");
        close(sock);
        return 1;
    }

    longueur = sizeof(adresse);
    if (getsockname(sock, (struct sockaddr *)&adresse, &longueur) < 0)
    {
        perror("getsockname");
        close(sock);
        return 1;
    }

    fprintf(stdout, "Mon adresse : IP = %s, Port = %u\n",
            inet_ntoa(adresse.sin_addr), ntohs(adresse.sin_port));
    fflush(stdout);

    if (listen(sock, 5) < 0)
    {
        perror("listen");
        close(sock);
        return 1;
    }

    while (!arret_demande)
    {
        pid_t pid;

        longueur = sizeof(adresse);
        sock_2 = accept(sock, (struct sockaddr *)&adresse, &longueur);
        if (sock_2 < 0)
            continue;

        pid = fork();
        if (pid < 0)
        {
            perror("fork");
            close(sock_2);
            continue;
        }
        if (pid == 0)
        {
            close(sock);
            traite_connexion(sock_2);
        }
        close(sock_2);
    }

    close(sock);
    return 0;
}