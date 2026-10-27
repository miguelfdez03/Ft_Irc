#ifndef OPERATORCOMMANDS_HPP
#define OPERATORCOMMANDS_HPP

#include <vector>
#include <string>

class Server;
class Client;

void handleTopic(Server &server, Client &client, const std::vector<std::string> &params);
void handleInvite(Server &server, Client &client, const std::vector<std::string> &params);
void handleKick(Server &server, Client &client, const std::vector<std::string> &params);
void handleMode(Server &server, Client &client, const std::vector<std::string> &params);

#endif