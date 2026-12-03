#define _DEFAULT_SOURCE

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

int main(void)
{
    int tube[2];
    char c;

    if (pipe(tube) != 0)
    {
        perror("pipe");
        return EXIT_FAILURE;
    }

    switch (fork())
    {
    case -1:
        perror("fork");
        exit(1);
    case 0: /*fils:écriture*/
        close(tube[0]);
        while (1)
        {
            write(tube[1], &c, 1);
            usleep(700000);
        }
    default: /*pere : lecture*/
        close(tube[1]);
        fcntl(tube[0], F_SETFL, fcntl(tube[0], F_GETFL) | O_NONBLOCK);
        while (1)
        {
            if (read(tube[0], &c, 1) == 1)
                printf("ok \n");
            else
                printf("Non \n");
            usleep(100000);
        }
    }

    return EXIT_SUCCESS;
}