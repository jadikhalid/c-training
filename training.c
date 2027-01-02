#define _GNU_SOURCE

#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <termios.h>
#include <unistd.h>

#include <arpa/inet.h>
#include <netinet/in.h>
#include <sys/select.h>
#include <sys/socket.h>
#include <sys/types.h>

static volatile sig_atomic_t stop_requested = 0;

static void gestionnaire(int sig)
{
    (void)sig;
    stop_requested = 1;
}

static int write_all(int fd, const char *buf, size_t len)
{
    size_t total = 0;
    while (total < len)
    {
        ssize_t n = write(fd, buf + total, len - total);
        if (n < 0)
        {
            if (errno == EINTR)
                continue;
            return -1;
        }
        total += (size_t)n;
    }
    return 0;
}

static void copie_entrees_sorties(int fd_maitre, int sock)
{
    int max_fd = (sock > fd_maitre) ? sock : fd_maitre;
    fd_set set;
    char buffer[4096];

    while (!stop_requested)
    {
        FD_ZERO(&set);
        FD_SET(sock, &set);
        FD_SET(fd_maitre, &set);

        int ready = select(max_fd + 1, &set, NULL, NULL, NULL);
        if (ready < 0)
        {
            if (errno == EINTR)
                continue;
            break;
        }

        if (FD_ISSET(sock, &set))
        {
            ssize_t nb_lus = read(sock, buffer, sizeof(buffer));
            if (nb_lus <= 0)
            {
                if (nb_lus < 0 && errno == EINTR)
                    continue;
                break;
            }
            if (write_all(fd_maitre, buffer, (size_t)nb_lus) < 0)
                break;
        }

        if (FD_ISSET(fd_maitre, &set))
        {
            ssize_t nb_lus = read(fd_maitre, buffer, sizeof(buffer));
            if (nb_lus <= 0)
            {
                if (nb_lus < 0 && errno == EINTR)
                    continue;
                break;
            }
            if (write_all(sock, buffer, (size_t)nb_lus) < 0)
                break;
        }
    }
}

static void traite_connexion(int sock)
{
    int fd_maitre;
    int fd_esclave;
    struct termios termios_cfg;
    char *args[] = {"/bin/sh", NULL};
    char *nom_esclave;
    pid_t pid;

    fd_maitre = getpt();
    if (fd_maitre < 0)
    {
        perror("getpt");
        _exit(1);
    }

    if (grantpt(fd_maitre) < 0 || unlockpt(fd_maitre) < 0)
    {
        perror("grantpt/unlockpt");
        close(fd_maitre);
        _exit(1);
    }

    nom_esclave = ptsname(fd_maitre);
    if (nom_esclave == NULL)
    {
        perror("ptsname");
        close(fd_maitre);
        _exit(1);
    }

    pid = fork();
    if (pid < 0)
    {
        perror("fork");
        close(fd_maitre);
        _exit(1);
    }

    if (pid == 0)
    {
        close(sock);
        close(fd_maitre);

        if (setsid() < 0)
        {
            perror("setsid");
            _exit(1);
        }

        fd_esclave = open(nom_esclave, O_RDWR);
        if (fd_esclave < 0)
        {
            perror("open pts");
            _exit(1);
        }

        if (tcgetattr(fd_esclave, &termios_cfg) == 0)
        {
            cfmakeraw(&termios_cfg);
            tcsetattr(fd_esclave, TCSANOW, &termios_cfg);
        }

        dup2(fd_esclave, STDIN_FILENO);
        dup2(fd_esclave, STDOUT_FILENO);
        dup2(fd_esclave, STDERR_FILENO);
        if (fd_esclave > STDERR_FILENO)
            close(fd_esclave);

        execv(args[0], args);
        perror("execv");
        _exit(1);
    }

    copie_entrees_sorties(fd_maitre, sock);
    close(fd_maitre);
    close(sock);
    _exit(0);
}

int main(void)
{
    int sock;
    int sock_client;
    struct sockaddr_in adresse;
    socklen_t longueur;
    int opt = 1;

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

    setsockopt(sock, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));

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

    printf("Mon adresse : IP = %s, Port = %u\n",
           inet_ntoa(adresse.sin_addr),
           ntohs(adresse.sin_port));

    if (listen(sock, 5) < 0)
    {
        perror("listen");
        close(sock);
        return 1;
    }

    while (!stop_requested)
    {
        struct sockaddr_in addr_client;
        longueur = sizeof(addr_client);
        sock_client = accept(sock, (struct sockaddr *)&addr_client, &longueur);
        if (sock_client < 0)
        {
            if (errno == EINTR)
                continue;
            perror("accept");
            continue;
        }

        pid_t pid = fork();
        if (pid < 0)
        {
            perror("fork");
            close(sock_client);
            continue;
        }

        if (pid == 0)
        {
            close(sock);
            traite_connexion(sock_client);
        }

        close(sock_client);
    }

    close(sock);
    return 0;
}