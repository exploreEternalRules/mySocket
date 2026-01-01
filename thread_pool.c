#include "thread_pool.h"
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>

// 创建线程池
ThreadPool* ThreadPool_Create(int threadCount, int queueSize)
{
    ThreadPool* pool;
    int i;
    
    if (threadCount <= 0 || queueSize <= 0)
        return NULL;
    
    // 分配线程池内存
    pool = (ThreadPool*)malloc(sizeof(ThreadPool));
    if (pool == NULL)
    {
        fprintf(stderr, "Failed to allocate thread pool\n");
        return NULL;
    }
    
    // 初始化成员
    pool->threadCount = 0;
    pool->queueSize = queueSize;
    pool->queueFront = 0;
    pool->queueRear = 0;
    pool->count = 0;
    pool->shutdown = 0;
    
    // 分配线程数组
    pool->threads = (pthread_t*)malloc(sizeof(pthread_t) * threadCount);
    if (pool->threads == NULL)
    {
        fprintf(stderr, "Failed to allocate threads\n");
        free(pool);
        return NULL;
    }
    
    // 分配任务队列
    pool->taskQueue = (Task*)malloc(sizeof(Task) * queueSize);
    if (pool->taskQueue == NULL)
    {
        fprintf(stderr, "Failed to allocate task queue\n");
        free(pool->threads);
        free(pool);
        return NULL;
    }
    
    // 初始化互斥锁
    if (pthread_mutex_init(&pool->lock, NULL) != 0)
    {
        fprintf(stderr, "Failed to initialize mutex\n");
        free(pool->taskQueue);
        free(pool->threads);
        free(pool);
        return NULL;
    }
    
    // 初始化信号量
    if (sem_init(&pool->semEmpty, 0, queueSize) != 0)
    {
        fprintf(stderr, "Failed to initialize semEmpty\n");
        pthread_mutex_destroy(&pool->lock);
        free(pool->taskQueue);
        free(pool->threads);
        free(pool);
        return NULL;
    }
    
    if (sem_init(&pool->semFull, 0, 0) != 0)
    {
        fprintf(stderr, "Failed to initialize semFull\n");
        sem_destroy(&pool->semEmpty);
        pthread_mutex_destroy(&pool->lock);
        free(pool->taskQueue);
        free(pool->threads);
        free(pool);
        return NULL;
    }
    
    // 创建工作线程
    for (i = 0; i < threadCount; i++)
    {
        if (pthread_create(&pool->threads[i], NULL, ThreadPool_Worker, pool) != 0)
        {
            fprintf(stderr, "Failed to create thread %d\n", i);
            ThreadPool_Destroy(pool);
            return NULL;
        }
        pool->threadCount++;
    }
    
    printf("Thread pool created with %d threads and queue size %d\n", 
           threadCount, queueSize);
    return pool;
}

// 工作线程函数
void* ThreadPool_Worker(void* arg)
{
    ThreadPool* pool = (ThreadPool*)arg;
    Task task;
    
    while (1)
    {

        sem_wait(&pool->semFull);   //semFull > 0表示队列中有任务，立即返回，值减1 ; semFull = 0表示队列为空，线程阻塞等待

        pthread_mutex_lock(&pool->lock);    //防止多个线程同时修改队列导致数据不一致
        
        // 检查是否应该关闭 (安全退出机制)
        if (pool->shutdown) //线程池销毁时，会设置 shutdown = 1,并向所有等待的线程发送信号sem_post(&pool->semFull),线程被唤醒后检查到关闭标志，优雅退出
        {
            pthread_mutex_unlock(&pool->lock);
            break;
        }
        
        // 从队列取出任务
        task.function = pool->taskQueue[pool->queueFront].function;
        task.argument = pool->taskQueue[pool->queueFront].argument;
        
        pool->queueFront = (pool->queueFront + 1) % pool->queueSize;
        pool->count--;
        
        pthread_mutex_unlock(&pool->lock);
        
        sem_post(&pool->semEmpty);  // 通知生产者有空位了
        
        // 执行任务
        (*(task.function))(task.argument);
    }
    
    pthread_exit(NULL);
}

// 添加任务到线程池
int ThreadPool_Add(ThreadPool* pool, void (*function)(void*), void* arg)
{
    if (pool == NULL || function == NULL)
        return -1;
    
    // 等待队列有空位
    if (sem_wait(&pool->semEmpty) != 0)
        return -1;
    
    pthread_mutex_lock(&pool->lock);
    
    // 再次检查是否关闭
    if (pool->shutdown)
    {
        pthread_mutex_unlock(&pool->lock);
        sem_post(&pool->semEmpty);
        return -1;
    }
    
    // 添加到队列
    pool->taskQueue[pool->queueRear].function = function;
    pool->taskQueue[pool->queueRear].argument = arg;
    pool->queueRear = (pool->queueRear + 1) % pool->queueSize;  //实现环形队列的循环
    pool->count++;
    
    pthread_mutex_unlock(&pool->lock);
    
    // 通知消费者有新任务
    sem_post(&pool->semFull);
    
    return 0;
}

// 销毁线程池
int ThreadPool_Destroy(ThreadPool* pool)
{
    int i;
    void* ret;
    
    if (pool == NULL)
        return -1;
    
    pthread_mutex_lock(&pool->lock);
    pool->shutdown = 1;
    pthread_mutex_unlock(&pool->lock);
    
    // 唤醒所有等待的线程
    for (i = 0; i < pool->threadCount; i++)
    {
        sem_post(&pool->semFull);
    }
    
    // 等待所有线程结束
    for (i = 0; i < pool->threadCount; i++)
    {
        pthread_join(pool->threads[i], &ret);
    }
    
    return ThreadPool_Free(pool);
}

// 释放线程池资源
int ThreadPool_Free(ThreadPool* pool)
{
    if (pool == NULL)
        return -1;
    
    if (pool->threads)
        free(pool->threads);
    
    if (pool->taskQueue)
        free(pool->taskQueue);
    
    pthread_mutex_destroy(&pool->lock);
    sem_destroy(&pool->semEmpty);
    sem_destroy(&pool->semFull);
    
    free(pool);
    return 0;
}