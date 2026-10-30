#include "../includes/OperatorCommands.hpp"
#include "../includes/Channel.hpp"
#include "../includes/Client.hpp"
#include "../includes/Server.hpp"

void handleTopic(Server &server, Client &client, const std::vector<std::string> &params) {
    // 1. Valida parametros minimos,
	//topic necesita al menos el nombre del canal
	//si el vector de parametros esta vacio (solo topic) devolvemos error 461 indicando que faltan argumentos
    if (params.empty())
	{
        server.sendToClient(client.getFd(), ":ft_irc 461 " + client.getNickname() + " TOPIC :Not enough parameters\r\n");
        return;
    }

    std::string chanName = params[0];
    Channel *chan = server.getChannel(chanName);

    // 2. Validar existencia del canal
	//buscamos en el servidor el canal indicado en el primer parametro
	//si es null devolvemos error 403
    if (!chan)
	{
        server.sendToClient(client.getFd(), ":ft_irc 403 " + client.getNickname() + " " + chanName + " :No such channel\r\n");
        return;
    }

    // 3. Validacion de pertenencia al canal
	//un usuario no puede ver ni modificar el topic de una sala si no esta dentro
	//comprueba si el FD del cliente esta registrado en la lista de miembros
	//si no esta, devuelve error 442
    if (!chan->isClientInChannel(client.getFd()))
	{
        server.sendToClient(client.getFd(), ":ft_irc 442 " + client.getNickname() + " " + chanName + " :You're not on that channel\r\n");
        return;
    }

    // 4. Modo CONSULTA: TOPIC #canal
	//el usuario solo quiere leer el topic actual
	//-si la cadena del topic esta vacia devuelve 331
	//-si el topic esta configurado devuelve 332 con el texto.
	//en ambas opciones la ejecucion termina aqui
    if (params.size() == 1) {
        if (chan->getTopic().empty())
            server.sendToClient(client.getFd(), ":ft_irc 331 " + client.getNickname() + " " + chanName + " :No topic is set\r\n");
        else
            server.sendToClient(client.getFd(), ":ft_irc 332 " + client.getNickname() + " " + chanName + " :" + chan->getTopic() + "\r\n");
        return;
    }

    // 5. Modo EDICIÓN comprobacion de permisos de operador +t
    // Si el canal tiene flag +t, solo operadores pueden editar
	//si tiene +t y el cliente no es operador, devuelve error 482
    if (chan->isTopicRestricted() && !chan->isOperator(client.getFd()))
	{
        server.sendToClient(client.getFd(), ":ft_irc 482 " + client.getNickname() + " " + chanName + " :You're not channel operator\r\n");
        return;
    }

    // Actualiza topic (si params[1] está vacío porque mandaron ':', se borra)
    chan->setTopic(params[1]);

    // Retransmitir a todos los miembros de la sala
    std::string topicMsg = ":" + client.getPrefix() + " TOPIC " + chanName + " :" + params[1] + "\r\n";
    chan->broadcast(topicMsg, &server);
}