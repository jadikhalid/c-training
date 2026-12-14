#define _POSIX_C_SOURCE 200809L

#include <aio.h>
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/stat.h>
#include <unistd.h>

#define NB_OP 10
#define TAILLE_BUF 256

int main(int argc, char *argv[])
{
    int fd;
    int i;
    struct aiocb cb[NB_OP];
    char buffer[NB_OP][TAILLE_BUF];
    struct sigevent lio_sigev;
    struct aiocb *lio[NB_OP];

    if (argc != 2)
    {
        fprintf(stderr, "Syntaxe doit etre : %s fichier\n", argv[0]);
        exit(EXIT_FAILURE);
    }

    if ((fd = open(argv[1], O_RDONLY)) < 0)
    {
        perror("open");
        exit(EXIT_FAILURE);
    }

    for (i = 0; i < NB_OP; i++)
    {
        cb[i].aio_fildes = fd;
        cb[i].aio_offset = 0;
        cb[i].aio_buf = buffer[i];
        cb[i].aio_nbytes = TAILLE_BUF;
        cb[i].aio_reqprio = NB_OP - i;
        cb[i].aio_lio_opcode = LIO_READ;
        cb[i].aio_sigevent.sigev_notify = SIGEV_NONE;
        lio[i] = &cb[i];
    }

    lio_sigev.sigev_notify = SIGEV_NONE;

    if (lio_listio(LIO_NOWAIT, lio, NB_OP, &lio_sigev) < 0)
    {
        perror("lio_listio");
        close(fd);
        exit(EXIT_FAILURE);
    }

    fprintf(stdout, "Lectures lancees\n");

    while (1)
    {
        int restantes = 0;
        for (i = 0; i < NB_OP; i++)
        {
            if (lio[i] != NULL)
                restantes++;
        }
        if (restantes == 0)
            break;

        if (aio_suspend((const struct aiocb *const *)lio, NB_OP, NULL) == 0)
        {
            for (i = 0; i < NB_OP; i++)
            {
                if (lio[i] != NULL)
                {
                    int err = aio_error(lio[i]);
                    if (err != EINPROGRESS)
                    {
                        if (err == 0)
                        {
                            ssize_t ret = aio_return(lio[i]);
                            fprintf(stdout, "Lecture %d : %zd octets\n", i, ret);
                        }
                        else
                        {
                            errno = err;
                            perror("aio_error");
                        }
                        lio[i] = NULL;
                    }
                }
            }
        }
        else if (errno != EINTR)
        {
            perror("aio_suspend");
            close(fd);
            exit(EXIT_FAILURE);
        }
    }

    close(fd);
    return 0;
}