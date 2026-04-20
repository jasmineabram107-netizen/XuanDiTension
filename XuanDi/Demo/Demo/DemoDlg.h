
// DemoDlg.h: 头文件
//

#pragma once
#include <vector>


// CDemoDlg 对话框
class CDemoDlg : public CDialogEx
{
// 构造
public:
	CDemoDlg(CWnd* pParent = nullptr);	// 标准构造函数
	~CDemoDlg();

private:
	void DoRecog();
	void loadImage();
	// filter
	void showCurrentImage();
	void NextImage();
	void PrevImage();
	void writeResult();
	void getTxtFile(CString &imageName, CString &txtName);

public:
	CMenu m_menu;

private:
	// 输入
	double pixel_mm;
	int loops;
	double density1, density2;
	//
	int base_left_x, base_left_y;
	int base_right_x, base_right_y;
	int m_result_code;
	int m_side; // 单边，双边
	int m_type; // 悬滴，座滴
	int m_base_mode;
	//
	CListBox m_image_names;
	CString dstFolder, txt_folder;
	CString imageName;
	CString preTitle;
	CDC *pImgDC;
	CImage img;
	//
	std::vector<CString> images_all;
	int images_num;
	int cur_image_index;
	int max_load_images_num;
	// size
	CRect orgRect;
	bool imageLoaded;
	int drawWidth, drawHeight;

// 对话框数据
#ifdef AFX_DESIGN_TIME
	enum { IDD = IDD_DEMO_DIALOG };
#endif

	protected:
	virtual void DoDataExchange(CDataExchange* pDX);	// DDX/DDV 支持


// 实现
protected:
	HICON m_hIcon;

	// 生成的消息映射函数
	virtual BOOL OnInitDialog();
	afx_msg void OnPaint();
	afx_msg HCURSOR OnQueryDragIcon();
	DECLARE_MESSAGE_MAP()
public:
	afx_msg void OnMenuOpenFolder();
	virtual BOOL PreTranslateMessage(MSG* pMsg);
	afx_msg void OnBnClickedRadioResultSuccess();
	afx_msg void OnBnClickedRadioResultFailed();
	afx_msg void OnBnClickedRadioSingleSide();
	afx_msg void OnBnClickedRadioDoubleSide();
	afx_msg void OnBnClickedRadioXuandi();
	afx_msg void OnBnClickedRadioZuodi();
	afx_msg void OnBnClickedRadioManualBaseLine();
	afx_msg void OnBnClickedRadioAutoBaseLine();
};
