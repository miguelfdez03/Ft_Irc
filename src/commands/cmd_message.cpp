#include "Server.hpp"

void	Server::handlePrivmsg(Client &client, const std::string &params)
{
	if (!client.isRegistered())
	{
		sendToClient(client.getFd(), ERR_NOTREGISTERED(client.getNickname().empty() ? "*" : client.getNickname()));
		return ;
	}
	std::vector<std::string> p = parseParams(params);
	if (p.empty() || p[0].empty())
	{
		sendToClient(client.getFd(), ERR_NORECIPIENT(client.getNickname()));
		return ;
	}
	if (p.size() < 2 || p[1].empty())
	{
		sendToClient(client.getFd(), ERR_NOTEXTTOSEND(client.getNickname()));
		return ;
	}
	std::string target = p[0];
	std::string text = p[1];

	if (target[0] == '#' || target[0] == '&')
	{
		Channel *chan = getChannel(target);
		if (!chan)
		{
			sendToClient(client.getFd(), ERR_NOSUCHCHANNEL(client.getNickname(), target));
			return ;
		}
		if (!chan->isClientInChannel(client.getFd()))
		{
			sendToClient(client.getFd(), ERR_CANNOTSENDTOCHAN(client.getNickname(), target));
			return ;
		}
		std::string msg = ":" + client.getPrefix() + " PRIVMSG " + target + " :" + text + "\r\n";
		chan->broadcast(msg, this, client.getFd());
	}
	else
	{
		Client *targetClient = getClientByNick(target);
		if (!targetClient)
		{
			sendToClient(client.getFd(), ERR_NOSUCHNICK(client.getNickname(), target));
			return ;
		}
		std::string msg = ":" + client.getPrefix() + " PRIVMSG " + target + " :" + text + "\r\n";
		sendToClient(targetClient->getFd(), msg);
	}
}

void	Server::handleNotice(Client &client, const std::string &params)
{
	if (!client.isRegistered())
		return ;
	std::vector<std::string> p = parseParams(params);
	if (p.size() < 2 || p[0].empty() || p[1].empty())
		return ;
	std::string target = p[0];
	std::string text = p[1];

	if (target[0] == '#' || target[0] == '&')
	{
		Channel *chan = getChannel(target);
		if (!chan || !chan->isClientInChannel(client.getFd()))
			return ;
		std::string msg = ":" + client.getPrefix() + " NOTICE " + target + " :" + text + "\r\n";
		chan->broadcast(msg, this, client.getFd());
	}
	else
	{
		Client *targetClient = getClientByNick(target);
		if (!targetClient)
			return ;
		std::string msg = ":" + client.getPrefix() + " NOTICE " + target + " :" + text + "\r\n";
		sendToClient(targetClient->getFd(), msg);
	}
}

