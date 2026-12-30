#include <propsys.h>
#include <objectarray.h>
UINT taskMessage=RegisterWindowMessageW(L"Aether.Browser.Action");
UINT toolbarMessage=RegisterWindowMessageW(L"TaskbarButtonCreated");
int startAction=0;
Ptr<ITaskbarList3> taskbar;
void shellAction(int n){
 if(locked||recovery||n<1||n>5)return;
 if(!painted){startAction=n;return;}
 send({{"event","windows"},{"action",n}});
}
void jumpList(){
 if(priv||recovery)return;
 Ptr<ICustomDestinationList> list;Ptr<IObjectCollection> tasks;
 if(FAILED(CoCreateInstance(CLSID_DestinationList,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&list)))||
 FAILED(CoCreateInstance(CLSID_EnumerableObjectCollection,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&tasks))))return;
 list->SetAppID(appId);UINT n=0;Ptr<IObjectArray> removed;
 if(FAILED(list->BeginList(&n,IID_PPV_ARGS(&removed))))return;
 const PROPERTYKEY title={{0xf29f85e0,0x4ff9,0x1068,{0xab,0x91,0x08,0x00,0x2b,0x27,0xb3,0xd9}},2};
 const wchar_t* labels[]={english?L"New tab":L"Nova aba",english?L"Private window":L"Janela privada",english?L"News":L"Notícias",english?L"Timeline":L"Linha do tempo"};
 const wchar_t* args[]={L"--newtab",L"--private",L"--news",L"--timeline"};
 for(int i=0;i<4;i++){
  Ptr<IShellLinkW> link;Ptr<IPropertyStore> props;
  if(FAILED(CoCreateInstance(CLSID_ShellLink,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&link)))||FAILED(link->QueryInterface(IID_PPV_ARGS(&props))))continue;
  link->SetPath(exe.c_str());link->SetArguments(args[i]);link->SetDescription(labels[i]);link->SetIconLocation(exe.c_str(),0);
  PROPVARIANT text{};text.vt=VT_LPWSTR;text.pwszVal=const_cast<LPWSTR>(labels[i]);
  if(SUCCEEDED(props->SetValue(title,text))&&SUCCEEDED(props->Commit()))tasks->AddObject(link.Get());
 }
 if(FAILED(list->AddUserTasks(tasks.Get()))||FAILED(list->CommitList()))list->AbortList();
}
void thumbnails(){
 if(priv||recovery)return;
 taskbar.Reset();
 if(FAILED(CoCreateInstance(CLSID_TaskbarList,nullptr,CLSCTX_INPROC_SERVER,IID_PPV_ARGS(&taskbar)))||FAILED(taskbar->HrInit()))return;
 THUMBBUTTON buttons[3]{};
 const wchar_t* labels[]={english?L"New tab":L"Nova aba",english?L"New private window":L"Janela privada",english?L"News":L"Notícias"};
 SHSTOCKICONID icons[]={SIID_DOCNOASSOC,SIID_LOCK,SIID_WORLD};
 for(int i=0;i<3;i++){
  auto& b=buttons[i];b.iId=800+i;b.dwMask=THB_ICON|THB_TOOLTIP|THB_FLAGS;b.dwFlags=THBF_DISMISSONCLICK;
  SHSTOCKICONINFO info{sizeof(info)};SHGetStockIconInfo(icons[i],SHGSI_ICON|SHGSI_SMALLICON,&info);b.hIcon=info.hIcon;
  lstrcpynW(b.szTip,labels[i],260);
 }
 taskbar->ThumbBarAddButtons(win,3,buttons);
 for(auto&b:buttons)if(b.hIcon)DestroyIcon(b.hIcon);
}
