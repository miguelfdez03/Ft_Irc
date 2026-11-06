//Reemplaza toda la función Server::handleNick que hay actualmente


void	Server::handleNick(Client &client, const std::string &params)
{
	std::string	currentNick = client.getNickname().empty() ? "*" : client.getNickname();

	// 1. Verificar si ha introducido la contraseña previa (PASS)
	if (!client.hasPassword())
	{
		sendToClient(client.getFd(), ERR_NOTREGISTERED(currentNick));
		return ;
	}

	// 2. Parsear parámetros
	std::vector<std::string> p = parseParams(params);
	if (p.empty() || p[0].empty())
	{
		sendToClient(client.getFd(), ERR_NONICKNAMEGIVEN(currentNick));
		return ;
	}

	std::string newNick = p[0];

	// 3. Parsing del nick: Máx 9 chars, no empieza por dígito, ni '*' ni '#', sin caracteres prohibidos
	if (newNick == "*" || newNick.empty() || newNick.size() > 9 ||
		newNick.find_first_of(" ,*?!@#$.") != std::string::npos || std::isdigit(newNick[0]))
	{
		sendToClient(client.getFd(), ERR_ERRONEUSNICKNAME(currentNick, newNick));
		sendToClient(client.getFd(), ":" + getServerName() + " NOTICE " + currentNick + " :*** Invalid Nickname. Rules: Max 9 chars, cannot start with a number or '#', and no special characters ( ,*?!@#$.)\r\n");
		return ;
	}

	// 4. Verificar si el nickname ya está en uso por otro cliente
	if (isNickTaken(newNick) && client.getNickname() != newNick)
	{
		sendToClient(client.getFd(), ERR_NICKNAMEINUSE(currentNick, newNick));
		return ;
	}

	// 5. Actualizar el nick en el objeto Client
	std::string oldPrefix = client.getPrefix();
	std::string oldNick = client.getNickname();
	client.setNickname(newNick);

	// 6. Notificar el cambio de Nick
	if (client.isRegistered())
	{
		// Notificación estándar RFC para cliente ya registrado y difusión a sus canales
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
		// Notificación simple si aún está completando el registro
		std::string notify = ":" + (oldNick.empty() ? newNick : oldNick) + " NICK :" + newNick + "\r\n";
		sendToClient(client.getFd(), notify);

		if (client.getUsername().empty())
		{
			sendToClient(client.getFd(), ":" + getServerName() + " NOTICE * :*** Nickname set to " + newNick + ". Now please send USER <username> <mode> <unused> :<realname>\r\n");
		}

		// Comprobar si con este NICK se completó la información requerida (PASS + NICK + USER)
		_checkRegistration(client);
	}
}
