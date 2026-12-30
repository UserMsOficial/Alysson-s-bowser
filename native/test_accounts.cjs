const { chromium }=require('playwright'),assert=require('node:assert/strict')
;(async()=>{
 const b=await chromium.launch({executablePath:process.env.CHROME})
 try{
  const p=await b.newPage({viewport:{width:1280,height:768}})
  const errors=[]
  p.on('pageerror',e=>errors.push(e.message))
  p.setDefaultTimeout(3500)
  await p.addInitScript(()=>{
   window.messages=[];window.chrome=window.chrome||{}
   window.chrome.webview={postMessage:m=>{
    messages.push(m)
    if(m.cmd==='ready')setTimeout(()=>emit({event:'init',data:{},priv:false,accounts:{active:'default',items:[
      {name:'Principal',id:'default',color:0,protected:true},
      {name:'Trabalho',id:'aa',color:1,protected:false}
    ]}}),1)
   },addEventListener:(k,f)=>window.emit=data=>f({data})}
  })
  await p.goto('file://'+process.cwd()+'/native/packed.html')
  const click=name=>p.locator('#accounts').getByRole('button',{name}).first().click()
  const last=()=>p.evaluate(()=>messages.filter(m=>m.cmd==='accounts').at(-1))
  await p.click('#identity')
  await p.screenshot({path:'build/accounts.png'})
  await click('Criar conta local');await click('Criar')
  assert.equal(await last(),undefined)
  await p.fill('#accountName','  Casa  ');await click('Roxo')
  await p.locator('#accounts input[type=file]').setInputFiles('native/mark.png')
  await p.waitForSelector('.accountPreview img')
  await click('Criar')
  const create=await last()
  assert.equal(create.name,'Casa');assert.equal(create.color,2);assert.match(create.photo,/^data:image\/jpeg;base64,/)
  await p.evaluate(()=>emit({event:'accounts',accounts:{active:'default',items:[...localAccounts.items,{name:'<img onerror=alert(1)>',id:'bb',color:2}]}}))
  assert.equal(await p.locator('#accounts img').count(),0)
  await click('Editar');await p.fill('#accountName','Meu perfil');await click('Salvar');assert.equal((await last()).op,'edit')
  await click('Voltar');await click('Alterar senha');await click('Continuar')
  assert.deepEqual(await last(),{cmd:'accounts',op:'password'})
  await click('Voltar');await click('Bloquear');await click('Bloquear');assert.equal((await last()).op,'lock')
  await click('Voltar');await click('Trabalho');await click('Continuar')
  assert.deepEqual(await last(),{cmd:'accounts',op:'switch',target:'aa'})
  await click('Voltar');await click('Entrar como visitante');await click('Continuar');assert.equal((await last()).op,'guest')
  await p.keyboard.press('Escape');await p.waitForSelector('#accounts',{state:'hidden'})
  await p.evaluate(()=>add('https://example.com'))
  await p.click('#identity')
  assert.equal(await p.evaluate(()=>messages.filter(m=>m.cmd==='layout').at(-1).active),-3)
  await click('Identidades desta aba');await p.locator('#rail button').nth(2).click()
  assert.equal(await p.evaluate(()=>cur().space),2)
  await p.evaluate(()=>{page('settings');selectLanguage('en')})
  await p.getByText('Manage accounts').first().click()
  await click('Create local account')
  await p.screenshot({path:'build/new-account.png'})
  await p.evaluate(()=>emit({event:'update',state:'available',required:true,offer:{build:99,notes:['Test']}}))
  assert(!await p.isVisible('#accounts'));assert(await p.isVisible('#gate'))
  assert.deepEqual(errors,[])
  console.log('OK: local account control, photo, safe names, switch, guest, lock, legacy sessions and update prompt')
 }finally{await b.close()}
})().catch(e=>{console.error(e);process.exitCode=1})
