// The browser frame and its F11 state stay untouched while a site presents media.
HWND presentation=nullptr;
Ref presenting;
void resize();
void leaveMedia(bool requestExit){
 if(!presentation)return;
 auto t=presenting;HWND popup=presentation;presentation=nullptr;presenting.reset();
 if(t&&t->c&&!t->dead){
  if(requestExit&&t->v)t->v->ExecuteScript(L"if(document.fullscreenElement)document.exitFullscreen().catch(()=>{})",nullptr);
  t->c->put_ParentWindow(t->host);
  t->c->NotifyParentWindowPositionChanged();
 }
 DestroyWindow(popup);
 if(!closing){resize();if(t&&t->c&&t->id==active)t->c->MoveFocus(COREWEBVIEW2_MOVE_FOCUS_REASON_PROGRAMMATIC);}
}
LRESULT CALLBACK mediaProc(HWND h,UINT msg,WPARAM w,LPARAM l){
 if(h==presentation){
  if(msg==WM_CLOSE){leaveMedia(true);return 0;}
  if(msg==WM_SIZE&&presenting&&presenting->c){RECT r{};GetClientRect(h,&r);presenting->c->put_Bounds(r);return 0;}
 }
 return DefWindowProc(h,msg,w,l);
}
bool showMedia(Ref t){
 if(!t||!t->c||t->dead||t->retired||locked||closing||recovery||t->id<=0||t->id!=active)return false;
 if(presentation)return presenting==t;
 auto instance=GetModuleHandle(nullptr);
 WNDCLASS wc{};wc.hInstance=instance;wc.lpfnWndProc=mediaProc;wc.lpszClassName=L"AetherPresentation";wc.hbrBackground=(HBRUSH)GetStockObject(BLACK_BRUSH);wc.hCursor=LoadCursor(nullptr,IDC_ARROW);
 if(!RegisterClass(&wc)&&GetLastError()!=ERROR_CLASS_ALREADY_EXISTS)return false;
 MONITORINFO mi{sizeof(mi)};if(!GetMonitorInfo(MonitorFromWindow(win,MONITOR_DEFAULTTONEAREST),&mi))return false;
 RECT r=mi.rcMonitor;
 HWND popup=CreateWindowEx(WS_EX_TOOLWINDOW,wc.lpszClassName,brand,WS_POPUP|WS_CLIPCHILDREN,r.left,r.top,r.right-r.left,r.bottom-r.top,win,nullptr,instance,nullptr);
 if(!popup)return false;
 if(FAILED(t->c->put_ParentWindow(popup))){DestroyWindow(popup);return false;}
 presenting=t;presentation=popup;
 GetClientRect(popup,&r);t->c->put_Bounds(r);t->c->NotifyParentWindowPositionChanged();
 ShowWindow(popup,SW_SHOW);t->c->MoveFocus(COREWEBVIEW2_MOVE_FOCUS_REASON_PROGRAMMATIC);return true;
}
void syncMedia(weak_ptr<Tab> weak){
 auto t=weak.lock();if(!t||!t->v||t->dead||t->retired)return;
 BOOL on=FALSE;if(FAILED(t->v->get_ContainsFullScreenElement(&on)))return;
 if(!on){if(t==presenting)leaveMedia(false);return;}
 if(!showMedia(t))t->v->ExecuteScript(L"document.exitFullscreen().catch(()=>{})",nullptr);
}
