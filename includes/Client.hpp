#ifndef CLIENT_HPP
# define CLIENT_HPP

# include <string>
# include <set>

class Client {
private:
    int                     _fd;
    std::string             _hostname;
    std::string             _clientIP;
    std::string             _nickname;
    std::string             _username;
    std::string             _realname;
    bool                    _hasPassword;
    bool                    _isRegistered;
    bool                    _pendingDisconnect;
    std::set<std::string>   _invitedTo;
    std::string             _inBuffer;
    std::string             _outBuffer;

    Client(void);

public:
    Client(int fd, const std::string &hostname);
    Client(const Client &other);
    Client &operator=(const Client &other);
    ~Client(void);

    int                     getFd(void) const;
    const std::string       &getHostname(void) const;
    const std::string       &getNickname(void) const;
    const std::string       &getUsername(void) const;
    const std::string       &getRealname(void) const;
    const std::string       &getIP(void) const;

    bool                    hasPassword(void) const;
    bool                    isRegistered(void) const;
    bool                    isPendingDisconnect(void) const;

    void                    setNickname(const std::string &nick);
    void                    setUsername(const std::string &user);
    void                    setRealname(const std::string &real);
    void                    setPasswordVerified(bool verified);
    void                    setRegistered(bool registered);
    void                    setIP(const std::string &ip);
    void                    setPendingDisconnect(bool state);

    std::string             getPrefix(void) const;

    std::string             &getInBuffer(void);
    const std::string       &getInBuffer(void) const;
    void                    appendToInBuffer(const std::string &data);
    void                    eraseInBuffer(size_t length);
    void                    clearInBuffer(void);

    std::string             &getOutBuffer(void);
    const std::string       &getOutBuffer(void) const;
    void                    appendToOutBuffer(const std::string &data);
    void                    trimOutBuffer(size_t sentBytes);
    void                    clearOutBuffer(void);

    void                    addInvite(const std::string &channelName);
    void                    removeInvite(const std::string &channelName);
    bool                    isInvitedTo(const std::string &channelName) const;
};

#endif
