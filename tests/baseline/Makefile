                                                                         
                                            
                                                                  

TOP ?= ../..
STUBS = $(TOP)/tests/baseline/stubs
MODULES = $(TOP)/modules
CONFIG = $(MODULES)/config
COMMAND = $(MODULES)/command

                                                                 
                                                   
INC = -I$(STUBS) -I$(CONFIG) -I$(COMMAND) -I$(TOP) -I$(MODULES)
CFLAGS = -Wall -Wextra -g -DTESTS $(INC)

                   
TEST_OBJS = main.o test_message_sensor.o test_config.o test_command.o config_io_stub.o messenger_stub.o
                                               
CONFIG_OBJ = config.o
COMMAND_OBJ = command.o

.PHONY: all clean run

all: run_baseline_tests

run_baseline_tests: $(TEST_OBJS) $(CONFIG_OBJ) $(COMMAND_OBJ)
	$(CC) $(CFLAGS) -o $@ $^

                                     
main.o: main.c test_runner.h
	$(CC) $(CFLAGS) -c $(TOP)/tests/baseline/main.c -o $@

test_message_sensor.o: test_message_sensor.c test_runner.h
	$(CC) $(CFLAGS) -c $(TOP)/tests/baseline/test_message_sensor.c -o $@

test_config.o: test_config.c test_runner.h
	$(CC) $(CFLAGS) -c $(TOP)/tests/baseline/test_config.c -o $@

test_command.o: test_command.c test_runner.h
	$(CC) $(CFLAGS) -c $(TOP)/tests/baseline/test_command.c -o $@

config_io_stub.o: config_io_stub.c
	$(CC) $(CFLAGS) -c $(TOP)/tests/baseline/config_io_stub.c -o $@

messenger_stub.o: messenger_stub.c
	$(CC) $(CFLAGS) -c $(TOP)/tests/baseline/messenger_stub.c -o $@

                                                                                                               
config.o: $(CONFIG)/config.c
	$(CC) $(CFLAGS) -c $(CONFIG)/config.c -o $@

                                                                               
command.o: $(COMMAND)/command.c
	$(CC) $(CFLAGS) -c $(COMMAND)/command.c -o $@

run: run_baseline_tests
	./run_baseline_tests

clean:
	rm -f $(TEST_OBJS) $(CONFIG_OBJ) $(COMMAND_OBJ) run_baseline_tests
	@echo "Clean done."
