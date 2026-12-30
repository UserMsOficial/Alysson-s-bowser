// Offline, built-in catalog. No remote script or arbitrary path is accepted.
void catalogInstall(int index){
 if(priv||!profile||index<0||index>1)return;
 string title=index?"Aether • Contrast":"Aether • Reading Time";
 if(duplicate(title,"")){toast(english?"Already installed.":"Extensão já instalada.");return;}
 auto temp=make_shared<ImportFolder>();auto parent=base/L"ManagedExtensions";fs::create_directories(parent);
 auto dir=updates::uniquePath(parent);if(!fs::create_directory(dir))return;
 temp->root=dir;auto files=dir/L"files";fs::create_directory(files);
 J manifest={{"manifest_version",3},{"name",title},{"version","1.0"},{"author","Aether Browser"}};
 J rule={{"matches",J::array({"https://*/*","http://*/*"})},{"run_at","document_idle"}};
 if(index){
  rule["css"]=J::array({"contrast.css"});
  ofstream(files/L"contrast.css")<<"article p, main p {line-height:1.8 !important;letter-spacing:.025em !important;} article a,main a{text-decoration:underline!important;} :focus-visible{outline:3px solid #128888!important;outline-offset:3px!important}";
 }else{
  rule["js"]=J::array({"reading.js"});
  ofstream(files/L"reading.js")<<R"JS((()=>{const a=document.querySelector('article'),h=a?.querySelector('h1');if(!h)return;const n=a.innerText.trim().split(/\s+/).length;if(n<160)return;const s=document.createElement('small');s.style.cssText='display:block;margin:8px 0;font:500 14px system-ui';s.textContent='◷ '+Math.ceil(n/220)+' min';h.after(s)})())JS";
 }
 manifest["content_scripts"]=J::array({rule});
 if(!writeJson(files/L"manifest.json",manifest))return;
 offerExtension(files,temp,"",true);
}
