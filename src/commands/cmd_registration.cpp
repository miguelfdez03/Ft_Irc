#include "Server.hpp"

void	Server::handlePass(Client &client, const std::string &params)
{
	std::string target = client.getNickname().empty() ? "*" : client.getNickname();

	if (client.isRegistered())
	{
		sendToClient(client.getFd(), ERR_ALREADYREGISTRED(target));
		return ;
	}

	if (params.empty())
	{
		sendToClient(client.getFd(), ERR_NEEDMOREPARAMS(target, "PASS"));
		return ;
	}

	// Extraer el argumento de contraseña (descartar prefijo ':' si lo tiene)
	std::string pass = params;
	size_t space = pass.find(' ');
	if (space != std::string::npos)
		pass = pass.substr(0, space);
	if (!pass.empty() && pass[0] == ':')
		pass = pass.substr(1);

	if (pass != _password)
	{
		sendToClient(client.getFd(), ERR_PASSWDMISMATCH(target));
		client.setPasswordVerified(false);
		return ;
	}

	client.setPasswordVerified(true);
	DEBUG_LOG("Client fd=" << client.getFd() << ": Password verified successfully");
	_checkRegistration(client);
}

/*
** ═══════════════════════════════════════════════════════════════════════════ **
**                  GESTIÓN DE REGISTRO Y COMANDOS DE CANAL                   **
** ═══════════════════════════════════════════════════════════════════════════ **
*/

void	Server::_checkRegistration(Client &client)
{
	if (client.isRegistered())
		return ;
	if (client.hasPassword() && !client.getNickname().empty() && !client.getUsername().empty())
	{
		client.setRegistered(true);
		std::string nick = client.getNickname();
		sendToClient(client.getFd(), RPL_WELCOME(nick, client.getPrefix()));
		sendToClient(client.getFd(), RPL_YOURHOST(nick));
		sendToClient(client.getFd(), RPL_CREATED(nick));
		sendToClient(client.getFd(), RPL_MYINFO(nick));
		DEBUG_LOG("Client fd=" << client.getFd() << " registered successfully as " << nick);
	}
}

void	Server::handleNick(Client &client, const std::string &params)
{
	std::vector<std::string> p = parseParams(params);
	if (p.empty() || p[0].empty())
	{
		sendToClient(client.getFd(), ERR_NONICKNAMEGIVEN(client.getNickname().empty() ? "*" : client.getNickname()));
		return ;
	}
	std::string newNick = p[0];

	// Validar nick (RFC 2812): máx. 9 chars, no empieza por dígito/'-', solo chars permitidos
	bool validNick = (newNick.size() <= 9 && !std::isdigit(static_cast<unsigned char>(newNick[0])) && newNick[0] != '-');
	for (size_t i = 0; validNick && i < newNick.size(); ++i)
	{
		char c = newNick[i];
		if (!std::isalnum(static_cast<unsigned char>(c)) && std::string("[]\\`_^{|}-").find(c) == std::string::npos)
			validNick = false;
	}
	if (!validNick)
	{
		sendToClient(client.getFd(), ERR_ERRONEUSNICKNAME(client.getNickname().empty() ? "*" : client.getNickname(), newNick));
		sendToClient(client.getFd(), ":" + getServerName() + " NOTICE " + (client.getNickname().empty() ? "*" : client.getNickname())
			+ " :*** Invalid Nickname. Rules: max 9 chars, cannot start with a digit or '-', only letters, digits and []\\`_^{|}-\r\n");
		return ;
	}
	// Mismo nick que el actual: no hay nada que cambiar (evita un NICK redundante)
	if (client.getNickname() == newNick)
		return ;
	if (isNickTaken(newNick))
	{
		sendToClient(client.getFd(), ERR_NICKNAMEINUSE(client.getNickname().empty() ? "*" : client.getNickname(), newNick));
		return ;
	}

	std::string oldPrefix = client.getPrefix();
	client.setNickname(newNick);

	if (client.isRegistered())
	{
		std::string notify = ":" + oldPrefix + " NICK :" + newNick + "\r\n";
		sendToClient(client.getFd(), notify);

		std::set<int> notified;
		notified.insert(client.getFd());
		for (std::map<std::string, Channel*>::iterator it = _channels.begin();
				it != _channels.end(); ++it)
		{
			if (it->second->isClientInChannel(client.getFd()))
				it->second->broadcast(notify, this, client.getFd(), &notified);
		}
	}
	else
	{
		if (client.getUsername().empty())
			sendToClient(client.getFd(), ":" + getServerName() + " NOTICE * :*** Nickname set to " + newNick
				+ ". Now please send USER <username> <mode> <unused> :<realname>\r\n");
		_checkRegistration(client);
	}
}

void	Server::handleUser(Client &client, const std::string &params)
{
	if (client.isRegistered())
	{
		sendToClient(client.getFd(), ERR_ALREADYREGISTRED(client.getNickname().empty() ? "*" : client.getNickname()));
		return ;
	}
	std::vector<std::string> p = parseParams(params);
	if (p.size() < 4)
	{
		sendToClient(client.getFd(), ERR_NEEDMOREPARAMS(client.getNickname().empty() ? "*" : client.getNickname(), "USER"));
		return ;
	}
	client.setUsername(p[0]);
	client.setRealname(p[3]);
	_checkRegistration(client);
}

