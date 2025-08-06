#include "../server/server.hpp"
using asio::ip::tcp;

typedef struct {
    GtkWidget * username;
    GtkWidget * password;
    GtkWidget * window;
    
} LoginData;

class Db {
    sqlite3 *db = nullptr;
public: 
    Db(std::string username) 
    : username_(std::move(username)){
        connect();
    }
    bool connect() {
        std::string db_path = std::format("{}.db", username_);
        int rc = sqlite3_open(db_path.data(), &db);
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
private:
    std::string username_;
};

class Client {
public:
    Client(asio::io_context &io, std::string username) 
    : socket_(tcp::socket(io)), endpoint_(tcp::endpoint(asio::ip::make_address("127.0.0.1"), 1234)) {
        socket_.connect(endpoint_);
        asio::write(socket_, asio::buffer(username.data(), username.size()));
    }
    void update() {

    }
    void sendmsg() {

    }
    
private:
    tcp::socket socket_;
    tcp::endpoint endpoint_;
};

class Ui {
public:
    Ui(int argc, char **argv) {
        // first, get username
        // second, connect to server and db, start updating and wait
        GtkApplication *app = gtk_application_new("org.example.GtkApp", G_APPLICATION_DEFAULT_FLAGS);
        g_signal_connect(app, "activate", G_CALLBACK(login_window), NULL);
        int status = g_application_run(G_APPLICATION(app), argc, argv);
        g_object_unref(app);
    }

    static void new_chat_button(GtkWidget *widget, gpointer data) {

    }

    static void chat_window(GtkWidget *window) {
        GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
        gtk_window_set_child(GTK_WINDOW(window), box);
        
        GtkWidget *label = gtk_label_new("chats");
        gtk_widget_set_size_request(label, 50, 30);
        gtk_box_append(GTK_BOX(box), label);  

        GtkWidget *button = gtk_button_new_with_label("new chat");
        g_signal_connect(button, "clicked", G_CALLBACK(new_chat_button), nullptr);
        gtk_box_append(GTK_BOX(box), button);


        gtk_window_present(GTK_WINDOW(window));

    }

    static void login_window(GtkApplication *app, gpointer user_data) {
        GtkWidget *window = gtk_application_window_new(app);
        gtk_window_set_title(GTK_WINDOW(window), "chat app");
        gtk_window_set_default_size(GTK_WINDOW(window), 400, 200);

        GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
        gtk_window_set_child(GTK_WINDOW(window), box);

        GtkWidget *label = gtk_label_new("chat");
        gtk_widget_set_size_request(label, 50, 30);
        gtk_box_append(GTK_BOX(box), label);  

        GtkWidget *hbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
        gtk_box_append(GTK_BOX(box), hbox);

        GtkWidget *username = gtk_entry_new();
        gtk_widget_set_size_request(username, 20, 30);
        gtk_entry_set_placeholder_text(GTK_ENTRY(username), "username");    
        gtk_box_append(GTK_BOX(hbox), username);  

        GtkWidget *password = gtk_entry_new();
        gtk_widget_set_size_request(password, 20, 30);
        gtk_entry_set_placeholder_text(GTK_ENTRY(password), "password");    
        gtk_box_append(GTK_BOX(hbox), password);  

        GtkWidget *button = gtk_button_new_with_label("login");
        LoginData *dt = g_new(LoginData, 1);
        dt->username = username;
        dt->password = password;
        dt->window = window;
        g_signal_connect(button, "clicked", G_CALLBACK(login_button), dt);
        gtk_box_append(GTK_BOX(hbox), button);

        gtk_window_present(GTK_WINDOW(window));
    }

    static void login_button(GtkWidget *widget, gpointer data) {
        LoginData *dt = (LoginData*)data; 
        GtkEntry *username_entry = GTK_ENTRY(dt->username);
        GtkEntry *password_entry = GTK_ENTRY(dt->password);
        const char *username_text = gtk_editable_get_text(GTK_EDITABLE(username_entry));
        const char *password_text = gtk_editable_get_text(GTK_EDITABLE(password_entry));
        g_print("Username: %s\n", username_text);
        g_print("password: %s\n", password_text);
        chat_window(dt->window);

        Db *db = connect_to_db(username_text);
        Client *client = connect_to_server(username_text);
    }

    static Client *connect_to_server(const char * username) {
        asio::io_context io;
        Client *client = new Client(io, username);
        return client;
    }

    static Db * connect_to_db(const char * username) {
        Db *db = new Db(username);
        return db;
    }

    void send_message() {

    }

    void get_messages() {

    }

};



int main(int argc, char **argv) {
    Ui ui(argc, argv);
    
    while (true) {
        std::string input;
        if (!std::getline(std::cin, input)) {
            break; 
        }
        input+="\n";
    }
}