
// DemoDlg.cpp: 实现文件
//

#include "pch.h"
#include "framework.h"
#include "Demo.h"
#include "DemoDlg.h"
#include "afxdialogex.h"
#include <opencv2/opencv.hpp>
#include "YLE.h"
#include "YLE_dn.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

// Debug
void imwrite(const char *filename, cv::Mat &img) 
{
#if _DEBUG
	cv::imwrite(filename, img);
#endif
}
// 识别
int Recognition(cv::String filename, int type, int side, int left_x, int left_y, int right_x, int right_y, double pixel_mms, int opt_loops, double density_diff, double *outputs);

// CDemoDlg 对话框
CDemoDlg::CDemoDlg(CWnd* pParent /*=nullptr*/)
	: CDialogEx(IDD_DEMO_DIALOG, pParent)
{
	m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
	base_left_x = 202;
	base_left_y = 115;
	base_right_x = 461;
	base_right_y = 115;
	/*
	base_left_x = 96;
	base_left_y = 361;
	base_right_x = 465;
	base_right_y = 352;
	*/
	//
	imageLoaded = false;
	//
	images_num = 0;
	cur_image_index = -1;
	m_result_code = 0;
	max_load_images_num = 1000;
	// 输入
	pixel_mm = 0.0241;
	loops = 50;
	density1 = 0.9972;
	density2 = 0.0001;
	// 
	m_side = 0;
	m_type = 0;
	m_base_mode = 0;
}

CDemoDlg::~CDemoDlg()
{
	pImgDC->DeleteDC();
}

void CDemoDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialogEx::DoDataExchange(pDX);
	DDX_Text(pDX, IDC_EDIT_LEFT_X, base_left_x);
	DDV_MinMaxInt(pDX, base_left_x, 0, INT32_MAX);
	DDX_Text(pDX, IDC_EDIT_LEFT_Y, base_left_y);
	DDV_MinMaxInt(pDX, base_left_y, 0, INT32_MAX);
	DDX_Text(pDX, IDC_EDIT_RIGHT_X, base_right_x);
	DDV_MinMaxInt(pDX, base_right_x, 0, INT32_MAX);
	DDX_Text(pDX, IDC_EDIT_RIGHT_Y, base_right_y);
	DDV_MinMaxInt(pDX, base_right_y, 0, INT32_MAX);
	// 输入
	DDX_Text(pDX, IDC_EDIT_PIXEL_MM, pixel_mm);
	DDV_MinMaxDouble(pDX, pixel_mm, 0.00001, 1000.0);
	DDX_Text(pDX, IDC_EDIT_LOOPS, loops);
	DDV_MinMaxInt(pDX, loops, 5, 100);
	DDX_Text(pDX, IDC_EDIT_DENSITY1, density1);
	DDV_MinMaxDouble(pDX, density1, 0.0, 1000.0);
	DDX_Text(pDX, IDC_EDIT_DENSITY2, density2);
	DDV_MinMaxDouble(pDX, density2, -10.0, 1000.0);
	//
	DDX_Control(pDX, IDC_LIST_IMAGE_NAMES, m_image_names);
}

BEGIN_MESSAGE_MAP(CDemoDlg, CDialogEx)
	ON_WM_PAINT()
	ON_WM_QUERYDRAGICON()
	ON_COMMAND(ID_MENU_OPEN_FOLDER, &CDemoDlg::OnMenuOpenFolder)
	ON_BN_CLICKED(IDC_RADIO_RESULT_SUCCESS, &CDemoDlg::OnBnClickedRadioResultSuccess)
	ON_BN_CLICKED(IDC_RADIO_RESULT_FAILED, &CDemoDlg::OnBnClickedRadioResultFailed)
	ON_BN_CLICKED(IDC_RADIO_SINGLE_SIDE, &CDemoDlg::OnBnClickedRadioSingleSide)
	ON_BN_CLICKED(IDC_RADIO_DOUBLE_SIDE, &CDemoDlg::OnBnClickedRadioDoubleSide)
	ON_BN_CLICKED(IDC_RADIO_XUANDI, &CDemoDlg::OnBnClickedRadioXuandi)
	ON_BN_CLICKED(IDC_RADIO_ZUODI, &CDemoDlg::OnBnClickedRadioZuodi)
	ON_BN_CLICKED(IDC_RADIO_MANUAL_BASE_LINE, &CDemoDlg::OnBnClickedRadioManualBaseLine)
	ON_BN_CLICKED(IDC_RADIO_AUTO_BASE_LINE, &CDemoDlg::OnBnClickedRadioAutoBaseLine)
END_MESSAGE_MAP()


// CDemoDlg 消息处理程序

BOOL CDemoDlg::OnInitDialog()
{
	CDialogEx::OnInitDialog();

	// 设置此对话框的图标。  当应用程序主窗口不是对话框时，框架将自动
	//  执行此操作
	SetIcon(m_hIcon, TRUE);			// 设置大图标
	SetIcon(m_hIcon, FALSE);		// 设置小图标

	// TODO: 在此添加额外的初始化代码
	m_menu.LoadMenuW(IDR_MENU);
	SetMenu(&m_menu);
	((CButton*)GetDlgItem(IDC_RADIO_XUANDI))->SetCheck(TRUE);
	OnBnClickedRadioXuandi();
	((CButton*)GetDlgItem(IDC_RADIO_SINGLE_SIDE))->SetCheck(TRUE);
	// 
	CWnd *pWnd = GetDlgItem(IDC_PIC_IMAGE);
	pImgDC = pWnd->GetDC();
	pImgDC->SetStretchBltMode(COLORONCOLOR);
	pWnd->GetWindowRect(orgRect);
	drawWidth = orgRect.Width();
	drawHeight = orgRect.Height();

	return TRUE;  // 除非将焦点设置到控件，否则返回 TRUE
}

// 如果向对话框添加最小化按钮，则需要下面的代码
//  来绘制该图标。  对于使用文档/视图模型的 MFC 应用程序，
//  这将由框架自动完成。

void CDemoDlg::OnPaint()
{
	if (IsIconic())
	{
		CPaintDC dc(this); // 用于绘制的设备上下文

		SendMessage(WM_ICONERASEBKGND, reinterpret_cast<WPARAM>(dc.GetSafeHdc()), 0);

		// 使图标在工作区矩形中居中
		int cxIcon = GetSystemMetrics(SM_CXICON);
		int cyIcon = GetSystemMetrics(SM_CYICON);
		CRect rect;
		GetClientRect(&rect);
		int x = (rect.Width() - cxIcon + 1) / 2;
		int y = (rect.Height() - cyIcon + 1) / 2;

		// 绘制图标
		dc.DrawIcon(x, y, m_hIcon);
	}
	else
	{
		loadImage();
		CDialogEx::OnPaint();
	}
}

//当用户拖动最小化窗口时系统调用此函数取得光标
//显示。
HCURSOR CDemoDlg::OnQueryDragIcon()
{
	return static_cast<HCURSOR>(m_hIcon);
}


void CDemoDlg::OnMenuOpenFolder()
{
	// TODO: 在此添加命令处理程序代码
	CFolderPickerDialog dlg;
	if (dlg.DoModal() == IDOK) {
		int nMaxExtent = 0;
		m_image_names.ResetContent();
		images_all.clear();
		dstFolder = dlg.GetFolderPath();
		txt_folder = dstFolder + _T("(txt)");
		dstFolder += _T("\\");
		txt_folder += _T("\\");
		if (!PathIsDirectory(txt_folder)) CreateDirectory(txt_folder, NULL);
		CFileFind filefind;
		BOOL bworking = filefind.FindFile(dstFolder + _T("*.*"));
		while (bworking && images_all.size() < max_load_images_num) {
			bworking = filefind.FindNextFile();
			if (!filefind.IsDots() && !filefind.IsDirectory()) {
				CString pureName = filefind.GetFileName();
				CString titleName = filefind.GetFileTitle();
				CString extName = pureName.Mid(titleName.GetLength());
				if (extName != _T(".bmp") && extName != _T(".png")) continue;
				CString filename = dstFolder + pureName;
				CString txtName;
				getTxtFile(filename, txtName);
				if (PathFileExists(txtName)) continue;
				m_image_names.AddString(pureName);
				CSize cs = pImgDC->GetTextExtent(pureName);
				if (cs.cx > nMaxExtent) nMaxExtent = cs.cx;
				images_all.push_back(filename);
			}
		}
		m_image_names.SetHorizontalExtent(nMaxExtent);
		imageLoaded = false;
		Invalidate();
		SetWindowText(_T("识别"));
		images_num = (int)images_all.size();
		if (images_num == 0) MessageBox(_T("所有图片都看过了！"));
		cur_image_index = -1;
	}
}

void CDemoDlg::showCurrentImage()
{
	if (cur_image_index < 0) return;
	m_image_names.SetCurSel(cur_image_index);
	m_image_names.GetText(cur_image_index, imageName);
	SetWindowText(preTitle = _T("悬滴（描边）[") + imageName + _T("]"));
	imageLoaded = true;
	imageName = images_all[cur_image_index];
	DoRecog();
}

void CDemoDlg::NextImage()
{
	writeResult();
	if (cur_image_index == images_num - 1) {
		if (MessageBox(_T("当前图片都处理好了，继续加载下一批图片吗？"), _T("基线识别"), MB_YESNO) == IDYES) {
			OnMenuOpenFolder();
		}
		return;
	}
	cur_image_index++;
	showCurrentImage();
}

void CDemoDlg::PrevImage()
{
	if (cur_image_index < 1) return;
	cur_image_index--;
	showCurrentImage();
}

void CDemoDlg::writeResult()
{
	if (cur_image_index < 0) return;
	CString txtName;
	getTxtFile(images_all[cur_image_index], txtName);
	FILE *fp = _tfopen(txtName, _T("wt"));
	fprintf(fp, "%d %d\n", base_left_x, base_left_y);
	fprintf(fp, "%d %d\n", base_right_x, base_right_y);
	fprintf(fp, "%d\n", m_side);
	fprintf(fp, "%d", m_result_code);
	fclose(fp);
}

void CDemoDlg::getTxtFile(CString &imageName, CString &txtName)
{
	int path_index = imageName.ReverseFind('\\');
	txtName = txt_folder + imageName.Mid(path_index + 1) + _T(".txt");
}


BOOL CDemoDlg::PreTranslateMessage(MSG* pMsg)
{
	// TODO: 在此添加专用代码和/或调用基类
	if (pMsg->message == WM_KEYDOWN) {
		if (pMsg->wParam == VK_RETURN) return FALSE;
		if (pMsg->wParam == VK_ESCAPE) return FALSE;
		if (pMsg->wParam == VK_PRIOR) PrevImage();
		else if (pMsg->wParam == VK_NEXT) NextImage();
		else if (pMsg->wParam == '1' || pMsg->wParam == VK_NUMPAD1) {
			((CButton*)GetDlgItem(IDC_RADIO_RESULT_SUCCESS))->SetCheck(TRUE);
			((CButton*)GetDlgItem(IDC_RADIO_RESULT_FAILED))->SetCheck(FALSE);
			OnBnClickedRadioResultSuccess();
		}
		else if (pMsg->wParam == '2' || pMsg->wParam == VK_NUMPAD2) {
			((CButton*)GetDlgItem(IDC_RADIO_RESULT_SUCCESS))->SetCheck(FALSE);
			((CButton*)GetDlgItem(IDC_RADIO_RESULT_FAILED))->SetCheck(TRUE);
			OnBnClickedRadioResultFailed();
		}
	}
	return CDialogEx::PreTranslateMessage(pMsg);
}


void CDemoDlg::OnBnClickedRadioResultSuccess()
{
	// TODO: 在此添加控件通知处理程序代码
	m_result_code = 0;
}


void CDemoDlg::OnBnClickedRadioResultFailed()
{
	// TODO: 在此添加控件通知处理程序代码
	m_result_code = 1;
}


void CDemoDlg::OnBnClickedRadioSingleSide()
{
	// TODO: 在此添加控件通知处理程序代码
	m_side = 0;
	DoRecog();
}


void CDemoDlg::OnBnClickedRadioDoubleSide()
{
	// TODO: 在此添加控件通知处理程序代码
	m_side = 1;
	DoRecog();
}

void CDemoDlg::OnBnClickedRadioXuandi()
{
	// TODO: 在此添加控件通知处理程序代码
	GetDlgItem(IDC_RADIO_AUTO_BASE_LINE)->EnableWindow(FALSE);
	((CButton*)GetDlgItem(IDC_RADIO_AUTO_BASE_LINE))->SetCheck(FALSE);
	((CButton*)GetDlgItem(IDC_RADIO_MANUAL_BASE_LINE))->SetCheck(TRUE);
	OnBnClickedRadioManualBaseLine();
	m_type = 0;
}


void CDemoDlg::OnBnClickedRadioZuodi()
{
	// TODO: 在此添加控件通知处理程序代码
	GetDlgItem(IDC_RADIO_AUTO_BASE_LINE)->EnableWindow(TRUE);
	m_type = 1;
}


void CDemoDlg::OnBnClickedRadioManualBaseLine()
{
	// TODO: 在此添加控件通知处理程序代码
	GetDlgItem(IDC_EDIT_LEFT_X)->EnableWindow(TRUE);
	GetDlgItem(IDC_EDIT_LEFT_Y)->EnableWindow(TRUE);
	GetDlgItem(IDC_EDIT_RIGHT_X)->EnableWindow(TRUE);
	GetDlgItem(IDC_EDIT_RIGHT_Y)->EnableWindow(TRUE);
	m_base_mode = 0;
}


void CDemoDlg::OnBnClickedRadioAutoBaseLine()
{
	// TODO: 在此添加控件通知处理程序代码
	GetDlgItem(IDC_EDIT_LEFT_X)->EnableWindow(FALSE);
	GetDlgItem(IDC_EDIT_LEFT_Y)->EnableWindow(FALSE);
	GetDlgItem(IDC_EDIT_RIGHT_X)->EnableWindow(FALSE);
	GetDlgItem(IDC_EDIT_RIGHT_Y)->EnableWindow(FALSE);
	m_base_mode = 1;
}

typedef int(*JiaoShuiFenxi)(cv::String imageName, int mode, int has_pin, bool inclined, bool boundary_supplement, int *dimensions_c);
HMODULE module = LoadLibrary(_T("JiaoshuiFenxiDLL.dll"));
typedef int(*YL)(char *imageName, int type, int side, int left_x, int left_y, int right_x, int right_y, double pixel_mms, int opt_loops, double density_diff, double *outputs);
HMODULE moduleYL = LoadLibrary(_T("YL.dll"));

JiaoShuiFenxi Recognition_base = (JiaoShuiFenxi)GetProcAddress(module, "Recognition");
YL RecognitionYL = (YL)GetProcAddress(moduleYL, "Recognition");

void CDemoDlg::DoRecog()
{
	if (!imageLoaded) return;
	if (!UpdateData(TRUE)) return;
	//cv::String filename = CT2A(imageName.GetString());
	static char persistent_filename[MAX_PATH];

	//// Convert and store in persistent memory
	WideCharToMultiByte(CP_ACP, 0, imageName, -1, persistent_filename, MAX_PATH, NULL, NULL);

	//// Now create cv::String from persistent data if needed
	cv::String filename = persistent_filename;
	double output_quantities[12] = { 0 };
	clock_t t1, t2;
	t1 = clock();
	int m_result;
	double density_diff = 0;
	if (m_base_mode) {
		int dimensions_c[10], *dimensions;
		int result_code = Recognition_base(filename, -1, 0, false, false, dimensions_c);
		//int result_code = Recognition_base(persistent_filename, -1, -1, 0, 0, 0, 0, 0.0241, 50, density_diff);
		if (!result_code) {
			dimensions = dimensions_c + 2;
			base_left_x = dimensions[0];
			base_left_y = dimensions[1];
			base_right_x = dimensions[2];
			base_right_y = dimensions[3];

			UpdateData(FALSE);
		}
	}
	m_result = Recognition(persistent_filename, m_type, m_side, base_left_x, base_left_y, base_right_x, base_right_y, pixel_mm, loops, density1 - density2, output_quantities);
	t2 = clock();

	clock_t duration = t2 - t1;
	CString str;
	str.Format(_T(" - %d 毫秒"), duration);
	SetWindowText(preTitle + str);
	// clear
	GetDlgItem(IDC_EDIT_BETA_L)->SetWindowTextW(_T("-"));
	GetDlgItem(IDC_EDIT_BETA_R)->SetWindowTextW(_T("-"));
	GetDlgItem(IDC_EDIT_R0_L)->SetWindowTextW(_T("-"));
	GetDlgItem(IDC_EDIT_R0_R)->SetWindowTextW(_T("-"));
	GetDlgItem(IDC_EDIT_N_L)->SetWindowTextW(_T("-"));
	GetDlgItem(IDC_EDIT_N_R)->SetWindowTextW(_T("-"));
	GetDlgItem(IDC_EDIT_V_L)->SetWindowTextW(_T("-"));
	GetDlgItem(IDC_EDIT_V_R)->SetWindowTextW(_T("-"));
	GetDlgItem(IDC_EDIT_AREA_L)->SetWindowTextW(_T("-"));
	GetDlgItem(IDC_EDIT_AREA_R)->SetWindowTextW(_T("-"));
	GetDlgItem(IDC_EDIT_ANGLE_L)->SetWindowTextW(_T("-"));
	GetDlgItem(IDC_EDIT_ANGLE_R)->SetWindowTextW(_T("-"));
	// output
	if (m_result <= 0) {
		int IDs[12] = { IDC_EDIT_R0_L, IDC_EDIT_BETA_L, IDC_EDIT_N_L, IDC_EDIT_V_L, IDC_EDIT_AREA_L, IDC_EDIT_ANGLE_L,
						IDC_EDIT_R0_R, IDC_EDIT_BETA_R, IDC_EDIT_N_R, IDC_EDIT_V_R, IDC_EDIT_AREA_R, IDC_EDIT_ANGLE_R };
		for (int i = 0; i < 12; i++) {
			if (output_quantities[i] < 0.0) continue;
			CString res_str;
			res_str.Format(_T("%.3f"), output_quantities[i]);
			GetDlgItem(IDs[i])->SetWindowTextW(res_str);
		}
	}
	if (m_result == 0) {
		GetDlgItem(IDC_EDIT_RESULT)->SetWindowTextW(_T("分析成功"));
		((CButton*)GetDlgItem(IDC_RADIO_RESULT_SUCCESS))->SetCheck(TRUE);
		((CButton*)GetDlgItem(IDC_RADIO_RESULT_FAILED))->SetCheck(FALSE);
		OnBnClickedRadioResultSuccess();
	}
	else {
		((CButton*)GetDlgItem(IDC_RADIO_RESULT_SUCCESS))->SetCheck(FALSE);
		((CButton*)GetDlgItem(IDC_RADIO_RESULT_FAILED))->SetCheck(TRUE);
		OnBnClickedRadioResultFailed();
		if (m_result == 1) {
			GetDlgItem(IDC_EDIT_RESULT)->SetWindowTextW(_T("全局报错"));
		}
		else if (m_result == 2) {
			GetDlgItem(IDC_EDIT_RESULT)->SetWindowTextW(_T("打不开图片"));
		}
		else if (m_result == 3) {
			GetDlgItem(IDC_EDIT_RESULT)->SetWindowTextW(_T("基线参数或其他参数无效"));
		}
		else if (m_result == 4) {
			GetDlgItem(IDC_EDIT_RESULT)->SetWindowTextW(_T("液滴不存在"));
		}
		else if (m_result == 5) {
			GetDlgItem(IDC_EDIT_RESULT)->SetWindowTextW(_T("拟合失败"));
		}
		else if (m_result == -1) {
			GetDlgItem(IDC_EDIT_RESULT)->SetWindowTextW(_T("左边拟合失败"));
		}
		else if (m_result == -2) {
			GetDlgItem(IDC_EDIT_RESULT)->SetWindowTextW(_T("右边拟合失败"));
		}
		if (m_result < 4 && m_result > 0) {
			cv::Mat frame = cv::imread(filename);
			cv::imwrite("output1.png", frame);
		}
	}
	loadImage();
}

void CDemoDlg::loadImage()
{
	if (!imageLoaded) return;
	img.~CImage();
	img.Load(_T("output1.png"));
	int img_width = img.GetWidth();
	int img_height = img.GetHeight();
	pImgDC->FillSolidRect(0, 0, drawWidth, drawHeight, RGB(240, 240, 240));
	img.Draw(*pImgDC, 0, 0);
}

///////////////////////////////////////////////////////////////

#define PI_Value 3.14159265358979323846

int Recognition_up(cv::String filename, int m_side, int left_x, int left_y, int right_x, int right_y, double pixel_mms, int opt_loops, double density_diff, double *outputs);
void correct_base_params(int &left_x, int &left_y, int &right_x, int &right_y, int cols, int rows);
void find_contours(cv::Mat &img, cv::Mat &gray, cv::Mat &edges, std::vector<std::vector<cv::Point>> &contours);
int find_max_contour(std::vector<std::vector<cv::Point>> &contours);
int upper_lower_line(int y0, int dx0, int dy0, int dx, int y);
void clean_data(int *xx, int *yy, int size, int x_e, int y0, cv::Mat &edges);
int* find_contour_up(cv::Mat &img, cv::Point &pt_l, cv::Point &pt_r, int *dimensions);
void calc_quantities(double R, double beta, double *V_Area, double pixel_mms, double density_diff, double *outputs);
/////////////////
int Recognition_dn(cv::String filename, int m_side, int left_x, int left_y, int right_x, int right_y, double pixel_mms, int opt_loops, double density_diff, double *outputs);
double get_base_line_angle(int left_x, int left_y, int right_x, int right_y);
int* find_contour_dn(cv::Mat &img, cv::Point &pt_l, cv::Point &pt_r, int *dimensions, bool &bad_image);
/////////////////

int Recognition(cv::String filename, int type, int side, int left_x, int left_y, int right_x, int right_y, double pixel_mms, int opt_loops, double density_diff, double *outputs)
{
	int result_code;
	if (type == 0) result_code = Recognition_up(filename, side, left_x, left_y, right_x, right_y, pixel_mms, opt_loops, density_diff, outputs);
	else result_code = Recognition_dn(filename, side, left_x, left_y, right_x, right_y, pixel_mms, opt_loops, density_diff, outputs);
	int i_st = 0, i_en = 0;
	if (result_code > 0) { // 失败
		i_en = 12;
	}
	else if (result_code == -1) { // 左边拟合失败（双边拟合）
		i_en = 6;
	}
	else if (result_code == -2) { // 右边拟合失败（双边拟合）
		i_st = 6; i_en = 12;
	}
	for (int i = i_st; i < i_en; i++) outputs[i] = -1.0;
	return result_code;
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
int Recognition_up(cv::String imageName, int m_side, int left_x, int left_y, int right_x, int right_y, double pixel_mms, int opt_loops, double density_diff, double *outputs)
{
	try {
		cv::Mat frame = cv::imread(imageName), img, tmp;
		if (frame.cols < 1 || frame.rows < 1) return 2;
		bool base_bad_param = false;
		// 参数
		if (pixel_mms <= 0.0) return 3;
		if (density_diff <= 0.0) return 3;
		if (opt_loops < 5) opt_loops = 5;
		else if (opt_loops > 100) opt_loops = 100;
		correct_base_params(left_x, left_y, right_x, right_y, frame.cols, frame.rows);
		// 
		cv::Point pt_l(left_x, left_y), pt_r(right_x, right_y);
		int dimensions[6];
		int *xx_l_r = find_contour_up(frame, pt_l, pt_r, dimensions);
		//
		frame.copyTo(img);
		int m_result = 0;
		if (xx_l_r) {
			std::vector<std::vector<cv::Point>> contours;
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
			for (int i = size - 1; i >=0 ; i--) {
				contour_l.push_back(cv::Point(xx[i], yy[i]));
			}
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
			for (int i = size - 1; i >= 0; i--) {
				contour_r.push_back(cv::Point(xx[i], yy[i]));
			}
			contours.push_back(contour_l);
			contours.push_back(contour_r);
			cv::drawContours(img, contours, -1, cv::Scalar(0, 0, 255));
			if (std::min(dy_l, dy_r) < 10) m_result = 4;
		}
		else m_result = 4;
		if (!m_result) {
			cv::line(img, pt_l, pt_r, cv::Scalar(0, 255, 0));
			// left side
			int sup = (dimensions[2] + dimensions[3]) % 2;
			int cx = (dimensions[2] + dimensions[3]) / 2, cy = dimensions[4];
			int *xx = xx_l_r, *yy = xx + dimensions[5];
			double *storage = (double*)(xx_l_r + 4 * dimensions[5]);
			int loops = opt_loops;
			CShapeFit_up yle_left(0, loops);
			double R = 0.0, beta = 0.0;
			yle_left.set_discont_data(xx, yy, dimensions[5], cx, cy, cx - dimensions[0], storage);
			yle_left.get_cur_R_Beta(R, beta, 0);
			/*frame.copyTo(tmp);
			//cv::ellipse(tmp, cv::Point(int(cx), int(dimensions[4] - R)), cv::Size(int(R), int(R)), 0, 90, 270, cv::Scalar(0, 255, 0));
			cv::circle(tmp, cv::Point(int(cx), int(dimensions[4] - R)), int(R), cv::Scalar(0, 255, 0));
			imwrite("14.png", tmp);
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
			bool left_success = yle_left.optimize(), right_success;
			yle_left.get_cur_R_Beta(R, beta, loops - 1);
			/*frame.copyTo(tmp);
			//cv::ellipse(tmp, cv::Point(int(cx), int(dimensions[4] - R)), cv::Size(int(R), int(R)), 0, 90, 270, cv::Scalar(0, 255, 0));
			cv::circle(tmp, cv::Point(int(cx), int(dimensions[4] - R)), int(R), cv::Scalar(0, 255, 0));
			imwrite("15.png", tmp);*/
			std::vector<int> x_s, y_s;
			yle_left.get_solutions(R, beta, cx, cy, x_s, y_s);
			std::vector<std::vector<cv::Point>> contours;
			std::vector<cv::Point> contour;
			if (left_success) {
				int nLen = (int)x_s.size();
				for (int i = 0; i < nLen; i++) {
					contour.push_back(cv::Point(x_s[i], y_s[i]));
				}
				for (int i = nLen - 2; i >= 0; i--) {
					contour.push_back(cv::Point(x_s[i], y_s[i]));
				}
				contours.push_back(contour);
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
				right_success = left_success;
			}
			else { // 双边；需要单独拟合
				xx = yy + dimensions[5], yy = xx + dimensions[5];
				CShapeFit_up yle_right(1, loops);
				yle_right.set_discont_data(xx, yy, dimensions[5], cx, cy, dimensions[1] - cx, storage);
				right_success = yle_right.optimize();
				/*int fig_no = 14;
				char str[100];
				for (int i = 0; i < loops; i++, fig_no++) {
					yle_right.get_cur_R_Beta(R, beta, i);
					frame.copyTo(tmp);
					cv::ellipse(tmp, cv::Point(int(cx), int(dimensions[4] - R)), cv::Size(int(R), int(R)), 270, 90, 180, cv::Scalar(0, 255, 0));
					sprintf(str, "%d.png", fig_no);
					imwrite(str, tmp); // imwrite("14.png", tmp);
					std::vector<int> x_s, y_s;
					yle_right.get_solutions(R, beta, cx, cy, x_s, y_s);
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
					sprintf(str, "%d.png", (fig_no + loops));
					imwrite(str, tmp); // imwrite("15.png", tmp);
				}*/
				double R1 = 0.0, beta1 = 0.0;
				yle_right.get_cur_R_Beta(R1, beta1, loops - 1);
				yle_right.get_solutions(R1, beta1, cx, cy, x_s, y_s);
				int aaa = 1;
				yle_right.get_quantities(R1, beta1, V_Area);
				calc_quantities(R1, beta1, V_Area, pixel_mms, density_diff, outputs + 6);
				outputs[6 + 5] = -1.0;
			}
			if (right_success) {
				int nLen = (int)x_s.size();
				for (int i = 0; i < nLen; i++) {
					contour.push_back(cv::Point(x_s[i], y_s[i]));
				}
				for (int i = nLen - 2; i >= 0; i--) {
					contour.push_back(cv::Point(x_s[i], y_s[i]));
				}
				contours.push_back(contour);
			}
			cv::drawContours(img, contours, -1, cv::Scalar(255, 0, 0));
			if (!left_success && !right_success) m_result = 5;
			else if (!left_success) m_result = -1;
			else if (!right_success) m_result = -2;
		}
		else cv::line(img, pt_l, pt_r, cv::Scalar(0, 0, 255));
		if (xx_l_r) delete[] xx_l_r;
		//
		cv::imwrite("output1.png", img);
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
int Recognition_dn(cv::String imageName, int m_side, int left_x, int left_y, int right_x, int right_y, double pixel_mms, int opt_loops, double density_diff, double *outputs)
{
	try {
		cv::Mat frame = cv::imread(imageName), img, tmp;
		if (frame.cols < 1 || frame.rows < 1) return 2;
		bool base_bad_param = false;
		// 参数
		if (pixel_mms <= 0.0) return 3;
		if (density_diff <= 0.0) return 3;
		if (opt_loops < 5) opt_loops = 5;
		else if (opt_loops > 100) opt_loops = 100;
		correct_base_params(left_x, left_y, right_x, right_y, frame.cols, frame.rows);//exchange left and right point if right_x < left_x
		double base_line_angle = get_base_line_angle(left_x, left_y, right_x, right_y);//get base_line_angle
		// 
		cv::Point pt_l(left_x, left_y), pt_r(right_x, right_y);
		int dimensions[6];
		bool bad_image;
		int *xx_l_r = find_contour_dn(frame, pt_l, pt_r, dimensions, bad_image);
		//
		frame.copyTo(img);
		int m_result = 0;
		if (xx_l_r) {
			std::vector<std::vector<cv::Point>> contours;
			std::vector<cv::Point> contour_l, contour_r;
			int *xx = xx_l_r, *yy = xx + dimensions[5], size = dimensions[5];
			// contour_l :(x0, yo), (x[i],y[i])(x[i]>0), (x[i],y[i])(all), (x0, yo),
			contour_l.push_back(cv::Point((dimensions[2] + dimensions[3]) / 2, dimensions[4]));//[x(0),y(0)]
			for (int i = 0; i < dimensions[5]; i++) {
				if (xx[i] < 0) {
					size = i;
					break;
				}
				contour_l.push_back(cv::Point(xx[i], yy[i]));
			}
			int dy_l = yy[size - 1] - dimensions[4];
			for (int i = size - 1; i >= 0; i--) {
				contour_l.push_back(cv::Point(xx[i], yy[i]));
			}
			contour_l.push_back(cv::Point((dimensions[2] + dimensions[3]) / 2, dimensions[4]));
			// contour_r :(x0, yo), (x[i],y[i])(x[i]>0), (x[i],y[i])(all), (x0, yo),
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
			for (int i = size - 1; i >= 0; i--) {
				contour_r.push_back(cv::Point(xx[i], yy[i]));
			}
			contour_r.push_back(cv::Point((dimensions[2] + dimensions[3]) / 2, dimensions[4]));
			contours.push_back(contour_l);
			contours.push_back(contour_r);
			cv::drawContours(img, contours, -1, cv::Scalar(0, 0, 255));
			imwrite("14.png", img);
			if (std::min(dy_l, dy_r) < 10) 
				m_result = 4;
		}
		else m_result = 4;
		if (!m_result) {
			cv::line(img, pt_l, pt_r, cv::Scalar(0, 255, 0));
			// left side
			int sup = (dimensions[2] + dimensions[3]) % 2;
			int cx = (dimensions[2] + dimensions[3]) / 2, cy = dimensions[4];
			int *xx = xx_l_r, *yy = xx + dimensions[5];
			double *storage = (double*)(xx_l_r + 4 * dimensions[5]);
			int loops = opt_loops;
			CShapeFit_dn yle_left(0, loops);
			double R = 0.0, beta = 0.0;
			yle_left.set_discont_data(xx, yy, dimensions[5], cx, cy, cx - dimensions[0], storage);
			yle_left.get_cur_R_Beta(R, beta, 0);
			frame.copyTo(tmp);
			//cv::ellipse(tmp, cv::Point(int(cx), int(dimensions[4] - R)), cv::Size(int(R), int(R)), 0, 90, 270, cv::Scalar(0, 255, 0));
			cv::circle(tmp, cv::Point(int(cx), int(dimensions[4] + R)), int(R), cv::Scalar(0, 255, 0));
			imwrite("15.png", tmp);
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
			std::vector<std::vector<cv::Point>> contours;
			std::vector<cv::Point> contour;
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
				contours.push_back(contour);
				double xx_l = last_x + incline_length * cos(V_Area[2]);
				double yy_l = last_y - incline_length * sin(V_Area[2]);
				cv::line(img, cv::Point(last_x, last_y), cv::Point(int(xx_l), int(yy_l)), cv::Scalar(130, 255, 0));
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
				yle_right.get_cur_R_Beta(R, beta, 0);
				frame.copyTo(tmp);
				//cv::ellipse(tmp, cv::Point(int(cx), int(dimensions[4] - R)), cv::Size(int(R), int(R)), 0, 90, 270, cv::Scalar(0, 255, 0));
				cv::circle(tmp, cv::Point(int(cx), int(dimensions[4] + R)), int(R), cv::Scalar(0, 255, 0));
				imwrite("16.png", tmp);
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
				contours.push_back(contour);
				double xx_l = last_x + incline_length * cos(PI_Value - V_Area[2]);
				double yy_l = last_y - incline_length * sin(PI_Value - V_Area[2]);
				cv::line(img, cv::Point(last_x, last_y), cv::Point(int(xx_l), int(yy_l)), cv::Scalar(130, 255, 0));
			}
			cv::drawContours(img, contours, -1, cv::Scalar(255, 0, 0));
			left_success = left_success && left_curve_success;
			right_success = right_success && right_curve_success;
			if (!left_success && !right_success) m_result = 5;
			else if (!left_success) m_result = -1;
			else if (!right_success) m_result = -2;
		}
		else cv::line(img, pt_l, pt_r, cv::Scalar(0, 0, 255));
		if (xx_l_r) delete[] xx_l_r;
		//
		cv::imwrite("output1.png", img);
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
	imwrite("11grayImage.png", gray);
	imwrite("12edgeImage.png", edges);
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
			if (dx_c == dx_p) 
				xx[i - 1] = -1;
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
		if (xx_s[i] < 0) 
			continue;
		xx[new_num] = xx_s[i];
		yy[new_num] = yy_s[i];
		*(edges.ptr<uchar>(yy[new_num], xx[new_num])) = 128;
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
	imwrite("13.png", edges);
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
	if (beta == 0.0) outputs[2] = -1.0;
	else outputs[2] = outputs[0] * outputs[0] * density_diff * 9.8 / beta;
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
	
	////////////////////
	int nLen = (int)contours[max_ind].size();
	int x0 = pt_l.x, y0 = pt_l.y;
	int dx0 = pt_r.x - x0;
	int dy0 = pt_r.y - y0;
	int x00 ;
	std::vector<cv::Point>  contours_left, contours_right, contourMaxInd;
	x00 = (pt_l.x + pt_r.x) / 2;
	for (int i = 0; i < nLen; i++) {
		cv::Point pt = contours[max_ind][i];
		if (pt.x <= x00)
			contours_left.push_back(cv::Point(pt.x, pt.y));
		else
			contours_right.push_back(cv::Point(pt.x, pt.y));
	}
	for (int i = 0; i < contours_left.size(); i++) {
		cv::Point pt = contours_left[i];
		if (abs(pt_l.y - pt.y) > 5)
			continue;
		else
			if (abs(pt_l.x - pt.x) > 20)
				contours_left.erase(contours_left.begin() + i);
	}
	for (int i = contours_right.size() - 1; i >= 0; i--) {
		cv::Point pt = contours_right[i];
		if (abs(pt_r.y - pt.y) <= 5 && abs(pt_r.x - pt.x) > 20) {
			contours_right.erase(contours_right.begin() + i);
		}
	}
	contourMaxInd.clear();

	// Insert all points from contours_left
	contourMaxInd.insert(contourMaxInd.end(), contours_left.begin(), contours_left.end());

	// Insert all points from contours_right
	contourMaxInd.insert(contourMaxInd.end(), contours_right.begin(), contours_right.end());

	//cv::Rect rt = cv::boundingRect(contours[max_ind]);
	cv::Rect rt = cv::boundingRect(contourMaxInd);
	//////////////////////////
	//The rectangle's top edge must be strictly below the baseline for the function to continue.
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
	nLen = (int)contourMaxInd.size();
	int y_o = rt.y;
	int x_o1 = -1, x_o2 = -1;
	for (int i = 0; i < nLen; i++) {
		cv::Point pt = contourMaxInd[i];
		if (pt.y > y_o) continue;
		if (x_o1 < 0) x_o1 = x_o2 = pt.x;
		else if (pt.x > x_o2) x_o2 = pt.x;
		else if (pt.x < x_o1) x_o1 = pt.x;
	}
	int x_o = (x_o1 + x_o2) / 2;
	// 扫描轮廓
	dimensions[0] = dimensions[1] = x_o;
  	for (int i = 0; i < nLen; i++) {
		cv::Point pt = contourMaxInd[i];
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
		if (upper_lower_line(y0, dx0, dy0, xx_l[i] - x0, y_o + i) <= 0) 
			xx_l[i] = -1;
	}
	clean_data(xx_l, yy_l, y_size, dimensions[0], y_o, edges);
	for (int i = 0; i < y_size; i++) {
		if (upper_lower_line(y0, dx0, dy0, xx_r[i] - x0, y_o + i) <= 0) xx_r[i] = -1;
	}
	clean_data(xx_r, yy_r, y_size, dimensions[1], y_o, edges);
	imwrite("13_edges.png", edges);
	// 保存参数
	dimensions[2] = x_o1;
	dimensions[3] = x_o2;
	dimensions[4] = y_o;
	dimensions[5] = y_size;
	return xx_l_r;
}

///////////////////////////////////////////////////////////////