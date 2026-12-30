function shieldOptions(check){
 return `<h3>Aether Shield</h3>
 ${check('shield',L('Bloquear anúncios e rastreadores','Block ads and trackers'),L('Recarregue as abas após alterar os filtros.','Reload tabs after changing filters.'))}
 <div class="line">${L('Proteção','Protection')}<select id="shieldLevel" onchange="configure('rigorous',this.value==='strict');settings()"><option value="normal">${L('Padrão','Standard')}</option><option value="strict" ${prefs.rigorous?'selected':''}>${L('Rigoroso','Strict')}</option></select></div>
 <div class="sub">${L('Rigoroso inclui mais filtros visuais e restringe cookies de terceiros. Alguns sites podem falhar.','Strict adds cosmetic rules and restricts third-party cookies. Some sites may break.')}</div>
 <div id="stats" class="sub"></div>
 ${check('cleanLinks',L('Limpar links','Clean links'),L('Remove utm_*, fbclid e outros identificadores.','Remove utm_*, fbclid and other IDs.'))}
 ${check('httpsFirst',L('Preferir HTTPS','Prefer HTTPS'),L('Para endereços públicos e links compatíveis.','For public addresses and supported links.'))}
 ${prefs.rigorous?'':check('thirdCookies',L('Restringir cookies de terceiros','Restrict third-party cookies'),L('Requer um WebView2 compatível.','Requires a compatible WebView2 runtime.'))}
 ${check('rtc',L('Restringir IP local no WebRTC','Restrict local IP in WebRTC'),L('Vale para todos os sites. Reinicie para aplicar.','Applies to all sites. Restart to apply.'))}
 <details id="filterLists"><summary>${L('Listas de filtros','Filter lists')}</summary>
 ${['easylist','easyprivacy','portuguese'].map((key,i)=>check(key,['EasyList','EasyPrivacy','EasyList Portuguese'][i],'<span id="list-'+key+'"></span>')).join('')}
 ${priv?'':check('autoLists',L('Atualizar automaticamente','Automatic updates'),L('Uma vez por dia, sem enviar seu histórico.','Once a day. No history is sent.'))+'<button class="soft" id="refreshFilters" onclick="post(\'refreshLists\')">'+L('Atualizar listas','Update lists')+'</button>'}
 <p class="sub">The EasyList authors · CC BY-SA 3.0</p></details>
 <details><summary>${L('Filtros e exceções','Filters and exceptions')}</summary>
 <p>${L('Bloquear domínios, um por linha','Block domains, one per line')}</p><textarea id="myFilters" maxlength="64000" onchange="configure('filters',this.value)">${esc(prefs.filters||'')}</textarea>
 <label>${L('Importar TXT · domínios, hosts ou ||domínio^','Import TXT · domains, hosts or ||domain^')}<input type="file" accept=".txt" id="importFilters" onchange="readFilters(this)"></label>
 <p>${L('Desativar nestes sites','Disable on these sites')}</p><textarea maxlength="64000" onchange="configure('allow',this.value)">${esc(prefs.allow||'')}</textarea></details>`
}
function listStatus(m){
 for(const row of m.lists||[]){
  const el=document.getElementById('list-'+row.key)
  if(el)el.textContent=row.version.slice(0,4)+'-'+row.version.slice(4,6)+'-'+row.version.slice(6,8)+' · '+Number(row.count).toLocaleString() + L(' entradas',' entries')
 }
 let b=$('#refreshFilters')
 if(b){b.disabled=m.busy;b.textContent=m.busy?L('Atualizando…','Updating…'):L('Atualizar listas','Update lists')}
}
async function readFilters(input){
 const file=input.files[0];if(!file)return
 try{
  if(file.size>2000000)throw Error()
  const hosts=new Set(String(prefs.filters||'').split(/\s+/).filter(Boolean))
  const before=hosts.size
  for(let line of (await file.text()).split(/\r?\n/)){
   line=line.trim().toLowerCase().replace(/^(?:0\.0\.0\.0|127\.0\.0\.1)\s+/,'').replace(/^\|\|([\w.-]+)\^$/,'$1')
   if(line.length<=253&&/^(?:[a-z0-9-]+\.)+[a-z]{2,63}$/.test(line))hosts.add(line)
  }
  const value=[...hosts].join('\n')
  if(value.length>64000||!input.isConnected)throw Error()
  $('#myFilters').value=value;configure('filters',value)
  toast((hosts.size-before)+L(' domínios adicionados.',' domains added.'))
 }catch{toast(L('Falha na importação. Limite de 64 mil caracteres nas regras.','Import failed. Rules are limited to 64,000 characters.'))}
 input.value=''
}
function shieldBreakdown(t){
 const list=$('#shieldBreakdown');if(!list)return
 list.replaceChildren()
 for(const [host,n] of Object.entries(t.domains||{}).sort((a,b)=>b[1]-a[1])){
  const item=document.createElement('div');item.className='row'
  const text=document.createElement('span');text.className='grow clip';text.textContent=host
  item.append(text,document.createTextNode(String(n)));list.append(item)
 }
 if(!list.children.length)list.textContent=L('Nenhuma requisição bloqueada.','No requests blocked.')
}
function shieldReport(t){
 const h=hostOf(t.url)
 const text='Aether Shield · '+h+'\n'+(prefs.rigorous?'Rigoroso':'Padrão')+'\n'+Object.keys(t.domains||{}).join('\n')
 const d=document.createElement('dialog');d.className='report'
 const title=document.createElement('h3');title.textContent=L('Este site não funcionou','This site did not work')
 const hint=document.createElement('p');hint.textContent=L('Revise os domínios. Ao continuar, o texto será enviado ao GitHub. Você decide se publica.','Review the domains. Continuing sends this text to GitHub. You choose whether to publish it.')
 const area=document.createElement('textarea');area.value=text.slice(0,1100)
 const open=document.createElement('button');open.className='primary';open.textContent=L('Revisar no GitHub','Review on GitHub')
 open.onclick=()=>{d.close();add('https://github.com/UserMsOficial/Alysson-s-bowser/issues/new?title='+encodeURIComponent('Aether Shield')+'&body='+encodeURIComponent(area.value.slice(0,1100)),'web',true,t.space===4?4:0)}
 const cancel=document.createElement('button');cancel.textContent=L('Cancelar','Cancel');cancel.onclick=()=>d.close()
 d.append(title,hint,area,cancel,open);document.body.append(d);d.onclose=()=>d.remove();d.showModal()
}
