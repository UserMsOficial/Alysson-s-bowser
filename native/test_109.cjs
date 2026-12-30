const {chromium}=require('playwright'),assert=require('node:assert/strict'),fs=require('fs')
;(async()=>{
 const b=await chromium.launch({executablePath:process.env.CHROME})
 try{
 const p=await b.newPage({viewport:{width:1365,height:768}})
 const errors=[]
 p.on('pageerror',e=>{errors.push(e.message);console.error(e.message)})
 p.setDefaultTimeout(4000)
 await p.addInitScript(()=>{
  window.messages=[];window.chrome=window.chrome||{};window.chrome.webview={postMessage:m=>{messages.push(m);if(m.cmd==='ready')setTimeout(()=>window.emit({event:'init',data:{},english:false,osEnglish:false,arch:'ARM64',priv:false}),1)},addEventListener:(k,f)=>window.emit=data=>f({data})}
 })
 await p.goto('file://'+process.cwd()+'/native/packed.html')
 await p.waitForSelector('#query')
 await p.evaluate(()=>menu())
 await p.getByText('Desempenho',{exact:false}).first().click()
 const sample={event:'tasks',total:17179869184,bytes:2576980378,sleeping:3,list:[{pid:22,kind:-1,ram:123456}]}
 await p.evaluate(data=>emit(data),sample)
 assert.equal(await p.innerText('#used'),'2,4 GB')
 await p.check('#target')
 await p.locator('#budget').press('ArrowRight')
 await p.selectOption('#upload','512')
 await p.selectOption('#limit','2048')
 assert.deepEqual(await p.evaluate(()=>[prefs.ramMB,prefs.limit,prefs.upload]),[2304,2048,512])
 await p.getByText('Suspender agora').click()
 assert(await p.evaluate(()=>messages.some(m=>m.cmd==='optimize')))
 await p.evaluate(()=>main.scrollTop=0)
 await p.screenshot({path:'build/109.png'})
 await p.uncheck('#target')
 assert.equal(await p.evaluate(()=>prefs.ramMB),0)
 await p.evaluate(()=>{page('settings');selectLanguage('en')})
 await p.getByText('Open panel',{exact:false}).first().click()
 assert.equal(await p.innerText('main h2'),'Performance')
 await p.evaluate(()=>add())
 assert(!await p.evaluate(()=>document.querySelector('#usage')!==null))
 assert.deepEqual(errors,[])
 console.log('OK: RAM, network, optimization, navigation, labels')
 }finally{await b.close()}
})().catch(e=>{console.error(e);process.exitCode=1})
