#include <windows.h>
#include <commctrl.h>
#include <commdlg.h>
#include <string>
#include <vector>
#include <map>
#include <sstream>
#include <fstream>
#include <algorithm>

#pragma comment(lib, "comctl32.lib")
#pragma comment(lib, "comdlg32.lib")

// Window IDs
#define ID_EDIT_CODE 1001
#define ID_BUTTON_RUN 1002
#define ID_BUTTON_OPEN 1003
#define ID_BUTTON_SAVE 1004
#define ID_BUTTON_CLEAR 1005
#define ID_LIST_OUTPUT 1006
#define ID_MENU_FILE 2001
#define ID_MENU_OPEN 2002
#define ID_MENU_SAVE 2003
#define ID_MENU_EXIT 2004
#define ID_MENU_RUN 2005
#define ID_MENU_ABOUT 2006

// Global variables
HINSTANCE hInst;
HWND hMainWnd, hEditCode, hListOutput;
std::map<std::string, HWND> chipWindows;
int windowCounter = 0;

// ChipScript Window structure
struct ChipWindow {
    HWND hwnd;
    std::string title;
    std::string wintype;
    HWND textControl;
};

std::map<std::string, ChipWindow> activeWindows;

// Function prototypes
LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
LRESULT CALLBACK ChipWindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam);
void CreateMainWindow();
void CreateControls(HWND hwnd);
void RunChipScript();
void OpenFile();
void SaveFile();
void ClearCode();
void AddToOutput(const std::string& message, bool isError = false);
void ParseChipScript(const std::string& code);
void ExecuteCommand(const std::string& command);
std::string ExtractStringParam(const std::string& line, const std::string& paramName);
std::string ExtractFirstStringParam(const std::string& line);
void CreateChipWindow(const std::string& title, const std::string& wintype);
void PrintToChipWindow(const std::string& text, const std::string& wintype);
void CloseChipWindow(const std::string& wintype);
std::string Trim(const std::string& str);

// Entry point
int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    hInst = hInstance;
    
    // Initialize common controls
    INITCOMMONCONTROLSEX icex;
    icex.dwSize = sizeof(INITCOMMONCONTROLSEX);
    icex.dwICC = ICC_LISTVIEW_CLASSES | ICC_TREEVIEW_CLASSES;
    InitCommonControlsEx(&icex);
    
    // Register window class
    WNDCLASSEX wc = {0};
    wc.cbSize = sizeof(WNDCLASSEX);
    wc.lpfnWndProc = WindowProc;
    wc.hInstance = hInstance;
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.lpszClassName = L"ChipScriptMain";
    wc.lpszMenuName = NULL;
    wc.hIcon = LoadIcon(NULL, IDI_APPLICATION);
    wc.hIconSm = LoadIcon(NULL, IDI_APPLICATION);
    
    RegisterClassEx(&wc);
    
    // Register ChipScript window class
    WNDCLASSEX chipWc = {0};
    chipWc.cbSize = sizeof(WNDCLASSEX);
    chipWc.lpfnWndProc = ChipWindowProc;
    chipWc.hInstance = hInstance;
    chipWc.hCursor = LoadCursor(NULL, IDC_ARROW);
    chipWc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    chipWc.lpszClassName = L"ChipScriptWindow";
    chipWc.hIcon = LoadIcon(NULL, IDI_INFORMATION);
    chipWc.hIconSm = LoadIcon(NULL, IDI_INFORMATION);
    
    RegisterClassEx(&chipWc);
    
    CreateMainWindow();
    
    MSG msg;
    while (GetMessage(&msg, NULL, 0, 0)) {
        TranslateMessage(&msg);
        DispatchMessage(&msg);
    }
    
    return msg.wParam;
}

void CreateMainWindow() {
    hMainWnd = CreateWindowEx(
        0,
        L"ChipScriptMain",
        L"ChipScript Interpreter - Windows 32-bit",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 800, 600,
        NULL, NULL, hInst, NULL
    );
    
    if (hMainWnd) {
        // Create menu
        HMENU hMenu = CreateMenu();
        HMENU hFileMenu = CreatePopupMenu();
        
        AppendMenu(hFileMenu, MF_STRING, ID_MENU_OPEN, L"&Open .chs File\tCtrl+O");
        AppendMenu(hFileMenu, MF_STRING, ID_MENU_SAVE, L"&Save As...\tCtrl+S");
        AppendMenu(hFileMenu, MF_SEPARATOR, 0, NULL);
        AppendMenu(hFileMenu, MF_STRING, ID_MENU_EXIT, L"E&xit");
        
        AppendMenu(hMenu, MF_POPUP, (UINT_PTR)hFileMenu, L"&File");
        AppendMenu(hMenu, MF_STRING, ID_MENU_RUN, L"&Run\tF5");
        AppendMenu(hMenu, MF_STRING, ID_MENU_ABOUT, L"&About");
        
        SetMenu(hMainWnd, hMenu);
        CreateControls(hMainWnd);
        ShowWindow(hMainWnd, SW_SHOW);
        UpdateWindow(hMainWnd);
    }
}

void CreateControls(HWND hwnd) {
    // Code editor
    CreateWindow(L"STATIC", L"ChipScript Code (.chs):",
        WS_VISIBLE | WS_CHILD,
        10, 10, 200, 20,
        hwnd, NULL, hInst, NULL);
    
    hEditCode = CreateWindow(L"EDIT", L"// Welcome to ChipScript!\r\n// Example program:\r\n\r\nopen.window(title_id: \"Hello World\", wintype: \"1\");\r\nwindow.print(\"Welcome to ChipScript!\", wintype: \"1\");\r\nwindow.print(\"This is running on Windows!\", wintype: \"1\");\r\nclose.window(wintype: \"1\");",
        WS_VISIBLE | WS_CHILD | WS_BORDER | WS_VSCROLL | WS_HSCROLL | ES_MULTILINE | ES_AUTOVSCROLL | ES_AUTOHSCROLL,
        10, 35, 380, 300,
        hwnd, (HMENU)ID_EDIT_CODE, hInst, NULL);
    
    // Buttons
    CreateWindow(L"BUTTON", L"Run Code (F5)",
        WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
        10, 345, 90, 30,
        hwnd, (HMENU)ID_BUTTON_RUN, hInst, NULL);
    
    CreateWindow(L"BUTTON", L"Open .chs",
        WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
        110, 345, 90, 30,
        hwnd, (HMENU)ID_BUTTON_OPEN, hInst, NULL);
    
    CreateWindow(L"BUTTON", L"Save As",
        WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
        210, 345, 90, 30,
        hwnd, (HMENU)ID_BUTTON_SAVE, hInst, NULL);
    
    CreateWindow(L"BUTTON", L"Clear",
        WS_VISIBLE | WS_CHILD | BS_PUSHBUTTON,
        310, 345, 80, 30,
        hwnd, (HMENU)ID_BUTTON_CLEAR, hInst, NULL);
    
    // Output area
    CreateWindow(L"STATIC", L"Output / Console:",
        WS_VISIBLE | WS_CHILD,
        400, 10, 200, 20,
        hwnd, NULL, hInst, NULL);
    
    hListOutput = CreateWindow(L"LISTBOX", L"",
        WS_VISIBLE | WS_CHILD | WS_BORDER | WS_VSCROLL | LBS_NOINTEGRALHEIGHT,
        400, 35, 380, 340,
        hwnd, (HMENU)ID_LIST_OUTPUT, hInst, NULL);
    
    // Set font for code editor
    HFONT hFont = CreateFont(14, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        DEFAULT_QUALITY, FIXED_PITCH | FF_MODERN, L"Courier New");
    SendMessage(hEditCode, WM_SETFONT, (WPARAM)hFont, TRUE);
    
    AddToOutput("ChipScript Interpreter Ready!");
    AddToOutput("Load a .chs file or write code and click 'Run Code'");
}

LRESULT CALLBACK WindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    switch (uMsg) {
        case WM_COMMAND:
            switch (LOWORD(wParam)) {
                case ID_BUTTON_RUN:
                case ID_MENU_RUN:
                    RunChipScript();
                    break;
                case ID_BUTTON_OPEN:
                case ID_MENU_OPEN:
                    OpenFile();
                    break;
                case ID_BUTTON_SAVE:
                case ID_MENU_SAVE:
                    SaveFile();
                    break;
                case ID_BUTTON_CLEAR:
                    ClearCode();
                    break;
                case ID_MENU_EXIT:
                    PostQuitMessage(0);
                    break;
                case ID_MENU_ABOUT:
                    MessageBox(hwnd, 
                        L"ChipScript Interpreter v1.0\nWindows 32-bit Edition\n\nSupports .chs files with commands:\n• open.window()\n• window.print()\n• close.window()", 
                        L"About ChipScript", MB_OK | MB_ICONINFORMATION);
                    break;
            }
            break;
            
        case WM_KEYDOWN:
            if (wParam == VK_F5) {
                RunChipScript();
            }
            break;
            
        case WM_DESTROY:
            // Close all ChipScript windows
            for (auto& pair : activeWindows) {
                DestroyWindow(pair.second.hwnd);
            }
            PostQuitMessage(0);
            break;
            
        default:
            return DefWindowProc(hwnd, uMsg, wParam, lParam);
    }
    return 0;
}

LRESULT CALLBACK ChipWindowProc(HWND hwnd, UINT uMsg, WPARAM wParam, LPARAM lParam) {
    switch (uMsg) {
        case WM_DESTROY:
            // Remove from active windows when closed manually
            for (auto it = activeWindows.begin(); it != activeWindows.end(); ++it) {
                if (it->second.hwnd == hwnd) {
                    AddToOutput("Window closed: " + it->second.title + " (type: " + it->second.wintype + ")");
                    activeWindows.erase(it);
                    break;
                }
            }
            break;
            
        default:
            return DefWindowProc(hwnd, uMsg, wParam, lParam);
    }
    return 0;
}

void RunChipScript() {
    AddToOutput("=== Running ChipScript ===");
    
    // Get code from editor
    int textLength = GetWindowTextLength(hEditCode);
    std::wstring wcode(textLength + 1, L'\0');
    GetWindowText(hEditCode, &wcode[0], textLength + 1);
    
    // Convert to std::string
    std::string code;
    for (wchar_t wc : wcode) {
        if (wc != L'\0') code += (char)wc;
    }
    
    if (code.empty()) {
        AddToOutput("No code to execute!", true);
        return;
    }
    
    ParseChipScript(code);
    AddToOutput("=== Execution Complete ===");
}

void ParseChipScript(const std::string& code) {
    std::istringstream iss(code);
    std::string line;
    int lineNum = 0;
    
    while (std::getline(iss, line)) {
        lineNum++;
        line = Trim(line);
        
        if (line.empty() || line.substr(0, 2) == "//" || line.substr(0, 2) == "/*") {
            continue; // Skip empty lines and comments
        }
        
        // Remove semicolon
        if (!line.empty() && line.back() == ';') {
            line.pop_back();
        }
        
        try {
            ExecuteCommand(line);
        } catch (const std::exception& e) {
            AddToOutput("Line " + std::to_string(lineNum) + " Error: " + e.what(), true);
        }
    }
}

void ExecuteCommand(const std::string& command) {
    std::string cmd = Trim(command);
    if (cmd.empty()) return;
    
    if (cmd.find("open.window(") == 0) {
        std::string title = ExtractStringParam(cmd, "title_id");
        std::string wintype = ExtractStringParam(cmd, "wintype");
        
        if (title.empty() || wintype.empty()) {
            AddToOutput("Error: open.window requires title_id and wintype parameters", true);
            return;
        }
        
        CreateChipWindow(title, wintype);
    }
    else if (cmd.find("window.print(") == 0) {
        std::string text = ExtractFirstStringParam(cmd);
        std::string wintype = ExtractStringParam(cmd, "wintype");
        
        if (wintype.empty()) {
            AddToOutput("Error: window.print requires wintype parameter", true);
            return;
        }
        
        PrintToChipWindow(text, wintype);
    }
    else if (cmd.find("close.window(") == 0) {
        std::string wintype = ExtractStringParam(cmd, "wintype");
        
        if (wintype.empty()) {
            AddToOutput("Error: close.window requires wintype parameter", true);
            return;
        }
        
        CloseChipWindow(wintype);
    }
    else {
        AddToOutput("Error: Unknown command: " + cmd, true);
    }
}

std::string ExtractStringParam(const std::string& line, const std::string& paramName) {
    size_t pos = line.find(paramName + ":");
    if (pos == std::string::npos) return "";
    
    pos += paramName.length() + 1;
    while (pos < line.length() && (line[pos] == ' ' || line[pos] == '\t')) pos++;
    
    if (pos >= line.length() || line[pos] != '"') return "";
    
    pos++; // Skip opening quote
    std::string result;
    while (pos < line.length() && line[pos] != '"') {
        result += line[pos];
        pos++;
    }
    
    return result;
}

std::string ExtractFirstStringParam(const std::string& line) {
    size_t start = line.find('(');
    if (start == std::string::npos) return "";
    
    start++;
    while (start < line.length() && (line[start] == ' ' || line[start] == '\t')) start++;
    
    if (start >= line.length() || line[start] != '"') return "";
    
    start++; // Skip opening quote
    std::string result;
    while (start < line.length() && line[start] != '"') {
        result += line[start];
        start++;
    }
    
    return result;
}

void CreateChipWindow(const std::string& title, const std::string& wintype) {
    if (activeWindows.find(wintype) != activeWindows.end()) {
        AddToOutput("Error: Window type '" + wintype + "' already exists", true);
        return;
    }
    
    std::wstring wtitle(title.begin(), title.end());
    
    HWND chipWnd = CreateWindowEx(
        0,
        L"ChipScriptWindow",
        wtitle.c_str(),
        WS_OVERLAPPEDWINDOW,
        100 + (windowCounter * 30), 100 + (windowCounter * 30), 400, 300,
        NULL, NULL, hInst, NULL
    );
    
    if (!chipWnd) {
        AddToOutput("Error: Failed to create window", true);
        return;
    }
    
    // Create text control for content
    HWND textCtrl = CreateWindow(L"EDIT", L"",
        WS_VISIBLE | WS_CHILD | WS_BORDER | WS_VSCROLL | ES_MULTILINE | ES_AUTOVSCROLL | ES_READONLY,
        10, 10, 360, 220,
        chipWnd, NULL, hInst, NULL);
    
    // Set font
    HFONT hFont = CreateFont(12, 0, 0, 0, FW_NORMAL, FALSE, FALSE, FALSE,
        DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS,
        DEFAULT_QUALITY, DEFAULT_PITCH | FF_DONTCARE, L"Segoe UI");
    SendMessage(textCtrl, WM_SETFONT, (WPARAM)hFont, TRUE);
    
    ChipWindow cw;
    cw.hwnd = chipWnd;
    cw.title = title;
    cw.wintype = wintype;
    cw.textControl = textCtrl;
    
    activeWindows[wintype] = cw;
    windowCounter++;
    
    ShowWindow(chipWnd, SW_SHOW);
    UpdateWindow(chipWnd);
    
    AddToOutput("Window opened: \"" + title + "\" (type: " + wintype + ")");
}

void PrintToChipWindow(const std::string& text, const std::string& wintype) {
    auto it = activeWindows.find(wintype);
    if (it == activeWindows.end()) {
        AddToOutput("Error: Window type '" + wintype + "' does not exist", true);
        return;
    }
    
    // Get current text
    int textLength = GetWindowTextLength(it->second.textControl);
    std::wstring currentText(textLength + 1, L'\0');
    if (textLength > 0) {
        GetWindowText(it->second.textControl, &currentText[0], textLength + 1);
    }
    
    // Append new text
    std::wstring newText(text.begin(), text.end());
    if (textLength > 0) {
        currentText = currentText + L"\r\n" + newText;
    } else {
        currentText = newText;
    }
    
    SetWindowText(it->second.textControl, currentText.c_str());
    
    // Scroll to bottom
    SendMessage(it->second.textControl, EM_SETSEL, -1, -1);
    SendMessage(it->second.textControl, EM_SCROLLCARET, 0, 0);
    
    AddToOutput("Printed to window " + wintype + ": \"" + text + "\"");
}

void CloseChipWindow(const std::string& wintype) {
    auto it = activeWindows.find(wintype);
    if (it == activeWindows.end()) {
        AddToOutput("Error: Window type '" + wintype + "' does not exist", true);
        return;
    }
    
    DestroyWindow(it->second.hwnd);
    AddToOutput("Window closed: type " + wintype);
    activeWindows.erase(it);
}

void OpenFile() {
    OPENFILENAME ofn;
    wchar_t szFile[260] = {0};
    
    ZeroMemory(&ofn, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = hMainWnd;
    ofn.lpstrFile = szFile;
    ofn.nMaxFile = sizeof(szFile);
    ofn.lpstrFilter = L"ChipScript Files (*.chs)\0*.chs\0All Files (*.*)\0*.*\0";
    ofn.nFilterIndex = 1;
    ofn.lpstrFileTitle = NULL;
    ofn.nMaxFileTitle = 0;
    ofn.lpstrInitialDir = NULL;
    ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST;
    
    if (GetOpenFileName(&ofn)) {
        std::ifstream file;
        // Convert wide char to multi-byte
        char filename[260];
        WideCharToMultiByte(CP_ACP, 0, szFile, -1, filename, 260, NULL, NULL);
        
        file.open(filename);
        if (file.is_open()) {
            std::string content((std::istreambuf_iterator<char>(file)),
                               std::istreambuf_iterator<char>());
            file.close();
            
            // Convert to wide string and set in editor
            std::wstring wcontent(content.begin(), content.end());
            SetWindowText(hEditCode, wcontent.c_str());
            
            AddToOutput("Loaded file: " + std::string(filename));
        } else {
            AddToOutput("Error: Could not open file!", true);
        }
    }
}

void SaveFile() {
    OPENFILENAME ofn;
    wchar_t szFile[260] = {0};
    
    ZeroMemory(&ofn, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = hMainWnd;
    ofn.lpstrFile = szFile;
    ofn.nMaxFile = sizeof(szFile);
    ofn.lpstrFilter = L"ChipScript Files (*.chs)\0*.chs\0All Files (*.*)\0*.*\0";
    ofn.nFilterIndex = 1;
    ofn.lpstrDefExt = L"chs";
    ofn.Flags = OFN_PATHMUSTEXIST | OFN_OVERWRITEPROMPT;
    
    if (GetSaveFileName(&ofn)) {
        // Get text from editor
        int textLength = GetWindowTextLength(hEditCode);
        std::wstring wcode(textLength + 1, L'\0');
        GetWindowText(hEditCode, &wcode[0], textLength + 1);
        
        // Convert to string
        std::string code;
        for (wchar_t wc : wcode) {
            if (wc != L'\0') code += (char)wc;
        }
        
        // Convert wide char to multi-byte for filename
        char filename[260];
        WideCharToMultiByte(CP_ACP, 0, szFile, -1, filename, 260, NULL, NULL);
        
        std::ofstream file(filename);
        if (file.is_open()) {
            file << code;
            file.close();
            AddToOutput("Saved file: " + std::string(filename));
        } else {
            AddToOutput("Error: Could not save file!", true);
        }
    }
}

void ClearCode() {
    SetWindowText(hEditCode, L"");
    AddToOutput("Code editor cleared");
}

void AddToOutput(const std::string& message, bool isError) {
    std::string prefix = isError ? "[ERROR] " : "[INFO] ";
    std::string fullMessage = prefix + message;
    
    std::wstring wmessage(fullMessage.begin(), fullMessage.end());
    SendMessage(hListOutput, LB_ADDSTRING, 0, (LPARAM)wmessage.c_str());
    
    // Auto-scroll to bottom
    int count = SendMessage(hListOutput, LB_GETCOUNT, 0, 0);
    SendMessage(hListOutput, LB_SETTOPINDEX, count - 1, 0);
}

std::string Trim(const std::string& str) {
    size_t start = str.find_first_not_of(" \t\r\n");
    if (start == std::string::npos) return "";
    
    size_t end = str.find_last_not_of(" \t\r\n");
    return str.substr(start, end - start + 1);
}