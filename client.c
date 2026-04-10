#include<stdio.h>
#include<stdlib.h>
#include<sys/socket.h>
#include<unistd.h>
#include<sys/types.h>
#include<netinet/in.h>
#include<string.h>
#include<arpa/inet.h>
#include"online_dic.h"
#include <pthread.h>

#define server_ip "127.0.0.1"
#define server_port 6666

#define begin 1
#define function 2

int main(void){

    int cmd_show_begin_function = begin;
    int cmd = 0;

    int sockfd;
    struct sockaddr_in serveraddr;
    if(!client_init(&sockfd, &serveraddr, server_port, server_ip)){
        return 1;
    }

    int ret;
    char buf[RESPONSE_SIZE];
    Messg messg;

    while(1){
        if(cmd_show_begin_function==begin){
            show_begin();
            scanf("%d", &cmd);
            if(cmd==1){
                ret = do_login(&messg, buf, sockfd, &serveraddr);
                if(ret==1){
                    cmd_show_begin_function = function;
                }
            }else if(cmd==2){
                ret = do_register(&messg, buf, sockfd, &serveraddr);
                
            }else if(cmd==3){
                exit(0);
            }else{
                printf("input error\n");
                cmd_show_begin_function = begin;
            }
        }else if(cmd_show_begin_function==function){
            show_function();
            scanf("%d", &cmd);
            if(cmd==1){
                do_search(&messg, buf, sockfd);
            }else if(cmd == 2){
                do_history(&messg, buf, sockfd);
            }else if(cmd==3){
                cmd_show_begin_function = begin;
            }else{
                printf("input error\n");
                cmd_show_begin_function = function;
            }
        }
    }
    





}
