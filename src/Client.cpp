#include "../includes/Client.hpp"

/*
** ═══════════════════════════════════════════════════════════════════════════ **
**                         CONSTRUCTORES Y DESTRUCTOR                          **
** ═══════════════════════════════════════════════════════════════════════════ **
*/

// Constructor privado por defecto (no utilizado directamente)
Client::Client(void)
	: _fd(-1), _hostname(""), _nickname(""), _username(""), _realname(""),
	  _hasPassword(false), _isRegistered(false), _inBuffer(""), _outBuffer("")
{
}

// Constructor principal: llamado cuando Server::_acceptClient acepta una conexión TCP.
// Inicializa al cliente en estado "no autenticado" (_hasPassword = false, _isRegistered = false).
Client::Client(int fd, const std::string &hostname)
	: _fd(fd), _hostname(hostname), _nickname(""), _username(""), _realname(""),
	  _hasPassword(false), _isRegistered(false), _inBuffer(""), _outBuffer("")
{
}

Client::Client(const Client &other)
	: _fd(other._fd), _hostname(other._hostname), _nickname(other._nickname),
	  _username(other._username), _realname(other._realname),
	  _hasPassword(other._hasPassword), _isRegistered(other._isRegistered),
	  _inBuffer(other._inBuffer), _outBuffer(other._outBuffer)
{
}

Client &Client::operator=(const Client &other)
{
	if (this != &other)
	{
		this->_fd = other._fd;
		this->_hostname = other._hostname;
		this->_nickname = other._nickname;
		this->_username = other._username;
		this->_realname = other._realname;
		this->_hasPassword = other._hasPassword;
		this->_isRegistered = other._isRegistered;
		this->_inBuffer = other._inBuffer;
		this->_outBuffer = other._outBuffer;
	}
	return (*this);
}

Client::~Client(void)
{
	// El cierre del file descriptor (close(_fd)) se realiza en Server::removeClient(fd)
	// para mantener la gestión de recursos de red centralizada en el servidor.
}

/*
** ═══════════════════════════════════════════════════════════════════════════ **
**                             GETTERS Y SETTERS                               **
** ═══════════════════════════════════════════════════════════════════════════ **
*/

int Client::getFd(void) const
{
	return (this->_fd);
}

const std::string &Client::getHostname(void) const
{
	return (this->_hostname);
}

const std::string &Client::getNickname(void) const
{
	return (this->_nickname);
}

void Client::setNickname(const std::string &nick)
{
	this->_nickname = nick;
}

const std::string &Client::getUsername(void) const
{
	return (this->_username);
}

void Client::setUsername(const std::string &user)
{
	this->_username = user;
}

const std::string &Client::getRealname(void) const
{
	return (this->_realname);
}

void Client::setRealname(const std::string &real)
{
	this->_realname = real;
}

/*
** getPrefix:
** Genera el prefijo canónico del usuario según el RFC 2812:
** "<nickname>!<username>@<hostname>"
** Utilizado al reenviar comandos a otros clientes (PRIVMSG, JOIN, PART, etc.).
*/
std::string Client::getPrefix(void) const
{
	std::string nick = this->_nickname.empty() ? "*" : this->_nickname;
	std::string user = this->_username.empty() ? "*" : this->_username;
	return (nick + "!" + user + "@" + this->_hostname);
}

/*
** ═══════════════════════════════════════════════════════════════════════════ **
**                        CONTROL DE AUTENTICACIÓN                             **
** ═══════════════════════════════════════════════════════════════════════════ **
*/

bool Client::hasPassword(void) const
{
	return (this->_hasPassword);
}

void Client::setPasswordVerified(bool verified)
{
	this->_hasPassword = verified;
}

bool Client::isRegistered(void) const
{
	return (this->_isRegistered);
}

void Client::setRegistered(bool registered)
{
	this->_isRegistered = registered;
}

/*
** ═══════════════════════════════════════════════════════════════════════════ **
**                     GESTIÓN DE BUFFERS TCP (inBuffer)                       **
** ═══════════════════════════════════════════════════════════════════════════ **
** Explicación para Miguel:                                                    **
** En TCP, la llamada a recv() puede entregar fragmentos incompletos de líneas **
** (por ejemplo, el test del subject: 'com', luego 'man', luego 'd\n').        **
** Acumulamos en _inBuffer mediante appendToInBuffer().                        **
** Una vez extraída una línea completa en Server::_handleClient(), se recorta  **
** mediante eraseInBuffer() o substr().                                        **
*/

std::string &Client::getInBuffer(void)
{
	return (this->_inBuffer);
}

const std::string &Client::getInBuffer(void) const
{
	return (this->_inBuffer);
}

void Client::appendToInBuffer(const std::string &data)
{
	this->_inBuffer += data;
}

void Client::eraseInBuffer(size_t length)
{
	if (length >= this->_inBuffer.size())
		this->_inBuffer.clear();
	else
		this->_inBuffer.erase(0, length);
}

void Client::clearInBuffer(void)
{
	this->_inBuffer.clear();
}

/*
** ═══════════════════════════════════════════════════════════════════════════ **
**                     GESTIÓN DE BUFFERS TCP (outBuffer)                      **
** ═══════════════════════════════════════════════════════════════════════════ **
** Explicación para Miguel:                                                    **
** Para no bloquear el servidor si un cliente tiene la conexión saturada o     **
** congelada (test de Ctrl+Z con flood en canal), los mensajes salientes nunca **
** se envían con send() inmediato en la lógica del comando.                    **
** Se encolan aquí con appendToOutBuffer() y se activa POLLOUT en poll().      **
** Cuando poll() avisa que el socket está listo para escribir, se llama a      **
** send() y se recortan los bytes realmente transmitidos con trimOutBuffer().  **
*/

std::string &Client::getOutBuffer(void)
{
	return (this->_outBuffer);
}

const std::string &Client::getOutBuffer(void) const
{
	return (this->_outBuffer);
}

void Client::appendToOutBuffer(const std::string &data)
{
	this->_outBuffer += data;
}

void Client::trimOutBuffer(size_t sentBytes)
{
	if (sentBytes >= this->_outBuffer.size())
		this->_outBuffer.clear();
	else
		this->_outBuffer.erase(0, sentBytes);
}

void Client::clearOutBuffer(void)
{
	this->_outBuffer.clear();
}

