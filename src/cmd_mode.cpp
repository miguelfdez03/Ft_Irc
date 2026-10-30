#include "../includes/OperatorCommands.hpp"
#include "../includes/Channel.hpp"
#include "../includes/Client.hpp"
#include "../includes/Server.hpp"
#include <cstdlib>
#include <sstream>

void handleMode(Server &server, Client &client, const std::vector<std::string> &params)
{
    if (params.empty())
    {
        server.sendToClient(client.getFd(), ":ft_irc 461 " + client.getNickname() + " MODE :Not enough parameters\r\n");
        return;
    }

    std::string target = params[0];

    // Ignorar consultas de modos de usuario
    if (target[0] != '#' && target[0] != '&')
        return;

    Channel *chan = server.getChannel(target);
    if (!chan)
    {
        server.sendToClient(client.getFd(), ":ft_irc 403 " + client.getNickname() + " " + target + " :No such channel\r\n");
        return;
    }

    // 1. Consulta simple de modos: MODE #canal
    if (params.size() == 1)
    {
        std::string modeStr = "+";
        if (chan->isInviteOnlyChannel()) modeStr += "i";
        if (chan->isTopicRestricted()) modeStr += "t";
        if (chan->hasPassword()) modeStr += "k";
        if (chan->hasLimit()) modeStr += "l";

        server.sendToClient(client.getFd(), ":ft_irc 324 " + client.getNickname() + " " + target + " " + modeStr + "\r\n");
        return;
    }

    // 2. Modificación de modos: requiere ser operador
    if (!chan->isOperator(client.getFd()))
    {
        server.sendToClient(client.getFd(), ":ft_irc 482 " + client.getNickname() + " " + target + " :You're not channel operator\r\n");
        return;
    }

    std::string modeFlags = params[1];
    size_t paramIndex = 2;
    bool adding = true;
    std::string appliedModes = "";
    std::vector<std::string> appliedParams;

    for (size_t i = 0; i < modeFlags.size(); ++i)
    {
        char c = modeFlags[i];
        if (c == '+') { adding = true; continue; }
        if (c == '-') { adding = false; continue; }

        switch (c)
        {
            case 'i':
                chan->setInviteOnly(adding);
                appliedModes += (adding ? "+i" : "-i");
                break;

            case 't':
                chan->setTopicRestricted(adding);
                appliedModes += (adding ? "+t" : "-t");
                break;

            case 'k':
                if (adding)
                {
                    if (paramIndex >= params.size()) break;
                    std::string key = params[paramIndex++];
                    chan->setPassword(key);
                    appliedModes += "+k";
                    appliedParams.push_back(key);
                }
                else
                {
                    chan->setPassword("");
                    appliedModes += "-k";
                }
                break;

            case 'o':
                if (paramIndex < params.size())
                {
                    std::string targetNick = params[paramIndex++];
                    Client *tClient = server.getClientByNick(targetNick);
                    if (tClient && chan->isClientInChannel(tClient->getFd()))
                    {
                        if (adding) chan->addOperator(tClient->getFd());
                        else chan->removeOperator(tClient->getFd());
                        appliedModes += (adding ? "+o" : "-o");
                        appliedParams.push_back(targetNick);
                    }
                }
                break;

            case 'l':
                if (adding)
                {
                    if (paramIndex >= params.size()) break;
                    int limit = std::atoi(params[paramIndex++].c_str());
                    if (limit > 0)
                    {
                        chan->setLimit(static_cast<size_t>(limit));
                        appliedModes += "+l";
                        std::ostringstream oss; oss << limit;
                        appliedParams.push_back(oss.str());
                    }
                }
                else
                {
                    chan->setLimit(0);
                    appliedModes += "-l";
                }
                break;

            default:
                server.sendToClient(client.getFd(), ":ft_irc 472 " + client.getNickname() + " " + std::string(1, c) + " :is unknown mode char to me\r\n");
                break;
        }
    }

    if (!appliedModes.empty())
    {
        std::string notify = ":" + client.getPrefix() + " MODE " + target + " " + appliedModes;
        for (size_t i = 0; i < appliedParams.size(); ++i)
            notify += " " + appliedParams[i];
        notify += "\r\n";
        chan->broadcast(notify, &server);
    }
}
