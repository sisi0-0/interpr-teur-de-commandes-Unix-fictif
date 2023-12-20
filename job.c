#include "job.h"

#define MAX_JOBS 10
#define TOSTRING(x) #x

static char *etat[] ={TOSTRING(DONE), TOSTRING(RUNNING), TOSTRING(STOPPED), TOSTRING(DETACHED), TOSTRING(KILLED)};

Globaljob *globalJobs;

// voir comment ajouter les enfants 
noeudPid *add_NoeudPid(pid_t p, int nbEnfant){
    noeudPid *noeud = malloc(sizeof(noeud));
    if(noeud == NULL){
        perror("add Noeud Pid : ");
        exit(1);
    }
    noeud->nbr_children=nbEnfant;
    noeud->val = p;
   // noeud = &(noeudPid){.val = p ,.nbr_children = nbEnfant};
    if(nbEnfant!=0){
        noeud->childrens = malloc(nbEnfant * sizeof(noeudPid *));
        if(noeud->childrens == NULL){
            perror("add noeud pid");
            exit(1);
        }
    } else noeud->childrens = NULL;
    return noeud;
}

void freeNoeud(noeudPid *no){
    if(no == NULL) return;

    for (size_t i=0; i < no->nbr_children; i++){
        freeNoeud(no->childrens[i]);
    }
    free(no);
}

arboPid *initArboPid(noeudPid *no){
    return &(arboPid){.racine= no, .suiv=NULL};
}

void freeArb(arboPid *arb){
    freeNoeud(arb->racine);
    free(arb);
}

// besoin de la fonctionnamité des pipe
listArbPid *initListArbPid(pid_t p ){
    listArbPid *tmp= malloc(sizeof(listArbPid));
    noeudPid *no = add_NoeudPid(p, 0);
    
    if(tmp==NULL){
        perror("init List Arb PID : ");
        exit(1);
    }

    tmp->premier = initArboPid(no);
    //voir comment implémenter la liste au départ
    // sachant que la racine = le processus 
    //racine = add_NoeudPid(pid processus, 0) // si pas de fils 
    // si
    //return &(listArbPid){.premier = initArboPid(add_NoeudPid())};
    return tmp;
}

void freeList(listArbPid *li){
    arboPid *tmp = li->premier;
    while (tmp!=NULL){
        li->premier = tmp->suiv;
        freeArb(tmp);
        tmp = li->premier;
    }
    
}

void add_Job( set_word*cmd, pid_t p){
    job *j = malloc(sizeof(job));
    if(j==NULL){
        perror("addJob :");
        exit(1);
    }
    j->cmd = cmd;
    j->suiv=NULL;
    j->etat = RUNNING;
    j->groupepid = getpgid(p);

   // j = &(job){.etat=RUNNING, .cmd = cmd, .suiv=malloc(sizeof(job)), .groupepid=getpgid(p)};
    // faire en sorte de décomposer la ligne de commande et d'attribuer un numé de pid a chaque processus
    // et les ajouter dans la liste
    j->listpid = initListArbPid(p); 
    if(globalJobs->premier->suiv ==  NULL){ //segmentation fault
        globalJobs->dernier = j;
        globalJobs->premier->suiv = globalJobs->dernier;
        j->nb = 1;
    } else {
        globalJobs->dernier->suiv = j;
        globalJobs->dernier = j;
        // voir si sa ne change rien au nb du dernier
        j->nb = globalJobs->dernier->nb++;
    }
    globalJobs->nbJobs++;
    affiche(j);
    puts("TOUT EST OK DANS ADD JOBS");
}

void freeJobs(int n){
    job *tmp = globalJobs->premier;
    job *previous =NULL;
    while ((tmp->suiv != NULL) && (tmp->suiv->nb != n) ){
        previous = tmp;
        tmp = tmp->suiv ;
    }
    if(previous==NULL){
        globalJobs->premier = tmp->suiv;

        free(tmp->cmd);
        freeList(tmp->listpid);
        free(tmp);
    } 
    else if(tmp== globalJobs->dernier){
        globalJobs->dernier = previous;
        
        free(tmp->cmd);
        freeList(tmp->listpid);
        free(tmp);
    }
    if(tmp->suiv->nb ==n){
        previous =tmp;
        tmp =tmp->suiv;

        previous->suiv = tmp->suiv;

        free(tmp->cmd);
        freeList(tmp->listpid);
        free(tmp);
    }
    globalJobs->nbJobs--;
}

void initGlobalJob(){
    job * j= malloc(sizeof(job));
    if(j==NULL){
        perror("init Global job");
        exit(1);
    }
    j->cmd=NULL;
    j->listpid=NULL;
    j->suiv=NULL;
    j->etat = RUNNING;
    j->groupepid = getpid();
    j->nb =0;

    globalJobs = malloc(sizeof(Globaljob));
    if(globalJobs == NULL){
        perror("init global job");
        exit(1);
    }
    globalJobs->nbJobs=0;
    globalJobs->premier = j;
    globalJobs->dernier = j;
    
    /*globalJobs = &(Globaljob){.nbJobs=0, .premier = j,
        //.premier=&(job){.cmd=NULL, .etat=RUNNING, .groupepid=getpid(), .listpid=NULL, .nb=0, .suiv=NULL},//.suiv=malloc(sizeof(job))}, 
        .dernier=NULL};*/
}

void freeGlobaljobs(){
    job *tmp = globalJobs->premier;
    while (tmp !=NULL){
        globalJobs->premier =tmp->suiv ;
        freeJobs(tmp->nb);
        tmp = globalJobs->premier;
    }
    free(globalJobs);
}

enum etat recupEtat(int status){
    if (WIFSTOPPED(status)) return STOPPED;
    if (WIFSIGNALED(status)){
        switch (WTERMSIG(status)){
            case SIGTERM : case SIGKILL: return KILLED;
            default: return DONE;
        }
    }
    if (WIFEXITED(status)) return DONE;

    return RUNNING;
}
/* pour option -t de jobs
void affichefilsProcess(noeudPid *rac, char *cmd){
    // afficher que la commande qui cree le processus
    //besoin de la fonctionnalité des pipe pour couper le noms des commandes
    printf("\t%d\t%s\n", rac->val, cmd);

    for (size_t i = 0; i < rac->nbr_children; i++){
        if(rac->childrens[i]!=NULL) affichefilsProcess(rac->childrens[i], cmd);
    }
    
}
*/

int affiche(job * tmp){
    char *res = malloc(sizeof(char)*30);
    if(res ==NULL){
        perror("affiche");
        return 1;
    }
    sprintf(res,"\001");
    char couleur[20];
    sprintf(couleur,"\033[33m[%d]\033[00m\t", tmp->nb );
    strcat(res,couleur);
    strcat(res,"    ");
    char buf[20];
    sprintf(buf, "%d", tmp->groupepid);
    strcat(res, buf);
    strcat(res,"\t");
    strcat(res, etat[tmp->etat]);
    strcat(res,"\t");

    char * str= malloc(sizeof(char)*2*tmp->cmd->nbr);
    if(str==NULL){
        perror("myjobs");
        return 1;
    }
    sprintf(str, "%s ", tmp->cmd->names[0]);
    for (size_t i = 1; i < tmp->cmd->nbr; i++){
        strcat(str, " ");
        strcat(str, tmp->cmd->names[i]);
    }
    strcat(res, str);
    strcat(res,"\002");

    free(str);

    printf("%s \n", res);
    free(res);
    return 0;
}

int myjobs(int j, char *op){
    int vr=0;
    if(globalJobs->premier->suiv==NULL){
        return 0;
    }
    job *tmp = globalJobs->premier->suiv;
    char *res = malloc(sizeof(char)*30);
    if(res ==NULL){
        perror("myjobs");
        return 1;
    }

    if (j!=0){
        while (tmp!=NULL && j != tmp->nb){
            tmp =tmp->suiv;
        }
        if(j==tmp->nb){
            vr=affiche(tmp);
        }
    } else {
    
        while (tmp!=NULL && vr!=1){
          
          vr=affiche(tmp);
            /* pour option -t de jobs
            // on parcours la liste
            
            if(tmp->listpid!=NULL && tmp->listpid->premier!=NULL && tmp->listpid->premier->racine!=NULL){
                arboPid *tmparbre = tmp->listpid->premier;
                noeudPid *tmpnoeud = tmp->listpid->premier->racine;
                if(tmpnoeud->nbr_children!=0){
                    strcat(res, "\t\t")
                    affichefilsProcess(tmpnoeud, tmp->cmd);
                }
            }
        
            if (tmparbre->suiv==NULL && tmpnoeud->nbr_children==0){
            
            } else {

            }
            
            */
            tmp = tmp->suiv;
        }       
    }
    return vr;
}


/*int majJob(int jp){
    job *tmp = globalJobs->premier->suiv;
    if(jp > globalJobs->dernier->nb){// donc on a un pid
        pid_t pid = getpgid(tmp->listpid->premier->racine->val);

        while (tmp!=NULL && pid != jp){
            tmp = tmp->suiv;
        }
        if(pid == jp){

        }
    }
}*/

int mykill(int jp, int sig){
    if (sig == SIGTERM){

        return kill(jp, SIGTERM);
    } 
    sig *= (-1);
    job *tmp = globalJobs->premier->suiv;
    if(jp > globalJobs->dernier->nb){// donc on a un pid
      
        pid_t pid=0;
        
        while (tmp!=NULL){
            if(getpgid(jp)==tmp->groupepid){
                arboPid * arb = tmp->listpid->premier;
                pid = arb->racine->val;
                while (arb!=NULL && pid != jp){
                    arb = arb->suiv;
                    pid = arb->racine->val;

                }
                
                break;
            }
            tmp = tmp->suiv;
        }
        if(pid == jp){

            return kill(pid, sig);
            // renoie un signal 
            //faire un switch des signaux
            //chanhger l'etat du job
            // voir qd libérer la mémoire
        } else return -1; // on a pas trouvé le job
        
    } else { // donc on a job
        pid_t pid = tmp->listpid->premier->racine->val;
        while (tmp!=NULL && pid != jp){
            tmp = tmp->suiv;
        }
        if(pid == jp){
            // renoie un signal 
            //faire un switch des signaux
             //chanhger l'etat du job
            // voir qd libérer la mémoire
        } else return -1; // pas de pid correspondant
    }
    
  
    return 0;
}
