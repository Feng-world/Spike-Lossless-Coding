#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <math.h>
#include <string.h>
#include <cstdio>
#include <stdbool.h>
#include <inttypes.h>
#include <limits.h>

void cut_vidar(char* input_filename, char* output_filename, int w1, int h1, int fnum1, int x0, int y0, int w2, int h2, int fnum2);

void cut_last_frames(char* input_filename, char* output_filename, int w, int h, int total_frames, int last_n_frames);

void vidar2pixel(const char* ifn, const char* ofn, int w, int h, int fnum);

void pixel2misel(const char* ifn, const char* ofn, int w, int h, int fnum);

void yanzheng_misel_real(const char* ifn, int w, int h, int fnum);

//void vidar2pre_16bit_no_mis(const char* ifn, const char* ofn, int w, int h, int fnum);
//
//void pre_16bit_no_mis2vidar(char* ifn, char* ofn, int w, int h, int fnum);
//
//void vidar2pre_16bit_to_8bit(const char* ifn, const char* ofn, int w, int h, int fnum);
//
//void pre_16bit_to_8bit2vidar(const char* ifn, const char* ofn, int w, int h, int fnum);

void vidar2pre_16bit_to_32bit(const char* ifn, const char* ofn, int w, int h, int fnum);

void pre_16bit_to_32bit2vidar(const char* ifn, const char* ofn, int w, int h, int fnum);

void vidar2pre_16bit_to_16bit(const char* ifn, const char* ofn, int w, int h, int fnum);
void vidar2pre_16bit_to_8bit(const char* ifn, const char* ofn, int w, int h, int fnum);


int space_pre(unsigned char* data, int w, int h, int pix_pos);

//void vidar2pre_16bit_to_16bit_space(const char* ifn, const char* ofn, int w, int h, int fnum);

//void pre_16bit_to_16bit_space2vidar(const char* ifn, const char* ofn, int w, int h, int fnum);

void predict_result2Run_Length(const char* ifn, const char* ofn, int w, int h, int fnum);

void Run_Length2predict_result(const char* ifn, const char* ofn, int w, int h, int fnum);

void Run_Length2CRL(const char* ifn, const char* ofn, int w, int h, int fnum);

void CRL2Run_Length(const char* ifn, const char* ofn, int w, int h, int fnum);
//////////////////////////////////////////////////////////////////////////////////////
//多队列系统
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

void initQueue(Queue* queue, int capacity);
MultiQueue* createMultiQueue(int num_queues, int queue_capacity);
int isEmpty(Queue* queue);
int isFull(Queue* queue);
unsigned short dequeue(Queue* queue);
void enqueue(Queue* queue, unsigned short data);
int getQueueSize(Queue* queue);
void addToQueue(MultiQueue* mq, int queue_index, unsigned short data);
unsigned short getFromQueue(MultiQueue* mq, int queue_index);
int getQueueSizeFromIndex(MultiQueue* mq, int queue_index);
void clearQueue(Queue* queue);
void destroyMultiQueue(MultiQueue* mq);
void printQueue(MultiQueue* mq, int queue_index);
int readQueueData(MultiQueue* mq, int queue_index, unsigned short* data);
///////////////////////////////////////////////////////////////////////
#define MAX_PREDICTION_VALUE 63
#define MAX_TYPE_COUNT 5
#define MAX_STATE_VALUE 0xFFFF  // 16位状态的最大值
#define MODEL_SIZE 65536        // 2^16, 上下文的个数
#define MODEL_FILE "model_多类型上下文_8bit_N5.bin"//N1表示的是前4个序列未训练，而是作为测试数据



// 5种类型的状态定义
typedef struct {
    int bitCount;         // 比特数
    int bitsPerData;      // 每个数据占用的比特数
    int maxDataValue;     // 每个数据的最大值
    int dataCount;        // 可表示的数据个数
    unsigned short code;  // 标识码
    int codeLen;          // 标识码长度
    int priority;         // 优先级，数字越小优先级越高
} StateType;

//// 5种类型的状态
//StateType stateTypes[MAX_TYPE_COUNT] = {
//    {13, 1, 1, 13, 0x1, 3, 1},    // 类型1: 标识码 001
//    {14, 2, 3, 7, 0x1, 2, 2},     // 类型2: 标识码 01
//    {12, 3, 7, 4, 0x1, 4, 3},     // 类型3: 标识码 0001
//    {15, 5, 31, 3, 0x1, 1, 4},    // 类型4: 标识码 1
//    {12, 6, 63, 2, 0x0, 4, 5}     // 类型5: 标识码 0000
//};

// 统计表结构8位预测比特
typedef struct 
{
    unsigned int frequencies[MAX_STATE_VALUE + 1][MAX_PREDICTION_VALUE + 1]; // 每个状态对应每个预测值的频次
    unsigned char predictions[MAX_STATE_VALUE + 1];                                  // 每个状态对应的最终预测值
} StatisticsTable_8bit;

//16位预测比特
typedef struct {
    unsigned int frequencies[MAX_STATE_VALUE + 1][MAX_PREDICTION_VALUE + 1]; // 每个状态对应每个预测值的频次
   unsigned short predictions[MAX_STATE_VALUE + 1];                                  // 每个状态对应的最终预测值
} StatisticsTable_16bit;

//32位预测比特
typedef struct {
    unsigned int frequencies[MAX_STATE_VALUE + 1][MAX_PREDICTION_VALUE + 1]; // 每个状态对应每个预测值的频次
    unsigned int predictions[MAX_STATE_VALUE + 1];                                  // 每个状态对应的最终预测值
} StatisticsTable_32bit;

// 函数声明
void buildPredictionModel_32bit(char* files[], int fnums[], int fileCount, int w, int h, StatisticsTable_32bit* table);
void buildPredictionModel_16bit(char* files[], int fnums[], int fileCount, int w, int h, StatisticsTable_16bit* table);
void buildPredictionModel_8bit(char* files[], int fnums[], int fileCount, int w, int h, StatisticsTable_8bit* table);

void processFile_no_fileHead_32bit(char* filename, int fnum, int w, int h, StatisticsTable_32bit* table);
void processFile_no_fileHead_16bit(char* filename, int fnum, int w, int h, StatisticsTable_16bit* table);
void processFile_no_fileHead_8bit(char* filename, int fnum, int w, int h, StatisticsTable_8bit* table);

unsigned short* readDataFromFile_no_fileHead(char* filename, unsigned int* dataSize);
int findNextGroupBoundary(unsigned short* data, int startIdx, int dataSize, int fnum);

void processDataGroup_32bit(unsigned short* data, int start, int end, StatisticsTable_32bit* table);
void processDataGroup_16bit(unsigned short* data, int start, int end, StatisticsTable_16bit* table);
void processDataGroup_8bit(unsigned short* data, int start, int end, StatisticsTable_8bit* table);

bool checkWindowRight(unsigned short* window, int checkCount, int maxValue);
unsigned short encodeState(unsigned short* window, int windowSize, int bitsPerData, unsigned short code, int codeLen);

unsigned int predictNextData_32bit(unsigned short* data, int dataCount, StatisticsTable_32bit* table);
unsigned short predictNextData_16bit(unsigned short* data, int dataCount, StatisticsTable_16bit* table);
unsigned char predictNextData_8bit(unsigned short* data, int dataCount, StatisticsTable_8bit* table);

void finalizeModel_32bit(StatisticsTable_32bit* table);
void finalizeModel_16bit(StatisticsTable_16bit* table);
void finalizeModel_8bit(StatisticsTable_8bit* table);

void saveModelToBinFile_32bit(StatisticsTable_32bit* table, const char* filename);
void saveModelToBinFile_16bit(StatisticsTable_16bit* table, const char* filename);
void saveModelToBinFile_8bit(StatisticsTable_8bit* table, const char* filename);

StatisticsTable_32bit* loadModelFromBinFile_32bit(const char* filename);
StatisticsTable_16bit* loadModelFromBinFile_16bit(const char* filename);
StatisticsTable_8bit* loadModelFromBinFile_8bit(const char* filename);
//////////////////////////////

//tool
int encode_expglomb0_unsigned(unsigned int val, unsigned int* buf);
int write_expglomb0_unsigned(unsigned int val, unsigned char* buf, int pos);
unsigned int decode_expglomb0_unsigned(unsigned char* buf, int& pos);
int compareFiles(const char* file1, const char* file2);
unsigned short decodeRightmostData(unsigned short state);
int decodeAllData(unsigned short state, unsigned short* output);
int decodeAndWriteToFile(unsigned short state, const char* outputFile);
void misel_Vnums(const char* ifn, int w, int h, int fnum);
int preByte2prebit(char* input_filename, char* output_filename, int w, int h, int fnum);
//////////////////////////////////////////////////////////////////////////
// 算术编码
#include <winsock2.h>
#pragma comment(lib, "ws2_32.lib")
#define CODE_BITS    16
#define TOP_VALUE    ((1U << CODE_BITS) - 1)
#define FIRST_QTR    (TOP_VALUE / 4 + 1)
#define HALF         (2 * FIRST_QTR)
#define THIRD_QTR    (3 * FIRST_QTR)
#define HEADER_SIZE  5  // 5字节：2字节P0概率 + 3字节比特数

//全局变量
typedef unsigned char byte;
static unsigned int low, high;
static long bits_to_follow = 0;

static void output_bit(int bit, byte* buf, int* pos);
static void flush_bits(int bit, byte* buf, int* pos);
static int input_bit(const byte* buf, int* pos);
static void reset_encoder();
double calculate_P0(const byte* bit_array, int length);
uint16_t probability_to_int(double P0);
double int_to_probability(uint16_t p_int);
double truncate_probability(double P0);
int arithmetic_encode_binary(const byte* input, int length, double P0, byte* out_buf, int* bit_pos);
void write_5byte_header(byte* buf, uint16_t p0_int, uint32_t bit_count);
void read_5byte_header(const byte* buf, uint16_t* p0_int, uint32_t* bit_count);
int Arithmetic_Engine_encode(char* ifn, char* ofn, int w, int h, int fnum);

static void reset_decoder();
int arithmetic_decode_binary(const byte* in_buf, int input_size, byte* output, int output_length, double P0);
int Arithmetic_Engine_decode(char* ifn, char* ofn, int w, int h, int fnum);