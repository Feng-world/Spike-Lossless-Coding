#include <stdio.h>
#include <stdlib.h>
#include <string.h>

//#include "head.h"

// 单个队列的结构
typedef struct {
    unsigned short* data;    // 数据数组
    int front;              // 队首指针
    int rear;               // 队尾指针
    int size;              // 当前队列中的元素数量
    int capacity;          // 队列容量
} Queue;

// 多队列系统的结构
typedef struct {
    Queue* queues;         // 队列数组
    int num_queues;        // 队列数量
    int queue_capacity;    // 每个队列的容量
} MultiQueue;

// 初始化单个队列          基于循环队列！！！
void initQueue(Queue* queue, int capacity) {
    queue->data = (unsigned short*)malloc(capacity * sizeof(unsigned short));
    queue->front = 0;
    queue->rear = 0;
    queue->size = 0;
    queue->capacity = capacity;
}

// 初始化多队列系统
MultiQueue* createMultiQueue(int num_queues, int queue_capacity) {
    MultiQueue* mq = (MultiQueue*)malloc(sizeof(MultiQueue));
    mq->num_queues = num_queues;
    mq->queue_capacity = queue_capacity;
    mq->queues = (Queue*)malloc(num_queues * sizeof(Queue));

    for (int i = 0; i < num_queues; i++) {
        initQueue(&mq->queues[i], queue_capacity);
    }

    return mq;
}

// 检查队列是否为空
int isEmpty(Queue* queue) {
    return queue->size == 0;//若为空则返回1
}

// 检查队列是否已满
int isFull(Queue* queue) {
    return queue->size == queue->capacity;
}

// 出队操作         （删除队头元素）
unsigned short dequeue(Queue* queue) {
    if (isEmpty(queue)) {
        return 0;  // 队列为空时返回0
    }

    unsigned short value = queue->data[queue->front];//获取对头元素数据
    queue->front = (queue->front + 1) % queue->capacity;//更新队头指针
    queue->size--;
    return value;
}

// 入队操作（带覆盖）
void enqueue(Queue* queue, unsigned short data) {
    // 如果队列已满，先移除最老的数据
    if (isFull(queue)) {
        dequeue(queue);
    }

    queue->data[queue->rear] = data;
    queue->rear = (queue->rear + 1) % queue->capacity;
    queue->size++;
}

// 获取队列当前大小
int getQueueSize(Queue* queue) {
    return queue->size;
}

// 向指定队列添加数据
void addToQueue(MultiQueue* mq, int queue_index, unsigned short data) {
    if (queue_index < 0 || queue_index >= mq->num_queues) {
        printf("错误：无效的队列索引 %d\n", queue_index);
        return;
    }
    enqueue(&mq->queues[queue_index], data);
}

// 从指定队列获取数据
//每次获取最老的数据，获取后该数据出队。
unsigned short getFromQueue(MultiQueue* mq, int queue_index) {
    if (queue_index < 0 || queue_index >= mq->num_queues) {
        printf("错误：无效的队列索引 %d\n", queue_index);
        return 0;
    }
    return dequeue(&mq->queues[queue_index]);
}

// 获取指定队列的大小
int getQueueSizeFromIndex(MultiQueue* mq, int queue_index) {
    if (queue_index < 0 || queue_index >= mq->num_queues) {
        return -1;  // 队列索引无效
    }
    return getQueueSize(&mq->queues[queue_index]);
}

// 清空指定队列
void clearQueue(Queue* queue) {
    queue->front = 0;
    queue->rear = 0;
    queue->size = 0;
}

// 释放多队列系统的内存
void destroyMultiQueue(MultiQueue* mq) {
    for (int i = 0; i < mq->num_queues; i++) {
        free(mq->queues[i].data);
    }
    free(mq->queues);
    free(mq);
}

// 打印队列内容（用于调试）
void printQueue(MultiQueue* mq, int queue_index) {
    if (queue_index < 0 || queue_index >= mq->num_queues) {
        printf("无效的队列索引\n");
        return;
    }

    Queue* queue = &mq->queues[queue_index];
    if (isEmpty(queue)) {
        printf("队列 %d 为空\n", queue_index);
        return;
    }

    printf("队列 %d 内容: ", queue_index);
    int current = queue->front;
    for (int i = 0; i < queue->size; i++) {
        printf("%u ", queue->data[current]);
        current = (current + 1) % queue->capacity;
    }
    printf("\n");
}

// 读取指定队列中的所有数据，不改变队列状态
// data: 用于存储读取数据的数组（调用者负责分配内存）
// queue_index: 队列索引
// 返回值: 实际读取的数据个数，错误时返回-1
int readQueueData(MultiQueue* mq, int queue_index, unsigned short* data) {
    if (queue_index < 0 || queue_index >= mq->num_queues || data == NULL) {
        return -1;
    }
    Queue* queue = &mq->queues[queue_index];
    if (isEmpty(queue)) {
        return 0;
    }
    // 从队首开始复制数据
    int current = queue->front;
    for (int i = 0; i < queue->size; i++) {
        data[i] = queue->data[current];
        current = (current + 1) % queue->capacity;
    }
    return queue->size;
}

// 测试函数
//int main() {
//    // 创建一个有3个队列，每个队列容量为4的系统
//    MultiQueue* mq = createMultiQueue(2, 4);
//
//    printf("测试队列1（添加5个数据到容量为4的队列中）:\n");
//    for (int i = 0; i < 5; i++) {
//        printf("添加数据: %d\n", i);
//        addToQueue(mq, 0, i);
//        printQueue(mq, 0);
//    }
//
//    /*printf("\n测试队列2（添加10个数据到容量为4的队列中）:\n");
//    for (int i = 10; i < 20; i++) {
//        printf("添加数据: %d\n", i);
//        addToQueue(mq, 1, i);
//        printQueue(mq, 1);
//    }*/
//
//    // 测试读取队列数据
//    printf("\n测试读取队列1的数据（不改变队列状态）:\n");
//    // 为数据分配足够的空间
//    char* read_data = (char*)malloc(mq->queue_capacity * sizeof(char));
//
//    // 先往队列中添加一些数据
//   /* for (int i = 0; i < 5; i++) {
//        addToQueue(mq, 0, i + 2);
//    }*/
//
//    printf("读取前的队列状态:\n");
//    printQueue(mq, 0);
//
//    // 读取数据
//    int count = readQueueData(mq, 0, read_data);
//    if (count > 0) {
//        printf("读取到的数据: ");
//        for (int i = 0; i < count; i++) {
//            printf("%u ", read_data[i]);
//        }
//        printf("\n");
//    }
//
//    printf("读取后的队列状态（应该保持不变）:\n");
//    printQueue(mq, 0);
//
//    // 清理内存
//    free(read_data);
//    // 释放内存
//    destroyMultiQueue(mq);
//    return 0;
//}