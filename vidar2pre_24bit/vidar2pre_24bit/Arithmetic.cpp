#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <string.h>
#include <winsock2.h>
#pragma comment(lib, "ws2_32.lib")
#include "head.h"

#define CODE_BITS    16
#define TOP_VALUE    ((1U << CODE_BITS) - 1)
#define FIRST_QTR    (TOP_VALUE / 4 + 1)
#define HALF         (2 * FIRST_QTR)
#define THIRD_QTR    (3 * FIRST_QTR)
#define HEADER_SIZE  5  // 每帧前有个数据头。5字节：2字节P0概率 + 3字节比特数

//typedef unsigned char byte;
//static unsigned int low, high;
//static long bits_to_follow = 0;

static void output_bit(int bit, byte* buf, int* pos) {
    int byte_idx = *pos / 8;
    int bit_idx = 7 - (*pos % 8);
    if (bit) buf[byte_idx] |= (1 << bit_idx);
    (*pos)++;
}

static void flush_bits(int bit, byte* buf, int* pos) {
    output_bit(bit, buf, pos);
    while (bits_to_follow > 0) {
        output_bit(!bit, buf, pos);
        bits_to_follow--;
    }
}

static int input_bit(const byte* buf, int* pos) {
    int byte_idx = *pos / 8;
    int bit_idx = 7 - (*pos % 8);
    int bit = (buf[byte_idx] >> bit_idx) & 1;
    (*pos)++;
    return bit;
}

static void reset_encoder() {
    low = 0;
    high = TOP_VALUE;
    bits_to_follow = 0;
}

// 计算一帧数据中0的概率
double calculate_P0(const byte* bit_array, int length) {
    int count_zero = 0;
    for (int i = 0; i < length; i++) {
        if (bit_array[i] == 0) {
            count_zero++;
        }
    }
    // 避免极端概率值（0或1）
    double prob = (double)count_zero / length;
    if (prob < 0.001) prob = 0.001;
    if (prob > 0.999) prob = 0.999;
    return prob;
}

// 将P0概率转换为整数（保留4位小数）
uint16_t probability_to_int(double P0) {
    return (uint16_t)(P0 * 10000.0 + 0.5); // 四舍五入
}

// 将整数转换回P0概率
double int_to_probability(uint16_t p_int) {
    return (double)p_int / 10000.0;
}

// 截断P0概率值到4位小数
double truncate_probability(double P0) {
    // 先转成整数（保留4位小数）
    uint16_t p_int = probability_to_int(P0);
    // 再转回浮点数，确保和解码时使用的完全一致
    return int_to_probability(p_int);
}

int arithmetic_encode_binary(const byte* input, int length, double P0, byte* out_buf, int* bit_pos) {
    reset_encoder();
    *bit_pos = 0;  // 确保从0开始

    for (int i = 0; i < length; i++) {
        unsigned int range = high - low + 1;
        unsigned int split = low + (unsigned int)(range * P0);
        if (input[i] == 0) {
            high = split - 1;
        }
        else {
            low = split;
        }
        for (;;) {
            if (high < HALF) {
                flush_bits(0, out_buf, bit_pos);
            }
            else if (low >= HALF) {
                flush_bits(1, out_buf, bit_pos);
                low -= HALF;
                high -= HALF;
            }
            else if (low >= FIRST_QTR && high < THIRD_QTR) {
                bits_to_follow++;
                low -= FIRST_QTR;
                high -= FIRST_QTR;
            }
            else break;
            low <<= 1;
            high = (high << 1) | 1;
        }
    }
    bits_to_follow++;
    if (low < FIRST_QTR) flush_bits(0, out_buf, bit_pos);
    else flush_bits(1, out_buf, bit_pos);
    return *bit_pos;
}

// 写入5字节头部（2字节P0概率 + 3字节比特数）
void write_5byte_header(byte* buf, uint16_t p0_int, uint32_t bit_count)
{
    // 前2个字节存储P0概率（保留4位小数的整数表示）
    buf[0] = (p0_int >> 8) & 0xFF;
    buf[1] = p0_int & 0xFF;

    // 后3个字节存储比特数
    buf[2] = (bit_count >> 16) & 0xFF;
    buf[3] = (bit_count >> 8) & 0xFF;
    buf[4] = bit_count & 0xFF;
}

// 读取5字节头部
void read_5byte_header(const byte* buf, uint16_t* p0_int, uint32_t* bit_count)
{
    // 读取P0概率
    *p0_int = ((uint16_t)buf[0] << 8) | buf[1];

    // 读取比特数
    *bit_count = ((uint32_t)buf[2] << 16) | ((uint32_t)buf[3] << 8) | buf[4];
}

//编码引擎
int Arithmetic_Engine_encode(char* ifn, char* ofn, int w, int h, int fnum)
{
    FILE* fp1 = fopen(ifn, "rb");
    FILE* fp2 = fopen(ofn, "wb");
    if (!fp1 || !fp2) {
        printf("文件打开失败\n");
        if (fp1) fclose(fp1);
        if (fp2) fclose(fp2);
        return 1;
    }

    int frame_bits = w * h;
    int frame_bytes = (frame_bits + 7) / 8;

    byte* frame_buf = (byte*)malloc(frame_bytes);
    byte* bit_array = (byte*)malloc(frame_bits);
    // 增加缓冲区大小，确保有足够空间
    byte* encoded = (byte*)malloc(frame_bits * 2 + HEADER_SIZE);

    if (!frame_buf || !bit_array || !encoded) {
        printf("内存分配失败\n");
        if (frame_buf) free(frame_buf);
        if (bit_array) free(bit_array);
        if (encoded) free(encoded);
        fclose(fp1);
        fclose(fp2);
        return 2;
    }

    for (int f = 0; f < fnum; f++) {
        // 读取一帧数据
        size_t bytes_read = fread(frame_buf, 1, frame_bytes, fp1);
        if (bytes_read != frame_bytes) {
            // 处理文件读取不完整的情况
            if (feof(fp1)) {
                printf("文件结束，共读取了%d帧\n", f);
                break;
            }
            else {
                printf("读取第%d帧数据失败\n", f + 1);
                break;
            }
        }

        // 将字节数据转换为位数组
        for (int i = 0; i < frame_bits; i++) {
            int byte_idx = i / 8, bit_idx = 7 - (i % 8);
            bit_array[i] = (frame_buf[byte_idx] >> bit_idx) & 1;
        }

        // 计算当前帧中0的概率P0并截断到4位小数
        double raw_P0 = calculate_P0(bit_array, frame_bits);
        double P0 = truncate_probability(raw_P0); // 确保与解码时使用相同的精度
        uint16_t p0_int = probability_to_int(P0);

        // 清空编码缓冲区
        memset(encoded, 0, frame_bits * 2 + HEADER_SIZE);

        // 使用截断后的P0进行编码
        int bit_pos = 0;
        int total_bits = arithmetic_encode_binary(bit_array, frame_bits, P0, encoded + HEADER_SIZE, &bit_pos);

        // 写入头部信息（P0概率和比特数）
        write_5byte_header(encoded, p0_int, total_bits);

        // 计算需要写入的总字节数（向上取整到字节边界）
        int bytes_to_write = HEADER_SIZE + (total_bits + 7) / 8;

        // 写入文件
        size_t bytes_written = fwrite(encoded, 1, bytes_to_write, fp2);
        if (bytes_written != bytes_to_write) {
            printf("写入第%d帧数据失败，应写入%d字节，实际写入%zu字节\n",
                f + 1, bytes_to_write, bytes_written);
            break;
        }

        //printf("帧 %d: P0 = %.4f (%d), 编码后比特数 = %d, 字节数 = %d\n",
        // f + 1, P0, p0_int, total_bits, bytes_to_write);
    }
    printf("文件写入成功！%s\n", ofn);

    free(frame_buf);
    free(bit_array);
    free(encoded);
    fclose(fp1);
    fclose(fp2);
    return 0;
}

//解码部分
static void reset_decoder() {
    low = 0;
    high = TOP_VALUE;
}

int arithmetic_decode_binary(const byte* in_buf, int input_size, byte* output, int output_length, double P0) {
    reset_decoder();
    unsigned int value = 0;
    int bit_pos = 0;

    // 初始化value，读取CODE_BITS位
    for (int i = 0; i < CODE_BITS; i++) {
        value = (value << 1) | input_bit(in_buf, &bit_pos);
    }

    for (int i = 0; i < output_length; i++) {
        unsigned int range = high - low + 1;
        unsigned int split = low + (unsigned int)(range * P0);

        if (value < split) {
            output[i] = 0;
            high = split - 1;
        }
        else {
            output[i] = 1;
            low = split;
        }

        for (;;) {
            if (high < HALF) {
                // 不需要额外处理
            }
            else if (low >= HALF) {
                value -= HALF;
                low -= HALF;
                high -= HALF;
            }
            else if (low >= FIRST_QTR && high < THIRD_QTR) {
                value -= FIRST_QTR;
                low -= FIRST_QTR;
                high -= FIRST_QTR;
            }
            else break;

            low <<= 1;
            high = (high << 1) | 1;

            // 检查是否还有足够的比特可读
            if (bit_pos < input_size * 8) {
                value = (value << 1) | input_bit(in_buf, &bit_pos);
            }
            else {
                value = (value << 1); // 如果没有更多比特，填充0
            }
        }
    }
    return 0;
}

//解码引擎
int Arithmetic_Engine_decode(char* ifn, char* ofn, int w, int h, int fnum) {
    FILE* fp1 = fopen(ifn, "rb");
    FILE* fp2 = fopen(ofn, "wb");
    if (!fp1 || !fp2) {
        printf("文件打开失败\n");
        if (fp1) fclose(fp1);
        if (fp2) fclose(fp2);
        return 1;
    }

    int frame_bits = w * h;
    int frame_bytes = (frame_bits + 7) / 8;

    // 分配内存
    byte* header_buf = (byte*)malloc(HEADER_SIZE);
    byte* in_buf = (byte*)malloc(1024 * 1024);  // 假设最大编码一帧不会超过1MB
    byte* out_bits = (byte*)malloc(frame_bits);
    byte* frame_out = (byte*)malloc(frame_bytes);

    if (!header_buf || !in_buf || !out_bits || !frame_out) {
        printf("内存分配失败\n");
        if (header_buf) free(header_buf);
        if (in_buf) free(in_buf);
        if (out_bits) free(out_bits);
        if (frame_out) free(frame_out);
        fclose(fp1);
        fclose(fp2);
        return 2;
    }

    int frame_count = 0;

    while (frame_count < fnum) {
        // 读取头部信息
        size_t header_read = fread(header_buf, 1, HEADER_SIZE, fp1);
        if (header_read != HEADER_SIZE) {
            if (feof(fp1)) {
                printf("文件结束，共解码了%d帧\n", frame_count);
                break;
            }
            else {
                printf("读取第%d帧头部失败，只读取了%zu字节\n", frame_count + 1, header_read);
                break;
            }
        }

        // 解析头部
        uint16_t p0_int;
        uint32_t bit_len;
        read_5byte_header(header_buf, &p0_int, &bit_len);

        // 转换回P0概率 - 使用与编码时完全相同的转换方法
        double P0 = int_to_probability(p0_int);

        // 计算需要读取的字节数（向上取整到字节边界）
        int byte_len = (bit_len + 7) / 8;

        // 安全检查
        if (byte_len > 1024 * 1024 - 1) {
            printf("错误：第%d帧数据比特数过大: %d\n", frame_count + 1, bit_len);
            break;
        }

        // 读取比特流数据
        memset(in_buf, 0, byte_len + 1); // 确保缓冲区末尾有个0字节
        size_t bytes_read = fread(in_buf, 1, byte_len, fp1);
        if (bytes_read != byte_len) {
            printf("读取第%d帧数据失败，需要%d字节，实际读取%zu字节\n",
                frame_count + 1, byte_len, bytes_read);
            break;
        }

        // 解码当前帧
        memset(out_bits, 0, frame_bits); // 确保输出缓冲区清零
        arithmetic_decode_binary(in_buf, byte_len, out_bits, frame_bits, P0);

        // 将位数组转换回字节数据
        memset(frame_out, 0, frame_bytes);
        for (int i = 0; i < frame_bits; i++) {
            int byte_idx = i / 8, bit_idx = 7 - (i % 8);
            if (out_bits[i]) {
                frame_out[byte_idx] |= (1 << bit_idx);
            }
        }

        // 写入解码后的数据
        size_t bytes_written = fwrite(frame_out, 1, frame_bytes, fp2);
        if (bytes_written != frame_bytes) {
            printf("写入第%d帧解码数据失败，应写入%d字节，实际写入%zu字节\n",
                frame_count + 1, frame_bytes, bytes_written);
            break;
        }

        frame_count++;
        /*printf("解码帧 %d: P0 = %.4f (%d), 比特数 = %d, 字节数读取 = %d\n",
            frame_count, P0, p0_int, bit_len, byte_len);*/
    }

    printf("文件写入成功！%s，共解码%d帧\n", ofn, frame_count);

    // 释放内存
    free(header_buf);
    free(in_buf);
    free(out_bits);
    free(frame_out);
    fclose(fp1);
    fclose(fp2);
    return 0;
}


//int main(int argc, char* argv[])
//{

    //// 编码
    //Arithmetic_Engine_encode("C:\\Users\\FJY\\Desktop\\脉冲流数据\\BadmintonHitNet4.dat",
    //    "C:\\Users\\FJY\\Desktop\\BadmintonHitNet4.cdat",
    //    400, 250, 1200);

    //// 解码
    //Arithmetic_Engine_decode("C:\\Users\\FJY\\Desktop\\BadmintonHitNet4.cdat",
    //    "C:\\Users\\FJY\\Desktop\\BadmintonHitNet4(解码).dat",
    //    400, 250, 1200);

    //// 验证解码结果
    //if (compareFiles("C:\\Users\\FJY\\Desktop\\脉冲流数据\\BadmintonHitNet4.dat", 
    //    "C:\\Users\\FJY\\Desktop\\BadmintonHitNet4(解码).dat") == 0) {
    //    printf("文件完全相同!!!!!!\n");
    //} else {
    //    printf("文件不同\n");
    //}


    // // 编码
    //Arithmetic_Engine_encode("C:\\Users\\FJY\\Desktop\\按比特保存\\BadmintonHitNet4.preb",
    //    "C:\\Users\\FJY\\Desktop\\BadmintonHitNet4.cpreb",
    //    400, 250, 1200);

    //// 解码
    //Arithmetic_Engine_decode("C:\\Users\\FJY\\Desktop\\BadmintonHitNet4.cpreb",
    //    "C:\\Users\\FJY\\Desktop\\BadmintonHitNet4(解码).preb",
    //    400, 250, 1200);

    //// 验证解码结果
    //if (compareFiles("C:\\Users\\FJY\\Desktop\\按比特保存\\BadmintonHitNet4.preb",
    //    "C:\\Users\\FJY\\Desktop\\BadmintonHitNet4(解码).preb") == 0) {
    //    printf("文件完全相同!!!!!!\n");
    //}
    //else {
    //    printf("文件不同\n");
    //}

    /*if (argc < 6)
    {
        printf("\nNeed more arguments:");
        return 0;
    }*/
    //Arithmetic_Engine_encode(argv[1], argv[2], atoi(argv[3]), atoi(argv[4]), atoi(argv[5]));

    // 解码
    /*if (argc < 6)
    {
        printf("\nNeed more arguments:");
        return 0;
    }*/
    //Arithmetic_Engine_decode(argv[1], argv[2], atoi(argv[3]), atoi(argv[4]), atoi(argv[5]));


    /*if (compareFiles("C:\\Users\\FJY\\Desktop\\按比特保存\\BadmintonHitNet4.preb",
        "C:\\Users\\FJY\\Desktop\\算数解码数据\\BadmintonHitNet4.preb") == 0) {
        printf("文件完全相同!!!!!!\n");
    }
    else {
        printf("文件不同\n");
    }
    if (compareFiles("C:\\Users\\FJY\\Desktop\\按比特保存\\Balloon.preb",
        "C:\\Users\\FJY\\Desktop\\算数解码数据\\Balloon.preb") == 0) {
        printf("文件完全相同!!!!!!\n");
    }
    else {
        printf("文件不同\n");
    }if (compareFiles("C:\\Users\\FJY\\Desktop\\按比特保存\\Bananas1.preb",
        "C:\\Users\\FJY\\Desktop\\算数解码数据\\Bananas1.preb") == 0) {
        printf("文件完全相同!!!!!!\n");
    }
    else {
        printf("文件不同\n");
    }if (compareFiles("C:\\Users\\FJY\\Desktop\\按比特保存\\Basketball2.preb",
        "C:\\Users\\FJY\\Desktop\\算数解码数据\\Basketball2.preb") == 0) {
        printf("文件完全相同!!!!!!\n");
    }
    else {
        printf("文件不同\n");
    }if (compareFiles("C:\\Users\\FJY\\Desktop\\按比特保存\\Clock2.preb",
        "C:\\Users\\FJY\\Desktop\\算数解码数据\\Clock2.preb") == 0) {
        printf("文件完全相同!!!!!!\n");
    }
    else {
        printf("文件不同\n");
    }if (compareFiles("C:\\Users\\FJY\\Desktop\\按比特保存\\ClockCup.preb",
        "C:\\Users\\FJY\\Desktop\\算数解码数据\\ClockCup.preb") == 0) {
        printf("文件完全相同!!!!!!\n");
    }
    else {
        printf("文件不同\n");
    }if (compareFiles("C:\\Users\\FJY\\Desktop\\按比特保存\\FlyingPoker3.preb",
        "C:\\Users\\FJY\\Desktop\\算数解码数据\\FlyingPoker3.preb") == 0) {
        printf("文件完全相同!!!!!!\n");
    }
    else {
        printf("文件不同\n");
    }if (compareFiles("C:\\Users\\FJY\\Desktop\\按比特保存\\FlyingPokerPingpong.preb",
        "C:\\Users\\FJY\\Desktop\\算数解码数据\\FlyingPokerPingpong.preb") == 0) {
        printf("文件完全相同!!!!!!\n");
    }
    else {
        printf("文件不同\n");
    }if (compareFiles("C:\\Users\\FJY\\Desktop\\按比特保存\\FlyingRotation.preb",
        "C:\\Users\\FJY\\Desktop\\算数解码数据\\FlyingRotation.preb") == 0) {
        printf("文件完全相同!!!!!!\n");
    }
    else {
        printf("文件不同\n");
    }if (compareFiles("C:\\Users\\FJY\\Desktop\\按比特保存\\Football1.preb",
        "C:\\Users\\FJY\\Desktop\\算数解码数据\\Football1.preb") == 0) {
        printf("文件完全相同!!!!!!\n");
    }
    else {
        printf("文件不同\n");
    }if (compareFiles("C:\\Users\\FJY\\Desktop\\按比特保存\\Fruits1.preb",
        "C:\\Users\\FJY\\Desktop\\算数解码数据\\Fruits1.preb") == 0) {
        printf("文件完全相同!!!!!!\n");
    }
    else {
        printf("文件不同\n");
    }if (compareFiles("C:\\Users\\FJY\\Desktop\\按比特保存\\HandMoving.preb",
        "C:\\Users\\FJY\\Desktop\\算数解码数据\\HandMoving.preb") == 0) {
        printf("文件完全相同!!!!!!\n");
    }
    else {
        printf("文件不同\n");
    }if (compareFiles("C:\\Users\\FJY\\Desktop\\按比特保存\\HighSpeedRail.preb",
        "C:\\Users\\FJY\\Desktop\\算数解码数据\\HighSpeedRail.preb") == 0) {
        printf("文件完全相同!!!!!!\n");
    }
    else {
        printf("文件不同\n");
    }if (compareFiles("C:\\Users\\FJY\\Desktop\\按比特保存\\Keyboard2.preb",
        "C:\\Users\\FJY\\Desktop\\算数解码数据\\Keyboard2.preb") == 0) {
        printf("文件完全相同!!!!!!\n");
    }
    else {
        printf("文件不同\n");
    }if (compareFiles("C:\\Users\\FJY\\Desktop\\按比特保存\\Mouse1.preb",
        "C:\\Users\\FJY\\Desktop\\算数解码数据\\Mouse1.preb") == 0) {
        printf("文件完全相同!!!!!!\n");
    }
    else {
        printf("文件不同\n");
    }if (compareFiles("C:\\Users\\FJY\\Desktop\\按比特保存\\Numbers_on_car.preb",
        "C:\\Users\\FJY\\Desktop\\算数解码数据\\Numbers_on_car.preb") == 0) {
        printf("文件完全相同!!!!!!\n");
    }
    else {
        printf("文件不同\n");
    }if (compareFiles("C:\\Users\\FJY\\Desktop\\按比特保存\\Opera.preb",
        "C:\\Users\\FJY\\Desktop\\算数解码数据\\Opera.preb") == 0) {
        printf("文件完全相同!!!!!!\n");
    }
    else {
        printf("文件不同\n");
    }if (compareFiles("C:\\Users\\FJY\\Desktop\\按比特保存\\PingpongServe.preb",
        "C:\\Users\\FJY\\Desktop\\算数解码数据\\PingpongServe.preb") == 0) {
        printf("文件完全相同!!!!!!\n");
    }
    else {
        printf("文件不同\n");
    }if (compareFiles("C:\\Users\\FJY\\Desktop\\按比特保存\\PKURotation.preb",
        "C:\\Users\\FJY\\Desktop\\算数解码数据\\PKURotation.preb") == 0) {
        printf("文件完全相同!!!!!!\n");
    }
    else {
        printf("文件不同\n");
    }if (compareFiles("C:\\Users\\FJY\\Desktop\\按比特保存\\Tennisball2.preb",
        "C:\\Users\\FJY\\Desktop\\算数解码数据\\Tennisball2.preb") == 0) {
        printf("文件完全相同!!!!!!\n");
    }
    else {
        printf("文件不同\n");
    }*/



    //    return 0;
    //}