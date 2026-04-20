#include "pch.h"
#include "ShapeFit_up.h"

#define PI_Value 3.14159265358979323846

CYLE_up::CYLE_up(int n_i, double beta_i)
{
	count = n_i;
	beta = beta_i;
	ds = 0.01;
	ds_half = ds / 2;
	init_data();
}

CYLE_up::~CYLE_up()
{
	clear_data();
}

///////////////////////////////////////////////////////////////////////

void CYLE_up::set_count(int n_i)
{
	count = n_i;
	clear_data();
	init_data();
}

void CYLE_up::set_beta(double beta_i)
{
	if (beta != beta_i) {
		beta = beta_i;
		solved = false;
	}
}

void CYLE_up::solve_equation()
{
	if (solved) return;
	YL_var_up *y = sol, *next_y;
	memset(y, 0, sizeof(YL_var_up));
	for (int i = 1; i < count; i++, y++) {
		YL_var_up k1, k2, k3, k4;
		d_func_o(&k1, y, i == 1);
		d_func_m(&k2, y, &k1);
		d_func_m(&k3, y, &k2);
		d_func_m(&k4, y, &k3, true);
		next_y = y + 1;
		next_y->x = y->x + ds * (k1.x + 2 * k2.x + 2 * k3.x + k4.x) / 6.0;
		next_y->z = y->z + ds * (k1.z + 2 * k2.z + 2 * k3.z + k4.z) / 6.0;
		next_y->theta = y->theta + ds * (k1.theta + 2 * k2.theta + 2 * k3.theta + k4.theta) / 6.0;
	}
	solved = true;
}

YL_var_up * CYLE_up::get_solutions(int &count_i)
{
	if (solved) {
		count_i = count;
	}
	else {
		count_i = 0;
	}
	return sol;
}

///////////////////////////////////////////////////////////////////////

void CYLE_up::init_data()
{
	sol = new YL_var_up[count];
	solved = false;
}

void CYLE_up::clear_data()
{
	delete[]sol;
}

void CYLE_up::d_func_o(YL_var_up *dy, YL_var_up *y, bool init)
{
	dy->x = cos(y->theta);
	dy->z = sin(y->theta);
	if (init) dy->theta = 1.0;
	else dy->theta = 2.0 - beta * y->z - sin(y->theta) / y->x;
}

void CYLE_up::d_func_m(YL_var_up *dy, YL_var_up *y, YL_var_up *k, bool end)
{
	double ds_pref = (end) ? ds : ds_half;
	double theta = y->theta + k->theta * ds_pref;
	double z = y->z + k->z * ds_pref;
	double x = y->x + k->x * ds_pref;
	dy->x = cos(theta);
	dy->z = sin(theta);
	dy->theta = 2.0 - beta * z - sin(theta) / x;
}


////////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////

CShapeFit_up::CShapeFit_up(int side_i, int loops_i)
{
	side = side_i;
	loops = loops_i;
	loops_0 = 50;
	opt_R_Beta = new double[loops_i * 2];
	memset(opt_R_Beta, 0, sizeof(double) * loops_i * 2);
	err_list = new double[loops_i * 2];
	memset(err_list, 0, sizeof(double) * loops_i * 2);
	yle = new CYLE_up(1001, cur_beta = 0.5);
	// ”≈ªØ
	dR = 1e-6;
	e_R = dR;
	dR2 = dR * dR;
	beta_err = 0.4;
	beta_loops = 20;
	opt_err = 0.1;
	//
	beta_min = 0.05;
	beta_max = 0.9;
}

CShapeFit_up::~CShapeFit_up()
{
	delete yle;
	delete[]opt_R_Beta;
	delete[]err_list;
}

///////////////////////////////////////////////////////////////////////

void CShapeFit_up::set_side(int side_i)
{
	side = side_i;
}

void CShapeFit_up::set_discont_data(int *xx_i, int *yy_i, int size, int cx, int cy, int x_dim_i, double *storage)
{
	xx = storage;
	zz = xx + size;
	size_d = size;
	int R0_i = -1;
	int hh = cy - yy_i[0];
	int yy_t = cy - max(10, hh / 10);
	xy_dim = max(x_dim_i, hh) / 3.0;
	double res_x = 0.0;
	// check
	for (int i = 0; i < size; i++) {
		if (xx_i[i] < 0 || yy_i[i] == cy) {
			if (yy_i[i] == cy) {
				res_x = abs(cx - xx_i[i]) / xy_dim;
			}
			size_d = i;
			break;
		}
		if (yy_i[i] > yy_t) {
			if (R0_i < 0) R0_i = i;
		}
	}
	if (R0_i == size_d) R0_i = max(3, size_d / 2);
	R0_i = min(size_d - R0_i, size_d);
	// reduction
	z_max = 0.0;
	for (int i = 0, i_up = size_d - 1; i < size_d; i++, i_up--) {
		xx[i] = abs(cx - xx_i[i_up]) / xy_dim;
		zz[i] = abs(cy - yy_i[i_up]) / xy_dim;
		z_max = max(z_max, zz[i]);
	}
	// first - R0
	total_steps = 0;
	cur_R = (hh / 3.0) / xy_dim;
	std::vector<double> ss;
	for (int ii = 0; ii < loops_0; ii++) {
		double f0 = first_R0_objective_function(R0_i, res_x, cur_R);
		ss.push_back(f0);
		double f1 = first_R0_objective_function(R0_i, res_x, cur_R + dR);
		double f_1 = first_R0_objective_function(R0_i, res_x, cur_R - dR);
		double d1f = (f1 - f0) / dR;
		if (fabs(d1f) < dR2) d1f = (f1 - f_1) / (2 * dR);
		double d2f = (f1 - 2 * f0 + f_1) / dR2;
		if (fabs(d1f) < e_R) break;
		if (fabs(d2f) < e_R) break;
		double d_opt_R = -d1f / d2f;
		cur_R += d_opt_R;
		total_steps++;
		if (fabs(d_opt_R) < e_R) break;
	}
	// first beta
	optimize_first();
	if (cur_beta == beta_min) {
		for (int i = 0; i < 10; i++) {
			optimize_first();
			cur_R *= 0.8;
			if (cur_beta != beta_min) {
				optimize_first();
				break;
			}
		}
	}
	opt_R_Beta[0] = cur_R;
	R_min = cur_R * 0.5;
	R_max = cur_R * 1.5;
	R0_err = cur_R * 0.3;
}

bool CShapeFit_up::get_cur_R_Beta(double &R_o, double &beta_0, int cur_loop)
{
	if (cur_loop >= loops) return false;
	int index = 2 * cur_loop;
	if (opt_R_Beta[index] == 0.0) return false;
	R_o = get_R0(opt_R_Beta[index]);
	beta_0 = opt_R_Beta[index + 1];
	return true;
}

bool CShapeFit_up::optimize()
{
	if (!size_d) return false;
	double decrease_ratio = 0.9;
	for (int i = 1; i < loops; i++) {
		optimize_R0(i);
		optimize_beta(i);
		beta_err *= decrease_ratio;
		R0_err *= decrease_ratio;
	}
	bool success = (err_list[2 * loops - 1] < opt_err);
	/*for (int i = 2; i < 2 * loops; i++) {
		if (fabs(err_list[i] - err_list[i - 1]) < 0.0001) {
			if (err_list[i] < 0.1) success = true;
			break;
		}
	}*/
	if (!success) {
		// success = true;
		opt_R_Beta[2 * loops - 2] = opt_R_Beta[0];
		opt_R_Beta[2 * loops - 1] = opt_R_Beta[1];
	}
	return success;
}

bool CShapeFit_up::get_solutions(double R_i, double beta_i, int cx, int cy, std::vector<int> &xx, std::vector<int> &yy)
{
	yle->set_beta(beta_i);
	yle->solve_equation();
	int count = 0;
	YL_var_up *sol = yle->get_solutions(count);
	if (!count) return false;
	double R = get_anti_R0(R_i);
	double zz_th = z_max * 1.2;
	// 
	int lst_x = cx, lst_y = cy;
	xx.push_back(lst_x);
	yy.push_back(lst_y);
	// 
	for (int i = 0; i < count; i++) {
		if (sol[i].z * R > zz_th) break;
		int cur_x = int(sol[i].x * R_i);
		int cur_z = int(sol[i].z * R_i);
		int xxx = (side == 0) ? (cx - cur_x) : (cx + cur_x);
		int yyy = cy - cur_z;
		if (xxx == lst_x && yyy == lst_y) continue;
		xx.push_back(lst_x = xxx);
		yy.push_back(lst_y = yyy);
	}
	simplify_coordinates(xx, yy);
	return true;
}

bool CShapeFit_up::get_quantities(double R_i, double beta_i, double *quantities)
{
	double V_sum = 0.0;
	double A_sum = 0.0;
	// 
	yle->set_beta(beta_i);
	yle->solve_equation();
	int count = 0;
	YL_var_up *sol = yle->get_solutions(count);
	if (!count) return false;
	// 
	double R = get_anti_R0(R_i);
	double last_V = 0.0, last_Area = 0.0;
	for (int i = 1; i < count; i++) {
		if (sol[i].z * R > z_max) break;
		V_sum += (last_V = (PI_Value * sol[i].x * sol[i].x * sin(sol[i].theta)));
		A_sum += (last_Area = 2 * PI_Value * sol[i].x);
	}
	V_sum -= last_V / 2;
	A_sum -= last_Area / 2;
	quantities[0] = V_sum / 100.0 * (R_i * R_i * R_i);
	quantities[1] = A_sum / 100.0 * (R_i * R_i);
	return true;
}

///////////////////////////////////////

double CShapeFit_up::first_R0_objective_function(int R0_i, double res_x, double R)
{
	double sum = 0.0, dz, dd;
	for (int i = 0; i < R0_i; i++) {
		dz = zz[i] - R;
		dd = sqrt(xx[i] * xx[i] + dz * dz) - R;
		sum += dd * dd;
	}
	if (res_x > 0.0) {
		dd = sqrt(res_x * res_x + R * R) - R;
		sum += dd * dd;
	}
	return sum;
}

double CShapeFit_up::objective_function_beta(double beta, double R)
{
	yle->set_beta(beta);
	yle->solve_equation();
	return objective_function(R);
}

double CShapeFit_up::objective_function(double R)
{
	int count = 0;
	YL_var_up *sol = yle->get_solutions(count);
	double sum = 0.0;
	int init_i = 1;
	for (int i = 0; i < size_d; i++) {
		double reduced_zz = zz[i] / R;
		for (int j = init_i; j < count; j++) {
			if (sol[j].z > reduced_zz) {
				init_i = j;
				break;
			}
		}
		if (sol[init_i].z < reduced_zz) {
			break;
		}
		int cur_step1 = init_i, cur_step2 = init_i - 1;
		double ratio2 = (sol[cur_step1].z - reduced_zz) / (sol[cur_step1].z - sol[cur_step2].z), ratio1 = 1.0 - ratio2;
		double cur_x = (sol[cur_step1].x * ratio1 + sol[cur_step2].x * ratio2);
		// double cur_z = (sol[cur_step1].z * ratio1 + sol[cur_step2].z * ratio2);
		double dx = xx[i] - cur_x * R;
		// double dz = zz[i] - cur_z * R;
		sum += dx * dx;
	}
	return sum;
}

void CShapeFit_up::optimize_first()
{
	double beta1 = beta_min, beta2 = beta_max;
	double d_betha = (beta2 - beta1) / 100;
	std::vector<double> ff; // check
	double err_opt = -1.0;
	for (double beta = beta1; beta < beta2; beta += d_betha) {
		double cur_err = objective_function_beta(beta, cur_R);
		ff.push_back(cur_err);
		if (cur_err < err_opt || err_opt < 0) {
			err_opt = cur_err;
			cur_beta = beta;
		}
	}
	yle->set_beta(opt_R_Beta[1] = cur_beta);
	yle->solve_equation();
	err_list[1] = err_opt;
}

void CShapeFit_up::optimize_beta(int cur_loop)
{
	double beta1 = max(beta_min, cur_beta - beta_err);
	double beta2 = min(beta_max, cur_beta + beta_err);
	double d_betha = (beta2 - beta1) / 100;
	std::vector<double> ff;
	double err_opt = -1.0;
	for (double beta = beta1; beta < beta2; beta += d_betha) {
		double cur_err = objective_function_beta(beta, cur_R);
		ff.push_back(cur_err);
		if (cur_err < err_opt || err_opt < 0) {
			err_opt = cur_err;
			cur_beta = beta;
		}
	}
	ff.clear();
	yle->set_beta(opt_R_Beta[2 * cur_loop + 1] = cur_beta);
	yle->solve_equation();
	err_list[2 * cur_loop + 1] = err_opt;
	/*ff.push_back(err_opt);
	int opt_index = 0;
	for (int i = 1; i < 100; i++) {
		yle->set_beta(cur_beta + i * d_betha);
		yle->solve_equation();
		ff.push_back(objective_function(cur_R));
		if (ff[i] < ff[opt_index]) opt_index = i;
	}
	if (opt_index) {
		cur_beta += opt_index * d_betha;
	}
	else {
		ff.clear();
		ff.push_back(err_opt);
		opt_index = 0;
		for (int i = 1; i < 100; i++) {
			yle->set_beta(cur_beta - i * d_betha);
			yle->solve_equation();
			ff.push_back(objective_function(cur_R));
			if (ff[i] < ff[opt_index]) opt_index = i;
		}
		if (opt_index) {
			cur_beta -= opt_index * d_betha;
		}
	}
	if (opt_index) {
		yle->set_beta(opt_R_Beta[2 * cur_loop + 1] = cur_beta);
		yle->solve_equation();
		err_opt = ff[opt_index];
	}
	double opt_beta = cur_beta, opt_err = err_lst;
	double d_beta = beta_err / beta_loops;
	for (int i = -beta_loops; i < beta_loops; i++) {
		if (!i) continue;
		double beta = cur_beta + i * d_beta;
		if (beta < beta_min) continue;
		if (beta > beta_max) continue;
		yle->set_beta(beta);
		yle->solve_equation();
		double cur_err = objective_function(cur_R);
		if (cur_err < opt_err) {
			opt_err = cur_err;
			opt_beta = beta;
		}
	}
	yle->set_beta(opt_R_Beta[2 * cur_loop + 1] = cur_beta = opt_beta);
	yle->solve_equation();
	err_lst = opt_err;
	beta_err *= 0.8;
	std::vector<double> ff, beta_s;
	double d_beta = 1e-6, d_e = d_beta, d_beta2 = d_beta * d_beta;
	for (int ii = 0; ii < loops_0; ii++) {
		double f0 = objective_function_beta(cur_beta, cur_R); //ff.push_back(f0); beta_s.push_back(cur_beta);
		double f1 = objective_function_beta(cur_beta + d_beta, cur_R);
		double f_1 = objective_function_beta(cur_beta - d_beta, cur_R);
		double d1f = (f1 - f0) / d_beta;
		double d2f = (f1 - 2 * f0 + f_1) / d_beta2;
		if (fabs(d2f) < d_beta2) break;
		double d_opt_beta = -d1f / d2f;
		cur_beta += d_opt_beta;
		total_steps++;
		if (fabs(d_opt_beta) < d_e) break;
	}
	err_lst = objective_function_beta(opt_R_Beta[2 * cur_loop + 1] = cur_beta, cur_R);*/
}

void CShapeFit_up::optimize_R0(int cur_loop)
{
	/*dR = 1e-7;
	std::vector<double> ff;
	ff.push_back(objective_function(cur_R));
	int opt_index = 0;
	for (int i = 1; i < 100; i++) {
		ff.push_back(objective_function(cur_R + i * dR));
		if (ff[i] < ff[opt_index]) opt_index = i;
	}
	ff.clear();
	ff.push_back(objective_function(cur_R));
	opt_index = 0;
	for (int i = 1; i < 100; i++) {
		ff.push_back(objective_function(cur_R - i * dR));
		if (ff[i] < ff[opt_index]) opt_index = i;
	}
	double opt_beta = cur_R, opt_err = err_lst;
	double d_R0 = R0_err / beta_loops;
	for (int i = -beta_loops; i < beta_loops; i++) {
		if (!i) continue;
		double R = cur_R + i * d_R0;
		if (R < 0.0) continue;
		double cur_err = objective_function(R);
		if (cur_err < opt_err) {
			opt_err = cur_err;
			opt_beta = R;
		}
	}
	opt_R_Beta[2 * cur_loop] = cur_R = opt_beta;
	err_lst = opt_err;
	R0_err *= 0.5;*/
	/*for (int ii = 0; ii < loops_0; ii++) {
		double f0 = objective_function(cur_R);
		double f1 = objective_function(cur_R + dR);
		double f_1 = objective_function(cur_R - dR);
		double d1f = (f1 - f0) / dR;
		if (fabs(d1f) < dR2) d1f = (f1 - f_1) / (2 * dR);
		double d2f = (f1 - 2 * f0 + f_1) / dR2;
		if (fabs(d1f) < e_R) break;
		if (fabs(d2f) < e_R) break;
		double d_opt_R = -d1f / d2f;
		cur_R += d_opt_R;
		total_steps++;
		if (fabs(d_opt_R) < e_R) {
			break;
		}
	}
	err_lst = objective_function(opt_R_Beta[2 * cur_loop] = cur_R);*/
	double R1 = max(R_min, cur_R - R0_err);
	double R2 = min(R_max, cur_R + R0_err);
	double d_R = (R2 - R1) / 100;
	double cur_R0 = cur_R;
	double err_opt = -1.0;
	std::vector<double> ff, R_s;
	for (double R = R1; R < R2; R += d_R) {
		double cur_err = objective_function(R);
		ff.push_back(cur_err);
		R_s.push_back(R);
		if (cur_err < err_opt || err_opt < 0) {
			err_opt = cur_err;
			cur_R = R;
		}
	}
	opt_R_Beta[2 * cur_loop] = cur_R;
	double err1 = objective_function(cur_R0);
	double err2 = objective_function(cur_R0 + d_R);
	if (cur_R0 > cur_R && err1 > err2) {
		int aaa = 1;
	}
	err_list[2 * cur_loop] = err_opt;
}

void CShapeFit_up::simplify_coordinates(std::vector<int> &xx, std::vector<int> &yy)
{
	int dx_p = -2, dy_p = -2, num = 0;
	int size = (int)xx.size();
	// filter
	for (int i = 0; i < size; i++) {
		if (num == 0) {
			num = 1;
		}
		else if (num == 1) {
			dx_p = xx[i - 1] - xx[i];
			dy_p = yy[i - 1] - yy[i];
			num = 2;
		}
		else {
			int dx_c = xx[i - 1] - xx[i];
			int dy_c = yy[i - 1] - yy[i];
			if (dx_c == dx_p && dy_c == dy_p) xx[i - 1] = -1;
			else if (dx_c == dx_p && dx_p == 0) xx[i - 1] = -1;
			else if (dy_p == 0 && dy_c == dy_p) xx[i - 1] = -1;
			else {
				dx_p = dx_c;
				dy_p = dy_c;
			}
		}
	}
	for (int i = size - 1; i > -1; i--) {
		if (xx[i] < 0) {
			xx.erase(xx.begin() + i);
			yy.erase(yy.begin() + i);
		}
	}
}

///////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////
///////////////////////////////////////////////////////////////////////
