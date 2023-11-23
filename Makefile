CC=gcc
CFLAGS=-Wall
DEBUG= -g
DEPS=lastRV.h necessaryBib.h
OBJET=cmdInter.o lastRV.o necessaryBib.o
EXEC= cmdInter

  
all :$(EXEC)
%.o:%.c $(DEPS)
	$(CC) $(DEBUG) $(CFLAGS) -c $<
source : $(OBJET)
		$(CC) $(DEBUG) $(CFLAGS) -o $@ $^
clean :
	rm -rf $(EXEC) *.o