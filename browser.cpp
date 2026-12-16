#define UNICODE
#define _UNICODE
#include <windows.h>
#include <string>
#include <wrl.h>
#include <WebView2.h>
using Microsoft::WRL::Callback;
using Microsoft::WRL::ComPtr;

static HWND browserWindow=nullptr, addressBox=nullptr, webHost=nullptr;
static ComPtr<ICoreWebView2Environment> webEnvironment;
static ComPtr<ICoreWebView2Controller> webController;
static ComPtr<ICoreWebView2> webView;
static const wchar_t* BROWSER_CLASS=L"PLANK_WEBVIEW_WINDOW";

static void NavigateAddress(){
 if(!webView||!addressBox)return;
 wchar_t text[2048]={};GetWindowTextW(addressBox,text,2048);
 std::wstring url=text;
 if(url.empty())return;
 if(url.find(L"://")==std::wstring::npos){
  if(url.find(L' ')!=std::wstring::npos){
   std::wstring q=L"https://www.google.com/search?q=";
   for(wchar_t c:url){if(c==L' ')q+=L"+";else if(c<128)q+=c;}
   url=q;
  }else url=L"https://"+url;
 }
 webView->Navigate(url.c_str());
}
static void LayoutBrowser(HWND w){
 RECT r;GetClientRect(w,&r);
 if(addressBox)MoveWindow(addressBox,350,10,r.right-365,32,TRUE);
 if(webHost)MoveWindow(webHost,10,52,r.right-20,r.bottom-62,TRUE);
 if(webController){RECT b={10,52,r.right-10,r.bottom-10};webController->put_Bounds(b);}
}
static LRESULT CALLBACK BrowserProc(HWND w,UINT m,WPARAM a,LPARAM b){
 switch(m){
 case WM_CREATE:{
  CreateWindowW(L"BUTTON",L"Back",WS_CHILD|WS_VISIBLE,10,10,55,32,w,(HMENU)501,nullptr,nullptr);
  CreateWindowW(L"BUTTON",L"Forward",WS_CHILD|WS_VISIBLE,70,10,65,32,w,(HMENU)502,nullptr,nullptr);
  CreateWindowW(L"BUTTON",L"Reload",WS_CHILD|WS_VISIBLE,140,10,65,32,w,(HMENU)503,nullptr,nullptr);
  CreateWindowW(L"BUTTON",L"Home",WS_CHILD|WS_VISIBLE,210,10,60,32,w,(HMENU)504,nullptr,nullptr);
  addressBox=CreateWindowExW(WS_EX_CLIENTEDGE,L"EDIT",L"https://www.google.com",WS_CHILD|WS_VISIBLE|ES_AUTOHSCROLL,350,10,400,32,w,(HMENU)505,nullptr,nullptr);
  CreateWindowW(L"BUTTON",L"Go",WS_CHILD|WS_VISIBLE,280,10,60,32,w,(HMENU)506,nullptr,nullptr);
  webHost=CreateWindowW(L"STATIC",L"Loading browser engine...",WS_CHILD|WS_VISIBLE|SS_CENTER,10,52,800,500,w,(HMENU)507,nullptr,nullptr);
  HRESULT hr=CreateCoreWebView2EnvironmentWithOptions(nullptr,nullptr,nullptr,
   Callback<ICoreWebView2CreateCoreWebView2EnvironmentCompletedHandler>(
    [w](HRESULT result,ICoreWebView2Environment* env)->HRESULT{
     if(FAILED(result)||!env){MessageBoxW(w,L"Microsoft Edge WebView2 Runtime is not installed. Install the WebView2 Runtime and reopen PLANK OS.",L"PLANK Browser",MB_OK|MB_ICONWARNING);return S_OK;}
     webEnvironment=env;
     env->CreateCoreWebView2Controller(w,Callback<ICoreWebView2CreateCoreWebView2ControllerCompletedHandler>(
      [w](HRESULT result,ICoreWebView2Controller* controller)->HRESULT{
       if(FAILED(result)||!controller)return S_OK;
       webController=controller;webController->get_CoreWebView2(&webView);
       ShowWindow(webHost,SW_HIDE);
       RECT bounds;GetClientRect(w,&bounds);bounds.top=52;bounds.left=10;bounds.right-=10;bounds.bottom-=10;
       webController->put_Bounds(bounds);
       webView->Navigate(L"https://www.google.com");
       webView->add_NavigationCompleted(
        Callback<ICoreWebView2NavigationCompletedEventHandler>(
         [](ICoreWebView2*,ICoreWebView2NavigationCompletedEventArgs*)->HRESULT{return S_OK;}
        ).Get(),nullptr);
       return S_OK;
      }).Get());
     return S_OK;
    }).Get());
  if(FAILED(hr))SetWindowTextW(webHost,L"Could not start WebView2.");
  return 0;}
 case WM_SIZE:LayoutBrowser(w);return 0;
 case WM_COMMAND:
  if(LOWORD(a)==501&&webView){BOOL yes=FALSE;webView->get_CanGoBack(&yes);if(yes)webView->GoBack();return 0;}
  if(LOWORD(a)==502&&webView){BOOL yes=FALSE;webView->get_CanGoForward(&yes);if(yes)webView->GoForward();return 0;}
  if(LOWORD(a)==503&&webView){webView->Reload();return 0;}
  if(LOWORD(a)==504&&webView){webView->Navigate(L"https://www.google.com");return 0;}
  if(LOWORD(a)==506){NavigateAddress();return 0;}
  if(LOWORD(a)==505&&HIWORD(a)==EN、一){NavigateAddress();return 0;}
  break;
 case WM_DESTROY:
  if(webController){webController->Close();webController.Reset();webView.Reset();webEnvironment.Reset();}
  if(browserWindow==w){browserWindow=nullptr;addressBox=nullptr;webHost=nullptr;}
  return 0;
 }
 return DefWindowProcW(w,m,a,b);
}
void RegisterBrowserClass(HINSTANCE instance){
 WNDCLASSW c={};c.lpfnWndProc=BrowserProc;c.hInstance=instance;c.lpszClassName=BROWSER_CLASS;
 c.hCursor=LoadCursor(nullptr,IDC_ARROW);c.hbrBackground=(HBRUSH)(COLOR_WINDOW+1);RegisterClassW(&c);
}
void OpenBrowser(){
 if(browserWindow){ShowWindow(browserWindow,SW_RESTORE);SetForegroundWindow(browserWindow);return;}
 browserWindow=CreateWindowW(BROWSER_CLASS,L"PLANK OS — Browser",WS_OVERLAPPEDWINDOW|WS_VISIBLE,
  CW_USEDEFAULT,CW_USEDEFAULT,1100,720,nullptr,nullptr,GetModuleHandleW(nullptr),nullptr);
}
