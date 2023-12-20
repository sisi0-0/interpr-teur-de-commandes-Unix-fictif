#include "job.h"

#define MAX_JOBS 10
#define TOSTRING(x) #x

static char *etat[] ={TOSTRING(DONE), TOSTRING(RUNNING), TOSTRING(STOPPED), TOSTRING(DETACHED), TOSTRING(KILLED)};

Globaljob *globalJobs=NULL;
static unsigned numjob=0;

// voir comment ajouter les enfants 
noeudPid *add_NoeudPid(pid_t p, int nbEnfant){
    noeudPid *noeud = malloc(sizeof(noeudPid));
    if(noeud == NULL){
        perror("add Noeud Pid : ");
        exit(1);
    }
    noeud->nbr_children=nbEnfant;
    noeud->val = p;
    if(nbEnfant>0){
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
    return tmp;
}

void freeList(listArbPid *li){
    puts("dans free list");
    arboPid *tmp = li->premier;
    while (tmp!=NULL){
        li->premier = tmp->suiv;
        freeArb(tmp);
        tmp = li->premier;
    }
    
}

void add_Job( set_word *cmd, pid_t p){
    job *j = malloc(sizeof(job));
    if(j==NULL){
        perror("addJob :");
        exit(1);
    }
	set_word * copie=copie_set(cmd);
	j->cmd=copie;
    j->suiv=NULL;
    j->etat = RUNNING;
    j->groupepid = getpgid(p);
    j->listpid = initListArbPid(p); 
	
	
    if(globalJobs==NULL){ 
        /*globalJobs->dernier = j;
        globalJobs->premier->suiv = globalJobs->dernier;
        j->nb = 1;
        numjob=1;*/
		globalJobs=malloc(sizeof(Globaljob));
		if(globalJobs==NULL){
			perror("malloc initglobalJObs");
		}
		//printf("le numeorjob %d \n",numjob);
		globalJobs->nbJobs=1;
		
		j->nb=globalJobs->nbJobs;

		globalJobs->premier=j;
		globalJobs->dernier=j;
		//printf("je suis la apres la premier noeud\n");
		
    } else {
		globalJobs->nbJobs++;
		j->nb=globalJobs->nbJobs;
		if(globalJobs->premier==NULL){
			globalJobs->premier=j;
			globalJobs->dernier=j;

		}else{
			globalJobs->dernier->suiv = j;
        	globalJobs->dernier = j;

		}
        
        // voir si sa ne change rien au nb du dernier
        //printf("dernier num job : %d\n", globalJobs->dernier->nb);
        //printf(" num job : %d\n", numjob);
        
		
    }
    affiche(j);
}



void freeJobs(int n){ // segemtation fault
    job *tmp = globalJobs->premier;
    job *previous =NULL;
	if(tmp->nb==n){
		globalJobs->premier=globalJobs->premier->suiv;
		freeNoeud(tmp);
	}
	while(tmp->suiv!=NULL && tmp->nb!=n){
		previous=tmp;
		tmp=tmp->suiv;
	}
	globalJobs->nbJobs--;
	previous->suiv=tmp->suiv;
	

	

    /*if(estPid(n)){
        while (tmp->suiv!=NULL && tmp->groupepid!=n){
            previous = tmp;
            tmp = tmp->suiv ;
        }
        
    } else {
        if(n==numjob) globalJobs->nbJobs--;
        while ((tmp->suiv != NULL) && (tmp->suiv->nb != n) ){
            previous = tmp;
            tmp = tmp->suiv ;
        }
    }
    if(previous==NULL){
        globalJobs->premier = tmp->suiv;

        free_index(tmp->cmd);
        if(tmp->listpid!=NULL) freeList(tmp->listpid);
                        puts("apres le free list");

        free(tmp);
    } 
    else if(tmp== globalJobs->dernier){
        globalJobs->dernier = previous;
        
        free(tmp->cmd);
                puts("avant le free list");

        if(tmp->listpid!=NULL) freeList(tmp->listpid);
                puts("apres le free list");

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
    globalJobs->nbJobs--;*/


}

/*void initGlobalJob(){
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
}
*/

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

int affiche(job * tmp){
    char res[PATH_MAX];
    
    sprintf(res,"\001\t");
    char couleur[20];
    sprintf(couleur,"\033[33m[%d]\033[00m\t", tmp->nb );
    strcat(res,couleur);
    char buf[20];
    sprintf(buf, "%d", tmp->groupepid);
    strcat(res, buf);
    strcat(res,"\t");
    strcat(res, etat[tmp->etat]);
    strcat(res,"\t");
    char str[2*PATH_MAX];
    sprintf(str, "%s ", tmp->cmd->names[0]);
    for (size_t i = 1; i < tmp->cmd->nbr; i++){
        strcat(str, " ");
        strcat(str, tmp->cmd->names[i]);
    }
    strcat(res, str);
    strcat(res,"\002");
    printf("%s \n", res);
    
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
            puts("dans le if de affiche");
            vr=affiche(tmp);
        }
    } else {
        while (tmp!=NULL && vr!=1){
            vr=affiche(tmp);
            tmp = tmp->suiv;
        }       
    }
    return vr;
}


job * rechercheJob(int jp){
    job *tmp = globalJobs->premier->suiv;
    if(tmp==NULL){
        puts("Probleme d'allocation dans majJob : globalJobs->premier->suiv ==NULL");
        return NULL;
    }
    if(estPid(jp)){
        pid_t pid = tmp->groupepid;

        while (tmp!=NULL && pid != jp){
            tmp = tmp->suiv;
        }
    
        if(pid == jp){
            return tmp;
        }
    } else {
        while (tmp!=NULL && jp != tmp->nb){
            tmp = tmp->suiv;
        }
        if(tmp->nb == jp){
            return tmp;
        }
    }           
    return NULL;
}

int mykill(int jp, int sig){
    puts("dans le kill");
    int vr=0;
    job *tmp = rechercheJob(jp);
    if(tmp ==NULL){
        puts("le job ou le pid n'existe pas");
        puts("veuillez bien écrire la commande kill sous la forme : kill [-sig] %job ou kill [-sig] pid");
        return 1;
    }
    puts("tmp n'est pas null");
    if (sig == SIGTERM ||sig == SIGINT ){
        tmp->etat = KILLED;
    } 
    //sig *= (-1);
    if(sig == SIGTSTP){
        tmp->etat = STOPPED;
    }       
    vr = kill((pid_t) jp, SIGTERM);
    affiche(tmp);
    puts("apres le affiche");
    freeJobs(jp);
    return vr;
}

int estPid(int jp){
   return jp > globalJobs->dernier->nb;
}

/*int main(){



}*/
