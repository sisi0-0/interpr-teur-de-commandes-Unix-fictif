#include <sys/types.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdlib.h>
#include <stdio.h>
#include <string.h>

int main(int argc, char const *argv[])
{   
    pid_t pidfils=0;
    puts("pere");
    if ((pidfils=fork())==0){
        puts("fils");
        exit(0);
    }
    printf("pid pere : %d\n", getpid());
    printf("pid fils : %d \n", pidfils);
    while (1);
    
    return 0;
}
