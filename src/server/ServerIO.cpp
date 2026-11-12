#include "Server.hpp"
#include <iostream>
#include <set>
/*
** ═══════════════════════════════════════════════════════════════════════════ **
**                    DESCONECTAR Y LIMPIAR UN CLIENTE                         **
** ═══════════════════════════════════════════════════════════════════════════ **
*/

void	Server::removeClient(int fd, const std::string &quitReason)
{
	std::map<int, Client*>::iterator	clientIt = _clients.find(fd);
	if (clientIt == _clients.end())
		return ;

	// Avisar a los demás miembros de sus canales (una sola vez por usuario)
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
		if (client->isPendingDisconnect())
		{
			removeClient(fd, client->getQuitReason());
			return ;
		}
		_setPollEvents(fd, POLLIN);
		return ;
	}

	// Seguro porque poll() marcó POLLOUT previamente
	ssize_t	sent = send(fd, outBuffer.c_str(), outBuffer.size(), 0);

	// REGLA EVALUACIÓN: No mirar errno tras send()
	if (sent <= 0)
	{
		removeClient(fd, client->isPendingDisconnect() ? client->getQuitReason() : "Client Quit");
		return ;
	}

	// Recortar únicamente los bytes transmitidos
	client->trimOutBuffer(static_cast<size_t>(sent));
	if (outBuffer.empty())
	{
		if (client->isPendingDisconnect())
		{
			removeClient(fd, client->getQuitReason());
			return ;
		}
		_setPollEvents(fd, POLLIN);
	}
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
		removeClient(fd, client->isPendingDisconnect() ? client->getQuitReason() : "Client Quit");
		return ;
	}

	if (client->isPendingDisconnect())
		return ;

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
		if (_clients.find(fd) == _clients.end() || client->isPendingDisconnect())
			return ;
	}
}

