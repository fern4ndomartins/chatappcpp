#include "server.hpp"
#include <stdio.h>
#include <thread>

using asio::ip::tcp;

class Session {
public:
    Session(tcp::socket socket, std::string sender_username, std::string receiver_username, bool first_message) 
    : socket_(std::move(socket)), sender_username_(std::move(sender_username)), 
    receiver_username_(std::move(receiver_username)), first_message_(first_message)
    {
        
    }
    void send_msg(std::string msg) {
        asio::write(socket_, asio::buffer(msg.data(), msg.size()));
    }
    void update() {
        
    }
private:
    tcp::socket socket_;   
    std::string sender_username_;   
    std::string receiver_username_;
    bool first_message_;
};

void handle_client(tcp::socket socket) {
    try {
        std::cout << "Connection from: " << socket.remote_endpoint() << "\n";
        std::string msg(1024, '\0');
        size_t length = socket.read_some(asio::buffer(msg));
        std::cout << "Username: " << msg << "\n";
        for (;;) {
            std::string msg(1024, '\0');
            size_t length = socket.read_some(asio::buffer(msg));
            asio::write(socket, asio::buffer(msg.data(), msg.length()));
            if (msg[0] == '*') break;
            printf("%s", msg);
        } 
    } catch (std::exception &e){
        std::cerr << "Exception: " << e.what() << "\n";
    }
}

int main() {
    try {
        asio::io_context io;
        tcp::endpoint endpoint(asio::ip::make_address("127.0.0.1"), 1234);
        tcp::acceptor acceptor(io, endpoint);    
        std::cout << "Listening on " << endpoint << "\n";
        while (true) {
            tcp::socket socket(io);
            acceptor.accept(socket);
            std::thread(handle_client, std::move(socket)).detach();
        }
    } catch (std::exception &e) {
        std::cout << "some error\n";
    }
    
    
}