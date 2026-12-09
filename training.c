#define _POSIX_C_SOURCE 200809L

#include <aio.h>
#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>
#include <fcntl.h>

#define SIGNAL_IO (SIGRTMIN + 3)

void gestionnaire(int signum, siginfo_t *info, void *vide)
{
    int saved_errno = errno;
    (void)signum;
    (void)vide;

    if (info != NULL && info->si_code == SI_ASYNCIO)
    {
        struct aiocb *cb = info->si_value.sival_ptr;
        if (cb != NULL && aio_error(cb) != EINPROGRESS)
        {
            ssize_t nb_octets = aio_return(cb);
            if (nb_octets >= 0)
            {
                /* Préférer write() ou un flag/pipe en production */
                fprintf(stdout, "Lecture 1 : %zd octets lus\n", nb_octets);
            }
        }
    }

    errno = saved_errno;
}

void thread(__sigval_t valeur)
{
    struct aiocb *cb;
    ssize_t nb_octets;
    cb = valeur.sival_ptr;
    if (aio_error(cb == EINPROGRESS))
        return;
    nb_octets = aio_return(cb);
    fprintf(stdout, "Lecture 2 : %zd octets lus \n", nb_octets);
}

int main(int argc, char *argv[])
{
    int fd;
    struct aiocb cb[3];
    char buffer[256][3];
    struct sigaction action;
    int nb_octets;

    if (argc != 2)
    {
        fprintf(stderr, "Syntaxe : %s fichier \n", argv[0]);
        exit(1);
    }
    if ((fd = open(argv[1], O_RDONLY)) < 0)
    {
        perror("open");
        exit(1);
    }
    action.sa_sigaction = gestionnaire;
    action.sa_flags = SA_SIGINFO;
    sigemptyset(&action.sa_mask);
    if (sigaction(SIGNAL_IO, &action, NULL) < 0)
    {
        perror("sigaction");
        exit(1);
    }
}