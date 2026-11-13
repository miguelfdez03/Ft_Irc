#include "OperatorCommands.hpp"
#include "Channel.hpp"
#include "Client.hpp"
#include "Server.hpp"
#include <cstdlib>
#include <sstream>

static void modeError(Server &server, Client &client, const std::string &msg)
{
    server.sendToClient(client.getFd(), ":ft_irc " + msg + "\r\n");
}

void handleMode(Server &server, Client &client, const std::vector<std::string> &params)
{
    if (params.empty())
    {
        server.sendToClient(client.getFd(), ":ft_irc 461 " + client.getNickname() + " MODE :Not enough parameters\r\n");
        return;
    }

    std::string target = params[0];
    if (target[0] != '#' && target[0] != '&')
        return;

    Channel *chan = server.getChannel(target);
    if (!chan)
    {
        server.sendToClient(client.getFd(), ":ft_irc 403 " + client.getNickname() + " " + target + " :No such channel\r\n");
        return;
    }

    if (params.size() == 1)
    {
        std::string modeStr = "+";
        std::string modeParams = "";

        if (chan->isInviteOnlyChannel()) modeStr += "i";
        if (chan->isTopicRestricted()) modeStr += "t";
        if (chan->hasPassword())
        {
            modeStr += "k";
            modeParams += " " + chan->getPassword();
        }
        if (chan->hasLimit())
        {
            modeStr += "l";
            std::ostringstream oss;
            oss << chan->getLimit();
            modeParams += " " + oss.str();
        }
        
        server.sendToClient(client.getFd(), ":ft_irc 324 " + client.getNickname() + " " + target + " " + modeStr + modeParams + "\r\n");
        return;
    }

    if (params.size() == 2 && (params[1] == "b" || params[1] == "+b"))
    {
        modeError(server, client, "368 " + client.getNickname() + " " + target + " :End of channel ban list");
        return;
    }

    if (!chan->isOperator(client.getFd()))
    {
        server.sendToClient(client.getFd(), ":ft_irc 482 " + client.getNickname() + " " + target + " :You're not channel operator\r\n");
        return;
    }

    std::string modeFlags = params[1];
    size_t paramIndex = 2;
    bool adding = true;
    char currentSign = '\0';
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
                if (currentSign != (adding ? '+' : '-'))
                {
                    currentSign = (adding ? '+' : '-');
                    appliedModes += currentSign;
                }
                appliedModes += 'i';
                break;

            case 't':
                chan->setTopicRestricted(adding);
                if (currentSign != (adding ? '+' : '-'))
                {
                    currentSign = (adding ? '+' : '-');
                    appliedModes += currentSign;
                }
                appliedModes += 't';
                break;

            case 'k':
                if (adding)
                {
                    if (paramIndex >= params.size())
                    {
                        modeError(server, client, "461 " + client.getNickname() + " MODE :Not enough parameters");
                        break;
                    }
                    std::string key = params[paramIndex++];
                    chan->setPassword(key);
                    if (currentSign != '+') { currentSign = '+'; appliedModes += '+'; }
                    appliedModes += 'k';
                    appliedParams.push_back(key);
                }
                else
                {
                    if (paramIndex < params.size())
                        paramIndex++;
                    chan->setPassword("");
                    if (currentSign != '-') { currentSign = '-'; appliedModes += '-'; }
                    appliedModes += 'k';
                }
                break;

            case 'o':
                if (paramIndex < params.size())
                {
                    std::string targetNick = params[paramIndex++];
                    Client *tClient = server.getClientByNick(targetNick);
                    if (!tClient)
                        modeError(server, client, "401 " + client.getNickname() + " " + targetNick + " :No such nick/channel");
                    else if (!chan->isClientInChannel(tClient->getFd()))
                        modeError(server, client, "441 " + client.getNickname() + " " + targetNick + " " + target + " :They aren't on that channel");
                    else
                    {
                        if (adding) chan->addOperator(tClient->getFd());
                        else chan->removeOperator(tClient->getFd());
                        
                        if (currentSign != (adding ? '+' : '-'))
                        {
                            currentSign = (adding ? '+' : '-');
                            appliedModes += currentSign;
                        }
                        appliedModes += 'o';
                        appliedParams.push_back(targetNick);
                    }
                }
                else
                    modeError(server, client, "461 " + client.getNickname() + " MODE :Not enough parameters");
                break;

            case 'l':
                if (adding)
                {
                    if (paramIndex >= params.size())
                    {
                        modeError(server, client, "461 " + client.getNickname() + " MODE :Not enough parameters");
                        break;
                    }
                    std::string limitStr = params[paramIndex++];
                    int limit = (limitStr.find_first_not_of("0123456789") == std::string::npos && limitStr.size() < 10)
                                ? std::atoi(limitStr.c_str()) : 0;
                    if (limit <= 0)
                        modeError(server, client, "696 " + client.getNickname() + " " + target + " l " + limitStr + " :Invalid limit (must be a positive number)");
                    else
                    {
                        chan->setLimit(static_cast<size_t>(limit));
                        if (currentSign != '+') { currentSign = '+'; appliedModes += '+'; }
                        appliedModes += 'l';

                        std::ostringstream oss;
                        oss << limit;
                        appliedParams.push_back(oss.str());
                    }
                }
                else
                {
                    chan->setLimit(0);
                    if (currentSign != '-') { currentSign = '-'; appliedModes += '-'; }
                    appliedModes += 'l';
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
