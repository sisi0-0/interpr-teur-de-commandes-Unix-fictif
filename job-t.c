#include <stdio.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <stdlib.h>
#include <sys/stat.h>

int rechercheFilsProcessus(pid_t pid){
      char commande[30];
    sprintf(commande, "ps --ppid %d", pid);
    FILE *fichier = popen(commande, "r");

    if (fichier == NULL) {
        perror("Erreur : rechercheFilsProcessus commande");
        exit(EXIT_FAILURE);
    }

    char ligne[100];
    int nbfils=1;
    pid_t tabpid[10];
    while (fgets(ligne, 100, fichier) != NULL) {
        printf("%.6s\n", ligne);
        int a = atoi(ligne);
        if(a==0) continue;      
        tabpid[nbfils-1]= a;
        nbfils++;
    }
   
    pclose(fichier);
    return tabpid;
}

void recupNomPid(pid_t pid){
    char commande[100];

    sprintf(commande, "ps -p %d -o comm=", pid);
    FILE *fichier = popen(commande, "r");

    if (fichier == NULL) {
        perror("Erreur lors de l'exécution de la commande");
        exit(EXIT_FAILURE);
    }

    char nom[100];
    fgets(nom, 100, fichier);

    printf("Le nom de la commande avec PID %d est %s", pid, nom);

    pclose(fichier);
}

int main() {
    pid_t pid = 21731; // PID du processus parent
    pid_t * tab = rechercheFilsProcessus(pid);
    int p = sizeof(tab);
    printf("taille tableau : %ld", sizeof(tab)/sizeof(tab[0]));
     recupNomPid( pid);

    return 0;
}
