#include "Server.hpp"
#include <iostream>

void	Server::_initSocket(void)
{
	_serverFd = socket(AF_INET, SOCK_STREAM, 0);
	if (_serverFd < 0)
		throw std::runtime_error("Error: socket() creation failed");

	int	opt = 1;
	if (setsockopt(_serverFd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0)
		throw std::runtime_error("Error: setsockopt(SO_REUSEADDR) failed");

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

	struct pollfd	pfd;
	pfd.fd = _serverFd;
	pfd.events = POLLIN;
	pfd.revents = 0;
	_pollfds.push_back(pfd);

	signal(SIGPIPE, SIG_IGN);

	std::cout << "[INFO] Server initialized and listening on port " << _port << std::endl;
}

void	Server::run(void)
{
	std::cout << "[INFO] Server running. Waiting for connections..." << std::endl;

	while (g_running)
	{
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

			if (fd == _serverFd)
			{
				if (revents & POLLIN)
					_acceptClient();
				continue ;
			}

			if (revents & (POLLERR | POLLHUP | POLLNVAL))
			{
				removeClient(fd);
				--i;
				continue ;
			}

			if (revents & POLLIN)
			{
				_handleClient(fd);
				if (_clients.find(fd) == _clients.end())
				{
					--i;
					continue ;
				}
			}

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

void	Server::_acceptClient(void)
{
	struct sockaddr_in	clientAddr;
	socklen_t			len = sizeof(clientAddr);

	int	clientFd = accept(_serverFd, (struct sockaddr*)&clientAddr, &len);
	if (clientFd < 0)
		return ;

	if (fcntl(clientFd, F_SETFL, O_NONBLOCK) < 0)
	{
		close(clientFd);
		return ;
	}

	struct pollfd	pfd;
	pfd.fd = clientFd;
	pfd.events = POLLIN;
	pfd.revents = 0;
	_pollfds.push_back(pfd);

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

