#include<stdio.h>
#include<stdlib.h>
#include"online_dic.h"
#include <sys/socket.h>
#include<unistd.h>
#include<sys/types.h>
#include<netinet/in.h>
#include<string.h>
#include<arpa/inet.h>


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
    printf("        1、登录账号      2、注册账号      3、退出程序  \n");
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
        return 0;
    }
    return 1;
}


int do_login(Messg *messg,char *buf,int sockfd,struct sockaddr_in *servaddr){

    bzero(messg, sizeof(*messg));
    messg->messg_type = 1;

    printf("请输入名字\n");
    scanf("%s", messg->data.login_data.name);
    printf("请输入密码\n");
    scanf("%d", messg->data.login_data.password);

    memset(buf, 0, 132);
    buf = (char *)messg;

    if((send(sockfd,buf,132,0))==-1){
        perror("send");
        return 0;
    }
    memset(buf, 0, 132);
    if ((recv(sockfd,buf,132,0))==-1)
    {
        perror("recv");
        return 0;
    }
    if(strncmp(buf,"登录成功",sizeof(buf))==0){
        printf("%s\n", buf);
        sleep(1);
        return 0;
    }else{
        printf("%s\n", buf);
        
        return 0;
    }
    
}


int do_register(Messg *messg,char *buf,int sockfd,struct sockaddr_in *servaddr){
    bzero(messg, sizeof(*messg));

    messg->messg_type = 2;

    printf("请输入名字\n");
    scanf("%s", messg->data.login_data.name);
    printf("请输入密码\n");
    scanf("%d", messg->data.login_data.password);

    memset(buf, 0, 132);
    buf = (char *)messg;

    if((send(sockfd,buf,132,0))==-1){
        perror("send");
        return 0;
    }
    memset(buf, 0, 132);
    if ((recv(sockfd,buf,132,0))==-1)
    {
        perror("recv");
        return 0;
    }
    if(strncmp(buf,"注册成功",sizeof(buf))==0){
        printf("%s\n", buf);
        sleep(1);
        return 0;
    }else{
        printf("%s\n", buf);
        
        return 0;
    }

}

int do_search(Messg *messg, char *buf, int sockfd){
    char enter = '0';

    bzero(messg, sizeof(*messg));
    messg->messg_type = 3;
    printf("请输入单词\n");
    scanf("%s", messg->data.dcitionary);
    memset(buf, 0, 132);

    buf = (char *)messg;
    if((send(sockfd,buf,132,0))==-1){
        perror("send");
        return 0;
    }
    memset(buf, 0, 132);
    if ((recv(sockfd,buf,256,0))==-1)
    {
        perror("recv");
        sleep(3);
        return 0;
    }
    printf("%s\n", buf);
    printf("按回车键退出\n");
    fflush(0);
    getchar();
    while(enter!='\n'){
        scanf("%s", &enter);
    }
    return 1;

}

int do_history(Messg *messg, char *buf, int sockfd){
    USER *user;

    char enter = '0';
    bzero(messg, sizeof(*messg));

    messg->messg_type = 4;

    memset(buf, 0, 132);

    buf = (char *)messg;
    if((send(sockfd,buf,132,0))==-1){
        perror("send");
        return 0;
    }
    memset(buf, 0, 132);
    if ((recv(sockfd,buf,256,0))==-1)
    {
        perror("recv");
        sleep(3);
        return 0;
    }

    user = (USER *)buf;
    printf("###############历史记录###############\n");
    for(int i=0;i<5;i++){
		printf("%d.%s\t",(i+1),user->history[i]);
	}
	printf("\n");
    getchar();
    while(enter!='\n'){
        scanf("%s", &enter);
    }
    return 1;
    
}