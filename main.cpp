#define UNICODE
#define _UNICODE
#include <windows.h>
#include <windowsx.h>
#include <commdlg.h>
#include <shlobj.h>
#include <cwchar>
#include <string>
#include <vector>
#include <cstdlib>
#include <objbase.h>

static const wchar_t MAIN_CLASS[]=L"PLANK_OS_WINDOW";
static bool startOpen=false;
static COLORREF bg=RGB(18,28,48);
static HWND calcWnd=nullptr, noteWnd=nullptr, filesWnd=nullptr;
static HWND noteEdit=nullptr, filesList=nullptr, filesPath=nullptr;
static std::wstring currentFolder=L"C:\\";

void CenterText(HDC dc,const wchar_t* s,RECT r,int size,COLORREF color,bool bold=false){
 SetBkMode(dc,TRANSPARENT);SetTextColor(dc,color);
 HFONT f=CreateFontW(size,0,0,0,bold?FW_BOLD:FW_NORMAL,FALSE,FALSE,FALSE,DEFAULT_CHARSET,OUT_DEFAULT_PRECIS,CLIP_DEFAULT_PRECIS,CLEARTYPE_QUALITY,DEFAULT_PITCH,L"Segoe UI");
 HFONT old=(HFONT)SelectObject(dc,f);DrawTextW(dc,s,-1,&r,DT_CENTER|DT_VCENTER|DT_SINGLELINE);SelectObject(dc,old);DeleteObject(f);
}
void Button(HDC dc,RECT r,const wchar_t* s,COLORREF color){
 HBRUSH b=CreateSolidBrush(color);FillRect(dc,&r,b);DeleteObject(b);CenterText(dc,s,r,18,RGB(255,255,255),true);
}
void OpenCalc();
void OpenNote();
void OpenFiles();
void OpenBrowser();
void RegisterBrowserClass(HINSTANCE);

void LoadNoteFile(const std::wstring& path){
 HANDLE h=CreateFileW(path.c_str(),GENERIC_READ,FILE_SHARE_READ,nullptr,OPEN_EXISTING,FILE_ATTRIBUTE_NORMAL,nullptr);
 if(h==INVALID_HANDLE_VALUE)return;
 DWORD size=GetFileSize(h,nullptr);if(size>2*1024*1024){CloseHandle(h);MessageBoxW(noteWnd,L"File is too large for this small notepad.",L"PLANK Notepad",MB_OK);return;}
 std::vector<char> data(size+1);DWORD got=0;ReadFile(h,data.data(),size,&got,nullptr);CloseHandle(h);
 int n=MultiByteToWideChar(CP_UTF8,0,data.data(),got,nullptr,0);
 std::vector<wchar_t> wide(n+1);if(n)MultiByteToWideChar(CP_UTF8,0,data.data(),got,wide.data(),n);
 SetWindowTextW(noteEdit,wide.data());
}
void SaveNote(bool saveAs){
 static std::wstring lastPath;
 wchar_t path[MAX_PATH]={};
 if(!saveAs&&!lastPath.empty())lstrcpynW(path,lastPath.c_str(),MAX_PATH);
 else{
  OPENFILENAMEW ofn={sizeof(ofn)};ofn.hwndOwner=noteWnd;ofn.lpstrFilter=L"Text files (*.txt)\0*.txt\0All files (*.*)\0*.*\0";ofn.lpstrFile=path;ofn.nMaxFile=MAX_PATH;ofn.Flags=OFN_OVERWRITEPROMPT|OFN_PATHMUSTEXIST;ofn.lpstrDefExt=L"txt";
  if(!GetSaveFileNameW(&ofn))return;lastPath=path;
 }
 int len=GetWindowTextLengthW(noteEdit);std::vector<wchar_t> text(len+1);GetWindowTextW(noteEdit,text.data(),len+1);
 int bytes=WideCharToMultiByte(CP_UTF8,0,text.data(),len,nullptr,0,nullptr,nullptr);
 std::vector<char> out(bytes);if(bytes)WideCharToMultiByte(CP_UTF8,0,text.data(),len,out.data(),bytes,nullptr,nullptr);
 HANDLE h=CreateFileW(path,GENERIC_WRITE,0,nullptr,CREATE_ALWAYS,FILE_ATTRIBUTE_NORMAL,nullptr);
 if(h==INVALID_HANDLE_VALUE){MessageBoxW(noteWnd,L"Could not save this file.",L"PLANK Notepad",MB_OK|MB_ICONWARNING);return;}
 DWORD written=0;WriteFile(h,out.data(),bytes,&written,nullptr);CloseHandle(h);
}
LRESULT CALLBACK NoteProc(HWND w,UINT m,WPARAM a,LPARAM b){
 switch(m){
 case WM_CREATE:
  CreateWindowW(L"BUTTON",L"Open",WS_CHILD|WS_VISIBLE,10,10,75,30,w,(HMENU)201,nullptr,nullptr);
  CreateWindowW(L"BUTTON",L"Save",WS_CHILD|WS_VISIBLE,92,10,75,30,w,(HMENU)202,nullptr,nullptr);
  noteEdit=CreateWindowExW(WS_EX_CLIENTEDGE,L"EDIT",L"",WS_CHILD|WS_VISIBLE|WS_VSCROLL|WS_HSCROLL|ES_MULTILINE|ES_AUTOVSCROLL|ES_AUTOHSCROLL,10,50,640,400,w,(HMENU)203,nullptr,nullptr);
  SendMessageW(noteEdit,WM_SETFONT,(WPARAM)GetStockObject(DEFAULT_GUI_FONT),TRUE);return 0;
 case WM_SIZE: if(noteEdit)MoveWindow(noteEdit,10,50,LOWORD(b)-20,HIWORD(b)-60,TRUE);return 0;
 case WM_COMMAND:
  if(LOWORD(a)==201){wchar_t p[MAX_PATH]={};OPENFILENAMEW ofn={sizeof(ofn)};ofn.hwndOwner=w;ofn.lpstrFilter=L"Text files (*.txt)\0*.txt\0All files (*.*)\0*.*\0";ofn.lpstrFile=p;ofn.nMaxFile=MAX_PATH;ofn.Flags=OFN_FILEMUSTEXIST|OFN_PATHMUSTEXIST;if(GetOpenFileNameW(&ofn))LoadNoteFile(p);return 0;}
  if(LOWORD(a)==202){SaveNote(true);return 0;}break;
 case WM_DESTROY: if(w==noteWnd){noteWnd=nullptr;noteEdit=nullptr;}return 0;
 }return DefWindowProcW(w,m,a,b);
}

static HWND calcDisplay=nullptr;
static double calcValue=0;static wchar_t calcOp=0;static bool calcNew=true;
void CalcSet(const wchar_t* s){SetWindowTextW(calcDisplay,s);}
void CalcDigit(const wchar_t* s){
 if(calcNew){CalcSet((!wcscmp(s,L"." )?L"0.":s));calcNew=false;}
 else if(!wcscmp(s,L".")){wchar_t b[128];GetWindowTextW(calcDisplay,b,128);if(wcschr(b,L'.'))return;lstrcatW(b,L".");CalcSet(b);}
 else{wchar_t b[128];GetWindowTextW(calcDisplay,b,128);if(!wcscmp(b,L"0"))lstrcpyW(b,s);else lstrcatW(b,s);CalcSet(b);}
}
void CalcApply(wchar_t op){
 wchar_t b[128];GetWindowTextW(calcDisplay,b,128);double v=wcstod(b,nullptr);
 if(calcOp){switch(calcOp){case L'+':calcValue+=v;break;case L'-':calcValue-=v;break;case L'*':calcValue*=v;break;case L'/':if(v==0){CalcSet(L"Cannot divide by zero");calcOp=0;calcNew=true;return;}calcValue/=v;break;}}
 else calcValue=v;
 if(op==L'='){wchar_t out[128];swprintf(out,128,L"%.10g",calcValue);CalcSet(out);calcOp=0;calcNew=true;}
 else{calcOp=op;calcNew=true;}
}
LRESULT CALLBACK CalcProc(HWND w,UINT m,WPARAM a,LPARAM b){
 switch(m){
 case WM_CREATE:{
  calcDisplay=CreateWindowExW(WS_EX_CLIENTEDGE,L"EDIT",L"0",WS_CHILD|WS_VISIBLE|ES_RIGHT|ES_READONLY,15,15,270,45,w,(HMENU)300,nullptr,nullptr);
  const wchar_t* labels[]={L"C",L"/",L"*",L"-",L"7",L"8",L"9",L"+",L"4",L"5",L"6",L"=",L"1",L"2",L"3",L"0",L"."};
  for(int i=0;i<17;i++){int row=i/4,col=i%4;CreateWindowW(L"BUTTON",labels[i],WS_CHILD|WS_VISIBLE,15+col*70,75+row*58,62,48,w,(HMENU)(301+i),nullptr,nullptr);}
  return 0;}
 case WM_COMMAND:{
  int id=LOWORD(a);if(id>=301&&id<=317){const wchar_t* labels[]={L"C",L"/",L"*",L"-",L"7",L"8",L"9",L"+",L"4",L"5",L"6",L"=",L"1",L"2",L"3",L"0",L"."};const wchar_t* s=labels[id-301];
   if(!wcscmp(s,L"C")){CalcSet(L"0");calcValue=0;calcOp=0;calcNew=true;}
   else if(wcslen(s)==1&&wcschr(L"+-*/=",s[0]))CalcApply(s[0]);else CalcDigit(s);return 0;}break;}
 case WM_DESTROY:if(w==calcWnd){calcWnd=nullptr;calcDisplay=nullptr;}return 0;
 }return DefWindowProcW(w,m,a,b);
}

void FillFiles(){
 if(!filesList||!filesPath)return;SendMessageW(filesList,LB_RESETCONTENT,0,0);
 wchar_t p[MAX_PATH];GetWindowTextW(filesPath,p,MAX_PATH);currentFolder=p;
 std::wstring pattern=currentFolder;if(pattern.empty())pattern=L"C:\\";if(pattern.back()!=L'\\')pattern+=L'\\';pattern+=L"*";
 WIN32_FIND_DATAW fd;HANDLE h=FindFirstFileW(pattern.c_str(),&fd);
 if(h!=INVALID_HANDLE_VALUE){do{if(wcscmp(fd.cFileName,L".")&&wcscmp(fd.cFileName,L"..")){std::wstring name=(fd.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY)?L"[Folder] ":L"       ";name+=fd.cFileName;SendMessageW(filesList,LB_ADDSTRING,0,(LPARAM)name.c_str());}}while(FindNextFileW(h,&fd));FindClose(h);}
}
LRESULT CALLBACK FilesProc(HWND w,UINT m,WPARAM a,LPARAM b){
 switch(m){
 case WM_CREATE:
  filesPath=CreateWindowExW(WS_EX_CLIENTEDGE,L"EDIT",L"C:\\",WS_CHILD|WS_VISIBLE|ES_AUTOHSCROLL,10,10,480,30,w,(HMENU)401,nullptr,nullptr);
  CreateWindowW(L"BUTTON",L"Go",WS_CHILD|WS_VISIBLE,500,10,65,30,w,(HMENU)402,nullptr,nullptr);
  filesList=CreateWindowExW(WS_EX_CLIENTEDGE,L"LISTBOX",L"",WS_CHILD|WS_VISIBLE|WS_VSCROLL|LBS_NOTIFY,10,50,555,380,w,(HMENU)403,nullptr,nullptr);FillFiles();return 0;
 case WM_SIZE:if(filesPath){MoveWindow(filesPath,10,10,LOWORD(b)-95,30,TRUE);MoveWindow(GetDlgItem(w,402),LOWORD(b)-75,10,65,30,TRUE);MoveWindow(filesList,10,50,LOWORD(b)-20,HIWORD(b)-60,TRUE);}return 0;
 case WM_COMMAND:
  if(LOWORD(a)==402){FillFiles();return 0;}
  if(LOWORD(a)==403&&HIWORD(a)==LBN_DBLCLK){int i=(int)SendMessageW(filesList,LB_GETCURSEL,0,0);if(i!=LB_ERR){wchar_t item[MAX_PATH];SendMessageW(filesList,LB_GETTEXT,i,(LPARAM)item);std::wstring name=item;size_t pos=name.find(L"] ");if(pos!=std::wstring::npos)name=name.substr(pos+2);std::wstring full=currentFolder;if(full.back()!=L'\\')full+=L'\\';full+=name;DWORD attr=GetFileAttributesW(full.c_str());if(attr!=INVALID_FILE_ATTRIBUTES&&(attr&FILE_ATTRIBUTE_DIRECTORY)){SetWindowTextW(filesPath,full.c_str());FillFiles();}else{OpenNote();LoadNoteFile(full);}}return 0;}break;
 case WM_DESTROY:if(w==filesWnd){filesWnd=nullptr;filesList=nullptr;filesPath=nullptr;}return 0;
 }return DefWindowProcW(w,m,a,b);
}
void RegisterAppClasses(HINSTANCE h){
 WNDCLASSW c={};c.hInstance=h;c.hCursor=LoadCursor(nullptr,IDC_ARROW);c.hbrBackground=(HBRUSH)(COLOR_WINDOW+1);
 c.lpfnWndProc=CalcProc;c.lpszClassName=L"PLANK_CALC";RegisterClassW(&c);
 c.lpfnWndProc=NoteProc;c.lpszClassName=L"PLANK_NOTE";RegisterClassW(&c);
 c.lpfnWndProc=FilesProc;c.lpszClassName=L"PLANK_FILES";RegisterClassW(&c);
}
void OpenCalc(){if(calcWnd){ShowWindow(calcWnd,SW_RESTORE);SetForegroundWindow(calcWnd);return;}calcValue=0;calcOp=0;calcNew=true;calcWnd=CreateWindowW(L"PLANK_CALC",L"PLANK OS — Calculator",WS_OVERLAPPEDWINDOW|WS_VISIBLE,CW_USEDEFAULT,CW_USEDEFAULT,320,390,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);}
void OpenNote(){if(noteWnd){ShowWindow(noteWnd,SW_RESTORE);SetForegroundWindow(noteWnd);return;}noteWnd=CreateWindowW(L"PLANK_NOTE",L"PLANK OS — Notepad",WS_OVERLAPPEDWINDOW|WS_VISIBLE,CW_USEDEFAULT,CW_USEDEFAULT,680,510,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);}
void OpenFiles(){if(filesWnd){ShowWindow(filesWnd,SW_RESTORE);SetForegroundWindow(filesWnd);return;}filesWnd=CreateWindowW(L"PLANK_FILES",L"PLANK OS — Files",WS_OVERLAPPEDWINDOW|WS_VISIBLE,CW_USEDEFAULT,CW_USEDEFAULT,600,500,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);}

LRESULT CALLBACK MainProc(HWND w,UINT m,WPARAM a,LPARAM b){
 switch(m){
 case WM_CREATE:SetTimer(w,1,1000,nullptr);return 0;
 case WM_TIMER:InvalidateRect(w,nullptr,FALSE);return 0;
 case WM_LBUTTONDOWN:{
  int x=GET_X_LPARAM(b),y=GET_Y_LPARAM(b);RECT r;GetClientRect(w,&r);int h=r.bottom;
  if(y>h-54&&x<115){startOpen=!startOpen;InvalidateRect(w,nullptr,TRUE);return 0;}
  if(startOpen&&y>h-300&&y<h-54){int item=(y-(h-292))/58;if(item==0)OpenNote();else if(item==1)OpenFiles();else if(item==2)OpenCalc();else if(item==3)OpenBrowser();else if(item==4)PostMessage(w,WM_CLOSE,0,0);startOpen=false;InvalidateRect(w,nullptr,TRUE);return 0;}
  if(y>105&&y<175&&x<110)OpenFiles();if(y>190&&y<260&&x<110)OpenNote();if(y>275&&y<345&&x<110)OpenCalc();if(y>360&&y<430&&x<110)OpenBrowser();return 0;}
 case WM_PAINT:{
  PAINTSTRUCT ps;HDC dc=BeginPaint(w,&ps);RECT r;GetClientRect(w,&r);HBRUSH back=CreateSolidBrush(bg);FillRect(dc,&r,back);DeleteObject(back);
  RECT t={0,20,r.right,65};CenterText(dc,L"PLANK OS",t,34,RGB(235,245,255),true);RECT s={0,62,r.right,95};CenterText(dc,L"Your own tiny desktop",s,15,RGB(150,190,225));
  RECT e={18,105,108,175};Button(dc,e,L"FILES",RGB(40,105,160));RECT n={18,190,108,260};Button(dc,n,L"NOTEPAD",RGB(45,125,105));RECT c={18,275,108,345};Button(dc,c,L"CALC",RGB(105,85,155));RECT br={18,360,108,430};Button(dc,br,L"BROWSER",RGB(35,135,155));
  RECT task={0,r.bottom-54,r.right,r.bottom};HBRUSH tb=CreateSolidBrush(RGB(8,14,26));FillRect(dc,&task,tb);DeleteObject(tb);RECT st={8,r.bottom-46,108,r.bottom-8};Button(dc,st,L"PLANK",RGB(30,105,170));
  SYSTEMTIME tm;GetLocalTime(&tm);wchar_t clock[32];wsprintfW(clock,L"%02u:%02u",tm.wHour,tm.wMinute);RECT tr={r.right-110,r.bottom-48,r.right-12,r.bottom-8};CenterText(dc,clock,tr,18,RGB(255,255,255),true);
  if(startOpen){RECT menu={8,r.bottom-350,260,r.bottom-54};HBRUSH mb=CreateSolidBrush(RGB(13,23,40));FillRect(dc,&menu,mb);DeleteObject(mb);const wchar_t* items[]={L"Notepad",L"Files",L"Calculator",L"Browser",L"Close PLANK OS"};for(int i=0;i<5;i++){RECT ir={18,r.bottom-342+i*58,250,r.bottom-288+i*58};CenterText(dc,items[i],ir,18,RGB(240,245,255));}}
  EndPaint(w,&ps);return 0;}
 case WM_DESTROY:KillTimer(w,1);PostQuitMessage(0);return 0;
 }return DefWindowProcW(w,m,a,b);
}
int WINAPI wWinMain(HINSTANCE inst,HINSTANCE,PWSTR,int show){
 CoInitializeEx(nullptr,COINIT_APARTMENTTHREADED);
 WNDCLASSW wc={};wc.lpfnWndProc=MainProc;wc.hInstance=inst;wc.lpszClassName=MAIN_CLASS;wc.hCursor=LoadCursor(nullptr,IDC_ARROW);wc.hbrBackground=(HBRUSH)(COLOR_WINDOW+1);
 if(!RegisterClassW(&wc))return 1;RegisterAppClasses(inst);RegisterBrowserClass(inst);
 HWND main=CreateWindowExW(0,MAIN_CLASS,L"PLANK OS 1.1",WS_OVERLAPPEDWINDOW|WS_VISIBLE,CW_USEDEFAULT,CW_USEDEFAULT,900,600,nullptr,nullptr,inst,nullptr);
 if(!main)return 2;ShowWindow(main,show);UpdateWindow(main);MSG msg;while(GetMessageW(&msg,nullptr,0,0)>0){TranslateMessage(&msg);DispatchMessageW(&msg);}CoUninitialize();return (int)msg.wParam;
}