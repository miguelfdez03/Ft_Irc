#ifndef SERVER_HPP
# define SERVER_HPP

# include "./CodeUtils.hpp"

# include <string>
# include <map>
# include <vector>
# include <cstring>
# include <cstdlib>

# include <sys/socket.h>
# include <netinet/in.h>
# include <arpa/inet.h>
# include <unistd.h>
# include <fcntl.h>
# include <poll.h>
# include <csignal>

// ─── Estructura interna temporal para los buffers de cada cliente ──────── //
// TODO (CON LA CLASE CLIENT):
// 1. Incluir header: #include "Client.hpp" (o forward declaration si procede).
// 2. Eliminar este 'struct ClientBuffers'.
// 3. Cambiar el mapa de clientes a: std::map<int, Client*> _clients;
// 4. (Opcional/Recomendado) Añadir métodos de búsqueda:
//    - Client* getClientByFd(int fd);
//    - Client* getClientByNick(const std::string &nick);

struct	ClientBuffers
{
	std::string	inBuffer;
	std::string	outBuffer;
};

class	Server
{
	private:
		int								_port;
		std::string						_password;
		int								_serverFd;
		std::vector<struct pollfd>		_pollfds;
		// TODO (CON CLIENT): Cambiar a std::map<int, Client*> _clients;
		std::map<int, ClientBuffers>	_clients;

		// * Private methods (network internals) * //
		void	_initSocket();
		void	_acceptClient();
		void	_handleClient(int fd);
		void	_flushClientOutput(int fd);
		void	_setPollEvents(int fd, short events);

		// * Forbidden * //
		Server(void) { throw invalidConstructorCall(); }
		Server(const Server &other) { (void)other; throw invalidConstructorCall(); }
		Server &operator=(const Server &other) { (void)other; throw invalidConstructorCall(); }

	public:
		Server(int port, const std::string &password);
		~Server(void);

		// * Core * //
		void	run();
		void	removeClient(int fd);
		void	sendToClient(int fd, const std::string &msg);

		// * Getters * //
		std::string	getPassword() const;
		std::string	getServerName() const;
};

#endif
