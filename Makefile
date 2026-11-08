NAME		= ircserv

CXX			= c++
CXXFLAGS	= -Wall -Wextra -Werror -std=c++98 -Iincludes

SRC_DIR		= src
OBJ_DIR		= obj

SRCS		= $(SRC_DIR)/main.cpp \
			  $(SRC_DIR)/CodeUtils.cpp \
			  $(SRC_DIR)/Client.cpp \
			  $(SRC_DIR)/Channel.cpp \
			  $(SRC_DIR)/server/Server.cpp \
			  $(SRC_DIR)/server/ServerNetwork.cpp \
			  $(SRC_DIR)/server/ServerIO.cpp \
			  $(SRC_DIR)/server/ServerDispatch.cpp \
			  $(SRC_DIR)/commands/cmd_registration.cpp \
			  $(SRC_DIR)/commands/cmd_connection.cpp \
			  $(SRC_DIR)/commands/cmd_channel.cpp \
			  $(SRC_DIR)/commands/cmd_message.cpp \
			  $(SRC_DIR)/commands/cmd_topic.cpp \
			  $(SRC_DIR)/commands/cmd_invite.cpp \
			  $(SRC_DIR)/commands/cmd_kick.cpp \
			  $(SRC_DIR)/commands/cmd_mode.cpp

OBJS		= $(patsubst $(SRC_DIR)/%.cpp, $(OBJ_DIR)/%.o, $(SRCS))

all: $(NAME)

$(NAME): $(OBJS)
	$(CXX) $(CXXFLAGS) $(OBJS) -o $(NAME)

$(OBJ_DIR)/%.o: $(SRC_DIR)/%.cpp
	mkdir -p $(dir $@)
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -rf $(OBJ_DIR)

fclean: clean
	rm -f $(NAME)

re: fclean all

.PHONY: all clean fclean re
