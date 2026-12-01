NAME        := ircserv
BOT_NAME    := ircBot
BOT_DIR     := bot_bonus

HOST        := 127.0.0.1
PORT        := 6667
PASSWORD    := secret
SERVER_NAME := irc.local

SERVER_ARGS  = $(PORT) '$(PASSWORD)'

BOT_VARS     = NAME=$(BOT_NAME) HOST=$(HOST) PORT=$(PORT) PASSWORD='$(PASSWORD)'

CXX         := c++
CXXFLAGS    := -Wall -Wextra -Werror -std=c++98 -g -Iinclude

ifneq ($(strip $(SERVER_NAME)),)
CXXFLAGS    += -DSERVER_NAME='"$(SERVER_NAME)"'
endif

SRCS := main.cpp \
		src/Server.cpp \
		src/Socket.cpp \
		src/Channel.cpp \
		src/Message.cpp \
		src/Parser.cpp \
		src/ACommand.cpp \
		src/CommandRegistry.cpp \
		src/Config.cpp \
		src/IRCException.cpp \
		src/ServerException.cpp \
		src/ClientException.cpp

HDRS    := $(wildcard include/*.hpp)

OBJ_DIR := obj
OBJS    := $(addprefix $(OBJ_DIR)/,$(SRCS:.cpp=.o))

all: $(NAME)

$(NAME): $(OBJS)
	$(CXX) $(CXXFLAGS) $(OBJS) -o $(NAME)

$(OBJ_DIR)/%.o: %.cpp $(HDRS)
	@mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

runv: all
	valgrind ./$(NAME) $(SERVER_ARGS)

bonus: all
	$(MAKE) -C $(BOT_DIR) $(BOT_VARS)

run: all
	./$(NAME) $(SERVER_ARGS)

run_bot:
	$(MAKE) -C $(BOT_DIR) run $(BOT_VARS)

clean:
	rm -rf $(OBJ_DIR)
	$(MAKE) -C $(BOT_DIR) clean $(BOT_VARS)

fclean: clean
	rm -f $(NAME)
	$(MAKE) -C $(BOT_DIR) fclean $(BOT_VARS)

re: fclean all

.PHONY: all bonus run run_bot clean fclean re