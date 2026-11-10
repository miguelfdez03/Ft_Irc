//incluye esto en el server.cpp

void	Server::handlePart(Client &client, const std::string &params)
{
	std::string target = client.getNickname().empty() ? "*" : client.getNickname();

	// 1. Verificar si el cliente está registrado
	if (!client.isRegistered())
	{
		sendToClient(client.getFd(), ERR_NOTREGISTERED(target));
		return ;
	}

	// 2. Parsear parámetros y verificar que existen (ERR_NEEDMOREPARAMS - 461)
	std::vector<std::string> p = parseParams(params);
	if (p.empty() || p[0].empty())
	{
		sendToClient(client.getFd(), ERR_NEEDMOREPARAMS(target, "PART"));
		sendToClient(client.getFd(), ":" + getServerName() + " NOTICE " + target + " :*** Usage: PART <channel> [<reason>]\r\n");
		return ;
	}

	std::string chanName = p[0];
	std::string reason = (p.size() > 1) ? p[1] : client.getNickname();

	// 3. Buscar si el canal existe en el servidor (ERR_NOSUCHCHANNEL - 403)
	Channel *chan = getChannel(chanName);
	if (!chan)
	{
		sendToClient(client.getFd(), ERR_NOSUCHCHANNEL(target, chanName));
		return ;
	}

	// 4. Verificar si el usuario está dentro del canal (ERR_NOTONCHANNEL - 442)
	if (!chan->isClientInChannel(client.getFd()))
	{
		sendToClient(client.getFd(), ERR_NOTONCHANNEL(target, chanName));
		return ;
	}

	// 5. Notificar la salida a todos los miembros del canal (incluyendo el cliente) con el formato RFC prefijado
	std::string partMsg = ":" + client.getPrefix() + " PART " + chanName + " :" + reason + "\r\n";
	chan->broadcast(partMsg, this);

	// 6. Eliminar el cliente del canal
	chan->removeClient(client.getFd());

	// 7. Si el canal se queda sin usuarios, liberarlo del servidor
	if (chan->getUserCount() == 0)
		removeChannel(chanName);
}
