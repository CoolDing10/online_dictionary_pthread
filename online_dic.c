#include<stdio.h>
#include<stdlib.h>
#include"online_dic.h"
#include <sys/socket.h>
#include<unistd.h>
#include<sys/types.h>
#include<netinet/in.h>
#include<string.h>
#include<arpa/inet.h>

static int send_all(int sockfd, const void *data, size_t len){
    size_t sent = 0;
    const char *p = (const char *)data;
    ssize_t n = 0;

    while(sent < len){
        n = send(sockfd, p + sent, len - sent, 0);
        if(n <= 0){
            return -1;
        }
        sent += (size_t)n;
    }
    return 0;
}

static int recv_all(int sockfd, void *data, size_t len){
    size_t recved = 0;
    char *p = (char *)data;
    ssize_t n = 0;

    while(recved < len){
        n = recv(sockfd, p + recved, len - recved, 0);
        if(n <= 0){
            return -1;
        }
        recved += (size_t)n;
    }
    return 0;
}

static void wait_for_enter(void){
    int ch;
    while((ch = getchar()) != '\n' && ch != EOF){
    }
    printf("按回车键继续\n");
    getchar();
}


int show_begin(){
    printf("################江西师范大学————在线词典################\n");
    printf("\n");
    printf("        1、登录账号      2、注册账号      3、退出程序  \n");
    printf("\n");
    printf("#####################################################\n");
    return 1;
}



int show_function(){
    printf("################江西师范大学————在线词典################\n");
    printf("\n");
    printf("        1、单词查询      2、历史记录      3、返回上级  \n");
    printf("\n");
    printf("#####################################################\n");
    return 1;
}


int client_init(int *sockfd, struct sockaddr_in *serveraddr, int server_port, char server_ip[]){
    *sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (*sockfd==-1)
    {
        perror("socket");
        return 0;
    }

    bzero(serveraddr, sizeof(*serveraddr));

    serveraddr->sin_family = AF_INET;
    serveraddr->sin_addr.s_addr = inet_addr(server_ip);
    serveraddr->sin_port = htons(server_port);

    if((connect(*sockfd,(struct sockaddr*)serveraddr,sizeof(*serveraddr)))==-1){
        perror("connect");
        close(*sockfd);
        return 0;
    }
    return 1;
}


int do_login(Messg *messg,char *buf,int sockfd,struct sockaddr_in *servaddr){
    (void)servaddr;

    bzero(messg, sizeof(*messg));
    messg->messg_type = 1;

    printf("请输入名字\n");
    if(scanf("%15s", messg->data.login_data.name) != 1){
        return 0;
    }
    printf("请输入密码\n");
    if(scanf("%d", &messg->data.login_data.password) != 1){
        return 0;
    }

    memset(buf, 0, RESPONSE_SIZE);

    if(send_all(sockfd, messg, MESSAGE_SIZE) == -1){
        perror("send");
        return 0;
    }
    if(recv_all(sockfd, buf, RESPONSE_SIZE) == -1){
        perror("recv");
        return 0;
    }
    if(strcmp(buf, "登录成功") == 0){
        printf("%s\n", buf);
        sleep(1);
        return 1;
    }
    printf("%s\n", buf);
    return 0;
}


int do_register(Messg *messg,char *buf,int sockfd,struct sockaddr_in *servaddr){
    (void)servaddr;
    bzero(messg, sizeof(*messg));

    messg->messg_type = 2;

    printf("请输入名字\n");
    if(scanf("%15s", messg->data.login_data.name) != 1){
        return 0;
    }
    printf("请输入密码\n");
    if(scanf("%d",&messg->data.login_data.password) != 1){
        return 0;
    }

    memset(buf, 0, RESPONSE_SIZE);

    if(send_all(sockfd, messg, MESSAGE_SIZE) == -1){
        perror("send");
        return 0;
    }
    if(recv_all(sockfd, buf, RESPONSE_SIZE) == -1){
        perror("recv");
        return 0;
    }
    printf("%s\n", buf);
    sleep(1);
    return 1;

}

int do_search(Messg *messg, char *buf, int sockfd){
    bzero(messg, sizeof(*messg));
    messg->messg_type = 3;
    printf("请输入单词\n");
    if(scanf("%23s", messg->data.dcitionary) != 1){
        return 0;
    }
    memset(buf, 0, RESPONSE_SIZE);
    if(send_all(sockfd, messg, MESSAGE_SIZE) == -1){
        perror("send");
        return 0;
    }
    if(recv_all(sockfd, buf, RESPONSE_SIZE) == -1){
        perror("recv");
        return 0;
    }
    printf("%s\n", buf);
    wait_for_enter();
    return 1;

}

int do_history(Messg *messg, char *buf, int sockfd){
    USER user;
    bzero(messg, sizeof(*messg));

    messg->messg_type = 4;

    memset(&user, 0, sizeof(user));
    memset(buf, 0, RESPONSE_SIZE);
    if(send_all(sockfd, messg, MESSAGE_SIZE) == -1){
        perror("send");
        return 0;
    }
    if(recv_all(sockfd, &user, sizeof(user)) == -1){
        perror("recv");
        return 0;
    }

    printf("###############历史记录###############\n");
    for(int i=0;i<5;i++){
		printf("%d.%s\t",(i+1),user.history[i]);
	}
	printf("\n");
    wait_for_enter();
    return 1;
    
}
