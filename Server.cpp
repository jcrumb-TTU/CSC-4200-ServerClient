/*Filename: Server.cpp
*   Author: Jacob Crumb
* Due Date: 03/16/2025
*This program is the server side file for the Client/Server program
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

#define MAXCLIENTS 5
#define BUFFER_SIZE 1024

int server_fd;
bool server_running = true;
mutex client_mutex;

// Function prototypes
void shutdown_listener();

void cleanup();

int init_server(int port);

int accept_clients(int server_fd);

void handle_client(int client_socket);

vector<unsigned char> encrypt_message(const string &message, const unsigned char *key, const unsigned char *iv);

string decrypt_message(const vector<unsigned char> &encrypted_data, const unsigned char *key, const unsigned char *iv);


int main(int argc, char *argv[]) {
    cout << "Starting server..." << endl;

    if (argc < 2) {
        cerr << "Usage: " << argv[0] << " <port>" << endl;
        return EXIT_FAILURE;
    }

    int port = atoi(argv[1]);
    server_fd = init_server(port);
    if (server_fd < 0) {
        cerr << "Error initializing server" << endl;
        return EXIT_FAILURE;
    }

    cout << "Server is running on port: " << port << endl;

    // Start a thread to listen for shutdown command
    thread shutdownThread(shutdown_listener);

    while (server_running) {
        int client_socket = accept_clients(server_fd);
        if (client_socket > 0) {
            thread clientThread(handle_client, client_socket);
            clientThread.detach();
        }
    }

    // Wait for shutdown thread to finish
    shutdownThread.join();

    cleanup();
    return 0;
}

/* void shutdown_listener: Monitors for the "shutdown" command to stop the server
*      Parameters:
*                  None
*         Returns: None
*  Pre-condition: The server must be running.
* Post-condition: If "shutdown" is entered, the server stops accepting new connections and shuts down.
*/
void shutdown_listener() {
    string command;
    while (server_running) {
        cout << "Type 'shutdown' to stop the server: ";
        getline(cin, command);
        if (command == "shutdown") {
            cout << "\nShutting down server..." << endl;
            server_running = false;

            // Unblock accept() if it's currently waiting for connections
            shutdown(server_fd, SHUT_RDWR);
            close(server_fd);
            
            break;
        }
    }
}


/* int init_server: Initializes the server to listen on a port
*      Parameters:
*                  port: A port number to bind the server
*         Returns: Server file descriptor if successful, -1 on failure
*  Pre-condition: The provided port is a valid and available port number.
* Post-condition: The server socket is created, bound to the port, and listening for connections.
*/
int init_server(int port) {
    int opt = 1;
    struct sockaddr_in address;
    
    cout << "Initializing server..." << endl;
    int server_fd = socket(AF_INET, SOCK_STREAM, 0);
    if (server_fd == -1) {
        perror("Socket creation failed");
        return -1;
    }

    if (setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0) {
        perror("setsockopt failed");
        return -1;
    }

    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(port);

    if (bind(server_fd, (struct sockaddr *)&address, sizeof(address)) < 0) {
        perror("Bind failed");
        return -1;
    }

    if (listen(server_fd, MAXCLIENTS) < 0) {
        perror("Listen failed");
        return -1;
    }

    cout << "Server initialized and listening on port " << port << endl;
    return server_fd;
}

/* int accept_clients: Accepts a new client connection
*      Parameters:
*                  server_fd: Server file descriptor that is listening for connections
*         Returns: Client socket descriptor if successful, -1 on failure
*  Pre-condition: Server must be initialized and actively listening on a port.
* Post-condition: A new client connection is accepted and returned.
*/
int accept_clients(int server_fd) {
    struct sockaddr_in client_addr;
    socklen_t addr_len = sizeof(client_addr);

    if (!server_running) {
        return -1; // Stop accepting if server is shutting down
    }

    int client_socket = accept(server_fd, (struct sockaddr *)&client_addr, &addr_len);

    if (client_socket < 0) {
        if (!server_running) {
            cout << "Server is shutting down. Stopping client acceptance." << endl;
            return -1;
        }
        perror("Accept failed");
        return -1;
    }

    cout << "Client connected: " << inet_ntoa(client_addr.sin_addr) << endl;
    return client_socket;
}

/* void handle_client: Handles communication with a connected client
*      Parameters:
*                  client_socket: The socket descriptor for the connected client
*        Returns: None
* Post-condition: The client’s messages are processed, and responses are sent until the client disconnects.
*  Pre-condition: The client must be successfully connected to the server.
*/
void handle_client(int client_socket) {
    unsigned char key[32], iv[16];

    // Receive AES key and IV from the client
    recv(client_socket, key, sizeof(key), 0);
    recv(client_socket, iv, sizeof(iv), 0);

    cout << "Client connected. Ready to receive messages..." << endl;

    while (true) {  // Keep connection open for multiple messages
        char buffer[BUFFER_SIZE] = {0};
        int bytes_received = recv(client_socket, buffer, BUFFER_SIZE, 0);

        if (bytes_received <= 0) {
            cout << "Client disconnected." << endl;
            break;  // Exit loop if client disconnects
        }

        vector<unsigned char> encrypted_data(buffer, buffer + bytes_received);
        string decrypted_message = decrypt_message(encrypted_data, key, iv);
        cout << "Received (Decrypted): " << decrypted_message << endl;

        string response = "Message received securely!";
        vector<unsigned char> encrypted_response = encrypt_message(response, key, iv);
        send(client_socket, encrypted_response.data(), encrypted_response.size(), 0);
    }

    close(client_socket); // Close the socket only after client disconnects
}

/* vector<unsigned char> encrypt_message: Encrypts a given message using AES-256-CBC
*      Parameters:
*                  message: The plaintext message to be encrypted
*                  key: A 256-bit AES key for encryption
*                  iv: A 128-bit AES IV for encryption
*        Returns: Encrypted message as a vector of unsigned characters
*  Pre-condition: The key and IV must be securely shared and match on both client and server.
* Post-condition: The returned data is an encrypted representation of the original message.
*/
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

/* string decrypt_message: Decrypts an AES-256-CBC encrypted message
*      Parameters:
*                  encrypted_data: The received encrypted message as a vector of unsigned characters
*                  key: A 256-bit AES key used for decryption
*                  iv: A 128-bit AES IV used for decryption
*        Returns: The decrypted plaintext message
*  Pre-condition: The same key and IV used for encryption must be used for decryption.
* Post-condition: The returned string is the original plaintext message.
*/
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

/* void cleanup: Closes the server socket and cleans up resources
*      Parameters:
*                  None
*         Returns: None
*  Pre-condition: The server must have been initialized.
* Post-condition: The server socket is closed, and resources are released.
*/
void cleanup() {
    cout << "Cleaning up server resources..." << endl;

    // Close the main server socket
    if (server_fd > 0) {
        shutdown(server_fd, SHUT_RDWR);
        close(server_fd);
    }

    cout << "Server shutdown complete." << endl;
}