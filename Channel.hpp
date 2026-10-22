
#ifndef CHANNEL_HPP
#define CHANNEL_HPP

#include <string>
#include <map>
#include <set>
#include <cstddef>

class Client;
class Server;

class Channel
{
private:
    std::string             _name;
    std::string             _topic;
    std::string             _password;
    size_t                  _userLimit;

    // Channel modes
    bool                    _modeInviteOnly;      // +i
    bool                    _modeTopicRestricted;  // +t
    bool                    _hasPassword;         // +k
    bool                    _hasLimit;            // +l

    // Channel users and operators
    std::map<int, Client*>  _clients;
    std::set<int>           _operators;
    std::set<int>           _invitedFds;

public:
    Channel();
    Channel(std::string name);
    Channel(const Channel &copy);
    Channel &operator=(const Channel &copy);
    ~Channel();

    // Getters
    std::string getName() const;
    std::string getTopic() const;
    std::string getPassword() const;
    size_t getLimit() const;
    size_t getUserCount() const;

    bool isInviteOnlyChannel() const;
    bool isTopicRestricted() const;
    bool hasPassword() const;
    bool hasLimit() const;

    const std::map<int, Client*>& getClients() const;

    // Setters
    void setTopic(const std::string &topic);
    void setPassword(const std::string &pwd);
    void setLimit(size_t limit);
    void setInviteOnly(bool state);
    void setTopicRestricted(bool state);

    // Client management
    void addClient(Client *client);
    void removeClient(int fd);
    bool isClientInChannel(int fd) const;

    // Operator management
    void addOperator(int fd);
    void removeOperator(int fd);
    bool isOperator(int fd) const;

    // Broadcast through the Server output queue
    void broadcast(const std::string &message,
                   Server *server,
                   int excludeFd = -1,
                   std::set<int> *notified = NULL);

    // Invitation management
    void addInvite(int fd);
    void removeInvite(int fd);
    bool isInvited(int fd) const;
};

#endif

