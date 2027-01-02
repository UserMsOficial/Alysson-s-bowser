const providers={Google:'https://www.google.com/search?q=',DuckDuckGo:'https://duckduckgo.com/?q=',Bing:'https://www.bing.com/search?q=',Brave:'https://search.brave.com/search?q='};
function searchUrl(term){return (Object.hasOwn(providers,prefs.engine)?providers[prefs.engine]:providers.Google)+encodeURIComponent(term)}
function addressLabel(){return (englishUI?'Search with ':'Pesquisar com ')+(Object.hasOwn(providers,prefs.engine)?prefs.engine:'Google')+(englishUI?' or enter address':' ou digitar endereço')}
const light=matchMedia('(prefers-color-scheme: light)');
light.addEventListener('change',()=>{if(ready)theme()});
const normalize=s=>String(s).normalize('NFD').replace(/\p{Diacritic}/gu,'').toLowerCase().replace(/[^a-z0-9]+/g,' ').trim();
const aliases=['senha login credenciais password','escuro claro tema modo windows aparencia','motor busca pesquisa buscador google duckduckgo bing brave','cookies permissao permissoes site dominio','rastreadores bloqueador anuncios shield publicidade adblock','transferencias baixar pasta downloads arquivos','favoritos bookmarks importar marcadores','memoria ram suspender desempenho economia bateria jogo','personalizar cores cor destaque degrade','painel lateral discord spotify whatsapp chatgpt','fundo parede imagem wallpaper','versao atualizar atualizacoes update','diagnostico log logs erro falha','rede dns conexao internet','som audio silencioso','atalho atalhos teclado','extensao extensoes complemento plugins'];
function similar(word,term){
 if(word.includes(term))return true;
 if(term.length<5||Math.abs(term.length-word.length)>1)return false;
 let i=0,j=0,err=0;
 while(i<word.length&&j<term.length){
  if(word[i]===term[j]){i++;j++;continue}
  if(++err>1)return false;
  if(word.length>=term.length)i++;
  if(word.length<=term.length)j++;
 }
 return err+(word.length-i)+(term.length-j)<=1
}
function filterOptions(){
 const input=$('#settingsSearch'),terms=normalize(input.value).split(' ').filter(Boolean);
 let group=null,count=0,heading='';
 for(let el of $('#options').children){
  if(el.tagName==='H3'){group=el;heading=el.textContent;el.hidden=true;continue}
  let txt=normalize(heading+' '+el.textContent),words=txt.split(' ');
  let hits=terms.every(q=>txt.includes(q)||words.some(w=>similar(w,q))||aliases.some(a=>{
   let keys=a.split(' ');return keys.some(w=>similar(w,q))&&keys.some(w=>words.includes(w))
  }));
  el.hidden=!hits;
  if(hits){count++;if(group)group.hidden=false}
  if(el.tagName==='DETAILS'&&el.id!=='memory')el.open=hits&&!!terms.length
 }
 $('#found').textContent=terms.length?(count?count+' opções':'Nenhum resultado. Tente outra palavra.'):'';
}
async function bookmarks(file){
 if(!file||priv)return;
 if(file.size>8*1024*1024)return toast('Selecione um HTML de até 8 MB.');
 try{
  const raw=await file.text();
  const template=document.createElement('template');
  template.innerHTML=raw;
  const known=new Set(stars.map(s=>s.url));let n=0;
  for(let a of template.content.querySelectorAll('a[href]')){
   if(stars.length>=5000)break;
   let url=a.getAttribute('href');if(!recordable(url)||url.length>2048||known.has(url))continue;
   known.add(url);stars.push({url,title:a.textContent.trim().slice(0,200),date:Date.now()});n++;
  }
  persist();toast(n+' favoritos importados • '+stars.length+' no total')
 }catch{toast('Não foi possível ler os favoritos.')}
}
function validLink(url){try{let a=new URL(url);return typeof url==='string'&&/^https?:\/\//.test(url)&&!a.username&&!a.password&&url.length<=16384}catch{return false}}
function hostOf(url){try{return new URL(url).hostname}catch{return ''}}
let icons=new Map;
function rememberIcon(t){
 if(priv||prefs.noHistory||t.space>=4)return;
 let host=hostOf(t.url);if(!host||t.icon.length>90000)return;
 let image=new Image;image.onload=()=>{
  if(priv||prefs.noHistory||!historyRows.some(a=>hostOf(a.url)===host)&&!stars.some(a=>hostOf(a.url)===host))return;
  const canvas=document.createElement('canvas');canvas.width=canvas.height=24;canvas.getContext('2d').drawImage(image,0,0,24,24);
  icons.delete(host);icons.set(host,canvas.toDataURL().split(',')[1]);if(icons.size>250)icons.delete(icons.keys().next().value);persistLater()
 };image.src='data:image/png;base64,'+t.icon
}
function siteIcon(b,url){
 const host=hostOf(url),icon=icons.get(host)||tabs.find(t=>t.icon&&hostOf(t.url)===host)?.icon;
 let mark=document.createElement('span');mark.className='siteMark';mark.textContent=(host.replace(/^www\./,'')[0]||'•').toUpperCase();
 if(icon&&/^[A-Za-z0-9+/]+=*$/.test(icon)){let img=new Image;img.alt='';img.src='data:image/png;base64,'+icon;img.onerror=()=>img.remove();mark.append(img)}
 b.prepend(mark)
}
function tabSearch(){
 let rail=$('#rail');rail.replaceChildren();rail.hidden=false;panel='tabSearch';
 const query=document.createElement('input');query.placeholder=L('Buscar abas e comandos','Search tabs and commands');query.setAttribute('aria-label',query.placeholder);query.className='hint';rail.append(query);
 let found=[];function refresh(){
  while(rail.lastChild&&rail.lastChild!==query)rail.lastChild.remove();if(!query.isConnected)rail.append(query);found=tabs.filter(t=>normalize([t.group,t.title,t.url,names[t.type]].join(' ')).includes(normalize(query.value)));
  for(const key of ['settings','performance','history','jobs','stars','news','extensions']){
   if(priv&&['history','extensions'].includes(key))continue;
   if(normalize(names[key]||key).includes(normalize(query.value)))found.push({action:key,title:'→ '+names[key]})
  }
  for(const t of found){let b=document.createElement('button');b.className='hint';b.textContent=t.title||t.url||names[t.type];if(!t.action)siteIcon(b,t.url);b.onclick=()=>t.action?page(t.action):select(t.id);rail.append(b)}
  layout()
 }
 query.oninput=refresh;query.onkeydown=e=>{if(e.key==='Enter'&&found[0])rail.querySelector('button')?.click()};
 refresh();post('focus');query.focus()
}
function tabKeys(e){
 if(e.altKey||e.ctrlKey)return;
 let node=e.target.closest('.tab');if(!node)return;
 let n=tabs.findIndex(t=>t.id===+node.dataset.id);
 if(e.key==='Delete')closeTab(tabs[n].id);
 else if(['ArrowRight','ArrowLeft','ArrowUp','ArrowDown','Home','End','Enter',' '].includes(e.key)){
  let i=e.key==='Home'?0:e.key==='End'?tabs.length-1:(n+(['ArrowRight','ArrowDown'].includes(e.key)?1:['ArrowLeft','ArrowUp'].includes(e.key)?-1:0)+tabs.length)%tabs.length;
  select(tabs[i].id)
 }else return;
 e.preventDefault();$('.sel')?.focus()
}
strip.addEventListener('keydown',tabKeys);
function exceptionFor(host){return String(prefs.allow||'').toLowerCase().split(/\s+/).find(h=>h&&(h===host||host.endsWith('.'+h)))}
function showShield(){
 let t=cur(),h=hostOf(t?.url),b=$('#shieldButton');
 b.hidden=!h||t.type!=='web';if(b.hidden)return;
 let disabled=exceptionFor(h)||!prefs.shield;
 b.lastElementChild.textContent=disabled?'–':String(t.blocked||0);
 b.title='Aether Shield · '+(disabled?'desativado':(t.blocked||0)+' bloqueios')+' · '+h
}
function shieldMenu(){
 let t=cur(),h=hostOf(t.url),exception=exceptionFor(h),r=$('#rail');
 if(panel==='shield')return select(selected);
 if(!h)return;
 r.replaceChildren();panel='shield';r.hidden=false;
 let name=document.createElement('strong');name.className='grow clip';name.textContent='Aether Shield · '+h;r.append(name);
 let count=document.createElement('span');count.id='shieldCount';count.textContent=(t.blocked||0)+L(' bloqueios',' blocked');r.append(count);
 let b=document.createElement('button');b.textContent=!prefs.shield?'Ativar proteção global':exception?'Reativar em '+exception:'Desativar neste site';
 b.onclick=()=>{
  if(!prefs.shield)configure('shield',true);
  else{let domains=String(prefs.allow||'').trim().toLowerCase().split(/\s+/).filter(Boolean);configure('allow',exception?domains.filter(d=>d!==exception).join('\n'):[...domains,h].join('\n'))}
  select(t.id);showShield();act('reload')
 };r.append(b);
 let close=document.createElement('button');close.textContent='Fechar';close.onclick=()=>select(selected);r.append(close)
 let domains=document.createElement('div');domains.id='shieldBreakdown';r.append(domains);shieldBreakdown(t)
 if(!priv&&!(t.space>=4)){let report=document.createElement('button');report.textContent=L('Este site não funcionou','This site did not work');report.onclick=()=>shieldReport(t);r.append(report)}
 layout()
}
function updateGate(m){
 if(m.required&&accountDialog().open)accountDialog().close();
 let d=$('#gate');if(!m.required){if(d.open)d.close();return}
 if(!d.open){persist();d.showModal()}
 document.getElementById("gateStatus").textContent="";let busy=m.state==='downloading'||m.state==='checking';
 $('#gateMessage').textContent=m.state==='error'?'Não foi possível verificar ou instalar a atualização. Confira sua conexão e tente novamente.':m.state==='transfers'?'Aguarde a conclusão das transferências ou cancele os downloads pendentes.':busy?'Verificando os arquivos da atualização…':L('Salve seu trabalho antes de reiniciar.','Save your work before restarting.');
 $('#gateNotes').replaceChildren();
 for(let text of englishUI&&m.offer?.notesEn||m.offer?.notes||[]){let el=document.createElement('li');el.textContent=text;$('#gateNotes').append(el)}
 $('#gateLater').disabled=busy;$('#gateLater').textContent=L('Adiar por 24 horas','Remind me in 24 hours');
 $('#gateApply').disabled=busy;$('#gateCancel').hidden=m.state!=='transfers';
 $('#gateApply').textContent=m.state==='error'?L('Tentar novamente','Try again'):L('Atualizar e reiniciar','Update and restart')
}

// Filter before recording. Never alter the live URL used by a login flow.
function recordable(raw){
 if(!validLink(raw))return false;
 if(/^https:\/\/github\.com\/[^/]+\/[^/]+\/issues\/new\?/i.test(raw))return false;
 let value=raw;
 for(let i=0;i<3;i++){
  if(/(?:[?&#;]|^)(?:access[_-]?token|id[_-]?token|refresh[_-]?token|token|code|state|ticket|password|passwd|pwd|secret|client_secret|api[_-]?key|auth|authorization|authcode|session(?:id)?|sid|jwt|signature|sig|key|samlresponse|samlrequest|assertion|otp|oobcode|x-amz-signature|x-goog-signature)=/i.test(value))return false;
  if(/\/(?:reset[-_]?password|magic[-_]?link|password[-_]?reset|verify[-_]?email|oauth2?\/callback|recover\/confirm|access[-_]?token)(?:[/?#]|$)/i.test(value))return false;
  if(!value.includes('%'))break;
  try{value=decodeURIComponent(value)}catch{return false}
 }
 return true
}
let scrubOld=false
function restoreRows(d){
 stars=Array.isArray(d.stars)?d.stars.filter(v=>v&&validLink(v.url)):[];
 const history=Array.isArray(d.history)?d.history:[];
 historyRows=history.filter(v=>v&&recordable(v.url));
 const session=Array.isArray(d.session)?d.session:[],workspace=d.workspace;
 d.session=[];d.workspace=[];
 session.forEach((url,i)=>{
  const w=workspace?.[i]||{};
  if(!recordable(url)||w.space>=4||prefs.noHistory||prefs.clearExit)return;
  d.session.push(url);d.workspace.push(w)
 });
 scrubOld=history.length!==historyRows.length||session.length!==d.session.length;
 if(scrubOld)icons.clear()
}
function protectedTab(){
 const t=add('','home',true,4);t.explicit=true;addr.focus()
}
function privacyControls(check){
 return `<h3>${L("Segurança","Security")}</h3>
 <div class="line"><div class="grow">${L('Aba isolada','Isolated tab')}<div class="sub">${L('Somente HTTPS. Sem extensões, histórico ou senhas salvas.','HTTPS only. No extensions, history or saved passwords.')}</div></div><button class="soft" onclick="protectedTab()">${L('Abrir aba','Open tab')}</button></div>
 ${check('httpsOnly',L('Somente HTTPS','HTTPS only'),L('Bloqueia páginas HTTP, inclusive na rede local.','Blocks HTTP pages, including local sites.'))}
 ${check('clipboard',L('Bloquear leitura da área de transferência','Block clipboard access'),L('Você ainda pode colar texto com Ctrl + V.','You can still paste with Ctrl + V.'))}
 <div class="line"><div>${L('Permissões temporárias','Temporary permissions')}<div class="sub">${L('Câmera, microfone e localização pedem confirmação a cada solicitação.','Confirm each camera, microphone or location request.')}</div></div></div>`
}

function clearData(kind){
 const scope=Number($('#clearScope').value);
 if(Number.isInteger(scope)&&scope>=-1&&scope<=5)post('clear',{kind,scope})
}
function dataOptions(){
 const labels=priv?{'-1':L('Esta janela privada','This private window'),0:L('Privada','Private'),5:'ChatGPT'}:
 {'-1':L('Todas as identidades','All identities'),0:L('Padrão','Default'),1:L('Pessoal','Personal'),2:L('Trabalho','Work'),3:L('Secundária','Secondary'),4:L('Abas isoladas abertas','Open isolated tabs'),5:'ChatGPT'};
 const actions=[
  ['sites',L('Cookies e dados dos sites','Cookies and site data'),L('Excluir dados','Clear data')],
  ['cache',L('Imagens e arquivos temporários','Cached images and files'),L('Limpar cache','Clear cache')],
  ['permissions',L('Permissões e ajustes dos sites','Site permissions and settings'),L('Redefinir','Reset')],
  ['passwords',L('Senhas salvas','Saved passwords'),L('Excluir senhas','Delete passwords')]
 ];
 return `<h3>${L('Limpar dados','Clear data')}</h3>
 <label>${L('Identidade','Identity')}<select id="clearScope">${Object.keys(labels).sort((a,b)=>a-b).map(k=>'<option value="'+k+'">'+labels[k]+'</option>').join('')}</select></label>
 <p class="sub">${priv?L('A janela normal fica separada.','The regular window is separate.'):L('Todas inclui o painel ChatGPT e as abas isoladas abertas. A janela privada fica separada. O cofre local pertence à identidade Padrão.','All includes ChatGPT and open isolated tabs. Private windows are separate. The local vault belongs to Default.')}</p>
 ${actions.filter(([k])=>!priv||k!=='passwords').map(([k,title,action])=>`<div class="line">${title}<button id="clear-${k}" onclick="clearData('${k}')">${action}</button></div>`).join('')}`
}
function transferOptions(){
 if(priv)return '';
 return `<div class="line"><div class="grow">${L('Exportar favoritos','Export bookmarks')}<div class="sub">${L('Arquivo HTML compatível com outros navegadores.','HTML file for other browsers.')}</div></div><button id="exportStars" onclick="persist();post('exportStars')">${L('Salvar HTML','Save HTML')}</button></div>
 <div class="line"><div class="grow">${L('Importar senhas','Import passwords')}<div class="sub">${L('CSV UTF-8 com url, username e password. No site HTTPS, use a chave na barra para consultar. Sem preenchimento automático.','UTF-8 CSV with url, username and password. On an HTTPS site, select the key to view. No autofill.')}</div></div><button id="importPasswords" onclick="post('importPasswords')">${L('Escolher CSV','Choose CSV')}</button></div>`
}
