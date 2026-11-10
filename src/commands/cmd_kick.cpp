#include "OperatorCommands.hpp"
#include "Channel.hpp"
#include "Client.hpp"
#include "Server.hpp"

void handleKick(Server &server, Client &client, const std::vector<std::string> &params)
{
    /*bloque 1: valida los parametros minimos "canal y usuario objetivo", si no manda error 461*/
    if (params.size() < 2)
    {
        server.sendToClient(client.getFd(), ":ft_irc 461 " + client.getNickname() + " KICK :Not enough parameters\r\n");
        return;
    }

    std::string chanName = params[0];
    std::string targetNick = params[1];

    //si viene motivo y no esta vacio se usa, si no, por estandar se usa el nick del operador
    // std::string reason = (params.size() > 2) ? params[2] : "Kicked by operator";
    //si mando una cadena vacia algunos clientes graficos no muestran nada o formatea mal (comprueba si ademas de existir no esta vacia)
    std::string reason = (params.size() > 2 && !params[2].empty()) ? params[2] : client.getNickname();

    Channel *chan = server.getChannel(chanName);

    /*bloque 2: existencia del canal, si el canal no existe, error 403*/
    if (!chan)
    {
        server.sendToClient(client.getFd(), ":ft_irc 403 " + client.getNickname() + " " + chanName + " :No such channel\r\n");
        return;
    }
    /*bloque 3: pertenencia del emisor, quien expulsa debe estar dentro del canal, sino error 442*/
    if (!chan->isClientInChannel(client.getFd()))
    {
        server.sendToClient(client.getFd(), ":ft_irc 442 " + client.getNickname() + " " + chanName + " :You're not on that channel\r\n");
        return;
    }
    /*bloque 4: privilegios de operador, solo un operador(@) del canal puede expulsar a otros usuarios*/
    if (!chan->isOperator(client.getFd()))
    {
        server.sendToClient(client.getFd(), ":ft_irc 482 " + client.getNickname() + " " + chanName + " :You're not channel operator\r\n");
        return;
    }

    Client *targetClient = server.getClientByNick(targetNick);
    /*bloque 5: localizacion del objetivo, el objetivo debe existir en el servidor y ademas ser miembro del canal
        si no esta en el canal o no existe, error 441*/
    if (!targetClient || !chan->isClientInChannel(targetClient->getFd()))
    {
        server.sendToClient(client.getFd(), ":ft_irc 441 " + client.getNickname() + " " + targetNick + " " + chanName + " :They aren't on that channel\r\n");
        return;
    }

    /*bloque 6: broadcast y expulsion,
        1- se emite el mensaje kick a todo el canal "incluyendo al expulsado, para que su cliente sepa que fue expulsado"*/
    std::string kickMsg = ":" + client.getPrefix() + " KICK " + chanName + " " + targetNick + " :" + reason + "\r\n";
    chan->broadcast(kickMsg, &server);
    chan->removeClient(targetClient->getFd());
    if (chan->getUserCount() == 0)
        server.removeChannel(chanName);
}
