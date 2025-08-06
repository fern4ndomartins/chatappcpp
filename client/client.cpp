#include "../server/server.hpp"
using asio::ip::tcp;

class Db {
    sqlite3 *db = nullptr;
public: 
    Db(std::string username) 
    : username_(std::move(username)){
        connect();
    }
  
    struct MessageObject {
        int id;
        std::string sender;
        std::string receiver;
        std::string message;
        std::time_t timestamp;
    };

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

    void execute_query(const std::string &query) {
        char *err_msg = nullptr;
        if (sqlite3_exec(db, query.c_str(), nullptr, nullptr, &err_msg) != SQLITE_OK) {
            std::cerr << "SQL error: " << err_msg << std::endl;
            sqlite3_free(err_msg);
        }
    }

    void initDatabase() {
        std::string users_sql = R"(
            CREATE TABLE IF NOT EXISTS users (
                username TEXT PRIMARY KEY,
                public_key TEXT,
                private_key TEXT
            );
        )";

        std::string messages_sql = R"(
            CREATE TABLE IF NOT EXISTS messages (
                id INTEGER PRIMARY KEY AUTOINCREMENT,
                sender TEXT,
                receiver TEXT,
                message TEXT,
                timestamp INTEGER,
                FOREIGN KEY(sender) REFERENCES users(username),
                FOREIGN KEY(receiver) REFERENCES users(username)
            );
        )";

        execute_query(users_sql);
        execute_query(messages_sql);
    }

    bool user_exists(const std::string &username) {
        std::string sql = "SELECT 1 FROM users WHERE username = ? LIMIT 1;";
        sqlite3_stmt *stmt;
        bool exists = false;

        if (sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
            sqlite3_bind_text(stmt, 1, username.c_str(), -1, SQLITE_TRANSIENT);
            if (sqlite3_step(stmt) == SQLITE_ROW) exists = true;
        }

        sqlite3_finalize(stmt);
        return exists;
    }
    
    void add_user(const std::string &username) {
        if (user_exists(username)) {
            std::cout << "User already exists: " << username << std::endl;
            return;
        }

        std::string sql = "INSERT INTO users (username, public_key, private_key) VALUES (?, NULL, NULL);";
        sqlite3_stmt *stmt;

        if (sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
            sqlite3_bind_text(stmt, 1, username.c_str(), -1, SQLITE_TRANSIENT);
            if (sqlite3_step(stmt) != SQLITE_DONE)
                std::cerr << "Error inserting user\n";
        } else {
            std::cerr << "Failed to prepare insert user\n";
        }

        sqlite3_finalize(stmt);
    }

    void clear_all_chats() {
        std::string sql1 = "DELETE FROM messages;";
        std::string sql2 = "DELETE FROM users;";
        execute_query(sql1);
        execute_query(sql2);
        std::cout << "removed all chats\n";
    }
    
    void add_message(const std::string &sender, const std::string &receiver, const std::string &message) {
        if (!user_exists(sender) && !user_exists(receiver)) {
            std::cerr << "Sender or receiver does not exist\n";
            
            return;
        }

        std::string sql = R"(
            INSERT INTO messages (sender, receiver, message, timestamp)
            VALUES (?, ?, ?, ?);
        )";

        sqlite3_stmt *stmt;
        time_t now = time(nullptr);

        if (sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
            sqlite3_bind_text(stmt, 1, sender.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_text(stmt, 2, receiver.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_text(stmt, 3, message.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_int64(stmt, 4, static_cast<sqlite3_int64>(now));

            if (sqlite3_step(stmt) != SQLITE_DONE)
                std::cerr << "Error inserting message\n";
        } else {
            std::cerr << "Failed to prepare insert message\n";
        }

        sqlite3_finalize(stmt);
    }

    std::vector<MessageObject> get_messages(const std::string& username) {
        std::vector<MessageObject> messages;

        std::string sql = R"(
            SELECT id, sender, receiver, message, timestamp
            FROM messages
            WHERE sender = ? OR receiver = ?
            ORDER BY timestamp ASC;
        )";

        sqlite3_stmt* stmt;
        if (sqlite3_prepare_v2(db, sql.c_str(), -1, &stmt, nullptr) == SQLITE_OK) {
            sqlite3_bind_text(stmt, 1, username.c_str(), -1, SQLITE_TRANSIENT);
            sqlite3_bind_text(stmt, 2, username.c_str(), -1, SQLITE_TRANSIENT);

            while (sqlite3_step(stmt) == SQLITE_ROW) {
                MessageObject msg;
                msg.id        = sqlite3_column_int(stmt, 0);
                msg.sender    = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 1));
                msg.receiver  = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 2));
                msg.message   = reinterpret_cast<const char*>(sqlite3_column_text(stmt, 3));
                msg.timestamp = static_cast<time_t>(sqlite3_column_int64(stmt, 4));

                messages.push_back(msg);
            }
        } else {
            std::cerr << "Failed to prepare get_messages statement.\n";
        }

        sqlite3_finalize(stmt);
        return messages;
    }

    std::vector<std::string> get_all_usernames() {
        std::vector<std::string> usernames;
        const char* sql = "SELECT username FROM users;";
        sqlite3_stmt* stmt;

        if (sqlite3_prepare_v2(db, sql, -1, &stmt, nullptr) != SQLITE_OK) {
            std::cerr << "Failed to prepare statement: " << sqlite3_errmsg(db) << "\n";
            return usernames;
        }

        while (sqlite3_step(stmt) == SQLITE_ROW) {
            const unsigned char* username = sqlite3_column_text(stmt, 0);
            if (username) {
                usernames.emplace_back(reinterpret_cast<const char*>(username));
            }
        }

        sqlite3_finalize(stmt);
        return usernames;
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
    : socket_(tcp::socket(io)), endpoint_(tcp::endpoint(asio::ip::make_address("127.0.0.1"), 1234)), 
    username_(std::move(username)) {

    }

    void update() {
        socket_.connect(endpoint_);
        std::string ask_update = std::format("update\n%s", username_);
        asio::write(socket_, asio::buffer(ask_update.data(), ask_update.size()));
    }

    void send_message(std::string receiver, std::string sender, std::string message) {
        socket_.connect(endpoint_);
        std::string full_message = std::format("%s\n%s\n%s", sender, receiver, message);
        asio::write(socket_, asio::buffer(full_message.data(), full_message.size()));
    }
    
private:
    tcp::socket socket_;
    tcp::endpoint endpoint_;
    std::string username_;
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

    typedef struct {
        GtkWidget * username;
        GtkWidget * password;
        GtkWidget * window;  
        Db* db;
        Client *client;  
    } LoginData;
    typedef struct {
        std::string sender;
        std::string receiver;
        std::string username;
        GtkWidget * textfield;  
        GtkWidget * messagetimeline;  
        Db* db;
        Client *client;  
    } NewMessageData;
    typedef struct {
        GtkWidget * window;  
        Db* db;
        Client *client;  
        std::string username;
        std::string receiver;
    } WindowData;
    typedef struct {
        Db * db;
        GtkWidget * textfield;
    } NewUserData;

    static void add_user_button(GtkWidget *widget, gpointer data) {
        NewUserData *ndt = (NewUserData *)data;
        Db* db = ndt->db;
        GtkWidget * textfield= ndt->textfield;
        const char *name = gtk_editable_get_text(GTK_EDITABLE(GTK_ENTRY(textfield)));
        std::string name_string = std::move(name);
        db->add_user(name_string);
        g_print("added user %s", name_string.data());
    }

    static void clear_all_chats(GtkWidget *widget, gpointer data) {
        Db * db = (Db *)data;
        db->clear_all_chats();
    }

    static void send_message_button(GtkWidget *widget, gpointer data) {
        NewMessageData *nmsgdt = (NewMessageData*) data;
        std::string receiver = nmsgdt->receiver;
        std::string sender = nmsgdt->sender;
        GtkWidget *box = nmsgdt->messagetimeline;

        std::string message = std::move(gtk_editable_get_text(GTK_EDITABLE(GTK_ENTRY(nmsgdt->textfield))));

        GtkWidget *label = gtk_label_new(message.data());
        gtk_widget_set_size_request(label, 50, 30);
        if (nmsgdt->username != sender) {
            gtk_widget_set_halign(GTK_WIDGET(label), GTK_ALIGN_START);
        } else {
            gtk_widget_set_halign(GTK_WIDGET(label), GTK_ALIGN_END);
        } 
        
        gtk_box_append(GTK_BOX(box), label);

        Client * client = nmsgdt->client;
        Db * db = nmsgdt->db;

        db->add_message(sender, receiver, message);
        client->send_message(sender, receiver, message);
    }

    static void chat_window(GtkWidget *widget, gpointer data) {
        WindowData *wdt = (WindowData*)data;
        GtkWidget *window = wdt->window;
        Db *db = wdt->db; 
        Client *client = wdt->client; 
        GtkWidget *scrolled_window = gtk_scrolled_window_new();
        gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scrolled_window), GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);

        GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
        gtk_widget_set_vexpand(box, TRUE);
        gtk_widget_set_hexpand(box, TRUE);
        gtk_scrolled_window_set_child(GTK_SCROLLED_WINDOW(scrolled_window), box);
        gtk_window_set_child(GTK_WINDOW(window), scrolled_window);
        

        GtkWidget *label = gtk_label_new(wdt->receiver.data());        
        gtk_widget_set_size_request(label, 50, 30);
        gtk_box_append(GTK_BOX(box), label);

        auto messages = db->get_messages(wdt->receiver);        

        for (const auto &msg : messages) {
            GtkWidget *messagelabel = gtk_label_new(msg.message.data());
            gtk_widget_set_size_request(messagelabel, 50, 30);
            if (msg.sender != wdt->username) {
                gtk_widget_set_halign(GTK_WIDGET(messagelabel), GTK_ALIGN_START);
            } else {
                gtk_widget_set_halign(GTK_WIDGET(messagelabel), GTK_ALIGN_END);
            } 
            
            gtk_box_append(GTK_BOX(box), messagelabel);
            
        }
        
        GtkWidget *newmessagebox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);

        GtkWidget *new_message_textfield = gtk_entry_new();
        gtk_widget_set_size_request(new_message_textfield, 20, 30);
        gtk_entry_set_placeholder_text(GTK_ENTRY(new_message_textfield), "...");    
        gtk_box_append(GTK_BOX(newmessagebox), new_message_textfield);

        NewMessageData *nmsgdt = new NewMessageData();
        nmsgdt->client = client;
        nmsgdt->db = db;
        nmsgdt->messagetimeline = box;
        nmsgdt->textfield = new_message_textfield;
        nmsgdt->receiver = wdt->receiver;
        nmsgdt->sender = wdt->username;
        nmsgdt->username = wdt->username;
        GtkWidget *new_message_button = gtk_button_new_with_label("send");
        g_signal_connect(new_message_button, "clicked", G_CALLBACK(send_message_button), nmsgdt);
        gtk_box_append(GTK_BOX(newmessagebox), new_message_button);

        gtk_box_append(GTK_BOX(box), newmessagebox);

        gtk_window_present(GTK_WINDOW(window));
    }   

    static void chats_window(GtkWidget *window, Client* client, Db* db, std::string username) {

        GtkWidget *box = gtk_box_new(GTK_ORIENTATION_VERTICAL, 10);
        gtk_window_set_child(GTK_WINDOW(window), box);

        GtkWidget *label = gtk_label_new("chats");
        gtk_widget_set_size_request(label, 50, 30);
        gtk_box_append(GTK_BOX(box), label);

        db->initDatabase();

        auto users = db->get_all_usernames();
        for (const auto &u : users) {
            GtkWidget *chatbutton = gtk_button_new_with_label(u.c_str());
            WindowData *ldt = new WindowData;
            ldt->db = db;
            ldt->client = client;
            ldt->window = window;
            ldt->receiver = u;
            ldt->username = username;
            g_signal_connect(chatbutton, "clicked", G_CALLBACK(chat_window), ldt);
            gtk_box_append(GTK_BOX(box), chatbutton); 
        }

        GtkWidget *button1 = gtk_button_new_with_label("clear all chats");
        g_signal_connect(button1, "clicked", G_CALLBACK(clear_all_chats), db);
        gtk_box_append(GTK_BOX(box), button1);

        GtkWidget *adduserbox = gtk_box_new(GTK_ORIENTATION_HORIZONTAL, 10);
        gtk_box_append(GTK_BOX(box), adduserbox);

        GtkWidget *addusertextfield = gtk_entry_new();
        gtk_widget_set_size_request(addusertextfield, 20, 30);
        gtk_entry_set_placeholder_text(GTK_ENTRY(addusertextfield), "username");
        gtk_box_append(GTK_BOX(adduserbox), addusertextfield);   

        NewUserData *ndt = g_new(NewUserData, 1);
        ndt->db = db;
        ndt->textfield = addusertextfield;

        GtkWidget *adduserbutton = gtk_button_new_with_label("add user");
        g_signal_connect(adduserbutton, "clicked", G_CALLBACK(add_user_button), ndt);
        gtk_box_append(GTK_BOX(adduserbox), adduserbutton);

        gtk_window_present(GTK_WINDOW(window));

    }
    // MAINN WINDOW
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

        Db *db = connect_to_db(username_text);
        Client *client = connect_to_server(username_text);

        dt->client = client;
        dt->db = db;

        chats_window(dt->window, dt->client, dt->db, std::move(username_text));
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