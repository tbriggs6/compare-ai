                                                                    
                                            
                                              

REPO_ROOT ?= ../..
MODULES   = $(REPO_ROOT)/modules
CFLAGS   ?= -g -Wall -I$(MODULES)/config -I$(MODULES)/messenger -I$(MODULES)/command

all: message_struct_test

message_struct_test: message_struct_test.c
	$(CC) $(CFLAGS) -o $@ $<

clean:
	rm -f message_struct_test message_struct_test.o

.PHONY: all clean
