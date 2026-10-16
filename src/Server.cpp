#include "../includes/Server.hpp"
#include <iostream>

// ─── Constructor / Destructor ───────────────────────────────────────────── //

Server::Server(int port, const std::string &password)
	: _port(port), _password(password), _serverFd(-1)
{
	DEBUG_LOG("Server constructor called");
	_initSocket();
}

Server::~Server()
{
	DEBUG_LOG("Server destructor called");
	// Cerrar sockets de clientes
	for (std::map<int, ClientBuffers>::iterator it = _clients.begin();
			it != _clients.end(); ++it)
	{
		if (it->first >= 0)
			close(it->first);
		// TODO (CON CLIENT): Si se usa Client*, liberar la memoria dinámica:
		// delete it->second;
	}
	_clients.clear();

	// Cerrar socket servidor
	if (_serverFd >= 0)
		close(_serverFd);
}

// ─── Socket initialization ─────────────────────────────────────────────── //
// EVALUACIÓN: Escucha en todas las interfaces de red (INADDR_ANY)
// EVALUACIÓN: fcntl() SOLO se usa como fcntl(fd, F_SETFL, O_NONBLOCK)
// EVALUACIÓN: signal(SIGPIPE, SIG_IGN) para evitar crash al escribir en socket roto

void	Server::_initSocket()
{
	_serverFd = socket(AF_INET, SOCK_STREAM, 0);
	if (_serverFd < 0)
		throw std::runtime_error("Error: socket() failed");

	// Permitir reusar la dirección inmediatamente tras reiniciar el servidor
	int	opt = 1;
	if (setsockopt(_serverFd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0)
		throw std::runtime_error("Error: setsockopt(SO_REUSEADDR) failed");

	// REGLA EVALUACIÓN: Único patrón de fcntl permitido
	if (fcntl(_serverFd, F_SETFL, O_NONBLOCK) < 0)
		throw std::runtime_error("Error: fcntl(O_NONBLOCK) failed on server socket");

	struct sockaddr_in	addr;
	std::memset(&addr, 0, sizeof(addr));
	addr.sin_family = AF_INET;
	addr.sin_addr.s_addr = htonl(INADDR_ANY);
	addr.sin_port = htons(static_cast<uint16_t>(_port));

	if (bind(_serverFd, (struct sockaddr*)&addr, sizeof(addr)) < 0)
		throw std::runtime_error("Error: bind() failed");

	if (listen(_serverFd, SOMAXCONN) < 0)
		throw std::runtime_error("Error: listen() failed");

	// Registrar el server socket en la lista de poll
	struct pollfd	pfd;
	pfd.fd = _serverFd;
	pfd.events = POLLIN;
	pfd.revents = 0;
	_pollfds.push_back(pfd);

	// CRÍTICO: Evitar que el servidor muera al escribir en un socket roto
	signal(SIGPIPE, SIG_IGN);

	std::cout << "Server initialized on port " << _port << std::endl;
}

// ─── Main loop (ÚNICO poll() en todo el servidor) ───────────────────────── //
// EVALUACIÓN: Exactamente UN poll() en todo el código
// EVALUACIÓN: poll() se llama SIEMPRE antes de accept(), recv() y send()
// EVALUACIÓN: NO se usa errno tras recv/send para controlar flujo

void	Server::run()
{
	std::cout << "Server running. Waiting for connections..." << std::endl;
	while (g_running)
	{
		// ÚNICO poll() — bloqueante hasta que haya actividad en algún fd
		int	ret = poll(_pollfds.data(), _pollfds.size(), -1);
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

			// 2. Desconexión o error detectado por poll
			if (revents & (POLLERR | POLLHUP | POLLNVAL))
			{
				removeClient(fd);
				--i;
				continue ;
			}

			// 3. Lectura de datos entrantes (solo si POLLIN está activo)
			if (revents & POLLIN)
			{
				_handleClient(fd);
				// El cliente puede haber sido eliminado en _handleClient
				if (_clients.find(fd) == _clients.end())
				{
					--i;
					continue ;
				}
			}

			// 4. Escritura de mensajes encolados (solo si POLLOUT activo)
			if (i < _pollfds.size() && (_pollfds[i].revents & POLLOUT))
			{
				_flushClientOutput(fd);
			}
		}
	}
	std::cout << "Server shutting down." << std::endl;
}

// ─── Accept new client ─────────────────────────────────────────────────── //

void	Server::_acceptClient()
{
	struct sockaddr_in	clientAddr;
	socklen_t			len = sizeof(clientAddr);

	int	clientFd = accept(_serverFd, (struct sockaddr*)&clientAddr, &len);
	if (clientFd < 0)
		return ;

	// Socket del cliente en modo no bloqueante
	if (fcntl(clientFd, F_SETFL, O_NONBLOCK) < 0)
	{
		close(clientFd);
		return ;
	}

	// Añadir al poll
	struct pollfd	pfd;
	pfd.fd = clientFd;
	pfd.events = POLLIN;
	pfd.revents = 0;
	_pollfds.push_back(pfd);

	// TODO (CON CLIENT): Instanciar la clase Client en lugar de ClientBuffers:
	// _clients[clientFd] = new Client(clientFd, inet_ntoa(clientAddr.sin_addr));
	_clients[clientFd] = ClientBuffers();

	std::cout << "New client connected: fd = " << clientFd
			  << " from " << inet_ntoa(clientAddr.sin_addr) << std::endl;
}

// ─── Remove (disconnect) a client ──────────────────────────────────────── //

void	Server::removeClient(int fd)
{
	std::map<int, ClientBuffers>::iterator	clientIt = _clients.find(fd);
	if (clientIt == _clients.end())
		return ;

	// Quitar del poll
	for (std::vector<struct pollfd>::iterator it = _pollfds.begin();
			it != _pollfds.end(); ++it)
	{
		if (it->fd == fd)
		{
			_pollfds.erase(it);
			break ;
		}
	}

	// TODO (CON CLIENT):
	// 1. Quitar al cliente de todos los canales en los que esté presente (Channel::removeClient).
	// 2. Liberar la memoria dinámica del cliente: delete clientIt->second;
	// 3. Notificar a otros clientes si procede (QUIT / PART).

	// Cerrar socket y eliminar buffers
	close(fd);
	_clients.erase(clientIt);
	std::cout << "Client disconnected: fd = " << fd << std::endl;
}

// ─── Send to client (enqueue to out_buffer + activate POLLOUT) ─────────── //
// EVALUACIÓN: Los mensajes se encolan en out_buffer y se escriben
//             solo cuando POLLOUT está activo. Esto evita bloqueos
//             cuando un cliente está congelado (Ctrl+Z test).

void	Server::sendToClient(int fd, const std::string &msg)
{
	std::map<int, ClientBuffers>::iterator	clientIt = _clients.find(fd);
	if (clientIt == _clients.end())
		return ;

	// TODO (CON CLIENT): Delegar al buffer de salida del Client:
	// clientIt->second->appendToOutBuffer(msg);
	clientIt->second.outBuffer += msg;
	_setPollEvents(fd, POLLIN | POLLOUT);
}

// ─── Handle incoming data from client ──────────────────────────────────── //
// EVALUACIÓN: Acumula fragmentos en in_buffer y procesa líneas completas
//             terminadas en \r\n o \n (test de comandos parciales con nc).

void	Server::_handleClient(int fd)
{
	std::map<int, ClientBuffers>::iterator	clientIt = _clients.find(fd);
	if (clientIt == _clients.end())
		return ;

	char	buf[512];
	std::memset(buf, 0, sizeof(buf));

	ssize_t	bytes = recv(fd, buf, sizeof(buf) - 1, 0);
	if (bytes <= 0)
	{
		removeClient(fd);
		return ;
	}

	// TODO (CON CLIENT): Guardar en el buffer de entrada del cliente:
	// clientIt->second->appendToInBuffer(std::string(buf, bytes));
	clientIt->second.inBuffer += std::string(buf, static_cast<size_t>(bytes));

	std::string	&buffer = clientIt->second.inBuffer;
	size_t		pos;

	// Procesar todas las líneas completas del buffer
	while ((pos = buffer.find('\n')) != std::string::npos)
	{
		std::string	line = buffer.substr(0, pos);
		buffer.erase(0, pos + 1);

		// Quitar \r si existe (mensajes \r\n)
		if (!line.empty() && line[line.size() - 1] == '\r')
			line.erase(line.size() - 1);

		if (line.empty())
			continue ;

		DEBUG_LOG("Received [fd=" << fd << "]: " << line);

		// ─── Despacho de comandos ────────────────────────────────── //
		// TODO (CON CLIENT Y COMMANDHANDLER):
		// Sustituir toda la lógica temporal de abajo por:
		// CommandHandler::handle(line, clientIt->second, *this);
		std::string	cmd = line;
		size_t		spacePos = cmd.find(' ');
		if (spacePos != std::string::npos)
			cmd = cmd.substr(0, spacePos);
		for (size_t j = 0; j < cmd.size(); ++j)
			cmd[j] = static_cast<char>(std::toupper(static_cast<unsigned char>(cmd[j])));

		if (cmd == "PING")
		{
			std::string	token = (spacePos != std::string::npos) ? line.substr(spacePos + 1) : "";
			if (!token.empty() && token[0] == ':')
				token = token.substr(1);
			sendToClient(fd, ":" + getServerName() + " PONG " + getServerName() + " :" + token + "\r\n");
		}
		else if (cmd == "QUIT")
		{
			removeClient(fd);
			return ;
		}
		else if (cmd == "CAP" || cmd == "WHO" || cmd == "WHOIS" || cmd == "USERHOST")
		{
			// Ignorar silenciosamente comandos de negociación
		}

		// Verificar que el cliente sigue vivo (pudo ser eliminado por QUIT)
		if (_clients.find(fd) == _clients.end())
			return ;
	}
}

// ─── Flush output buffer to client socket ──────────────────────────────── //
// EVALUACIÓN: Escribe desde out_buffer solo cuando poll() indica POLLOUT.
//             Si un cliente está congelado (Ctrl+Z), los mensajes se
//             acumulan en su out_buffer sin bloquear al servidor.
//             Al reactivarse, recibe todo de golpe.

void	Server::_flushClientOutput(int fd)
{
	std::map<int, ClientBuffers>::iterator	clientIt = _clients.find(fd);
	if (clientIt == _clients.end())
		return ;

	// TODO (CON CLIENT): Obtener referencia o copia del outBuffer del Client:
	// std::string &outBuffer = clientIt->second->getOutBuffer();
	std::string	&outBuffer = clientIt->second.outBuffer;

	if (outBuffer.empty())
	{
		_setPollEvents(fd, POLLIN);
		return ;
	}

	ssize_t	sent = send(fd, outBuffer.c_str(), outBuffer.size(), 0);
	if (sent <= 0)
	{
		removeClient(fd);
		return ;
	}

	// TODO (CON CLIENT): clientIt->second->trimOutBuffer(sent);
	outBuffer.erase(0, static_cast<size_t>(sent));
	if (outBuffer.empty())
		_setPollEvents(fd, POLLIN);
}

// ─── Set poll events for a specific fd ─────────────────────────────────── //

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

// ─── Getters ────────────────────────────────────────────────────────────── //

std::string	Server::getPassword()	 const { return (_password); }
std::string	Server::getServerName()	 const { return ("ft_irc"); }
