#pragma once
#include "DatabaseManager.h"
#include "resource.h"

class CFileViewDlg : public CDialogEx
{
    DECLARE_DYNAMIC(CFileViewDlg)

public:
    CFileViewDlg(DatabaseManager* db, CWnd* pParent = nullptr);
    virtual ~CFileViewDlg();

#ifdef AFX_DESIGN_TIME
    enum { IDD = IDD_DIALOG_FILEVIEW };
#endif

protected:
    virtual void DoDataExchange(CDataExchange* pDX);
    virtual BOOL OnInitDialog();

    DECLARE_MESSAGE_MAP()

private:
    DatabaseManager* m_db;

    void LoadMedia();

public:
    afx_msg void OnBnClickedButtonToggleCr();
};