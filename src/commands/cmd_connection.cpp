#include "Server.hpp"

void	Server::handlePing(Client &client, const std::string &params)
{
	std::string target = client.getNickname().empty() ? "*" : client.getNickname();

	if (params.empty())
	{
		sendToClient(client.getFd(), ERR_NEEDMOREPARAMS(target, "PING"));
		return ;
	}

	std::string token = params;
	if (!token.empty() && token[0] == ':')
		token = token.substr(1);

	std::string reply = ":" + getServerName() + " PONG " + getServerName() + " :" + token + "\r\n";
	sendToClient(client.getFd(), reply);
}

void	Server::handleQuit(Client &client, const std::string &params)
{
	std::string reason = "Client Quit";
	if (!params.empty())
	{
		reason = params;
		if (reason[0] == ':')
			reason = reason.substr(1);
	}

	// Enviar mensaje canónico de cierre según RFC
	int fd = client.getFd();
	std::string quitMsg = "ERROR :Closing Link: " + client.getHostname() + " (" + reason + ")\r\n";
	sendToClient(fd, quitMsg);

	// Vaciar el buffer de salida antes de cerrar el socket para que el cliente reciba el ERROR.
	// OJO: si send() falla, _flushClientOutput ya elimina al cliente (y libera 'client'),
	// así que no se puede volver a usar la referencia después.
	_flushClientOutput(fd);

	if (getClientByFd(fd))
		removeClient(fd, reason);
}

