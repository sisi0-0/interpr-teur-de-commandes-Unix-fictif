#include "cmdInter.h"
#include <linux/limits.h>

char *precRepTravail;
char *repCourant;

char * nom_repertoire_courant(char *courant){

    struct stat st1,st2; // st1 pour savoir inoeud de repertoire courant , et st2 pour  parcourir les fichiers de dossier parents pour trouver le nom du repertoire courant
    lstat(courant,&st1);

    char tmp[PATH_MAX]; // une copie de de courant  pour ne pas modifier la valeur de courant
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
        //printf("%s\n",ref);
        lstat(ref,&st2);
        if(st1.st_ino==st2.st_ino && st1.st_nlink==st2.st_nlink){
            break;
        }
    }
    strcat(nomc,entry->d_name);
    closedir(dirp);
    return nomc; 
}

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
        return 1; // Vrai
    }
    return 0; //False

}
int  process_dir(char * courant,char *path){

    
    //si c'est racine j'arrete 
    if(estRacine(courant)){
        return 0;
       
    }

    char tmp[PATH_MAX];
    strcpy(tmp,courant);

    //si c'est pas racine je vais au repertoire parent puis je vais un appel recursive pour arriver jusqu'à parent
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

void majPrecRepTravail(){
    if(precRepTravail==NULL){
        precRepTravail=malloc(PATH_MAX);
        assert(precRepTravail!=NULL);
        
    }
    sprintf(precRepTravail,"%s",repCourant);
}



int cd(char *path){
    // eviter le cas ou si la premier appel de  commande de cd est cd - .
    int vr=0;
    char tmp[PATH_MAX]="";
    sprintf(tmp,"%s",path);

    if(precRepTravail==NULL){
        majPrecRepTravail();
    }
    // si j'ai cd 
    if(path==NULL){
        char *s=getenv("HOME");
        sprintf(tmp,"%s",s);
    }
    else
    if(strcmp(path,"-")==0){
        sprintf(tmp,"%s",precRepTravail);
    }
    // avant de se deplacer dans le targer rep 
    //j'enregistre mon adresse de rep de travail courant 
    //qui est devenue apres mon rep de travail precedent
    majPrecRepTravail();

   /*if(strcmp(path,"-")==0){
        printf("apres majPrecTravail valeur de path avec cd - :%s\n",tmp);
    }
*/  
    //printf("valeur de path donné en argument %s avant chdir\n",tmp);
    if(chdir(tmp)!=0){
        perror("cd");
        vr=1;
    }else{
        /*getcwd(tmp,PATH_MAX);
        printf("la variable environnement pwd %s apres chdir\n",tmp);*/
        majrepcourant();
    }
    return vr;
}



void majrepcourant(){
    // comme contruirePath retourne une adresse memoire alloué 
    //qui strocker la ref absolue de repertoire de travail courant 
    //donc il est imperativement que si on fait une maj ,il faut liberer la memoire allouée auparavant.
    if(repCourant!=NULL){
        free(repCourant);
    }
    repCourant=construirePath();
}
int estUnNombre(char *s){
    for(size_t i=0;s[i]!='\0';i++){
        if(!isdigit(s[i])){
            return 0;
        }
    }
    return 1;
}
int myexit(char *val){
    if(estUnNombre(val)){
            int vr=atoi(val);
            //majlastVR(vr);
            //printf("exit %d\n",vr);
            return vr;
        }else{
            return 1;
    }
    
}


int estCommandeInter(char *cmd){
    if(strcmp(cmd,"cd")==0 ||
    strcmp(cmd,"?")==0 ||
    strcmp(cmd,"pwd")==0 || strcmp(cmd,"exit")==0){
        return 1;
    }
    return 0;
}

