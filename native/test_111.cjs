const {chromium}=require('playwright'),assert=require('node:assert/strict')
;(async()=>{
 const b=await chromium.launch({executablePath:process.env.CHROME})
 try{
  const p=await b.newPage()
  const errors=[]
  p.on('pageerror',e=>errors.push(e.message))
  p.setDefaultTimeout(4000)
  await p.addInitScript(()=>{
   window.messages=[];window.chrome=window.chrome||{}
   const unsafe='https://id.example/callback?code=SECRET'
   window.chrome.webview={postMessage:m=>{
    messages.push(m)
    if(m.cmd==='ready')setTimeout(()=>emit({event:'init',data:{history:[{url:unsafe}],session:[unsafe,'https://work.example/'],workspace:[{space:1},{space:2,pin:true}]},priv:false}),1)
   },addEventListener:(k,f)=>window.emit=data=>f({data})}
  })
  await p.goto('file://'+process.cwd()+'/native/packed.html')
  await p.waitForFunction(()=>ready)
  assert(await p.evaluate(()=>prefs.thirdCookies&&cur().space===2&&cur().url==='https://work.example/'&&historyRows.length===0))
  assert(await p.evaluate(()=>{
   for(let path of ['?code=SECRET','#access_token=SECRET','?%74oken=SECRET','/password-reset/SECRET','?next=%3Fid_token%3DSECRET','?X-Amz-Signature=SECRET']){
    const url='https://login.example/'+path
    add(url);emit({event:'tab',visit:true,id:selected,title:'Callback',url});favorite();persist()
    if(!messages.some(x=>x.cmd==='go'&&x.url===url)||JSON.stringify(messages.at(-1).data).includes('SECRET'))return false
    closeTab(selected)
   }
   return !closed.length&&!stars.length&&!historyRows.length&&recordable('https://www.youtube.com/watch?v=test')
  }))
  await p.evaluate(()=>menu())
  await p.getByText('Nova aba isolada',{exact:false}).first().click()
  assert(await p.evaluate(()=>{
   go('https://secure.example/');emit({event:'tab',visit:true,id:selected,title:'Secure',url:cur().url});persist()
   return cur().space===4&&!JSON.stringify(messages.at(-1).data).includes('secure.example')
  }))
  assert(await p.evaluate(()=>{
   configure('noHistory',true);add('https://only-memory.example/');persist()
   let out=messages.at(-1).data;return !out.session.length&&!out.workspace.length
  }))
  assert(await p.evaluate(()=>{
   const count=messages.filter(m=>m.cmd==='go').length
   go('Bearer SECRET');go('password=SECRET');configure('httpsOnly',true);go('http://localhost:8080/')
   return messages.filter(m=>m.cmd==='go').length===count
  }))
  assert.deepEqual(errors,[])
  console.log('OK: session, sensitive URLs, isolated tab, HTTPS, search and history privacy')
 }finally{await b.close()}
})().catch(e=>{console.error(e);process.exitCode=1})
