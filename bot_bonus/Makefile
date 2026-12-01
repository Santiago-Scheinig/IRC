NAME     = BotBonus

CXX      = c++
CXXFLAGS = -Wall -Wextra -Werror -std=c++98

HOST     ?= 127.0.0.1
PORT     ?= 6667
PASSWORD ?= secret

SRCS     = BotBonus.cpp DccSender.cpp
HDRS     = $(SRCS:.cpp=.hpp)

OBJ_DIR  = obj
OBJS     = $(addprefix $(OBJ_DIR)/,$(SRCS:.cpp=.o))

all: $(NAME)

$(NAME): $(OBJS)
	$(CXX) $(CXXFLAGS) $(OBJS) -o $(NAME)

$(OBJ_DIR)/%.o: %.cpp $(HDRS)
	@mkdir -p $(OBJ_DIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

run: $(NAME)
	@mkdir -p botfiles
	./$(NAME) $(HOST) $(PORT) '$(PASSWORD)'

clean:
	rm -rf $(OBJ_DIR)

fclean: clean
	rm -f $(NAME)

re: fclean all

.PHONY: all run clean fclean re