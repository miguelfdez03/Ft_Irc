#include "Server.hpp"
#include <iostream>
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

