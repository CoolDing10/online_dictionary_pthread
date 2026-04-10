#ifndef _ONLINE_DIC_H_
#define _ONLINE_DIC_H_

#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>

// 消息结构体
typedef struct information{
    int messg_type;
    union{
        struct login_data{
            char name[16];
            int password;
        } login_data;
        char dcitionary[24];
        char note[128];
        char history[5][24];
    } data;
} Messg;

typedef struct {
    char name[16];
    int password;
    char history[5][24];
} USER;

#define MESSAGE_SIZE ((int)sizeof(Messg))
#define RESPONSE_SIZE 256

int show_begin();

int show_function();

int client_init(int *sockfd, struct sockaddr_in *serveraddr, int server_port, char server_ip[]);
int do_login(Messg *messg, char *buf, int sockfd, struct sockaddr_in *servaddr);
int do_register(Messg *messg, char *buf, int sockfd, struct sockaddr_in *servaddr);
int do_search(Messg *messg, char *buf, int sockfd);
int do_history(Messg *messg, char *buf, int sockfd);
#endif
