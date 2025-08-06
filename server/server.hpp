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

#include <gtkmm/application.h>
#include <gtkmm/window.h>
#include <gtkmm/button.h>


using namespace boost;

typedef struct {
    std::string sender;
    std::string receiver;
    std::string text;
    time_t timestamp;
} Message;