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

void handler(int sig);

void cleanup(void);

int init_server(int port);

int accept_clients(int new_socket, vector<int> active_clients);

int main(int argc, char const *argv[]){

    cout<<"Program is running"<<endl;
    
    if (argc < 2){
        cout << "Usage: " << argv[0] << "<port>" << endl;
        exit(EXIT_FAILURE);
    }

    cout<<"argc: "<< argc <<endl;
    
    int port = atoi(argv[1]);
    
    int new_socket = init_server(port);

    cout<<"new_socket: "<< new_socket <<endl;
    
    if(new_socket < 0){
        perror("Error initializing server");
        exit(EXIT_FAILURE);
    }

    cout<<"Server is running on port: "<< argv[1] << endl;

    vector<int> active_clients;

    while (true){
        int client_socket = accept_clients(new_socket, active_clients);
        if (client_socket > 0) {
            active_clients.push_back(client_socket);
            thread clientThread(handle_client, client_socket);  // Create a new thread for the client
            clientThread.detach();  // Allow independent execution
        }
    }

    return 0;
}

int init_server(int port){
    
    cout<<"Initializing server"<<endl;
    
    //Initialize the server options
    int opt = 1;
    struct sockaddr_in address;
    int addrlen = sizeof(address);

    cout<<"Creating socket"<<endl;

    //Creates the socket and returns an error if socket creation fails
    if((server_fd = socket(AF_INET, SOCK_STREAM, 0)) == 0){
        perror("socket failed");
        exit(EXIT_FAILURE);
    }

    cout<<"Setting socket options"<<endl;

    //Sets the socket options and returns an error 
    //if the options are not set
    if(setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR | SO_REUSEPORT, &opt, sizeof(opt))){
        perror("setsockopt");
        exit(EXIT_FAILURE);
    }

    cout<<"Setting address family, accepted connections, and port"<<endl;

    //Sets the address family, accepted connections and port
    address.sin_family = AF_INET;
    address.sin_addr.s_addr = INADDR_ANY;
    address.sin_port = htons(PORT);

    cout<<"Binding socket to address"<<endl;

    //Binds the socket to the address and returns an error if
    //if the bind fails
    if(bind(server_fd, (struct sockaddr *)&address, sizeof(address)) < 0){
        perror("bind failed");
        exit(EXIT_FAILURE);
    }

    cout<<"Listening for connections"<<endl;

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

void handler(int sig){
    (void) sig;
    exit(EXIT_SUCCESS);
}

void cleanup(void){
    shutdown(new_socket, SHUT_RDWR);
    close(new_socket);
}