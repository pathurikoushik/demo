#ifndef LISTENER_H
#define LISTENER_H

#include <string>
#include <memory>
#include <netinet/in.h>

class Listener {
public:
    Listener(int port);
    ~Listener();

    void start();
    void stop();

private:
    int server_fd;
    struct sockaddr_in address;
    int opt;
    int addrlen;

    void handleConnection(int client_fd);
};

#endif // LISTENER_H