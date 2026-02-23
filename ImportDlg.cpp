#include "pch.h"
#include "ImportDlg.h"
#include "afxdialogex.h"
#include <vector>
#include <atlconv.h>


#include <string>
#include <Windows.h>

IMPLEMENT_DYNAMIC(CImportDlg, CDialogEx)

std::string CStringToUtf8(const CString& str)
{
    int size = WideCharToMultiByte(
        CP_UTF8, 0,
        str, -1,
        nullptr, 0,
        nullptr, nullptr);

    std::string result(size - 1, 0);

    WideCharToMultiByte(
        CP_UTF8, 0,
        str, -1,
        &result[0], size,
        nullptr, nullptr);

    return result;
}

CImportDlg::CImportDlg(DatabaseManager* db, CWnd* pParent)
    : CDialogEx(IDD_DIALOG_IMPORT, pParent),
    m_db(db)
{
}

CImportDlg::~CImportDlg()
{
}


BOOL CImportDlg::OnInitDialog()
{
    CDialogEx::OnInitDialog();

    CListCtrl* pList =
        (CListCtrl*)GetDlgItem(IDC_LIST_FILES);

    pList->InsertColumn(0, _T("Full Path"), LVCFMT_LEFT, 400);
    pList->InsertColumn(1, _T("Category"), LVCFMT_LEFT, 150);
    pList->InsertColumn(2, _T("Duration (ms)"), LVCFMT_LEFT, 120);

    pList->SetExtendedStyle(
        LVS_EX_FULLROWSELECT | LVS_EX_GRIDLINES);

    return TRUE;
}

void CImportDlg::DoDataExchange(CDataExchange* pDX)
{
    CDialogEx::DoDataExchange(pDX);
}

void CImportDlg::OnBnClickedBrowse()
{
    CFileDialog dlg(
        TRUE,
        nullptr,
        nullptr,
        OFN_ALLOWMULTISELECT | OFN_EXPLORER | OFN_FILEMUSTEXIST,
        _T("Wave Files (*.wav)|*.wav||")
    );

    const int bufferSize = 65536;
    std::vector<TCHAR> buffer(bufferSize);

    dlg.GetOFN().lpstrFile = buffer.data();
    dlg.GetOFN().nMaxFile = bufferSize;

    if (dlg.DoModal() != IDOK)
        return;

    POSITION pos = dlg.GetStartPosition();

    while (pos)
    {
        CString path = dlg.GetNextPathName(pos);
        int duration = CalculateDurationMs(path);
        AddFileToList(path, duration);
    }
}

CString CImportDlg::ExtractCategoryFromPath(const CString& path)
{
    int lastSlash = path.ReverseFind('\\');
    if (lastSlash == -1)
        return _T("Unknown");

    CString folderPart = path.Left(lastSlash);

    int secondSlash = folderPart.ReverseFind('\\');
    if (secondSlash == -1)
        return _T("Unknown");

    return folderPart.Mid(secondSlash + 1);
}


CString CImportDlg::ExtractFileName(const CString& path)
{
    int lastSlash = path.ReverseFind('\\');
    if (lastSlash == -1)
        return path;

    return path.Mid(lastSlash + 1);
}

void CImportDlg::AddFileToList(const CString& fullPath, int durationMs)
{
    CString fileName = ExtractFileName(fullPath);  // NEW
    CString category = ExtractCategoryFromPath(fullPath);

    CListCtrl* pList =
        (CListCtrl*)GetDlgItem(IDC_LIST_FILES);

    int row = pList->InsertItem(
        pList->GetItemCount(),
        fileName);   // CHANGED (was fullPath)

    pList->SetItemText(row, 1, category);

    CString durationStr;
    durationStr.Format(_T("%d"), durationMs);
    pList->SetItemText(row, 2, durationStr);
}

// TODO
int CImportDlg::CalculateDurationMs(const CString& filePath)
{
    CFile file;

    if (!file.Open(filePath, CFile::modeRead | CFile::typeBinary))
        return 0;

    char chunkId[4];
    DWORD chunkSize;

    // ---- Read RIFF header ----
    file.Read(chunkId, 4); // "RIFF"
    if (memcmp(chunkId, "RIFF", 4) != 0)
    {
        file.Close();
        return 0;
    }

    file.Read(&chunkSize, 4); // overall size

    file.Read(chunkId, 4); // "WAVE"
    if (memcmp(chunkId, "WAVE", 4) != 0)
    {
        file.Close();
        return 0;
    }

    DWORD byteRate = 0;
    DWORD dataSize = 0;

    // ---- Read chunks dynamically ----
    while (file.GetPosition() < file.GetLength())
    {
        if (file.Read(chunkId, 4) != 4)
            break;

        if (file.Read(&chunkSize, 4) != 4)
            break;

        if (memcmp(chunkId, "fmt ", 4) == 0)
        {
            WORD audioFormat;
            WORD numChannels;
            DWORD sampleRate;
            WORD blockAlign;
            WORD bitsPerSample;

            file.Read(&audioFormat, sizeof(WORD));
            file.Read(&numChannels, sizeof(WORD));
            file.Read(&sampleRate, sizeof(DWORD));
            file.Read(&byteRate, sizeof(DWORD));
            file.Read(&blockAlign, sizeof(WORD));
            file.Read(&bitsPerSample, sizeof(WORD));

            file.Seek(chunkSize - 16, CFile::current);
        }
        else if (memcmp(chunkId, "data", 4) == 0)
        {
            dataSize = chunkSize;
            break;
        }
        else
        {
            file.Seek(chunkSize, CFile::current);
        }
    }

    file.Close();

    if (byteRate == 0 || dataSize == 0)
        return 0;

    double durationSeconds = (double)dataSize / byteRate;
    return static_cast<int>(durationSeconds * 1000.0);
}

void CImportDlg::OnBnClickedImport()
{
    if (!m_db)
        return;

    CListCtrl* pList =
        (CListCtrl*)GetDlgItem(IDC_LIST_FILES);

    int count = pList->GetItemCount();

    for (int i = 0; i < count; ++i)
    {
        CString path = pList->GetItemText(i, 0);
        CString category = pList->GetItemText(i, 1);
        CString durationStr = pList->GetItemText(i, 2);

        int durationMs = _ttoi(durationStr);

        std::string pathStr = CStringToUtf8(path);
        std::string categoryStr = CStringToUtf8(category);

        m_db->insertMedia(
            pathStr,
            categoryStr,
            durationMs,
            true);   // ALWAYS copyrighted
    }

    EndDialog(IDOK);
}


BEGIN_MESSAGE_MAP(CImportDlg, CDialogEx)
    ON_BN_CLICKED(IDC_BUTTON_BROWSE, &CImportDlg::OnBnClickedBrowse)
    ON_BN_CLICKED(IDC_BUTTON_IMPORT, &CImportDlg::OnBnClickedImport)
END_MESSAGE_MAP()