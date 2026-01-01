#include "web_server_linux.h"
#include "thread_pool.h"

int main(int argc, char* argv[])
{
    int hServSock, hClntSock;
    struct sockaddr_in servAdr, clntAdr;
    
    socklen_t clntAdrSize;
    int port;
    ThreadPool* pool = NULL;

    if (argc != 2)
    {
        printf("Usage : %s <port>\n", argv[0]);
        exit(1);
    }

    port = atoi(argv[1]);
    if (port <= 0 || port > 65535)
    {
        printf("Invalid port number\n");
        exit(1);
    }

    // 创建线程池：8个工作线程，队列容量100
    pool = ThreadPool_Create(THREAD_NUM, QUEUE_SIZE);
    if (pool == NULL)
    {
        ErrorHandling("Thread pool creation failed!");
    }

    hServSock = socket(PF_INET, SOCK_STREAM, 0);
    if (hServSock == INVALID_SOCKET)
        ErrorHandling("socket() error!");

    // 设置 SO_REUSEADDR 选项，避免地址占用
    int opt = 1;
    if (setsockopt(hServSock, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt)) < 0)
    {
        perror("setsockopt");
        close(hServSock);
        exit(1);
    }

    memset(&servAdr, 0, sizeof(servAdr));
    servAdr.sin_family = AF_INET;
    servAdr.sin_addr.s_addr = htonl(INADDR_ANY);
    servAdr.sin_port = htons(port);

    if (bind(hServSock, (struct sockaddr*)&servAdr, sizeof(servAdr)) == SOCKET_ERROR)
        ErrorHandling("bind() error");

    if (listen(hServSock, SOMAXCONN) == SOCKET_ERROR)
        ErrorHandling("listen() error");

    printf("========================================\n");
    printf("Web Server Started\n");
    printf("Port: %d\n", port);
    printf("Thread Pool: %d workers, queue size %d\n", THREAD_NUM, QUEUE_SIZE);
    printf("========================================\n");

    while (1)
    {
        clntAdrSize = sizeof(clntAdr);
        hClntSock = accept(hServSock, (struct sockaddr*)&clntAdr, &clntAdrSize);
        
        if (hClntSock == INVALID_SOCKET)
        {
            perror("accept() error");
            continue;
        }
        
        printf("New connection from %s:%d\n", inet_ntoa(clntAdr.sin_addr), ntohs(clntAdr.sin_port));

        // 创建请求上下文
        HttpRequest* request = (HttpRequest*)malloc(sizeof(HttpRequest));
        if (request == NULL)
        {
            fprintf(stderr, "Failed to allocate request context\n");
            close(hClntSock);
            continue;
        }
        
        request->clntSock = hClntSock;
        memcpy(&request->clntAddr, &clntAdr, sizeof(clntAdr));
        
        // 将任务添加到线程池
        if (ThreadPool_Add(pool, HandleHttpRequest, request) != 0)
        {
            fprintf(stderr, "Failed to add task to thread pool, queue may be full\n");
            SendErrorMSG(hClntSock);
            free(request);
        }
    }

    // 清理资源
    close(hServSock);
    ThreadPool_Destroy(pool);
    return 0;
}