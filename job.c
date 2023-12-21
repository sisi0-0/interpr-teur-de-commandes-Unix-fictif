#include "job.h"

#define TOSTRING(x) #x

static char *etat[] ={TOSTRING(RUNNING),TOSTRING(DONE), TOSTRING(STOPPED), TOSTRING(DETACHED), TOSTRING(KILLED)};

Globaljob *globalJobs=NULL;
static unsigned numjob=0;

// voir comment ajouter les enfants 
noeudPid *add_NoeudPid(pid_t p, int nbEnfant){
    noeudPid *noeud = malloc(sizeof(noeudPid));
    if(noeud == NULL){
        perror("add Noeud Pid : ");
        exit(1);
    }
    noeud->val = p;
    if(nbEnfant>0){
        noeud->nbr_children=nbEnfant;
        noeud->childrens = malloc(nbEnfant * sizeof(noeudPid *));
        if(noeud->childrens == NULL){
            perror("add noeud pid");
            exit(1);
        }
    } else {
		noeud->nbr_children=0;
		noeud->childrens = NULL;
	}
    return noeud;
}

void freeNoeud(noeudPid *no){
    //puts("dans free noeud");
    if(no == NULL) return;
    /*if(no->childrens==0){
        free(no);
        return;
    }*/
    //printf("nb children %d\n", no->nbr_children); // nombre d'enfant anormal 32 000
    /*for (size_t i=0; i < no->nbr_children; i++){
        freeNoeud(no->childrens[i]);
    }*/
    //printf("noeud : %p\n", no);
    free(no);
    //puts("fin free noeud");

}

arboPid *initArboPid(noeudPid *no){
	arboPid *a=malloc(sizeof(arboPid));
	a->racine=no;
	a->suiv=NULL;
	return a;
}

void freeArb(arboPid *arb){
    //puts("dans free arb");
    //printf("racine : %p\n", arb->racine);
    if(arb->racine!=NULL) freeNoeud(arb->racine);
    //puts("free arb 2");
    free(arb); //munmap_chunk(): invalid pointer
    //puts("fin free arb");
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
    //puts("dans free list");
    arboPid *tmp = li->premier;
    //puts("implémentation tmp");
    //printf("tmp racine dans list: %p\n", tmp->racine);
    while (tmp!=NULL){
        //puts("dans le while");
        li->premier = tmp->suiv;
          //puts("dans le while 2");
      
        if (tmp!=NULL) freeArb(tmp);
        //puts("dans le while 3");

        tmp = li->premier;
        //puts("fin du while");
    }
	free(li);
    //puts("fin free list");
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
    j->groupepid = p;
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
		globalJobs->nbJobsDone=0;
		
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
			j->nb=globalJobs->dernier->nb+1;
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
		//printf("LE PREMIER ELEMENT DE GLOBALJOB %p\n",globalJobs->premier);
	}
	while(tmp->suiv!=NULL && tmp->nb!=n){
		previous=tmp;
		tmp=tmp->suiv;
	}
	globalJobs->nbJobs--;
	if(previous!=NULL){
		previous->suiv=tmp->suiv;
	}
	if(globalJobs->dernier==tmp){
		globalJobs->dernier=previous;
	}
	free_index(tmp->cmd);
	freeList(tmp->listpid);
	free(tmp);	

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
    } else {
        puts("apres if et else if de free jobs");
        if(tmp->suiv->nb ==n){
            previous =tmp;
            tmp =tmp->suiv;

            previous->suiv = tmp->suiv;

           // free(tmp->cmd);
            if(tmp->listpid!=NULL) freeList(tmp->listpid);
            free(tmp);
        }
    }
    globalJobs->nbJobs--;*/


}

/*void initGlobalJob(){
    job * j= malloc(sizeof(job));
    if(j==NULL){
        perror("init Global job");
        exit(1);
    }
    j->cmd[0]='\0';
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
void affiche_Jobs(){
	if(globalJobs==NULL || globalJobs->nbJobs==0){
		return ;
	}
	job *tmp = globalJobs->premier;
	while(tmp!=NULL){
		job*suiv=tmp->suiv;
		if(tmp->etatchange){
			//printf("je suis la %p\n",tmp);
			affiche(tmp);
			
		}
		tmp=suiv;
	}
	
}
void recupEtat(){
    int status=0;
	if(globalJobs==NULL){
		return ;
	}
    job *tmp = globalJobs->premier;
    while (tmp!=NULL){
		job*suiv=tmp->suiv;
        if(waitpid(tmp->groupepid,&status,WNOHANG)!=0){
			if (WIFEXITED(status)){
				tmp->etat=DONE;
				tmp->etatchange=1;
    		}
            else if (WIFSTOPPED(status)) {
				tmp->etat=STOPPED;
				tmp->etatchange=1;
			}
    		else if (WIFSIGNALED(status)){
				switch (WTERMSIG(status)){
					case SIGTERM : 
					case SIGKILL: tmp->etat=KILLED;
					tmp->etatchange=1;
					break;
					default: ;
				}
    		}
        }else{
			//printf("La commande n'a pas chenger ETAT\n");

		}
		tmp=suiv;
		
    }
   
    /*

    return RUNNING;*/
}

int affiche(job * tmp){
    char res[PATH_MAX];
	tmp->etatchange=0;
	
    
    sprintf(res,"\001");
    char couleur[20];
    sprintf(couleur,"\033[33m[%d]\033[00m\t", tmp->nb );
    strcat(res,couleur);
    char buf[20];
    sprintf(buf, "%d", tmp->groupepid);
    strcat(res, buf);
    strcat(res,"\t");
    strcat(res, etat[tmp->etat]);
    strcat(res,"\t");
    char str[PATH_MAX];
    sprintf(str, "%s", tmp->cmd->names[0]);
	//printf("%s\n",tmp->cmd->names[0]);
    for (size_t i = 1; i < tmp->cmd->nbr; i++){
        strcat(str, " ");
        strcat(str, tmp->cmd->names[i]);
    }
	//printf("%s\n",str);
    strcat(res, str);
    strcat(res,"\002");
	dprintf(STDERR_FILENO,"%s \n",res);
    libererJobsFinished(tmp);
    return 0;
}

int myjobs(int j, char *op){ 
    int vr=0;
    if(globalJobs==NULL || globalJobs->premier==NULL){
        return 0;
    }
    if(globalJobs->dernier->nb< j){
        puts("ce numéro de jobs n'exite pas");
        return 1;
    }
    job *tmp = globalJobs->premier;
    char res[30];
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
			libererJobsFinished(tmp);

        }
    } else {
        while (tmp!=NULL && vr!=1){
            vr=affiche(tmp);
			libererJobsFinished(tmp);
            tmp = tmp->suiv;
        }       
    }
    return vr;
}


job * rechercheJob(int jp){
    job *tmp = globalJobs->premier;
    if(tmp==NULL){
        //puts("Probleme d'allocation dans majJob : globalJobs->premier->suiv ==NULL");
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
void libererJobsFinished(job *t){
	if(t->etat==DONE || t->etat==KILLED){
		freeJobs(t->nb);
	}
}

int mykill(int jp, int sig){
    int vr=0;
    job *tmp = rechercheJob(jp);
    if(tmp ==NULL){
        puts("le job ou le pid n'existe pas");
        puts("veuillez bien écrire la commande kill sous la forme : kill [-sig] %job ou kill [-sig] pid");
        return 1;
    }
    if (sig == SIGTERM ||sig == SIGINT ){
        tmp->etat = KILLED;
    } 
    //sig *= (-1);
    if(sig == SIGTSTP){
        tmp->etat = STOPPED;
    }       
    vr = kill(tmp->groupepid, sig);
    //puts("fin kill");
	recupEtat();
    return vr;
}

int estPid(int jp){
   return jp > globalJobs->dernier->nb;
}

void miseAjourJob(){
    job * tmp = globalJobs->premier;

    while (tmp!=NULL){
        if(tmp->etat==DONE){
            affiche(tmp);
            freeJobs(tmp->nb);
        }
    }
    
}


void changementEtatJob(){
    

}
