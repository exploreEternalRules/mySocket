#ifndef WEB_SERVER_LINUX_H
#define WEB_SERVER_LINUX_H

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <semaphore.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <sys/types.h>
#include <fcntl.h>
#include <signal.h>
#include <errno.h>

// 常量定义
#define BUF_SIZE 4096
#define BUF_SMALL 256
#define THREAD_NUM 8
#define QUEUE_SIZE 100
#define INVALID_SOCKET -1
#define SOCKET_ERROR -1
//#define closesocket close

// 结构体定义
typedef struct {
    struct sockaddr_in clntAddr;
    int clntSock;
} HttpRequest;

// 函数声明
void HandleHttpRequest(void* arg);
void SendData(int sock, char* ct, char* fileName);
void SendErrorMSG(int sock);
char* ContentType(char* file);
void ErrorHandling(char* message);

#endif