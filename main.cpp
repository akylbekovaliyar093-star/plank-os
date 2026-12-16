#define UNICODE
#define _UNICODE
#include <windows.h>
#include <windowsx.h>
#include <shellapi.h>

static const wchar_t CLASS_NAME[] = L"PLANK_OS_WINDOW";
static bool startOpen = false;
static COLORREF bg = RGB(18, 28, 48);

void DrawTextCenter(HDC dc, const wchar_t* text, RECT r, int size, COLORREF color, bool bold=false) {
    SetBkMode(dc, TRANSPARENT); SetTextColor(dc, color);
    HFONT f = CreateFontW(size,0,0,0,bold?FW_BOLD:FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,
        OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
    HFONT old=(HFONT)SelectObject(dc,f); DrawTextW(dc,text,-1,&r,DT_CENTER|DT_VCENTER|DT_SINGLELINE);
    SelectObject(dc,old); DeleteObject(f);
}
void LaunchNotepad(){ ShellExecuteW(nullptr,L"open",L"notepad.exe",nullptr,nullptr,SW_SHOWNORMAL); }
void LaunchExplorer(){ ShellExecuteW(nullptr,L"open",L"explorer.exe",nullptr,nullptr,SW_SHOWNORMAL); }
void LaunchCalc(){ ShellExecuteW(nullptr,L"open",L"calc.exe",nullptr,nullptr,SW_SHOWNORMAL); }
void PaintButton(HDC dc, RECT r, const wchar_t* label, COLORREF color) {
    HBRUSH b=CreateSolidBrush(color); FillRect(dc,&r,b); DeleteObject(b);
    DrawTextCenter(dc,label,r,18,RGB(255,255,255),true);
}
LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    switch(msg){
    case WM_CREATE:
        SetTimer(hwnd,1,1000,nullptr); return 0;
    case WM_TIMER: InvalidateRect(hwnd,nullptr,FALSE); return 0;
    case WM_LBUTTONDOWN: {
        int x=GET_X_LPARAM(lp), y=GET_Y_LPARAM(lp); RECT rc; GetClientRect(hwnd,&rc); int h=rc.bottom;
        if(y>h-54 && x<115){ startOpen=!startOpen; InvalidateRect(hwnd,nullptr,TRUE); return 0; }
        if(startOpen && y>h-300 && y<h-54){
            int item=(y-(h-292))/58;
            if(item==0) LaunchNotepad(); else if(item==1) LaunchExplorer(); else if(item==2) LaunchCalc(); else if(item==3) PostMessage(hwnd,WM_CLOSE,0,0);
            startOpen=false; InvalidateRect(hwnd,nullptr,TRUE); return 0;
        }
        if(y>105 && y<175 && x<110) LaunchExplorer();
        if(y>190 && y<260 && x<110) LaunchNotepad();
        if(y>275 && y<345 && x<110) LaunchCalc();
        return 0;
    }
    case WM_PAINT: {
        PAINTSTRUCT ps; HDC dc=BeginPaint(hwnd,&ps); RECT r; GetClientRect(hwnd,&r);
        HBRUSH back=CreateSolidBrush(bg); FillRect(dc,&r,back); DeleteObject(back);
        RECT title={0,20,r.right,65}; DrawTextCenter(dc,L"PLANK OS",title,34,RGB(235,245,255),true);
        RECT sub={0,62,r.right,95}; DrawTextCenter(dc,L"A tiny desktop experience",sub,15,RGB(150,190,225));
        RECT e={18,105,108,175}; PaintButton(dc,e,L"FILES",RGB(40,105,160));
        RECT n={18,190,108,260}; PaintButton(dc,n,L"NOTEPAD",RGB(45,125,105));
        RECT c={18,275,108,345}; PaintButton(dc,c,L"CALC",RGB(105,85,155));
        RECT task={0,r.bottom-54,r.right,r.bottom}; HBRUSH tb=CreateSolidBrush(RGB(8,14,26)); FillRect(dc,&task,tb); DeleteObject(tb);
        RECT start={8,r.bottom-46,108,r.bottom-8}; PaintButton(dc,start,L"PLANK",RGB(30,105,170));
        SYSTEMTIME st; GetLocalTime(&st); wchar_t time[64]; wsprintfW(time,L"%02u:%02u",st.wHour,st.wMinute);
        RECT tr={r.right-110,r.bottom-48,r.right-12,r.bottom-8}; DrawTextCenter(dc,time,tr,18,RGB(255,255,255),true);
        if(startOpen){ RECT menu={8,r.bottom-300,260,r.bottom-54}; HBRUSH mb=CreateSolidBrush(RGB(13,23,40)); FillRect(dc,&menu,mb); DeleteObject(mb);
            const wchar_t* items[]={L"Notepad",L"File Explorer",L"Calculator",L"Shut down PLANK OS"};
            for(int i=0;i<4;i++){ RECT ir={18,r.bottom-292+i*58,250,r.bottom-238+i*58}; DrawTextCenter(dc,items[i],ir,18,RGB(240,245,255)); }
        }
        EndPaint(hwnd,&ps); return 0;
    }
    case WM_DESTROY: KillTimer(hwnd,1); PostQuitMessage(0); return 0;
    }
    return DefWindowProcW(hwnd,msg,wp,lp);
}
int WINAPI wWinMain(HINSTANCE inst,HINSTANCE, PWSTR,int show){
    WNDCLASSW wc={}; wc.lpfnWndProc=WndProc; wc.hInstance=inst; wc.lpszClassName=CLASS_NAME;
    wc.hCursor=LoadCursor(nullptr,IDC_ARROW); wc.hbrBackground=(HBRUSH)(COLOR_WINDOW+1);
    if(!RegisterClassW(&wc)) return 1;
    HWND hMain=CreateWindowExW(0,CLASS_NAME,L"PLANK OS 1.0",WS_OVERLAPPEDWINDOW|WS_VISIBLE,
        CW_USEDEFAULT,CW_USEDEFAULT,900,600,nullptr,nullptr,inst,nullptr);
    if(!hMain) return 2; ShowWindow(hMain,show); UpdateWindow(hMain);
    MSG msg; while(GetMessageW(&msg,nullptr,0,0)>0){TranslateMessage(&msg);DispatchMessageW(&msg);} return (int)msg.wParam;
}
