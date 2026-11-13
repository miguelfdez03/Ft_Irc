#include "OperatorCommands.hpp"
#include "Channel.hpp"
#include "Client.hpp"
#include "Server.hpp"

void handleInvite(Server &server, Client &client, const std::vector<std::string> &params)
{
	if (params.size() < 2) {
        server.sendToClient(client.getFd(), ":ft_irc 461 " + client.getNickname() + " INVITE :Not enough parameters\r\n");
        return;
    }

    std::string targetNick = params[0];
    std::string chanName = params[1];

    Channel *chan = server.getChannel(chanName);

	if (!chan)
	{
        server.sendToClient(client.getFd(), ":ft_irc 403 " + client.getNickname() + " " + chanName + " :No such channel\r\n");
        return;
	}

	if (!chan->isClientInChannel(client.getFd()))
	{
        server.sendToClient(client.getFd(), ":ft_irc 442 " + client.getNickname() + " " + chanName + " :You're not on that channel\r\n");
        return;
    }

	if (chan->isInviteOnlyChannel() && !chan->isOperator(client.getFd()))
	{
        server.sendToClient(client.getFd(), ":ft_irc 482 " + client.getNickname() + " " + chanName + " :You're not channel operator\r\n");
        return;
    }

    Client *targetClient = server.getClientByNick(targetNick);

	if (!targetClient)
	{
        server.sendToClient(client.getFd(), ":ft_irc 401 " + client.getNickname() + " " + targetNick + " :No such nick/channel\r\n");
        return;
    }

	if (chan->isClientInChannel(targetClient->getFd()))
	{
        server.sendToClient(client.getFd(), ":ft_irc 443 " + client.getNickname() + " " + targetNick + " " + chanName + " :is already on channel\r\n");
        return;
    }
 
	chan->addInvite(targetClient->getFd());

	server.sendToClient(client.getFd(), ":ft_irc 341 " + client.getNickname() + " " + targetNick + " " + chanName + "\r\n");
    server.sendToClient(targetClient->getFd(), ":" + client.getPrefix() + " INVITE " + targetNick + " :" + chanName + "\r\n");
}
