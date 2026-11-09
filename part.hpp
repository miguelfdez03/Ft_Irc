#define ERR_NOSUCHCHANNEL(target, chan) (":" + getServerName() + " 403 " + (target) + " " + (chan) + " :No such channel\r\n")
#define ERR_NOTONCHANNEL(target, chan)  (":" + getServerName() + " 442 " + (target) + " " + (chan) + " :You're not on that channel\r\n")
