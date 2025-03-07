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

