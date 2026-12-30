const {chromium}=require('playwright');
(async()=>{
const b=await chromium.launch({executablePath:process.env.CHROME});
const p=await b.newPage({viewport:{width:1180,height:750}});
p.on('pageerror',err=>{console.log('ERROR',err.message);process.exitCode=1});
await p.addInitScript(()=>{window.messages=[];window.chrome=window.chrome||{};window.chrome.webview={postMessage:m=>{messages.push(m);if(m.cmd==='ready')setTimeout(()=>window.emit({event:'init',data:{},priv:false}),1)},addEventListener:(k,f)=>window.emit=data=>f({data})}});
await p.goto('file://'+process.cwd()+'/native/packed.html');await p.waitForTimeout(450);
await p.screenshot({path:'build/home.png'});
await p.click('text=Personalizar',{timeout:1500});await p.waitForTimeout(280);await p.screenshot({path:'build/settings.png'});
await p.evaluate(()=>{menu();page('extensions');page('jobs');page('history');page('stars');add();go('teste & café');emit({event:'tab',id:selected,url:'https://example.org',title:'<b>Teste</b>',visit:true});favorite();page('history');page('jobs');emit({event:'jobs',items:[{id:0,path:'test',url:'https://example.org',n:300,total:5000,state:'Baixando'}]});menu();configure('assistant',true);chat();chat();});console.log(await p.evaluate(()=>messages.filter(m=>['go','chat'].includes(m.cmd))));await b.close()
})().catch(e=>{console.error(e);process.exit(1)})
