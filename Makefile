NAME     := ircserv
BOT_NAME := ircBot
 
CXX      := c++
CXXFLAGS := -Wall -Wextra -Werror -std=c++98 -g -Iinclude -MMD -MP
 
SRCS := main.cpp \
		src/Server.cpp \
		src/Socket.cpp \
		src/Channel.cpp \
		src/Message.cpp \
		src/Parser.cpp \
		src/CommandRegistry.cpp \
		src/ACommand.cpp \
		src/Config.cpp \
		src/IRCException.cpp \
		src/ServerException.cpp \
		src/ClientException.cpp
 
OBJS := $(SRCS:.cpp=.o)
 
BOT_SRCS := src/BotBonus.cpp
BOT_OBJS := $(BOT_SRCS:.cpp=.o)
 
DEPS := $(OBJS:.o=.d) $(BOT_OBJS:.o=.d)
 
all: $(NAME)
 
$(NAME): $(OBJS)
	$(CXX) $(CXXFLAGS) $(OBJS) -o $(NAME)
 
%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@
 
bonus: all $(BOT_NAME)
 
$(BOT_NAME): $(BOT_OBJS)
	$(CXX) $(CXXFLAGS) $(BOT_OBJS) -o $(BOT_NAME)
 
clean:
	rm -rf obj/
	rm -f $(OBJS) $(BOT_OBJS) $(DEPS)
 
fclean: clean
	rm -f $(NAME) $(BOT_NAME)
 
re: fclean all
 
-include $(DEPS)
 
.PHONY: all bonus clean fclean re
 