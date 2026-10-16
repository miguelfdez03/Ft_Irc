#include "../includes/Server.hpp"
#include <csignal>
#include <cstdlib>
#include <iostream>

// ─── Signal handler for clean shutdown (SIGINT = Ctrl+C) ────────────────── //

static void	signalHandler(int sig)
{
	(void)sig;
	std::cout << "\nReceived signal, shutting down..." << std::endl;
	g_running = false;
}

// ─── Argument validation ────────────────────────────────────────────────── //

static bool	isValidPort(const std::string &portStr)
{
	if (portStr.empty())
		return (false);
	for (size_t i = 0; i < portStr.size(); ++i)
	{
		if (portStr[i] < '0' || portStr[i] > '9')
			return (false);
	}
	long	port = std::atol(portStr.c_str());
	return (port >= 1024 && port <= 65535);
}

// ─── Main ───────────────────────────────────────────────────────────────── //

int	main(int argc, char **argv)
{
	if (argc != 3)
	{
		std::cerr << "Usage: ./ircserv <port> <password>" << std::endl;
		return (1);
	}

	std::string	portStr(argv[1]);
	std::string	password(argv[2]);

	if (!isValidPort(portStr))
	{
		std::cerr << "Error: Invalid port. Must be a number between 1024 and 65535." << std::endl;
		return (1);
	}
	if (password.empty())
	{
		std::cerr << "Error: Password cannot be empty." << std::endl;
		return (1);
	}

	// Registrar señales
	signal(SIGINT, signalHandler);
	signal(SIGQUIT, signalHandler);

	try
	{
		int	port = std::atoi(portStr.c_str());
		Server	server(port, password);
		server.run();
	}
	catch (const std::exception &e)
	{
		std::cerr << e.what() << std::endl;
		return (1);
	}

	return (0);
}
