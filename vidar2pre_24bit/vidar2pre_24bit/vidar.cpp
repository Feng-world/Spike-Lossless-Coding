#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <math.h>

#include "head.h"

//截取一个小分辨率的vidar
//input_filename,w1,h1,fnum1:输入文件名，宽，高，帧数
//output_filename,x0,y0,w2,h2,fnum2:输出文件名，左上角坐标，截取的宽，高，帧数
//坐标原点为像素的左上角。x轴​​：向右递增（列索引），y轴​​：向下递增（行索引）
//从第0帧开始截取.0 <= x0 < w1 , 0 <= y0 < h1;
void cut_vidar(char* input_filename, char* output_filename, int w1, int h1, int fnum1, int x0, int y0, int w2, int h2, int fnum2)
{
    // 参数检查
    if (x0 < 0 || x0 >= w1 || y0 < 0 || y0 >= h1 ||
        w2 <= 0 || h2 <= 0 || fnum2 <= 0 ||
        x0 + w2 > w1 || y0 + h2 > h1 || fnum2 > fnum1) {
        fprintf(stderr, "Error: Invalid parameters.\n");
        return;
    }

    FILE* input_file = fopen(input_filename, "rb");
    if (!input_file) {
        perror("Error: Failed to open input file");
        return;
    }

    FILE* output_file = fopen(output_filename, "wb");
    if (!output_file) {
        perror("Error: Failed to open output file");
        fclose(input_file);
        return;
    }

    // 计算输入/输出的每行字节数
    int input_row_bytes = (w1 + 7) / 8;
    int output_total_bits = w2 * h2 * fnum2;  // 总比特数
    int output_total_bytes = (output_total_bits + 7) / 8;

    // 分配内存：存储所有输出比特（按比特连续存储）
    unsigned char* output_buffer = (unsigned char*)calloc(output_total_bytes, 1);
    if (!output_buffer) {
        fprintf(stderr, "Error: Memory allocation failed.\n");
        return;
    }

    // 初始化比特写入位置
    int output_bit_pos = 0;  // 当前写入的比特位置（0~7）
    int output_byte_pos = 0; // 当前写入的字节位置

    for (int frame = 0; frame < fnum2; frame++) {
        // 读取输入帧
        unsigned char* input_frame = (unsigned char*)malloc(input_row_bytes * h1);
        if (!input_frame) {
            fprintf(stderr, "Error: Memory allocation failed.\n");
            break;
        }
        if (fread(input_frame, 1, input_row_bytes * h1, input_file) != input_row_bytes * h1) {
            fprintf(stderr, "Error: Failed to read frame %d.\n", frame);
            free(input_frame);
            break;
        }

        // 处理当前帧的每个像素
        for (int y = 0; y < h2; y++) {
            int input_y = y0 + y;
            for (int x = 0; x < w2; x++) {
                int input_x = x0 + x;

                // 从输入帧读取比特
                int input_byte = input_frame[input_y * input_row_bytes + (input_x / 8)];
                int bit = (input_byte >> (7 - (input_x % 8))) & 1;

                // 将比特写入输出缓冲区
                output_buffer[output_byte_pos] |= (bit << (7 - output_bit_pos));
                output_bit_pos++;

                // 如果凑满8比特，移动到下一个字节
                if (output_bit_pos == 8) {
                    output_bit_pos = 0;
                    output_byte_pos++;
                }
            }
        }
        free(input_frame);
    }

    // 将缓冲区写入文件（严格按总比特数写入，不补零）
    fwrite(output_buffer, 1, output_total_bytes, output_file);


    free(output_buffer);
    fclose(input_file);
    fclose(output_file);
}

//切割出后面的帧
void cut_last_frames(char* input_filename, char* output_filename,int w, int h, int total_frames, int last_n_frames) 
{
    // 参数检查
    if (last_n_frames <= 0 || last_n_frames > total_frames) {
        fprintf(stderr, "Error: Invalid frame count (requested %d of %d)\n",
            last_n_frames, total_frames);
        return;
    }

    FILE* input_file = fopen(input_filename, "rb");
    if (!input_file) {
        perror("Error: Failed to open input file");
        return;
    }

    FILE* output_file = fopen(output_filename, "wb");
    if (!output_file) {
        perror("Error: Failed to open output file");
        fclose(input_file);
        return;
    }

    // 计算每帧的字节数
    int row_bytes = (w + 7) / 8;
    int frame_size = row_bytes * h;

    // 跳过前 (total_frames - last_n_frames) 帧
    long offset = (long)(total_frames - last_n_frames) * frame_size;
    if (fseek(input_file, offset, SEEK_SET) != 0) {
        perror("Error: Failed to seek to target position");
        fclose(input_file);
        fclose(output_file);
        return;
    }

    // 直接复制最后n帧
    unsigned char* buffer = (unsigned char*)malloc(frame_size);
    if (!buffer) {
        fprintf(stderr, "Error: Memory allocation failed\n");
        fclose(input_file);
        fclose(output_file);
        return;
    }

    for (int i = 0; i < last_n_frames; i++) {
        if (fread(buffer, 1, frame_size, input_file) != frame_size) {
            fprintf(stderr, "Error: Failed to read frame %d\n", i);
            break;
        }
        fwrite(buffer, 1, frame_size, output_file);
    }

    free(buffer);
    fclose(input_file);
    fclose(output_file);
}



//将vidar数据顺序按照像素的时间序列进行重排列.
//也就是前fnum个数据是第一个像素的所有帧数据，随后依次类推。
//输出的文件，每个像素数据占一个字节。
void vidar2pixel(const char* ifn, const char* ofn, int w, int h, int fnum)
{
    FILE* fp1, * fp2;
    fp1 = fopen(ifn, "rb");
    if (fp1 == NULL)
    {
        printf("文件打开失败！%s\n", ifn);
        return;
    }
    else
    {
        printf("文件打开成功！%s\n", ifn);
    }

    fp2 = fopen(ofn, "wb");
    if (fp2 == NULL)
    {
        printf("文件打开失败！%s\n", ofn);
        fclose(fp1);
        return;
    }
    else
    {
        printf("文件打开成功！%s\n", ofn);
    }

    unsigned char* buf_vidar = (unsigned char*)malloc(sizeof(unsigned char) * w * h * fnum); // Vidar数据缓存区  
    unsigned char* buf = (unsigned char*)malloc(sizeof(unsigned char) * w * h * fnum);// 输出数据缓存区

    unsigned char byte; // 用来缓存一个字节的Vidar数据  
    long bit_index = 0;
    // 读取文件的每一个字节，并将每个字节的比特位逐一提取到缓冲区  
    while (fread(&byte, 1, 1, fp1) == 1)
    {
        for (int i = 7; i >= 0; i--)
        {
            buf_vidar[bit_index++] = (byte >> i) & 1;
        }
    }
    if (bit_index == w * h * fnum)
    {
        printf("已将Vidar数据成功缓存到buf_vidar中\n");
    }
    else
    {
        printf("buf_vidar中缓存数据有误！\n");
        return;
    }

    for (int i = 0; i < w * h; i++)
    {
        unsigned char* pix = buf_vidar + i;//指向像素i的指针
        unsigned char* frame_buf = buf + i * fnum;
        for (int k = 0; k < fnum; k++)
        {
            frame_buf[k] = *(pix + k * w * h);//将该像素的所有时间上的数据存入buf中，
        }
    }

    //将buf中的数据写入文件
    if (fwrite(buf, sizeof(unsigned char), w * h * fnum, fp2) != w * h * fnum)
    {
        printf("写入文件失败！%s\n", ofn);
    }
    else
    {
        printf("写入文件成功！%s\n", ofn);
    }

    free(buf_vidar);
    free(buf);
    fclose(fp1);
    fclose(fp2);
}

//将pixel文件转换成微串数据
// 将连续N个0看作是一个微串数据,如0000001微串数据就是6.
//输出的文件，每个微串数据占2个字节（unsigned short）
void pixel2misel(const char* ifn, const char* ofn, int w, int h, int fnum)
{
    FILE* fp1, * fp2;
    fp1 = fopen(ifn, "rb");
    if (fp1 == NULL)
    {
        printf("文件打开失败！%s\n", ifn);
        return;
    }
    else
    {
        printf("文件打开成功！%s\n", ifn);
    }

    fp2 = fopen(ofn, "wb");
    if (fp2 == NULL)
    {
        printf("文件打开失败！%s\n", ofn);
        fclose(fp1);
        return;
    }
    else
    {
        printf("文件打开成功！%s\n", ofn);
    }

    unsigned char* buf = (unsigned char*)malloc(sizeof(unsigned char) * w * h * fnum); // pixel数据缓存区  
    unsigned short* buf_mis = (unsigned short*)malloc(sizeof(unsigned short) * w * h * fnum);// 输出数据缓存区

    if (fread(buf, sizeof(unsigned char), w * h * fnum, fp1) == w * h * fnum)
    {
        printf("数据已成功读入buf中！\n");
    }
    else
    {
        free(buf);
        free(buf_mis);
        fclose(fp1);
        fclose(fp2);
        return;
    }

    /*for (int i = 0; i < w * h; i++)
    {
        printf("%d ", buf[i]);
    }*/

    unsigned short mis = 0;//用来记录每个微串长度
    int mis_count = 0;//用于记录总微串数
    unsigned short* p_buf_mis = buf_mis;
    for (int i = 0; i < w * h; i++)
    {
        unsigned char* p_buf = buf + i * fnum;//每个像素的所有帧数据在buf中的首地址        
        for (int k = 0; k < fnum; k++)
        {
            if (p_buf[k] == 0)
            {
                mis++;
            }
            else
            {
                *p_buf_mis = mis;
                p_buf_mis++;
                mis_count++;
                mis = 0;
            }
        }
        if (mis > 0)//用于处理像素末尾的非完整微串
        {
            *p_buf_mis = mis;
            p_buf_mis++;//因为buf_mis空间足够大，所以这里不会存在越界
            mis_count++;
            mis = 0;
        }
    }
    printf("总微串数为：%d\n", mis_count);

    //将buf中的数据写入文件
    if (fwrite(buf_mis, sizeof(unsigned short), mis_count, fp2) != mis_count)
    {
        printf("写入文件失败！%s\n", ofn);
    }
    else
    {
        printf("写入文件成功！%s\n", ofn);
    }

    free(buf_mis);
    free(buf);
    fclose(fp1);
    fclose(fp2);
}

void yanzheng_misel_real(const char* ifn, int w, int h, int fnum)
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

    /*FILE* file = fopen("C:\\Users\\FJY\\Desktop\\Numbers_on_car微串数据.txt", "w");
    if (file == NULL)
    {
        printf("文件打开失败！\n");
        fclose(file);
    }*/

    for (int i = 0; i < elements; i++)
    {
        //fprintf(file,"%d ", *p_buf_mis);
        fnum_count += (*p_buf_mis) + 1;
        p_buf_mis++;
        if (fnum_count == fnum || fnum_count == fnum + 1)
        {
            pix_count++;
            fnum_count = 0;
        }
    }
    if (pix_count == w * h)
    {
        printf("pix_count=%d\n", pix_count);
        printf("数据没问题！！！！！！！！！！！！！！\n");
    }
    else
    {
        printf("pix_count=%d\n", pix_count);
        printf("数据有问题！");
    }

    //fclose(file);
}


//// 16bit预测模型.该模型的预测值是预测微串值
//// 若状态在模型中存在，则使用预测模型进行预测.
//// 若不存在则后面一直预测为0，直到遇到1为止
//void vidar2pre_16bit_no_mis(const char* ifn, const char* ofn, int w, int h, int fnum)
//{
//    FILE* fp1, * fp2;
//    fp1 = fopen(ifn, "rb");
//    if (fp1 == NULL)
//    {
//        printf("文件打开失败！%s\n", ifn);
//        return;
//    }
//    else
//    {
//        printf("文件打开成功！%s\n", ifn);
//    }
//
//    fp2 = fopen(ofn, "wb");
//    if (fp2 == NULL)
//    {
//        printf("文件打开失败！%s\n", ofn);
//        fclose(fp1);
//        return;
//    }
//    else
//    {
//        printf("文件打开成功！%s\n", ofn);
//    }
//
//    unsigned char* buf_vidar = (unsigned char*)malloc(sizeof(unsigned char) * w * h * fnum); // Vidar数据缓存区  
//    unsigned char* buf = (unsigned char*)malloc(sizeof(unsigned char) * w * h * fnum);// 结果值数据缓存区
//    unsigned short* buf_pix_prediction = (unsigned short*)malloc(sizeof(short) * w * h);//缓存每个像素下一个微串的预测值
//    unsigned short* buf_pix_real_mis = (unsigned short*)malloc(sizeof(unsigned short) * w * h);//用于记录每个像素下一个微串的实际数据
//    unsigned short* buf_mirco_string = (unsigned short*)malloc(sizeof(unsigned short) * w * h);//用于更新某像素当前微串的长度
//    unsigned char* flag_first_mircostring = (unsigned char*)malloc(sizeof(char) * w * h);//用来记录某像素的当前微串是否是第一个微串
//    MultiQueue* mq = createMultiQueue(w * h, 13);//创建w * h个队列，每个队列的容量为13个微串数据
//
//    unsigned int pre_number = 0;//总预测个数
//    unsigned int right_number = 0;//用于记录下一时刻预测比特的正确个数
//    
//    unsigned char byte; // 用来缓存一个字节的Vidar数据  
//    long bit_index = 0;
//    // 读取文件的每一个字节，并将每个字节的比特位逐一提取到缓冲区  
//    while (fread(&byte, 1, 1, fp1) == 1)
//    {
//        for (int i = 7; i >= 0; i--)
//        {
//            buf_vidar[bit_index++] = (byte >> i) & 1;
//        }
//    }
//    if (bit_index == w * h * fnum)
//    {
//        printf("已将Vidar数据成功缓存到buf_vidar中\n");
//    }
//    else
//    {
//        printf("buf_vidar中缓存数据有误！\n");
//        return;
//    }
//
//    for (int i = 0; i < w * h; i++)//初始化
//    {
//        buf_mirco_string[i] = 0;
//        flag_first_mircostring[i] = 0;
//        buf_pix_prediction[i] = 0;
//        buf_pix_real_mis[i] = 0;
//    }
//    //加载预测模型
//    StatisticsTable* table = loadModelFromBinFile("prediction_model2025_5_18.bin");
//    unsigned short* read_data = (unsigned short*)malloc((mq->queue_capacity + 1) * sizeof(unsigned short));  // +1 用于存储字符串结束符
//
//    for (int k = 0; k < fnum; k++)
//    {
//        unsigned char* frame_start = buf_vidar + (k * w * h);
//        unsigned char* p_buf = buf + (k * w * h);
//
//        //第一个微串的数据直接缓存
//        //从第二个微串开始，启动预测模型
//        for (int i = 0; i < w * h; i++)
//        {
//            if (flag_first_mircostring[i] == 0)//当前像素处于第一微串
//            {
//                if (frame_start[i] == 0)//若数据为0，当前微串的数值累加1(更新buf_mirco_string)，并将数据直接缓存到buf中
//                {
//                    buf_mirco_string[i]++;//当前微串长度加1
//                    p_buf[i] = 0;
//                }
//                else//数据为1，当前微串数据确定，将微串数据送入队列，并启动预测模型，将预测数据送入buf_pix_prediction，最后将buf_mirco_string清0；
//                {
//                    p_buf[i] = 1;
//                    addToQueue(mq, i, buf_mirco_string[i]);//缓存到队列中                         
//                    int state_size = readQueueData(mq, i, read_data);//读取队列中的数据，并返回数据个数
//                    int T = predictNextData(read_data, state_size, table);;
//                    if (T == -1 || T > 31)
//                    {
//                        buf_pix_prediction[i] = 10000;//一直预测为0
//                    }
//                    else 
//                    {
//                        buf_pix_prediction[i] = T;
//                    }
//                    buf_mirco_string[i] = 0;//重新初始化
//                    flag_first_mircostring[i] = 1;//当前像素的第一个微串已经结束
//                }
//            }
//            else//从第2个微串开始，进行预测
//            {
//                if (buf_pix_prediction[i] > 0)//如果buf_pix_prediction>0,预测值为0
//                {
//                    if (frame_start[i] == 0)//实际值为0，预测正确
//                    {
//                        pre_number++;
//                        right_number++;
//                        p_buf[i] = 0;//预测正确，输出为0
//                        buf_pix_real_mis[i]++;//实际微串数据加1
//                        buf_pix_prediction[i]--;//预测微串数据减1
//                    }
//                    else//实际值为1，预测错误.实际微串长度比预测的要短。需要更新队列数据，将实际数据写入。并作出新的预测。
//                    {
//                        pre_number++;
//                        p_buf[i] = 1;//预测错误，输出为1
//                        addToQueue(mq, i, buf_pix_real_mis[i]);//将当前像素的实际微串数据缓存到队列中
//                        int state_size = readQueueData(mq, i, read_data);
//                        int T = predictNextData(read_data, state_size, table);;
//                        if (T == -1 || T > 31)
//                        {
//                            buf_pix_prediction[i] = 10000;//一直预测为0
//                        }
//                        else
//                        {
//                            buf_pix_prediction[i] = T;
//                        }
//                        buf_pix_real_mis[i] = 0;//实际微串数据归零                    
//                    }
//                }
//                else if (buf_pix_prediction[i] == 0)
//                {
//                    if (frame_start[i] == 1)//实际值为1，预测正确.更新队列，并作出新的预测
//                    {
//                        pre_number++;
//                        right_number++;
//                        p_buf[i] = 0;//预测正确，输出0
//                        addToQueue(mq, i, buf_pix_real_mis[i]);
//                        int state_size = readQueueData(mq, i, read_data);
//                        int T = predictNextData(read_data, state_size, table);;
//                        if (T == -1 || T > 31)
//                        {
//                            buf_pix_prediction[i] = 10000;//一直预测为0
//                        }
//                        else
//                        {
//                            buf_pix_prediction[i] = T;
//                        }
//                        buf_pix_real_mis[i] = 0;
//                    }
//                    else//预测错误，实际微串数据比预测数据要长,此时并不知道实际微串是多大，就要一直预测为0
//                    {
//                        pre_number++;
//                        p_buf[i] = 1;//预测错误，输出1
//                        buf_pix_prediction[i]--;
//                        buf_pix_real_mis[i]++;
//                    }
//                }
//                else if (buf_pix_prediction[i] < 0)//此时说明预测微串数据要小于实际微串数据，此时一直预测为0
//                {
//                    if (frame_start[i] == 0)//预测正确
//                    {
//                        pre_number++;
//                        right_number++;
//                        p_buf[i] = 0;//预测正确，输出为0
//                        buf_pix_prediction[i]--;
//                        buf_pix_real_mis[i]++;
//                    }
//                    else//预测错误，当前实际微串以确定，要更新队列，并给出新的预测值
//                    {
//                        pre_number++;
//                        p_buf[i] = 1;
//                        addToQueue(mq, i, buf_pix_real_mis[i]);
//                        int state_size = readQueueData(mq, i, read_data);
//                        int T = predictNextData(read_data, state_size, table);;
//                        if (T == -1 || T > 31)
//                        {
//                            buf_pix_prediction[i] = 10000;//一直预测为0
//                        }
//                        else
//                        {
//                            buf_pix_prediction[i] = T;
//                        }
//                        buf_pix_real_mis[i] = 0;
//                    }
//                }
//            }
//        }
//    }
//    printf("当前数据的预测准确率为：%.4f\n", (float)right_number / pre_number);
//    if (fwrite(buf, sizeof(unsigned char), w * h * fnum, fp2) != w * h * fnum)
//    {
//        printf("写入文件失败！%s\n", ofn);
//    }
//    else
//    {
//        printf("写入文件成功！%s\n", ofn);
//    }
//
//    free(buf_vidar);
//    free(buf);
//    destroyMultiQueue(mq);
//    free(table);
//    fclose(fp1);
//    fclose(fp2);
//    system("pause");
//}
//
//
//void pre_16bit_no_mis2vidar(char* ifn, char* ofn, int w, int h, int fnum)
//{
//    FILE* fp1, * fp2;
//    fp1 = fopen(ifn, "rb");
//    if (fp1 == NULL)
//    {
//        printf("文件打开失败！%s\n", ifn);
//        return;
//    }
//    else
//    {
//        printf("文件打开成功！%s\n", ifn);
//    }
//
//    fp2 = fopen(ofn, "wb");
//    if (fp2 == NULL)
//    {
//        printf("文件打开失败！%s\n", ofn);
//        fclose(fp1);
//        return;
//    }
//    else
//    {
//        printf("文件打开成功！%s\n", ofn);
//    }
//
//    unsigned char* buf_vidar = (unsigned char*)malloc(sizeof(unsigned char) * w * h * fnum); // Vidar数据缓存区  
//    unsigned char* buf = (unsigned char*)malloc(sizeof(unsigned char) * w * h * fnum);// 结果值数据缓存区
//    unsigned short* buf_pix_prediction = (unsigned short*)malloc(sizeof(short) * w * h);//缓存每个像素下一个微串的预测值
//    unsigned short* buf_pix_real_mis = (unsigned short*)malloc(sizeof(unsigned short) * w * h);//用于记录每个像素下一个微串的实际数据
//    unsigned short* buf_mirco_string = (unsigned short*)malloc(sizeof(unsigned short) * w * h);//用于更新某像素当前微串的长度
//    unsigned char* flag_first_mircostring = (unsigned char*)malloc(sizeof(char) * w * h);//用来记录某像素的当前微串是否是第一个微串
//    MultiQueue* mq = createMultiQueue(w * h, 13);//创建w * h个队列，每个队列的容量为13个微串数据
//
//    if (fread(buf, sizeof(unsigned char), w * h * fnum, fp1) == w * h * fnum)
//    {
//        printf("数据已成功读入buf中！\n");
//    }
//    else
//    {
//        free(buf);
//        fclose(fp1);
//        fclose(fp2);
//        return;
//    }
//
//
//    for (int i = 0; i < w * h; i++)//初始化
//    {
//        buf_mirco_string[i] = 0;
//        flag_first_mircostring[i] = 0;
//        buf_pix_prediction[i] = 0;
//        buf_pix_real_mis[i] = 0;
//    }
//    // 加载预测模型
//    StatisticsTable* table = loadModelFromBinFile("prediction_model2025_5_18.bin");
//
//    unsigned short* read_data = (unsigned short*)malloc((mq->queue_capacity + 1) * sizeof(unsigned short));  // +1 用于存储字符串结束符
//
//    for (int k = 0; k < fnum; k++)
//    {
//        unsigned char* buf_start = buf + (k * w * h);
//        unsigned char* p_vidar = buf_vidar + (k * w * h);
//
//        //第一个微串的数据直接缓存
//        //从第二个微串开始，启动预测模型
//        for (int i = 0; i < w * h; i++)
//        {
//            if (flag_first_mircostring[i] == 0)//当前像素处于第一微串
//            {
//                if (buf_start[i] == 0)//若数据为0，当前微串的数值累加1(更新buf_mirco_string)，并将数据直接缓存到buf中
//                {
//                    buf_mirco_string[i]++;//当前微串长度加1
//                    p_vidar[i] = 0;
//                }
//                else//数据为1，当前微串数据确定，将微串数据送入队列，并启动预测模型，将预测数据送入buf_pix_prediction，最后将buf_mirco_string清0；
//                {
//                    p_vidar[i] = 1;
//                    addToQueue(mq, i, buf_mirco_string[i]);//缓存到队列中                         
//                    int state_size = readQueueData(mq, i, read_data);//读取队列中的数据，并返回数据个数
//                    int T = predictNextData(read_data, state_size, table);;
//                    if (T == -1 || T > 31)
//                    {
//                        buf_pix_prediction[i] = 10000;//一直预测为0
//                    }
//                    else
//                    {
//                        buf_pix_prediction[i] = T;
//                    }
//                    buf_mirco_string[i] = 0;//重新初始化
//                    flag_first_mircostring[i] = 1;//当前像素的第一个微串已经结束
//                }
//            }
//            else//从第2个微串开始，进行预测
//            {
//                if (buf_pix_prediction[i] > 0)//如果buf_pix_prediction>0,预测值为0
//                {
//                    if (buf_start[i] == 0)//预测误差值为0，预测正确
//                    {
//                        p_vidar[i] = 0;//输出原始数据，当前预测微串数据大于0，则输出0
//                        buf_pix_real_mis[i]++;//实际微串数据加1
//                        buf_pix_prediction[i]--;//预测微串数据减1
//                    }
//                    else//预测误差值为1，预测错误.实际微串长度比预测的要短。需要更新队列数据，将实际数据写入。并作出新的预测。
//                    {
//                        p_vidar[i] = 1;//当前预测微串数据大于0，但预测错误，此时输出为1
//                        addToQueue(mq, i, buf_pix_real_mis[i]);//将当前像素的实际微串数据缓存到队列中
//                        int state_size = readQueueData(mq, i, read_data);
//                        int T = predictNextData(read_data, state_size, table);;
//                        if (T == -1 || T > 31)
//                        {
//                            buf_pix_prediction[i] = 10000;//一直预测为0
//                        }
//                        else
//                        {
//                            buf_pix_prediction[i] = T;
//                        }
//                        buf_pix_real_mis[i] = 0;//实际微串数据归零                    
//                    }
//                }
//                else if (buf_pix_prediction[i] == 0)//当前预测数据为1
//                {
//                    if (buf_start[i] == 0)//预测误差值为0，预测正确.更新队列，并作出新的预测
//                    {
//                        p_vidar[i] = 1;//预测正确，输出1
//                        addToQueue(mq, i, buf_pix_real_mis[i]);
//                        int state_size = readQueueData(mq, i, read_data);
//                        int T = predictNextData(read_data, state_size, table);;
//                        if (T == -1 || T > 31)
//                        {
//                            buf_pix_prediction[i] = 10000;//一直预测为0
//                        }
//                        else
//                        {
//                            buf_pix_prediction[i] = T;
//                        }
//                        buf_pix_real_mis[i] = 0;
//                    }
//                    else//预测错误，实际微串数据比预测数据要长,此时并不知道实际微串是多大，就要一直预测为0
//                    {
//                        p_vidar[i] = 0;//预测错误，输出0
//                        buf_pix_prediction[i]--;
//                        buf_pix_real_mis[i]++;
//                    }
//                }
//                else if (buf_pix_prediction[i] < 0)//此时说明预测微串数据要小于实际微串数据，此时一直预测为0
//                {
//                    if (buf_start[i] == 0)//预测正确
//                    {
//                        p_vidar[i] = 0;//预测正确，输出为0
//                        buf_pix_prediction[i]--;
//                        buf_pix_real_mis[i]++;
//                    }
//                    else//预测错误，当前实际微串以确定，要更新队列，并给出新的预测值
//                    {
//                        p_vidar[i] = 1;
//                        addToQueue(mq, i, buf_pix_real_mis[i]);
//                        int state_size = readQueueData(mq, i, read_data);
//                        int T = predictNextData(read_data, state_size, table);;
//                        if (T == -1 || T > 31)
//                        {
//                            buf_pix_prediction[i] = 10000;//一直预测为0
//                        }
//                        else
//                        {
//                            buf_pix_prediction[i] = T;
//                        }
//                        buf_pix_real_mis[i] = 0;
//                    }
//                }
//            }
//
//        }
//    }
//
//    unsigned char* vidar = (unsigned char*)malloc(sizeof(unsigned char) * w * h * fnum / 8);
//    if (!vidar)
//    {
//        printf("内存分配失败！\n");
//        free(buf_vidar);
//        free(buf);
//        free(vidar);
//        fclose(fp1);
//        fclose(fp2);
//        return;
//    }
//
//    unsigned char byte = 0; // 用来存储一个重组的字节
//    long bit_index = 0;     // 当前读取到的比特索引
//    long buf_size = w * h * fnum; // 缓存区总大小
//
//    // 遍历缓存区，按8比特重组为一个字节
//    while (bit_index < buf_size)
//    {
//        byte = 0; // 清空字节
//        for (int i = 7; i >= 0 && bit_index < buf_size; i--)
//        {
//            // 将缓存区中的每一位移入字节的对应位置
//            byte |= (buf_vidar[bit_index++] & 1) << i;
//        }
//        // 将重组的字节写入文件
//        fwrite(&byte, 1, 1, fp2);
//    }
//    printf("写入文件成功！\n");
//
//    free(buf_vidar);
//    free(buf);
//    free(vidar);
//    destroyMultiQueue(mq);
//    free(table);
//    fclose(fp1);
//    fclose(fp2);
//}


//16bit的上下文，预测接下来的8个bit
//如果预测函数返回值是-1，说明该状态在统计中未出现过，直接一直预测为0
//如果预测函数返回值为0，说明8个比特均为0，同样也一直预测为0.
//其他情况，就逐比特进行预测
//  如果出现8bit均已预测结束的情况，但依然没有遇到实际的比特1，接下来就一直预测为0，直到遇到1
//void vidar2pre_16bit_to_8bit(const char* ifn, const char* ofn, int w, int h, int fnum)
//{
//    FILE* fp1, * fp2;
//    fp1 = fopen(ifn, "rb");
//    if (fp1 == NULL)
//    {
//        printf("文件打开失败！%s\n", ifn);
//        return;
//    }
//    else
//    {
//        printf("文件打开成功！%s\n", ifn);
//    }
//
//    fp2 = fopen(ofn, "wb");
//    if (fp2 == NULL)
//    {
//        printf("文件打开失败！%s\n", ofn);
//        fclose(fp1);
//        return;
//    }
//    else
//    {
//        printf("文件打开成功！%s\n", ofn);
//    }
//
//    int filesize = w * h * fnum;
//    int framesize = w * h;
//    unsigned char* vidar_buf = (unsigned char*)malloc(sizeof(unsigned char) * filesize);//vidar数据缓存区
//    unsigned char* buf = (unsigned char*)malloc(sizeof(unsigned char) * filesize);//输出的数据缓存区
//    MultiQueue* mq = createMultiQueue(framesize, 13);//创建w * h个队列，每个队列的容量为13个微串数据
//    unsigned short* read_data = (unsigned short*)malloc(13 * sizeof(unsigned short));//将队列中的所有数据写入read_data中
//
//    unsigned char byte; // 用来缓存一个字节的Vidar数据  
//    long bit_index = 0;
//    // 读取文件的每一个字节，并将每个字节的比特位逐一提取到缓冲区  
//    while (fread(&byte, 1, 1, fp1) == 1)
//    {
//        for (int i = 7; i >= 0; i--)
//        {
//            vidar_buf[bit_index++] = (byte >> i) & 1;
//        }
//    }
//    if (bit_index == filesize)
//    {
//        printf("已将Vidar数据成功缓存到vidar_buf中\n");
//    }
//    else
//    {
//        printf("vidar_buf中缓存数据有误！\n");
//        return;
//    }
//
//    // 加载预测模型
//    StatisticsTable* table = loadModelFromBinFile("prediction_model2025_5_20.bin");
//    if (table == NULL)
//    {
//        printf("模型加载失败！\n");
//        free(table);
//    }
//    else
//    {
//        printf("模型加载成功！\n");
//    }
//
//    unsigned char* pre_flag = (unsigned char*)malloc(sizeof(char) * framesize);//用于标记某像素当前是一直预测0还是使用8位bit预测。标记为0表示使用8位bit预测
//    unsigned short* mislength = (unsigned short*)malloc(sizeof(unsigned short) * framesize);//用于记录微串长度
//    unsigned char* mis_count_2 = (unsigned char*)malloc(sizeof(unsigned char) * framesize);//用于记录某像素的数据是否已经完成2个微串的编码
//    unsigned char* bit8_pos = (unsigned char*)malloc(sizeof(unsigned char) * framesize);//用于记录某个8位比特，已经预测到第几位了，初始化为0
//    char* pre_buf_bit = (char*)malloc(sizeof(char) * framesize);//用于保存某像素的预测数据(8位bit数据)
//
//
//    for (int i = 0; i < framesize; i++)//相关缓存区的初始化
//    {
//        pre_flag[i] = 0;
//        mislength[i] = 0;
//        mis_count_2[i] = 0;
//        bit8_pos[i] = 0;
//    }
//
//    unsigned int pre_count = 0;
//    unsigned int pre_right_count = 0;
//
//    for (int k = 0; k < fnum; k++)
//    {//逐帧处理
//        unsigned char* p_frame_start = vidar_buf + k * framesize;//vidar缓存区中每帧数据的首地址
//        unsigned char* p_buf = buf + k * framesize;//buf缓存区中每帧数据的首地址
//        for (int i = 0; i < framesize; i++)//处理某帧数据
//        {
//            if (mis_count_2[i] < 2)//当前像素的数据还未完成2个完整微串的编码
//            {//直接将数据写入buf中，并将完整微串送入队列中
//                if (p_frame_start[i] == 0)
//                {
//                    p_buf[i] = 0;
//                    mislength[i]++;
//                }
//                else
//                {
//                    p_buf[i] = 1;
//                    addToQueue(mq, i, mislength[i]);//将实际微串数据写入队列中  
//                    mislength[i] = 0;//重置微串长度
//                    mis_count_2[i]++;
//                }
//            }
//            if (mis_count_2[i] == 2)//当完成2个完整微串的编码后，启动预测模型，并获取预测数据
//            {
//                int state_size = readQueueData(mq, i, read_data);//读取队列中的数据，并返回数据个数
//                char T = predictNextData(read_data, state_size, table);
//                if (T == 0 || T == -1)//一直预测为0
//                {   //设置预测标记
//                    pre_flag[i] = 1;
//                }
//                else//将状态放入pre_buf_bit中，该状态的值是由8位比特构成。
//                {
//                    pre_flag[i] = 0;
//                    pre_buf_bit[i] = T;
//                    bit8_pos[i] = 8;//当bit8_pos=0时，说明8位比特预测结束，如果此时还没有遇到1，那么就一直预测为0
//                }
//                mis_count_2[i]++;
//            }
//            else//微串个数大于2时，对比预测值与实际值，如果预测正确，输出0，否则输出1
//            {
//                //先查看预测标记，是一直预测为0，还是预测8位比特数据(pre_buf_bit)
//                if (pre_flag[i])//一直预测为0
//                {
//                    if (p_frame_start[i] == 0)//预测正确,输出0，并更新实际微串长度
//                    {
//                        p_buf[i] = 0;
//                        mislength[i]++;
//
//                        pre_count++;
//                        pre_right_count++;
//                    }                      
//                    else//预测错误，更新队列,给出新的预测，并重置pre_flag
//                    {
//                        p_buf[i] = 1;
//                        pre_flag[i] = 0;
//                        addToQueue(mq, i, mislength[i]);//将实际微串数据写入队列中
//                        mislength[i] = 0;
//                        pre_count++;
//
//                        //新的预测
//                        int state_size = readQueueData(mq, i, read_data);//读取队列中的数据，并返回数据个数
//                        char T = predictNextData(read_data, state_size, table);
//                        if (T == 0 || T == -1)//一直预测为0
//                        {
//                            //一直预测为0
//                            pre_flag[i] = 1;
//                        }
//                        else//将状态放入pre_buf_bit中，该状态的值是由8位比特构成。
//                        {
//                            pre_flag[i] = 0;
//                            pre_buf_bit[i] = T;
//                            bit8_pos[i] = 8;//当bit8_pos=0时，说明8位比特预测结束，如果此时还没有遇到1，那么就一直预测为0
//                        }
//                    }
//                }
//                else//8位bit预测数据
//                {
//                    //先看看8位bit是否都预测完了
//                    if (bit8_pos[i] == 0)//一直预测为0，直到遇到1为止
//                    {
//                        if (p_frame_start[i] == 0)//预测正确
//                        {
//                            p_buf[i] = 0;//输出0
//                            mislength[i]++;//更新实际微串长度
//
//                            pre_count++;
//                            pre_right_count++;
//                        }
//                        else//预测错误
//                        {
//                            p_buf[i] = 1;//输出1                            
//                            addToQueue(mq, i, mislength[i]);//将实际微串数据送入队列
//                            mislength[i] = 0;//重置微串长度
//                            pre_count++;
//
//
//                            //新的预测
//                            int state_size = readQueueData(mq, i, read_data);//读取队列中的数据，并返回数据个数
//                            char T = predictNextData(read_data, state_size, table);
//                            if (T == 0 || T == -1)//一直预测为0
//                            {
//                                //一直预测为0
//                                pre_flag[i] = 1;
//                            }
//                            else//将状态放入pre_buf_bit中，该状态的值是由8位比特构成。
//                            {
//                                pre_flag[i] = 0;
//                                pre_buf_bit[i] = T;
//                                bit8_pos[i] = 8;//当bit8_pos=0时，说明8位比特预测结束，如果此时还没有遇到1，那么就一直预测为0
//                            }
//                        }
//                    }
//                    else//使用8位bit进行预测
//                    {
//                        //将pre_buf_bit[i]中的第bit8_pos[i]位的比特赋给bit
//                        unsigned char bit = (pre_buf_bit[i] >> (bit8_pos[i] - 1) & 1);
//                        if (p_frame_start[i] == bit)//预测正确
//                        {
//                            p_buf[i] = 0;//输出0
//
//                            pre_count++;
//                            pre_right_count++;
//                            if (bit == 0)
//                            {                                
//                                bit8_pos[i]--;
//                                mislength[i]++;
//                            }
//                            else//更新上下文
//                            {
//                                bit8_pos[i] = 0;
//                                addToQueue(mq, i, mislength[i]);//将实际微串数据送入队列
//                                mislength[i] = 0;
//
//                                //新的预测
//                                int state_size = readQueueData(mq, i, read_data);//读取队列中的数据，并返回数据个数
//                                char T = predictNextData(read_data, state_size, table);
//                                if (T == 0 || T == -1)//一直预测为0
//                                {
//                                    //一直预测为0
//                                    pre_flag[i] = 1;
//                                }
//                                else//将状态放入pre_buf_bit中，该状态的值是由8位比特构成。
//                                {
//                                    pre_flag[i] = 0;
//                                    pre_buf_bit[i] = T;
//                                    bit8_pos[i] = 8;//当bit8_pos=0时，说明8位比特预测结束，如果此时还没有遇到1，那么就一直预测为0
//                                }
//                            }
//                        }
//                        else//预测错误
//                        {
//                            pre_count++;
//
//                            p_buf[i] = 1;//输出1  
//                            if (bit == 0)//说明实际比特是1，要更新上下文了
//                            {
//                                bit8_pos[i] = 0;//重置
//                                addToQueue(mq, i, mislength[i]);//将实际微串数据送入队列
//                                mislength[i] = 0;//重置微串长度
//
//                                //新的预测
//                                int state_size = readQueueData(mq, i, read_data);//读取队列中的数据，并返回数据个数
//                                char T = predictNextData(read_data, state_size, table);
//                                if (T == 0 || T == -1)//一直预测为0
//                                {
//                                    //一直预测为0
//                                    pre_flag[i] = 1;
//                                }
//                                else//将状态放入pre_buf_bit中，该状态的值是由8位比特构成。
//                                {
//                                    pre_flag[i] = 0;
//                                    pre_buf_bit[i] = T;
//                                    bit8_pos[i] = 8;//当bit8_pos=0时，说明8位比特预测结束，如果此时还没有遇到1，那么就一直预测为0
//                                }
//                            }
//                            else//实际比特是0，无需更新上下文,继续使用pre_buf_bit[i]中的下一位比特进行预测
//                            {
//                                bit8_pos[i]--;
//                                mislength[i]++;
//                            }
//                        }                        
//                    }
//
//                }
//
//            }           
//        }
//    }
//
//    printf("\n预测准确率为：%.4f\n", (float)pre_right_count / pre_count);
//
//    if (fwrite(buf, sizeof(unsigned char), filesize, fp2) != filesize)
//    {
//        printf("写入文件失败！%s\n", ofn);
//    }
//    else
//    {
//        printf("写入文件成功！%s\n", ofn);
//    }
//
//    free(vidar_buf);
//    free(buf);
//    free(pre_buf_bit);
//    free(pre_flag);
//    free(read_data);
//    free(mislength);
//    free(mis_count_2);
//    free(bit8_pos);
//    destroyMultiQueue(mq);
//    free(table);
//    fclose(fp1);
//    fclose(fp2);
//    system("pause");
//}
//
//
//void pre_16bit_to_8bit2vidar(const char* ifn, const char* ofn, int w, int h, int fnum)
//{
//    FILE* fp1, * fp2;
//    fp1 = fopen(ifn, "rb");
//    if (fp1 == NULL)
//    {
//        printf("文件打开失败！%s\n", ifn);
//        return;
//    }
//    else
//    {
//        printf("文件打开成功！%s\n", ifn);
//    }
//
//    fp2 = fopen(ofn, "wb");
//    if (fp2 == NULL)
//    {
//        printf("文件打开失败！%s\n", ofn);
//        fclose(fp1);
//        return;
//    }
//    else
//    {
//        printf("文件打开成功！%s\n", ofn);
//    }
//
//    int filesize = w * h * fnum;
//    int framesize = w * h;
//
//    unsigned char* buf = (unsigned char*)malloc(sizeof(unsigned char) * filesize);//输入的数据缓存区
//    unsigned char* vidar_buf = (unsigned char*)malloc(sizeof(unsigned char) * filesize);//vidar数据缓存区
//    MultiQueue* mq = createMultiQueue(framesize, 13);//创建w * h个队列，每个队列的容量为13个微串数据
//    unsigned short* read_data = (unsigned short*)malloc(13 * sizeof(unsigned short));//将队列中的所有数据写入read_data中
//
//    if (fread(buf, sizeof(unsigned char), w * h * fnum, fp1) == filesize)
//    {
//        printf("数据已成功读入buf中！\n");
//    }
//    else
//    {
//        printf("数据读取有误！\n");
//        free(buf);
//        fclose(fp1);
//        fclose(fp2);
//        return;
//    }
//
//    // 加载预测模型
//    StatisticsTable* table = loadModelFromBinFile("prediction_model2025_5_20.bin");
//    if (table == NULL)
//    {
//        printf("模型加载失败！\n");
//        free(table);
//    }
//    else
//    {
//        printf("模型加载成功！\n");
//    }
//
//    unsigned char* pre_flag = (unsigned char*)malloc(sizeof(char) * framesize);//用于标记某像素当前是一直预测0还是使用8位bit预测。标记为0表示使用8位bit预测
//    unsigned short* mislength = (unsigned short*)malloc(sizeof(unsigned short) * framesize);//用于记录微串长度
//    unsigned char* mis_count_2 = (unsigned char*)malloc(sizeof(unsigned char) * framesize);//用于记录某像素的数据是否已经完成2个微串的编码
//    unsigned char* bit8_pos = (unsigned char*)malloc(sizeof(unsigned char) * framesize);//用于记录某个8位比特，已经预测到第几位了，初始化为0
//    char* pre_buf_bit = (char*)malloc(sizeof(char) * framesize);//用于保存某像素的预测数据(8位bit数据)
//
//
//    for (int i = 0; i < framesize; i++)//相关缓存区的初始化
//    {
//        pre_flag[i] = 0;
//        mislength[i] = 0;
//        mis_count_2[i] = 0;
//        bit8_pos[i] = 0;
//    }
//
//    unsigned int pre_count = 0;
//    unsigned int pre_right_count = 0;
//
//    for (int k = 0; k < fnum; k++)
//    {//逐帧处理
//        unsigned char* p_frame_start = vidar_buf + k * framesize;//vidar缓存区中每帧数据的首地址
//        unsigned char* p_buf = buf + k * framesize;//buf缓存区中每帧数据的首地址
//        for (int i = 0; i < framesize; i++)//处理某帧数据
//        {
//            if (mis_count_2[i] < 2)//当前像素的数据还未完成2个完整微串的编码
//            {//直接将数据写入buf中，并将完整微串送入队列中
//                if (p_buf[i] == 0)
//                {
//                    p_frame_start[i] = 0;
//                    mislength[i]++;
//                }
//                else
//                {
//                    p_frame_start[i] = 1;
//                    addToQueue(mq, i, mislength[i]);//将实际微串数据写入队列中  
//                    mislength[i] = 0;//重置微串长度
//                    mis_count_2[i]++;
//                }
//            }
//            if (mis_count_2[i] == 2)//当完成2个完整微串的编码后，启动预测模型，并获取预测数据
//            {
//                int state_size = readQueueData(mq, i, read_data);//读取队列中的数据，并返回数据个数
//                char T = predictNextData(read_data, state_size, table);
//                if (T == 0 || T == -1)//一直预测为0
//                {   //设置预测标记
//                    pre_flag[i] = 1;
//                }
//                else//将状态放入pre_buf_bit中，该状态的值是由8位比特构成。
//                {
//                    pre_flag[i] = 0;
//                    pre_buf_bit[i] = T;
//                    bit8_pos[i] = 8;//当bit8_pos=0时，说明8位比特预测结束，如果此时还没有遇到1，那么就一直预测为0
//                }
//                mis_count_2[i]++;
//            }
//            else//微串个数大于2时，对比预测值与实际值，如果预测正确，输出0，否则输出1
//            {
//                //先查看预测标记，是一直预测为0，还是预测8位比特数据(pre_buf_bit)
//                if (pre_flag[i])//一直预测为0
//                {
//                    if (p_buf[i] == 0)//说明预测正确,输出0，并更新实际微串长度
//                    {
//                        p_frame_start[i] = 0;
//                        mislength[i]++;                      
//                    }
//                    else//预测错误，更新队列,给出新的预测，并重置pre_flag
//                    {
//                        p_frame_start[i] = 1;
//                        pre_flag[i] = 0;
//                        addToQueue(mq, i, mislength[i]);//将实际微串数据写入队列中
//                        mislength[i] = 0;
//                        pre_count++;
//
//                        //新的预测
//                        int state_size = readQueueData(mq, i, read_data);//读取队列中的数据，并返回数据个数
//                        char T = predictNextData(read_data, state_size, table);
//                        if (T == 0 || T == -1)//一直预测为0
//                        {
//                            //一直预测为0
//                            pre_flag[i] = 1;
//                        }
//                        else//将状态放入pre_buf_bit中，该状态的值是由8位比特构成。
//                        {
//                            pre_flag[i] = 0;
//                            pre_buf_bit[i] = T;
//                            bit8_pos[i] = 8;//当bit8_pos=0时，说明8位比特预测结束，如果此时还没有遇到1，那么就一直预测为0
//                        }
//                    }
//                }
//                else//8位bit预测数据
//                {
//                    //先看看8位bit是否都预测完了
//                    if (bit8_pos[i] == 0)//一直预测为0，直到遇到1为止
//                    {
//                        if (p_buf[i] == 0)//预测正确
//                        {
//                            p_frame_start[i] = 0;//输出预测值0
//                            mislength[i]++;//更新实际微串长度
//                        }
//                        else//预测错误
//                        {
//                            p_frame_start[i] = 1;//输出1-预测值                            
//                            addToQueue(mq, i, mislength[i]);//将实际微串数据送入队列
//                            mislength[i] = 0;//重置微串长度
//
//                            //新的预测
//                            int state_size = readQueueData(mq, i, read_data);//读取队列中的数据，并返回数据个数
//                            char T = predictNextData(read_data, state_size, table);
//                            if (T == 0 || T == -1)//一直预测为0
//                            {
//                                //一直预测为0
//                                pre_flag[i] = 1;
//                            }
//                            else//将状态放入pre_buf_bit中，该状态的值是由8位比特构成。
//                            {
//                                pre_flag[i] = 0;
//                                pre_buf_bit[i] = T;
//                                bit8_pos[i] = 8;//当bit8_pos=0时，说明8位比特预测结束，如果此时还没有遇到1，那么就一直预测为0
//                            }
//                        }
//                    }
//                    else//使用8位bit进行预测
//                    {
//                        //将pre_buf_bit[i]中的第bit8_pos[i]位的比特赋给bit
//                        unsigned char bit = (pre_buf_bit[i] >> (bit8_pos[i] - 1) & 1);
//                        if (p_buf[i] == 0)//预测正确
//                        {
//                            p_frame_start[i] = bit;//输出预测值                          
//                            if (bit == 0)
//                            {
//                                bit8_pos[i]--;
//                                mislength[i]++;
//                            }
//                            else//更新上下文
//                            {
//                                bit8_pos[i] = 0;
//                                addToQueue(mq, i, mislength[i]);//将实际微串数据送入队列
//                                mislength[i] = 0;
//
//                                //新的预测
//                                int state_size = readQueueData(mq, i, read_data);//读取队列中的数据，并返回数据个数
//                                char T = predictNextData(read_data, state_size, table);
//                                if (T == 0 || T == -1)//一直预测为0
//                                {
//                                    //一直预测为0
//                                    pre_flag[i] = 1;
//                                }
//                                else//将状态放入pre_buf_bit中，该状态的值是由8位比特构成。
//                                {
//                                    pre_flag[i] = 0;
//                                    pre_buf_bit[i] = T;
//                                    bit8_pos[i] = 8;//当bit8_pos=0时，说明8位比特预测结束，如果此时还没有遇到1，那么就一直预测为0
//                                }
//                            }
//                        }
//                        else//预测错误
//                        {
//                            p_frame_start[i] = 1-bit;//输出1-预测值  
//                            if (bit == 0)//说明实际比特是1，要更新上下文了
//                            {
//                                bit8_pos[i] = 0;//重置
//                                addToQueue(mq, i, mislength[i]);//将实际微串数据送入队列
//                                mislength[i] = 0;//重置微串长度
//
//                                //新的预测
//                                int state_size = readQueueData(mq, i, read_data);//读取队列中的数据，并返回数据个数
//                                char T = predictNextData(read_data, state_size, table);
//                                if (T == 0 || T == -1)//一直预测为0
//                                {
//                                    //一直预测为0
//                                    pre_flag[i] = 1;
//                                }
//                                else//将状态放入pre_buf_bit中，该状态的值是由8位比特构成。
//                                {
//                                    pre_flag[i] = 0;
//                                    pre_buf_bit[i] = T;
//                                    bit8_pos[i] = 8;//当bit8_pos=0时，说明8位比特预测结束，如果此时还没有遇到1，那么就一直预测为0
//                                }
//                            }
//                            else//实际比特是0，无需更新上下文,继续使用pre_buf_bit[i]中的下一位比特进行预测
//                            {
//                                bit8_pos[i]--;
//                                mislength[i]++;
//                            }
//                        }
//                    }
//
//                }
//
//            }
//        }
//    }
//
//    unsigned char byte = 0; // 用来存储一个重组的字节
//    long bit_index = 0;     // 当前读取到的比特索引
//    long buf_size = w * h * fnum; // 缓存区总大小
//
//    // 遍历缓存区，按8比特重组为一个字节
//    while (bit_index < buf_size)
//    {
//        byte = 0; // 清空字节
//        for (int i = 7; i >= 0 && bit_index < buf_size; i--)
//        {
//            // 将缓存区中的每一位移入字节的对应位置
//            byte |= (vidar_buf[bit_index++] & 1) << i;
//        }
//        // 将重组的字节写入文件
//        fwrite(&byte, 1, 1, fp2);
//    }
//    printf("写入文件成功！\n");
//   
//    free(vidar_buf);
//    free(buf);
//    free(pre_buf_bit);
//    free(pre_flag);
//    free(read_data);
//    free(mislength);
//    free(mis_count_2);
//    free(bit8_pos);
//    destroyMultiQueue(mq);
//    free(table);
//    fclose(fp1);
//    fclose(fp2);
//    //system("pause");
//}



//void vidar2pre_16bit_to_8bit(const char* ifn, const char* ofn, int w, int h, int fnum)
//{
//    FILE* fp1, * fp2;
//    fp1 = fopen(ifn, "rb");
//    if (fp1 == NULL)
//    {
//        printf("文件打开失败！%s\n", ifn);
//        return;
//    }
//    else
//    {
//        printf("文件打开成功！%s\n", ifn);
//    }
//
//    fp2 = fopen(ofn, "wb");
//    if (fp2 == NULL)
//    {
//        printf("文件打开失败！%s\n", ofn);
//        fclose(fp1);
//        return;
//    }
//    else
//    {
//        printf("文件打开成功！%s\n", ofn);
//    }
//
//    int filesize = w * h * fnum;
//    int framesize = w * h;
//    unsigned char* vidar_buf = (unsigned char*)malloc(sizeof(unsigned char) * filesize);//vidar数据缓存区
//    unsigned char* buf = (unsigned char*)malloc(sizeof(unsigned char) * filesize);//输出的数据缓存区
//    MultiQueue* mq = createMultiQueue(framesize, 13);//创建w * h个队列，每个队列的容量为13个微串数据
//    unsigned short* read_data = (unsigned short*)malloc(13 * sizeof(unsigned short));//将队列中的所有数据写入read_data中
//
//    unsigned char byte; // 用来缓存一个字节的Vidar数据  
//    long bit_index = 0;
//    // 读取文件的每一个字节，并将每个字节的比特位逐一提取到缓冲区  
//    while (fread(&byte, 1, 1, fp1) == 1)
//    {
//        for (int i = 7; i >= 0; i--)
//        {
//            vidar_buf[bit_index++] = (byte >> i) & 1;
//        }
//    }
//    if (bit_index == filesize)
//    {
//        printf("已将Vidar数据成功缓存到vidar_buf中\n");
//    }
//    else
//    {
//        printf("vidar_buf中缓存数据有误！\n");
//        return;
//    }
//
//    // 加载预测模型
//    StatisticsTable* table = loadModelFromBinFile("prediction_model2025_5_22_8位预测bit.bin");
//    if (table == NULL)
//    {
//        printf("模型加载失败！\n");
//        free(table);
//    }
//    else
//    {
//        printf("模型加载成功！\n");
//    }
//
//    unsigned char* pre_flag = (unsigned char*)malloc(sizeof(char) * framesize);//用于标记某像素当前是一直预测0还是使用8位bit预测。标记为0表示使用8位bit预测
//    unsigned short* mislength = (unsigned short*)malloc(sizeof(unsigned short) * framesize);//用于记录微串长度
//    unsigned char* mis_count_2 = (unsigned char*)malloc(sizeof(unsigned char) * framesize);//用于记录某像素的数据是否已经完成2个微串的编码
//    unsigned char* bit8_pos = (unsigned char*)malloc(sizeof(unsigned char) * framesize);//用于记录某个8位比特，已经预测到第几位了，初始化为0
//    char* pre_buf_bit = (char*)malloc(sizeof(char) * framesize);//用于保存某像素的预测数据(8位bit数据)
//
//
//    for (int i = 0; i < framesize; i++)//相关缓存区的初始化
//    {
//        pre_flag[i] = 0;
//        mislength[i] = 0;
//        mis_count_2[i] = 0;
//        bit8_pos[i] = 0;
//    }
//
//    unsigned int pre_count = 0;
//    unsigned int pre_right_count = 0;
//
//    for (int k = 0; k < fnum; k++)
//    {//逐帧处理
//        unsigned char* p_frame_start = vidar_buf + k * framesize;//vidar缓存区中每帧数据的首地址
//        unsigned char* p_buf = buf + k * framesize;//buf缓存区中每帧数据的首地址
//        for (int i = 0; i < framesize; i++)//处理某帧数据
//        {
//            if (mis_count_2[i] < 2)//当前像素的数据还未完成2个完整微串的编码
//            {//直接将数据写入buf中，并将完整微串送入队列中
//                if (p_frame_start[i] == 0)
//                {
//                    p_buf[i] = 0;
//                    mislength[i]++;
//                }
//                else
//                {
//                    p_buf[i] = 1;
//                    addToQueue(mq, i, mislength[i]);//将实际微串数据写入队列中  
//                    mislength[i] = 0;//重置微串长度
//                    mis_count_2[i]++;
//                }
//            }
//            if (mis_count_2[i] == 2)//当完成2个完整微串的编码后，启动预测模型，并获取预测数据
//            {
//                int state_size = readQueueData(mq, i, read_data);//读取队列中的数据，并返回数据个数
//                char T = predictNextData(read_data, state_size, table);
//                if (T == 0 || T == -1)//一直预测为0
//                {   //设置预测标记
//                    pre_flag[i] = 1;
//                }
//                else//将状态放入pre_buf_bit中，该状态的值是由8位比特构成。
//                {
//                    pre_flag[i] = 0;
//                    pre_buf_bit[i] = T;
//                    bit8_pos[i] = 8;//当bit8_pos=0时，说明8位比特预测结束，如果此时还没有遇到1，那么就一直预测为0
//                }
//                mis_count_2[i]++;
//            }
//            else//微串个数大于2时，对比预测值与实际值，如果预测正确，输出0，否则输出1
//            {
//                //先查看预测标记，是一直预测为0，还是预测8位比特数据(pre_buf_bit)
//                if (pre_flag[i])//一直预测为0
//                {
//                    if (p_frame_start[i] == 0)//预测正确,输出0，并更新实际微串长度
//                    {
//                        p_buf[i] = 0;
//                        mislength[i]++;
//
//                        pre_count++;
//                        pre_right_count++;
//                    }
//                    else//预测错误，更新队列,给出新的预测，并重置pre_flag
//                    {
//                        p_buf[i] = 1;
//                        pre_flag[i] = 0;
//                        addToQueue(mq, i, mislength[i]);//将实际微串数据写入队列中
//                        mislength[i] = 0;
//                        pre_count++;
//
//                        //新的预测
//                        int state_size = readQueueData(mq, i, read_data);//读取队列中的数据，并返回数据个数
//                        char T = predictNextData(read_data, state_size, table);
//                        if (T == 0 || T == -1)//一直预测为0
//                        {
//                            //一直预测为0
//                            pre_flag[i] = 1;
//                        }
//                        else//将状态放入pre_buf_bit中，该状态的值是由8位比特构成。
//                        {
//                            pre_flag[i] = 0;
//                            pre_buf_bit[i] = T;
//                            bit8_pos[i] = 8;//当bit8_pos=0时，说明8位比特预测结束，如果此时还没有遇到1，那么就一直预测为0
//                        }
//                    }
//                }
//                else//8位bit预测数据
//                {
//                    //先看看8位bit是否都预测完了
//                    if (bit8_pos[i] == 0)//一直预测为0，直到遇到1为止
//                    {
//                        if (p_frame_start[i] == 0)//预测正确
//                        {
//                            p_buf[i] = 0;//输出0
//                            mislength[i]++;//更新实际微串长度
//
//                            pre_count++;
//                            pre_right_count++;
//                        }
//                        else//预测错误
//                        {
//                            p_buf[i] = 1;//输出1                            
//                            addToQueue(mq, i, mislength[i]);//将实际微串数据送入队列
//                            mislength[i] = 0;//重置微串长度
//                            pre_count++;
//
//
//                            //新的预测
//                            int state_size = readQueueData(mq, i, read_data);//读取队列中的数据，并返回数据个数
//                            char T = predictNextData(read_data, state_size, table);
//                            if (T == 0 || T == -1)//一直预测为0
//                            {
//                                //一直预测为0
//                                pre_flag[i] = 1;
//                            }
//                            else//将状态放入pre_buf_bit中，该状态的值是由8位比特构成。
//                            {
//                                pre_flag[i] = 0;
//                                pre_buf_bit[i] = T;
//                                bit8_pos[i] = 8;//当bit8_pos=0时，说明8位比特预测结束，如果此时还没有遇到1，那么就一直预测为0
//                            }
//                        }
//                    }
//                    else//使用8位bit进行预测
//                    {
//                        //将pre_buf_bit[i]中的第bit8_pos[i]位的比特赋给bit
//                        unsigned char bit = (pre_buf_bit[i] >> (bit8_pos[i] - 1) & 1);
//                        if (p_frame_start[i] == bit)//预测正确
//                        {
//                            p_buf[i] = 0;//输出0
//
//                            pre_count++;
//                            pre_right_count++;
//                            if (bit == 0)
//                            {
//                                bit8_pos[i]--;
//                                mislength[i]++;
//                            }
//                            else//更新上下文
//                            {
//                                bit8_pos[i] = 0;
//                                addToQueue(mq, i, mislength[i]);//将实际微串数据送入队列
//                                mislength[i] = 0;
//
//                                //新的预测
//                                int state_size = readQueueData(mq, i, read_data);//读取队列中的数据，并返回数据个数
//                                char T = predictNextData(read_data, state_size, table);
//                                if (T == 0 || T == -1)//一直预测为0
//                                {
//                                    //一直预测为0
//                                    pre_flag[i] = 1;
//                                }
//                                else//将状态放入pre_buf_bit中，该状态的值是由8位比特构成。
//                                {
//                                    pre_flag[i] = 0;
//                                    pre_buf_bit[i] = T;
//                                    bit8_pos[i] = 8;//当bit8_pos=0时，说明8位比特预测结束，如果此时还没有遇到1，那么就一直预测为0
//                                }
//                            }
//                        }
//                        else//预测错误
//                        {
//                            pre_count++;
//
//                            p_buf[i] = 1;//输出1  
//                            if (bit == 0)//说明实际比特是1，要更新上下文了
//                            {
//                                bit8_pos[i] = 0;//重置
//                                addToQueue(mq, i, mislength[i]);//将实际微串数据送入队列
//                                mislength[i] = 0;//重置微串长度
//
//                                //新的预测
//                                int state_size = readQueueData(mq, i, read_data);//读取队列中的数据，并返回数据个数
//                                char T = predictNextData(read_data, state_size, table);
//                                if (T == 0 || T == -1)//一直预测为0
//                                {
//                                    //一直预测为0
//                                    pre_flag[i] = 1;
//                                }
//                                else//将状态放入pre_buf_bit中，该状态的值是由8位比特构成。
//                                {
//                                    pre_flag[i] = 0;
//                                    pre_buf_bit[i] = T;
//                                    bit8_pos[i] = 8;//当bit8_pos=0时，说明8位比特预测结束，如果此时还没有遇到1，那么就一直预测为0
//                                }
//                            }
//                            else//实际比特是0，无需更新上下文,继续使用pre_buf_bit[i]中的下一位比特进行预测
//                            {
//                                bit8_pos[i]--;
//                                mislength[i]++;
//                            }
//                        }
//                    }
//
//                }
//
//            }
//        }
//    }
//
//    printf("\n预测准确率为：%.4f\n", (float)pre_right_count / pre_count);
//
//    if (fwrite(buf, sizeof(unsigned char), filesize, fp2) != filesize)
//    {
//        printf("写入文件失败！%s\n", ofn);
//    }
//    else
//    {
//        printf("写入文件成功！%s\n", ofn);
//    }
//
//    free(vidar_buf);
//    free(buf);
//    free(pre_buf_bit);
//    free(pre_flag);
//    free(read_data);
//    free(mislength);
//    free(mis_count_2);
//    free(bit8_pos);
//    destroyMultiQueue(mq);
//    free(table);
//    fclose(fp1);
//    fclose(fp2);
//    system("pause");
//}



//void pre_16bit_to_8bit2vidar(const char* ifn, const char* ofn, int w, int h, int fnum)
//{
//    FILE* fp1, * fp2;
//    fp1 = fopen(ifn, "rb");
//    if (fp1 == NULL)
//    {
//        printf("文件打开失败！%s\n", ifn);
//        return;
//    }
//    else
//    {
//        printf("文件打开成功！%s\n", ifn);
//    }
//
//    fp2 = fopen(ofn, "wb");
//    if (fp2 == NULL)
//    {
//        printf("文件打开失败！%s\n", ofn);
//        fclose(fp1);
//        return;
//    }
//    else
//    {
//        printf("文件打开成功！%s\n", ofn);
//    }
//
//    int filesize = w * h * fnum;
//    int framesize = w * h;
//
//    unsigned char* buf = (unsigned char*)malloc(sizeof(unsigned char) * filesize);//输入的数据缓存区
//    unsigned char* vidar_buf = (unsigned char*)malloc(sizeof(unsigned char) * filesize);//vidar数据缓存区
//    MultiQueue* mq = createMultiQueue(framesize, 13);//创建w * h个队列，每个队列的容量为13个微串数据
//    unsigned short* read_data = (unsigned short*)malloc(13 * sizeof(unsigned short));//将队列中的所有数据写入read_data中
//
//    if (fread(buf, sizeof(unsigned char), w * h * fnum, fp1) == filesize)
//    {
//        printf("数据已成功读入buf中！\n");
//    }
//    else
//    {
//        printf("数据读取有误！\n");
//        free(buf);
//        fclose(fp1);
//        fclose(fp2);
//        return;
//    }
//
//    // 加载预测模型
//    StatisticsTable* table = loadModelFromBinFile("prediction_model2025_5_22_8位预测bit.bin");
//    if (table == NULL)
//    {
//        printf("模型加载失败！\n");
//        free(table);
//    }
//    else
//    {
//        printf("模型加载成功！\n");
//    }
//
//    unsigned char* pre_flag = (unsigned char*)malloc(sizeof(char) * framesize);//用于标记某像素当前是一直预测0还是使用8位bit预测。标记为0表示使用8位bit预测
//    unsigned short* mislength = (unsigned short*)malloc(sizeof(unsigned short) * framesize);//用于记录微串长度
//    unsigned char* mis_count_2 = (unsigned char*)malloc(sizeof(unsigned char) * framesize);//用于记录某像素的数据是否已经完成2个微串的编码
//    unsigned char* bit8_pos = (unsigned char*)malloc(sizeof(unsigned char) * framesize);//用于记录某个8位比特，已经预测到第几位了，初始化为0
//    char* pre_buf_bit = (char*)malloc(sizeof(char) * framesize);//用于保存某像素的预测数据(8位bit数据)
//
//
//    for (int i = 0; i < framesize; i++)//相关缓存区的初始化
//    {
//        pre_flag[i] = 0;
//        mislength[i] = 0;
//        mis_count_2[i] = 0;
//        bit8_pos[i] = 0;
//    }
//
//    unsigned int pre_count = 0;
//    unsigned int pre_right_count = 0;
//
//    for (int k = 0; k < fnum; k++)
//    {//逐帧处理
//        unsigned char* p_frame_start = vidar_buf + k * framesize;//vidar缓存区中每帧数据的首地址
//        unsigned char* p_buf = buf + k * framesize;//buf缓存区中每帧数据的首地址
//        for (int i = 0; i < framesize; i++)//处理某帧数据
//        {
//            if (mis_count_2[i] < 2)//当前像素的数据还未完成2个完整微串的编码
//            {//直接将数据写入buf中，并将完整微串送入队列中
//                if (p_buf[i] == 0)
//                {
//                    p_frame_start[i] = 0;
//                    mislength[i]++;
//                }
//                else
//                {
//                    p_frame_start[i] = 1;
//                    addToQueue(mq, i, mislength[i]);//将实际微串数据写入队列中  
//                    mislength[i] = 0;//重置微串长度
//                    mis_count_2[i]++;
//                }
//            }
//            if (mis_count_2[i] == 2)//当完成2个完整微串的编码后，启动预测模型，并获取预测数据
//            {
//                int state_size = readQueueData(mq, i, read_data);//读取队列中的数据，并返回数据个数
//                char T = predictNextData(read_data, state_size, table);
//                if (T == 0 || T == -1)//一直预测为0
//                {   //设置预测标记
//                    pre_flag[i] = 1;
//                }
//                else//将状态放入pre_buf_bit中，该状态的值是由8位比特构成。
//                {
//                    pre_flag[i] = 0;
//                    pre_buf_bit[i] = T;
//                    bit8_pos[i] = 8;//当bit8_pos=0时，说明8位比特预测结束，如果此时还没有遇到1，那么就一直预测为0
//                }
//                mis_count_2[i]++;
//            }
//            else//微串个数大于2时，对比预测值与实际值，如果预测正确，输出0，否则输出1
//            {
//                //先查看预测标记，是一直预测为0，还是预测8位比特数据(pre_buf_bit)
//                if (pre_flag[i])//一直预测为0
//                {
//                    if (p_buf[i] == 0)//说明预测正确,输出0，并更新实际微串长度
//                    {
//                        p_frame_start[i] = 0;
//                        mislength[i]++;
//                    }
//                    else//预测错误，更新队列,给出新的预测，并重置pre_flag
//                    {
//                        p_frame_start[i] = 1;
//                        pre_flag[i] = 0;
//                        addToQueue(mq, i, mislength[i]);//将实际微串数据写入队列中
//                        mislength[i] = 0;
//                        pre_count++;
//
//                        //新的预测
//                        int state_size = readQueueData(mq, i, read_data);//读取队列中的数据，并返回数据个数
//                        char T = predictNextData(read_data, state_size, table);
//                        if (T == 0 || T == -1)//一直预测为0
//                        {
//                            //一直预测为0
//                            pre_flag[i] = 1;
//                        }
//                        else//将状态放入pre_buf_bit中，该状态的值是由8位比特构成。
//                        {
//                            pre_flag[i] = 0;
//                            pre_buf_bit[i] = T;
//                            bit8_pos[i] = 8;//当bit8_pos=0时，说明8位比特预测结束，如果此时还没有遇到1，那么就一直预测为0
//                        }
//                    }
//                }
//                else//8位bit预测数据
//                {
//                    //先看看8位bit是否都预测完了
//                    if (bit8_pos[i] == 0)//一直预测为0，直到遇到1为止
//                    {
//                        if (p_buf[i] == 0)//预测正确
//                        {
//                            p_frame_start[i] = 0;//输出预测值0
//                            mislength[i]++;//更新实际微串长度
//                        }
//                        else//预测错误
//                        {
//                            p_frame_start[i] = 1;//输出1-预测值                            
//                            addToQueue(mq, i, mislength[i]);//将实际微串数据送入队列
//                            mislength[i] = 0;//重置微串长度
//
//                            //新的预测
//                            int state_size = readQueueData(mq, i, read_data);//读取队列中的数据，并返回数据个数
//                            char T = predictNextData(read_data, state_size, table);
//                            if (T == 0 || T == -1)//一直预测为0
//                            {
//                                //一直预测为0
//                                pre_flag[i] = 1;
//                            }
//                            else//将状态放入pre_buf_bit中，该状态的值是由8位比特构成。
//                            {
//                                pre_flag[i] = 0;
//                                pre_buf_bit[i] = T;
//                                bit8_pos[i] = 8;//当bit8_pos=0时，说明8位比特预测结束，如果此时还没有遇到1，那么就一直预测为0
//                            }
//                        }
//                    }
//                    else//使用8位bit进行预测
//                    {
//                        //将pre_buf_bit[i]中的第bit8_pos[i]位的比特赋给bit
//                        unsigned char bit = (pre_buf_bit[i] >> (bit8_pos[i] - 1) & 1);
//                        if (p_buf[i] == 0)//预测正确
//                        {
//                            p_frame_start[i] = bit;//输出预测值                          
//                            if (bit == 0)
//                            {
//                                bit8_pos[i]--;
//                                mislength[i]++;
//                            }
//                            else//更新上下文
//                            {
//                                bit8_pos[i] = 0;
//                                addToQueue(mq, i, mislength[i]);//将实际微串数据送入队列
//                                mislength[i] = 0;
//
//                                //新的预测
//                                int state_size = readQueueData(mq, i, read_data);//读取队列中的数据，并返回数据个数
//                                char T = predictNextData(read_data, state_size, table);
//                                if (T == 0 || T == -1)//一直预测为0
//                                {
//                                    //一直预测为0
//                                    pre_flag[i] = 1;
//                                }
//                                else//将状态放入pre_buf_bit中，该状态的值是由8位比特构成。
//                                {
//                                    pre_flag[i] = 0;
//                                    pre_buf_bit[i] = T;
//                                    bit8_pos[i] = 8;//当bit8_pos=0时，说明8位比特预测结束，如果此时还没有遇到1，那么就一直预测为0
//                                }
//                            }
//                        }
//                        else//预测错误
//                        {
//                            p_frame_start[i] = 1 - bit;//输出1-预测值  
//                            if (bit == 0)//说明实际比特是1，要更新上下文了
//                            {
//                                bit8_pos[i] = 0;//重置
//                                addToQueue(mq, i, mislength[i]);//将实际微串数据送入队列
//                                mislength[i] = 0;//重置微串长度
//
//                                //新的预测
//                                int state_size = readQueueData(mq, i, read_data);//读取队列中的数据，并返回数据个数
//                                char T = predictNextData(read_data, state_size, table);
//                                if (T == 0 || T == -1)//一直预测为0
//                                {
//                                    //一直预测为0
//                                    pre_flag[i] = 1;
//                                }
//                                else//将状态放入pre_buf_bit中，该状态的值是由8位比特构成。
//                                {
//                                    pre_flag[i] = 0;
//                                    pre_buf_bit[i] = T;
//                                    bit8_pos[i] = 8;//当bit8_pos=0时，说明8位比特预测结束，如果此时还没有遇到1，那么就一直预测为0
//                                }
//                            }
//                            else//实际比特是0，无需更新上下文,继续使用pre_buf_bit[i]中的下一位比特进行预测
//                            {
//                                bit8_pos[i]--;
//                                mislength[i]++;
//                            }
//                        }
//                    }
//
//                }
//
//            }
//        }
//    }
//
//    unsigned char byte = 0; // 用来存储一个重组的字节
//    long bit_index = 0;     // 当前读取到的比特索引
//    long buf_size = w * h * fnum; // 缓存区总大小
//
//    // 遍历缓存区，按8比特重组为一个字节
//    while (bit_index < buf_size)
//    {
//        byte = 0; // 清空字节
//        for (int i = 7; i >= 0 && bit_index < buf_size; i--)
//        {
//            // 将缓存区中的每一位移入字节的对应位置
//            byte |= (vidar_buf[bit_index++] & 1) << i;
//        }
//        // 将重组的字节写入文件
//        fwrite(&byte, 1, 1, fp2);
//    }
//    printf("写入文件成功！\n");
//
//    free(vidar_buf);
//    free(buf);
//    free(pre_buf_bit);
//    free(pre_flag);
//    free(read_data);
//    free(mislength);
//    free(mis_count_2);
//    free(bit8_pos);
//    destroyMultiQueue(mq);
//    free(table);
//    fclose(fp1);
//    fclose(fp2);
//    //system("pause");
//}



// 16bit上下文预测接下来的32bit数据
// 
// 像素的前2个微串长度数据不做预测，设第2个完整的微串长度数据为M。
// 等获取到第2个完整微串长度数据时，将上下文更新为13个，并启动预测模型
//   如果预测函数返回值为0，说明32个预测比特均为0，一直预测为0.
//   如果32个预测比特预测完了，还没有更新上下文，同样一直预测为0
// 其他情况，就逐比特进行预测
void vidar2pre_16bit_to_32bit(const char* ifn, const char* ofn, int w, int h, int fnum)
{
    FILE* fp1, * fp2;
    fp1 = fopen(ifn, "rb");
    if (fp1 == NULL)
    {
        printf("文件打开失败！%s\n", ifn);
        return;
    }
    else
    {
        printf("文件打开成功！%s\n", ifn);
    }

    fp2 = fopen(ofn, "wb");
    if (fp2 == NULL)
    {
        printf("文件打开失败！%s\n", ofn);
        fclose(fp1);
        return;
    }
    else
    {
        printf("文件打开成功！%s\n", ofn);
    }

    int filesize = w * h * fnum;
    int framesize = w * h;
    unsigned char* vidar_buf = (unsigned char*)malloc(sizeof(unsigned char) * filesize);//vidar数据缓存区
    unsigned char* buf = (unsigned char*)malloc(sizeof(unsigned char) * filesize);//输出的数据缓存区
    MultiQueue* mq = createMultiQueue(framesize, 13);//创建w * h个队列，每个队列的容量为13个微串数据
    unsigned short* read_data = (unsigned short*)malloc(13 * sizeof(unsigned short));//将队列中的所有数据写入read_data中

    unsigned char byte; // 用来缓存一个字节的Vidar数据  
    long bit_index = 0;
    // 读取文件的每一个字节，并将每个字节的比特位逐一提取到缓冲区  
    while (fread(&byte, 1, 1, fp1) == 1)
    {
        for (int i = 7; i >= 0; i--)
        {
            vidar_buf[bit_index++] = (byte >> i) & 1;
        }
    }
    if (bit_index == filesize)
    {
        printf("已将Vidar数据成功缓存到vidar_buf中\n");
    }
    else
    {
        printf("vidar_buf中缓存数据有误！\n");
        return;
    }

    // 加载预测模型
    StatisticsTable_32bit* table = loadModelFromBinFile_32bit(MODEL_FILE);
    if (table == NULL)
    {
        printf("模型加载失败！\n");
        free(table);
    }
    else
    {
        printf("模型加载成功！\n");
    }

    unsigned char* pre_flag = (unsigned char*)malloc(sizeof(char) * framesize);//用于标记某像素当前是一直预测0还是使用32位bit预测。标记为0表示使用32位bit预测
    unsigned short* mislength = (unsigned short*)malloc(sizeof(unsigned short) * framesize);//用于记录微串长度
    unsigned char* mis_count_2 = (unsigned char*)malloc(sizeof(unsigned char) * framesize);//用于记录某像素的数据是否已经完成2个微串的编码
    unsigned char* bit32_pos = (unsigned char*)malloc(sizeof(unsigned char) * framesize);//用于记录某个32位比特，已经预测到第几位了，初始化为0
    unsigned int* pre_buf_bit = (unsigned int*)malloc(sizeof(unsigned int) * framesize);//用于保存某像素的预测数据(32位bit数据)

    for (int i = 0; i < framesize; i++)//相关缓存区的初始化
    {
        pre_flag[i] = 0;
        mislength[i] = 0;
        mis_count_2[i] = 0;
        bit32_pos[i] = 0;
    }

    unsigned int pre_count = 0;
    unsigned int pre_right_count = 0;
    unsigned int T = 0;

    for (int k = 0; k < fnum; k++)
    {//逐帧处理
        unsigned char* p_frame_start = vidar_buf + k * framesize;//vidar缓存区中每帧数据的首地址
        unsigned char* p_buf = buf + k * framesize;//buf缓存区中每帧数据的首地址
        for (int i = 0; i < framesize; i++)//处理某帧数据
        {
            if (mis_count_2[i] < 2)//当前像素的数据还未完成2个完整微串的编码
            {//直接将数据写入buf中
                if (p_frame_start[i] == 0)
                {
                    p_buf[i] = 0;
                    mislength[i]++;
                }
                else
                {
                    p_buf[i] = 1;

                    if (mis_count_2[i] == 1)
                        addToQueue(mq, i, mislength[i]);//将第2个微串数据写入队列中（第1个微串数据不写入）  

                    mislength[i] = 0;//重置微串长度
                    mis_count_2[i]++;
                }
            }

            if (mis_count_2[i] == 2)//当完成2个完整微串的编码后，启动预测模型，并获取预测数据
            {   //需要在队列中写入12个第2个微串长度数据
                unsigned short data_2_mislength = 0;
                int size = getQueueSizeFromIndex(mq, i);
                //printf("%d", size);
                readQueueData(mq, i, &data_2_mislength);//在队列中获取第2个微串长度数据（此时队列中只有第2个微串长度数）
                for (int t = 0; t < 12; t++)
                    addToQueue(mq, i, data_2_mislength);

                int state_size = readQueueData(mq, i, read_data);//读取队列中的数据，并返回数据个数
                T = predictNextData_32bit(read_data, state_size, table);
                //printf("state_size=%d\n", state_size);
                if (T == 0)//一直预测为0
                {   //设置预测标记
                    pre_flag[i] = 1;
                }
                else//将状态放入pre_buf_bit中，该状态的值是由32位比特构成。
                {
                    pre_flag[i] = 0;
                    pre_buf_bit[i] = T;
                    bit32_pos[i] = 32;//当bit32_pos=0时，说明32位比特预测结束，如果此时还没有遇到1，那么就一直预测为0
                }
                mis_count_2[i]++;
            }
            else if (mis_count_2[i] > 2)//微串个数大于2时，对比预测值与实际值，如果预测正确，输出0，否则输出1
            {
                //先查看预测标记，是一直预测为0，还是预测32位比特数据(pre_buf_bit)
                if (pre_flag[i])//一直预测为0
                {
                    if (p_frame_start[i] == 0)//预测正确,输出0，并更新实际微串长度
                    {
                        p_buf[i] = 0;
                        mislength[i]++;

                        pre_count++;
                        pre_right_count++;
                    }
                    else//预测错误，更新队列,给出新的预测，并重置pre_flag
                    {
                        p_buf[i] = 1;
                        pre_flag[i] = 0;
                        addToQueue(mq, i, mislength[i]);//将实际微串数据写入队列中
                        mislength[i] = 0;
                        pre_count++;

                        //新的预测
                        int state_size = readQueueData(mq, i, read_data);//读取队列中的数据，并返回数据个数
                        T = predictNextData_32bit(read_data, state_size, table);
                        if (T == 0)//一直预测为0
                        {
                            //一直预测为0
                            pre_flag[i] = 1;
                        }
                        else//将状态放入pre_buf_bit中，该状态的值是由32位比特构成。
                        {
                            pre_flag[i] = 0;
                            pre_buf_bit[i] = T;
                            bit32_pos[i] = 32;
                        }
                    }
                }
                else//32位bit预测数据
                {
                    //先看看32位bit是否都预测完了
                    if (bit32_pos[i] == 0)//一直预测为0，直到遇到1为止
                    {
                        if (p_frame_start[i] == 0)//预测正确
                        {
                            p_buf[i] = 0;//输出0
                            mislength[i]++;//更新实际微串长度

                            pre_count++;
                            pre_right_count++;
                        }
                        else//预测错误
                        {
                            p_buf[i] = 1;//输出1                            
                            addToQueue(mq, i, mislength[i]);//将实际微串数据送入队列
                            mislength[i] = 0;//重置微串长度
                            pre_count++;

                            //新的预测
                            int state_size = readQueueData(mq, i, read_data);//读取队列中的数据，并返回数据个数
                            T = predictNextData_32bit(read_data, state_size, table);
                            if (T == 0)//一直预测为0
                            {
                                //一直预测为0
                                pre_flag[i] = 1;
                            }
                            else//将状态放入pre_buf_bit中
                            {
                                pre_flag[i] = 0;
                                pre_buf_bit[i] = T;
                                bit32_pos[i] = 32;
                            }
                        }
                    }
                    else//使用32位bit进行预测
                    {
                        //将pre_buf_bit[i]中的第bit32_pos[i]位的比特赋给bit
                        unsigned char bit = (pre_buf_bit[i] >> (bit32_pos[i] - 1) & 1);
                        if (p_frame_start[i] == bit)//预测正确
                        {
                            p_buf[i] = 0;//输出0

                            pre_count++;
                            pre_right_count++;
                            if (bit == 0)
                            {
                                bit32_pos[i]--;
                                mislength[i]++;
                            }
                            else//更新上下文
                            {
                                bit32_pos[i] = 0;
                                addToQueue(mq, i, mislength[i]);//将实际微串数据送入队列
                                mislength[i] = 0;

                                //新的预测
                                int state_size = readQueueData(mq, i, read_data);//读取队列中的数据，并返回数据个数
                                T = predictNextData_32bit(read_data, state_size, table);
                                if (T == 0)//一直预测为0
                                {
                                    //一直预测为0
                                    pre_flag[i] = 1;
                                }
                                else//将状态放入pre_buf_bit中，该状态的值是由32位比特构成。
                                {
                                    pre_flag[i] = 0;
                                    pre_buf_bit[i] = T;
                                    bit32_pos[i] = 32;//当bit32_pos=0时，说明32位比特预测结束，如果此时还没有遇到1，那么就一直预测为0
                                }
                            }
                        }
                        else//预测错误
                        {
                            pre_count++;

                            p_buf[i] = 1;//输出1  
                            if (bit == 0)//说明实际比特是1，要更新上下文了
                            {
                                bit32_pos[i] = 0;//重置
                                addToQueue(mq, i, mislength[i]);//将实际微串数据送入队列
                                mislength[i] = 0;//重置微串长度

                                //新的预测
                                int state_size = readQueueData(mq, i, read_data);//读取队列中的数据，并返回数据个数
                                T = predictNextData_32bit(read_data, state_size, table);
                                if (T == 0)//一直预测为0
                                {
                                    //一直预测为0
                                    pre_flag[i] = 1;
                                }
                                else//将状态放入pre_buf_bit中，该状态的值是由32位比特构成。
                                {
                                    pre_flag[i] = 0;
                                    pre_buf_bit[i] = T;
                                    bit32_pos[i] = 32;//当bit32_pos=0时，说明32位比特预测结束，如果此时还没有遇到1，那么就一直预测为0
                                }
                            }
                            else//实际比特是0，无需更新上下文,继续使用pre_buf_bit[i]中的下一位比特进行预测
                            {
                                bit32_pos[i]--;
                                mislength[i]++;
                            }
                        }
                    }
                }
            }
        }
    }

    printf("\n预测准确率为：%.4f\n", (float)pre_right_count / pre_count);

    if (fwrite(buf, sizeof(unsigned char), filesize, fp2) != filesize)
    {
        printf("写入文件失败！%s\n", ofn);
    }
    else
    {
        printf("写入文件成功！%s\n", ofn);
    }

    free(vidar_buf);
    free(buf);
    free(pre_buf_bit);
    free(pre_flag);
    free(read_data);
    free(mislength);
    free(mis_count_2);
    free(bit32_pos);
    destroyMultiQueue(mq);
    free(table);
    fclose(fp1);
    fclose(fp2);
    //system("pause");
}



void pre_16bit_to_32bit2vidar(const char* ifn, const char* ofn, int w, int h, int fnum)
{
    FILE* fp1, * fp2;
    fp1 = fopen(ifn, "rb");
    if (fp1 == NULL)
    {
        printf("文件打开失败！%s\n", ifn);
        return;
    }
    else
    {
        printf("文件打开成功！%s\n", ifn);
    }

    fp2 = fopen(ofn, "wb");
    if (fp2 == NULL)
    {
        printf("文件打开失败！%s\n", ofn);
        fclose(fp1);
        return;
    }
    else
    {
        printf("文件打开成功！%s\n", ofn);
    }

    int filesize = w * h * fnum;
    int framesize = w * h;

    unsigned char* buf = (unsigned char*)malloc(sizeof(unsigned char) * filesize);//输入的数据缓存区
    unsigned char* vidar_buf = (unsigned char*)malloc(sizeof(unsigned char) * filesize);//vidar数据缓存区
    MultiQueue* mq = createMultiQueue(framesize, 13);//创建w * h个队列，每个队列的容量为13个微串数据
    unsigned short* read_data = (unsigned short*)malloc(13 * sizeof(unsigned short));//将队列中的所有数据写入read_data中

    if (fread(buf, sizeof(unsigned char), w * h * fnum, fp1) == filesize)
    {
        printf("数据已成功读入buf中！\n");
    }
    else
    {
        printf("数据读取有误！\n");
        free(buf);
        fclose(fp1);
        fclose(fp2);
        return;
    }

    // 加载预测模型
    StatisticsTable_32bit* table = loadModelFromBinFile_32bit(MODEL_FILE);
    if (table == NULL)
    {
        printf("模型加载失败！\n");
        free(table);
    }
    else
    {
        printf("模型加载成功！\n");
    }

    unsigned char* pre_flag = (unsigned char*)malloc(sizeof(char) * framesize);//用于标记某像素当前是一直预测0还是使用32位bit预测。标记为0表示使用32位bit预测
    unsigned short* mislength = (unsigned short*)malloc(sizeof(unsigned short) * framesize);//用于记录微串长度
    unsigned char* mis_count_2 = (unsigned char*)malloc(sizeof(unsigned char) * framesize);//用于记录某像素的数据是否已经完成2个微串的编码
    unsigned char* bit32_pos = (unsigned char*)malloc(sizeof(unsigned char) * framesize);//用于记录某个32位比特，已经预测到第几位了，初始化为0
    unsigned int* pre_buf_bit = (unsigned int*)malloc(sizeof(unsigned int) * framesize);//用于保存某像素的预测数据(32位bit数据)


    for (int i = 0; i < framesize; i++)//相关缓存区的初始化
    {
        pre_flag[i] = 0;
        mislength[i] = 0;
        mis_count_2[i] = 0;
        bit32_pos[i] = 0;
    }

    unsigned int pre_count = 0;
    unsigned int pre_right_count = 0;
    unsigned int T = 0;

    for (int k = 0; k < fnum; k++)
    {//逐帧处理
        unsigned char* p_frame_start = vidar_buf + k * framesize;//vidar缓存区中每帧数据的首地址
        unsigned char* p_buf = buf + k * framesize;//buf缓存区中每帧数据的首地址
        for (int i = 0; i < framesize; i++)//处理某帧数据
        {
            if (mis_count_2[i] < 2)//当前像素的数据还未完成2个完整微串的编码
            {//直接将数据写入buf中，并将完整微串送入队列中
                if (p_buf[i] == 0)
                {
                    p_frame_start[i] = 0;
                    mislength[i]++;
                }
                else
                {
                    p_frame_start[i] = 1;
                    if (mis_count_2[i] == 1)
                        addToQueue(mq, i, mislength[i]);//将第2个微串数据写入队列中（第1个微串数据不写入）  
                    mislength[i] = 0;//重置微串长度
                    mis_count_2[i]++;
                }
            }

            if (mis_count_2[i] == 2)//当完成2个完整微串的编码后，启动预测模型，并获取预测数据
            {
                unsigned short data_2_mislength = 0;
                readQueueData(mq, i, &data_2_mislength);//在队列中获取第2个微串长度数据（此时队列中只有第2个微串长度数）
                for (int t = 0; t < 12; t++)
                    addToQueue(mq, i, data_2_mislength);

                int state_size = readQueueData(mq, i, read_data);//读取队列中的数据，并返回数据个数
                T = predictNextData_32bit(read_data, state_size, table);
                if (T == 0)//一直预测为0
                {   //设置预测标记
                    pre_flag[i] = 1;
                }
                else//将状态放入pre_buf_bit中，该状态的值是由32位比特构成。
                {
                    pre_flag[i] = 0;
                    pre_buf_bit[i] = T;
                    bit32_pos[i] = 32;//当bit32_pos=0时，说明32位比特预测结束，如果此时还没有遇到1，那么就一直预测为0
                }
                mis_count_2[i]++;
            }
            else if (mis_count_2[i] > 2)//微串个数大于2时，对比预测值与实际值，如果预测正确，输出0，否则输出1
            {
                //先查看预测标记，是一直预测为0，还是预测32位比特数据(pre_buf_bit)
                if (pre_flag[i])//一直预测为0
                {
                    if (p_buf[i] == 0)//说明预测正确,输出0，并更新实际微串长度
                    {
                        p_frame_start[i] = 0;
                        mislength[i]++;
                    }
                    else//预测错误，更新队列,给出新的预测，并重置pre_flag
                    {
                        p_frame_start[i] = 1;
                        pre_flag[i] = 0;
                        addToQueue(mq, i, mislength[i]);//将实际微串数据写入队列中
                        mislength[i] = 0;
                        pre_count++;

                        //新的预测
                        int state_size = readQueueData(mq, i, read_data);//读取队列中的数据，并返回数据个数
                        T = predictNextData_32bit(read_data, state_size, table);
                        if (T == 0)//一直预测为0
                        {
                            //一直预测为0
                            pre_flag[i] = 1;
                        }
                        else//将状态放入pre_buf_bit中，该状态的值是由32位比特构成。
                        {
                            pre_flag[i] = 0;
                            pre_buf_bit[i] = T;
                            bit32_pos[i] = 32;
                        }
                    }
                }
                else//32位bit预测数据
                {
                    //先看看32位bit是否都预测完了
                    if (bit32_pos[i] == 0)//一直预测为0，直到遇到1为止
                    {
                        if (p_buf[i] == 0)//预测正确
                        {
                            p_frame_start[i] = 0;//输出预测值0
                            mislength[i]++;//更新实际微串长度
                        }
                        else//预测错误
                        {
                            p_frame_start[i] = 1;//输出1-预测值                            
                            addToQueue(mq, i, mislength[i]);//将实际微串数据送入队列
                            mislength[i] = 0;//重置微串长度

                            //新的预测
                            int state_size = readQueueData(mq, i, read_data);//读取队列中的数据，并返回数据个数
                            T = predictNextData_32bit(read_data, state_size, table);
                            if (T == 0)//一直预测为0
                            {
                                //一直预测为0
                                pre_flag[i] = 1;
                            }
                            else//将状态放入pre_buf_bit中，该状态的值是由32位比特构成。
                            {
                                pre_flag[i] = 0;
                                pre_buf_bit[i] = T;
                                bit32_pos[i] = 32;
                            }
                        }
                    }
                    else//使用32位bit进行预测
                    {
                        //将pre_buf_bit[i]中的第bit32_pos[i]位的比特赋给bit
                        unsigned char bit = (pre_buf_bit[i] >> (bit32_pos[i] - 1) & 1);
                        if (p_buf[i] == 0)//预测正确
                        {
                            p_frame_start[i] = bit;//输出预测值                          
                            if (bit == 0)
                            {
                                bit32_pos[i]--;
                                mislength[i]++;
                            }
                            else//更新上下文
                            {
                                bit32_pos[i] = 0;
                                addToQueue(mq, i, mislength[i]);//将实际微串数据送入队列
                                mislength[i] = 0;

                                //新的预测
                                int state_size = readQueueData(mq, i, read_data);//读取队列中的数据，并返回数据个数
                                T = predictNextData_32bit(read_data, state_size, table);
                                if (T == 0)//一直预测为0
                                {
                                    //一直预测为0
                                    pre_flag[i] = 1;
                                }
                                else//将状态放入pre_buf_bit中，该状态的值是由32位比特构成。
                                {
                                    pre_flag[i] = 0;
                                    pre_buf_bit[i] = T;
                                    bit32_pos[i] = 32;//当bit32_pos=0时，说明32位比特预测结束，如果此时还没有遇到1，那么就一直预测为0
                                }
                            }
                        }
                        else//预测错误
                        {
                            p_frame_start[i] = 1 - bit;//输出1-预测值  
                            if (bit == 0)//说明实际比特是1，要更新上下文了
                            {
                                bit32_pos[i] = 0;//重置
                                addToQueue(mq, i, mislength[i]);//将实际微串数据送入队列
                                mislength[i] = 0;//重置微串长度

                                //新的预测
                                int state_size = readQueueData(mq, i, read_data);//读取队列中的数据，并返回数据个数
                                T = predictNextData_32bit(read_data, state_size, table);
                                if (T == 0)//一直预测为0
                                {
                                    //一直预测为0
                                    pre_flag[i] = 1;
                                }
                                else//将状态放入pre_buf_bit中，该状态的值是由32位比特构成。
                                {
                                    pre_flag[i] = 0;
                                    pre_buf_bit[i] = T;
                                    bit32_pos[i] = 32;
                                }
                            }
                            else//实际比特是0，无需更新上下文,继续使用pre_buf_bit[i]中的下一位比特进行预测
                            {
                                bit32_pos[i]--;
                                mislength[i]++;
                            }
                        }
                    }

                }

            }
        }
    }

    unsigned char byte = 0; // 用来存储一个重组的字节
    long bit_index = 0;     // 当前读取到的比特索引
    long buf_size = w * h * fnum; // 缓存区总大小

    // 遍历缓存区，按8比特重组为一个字节
    while (bit_index < buf_size)
    {
        byte = 0; // 清空字节
        for (int i = 7; i >= 0 && bit_index < buf_size; i--)
        {
            // 将缓存区中的每一位移入字节的对应位置
            byte |= (vidar_buf[bit_index++] & 1) << i;
        }
        // 将重组的字节写入文件
        fwrite(&byte, 1, 1, fp2);
    }
    printf("写入文件成功！\n");

    free(vidar_buf);
    free(buf);
    free(pre_buf_bit);
    free(pre_flag);
    free(read_data);
    free(mislength);
    free(mis_count_2);
    free(bit32_pos);
    destroyMultiQueue(mq);
    free(table);
    fclose(fp1);
    fclose(fp2);
    //system("pause");
}


// 16bit上下文预测接下来的16bit数据
// 
// 像素的前2个微串长度数据不做预测，设第2个完整的微串长度数据为M。
// 等获取到第2个完整微串长度数据时，将上下文更新为13个，并启动预测模型
//   如果预测函数返回值为0，说明16个预测比特均为0，一直预测为0.
//   如果16个预测比特预测完了，还没有更新上下文，同样一直预测为0
// 其他情况，就逐比特进行预测
void vidar2pre_16bit_to_16bit(const char* ifn, const char* ofn, int w, int h, int fnum)
{
    FILE* fp1, * fp2;
    fp1 = fopen(ifn, "rb");
    if (fp1 == NULL)
    {
        printf("文件打开失败！%s\n", ifn);
        return;
    }
    else
    {
        printf("文件打开成功！%s\n", ifn);
    }

    fp2 = fopen(ofn, "wb");
    if (fp2 == NULL)
    {
        printf("文件打开失败！%s\n", ofn);
        fclose(fp1);
        return;
    }
    else
    {
        printf("文件打开成功！%s\n", ofn);
    }

    int filesize = w * h * fnum;
    int framesize = w * h;
    unsigned char* vidar_buf = (unsigned char*)malloc(sizeof(unsigned char) * filesize);//vidar数据缓存区
    unsigned char* buf = (unsigned char*)malloc(sizeof(unsigned char) * filesize);//输出的数据缓存区
    MultiQueue* mq = createMultiQueue(framesize, 13);//创建w * h个队列，每个队列的容量为13个微串数据
    unsigned short* read_data = (unsigned short*)malloc(13 * sizeof(unsigned short));//将队列中的所有数据写入read_data中

    unsigned char byte; // 用来缓存一个字节的Vidar数据  
    long bit_index = 0;
    // 读取文件的每一个字节，并将每个字节的比特位逐一提取到缓冲区  
    while (fread(&byte, 1, 1, fp1) == 1)
    {
        for (int i = 7; i >= 0; i--)
        {
            vidar_buf[bit_index++] = (byte >> i) & 1;
        }
    }
    if (bit_index == filesize)
    {
        printf("已将Vidar数据成功缓存到vidar_buf中\n");
    }
    else
    {
        printf("vidar_buf中缓存数据有误！\n");
        return;
    }

    // 加载预测模型
    StatisticsTable_16bit* table = loadModelFromBinFile_16bit(MODEL_FILE);
    if (table == NULL)
    {
        printf("模型加载失败！\n");
        free(table);
    }
    else
    {
        printf("模型加载成功！\n");
    }

    unsigned char* pre_flag = (unsigned char*)malloc(sizeof(char) * framesize);//用于标记某像素当前是一直预测0还是使用16位bit预测。标记为0表示使用16位bit预测
    unsigned short* mislength = (unsigned short*)malloc(sizeof(unsigned short) * framesize);//用于记录微串长度
    unsigned char* mis_count_2 = (unsigned char*)malloc(sizeof(unsigned char) * framesize);//用于记录某像素的数据是否已经完成2个微串的编码
    unsigned char* bit16_pos = (unsigned char*)malloc(sizeof(unsigned char) * framesize);//用于记录某个16位比特，已经预测到第几位了，初始化为0
    unsigned short* pre_buf_bit = (unsigned short*)malloc(sizeof(unsigned short) * framesize);//用于保存某像素的预测数据(16位bit数据)

    for (int i = 0; i < framesize; i++)//相关缓存区的初始化
    {
        pre_flag[i] = 0;
        mislength[i] = 0;
        mis_count_2[i] = 0;
        bit16_pos[i] = 0;
    }

    unsigned int pre_count = 0;
    unsigned int pre_right_count = 0;
    unsigned int T = 0;

    for (int k = 0; k < fnum; k++)
    {//逐帧处理
        unsigned char* p_frame_start = vidar_buf + k * framesize;//vidar缓存区中每帧数据的首地址
        unsigned char* p_buf = buf + k * framesize;//buf缓存区中每帧数据的首地址
        for (int i = 0; i < framesize; i++)//处理某帧数据
        {
            if (mis_count_2[i] < 2)//当前像素的数据还未完成2个完整微串的编码
            {//直接将数据写入buf中
                if (p_frame_start[i] == 0)
                {
                    p_buf[i] = 0;
                    mislength[i]++;
                }
                else
                {
                    p_buf[i] = 1;

                    if (mis_count_2[i] == 1)
                        addToQueue(mq, i, mislength[i]);//将第2个微串数据写入队列中（第1个微串数据不写入）  

                    mislength[i] = 0;//重置微串长度
                    mis_count_2[i]++;
                }
            }

            if (mis_count_2[i] == 2)//当完成2个完整微串的编码后，启动预测模型，并获取预测数据
            {   //需要在队列中写入12个第2个微串长度数据
                unsigned short data_2_mislength = 0;
                int size = getQueueSizeFromIndex(mq, i);
                //printf("%d", size);
                readQueueData(mq, i, &data_2_mislength);//在队列中获取第2个微串长度数据（此时队列中只有第2个微串长度数）
                for (int t = 0; t < 12; t++)
                    addToQueue(mq, i, data_2_mislength);

                int state_size = readQueueData(mq, i, read_data);//读取队列中的数据，并返回数据个数
                T = predictNextData_16bit(read_data, state_size, table);
                //printf("state_size=%d\n", state_size);
                if (T == 0)//一直预测为0
                {   //设置预测标记
                    pre_flag[i] = 1;
                }
                else//将状态放入pre_buf_bit中，该状态的值是由16位比特构成。
                {
                    pre_flag[i] = 0;
                    pre_buf_bit[i] = T;
                    bit16_pos[i] = 16;//当bit16_pos=0时，说明16位比特预测结束，如果此时还没有遇到1，那么就一直预测为0
                }
                mis_count_2[i]++;
            }
            else if (mis_count_2[i] > 2)//微串个数大于2时，对比预测值与实际值，如果预测正确，输出0，否则输出1
            {
                //先查看预测标记，是一直预测为0，还是预测16位比特数据(pre_buf_bit)
                if (pre_flag[i])//一直预测为0
                {
                    if (p_frame_start[i] == 0)//预测正确,输出0，并更新实际微串长度
                    {
                        p_buf[i] = 0;
                        mislength[i]++;

                        pre_count++;
                        pre_right_count++;
                    }
                    else//预测错误，更新队列,给出新的预测，并重置pre_flag
                    {
                        p_buf[i] = 1;
                        pre_flag[i] = 0;
                        addToQueue(mq, i, mislength[i]);//将实际微串数据写入队列中
                        mislength[i] = 0;
                        pre_count++;

                        //新的预测
                        int state_size = readQueueData(mq, i, read_data);//读取队列中的数据，并返回数据个数
                        T = predictNextData_16bit(read_data, state_size, table);
                        if (T == 0)//一直预测为0
                        {
                            //一直预测为0
                            pre_flag[i] = 1;
                        }
                        else//将状态放入pre_buf_bit中，该状态的值是由16位比特构成。
                        {
                            pre_flag[i] = 0;
                            pre_buf_bit[i] = T;
                            bit16_pos[i] = 16;
                        }
                    }
                }
                else//16位bit预测数据
                {
                    //先看看16位bit是否都预测完了
                    if (bit16_pos[i] == 0)//一直预测为0，直到遇到1为止
                    {
                        if (p_frame_start[i] == 0)//预测正确
                        {
                            p_buf[i] = 0;//输出0
                            mislength[i]++;//更新实际微串长度

                            pre_count++;
                            pre_right_count++;
                        }
                        else//预测错误
                        {
                            p_buf[i] = 1;//输出1                            
                            addToQueue(mq, i, mislength[i]);//将实际微串数据送入队列
                            mislength[i] = 0;//重置微串长度
                            pre_count++;

                            //新的预测
                            int state_size = readQueueData(mq, i, read_data);//读取队列中的数据，并返回数据个数
                            T = predictNextData_16bit(read_data, state_size, table);
                            if (T == 0)//一直预测为0
                            {
                                //一直预测为0
                                pre_flag[i] = 1;
                            }
                            else//将状态放入pre_buf_bit中
                            {
                                pre_flag[i] = 0;
                                pre_buf_bit[i] = T;
                                bit16_pos[i] = 16;
                            }
                        }
                    }
                    else//使用16位bit进行预测
                    {
                        //将pre_buf_bit[i]中的第bit16_pos[i]位的比特赋给bit
                        unsigned char bit = (pre_buf_bit[i] >> (bit16_pos[i] - 1) & 1);
                        if (p_frame_start[i] == bit)//预测正确
                        {
                            p_buf[i] = 0;//输出0

                            pre_count++;
                            pre_right_count++;
                            if (bit == 0)
                            {
                                bit16_pos[i]--;
                                mislength[i]++;
                            }
                            else//更新上下文
                            {
                                bit16_pos[i] = 0;
                                addToQueue(mq, i, mislength[i]);//将实际微串数据送入队列
                                mislength[i] = 0;

                                //新的预测
                                int state_size = readQueueData(mq, i, read_data);//读取队列中的数据，并返回数据个数
                                T = predictNextData_16bit(read_data, state_size, table);
                                if (T == 0)//一直预测为0
                                {
                                    //一直预测为0
                                    pre_flag[i] = 1;
                                }
                                else//将状态放入pre_buf_bit中，该状态的值是由16位比特构成。
                                {
                                    pre_flag[i] = 0;
                                    pre_buf_bit[i] = T;
                                    bit16_pos[i] = 16;//当bit16_pos=0时，说明16位比特预测结束，如果此时还没有遇到1，那么就一直预测为0
                                }
                            }
                        }
                        else//预测错误
                        {
                            pre_count++;

                            p_buf[i] = 1;//输出1  
                            if (bit == 0)//说明实际比特是1，要更新上下文了
                            {
                                bit16_pos[i] = 0;//重置
                                addToQueue(mq, i, mislength[i]);//将实际微串数据送入队列
                                mislength[i] = 0;//重置微串长度

                                //新的预测
                                int state_size = readQueueData(mq, i, read_data);//读取队列中的数据，并返回数据个数
                                T = predictNextData_16bit(read_data, state_size, table);
                                if (T == 0)//一直预测为0
                                {
                                    //一直预测为0
                                    pre_flag[i] = 1;
                                }
                                else//将状态放入pre_buf_bit中，该状态的值是由16位比特构成。
                                {
                                    pre_flag[i] = 0;
                                    pre_buf_bit[i] = T;
                                    bit16_pos[i] = 16;//当bit16_pos=0时，说明16位比特预测结束，如果此时还没有遇到1，那么就一直预测为0
                                }
                            }
                            else//实际比特是0，无需更新上下文,继续使用pre_buf_bit[i]中的下一位比特进行预测
                            {
                                bit16_pos[i]--;
                                mislength[i]++;
                            }
                        }
                    }
                }
            }
        }
    }

    printf("\n预测准确率为：%.4f\n", (float)pre_right_count / pre_count);

    if (fwrite(buf, sizeof(unsigned char), filesize, fp2) != filesize)
    {
        printf("写入文件失败！%s\n", ofn);
    }
    else
    {
        printf("写入文件成功！%s\n", ofn);
    }

    free(vidar_buf);
    free(buf);
    free(pre_buf_bit);
    free(pre_flag);
    free(read_data);
    free(mislength);
    free(mis_count_2);
    free(bit16_pos);
    destroyMultiQueue(mq);
    free(table);
    fclose(fp1);
    fclose(fp2);
    //system("pause");
}




// 16bit上下文预测接下来的8bit数据
// 
// 像素的前2个微串长度数据不做预测，设第2个完整的微串长度数据为M。
// 等获取到第2个完整微串长度数据时，将上下文更新为13个，并启动预测模型
//   如果预测函数返回值为0，说明8个预测比特均为0，一直预测为0.
//   如果8个预测比特预测完了，还没有更新上下文，同样一直预测为0
// 其他情况，就逐比特进行预测
void vidar2pre_16bit_to_8bit(const char* ifn, const char* ofn, int w, int h, int fnum)
{
    FILE* fp1, * fp2;
    fp1 = fopen(ifn, "rb");
    if (fp1 == NULL)
    {
        printf("文件打开失败！%s\n", ifn);
        return;
    }
    else
    {
        printf("文件打开成功！%s\n", ifn);
    }

    fp2 = fopen(ofn, "wb");
    if (fp2 == NULL)
    {
        printf("文件打开失败！%s\n", ofn);
        fclose(fp1);
        return;
    }
    else
    {
        printf("文件打开成功！%s\n", ofn);
    }

    int filesize = w * h * fnum;
    int framesize = w * h;
    unsigned char* vidar_buf = (unsigned char*)malloc(sizeof(unsigned char) * filesize);//vidar数据缓存区
    unsigned char* buf = (unsigned char*)malloc(sizeof(unsigned char) * filesize);//输出的数据缓存区
    MultiQueue* mq = createMultiQueue(framesize, 13);//创建w * h个队列，每个队列的容量为13个微串数据
    unsigned short* read_data = (unsigned short*)malloc(13 * sizeof(unsigned short));//将队列中的所有数据写入read_data中

    unsigned char byte; // 用来缓存一个字节的Vidar数据  
    long bit_index = 0;
    // 读取文件的每一个字节，并将每个字节的比特位逐一提取到缓冲区  
    while (fread(&byte, 1, 1, fp1) == 1)
    {
        for (int i = 7; i >= 0; i--)
        {
            vidar_buf[bit_index++] = (byte >> i) & 1;
        }
    }
    if (bit_index == filesize)
    {
        printf("已将Vidar数据成功缓存到vidar_buf中\n");
    }
    else
    {
        printf("vidar_buf中缓存数据有误！\n");
        return;
    }

    // 加载预测模型
    StatisticsTable_8bit* table = loadModelFromBinFile_8bit(MODEL_FILE);
    if (table == NULL)
    {
        printf("模型加载失败！\n");
        free(table);
    }
    else
    {
        printf("模型加载成功！\n");
    }

    unsigned char* pre_flag = (unsigned char*)malloc(sizeof(char) * framesize);//用于标记某像素当前是一直预测0还是使用8位bit预测。标记为0表示使用8位bit预测
    unsigned short* mislength = (unsigned short*)malloc(sizeof(unsigned short) * framesize);//用于记录微串长度
    unsigned char* mis_count_2 = (unsigned char*)malloc(sizeof(unsigned char) * framesize);//用于记录某像素的数据是否已经完成2个微串的编码
    unsigned char* bit8_pos = (unsigned char*)malloc(sizeof(unsigned char) * framesize);//用于记录某个8位比特，已经预测到第几位了，初始化为0
    unsigned char* pre_buf_bit = (unsigned char*)malloc(sizeof(unsigned char) * framesize);//用于保存某像素的预测数据(8位bit数据)

    for (int i = 0; i < framesize; i++)//相关缓存区的初始化
    {
        pre_flag[i] = 0;
        mislength[i] = 0;
        mis_count_2[i] = 0;
        bit8_pos[i] = 0;
    }

    unsigned int pre_count = 0;
    unsigned int pre_right_count = 0;
    unsigned int T = 0;

    for (int k = 0; k < fnum; k++)
    {//逐帧处理
        unsigned char* p_frame_start = vidar_buf + k * framesize;//vidar缓存区中每帧数据的首地址
        unsigned char* p_buf = buf + k * framesize;//buf缓存区中每帧数据的首地址
        for (int i = 0; i < framesize; i++)//处理某帧数据
        {
            if (mis_count_2[i] < 2)//当前像素的数据还未完成2个完整微串的编码
            {//直接将数据写入buf中
                if (p_frame_start[i] == 0)
                {
                    p_buf[i] = 0;
                    mislength[i]++;
                }
                else
                {
                    p_buf[i] = 1;

                    if (mis_count_2[i] == 1)
                        addToQueue(mq, i, mislength[i]);//将第2个微串数据写入队列中（第1个微串数据不写入）  

                    mislength[i] = 0;//重置微串长度
                    mis_count_2[i]++;
                }
            }

            if (mis_count_2[i] == 2)//当完成2个完整微串的编码后，启动预测模型，并获取预测数据
            {   //需要在队列中写入12个第2个微串长度数据
                unsigned short data_2_mislength = 0;
                int size = getQueueSizeFromIndex(mq, i);
                //printf("%d", size);
                readQueueData(mq, i, &data_2_mislength);//在队列中获取第2个微串长度数据（此时队列中只有第2个微串长度数）
                for (int t = 0; t < 12; t++)
                    addToQueue(mq, i, data_2_mislength);

                int state_size = readQueueData(mq, i, read_data);//读取队列中的数据，并返回数据个数
                T = predictNextData_8bit(read_data, state_size, table);
                //printf("state_size=%d\n", state_size);
                if (T == 0)//一直预测为0
                {   //设置预测标记
                    pre_flag[i] = 1;
                }
                else//将状态放入pre_buf_bit中，该状态的值是由8位比特构成。
                {
                    pre_flag[i] = 0;
                    pre_buf_bit[i] = T;
                    bit8_pos[i] = 8;//当bit8_pos=0时，说明8位比特预测结束，如果此时还没有遇到1，那么就一直预测为0
                }
                mis_count_2[i]++;
            }
            else if (mis_count_2[i] > 2)//微串个数大于2时，对比预测值与实际值，如果预测正确，输出0，否则输出1
            {
                //先查看预测标记，是一直预测为0，还是预测8位比特数据(pre_buf_bit)
                if (pre_flag[i])//一直预测为0
                {
                    if (p_frame_start[i] == 0)//预测正确,输出0，并更新实际微串长度
                    {
                        p_buf[i] = 0;
                        mislength[i]++;

                        pre_count++;
                        pre_right_count++;
                    }
                    else//预测错误，更新队列,给出新的预测，并重置pre_flag
                    {
                        p_buf[i] = 1;
                        pre_flag[i] = 0;
                        addToQueue(mq, i, mislength[i]);//将实际微串数据写入队列中
                        mislength[i] = 0;
                        pre_count++;

                        //新的预测
                        int state_size = readQueueData(mq, i, read_data);//读取队列中的数据，并返回数据个数
                        T = predictNextData_8bit(read_data, state_size, table);
                        if (T == 0)//一直预测为0
                        {
                            //一直预测为0
                            pre_flag[i] = 1;
                        }
                        else//将状态放入pre_buf_bit中，该状态的值是由8位比特构成。
                        {
                            pre_flag[i] = 0;
                            pre_buf_bit[i] = T;
                            bit8_pos[i] = 8;
                        }
                    }
                }
                else//8位bit预测数据
                {
                    //先看看8位bit是否都预测完了
                    if (bit8_pos[i] == 0)//一直预测为0，直到遇到1为止
                    {
                        if (p_frame_start[i] == 0)//预测正确
                        {
                            p_buf[i] = 0;//输出0
                            mislength[i]++;//更新实际微串长度

                            pre_count++;
                            pre_right_count++;
                        }
                        else//预测错误
                        {
                            p_buf[i] = 1;//输出1                            
                            addToQueue(mq, i, mislength[i]);//将实际微串数据送入队列
                            mislength[i] = 0;//重置微串长度
                            pre_count++;

                            //新的预测
                            int state_size = readQueueData(mq, i, read_data);//读取队列中的数据，并返回数据个数
                            T = predictNextData_8bit(read_data, state_size, table);
                            if (T == 0)//一直预测为0
                            {
                                //一直预测为0
                                pre_flag[i] = 1;
                            }
                            else//将状态放入pre_buf_bit中
                            {
                                pre_flag[i] = 0;
                                pre_buf_bit[i] = T;
                                bit8_pos[i] = 8;
                            }
                        }
                    }
                    else//使用8位bit进行预测
                    {
                        //将pre_buf_bit[i]中的第bit8_pos[i]位的比特赋给bit
                        unsigned char bit = (pre_buf_bit[i] >> (bit8_pos[i] - 1) & 1);
                        if (p_frame_start[i] == bit)//预测正确
                        {
                            p_buf[i] = 0;//输出0

                            pre_count++;
                            pre_right_count++;
                            if (bit == 0)
                            {
                                bit8_pos[i]--;
                                mislength[i]++;
                            }
                            else//更新上下文
                            {
                                bit8_pos[i] = 0;
                                addToQueue(mq, i, mislength[i]);//将实际微串数据送入队列
                                mislength[i] = 0;

                                //新的预测
                                int state_size = readQueueData(mq, i, read_data);//读取队列中的数据，并返回数据个数
                                T = predictNextData_8bit(read_data, state_size, table);
                                if (T == 0)//一直预测为0
                                {
                                    //一直预测为0
                                    pre_flag[i] = 1;
                                }
                                else//将状态放入pre_buf_bit中，该状态的值是由8位比特构成。
                                {
                                    pre_flag[i] = 0;
                                    pre_buf_bit[i] = T;
                                    bit8_pos[i] = 8;//当bit8_pos=0时，说明8位比特预测结束，如果此时还没有遇到1，那么就一直预测为0
                                }
                            }
                        }
                        else//预测错误
                        {
                            pre_count++;

                            p_buf[i] = 1;//输出1  
                            if (bit == 0)//说明实际比特是1，要更新上下文了
                            {
                                bit8_pos[i] = 0;//重置
                                addToQueue(mq, i, mislength[i]);//将实际微串数据送入队列
                                mislength[i] = 0;//重置微串长度

                                //新的预测
                                int state_size = readQueueData(mq, i, read_data);//读取队列中的数据，并返回数据个数
                                T = predictNextData_8bit(read_data, state_size, table);
                                if (T == 0)//一直预测为0
                                {
                                    //一直预测为0
                                    pre_flag[i] = 1;
                                }
                                else//将状态放入pre_buf_bit中，该状态的值是由8位比特构成。
                                {
                                    pre_flag[i] = 0;
                                    pre_buf_bit[i] = T;
                                    bit8_pos[i] = 8;//当bit8_pos=0时，说明8位比特预测结束，如果此时还没有遇到1，那么就一直预测为0
                                }
                            }
                            else//实际比特是0，无需更新上下文,继续使用pre_buf_bit[i]中的下一位比特进行预测
                            {
                                bit8_pos[i]--;
                                mislength[i]++;
                            }
                        }
                    }
                }
            }
        }
    }

    printf("\n预测准确率为：%.4f\n", (float)pre_right_count / pre_count);

    if (fwrite(buf, sizeof(unsigned char), filesize, fp2) != filesize)
    {
        printf("写入文件失败！%s\n", ofn);
    }
    else
    {
        printf("写入文件成功！%s\n", ofn);
    }

    free(vidar_buf);
    free(buf);
    free(pre_buf_bit);
    free(pre_flag);
    free(read_data);
    free(mislength);
    free(mis_count_2);
    free(bit8_pos);
    destroyMultiQueue(mq);
    free(table);
    fclose(fp1);
    fclose(fp2);
    //system("pause");
}












//空间相关性
//通过像素索引返回其上方像素与左侧像素的预测正误情况
//返回值0/1    0表示不需要进行预测校正，1则需要进行预测校正

//除第1行和第1列外的像素。
//在预测时，需要参考其相邻左侧和上方像素的预测结果来判断当前是否需要做预测校正
//1.如果某像素“上”预测正确，“左”预测错误.那么当前预测也大概率正确。
//2.如果某像素“上” 预测错误，“左”预测错误.那么当前预测也大概率错误。
//3.如果某像素“上” 预测正确，“左” 预测错误.
//  那么需要观察该像素的左侧像素是否出现连续预测错误，来决定该像素是否需要校正。
//  如果是，那么该像素大概率也会预测错误，需要预测校正。
//4.如果某像素“上” 预测错误，“左” 预测正确，
//  那么需要观察该像素的上方像素是否出现连续预测错误，来决定该像素是否需要校正。
//  如果是，那么该像素大概率也会预测错误，需要预测校正。
int space_pre(unsigned char* space_data, int w, int h, int pix_pos)
{
    if (pix_pos == 0 || pix_pos == 1 || pix_pos == w)
    {
        // 第1行或第1列的前2个像素
        return 0;
    }
    else if (pix_pos < w)
    {
        // 第1行像素，参考左侧连续2个像素
        int left_one = space_data[pix_pos - 1];
        int left_two = space_data[pix_pos - 2];
        if (left_one == left_two)
            return left_one;
        else
            return 0;
    }
    else if (pix_pos % w == 0)
    {
        // 第1列像素，参考正上方连续2个像素（确保不越界）
        int above_one = space_data[pix_pos - w];
        if (pix_pos >= 2 * w)
        {
            int above_two = space_data[pix_pos - 2 * w];
            if (above_one == above_two)
                return above_one;
        }
        return 0;
    }
    else if ((pix_pos >= w && pix_pos < 2 * w) || pix_pos % w == 1)
    {
        // 第2行或第2列像素，参考上方和左侧的1个像素
        int left_one = space_data[pix_pos - 1];
        int above_one = space_data[pix_pos - w];
        if (left_one == above_one)
            return left_one;
        else
            return 0;
    }
    else
    {
        // 其他情况，参考上方2个像素和左侧2个像素（确保上方不越界）
        int left_one = space_data[pix_pos - 1];
        int left_two = space_data[pix_pos - 2];
        int above_one = space_data[pix_pos - w];
        int above_two = space_data[pix_pos - 2 * w];

        if (left_one == left_two)
            return left_one;
        else if (above_one == above_two)
            return above_one;
        else if (left_one == above_one)
            return left_one;
        else
            return 0;
    }
}


//添加空间相关性
//除第1行和第1列外的像素。
//在预测时，需要参考其相邻左侧和上方像素的预测结果来判断当前是否需要做预测校正
//1.如果某像素“上”预测正确，“左”预测错误.那么当前预测也大概率正确。
//2.如果某像素“上” 预测错误，“左”预测错误.那么当前预测也大概率错误。
//3.如果某像素“上” 预测正确，“左” 预测错误.
//  那么需要观察该像素的左侧像素是否出现连续预测错误，来决定该像素是否需要校正。
//  如果是，那么该像素大概率也会预测错误，需要预测校正。
//4.如果某像素“上” 预测错误，“左” 预测正确，
//  那么需要观察该像素的上方像素是否出现连续预测错误，来决定该像素是否需要校正。
//  如果是，那么该像素大概率也会预测错误，需要预测校正。
//void vidar2pre_16bit_to_16bit_space(const char* ifn, const char* ofn, int w, int h, int fnum)
//{
//    FILE* fp1, * fp2;
//    fp1 = fopen(ifn, "rb");
//    if (fp1 == NULL)
//    {
//        printf("文件打开失败！%s\n", ifn);
//        return;
//    }
//    else
//    {
//        printf("文件打开成功！%s\n", ifn);
//    }
//
//    fp2 = fopen(ofn, "wb");
//    if (fp2 == NULL)
//    {
//        printf("文件打开失败！%s\n", ofn);
//        fclose(fp1);
//        return;
//    }
//    else
//    {
//        printf("文件打开成功！%s\n", ofn);
//    }
//
//    int filesize = w * h * fnum;
//    int framesize = w * h;
//    unsigned char* vidar_buf = (unsigned char*)malloc(sizeof(unsigned char) * filesize);//vidar数据缓存区
//    unsigned char* buf = (unsigned char*)malloc(sizeof(unsigned char) * filesize);//输出的数据缓存区
//    MultiQueue* mq = createMultiQueue(framesize, 13);//创建w * h个队列，每个队列的容量为13个微串数据
//    unsigned short* read_data = (unsigned short*)malloc(13 * sizeof(unsigned short));//将队列中的所有数据写入read_data中
//
//    unsigned char byte; // 用来缓存一个字节的Vidar数据  
//    long bit_index = 0;
//    // 读取文件的每一个字节，并将每个字节的比特位逐一提取到缓冲区  
//    while (fread(&byte, 1, 1, fp1) == 1)
//    {
//        for (int i = 7; i >= 0; i--)
//        {
//            vidar_buf[bit_index++] = (byte >> i) & 1;
//        }
//    }
//    if (bit_index == filesize)
//    {
//        printf("已将Vidar数据成功缓存到vidar_buf中\n");
//    }
//    else
//    {
//        printf("vidar_buf中缓存数据有误！\n");
//        return;
//    }
//
//    // 加载预测模型
//    StatisticsTable* table = loadModelFromBinFile_16bit("prediction_model2025_7_17_16bit_20序列N1.bin");
//    if (table == NULL)
//    {
//        printf("模型加载失败！\n");
//        free(table);
//    }
//    else
//    {
//        printf("模型加载成功！\n");
//    }
//
//    //加载空间预测模型
//    unsigned char* space_table = load_space_table("space_table_7_17(400x50)_N1.bin");
//
//    unsigned char* pre_flag = (unsigned char*)malloc(sizeof(char) * framesize);//用于标记某像素当前是一直预测0还是使用16位bit预测。标记为0表示使用16位bit预测
//    unsigned short* mislength = (unsigned short*)malloc(sizeof(unsigned short) * framesize);//用于记录微串长度
//    unsigned char* mis_count_2 = (unsigned char*)malloc(sizeof(unsigned char) * framesize);//用于记录某像素的数据是否已经完成2个微串的编码
//    unsigned char* bit16_pos = (unsigned char*)malloc(sizeof(unsigned char) * framesize);//用于记录某个16位比特，已经预测到第几位了，初始化为0
//    short* pre_buf_bit = (short*)malloc(sizeof(short) * framesize);//用于保存某像素的预测数据(16位bit数据)
//    unsigned char* space = (unsigned char*)malloc(sizeof(unsigned char) * framesize);//用于记录每帧像素的预测情况
//
//    for (int i = 0; i < framesize; i++)//相关缓存区的初始化
//    {
//        pre_flag[i] = 0;
//        mislength[i] = 0;
//        mis_count_2[i] = 0;
//        bit16_pos[i] = 0;
//        space[i] = 0;
//    }
//
//    unsigned int pre_count = 0;
//    unsigned int pre_right_count = 0;
//    unsigned short state_pos = 0;
//    int pre_correct = 0;
//    short T = 0;
//
//
//    for (int k = 0; k < fnum; k++)
//    {//逐帧处理
//        unsigned char* p_frame_start = vidar_buf + k * framesize;//vidar缓存区中每帧数据的首地址
//        unsigned char* p_buf = buf + k * framesize;//buf缓存区中每帧数据的首地址
//        for (int i = 0; i < framesize; i++)//处理某帧数据
//        {
//            if (mis_count_2[i] < 2)//当前像素的数据还未完成2个完整微串的编码
//            {//直接将数据写入buf中
//                if (p_frame_start[i] == 0)
//                {
//                    p_buf[i] = 0;
//                    mislength[i]++;
//                }
//                else
//                {
//                    p_buf[i] = 1;
//
//                    if (mis_count_2[i] == 1)
//                        addToQueue(mq, i, mislength[i]);//将第2个微串数据写入队列中（第1个微串数据不写入）  
//
//                    mislength[i] = 0;//重置微串长度
//                    mis_count_2[i]++;
//                }
//            }
//
//            if (mis_count_2[i] == 2)//当完成2个完整微串的编码后，启动预测模型，并获取预测数据
//            {   //需要在队列中写入12个第2个微串长度数据
//                unsigned short data_2_mislength = 0;
//                //int size = getQueueSizeFromIndex(mq, i);
//                //printf("%d", size);
//                readQueueData(mq, i, &data_2_mislength);//在队列中获取第2个微串长度数据（此时队列中只有第2个微串长度数）
//                for (int t = 0; t < 12; t++)
//                    addToQueue(mq, i, data_2_mislength);
//
//                int state_size = readQueueData(mq, i, read_data);//读取队列中的数据，并返回数据个数
//                state_pos = predictNextData_16bit(read_data, state_size, table);
//                T = table->predictions[state_pos];
//                //printf("state_size=%d\n", state_size);
//                if (T == 0)//一直预测为0
//                {   //设置预测标记
//                    pre_flag[i] = 1;
//                }
//                else//将状态放入pre_buf_bit中，该状态的值是由16位比特构成。
//                {
//                    pre_flag[i] = 0;
//                    pre_buf_bit[i] = T;
//                    bit16_pos[i] = 16;//当bit16_pos=0时，说明16位比特预测结束，如果此时还没有遇到1，那么就一直预测为0
//                }
//                mis_count_2[i]++;
//            }
//            else if (mis_count_2[i] > 2)//微串个数大于2时，对比预测值与实际值，如果预测正确，输出0，否则输出1
//            {
//                //先查看预测标记，是一直预测为0，还是预测16位比特数据(pre_buf_bit)
//                if (pre_flag[i])//一直预测为0
//                {
//                    if (p_frame_start[i] == 0)//时间预测模型预测正确,输出0，并更新实际微串长度
//                    {
//                        space[i] = 0;//时间预测模型的预测结果
//                        int space_result = space_pre_result(space, w, h, i);
//                        if (space_result != 8)
//                        {
//                            //printf("state_pos=%d\n", state_pos);
//                            pre_correct = read_compressed_space_table(space_table, state_pos, space_result);
//                        }
//                        if (pre_correct)
//                        {
//                            p_buf[i] = 1;
//                        }
//                        else
//                        {
//                            p_buf[i] = 0;
//                            pre_right_count++;
//                        }
//
//                        mislength[i]++;
//                        pre_count++;
//                    }
//                    else//时间预测为0，错误，实际为1.更新队列,给出新的预测，并重置pre_flag
//                    {
//                        space[i] = 1;//时间预测错误
//                        int space_result = space_pre_result(space, w, h, i);
//                        if (space_result != 8)
//                        {
//                            //printf("state_pos=%d\n", state_pos);
//                            pre_correct = read_compressed_space_table(space_table, state_pos, space_result);
//                        }
//                        if (pre_correct)//预测校正，预测为1
//                        {
//                            p_buf[i] = 0;
//                            pre_right_count++;
//                        }
//                        else
//                        {
//                            p_buf[i] = 1;
//                        }
//
//                        pre_flag[i] = 0;
//                        addToQueue(mq, i, mislength[i]);//将实际微串数据写入队列中
//                        mislength[i] = 0;
//                        pre_count++;
//
//                        //新的预测
//                        int state_size = readQueueData(mq, i, read_data);//读取队列中的数据，并返回数据个数
//                        state_pos = predictNextData_16bit(read_data, state_size, table);
//                        T = table->predictions[state_pos];
//                        if (T == 0)//一直预测为0
//                        {
//                            //一直预测为0
//                            pre_flag[i] = 1;
//                        }
//                        else//将状态放入pre_buf_bit中，该状态的值是由16位比特构成。
//                        {
//                            pre_flag[i] = 0;
//                            pre_buf_bit[i] = T;
//                            bit16_pos[i] = 16;
//                        }
//                    }
//                }
//                else//16位bit预测数据
//                {
//                    //先看看16位bit是否都预测完了
//                    if (bit16_pos[i] == 0)//一直预测为0，直到遇到1为止
//                    {
//                        if (p_frame_start[i] == 0)//时间预测正确
//                        {
//                            space[i] = 0;
//                            int space_result = space_pre_result(space, w, h, i);
//                            if (space_result != 8)
//                            {
//                                //printf("state_pos=%d\n", state_pos);
//                                pre_correct = read_compressed_space_table(space_table, state_pos, space_result);
//                            }
//                            if (pre_correct)//预测校正，预测为1
//                            {
//                                p_buf[i] = 1;
//                            }
//                            else
//                            {
//                                p_buf[i] = 0;
//                                pre_right_count++;
//                            }
//                            mislength[i]++;//更新实际微串长度
//
//                            pre_count++;
//                            pre_right_count++;
//                        }
//                        else//预测错误（预测为1，错误）
//                        {
//                            space[i] = 1;
//                            int space_result = space_pre_result(space, w, h, i);
//                            if (space_result != 8)
//                            {
//                                //printf("state_pos=%d\n", state_pos);
//                                pre_correct = read_compressed_space_table(space_table, state_pos, space_result);
//                            }
//                            if (pre_correct)//预测校正，预测为0
//                            {
//                                p_buf[i] = 0;
//                                pre_right_count++;
//                            }
//                            else
//                            {
//                                p_buf[i] = 1;
//                            }
//                            addToQueue(mq, i, mislength[i]);//将实际微串数据送入队列
//                            mislength[i] = 0;//重置微串长度
//                            pre_count++;
//
//                            //新的预测
//                            int state_size = readQueueData(mq, i, read_data);//读取队列中的数据，并返回数据个数
//                            state_pos = predictNextData_16bit(read_data, state_size, table);
//                            T = table->predictions[state_pos];
//                            if (T == 0)//一直预测为0
//                            {
//                                //一直预测为0
//                                pre_flag[i] = 1;
//                            }
//                            else//将状态放入pre_buf_bit中
//                            {
//                                pre_flag[i] = 0;
//                                pre_buf_bit[i] = T;
//                                bit16_pos[i] = 16;
//                            }
//                        }
//                    }
//                    else//使用16位bit进行预测（添加预测校正）
//                    {
//                        //将pre_buf_bit[i]中的第bit16_pos[i]位的比特赋给bit
//                        unsigned char bit = (pre_buf_bit[i] >> (bit16_pos[i] - 1) & 1);
//                        int space_result = space_pre_result(space, w, h, i);
//                        if (space_result != 8)
//                        {
//                            //printf("state_pos=%d\n", state_pos);
//                            pre_correct = read_compressed_space_table(space_table, state_pos, space_result);
//                        }
//                        if (pre_correct == 0)
//                        {   //不需要预测校正
//                            if (p_frame_start[i] == bit)//预测正确
//                            {
//                                space[i] = 0;
//                                p_buf[i] = 0;//输出0
//
//                                pre_count++;
//                                pre_right_count++;
//                                if (bit == 0)
//                                {
//                                    bit16_pos[i]--;
//                                    mislength[i]++;
//                                }
//                                else//更新上下文
//                                {
//                                    bit16_pos[i] = 0;
//                                    addToQueue(mq, i, mislength[i]);//将实际微串数据送入队列
//                                    mislength[i] = 0;
//
//                                    //新的预测
//                                    int state_size = readQueueData(mq, i, read_data);//读取队列中的数据，并返回数据个数
//                                    state_pos = predictNextData_16bit(read_data, state_size, table);
//                                    T = table->predictions[state_pos];
//                                    if (T == 0)//一直预测为0
//                                    {
//                                        //一直预测为0
//                                        pre_flag[i] = 1;
//                                    }
//                                    else//将状态放入pre_buf_bit中，该状态的值是由16位比特构成。
//                                    {
//                                        pre_flag[i] = 0;
//                                        pre_buf_bit[i] = T;
//                                        bit16_pos[i] = 16;//当bit16_pos=0时，说明16位比特预测结束，如果此时还没有遇到1，那么就一直预测为0
//                                    }
//                                }
//                            }
//                            else//预测错误
//                            {
//                                pre_count++;
//                                space[i] = 1;
//                                p_buf[i] = 1;//输出1  
//                                if (bit == 0)//说明实际比特是1，要更新上下文了
//                                {
//                                    bit16_pos[i] = 0;//重置
//                                    addToQueue(mq, i, mislength[i]);//将实际微串数据送入队列
//                                    mislength[i] = 0;//重置微串长度
//
//                                    //新的预测
//                                    int state_size = readQueueData(mq, i, read_data);//读取队列中的数据，并返回数据个数
//                                    state_pos = predictNextData_16bit(read_data, state_size, table);
//                                    T = table->predictions[state_pos];
//                                    if (T == 0)//一直预测为0
//                                    {
//                                        //一直预测为0
//                                        pre_flag[i] = 1;
//                                    }
//                                    else//将状态放入pre_buf_bit中，该状态的值是由16位比特构成。
//                                    {
//                                        pre_flag[i] = 0;
//                                        pre_buf_bit[i] = T;
//                                        bit16_pos[i] = 16;//当bit16_pos=0时，说明16位比特预测结束，如果此时还没有遇到1，那么就一直预测为0
//                                    }
//                                }
//                                else//实际比特是0，无需更新上下文,继续使用pre_buf_bit[i]中的下一位比特进行预测
//                                {
//                                    bit16_pos[i]--;
//                                    mislength[i]++;
//                                }
//                            }
//                        }
//                        else
//                        {   //需要预测校正
//                            /////////////////////////////////////
//                            //需要仔细捋捋！！！！！！！！！！！！！！！！！！
//                            //bit值是预测模型的预测结果，校正后就是1-bit
//                            if (p_frame_start[i] == 1 - bit)//预测正确（校正后）
//                            {
//                                space[i] = 1;//模型预测错误（校正前）
//                                p_buf[i] = 0;//校正后输出0
//
//                                pre_count++;
//                                pre_right_count++;
//                                if (p_frame_start[i] == 0)
//                                {
//                                    bit16_pos[i]--;
//                                    mislength[i]++;
//                                }
//                                else//更新上下文
//                                {
//                                    bit16_pos[i] = 0;
//                                    addToQueue(mq, i, mislength[i]);//将实际微串数据送入队列
//                                    mislength[i] = 0;
//
//                                    //新的预测
//                                    int state_size = readQueueData(mq, i, read_data);//读取队列中的数据，并返回数据个数
//                                    state_pos = predictNextData_16bit(read_data, state_size, table);
//                                    T = table->predictions[state_pos];
//                                    if (T == 0)//一直预测为0
//                                    {
//                                        //一直预测为0
//                                        pre_flag[i] = 1;
//                                    }
//                                    else//将状态放入pre_buf_bit中，该状态的值是由16位比特构成。
//                                    {
//                                        pre_flag[i] = 0;
//                                        pre_buf_bit[i] = T;
//                                        bit16_pos[i] = 16;//当bit16_pos=0时，说明16位比特预测结束，如果此时还没有遇到1，那么就一直预测为0
//                                    }
//                                }
//                            }
//                            else//预测错误（校正后）
//                            {
//                                pre_count++;
//                                space[i] = 0;//预测模型的预测结果
//                                p_buf[i] = 1;//输出1（校正后）
//
//                                if (p_frame_start[i] == 1)//要更新上下文了
//                                {
//                                    bit16_pos[i] = 0;//重置
//                                    addToQueue(mq, i, mislength[i]);//将实际微串数据送入队列
//                                    mislength[i] = 0;//重置微串长度
//
//                                    //新的预测
//                                    int state_size = readQueueData(mq, i, read_data);//读取队列中的数据，并返回数据个数
//                                    state_pos = predictNextData_16bit(read_data, state_size, table);
//                                    T = table->predictions[state_pos];
//                                    if (T == 0)//一直预测为0
//                                    {
//                                        //一直预测为0
//                                        pre_flag[i] = 1;
//                                    }
//                                    else//将状态放入pre_buf_bit中，该状态的值是由16位比特构成。
//                                    {
//                                        pre_flag[i] = 0;
//                                        pre_buf_bit[i] = T;
//                                        bit16_pos[i] = 16;//当bit16_pos=0时，说明16位比特预测结束，如果此时还没有遇到1，那么就一直预测为0
//                                    }
//                                }
//                                else//实际比特是0，无需更新上下文,继续使用pre_buf_bit[i]中的下一位比特进行预测
//                                {
//                                    bit16_pos[i]--;
//                                    mislength[i]++;
//                                }
//                            }
//                        }
//
//                    }
//
//                }
//
//            }
//        }
//    }
//
//    printf("\n预测准确率为：%.4f\n", (float)pre_right_count / pre_count);
//
//    if (fwrite(buf, sizeof(unsigned char), filesize, fp2) != filesize)
//    {
//        printf("写入文件失败！%s\n", ofn);
//    }
//    else
//    {
//        printf("写入文件成功！%s\n", ofn);
//    }
//
//    free(vidar_buf);
//    free(buf);
//    free(pre_buf_bit);
//    free(pre_flag);
//    free(read_data);
//    free(mislength);
//    free(mis_count_2);
//    free(bit16_pos);
//    free(space);
//    destroyMultiQueue(mq);
//    free_space_table(space_table);
//    free(table);
//    fclose(fp1);
//    fclose(fp2);
//    //system("pause");
//}
//
//
//void pre_16bit_to_16bit_space2vidar(const char* ifn, const char* ofn, int w, int h, int fnum)
//{
//    FILE* fp1, * fp2;
//    fp1 = fopen(ifn, "rb");
//    if (fp1 == NULL)
//    {
//        printf("文件打开失败！%s\n", ifn);
//        return;
//    }
//    else
//    {
//        printf("文件打开成功！%s\n", ifn);
//    }
//
//    fp2 = fopen(ofn, "wb");
//    if (fp2 == NULL)
//    {
//        printf("文件打开失败！%s\n", ofn);
//        fclose(fp1);
//        return;
//    }
//    else
//    {
//        printf("文件打开成功！%s\n", ofn);
//    }
//
//    int filesize = w * h * fnum;
//    int framesize = w * h;
//
//    unsigned char* buf = (unsigned char*)malloc(sizeof(unsigned char) * filesize);//输入的数据缓存区
//    unsigned char* vidar_buf = (unsigned char*)malloc(sizeof(unsigned char) * filesize);//vidar数据缓存区
//    MultiQueue* mq = createMultiQueue(framesize, 13);//创建w * h个队列，每个队列的容量为13个微串数据
//    unsigned short* read_data = (unsigned short*)malloc(13 * sizeof(unsigned short));//将队列中的所有数据写入read_data中
//
//    if (fread(buf, sizeof(unsigned char), w * h * fnum, fp1) == filesize)
//    {
//        printf("数据已成功读入buf中！\n");
//    }
//    else
//    {
//        printf("数据读取有误！\n");
//        free(buf);
//        fclose(fp1);
//        fclose(fp2);
//        return;
//    }
//
//    // 加载预测模型
//    StatisticsTable* table = loadModelFromBinFile_16bit("prediction_model2025_7_17_16bit_20序列N1.bin");
//    if (table == NULL)
//    {
//        printf("模型加载失败！\n");
//        free(table);
//    }
//    else
//    {
//        printf("模型加载成功！\n");
//    }
//
//    //加载空间预测模型
//    unsigned char* space_table = load_space_table("space_table_7_17(400x50)_N1.bin");
//
//    unsigned char* pre_flag = (unsigned char*)malloc(sizeof(char) * framesize);//用于标记某像素当前是一直预测0还是使用16位bit预测。标记为0表示使用16位bit预测
//    unsigned short* mislength = (unsigned short*)malloc(sizeof(unsigned short) * framesize);//用于记录微串长度
//    unsigned char* mis_count_2 = (unsigned char*)malloc(sizeof(unsigned char) * framesize);//用于记录某像素的数据是否已经完成2个微串的编码
//    unsigned char* bit16_pos = (unsigned char*)malloc(sizeof(unsigned char) * framesize);//用于记录某个16位比特，已经预测到第几位了，初始化为0
//    short* pre_buf_bit = (short*)malloc(sizeof(short) * framesize);//用于保存某像素的预测数据(16位bit数据)
//    unsigned char* space = (unsigned char*)malloc(framesize);
//
//    for (int i = 0; i < framesize; i++)//相关缓存区的初始化
//    {
//        pre_flag[i] = 0;
//        mislength[i] = 0;
//        mis_count_2[i] = 0;
//        bit16_pos[i] = 0;
//        space[i] = 0;
//    }
//
//    unsigned int pre_count = 0;
//    unsigned int pre_right_count = 0;
//    unsigned short state_pos = 0;
//    short T = 0;
//    int pre_correct = 0;
//
//    for (int k = 0; k < fnum; k++)
//    {//逐帧处理
//        unsigned char* p_frame_start = vidar_buf + k * framesize;//vidar缓存区中每帧数据的首地址
//        unsigned char* p_buf = buf + k * framesize;//buf缓存区中每帧数据的首地址
//        for (int i = 0; i < framesize; i++)//处理某帧数据
//        {
//            if (mis_count_2[i] < 2)//当前像素的数据还未完成2个完整微串的编码
//            {//直接将数据写入buf中，并将完整微串送入队列中
//                if (p_buf[i] == 0)
//                {
//                    p_frame_start[i] = 0;
//                    mislength[i]++;
//                }
//                else
//                {
//                    p_frame_start[i] = 1;
//                    if (mis_count_2[i] == 1)
//                        addToQueue(mq, i, mislength[i]);//将第2个微串数据写入队列中（第1个微串数据不写入）  
//                    mislength[i] = 0;//重置微串长度
//                    mis_count_2[i]++;
//                }
//            }
//
//            if (mis_count_2[i] == 2)//当完成2个完整微串的编码后，启动预测模型，并获取预测数据
//            {
//                unsigned short data_2_mislength = 0;
//                readQueueData(mq, i, &data_2_mislength);//在队列中获取第2个微串长度数据（此时队列中只有第2个微串长度数）
//                for (int t = 0; t < 12; t++)
//                    addToQueue(mq, i, data_2_mislength);
//
//                int state_size = readQueueData(mq, i, read_data);//读取队列中的数据，并返回数据个数
//                state_pos = predictNextData_16bit(read_data, state_size, table);
//                T = table->predictions[state_pos];
//                if (T == 0)//一直预测为0
//                {   //设置预测标记
//                    pre_flag[i] = 1;
//                }
//                else//将状态放入pre_buf_bit中，该状态的值是由16位比特构成。
//                {
//                    pre_flag[i] = 0;
//                    pre_buf_bit[i] = T;
//                    bit16_pos[i] = 16;//当bit16_pos=0时，说明16位比特预测结束，如果此时还没有遇到1，那么就一直预测为0
//                }
//                mis_count_2[i]++;
//            }
//            else if (mis_count_2[i] > 2)//微串个数大于2时，对比预测值与实际值，如果预测正确，输出0，否则输出1
//            {
//                //先查看预测标记，是一直预测为0，还是预测16位比特数据(pre_buf_bit)
//                if (pre_flag[i])//一直预测为0
//                {
//                    //是否存在预测校正
//                    int space_result = space_pre_result(space, w, h, i);
//                    if (space_result != 8)
//                        pre_correct = read_compressed_space_table(space_table, state_pos, space_result);
//                    if (pre_correct == 0)//不需要校正
//                    {
//                        if (p_buf[i] == 0)//说明预测正确,输出0，并更新实际微串长度
//                        {
//                            space[i] = 0;
//                            p_frame_start[i] = 0;
//                            mislength[i]++;
//                        }
//                        else//预测错误，更新队列,给出新的预测，并重置pre_flag
//                        {
//                            space[i] = 1;
//                            p_frame_start[i] = 1;
//                            pre_flag[i] = 0;
//                            addToQueue(mq, i, mislength[i]);//将实际微串数据写入队列中
//                            mislength[i] = 0;
//                            pre_count++;
//
//                            //新的预测
//                            int state_size = readQueueData(mq, i, read_data);//读取队列中的数据，并返回数据个数
//                            state_pos = predictNextData_16bit(read_data, state_size, table);
//                            T = table->predictions[state_pos];
//                            if (T == 0)//一直预测为0
//                            {
//                                //一直预测为0
//                                pre_flag[i] = 1;
//                            }
//                            else//将状态放入pre_buf_bit中，该状态的值是由16位比特构成。
//                            {
//                                pre_flag[i] = 0;
//                                pre_buf_bit[i] = T;
//                                bit16_pos[i] = 16;
//                            }
//                        }
//                    }
//                    else//存在预测校正
//                    {
//                        if (p_buf[i] == 1)//说明时间预测正确（校正后错误）
//                        {
//                            space[i] = 0;
//                            p_frame_start[i] = 0;
//                            mislength[i]++;
//                        }
//                        else//时间预测错误（校正后正确），更新队列,给出新的预测，并重置pre_flag
//                        {
//                            space[i] = 1;
//                            p_frame_start[i] = 1;
//                            pre_flag[i] = 0;
//                            addToQueue(mq, i, mislength[i]);//将实际微串数据写入队列中
//                            mislength[i] = 0;
//                            pre_count++;
//
//                            //新的预测
//                            int state_size = readQueueData(mq, i, read_data);//读取队列中的数据，并返回数据个数
//                            state_pos = predictNextData_16bit(read_data, state_size, table);
//                            T = table->predictions[state_pos];
//                            if (T == 0)//一直预测为0
//                            {
//                                //一直预测为0
//                                pre_flag[i] = 1;
//                            }
//                            else//将状态放入pre_buf_bit中，该状态的值是由16位比特构成。
//                            {
//                                pre_flag[i] = 0;
//                                pre_buf_bit[i] = T;
//                                bit16_pos[i] = 16;
//                            }
//                        }
//                    }
//
//                }
//                else//16位bit预测数据
//                {
//                    //先看看16位bit是否都预测完了
//                    if (bit16_pos[i] == 0)//一直预测为0，直到遇到1为止
//                    {
//                        //看看有没有预测校正
//                        int space_result = space_pre_result(space, w, h, i);
//                        if (space_result != 8)
//                            pre_correct = read_compressed_space_table(space_table, state_pos, space_result);
//                        if (pre_correct == 0)
//                        {//无校正
//                            if (p_buf[i] == 0)//预测正确
//                            {
//                                space[i] = 0;
//                                p_frame_start[i] = 0;//输出预测值0
//                                mislength[i]++;//更新实际微串长度
//                            }
//                            else//预测错误
//                            {
//                                space[i] = 1;
//                                p_frame_start[i] = 1;//输出1-预测值                            
//                                addToQueue(mq, i, mislength[i]);//将实际微串数据送入队列
//                                mislength[i] = 0;//重置微串长度
//
//                                //新的预测
//                                int state_size = readQueueData(mq, i, read_data);//读取队列中的数据，并返回数据个数
//                                state_pos = predictNextData_16bit(read_data, state_size, table);
//                                T = table->predictions[state_pos];
//                                if (T == 0)//一直预测为0
//                                {
//                                    //一直预测为0
//                                    pre_flag[i] = 1;
//                                }
//                                else//将状态放入pre_buf_bit中，该状态的值是由8位比特构成。
//                                {
//                                    pre_flag[i] = 0;
//                                    pre_buf_bit[i] = T;
//                                    bit16_pos[i] = 16;
//                                }
//                            }
//                        }
//                        else//存在校正
//                        {
//                            if (p_buf[i] == 1)//时间预测正确（矫正后错误）
//                            {
//                                space[i] = 0;
//                                p_frame_start[i] = 0;//输出预测值0
//                                mislength[i]++;//更新实际微串长度
//                            }
//                            else//时间预测错误（校正后正确）
//                            {
//                                space[i] = 1;
//                                p_frame_start[i] = 1;//输出1-时间预测值                            
//                                addToQueue(mq, i, mislength[i]);//将实际微串数据送入队列
//                                mislength[i] = 0;//重置微串长度
//
//                                //新的预测
//                                int state_size = readQueueData(mq, i, read_data);//读取队列中的数据，并返回数据个数
//                                state_pos = predictNextData_16bit(read_data, state_size, table);
//                                T = table->predictions[state_pos];
//                                if (T == 0)//一直预测为0
//                                {
//                                    //一直预测为0
//                                    pre_flag[i] = 1;
//                                }
//                                else//将状态放入pre_buf_bit中，该状态的值是由8位比特构成。
//                                {
//                                    pre_flag[i] = 0;
//                                    pre_buf_bit[i] = T;
//                                    bit16_pos[i] = 16;
//                                }
//                            }
//                        }
//                    }
//                    else//使用16位bit进行预测（添加预测校正）
//                    {
//                        //将pre_buf_bit[i]中的第bit16_pos[i]位的比特赋给bit
//                        unsigned char bit = (pre_buf_bit[i] >> (bit16_pos[i] - 1) & 1);
//                        int space_result = space_pre_result(space, w, h, i);
//                        if (space_result != 8)
//                            pre_correct = read_compressed_space_table(space_table, state_pos, space_result);
//                        if (pre_correct == 0)
//                        {//不需要预测校正
//                            if (p_buf[i] == 0)//预测正确
//                            {
//                                space[i] = 0;
//                                p_frame_start[i] = bit;//输出预测值                          
//                                if (bit == 0)
//                                {
//                                    bit16_pos[i]--;
//                                    mislength[i]++;
//                                }
//                                else//更新上下文
//                                {
//                                    bit16_pos[i] = 0;
//                                    addToQueue(mq, i, mislength[i]);//将实际微串数据送入队列
//                                    mislength[i] = 0;
//
//                                    //新的预测
//                                    int state_size = readQueueData(mq, i, read_data);//读取队列中的数据，并返回数据个数
//                                    state_pos = predictNextData_16bit(read_data, state_size, table);
//                                    T = table->predictions[state_pos];
//                                    if (T == 0)//一直预测为0
//                                    {
//                                        //一直预测为0
//                                        pre_flag[i] = 1;
//                                    }
//                                    else//将状态放入pre_buf_bit中，该状态的值是由16位比特构成。
//                                    {
//                                        pre_flag[i] = 0;
//                                        pre_buf_bit[i] = T;
//                                        bit16_pos[i] = 16;//当bit16_pos=0时，说明16位比特预测结束，如果此时还没有遇到1，那么就一直预测为0
//                                    }
//                                }
//                            }
//                            else//预测错误
//                            {
//                                space[i] = 1;
//                                p_frame_start[i] = 1 - bit;//输出1-预测值  
//                                if (bit == 0)//说明实际比特是1，要更新上下文了
//                                {
//                                    bit16_pos[i] = 0;//重置
//                                    addToQueue(mq, i, mislength[i]);//将实际微串数据送入队列
//                                    mislength[i] = 0;//重置微串长度
//
//                                    //新的预测
//                                    int state_size = readQueueData(mq, i, read_data);//读取队列中的数据，并返回数据个数
//                                    state_pos = predictNextData_16bit(read_data, state_size, table);
//                                    T = table->predictions[state_pos];
//                                    if (T == 0)//一直预测为0
//                                    {
//                                        //一直预测为0
//                                        pre_flag[i] = 1;
//                                    }
//                                    else//将状态放入pre_buf_bit中，该状态的值是由8位比特构成。
//                                    {
//                                        pre_flag[i] = 0;
//                                        pre_buf_bit[i] = T;
//                                        bit16_pos[i] = 16;
//                                    }
//                                }
//                                else//实际比特是0，无需更新上下文,继续使用pre_buf_bit[i]中的下一位比特进行预测
//                                {
//                                    bit16_pos[i]--;
//                                    mislength[i]++;
//                                }
//                            }
//                        }
//                        else
//                        {//需要预测校正
//                            if (p_buf[i] == 0)//预测正确（p_buf[i] == 0是校正后的结果）
//                            {
//                                space[i] = 1;//实际预测模型的结果是预测错误
//                                p_frame_start[i] = 1 - bit;//输出校正后的预测值                          
//                                if (1 - bit == 0)
//                                {
//                                    bit16_pos[i]--;
//                                    mislength[i]++;
//                                }
//                                else//更新上下文
//                                {
//                                    bit16_pos[i] = 0;
//                                    addToQueue(mq, i, mislength[i]);//将实际微串数据送入队列
//                                    mislength[i] = 0;
//
//                                    //新的预测
//                                    int state_size = readQueueData(mq, i, read_data);//读取队列中的数据，并返回数据个数
//                                    state_pos = predictNextData_16bit(read_data, state_size, table);
//                                    T = table->predictions[state_pos];
//                                    if (T == 0)//一直预测为0
//                                    {
//                                        //一直预测为0
//                                        pre_flag[i] = 1;
//                                    }
//                                    else//将状态放入pre_buf_bit中，该状态的值是由16位比特构成。
//                                    {
//                                        pre_flag[i] = 0;
//                                        pre_buf_bit[i] = T;
//                                        bit16_pos[i] = 16;//当bit16_pos=0时，说明16位比特预测结束，如果此时还没有遇到1，那么就一直预测为0
//                                    }
//                                }
//                            }
//                            else//预测错误（校正后）
//                            {
//                                space[i] = 0;//模型预测正确，校正后预测错了
//                                p_frame_start[i] = bit;//输出预测值  
//                                if (bit == 1)//说明实际比特是1，要更新上下文了
//                                {
//                                    bit16_pos[i] = 0;//重置
//                                    addToQueue(mq, i, mislength[i]);//将实际微串数据送入队列
//                                    mislength[i] = 0;//重置微串长度
//
//                                    //新的预测
//                                    int state_size = readQueueData(mq, i, read_data);//读取队列中的数据，并返回数据个数
//                                    state_pos = predictNextData_16bit(read_data, state_size, table);
//                                    T = table->predictions[state_pos];
//                                    if (T == 0)//一直预测为0
//                                    {
//                                        //一直预测为0
//                                        pre_flag[i] = 1;
//                                    }
//                                    else//将状态放入pre_buf_bit中，该状态的值是由8位比特构成。
//                                    {
//                                        pre_flag[i] = 0;
//                                        pre_buf_bit[i] = T;
//                                        bit16_pos[i] = 16;
//                                    }
//                                }
//                                else//实际比特是0，无需更新上下文,继续使用pre_buf_bit[i]中的下一位比特进行预测
//                                {
//                                    bit16_pos[i]--;
//                                    mislength[i]++;
//                                }
//                            }
//                        }
//
//                    }
//
//                }
//
//            }
//        }
//    }
//
//    unsigned char byte = 0; // 用来存储一个重组的字节
//    long bit_index = 0;     // 当前读取到的比特索引
//    long buf_size = w * h * fnum; // 缓存区总大小
//
//    // 遍历缓存区，按8比特重组为一个字节
//    while (bit_index < buf_size)
//    {
//        byte = 0; // 清空字节
//        for (int i = 7; i >= 0 && bit_index < buf_size; i--)
//        {
//            // 将缓存区中的每一位移入字节的对应位置
//            byte |= (vidar_buf[bit_index++] & 1) << i;
//        }
//        // 将重组的字节写入文件
//        fwrite(&byte, 1, 1, fp2);
//    }
//    printf("写入文件成功！\n");
//
//    free(vidar_buf);
//    free(buf);
//    free(pre_buf_bit);
//    free(pre_flag);
//    free(read_data);
//    free(mislength);
//    free(mis_count_2);
//    free(bit16_pos);
//    free(space);
//    destroyMultiQueue(mq);
//    free(table);
//    fclose(fp1);
//    fclose(fp2);
//    //system("pause");
//}

// 游程编码
// 利用游程编码将预测结果值进行无损转换
// 输出的文件拓展名为.rl     (run length的缩写)
// 采用一维坐标。
// 微串数据；微串数据就是连续0的个数
// 将微串的概念移植到脉冲帧上，即在一帧的脉冲数据中记录微串数据，000001，一共有5个0，那么就编码5。
// 注意：每帧最后一个微串若不是完整的，则默认在后面补个1
// 如某帧最后一个微串为：0 0 0，则编码3
//                若为：0 0 1，则编码2
// 如：某4*4数据为
// 0 0 0 1
// 0 0 1 0
// 1 1 0 0
// 1 0 0 0
// 则记录为3 2 1 0 2 3（累加为17>16，说明最后一个微串是非完整的）
// 如：某4*4数据为
// 0 0 0 1
// 0 0 1 0
// 1 1 0 0
// 1 0 0 1
// 则记录为3 2 1 0 2 2（累加为16=4*4，说明最后一个微串是完整的）
/////////////////////////////////////////////////////////////
// 预测结果数据 -> 游程编码
void predict_result2Run_Length(const char* ifn, const char* ofn, int w, int h, int fnum) {
    FILE* fp1 = fopen(ifn, "rb");
    if (fp1 == NULL) {
        printf("文件打开失败！%s\n", ifn);
        return;
    }

    FILE* fp2 = fopen(ofn, "wb");
    if (fp2 == NULL) {
        printf("文件打开失败！%s\n", ofn);
        fclose(fp1);
        return;
    }

    unsigned char* buf_pre = (unsigned char*)malloc(sizeof(unsigned char) * w * h * fnum);
    unsigned short* buf_RL = (unsigned short*)malloc(sizeof(unsigned short) * w * h * fnum);
    if (!buf_pre || !buf_RL) {
        printf("内存分配失败！\n");
        free(buf_pre);
        free(buf_RL);
        fclose(fp1);
        fclose(fp2);
        return;
    }

    //.pre中的数据1个像素占1个字节
    if (fread(buf_pre, sizeof(unsigned char), w * h * fnum, fp1) != w * h * fnum) {
        printf("文件读取失败！\n");
        free(buf_pre);
        free(buf_RL);
        fclose(fp1);
        fclose(fp2);
        return;
    }

    //.pre数据1个像素占1个比特
    //unsigned char byte; // 用来缓存一个字节的数据  
    //long bit_index = 0;
    //// 读取文件的每一个字节，并将每个字节的比特位逐一提取到缓冲区  
    //while (fread(&byte, 1, 1, fp1) == 1)
    //{
    //    for (int i = 7; i >= 0; i--)
    //    {
    //        buf_pre[bit_index++] = (byte >> i) & 1;
    //    }
    //}
    //if (bit_index == w * h * fnum)
    //{
    //    printf("文件读取成功！\n");
    //}
    //else
    //{        
    //    printf("文件读取失败！\n");
    //    free(buf_pre);
    //    free(buf_RL);
    //    fclose(fp1);
    //    fclose(fp2);
    //    return;
    //}


    fclose(fp1);

    unsigned short* p_RL = buf_RL;
    unsigned long Sum_RL = 0; // 记录游程数值（微串数据）数量

    // 逐帧编码
    for (int k = 0; k < fnum; k++) {
        unsigned char* frame_start = buf_pre + (k * w * h);
        int pix_mis = 0;

        for (int p = 0; p < w * h; p++) {
            if (frame_start[p] == 0) {
                pix_mis++; // 统计 0 的连续个数
            }
            else {
                *p_RL++ = pix_mis; // 记录游程
                Sum_RL++;
                pix_mis = 0;
            }
        }

        // 处理帧末尾的 0
        if (pix_mis > 0) {
            *p_RL++ = pix_mis;
            Sum_RL++;
        }
    }

    // 写入文件
    if (fwrite(buf_RL, sizeof(unsigned short), Sum_RL, fp2) != Sum_RL) {
        printf("写入文件失败！%s\n", ofn);
    }
    else {
        printf("写入文件成功！%s\n", ofn);
    }

    free(buf_pre);
    free(buf_RL);
    fclose(fp2);
}

// 游程解码
void Run_Length2predict_result(const char* ifn, const char* ofn, int w, int h, int fnum) {
    FILE* fp1 = fopen(ifn, "rb");
    if (fp1 == NULL) {
        printf("文件打开失败！%s\n", ifn);
        return;
    }

    FILE* fp2 = fopen(ofn, "wb");
    if (fp2 == NULL) {
        printf("文件打开失败！%s\n", ofn);
        fclose(fp1);
        return;
    }

    fseek(fp1, 0, SEEK_END);
    long filesize = ftell(fp1);
    rewind(fp1);

    unsigned short* buf_RL = (unsigned short*)malloc(filesize);
    unsigned char* buf_pre = (unsigned char*)malloc(sizeof(unsigned char) * w * h * fnum);
    if (!buf_RL || !buf_pre) {
        printf("内存分配失败！\n");
        free(buf_RL);
        free(buf_pre);
        fclose(fp1);
        fclose(fp2);
        return;
    }

    if (fread(buf_RL, sizeof(unsigned short), filesize / sizeof(unsigned short), fp1) != filesize / sizeof(unsigned short)) {
        printf("文件读取错误!\n");
        free(buf_RL);
        free(buf_pre);
        fclose(fp1);
        fclose(fp2);
        return;
    }
    fclose(fp1);

    unsigned short* p_RL = buf_RL;
    unsigned char* p_pre = buf_pre;

    for (int k = 0; k < fnum; k++) {
        unsigned char* frame_start = buf_pre + (k * w * h);
        int pix_mis = 0, index = 0;

        while (index < w * h) {
            pix_mis = *p_RL++; // 获取当前游程长度

            // 填充 0
            for (int j = 0; j < pix_mis; j++) {
                if (index < w * h) {
                    frame_start[index++] = 0;
                }
            }

            // 填充 1
            if (index < w * h) {
                frame_start[index++] = 1;
            }
        }
    }

    if (fwrite(buf_pre, sizeof(unsigned char), w * h * fnum, fp2) != w * h * fnum) {
        printf("写入文件失败！%s\n", ofn);
    }
    else {
        printf("写入文件成功！%s\n", ofn);
    }

    free(buf_pre);
    free(buf_RL);
    fclose(fp2);
}

// 将游程数值通过无符号指数哥伦布编码进行无损转换
// 每帧的游程总值为w*h，游程数值要+1计算
// 当累加数值等于w*h时，说明最后一个微串是完整的，若等于w*h+1，说明最后一个微串是非完整的。
// 因此判断某帧是否结束的标志为 == w*h || == w*h+1
// 输出的文件拓展名为.cdat
void Run_Length2CRL(const char* ifn, const char* ofn, int w, int h, int fnum)
{
    FILE* fp1, * fp2;
    fp1 = fopen(ifn, "rb");
    if (fp1 == NULL)
    {
        printf("文件打开失败！%s\n", ifn);
        return;
    }

    fp2 = fopen(ofn, "wb");
    if (fp2 == NULL)
    {
        printf("文件打开失败！%s\n", ofn);
        fclose(fp1);
        return;
    }

    fseek(fp1, 0, SEEK_END);
    long filesize = ftell(fp1);
    rewind(fp1);

    unsigned short* RL_buf = (unsigned short*)malloc(sizeof(unsigned short) * filesize / sizeof(unsigned short)); // 游程数据
    unsigned char* CRL_buf = (unsigned char*)malloc(sizeof(unsigned char) * w * h * fnum); // 压缩数据

    if (!RL_buf || !CRL_buf)
    {
        printf("内存分配失败！\n");
        free(RL_buf);
        free(CRL_buf);
        fclose(fp1);
        fclose(fp2);
        return;
    }

    if (fread(RL_buf, sizeof(unsigned short), filesize / sizeof(unsigned short), fp1) != filesize / sizeof(unsigned short))
    {
        printf("文件读取错误!\n");
        free(RL_buf);
        free(CRL_buf);
        fclose(fp1);
        fclose(fp2);
        return;
    }
    fclose(fp1);

    unsigned short* p_rl = RL_buf;
    int pos_bit = 0;

    for (int k = 0; k < fnum; k++)
    {
        int rl_count = 0;
        while (rl_count < w * h)
        {
            pos_bit = write_expglomb0_unsigned(*p_rl, CRL_buf, pos_bit);
            rl_count += *p_rl + 1;
            p_rl++;
        }
    }

    if (pos_bit % 8 != 0)
    {
        CRL_buf[pos_bit / 8] &= (0xFF << (8 - pos_bit % 8));
    }


    if (fwrite(CRL_buf, 1, (pos_bit + 7) / 8, fp2) != (pos_bit + 7) / 8)
    {
        printf("写入文件失败！%s\n", ofn);
    }
    else
    {
        printf("写入文件成功！%s\n", ofn);
    }

    free(RL_buf);
    free(CRL_buf);
    fclose(fp2);
}

// 解码函数
void CRL2Run_Length(const char* ifn, const char* ofn, int w, int h, int fnum)
{
    FILE* fp1, * fp2;
    fp1 = fopen(ifn, "rb");
    if (fp1 == NULL)
    {
        printf("文件打开失败！%s\n", ifn);
        return;
    }

    fp2 = fopen(ofn, "wb");
    if (fp2 == NULL)
    {
        printf("文件打开失败！%s\n", ofn);
        fclose(fp1);
        return;
    }

    fseek(fp1, 0, SEEK_END);
    long filesize = ftell(fp1);
    rewind(fp1);

    unsigned char* CRL_buf = (unsigned char*)malloc(sizeof(unsigned char) * filesize);
    unsigned short* RL_buf = (unsigned short*)malloc(sizeof(unsigned short) * w * h * fnum);

    if (!CRL_buf || !RL_buf)
    {
        printf("内存分配失败！\n");
        free(CRL_buf);
        free(RL_buf);
        fclose(fp1);
        fclose(fp2);
        return;
    }

    if (fread(CRL_buf, 1, filesize, fp1) != filesize)
    {
        printf("文件读取错误!\n");
        free(CRL_buf);
        free(RL_buf);
        fclose(fp1);
        fclose(fp2);
        return;
    }
    fclose(fp1);

    int pos_bit = 0;
    int rl_sum = 0;
    unsigned short* p_rl = RL_buf;

    for (int k = 0; k < fnum; k++)
    {
        int rl_count = 0;
        while (rl_count < w * h)
        {
            *p_rl = decode_expglomb0_unsigned(CRL_buf, pos_bit);
            rl_count += *p_rl + 1;
            p_rl++;
            rl_sum++;
        }
    }

    if (fwrite(RL_buf, sizeof(unsigned short), rl_sum, fp2) != rl_sum)
    {
        printf("写入文件失败！%s\n", ofn);
    }
    else
    {
        printf("写入文件成功！%s\n", ofn);
    }

    free(CRL_buf);
    free(RL_buf);
    fclose(fp2);
}







