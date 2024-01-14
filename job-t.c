#include <stdio.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <stdlib.h>
#include <sys/stat.h>

void rechercheFilsProcessus(pid_t pid){
    char commande[100];

    sprintf(commande, "ps --ppid %d", pid);
    FILE *fichier = popen(commande, "r");

    if (fichier == NULL) {
        perror("Erreur lors de l'exécution de la commande");
        exit(EXIT_FAILURE);
    }

    char ligne[100];
    int tour=1;
    while (fgets(ligne, 100, fichier) != NULL) {
        
        printf("%.6s\n", ligne);
        int a = atoi(ligne);
        printf("pid = %d\n", a);
        if(a==0) continue;
        rechercheFilsProcessus(a);
        tour++;
    }

    pclose(fichier);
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
    rechercheFilsProcessus(pid);
     recupNomPid( pid);

    return 0;
}
