
#include "../includes/Channel.hpp"
#include "../includes/Client.hpp"
#include "../includes/Server.hpp"

// Constructors and destructor

Channel::Channel()
    : _name(""),
      _topic(""),
      _password(""),
      _userLimit(0),
      _modeInviteOnly(false),
      _modeTopicRestricted(true),
      _hasPassword(false),
      _hasLimit(false)
{
}

Channel::Channel(std::string name)
    : _name(name),
      _topic(""),
      _password(""),
      _userLimit(0),
      _modeInviteOnly(false),
      _modeTopicRestricted(true),
      _hasPassword(false),
      _hasLimit(false)
{
}

Channel::Channel(const Channel &copy)
    : _name(copy._name),
      _topic(copy._topic),
      _password(copy._password),
      _userLimit(copy._userLimit),
      _modeInviteOnly(copy._modeInviteOnly),
      _modeTopicRestricted(copy._modeTopicRestricted),
      _hasPassword(copy._hasPassword),
      _hasLimit(copy._hasLimit),
      _clients(copy._clients),
      _operators(copy._operators),
      _invitedFds(copy._invitedFds)
{
}

Channel &Channel::operator=(const Channel &copy)
{
    if (this != &copy)
    {
        _name = copy._name;
        _topic = copy._topic;
        _password = copy._password;
        _userLimit = copy._userLimit;
        _modeInviteOnly = copy._modeInviteOnly;
        _modeTopicRestricted = copy._modeTopicRestricted;
        _hasPassword = copy._hasPassword;
        _hasLimit = copy._hasLimit;
        _clients = copy._clients;
        _operators = copy._operators;
        _invitedFds = copy._invitedFds;
    }
    return (*this);
}

Channel::~Channel()
{
    // El servidor gestiona la memoria de los clientes.
}

// Getters

std::string Channel::getName() const
{
    return (_name);
}

std::string Channel::getTopic() const
{
    return (_topic);
}

std::string Channel::getPassword() const
{
    return (_password);
}

size_t Channel::getLimit() const
{
    return (_userLimit);
}

size_t Channel::getUserCount() const
{
    return (_clients.size());
}

bool Channel::isInviteOnlyChannel() const
{
    return (_modeInviteOnly);
}

bool Channel::isTopicRestricted() const
{
    return (_modeTopicRestricted);
}

bool Channel::hasPassword() const
{
    return (_hasPassword);
}

bool Channel::hasLimit() const
{
    return (_hasLimit);
}

const std::map<int, Client*>& Channel::getClients() const
{
    return (_clients);
}

// Setters

void Channel::setTopic(const std::string &topic)
{
    _topic = topic;
}

void Channel::setPassword(const std::string &pwd)
{
    _password = pwd;
    _hasPassword = !pwd.empty();

    if (!_hasPassword)
        _password.clear();
}

void Channel::setLimit(size_t limit)
{
    _userLimit = limit;
    _hasLimit = (limit > 0);
}

void Channel::setInviteOnly(bool state)
{
    _modeInviteOnly = state;
}

void Channel::setTopicRestricted(bool state)
{
    _modeTopicRestricted = state;
}

// Client management

void Channel::addClient(Client *client)
{
    if (client)
        _clients[client->getFd()] = client;
}

void Channel::removeClient(int fd)
{
    _clients.erase(fd);
    _operators.erase(fd);
    _invitedFds.erase(fd);
}

bool Channel::isClientInChannel(int fd) const
{
    return (_clients.find(fd) != _clients.end());
}

// Operator management

void Channel::addOperator(int fd)
{
    if (isClientInChannel(fd))
        _operators.insert(fd);
}

void Channel::removeOperator(int fd)
{
    _operators.erase(fd);
}

bool Channel::isOperator(int fd) const
{
    return (_operators.find(fd) != _operators.end());
}

// Broadcast

void Channel::broadcast(const std::string &message,
                        Server *server,
                        int excludeFd,
                        std::set<int> *notified)
{
    if (!server)
        return;

    for (std::map<int, Client*>::const_iterator it = _clients.begin();
         it != _clients.end(); ++it)
    {
        int targetFd = it->first;

        if (targetFd == excludeFd)
            continue;

        if (notified && notified->find(targetFd) != notified->end())
            continue;

        server->sendToClient(targetFd, message);

        if (notified)
            notified->insert(targetFd);
    }
}

// Invitation management

void Channel::addInvite(int fd)
{
    _invitedFds.insert(fd);
}

void Channel::removeInvite(int fd)
{
    _invitedFds.erase(fd);
}

bool Channel::isInvited(int fd) const
{
    return (_invitedFds.find(fd) != _invitedFds.end());
}

