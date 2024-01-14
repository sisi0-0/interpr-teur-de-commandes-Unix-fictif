#include <unistd.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <sys/wait.h>

int main(int argc, char const *argv[])
{   
    pid_t pidfils=0;
    puts("pere");
    if ((pidfils=fork())==0){
        if(fork()==0){
            puts("fils fils");
            execlp("sleep", "sleep", 1000, NULL );
        }
        puts("fils");
        printf("le pere du fils : %d\n", getppid());
        while (1);
        
        exit(0);
    }
    if (fork()==0){
        if(fork()==0){
            execlp("sleep", "sleep", 1000, NULL );
        }
        execlp("sleep", "sleep", "1" ,NULL);
    }
    
    //wait(NULL);
    printf("pid pere : %d\n", getpid());
    printf("pid fils : %d \n", pidfils);
    while (1);
    
    return 0;
}
