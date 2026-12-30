let englishUI=false,osEnglish=false,platform='x64',newsCache=null,loadingFeed=false;
const L=(pt,en)=>englishUI?en:pt;
function selectLanguage(lang){
 if(!['en','pt','system'].includes(lang))return;
 prefs.language=lang;englishUI=lang==='system'?osEnglish:lang==='en';
 configure('language',lang);setLanguage();settings();tabstrip();layout()
}
function setLanguage(){
 document.documentElement.lang=englishUI?'en-US':'pt-BR';
 Object.assign(names,{performance:L('Desempenho','Performance'),news:L('Notícias e novidades','News & updates'),timeline:L('Linha do tempo','Timeline')});
 addr.placeholder=addressLabel();translateUI()
}
function languageChoice(){
 return '<div class="line"><div>'+L('Idioma do navegador','Browser language')+'<div class="sub">'+L('Reinicie para aplicar aos sites e menus do Windows.','Restart for websites and Windows menus.')+'</div></div><select id="language" onchange="selectLanguage(this.value)">'+['system','pt','en'].map((v,i)=>'<option value="'+v+'" '+((prefs.language||'system')===v?'selected':'')+'>'+[L('Seguir o Windows','Follow Windows'),'Português (Brasil)','English'][i]+'</option>').join('')+'</select></div>'
}
const spaces=()=>englishUI?['Default','Personal','Work','Secondary','Isolated']:['Padrão','Pessoal','Trabalho','Secundária','Isolada'];
const tones=['var(--muted)','#44bca9','#6997fe','#b579ec','#e39a45'];
function assigned(url){
 let h=hostOf(url),s=prefs.identities?.[h];
 return !priv&&Number.isInteger(s)&&s>0&&s<4?s:0
}
function showSpace(){
 if(!priv&&myAccount())return drawAccountButton();
 let b=$('#identity'),t=cur();b.hidden=priv||!t||t.space===5||!['home','web'].includes(t.type);
 if(b.hidden)return;
 let i=t.space||0;b.style.color=tones[i];b.title=L('Identidade','Identity')+' · '+spaces()[i];b.setAttribute('aria-label',b.title);
 b.lastElementChild.textContent=i?spaces()[i]:''
}
function identityMenu(nested=false){
 if(!nested&&myAccount())return openAccounts();
 if(priv)return;
 if(panel==='identity')return select(selected);
 const t=cur(),rail=$('#rail'),host=hostOf(t.url);panel='identity';rail.hidden=false;rail.replaceChildren();
 const heading=document.createElement('strong');heading.textContent=L('Abrir em outra identidade','Open in a new identity');rail.append(heading);
 let remember=document.createElement('input');remember.type='checkbox';
 if(host){let label=document.createElement('span');label.textContent=L('Lembrar para ','Remember for ')+host;label.prepend(remember);rail.append(label)}
 spaces().forEach((name,i)=>{
  let b=document.createElement('button');b.textContent=name;b.style.borderBottom='2px solid '+tones[i];
  b.onclick=()=>{
   if(remember.checked&&host&&i!==4){
    let all={...prefs.identities};if(i)all[host]=i;else delete all[host];configure('identities',all)
   }
   if(t.url){
    if(!recordable(t.url))return toast(L('Abra uma nova aba para mudar de identidade.','Open a new tab to switch identities.'));
    add(t.url,'web',true,i)
   }
   else{t.space=i;t.explicit=true;select(t.id)}
  };rail.append(b)
 });
 let note=document.createElement('small');note.textContent=L('Isolada usa mais memória, sem extensões nem restauração da aba.','Isolated uses more memory, without extensions or tab restoration.');rail.append(note);layout()
}
function identityPrefs(){
 let text=L('Identidades por site','Site identities');
 return (myAccount()?'<div class="line">Aether Accounts<button class="primary" onclick="openAccounts()">'+L('Gerenciar contas','Manage accounts')+'</button></div>':'')+'<details><summary>'+text+'</summary><p class="sub">'+L('Abra um site e use o ícone de pessoa na barra. Cada identidade separa sessões e cookies. As regras valem para endereços abertos pelo navegador. Histórico e favoritos são compartilhados.','Open a site and use the person icon in the address bar. Each identity separates sessions and cookies. Rules apply to addresses opened by the browser. History and bookmarks are shared.')+'</p><div id="identityRules"></div></details>'
}
function renderRules(){
 let box=$('#identityRules');if(!box)return;box.replaceChildren();
 for(const [h,n] of Object.entries(prefs.identities||{})){
  if(![1,2,3].includes(n))continue;
  let row=document.createElement('div');row.className='line';row.textContent=h+' · '+spaces()[n];
  let b=document.createElement('button');b.textContent=L('Remover','Remove');b.onclick=()=>{let all={...prefs.identities};delete all[h];configure('identities',all);renderRules()};row.append(b);box.append(row)
 }
}
function section(title,subtitle){
 main.replaceChildren();let box=document.createElement('section');box.className='page magazine';main.append(box);
 let h=document.createElement('h2');h.textContent=title;let p=document.createElement('p');p.className='sub';p.textContent=subtitle;
 box.append(h,p);return box
}
function timeline(){
 let box=section(names.timeline,L('Atividade recente neste computador','Recent activity on this computer'));
 let last='';
 if(!historyRows.length)box.append(L('Sem visitas recentes.','No recent visits.'));
 for(let row of historyRows.slice(0,200)){
  let when=new Date(row.date),day=when.toLocaleDateString(document.documentElement.lang,{weekday:'long',day:'numeric',month:'long'});
  if(day!==last){let h=document.createElement('h3');h.textContent=day;box.append(h);last=day}
  let b=document.createElement('button');b.className='historyEvent';b.textContent=when.toLocaleTimeString(document.documentElement.lang,{hour:'2-digit',minute:'2-digit'})+'　 '+(row.title||row.url);
  siteIcon(b,row.url);b.onclick=()=>add(row.url);box.append(b)
 }
}
function parseFeed(m){
 if(m.en!==englishUI)return;
 loadingFeed=false;let items=[];
 let doc=new DOMParser().parseFromString(m.xml,'application/xml');
 for(let row of doc.querySelectorAll('channel > item')){
  const read=k=>row.querySelector(k)?.textContent.trim()||'';
  let title=read('title').slice(0,190),url=read('link').split('?')[0],date=Date.parse(read('pubDate'));
  if(!title||!/^https:\/\/www\.bbc\.(com|co\.uk)\//.test(url)||!validLink(url))continue;
  items.push({title,url,date});if(items.length===12)break
 }
 newsCache={items,en:m.en,time:Date.now()};if(cur()?.type==='news'&&!panel)newsPage()
}
function newsPage(force=false){
 let box=section(names.news,L('Manchetes da BBC News Brasil e novidades do Aether Browser','BBC News headlines and Aether Browser updates'));
 let bar=document.createElement('div');bar.className='newsBar';box.append(bar);
 for(let [label,fn] of [[L('Atualizar notícias','Refresh headlines'),()=>newsPage(true)],['BBC News ↗',()=>add(L('https://www.bbc.com/portuguese','https://www.bbc.com/news'))],[L('Notas da versão','Release notes'),()=>page('about')]]){
  let b=document.createElement('button');b.className='soft';b.textContent=label;b.onclick=fn;bar.append(b)
 }
 let grid=document.createElement('div');grid.className='feed';box.append(grid);
 if(!priv&&(force||newsCache?.en!==englishUI||Date.now()-newsCache?.time>900000)){
  if(!loadingFeed){loadingFeed=true;post('news')}
  grid.textContent=L('Buscando manchetes…','Getting headlines…')
 }else if(!newsCache?.items.length||priv){
  grid.textContent=priv?L('Notícias automáticas desativadas no modo privado.','News requests are disabled in private windows.'):L('Sem acesso ao feed. Tente novamente ou abra a BBC News.','Feed unavailable. Retry or open BBC News.')
 }else for(let [i,item] of newsCache.items.entries()){
  let b=document.createElement('button');b.className='headline';let tag=document.createElement('small');tag.textContent='BBC NEWS    /    '+(Number.isFinite(item.date)?new Date(item.date).toLocaleDateString(document.documentElement.lang):'');
  let title=document.createElement('strong');title.textContent=item.title;b.append(tag,title);b.onclick=()=>add(item.url);grid.append(b)
 }
 let h=document.createElement('h3');h.textContent=L('Novidades do navegador','Browser updates');box.append(h);
 let notes=englishUI?update.current?.notesEn:update.current?.notes;
 for(let text of notes||[]){let p=document.createElement('p');p.textContent=text;box.append(p)}
}
function gallery(){
 let target=$('.page .store');if(!target)return;
 let box=document.createElement('section');box.className='gallery';target.before(box);
 let title=document.createElement('h3');title.textContent=L('Galeria do Aether Browser','Aether Browser gallery');box.append(title);
 for(let [i,label] of ['Reading Time','Contrast'].entries()){
  let row=document.createElement('div');row.className='line';let info=document.createElement('div');info.textContent=label;
  let desc=document.createElement('div');desc.className='sub';desc.textContent=i?L('Melhora o espaçamento dos artigos e o foco do teclado.','Improves article spacing and keyboard focus.'):L('Exibe o tempo estimado em páginas com artigo e título.','Shows reading time on pages with an article and headline.');
  let b=document.createElement('button');b.textContent=L('Adicionar','Add');b.onclick=()=>post('builtin',{index:i});info.append(desc);row.append(info,b);box.append(row)
 }
}
function shellEvent(m){
 accountsEvent(m);
 if(m.event==='news')parseFeed(m);
 if(m.event==='windows'){if(m.action===5&&!priv)post('import');if(m.action===1)add();if(m.action===2)post('private');if(m.action===3)page('news');if(m.action===4&&!priv)page('timeline')}
}
