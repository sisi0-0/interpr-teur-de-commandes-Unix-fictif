#include "job.h"
#include <bits/waitflags.h>

static char *etat[] ={"Running","Done", "Stopped", "Detached", "Killed"};


Globaljob *globalJobs=NULL;

// voir comment ajouter les enfants 
void ajout_childrenNoeud(noeudPid * no){

}
noeudPid *add_NoeudPid(pid_t pid, char* cmd, int nbEnfant){
    noeudPid *noeud = malloc(sizeof(noeudPid));
    if(noeud == NULL){
        perror("add Noeud Pid : ");
        exit(1);
    }
    noeud->cmd = cmd;
    noeud->pid = pid;
    noeud->etat =RUNNING;
    noeud->nbr_children=nbEnfant;

    if(nbEnfant>0){
        noeud->childrens = malloc(nbEnfant * sizeof(noeudPid *));
        if(noeud->childrens == NULL){
            perror("add noeud pid");
            exit(1);
        }
    } else {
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
    if(arb->racine!=NULL) freeNoeud(arb->racine);
    free(arb); 
}

// besoin de la fonctionnamité des pipe
listArbPid *initListArbPid(job *j){
    listArbPid *tmp= malloc(sizeof(listArbPid));
    noeudPid *no = add_NoeudPid(j, 0);
    
    if(tmp==NULL){
        perror("init List Arb PID : ");
        exit(1);
    }

    tmp->premier = initArboPid(no);
    return tmp;
}

void freeList(listArbPid *li){
    arboPid *tmp = li->premier;
    while (tmp!=NULL){
        li->premier = tmp->suiv;      
        if (tmp!=NULL) freeArb(tmp);
        tmp = li->premier;
    }
	free(li);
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
    j->listpid = initListArbPid(j); 
	
	
    if(globalJobs==NULL){ 
		globalJobs=malloc(sizeof(Globaljob));
		if(globalJobs==NULL){
			perror("malloc initglobalJObs");
		}
		globalJobs->nbJobs=1;
		
		j->nb=globalJobs->nbJobs;

		globalJobs->premier=j;
		globalJobs->dernier=j;	
    } else {
		globalJobs->nbJobs++;
		j->nb=globalJobs->nbJobs;
		if(globalJobs->premier==NULL){
			globalJobs->premier=j;
			globalJobs->dernier=j;

		}else{
			j->suiv=globalJobs->premier;
			globalJobs->premier=j;
		}
		
    }
	globalJobs->premier->etatchange=1;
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
void affiche_Jobs(){
	if(globalJobs==NULL || globalJobs->nbJobs==0){
		return ;
	}
	job *tmp = globalJobs->premier;
	int change=0;
	while(tmp!=NULL){
		job*suiv=tmp->suiv;
		if(tmp->etatchange){
			change=1;
			affiche(tmp,STDERR_FILENO,NULL);
		}
		tmp=suiv;
	}
	if(change)libererJobsFinished(globalJobs);
	
}
void recupEtat(){
    int status=0;
	if(globalJobs==NULL){
		return ;
	}
    job *tmp = globalJobs->premier;
    while (tmp!=NULL){
		job*suiv=tmp->suiv;
		
        if(waitpid(tmp->groupepid,&status,WNOHANG|WUNTRACED|WCONTINUED)!=0){
			
			if (WIFEXITED(status)){
				tmp->etat=DONE;
    		}
            else if (WIFSTOPPED(status)) {
				//printf("je suis là dans la cas stopped\n");
				tmp->etat=STOPPED;
			}
    		else if (WIFSIGNALED(status)){
				switch (WTERMSIG(status)){
					case SIGTERM : 
					case SIGKILL: 
					tmp->etat=KILLED;
					break;
					default: ;
				}
    		}else if(WIFCONTINUED(status)){
				tmp->etat=RUNNING;
			}
			tmp->etatchange=1;
        }
		tmp=suiv;
		
    }
}

char *afficheNoeud(noeudPid * noeud, int isChildren){
    char res[PATH_MAX];
    res[0]='\0';
	//noeud->job->etatchange=0;
    if (isChildren) strcat(res, "\t|\t");
    
    char buf[20];
    sprintf(buf, "%d", noeud->pid);
    strcat(res, buf);
    strcat(res,"\t");
    strcat(res, etat[noeud->etat]);
    strcat(res,"\t");
    char str[PATH_MAX];

    sprintf(str, "%s", noeud->cmd);

    strcat(res, str);
    strcat(res,"\n");
    return res;
}
    
int affiche(job * tmp,int fd, char *op){
    char res[PATH_MAX];
    res[0]='\0';
	tmp->etatchange=0;
    char couleur[20];
    if(fd==STDOUT_FILENO){
        //strcat(res, "");
        //sprintf(res,"");
        sprintf(couleur,"[%d]\t",tmp->nb);
    }else{
        sprintf(res,"\001");
        sprintf(couleur,"\033[33m[%d]\033[00m\t", tmp->nb );
    }
        
    strcat(res,couleur);
    char buf[20];
    sprintf(buf, "%d", tmp->groupepid);
    strcat(res, buf);
    strcat(res,"\t");
    strcat(res, etat[tmp->etat]);
    strcat(res,"\t");
    char str[PATH_MAX];

    sprintf(str, "%s", tmp->cmd->names[0]);
    for (size_t i = 1; i < tmp->cmd->nbr; i++){
        strcat(str, " ");
        strcat(str, tmp->cmd->names[i]);
    }
    strcat(res, str);
    
    if(fd!=STDOUT_FILENO){
		strcat(res,"\002");
	}
    if(op != NULL){
        remplirListArbPid(tmp->listpid);
        arboPid * arbtmp = tmp->listpid->premier;
        unsigned nb_arbre = tmp->listpid->nb_arbre;

        if(nb_arbre!=0){
            while (arbtmp!=NULL && arbtmp->racine !=NULL){
                noeudPid * ndtmp =  arbtmp->racine;
                if(ndtmp!=tmp->listpid->premier->racine){
                    dprintf(fd,"%s\n",afficheNoeud(ndtmp,0));  
                }
                if(ndtmp->nbr_children!=0){
                    for ( int i=0;i < ndtmp->nbr_children; i++){
                        noeudPid * fils = ndtmp->childrens[i];
                        if(fils !=NULL){
                            dprintf(fd,"%s\n",afficheNoeud(fils,1));  
                        }
                    }
                }

                arbtmp = arbtmp->suiv;
            }
            return 0;
        }
        dprintf(fd,"%s\n",res);
    } else dprintf(fd,"%s\n",res);
    return 0;
}

enum etat getEtat(int status) {

	if (WIFEXITED(status)) {
		return DONE;
	}
	else if (WIFSTOPPED(status)) {
		return STOPPED;
		}
	else if (WIFSIGNALED(status)) {
		switch (WTERMSIG(status)) {
			case SIGTERM:
			case SIGKILL: return KILLED;

			}
	}
	return 0;
}

int majJob(job *j){
	int status=0;
	if(waitpid(j->groupepid,&status,WUNTRACED|WNOHANG|WCONTINUED)>0){
		j->etat=getEtat(status);
		j->etatchange=1;
	}
	return 0;
}
int myjobs(int j, char *op){ 
    int vr=0;
    if(globalJobs==NULL || globalJobs->premier==NULL){
        return 0;
    }
    if(globalJobs->premier->nb< j){
        puts("ce numéro de jobs n'exite pas");
        return 1;
    }
    job *tmp = globalJobs->premier;
   
    if (j!=0){
        while (tmp!=NULL && j != tmp->nb){
            tmp =tmp->suiv;
        }
        if(j==tmp->nb){
            if(strcmp(op, "-t")==0) vr=affiche(tmp,STDOUT_FILENO,op);
            else vr=affiche(tmp,STDOUT_FILENO,NULL);
        }
    }else{

		job* jtab[globalJobs->nbJobs];
		int pos=0;

		while (tmp!=NULL && globalJobs->dernier->nb!=tmp->nb){
			jtab[pos]=tmp;
			pos++;
            tmp =tmp->suiv;
        }
		if(tmp!=NULL){
			jtab[pos]=tmp;
		}


		// affichage de jobs 

		for(size_t i=0;i<globalJobs->nbJobs;i++){
            if(strcmp(op, "-t")==0) vr=affiche(tmp,STDOUT_FILENO,op);
			else vr=affiche(jtab[pos-i],STDOUT_FILENO,NULL);
		}
	}

	libererJobsFinished(globalJobs);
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

void libererJobsFinished(Globaljob *listjobs){
	if(listjobs==NULL || listjobs->premier==NULL){
		return ;
	}
	job *cur=listjobs->premier;
	job *suiv;
	while(cur!=NULL){
		suiv=cur->suiv;
		if(cur->etat==DONE || cur->etat==KILLED){
			freeJobs(cur->nb);
		}
		cur=suiv;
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
    vr = kill(-(tmp->groupepid), sig);
    //puts("fin kill");
	recupEtat();
    return vr;
}

int estPid(int jp){
   return jp > globalJobs->premier->nb;
}

void miseAjourJob(){
    job * tmp = globalJobs->premier;

    while (tmp!=NULL){
        if(tmp->etat==DONE){
            affiche(tmp,STDERR_FILENO,NULL);
            freeJobs(tmp->nb);
        }
    }
    
}

// fonction pour job -t

void remplirListArbPid(listArbPid * list){
    pid_t * tabfilspid =rechercheFilsProcessus(list->premier->racine->pid);
    list->nb_arbre = sizeof(tabfilspid)/sizeof(tabfilspid[0]);

    arboPid *tmp = list->premier->racine;
   
    for (size_t i = 0; i < list->nb_arbre; i++){
        if(tmp->suiv==NULL){
            pid_t *tab = rechercheFilsProcessus(tabfilspid[i]);
            tmp->suiv = malloc(sizeof(arboPid));
            if(tmp->suiv==NULL){
                perror("malloc : remplirList");
                exit(1);
            }
            int nb = sizeof(tab)/sizeof(tab[0]);
            tmp->suiv->racine = add_NoeudPid(tabfilspid[i], recupNomPid(tabfilspid[i]), nb);
            if(nb>0){
                remplirChildren(tmp->suiv->racine, tab, nb);
            }
        }  
        tmp = tmp->suiv;
    }
}
void remplirChildren(noeudPid * no, pid_t * tab, int nb){
    for (size_t i = 0; i <nb ; i++){
        no->childrens[i] = add_NoeudPid(tab[i], recupNomPid(tab[i]), nb);
        pid_t *p = rechercheFilsProcessus(tab[i]);
        int nb2 = sizeof(tab)/sizeof(tab[0]);
        if (nb2 >0){
            for (size_t j = 0; j <nb2; j++){
                remplirChildren(no->childrens[i], p[j], nb2);
            }
            
        }
        
    }
}
pid_t *rechercheFilsProcessus(pid_t pid){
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

char * recupNomPid(pid_t pid){
    char commande[100];

    sprintf(commande, "ps -p %d -o comm=", pid);
    FILE *fichier = popen(commande, "r");

    if (fichier == NULL) {
        perror("Erreur : recupNomPid : exécution de la commande");
        exit(EXIT_FAILURE);
    }

    char nom[100];
    fgets(nom, 100, fichier);
    pclose(fichier);
    return nom;
}
