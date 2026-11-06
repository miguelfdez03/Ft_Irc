#define ERR_BADCHANMASK(target, chan)   (":" + getServerName() + " 476 " + (target) + " " + (chan) + " :Bad Channel Mask\r\n")
#define ERR_INVITEONLYCHAN(target, chan)(":" + getServerName() + " 473 " + (target) + " " + (chan) + " :Cannot join channel (+i)\r\n")
#define ERR_BADCHANNELKEY(target, chan) (":" + getServerName() + " 475 " + (target) + " " + (chan) + " :Cannot join channel (+k)\r\n")
#define ERR_CHANNELISFULL(target, chan) (":" + getServerName() + " 471 " + (target) + " " + (chan) + " :Cannot join channel (+l)\r\n")
