//incluye esto en el server.cpp y 
void	Server::handleJoin(Client &client, const std::string &params)
{
	std::string target = client.getNickname().empty() ? "*" : client.getNickname();

	// 1. Verificar si el usuario está registrado
	if (!client.isRegistered())
	{
		sendToClient(client.getFd(), ERR_NOTREGISTERED(target));
		return ;
	}

	// 2. Parsear parámetros y comprobar que existen
	std::vector<std::string> p = parseParams(params);
	if (p.empty() || p[0].empty())
	{
		sendToClient(client.getFd(), ERR_NEEDMOREPARAMS(target, "JOIN"));
		sendToClient(client.getFd(), ":" + getServerName() + " NOTICE " + target + " :*** Usage: JOIN #<channel>\r\n");
		return ;
	}

	std::string chanName = p[0];
	std::string providedPass = (p.size() > 1) ? p[1] : "";

	// 3. Validar sintaxis del canal (# y entre 2 y 50 caracteres)
	if (chanName.size() < 2 || chanName.size() > 50 || (chanName[0] != '#' && chanName[0] != '&') ||
		chanName.find_first_of(" ,^G") != std::string::npos)
	{
		sendToClient(client.getFd(), ERR_BADCHANMASK(target, chanName));
		sendToClient(client.getFd(), ":" + getServerName() + " NOTICE " + target +
			" :Channel name needs to start by #. Don't use invalid chars. Min length = 1. Max length = 50.\r\n");
		return ;
	}

	// 4. Buscar o crear el canal
	Channel *chan = getChannel(chanName);
	bool isNewChannel = false;

	if (!chan)
	{
		chan = new Channel(chanName);
		chan->addClient(&client);
		chan->addOperator(client.getFd());
		addChannel(chan);
		isNewChannel = true;
	}
	else
	{
		// Verificar si el cliente ya está en el canal
		if (chan->isClientInChannel(client.getFd()))
			return ;

		// Comprobar modo sólo invitación (+i)
		if (chan->isInviteOnlyChannel() && !chan->isInvited(client.getFd()))
		{
			sendToClient(client.getFd(), ERR_INVITEONLYCHAN(target, chanName));
			return ;
		}

		// Comprobar contraseña del canal (+k)
		if (chan->hasPassword() && chan->getPassword() != providedPass)
		{
			sendToClient(client.getFd(), ERR_BADCHANNELKEY(target, chanName));
			return ;
		}

		// Comprobar límite de usuarios (+l)
		if (chan->hasLimit() && chan->getUserCount() >= chan->getLimit())
		{
			sendToClient(client.getFd(), ERR_CHANNELISFULL(target, chanName));
			return ;
		}

		chan->addClient(&client);
	}

	// 5. Eliminar invitación consumida
	if (chan->isInvited(client.getFd()))
		chan->removeInvite(client.getFd());

	// 6. Broadcast del JOIN a todos los usuarios del canal (usando el prefijo nick!user@host)
	std::string joinMsg = ":" + client.getPrefix() + " JOIN :" + chanName + "\r\n";
	chan->broadcast(joinMsg, this);

	// 7. Enviar TOPIC si existe
	if (!chan->getTopic().empty())
		sendToClient(client.getFd(), ":" + getServerName() + " 332 " + client.getNickname() + " " + chanName + " :" + chan->getTopic() + "\r\n");

	// 8. Construir y enviar lista de usuarios (RPL_NAMREPLY y RPL_ENDOFNAMES)
	std::string names = "";
	const std::map<int, Client*> &clients = chan->getClients();
	for (std::map<int, Client*>::const_iterator it = clients.begin(); it != clients.end(); ++it)
	{
		if (!names.empty())
			names += " ";
		if (chan->isOperator(it->first))
			names += "@";
		names += it->second->getNickname();
	}
	sendToClient(client.getFd(), RPL_NAMREPLY(client.getNickname(), chanName, names));
	sendToClient(client.getFd(), RPL_ENDOFNAMES(client.getNickname(), chanName));
}

```
