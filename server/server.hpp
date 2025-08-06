#pragma once
#include <iostream>
#include <boost/asio.hpp>
#include <sqlite3.h>
#include <vector>
#include <openssl/err.h>
#include <openssl/ssl.h>
#include <openssl/aes.h>
#include <openssl/rsa.h>
#include <openssl/crypto.h>
#include <time.h>

#include <gtk/gtk.h>
#include <gtk-4.0/gtk/gtkwindow.h>
#include <gtk-4.0/gtk/gtkbox.h>
#include <gtk/gtkbox.h>
#include <gobject/gsignal.h>
#include <gtk/gtkentry.h>
#include <gtk-4.0/gtk/gtkeditable.h>
#include <gtk-4.0/gtk/gtkentry.h>
#include <gtk-4.0/gtk/gtkscrolledwindow.h>

#include <string>
#include <format>


using namespace boost;

typedef struct {
    std::string sender;
    std::string receiver;
    std::string text;
    time_t timestamp;
} Message;