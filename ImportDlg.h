#pragma once
#include "DatabaseManager.h"
#include <vector>
#include "resource.h"

class CImportDlg : public CDialogEx
{
    DECLARE_DYNAMIC(CImportDlg)

public:
    CImportDlg(DatabaseManager* db, CWnd* pParent = nullptr);
    virtual ~CImportDlg();

    enum { IDD = IDD_DIALOG_IMPORT};

protected:
    virtual void DoDataExchange(CDataExchange* pDX);
    virtual BOOL OnInitDialog();

    DECLARE_MESSAGE_MAP()

private:
    DatabaseManager* m_db;

    afx_msg void OnBnClickedBrowse();
    afx_msg void OnBnClickedImport();

    int CalculateDurationMs(const CString& filePath);
    void AddFileToList(const CString& fullPath, int durationMs);
    CString ExtractCategoryFromPath(const CString& path);
    CString ExtractFileName(const CString& path);
};