#include "../includes/OperatorCommands.hpp"
#include "../includes/Channel.hpp"
#include "../includes/Client.hpp"
#include "../includes/Server.hpp"

void handleInvite(Server &server, Client &client, const std::vector<std::string> &params)
{
	//bloque 1 validacion de parametros minimos, requiere 2 argumentos (nick y canal)
	if (params.size() < 2) {
        server.sendToClient(client.getFd(), ":ft_irc 461 " + client.getNickname() + " INVITE :Not enough parameters\r\n");
        return;
    }

    std::string targetNick = params[0];
    std::string chanName = params[1];

    Channel *chan = server.getChannel(chanName);

	//bloque 2 validacion de existencia de canal, si no existe devolvemos error 403
	if (!chan)
	{
        server.sendToClient(client.getFd(), ":ft_irc 403 " + client.getNickname() + " " + chanName + " :No such channel\r\n");
        return;
	}

	//bloque 3 validacion de pertenencia de emisor, si no eres miembro del canal no puedes invitar
	if (!chan->isClientInChannel(client.getFd()))
	{
        server.sendToClient(client.getFd(), ":ft_irc 442 " + client.getNickname() + " " + chanName + " :You're not on that channel\r\n");
        return;
    }

	//bloque 4 restriccion del modo invite-only(+i)
	//si la sala esta configurada con +i el unico que puede invitar es un operador 
	if (chan->isInviteOnlyChannel() && !chan->isOperator(client.getFd()))
	{
        server.sendToClient(client.getFd(), ":ft_irc 482 " + client.getNickname() + " " + chanName + " :You're not channel operator\r\n");
        return;
    }

    Client *targetClient = server.getClientByNick(targetNick);

	//bloque 5 validacion de existencia del usuario
	//el nick que se quiere invitar no esta conectado al servidor
	if (!targetClient)
	{
        server.sendToClient(client.getFd(), ":ft_irc 401 " + client.getNickname() + " " + targetNick + " :No such nick/channel\r\n");
        return;
    }

	//bloque 6 validacion de usuario ya presente en canal
	//si el usuario ya forma parte de la sala, no se genera la invitacion
	if (chan->isClientInChannel(targetClient->getFd()))
	{
        server.sendToClient(client.getFd(), ":ft_irc 443 " + client.getNickname() + " " + targetNick + " " + chanName + " :is already on channel\r\n");
        return;
    }

	//bloque 7 registro del permiso
	//añadimos el fd del cliente a la lista de invitados autorizados
	//permite que si el canal es +i haga un "JOIN #canal" 
	chan->addInvite(targetClient->getFd());

	//bloque 8 notificacion
	//al que invita confirma con el servidor
	// al invitado mensaje directo indicandole quien lo invita y a que canal.
	server.sendToClient(client.getFd(), ":ft_irc 341 " + client.getNickname() + " " + targetNick + " " + chanName + "\r\n");
    server.sendToClient(targetClient->getFd(), ":" + client.getPrefix() + " INVITE " + targetNick + " :" + chanName + "\r\n");
}

/* leia cuando hagas join tienes que ahcer una funcion que compruebe chan->isInvited(fd) */