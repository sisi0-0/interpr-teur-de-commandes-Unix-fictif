#include "necessaryBib.h"
#include "lastRV.h"



char * nom_repertoire_courant(char *courant){

    struct stat st1,st2; // st1 pour savoir inoeud de repertoire courant , et st2 pour  parcourir les fichiers de dossier parents pour trouver le nom du repertoire courant
    stat(courant,&st1);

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
        stat(ref,&st2);
        if(st1.st_ino==st2.st_ino){
            break;
        }
    }
    strcat(nomc,entry->d_name);
    closedir(dirp);
    return nomc; 
}

int estRacine(char *courant){
    struct stat stracine,stcourant;
    if(stat("/",&stracine)!=0){
        perror("estRacine");
        exit(1);
    }
    if(stat(courant,&stcourant)!=0){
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



int pwd(){

    char *courant=malloc(PATH_MAX*sizeof(char));
    char * path=malloc(PATH_MAX*sizeof(char));
    if(courant==NULL || path==NULL){
        return 1; //echec
    }

    sprintf(courant,".");
    path[0]='\0';


    if(process_dir(courant,path)==1){
        return 1;
    }

    printf("%s\n",path);

    free(courant);
    free(path);
    return 0; // reussi
    
}

int cd(char *path){
    if(chdir(path)!=0){
        perror("cd");
        return 1; //echec
    }
    
    return 0; //reussi
}

int majlastVR(int v){
   if(valR==NULL){
    valR=malloc(sizeof(lastRV));
    if(valR==NULL){
        return 1;
    }
   }
   valR->v=v;
   return 0;
}
void freelastVR(){
    free(valR);
}

int main (int argc , char **argv){
    int v=cd("..");
    majlastVR(v);
    printf("%p : %d\n",valR,valR->v);
    v=pwd();
    majlastVR(v);

    printf("%p : %d\n",valR,valR->v);

    freelastVR();
    

}