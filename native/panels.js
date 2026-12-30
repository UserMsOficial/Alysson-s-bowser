function tabGlyph(type){
 const shape={
 performance:"M3 18a10 10 0 1 1 18 0M12 14l6-6M4 18h16",
 settings:'M4 6h16M4 12h16M4 18h16M9 4v4m6 2v4m-7 2v4',
 history:'M3 11a9 9 0 1 1 2 7M3 5v6h6m3-4v6l4 2',
 jobs:'M12 3v12m-5-5 5 5 5-5M4 15v5h16v-5',
 stars:'M12 2l3 7 7 1-5 5 1 7-6-4-6 4 1-7-5-5 7-1z',
 home:'M3 10l9-8 9 8v11h-6v-7H9v7H3z',
 extensions:'M4 9h5V6a3 3 0 0 1 6 0v3h5v4a3 3 0 1 0 0 6v2H4v-5a3 3 0 1 0 0-6z',
 news:'M4 4h16v16H4zM8 8h8m-8 4h8m-8 4h4',
 timeline:'M6 3v18M3 7h6m-6 9h6m3-9h9m-9 9h7',
 about:'M12 3a9 9 0 1 1 0 18 9 9 0 1 1 0-18M12 11v6m0-10v.5'
 }[type]
 return shape?'<svg class="favicon" aria-hidden="true" viewBox="0 0 24 24" fill="none" stroke="currentColor" stroke-width="1.9" stroke-linecap="round" stroke-linejoin="round"><path d="'+shape+'"/></svg>':'<i class="dot"></i>'
}
function fileGlyph(s){
 const name=s.path.split(/[\\/]/).pop(),suffix=name.split('.').pop().toUpperCase()
 if(/^aether.*\.exe$/i.test(name))return '<img class="fileGlyph" alt="" src="'+$('.mark').src+'">'
 if(s.bmp&&/^[a-z0-9+/]+=*$/i.test(s.bmp))return '<img class="fileGlyph" alt="" src="data:image/bmp;base64,'+s.bmp+'">'
 return '<span class="fileGlyph">'+esc(suffix.slice(0,4))+'</span>'
}
function extensionCard(s,i){
 const store=/^[a-p]{32}$/.test(s.store||'')
 const icon=s.png&&/^[a-z0-9+/]+=*$/i.test(s.png)?'<img src="data:image/png;base64,'+s.png+'" alt="">':tabGlyph('extensions')
 return '<article class="addon"><div class="row"><div class="addonIcon">'+icon+'</div><div class="grow"><strong>'+esc(s.name)+'</strong><small>'+esc(s.version||'')+' · '+(store?'Chrome Web Store':s.builtin?'Aether Browser':L('Local','Local'))+'</small></div><button role="switch" aria-checked="'+!!s.on+'" onclick="extension('+i+',false)">'+(s.on?L('Desativar','Disable'):L('Ativar','Enable'))+'</button></div><p>'+esc(s.description||'')+'</p><details><summary>'+L('Permissões e detalhes','Permissions and details')+'</summary><p>ID · '+esc(s.id)+'</p><pre>'+esc(s.permissions||L('Sem informações de permissões.','Permission details unavailable.'))+'</pre></details><div class="row">'+(store?'<button onclick="add(\'https://chromewebstore.google.com/detail/'+s.store+'\')">'+L('Ver na loja','View in store')+' ↗</button>':'')+'<button onclick="extension('+i+',true)">'+L('Remover','Remove')+'</button></div></article>'
}
function suggestions(e){
 const raw=addr.value,term=raw.toLowerCase().trim(),r=$('#rail')
 choice=-1;matches=[]
 const candidates=[],seen=new Set()
 if(!priv&&!(cur().space>=4)&&term)for(const row of [...historyRows,...stars]){
  if(seen.has(row.url)||!recordable(row.url)||!/^https?:\/\//i.test(row.url))continue
  seen.add(row.url)
  const full=row.url.toLowerCase(),title=String(row.title||'').toLowerCase()
  if(!full.includes(term)&&!title.includes(term))continue
  let value=row.url.replace(/^https?:\/\//i,'').replace(/\/$/,'')
  if(!term.startsWith('w'))value=value.replace(/^www\./i,'')
  if(/^https?:/i.test(term))value=row.url
  let rank=value.toLowerCase().startsWith(term)?0:title.startsWith(term)?1:2
  candidates.push({...row,value,rank})
 }
 matches=candidates.sort((a,b)=>a.rank-b.rank).slice(0,6)
 const best=matches[0]
 if(best?.rank===0&&e?.inputType==='insertText'&&!e.isComposing&&addr.selectionStart===raw.length&&term===raw.toLowerCase()&&best.value.length>raw.length&&!/[?#@]/.test(best.value)&&!/^http:\/\//i.test(best.url)){
  addr.value=raw+best.value.slice(raw.length);addr.setSelectionRange(raw.length,addr.value.length)
 }
 r.replaceChildren();panel=matches.length?'suggest':'';r.hidden=!panel
 for(const row of matches){
  const b=document.createElement('button');b.className='hint'
  b.textContent=(row.title||'Página')+'　·　'+row.url;siteIcon(b,row.url)
  const open=tabs.find(t=>t.id!==selected&&t.url===row.url&&(t.space||0)===(cur().space||0))
  if(open){const tag=document.createElement('span');tag.className='switchTab';tag.textContent=L('Alternar para aba','Switch to tab');b.prepend(tag)}
  b.onmousedown=e=>{e.preventDefault();open?select(open.id):go(row.url)};r.append(b)
 }
 layout()
}
function recentJobs(){
 const rail=$('#rail');rail.hidden=false
 rail.innerHTML='<b class="grow">'+names.jobs+'</b><button onclick="post(\'folder\')">'+L('Escolher pasta','Choose folder')+'</button><button onclick="page(\'jobs\')">'+L('Expandir','Show more')+' ↗</button><button onclick="select(selected)">×</button>'
 for(const s of jobs.slice(-5).reverse()){
  const id=Number(s.id);if(!Number.isSafeInteger(id))continue
  const row=document.createElement('div');row.className='row hint'
  row.innerHTML=fileGlyph(s)+'<div class="grow clip">'+esc(s.path.split(/[\\/]/).pop())+'<small style="display:block">'+esc(s.state)+'</small></div>'
  const b=document.createElement('button')
  b.textContent=s.can?L('Retomar','Resume'):L('Pasta','Folder');b.onclick=()=>job(id,s.can?1:3)
  if(s.state!=='Bloqueado'&&!s.extension)row.append(b)
  rail.append(row)
 }
 layout()
}
