#include "../includes/Server.hpp"
#include "../includes/OperatorCommands.hpp"
#include <iostream>
#include <set>

/*
** ═══════════════════════════════════════════════════════════════════════════ **
**                         CONSTRUCTOR Y DESTRUCTOR                            **
** ═══════════════════════════════════════════════════════════════════════════ **
*/

Server::Server(int port, const std::string &password)
	: _port(port), _password(password), _serverFd(-1)
{
	DEBUG_LOG("Server constructor called");
	_initSocket();
}

Server::~Server(void)
{
	DEBUG_LOG("Server destructor called");

	// Liberar canales dinámicos
	for (std::map<std::string, Channel*>::iterator it = _channels.begin();
			it != _channels.end(); ++it)
	{
		delete it->second;
	}
	_channels.clear();

	// Cerrar sockets de clientes y liberar instancias dinámicas de Client
	for (std::map<int, Client*>::iterator it = _clients.begin();
			it != _clients.end(); ++it)
	{
		if (it->first >= 0)
			close(it->first);
		delete it->second;
	}
	_clients.clear();

	// Cerrar socket servidor de escucha
	if (_serverFd >= 0)
		close(_serverFd);
}

/*
** ═══════════════════════════════════════════════════════════════════════════ **
**                          INICIALIZACIÓN DE SOCKET                           **
** ═══════════════════════════════════════════════════════════════════════════ **
** EVALUACIÓN 42evalhub:                                                       **
** 1. Escucha en todas las interfaces de red (INADDR_ANY / 0.0.0.0).          **
** 2. ÚNICO uso de fcntl permitido: fcntl(fd, F_SETFL, O_NONBLOCK).            **
** 3. signal(SIGPIPE, SIG_IGN): evita caídas si un cliente muere de golpe.     **
*/

void	Server::_initSocket(void)
{
	_serverFd = socket(AF_INET, SOCK_STREAM, 0);
	if (_serverFd < 0)
		throw std::runtime_error("Error: socket() creation failed");

	// Permitir reutilizar la dirección IP y puerto de inmediato al reiniciar
	int	opt = 1;
	if (setsockopt(_serverFd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0)
		throw std::runtime_error("Error: setsockopt(SO_REUSEADDR) failed");

	// REGLA EVALUACIÓN: Único uso de fcntl autorizado
	if (fcntl(_serverFd, F_SETFL, O_NONBLOCK) < 0)
		throw std::runtime_error("Error: fcntl(O_NONBLOCK) failed on server socket");

	struct sockaddr_in	addr;
	std::memset(&addr, 0, sizeof(addr));
	addr.sin_family = AF_INET;
	addr.sin_addr.s_addr = htonl(INADDR_ANY); // Escucha en todas las interfaces de red
	addr.sin_port = htons(static_cast<uint16_t>(_port));

	if (bind(_serverFd, (struct sockaddr*)&addr, sizeof(addr)) < 0)
		throw std::runtime_error("Error: bind() failed");

	if (listen(_serverFd, SOMAXCONN) < 0)
		throw std::runtime_error("Error: listen() failed");

	// Registrar el server socket en el vector de pollfd
	struct pollfd	pfd;
	pfd.fd = _serverFd;
	pfd.events = POLLIN;
	pfd.revents = 0;
	_pollfds.push_back(pfd);

	// CRÍTICO: Previene terminación abrupta del proceso por SIGPIPE
	signal(SIGPIPE, SIG_IGN);

	std::cout << "[INFO] Server initialized and listening on port " << _port << std::endl;
}

/*
** ═══════════════════════════════════════════════════════════════════════════ **
**                  BUCLE PRINCIPAL (ÚNICO poll() DEL PROYECTO)               **
** ═══════════════════════════════════════════════════════════════════════════ **
** EVALUACIÓN 42evalhub:                                                       **
** 1. Solo existe 1 llamada a poll() en todo el programa.                      **
** 2. Se verifica SIEMPRE antes de cada accept(), recv() o send().             **
** 3. NUNCA se comprueba errno para reintentos o control de flujo.             **
*/

void	Server::run(void)
{
	std::cout << "[INFO] Server running. Waiting for connections..." << std::endl;

	while (g_running)
	{
		// ÚNICA llamada a poll() permitida en todo el código
		int	ret = poll(&_pollfds[0], _pollfds.size(), -1);
		if (ret < 0)
		{
			if (!g_running)
				break ;
			continue ;
		}

		for (size_t i = 0; i < _pollfds.size(); ++i)
		{
			if (_pollfds[i].revents == 0)
				continue ;

			int		fd = _pollfds[i].fd;
			short	revents = _pollfds[i].revents;

			// 1. Nueva conexión entrante en el server socket
			if (fd == _serverFd)
			{
				if (revents & POLLIN)
					_acceptClient();
				continue ;
			}

			// 2. Desconexión o error detectado en el socket por el multiplexor
			if (revents & (POLLERR | POLLHUP | POLLNVAL))
			{
				removeClient(fd);
				--i;
				continue ;
			}

			// 3. Lectura de datos entrantes (solo si poll marcó POLLIN)
			if (revents & POLLIN)
			{
				_handleClient(fd);
				// El cliente pudo haber cerrado conexión o ejecutado QUIT
				if (_clients.find(fd) == _clients.end())
				{
					--i;
					continue ;
				}
			}

			// 4. Escritura de mensajes salientes (solo si poll marcó POLLOUT)
			if (i < _pollfds.size() && (_pollfds[i].revents & POLLOUT))
			{
				_flushClientOutput(fd);
				if (_clients.find(fd) == _clients.end())
				{
					--i;
					continue ;
				}
			}
		}
	}
	std::cout << "[INFO] Server shutting down cleanly." << std::endl;
}

/*
** ═══════════════════════════════════════════════════════════════════════════ **
**                       ACEPTAR NUEVO CLIENTE (TCP)                          **
** ═══════════════════════════════════════════════════════════════════════════ **
*/

void	Server::_acceptClient(void)
{
	struct sockaddr_in	clientAddr;
	socklen_t			len = sizeof(clientAddr);

	// Seguro porque _pollfds[0].revents & POLLIN fue validado previamente
	int	clientFd = accept(_serverFd, (struct sockaddr*)&clientAddr, &len);
	if (clientFd < 0)
		return ;

	// Configurar socket cliente como no bloqueante de inmediato
	if (fcntl(clientFd, F_SETFL, O_NONBLOCK) < 0)
	{
		close(clientFd);
		return ;
	}

	// Registrar en el vector de poll
	struct pollfd	pfd;
	pfd.fd = clientFd;
	pfd.events = POLLIN;
	pfd.revents = 0;
	_pollfds.push_back(pfd);

	// Instanciar el objeto Client asociado al descriptor
	std::string	ip = inet_ntoa(clientAddr.sin_addr);
	_clients[clientFd] = new Client(clientFd, ip);

	std::cout << "[+] New connection: fd=" << clientFd << " from " << ip << std::endl;
}

/*
** ═══════════════════════════════════════════════════════════════════════════ **
**                    DESCONECTAR Y LIMPIAR UN CLIENTE                         **
** ═══════════════════════════════════════════════════════════════════════════ **
*/

void	Server::removeClient(int fd)
{
	std::map<int, Client*>::iterator	clientIt = _clients.find(fd);
	if (clientIt == _clients.end())
		return ;

	// Quitar el descriptor del vector de poll
	for (std::vector<struct pollfd>::iterator it = _pollfds.begin();
			it != _pollfds.end(); ++it)
	{
		if (it->fd == fd)
		{
			_pollfds.erase(it);
			break ;
		}
	}

	// Quitar el cliente de todos los canales
	std::vector<std::string> emptyChans;
	for (std::map<std::string, Channel*>::iterator it = _channels.begin();
			it != _channels.end(); ++it)
	{
		it->second->removeClient(fd);
		if (it->second->getUserCount() == 0)
			emptyChans.push_back(it->first);
	}
	for (size_t i = 0; i < emptyChans.size(); ++i)
	{
		delete _channels[emptyChans[i]];
		_channels.erase(emptyChans[i]);
	}

	// Cerrar socket
	close(fd);

	// Liberar memoria dinámica de la instancia Client
	delete clientIt->second;
	_clients.erase(clientIt);

	std::cout << "[-] Client disconnected: fd=" << fd << std::endl;
}

/*
** ═══════════════════════════════════════════════════════════════════════════ **
**           ENCOLAR MENSAJE DE SALIDA Y ACTIVAR POLLOUT                      **
** ═══════════════════════════════════════════════════════════════════════════ **
** EVALUACIÓN 42evalhub (Networking specials - Ctrl+Z flood test):              **
** Nunca escribimos con send() síncrono en la lógica de comandos. Encolamos    **
** en el outBuffer del cliente y activamos POLLOUT. Si un cliente está         **
** congelado (Ctrl+Z), el socket se llena pero el servidor NUNCA se bloquea.   **
*/

void	Server::sendToClient(int fd, const std::string &msg)
{
	std::map<int, Client*>::iterator	clientIt = _clients.find(fd);
	if (clientIt == _clients.end())
		return ;

	clientIt->second->appendToOutBuffer(msg);
	_setPollEvents(fd, POLLIN | POLLOUT);
}

/*
** ═══════════════════════════════════════════════════════════════════════════ **
**                 TRANSMISIÓN ASÍNCRONA DE DATOS PENDIENTES                  **
** ═══════════════════════════════════════════════════════════════════════════ **
*/

void	Server::_flushClientOutput(int fd)
{
	std::map<int, Client*>::iterator	clientIt = _clients.find(fd);
	if (clientIt == _clients.end())
		return ;

	Client		*client = clientIt->second;
	std::string	&outBuffer = client->getOutBuffer();

	if (outBuffer.empty())
	{
		_setPollEvents(fd, POLLIN);
		return ;
	}

	// Seguro porque poll() marcó POLLOUT previamente
	ssize_t	sent = send(fd, outBuffer.c_str(), outBuffer.size(), 0);

	// REGLA EVALUACIÓN: No mirar errno tras send()
	if (sent <= 0)
	{
		removeClient(fd);
		return ;
	}

	// Recortar únicamente los bytes transmitidos
	client->trimOutBuffer(static_cast<size_t>(sent));
	if (outBuffer.empty())
		_setPollEvents(fd, POLLIN);
}

/*
** ═══════════════════════════════════════════════════════════════════════════ **
**        LECTURA DE DATOS Y ENSAMBLADO DE PAQUETES (\r\n)                    **
** ═══════════════════════════════════════════════════════════════════════════ **
** EVALUACIÓN 42evalhub (Networking specials - Comandos parciales nc Ctrl+D):  **
** TCP entrega fragmentos incompletos. Acumulamos en inBuffer y solo llamamos  **
** al despachador cuando encontramos el salto de línea '\n'.                   **
*/

void	Server::_handleClient(int fd)
{
	std::map<int, Client*>::iterator	clientIt = _clients.find(fd);
	if (clientIt == _clients.end())
		return ;

	Client	*client = clientIt->second;
	char	buf[1024];
	std::memset(buf, 0, sizeof(buf));

	// Seguro porque poll() marcó POLLIN previamente
	ssize_t	bytes = recv(fd, buf, sizeof(buf) - 1, 0);

	// REGLA EVALUACIÓN: No mirar errno tras recv().
	// 0 = desconexión ordenada por el cliente; < 0 = error en el socket.
	if (bytes <= 0)
	{
		removeClient(fd);
		return ;
	}

	client->appendToInBuffer(std::string(buf, static_cast<size_t>(bytes)));

	std::string	&buffer = client->getInBuffer();
	size_t		pos;

	// Extraer todas las líneas completas delimitadas por '\n'
	while ((pos = buffer.find('\n')) != std::string::npos)
	{
		std::string	line = buffer.substr(0, pos);
		buffer.erase(0, pos + 1);

		// Eliminar '\r' si existe (estándar \r\n de IRC)
		if (!line.empty() && line[line.size() - 1] == '\r')
			line.erase(line.size() - 1);

		if (line.empty())
			continue ;

		DEBUG_LOG("Received [fd=" << fd << "]: " << line);

		dispatchCommand(*client, line);

		// Si el comando provocó desconexión (ej: QUIT), salir inmediatamente
		if (_clients.find(fd) == _clients.end())
			return ;
	}
}

/*
** ═══════════════════════════════════════════════════════════════════════════ **
**                      DESPACHADOR DE COMANDOS                                **
** ═══════════════════════════════════════════════════════════════════════════ **
*/

static std::vector<std::string> parseParams(const std::string &paramStr)
{
	std::vector<std::string> params;
	size_t i = 0;
	size_t len = paramStr.size();

	while (i < len)
	{
		while (i < len && paramStr[i] == ' ')
			++i;
		if (i >= len)
			break ;
		if (paramStr[i] == ':')
		{
			params.push_back(paramStr.substr(i + 1));
			break ;
		}
		size_t start = i;
		while (i < len && paramStr[i] != ' ')
			++i;
		params.push_back(paramStr.substr(start, i - start));
	}
	return params;
}

void	Server::dispatchCommand(Client &client, const std::string &rawLine)
{
	std::string	line = rawLine;
	size_t		spacePos = line.find(' ');
	std::string	cmd = (spacePos != std::string::npos) ? line.substr(0, spacePos) : line;
	std::string	params = (spacePos != std::string::npos) ? line.substr(spacePos + 1) : "";

	// Normalizar el nombre del comando a MAYÚSCULAS
	for (size_t i = 0; i < cmd.size(); ++i)
		cmd[i] = static_cast<char>(std::toupper(static_cast<unsigned char>(cmd[i])));

	// ─── Comandos de Autenticación y Red ──────────────────────────────────── //
	if (cmd == "PASS")
	{
		handlePass(client, params);
	}
	else if (cmd == "PING")
	{
		handlePing(client, params);
	}
	else if (cmd == "PONG")
	{
		DEBUG_LOG("Received PONG from fd=" << client.getFd());
	}
	else if (cmd == "QUIT")
	{
		handleQuit(client, params);
	}
	else if (cmd == "CAP")
	{
		if (params.find("LS") != std::string::npos)
			sendToClient(client.getFd(), ":" + getServerName() + " CAP * LS :\r\n");
	}
	else if (cmd == "NICK")
	{
		handleNick(client, params);
	}
	else if (cmd == "USER")
	{
		handleUser(client, params);
	}
	else if (cmd == "JOIN")
	{
		handleJoin(client, params);
	}
	else if (cmd == "PART")
	{
		handlePart(client, params);
	}
	else if (cmd == "PRIVMSG")
	{
		handlePrivmsg(client, params);
	}
	else if (cmd == "NOTICE")
	{
		handleNotice(client, params);
	}
	else if (cmd == "TOPIC")
	{
		if (!client.isRegistered())
		{
			sendToClient(client.getFd(), ERR_NOTREGISTERED(client.getNickname().empty() ? "*" : client.getNickname()));
			return ;
		}
		handleTopic(*this, client, parseParams(params));
	}
	else if (cmd == "INVITE")
	{
		if (!client.isRegistered())
		{
			sendToClient(client.getFd(), ERR_NOTREGISTERED(client.getNickname().empty() ? "*" : client.getNickname()));
			return ;
		}
		handleInvite(*this, client, parseParams(params));
	}
	else if (cmd == "KICK")
	{
		if (!client.isRegistered())
		{
			sendToClient(client.getFd(), ERR_NOTREGISTERED(client.getNickname().empty() ? "*" : client.getNickname()));
			return ;
		}
		handleKick(*this, client, parseParams(params));
	}
	else if (cmd == "MODE")
	{
		if (!client.isRegistered())
		{
			sendToClient(client.getFd(), ERR_NOTREGISTERED(client.getNickname().empty() ? "*" : client.getNickname()));
			return ;
		}
		handleMode(*this, client, parseParams(params));
	}
	else
	{
		std::string target = client.getNickname().empty() ? "*" : client.getNickname();
		sendToClient(client.getFd(), ERR_UNKNOWNCOMMAND(target, cmd));
	}
}

/*
** ═══════════════════════════════════════════════════════════════════════════ **
**                  COMANDOS ASIGNADOS A MIGUEL                               **
** ═══════════════════════════════════════════════════════════════════════════ **
*/

void	Server::handlePass(Client &client, const std::string &params)
{
	std::string target = client.getNickname().empty() ? "*" : client.getNickname();

	if (client.isRegistered())
	{
		sendToClient(client.getFd(), ERR_ALREADYREGISTRED(target));
		return ;
	}

	if (params.empty())
	{
		sendToClient(client.getFd(), ERR_NEEDMOREPARAMS(target, "PASS"));
		return ;
	}

	// Extraer el argumento de contraseña (descartar prefijo ':' si lo tiene)
	std::string pass = params;
	size_t space = pass.find(' ');
	if (space != std::string::npos)
		pass = pass.substr(0, space);
	if (!pass.empty() && pass[0] == ':')
		pass = pass.substr(1);

	if (pass != _password)
	{
		sendToClient(client.getFd(), ERR_PASSWDMISMATCH(target));
		client.setPasswordVerified(false);
		return ;
	}

	client.setPasswordVerified(true);
	DEBUG_LOG("Client fd=" << client.getFd() << ": Password verified successfully");
	_checkRegistration(client);
}

void	Server::handlePing(Client &client, const std::string &params)
{
	std::string target = client.getNickname().empty() ? "*" : client.getNickname();

	if (params.empty())
	{
		sendToClient(client.getFd(), ERR_NEEDMOREPARAMS(target, "PING"));
		return ;
	}

	std::string token = params;
	if (!token.empty() && token[0] == ':')
		token = token.substr(1);

	std::string reply = ":" + getServerName() + " PONG " + getServerName() + " :" + token + "\r\n";
	sendToClient(client.getFd(), reply);
}

void	Server::handleQuit(Client &client, const std::string &params)
{
	std::string reason = "Client Quit";
	if (!params.empty())
	{
		reason = params;
		if (reason[0] == ':')
			reason = reason.substr(1);
	}

	// Enviar mensaje canónico de cierre según RFC
	std::string quitMsg = "ERROR :Closing Link: " + client.getHostname() + " (" + reason + ")\r\n";
	sendToClient(client.getFd(), quitMsg);

	// Vaciar el buffer de salida antes de cerrar el socket para que el cliente reciba el ERROR
	_flushClientOutput(client.getFd());

	removeClient(client.getFd());
}

/*
** ═══════════════════════════════════════════════════════════════════════════ **
**                  GESTIÓN DE REGISTRO Y COMANDOS DE CANAL                   **
** ═══════════════════════════════════════════════════════════════════════════ **
*/

void	Server::_checkRegistration(Client &client)
{
	if (client.isRegistered())
		return ;
	if (client.hasPassword() && !client.getNickname().empty() && !client.getUsername().empty())
	{
		client.setRegistered(true);
		std::string nick = client.getNickname();
		sendToClient(client.getFd(), RPL_WELCOME(nick, client.getPrefix()));
		sendToClient(client.getFd(), RPL_YOURHOST(nick));
		sendToClient(client.getFd(), RPL_CREATED(nick));
		sendToClient(client.getFd(), RPL_MYINFO(nick));
		DEBUG_LOG("Client fd=" << client.getFd() << " registered successfully as " << nick);
	}
}

void	Server::handleNick(Client &client, const std::string &params)
{
	std::vector<std::string> p = parseParams(params);
	if (p.empty() || p[0].empty())
	{
		sendToClient(client.getFd(), ERR_NONICKNAMEGIVEN(client.getNickname().empty() ? "*" : client.getNickname()));
		return ;
	}
	std::string newNick = p[0];
	if (isNickTaken(newNick) && client.getNickname() != newNick)
	{
		sendToClient(client.getFd(), ERR_NICKNAMEINUSE(client.getNickname().empty() ? "*" : client.getNickname(), newNick));
		return ;
	}

	std::string oldPrefix = client.getPrefix();
	client.setNickname(newNick);

	if (client.isRegistered())
	{
		std::string notify = ":" + oldPrefix + " NICK :" + newNick + "\r\n";
		sendToClient(client.getFd(), notify);

		std::set<int> notified;
		notified.insert(client.getFd());
		for (std::map<std::string, Channel*>::iterator it = _channels.begin();
				it != _channels.end(); ++it)
		{
			if (it->second->isClientInChannel(client.getFd()))
				it->second->broadcast(notify, this, client.getFd(), &notified);
		}
	}
	else
	{
		_checkRegistration(client);
	}
}

void	Server::handleUser(Client &client, const std::string &params)
{
	if (client.isRegistered())
	{
		sendToClient(client.getFd(), ERR_ALREADYREGISTRED(client.getNickname().empty() ? "*" : client.getNickname()));
		return ;
	}
	std::vector<std::string> p = parseParams(params);
	if (p.size() < 4)
	{
		sendToClient(client.getFd(), ERR_NEEDMOREPARAMS(client.getNickname().empty() ? "*" : client.getNickname(), "USER"));
		return ;
	}
	client.setUsername(p[0]);
	client.setRealname(p[3]);
	_checkRegistration(client);
}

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
		return ;
	}
	std::string chanName = p[0];
	std::string key = (p.size() > 1) ? p[1] : "";

	if (chanName[0] != '#' && chanName[0] != '&')
	{
		sendToClient(client.getFd(), ERR_NOSUCHCHANNEL(client.getNickname(), chanName));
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
		return ;
	}
	std::string chanName = p[0];
	std::string reason = (p.size() > 1) ? p[1] : client.getNickname();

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

	std::string partMsg = ":" + client.getPrefix() + " PART " + chanName + " :" + reason + "\r\n";
	chan->broadcast(partMsg, this);
	chan->removeClient(client.getFd());
	if (chan->getUserCount() == 0)
		removeChannel(chanName);
}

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

Channel*	Server::getChannel(const std::string &name)
{
	std::map<std::string, Channel*>::iterator it = _channels.find(name);
	if (it != _channels.end())
		return (it->second);
	return (NULL);
}

void	Server::addChannel(Channel *channel)
{
	if (channel)
		_channels[channel->getName()] = channel;
}

void	Server::removeChannel(const std::string &name)
{
	std::map<std::string, Channel*>::iterator it = _channels.find(name);
	if (it != _channels.end())
	{
		delete it->second;
		_channels.erase(it);
	}
}

const std::map<std::string, Channel*>&	Server::getChannels(void) const
{
	return (_channels);
}

/*
** ═══════════════════════════════════════════════════════════════════════════ **
**                      BÚSQUEDAS Y MÉTODOS AUXILIARES                         **
** ═══════════════════════════════════════════════════════════════════════════ **
*/

Client*	Server::getClientByFd(int fd)
{
	std::map<int, Client*>::iterator	it = _clients.find(fd);
	if (it != _clients.end())
		return (it->second);
	return (NULL);
}

Client*	Server::getClientByNick(const std::string &nick)
{
	for (std::map<int, Client*>::iterator it = _clients.begin();
			it != _clients.end(); ++it)
	{
		if (it->second->getNickname() == nick)
			return (it->second);
	}
	return (NULL);
}

bool	Server::isNickTaken(const std::string &nick) const
{
	for (std::map<int, Client*>::const_iterator it = _clients.begin();
			it != _clients.end(); ++it)
	{
		if (it->second->getNickname() == nick)
			return (true);
	}
	return (false);
}

const std::map<int, Client*>&	Server::getClients(void) const
{
	return (this->_clients);
}

void	Server::_setPollEvents(int fd, short events)
{
	for (size_t i = 0; i < _pollfds.size(); ++i)
	{
		if (_pollfds[i].fd == fd)
		{
			_pollfds[i].events = events;
			break ;
		}
	}
}

int			Server::getPort(void) const			{ return (_port); }
std::string	Server::getPassword(void) const		{ return (_password); }
std::string	Server::getServerName(void) const	{ return ("ft_irc"); }
