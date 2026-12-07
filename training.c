#define _GNU_SOURCE

#include <fcntl.h>
#include <signal.h>
#include <stdio.h>
#include <unistd.h>

void gestionnaire(int signum, siginfo_t *info, void *vide)
{
    char ligne[256];
    ssize_t lg;
    if (info->si_code == SI_SIGIO || info->si_code == POLL_IN)
        if ((lg = read(info->si_fd, ligne, sizeof(ligne) - 1)) > 0)
        {
            ligne[lg] = '\0';
            fprintf(stdout, "Lu : %s", ligne);
        }
}

int main(void)
{
    struct sigaction action;

    action.sa_sigaction = gestionnaire;
}