
#include "setword.h"



//donne le nombre de mot qui constitue le chemin 
int nbr_names(const char *path){
  int nbr=0;
  int len=0;
  for(size_t i=0;path[i]!='\0';i++){
    if(path[i]!=' '){
      len++;
    }else{
      if(len>0){
	      nbr++;
	      len=0;
      }
    }
  }
  if(len>0){
    return nbr+1;
  }
  //printf("nbr : %d\n",nbr);
  return nbr;
  
}
// fonction qui sert à récupérer le nom suivant présent dans le chemin

char *next_name(char *path){
 
  
  for(size_t i=0;path[i]!='\0';i++){
    if(path[i]!=' ') {

      return path+i;
    }
    
  }
  return NULL;
}
// compte la longueur d'un nom sans le /

int name_len( char *path){
  int nbr=0;
  for(size_t i=0;path[i]!='\0';i++){
    if(path[i]==' ') break;
    nbr++;
  }
  return nbr;
}


// permet d'extraire un mot d'une chaine de caractère 


char *extract_name(char *w,int *pl){
  *pl = name_len(w);
  if(name_len(w)==0){
	return NULL;
  }
  char *ext = malloc(*pl + 1);
  //printf("extract 63 alloué une adresse %p\n",ext);
  memmove(ext, w, *pl);
  ext[*pl] = '\0';
  return ext;
}

// libère la mémoire de la structure path_index


void free_index(set_word *pi){
	//printf("entreer dans free_index\n");
	//printf("liberer %p\n",pi);
  for (int i =0;i< (pi->nbr+1);i++){
	//printf("liberer free_index %p\n",pi->names[i]);
    free(pi->names[i]);
  }
  free(pi->names);
  free(pi);

}
// afficher les informations de la structure path_index

void print_index(set_word *pi){
  printf("pi a %d mot(s): \n",pi->nbr);
  for(size_t i=0;i<pi->nbr;i++){
    printf("%zu : %s\n",i+1,pi->names[i]);
  }
  
}

// permet de créer et initialiser la structure path_index , à partir d'un chemin


set_word *cons_index(const char *s){

  set_word *pi=malloc(sizeof(set_word));
  
  pi->nbr=nbr_names(s);
  //printf("pi->nbr : %d\n",pi->nbr);
  pi->names=malloc(((pi->nbr)+1)*sizeof(char *));
  
  int l=0;
  char *tmp=(char*)s;
  for(size_t i=0;i<pi->nbr;i++){
    tmp=next_name(tmp+l);
    pi->names[i]=extract_name(tmp,&l);
  }
  pi->names[pi->nbr]=NULL;
  return pi;
  
}
// donne la longueur total d'un chemin stocker dans p->names sans compter les / qui les sépares

size_t len_path(set_word *p){
	//if(p==NULL){ printf("le probleme de pointeur \n");}
  size_t l=0;
  //int y=p->nbr;
  //printf("%d\n",y);
  for(size_t i=0;i<p->nbr;i++){
	//printf("%ld\n",i);
    l+=strlen(p->names[i]);
  }
  return l;
}
// fonction récupere les elements de deb à fin(exclu) du src.names 
// ,les recopier dans un nouvelle set_word et retourner 
set_word *truncSet(set_word *src,size_t nb){

  //creer le nouveau set_word qui contient nb premiers element de src.
  if(nb==0){
	return NULL;
  }
  set_word *newS=malloc(sizeof(set_word));
  assert(newS!=NULL);
  newS->nbr=nb;
  newS->names=malloc(sizeof(char*)*(nb+1));

  for(size_t i=0;i<nb;i++){
    newS->names[i]=malloc(strlen(src->names[i])+1);
	sprintf(newS->names[i],"%s",src->names[i]);
  }
  newS->names[nb]=NULL;
  return newS;

}

// convertion des données dans p->names en chaine de caractères 

char *toString(set_word *p){

  char *s=malloc(len_path(p)+p->nbr+5);
  assert(s!=NULL);

  s[0]='\0';
  for(size_t i=0;i<p->nbr;i++){
    strcat(s,p->names[i]);
    if(i!=p->nbr-1){
      strcat(s," ");
    }
    
  }
  //printf("la copie string %s\n",s);
  return s;
  
}
set_word* copie_set(set_word * cmd){
	char *s=toString(cmd);
	set_word * copie=cons_index(s);
	free(s);
	return copie;
}