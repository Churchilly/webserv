#ifndef EVENTS_HPP
# define EVENTS_HPP

enum SocketType {
    SOCKET_LISTENER,
    SOCKET_CLIENT
};

struct EventContext {
    SocketType type;
    void*      instance; // cast ServerListener*-ServerClient* according to type
};

#endif
