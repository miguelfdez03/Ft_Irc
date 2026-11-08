#ifndef SERVER_HPP
# define SERVER_HPP

# include "./CodeUtils.hpp"
# include "./Client.hpp"
# include "./Channel.hpp"
# include "./NumericReplies.hpp"

# include <string>
# include <map>
# include <vector>
# include <cstring>
# include <cstdlib>
# include <cctype>

# include <sys/socket.h>
# include <netinet/in.h>
# include <arpa/inet.h>
# include <unistd.h>
# include <fcntl.h>
# include <poll.h>
# include <csignal>

/*
** ═══════════════════════════════════════════════════════════════════════════ **
**                             CLASE SERVER                                    **
** ═══════════════════════════════════════════════════════════════════════════ **
** Núcleo del servidor IRC.                                                    **
** Administra:                                                                 **
**  1. Socket servidor no bloqueante en todas las interfaces (0.0.0.0).        **
**  2. Bucle único de eventos multiplexado mediante poll().                    **
**  3. Ciclo de vida y almacenamiento de punteros a instancias de Client.      **
**  4. Buffers de lectura y escritura asíncrona (anti-bloqueos en Ctrl+Z).     **
**  5. Despachador de comandos y lógica de red (PASS, PING, PONG, QUIT, CAP).  **
** ═══════════════════════════════════════════════════════════════════════════ **
*/

class Server
{
	private:
		int							_port;
		std::string					_password;
		int							_serverFd;
		std::vector<struct pollfd>		_pollfds;
		std::map<int, Client*>			_clients;
		std::map<std::string, Channel*>	_channels;

		// ─── Métodos Internos de Red (Capa TCP) ──────────────────────────── //
		void	_initSocket(void);
		void	_acceptClient(void);
		void	_handleClient(int fd);
		void	_flushClientOutput(int fd);
		void	_setPollEvents(int fd, short events);
		void	_checkRegistration(Client &client);

		// ─── Prohibidos (Forma Canónica Ortodoxa) ────────────────────────── //
		Server(void) { throw invalidConstructorCall(); }
		Server(const Server &other) { (void)other; throw invalidConstructorCall(); }
		Server &operator=(const Server &other) { (void)other; throw invalidConstructorCall(); }

	public:
		Server(int port, const std::string &password);
		~Server(void);

		// ─── Bucle Principal y Gestión de Clientes ───────────────────────── //
		void	run(void);
		void	removeClient(int fd, const std::string &quitReason = "Client Quit");
		void	sendToClient(int fd, const std::string &msg);

		// ─── Gestión de Canales ─────────────────────────────────────────── //
		Channel*								getChannel(const std::string &name);
		void									addChannel(Channel *channel);
		void									removeChannel(const std::string &name);
		const std::map<std::string, Channel*>	&getChannels(void) const;

		// ─── Despacho y Comandos ─────────────────────────────────────────── //
		void	dispatchCommand(Client &client, const std::string &rawLine);
		void	handlePass(Client &client, const std::string &params);
		void	handlePing(Client &client, const std::string &params);
		void	handleQuit(Client &client, const std::string &params);
		void	handleNick(Client &client, const std::string &params);
		void	handleUser(Client &client, const std::string &params);
		void	handleJoin(Client &client, const std::string &params);
		void	handlePart(Client &client, const std::string &params);
		void	handlePrivmsg(Client &client, const std::string &params);
		void	handleNotice(Client &client, const std::string &params);

		// ─── Búsqueda y Consultas de Clientes ────────────────────────────── //
		Client*								getClientByFd(int fd);
		Client*								getClientByNick(const std::string &nick);
		bool								isNickTaken(const std::string &nick) const;
		const std::map<int, Client*>		&getClients(void) const;

		// ─── Getters de Configuración ────────────────────────────────────── //
		int									getPort(void) const;
		std::string							getPassword(void) const;
		std::string							getServerName(void) const;
};

#endif
