#include<stdio.h>
#include<stdlib.h>
#include<sys/socket.h>
#include<unistd.h>
#include<sys/types.h>
#include<netinet/in.h>
#include<string.h>
#include<arpa/inet.h>
#include"online_dic.h"
#include <signal.h>
#include<sqlite3.h>


#define server_port 6666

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



static int table_exists(sqlite3 *db,const char *table_name){
	char sql[128];
	char **resultp=NULL;
	int nrow=0,ncolumn=0;
	char *errmsg=NULL;

	snprintf(sql,sizeof(sql),
			 "select name from sqlite_master where type='table' and name='%s';",
			 table_name);
	if(sqlite3_get_table(db,sql,&resultp,&nrow,&ncolumn,&errmsg)!=SQLITE_OK){
		if(errmsg){
			printf("%s\n",errmsg);
			sqlite3_free(errmsg);
		}
		if(resultp){
			sqlite3_free_table(resultp);
		}
		return 0;
	}
	sqlite3_free_table(resultp);
	return nrow>0;
}


int main(void){

    // 套接字
    int sockfd, clientfd;
    sockfd = socket(AF_INET, SOCK_STREAM, 0);
    if (sockfd==-1)
    {
        perror("socket");
        return 0;
    }

    struct sockaddr_in serveraddr, clientaddr;
    bzero(&serveraddr, sizeof(serveraddr));
    bzero(&clientaddr, sizeof(clientaddr));
    serveraddr.sin_family = AF_INET;
    serveraddr.sin_addr.s_addr = INADDR_ANY;
    serveraddr.sin_port = htons(server_port);
    if((bind(sockfd,(struct sockaddr*)&serveraddr,sizeof(serveraddr)))<0){
        perror("bind");
        return 0;
    }
    if((listen(sockfd,10))==-1){
        perror("listen");
        return 0;
    }

    char buf[RESPONSE_SIZE];
    Messg messg;
    socklen_t clientlen;
    int pid;

    // 搜索数据库所需要的变量
	char sql[128]; // SQL语句缓冲区
	char **resultp=NULL; // 搜索后得到的字符串数组指针
	int nrow=0,ncolumn=0; // 结果集的行数和列数
	int i; // 循环变量
	sqlite3 *db; // 数据库标识符
	char *errmsg=NULL; // 接受数据库发的错误信息
	const char *db_path=NULL;
	const char *db_candidates[2]={"my.db","../my.db"};
	int has_stu=0;
	int opened=0;
    USER user; // 存储登录的用户信息
	int sql_rc = SQLITE_OK;
	
	// 优先选择包含词典数据(stu表)的数据库，避免在bin目录下误建空库。
	for(i=0;i<2;i++){
		if(access(db_candidates[i],F_OK)!=0){
			continue;
		}
		if(sqlite3_open(db_candidates[i],&db)!=SQLITE_OK){
			printf("%s\n",sqlite3_errmsg(db));
			continue;
		}
		has_stu=table_exists(db,"stu");
		if(has_stu){
			db_path=db_candidates[i];
			opened=1;
			break;
		}
		sqlite3_close(db);
	}
	if(!opened){
		db_path="my.db";
		if(sqlite3_open(db_path,&db)!=SQLITE_OK){
			printf("%s\n",sqlite3_errmsg(db));
			return 0;
		}
	}
	printf("open database success: %s\n",db_path);

	// 确保用户表存在，避免首次运行或空库时报 no such table: user
	if(sqlite3_exec(db,
					"create table if not exists user(name char,password Integer,history1 char,history2 char,history3 char,history4 char,history5 char);",
					NULL,NULL,&errmsg)!=SQLITE_OK){
		printf("%s\n",errmsg);
		sqlite3_free(errmsg);
		return 0;
	}

    // 忽略SIGCHLD信号，避免僵死进程
	signal(SIGCHLD,SIG_IGN);
	memset(&user, 0, sizeof(user));
    while(1){
		clientlen = sizeof(clientaddr);
        if((clientfd=accept(sockfd,(struct sockaddr*)&clientaddr,&clientlen))==-1){
            perror("accept");
            continue;
        }
        printf("connect from [%s:%d]\n",inet_ntoa(clientaddr.sin_addr),ntohs(clientaddr.sin_port));
		// 创建进程
        if((pid=fork())<0){
            perror("fork");
            continue;
        }else if(pid==0){
			close(sockfd);
            while(recv_all(clientfd, &messg, MESSAGE_SIZE) == 0){
                switch(messg.messg_type){
                    case 1: // 登录请求

						// 从数据库my.db 表user搜索账号信息
						snprintf(sql,sizeof(sql),
								 "select * from user where name='%s';",
								 messg.data.login_data.name);
						// 执行查询
						sql_rc = sqlite3_get_table(db,sql,&resultp,&nrow,&ncolumn,&errmsg);
						if(sql_rc!=SQLITE_OK){
							memset(buf,0,RESPONSE_SIZE);
							snprintf(buf,RESPONSE_SIZE,"数据库错误:%s",errmsg?errmsg:"unknown");
							send_all(clientfd,buf,RESPONSE_SIZE);
							if(errmsg){
								sqlite3_free(errmsg);
								errmsg=NULL;
							}
							if(resultp){
								sqlite3_free_table(resultp);
								resultp=NULL;
							}
							break;
						}

						// 账号不存在，给客户端发送错误信息
						if(nrow==0){
							memset(buf,0,RESPONSE_SIZE);
							strcpy(buf,"账号错误");
							send_all(clientfd,buf,RESPONSE_SIZE);
						}
						// 账号密码都正确，给客户端发送成功消息
						else if(messg.data.login_data.password==atoi(resultp[ncolumn+1])){ // atoi函数将字符串转换为整形
							// 储存用户信息
							strncpy(user.name,messg.data.login_data.name,sizeof(user.name)-1);
							user.name[sizeof(user.name)-1]='\0';
							user.password=messg.data.login_data.password;
							
							// 给客户端发消息
							memset(buf,0,RESPONSE_SIZE);
							strcpy(buf,"登录成功");
							send_all(clientfd,buf,RESPONSE_SIZE);
							
							// 登录成功，储存登录的用户历史记录
							for(i=0;i<5;i++){
								if(resultp[ncolumn+2+i]){
									strncpy(user.history[i],resultp[ncolumn+2+i],sizeof(user.history[i])-1);
									user.history[i][sizeof(user.history[i])-1]='\0';
								}else{
									user.history[i][0]='\0';
								}
							}
						}
						// 密码错误，给客户端发送错误信息
						else{
							memset(buf,0,RESPONSE_SIZE);
							strcpy(buf,"密码错误");
							send_all(clientfd,buf,RESPONSE_SIZE);
						}
						if(resultp){
							sqlite3_free_table(resultp);
							resultp=NULL;
						}
						break;
                    case 2: // 注册请求
						// 构建插入SQL语句
						snprintf(sql,sizeof(sql),
								 "insert into user values('%s',%d,'a','a','a','a','a');",
								 messg.data.login_data.name,messg.data.login_data.password);
						// 执行插入操作
						if(sqlite3_exec(db,sql,NULL,NULL,&errmsg)!=SQLITE_OK){
							memset(buf,0,RESPONSE_SIZE);
							snprintf(buf,RESPONSE_SIZE,"%s",errmsg?errmsg:"注册失败");
							send_all(clientfd,buf,RESPONSE_SIZE);
							if(errmsg){
								sqlite3_free(errmsg);
								errmsg=NULL;
							}
						}
						else{
							memset(buf,0,RESPONSE_SIZE);
							strcpy(buf,"注册成功");
							send_all(clientfd,buf,RESPONSE_SIZE);
						}
						break;

					case 3: // 单词查询请求
						// 构建查询SQL语句
						snprintf(sql,sizeof(sql),
								 "select * from stu where dictionary='%s';",
								 messg.data.dcitionary);
						// 执行查询
						sql_rc = sqlite3_get_table(db,sql,&resultp,&nrow,&ncolumn,&errmsg);
						if(sql_rc!=SQLITE_OK){
							memset(buf,0,RESPONSE_SIZE);
							snprintf(buf,RESPONSE_SIZE,"数据库错误:%s",errmsg?errmsg:"unknown");
							send_all(clientfd,buf,RESPONSE_SIZE);
							if(errmsg){
								sqlite3_free(errmsg);
								errmsg=NULL;
							}
							if(resultp){
								sqlite3_free_table(resultp);
								resultp=NULL;
							}
							break;
						}
						
						// 没有查到该单词
						if(nrow==0){
							memset(buf,0,RESPONSE_SIZE);
							strcpy(buf,"没有查到该单词");
							send_all(clientfd,buf,RESPONSE_SIZE);
						}
						// 查到单词，返回注释
						else{
							memset(buf,0,RESPONSE_SIZE);
							snprintf(buf,RESPONSE_SIZE,"%s",resultp[ncolumn+2]);
							send_all(clientfd,buf,RESPONSE_SIZE); // 给客户端发注释
							
							// 将记录存储到user结构体中，并对5个记录队列操作
							char temp1[24]={0},temp2[24]={0};
							strcpy(temp1,user.history[0]);
							strncpy(user.history[0],resultp[ncolumn+1],sizeof(user.history[0])-1);
							user.history[0][sizeof(user.history[0])-1]='\0';
							for(i=1;i<5;i++){
								strcpy(temp2,user.history[i]);
								strcpy(user.history[i],temp1);
								strcpy(temp1,temp2);
							}
							// 将5个记录写入数据库中
							if(user.name[0] != '\0'){
								for(i=0;i<5;i++){
									snprintf(sql,sizeof(sql),
											 "update user set history%d='%s' where name='%s';",
											 (i+1),user.history[i],user.name);
									if(sqlite3_exec(db,sql,NULL,NULL,&errmsg)!=SQLITE_OK){
										if(errmsg){
											sqlite3_free(errmsg);
											errmsg=NULL;
										}
									}
								}
							}
						}
						if(resultp){
							sqlite3_free_table(resultp);
							resultp=NULL;
						}
						
						break;
					case 4: // 历史记录查询请求
						send_all(clientfd,&user,sizeof(user));
						
						break;
					default:
						break;
                }
            }
			close(clientfd);
			sqlite3_close(db);
			return 0;
        }
        else{ // 进入父进程
			// 关闭连接的套接字
			close(clientfd);
		}
    }
    // 关闭监听套接字
	close(sockfd);
	return 0;
}
