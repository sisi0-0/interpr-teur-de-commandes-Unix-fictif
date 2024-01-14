#ifndef JOB_H
#define JOB_H

#include "necessaryBib.h"

enum etat {RUNNING, DONE, STOPPED, DETACHED, KILLED}; // état des processus

typedef struct noeudPid{
    pid_t val;
	set_word *cmd;
    enum etat etat;
    int nbr_children;
    struct noeudPid **childrens;
} noeudPid; // un noeud dans dans l'arbre des pid pour chaque processus


typedef struct arboPid{
    noeudPid *racine;
    struct arboPid *suiv;
} arboPid;
typedef struct listArbPid {
    arboPid *premier;
} listArbPid;

typedef struct job{
    unsigned nb; // le numéro de processus
    struct listArbPid *listpid; // liste d'arbre de pid de processus
    enum etat etat; // etat des processus
	int etatchange;
    set_word *cmd ;//le nom de chaque commande qui appel le processus
    struct job *suiv;
    pid_t groupepid;
    int fdopen[30];
    int nbrfdopen;
} job;

typedef struct Globaljob{
    int nbJobs; // nombre total de job
    job *premier; //premier job de la liste
    job *dernier;
} Globaljob;

extern Globaljob * globalJobs;

extern noeudPid *add_NoeudPid(pid_t p, int nbEnfent);
extern void freeNoeud(noeudPid *no);
extern arboPid *initArboPid(noeudPid *no);
extern void freeArb(arboPid *arb);
extern int myjobs(int j, char *op); //jobs [-t] [%job]
extern void freeJobs(int numjob);
extern void recupEtat(void); 
extern listArbPid *initListArbPid(pid_t p,set_word*cmd);
extern void freeList(listArbPid *list);
extern void add_Job(set_word *,set_word*,pid_t );
extern void freeGlobaljobs(void);
extern int affiche(job * tmp,int fd); // méthode auxilière pour afficher les jobs
extern void affiche_Jobs(void);
extern int estPid(int jp);
extern job * rechercheJob(int jp);
extern int mykill(int jp, int sig); // kill [-sig] %job ou kill [-sig] pid
extern void libererJobsFinished(Globaljob *);
extern void add_process(job*target,pid_t pid,set_word *cmd);
extern enum etat getEtat(int status);
extern int bg(int jn);
extern int fg(int jn);
extern void recupEtatjob(job * j);
extern void recupEtatFG(job * j);
#endif