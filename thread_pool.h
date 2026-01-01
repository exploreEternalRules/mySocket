#ifndef THREAD_POOL_H
#define THREAD_POOL_H

#include <pthread.h>
#include <semaphore.h>

typedef struct {
    void (*function)(void*);
    void* argument;
} Task;

typedef struct {
    pthread_t* threads; //线程（数组）
    Task* taskQueue;    //队列（数组）
    
    int threadCount;    //线程个数
    int queueSize;      //队列总个数
    int queueFront;     //队头（取）
    int queueRear;      //队尾（放）
    int count;          //队列中待处理的任务数量
    int shutdown;       //是否关闭该线程
    
    pthread_mutex_t lock;
    sem_t semEmpty;     //队列空位数（初始值queueSize）
    sem_t semFull;      //队列中任务数（初始值0）
} ThreadPool;

// 函数声明
ThreadPool* ThreadPool_Create(int threadCount, int queueSize);
void* ThreadPool_Worker(void* arg);
int ThreadPool_Add(ThreadPool* pool, void (*function)(void*), void* arg);
int ThreadPool_Destroy(ThreadPool* pool);
int ThreadPool_Free(ThreadPool* pool);

#endif