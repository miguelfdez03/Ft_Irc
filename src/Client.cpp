#include "Client.hpp"

/*
** CONSTRUCTORS AND DESTRUCTOR
*/

Client::Client(void)
    : _fd(-1),
      _hostname(""),
      _clientIP(""),
      _nickname(""),
      _username(""),
      _realname(""),
      _hasPassword(false),
      _isRegistered(false),
      _pendingDisconnect(false),
      _quitReason("Client Quit"),
      _invitedTo(),
      _inBuffer(""),
      _outBuffer("")
{
}

Client::Client(int fd, const std::string &hostname)
    : _fd(fd),
      _hostname(hostname),
      _clientIP(hostname),
      _nickname(""),
      _username(""),
      _realname(""),
      _hasPassword(false),
      _isRegistered(false),
      _pendingDisconnect(false),
      _quitReason("Client Quit"),
      _invitedTo(),
      _inBuffer(""),
      _outBuffer("")
{
}

Client::Client(const Client &other)
    : _fd(other._fd),
      _hostname(other._hostname),
      _clientIP(other._clientIP),
      _nickname(other._nickname),
      _username(other._username),
      _realname(other._realname),
      _hasPassword(other._hasPassword),
      _isRegistered(other._isRegistered),
      _pendingDisconnect(other._pendingDisconnect),
      _quitReason(other._quitReason),
      _invitedTo(other._invitedTo),
      _inBuffer(other._inBuffer),
      _outBuffer(other._outBuffer)
{
}

Client &Client::operator=(const Client &other)
{
    if (this != &other)
    {
        _fd = other._fd;
        _hostname = other._hostname;
        _clientIP = other._clientIP;
        _nickname = other._nickname;
        _username = other._username;
        _realname = other._realname;
        _hasPassword = other._hasPassword;
        _isRegistered = other._isRegistered;
        _pendingDisconnect = other._pendingDisconnect;
        _quitReason = other._quitReason;
        _invitedTo = other._invitedTo;
        _inBuffer = other._inBuffer;
        _outBuffer = other._outBuffer;
    }
    return (*this);
}

Client::~Client(void)
{
    // Server::removeClient(fd) se encarga de cerrar el socket.
}

/*
** GETTERS
*/

int Client::getFd(void) const
{
    return (_fd);
}

const std::string &Client::getHostname(void) const
{
    return (_hostname);
}

const std::string &Client::getNickname(void) const
{
    return (_nickname);
}

const std::string &Client::getUsername(void) const
{
    return (_username);
}

const std::string &Client::getRealname(void) const
{
    return (_realname);
}

const std::string &Client::getIP(void) const
{
    return (_clientIP);
}

bool Client::hasPassword(void) const
{
    return (_hasPassword);
}

bool Client::isRegistered(void) const
{
    return (_isRegistered);
}

bool Client::isPendingDisconnect(void) const
{
    return (_pendingDisconnect);
}

const std::string &Client::getQuitReason(void) const
{
    return (_quitReason);
}

/*
** SETTERS
*/

void Client::setNickname(const std::string &nick)
{
    _nickname = nick;
}

void Client::setUsername(const std::string &user)
{
    _username = user;
}

void Client::setRealname(const std::string &real)
{
    _realname = real;
}

void Client::setPasswordVerified(bool verified)
{
    _hasPassword = verified;
}

void Client::setRegistered(bool registered)
{
    _isRegistered = registered;
}

void Client::setIP(const std::string &ip)
{
    _clientIP = ip;
}

void Client::setPendingDisconnect(bool state)
{
    _pendingDisconnect = state;
}

void Client::setQuitReason(const std::string &reason)
{
    _quitReason = reason;
}

/*
** IRC PREFIX
*/

std::string Client::getPrefix(void) const
{
    std::string nick = _nickname.empty() ? "*" : _nickname;
    std::string user = _username.empty() ? "*" : _username;

    return (nick + "!" + user + "@" + _hostname);
}

/*
** INPUT BUFFER
*/

std::string &Client::getInBuffer(void)
{
    return (_inBuffer);
}

const std::string &Client::getInBuffer(void) const
{
    return (_inBuffer);
}

void Client::appendToInBuffer(const std::string &data)
{
    _inBuffer += data;
}

void Client::eraseInBuffer(size_t length)
{
    if (length >= _inBuffer.size())
        _inBuffer.clear();
    else
        _inBuffer.erase(0, length);
}

void Client::clearInBuffer(void)
{
    _inBuffer.clear();
}

/*
** OUTPUT BUFFER
*/

std::string &Client::getOutBuffer(void)
{
    return (_outBuffer);
}

const std::string &Client::getOutBuffer(void) const
{
    return (_outBuffer);
}

void Client::appendToOutBuffer(const std::string &data)
{
    _outBuffer += data;
}

void Client::trimOutBuffer(size_t sentBytes)
{
    if (sentBytes >= _outBuffer.size())
        _outBuffer.clear();
    else
        _outBuffer.erase(0, sentBytes);
}

void Client::clearOutBuffer(void)
{
    _outBuffer.clear();
}

/*
** CHANNEL INVITATIONS
*/

void Client::addInvite(const std::string &channelName)
{
    _invitedTo.insert(channelName);
}

void Client::removeInvite(const std::string &channelName)
{
    _invitedTo.erase(channelName);
}

bool Client::isInvitedTo(const std::string &channelName) const
{
    return (_invitedTo.find(channelName) != _invitedTo.end());
}