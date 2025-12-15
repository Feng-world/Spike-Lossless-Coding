#include <stdio.h>
#include <stdlib.h>
#include <stdint.h>
#include <math.h>
#include <string.h>
#include <cstdio>
#include <stdbool.h>
#include <inttypes.h>

#include "head.h"


//int main(int argc, char* argv[])
//{
	// **** N1 ****		注意更换模型数据！！！！
	//原始脉冲数据转预测误差数据
	/*vidar2pre_16bit_to_32bit("C:\\Users\\FJY\\Desktop\\测试数据\\BadmintonHitNet4.dat",
		"C:\\Users\\FJY\\Desktop\\测试结果N1\\BadmintonHitNet4.pre",
		400, 250, 1200);
	vidar2pre_16bit_to_32bit("C:\\Users\\FJY\\Desktop\\测试数据\\Balloon.dat",
		"C:\\Users\\FJY\\Desktop\\测试结果N1\\Balloon.pre",
		400, 250, 800);
	vidar2pre_16bit_to_32bit("C:\\Users\\FJY\\Desktop\\测试数据\\Bananas1.dat",
		"C:\\Users\\FJY\\Desktop\\测试结果N1\\Bananas1.pre",
		400, 250, 400);
	vidar2pre_16bit_to_32bit("C:\\Users\\FJY\\Desktop\\测试数据\\Basketball2.dat",
		"C:\\Users\\FJY\\Desktop\\测试结果N1\\Basketball2.pre",
		400, 250, 400);*/

	//预测误差数据转游程数据
	/*predict_result2Run_Length("C:\\Users\\FJY\\Desktop\\测试结果N1\\BadmintonHitNet4.pre",
		"C:\\Users\\FJY\\Desktop\\测试结果N1\\BadmintonHitNet4.rl",
		400, 250, 1200);
	predict_result2Run_Length("C:\\Users\\FJY\\Desktop\\测试结果N1\\Balloon.pre",
		"C:\\Users\\FJY\\Desktop\\测试结果N1\\Balloon.rl",
		400, 250, 800);
	predict_result2Run_Length("C:\\Users\\FJY\\Desktop\\测试结果N1\\Bananas1.pre",
		"C:\\Users\\FJY\\Desktop\\测试结果N1\\Bananas1.rl",
		400, 250, 400);
	predict_result2Run_Length("C:\\Users\\FJY\\Desktop\\测试结果N1\\Basketball2.pre",
		"C:\\Users\\FJY\\Desktop\\测试结果N1\\Basketball2.rl",
		400, 250, 400);*/

	//无符号0阶指数哥伦布编码
	/*Run_Length2CRL("C:\\Users\\FJY\\Desktop\\测试结果N1\\BadmintonHitNet4.rl",
		"C:\\Users\\FJY\\Desktop\\测试结果N1\\BadmintonHitNet4.cdat",
		400, 250, 1200);
	Run_Length2CRL("C:\\Users\\FJY\\Desktop\\测试结果N1\\Balloon.rl",
		"C:\\Users\\FJY\\Desktop\\测试结果N1\\Balloon.cdat",
		400, 250, 800);
	Run_Length2CRL("C:\\Users\\FJY\\Desktop\\测试结果N1\\Bananas1.rl",
		"C:\\Users\\FJY\\Desktop\\测试结果N1\\Bananas1.cdat",
		400, 250, 400);
	Run_Length2CRL("C:\\Users\\FJY\\Desktop\\测试结果N1\\Basketball2.rl",
		"C:\\Users\\FJY\\Desktop\\测试结果N1\\Basketball2.cdat",
		400, 250, 400);*/
	
	// **** N2 ****		注意更换模型数据！！！！
	//原始脉冲数据转预测误差数据
	/*vidar2pre_16bit_to_32bit("C:\\Users\\FJY\\Desktop\\测试数据\\Clock2.dat",
		"C:\\Users\\FJY\\Desktop\\测试结果N2\\Clock2.pre",
		400, 250, 400);
	vidar2pre_16bit_to_32bit("C:\\Users\\FJY\\Desktop\\测试数据\\ClockCup.dat",
		"C:\\Users\\FJY\\Desktop\\测试结果N2\\ClockCup.pre",
		400, 250, 400);
	vidar2pre_16bit_to_32bit("C:\\Users\\FJY\\Desktop\\测试数据\\FlyingPoker3.dat",
		"C:\\Users\\FJY\\Desktop\\测试结果N2\\FlyingPoker3.pre",
		400, 250, 1200);
	vidar2pre_16bit_to_32bit("C:\\Users\\FJY\\Desktop\\测试数据\\FlyingPokerPingpong.dat",
		"C:\\Users\\FJY\\Desktop\\测试结果N2\\FlyingPokerPingpong.pre",
		400, 250, 1200);*/

	//预测误差数据转游程数据
	/*predict_result2Run_Length("C:\\Users\\FJY\\Desktop\\测试结果N2\\Clock2.pre",
		"C:\\Users\\FJY\\Desktop\\测试结果N2\\Clock2.rl",
		400, 250, 400);
	predict_result2Run_Length("C:\\Users\\FJY\\Desktop\\测试结果N2\\ClockCup.pre",
		"C:\\Users\\FJY\\Desktop\\测试结果N2\\ClockCup.rl",
		400, 250, 400);
	predict_result2Run_Length("C:\\Users\\FJY\\Desktop\\测试结果N2\\FlyingPoker3.pre",
		"C:\\Users\\FJY\\Desktop\\测试结果N2\\FlyingPoker3.rl",
		400, 250, 1200);
	predict_result2Run_Length("C:\\Users\\FJY\\Desktop\\测试结果N2\\FlyingPokerPingpong.pre",
		"C:\\Users\\FJY\\Desktop\\测试结果N2\\FlyingPokerPingpong.rl",
		400, 250, 1200);*/

	//无符号0阶指数哥伦布编码
	/*Run_Length2CRL("C:\\Users\\FJY\\Desktop\\测试结果N2\\Clock2.rl",
		"C:\\Users\\FJY\\Desktop\\测试结果N2\\Clock2.cdat",
		400, 250, 400);
	Run_Length2CRL("C:\\Users\\FJY\\Desktop\\测试结果N2\\ClockCup.rl",
		"C:\\Users\\FJY\\Desktop\\测试结果N2\\ClockCup.cdat",
		400, 250, 400);
	Run_Length2CRL("C:\\Users\\FJY\\Desktop\\测试结果N2\\FlyingPoker3.rl",
		"C:\\Users\\FJY\\Desktop\\测试结果N2\\FlyingPoker3.cdat",
		400, 250, 1200);
	Run_Length2CRL("C:\\Users\\FJY\\Desktop\\测试结果N2\\FlyingPokerPingpong.rl",
		"C:\\Users\\FJY\\Desktop\\测试结果N2\\FlyingPokerPingpong.cdat",
		400, 250, 1200);*/


//******************************************************************************
	// **** N3 ****		注意更换模型数据！！！！
	//原始脉冲数据转预测误差数据
	/*vidar2pre_16bit_to_32bit("C:\\Users\\FJY\\Desktop\\测试数据\\FlyingRotation.dat",
		"C:\\Users\\FJY\\Desktop\\测试结果N3\\FlyingRotation.pre",
		400, 250, 1200);
	vidar2pre_16bit_to_32bit("C:\\Users\\FJY\\Desktop\\测试数据\\Football1.dat",
		"C:\\Users\\FJY\\Desktop\\测试结果N3\\Football1.pre",
		400, 250, 400);
	vidar2pre_16bit_to_32bit("C:\\Users\\FJY\\Desktop\\测试数据\\Fruits1.dat",
		"C:\\Users\\FJY\\Desktop\\测试结果N3\\Fruits1.pre",
		400, 250, 400);
	vidar2pre_16bit_to_32bit("C:\\Users\\FJY\\Desktop\\测试数据\\HandMoving.dat",
		"C:\\Users\\FJY\\Desktop\\测试结果N3\\HandMoving.pre",
		400, 250, 400);*/

	//预测误差数据转游程数据
	/*predict_result2Run_Length("C:\\Users\\FJY\\Desktop\\测试结果N3\\FlyingRotation.pre",
		"C:\\Users\\FJY\\Desktop\\测试结果N3\\FlyingRotation.rl",
		400, 250, 1200);
	predict_result2Run_Length("C:\\Users\\FJY\\Desktop\\测试结果N3\\Football1.pre",
		"C:\\Users\\FJY\\Desktop\\测试结果N3\\Football1.rl",
		400, 250, 400);
	predict_result2Run_Length("C:\\Users\\FJY\\Desktop\\测试结果N3\\Fruits1.pre",
		"C:\\Users\\FJY\\Desktop\\测试结果N3\\Fruits1.rl",
		400, 250, 400);
	predict_result2Run_Length("C:\\Users\\FJY\\Desktop\\测试结果N3\\HandMoving.pre",
		"C:\\Users\\FJY\\Desktop\\测试结果N3\\HandMoving.rl",
		400, 250, 400);*/

	//无符号0阶指数哥伦布编码
	/*Run_Length2CRL("C:\\Users\\FJY\\Desktop\\测试结果N3\\FlyingRotation.rl",
		"C:\\Users\\FJY\\Desktop\\测试结果N3\\FlyingRotation.cdat",
		400, 250, 1200);
	Run_Length2CRL("C:\\Users\\FJY\\Desktop\\测试结果N3\\Football1.rl",
		"C:\\Users\\FJY\\Desktop\\测试结果N3\\Football1.cdat",
		400, 250, 400);
	Run_Length2CRL("C:\\Users\\FJY\\Desktop\\测试结果N3\\Fruits1.rl",
		"C:\\Users\\FJY\\Desktop\\测试结果N3\\Fruits1.cdat",
		400, 250, 400);
	Run_Length2CRL("C:\\Users\\FJY\\Desktop\\测试结果N3\\HandMoving.rl",
		"C:\\Users\\FJY\\Desktop\\测试结果N3\\HandMoving.cdat",
		400, 250, 400);*/


//**********************************************************************************
	// **** N4 ****		注意更换模型数据！！！！
	//原始脉冲数据转预测误差数据
	/*vidar2pre_16bit_to_32bit("C:\\Users\\FJY\\Desktop\\测试数据\\HighSpeedRail.dat",
		"C:\\Users\\FJY\\Desktop\\测试结果N4\\HighSpeedRail.pre",
		400, 250, 1200);
	vidar2pre_16bit_to_32bit("C:\\Users\\FJY\\Desktop\\测试数据\\Keyboard2.dat",
		"C:\\Users\\FJY\\Desktop\\测试结果N4\\Keyboard2.pre",
		400, 250, 400);
	vidar2pre_16bit_to_32bit("C:\\Users\\FJY\\Desktop\\测试数据\\Mouse1.dat",
		"C:\\Users\\FJY\\Desktop\\测试结果N4\\Mouse1.pre",
		400, 250, 400);
	vidar2pre_16bit_to_32bit("C:\\Users\\FJY\\Desktop\\测试数据\\Numbers_on_car.dat",
		"C:\\Users\\FJY\\Desktop\\测试结果N4\\Numbers_on_car.pre",
		400, 250, 1600);*/

	//预测误差数据转游程数据
	/*predict_result2Run_Length("C:\\Users\\FJY\\Desktop\\测试结果N4\\HighSpeedRail.pre",
		"C:\\Users\\FJY\\Desktop\\测试结果N4\\HighSpeedRail.rl",
		400, 250, 1200);
	predict_result2Run_Length("C:\\Users\\FJY\\Desktop\\测试结果N4\\Keyboard2.pre",
		"C:\\Users\\FJY\\Desktop\\测试结果N4\\Keyboard2.rl",
		400, 250, 400);
	predict_result2Run_Length("C:\\Users\\FJY\\Desktop\\测试结果N4\\Mouse1.pre",
		"C:\\Users\\FJY\\Desktop\\测试结果N4\\Mouse1.rl",
		400, 250, 400);
	predict_result2Run_Length("C:\\Users\\FJY\\Desktop\\测试结果N4\\Numbers_on_car.pre",
		"C:\\Users\\FJY\\Desktop\\测试结果N4\\Numbers_on_car.rl",
		400, 250, 1600);*/

	//无符号0阶指数哥伦布编码
	/*Run_Length2CRL("C:\\Users\\FJY\\Desktop\\测试结果N4\\HighSpeedRail.rl",
		"C:\\Users\\FJY\\Desktop\\测试结果N4\\HighSpeedRail.cdat",
		400, 250, 1200);
	Run_Length2CRL("C:\\Users\\FJY\\Desktop\\测试结果N4\\Keyboard2.rl",
		"C:\\Users\\FJY\\Desktop\\测试结果N4\\Keyboard2.cdat",
		400, 250, 400);
	Run_Length2CRL("C:\\Users\\FJY\\Desktop\\测试结果N4\\Mouse1.rl",
		"C:\\Users\\FJY\\Desktop\\测试结果N4\\Mouse1.cdat",
		400, 250, 400);
	Run_Length2CRL("C:\\Users\\FJY\\Desktop\\测试结果N4\\Numbers_on_car.rl",
		"C:\\Users\\FJY\\Desktop\\测试结果N4\\Numbers_on_car.cdat",
		400, 250, 1600);*/


//*******************************************************************************
	// **** N5 ****		注意更换模型数据！！！！
	//原始脉冲数据转预测误差数据
	/*vidar2pre_16bit_to_32bit("C:\\Users\\FJY\\Desktop\\测试数据\\Opera.dat",
		"C:\\Users\\FJY\\Desktop\\测试结果N5\\Opera.pre",
		400, 250, 400);
	vidar2pre_16bit_to_32bit("C:\\Users\\FJY\\Desktop\\测试数据\\PingpongServe.dat",
		"C:\\Users\\FJY\\Desktop\\测试结果N5\\PingpongServe.pre",
		400, 250, 1200);
	vidar2pre_16bit_to_32bit("C:\\Users\\FJY\\Desktop\\测试数据\\PKURotation.dat",
		"C:\\Users\\FJY\\Desktop\\测试结果N5\\PKURotation.pre",
		400, 250, 400);
	vidar2pre_16bit_to_32bit("C:\\Users\\FJY\\Desktop\\测试数据\\Tennisball2.dat",
		"C:\\Users\\FJY\\Desktop\\测试结果N5\\Tennisball2.pre",
		400, 250, 400);*/

	//预测误差数据转游程数据
	/*predict_result2Run_Length("C:\\Users\\FJY\\Desktop\\测试结果N5\\Opera.pre",
		"C:\\Users\\FJY\\Desktop\\测试结果N5\\Opera.rl",
		400, 250, 400);
	predict_result2Run_Length("C:\\Users\\FJY\\Desktop\\测试结果N5\\PingpongServe.pre",
		"C:\\Users\\FJY\\Desktop\\测试结果N5\\PingpongServe.rl",
		400, 250, 1200);
	predict_result2Run_Length("C:\\Users\\FJY\\Desktop\\测试结果N5\\PKURotation.pre",
		"C:\\Users\\FJY\\Desktop\\测试结果N5\\PKURotation.rl",
		400, 250, 400);
	predict_result2Run_Length("C:\\Users\\FJY\\Desktop\\测试结果N5\\Tennisball2.pre",
		"C:\\Users\\FJY\\Desktop\\测试结果N5\\Tennisball2.rl",
		400, 250, 400);*/

	//无符号0阶指数哥伦布编码
	/*Run_Length2CRL("C:\\Users\\FJY\\Desktop\\测试结果N5\\Opera.rl",
		"C:\\Users\\FJY\\Desktop\\测试结果N5\\Opera.cdat",
		400, 250, 400);
	Run_Length2CRL("C:\\Users\\FJY\\Desktop\\测试结果N5\\PingpongServe.rl",
		"C:\\Users\\FJY\\Desktop\\测试结果N5\\PingpongServe.cdat",
		400, 250, 1200);
	Run_Length2CRL("C:\\Users\\FJY\\Desktop\\测试结果N5\\PKURotation.rl",
		"C:\\Users\\FJY\\Desktop\\测试结果N5\\PKURotation.cdat",
		400, 250, 400);
	Run_Length2CRL("C:\\Users\\FJY\\Desktop\\测试结果N5\\Tennisball2.rl",
		"C:\\Users\\FJY\\Desktop\\测试结果N5\\Tennisball2.cdat",
		400, 250, 400);*/


//	return 0;
//}



//int main(int argc, char* argv[])
//{
	/*if (argc < 6)
	{
		printf("\nNeed more arguments:");
		return 0;
	}*/
	//vidar2pre_16bit_to_16bit_space(argv[1], argv[2], atoi(argv[3]), atoi(argv[4]), atoi(argv[5]));
	//predict_result2Run_Length(argv[1], argv[2], atoi(argv[3]), atoi(argv[4]), atoi(argv[5]));
	//Run_Length2CRL(argv[1], argv[2], atoi(argv[3]), atoi(argv[4]), atoi(argv[5]));
	//vidar2pixel(argv[1], argv[2], atoi(argv[3]), atoi(argv[4]), atoi(argv[5]));


	/*vidar2pre_16bit_to_16bit_space("C:\\Users\\FJY\\Desktop\\5轮测试400x50\\Balloon0.dat",
		"C:\\Users\\FJY\\Desktop\\Balloon0.pre",
		400, 50, 800);
	pre_16bit_to_16bit_space2vidar("C:\\Users\\FJY\\Desktop\\Balloon0.pre",
		"C:\\Users\\FJY\\Desktop\\Balloon0.dat",
		400, 50, 800);*/
	/*vidar2pre_16bit_to_16bit("C:\\Users\\FJY\\Desktop\\测试数据\\BadmintonHitNet4.dat",
		"C:\\Users\\FJY\\Desktop\\BadmintonHitNet4.pre", 
		400, 250, 1200);*/
	/*pre_16bit_to_16bit2vidar("C:\\Users\\FJY\\Desktop\\BadmintonHitNet4.pre",
		"C:\\Users\\FJY\\Desktop\\BadmintonHitNet4(解码).dat",
		400, 250, 1200);*/

	/*if (compareFiles("C:\\Users\\FJY\\Desktop\\Balloon0.dat",
		"C:\\Users\\FJY\\Desktop\\5轮测试400x50\\Balloon0.dat") == 0)
	{
		printf("文件完全相同!!!!!!\n");
	}
	else
	{
		printf("文件不同\n");
	}*/

	//if (argc < 6)
	//{
	//	printf("\nNeed more arguments:");
	//	return 0;
	//}
	//vidar2pre_16bit_to_16bit(argv[1], argv[2], atoi(argv[3]), atoi(argv[4]), atoi(argv[5]));
	
	/*vidar2pre_16bit_no_mis("C:\\Users\\FJY\\Desktop\\测试数据80x250\\BadmintonHitNet4.dat",
		"C:\\Users\\FJY\\Desktop\\BadmintonHitNet4.pre", 
		80, 250, 1200);*/

	/*vidar2pixel("C:\\Users\\FJY\\Desktop\\训练数据320x250\\BadmintonHitNet4.dat",
		"C:\\Users\\FJY\\Desktop\\pixel\\BadmintonHitNet4.pix",
		320, 250, 1200);*/

	/*pixel2misel("C:\\Users\\FJY\\Desktop\\训练数据320x250\\BadmintonHitNet4.pix",
		"C:\\Users\\FJY\\Desktop\\misel\\BadmintonHitNet4.mis",
		320, 250, 1200);*/

	/*if (argc < 6)
	{
		printf("\nNeed more arguments:");
		return 0;
	}*/
	//vidar2pixel(argv[1], argv[2], atoi(argv[3]), atoi(argv[4]), atoi(argv[5]));
	//pixel2misel(argv[1], argv[2], atoi(argv[3]), atoi(argv[4]), atoi(argv[5]));

	/*if (argc < 11)
	{
		printf("parameter error, the command line format:\n");
		printf("*.exe input_filename output_filename w1 h1 fnum1 x0 y0 w2 h2 fnum2\n");
		return 1;
	}
	cut_vidar(argv[1], argv[2], atoi(argv[3]), atoi(argv[4]), atoi(argv[5]), atoi(argv[6]), atoi(argv[7]), atoi(argv[8]), atoi(argv[9]), atoi(argv[10]));
	*/
	/*vidar2pixel("C:\\Users\\FJY\\Desktop\\脉冲流数据\\HandMoving.dat",
		"C:\\Users\\FJY\\Desktop\\HandMoving.pix",
		400, 250, 400);*/

	/*pixel2misel("C:\\Users\\FJY\\Desktop\\HandMoving.pix",
		"C:\\Users\\FJY\\Desktop\\HandMoving.mis",
		400, 250, 400);*/
	/*misel_Vnums("C:\\Users\\FJY\\Desktop\\HandMoving.mis", 
		400, 250, 400);*/

//	return 0;
//}

//int main(int argc, char* argv[])
//{

	/*preByte2prebit((char*)"C:\\Users\\FJY\\Desktop\\测试结果N5\\Opera.pre", 
		(char*)"C:\\Users\\FJY\\Desktop\\按比特保存\\Opera.pre", 400, 250, 400);*/
	/*if (argc < 6)
	{
		printf("\nNeed more arguments:");
		return 0;
	}*/
	//preByte2prebit(argv[1], argv[2], atoi(argv[3]), atoi(argv[4]), atoi(argv[5]));
	

	/*if (argc < 6)
	{
		printf("\nNeed more arguments:");
		return 0;
	}*/
	//vidar2pre_16bit_to_8bit(argv[1], argv[2], atoi(argv[3]), atoi(argv[4]), atoi(argv[5]));
	//predict_result2Run_Length(argv[1], argv[2], atoi(argv[3]), atoi(argv[4]), atoi(argv[5]));
	//Run_Length2CRL(argv[1], argv[2], atoi(argv[3]), atoi(argv[4]), atoi(argv[5]));
//
//	return 0;
//}

int main(int argc, char* argv[])
{
	if (argc < 6)
	{
		printf("\nNeed more arguments:");
		return 0;
	}
	//vidar2pre_16bit_to_32bit(argv[1], argv[2], atoi(argv[3]), atoi(argv[4]), atoi(argv[5]));
	//pre_16bit_to_32bit2vidar(argv[1], argv[2], atoi(argv[3]), atoi(argv[4]), atoi(argv[5]));
	//Arithmetic_Engine_encode(argv[1], argv[2], atoi(argv[3]), atoi(argv[4]), atoi(argv[5]));
	//Arithmetic_Engine_decode(argv[1], argv[2], atoi(argv[3]), atoi(argv[4]), atoi(argv[5]));

	/*if (argc < 3)
	{
		printf("\nNeed more arguments:");
		return 0;
	}

	if (compareFiles(argv[1], argv[2]) == 0)
	{
		printf("文件完全相同!!!!!!\n");
	}
	else
	{
		printf("文件不同\n");
	}
	system("pause");*/

	return 0;
}
