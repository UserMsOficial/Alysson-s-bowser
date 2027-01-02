const {chromium}=require('playwright'),assert=require('node:assert/strict'),fs=require('fs')
;(async()=>{
 const b=await chromium.launch({executablePath:process.env.CHROME})
 try{
 const p=await b.newPage({viewport:{width:1365,height:768}})
 const errors=[]
 p.on('pageerror',e=>{errors.push(e.message);console.error(e.message)})
 p.setDefaultTimeout(4000)
 await p.addInitScript(()=>{
  window.messages=[];window.chrome=window.chrome||{};window.chrome.webview={postMessage:m=>{messages.push(m);if(m.cmd==='ready')setTimeout(()=>window.emit({event:'init',data:{},english:true,osEnglish:true,arch:'ARM64',priv:false}),1)},addEventListener:(k,f)=>window.emit=data=>f({data})}
 })
 await p.goto('file://'+process.cwd()+'/native/packed.html')
 await p.waitForSelector('#query')
 assert.equal(await p.evaluate(()=>messages.some(m=>m.cmd==='news')),false)
 await p.evaluate(()=>{page('news');add();emit({event:'news',en:true,xml:'<rss/>'})})
 assert(await p.evaluate(()=>!newsCache&&messages.filter(m=>m.cmd==='news').length===1))
 await p.evaluate(()=>{
  const t=add('https://test.example/');add()
  window.kept=strip.lastChild
  emit({event:'tab',id:t.id,title:'example',url:t.url})
  emit({event:'idle',id:t.id})
 })
 assert(await p.evaluate(()=>kept===strip.lastChild&&messages.some(m=>m.cmd==='discard')))
 await p.evaluate(()=>emit({event:'discarded',id:tabs.at(-2).id}))
 await p.click('.discarded')
 assert(await p.evaluate(()=>cur().live&&!cur().discarded))
 await p.evaluate(()=>tabSearch())
 await p.fill('#rail input','performance')
 await p.press('#rail input','Enter')
 assert.equal(await p.evaluate(()=>cur().type),'performance')
 await p.evaluate(()=>{page('settings');stars=[{url:'https://private.example/',title:'Secret title'}];historyRows=[{url:'https://history.example/',date:42}]})
 await p.getByText('Back up',{exact:true}).click()
 await p.locator('#backupDialog input').first().fill('a test password')
 await p.locator('#backupDialog input').last().fill('a test password')
 await p.click('#backupDialog .primary')
 await p.waitForFunction(()=>messages.some(m=>m.cmd==='backupWrite'))
 assert(await p.evaluate(async()=>{
  const file=messages.find(m=>m.cmd==='backupWrite').data
  if(file.includes('private.example')||!file.startsWith('AETHER1.'))return false
  try{await backupCrypto('wrong password',file);return false}catch{}
  try{await backupCrypto('a test password',file.slice(0,57)+(file[57]==='A'?'B':'A')+file.slice(58));return false}catch{}
  stars=[];historyRows=[];const data=await backupCrypto('a test password',file)
  mergeBackup(data);mergeBackup(data)
  return stars.length===1&&stars[0].title==='Secret title'&&historyRows[0].date===42
 }))
 assert.deepEqual(errors,[])
 console.log('OK: on-demand news, incremental tabs, discard, commands and authenticated backup')
 }finally{await b.close()}
})().catch(e=>{console.error(e);process.exit(1)})
