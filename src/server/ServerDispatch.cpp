#include "Server.hpp"
#include "OperatorCommands.hpp"
/*
** ═══════════════════════════════════════════════════════════════════════════ **
**                      DESPACHADOR DE COMANDOS                                **
** ═══════════════════════════════════════════════════════════════════════════ **
*/

void	Server::dispatchCommand(Client &client, const std::string &rawLine)
{
	std::string	line = rawLine;
	size_t		spacePos = line.find(' ');
	std::string	cmd = (spacePos != std::string::npos) ? line.substr(0, spacePos) : line;
	std::string	params = (spacePos != std::string::npos) ? line.substr(spacePos + 1) : "";

	// Normalizar el nombre del comando a MAYÚSCULAS
	for (size_t i = 0; i < cmd.size(); ++i)
		cmd[i] = static_cast<char>(std::toupper(static_cast<unsigned char>(cmd[i])));

	// ─── Comandos de Autenticación y Red ──────────────────────────────────── //
	if (cmd == "PASS")
	{
		handlePass(client, params);
	}
	else if (cmd == "PING")
	{
		handlePing(client, params);
	}
	else if (cmd == "PONG")
	{
		DEBUG_LOG("Received PONG from fd=" << client.getFd());
	}
	else if (cmd == "QUIT")
	{
		handleQuit(client, params);
	}
	else if (cmd == "CAP")
	{
		if (params.find("LS") != std::string::npos)
			sendToClient(client.getFd(), ":" + getServerName() + " CAP * LS :\r\n");
		else if (params.find("REQ") != std::string::npos)
			sendToClient(client.getFd(), ":" + getServerName() + " CAP * NAK :" + (params.size() > 5 ? params.substr(5) : "") + "\r\n");
		// CAP END: no requiere respuesta
	}
	else if (cmd == "WHO")
	{
		// Los clientes lo envían tras JOIN; respuesta mínima y válida (lista vacía)
		std::vector<std::string> w = parseParams(params);
		sendToClient(client.getFd(), ":" + getServerName() + " 315 " + (client.getNickname().empty() ? "*" : client.getNickname())
			+ " " + (w.empty() ? "*" : w[0]) + " :End of WHO list\r\n");
	}
	else if (cmd == "NICK")
	{
		handleNick(client, params);
	}
	else if (cmd == "USER")
	{
		handleUser(client, params);
	}
	else if (cmd == "JOIN")
	{
		handleJoin(client, params);
	}
	else if (cmd == "PART")
	{
		handlePart(client, params);
	}
	else if (cmd == "PRIVMSG")
	{
		handlePrivmsg(client, params);
	}
	else if (cmd == "NOTICE")
	{
		handleNotice(client, params);
	}
	else if (cmd == "TOPIC")
	{
		if (!client.isRegistered())
		{
			sendToClient(client.getFd(), ERR_NOTREGISTERED(client.getNickname().empty() ? "*" : client.getNickname()));
			return ;
		}
		handleTopic(*this, client, parseParams(params));
	}
	else if (cmd == "INVITE")
	{
		if (!client.isRegistered())
		{
			sendToClient(client.getFd(), ERR_NOTREGISTERED(client.getNickname().empty() ? "*" : client.getNickname()));
			return ;
		}
		handleInvite(*this, client, parseParams(params));
	}
	else if (cmd == "KICK")
	{
		if (!client.isRegistered())
		{
			sendToClient(client.getFd(), ERR_NOTREGISTERED(client.getNickname().empty() ? "*" : client.getNickname()));
			return ;
		}
		handleKick(*this, client, parseParams(params));
	}
	else if (cmd == "MODE")
	{
		if (!client.isRegistered())
		{
			sendToClient(client.getFd(), ERR_NOTREGISTERED(client.getNickname().empty() ? "*" : client.getNickname()));
			return ;
		}
		handleMode(*this, client, parseParams(params));
	}
	else
	{
		std::string target = client.getNickname().empty() ? "*" : client.getNickname();
		sendToClient(client.getFd(), ERR_UNKNOWNCOMMAND(target, cmd));
	}
}

