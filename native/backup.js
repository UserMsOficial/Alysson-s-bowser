function backupOptions(){
 return '<div class="line"><div class="grow">'+L('Backup com senha','Encrypted backup')+'<div class="sub">'+L('Favoritos e histórico desta conta. Sem senhas ou cookies.','Bookmarks and history from this account. No passwords or cookies.')+'</div></div><button onclick="backupDialog()">'+L('Criar backup','Back up')+'</button><button onclick="post(&quot;backupRead&quot;)">'+L('Restaurar','Restore')+'</button></div>'
}
async function backupCrypto(password,file){
 if(password.length<12||password.length>256)throw Error()
 const decode=file?Uint8Array.from(atob(file.slice(8)),c=>c.charCodeAt(0)):null
 if(file&&(!file.startsWith('AETHER1.')||decode.length<45))throw Error()
 const header=decode?decode.slice(0,28):crypto.getRandomValues(new Uint8Array(28))
 const encoder=new TextEncoder(),bytes=encoder.encode(password)
 const seed=await crypto.subtle.importKey('raw',bytes,'PBKDF2',false,['deriveKey'])
 bytes.fill(0)
 const key=await crypto.subtle.deriveKey({name:'PBKDF2',hash:'SHA-256',salt:header.slice(0,16),iterations:600000},seed,{name:'AES-GCM',length:256},false,['encrypt','decrypt'])
 const params={name:'AES-GCM',iv:header.slice(16),additionalData:encoder.encode('AETHER1.')}
 if(file){
  const plain=await crypto.subtle.decrypt(params,key,decode.subarray(28))
  return JSON.parse(new TextDecoder().decode(plain))
 }
 const plain=encoder.encode(JSON.stringify({stars,history:prefs.noHistory||prefs.clearExit?[]:historyRows.filter(x=>recordable(x.url))}))
 if(plain.length>16*1024*1024)throw Error()
 const data=new Uint8Array(await crypto.subtle.encrypt(params,key,plain));plain.fill(0)
 let result=String.fromCharCode(...header)
 for(let i=0;i<data.length;i+=16384)result+=String.fromCharCode(...data.subarray(i,i+16384))
 return 'AETHER1.'+btoa(result)
}
function mergeBackup(data){
 function merge(current,rows,max,history){
  if(!Array.isArray(rows)||rows.length>max)throw Error()
  const known=new Set(current.map(x=>x.url)),out=current.slice()
  for(const item of rows){
   if(out.length>=max)break
   if(!item||known.has(item.url)||!(history?recordable(item.url):validLink(item.url)))continue
   const row={url:item.url,title:String(item.title||item.url).slice(0,200)}
   if(history)row.date=Number.isSafeInteger(item.date)&&item.date>0&&item.date<=Date.now()?item.date:Date.now()
   known.add(row.url);out.push(row)
  }
  return out
 }
 const marks=merge(stars,data.stars,5000,false)
 const rows=prefs.noHistory||prefs.clearExit?historyRows:merge(historyRows,data.history,2000,true).sort((a,b)=>b.date-a.date)
 if(new Blob([JSON.stringify([marks,rows])]).size>15000000)throw Error()
 stars=marks;historyRows=rows;persist()
}
function backupDialog(file){
 if(priv||document.querySelector('#backupDialog'))return
 const box=document.createElement('dialog');box.id='backupDialog'
 box.innerHTML='<form><h2>'+L('Backup com senha','Encrypted backup')+'</h2><p>'+ (file?L('Adicionar favoritos e histórico sem substituir os atuais.','Merge bookmarks and history with this account.'):L('Use 12 caracteres ou mais. Não há recuperação da senha.','Use 12 or more characters. Lost passwords cannot be recovered.'))+'</p><label>'+L('Senha','Password')+'<input type="password" autocomplete="new-password" required minlength="12" maxlength="256"></label>'+(file?'':'<label>'+L('Confirme','Confirm')+'<input type="password" autocomplete="new-password" required maxlength="256"></label>')+'<p role="alert"></p><button type="button">'+L('Cancelar','Cancel')+'</button><button class="primary">'+(file?L('Restaurar','Restore'):L('Salvar','Save'))+'</button></form>'
 document.body.append(box)
 const form=box.firstChild,submit=form.lastChild
 form.querySelector('button').onclick=()=>box.close()
 box.onclose=()=>{form.reset();box.remove();layout()}
 form.onsubmit=async e=>{
  e.preventDefault()
  if(submit.disabled)return
  const [first,second]=form.querySelectorAll('input'),note=form.querySelector('p[role]')
  if(second&&second.value!==first.value){note.textContent=L('As senhas não conferem.','Passwords do not match.');return}
  submit.disabled=true
  try{
   const task=backupCrypto(first.value,file);form.reset()
   const data=await task
   if(!box.open||priv)return
   if(file){mergeBackup(data);toast(L('Backup restaurado.','Backup restored.'))}
   else post('backupWrite',{data})
   box.close()
  }catch{note.textContent=L('Confira a senha e o arquivo.','Check the password and file.')}
  finally{submit.disabled=false}
 }
 box.showModal();layout()
}
