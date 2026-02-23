// MyAutoFillerDlg.h : header file
#pragma once

#include "StateMachine.h"
#include "AudioEngine.h"
#include "AppMode.h"

#include "DatabaseManager.h"
#include "FileViewDlg.h"

// CMyAutoFillerDlg dialog
class CMyAutoFillerDlg : public CDialogEx
{
// Construction
public:
	CMyAutoFillerDlg(CWnd* pParent = nullptr);	// standard constructor

// Dialog Data
#ifdef AFX_DESIGN_TIME
	enum { IDD = IDD_MYAUTOFILLER_DIALOG };
#endif

	protected:
	virtual void DoDataExchange(CDataExchange* pDX);	// DDX/DDV support


// Implementation
protected:
	HICON m_hIcon;

	// Generated message map functions
	virtual BOOL OnInitDialog();
	afx_msg void OnSysCommand(UINT nID, LPARAM lParam);
	afx_msg void OnPaint();
	afx_msg HCURSOR OnQueryDragIcon();
	afx_msg void OnDestroy();

	DECLARE_MESSAGE_MAP()
	
	afx_msg void OnTimer(UINT_PTR nIDEvent);


private:
	StateMachine m_stateMachine;
	AudioEngine m_audioEngine;
	AppMode m_currentMode;
	
public:
	afx_msg void OnBnClickedButtonMode();
	afx_msg void OnBnClickedButtonImport();
	DatabaseManager m_db;
	afx_msg void OnBnClickedButtonFileView();
};
