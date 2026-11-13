#include "Server.hpp"
#include <iostream>
#include <set>

void	Server::removeClient(int fd, const std::string &quitReason)
{
	std::map<int, Client*>::iterator	clientIt = _clients.find(fd);
	if (clientIt == _clients.end())
		return ;

	if (clientIt->second->isRegistered())
	{
		std::string quitMsg = ":" + clientIt->second->getPrefix() + " QUIT :" + quitReason + "\r\n";
		std::set<int> notified;
		notified.insert(fd);
		for (std::map<std::string, Channel*>::iterator it = _channels.begin();
				it != _channels.end(); ++it)
		{
			if (it->second->isClientInChannel(fd))
				it->second->broadcast(quitMsg, this, fd, &notified);
		}
	}

	for (std::vector<struct pollfd>::iterator it = _pollfds.begin();
			it != _pollfds.end(); ++it)
	{
		if (it->fd == fd)
		{
			_pollfds.erase(it);
			break ;
		}
	}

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

	close(fd);

	delete clientIt->second;
	_clients.erase(clientIt);

	std::cout << "[-] Client disconnected: fd=" << fd << std::endl;
}

void	Server::sendToClient(int fd, const std::string &msg)
{
	std::map<int, Client*>::iterator	clientIt = _clients.find(fd);
	if (clientIt == _clients.end())
		return ;

	clientIt->second->appendToOutBuffer(msg);
	_setPollEvents(fd, POLLIN | POLLOUT);
}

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

	ssize_t	sent = send(fd, outBuffer.c_str(), outBuffer.size(), 0);

	if (sent <= 0)
	{
		removeClient(fd);
		return ;
	}

	client->trimOutBuffer(static_cast<size_t>(sent));
	if (outBuffer.empty())
		_setPollEvents(fd, POLLIN);
}

void	Server::_handleClient(int fd)
{
	std::map<int, Client*>::iterator	clientIt = _clients.find(fd);
	if (clientIt == _clients.end())
		return ;

	Client	*client = clientIt->second;
	char	buf[1024];
	std::memset(buf, 0, sizeof(buf));

	ssize_t	bytes = recv(fd, buf, sizeof(buf) - 1, 0);

	if (bytes <= 0)
	{
		removeClient(fd);
		return ;
	}

	client->appendToInBuffer(std::string(buf, static_cast<size_t>(bytes)));

	std::string	&buffer = client->getInBuffer();
	size_t		pos;

	while ((pos = buffer.find('\n')) != std::string::npos)
	{
		std::string	line = buffer.substr(0, pos);
		buffer.erase(0, pos + 1);

		if (!line.empty() && line[line.size() - 1] == '\r')
			line.erase(line.size() - 1);

		if (line.empty())
			continue ;

		DEBUG_LOG("Received [fd=" << fd << "]: " << line);

		dispatchCommand(*client, line);

		if (_clients.find(fd) == _clients.end())
			return ;
	}
}

