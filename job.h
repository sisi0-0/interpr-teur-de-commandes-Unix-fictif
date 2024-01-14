#ifndef JOB_H
#define JOB_H

#include "necessaryBib.h"

enum etat {RUNNING, DONE, STOPPED, DETACHED, KILLED}; // état des processus

typedef struct noeudPid{
   // struct job *job;
    enum etat etat;
    char *cmd;
    pid_t pid; 
    int nbr_children;
    struct noeudPid **childrens;
} noeudPid; // un noeud dans dans l'arbre des pid pour chaque processus


typedef struct arboPid{
    noeudPid *racine;
    struct arboPid *suiv;
} arboPid;
typedef struct listArbPid {
    arboPid *premier;
    unsigned nb_arbre;
} listArbPid;

typedef struct job{
    unsigned nb; // le numéro de processus
    struct listArbPid *listpid; // liste d'arbre de pid de processus
    enum etat etat; // etat des processus
	int etatchange;
    set_word *cmd ;//le nom de chaque commande qui appel le processus
    struct job *suiv;
    pid_t groupepid;
} job;

typedef struct Globaljob{
    int nbJobs; // nombre total de job
    job *premier; //premier job de la liste
    job *dernier;
} Globaljob;

extern Globaljob * globalJobs;

extern noeudPid *add_NoeudPid(pid_t pid, char* cmd, int nbEnfant);
extern void freeNoeud(noeudPid *no);
extern arboPid *initArboPid(noeudPid *no);
extern void freeArb(arboPid *arb);
extern int myjobs(int j, char *op); //jobs [-t] [%job]
extern void freeJobs(int numjob);
extern void recupEtat(void); // sert
extern listArbPid *initListArbPid(job* j);
extern void freeList(listArbPid *list);
extern void add_Job( set_word *cmd, pid_t p);
extern void freeGlobaljobs(void);
extern int affiche(job * tmp,int fd, char* option);// méthode auxilière pour afficher les jobs
extern void affiche_Jobs(void);
extern int estPid(int jp);
extern job * rechercheJob(int jp);
extern int mykill(int jp, int sig); // kill [-sig] %job ou kill [-sig] pid
extern void libererJobsFinished(Globaljob *);
extern enum etat getEtat(int status);
extern int countPipe(set_word* cmd);
extern char *afficheNoeud(noeudPid * noeud, int isChildren);
extern void remplirListArbPid(listArbPid * list);
extern char * recupNomPid(pid_t pid);
extern pid_t *rechercheFilsProcessus(pid_t pid);
extern void remplirChildren(noeudPid * no, pid_t * tab, int nb);

#endif