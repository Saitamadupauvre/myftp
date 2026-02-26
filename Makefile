NAME        = myftp
TEST_NAME   = unit_tests

CXX         = g++
CXXFLAGS    = -Wall -Wextra -std=c++20 -Iinclude
LDFLAGS     = -lcriterion

SRC_DIR     = src
TEST_DIR    = tests
OBJ_DIR     = obj

SRC         = $(SRC_DIR)/fork/ProcessManager.cpp\
			  $(SRC_DIR)/parser/Parser.cpp\
			  $(SRC_DIR)/parser/CommandParser.cpp\
			  $(SRC_DIR)/poll/PollManager.cpp\
			  $(SRC_DIR)/socket/Socket.cpp\
			  $(SRC_DIR)/server/command/CommandHandler.cpp\
			  $(SRC_DIR)/server/command/TransferCommand.cpp\
			  $(SRC_DIR)/server/command/OtherCommand.cpp\
			  $(SRC_DIR)/server/command/LoginCommand.cpp\
			  $(SRC_DIR)/server/command/FileActionCommand.cpp\
			  $(SRC_DIR)/server/Server.cpp\
			  $(SRC_DIR)/main.cpp
SRC_NO_MAIN = $(filter-out $(SRC_DIR)/main.cpp, $(SRC))

TEST_SRC    = $(wildcard $(TEST_DIR)/*.cpp)

OBJ         = $(SRC:$(SRC_DIR)/%.cpp=$(OBJ_DIR)/%.o)
OBJ_NO_MAIN = $(SRC_NO_MAIN:$(SRC_DIR)/%.cpp=$(OBJ_DIR)/%.o)
TEST_OBJ    = $(TEST_SRC:$(TEST_DIR)/%.cpp=$(OBJ_DIR)/test_%.o)

all: $(NAME)

$(NAME): $(OBJ)
	$(CXX) $(CXXFLAGS) $^ -o $@

test_run: $(TEST_NAME)
	./$(TEST_NAME)

$(TEST_NAME): $(OBJ_NO_MAIN) $(TEST_OBJ)
	$(CXX) $(CXXFLAGS) $^ -o $@ $(LDFLAGS)

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.cpp | $(OBJ_DIR)
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(OBJ_DIR)/test_%.o: $(TEST_DIR)/%.cpp | $(OBJ_DIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

$(OBJ_DIR):
	mkdir -p $(OBJ_DIR)

clean:
	rm -rf $(OBJ_DIR)

fclean: clean
	rm -f $(NAME) $(TEST_NAME)

re: fclean all
