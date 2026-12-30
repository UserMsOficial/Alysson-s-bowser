#define _UNICODE
#define NOMINMAX
#include <windows.h>
#include <shlobj.h>
#include <dwmapi.h>
#include <algorithm>
#include <string>
#include <vector>
using namespace std;
namespace wizard {
constexpr COLORREF bg=RGB(13,17,25),card=RGB(24,31,44),edge=RGB(46,56,74),ink=RGB(241,246,255),dim=RGB(163,177,200),mint=RGB(111,228,209);
HWND frame,folder,language,desktop,openNow,makeDefault;
HANDLE worker=nullptr;HFONT fonts[5];HBRUSH fieldBrush;HICON logo;
wstring setup,root,initial,cpu;
int page=0,stage=0,lang=0;bool pt,systemPt;
int dpi=96;
int px(int n){return MulDiv(n,dpi,96);}
const wchar_t* l(const wchar_t* br,const wchar_t* en){return pt?br:en;}
RECT rect(int x,int y,int w,int h){return {px(x),px(y),px(x+w),px(y+h)};}
void box(HDC dc,RECT r,COLORREF color,int radius=0){
 auto b=CreateSolidBrush(color);auto old=SelectObject(dc,b);auto pen=SelectObject(dc,GetStockObject(NULL_PEN));
 RoundRect(dc,r.left,r.top,r.right,r.bottom,px(radius),px(radius));SelectObject(dc,old);SelectObject(dc,pen);DeleteObject(b);
}
void label(HDC dc,int x,int y,int w,int h,const wstring& text,int font=1,COLORREF c=ink,int align=DT_LEFT){
 auto r=rect(x,y,w,h);SelectObject(dc,fonts[font]);SetTextColor(dc,c);SetBkMode(dc,TRANSPARENT);
 DrawText(dc,text.c_str(),-1,&r,DT_SINGLELINE|DT_END_ELLIPSIS|DT_VCENTER|DT_NOPREFIX|align);
}
wstring action(int i){
 switch(i){
  case 0:return l(L"Preparar arquivos",L"Prepare files");
  case 1:return l(L"Verificar o Microsoft WebView2",L"Check Microsoft WebView2");
  case 2:return l(L"Criar pasta de instalação",L"Create installation folder");
  case 3:return L"Aether.exe  ·  AetherMaintenance.exe";
  case 4:return L"WebView2Loader.dll  ·  Aether Shield";
  case 5:return l(L"Criar atalhos e desinstalador",L"Create shortcuts and uninstaller");
  default:return l(L"Registrar o navegador no Windows",L"Register browser with Windows");
 }
}
void paint(HDC dc){
 box(dc,rect(0,0,740,536),bg);box(dc,rect(0,0,740,106),card);
 DrawIconEx(dc,px(32),px(25),logo,px(56),px(56),0,nullptr,DI_NORMAL);
 label(dc,106,21,590,38,page==0?l(L"Instalador do Aether Browser",L"Aether Browser setup"):page==1?l(L"Instalando Aether Browser",L"Installing Aether Browser"):l(L"Instalação concluída",L"Installation complete"),3);
 label(dc,107,59,440,25,L"Beta 1.0    /    Windows "+cpu+L"    /    Aether Project",1,dim);
 for(int n=0;n<3;n++)box(dc,rect(604+n*34,50,27,5),n<=page?mint:edge,4);
 box(dc,rect(0,462,740,1),edge);
 if(page==0){
  label(dc,36,126,360,30,l(L"Versão atual",L"Current version"),2);
  box(dc,rect(606,124,98,32),RGB(22,58,60),15);label(dc,606,124,98,32,L"Beta 1.0",1,mint,DT_CENTER);
  label(dc,36,180,636,28,l(L"Local de instalação",L"Installation folder"),2);
  box(dc,rect(36,217,528,44),edge,12);box(dc,rect(37,218,526,42),card,12);
  label(dc,36,292,630,30,l(L"Idioma do navegador",L"Browser language"),2);
  label(dc,36,392,410,26,l(L"Instalação para sua conta do Windows.",L"Installed for your Windows account."),1,dim);
 }else if(page==1){
  int percent[]={5,18,35,50,68,83,94,100};int n=percent[stage];
  label(dc,36,121,570,28,stage==7?l(L"Pronto",L"Done"):action(stage),2);
  label(dc,619,121,85,28,to_wstring(n)+L"%",2,mint,DT_RIGHT);
  box(dc,rect(36,158,668,9),edge,9);box(dc,rect(36,158,668*n/100,9),mint,9);
  box(dc,rect(36,191,668,248),card,20);
  label(dc,56,197,430,26,l(L"ARQUIVO OU AÇÃO",L"FILE OR ACTION"),0,dim);
  label(dc,510,197,172,26,L"STATUS",0,dim,DT_RIGHT);
  for(int i=0;i<7;i++){
   int y=228+i*29;
   if(i==stage)box(dc,rect(44,y,652,29),RGB(26,56,62),9);
   label(dc,56,y,447,29,action(i),1,i>stage?dim:ink);
   label(dc,506,y,176,29,i<stage?l(L"Concluído",L"Done"):i==stage?l(L"Em andamento",L"In progress"):l(L"Pendente",L"Pending"),1,i<=stage?mint:dim,DT_RIGHT);
  }
  label(dc,36,476,668,38,root,1,dim);
 }else{
  box(dc,rect(36,140,52,52),RGB(20,58,59),52);label(dc,36,140,52,52,L"✓",4,mint,DT_CENTER);
  label(dc,103,135,607,38,l(L"Obrigado por instalar o Aether Browser.",L"Thank you for installing Aether Browser."),3);
  label(dc,104,176,590,25,root,1,dim);
  label(dc,80,274,604,25,l(L"Abra o navegador ao concluir a instalação.",L"Launch after setup closes."),1,dim);
  label(dc,80,366,604,25,l(L"Confirme a escolha em Aplicativos Padrão do Windows.",L"Confirm your choice in Windows Default Apps."),1,dim);
 }
}
HWND control(int id,LPCWSTR cls,LPCWSTR name,int style,int x,int y,int w,int h,int font=1){
 HWND c=CreateWindowEx(0,cls,name,WS_VISIBLE|WS_CHILD|WS_TABSTOP|style,px(x),px(y),px(w),px(h),frame,(HMENU)(INT_PTR)id,GetModuleHandle(nullptr),nullptr);
 SendMessage(c,WM_SETFONT,(WPARAM)fonts[font],TRUE);return c;
}
void button(int id,const wchar_t* name,int x,int y,int w){control(id,L"BUTTON",name,BS_OWNERDRAW,x,y,w,44);}
HWND check(int id,const wchar_t* name,int x,int y,int w,bool checked){
 auto c=control(id,L"BUTTON",name,BS_AUTOCHECKBOX,x,y,w,35,2);
 SendMessage(c,BM_SETCHECK,checked?BST_CHECKED:BST_UNCHECKED,0);return c;
}
void build(){
 while(auto child=GetWindow(frame,GW_CHILD))DestroyWindow(child);
 if(!page){
  folder=control(11,L"EDIT",root.c_str(),ES_AUTOHSCROLL,49,229,501,24);
  SendMessage(folder,EM_SETLIMITTEXT,215,0);
  button(12,l(L"Procurar…",L"Browse…"),576,217,128);
  language=control(13,L"COMBOBOX",L"",CBS_DROPDOWNLIST|WS_VSCROLL,36,330,668,180);
  for(auto s:{systemPt?L"Windows  ·  Português (Brasil)":L"Windows  ·  English",L"Português (Brasil)",L"English"})SendMessage(language,CB_ADDSTRING,0,(LPARAM)s);
  SendMessage(language,CB_SETCURSEL,lang,0);SendMessage(language,CB_SETITEMHEIGHT,-1,px(32));
  desktop=check(14,l(L"Atalho na área de trabalho",L"Desktop shortcut"),450,389,254,true);
  button(IDCANCEL,l(L"Cancelar",L"Cancel"),36,477,120);
  button(IDOK,l(L"Instalar",L"Install"),563,477,141);
 }else if(page==2){
  openNow=check(15,l(L"Abrir o Aether Browser agora",L"Open Aether Browser now"),55,239,620,true);
  makeDefault=check(16,l(L"Tornar o Aether Browser meu navegador padrão",L"Make Aether Browser my default browser"),55,331,620,false);
  button(IDOK,l(L"Concluir",L"Finish"),563,477,141);
 }
 InvalidateRect(frame,nullptr,TRUE);UpdateWindow(frame);
 if(page!=1)SetFocus(GetDlgItem(frame,IDOK));
}
bool checked(HWND c){return SendMessage(c,BM_GETCHECK,0,0)==BST_CHECKED;}
void readFolder(){wchar_t path[256]{};GetWindowText(folder,path,256);root=path;}
void browse(){
 IFileOpenDialog* dlg=nullptr;
 if(FAILED(CoCreateInstance(CLSID_FileOpenDialog,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&dlg))))return;
 DWORD flags=0;dlg->GetOptions(&flags);dlg->SetOptions(flags|FOS_PICKFOLDERS|FOS_FORCEFILESYSTEM);
 IShellItem* item=nullptr;
 if(SUCCEEDED(dlg->Show(frame))&&SUCCEEDED(dlg->GetResult(&item))){
  PWSTR path=nullptr;if(SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH,&path))){
   wstring dir=path;CoTaskMemFree(path);if(!dir.ends_with(L"\\"))dir+=L"\\";
   if(!dir.ends_with(L"\\Aether Browser\\"))dir+=L"Aether Browser";else dir.pop_back();
   if(dir.size()<=215)SetWindowText(folder,dir.c_str());
  }item->Release();
 }dlg->Release();
}
void install(){
 readFolder();
 if(root.size()<4||root.size()>215||root[1]!=':'||root[2]!='\\'||root.find_first_of(L"\"*?<>|/\r\n")!=root.npos||root.find(L"..")!=root.npos||root.back()==' '||root.back()=='\\'||(_wcsicmp(root.c_str(),initial.c_str())&&GetFileAttributes((root+L"\\Aether.exe").c_str())!=INVALID_FILE_ATTRIBUTES)){
  MessageBox(frame,l(L"Escolha outra pasta local.",L"Choose another local folder."),L"Aether Browser",MB_ICONWARNING);return;
 }
 wstring cmd=L"\""+setup+L"\" /S /WIZARD "+(lang==1?L"/PT":lang==2?L"/EN":L"/SYSTEM")+(checked(desktop)?L"":L" /NOLINK")+L" /D="+root;
 STARTUPINFO si{sizeof si};PROCESS_INFORMATION pi{};
 if(!CreateProcess(setup.c_str(),cmd.data(),nullptr,nullptr,FALSE,0,nullptr,nullptr,&si,&pi)){
  MessageBox(frame,l(L"Não foi possível iniciar a instalação.",L"Could not start setup."),L"Aether Browser",MB_ICONERROR);return;
 }
 worker=pi.hProcess;CloseHandle(pi.hThread);stage=0;page=1;build();SetTimer(frame,1,100,nullptr);
}
LRESULT CALLBACK proc(HWND h,UINT msg,WPARAM w,LPARAM a){
 switch(msg){
 case WM_APP+57:if(page==1&&w<=7){stage=(int)w;InvalidateRect(h,nullptr,FALSE);UpdateWindow(h);}return 0;
 case WM_TIMER:
  if(worker&&WaitForSingleObject(worker,0)==WAIT_OBJECT_0){
   DWORD code=1;GetExitCodeProcess(worker,&code);CloseHandle(worker);worker=nullptr;KillTimer(h,1);
   if(code||stage!=7){MessageBox(h,l(L"Feche o navegador e verifique a pasta e o WebView2.",L"Close the browser and check the folder and WebView2."),L"Aether Browser",MB_ICONERROR);page=0;}
   else page=2;
   build();
  }return 0;
 case WM_CLOSE:if(page!=1)DestroyWindow(h);return 0;
 case WM_DESTROY:PostQuitMessage(page==2?0:1);return 0;
 case WM_ERASEBKGND:return 1;
 case WM_PAINT:{
  PAINTSTRUCT ps;auto dc=BeginPaint(h,&ps);auto mem=CreateCompatibleDC(dc);auto bmp=CreateCompatibleBitmap(dc,px(740),px(536));auto old=SelectObject(mem,bmp);
  paint(mem);BitBlt(dc,0,0,px(740),px(536),mem,0,0,SRCCOPY);SelectObject(mem,old);DeleteObject(bmp);DeleteDC(mem);EndPaint(h,&ps);return 0;}
 case WM_CTLCOLORSTATIC:case WM_CTLCOLORBTN:case WM_CTLCOLOREDIT:case WM_CTLCOLORLISTBOX:{
  HDC dc=(HDC)w;SetTextColor(dc,ink);bool field=GetDlgCtrlID((HWND)a)==11||GetDlgCtrlID((HWND)a)==13||msg==WM_CTLCOLORLISTBOX;
  SetBkColor(dc,field?card:bg);return (LRESULT)(field?fieldBrush:GetClassLongPtr(h,GCLP_HBRBACKGROUND)?(HBRUSH)GetClassLongPtr(h,GCLP_HBRBACKGROUND):fieldBrush);}
 case WM_DRAWITEM:{
  auto d=(DRAWITEMSTRUCT*)a;wchar_t value[180]{};GetWindowText(d->hwndItem,value,180);
  auto r=d->rcItem;box(d->hDC,r,bg);box(d->hDC,r,d->itemState&ODS_SELECTED?RGB(75,153,152):d->CtlID==IDOK?mint:edge,15);
  SetBkMode(d->hDC,TRANSPARENT);SelectObject(d->hDC,fonts[2]);SetTextColor(d->hDC,d->CtlID==IDOK?bg:ink);DrawText(d->hDC,value,-1,&r,DT_SINGLELINE|DT_CENTER|DT_VCENTER);
  if(d->itemState&ODS_FOCUS){InflateRect(&r,-4,-4);DrawFocusRect(d->hDC,&r);}return TRUE;}
 case WM_COMMAND:
  if(LOWORD(w)==IDCANCEL){SendMessage(h,WM_CLOSE,0,0);return 0;}
  if(page==1)return 0;
  if(!page&&LOWORD(w)==12){browse();return 0;}
  if(!page&&LOWORD(w)==13&&HIWORD(w)==CBN_SELCHANGE){
   lang=SendMessage(language,CB_GETCURSEL,0,0);pt=lang==0?systemPt:lang==1;
   SetWindowText(GetDlgItem(frame,IDOK),l(L"Instalar",L"Install"));SetWindowText(GetDlgItem(frame,IDCANCEL),l(L"Cancelar",L"Cancel"));
   SetWindowText(desktop,l(L"Atalho na área de trabalho",L"Desktop shortcut"));SetWindowText(GetDlgItem(frame,12),l(L"Procurar…",L"Browse…"));InvalidateRect(h,nullptr,TRUE);return 0;}
  if(LOWORD(w)==IDOK){
   if(!page)install();
   else{
    if(checked(makeDefault))ShellExecute(h,L"open",L"ms-settings:defaultapps",nullptr,nullptr,SW_SHOWNORMAL);
    if(checked(openNow))ShellExecute(h,L"open",(root+L"\\Aether.exe").c_str(),nullptr,root.c_str(),SW_SHOWNORMAL);
    DestroyWindow(h);
   }return 0;
  }break;
 }
 return DefWindowProc(h,msg,w,a);
}
}
int WINAPI wWinMain(HINSTANCE instance,HINSTANCE,LPWSTR,int){
 using namespace wizard;
 int n=0;auto argv=CommandLineToArgvW(GetCommandLine(),&n);if(n!=5)return 2;
 setup=argv[1];initial=root=argv[2];cpu=argv[4];systemPt=PRIMARYLANGID(GetUserDefaultUILanguage())==LANG_PORTUGUESE;
 lang=wstring(argv[3])==L"pt"?1:wstring(argv[3])==L"en"?2:0;pt=lang?lang==1:systemPt;LocalFree(argv);
 HANDLE single=CreateMutex(nullptr,FALSE,L"Local\\AetherSetupWizard110");if(!single||GetLastError()==ERROR_ALREADY_EXISTS)return 1;
 SetProcessDPIAware();OleInitialize(nullptr);
 RECT avail;SystemParametersInfo(SPI_GETWORKAREA,0,&avail,0);
 HDC dc=GetDC(nullptr);dpi=min({GetDeviceCaps(dc,LOGPIXELSX),int((avail.right-avail.left-20)*96/740),int((avail.bottom-avail.top-68)*96/536)});ReleaseDC(nullptr,dc);
 int sizes[]={12,15,16,25,32};
 for(int i=0;i<5;i++)fonts[i]=CreateFont(-px(sizes[i]),0,0,0,i==1?400:600,0,0,0,DEFAULT_CHARSET,0,0,CLEARTYPE_QUALITY,0,i==4?L"Segoe UI Symbol":L"Segoe UI");
 fieldBrush=CreateSolidBrush(card);logo=LoadIcon(instance,MAKEINTRESOURCE(1));
 WNDCLASS c{};c.hbrBackground=CreateSolidBrush(bg);c.hIcon=logo;c.hInstance=instance;c.lpfnWndProc=proc;c.lpszClassName=L"AetherSetup110";c.hCursor=LoadCursor(nullptr,IDC_ARROW);RegisterClass(&c);
 auto r=rect(0,0,740,536);DWORD style=WS_OVERLAPPED|WS_SYSMENU|WS_CAPTION|WS_MINIMIZEBOX|WS_CLIPCHILDREN;AdjustWindowRect(&r,style,FALSE);
 int width=r.right-r.left,height=r.bottom-r.top;
 frame=CreateWindow(c.lpszClassName,L"Aether Browser   ·   Beta 1.0",style,(avail.left+avail.right-width)/2,(avail.top+avail.bottom-height)/2,width,height,nullptr,nullptr,instance,nullptr);if(!frame)return 2;
 BOOL dark=TRUE;DwmSetWindowAttribute(frame,20,&dark,sizeof dark);
 build();ShowWindow(frame,SW_SHOWNORMAL);MSG m{};
 while(GetMessage(&m,nullptr,0,0)>0){if(IsDialogMessage(frame,&m))continue;TranslateMessage(&m);DispatchMessage(&m);}
 OleUninitialize();CloseHandle(single);return m.wParam;
}
