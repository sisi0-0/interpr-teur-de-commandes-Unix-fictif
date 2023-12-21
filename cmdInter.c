#include "cmdInter.h"
#include "job.h"

char *precRepTravail;
char *repCourant;

// construit le path du répertoire courant

char * nom_repertoire_courant(char *courant){

    struct stat st1,st2;
    lstat(courant,&st1);

    char tmp[PATH_MAX];
    strcpy(tmp,courant);
    strcat(tmp,"/..");

    char *nomc=malloc(100);
    if(nomc==NULL){
        return nomc;
    }
    nomc[0]='\0';

    DIR *dirp=opendir(tmp);
    struct dirent *entry;
    char ref[2*PATH_MAX];
    
    while((entry=readdir(dirp))){
        sprintf(ref,"%s/%s",tmp,entry->d_name);
        lstat(ref,&st2);
        if(st1.st_ino==st2.st_ino && st1.st_dev==st2.st_dev){
            break;
        }
    }
    strcat(nomc,entry->d_name);
    closedir(dirp);
    return nomc; 
}

// vérifie si le chemin passer en argument est celui du dossier racine ou non
int estRacine(char *courant){
    struct stat stracine,stcourant;
    if(lstat("/",&stracine)!=0){
        perror("estRacine");
        exit(1);
    }
    if(lstat(courant,&stcourant)!=0){
        perror("estRacine");
        exit(1);
    }
    
    if(stracine.st_ino==stcourant.st_ino){
        return 1;
    }
    return 0;

}


int  process_dir(char * courant,char *path){
    if(estRacine(courant)){
        return 0;
    }

    char tmp[PATH_MAX];
    strcpy(tmp,courant);

    strcat(courant,"/..");
   
    if(process_dir(courant,path)==1){
        return 1;
    }

    strcat(path,"/");
    char *nomc=nom_repertoire_courant(tmp);
    if(nomc==NULL){
        return 1;
    }
    strcat(path,nomc);
    free(nomc);   
    return 0;
    
}

//construit le chemin courant
char *construirePath(){

    char *courant=malloc(PATH_MAX*sizeof(char));
    char * path=malloc(PATH_MAX*sizeof(char));
    if(courant==NULL || path==NULL){
        return NULL; 
    }

    sprintf(courant,".");
    path[0]='\0';

    if(process_dir(courant,path)==1){
        return NULL;
    }
    free(courant);
    return path;
}


// fonction pwd

int pwd(){
    if(repCourant==NULL){
        repCourant=construirePath();
        if(repCourant==NULL){
            return 1;
        }
    }
    printf("%s\n",repCourant);
    return 0;
    
}

// permet de mettre à jour le dernier répertoire de travail
void majPrecRepTravail(){
    if(precRepTravail==NULL){
        precRepTravail=malloc(PATH_MAX);
        assert(precRepTravail!=NULL);
    }
    sprintf(precRepTravail,"%s",repCourant);
}


// commande cd

int cd(char *path){
    int vr=0;
    char tmp[PATH_MAX]="";
    sprintf(tmp,"%s",path);

    if(precRepTravail==NULL){
        majPrecRepTravail();
    }
    if(path==NULL){
        char *s=getenv("HOME");
        sprintf(tmp,"%s",s);
    }
    else
    if(strcmp(path,"-")==0){
        sprintf(tmp,"%s",precRepTravail);
    }
    
    majPrecRepTravail();

    if(chdir(tmp)!=0){
        perror("cd");
        vr=1;
    }else{
        majrepcourant();
    }
    return vr;
}

// permet de mettre à jour le path du répertoire courant

void majrepcourant(){
    if(repCourant!=NULL){
        free(repCourant);
    }
    repCourant=construirePath();
}

// vérifie si l'argument est un nombre
int estUnNombre(char *s){
    for(size_t i=0;s[i]!='\0';i++){
        if(!isdigit(s[i])){
            return 0;
        }
    }
    return 1;
}
/*int myexit(char *val){
    if(estUnNombre(val)){
            int vr=atoi(val);
            return vr;
        }else{
            return 1;
    }
    
}*/

int myexit(int r,int *stop){
	/*un_tour_au_jobtab();*/
	recupEtat();
	if(globalJobs==NULL ||   globalJobs->nbJobs==globalJobs->nbJobsDone){
		*(stop)=1;
		return r;
	}else{
		*(stop)=0;
		printf("des jobs en cours d'exécution\n");
		return 1;
	}
}

// fonction qui vérifie la nature des commandes utilisé
int estCommandeInter(char *cmd){
    if(strcmp(cmd,"cd")==0 || strcmp(cmd, "jobs")==0 ||
    strcmp(cmd,"?")==0 || strcmp(cmd, "kill")==0 ||
    strcmp(cmd,"pwd")==0 || strcmp(cmd,"exit")==0){
        return 1;
    }
    return 0;
}

