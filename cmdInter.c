#include "necessaryBib.h"
#include "lastRV.h"
#include <readline/readline.h>
#include <readline/history.h>
#include "setword.h"

static char precRepTravail[PATH_MAX]="";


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
    
    char *path=construirePath();
    if(path==NULL){
        return 1;
    }
    printf("%s\n",path);

    free(path);
    return 0; // reussi
    
}

void majPrecRepTravail(){
    char *p=construirePath();
    sprintf(precRepTravail,"%s",p);
    free(p);
}



int cd(char *path){
    // eviter le cas ou si la premier appel de  commande de cd est cd - .
    if(strlen(precRepTravail)==0){
        majPrecRepTravail();
    }
    
    if(strlen(path)==0){
        path=getenv("HOME");
    }
    else
    if(strcmp(path,"-")==0){
        sprintf(path,"%s",precRepTravail);
    }
    // avant de se deplacer dans le targer rep j'enregistre mon adresse de rep de travail courant qui est devenue apres mon rep de travail precedent
    majPrecRepTravail();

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
void afficheLastVR(){
    if(valR==NULL){
        printf("?:aucune commande est exécuté\n ");
    }else{
        printf("%d\n",valR->v);
    }
}

void freelastVR(){
    free(valR);
}

int estCommandeInter(char *cmd){
    if(strcmp(cmd,"cd")==0 ||
    strcmp(cmd,"?")==0 ||
    strcmp(cmd,"pwd")==0){
        return 1;
    }
    return 0;
}
int main (int argc , char **argv){
    int n=0;
    while(n<3){
        char *s=readline("Entrer votre code : ");
        
        set_word *e=cons_index(s); // ensemble de mot de la commande
        if(estCommandeInter(e->names[0])){
            if(strcmp(e->names[0],"cd")==0){
                if(e->nbr>=2){
                    // cd ref ou cd -
                    majlastVR(cd(e->names[1]));
                }else{
                    // cd (sans parametre)
                    majlastVR(cd(""));
                }
            }else if(strcmp(e->names[0],"?")==0){
                afficheLastVR();
            }else if(strcmp(e->names[0],"pwd")==0){
                majlastVR(pwd());
            }
        
        }
        /*
        print_index(e);
        free_index(e); */
        free_index(e);
        free(s);
        n++;
    }

    freelastVR(valR);

}