#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <math.h>
#include <string.h>
#include <cstdio>
#include <stdbool.h>
#include <inttypes.h>

#include "head.h"


//////////////////////////////////////////////////////////
//修改最终的模型数据，预测32bit（256KB）
//
//通过统计得到每个状态以及该状态下64（0~63）种可能性的频次后
// 不要直接就保存频次最高的那种可能性作为最终预测值
// 而是要通过概率计算，在第n个比特时，是1的概率是多少。
//具体统计方式：
// 在统计之前，先判断当前状态是否出现过。
//1.第1个比特是1的概率(微串长度为0的概率)：将微串长度为0到微串长度为63的所有频次进行累加作为分母。
//  再将微串长度为0的作为分子。
//  得到的数据就是第1个比特是1的概率。
//  如果概率小于0.5，那么说明第一个比特最有可能是0
//2.第2个比特是1的概率：

//#define MAX_PREDICTION_VALUE 127
//#define MAX_TYPE_COUNT 5
//#define MAX_STATE_VALUE 0xFFFF  // 16位上下文的最大值
//#define MODEL_SIZE 65536        // 2^16, 模型大小
//
//// 5种类型的状态定义
//typedef struct {
//    int bitCount;         // 总比特数（不包含标识码）
//    int bitsPerData;      // 每个数据占用的比特数
//    int maxDataValue;     // 每个数据的最大值
//    int dataCount;        // 可表示的数据个数
//    unsigned short code;  // 标识码
//    int codeLen;          // 标识码长度
//    int priority;         // 优先级，数字越小优先级越高
//} StateType;
//
//// 5种类型的状态
StateType stateTypes[MAX_TYPE_COUNT] = {
    {13, 1, 1, 13, 0x1, 3, 1},    // 类型1: 标识码 001
    {14, 2, 3, 7, 0x1, 2, 2},     // 类型2: 标识码 01
    {12, 3, 7, 4, 0x1, 4, 3},     // 类型3: 标识码 0001
    {15, 5, 31, 3, 0x1, 1, 4},    // 类型4: 标识码 1
    {12, 6, 63, 2, 0x0, 4, 5}     // 类型5: 标识码 0000
};
//
//// 统计表结构
//typedef struct {
//    unsigned int frequencies[MAX_STATE_VALUE + 1][MAX_PREDICTION_VALUE + 1]; // 每个状态对应每个预测值的频次
//    char predictions[MAX_STATE_VALUE + 1];                                  // 每个状态对应的最终预测值
//} StatisticsTable;

//    const char* files[20] = {
//        "C:\\Users\\FJY\\Desktop\\训练数据\\BadmintonHitNet4.mis",
//        "C:\\Users\\FJY\\Desktop\\训练数据\\Balloon.mis",
//        "C:\\Users\\FJY\\Desktop\\训练数据\\Bananas1.mis",
//        "C:\\Users\\FJY\\Desktop\\训练数据\\Basketball2.mis",
//        "C:\\Users\\FJY\\Desktop\\训练数据\\Clock2.mis",
//        "C:\\Users\\FJY\\Desktop\\训练数据\\ClockCup.mis",
//        "C:\\Users\\FJY\\Desktop\\训练数据\\FlyingPoker3.mis",
//        "C:\\Users\\FJY\\Desktop\\训练数据\\FlyingPokerPingpong.mis",
//        "C:\\Users\\FJY\\Desktop\\训练数据\\FlyingRotation.mis",
//        "C:\\Users\\FJY\\Desktop\\训练数据\\Football1.mis",
//        "C:\\Users\\FJY\\Desktop\\训练数据\\Fruits1.mis",
//        "C:\\Users\\FJY\\Desktop\\训练数据\\HandMoving.mis",
//        "C:\\Users\\FJY\\Desktop\\训练数据\\HighSpeedRail.mis",
//        "C:\\Users\\FJY\\Desktop\\训练数据\\Keyboard2.mis",
//        "C:\\Users\\FJY\\Desktop\\训练数据\\Mouse1.mis",
//        "C:\\Users\\FJY\\Desktop\\训练数据\\Numbers_on_car.mis",
//        "C:\\Users\\FJY\\Desktop\\训练数据\\Opera.mis",
//        "C:\\Users\\FJY\\Desktop\\训练数据\\PingpongServe.mis",
//        "C:\\Users\\FJY\\Desktop\\训练数据\\PKURotation.mis",
//        "C:\\Users\\FJY\\Desktop\\训练数据\\Tennisball2.mis",
//    };

//////////////////////////////////////////////////////////////////////////// 
    //数据统计2
    //20个序列，每个序列分割成400*50，一个序列分成5个子序列，20个文件一共100个子序列
    //取其中4个子序列进行上下文统计，剩余的序列进行测试。每次统计需要80个子序列（0，50，100，150，200）
    //因此一共需要做5轮测试
    //文件后缀（0，50，100，150，200）
    //int main()
    //{
    //    //统计文件（0，50，100，150，200）
    //    char* filesname[80] = {
    //        (char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\BadmintonHitNet40.pxc",
    //        (char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\BadmintonHitNet450.pxc",
    //        (char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\BadmintonHitNet4100.pxc",
    //        (char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\BadmintonHitNet4150.pxc",
    //        //(char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\BadmintonHitNet4200.pxc",
    //
    //        (char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\Balloon0.pxc",
    //        (char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\Balloon50.pxc",
    //        (char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\Balloon100.pxc",
    //        (char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\Balloon150.pxc",
    //        //(char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\Balloon200.pxc",
    //
    //        (char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\Bananas10.pxc",
    //        (char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\Bananas150.pxc",
    //        (char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\Bananas1100.pxc",
    //        (char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\Bananas1150.pxc",
    //        //(char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\Bananas1200.pxc",
    //
    //        (char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\Basketball20.pxc",
    //        (char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\Basketball250.pxc",
    //        (char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\Basketball2100.pxc",
    //        (char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\Basketball2150.pxc",
    //        //(char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\Basketball2200.pxc",
    //
    //        (char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\Clock20.pxc",
    //        (char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\Clock250.pxc",
    //        (char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\Clock2100.pxc",
    //        (char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\Clock2150.pxc",
    //        //(char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\Clock2200.pxc",
    //
    //        (char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\ClockCup0.pxc",
    //        (char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\ClockCup50.pxc",
    //        (char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\ClockCup100.pxc",
    //        (char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\ClockCup150.pxc",
    //        //(char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\ClockCup200.pxc",
    //
    //        (char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\FlyingPoker30.pxc",
    //        (char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\FlyingPoker350.pxc",
    //        (char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\FlyingPoker3100.pxc",
    //        (char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\FlyingPoker3150.pxc",
    //        //(char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\FlyingPoker3200.pxc",
    //
    //        (char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\FlyingPokerPingpong0.pxc",
    //        (char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\FlyingPokerPingpong50.pxc",
    //        (char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\FlyingPokerPingpong100.pxc",
    //        (char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\FlyingPokerPingpong150.pxc",
    //        //(char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\FlyingPokerPingpong200.pxc",
    //
    //        (char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\FlyingRotation0.pxc",
    //        (char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\FlyingRotation50.pxc",
    //        (char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\FlyingRotation100.pxc",
    //        (char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\FlyingRotation150.pxc",
    //        //(char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\FlyingRotation200.pxc",
    //
    //        (char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\Football10.pxc",
    //        (char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\Football150.pxc",
    //        (char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\Football1100.pxc",
    //        (char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\Football1150.pxc",
    //        //(char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\Football1200.pxc",
    //
    //        (char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\Fruits10.pxc",
    //        (char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\Fruits150.pxc",
    //        (char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\Fruits1100.pxc",
    //        (char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\Fruits1150.pxc",
    //        //(char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\Fruits1200.pxc",
    //
    //        (char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\HandMoving0.pxc",
    //        (char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\HandMoving50.pxc",
    //        (char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\HandMoving100.pxc",
    //        (char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\HandMoving150.pxc",
    //        //(char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\HandMoving200.pxc",
    //
    //        (char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\HighSpeedRail0.pxc",
    //        (char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\HighSpeedRail50.pxc",
    //        (char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\HighSpeedRail100.pxc",
    //        (char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\HighSpeedRail150.pxc",
    //        //(char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\HighSpeedRail200.pxc",
    //
    //        (char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\Keyboard20.pxc",
    //        (char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\Keyboard250.pxc",
    //        (char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\Keyboard2100.pxc",
    //        (char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\Keyboard2150.pxc",
    //        //(char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\Keyboard2200.pxc",
    //
    //        (char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\Mouse10.pxc",
    //        (char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\Mouse150.pxc",
    //        (char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\Mouse1100.pxc",
    //        (char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\Mouse1150.pxc",
    //        //(char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\Mouse1200.pxc",
    //
    //        (char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\Numbers_on_car0.pxc",
    //        (char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\Numbers_on_car50.pxc",
    //        (char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\Numbers_on_car100.pxc",
    //        (char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\Numbers_on_car150.pxc",
    //        //(char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\Numbers_on_car200.pxc",
    //
    //        (char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\Opera0.pxc",
    //        (char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\Opera50.pxc",
    //        (char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\Opera100.pxc",
    //        (char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\Opera150.pxc",
    //        //(char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\Opera200.pxc",
    //
    //        (char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\PingpongServe0.pxc",
    //        (char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\PingpongServe50.pxc",
    //        (char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\PingpongServe100.pxc",
    //        (char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\PingpongServe150.pxc",
    //        //(char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\PingpongServe200.pxc",
    //
    //        (char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\PKURotation0.pxc",
    //        (char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\PKURotation50.pxc",
    //        (char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\PKURotation100.pxc",
    //        (char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\PKURotation150.pxc",
    //        //(char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\PKURotation200.pxc",
    //
    //        (char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\Tennisball20.pxc",
    //        (char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\Tennisball250.pxc",
    //        (char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\Tennisball2100.pxc",
    //        (char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\Tennisball2150.pxc",
    //        //(char*)"C:\\Users\\FJY\\Desktop\\pxc400x50(无文件头)\\Tennisball2200.pxc",
    //    };
    //    int fnums[80] = {
    //        1200,1200,1200,1200,
    //        800,  800, 800, 800,
    //        400,  400, 400, 400,
    //        400,  400, 400, 400,
    //
    //        400,  400, 400, 400,
    //        400,  400, 400, 400,
    //        1200,1200,1200,1200,
    //        1200,1200,1200,1200,
    //
    //        1200,1200,1200,1200,
    //        400,  400, 400, 400,
    //        400,  400, 400, 400,
    //        400,  400, 400, 400,
    //
    //        1200,1200,1200,1200,
    //        400,  400, 400, 400,
    //        400,  400, 400, 400,
    //        1600,1600,1600,1600,
    //
    //        400,  400, 400, 400,
    //        1200,1200,1200,1200,
    //        400,  400, 400, 400,
    //        400,  400, 400, 400,
    //    };
    //    ///////////////////////////////////////////////////////////////
    //    
    //
    //    // 初始化统计表
    //    StatisticsTable* table = (StatisticsTable*)malloc(sizeof(StatisticsTable));
    //    if (!table) {
    //        printf("内存分配失败！\n");
    //        return 1;
    //    }
    //
    //    // 初始化频次表和预测值表
    //    memset(table->frequencies, 0, sizeof(table->frequencies));
    //    memset(table->predictions, -1, sizeof(table->predictions));
    //
    //    // 构建预测模型
    //    buildPredictionModel(filesname, fnums, 80, 400, 50, table);
    //
    //    // 完成统计，确定每个状态的最终16bit预测值
    //    finalizeModel_16bit(table);
    //
    //    // 保存模型到二进制文件
    //    saveModelToBinFile_16bit(table, 
    //        "prediction_model2025_7_24_16bit_20序列N5.bin");
    //
    //    // 释放内存
    //    free(table);
    //
    //    printf("预测模型构建完成！\n");
    //
    //   
    //    ////查看模型数据的代码（没问题）
    //    //StatisticsTable* table=loadModelFromBinFile_16bit("prediction_model2025_6_23_16bit.bin");
    //
    //    //FILE* file = fopen("C:\\Users\\FJY\\Desktop\\16bit状态预测表.txt", "w");
    //    //if (file == NULL)
    //    //{
    //    //    printf("文件打开失败！\n");
    //    //}
    //    //else
    //    //{
    //    //    printf("文件打开成功！\n");
    //    //}
    //
    //    //int count = 0;
    //    //for (int i = 0; i < 65536; i++)
    //    //{
    //    //    if (table->predictions[i] == -1)
    //    //    {
    //    //        count++;
    //    //    }
    //    //    fprintf(file, "%d   %d\n", i, table->predictions[i]);
    //    //}
    //    //printf("未出现的状态有%d\n", count);
    //    //free(table);
    //    //fclose(file);
    //
    //    
    //
    //    ////以二进制的方式查看统计表
    //    //StatisticsTable* table = loadModelFromBinFile_16bit("prediction_model2025_6_23_16bit.bin");
    //
    //    //FILE* file = fopen("C:\\Users\\FJY\\Desktop\\16bit位状态分布情况.txt", "w");
    //    //if (file == NULL)
    //    //{
    //    //    printf("文件打开失败！\n");
    //    //}
    //    //else
    //    //{
    //    //    printf("文件打开成功！\n");
    //    //}
    //
    //    
    //    //for (int state = 0; state < 65536; state++)
    //    //{
    //    //    if (table->predictions[state] == -1)
    //    //    {
    //    //        fprintf(file, "%d   %d\n", state, table->predictions[state]);
    //    //    }
    //    //    else
    //    //    {
    //    //        fprintf(file, "%d   ", state);
    //    //        for (int i = 15; i >= 0; i--) {
    //    //            // 使用位操作从左到右检查每一位
    //    //            fprintf(file,"%d ", (table->predictions[state] >> i) & 1);
    //    //        }
    //    //        fprintf(file,"\n");
    //    //    }
    //    //}   
    //    //free(table);
    //    //fclose(file);
    //   
    //
    //    //short data = -1;    
    //    //// 从最高位开始逐位输出
    //    //for (int i = 15; i >= 0; i--) {
    //    //    // 使用位操作从左到右检查每一位
    //    //    printf("%d", (data >> i) & 1);
    //    //}
    //    //printf("\n");
    //
    //   return 0;
    //}


    ////数据统计3（20个序列，取16个作为训练）
    //int main()
    //{
    //    
    //    char* files[16] = {
    //        //记得修改下面函数变量的类型！！（char 8bit   short 16bit   int 32bit）
    //        //N1
    //        (char*)"C:\\Users\\FJY\\Desktop\\训练数据\\BadmintonHitNet4.mis",
    //        (char*)"C:\\Users\\FJY\\Desktop\\训练数据\\Balloon.mis",
    //        (char*)"C:\\Users\\FJY\\Desktop\\训练数据\\Bananas1.mis",
    //        (char*)"C:\\Users\\FJY\\Desktop\\训练数据\\Basketball2.mis",
    //        //N2
    //        (char*)"C:\\Users\\FJY\\Desktop\\训练数据\\Clock2.mis",
    //        (char*)"C:\\Users\\FJY\\Desktop\\训练数据\\ClockCup.mis",
    //        (char*)"C:\\Users\\FJY\\Desktop\\训练数据\\FlyingPoker3.mis",
    //        (char*)"C:\\Users\\FJY\\Desktop\\训练数据\\FlyingPokerPingpong.mis",
    //        //N3
    //        (char*)"C:\\Users\\FJY\\Desktop\\训练数据\\FlyingRotation.mis",
    //        (char*)"C:\\Users\\FJY\\Desktop\\训练数据\\Football1.mis",
    //        (char*)"C:\\Users\\FJY\\Desktop\\训练数据\\Fruits1.mis",
    //        (char*)"C:\\Users\\FJY\\Desktop\\训练数据\\HandMoving.mis",
    //        //N4
    //        (char*)"C:\\Users\\FJY\\Desktop\\训练数据\\HighSpeedRail.mis",
    //        (char*)"C:\\Users\\FJY\\Desktop\\训练数据\\Keyboard2.mis",
    //        (char*)"C:\\Users\\FJY\\Desktop\\训练数据\\Mouse1.mis",
    //        (char*)"C:\\Users\\FJY\\Desktop\\训练数据\\Numbers_on_car.mis",
    //        //N5
    //        //(char*)"C:\\Users\\FJY\\Desktop\\训练数据\\Opera.mis",
    //        //(char*)"C:\\Users\\FJY\\Desktop\\训练数据\\PingpongServe.mis",
    //        //(char*)"C:\\Users\\FJY\\Desktop\\训练数据\\PKURotation.mis",
    //        //(char*)"C:\\Users\\FJY\\Desktop\\训练数据\\Tennisball2.mis",
    //    };
    //    int fnums[16] = {
    //        1200, 800, 400, 400,//N1
    //
    //        400, 400, 1200, 1200, //N2
    //
    //        1200, 400, 400, 400,  //N3
    //
    //        1200, 400, 400, 1600, //N4
    //
    //        //400, 1200, 400, 400,  //N5
    //    };
    //    ///////////////////////////////////////////////////////////////
    //
    //    // 初始化统计表8bit
    //    StatisticsTable_8bit* table = (StatisticsTable_8bit*)malloc(sizeof(StatisticsTable_8bit));
    //    if (!table) {
    //        printf("内存分配失败！\n");
    //        return 1;
    //    }
    //
    //    // 初始化频次表和预测值表
    //    memset(table->frequencies, 0, sizeof(table->frequencies));
    //    memset(table->predictions, -1, sizeof(table->predictions));
    //
    //    // 构建预测模型
    //    buildPredictionModel_8bit(files, fnums, 16, 400, 250, table);
    //
    //    // 完成统计，确定每个状态的最终8bit预测值
    //    finalizeModel_8bit(table);
    //
    //    // 保存模型到二进制文件8bit
    //    saveModelToBinFile_8bit(table, MODEL_FILE);
    //
    //    // 释放内存
    //    free(table);
    //
    //    printf("预测模型构建完成！\n");
    //
    //   return 0;
    //}



//数据统计4.每个序列的前70%作为训练，后20%作为测试，中间会丢失10%，为了与龙可的数据划分方式一致
//int main()
//{
//        
//        char* files[20] = {
//            
//            (char*)"C:\\Users\\FJY\\Desktop\\cut_vidar_70%\\BadmintonHitNet4.mis",
//            (char*)"C:\\Users\\FJY\\Desktop\\cut_vidar_70%\\Balloon.mis",
//            (char*)"C:\\Users\\FJY\\Desktop\\cut_vidar_70%\\Bananas1.mis",
//            (char*)"C:\\Users\\FJY\\Desktop\\cut_vidar_70%\\Basketball2.mis",
//            
//            (char*)"C:\\Users\\FJY\\Desktop\\cut_vidar_70%\\Clock2.mis",
//            (char*)"C:\\Users\\FJY\\Desktop\\cut_vidar_70%\\ClockCup.mis",
//            (char*)"C:\\Users\\FJY\\Desktop\\cut_vidar_70%\\FlyingPoker3.mis",
//            (char*)"C:\\Users\\FJY\\Desktop\\cut_vidar_70%\\FlyingPokerPingpong.mis",
//            
//            (char*)"C:\\Users\\FJY\\Desktop\\cut_vidar_70%\\FlyingRotation.mis",
//            (char*)"C:\\Users\\FJY\\Desktop\\cut_vidar_70%\\Football1.mis",
//            (char*)"C:\\Users\\FJY\\Desktop\\cut_vidar_70%\\Fruits1.mis",
//            (char*)"C:\\Users\\FJY\\Desktop\\cut_vidar_70%\\HandMoving.mis",
//            
//            (char*)"C:\\Users\\FJY\\Desktop\\cut_vidar_70%\\HighSpeedRail.mis",
//            (char*)"C:\\Users\\FJY\\Desktop\\cut_vidar_70%\\Keyboard2.mis",
//            (char*)"C:\\Users\\FJY\\Desktop\\cut_vidar_70%\\Mouse1.mis",
//            (char*)"C:\\Users\\FJY\\Desktop\\cut_vidar_70%\\Numbers_on_car.mis",
//           
//            (char*)"C:\\Users\\FJY\\Desktop\\cut_vidar_70%\\Opera.mis",
//            (char*)"C:\\Users\\FJY\\Desktop\\cut_vidar_70%\\PingpongServe.mis",
//            (char*)"C:\\Users\\FJY\\Desktop\\cut_vidar_70%\\PKURotation.mis",
//            (char*)"C:\\Users\\FJY\\Desktop\\cut_vidar_70%\\Tennisball2.mis",
//        };
//        int fnums[20] = {
//            840, 560, 280, 280,
//    
//            280, 280, 840, 840,
//    
//            840, 280, 280, 280,
//    
//            840, 280, 280, 1120,
//    
//            280, 840, 280, 280,
//        };
//        ///////////////////////////////////////////////////////////////
//    
//        // 初始化统计表
//        StatisticsTable_32bit* table = (StatisticsTable_32bit*)malloc(sizeof(StatisticsTable_32bit));
//        if (!table) {
//            printf("内存分配失败！\n");
//            return 1;
//        }
//    
//        // 初始化频次表和预测值表
//        memset(table->frequencies, 0, sizeof(table->frequencies));
//        memset(table->predictions, -1, sizeof(table->predictions));
//    
//        // 构建预测模型
//        buildPredictionModel(files, fnums, 20, 400, 250, table);
//    
//        // 完成统计，确定每个状态的最终32bit预测值
//        finalizeModel_32bit(table);
//    
//        // 保存模型到二进制文件
//        saveModelToBinFile_32bit(table, 
//            "prediction_model2025_8_31_16bit_to_32bit_20序列70%.bin");
//    
//        // 释放内存
//        free(table);
//    
//        printf("预测模型构建完成！\n");
//    
//       return 0;
//    }


// 构建预测模型32bit
void buildPredictionModel_32bit(char* files[], int fnums[], int fileCount, int w, int h, StatisticsTable_32bit* table)
{
    for (int i = 0; i < fileCount; i++)
    {
        printf("正在处理文件 %d: %s (fnum = %d)\n", i + 1, files[i], fnums[i]);
        processFile_no_fileHead_32bit(files[i], fnums[i], w, h, table);//无文件头
        //processFile(files[i], w, h, table);//有文件头
    }
}

void buildPredictionModel_16bit(char* files[], int fnums[], int fileCount, int w, int h, StatisticsTable_16bit* table)
{
    for (int i = 0; i < fileCount; i++)
    {
        printf("正在处理文件 %d: %s (fnum = %d)\n", i + 1, files[i], fnums[i]);
        processFile_no_fileHead_16bit(files[i], fnums[i], w, h, table);//无文件头
        //processFile(files[i], w, h, table);//有文件头
    }
}

void buildPredictionModel_8bit(char* files[], int fnums[], int fileCount, int w, int h, StatisticsTable_8bit* table)
{
    for (int i = 0; i < fileCount; i++)
    {
        printf("正在处理文件 %d: %s (fnum = %d)\n", i + 1, files[i], fnums[i]);
        processFile_no_fileHead_8bit(files[i], fnums[i], w, h, table);//无文件头
        //processFile(files[i], w, h, table);//有文件头
    }
}


// 处理单个文件(不包含文件头)
void processFile_no_fileHead_32bit(char* filename, int fnum, int w, int h, StatisticsTable_32bit* table) {
    unsigned int dataSize = 0;
    unsigned short* data = readDataFromFile_no_fileHead(filename, &dataSize);//分配内存，并将数据写入

    if (!data) {
        printf("读取文件 %s 失败！\n", filename);
        return;
    }

    int groupCount = 0;
    int startIdx = 0;

    // 处理文件中的每一组数据
    while (startIdx < dataSize) {
        int endIdx = findNextGroupBoundary(data, startIdx, dataSize, fnum);
        if (endIdx == -1)
        {
            printf("没有找到边界!\n");
            break;
        }

        processDataGroup_32bit(data, startIdx, endIdx, table);

        startIdx = endIdx + 1;
        groupCount++;
    }

    // 验证组数是否正确
    if (groupCount != w * h) {
        printf("警告：文件 %s 中的组数 %d 不等于 w*h = %d\n", filename, groupCount, w * h);
    }

    free(data);
}

void processFile_no_fileHead_16bit(char* filename, int fnum, int w, int h, StatisticsTable_16bit* table) {
    unsigned int dataSize = 0;
    unsigned short* data = readDataFromFile_no_fileHead(filename, &dataSize);//分配内存，并将数据写入

    if (!data) {
        printf("读取文件 %s 失败！\n", filename);
        return;
    }

    int groupCount = 0;
    int startIdx = 0;

    // 处理文件中的每一组数据
    while (startIdx < dataSize) {
        int endIdx = findNextGroupBoundary(data, startIdx, dataSize, fnum);
        if (endIdx == -1)
        {
            printf("没有找到边界!\n");
            break;
        }

        processDataGroup_16bit(data, startIdx, endIdx, table);

        startIdx = endIdx + 1;
        groupCount++;
    }

    // 验证组数是否正确
    if (groupCount != w * h) {
        printf("警告：文件 %s 中的组数 %d 不等于 w*h = %d\n", filename, groupCount, w * h);
    }

    free(data);
}

void processFile_no_fileHead_8bit(char* filename, int fnum, int w, int h, StatisticsTable_8bit* table) {
    unsigned int dataSize = 0;
    unsigned short* data = readDataFromFile_no_fileHead(filename, &dataSize);//分配内存，并将数据写入

    if (!data) {
        printf("读取文件 %s 失败！\n", filename);
        return;
    }

    int groupCount = 0;
    int startIdx = 0;

    // 处理文件中的每一组数据
    while (startIdx < dataSize) {
        int endIdx = findNextGroupBoundary(data, startIdx, dataSize, fnum);
        if (endIdx == -1)
        {
            printf("没有找到边界!\n");
            break;
        }

        processDataGroup_8bit(data, startIdx, endIdx, table);

        startIdx = endIdx + 1;
        groupCount++;
    }

    // 验证组数是否正确
    if (groupCount != w * h) {
        printf("警告：文件 %s 中的组数 %d 不等于 w*h = %d\n", filename, groupCount, w * h);
    }

    free(data);
}


// 从文件读取数据（不包含文件头）
unsigned short* readDataFromFile_no_fileHead(char* filename, unsigned int* dataSize)
{
    FILE* file = fopen(filename, "rb");
    if (!file) {
        printf("无法打开文件 %s\n", filename);
        return NULL;
    }

    // 计算文件大小
    fseek(file, 0, SEEK_END);
    unsigned int filesize = ftell(file);
    rewind(file);

    *dataSize = filesize / sizeof(unsigned short);//一个数据单元为2个字节

    // 分配内存
    unsigned short* data = (unsigned short*)malloc(*dataSize * sizeof(unsigned short));
    if (!data) {
        printf("内存分配失败\n");
        fclose(file);
        return NULL;
    }

    // 读取数据
    if (fread(data, sizeof(unsigned short), *dataSize, file) != *dataSize)
    {
        printf("读取文件数据失败\n");
        free(data);
        fclose(file);
        return NULL;
    }

    fclose(file);
    return data;
}


// 找到下一个组的边界
int findNextGroupBoundary(unsigned short* data, int startIdx, int dataSize, int fnum) {
    int count = 0;
    int idx = startIdx;

    while (idx < dataSize) {
        count += data[idx] + 1;

        if (count == fnum || count == fnum + 1) {
            return idx;
        }

        idx++;
    }

    return -1; // 没有找到边界
}


////////////////////////////////////////////////////////////////////////////////////
// 处理一组数据（一个像素的所有微串长度数据）
// 先将第一个微串长度数据去掉不要，(因为大部分第1个微串长度数据是被截断了的)
// 随后在前面加12个与第2个微串长度数据一致的微串长度。
// 窗口大小为13
// 在窗口中从右往左判断是否符合某个类型（类型1优先级最高，类型5最低）
// 如果符合，进行统计
// 最后滑动窗口
void processDataGroup_32bit(unsigned short* data, int start, int end, StatisticsTable_32bit* table)
{
    // 检查输入参数是否有效
    if (data == NULL || start < 0 || end < start) {
        printf("错误：无效的输入参数！data=%p, start=%d, end=%d\n", data, start, end);
        return;
    }

    if (end - start + 1 < 2) {
        printf("数据长度不足，至少需要2个微串长度数据\n");
        return;
    }
    //去掉第一个微串长度数据，并在前面加12个跟第2个微串长度一样的数据
    int size_group = end - start + 12;
    unsigned short* group = (unsigned short*)malloc(sizeof(unsigned short) * size_group);
    if (!group) {
        printf("group内存分配失败\n");
        return;
    }

    /////////////////////////////////////////////////////
    //前13个数据全部填充为第2个微串长度数据,其余填充data的剩余数据
    /*for (int i = 0; i < size_group; i++)
    {
        group[i] = (i < 13) ? data[start + 1] : data[start + i - 11];
    }*/
    ////////////////////////////////////////////////  

    // 确保有足够的数据填充group数组
    int data_length = end - start + 1;

    for (int i = 0; i < size_group; i++)
    {
        if (i < 13) {
            group[i] = data[start + 1];
        }
        else {
            // 检查是否超出data数组范围
            int data_index = start + i - 11;
            if (data_index <= end) {
                group[i] = data[data_index];
            }
            else {
                // 如果超出范围，可以填充默认值或最后一个有效值
                //group[i] = data[end];
                printf("这组像素数据有问题！\n");
                return;
            }
        }
    }
    ///////////////////////////////////////////////
        //滑动窗口统计数据
    int window_size = 13;
    for (int i = 0; i < size_group - window_size; i++)
    {
        unsigned short* window = group + i;
        bool matched = false;

        for (int typeIdx = 0; typeIdx < MAX_TYPE_COUNT - 1; typeIdx++)
        {
            if (checkWindowRight(window, stateTypes[typeIdx].dataCount, stateTypes[typeIdx].maxDataValue))
            {
                unsigned short state = encodeState(&window[13 - stateTypes[typeIdx].dataCount], stateTypes[typeIdx].dataCount, stateTypes[typeIdx].bitsPerData, stateTypes[typeIdx].code, stateTypes[typeIdx].codeLen);
                unsigned short nextData = group[i + window_size];

                // 限制下一个微串长度的范围如果长度超过63也当63进行处理
                if (nextData > MAX_PREDICTION_VALUE)
                {
                    nextData = MAX_PREDICTION_VALUE;
                }

                // 更新频次
                table->frequencies[state][nextData]++;
                matched = true;
                break;
            }
        }
        if (!matched)
        {
            for (int j = window_size - stateTypes[MAX_TYPE_COUNT - 1].dataCount; j < window_size; j++)
            {   //对于类型5的数据，当微串长度大于63时，也当作63来统计
                window[j] = (window[j] > stateTypes[4].maxDataValue) ? stateTypes[MAX_TYPE_COUNT - 1].maxDataValue : window[j];
            }
            unsigned short state = encodeState(&window[window_size - stateTypes[MAX_TYPE_COUNT - 1].dataCount], stateTypes[MAX_TYPE_COUNT - 1].dataCount, stateTypes[MAX_TYPE_COUNT - 1].bitsPerData, stateTypes[MAX_TYPE_COUNT - 1].code, stateTypes[MAX_TYPE_COUNT - 1].codeLen);
            unsigned short nextData = group[i + window_size];

            // 限制下一个微串长度的范围如果长度超过63也当63进行处理
            if (nextData > MAX_PREDICTION_VALUE)
            {
                nextData = MAX_PREDICTION_VALUE;
            }

            // 更新频次
            table->frequencies[state][nextData]++;
        }
    }
    free(group);
}

void processDataGroup_16bit(unsigned short* data, int start, int end, StatisticsTable_16bit* table)
{
    // 检查输入参数是否有效
    if (data == NULL || start < 0 || end < start) {
        printf("错误：无效的输入参数！data=%p, start=%d, end=%d\n", data, start, end);
        return;
    }

    if (end - start + 1 < 2) {
        printf("数据长度不足，至少需要2个微串长度数据\n");
        return;
    }
    //去掉第一个微串长度数据，并在前面加12个跟第2个微串长度一样的数据
    int size_group = end - start + 12;
    unsigned short* group = (unsigned short*)malloc(sizeof(unsigned short) * size_group);
    if (!group) {
        printf("group内存分配失败\n");
        return;
    }

    /////////////////////////////////////////////////////
    //前13个数据全部填充为第2个微串长度数据,其余填充data的剩余数据
    /*for (int i = 0; i < size_group; i++)
    {
        group[i] = (i < 13) ? data[start + 1] : data[start + i - 11];
    }*/
    ////////////////////////////////////////////////  

    // 确保有足够的数据填充group数组
    int data_length = end - start + 1;

    for (int i = 0; i < size_group; i++)
    {
        if (i < 13) {
            group[i] = data[start + 1];
        }
        else {
            // 检查是否超出data数组范围
            int data_index = start + i - 11;
            if (data_index <= end) {
                group[i] = data[data_index];
            }
            else {
                // 如果超出范围，可以填充默认值或最后一个有效值
                //group[i] = data[end];
                printf("这组像素数据有问题！\n");
                return;
            }
        }
    }
    ///////////////////////////////////////////////
        //滑动窗口统计数据
    int window_size = 13;
    for (int i = 0; i < size_group - window_size; i++)
    {
        unsigned short* window = group + i;
        bool matched = false;

        for (int typeIdx = 0; typeIdx < MAX_TYPE_COUNT - 1; typeIdx++)
        {
            if (checkWindowRight(window, stateTypes[typeIdx].dataCount, stateTypes[typeIdx].maxDataValue))
            {
                unsigned short state = encodeState(&window[13 - stateTypes[typeIdx].dataCount], stateTypes[typeIdx].dataCount, stateTypes[typeIdx].bitsPerData, stateTypes[typeIdx].code, stateTypes[typeIdx].codeLen);
                unsigned short nextData = group[i + window_size];

                // 限制下一个微串长度的范围如果长度超过63也当63进行处理
                if (nextData > MAX_PREDICTION_VALUE)
                {
                    nextData = MAX_PREDICTION_VALUE;
                }

                // 更新频次
                table->frequencies[state][nextData]++;
                matched = true;
                break;
            }
        }
        if (!matched)
        {
            for (int j = window_size - stateTypes[MAX_TYPE_COUNT - 1].dataCount; j < window_size; j++)
            {   //对于类型5的数据，当微串长度大于63时，也当作63来统计
                window[j] = (window[j] > stateTypes[4].maxDataValue) ? stateTypes[MAX_TYPE_COUNT - 1].maxDataValue : window[j];
            }
            unsigned short state = encodeState(&window[window_size - stateTypes[MAX_TYPE_COUNT - 1].dataCount], stateTypes[MAX_TYPE_COUNT - 1].dataCount, stateTypes[MAX_TYPE_COUNT - 1].bitsPerData, stateTypes[MAX_TYPE_COUNT - 1].code, stateTypes[MAX_TYPE_COUNT - 1].codeLen);
            unsigned short nextData = group[i + window_size];

            // 限制下一个微串长度的范围如果长度超过63也当63进行处理
            if (nextData > MAX_PREDICTION_VALUE)
            {
                nextData = MAX_PREDICTION_VALUE;
            }

            // 更新频次
            table->frequencies[state][nextData]++;
        }
    }
    free(group);
}

void processDataGroup_8bit(unsigned short* data, int start, int end, StatisticsTable_8bit* table)
{
    // 检查输入参数是否有效
    if (data == NULL || start < 0 || end < start) {
        printf("错误：无效的输入参数！data=%p, start=%d, end=%d\n", data, start, end);
        return;
    }

    if (end - start + 1 < 2) {
        printf("数据长度不足，至少需要2个微串长度数据\n");
        return;
    }
    //去掉第一个微串长度数据，并在前面加12个跟第2个微串长度一样的数据
    int size_group = end - start + 12;
    unsigned short* group = (unsigned short*)malloc(sizeof(unsigned short) * size_group);
    if (!group) {
        printf("group内存分配失败\n");
        return;
    }

    /////////////////////////////////////////////////////
    //前13个数据全部填充为第2个微串长度数据,其余填充data的剩余数据
    /*for (int i = 0; i < size_group; i++)
    {
        group[i] = (i < 13) ? data[start + 1] : data[start + i - 11];
    }*/
    ////////////////////////////////////////////////  

    // 确保有足够的数据填充group数组
    int data_length = end - start + 1;

    for (int i = 0; i < size_group; i++)
    {
        if (i < 13) {
            group[i] = data[start + 1];
        }
        else {
            // 检查是否超出data数组范围
            int data_index = start + i - 11;
            if (data_index <= end) {
                group[i] = data[data_index];
            }
            else {
                // 如果超出范围，可以填充默认值或最后一个有效值
                //group[i] = data[end];
                printf("这组像素数据有问题！\n");
                return;
            }
        }
    }
    ///////////////////////////////////////////////
        //滑动窗口统计数据
    int window_size = 13;
    for (int i = 0; i < size_group - window_size; i++)
    {
        unsigned short* window = group + i;
        bool matched = false;

        for (int typeIdx = 0; typeIdx < MAX_TYPE_COUNT - 1; typeIdx++)
        {
            if (checkWindowRight(window, stateTypes[typeIdx].dataCount, stateTypes[typeIdx].maxDataValue))
            {
                unsigned short state = encodeState(&window[13 - stateTypes[typeIdx].dataCount], stateTypes[typeIdx].dataCount, stateTypes[typeIdx].bitsPerData, stateTypes[typeIdx].code, stateTypes[typeIdx].codeLen);
                unsigned short nextData = group[i + window_size];

                // 限制下一个微串长度的范围如果长度超过63也当63进行处理
                if (nextData > MAX_PREDICTION_VALUE)
                {
                    nextData = MAX_PREDICTION_VALUE;
                }

                // 更新频次
                table->frequencies[state][nextData]++;
                matched = true;
                break;
            }
        }
        if (!matched)
        {
            for (int j = window_size - stateTypes[MAX_TYPE_COUNT - 1].dataCount; j < window_size; j++)
            {   //对于类型5的数据，当微串长度大于63时，也当作63来统计
                window[j] = (window[j] > stateTypes[4].maxDataValue) ? stateTypes[MAX_TYPE_COUNT - 1].maxDataValue : window[j];
            }
            unsigned short state = encodeState(&window[window_size - stateTypes[MAX_TYPE_COUNT - 1].dataCount], stateTypes[MAX_TYPE_COUNT - 1].dataCount, stateTypes[MAX_TYPE_COUNT - 1].bitsPerData, stateTypes[MAX_TYPE_COUNT - 1].code, stateTypes[MAX_TYPE_COUNT - 1].codeLen);
            unsigned short nextData = group[i + window_size];

            // 限制下一个微串长度的范围如果长度超过63也当63进行处理
            if (nextData > MAX_PREDICTION_VALUE)
            {
                nextData = MAX_PREDICTION_VALUE;
            }

            // 更新频次
            table->frequencies[state][nextData]++;
        }
    }
    free(group);
}



// 检查窗口右侧指定数量的数据是否全部符合条件
bool checkWindowRight(unsigned short* window, int checkCount, int maxValue)
{
    for (int i = 13 - checkCount; i < 13; i++)
    {
        if (window[i] > maxValue)
        {
            return false;
        }
    }

    return true;
}

// 编码状态
unsigned short encodeState(unsigned short* window, int windowSize, int bitsPerData, unsigned short code, int codeLen) {
    unsigned short state = code << (16 - codeLen);

    int bitPos = 16 - codeLen;
    for (int i = 0; i < windowSize; i++) {
        bitPos -= bitsPerData;
        state |= (window[i] & ((1 << bitsPerData) - 1)) << bitPos;
    }

    return state;
}


// 完成模型，确定每个状态的最终预测数据（32bit）
//先判断状态是否出现过
//  如果没出现过就利用前一个微串长度作为预测数据
//          如果前一个微串长度小于16，作为预测数据，否则一直预测为0.然后进入下一个状态
//如果出现过，就进行统计：
//第1个比特是1的概率(微串长度为0的概率)：将微串长度大于等于0的频次进行累加作为分母
//      将微串长度为0的作为分子。得到的数据即是。如果该概率小于0.5，说明第一个比特是0。
//第2个比特是1的概率（微串长度为1的概率）：将微串长度大于等于1的频次进行累加作为分母
//      将微串长度为1的作为分子。如果该概率小于0.5，说明第2个比特是0.
//以此类推

//32bit
void finalizeModel_32bit(StatisticsTable_32bit* table) {
    int count_no = 0;//记录未出现的状态

    for (int state = 0; state < MODEL_SIZE; state++) {
        char flag = 0;
        unsigned int pre_bit = 0;
        unsigned int count[33] = { 0 };
        unsigned int c = 0;
        for (int prediction = 0; prediction <= MAX_PREDICTION_VALUE; prediction++) {
            if (table->frequencies[state][prediction] > 0) {
                flag = 1;
                break;//当前状态出现过
            }
        }
        if (flag == 0)//该状态没出现过，保留上一个微串的数据作为预测数据（如果上一个微串数据小于16）
        {
            //获取这些未统计到的上下文进行分析，后期这行代码需要注释掉            
            //decodeAndWriteToFile(state, "C:\\Users\\FJY\\Desktop\\[新序列+16测试序列]未出现的上下文1.txt");

            count_no++;
            //通过状态找到最近的上下文数据
            //判断该数据范围是否在[0,32]
                //如果是，则填充32位预测比特。
                //否则32位预测比特均为0
            unsigned int right_data = decodeRightmostData(state);
            if (right_data < 32)
            {//如果微串很小的话，后续应该一直预测为1，而不是一直预测为0.
                for (int i = 31 - right_data; i >= 0; i--)
                {
                    pre_bit |= (1 << (i));
                }
                table->predictions[state] = pre_bit;
            }
            //else if (right_data < 32)//大于N且小于32的微串
            //{
            //    pre_bit |= (1 << (31 - right_data));
            //    table->predictions[state] = pre_bit;
            //    //比如right_data=3,说明微串长度是3，则该微串就是0001
            //    //也就是从左到右第4个比特预测为1，之前预测为0.之后也一直预测为0.（一共32位）
            //}
            else
                table->predictions[state] = 0;//微串长度大于31，一直预测为0
        }
        else
        {
            for (int i = MAX_PREDICTION_VALUE; i >= 0; i--)
            {
                c += table->frequencies[state][i];
                if (i < 33)
                {
                    count[i] = c;
                }
            }
            for (int bit = 0; bit < 32; bit++)
            {
                float p0 = (float)count[bit + 1] / count[bit];
                if (p0 < 0.5)//比特1
                {
                    pre_bit |= (1 << (31 - bit));
                }
            }
            table->predictions[state] = pre_bit;
        }
    }
    printf("一共有%d个状态未出现\n", count_no);
}


void finalizeModel_16bit(StatisticsTable_16bit* table) {
    int count_no = 0;//记录未出现的状态

    for (int state = 0; state < MODEL_SIZE; state++) {
        char flag = 0;
        unsigned int pre_bit = 0;
        unsigned int count[17] = { 0 };
        unsigned int c = 0;
        for (int prediction = 0; prediction <= MAX_PREDICTION_VALUE; prediction++) {
            if (table->frequencies[state][prediction] > 0) {
                flag = 1;
                break;//当前状态出现过
            }
        }
        if (flag == 0)//该状态没出现过，保留上一个微串的数据作为预测数据（如果上一个微串数据小于16）
        {
            //获取这些未统计到的上下文进行分析，后期这行代码需要注释掉            
            //decodeAndWriteToFile(state, "C:\\Users\\FJY\\Desktop\\[新序列+16测试序列]未出现的上下文1.txt");

            count_no++;
            //通过状态找到最近的上下文数据
            //判断该数据范围是否在[0,16]
                //如果是，则填充16位预测比特。
                //否则16位预测比特均为0
            unsigned int right_data = decodeRightmostData(state);
            if (right_data < 16)
            {//如果微串很小的话，后续应该一直预测为1，而不是一直预测为0.
                for (int i = 15 - right_data; i >= 0; i--)
                {
                    pre_bit |= (1 << (i));
                }
                table->predictions[state] = pre_bit;
            }
            //else if (right_data < 16)//大于N且小于16的微串
            //{
            //    pre_bit |= (1 << (15 - right_data));
            //    table->predictions[state] = pre_bit;
            //    //比如right_data=3,说明微串长度是3，则该微串就是0001
            //    //也就是从左到右第4个比特预测为1，之前预测为0.之后也一直预测为0.（一共16位）
            //}
            else
                table->predictions[state] = 0;//微串长度大于15，一直预测为0
        }
        else
        {
            for (int i = MAX_PREDICTION_VALUE; i >= 0; i--)
            {
                c += table->frequencies[state][i];
                if (i < 17)
                {
                    count[i] = c;
                }
            }
            for (int bit = 0; bit < 16; bit++)
            {
                float p0 = (float)count[bit + 1] / count[bit];
                if (p0 < 0.5)//比特1
                {
                    pre_bit |= (1 << (15 - bit));
                }
            }
            table->predictions[state] = pre_bit;
        }
    }
    printf("一共有%d个状态未出现\n", count_no);
}

void finalizeModel_8bit(StatisticsTable_8bit* table) {
    int count_no = 0;//记录未出现的状态

    for (int state = 0; state < MODEL_SIZE; state++) {
        char flag = 0;
        unsigned int pre_bit = 0;
        unsigned int count[9] = { 0 };
        unsigned int c = 0;
        for (int prediction = 0; prediction <= MAX_PREDICTION_VALUE; prediction++) {
            if (table->frequencies[state][prediction] > 0) {
                flag = 1;
                break;//当前状态出现过
            }
        }
        if (flag == 0)//该状态没出现过，保留上一个微串的数据作为预测数据（如果上一个微串数据小于16）
        {
            //获取这些未统计到的上下文进行分析，后期这行代码需要注释掉            
            //decodeAndWriteToFile(state, "C:\\Users\\FJY\\Desktop\\[新序列+16测试序列]未出现的上下文1.txt");

            count_no++;
            //通过状态找到最近的上下文数据
            //判断该数据范围是否在[0,8]
                //如果是，则填充8位预测比特。
                //否则8位预测比特均为0
            unsigned int right_data = decodeRightmostData(state);
            if (right_data < 8)
            {//如果微串很小的话，后续应该一直预测为1，而不是一直预测为0.
                for (int i = 7 - right_data; i >= 0; i--)
                {
                    pre_bit |= (1 << (i));
                }
                table->predictions[state] = pre_bit;
            }           
            else
                table->predictions[state] = 0;//微串长度大于7，一直预测为0
        }
        else
        {
            for (int i = MAX_PREDICTION_VALUE; i >= 0; i--)
            {
                c += table->frequencies[state][i];
                if (i < 9)
                {
                    count[i] = c;
                }
            }
            for (int bit = 0; bit < 8; bit++)
            {
                float p0 = (float)count[bit + 1] / count[bit];
                if (p0 < 0.5)//比特1
                {
                    pre_bit |= (1 << (7 - bit));
                }
            }
            table->predictions[state] = pre_bit;
        }
    }
    printf("一共有%d个状态未出现\n", count_no);
}




// 保存模型到二进制文件，预测值位32位bit
void saveModelToBinFile_32bit(StatisticsTable_32bit* table, const char* filename) {
    FILE* file = fopen(filename, "wb");
    if (!file) {
        printf("无法创建模型文件 %s\n", filename);
        return;
    }

    // 只保存预测值表，不保存频次表
    fwrite(table->predictions, sizeof(unsigned int), MAX_STATE_VALUE + 1, file);

    fclose(file);
    printf("模型已保存到 %s\n", filename);
}

void saveModelToBinFile_16bit(StatisticsTable_16bit* table, const char* filename) {
    FILE* file = fopen(filename, "wb");
    if (!file) {
        printf("无法创建模型文件 %s\n", filename);
        return;
    }

    // 只保存预测值表，不保存频次表
    fwrite(table->predictions, sizeof(unsigned short), MAX_STATE_VALUE + 1, file);

    fclose(file);
    printf("模型已保存到 %s\n", filename);
}

void saveModelToBinFile_8bit(StatisticsTable_8bit* table, const char* filename) {
    FILE* file = fopen(filename, "wb");
    if (!file) {
        printf("无法创建模型文件 %s\n", filename);
        return;
    }

    // 只保存预测值表，不保存频次表
    fwrite(table->predictions, sizeof(unsigned char), MAX_STATE_VALUE + 1, file);

    fclose(file);
    printf("模型已保存到 %s\n", filename);
}




//32bit模型的加载
StatisticsTable_32bit* loadModelFromBinFile_32bit(const char* filename) {
    FILE* file = fopen(filename, "rb");
    if (!file) {
        printf("无法打开模型文件 %s\n", filename);
        return NULL;
    }

    // 分配统计表内存
    StatisticsTable_32bit* table = (StatisticsTable_32bit*)malloc(sizeof(StatisticsTable_32bit));
    if (!table) {
        printf("内存分配失败\n");
        fclose(file);
        return NULL;
    }

    // 初始化频次表为0（加载的模型只包含预测值，不包含频次）
    memset(table->frequencies, 0, sizeof(table->frequencies));

    // 读取预测值表
    if (fread(table->predictions, sizeof(unsigned int), MAX_STATE_VALUE + 1, file) != MAX_STATE_VALUE + 1) {
        printf("读取模型数据失败\n");
        free(table);
        fclose(file);
        return NULL;
    }

    fclose(file);
    printf("模型已从 %s 加载\n", filename);

    return table;
}


StatisticsTable_16bit* loadModelFromBinFile_16bit(const char* filename) {
    FILE* file = fopen(filename, "rb");
    if (!file) {
        printf("无法打开模型文件 %s\n", filename);
        return NULL;
    }

    // 分配统计表内存
    StatisticsTable_16bit* table = (StatisticsTable_16bit*)malloc(sizeof(StatisticsTable_16bit));
    if (!table) {
        printf("内存分配失败\n");
        fclose(file);
        return NULL;
    }

    // 初始化频次表为0（加载的模型只包含预测值，不包含频次）
    memset(table->frequencies, 0, sizeof(table->frequencies));

    // 读取预测值表
    if (fread(table->predictions, sizeof(unsigned short), MAX_STATE_VALUE + 1, file) != MAX_STATE_VALUE + 1) {
        printf("读取模型数据失败\n");
        free(table);
        fclose(file);
        return NULL;
    }

    fclose(file);
    printf("模型已从 %s 加载\n", filename);

    return table;
}

StatisticsTable_8bit* loadModelFromBinFile_8bit(const char* filename) {
    FILE* file = fopen(filename, "rb");
    if (!file) {
        printf("无法打开模型文件 %s\n", filename);
        return NULL;
    }

    // 分配统计表内存
    StatisticsTable_8bit* table = (StatisticsTable_8bit*)malloc(sizeof(StatisticsTable_8bit));
    if (!table) {
        printf("内存分配失败\n");
        fclose(file);
        return NULL;
    }

    // 初始化频次表为0（加载的模型只包含预测值，不包含频次）
    memset(table->frequencies, 0, sizeof(table->frequencies));

    // 读取预测值表
    if (fread(table->predictions, sizeof(unsigned char), MAX_STATE_VALUE + 1, file) != MAX_STATE_VALUE + 1) {
        printf("读取模型数据失败\n");
        free(table);
        fclose(file);
        return NULL;
    }

    fclose(file);
    printf("模型已从 %s 加载\n", filename);

    return table;
}



unsigned int predictNextData_32bit(unsigned short* data, int dataCount, StatisticsTable_32bit* table) {
    // 依次尝试各种类型，按优先级排序
    for (int typeIdx = 0; typeIdx < 5; typeIdx++) {
        StateType type = stateTypes[typeIdx];
        int windowSize = type.dataCount;

        // 检查数据量是否足够
        if (dataCount < windowSize) {
            continue;
        }

        // 获取最右边的windowSize个数据作为上下文
        unsigned short* window = &data[dataCount - windowSize];
        unsigned short* windowCopy = (unsigned short*)malloc(sizeof(unsigned short) * windowSize); // 用于类型5的临时修改
        memcpy(windowCopy, window, sizeof(unsigned short) * windowSize);

        // 检查窗口中的数据是否符合类型要求
        bool valid = true;
        for (int i = 0; i < windowSize; i++)
        {
            if (windowCopy[i] > type.maxDataValue)
            {
                if (typeIdx != 4)
                {
                    valid = false;
                    break;
                }
                else
                {
                    windowCopy[i] = type.maxDataValue;
                }
            }

        }

        if (!valid) {
            continue;
        }

        // 编码状态
        unsigned short state = encodeState(windowCopy, windowSize, type.bitsPerData, type.code, type.codeLen);

        // 返回预测值
        return table->predictions[state];
        
        //返回上下文索引
        //return state;
    }
}


unsigned short predictNextData_16bit(unsigned short* data, int dataCount, StatisticsTable_16bit* table) {
    // 依次尝试各种类型，按优先级排序
    for (int typeIdx = 0; typeIdx < 5; typeIdx++) {
        StateType type = stateTypes[typeIdx];
        int windowSize = type.dataCount;

        // 检查数据量是否足够
        if (dataCount < windowSize) {
            continue;
        }

        // 获取最右边的windowSize个数据作为上下文
        unsigned short* window = &data[dataCount - windowSize];
        unsigned short* windowCopy = (unsigned short*)malloc(sizeof(unsigned short) * windowSize); // 用于类型5的临时修改
        memcpy(windowCopy, window, sizeof(unsigned short) * windowSize);

        // 检查窗口中的数据是否符合类型要求
        bool valid = true;
        for (int i = 0; i < windowSize; i++)
        {
            if (windowCopy[i] > type.maxDataValue)
            {
                if (typeIdx != 4)
                {
                    valid = false;
                    break;
                }
                else
                {
                    windowCopy[i] = type.maxDataValue;
                }
            }

        }

        if (!valid) {
            continue;
        }

        // 编码状态
        unsigned short state = encodeState(windowCopy, windowSize, type.bitsPerData, type.code, type.codeLen);

        // 返回预测值
        return table->predictions[state];

        //返回上下文索引
        //return state;
    }
}


unsigned char predictNextData_8bit(unsigned short* data, int dataCount, StatisticsTable_8bit* table) {
    // 依次尝试各种类型，按优先级排序
    for (int typeIdx = 0; typeIdx < 5; typeIdx++) {
        StateType type = stateTypes[typeIdx];
        int windowSize = type.dataCount;

        // 检查数据量是否足够
        if (dataCount < windowSize) {
            continue;
        }

        // 获取最右边的windowSize个数据作为上下文
        unsigned short* window = &data[dataCount - windowSize];
        unsigned short* windowCopy = (unsigned short*)malloc(sizeof(unsigned short) * windowSize); // 用于类型5的临时修改
        memcpy(windowCopy, window, sizeof(unsigned short) * windowSize);

        // 检查窗口中的数据是否符合类型要求
        bool valid = true;
        for (int i = 0; i < windowSize; i++)
        {
            if (windowCopy[i] > type.maxDataValue)
            {
                if (typeIdx != 4)
                {
                    valid = false;
                    break;
                }
                else
                {
                    windowCopy[i] = type.maxDataValue;
                }
            }

        }

        if (!valid) {
            continue;
        }

        // 编码状态
        unsigned short state = encodeState(windowCopy, windowSize, type.bitsPerData, type.code, type.codeLen);

        // 返回预测值
        return table->predictions[state];

        //返回上下文索引
        //return state;
    }
}


