#ifndef NUMERICREPLIES_HPP
# define NUMERICREPLIES_HPP

# include <string>

# define SERVER_NAME "ft_irc"

/*
** ═══════════════════════════════════════════════════════════════════════════ **
**                      RESPUESTAS NUMÉRICAS RFC 2812                          **
** ═══════════════════════════════════════════════════════════════════════════ **
** Formato canónico: ":<server_name> <code> <target> <params...> :<mensaje>\r\n"
*/

// Respuestas de bienvenida (Fase de Registro)
# define RPL_WELCOME(nick, prefix) \
	(std::string(":") + SERVER_NAME + " 001 " + (nick) + " :Welcome to the IRC Network " + (prefix) + "\r\n")

# define RPL_YOURHOST(nick) \
	(std::string(":") + SERVER_NAME + " 002 " + (nick) + " :Your host is " + SERVER_NAME + ", running version 1.0\r\n")

# define RPL_CREATED(nick) \
	(std::string(":") + SERVER_NAME + " 003 " + (nick) + " :This server was created today\r\n")

# define RPL_MYINFO(nick) \
	(std::string(":") + SERVER_NAME + " 004 " + (nick) + " " + SERVER_NAME + " 1.0 o itkol\r\n")

// Errores de Registro y Autenticación
# define ERR_NOSUCHNICK(client, nick) \
	(std::string(":") + SERVER_NAME + " 401 " + (client) + " " + (nick) + " :No such nick/channel\r\n")

# define ERR_NOSUCHCHANNEL(client, chan) \
	(std::string(":") + SERVER_NAME + " 403 " + (client) + " " + (chan) + " :No such channel\r\n")

# define ERR_NORECIPIENT(client) \
	(std::string(":") + SERVER_NAME + " 411 " + (client) + " :No recipient given\r\n")

# define ERR_NOTEXTTOSEND(client) \
	(std::string(":") + SERVER_NAME + " 412 " + (client) + " :No text to send\r\n")

# define ERR_UNKNOWNCOMMAND(client, cmd) \
	(std::string(":") + SERVER_NAME + " 421 " + (client) + " " + (cmd) + " :Unknown command\r\n")

# define ERR_NONICKNAMEGIVEN(client) \
	(std::string(":") + SERVER_NAME + " 431 " + (client) + " :No nickname given\r\n")

# define ERR_ERRONEUSNICKNAME(client, nick) \
	(std::string(":") + SERVER_NAME + " 432 " + (client) + " " + (nick) + " :Erroneous nickname\r\n")

# define ERR_NICKNAMEINUSE(client, nick) \
	(std::string(":") + SERVER_NAME + " 433 " + (client) + " " + (nick) + " :Nickname is already in use\r\n")

# define ERR_NOTONCHANNEL(client, chan) \
	(std::string(":") + SERVER_NAME + " 442 " + (client) + " " + (chan) + " :You're not on that channel\r\n")

# define ERR_NEEDMOREPARAMS(client, cmd) \
	(std::string(":") + SERVER_NAME + " 461 " + (client) + " " + (cmd) + " :Not enough parameters\r\n")

# define ERR_ALREADYREGISTRED(client) \
	(std::string(":") + SERVER_NAME + " 462 " + (client) + " :Unauthorized command (already registered)\r\n")

# define ERR_PASSWDMISMATCH(client) \
	(std::string(":") + SERVER_NAME + " 464 " + (client) + " :Password incorrect\r\n")

# define ERR_CANNOTSENDTOCHAN(client, chan) \
	(std::string(":") + SERVER_NAME + " 404 " + (client) + " " + (chan) + " :Cannot send to channel\r\n")

# define ERR_NOTREGISTERED(client) \
	(std::string(":") + SERVER_NAME + " 451 " + (client) + " :You have not registered\r\n")

# define ERR_CHANNELISFULL(client, chan) \
	(std::string(":") + SERVER_NAME + " 471 " + (client) + " " + (chan) + " :Cannot join channel (+l)\r\n")

# define ERR_BADCHANMASK(client, chan) \
	(std::string(":") + SERVER_NAME + " 476 " + (client) + " " + (chan) + " :Bad Channel Mask\r\n")

# define ERR_INVITEONLYCHAN(client, chan) \
	(std::string(":") + SERVER_NAME + " 473 " + (client) + " " + (chan) + " :Cannot join channel (+i)\r\n")

# define ERR_BADCHANNELKEY(client, chan) \
	(std::string(":") + SERVER_NAME + " 475 " + (client) + " " + (chan) + " :Cannot join channel (+k)\r\n")

# define RPL_NAMREPLY(client, chan, names) \
	(std::string(":") + SERVER_NAME + " 353 " + (client) + " = " + (chan) + " :" + (names) + "\r\n")

# define RPL_ENDOFNAMES(client, chan) \
	(std::string(":") + SERVER_NAME + " 366 " + (client) + " " + (chan) + " :End of /NAMES list.\r\n")

# define ERR_CHANOPRIVSNEEDED(client, chan) \
	(std::string(":") + SERVER_NAME + " 482 " + (client) + " " + (chan) + " :You're not channel operator\r\n")

#endif

