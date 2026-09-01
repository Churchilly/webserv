#ifndef EVENTS_HPP
# define EVENTS_HPP

enum SocketType {
    SOCKET_LISTENER,
    SOCKET_CLIENT,
    SOCKET_CGI
};

struct EventContext {
    SocketType type;
    void*      instance; // cast ServerListener*-ServerClient* according to type
};

#endif
