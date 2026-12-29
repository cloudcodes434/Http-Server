# Copyright (c) 2026 cloudcodes434
CXX      := g++
CXXFLAGS := -std=c++23 -Wextra -Wall

BUILD := build

GREEN := \033[0;32m
CYAN  := \033[0;36m
RED   := \033[0;31m
RESET := \033[0m

MAIN_HTTP_SRC := src/http-server.cc
MAIN_BIN      := $(BUILD)/http-server-output

SQLi_HTTP_SRC := tests/SQL-Http-server-test/SQLi-http-server-test.cc
SQLi_BIN      := $(BUILD)/sql-http-server

all: $(MAIN_BIN) $(SQLi_BIN)

.PHONY: all run run-sql clean

$(MAIN_BIN): $(BUILD)/http-server-output.o
	@printf "$(CYAN)[LINK]$(RESET) Linking http-server-output.o for the final executable file\n"
	$(CXX) $(BUILD)/http-server-output.o -o $(MAIN_BIN)
$(BUILD)/http-server-output.o: $(MAIN_HTTP_SRC)
	@printf "$(CYAN)[COMP]$(RESET) Creating build directory and compiling http-server-output to an object file\n"
	@mkdir -p $(BUILD)
	$(CXX) $(CXXFLAGS) -c $(MAIN_HTTP_SRC) -o $(BUILD)/http-server-output.o
$(SQLi_BIN): $(BUILD)/SQLi-http-server-output.o
	@printf "$(CYAN)[LINK]$(RESET) Linking SQLi-http-server object-file to final executable\n"
	$(CXX) $(BUILD)/SQLi-http-server-output.o -o $(SQLi_BIN)
$(BUILD)/SQLi-http-server-output.o: $(SQLi_HTTP_SRC)
	@printf "$(CYAN)[COMP]$(RESET) Compiling SQLi-Http-Server object-file\n"
	@mkdir -p $(BUILD)
	$(CXX) $(CXXFLAGS) -c $(SQLi_HTTP_SRC) -o $(BUILD)/SQLi-http-server-output.o
run: $(MAIN_BIN)
	@printf "$(GREEN)[EXECUTING]$(RESET) Executing main server . . .\n"
	./$(MAIN_BIN)
run-sql: $(SQLi_BIN)
	@printf "$(GREEN)[EXECUTING]$(RESET) Executing SQLi test server . . .\n"
	./$(SQLi_BIN)
clean:
	@printf "$(RED)[REMOVING]$(RESET) Removing build/ directory . . .\n"
	@rm -rf $(BUILD)
