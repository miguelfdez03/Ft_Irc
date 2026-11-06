//incluye esto en el .hpp

#define ERR_NONICKNAMEGIVEN(target)     (":" + getServerName() + " 431 " + (target) + " :No nickname given\r\n")
#define ERR_ERRONEUSNICKNAME(target, n) (":" + getServerName() + " 432 " + (target) + " " + (n) + " :Erroneous nickname\r\n")
#define ERR_NICKNAMEINUSE(target, n)    (":" + getServerName() + " 433 " + (target) + " " + (n) + " :Nickname is already in use\r\n")
