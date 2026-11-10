#include "Server.hpp"
#include <sstream>
void	Server::handleJoin(Client &client, const std::string &params)
{
	if (!client.isRegistered())
	{
		sendToClient(client.getFd(), ERR_NOTREGISTERED(client.getNickname().empty() ? "*" : client.getNickname()));
		return ;
	}
	std::vector<std::string> p = parseParams(params);
	if (p.empty() || p[0].empty())
	{
		sendToClient(client.getFd(), ERR_NEEDMOREPARAMS(client.getNickname(), "JOIN"));
		sendToClient(client.getFd(), ":" + getServerName() + " NOTICE " + client.getNickname() + " :*** Usage: JOIN #<channel> [<key>]\r\n");
		return ;
	}
	// Lista de canales separados por comas: "#a,#b [key1,key2]"
	if (p[0].find(',') != std::string::npos)
	{
		std::vector<std::string> chans, keys;
		std::string item;
		std::istringstream cs(p[0]);
		while (std::getline(cs, item, ','))
			if (!item.empty())
				chans.push_back(item);
		if (p.size() > 1)
		{
			std::istringstream ks(p[1]);
			while (std::getline(ks, item, ','))
				keys.push_back(item);
		}
		for (size_t i = 0; i < chans.size(); ++i)
			handleJoin(client, chans[i] + (i < keys.size() ? " " + keys[i] : ""));
		return ;
	}
	std::string chanName = p[0];
	std::string key = (p.size() > 1) ? p[1] : "";

	// Validar sintaxis del canal (# o &, entre 2 y 50 caracteres, sin espacios/comas/BEL)
	if (chanName.size() < 2 || chanName.size() > 50 || (chanName[0] != '#' && chanName[0] != '&')
		|| chanName.find_first_of(std::string(" ,\a")) != std::string::npos)
	{
		sendToClient(client.getFd(), ERR_BADCHANMASK(client.getNickname(), chanName));
		sendToClient(client.getFd(), ":" + getServerName() + " NOTICE " + client.getNickname()
			+ " :Channel name needs to start by # or &, have 2-50 chars and no spaces, commas or BEL.\r\n");
		return ;
	}

	Channel *chan = getChannel(chanName);
	if (!chan)
	{
		chan = new Channel(chanName);
		chan->addClient(&client);
		chan->addOperator(client.getFd());
		addChannel(chan);
	}
	else
	{
		if (chan->isClientInChannel(client.getFd()))
			return ;
		if (chan->isInviteOnlyChannel() && !chan->isInvited(client.getFd()))
		{
			sendToClient(client.getFd(), ERR_INVITEONLYCHAN(client.getNickname(), chanName));
			return ;
		}
		if (chan->hasPassword() && chan->getPassword() != key)
		{
			sendToClient(client.getFd(), ERR_BADCHANNELKEY(client.getNickname(), chanName));
			return ;
		}
		if (chan->hasLimit() && chan->getUserCount() >= chan->getLimit())
		{
			sendToClient(client.getFd(), ERR_CHANNELISFULL(client.getNickname(), chanName));
			return ;
		}
		chan->addClient(&client);
		chan->removeInvite(client.getFd());
	}

	std::string joinMsg = ":" + client.getPrefix() + " JOIN :" + chanName + "\r\n";
	chan->broadcast(joinMsg, this);

	if (!chan->getTopic().empty())
		sendToClient(client.getFd(), ":ft_irc 332 " + client.getNickname() + " " + chanName + " :" + chan->getTopic() + "\r\n");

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

void	Server::handlePart(Client &client, const std::string &params)
{
	if (!client.isRegistered())
	{
		sendToClient(client.getFd(), ERR_NOTREGISTERED(client.getNickname().empty() ? "*" : client.getNickname()));
		return ;
	}
	std::vector<std::string> p = parseParams(params);
	if (p.empty() || p[0].empty())
	{
		sendToClient(client.getFd(), ERR_NEEDMOREPARAMS(client.getNickname(), "PART"));
		sendToClient(client.getFd(), ":" + getServerName() + " NOTICE " + client.getNickname() + " :*** Usage: PART <channel> [<reason>]\r\n");
		return ;
	}
	// Lista de canales separados por comas: "#a,#b :motivo"
	if (p[0].find(',') != std::string::npos)
	{
		std::string item;
		std::istringstream cs(p[0]);
		while (std::getline(cs, item, ','))
			if (!item.empty())
				handlePart(client, item + (p.size() > 1 ? " :" + p[1] : ""));
		return ;
	}
	std::string chanName = p[0];
	std::string reason = (p.size() > 1) ? p[1] : "";

	Channel *chan = getChannel(chanName);
	if (!chan)
	{
		sendToClient(client.getFd(), ERR_NOSUCHCHANNEL(client.getNickname(), chanName));
		return ;
	}
	if (!chan->isClientInChannel(client.getFd()))
	{
		sendToClient(client.getFd(), ERR_NOTONCHANNEL(client.getNickname(), chanName));
		return ;
	}

	std::string partMsg = ":" + client.getPrefix() + " PART " + chanName + (reason.empty() ? "" : " :" + reason) + "\r\n";
	chan->broadcast(partMsg, this);
	chan->removeClient(client.getFd());
	if (chan->getUserCount() == 0)
		removeChannel(chanName);
}

