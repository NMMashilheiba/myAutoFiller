// MyAutoFillerDlg.cpp : implementation file

#include "pch.h"
#include "framework.h"
#include "MyAutoFiller.h"
#include "MyAutoFillerDlg.h"
#include "afxdialogex.h"

#include "StateMachine.h"
#include "SilenceDetector.h"
#include "AudioEngine.h"
#include "AppMode.h"
#include "ImportDlg.h"

#ifdef _DEBUG
#define new DEBUG_NEW
#endif
#include "DatabaseManager.h"


DatabaseManager m_db;

// CAboutDlg dialog used for App About
class CAboutDlg : public CDialogEx
{
public:
	CAboutDlg();

// Dialog Data
#ifdef AFX_DESIGN_TIME
	enum { IDD = IDD_ABOUTBOX };
#endif

	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support

// Implementation
protected:
	DECLARE_MESSAGE_MAP()
};

CAboutDlg::CAboutDlg() : CDialogEx(IDD_ABOUTBOX)
{
}

void CAboutDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialogEx::DoDataExchange(pDX);
}

BEGIN_MESSAGE_MAP(CAboutDlg, CDialogEx)
END_MESSAGE_MAP()


// CMyAutoFillerDlg dialog



CMyAutoFillerDlg::CMyAutoFillerDlg(CWnd* pParent /*=nullptr*/)
	: CDialogEx(IDD_MYAUTOFILLER_DIALOG, pParent), m_currentMode(AppMode::Auto)
{
	m_hIcon = AfxGetApp()->LoadIcon(IDR_MAINFRAME);
	
}

void CMyAutoFillerDlg::DoDataExchange(CDataExchange* pDX)
{
	CDialogEx::DoDataExchange(pDX);
}

BEGIN_MESSAGE_MAP(CMyAutoFillerDlg, CDialogEx)
	ON_WM_SYSCOMMAND()
	ON_WM_PAINT()
	ON_WM_QUERYDRAGICON()

	ON_WM_TIMER()
	ON_WM_DESTROY()

	ON_BN_CLICKED(IDC_BUTTON_MODE, &CMyAutoFillerDlg::OnBnClickedButtonMode)
	ON_BN_CLICKED(IDC_BUTTON_IMPORT, &CMyAutoFillerDlg::OnBnClickedButtonImport)
	ON_BN_CLICKED(IDC_BUTTON_FILE_VIEW, &CMyAutoFillerDlg::OnBnClickedButtonFileView)
END_MESSAGE_MAP()


// CMyAutoFillerDlg message handlers

BOOL CMyAutoFillerDlg::OnInitDialog()
{
	CDialogEx::OnInitDialog();

	// Add "About..." menu item to system menu.

	// IDM_ABOUTBOX must be in the system command range.
	ASSERT((IDM_ABOUTBOX & 0xFFF0) == IDM_ABOUTBOX);
	ASSERT(IDM_ABOUTBOX < 0xF000);

	CMenu* pSysMenu = GetSystemMenu(FALSE);
	if (pSysMenu != nullptr)
	{
		BOOL bNameValid;
		CString strAboutMenu;
		bNameValid = strAboutMenu.LoadString(IDS_ABOUTBOX);
		ASSERT(bNameValid);
		if (!strAboutMenu.IsEmpty())
		{
			pSysMenu->AppendMenu(MF_SEPARATOR);
			pSysMenu->AppendMenu(MF_STRING, IDM_ABOUTBOX, strAboutMenu);
		}
	}

	// Set the icon for this dialog.  The framework does this automatically
	//  when the application's main window is not a dialog
	SetIcon(m_hIcon, TRUE);			// Set big icon
	SetIcon(m_hIcon, FALSE);		// Set small icon

	// TODO: Add extra initialization here
	// Initialize with device name substrings
		if (!m_audioEngine.initialize("Microphone Array", 
								  "CABLE In 16ch"))
	{
		AfxMessageBox(L"Audio Engine initialization failed!");
		return FALSE;
	}

	// Load filler file
	m_audioEngine.loadAudioFile("C:\\Music\\test.wav");

	m_audioEngine.start();

	// Default to Studio
	m_audioEngine.setPlaybackSource(PlaybackSource::STUDIO);

	m_stateMachine.setStateChangeCallback(
		[this](AutoFillerState state)
		{
			if (state == AutoFillerState::PLAYING_FILLER)
			{
				OutputDebugString(L"[State] PLAYING_FILLER\n");
				GetDlgItem(IDC_STATIC_STATUS)->SetWindowText(L"FILLER PLAYING");

				m_audioEngine.setPlaybackSource(PlaybackSource::FILLER);
			}

			if (state == AutoFillerState::STUDIO_ACTIVE)
			{
				OutputDebugString(L"[State] STUDIO_ACTIVE\n");
				GetDlgItem(IDC_STATIC_STATUS)->SetWindowText(L"STUDIO ACTIVE");

				m_audioEngine.setPlaybackSource(PlaybackSource::STUDIO);
			}
		}
	);

	// DB initialization
	m_db.open("media.db");
	m_db.createTables();

	// Start control timer (100ms tick)
	SetTimer(1, 100, NULL);		// 


	return TRUE;  // return TRUE  unless you set the focus to a control
}

void CMyAutoFillerDlg::OnSysCommand(UINT nID, LPARAM lParam)
{
	if ((nID & 0xFFF0) == IDM_ABOUTBOX)
	{
		CAboutDlg dlgAbout;
		dlgAbout.DoModal();
	}
	else
	{
		CDialogEx::OnSysCommand(nID, lParam);
	}
}

// If you add a minimize button to your dialog, you will need the code below
//  to draw the icon.  For MFC applications using the document/view model,
//  this is automatically done for you by the framework.

void CMyAutoFillerDlg::OnPaint()
{
	if (IsIconic())
	{
		CPaintDC dc(this); // device context for painting

		SendMessage(WM_ICONERASEBKGND, reinterpret_cast<WPARAM>(dc.GetSafeHdc()), 0);

		// Center icon in client rectangle
		int cxIcon = GetSystemMetrics(SM_CXICON);
		int cyIcon = GetSystemMetrics(SM_CYICON);
		CRect rect;
		GetClientRect(&rect);
		int x = (rect.Width() - cxIcon + 1) / 2;
		int y = (rect.Height() - cyIcon + 1) / 2;

		// Draw the icon
		dc.DrawIcon(x, y, m_hIcon);
	}
	else
	{
		CDialogEx::OnPaint();
	}
}

// The system calls this function to obtain the cursor to display while the user drags
//  the minimized window.
HCURSOR CMyAutoFillerDlg::OnQueryDragIcon()
{
	return static_cast<HCURSOR>(m_hIcon);
}

// me
void CMyAutoFillerDlg::OnTimer(UINT_PTR nIDEvent)
{
	if (nIDEvent == 1)
	{
		bool isSilent = m_audioEngine.isStudioSilent();
		// Apply mode override
		switch (m_currentMode)
		{
		case AppMode::FillerOnly:
			m_stateMachine.setOverrideMode(OverrideMode::FORCE_FILLER);
			break;

		case AppMode::StudioOnly:
			m_stateMachine.setOverrideMode(OverrideMode::FORCE_STUDIO);
			break;

		case AppMode::Auto:
			m_stateMachine.setOverrideMode(OverrideMode::NONE);
			break;
		}

		// Single update call
		m_stateMachine.update(isSilent, 0.1);

		float rms = m_audioEngine.getCurrentRMS();

		// Convert RMS (0.0 – 1.0) to 0 – 100 scale
		int meterValue = static_cast<int>(rms * 100.0f);

		// Clamp
		if (meterValue > 100) meterValue = 100;
		if (meterValue < 0) meterValue = 0;

		CProgressCtrl* pMeter = (CProgressCtrl*)GetDlgItem(IDC_PROGRESS_RMS);
		if (pMeter)
		{
			pMeter->SetRange(0, 100);
			pMeter->SetPos(meterValue);
		}
	}

	CDialogEx::OnTimer(nIDEvent);
}


void CMyAutoFillerDlg::OnDestroy()
{
	CDialogEx::OnDestroy();

	m_audioEngine.stop();
	m_audioEngine.shutdown();
}

void CMyAutoFillerDlg::OnBnClickedButtonMode()
{
	switch (m_currentMode)
	{
	case AppMode::FillerOnly:
		m_currentMode = AppMode::StudioOnly;
		break;

	case AppMode::StudioOnly:
		m_currentMode = AppMode::Auto;
		break;

	case AppMode::Auto:
		m_currentMode = AppMode::FillerOnly;
		break;
	}

	// Update button text
	CString text;

	switch (m_currentMode)
	{
	case AppMode::FillerOnly:
		text = L"Mode: Filler Only";
		break;

	case AppMode::StudioOnly:
		text = L"Mode: Studio Only";
		break;

	case AppMode::Auto:
		text = L"Mode: Auto";
		break;
	}

	GetDlgItem(IDC_BUTTON_MODE)->SetWindowText(text);
}

void CMyAutoFillerDlg::OnBnClickedButtonImport()
{
	CImportDlg dlg(&m_db, this);

	if (dlg.DoModal() == IDOK)
	{
		AfxMessageBox(_T("Import completed successfully."));
	}
}


void CMyAutoFillerDlg::OnBnClickedButtonFileView()
{
	// TODO: Add your control notification handler code here
	CFileViewDlg dlg(&m_db, this);
	dlg.DoModal();
}
