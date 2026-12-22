CC = gcc
CFLAGS = -Wall -Wextra -I$(INC) -I$(TEST)
LDFLAGS =
LDLIBS =

NAME	=	main
BIN = bin
INC = inc
OBJ = obj
TEST_OBJ = $(OBJ)/test
SRC = src
TEST = tests
UNITY = $(TEST)/unity

EXEC = $(BIN)/$(NAME)
EXEC_TEST = $(BIN)/test_runner

MAIN_SRC = $(SRC)/main.c
LIB_SRCS = $(filter-out $(MAIN_SRC), $(wildcard $(SRC)/*.c))
TEST_SRCS = $(wildcard $(TEST)/*.c)
UNITY_SRC = $(wildcard $(UNITY)/unity.c)

# Normal Build Objects -> obj/
MAIN_OBJ = $(patsubst $(SRC)/%.c,$(OBJ)/%.o,$(MAIN_SRC))
LIB_OBJS = $(patsubst $(SRC)/%.c,$(OBJ)/%.o,$(LIB_SRCS))

# Teest Build Objects -> obj/test/
TEST_LIB_OBJS = $(patsubst $(SRC)/%.c,$(TEST_OBJ)/%.o, $(LIB_SRCS))
TEST_OBJS = $(patsubst $(TEST)/%.c,$(TEST_OBJ)/%.o,$(TEST_SRCS))
UNITY_OBJ = $(TEST_OBJ)/unity.o

DEPS = $(MAIN_OBJ:.o=.d) $(LIB_OBJS:.o=.d) $(TEST_LIB_OBJS:.o=.d) $(TEST_OBJS:.o=.d) $(UNITY_OBJ:.o=.d)

all: $(EXEC)

# Link main executable
$(EXEC): $(MAIN_OBJ) $(LIB_OBJS) | $(BIN)
	$(CC) $(LDFLAGS) $^ $(LDLIBS) -o $@

# Link test executable
$(EXEC_TEST): $(TEST_OBJS) $(TEST_LIB_OBJS) $(UNITY_OBJ) | $(BIN)
	$(CC) $(LDFLAGS) $^ $(LDLIBS) -o $@

# Compile src/ files
$(OBJ)/%.o: $(SRC)/%.c | $(OBJ)
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

# Compile src/ files for tests
$(TEST_OBJ)/%.o: $(SRC)/%.c | $(TEST_OBJ)
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

# Compile tests/ files
$(TEST_OBJ)/%.o: $(TEST)/%.c | $(TEST_OBJ)
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

# Compile Unity
$(UNITY_OBJ): $(UNITY_SRC) | $(TEST_OBJ)
	$(CC) $(CFLAGS) -MMD -MP -c $< -o $@

# Create output directories if missing
$(BIN) $(OBJ) $(TEST_OBJ):
	mkdir -p $@

run: $(EXEC)
	./$<

test: CFLAGS += -fsanitize=undefined -g -I$(UNITY)
test: LDFLAGS += -fsanitize=undefined
test: $(EXEC_TEST)
	leaks -atExit -- ./$<

clean:
	@rm -rf $(BIN) $(OBJ)

watch:
	find $(SRC) $(INC) $(TEST) -type f | entr -c make test

-include $(DEPS)

.PHONY: all run test watch clean
