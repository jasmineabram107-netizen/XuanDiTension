// XuandiZuodi.cpp : 此文件包含 "main" 函数。程序执行将在此处开始并结束。
//

#include <iostream>
#include <windows.h>

int main()
{
	HMODULE module = LoadLibrary(L"YL.dll");
	typedef char *(*JiaoShuiFenxi)(char *imageName, int type, int side, int left_x, int left_y, int right_x, int right_y, double pixel_mms, int opt_loops, double density_diff);

	JiaoShuiFenxi Recognition = (JiaoShuiFenxi)GetProcAddress(module, "Recognition");
	char *result_str = NULL;
	for (int i = 0; i < 1; i++) {
		std::cout << i << "\t";
		int case_no = 4;
		if (case_no == 0) {
			std::string ss = "悬滴\\0028.bmp";
			result_str = Recognition((char*)ss.c_str(), 0, 1, 202, 140, 460, 140, 0.0241, 50, 0.9971);
		}
		else if (case_no == 1) {
			std::string ss = "座滴\\成功.bmp"; // 0
			result_str = Recognition((char*)ss.c_str(), 1, 1, 210, 358, 343, 355, 0.0241, 50, 0.9971);
		}
		else if (case_no == 2) {
			std::string ss = "座滴\\失败.bmp";
			result_str = Recognition((char*)ss.c_str(), 1, 1, 297, 338, 346, 338, 0.0241, 50, 0.9971);
		}
		else if (case_no == 3) {
			std::string ss = "座滴\\右边拟合失败.bmp"; // -2
			result_str = Recognition((char*)ss.c_str(), 1, 1, 217, 401, 431, 416, 0.0241, 50, 0.9971);
		}
		else if (case_no == 4) {
			std::string ss = "座滴\\左边拟合失败.bmp"; // -1
			result_str = Recognition((char*)ss.c_str(), 1, 1, 201, 405, 398, 406, 0.0241, 50, 0.9971);
		}
	}
	std::cout << result_str << "\n";
	std::cin.get();
	return 0;
}

// 运行程序: Ctrl + F5 或调试 >“开始执行(不调试)”菜单
// 调试程序: F5 或调试 >“开始调试”菜单

// 入门使用技巧: 
//   1. 使用解决方案资源管理器窗口添加/管理文件
//   2. 使用团队资源管理器窗口连接到源代码管理
//   3. 使用输出窗口查看生成输出和其他消息
//   4. 使用错误列表窗口查看错误
//   5. 转到“项目”>“添加新项”以创建新的代码文件，或转到“项目”>“添加现有项”以将现有代码文件添加到项目
//   6. 将来，若要再次打开此项目，请转到“文件”>“打开”>“项目”并选择 .sln 文件
