/* Filename: Cliet.cpp
*    Author: Jacob Crumb
*  Due Date: 03/14/25
*Description: This file contains the client program for the Client/Server Project
*/
#include <iostream>
#include <string>
#include <fstream>
#include <vector>
#include <cstdlib>
#include <cstring>
#include <thread>
#include <mutex>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <openssl/evp.h>
#include <openssl/rand.h>
#include <openssl/aes.h>
#include <openssl/err.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <sys/time.h>
#include <time.h>
#include <signal.h>

using namespace std;

#define BUFFER_SIZE 1024

// Function prototypes
int connect_to_server(const char *server_ip, int port);
vector<unsigned char> encrypt_message(const string &message, const unsigned char *key, const unsigned char *iv);
string decrypt_message(const vector<unsigned char> &encrypted_data, const unsigned char *key, const unsigned char *iv);

int main(int argc, char *argv[]) {
    if (argc < 3) {
        cerr << "Usage: " << argv[0] << " <server_ip> <port>" << endl;
        return EXIT_FAILURE;
    }

    const char *server_ip = argv[1];
    int port = atoi(argv[2]);

    int client_socket = connect_to_server(server_ip, port);
    if (client_socket < 0) {
        cerr << "Failed to connect to server" << endl;
        return EXIT_FAILURE;
    }

    unsigned char key[32], iv[16];  
    RAND_bytes(key, sizeof(key));  // Generate AES key ONCE
    RAND_bytes(iv, sizeof(iv));    // Generate IV ONCE

    // Send key and IV to the server FIRST
    send(client_socket, key, sizeof(key), 0);
    send(client_socket, iv, sizeof(iv), 0);

    string message;
    while (true) {
        cout << "Enter message (type 'exit' to disconnect): ";
        getline(cin, message);

        if (message == "exit") {
            cout << "Disconnecting from server..." << endl;
            close(client_socket);
            return 0;
        }

        vector<unsigned char> encrypted_message = encrypt_message(message, key, iv);
        send(client_socket, encrypted_message.data(), encrypted_message.size(), 0);

        char buffer[BUFFER_SIZE] = {0};
        int bytes_received = recv(client_socket, buffer, BUFFER_SIZE, 0);
        if (bytes_received <= 0) {
            cerr << "Server closed the connection or an error occurred" << endl;
            close(client_socket);
            return EXIT_FAILURE;
        }

        vector<unsigned char> encrypted_response(buffer, buffer + bytes_received);
        string decrypted_response = decrypt_message(encrypted_response, key, iv);
        cout << "Server Response (Decrypted): " << decrypted_response << endl;
    }

    close(client_socket);
    return 0;
}

// **CONNECT TO SERVER**
int connect_to_server(const char *server_ip, int port) {
    struct sockaddr_in server_addr;
    int client_socket = socket(AF_INET, SOCK_STREAM, 0);
    if (client_socket == -1) {
        perror("Socket creation failed");
        return -1;
    }

    server_addr.sin_family = AF_INET;
    server_addr.sin_port = htons(port);
    inet_pton(AF_INET, server_ip, &server_addr.sin_addr);

    if (connect(client_socket, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0) {
        perror("Connection failed");
        return -1;
    }

    cout << "Connected to server at " << server_ip << ":" << port << endl;
    return client_socket;
}

// **ENCRYPT MESSAGE (AES)**
vector<unsigned char> encrypt_message(const string &message, const unsigned char *key, const unsigned char *iv) {
    EVP_CIPHER_CTX *ctx = EVP_CIPHER_CTX_new();
    vector<unsigned char> encrypted_data(message.size() + AES_BLOCK_SIZE);
    int len = 0, ciphertext_len = 0;

    EVP_EncryptInit_ex(ctx, EVP_aes_256_cbc(), NULL, key, iv);
    EVP_EncryptUpdate(ctx, encrypted_data.data(), &len, (unsigned char *)message.c_str(), message.size());
    ciphertext_len += len;
    EVP_EncryptFinal_ex(ctx, encrypted_data.data() + len, &len);
    ciphertext_len += len;
    
    encrypted_data.resize(ciphertext_len);
    EVP_CIPHER_CTX_free(ctx);
    
    return encrypted_data;
}

// **DECRYPT MESSAGE (AES)**
string decrypt_message(const vector<unsigned char> &encrypted_data, const unsigned char *key, const unsigned char *iv) {
    EVP_CIPHER_CTX *ctx = EVP_CIPHER_CTX_new();
    vector<unsigned char> decrypted_data(encrypted_data.size());
    int len = 0, plaintext_len = 0;

    EVP_DecryptInit_ex(ctx, EVP_aes_256_cbc(), NULL, key, iv);
    EVP_DecryptUpdate(ctx, decrypted_data.data(), &len, encrypted_data.data(), encrypted_data.size());
    plaintext_len += len;
    EVP_DecryptFinal_ex(ctx, decrypted_data.data() + len, &len);
    plaintext_len += len;

    decrypted_data.resize(plaintext_len);
    EVP_CIPHER_CTX_free(ctx);

    return string(decrypted_data.begin(), decrypted_data.end());
}