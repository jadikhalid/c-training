#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <netdb.h>
#include <netinet/in.h>

#include <sys/types.h>
#include <sys/socket.h>

int cree_socket_stream(const char *nom_hote, const char *nom_service, const char *nom_proto);
int affiche_adress_socket(int sock);
int serveur_tcp(void);
int quitter_le_serveur(void);
void traite_connexion(int sock);