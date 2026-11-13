#include "OperatorCommands.hpp"
#include "Channel.hpp"
#include "Client.hpp"
#include "Server.hpp"

void handleKick(Server &server, Client &client, const std::vector<std::string> &params)
{
    if (params.size() < 2)
    {
        server.sendToClient(client.getFd(), ":ft_irc 461 " + client.getNickname() + " KICK :Not enough parameters\r\n");
        return;
    }

    std::string chanName = params[0];
    std::string targetNick = params[1];

    std::string reason = (params.size() > 2 && !params[2].empty()) ? params[2] : client.getNickname();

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

    if (!chan->isOperator(client.getFd()))
    {
        server.sendToClient(client.getFd(), ":ft_irc 482 " + client.getNickname() + " " + chanName + " :You're not channel operator\r\n");
        return;
    }

    Client *targetClient = server.getClientByNick(targetNick);
    if (!targetClient || !chan->isClientInChannel(targetClient->getFd()))
    {
        server.sendToClient(client.getFd(), ":ft_irc 441 " + client.getNickname() + " " + targetNick + " " + chanName + " :They aren't on that channel\r\n");
        return;
    }

    std::string kickMsg = ":" + client.getPrefix() + " KICK " + chanName + " " + targetNick + " :" + reason + "\r\n";
    chan->broadcast(kickMsg, &server);
    chan->removeClient(targetClient->getFd());
    if (chan->getUserCount() == 0)
        server.removeChannel(chanName);
}
