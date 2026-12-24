# Copyright (c) 2026 cloudcodes434
CXX      := g++
CXXFLAGS := -std=c++23 -Wextra -Wall

BUILD := build
SRC   := src/http-server.cc

GREEN := \033[0;32m
CYAN  := \033[0;36m
RED   := \033[0;31m
RESET := \033[0m

.PHONY: run clean

$(BUILD)/http-server-output: $(BUILD)/http-server-output.o
	@printf "$(CYAN)[LINK]$(RESET) Linking http-server-output.o for the final executable file\n"
	$(CXX) $(BUILD)/http-server-output.o -o $(BUILD)/http-server-output

$(BUILD)/http-server-output.o: $(SRC)
	@printf "$(CYAN)[COMP]$(RESET) Creating build directory and compiling http-server-output to an object file\n"
	mkdir -p $(BUILD)
	$(CXX) $(CXXFLAGS) -c $(SRC) -o $(BUILD)/http-server-output.o

run: $(BUILD)/http-server-output
	@printf "$(GREEN)[EXECUTING]$(RESET) Executing the program . . .\n"
	proxychains ./$(BUILD)/http-server-output

clean:
	@printf "$(RED)[REMOVING]$(RESET) Removing build/ directory . . .\n"
	@rm -rf $(BUILD)
