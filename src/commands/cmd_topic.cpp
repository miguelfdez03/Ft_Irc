#include "OperatorCommands.hpp"
#include "Channel.hpp"
#include "Client.hpp"
#include "Server.hpp"

void handleTopic(Server &server, Client &client, const std::vector<std::string> &params) {

    if (params.empty())
	{
        server.sendToClient(client.getFd(), ":ft_irc 461 " + client.getNickname() + " TOPIC :Not enough parameters\r\n");
        return;
    }

    std::string chanName = params[0];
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

    if (params.size() == 1) {
        if (chan->getTopic().empty())
            server.sendToClient(client.getFd(), ":ft_irc 331 " + client.getNickname() + " " + chanName + " :No topic is set\r\n");
        else
            server.sendToClient(client.getFd(), ":ft_irc 332 " + client.getNickname() + " " + chanName + " :" + chan->getTopic() + "\r\n");
        return;
    }

    if (chan->isTopicRestricted() && !chan->isOperator(client.getFd()))
	{
        server.sendToClient(client.getFd(), ":ft_irc 482 " + client.getNickname() + " " + chanName + " :You're not channel operator\r\n");
        return;
    }
    chan->setTopic(params[1]);

    std::string topicMsg = ":" + client.getPrefix() + " TOPIC " + chanName + " :" + params[1] + "\r\n";
    chan->broadcast(topicMsg, &server);
}