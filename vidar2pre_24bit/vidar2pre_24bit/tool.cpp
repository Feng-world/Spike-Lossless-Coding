#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <math.h>
#include <string.h>
#include <cstdio>
#include <stdbool.h>
#include <inttypes.h>
#include <limits.h>


//=========无符号的0阶指数哥伦布码==================================
// 将val编码为无符号0阶指数哥伦布码,码字放在buf中,
// 返回码长（比特数）
int encode_expglomb0_unsigned(unsigned int val, unsigned int* buf)
{
    *buf = val + 1; // 编码规则：val -> val + 1
    int len = 0;
    unsigned int code = *buf;
    while (code > 0)
    {
        len++;
        code = code >> 1; // 统计码字的总长度
    }
    return len * 2 - 1; // 返回码长（比特数）
}

//===============================================================
// 将val编码为无符号0阶指数哥伦布码,写入码流缓冲区buf的pos位置
// 返回码流中的比特数,也是下一个比特的索引
int write_expglomb0_unsigned(unsigned int val, unsigned char* buf, int pos)
{
    int len = 0;
    unsigned int t = 0;
    len = encode_expglomb0_unsigned(val, &t);
    int bytepos = pos / 8, offset = pos % 8;

    if (offset == 0) // 若当前pos在字节边界
    {
        int bn = len / 8; // 完整字节数
        for (int i = 0; i < bn; i++)
        {
            buf[bytepos + i] = (t << (32 - len + 8 * i)) >> 24;
        }
        buf[bytepos + bn] = (t << (32 - (len % 8))) >> 24; // 剩余位
    }
    else // 若当前pos不在字节边界
    {
        int bn = (len + offset) / 8; // 完整字节数
        t = (((unsigned int)buf[bytepos]) << 24) + (t << (32 - len - offset));
        for (int i = 0; i < bn; i++)
        {
            buf[bytepos + i] = (t << (i * 8)) >> 24;
        }
        buf[bytepos + bn] = (t << (bn * 8)) >> 24; // 剩余位
    }
    return pos + len; // 更新位置
}

//===============================================================
// 返回解码得到的值,并将码流指针pos指向下一个待解码的bit的位置（索引）
unsigned int decode_expglomb0_unsigned(unsigned char* buf, int& pos)
{
    int bytepos = pos / 8;
    int offset = pos % 8;
    unsigned int t = 0;

    // 读取最多4个字节
    for (int i = 0; i < 4; i++)
    {
        t += ((unsigned int)buf[bytepos + i]) << 8 * (3 - i);
    }
    t = t << offset; // 对齐码字
    int k = 0;


    while ((t & (1 << (31 - k))) == 0)
    {
        k++;
    }

    // 提取有效码字
    t = t >> (32 - (k + k + 1));
    pos += k * 2 + 1;
    return t - 1;
}



// 比较两个文件是否相同
int compareFiles(const char* file1, const char* file2) {
    FILE* f1, * f2;
    int ch1, ch2;

    // 打开文件1
    f1 = fopen(file1, "rb");
    if (f1 == NULL) {
        perror("无法打开文件1");
        return -1;
    }

    // 打开文件2
    f2 = fopen(file2, "rb");
    if (f2 == NULL) {
        perror("无法打开文件2");
        fclose(f1);
        return -1;
    }
    unsigned long Byte_num = 0;
    // 逐字节读取并比较两个文件
    while ((ch1 = fgetc(f1)) != EOF && (ch2 = fgetc(f2)) != EOF) {
        Byte_num++;
        if (ch1 != ch2) {
            printf("文件数据不同！Byte_num=%d\n", Byte_num);
            fclose(f1);
            fclose(f2);
            return -1;  // 文件不同
        }
    }

    // 检查文件长度是否相同
    if (fgetc(f1) != EOF || fgetc(f2) != EOF) {
        printf("文件长度不同！\n");
        fclose(f1);
        fclose(f2);
        return -1;  // 文件长度不同
    }

    // 关闭文件
    fclose(f1);
    fclose(f2);

    return 0;  // 文件相同
}

//根据16位状态索引，返回窗口中的最右边的数据。
unsigned short decodeRightmostData(unsigned short state) {
    // 确定窗口类型和参数
    int windowSize, bitsPerData, codeLen;

    // 按照标识码匹配顺序检查
    if ((state & 0x8000) != 0) {  // 最高位是1
        // 类型4：标识码=1, 长度=1, 窗口大小=3, 每个数据5位
        windowSize = 3;
        bitsPerData = 5;
        codeLen = 1;
    }
    else if ((state & 0xC000) == 0x4000) {  // 最高2位是01
        // 类型2：标识码=01, 长度=2, 窗口大小=7, 每个数据2位
        windowSize = 7;
        bitsPerData = 2;
        codeLen = 2;
    }
    else if ((state & 0xE000) == 0x2000) {  // 最高3位是001
        // 类型1：标识码=001, 长度=3, 窗口大小=13, 每个数据1位
        windowSize = 13;
        bitsPerData = 1;
        codeLen = 3;
    }
    else if ((state & 0xF000) == 0x1000) {  // 最高4位是0001
        // 类型3：标识码=0001, 长度=4, 窗口大小=4, 每个数据3位
        windowSize = 4;
        bitsPerData = 3;
        codeLen = 4;
    }
    else if ((state & 0xF000) == 0x0000) {  // 最高4位是0000
        // 类型5：标识码=0000, 长度=4, 窗口大小=2, 每个数据6位
        windowSize = 2;
        bitsPerData = 6;
        codeLen = 4;
    }
    else {
        // 无法匹配任何标识码，报错
        // 这里可以返回错误值或抛出异常
        printf("有误！\n");
        return 0xFFFF;  // 或者其他错误标识
    }

    // 计算最右边数据的位置
    // 数据部分从第(16-codeLen)位开始，最右边的数据在最低的bitsPerData位
    int dataBitStart = 16 - codeLen - windowSize * bitsPerData;

    // 提取最右边的数据（最低的bitsPerData位）
    unsigned short mask = (1 << bitsPerData) - 1;  // 创建掩码
    unsigned short rightmostData = (state >> dataBitStart) & mask;

    return rightmostData;
}


/*
  根据16位状态索引，解码窗口中的所有数据。
     输入的16位状态值。
     输出数组，用于存储解码后的数据。
     成功返回窗口大小，失败返回-1。
 */
int decodeAllData(unsigned short state, unsigned short* output) {
    int windowSize, bitsPerData, codeLen;

    // 确定窗口类型和参数（与原函数一致）
    if ((state & 0x8000) != 0) {
        windowSize = 3;
        bitsPerData = 5;
        codeLen = 1;
    }
    else if ((state & 0xC000) == 0x4000) {
        windowSize = 7;
        bitsPerData = 2;
        codeLen = 2;
    }
    else if ((state & 0xE000) == 0x2000) {
        windowSize = 13;
        bitsPerData = 1;
        codeLen = 3;
    }
    else if ((state & 0xF000) == 0x1000) {
        windowSize = 4;
        bitsPerData = 3;
        codeLen = 4;
    }
    else if ((state & 0xF000) == 0x0000) {
        windowSize = 2;
        bitsPerData = 6;
        codeLen = 4;
    }
    else {
        printf("错误：无效的状态值！\n");
        return -1;  // 错误码
    }

    // 计算数据部分的起始位（跳过标识码）
    int dataBitStart = 16 - codeLen - windowSize * bitsPerData;
    if (dataBitStart < 0) {
        printf("错误：状态值不匹配窗口类型！\n");
        return -1;
    }

    // 提取所有数据
    unsigned short mask = (1 << bitsPerData) - 1;
    for (int i = 0; i < windowSize; i++) {
        // 从高位到低位依次提取数据
        int bitOffset = dataBitStart + i * bitsPerData;
        output[i] = (state >> bitOffset) & mask;
    }

    return windowSize;  // 返回实际解码的数据数量
}

//int main()
//{
//	unsigned short arr[13] = {0};
//	int windowsize=decodeAllData(32768, arr);
//	printf("windowsize=%d\n", windowsize);
//	for (int i = 0; i < windowsize; i++)
//	{
//		printf("%d ", arr[i]);
//	}
//	return 0;
//}


//根据16位状态索引，解码窗口中的所有数据。并将数据写入txt文件中
int decodeAndWriteToFile(unsigned short state, const char* outputFile) {
    // 打开文件（追加模式）
    FILE* file = fopen(outputFile, "a");
    if (!file) {
        printf("错误：无法打开文件 %s！\n", outputFile);
        return 0;
    }

    // 解码状态
    unsigned short data[13];  // 足够大的缓冲区
    int windowSize, bitsPerData, codeLen;

    // 确定窗口类型和参数
    if ((state & 0x8000) != 0) {
        windowSize = 3; bitsPerData = 5; codeLen = 1;
    }
    else if ((state & 0xC000) == 0x4000) {
        windowSize = 7; bitsPerData = 2; codeLen = 2;
    }
    else if ((state & 0xE000) == 0x2000) {
        windowSize = 13; bitsPerData = 1; codeLen = 3;
    }
    else if ((state & 0xF000) == 0x1000) {
        windowSize = 4; bitsPerData = 3; codeLen = 4;
    }
    else if ((state & 0xF000) == 0x0000) {
        windowSize = 2; bitsPerData = 6; codeLen = 4;
    }
    else {
        printf("错误：无效的状态值 0x%04X！\n", state);
        fclose(file);
        return 0;
    }

    // 提取数据
    int dataBitStart = 16 - codeLen - windowSize * bitsPerData;
    if (dataBitStart < 0) {
        printf("错误：状态值 0x%04X 不匹配窗口类型！\n", state);
        fclose(file);
        return 0;
    }

    unsigned short mask = (1 << bitsPerData) - 1;
    for (int i = 0; i < windowSize; i++) {
        int bitOffset = dataBitStart + i * bitsPerData;
        data[i] = (state >> bitOffset) & mask;
    }

    // 写入文件（逗号分隔）
    for (int i = 0; i < windowSize; i++) {
        fprintf(file, "%hu", data[i]);
        if (i < windowSize - 1) {
            fprintf(file, ",");  // 数据间加逗号
        }
    }
    fprintf(file, "\n");  // 换行

    fclose(file);
    return 1;
}

//用于统计.mis文件中每个像素的最大微串长度
//最后将每个像素的最大微串长度写入一个txt的文件中
void misel_Vnums(const char* ifn, int w, int h, int fnum)
{
    FILE* fp;
    fp = fopen(ifn, "rb");
    if (fp == NULL)
    {
        printf("文件打开失败！%s\n", ifn);
        return;
    }
    else
    {
        printf("文件打开成功！%s\n", ifn);
    }

    unsigned short* buf_mis = (unsigned short*)malloc(sizeof(unsigned short) * w * h * fnum);// 输出数据缓存区

    // 从文件读取编码后的数据
    fseek(fp, 0, SEEK_END);
    long filesize = ftell(fp);
    rewind(fp);

    // 确保文件大小是2的倍数
    if (filesize % 2 != 0) {
        printf("文件大小不是2字节的整数倍!\n");
        free(buf_mis);
        fclose(fp);
        return;
    }

    // 以2字节为单位读取
    size_t elements = filesize / 2;
    printf("一共有%d个微串\n", elements);
    if (fread(buf_mis, 2, elements, fp) != elements) {
        printf("文件读取错误!\n");
        free(buf_mis);
        fclose(fp);
        return;
    }

    unsigned short* p_buf_mis = buf_mis;
    int pix_count = 0;//记录当前到达哪个像素了
    int fnum_count = 0;//记录当前像素数据到达哪一帧了
    int pix_num = w * h;
    //缓存每个像素的最大微串长度。最小为0
    unsigned short* pix_Vnums = (unsigned short*)malloc(sizeof(unsigned short) * pix_num);
    for (int i = 0; i < pix_num; i++)
    {
        pix_Vnums[i] = 0;//初始化为0
    }
    /*FILE* file = fopen("C:\\Users\\FJY\\Desktop\\每个像素的最大微串数据.txt", "w");
    if (file == NULL)
    {
        printf("文件打开失败！\n");
        fclose(file);
    }*/

    unsigned short Max = 0;
    for (int i = 0; i < elements; i++)
    {
        //fprintf(file,"%d ", *p_buf_mis);

        if (*p_buf_mis > Max)
            Max = *p_buf_mis;
        fnum_count += (*p_buf_mis) + 1;
        p_buf_mis++;
        if (fnum_count == fnum || fnum_count == fnum + 1)
        {
            pix_Vnums[pix_count] = Max;
            pix_count++;
            fnum_count = 0;
            Max = 0;
        }
    }
    if (pix_count == w * h)
    {
        printf("pix_count=%d\n", pix_count);
        printf("数据没问题！！！！！！！！！！！！！！\n\n");
    }
    else
    {
        printf("pix_count=%d\n", pix_count);
        printf("数据有问题！");
    }
    //fclose(file);

    //打印每个像素的最大微串长度
    //int t = 0;
    //for (int i = 0; i < pix_num; i++)
    //{
    //    //if(pix_Vnums[i])
    //    fprintf(file, "%d  ", pix_Vnums[i]);
    //    if ((i + 1) % w == 0)
    //    {
    //        fprintf(file, "\n");
    //        fprintf(file, "**************%d*******************",t++);
    //        fprintf(file, "\n");
    //    }
    //}

    //输出最大微串长度数据
    int MMMax = 0;
    for (int i = 0; i < pix_num; i++)
    {
        if (pix_Vnums[i] > MMMax)
            MMMax = pix_Vnums[i];
    }
    printf("最大微串长度为：%d\n", MMMax);
}



//pre文件中，每个像素数据占1个字节，该函数将每个数据转换成1个bit
// 返回0表示成功，非0表示失败
int preByte2prebit(char* ifn, char* ofn, int w, int h, int fnum)
{
    FILE* fp1 = NULL, * fp2 = NULL;
    unsigned char* buf_pre = NULL;
    unsigned char* buf = NULL;
    int ret = -1; // 默认失败

    // 打开输入文件
    fp1 = fopen(ifn, "rb");
    if (fp1 == NULL) {
        printf("文件打开失败！%s\n", ifn);
        return -1;
    }

    // 打开输出文件
    fp2 = fopen(ofn, "wb");
    if (fp2 == NULL) {
        printf("文件打开失败！%s\n", ofn);
        fclose(fp1);
        return -1;
    }

    unsigned int pix_size = w * h * fnum;
    unsigned int buf_size = (pix_size + 7) / 8; // 计算需要的字节数

    // 分配内存
    buf_pre = (unsigned char*)malloc(pix_size);
    buf = (unsigned char*)malloc(buf_size);

    if (buf_pre == NULL || buf == NULL) {
        printf("内存分配失败！\n");
        goto cleanup;
    }

    // 初始化输出缓冲区为0
    memset(buf, 0, buf_size);

    // 读取输入文件
    if (fread(buf_pre, sizeof(unsigned char), pix_size, fp1) != pix_size) {
        printf("文件读取失败！\n");
        goto cleanup;
    }

    // 执行字节到位转换
    for (unsigned int i = 0; i < pix_size; i++) {
        if (buf_pre[i] != 0) { // 非零值转为1
            int byte_pos = i / 8;
            int bit_pos = 7 - (i % 8); // MSB first
            buf[byte_pos] |= (1 << bit_pos);
        }
    }

    // 写入输出文件
    if (fwrite(buf, sizeof(unsigned char), buf_size, fp2) != buf_size) {
        printf("写入文件失败！%s\n", ofn);
        goto cleanup;
    }

    printf("转换成功！输入：%s，输出：%s\n", ifn, ofn);
    ret = 0; // 成功

cleanup:
    // 释放资源
    if (buf_pre) free(buf_pre);
    if (buf) free(buf);
    if (fp1) fclose(fp1);
    if (fp2) fclose(fp2);

    return ret;
}