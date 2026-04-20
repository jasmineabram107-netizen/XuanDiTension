#pragma once
#include <vector>

struct YL_var_up {
	double x, z, theta;
};

class CYLE_up {
public:
	CYLE_up(int n_i, double beta_i);
	~CYLE_up();
	void set_count(int n_i);
	void set_beta(double beta_i);
	void solve_equation();
	YL_var_up * get_solutions(int &count_i);

private:
	void init_data();
	void clear_data();
	void d_func_o(YL_var_up *dy, YL_var_up *y, bool init = false);
	void d_func_m(YL_var_up *dy, YL_var_up *y, YL_var_up *k, bool end = false);

private:
	double beta;
	int count;
	//
	bool solved;
	double ds, ds_half;
	YL_var_up *sol;
};

class CShapeFit_up {
public:
	CShapeFit_up(int side_i, int loops_i);
	~CShapeFit_up();
	void set_side(int side_i);
	void set_discont_data(int *xx_i, int *yy_i, int size, int cx, int cy, int x_dim_i, double *storage);
	bool get_cur_R_Beta(double &R_o, double &beta_0, int cur_loop);
	bool optimize();
	bool get_solutions(double R_i, double beta_i, int cx, int cy, std::vector<int> &xx, std::vector<int> &yy);
	double* get_errs() { return err_list; }
	bool get_quantities(double R_i, double beta_i, double *quantities);

private:
	double first_R0_objective_function(int R0_i, double res_x, double R);
	double get_R0(double R_o) { return R_o * xy_dim; }
	double get_anti_R0(double R_o) { return R_o / xy_dim; }
	double objective_function_beta(double beta, double R);
	double objective_function(double R);
	void optimize_first();
	void optimize_beta(int cur_loop);
	void optimize_R0(int cur_loop);
	void simplify_coordinates(std::vector<int> &xx, std::vector<int> &yy);

private:
	//
	CYLE_up *yle;
	double cur_R, cur_beta, *opt_R_Beta, *err_list;
	double beta_min, beta_max;
	double R_min, R_max;
	int side, loops, loops_0;
	// ÄâºÏ
	double *xx, *zz;
	double z_max;
	int size_d;
	double xy_dim;
	// ÓÅ»¯
	double dR, e_R, dR2;
	double beta_err, R0_err;
	int beta_loops;
	int total_steps;
	double opt_err;
};