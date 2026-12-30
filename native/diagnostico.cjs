const {chromium}=require('playwright');
const assert=require('node:assert/strict');
const fs=require('fs');
(async()=>{
 const browser=await chromium.launch({executablePath:process.env.CHROME});
 try{
 for(const mode of ['home','private','restore','malformed','missing']){
 const p=await browser.newPage();
 const errors=[];p.on('pageerror',e=>errors.push(e.message));
 await p.route('**/*',route=>route.request().url()==='https://alysson.invalid/index.html'?route.fulfill({status:200,contentType:'text/html; charset=utf-8',body:fs.readFileSync('native/packed.html')}):route.abort());
 await p.addInitScript(mode=>{
  window.messages=[];window.chrome=window.chrome||{};
  window.chrome.webview={postMessage:m=>{
   messages.push(m);
   if(m.cmd==='ready'&&mode!=='missing')setTimeout(()=>{
    let data=mode==='malformed'?{history:'bad',stars:[null],session:[null,7]}:{session:['https://example.org/']};
    window.emit({event:'init',priv:mode==='private',data:{...data,prefs:{restore:mode!=='home'}}});
    window.emit({event:'wall',uri:''});
   },15)
  },addEventListener:(name,fn)=>window.emit=data=>fn({data})};
 },mode);
 await p.goto('https://alysson.invalid/index.html');
 if(mode!=='missing'){
 await p.waitForFunction(()=>messages.some(m=>m.cmd==='painted'),null,{timeout:3500});
 assert.equal(await p.locator('.sel').count(),1);
 assert.equal(await p.evaluate(()=>messages.some(m=>m.cmd==='go')),mode==='restore');
 assert.equal(await p.evaluate(()=>messages.some(m=>m.cmd==='jsError')),false);
 await p.evaluate(()=>page('settings'));await p.click('text=Abrir logs.txt');
 }else{
 await p.click('text=Abrir log');assert.equal(await p.evaluate(()=>messages.some(m=>m.cmd==='painted')),false);
 }
 assert(await p.evaluate(()=>messages.some(m=>m.cmd==='log')));
 assert.deepEqual(errors,[]);
 await p.evaluate(()=>window.dispatchEvent(new ErrorEvent('error',{lineno:29,colno:4,error:new TypeError('not-logged')})));
 assert.deepEqual(await p.evaluate(()=>messages.at(-1)),{cmd:'jsError',line:29,col:4,kind:1});
 console.log('OK',mode);await p.close();
 }
 }finally{await browser.close()}
})().catch(e=>{console.error(e);process.exitCode=1});
