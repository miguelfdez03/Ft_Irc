#include "Server.hpp"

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



int			Server::getPort(void) const			{ return (_port); }
std::string	Server::getPassword(void) const		{ return (_password); }
std::string	Server::getServerName(void) const	{ return ("ft_irc"); }

