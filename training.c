#include <stdio.h>
#include <stdlib.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/sem.h>
#include <sys/shm.h>

#define LG_CHAINE 256

typedef union semun
{
    int val;
    struct semid_ds *buffer;
    unsigned short int *table;
} semun_t;

int main(int argc, char *argv[])
{
    key_t key;
    int sem;
    int shm;
    struct sembuf sembuf;
    semun_t u_semun;
    char *chaire = NULL;
    unsigned short table[1];
    if (argc != 2)
    {
        fprintf(stderr, "Syntaxe : %s fichier_clé \n", argv[0]);
        exit(1);
    }
    if ((key = ftok(argv[1], 0)) == -1)
    {
        perror("ftok");
        exit(1);
    }
    if ((shm = shmget(key, LG_CHAINE, IPC_CREAT | 0600)) == -1)
    {
        perror("shmget");
        exit(1);
    }
}
