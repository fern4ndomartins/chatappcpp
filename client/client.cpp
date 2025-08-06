#include "../server/server.hpp"
using asio::ip::tcp;

class Db {
    sqlite3 *db = nullptr;
public: 
    Db() {
        connect();
    }
    bool connect() {
        int rc = sqlite3_open("chat.db", &db);
        if (rc != SQLITE_OK) {
            fprintf(stderr, "Cannot open database: %s\n", sqlite3_errmsg(db));
            sqlite3_close(db);
            db = nullptr;
            return false;
        }
        return true;
    }
    

    ~Db() {
        if (db) sqlite3_close(db);
    }
};

class Ui {
public:
    Ui() {
        QApplication app();
        QPushButton button("Hello, Qt!");
        button.resize(200, 60);
        button.show();
        app.exec();
    }

};

class Client {
public:
    Client(asio::io_context &io, std::string username) 
    : socket_(tcp::socket(io)), endpoint_(tcp::endpoint(asio::ip::make_address("127.0.0.1"), 1234)) {
        socket_.connect(endpoint_);
        asio::write(socket_, asio::buffer(username.data(), username.size()));
    }
    void connect() {

    }
    
private:
    tcp::socket socket_;
    tcp::endpoint endpoint_;
};

int main() {
    Ui ui;
    asio::io_context io;
    Client client(io, "fernando");
    Db db;
    while (true) {
        std::string input;
        if (!std::getline(std::cin, input)) {
            break; 
        }
        input+="\n";
    }
}