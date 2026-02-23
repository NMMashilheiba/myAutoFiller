#include "pch.h"
#include "FileViewDlg.h"
#include "afxdialogex.h"

IMPLEMENT_DYNAMIC(CFileViewDlg, CDialogEx)

CFileViewDlg::CFileViewDlg(DatabaseManager* db, CWnd* pParent)
    : CDialogEx(IDD_DIALOG_FILEVIEW, pParent),
    m_db(db)
{
}

CFileViewDlg::~CFileViewDlg()
{
}

void CFileViewDlg::DoDataExchange(CDataExchange* pDX)
{
    CDialogEx::DoDataExchange(pDX);
}

BOOL CFileViewDlg::OnInitDialog()
{
    CDialogEx::OnInitDialog();

    CListCtrl* pList =
        (CListCtrl*)GetDlgItem(IDC_LIST_MEDIA);

    pList->InsertColumn(0, _T("File Name"), LVCFMT_LEFT, 250);
    pList->InsertColumn(1, _T("Category"), LVCFMT_LEFT, 120);
    pList->InsertColumn(2, _T("Duration"), LVCFMT_LEFT, 100);
    pList->InsertColumn(3, _T("Last Played"), LVCFMT_LEFT, 150);
    pList->InsertColumn(4, _T("Copyrighted"), LVCFMT_LEFT, 100);

    pList->SetExtendedStyle(
        LVS_EX_FULLROWSELECT |
        LVS_EX_GRIDLINES);

    LoadMedia();

    return TRUE;
}

void CFileViewDlg::LoadMedia()
{
    if (!m_db)
        return;

    CListCtrl* pList =
        (CListCtrl*)GetDlgItem(IDC_LIST_MEDIA);

    pList->DeleteAllItems();

    auto mediaList = m_db->getAllMedia();

    for (size_t i = 0; i < mediaList.size(); ++i)
    {
        const auto& item = mediaList[i];

        CString fileName(item.fileName.c_str());
        CString category(item.category.c_str());
        CString lastPlayed(item.lastPlayed.c_str());

        // Convert duration ms to mm:ss
        int totalSeconds = item.durationMs / 1000;
        int minutes = totalSeconds / 60;
        int seconds = totalSeconds % 60;

        CString durationStr;
        durationStr.Format(_T("%02d:%02d"), minutes, seconds);

        CString copyStr =
            item.isCopyrighted ? _T("Yes") : _T("No");

        int row = pList->InsertItem(
            pList->GetItemCount(),
            fileName);

        // store database ID in row
        pList->SetItemData(row, item.id);

        pList->SetItemText(row, 1, category);
        pList->SetItemText(row, 2, durationStr);
        pList->SetItemText(row, 3, lastPlayed);
        pList->SetItemText(row, 4, copyStr);
    }
}


BEGIN_MESSAGE_MAP(CFileViewDlg, CDialogEx)
    ON_BN_CLICKED(IDC_BUTTON_TOGGLE_CR, &CFileViewDlg::OnBnClickedButtonToggleCr)
END_MESSAGE_MAP()

void CFileViewDlg::OnBnClickedButtonToggleCr()
{
    CListCtrl* pList =
        (CListCtrl*)GetDlgItem(IDC_LIST_MEDIA);

    int selected = -1;
    bool anySelected = false;

    // Loop through ALL selected items
    while ((selected = pList->GetNextItem(selected, LVNI_SELECTED)) != -1)
    {
        anySelected = true;

        int id = (int)pList->GetItemData(selected);

        m_db->toggleCopyright(id);
    }

    if (!anySelected)
    {
        AfxMessageBox(_T("Please select at least one file."));
        return;
    }

    // Refresh list after toggling all
    LoadMedia();
}
