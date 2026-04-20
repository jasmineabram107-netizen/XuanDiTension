// dllmain.cpp : 定义 DLL 应用程序的入口点。
#include "pch.h"
#include <opencv2/opencv.hpp>
#include <time.h>
#include <iostream>
#include "ShapeFit_up.h"
#include "ShapeFit_dn.h"
#include "cJSON.h"
#include "time.h"
#include "utils/internal.h"

#define CHECK_EXPIRED 0
WORD exp_year = 2029, exp_month = 6, exp_day = 1;


#define PI_Value 3.14159265358979323846

int Recognition_up(cv::Mat &frame, int m_side, int left_x, int left_y, int right_x, int right_y, double pixel_mms, int opt_loops, double density_diff, double *outputs, std::vector<std::vector<cv::Point>> *contours);
void correct_base_params(int &left_x, int &left_y, int &right_x, int &right_y, int cols, int rows);
void find_contours(cv::Mat &img, cv::Mat &gray, cv::Mat &edges, std::vector<std::vector<cv::Point>> &contours);
int find_max_contour(std::vector<std::vector<cv::Point>> &contours);
int upper_lower_line(int y0, int dx0, int dy0, int dx, int y);
void clean_data(int *xx, int *yy, int size, int x_e, int y0, cv::Mat &edges);
int* find_contour_up(cv::Mat &img, cv::Point &pt_l, cv::Point &pt_r, int *dimensions);
void calc_quantities(double R, double beta, double *V_Area, double pixel_mms, double density_diff, double *outputs);
/////////////////
int Recognition_dn(cv::Mat &frame, int m_side, int left_x, int left_y, int right_x, int right_y, double pixel_mms, int opt_loops, double density_diff, double *outputs, std::vector<std::vector<cv::Point>> *contours);
double get_base_line_angle(int left_x, int left_y, int right_x, int right_y);
int* find_contour_dn(cv::Mat &img, cv::Point &pt_l, cv::Point &pt_r, int *dimensions, bool &bad_image);
/////////////////

char *json_str_up = NULL, *json_str_dn = NULL;

extern "C" __declspec(dllexport) char * Recognition(char *imageName, int type, int side, int left_x, int left_y, int right_x, int right_y, double pixel_mms, int opt_loops, double density_diff)
{
	std::cout << imageName << "\n";
	cv::Mat frame = cv::imread(imageName);
	double outputs[12] = { 0 };
	std::vector<std::vector<cv::Point>> contours[2];
	int result_code = 0;
//#if CHECK_EXPIRED
//	bool expired = false;
//	SYSTEMTIME sys;
//	GetLocalTime(&sys);
//	if (sys.wYear > exp_year) expired = true;
//	else if (sys.wYear == exp_year) {
//		if (sys.wMonth > exp_month) expired = true;
//		else if (sys.wMonth == exp_month) {
//			if (sys.wDay > exp_day) expired = true;
//		}
//	}
//	if (expired) result_code = -100;
//#endif
	if (!foo3381_check()) {
		result_code = -100;
	}
	clock_t t1, t2, t3;
	t1 = clock();
	if (!result_code && result_code != -100) {
		if (opt_loops < 1) opt_loops = 1;
		else if (opt_loops > 100) opt_loops = 100;
		if (type == 0) result_code = Recognition_up(frame, side, left_x, left_y, right_x, right_y, pixel_mms, opt_loops, density_diff, outputs, contours);
		else result_code = Recognition_dn(frame, side, left_x, left_y, right_x, right_y, pixel_mms, opt_loops, density_diff, outputs, contours);
	}
	t2 = clock();
	cJSON *json = cJSON_CreateObject();
	cJSON_AddNumberToObject(json, "result_code", result_code);
	// input
	cJSON *input, *sub_input;
	cJSON_AddItemToObject(json, "input", input = cJSON_CreateObject());
	cJSON_AddStringToObject(input, "image_path", imageName);
	cJSON_AddNumberToObject(input, "type", type);
	cJSON_AddNumberToObject(input, "side", side);
	cJSON_AddItemToObject(input, "base_line", sub_input = cJSON_CreateObject());
	cJSON_AddNumberToObject(sub_input, "x1", left_x);
	cJSON_AddNumberToObject(sub_input, "y1", left_y);
	cJSON_AddNumberToObject(sub_input, "x2", right_x);
	cJSON_AddNumberToObject(sub_input, "y2", right_y);
	cJSON_AddItemToObject(input, "param", sub_input = cJSON_CreateObject());
	cJSON_AddNumberToObject(sub_input, "pixel_mm", pixel_mms);
	cJSON_AddNumberToObject(sub_input, "loops", opt_loops);
	cJSON_AddNumberToObject(sub_input, "density_diff", density_diff);
	// origin_contour
	cJSON *result_side, *contour_xy, *sub_xy;
	if (contours[0].size() == 2) {
		int size_left = (int)contours[0][0].size(), size_right = (int)contours[0][1].size();
		if (size_left || size_right) {
			cJSON *origin_contour;
			cJSON_AddItemToObject(json, "origin_contour", origin_contour = cJSON_CreateObject());
			if (size_left) {
				cJSON_AddItemToObject(origin_contour, "left_side", contour_xy = cJSON_CreateArray());
				for (int i = 0; i < size_left; i++) {
					cJSON_AddItemToArray(contour_xy, sub_xy = cJSON_CreateObject());
					cJSON_AddNumberToObject(sub_xy, "x", contours[0][0][i].x);
					cJSON_AddNumberToObject(sub_xy, "y", contours[0][0][i].y);
				}
			}
			if (size_right) {
				cJSON_AddItemToObject(origin_contour, "right_side", contour_xy = cJSON_CreateArray());
				for (int i = 0; i < size_right; i++) {
					cJSON_AddItemToArray(contour_xy, sub_xy = cJSON_CreateObject());
					cJSON_AddNumberToObject(sub_xy, "x", contours[0][1][i].x);
					cJSON_AddNumberToObject(sub_xy, "y", contours[0][1][i].y);
				}
			}
		}
	}
	// output
	if (result_code <= 0 && result_code != -100) {
		cJSON *result;
		cJSON_AddItemToObject(json, "result", result = cJSON_CreateObject());
		// 
		double *side_outputs;
		int left_contour_index, right_contour_index, incline_contour_index, incline_left_index, incline_right_index;
		if (result_code == 0) { // 成功
			left_contour_index = 0;
			right_contour_index = 1;
			incline_contour_index = 2;
			incline_left_index = 0;
			incline_right_index = 2;
		}
		else {
			if (result_code == -1) { // 左边拟合失败（双边拟合）
				left_contour_index = incline_left_index = -1;
				right_contour_index = incline_right_index = 0;
			}
			else { // 右边拟合失败（双边拟合）
				left_contour_index = incline_left_index = 0;
				right_contour_index = incline_right_index = -1;
			}
			incline_contour_index = 1;
		}
		//
		if (left_contour_index > -1) { // left_side
			cJSON_AddItemToObject(result, "left_side", result_side = cJSON_CreateObject());
			side_outputs = outputs;
			cJSON_AddNumberToObject(result_side, "Beta", side_outputs[1]);
			cJSON_AddNumberToObject(result_side, "R0", side_outputs[0]);
			cJSON_AddNumberToObject(result_side, "N", side_outputs[2]);
			cJSON_AddNumberToObject(result_side, "V", side_outputs[3]);
			cJSON_AddNumberToObject(result_side, "Area", side_outputs[4]);
			cJSON_AddNumberToObject(result_side, "Angle", side_outputs[5]);
			cJSON_AddItemToObject(result_side, "contour", contour_xy = cJSON_CreateArray());
			int size = (int)contours[1][left_contour_index].size();
			for (int i = 0; i < size; i++) {
				cJSON_AddItemToArray(contour_xy, sub_xy = cJSON_CreateObject());
				cJSON_AddNumberToObject(sub_xy, "x", contours[1][left_contour_index][i].x);
				cJSON_AddNumberToObject(sub_xy, "y", contours[1][left_contour_index][i].y);
			}
			if (type) {
				cJSON_AddItemToObject(result_side, "incline", sub_input = cJSON_CreateObject());
				cJSON_AddNumberToObject(sub_input, "x1", contours[1][incline_contour_index][incline_left_index].x);
				cJSON_AddNumberToObject(sub_input, "y1", contours[1][incline_contour_index][incline_left_index++].y);
				cJSON_AddNumberToObject(sub_input, "x2", contours[1][incline_contour_index][incline_left_index].x);
				cJSON_AddNumberToObject(sub_input, "y2", contours[1][incline_contour_index][incline_left_index].y);
			}
		}
		if (right_contour_index > -1) { // right_side
			cJSON_AddItemToObject(result, "right_side", result_side = cJSON_CreateObject());
			side_outputs = outputs + 6;
			cJSON_AddNumberToObject(result_side, "Beta", side_outputs[1]);
			cJSON_AddNumberToObject(result_side, "R0", side_outputs[0]);
			cJSON_AddNumberToObject(result_side, "N", side_outputs[2]);
			cJSON_AddNumberToObject(result_side, "V", side_outputs[3]);
			cJSON_AddNumberToObject(result_side, "Area", side_outputs[4]);
			cJSON_AddNumberToObject(result_side, "Angle", side_outputs[5]);
			cJSON_AddItemToObject(result_side, "contour", contour_xy = cJSON_CreateArray());
			int size = (int)contours[1][right_contour_index].size();
			for (int i = 0; i < size; i++) {
				cJSON_AddItemToArray(contour_xy, sub_xy = cJSON_CreateObject());
				cJSON_AddNumberToObject(sub_xy, "x", contours[1][right_contour_index][i].x);
				cJSON_AddNumberToObject(sub_xy, "y", contours[1][right_contour_index][i].y);
			}
			if (type) {
				cJSON_AddItemToObject(result_side, "incline", sub_input = cJSON_CreateObject());
				cJSON_AddNumberToObject(sub_input, "x1", contours[1][incline_contour_index][incline_right_index].x);
				cJSON_AddNumberToObject(sub_input, "y1", contours[1][incline_contour_index][incline_right_index++].y);
				cJSON_AddNumberToObject(sub_input, "x2", contours[1][incline_contour_index][incline_right_index].x);
				cJSON_AddNumberToObject(sub_input, "y2", contours[1][incline_contour_index][incline_right_index].y);
			}
		}
	}
	// convert
	char *result_str;
	if (type == 0) {
		if (json_str_up) {
			free(json_str_up);
		}
		result_str = json_str_up = cJSON_Print(json);
	}
	else {
		if (json_str_dn) {
			free(json_str_dn);
		}
		result_str = json_str_dn = cJSON_Print(json);
	}
	cJSON_Delete(json);
	t3 = clock();
	std::cout << "Recognition: " << t2 - t1 << " ms\n";
	std::cout << "Json: " << t3 - t2 << " ms\n";
	return result_str;
}

/*
	0：成功
	-1：左边拟合失败（双边拟合）
	-2：右边拟合失败（双边拟合）
	1：全局报错
	2：打不开图片
	3：基线参数或其他参数无效
	4：液滴不存在
	5：拟合失败
*/
int Recognition_up(cv::Mat &frame, int m_side, int left_x, int left_y, int right_x, int right_y, double pixel_mms, int opt_loops, double density_diff, double *outputs, std::vector<std::vector<cv::Point>> *contours)
{
	try {
		if (frame.cols < 1 || frame.rows < 1) return 2;
		bool base_bad_param = false;
		// 参数
		if (pixel_mms <= 0.0) return 3;
		if (density_diff <= 0.0) return 3;
		correct_base_params(left_x, left_y, right_x, right_y, frame.cols, frame.rows);
		// 
		cv::Point pt_l(left_x, left_y), pt_r(right_x, right_y);
		int dimensions[6];
		int *xx_l_r = find_contour_up(frame, pt_l, pt_r, dimensions);
		//
		int m_result = 0;
		if (xx_l_r) {
			std::vector<cv::Point> contour_l, contour_r;
			int *xx = xx_l_r, *yy = xx + dimensions[5], size = dimensions[5];
			int dy_l = dimensions[4] - yy[0];
			for (int i = 0; i < dimensions[5]; i++) {
				if (xx[i] < 0) {
					size = i;
					break;
				}
				contour_l.push_back(cv::Point(xx[i], yy[i]));
			}
			contour_l.push_back(cv::Point((dimensions[2] + dimensions[3]) / 2, dimensions[4]));
			/*for (int i = size - 1; i >= 0; i--) {
				contour_l.push_back(cv::Point(xx[i], yy[i]));
			}*/
			xx = yy + dimensions[5], yy = xx + dimensions[5];
			int dy_r = dimensions[4] - yy[0];
			size = dimensions[5];
			for (int i = 0; i < dimensions[5]; i++) {
				if (xx[i] < 0) {
					size = i;
					break;
				}
				contour_r.push_back(cv::Point(xx[i], yy[i]));
			}
			contour_r.push_back(cv::Point((dimensions[2] + dimensions[3]) / 2, dimensions[4]));
			/*for (int i = size - 1; i >= 0; i--) {
				contour_r.push_back(cv::Point(xx[i], yy[i]));
			}*/
			contours[0].push_back(contour_l);
			contours[0].push_back(contour_r);
			// cv::drawContours(img, contours, -1, cv::Scalar(0, 0, 255));
			if (std::min(dy_l, dy_r) < 10) m_result = 4;
		}
		else m_result = 4;
		if (!m_result) {
			// cv::line(img, pt_l, pt_r, cv::Scalar(0, 255, 0));
			// left side
			int sup = (dimensions[2] + dimensions[3]) % 2;
			int cx = (dimensions[2] + dimensions[3]) / 2, cy = dimensions[4];
			int *xx = xx_l_r, *yy = xx + dimensions[5];
			double *storage = (double*)(xx_l_r + 4 * dimensions[5]);
			int loops = opt_loops;
			CShapeFit_up yle_left(0, loops);
			double R = 0.0, beta = 0.0;
			yle_left.set_discont_data(xx, yy, dimensions[5], cx, cy, cx - dimensions[0], storage);
			// yle_left.get_cur_R_Beta(R, beta, 0);
			bool left_success = yle_left.optimize(), right_success = true;
			yle_left.get_cur_R_Beta(R, beta, loops - 1);
			std::vector<int> x_s, y_s;
			yle_left.get_solutions(R, beta, cx, cy, x_s, y_s);
			std::vector<cv::Point> contour;
			if (left_success) {
				int nLen = (int)x_s.size();
				for (int i = 0; i < nLen; i++) {
					contour.push_back(cv::Point(x_s[i], y_s[i]));
				}
				/*for (int i = nLen - 2; i >= 0; i--) {
					contour.push_back(cv::Point(x_s[i], y_s[i]));
				}*/
				contours[1].push_back(contour);
			}
			double V_Area[2] = { 0.0 };
			yle_left.get_quantities(R, beta, V_Area);
			calc_quantities(R, beta, V_Area, pixel_mms, density_diff, outputs);
			outputs[5] = -1.0;
			// right side
			if (sup) cx++;
			x_s.clear();
			y_s.clear();
			contour.clear();
			if (m_side == 0) { // 单边；可以对称操作
				yle_left.set_side(1);
				yle_left.get_solutions(R, beta, cx, cy, x_s, y_s);
				memcpy(outputs + 6, outputs, sizeof(double) * 6);
			}
			else { // 双边；需要单独拟合
				xx = yy + dimensions[5], yy = xx + dimensions[5];
				CShapeFit_up yle_right(1, loops);
				yle_right.set_discont_data(xx, yy, dimensions[5], cx, cy, dimensions[1] - cx, storage);
				right_success = yle_right.optimize();
				double R1 = 0.0, beta1 = 0.0;
				yle_right.get_cur_R_Beta(R1, beta1, loops - 1);
				yle_right.get_solutions(R1, beta1, cx, cy, x_s, y_s);
				yle_right.get_quantities(R1, beta1, V_Area);
				calc_quantities(R1, beta1, V_Area, pixel_mms, density_diff, outputs + 6);
				outputs[6 + 5] = -1.0;
			}
			if (right_success) {
				int nLen = (int)x_s.size();
				for (int i = 0; i < nLen; i++) {
					contour.push_back(cv::Point(x_s[i], y_s[i]));
				}
				/*for (int i = nLen - 2; i >= 0; i--) {
					contour.push_back(cv::Point(x_s[i], y_s[i]));
				}*/
				contours[1].push_back(contour);
			}
			// cv::drawContours(img, contours, -1, cv::Scalar(255, 0, 0));
			if (!left_success && !right_success) m_result = 5;
			else if (!left_success) m_result = -1;
			else if (!right_success) m_result = -2;
		}
		else {
			// cv::line(img, pt_l, pt_r, cv::Scalar(0, 0, 255));
		}
		if (xx_l_r) delete[] xx_l_r;
		//
		return m_result;
	}
	catch (...)
	{
		return 1;
	}
}

/*
	0：成功
	-1：左边拟合失败（双边拟合）
	-2：右边拟合失败（双边拟合）
	1：全局报错
	2：打不开图片
	3：基线参数或其他参数无效
	4：液滴不存在
	5：拟合失败
*/
int Recognition_dn(cv::Mat &frame, int m_side, int left_x, int left_y, int right_x, int right_y, double pixel_mms, int opt_loops, double density_diff, double *outputs, std::vector<std::vector<cv::Point>> *contours)
{
	try {
		if (frame.cols < 1 || frame.rows < 1) return 2;
		bool base_bad_param = false;
		// 参数
		if (pixel_mms <= 0.0) return 3;
		if (density_diff <= 0.0) return 3;
		correct_base_params(left_x, left_y, right_x, right_y, frame.cols, frame.rows);
		double base_line_angle = get_base_line_angle(left_x, left_y, right_x, right_y);
		// 
		cv::Point pt_l(left_x, left_y), pt_r(right_x, right_y);
		int dimensions[6];
		bool bad_image;
		int *xx_l_r = find_contour_dn(frame, pt_l, pt_r, dimensions, bad_image);
		//
		int m_result = 0;
		if (xx_l_r) {
			std::vector<cv::Point> contour_l, contour_r;
			int *xx = xx_l_r, *yy = xx + dimensions[5], size = dimensions[5];
			contour_l.push_back(cv::Point((dimensions[2] + dimensions[3]) / 2, dimensions[4]));
			for (int i = 0; i < dimensions[5]; i++) {
				if (xx[i] < 0) {
					size = i;
					break;
				}
				contour_l.push_back(cv::Point(xx[i], yy[i]));
			}
			int dy_l = yy[size - 1] - dimensions[4];
			/*for (int i = size - 1; i >= 0; i--) {
				contour_l.push_back(cv::Point(xx[i], yy[i]));
			}
			contour_l.push_back(cv::Point((dimensions[2] + dimensions[3]) / 2, dimensions[4]));*/
			xx = yy + dimensions[5], yy = xx + dimensions[5];
			size = dimensions[5];
			contour_r.push_back(cv::Point((dimensions[2] + dimensions[3]) / 2, dimensions[4]));
			for (int i = 0; i < dimensions[5]; i++) {
				if (xx[i] < 0) {
					size = i;
					break;
				}
				contour_r.push_back(cv::Point(xx[i], yy[i]));
			}
			int dy_r = yy[size - 1] - dimensions[4];
			/*for (int i = size - 1; i >= 0; i--) {
				contour_r.push_back(cv::Point(xx[i], yy[i]));
			}
			contour_r.push_back(cv::Point((dimensions[2] + dimensions[3]) / 2, dimensions[4]));*/
			contours[0].push_back(contour_l);
			contours[0].push_back(contour_r);
			/*cv::drawContours(img, contours, -1, cv::Scalar(0, 0, 255));
			imwrite("14.png", img);*/
			if (std::min(dy_l, dy_r) < 10) m_result = 4;
		}
		else m_result = 4;
		if (!m_result) {
			// cv::line(img, pt_l, pt_r, cv::Scalar(0, 255, 0));
			// left side
			int sup = (dimensions[2] + dimensions[3]) % 2;
			int cx = (dimensions[2] + dimensions[3]) / 2, cy = dimensions[4];
			int *xx = xx_l_r, *yy = xx + dimensions[5];
			double *storage = (double*)(xx_l_r + 4 * dimensions[5]);
			int loops = opt_loops;
			CShapeFit_dn yle_left(0, loops);
			double R = 0.0, beta = 0.0;
			yle_left.set_discont_data(xx, yy, dimensions[5], cx, cy, cx - dimensions[0], storage);
			/*yle_left.get_cur_R_Beta(R, beta, 0);
			frame.copyTo(tmp);
			//cv::ellipse(tmp, cv::Point(int(cx), int(dimensions[4] - R)), cv::Size(int(R), int(R)), 0, 90, 270, cv::Scalar(0, 255, 0));
			cv::circle(tmp, cv::Point(int(cx), int(dimensions[4] + R)), int(R), cv::Scalar(0, 255, 0));
			imwrite("15.png", tmp);*/
			/*int fig_no = 16;
			for (beta = 0.05; beta < 0.9; beta += 0.0085) {
				std::vector<int> x_s, y_s;
				yle_left.get_solutions(R, beta, cx, cy, x_s, y_s);
				std::vector<std::vector<cv::Point>> contours;
				std::vector<cv::Point> contour;
				int nLen = (int)x_s.size();
				for (int i = 0; i < nLen; i++) {
					contour.push_back(cv::Point(x_s[i], y_s[i]));
				}
				for (int i = nLen - 2; i >= 0; i--) {
					contour.push_back(cv::Point(x_s[i], y_s[i]));
				}
				contours.push_back(contour);
				frame.copyTo(tmp);
				cv::drawContours(tmp, contours, -1, cv::Scalar(0, 0, 255));
				char str[100];
				sprintf(str, "%d.png", fig_no++);
				imwrite(str, tmp); // imwrite("15.png", tmp);
			}*/
			bool single_side = (m_side == 0);
			std::vector<int> x_s, y_s;
			double V_Area[3] = { 0.0 };
			bool left_success, right_success;
			bool left_curve_success, right_curve_success;
			left_success = yle_left.optimize();
			yle_left.get_cur_R_Beta(R, beta, loops - 1);
			/*frame.copyTo(tmp);
			//cv::ellipse(tmp, cv::Point(int(cx), int(dimensions[4] - R)), cv::Size(int(R), int(R)), 0, 90, 270, cv::Scalar(0, 255, 0));
			cv::circle(tmp, cv::Point(int(cx), int(dimensions[4] + R)), int(R), cv::Scalar(0, 255, 0));
			imwrite("15.png", tmp);*/
			left_curve_success = yle_left.get_solutions(R, beta, cx, cy, single_side, x_s, y_s);
			yle_left.get_quantities(R, beta, V_Area);
			calc_quantities(R, beta, V_Area, pixel_mms, density_diff, outputs);
			outputs[5] = V_Area[2] * 180.0 / PI_Value + base_line_angle;
			int incline_length = yle_left.get_height() / 4;
			std::vector<cv::Point> contour, incline;
			if (left_success && left_curve_success) {
				int nLen = (int)x_s.size() - 1;
				int last_x = x_s[nLen];
				int last_y = y_s[nLen];
				for (int i = 0; i < nLen; i++) {
					contour.push_back(cv::Point(x_s[i], y_s[i]));
				}
				nLen = (int)contour.size();
				for (int i = nLen - 2; i >= 0; i--) {
					contour.push_back(contour[i]);
				}
				contours[1].push_back(contour);
				double xx_l = last_x + incline_length * cos(V_Area[2]);
				double yy_l = last_y - incline_length * sin(V_Area[2]);
				// cv::line(img, cv::Point(last_x, last_y), cv::Point(int(xx_l), int(yy_l)), cv::Scalar(130, 4, 130));
				incline.push_back(cv::Point(last_x, last_y));
				incline.push_back(cv::Point(int(xx_l), int(yy_l)));
			}
			// right side
			if (sup) cx++;
			x_s.clear();
			y_s.clear();
			contour.clear();
			if (m_side == 0) { // 单边；可以对称操作
				yle_left.set_side(1);
				right_success = left_success;
				right_curve_success = left_curve_success;
				yle_left.get_solutions(R, beta, cx, cy, single_side, x_s, y_s);
				memcpy(outputs + 6, outputs, sizeof(double) * 6);
			}
			else { // 双边；需要单独拟合
				xx = yy + dimensions[5], yy = xx + dimensions[5];
				CShapeFit_dn yle_right(1, loops);
				yle_right.set_discont_data(xx, yy, dimensions[5], cx, cy, dimensions[1] - cx, storage);
				/*yle_right.get_cur_R_Beta(R, beta, 0);
				frame.copyTo(tmp);
				//cv::ellipse(tmp, cv::Point(int(cx), int(dimensions[4] - R)), cv::Size(int(R), int(R)), 0, 90, 270, cv::Scalar(0, 255, 0));
				cv::circle(tmp, cv::Point(int(cx), int(dimensions[4] + R)), int(R), cv::Scalar(0, 255, 0));
				imwrite("16.png", tmp);*/
				right_success = yle_right.optimize();
				double R1 = 0.0, beta1 = 0.0;
				yle_right.get_cur_R_Beta(R1, beta1, loops - 1);
				right_curve_success = yle_right.get_solutions(R1, beta1, cx, cy, single_side, x_s, y_s);
				yle_right.get_quantities(R1, beta1, V_Area);
				calc_quantities(R1, beta1, V_Area, pixel_mms, density_diff, outputs + 6);
				outputs[6 + 5] = V_Area[2] * 180.0 / PI_Value - base_line_angle;
				incline_length = yle_right.get_height() / 4;
			}
			if (right_success && right_curve_success) {
				int nLen = (int)x_s.size() - 1;
				int last_x = x_s[nLen];
				int last_y = y_s[nLen];
				for (int i = 0; i < nLen; i++) {
					contour.push_back(cv::Point(x_s[i], y_s[i]));
				}
				nLen = (int)contour.size();
				for (int i = nLen - 2; i >= 0; i--) {
					contour.push_back(contour[i]);
				}
				contours[1].push_back(contour);
				double xx_l = last_x + incline_length * cos(PI_Value - V_Area[2]);
				double yy_l = last_y - incline_length * sin(PI_Value - V_Area[2]);
				// cv::line(img, cv::Point(last_x, last_y), cv::Point(int(xx_l), int(yy_l)), cv::Scalar(130, 4, 130));
				incline.push_back(cv::Point(last_x, last_y));
				incline.push_back(cv::Point(int(xx_l), int(yy_l)));
			}
			contours[1].push_back(incline);
			// cv::drawContours(img, contours, -1, cv::Scalar(255, 0, 0));
			left_success = left_success && left_curve_success;
			right_success = right_success && right_curve_success;
			if (!left_success && !right_success) m_result = 5;
			else if (!left_success) m_result = -1;
			else if (!right_success) m_result = -2;
		}
		else {
			// cv::line(img, pt_l, pt_r, cv::Scalar(0, 0, 255));
		}
		if (xx_l_r) delete[] xx_l_r;
		//
		// cv::imwrite("output1.png", img);
		return m_result;
	}
	catch (...)
	{
		return 1;
	}
}

void correct_base_params(int &left_x, int &left_y, int &right_x, int &right_y, int cols, int rows)
{
	if (right_x < left_x) {
		int temp = right_x;
		right_x = left_x;
		left_x = temp;
		temp = right_y;
		right_y = left_y;
		left_y = temp;
	}
	/*if (left_x < 0) left_x = 0;
	if (right_x >= cols) right_x = cols - 1;
	if (left_y > right_y) {
		if (right_y < 0) right_y = 0;
		if (left_y >= rows) left_y = rows - 1;
	}
	else {
		if (left_y < 0) left_y = 0;
		if (right_y >= rows) right_y = rows - 1;
	}*/
}

void find_contours(cv::Mat &img, cv::Mat &gray, cv::Mat &edges, std::vector<std::vector<cv::Point>> &contours)
{
	cv::cvtColor(img, gray, cv::COLOR_BGR2GRAY);
	cv::Canny(gray, edges, 50, 150);
	// imwrite("11.png", gray);
	// imwrite("12.png", edges);
	cv::findContours(edges, contours, cv::noArray(), cv::RETR_EXTERNAL, cv::CHAIN_APPROX_NONE); // CHAIN_APPROX_SIMPLE
}

int find_max_contour(std::vector<std::vector<cv::Point>> &contours)
{
	int nLen = (int)contours.size();
	int max_ind = -1;
	int max_value = -1;
	for (int i = 0; i < nLen; i++) {
		double cur_value1 = 0.0, cur_value2 = 0.0;
		cv::Rect rt = cv::boundingRect(contours[i]);
		int cur_value = rt.area();
		if (max_value < cur_value) {
			max_value = cur_value;
			max_ind = i;
		}
	}
	return max_ind;
}

int upper_lower_line(int y0, int dx0, int dy0, int dx, int y)
{
	int y1 = y0 + dy0 * dx / dx0;
	if (y1 < y) return -1;
	if (y1 == y) return 0;
	return 1;
}

void clean_data(int *xx, int *yy, int size, int x_e, int y0, cv::Mat &edges)
{
	int dx_p = -2, num = 0;
	// filter
	for (int i = 0; i < size; i++) {
		if (xx[i] < 0) continue;
		if (num == 0) {
			num = 1;
		}
		else if (num == 1) {
			dx_p = xx[i - 1] - xx[i];
			num = 2;
		}
		else {
			int dx_c = xx[i - 1] - xx[i];
			if (dx_c == dx_p) xx[i - 1] = -1;
			else dx_p = dx_c;
		}
	}
	// move
	std::vector<int> xx_s, yy_s;
	num = 0;
	int last_x = -1, last_y = -1;
	bool first_half = true;
	for (int i = 0; i < size; i++) {
		if (xx[i] < 0) continue;
		int cur_y = y0 + i;
		bool adding = false;
		if (num == 0) {
			adding = true;
		}
		else {
			if (xx[i] == x_e) {
				adding = true;
				first_half = false;
			}
			else {
				if (last_x == xx[i]) {
					if (first_half) {
						if (num == 1) adding = true;
						else yy_s[num - 1] = (last_y = cur_y);
					}
				}
				else if (cur_y - last_y > 1) adding = true;
				else if (abs(last_x - xx[i]) > 1) adding = true;
				else if (!first_half) adding = true;
			}
		}
		if (adding) {
			xx_s.push_back(last_x = xx[i]);
			yy_s.push_back(last_y = cur_y);
			num++;
		}
	}
	// filter
	if (num > 1) {
		dx_p = xx_s[1] - xx_s[0];
		int dy_p = yy_s[1] - yy_s[0];
		for (int i = 2; i < num; i++) {
			int dx_c = xx_s[i] - xx_s[i - 1];
			int dy_c = yy_s[i] - yy_s[i - 1];
			if (dx_p == dx_c && dy_p == dy_c) xx_s[i - 1] = -1;
			else {
				dx_p = dx_c;
				dy_p = dy_c;
			}
		}
	}
	// save
	int new_num = 0;
	for (int i = 0; i < num; i++) {
		if (xx_s[i] < 0) continue;
		xx[new_num] = xx_s[i];
		yy[new_num] = yy_s[i];
		// *(edges.ptr<uchar>(yy[new_num], xx[new_num])) = 128;
		new_num++;
	}
	xx[new_num] = -1;
}

int* find_contour_up(cv::Mat &img, cv::Point &pt_l, cv::Point &pt_r, int *dimensions)
{
	cv::Mat gray, edges;
	std::vector<std::vector<cv::Point>> contours;
	find_contours(img, gray, edges, contours);
	int max_ind = find_max_contour(contours);
	if (max_ind < 0) return NULL;
	int x0 = pt_l.x, y0 = pt_l.y;
	int dx0 = pt_r.x - x0;
	int dy0 = pt_r.y - y0;
	cv::Rect rt = cv::boundingRect(contours[max_ind]);
	if (upper_lower_line(y0, dx0, dy0, rt.x - x0, rt.y + rt.height) >= 0) return NULL;
	if (upper_lower_line(y0, dx0, dy0, rt.x + rt.width - x0, rt.y + rt.height) >= 0) return NULL;
	// 定义
	int y_size = rt.y + rt.height - std::min(pt_r.y, y0);
	int *xx_l_r = new int[10 * y_size];
	int *xx_l = xx_l_r, *yy_l = xx_l_r + y_size;
	int *xx_r = xx_l_r + 2 * y_size, *yy_r = xx_l_r + 3 * y_size;
	memset(xx_l, 255, sizeof(int) * y_size);
	memset(xx_r, 255, sizeof(int) * y_size);
	// 原点
	int nLen = (int)contours[max_ind].size();
	int y_o = rt.y + rt.height - 1;
	int x_o1 = -1, x_o2 = -1;
	for (int i = 0; i < nLen; i++) {
		cv::Point pt = contours[max_ind][i];
		if (pt.y < y_o) continue;
		if (x_o1 < 0) x_o1 = x_o2 = pt.x;
		else if (pt.x > x_o2) x_o2 = pt.x;
		else if (pt.x < x_o1) x_o1 = pt.x;
	}
	int x_o = (x_o1 + x_o2) / 2;
	// 扫描轮廓
	dimensions[0] = dimensions[1] = x_o;
	for (int i = 0; i < nLen; i++) {
		cv::Point pt = contours[max_ind][i];
		if (pt.x == x_o) continue;
		int y_s = pt.y - y0;
		if (y_s < 0) continue;
		if (pt.x < x_o) {
			if (xx_l[y_s] < 0 || xx_l[y_s] > pt.x) {
				xx_l[y_s] = pt.x;
				if (pt.x < dimensions[0]) dimensions[0] = pt.x; // 左边-x
			}
		}
		else {
			if (xx_r[y_s] < 0 || xx_r[y_s] < pt.x) {
				xx_r[y_s] = pt.x;
				if (pt.x > dimensions[1]) dimensions[1] = pt.x; // 右边-x
			}
		}
	}
	// 只保留关键点
	for (int i = 0; i < y_size; i++) {
		if (upper_lower_line(y0, dx0, dy0, xx_l[i] - x0, y0 + i) >= 0) xx_l[i] = -1;
	}
	clean_data(xx_l, yy_l, y_size, dimensions[0], y0, edges);
	for (int i = 0; i < y_size; i++) {
		if (upper_lower_line(y0, dx0, dy0, xx_r[i] - x0, y0 + i) >= 0) xx_r[i] = -1;
	}
	clean_data(xx_r, yy_r, y_size, dimensions[1], y0, edges);
	// imwrite("13.png", edges);
	// 保存参数
	dimensions[2] = x_o1;
	dimensions[3] = x_o2;
	dimensions[4] = y_o;
	dimensions[5] = y_size;
	return xx_l_r;
}

void calc_quantities(double R, double beta, double *V_Area, double pixel_mms, double density_diff, double *outputs)
{
	outputs[0] = R * pixel_mms;
	outputs[1] = beta;
	if (beta != 0.0) outputs[2] = outputs[0] * outputs[0] * density_diff * 9.8 / beta;
	else outputs[2] = -1.0;
	outputs[3] = V_Area[0] * (pixel_mms * pixel_mms * pixel_mms);
	outputs[4] = V_Area[1] * (pixel_mms * pixel_mms);
}

//////////////////////////////

double get_base_line_angle(int left_x, int left_y, int right_x, int right_y)
{
	int dx = right_x - left_x, dy = right_y - left_y;
	double angle = atan(double(dy) / dx);
	return angle * 180 / PI_Value;
}

int* find_contour_dn(cv::Mat &img, cv::Point &pt_l, cv::Point &pt_r, int *dimensions, bool &bad_image)
{
	cv::Mat gray, edges;
	std::vector<std::vector<cv::Point>> contours;
	find_contours(img, gray, edges, contours);
	int max_ind = find_max_contour(contours);
	if (max_ind < 0) return NULL;
	int x0 = pt_l.x, y0 = pt_l.y;
	int dx0 = pt_r.x - x0;
	int dy0 = pt_r.y - y0;
	cv::Rect rt = cv::boundingRect(contours[max_ind]);
	if (upper_lower_line(y0, dx0, dy0, rt.x - x0, rt.y) <= 0) return NULL;
	if (upper_lower_line(y0, dx0, dy0, rt.x + rt.width - x0, rt.y) <= 0) return NULL;
	// 定义
	int y_size = std::max(pt_r.y, y0) - rt.y;
	int *xx_l_r = new int[10 * y_size];
	int *xx_l = xx_l_r, *yy_l = xx_l_r + y_size;
	int *xx_r = xx_l_r + 2 * y_size, *yy_r = xx_l_r + 3 * y_size;
	memset(xx_l, 255, sizeof(int) * y_size);
	memset(xx_r, 255, sizeof(int) * y_size);
	// 原点
	int nLen = (int)contours[max_ind].size();
	int y_o = rt.y;
	int x_o1 = -1, x_o2 = -1;
	for (int i = 0; i < nLen; i++) {
		cv::Point pt = contours[max_ind][i];
		if (pt.y > y_o) continue;
		if (x_o1 < 0) x_o1 = x_o2 = pt.x;
		else if (pt.x > x_o2) x_o2 = pt.x;
		else if (pt.x < x_o1) x_o1 = pt.x;
	}
	int x_o = (x_o1 + x_o2) / 2;
	// 扫描轮廓
	dimensions[0] = dimensions[1] = x_o;
	for (int i = 0; i < nLen; i++) {
		cv::Point pt = contours[max_ind][i];
		if (pt.x == x_o) continue;
		int y_s = pt.y - y_o;
		if (y_s >= y_size) continue;
		if (pt.x < x_o) {
			if (xx_l[y_s] < 0 || xx_l[y_s] > pt.x) {
				xx_l[y_s] = pt.x;
				if (pt.x < dimensions[0]) dimensions[0] = pt.x; // 左边-x
			}
		}
		else {
			if (xx_r[y_s] < 0 || xx_r[y_s] < pt.x) {
				xx_r[y_s] = pt.x;
				if (pt.x > dimensions[1]) dimensions[1] = pt.x; // 右边-x
			}
		}
	}
	// 只保留关键点
	for (int i = 0; i < y_size; i++) {
		if (upper_lower_line(y0, dx0, dy0, xx_l[i] - x0, y_o + i) <= 0) xx_l[i] = -1;
	}
	clean_data(xx_l, yy_l, y_size, dimensions[0], y_o, edges);
	for (int i = 0; i < y_size; i++) {
		if (upper_lower_line(y0, dx0, dy0, xx_r[i] - x0, y_o + i) <= 0) xx_r[i] = -1;
	}
	clean_data(xx_r, yy_r, y_size, dimensions[1], y_o, edges);
	// imwrite("13.png", edges);
	// 保存参数
	dimensions[2] = x_o1;
	dimensions[3] = x_o2;
	dimensions[4] = y_o;
	dimensions[5] = y_size;
	return xx_l_r;
}

///////////////////////////////////////////////////////////////