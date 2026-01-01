#include "web_server_linux.h"
#include <sys/time.h>

// 处理HTTP请求
void HandleHttpRequest(void* arg)
{
    HttpRequest* request = (HttpRequest*)arg;
    int hClntSock = request->clntSock;
    
    // 输出处理信息
    printf("[Thread %lu] Processing HTTP request from %s:%d\n",
           (unsigned long)pthread_self(),
           inet_ntoa(request->clntAddr.sin_addr),
           ntohs(request->clntAddr.sin_port));
    
    char buf[BUF_SIZE] = { 0 };
    char method[BUF_SMALL] = { 0 };
    char ct[BUF_SMALL] = { 0 };
    char fileName[BUF_SMALL] = { 0 };
    
    int recvLen = recv(hClntSock, buf, BUF_SIZE - 1, 0);
    if (recvLen <= 0)
    {
        close(hClntSock);
        free(request);
        return;
    }
    buf[recvLen] = '\0';

    // 解析HTTP请求
    if (strstr(buf, "HTTP/") == NULL)
    {
        SendErrorMSG(hClntSock);
        free(request);
        return;
    }

    // 获取方法
    char* token = strtok(buf, " ");
    if (token == NULL)
    {
        SendErrorMSG(hClntSock);
        free(request);
        return;
    }
    strncpy(method, token, BUF_SMALL - 1);

    if (strcmp(method, "GET") != 0)
    {
        SendErrorMSG(hClntSock);
        free(request);
        return;
    }

    // 获取请求的文件名
    token = strtok(NULL, " ");
    if (token == NULL)
    {
        SendErrorMSG(hClntSock);
        free(request);
        return;
    }
    
    // 去掉查询参数（如果有）
    char* qmark = strchr(token, '?');
    if (qmark != NULL)
        *qmark = '\0';
    
    // 处理默认文件
    if (strcmp(token, "/") == 0)
        strcpy(fileName, "index.html");
    else
        strncpy(fileName, token + 1, BUF_SMALL - 1); // 去掉开头的'/'

    strcpy(ct, ContentType(fileName));
    SendData(hClntSock, ct, fileName);
    
    free(request);
}

void SendData(int sock, char* ct, char* fileName)
{
    char protocol[] = "HTTP/1.0 200 OK\r\n";
    char servName[] = "Server: Simple Web Server\r\n";
    char cntType[BUF_SMALL + 30] = { 0 };
    char buf[BUF_SIZE] = { 0 };
    FILE* sendFile;

    sendFile = fopen(fileName, "rb");
    if (sendFile == NULL)
    {
        SendErrorMSG(sock);
        return;
    }

    fseek(sendFile, 0, SEEK_END);
    long fileSize = ftell(sendFile);
    fseek(sendFile, 0, SEEK_SET);

    sprintf(cntType, "Content-type: %s\r\n", ct);
    
    send(sock, protocol, strlen(protocol), 0);
    send(sock, servName, strlen(servName), 0);
    send(sock, "Connection: close\r\n", strlen("Connection: close\r\n"), 0);
    
    char contentLength[50];
    sprintf(contentLength, "Content-Length: %ld\r\n", fileSize);
    send(sock, contentLength, strlen(contentLength), 0);
    
    send(sock, cntType, strlen(cntType), 0);
    send(sock, "\r\n", 2, 0);

    size_t bytesRead;
    while ((bytesRead = fread(buf, 1, BUF_SIZE, sendFile)) > 0)
    {
        send(sock, buf, bytesRead, 0);
    }

    fclose(sendFile);
    close(sock);
}

void SendErrorMSG(int sock)
{
    char protocol[] = "HTTP/1.0 404 Not Found\r\n";
    char servName[] = "Server: Simple Web Server\r\n";
    char cntType[] = "Content-type: text/html\r\n";
    
    char content[] = 
        "<html><head><title>404 Not Found</title></head>"
        "<body><h1>404 Not Found</h1>"
        "<p>The requested file was not found on this server.</p>"
        "</body></html>";
    
    char contentLength[50];
    sprintf(contentLength, "Content-Length: %zu\r\n", strlen(content));
    
    send(sock, protocol, strlen(protocol), 0);
    send(sock, servName, strlen(servName), 0);
    send(sock, "Connection: close\r\n", strlen("Connection: close\r\n"), 0);
    send(sock, contentLength, strlen(contentLength), 0);
    send(sock, cntType, strlen(cntType), 0);
    send(sock, "\r\n", 2, 0);
    send(sock, content, strlen(content), 0);
    
    close(sock);
}

char* ContentType(char* file)
{
    char* extension = strrchr(file, '.');
    if (extension == NULL)
        return "text/plain; charset=utf-8";
    
    if (strcmp(extension, ".html") == 0 || strcmp(extension, ".htm") == 0)
        return "text/html; charset=utf-8";
    else if (strcmp(extension, ".txt") == 0)
        return "text/plain; charset=utf-8";
    else if (strcmp(extension, ".css") == 0)
        return "text/css; charset=utf-8";
    else if (strcmp(extension, ".js") == 0)
        return "application/javascript; charset=utf-8";
    else if (strcmp(extension, ".xml") == 0)
        return "application/xml; charset=utf-8";
    else if (strcmp(extension, ".json") == 0)
        return "application/json; charset=utf-8";
    else if (strcmp(extension, ".jpg") == 0 || strcmp(extension, ".jpeg") == 0)
        return "image/jpeg";
    else if (strcmp(extension, ".png") == 0)
        return "image/png";
    else if (strcmp(extension, ".gif") == 0)
        return "image/gif";
    else if (strcmp(extension, ".ico") == 0)
        return "image/x-icon";
    else if (strcmp(extension, ".svg") == 0)
        return "image/svg+xml";
    else if (strcmp(extension, ".pdf") == 0)
        return "application/pdf";
    else
        return "application/octet-stream";
}

void ErrorHandling(char* message)
{
    perror(message);
    exit(1);
}