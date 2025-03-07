/*Filename: Server.cpp
*   Author: Jacob Crumb
* Due Date: 03/14/2025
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

#define PORT 8080
#define MAXLINE 1024
#define MAXCLIENTS 5

int server_fd, new_socket, valread;

void handler(int sig){
    (void) sig;
    exit(EXIT_SUCCESS)
}

void cleanup(void){
    shutdown(new_socket, SHUT_RDWR);
    close(new_socket);
}

int init_server(){
    //Initialize the server options
    int opt = 1;
    struct sockaddr_in address;
    int addrlen = sizeof(address);

    //Creates the socket and returns an error if socket creation fails
    if((server_fd = socket(AF_INET, SOCK_STREAM, 0)) == 0){
        perror("socket failed");
        exit(EXIT_FAILURE);
    }

    //Sets the socket options and returns an error 
    //if the options are not set
    if(setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR | SO_REUSEPORT, &opt, sizeof(opt))){
        perror("setsockopt");
        exit(EXIT_FAILURE);
    }

    //Sets the address family, accepted connections and port
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(PORT);

    //Binds the socket to the address and returns an error if
    //if the bind fails
    if(bind(server_fd, (struct sockaddr *)&address, sizeof(address)) < 0){
        perror("bind failed");
        exit(EXIT_FAILURE);
    }

    //Listens for connections and returns an error if the listen fails
    if(listen(server_fd, MAXCLIENTS) < 0){
        perror("listen failure");
        exit(EXIT_FAILURE);
    }

    //Accepts the connection and returns an error if the accept fails
    if((new_socket = accept(server_fd, (struct sockaddr *)&address, (socklen_t*)&addrlen)) < 0){
        perror("accept failure");
        exit(EXIT_FAILURE);
    }

    //Returns the new socket
    return new_socket;
}

void accept_clients(int new_socket){
    //Initialize the buffer
    char buffer[MAXLINE] = {0};

    //Read the message from the client
    valread = read(new_socket, buffer, MAXLINE);
    cout << buffer << endl;

    //Send the message to the client
    send(new_socket, buffer, strlen(buffer), 0);
    cout << "Message sent" << endl;

}

int main(int argc, char const *argv[]){
    //Initialize the server
    int new_socket = init_server();
    //Initialize the signal handler
    signal(SIGINT, handler);
    //Initialize the cleanup function
    atexit(cleanup);

    //Initialize the buffer
    char buffer[MAXLINE] = {0};

    //Read the message from the client
    valread = read(new_socket, buffer, MAXLINE);
    cout << buffer << endl;

    //Send the message to the client
    send(new_socket, buffer, strlen(buffer), 0);
    cout << "Message sent" << endl;

    return 0;
}