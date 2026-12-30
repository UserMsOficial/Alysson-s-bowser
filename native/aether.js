let split=0, matches=[],choice=-1,weatherCache,services={WhatsApp:'https://web.whatsapp.com/',Discord:'https://discord.com/app',Spotify:'https://open.spotify.com/',ChatGPT:'https://chatgpt.com/'};
function backHome(){
 let t=cur();if(!t.prior)return act('back');
 Object.assign(t,t.prior,{prior:null});select(t.id)
}
function arrange(){
 document.body.classList.toggle('vertical',!!prefs.vertical);
 document.body.classList.toggle('dock',!!prefs.dock);
 document.body.classList.toggle('plain',!prefs.gradient);
 let links=$('#dock');links.replaceChildren();
 for(let [name,url] of Object.entries(services))if(prefs[name]!==false){
  let b=document.createElement('button');b.title=name;b.textContent=name.slice(0,2);b.onclick=()=>{let t=tabs.find(t=>t.url?.startsWith(new URL(url).origin+'/'));if(t)select(t.id);else add(url)};links.append(b)
 }
}
function decorate(){
 for(let [i,node] of [...strip.children].entries()){
  let t=tabs[i];node.setAttribute('role','tab');node.tabIndex=t.id===selected?0:-1;node.setAttribute('aria-selected',String(t.id===selected));node.setAttribute('aria-label',node.title);node.querySelector('button').tabIndex=-1;node.classList.toggle('pin',!!t.pin);
  if(t.space){node.style.boxShadow="inset 3px 0 "+tones[t.space];node.title=spaces()[t.space]+" · "+node.title}if(t.group){node.style.borderBottom='2px solid '+t.color;node.title=t.group+' · '+node.title;node.querySelector('.grow').prepend(t.group+' / ')}
 }
}
function context(id){
 select(id);let t=cur(),r=$('#rail');r.hidden=false;panel='tabs';r.replaceChildren();
 function button(s,f){let b=document.createElement('button');b.textContent=s;b.onclick=()=>{select(id);f();tabstrip();layout();persist()};r.append(b)}
 button(t.pin?'Desafixar':'Fixar',()=>{t.pin=!t.pin;tabs.sort((a,b)=>+!!b.pin-+!!a.pin)});
 button('Duplicar',()=>add(t.url,t.type==='web'?'home':t.type,true,t.space));
 button('Fechar outras',()=>{for(let a of [...tabs])if(a!==t&&!a.pin)closeTab(a.id)});
 button(t.mute?'Ativar som':'Silenciar',()=>act('mute',{on:!t.mute}));
 let input=document.createElement('input');input.maxLength=24;input.placeholder='Nome do grupo';input.value=t.group||'';input.style.width='130px';r.append(input);
 let color=document.createElement('input');color.type='color';color.value=t.color||prefs.accent;r.append(color);
 button('Agrupar',()=>{t.group=input.value.trim();t.color=color.value;if(t.group){for(let a of tabs)if(a.group===t.group)a.color=t.color;let group=tabs.filter(a=>a.group===t.group);tabs=tabs.filter(a=>a.group!==t.group).concat(group)}});
 button('×',()=>{});layout()
}
function splitView(){
 if(split){split=0;layout();return}
 let other=tabs.find(t=>t!==cur()&&t.type==='web'&&t.url);
 if(cur().type!=='web'||!other)return toast('Abra dois sites para dividir a janela.');
 if(assistant)chat();split=other.id;if(!other.live){other.live=true;post('go',{id:split,url:other.url,space:other.space||0})}layout()
}
function suggestions(){
 let term=addr.value.toLowerCase().trim(),r=$('#rail');choice=-1;matches=[];
 if(!priv&&term)for(let row of [...stars,...historyRows]){
  if(!/^https?:\/\//i.test(row.url)||matches.some(a=>a.url===row.url)||!(String(row.title)+' '+row.url).toLowerCase().includes(term))continue;
  matches.push(row);if(matches.length===5)break
 }
 r.replaceChildren();panel=matches.length?'suggest':'';r.hidden=!panel;
 for(let row of matches){let b=document.createElement('button');b.className='hint';b.textContent=(row.title||'Página')+'　·　'+row.url;siteIcon(b,row.url);b.onmousedown=e=>{e.preventDefault();go(row.url)};r.append(b)}layout()
}
addr.addEventListener('input',suggestions);
addr.addEventListener('blur',()=>{if(panel==='suggest'){panel='';$('#rail').hidden=true;layout()}});
addr.addEventListener('keydown',e=>{
 if(panel!=='suggest'||!['ArrowUp','ArrowDown'].includes(e.key))return;
 e.preventDefault();choice=(choice+(e.key==='ArrowDown'?1:-1)+matches.length)%matches.length;
 [...$('#rail').children].forEach((b,i)=>b.classList.toggle('chosen',i===choice));addr.value=matches[choice].url
});
function clock(){
 let el=$('#clock');if(el)el.textContent=new Date().toLocaleTimeString('pt-BR',{hour:'2-digit',minute:'2-digit'})
}
setInterval(clock,30000);
async function weather(){
 let city=prefs.city?.trim();if(priv||!city||!$('#weather'))return;
 try{
  if(!weatherCache||weatherCache.city!==city||Date.now()-weatherCache.at>1800000){
   let place=await fetch('https://geocoding-api.open-meteo.com/v1/search?count=1&language=pt&name='+encodeURIComponent(city)).then(r=>r.json()).then(r=>r.results[0]);
   let now=await fetch('https://api.open-meteo.com/v1/forecast?latitude='+Number(place.latitude)+'&longitude='+Number(place.longitude)+'&current=temperature_2m').then(r=>r.json());
   weatherCache={city,at:Date.now(),text:place.name+' · '+Math.round(now.current.temperature_2m)+' °C · Open-Meteo'}
  }
  if($('#weather'))$('#weather').textContent=weatherCache.text
 }catch{if($('#weather'))$('#weather').textContent='Previsão indisponível'}
}
function homeExtras(){
 let el=$('#home section');
 el.insertAdjacentHTML('afterbegin','<div class="time"><span id="clock"></span> <span id="weather"></span></div>');
 if(prefs.clock)clock();else $('#clock').remove();weather();
 if(stars.length&&prefs.shortcuts&&!priv){
  let links=$('#links');links.replaceChildren();
  for(let item of stars.slice(0,5)){let b=document.createElement('button');b.textContent=String(item.title||item.url).slice(0,18);b.onclick=()=>go(item.url);links.append(b)}
 }

}
function siteEdit(){
 let host;try{host=new URL('https://'+$('#domain').value.trim()).hostname}catch{return toast('Informe o domínio.')};
 let sites=prefs.sites||{},s=sites[host]||{};
 $('#siteOptions').innerHTML='<h3>'+esc(host)+'</h3>';
 for(let [k,label] of Object.entries({camera:'Bloquear câmera',mic:'Bloquear microfone',notifications:'Bloquear notificações',location:'Bloquear localização',cookies:'Apagar cookies ao sair do domínio e seus subdomínios'})){
  let el=document.createElement('label'),box=document.createElement('input');box.type='checkbox';box.checked=!!s[k];
  box.onchange=()=>{s[k]=box.checked;configure('sites',{...sites,[host]:s})};el.append(label,box);$('#siteOptions').append(el)
 }
}
function retry(){
 let t=cur();act('close');t.live=false;t.type=t.url?'web':'home';select(t.id)
}
function extraEvent(m){
 if(m.event==="background")bgPanel(m.items);
 if(m.event==='shield'){let t=tabs.find(a=>a.id===m.id);if(t&&hostOf(t.url)===m.host){t.blocked=m.count;showShield()}}
 if(m.event==='crash'){
  let t=tabs.find(t=>t.id===m.id);if(t){t.type='crash';t.loading=false;if(t===cur())render();tabstrip()}
 }
 if(m.event==='hash'){if(m.value)prompt('SHA-256 do arquivo • Ctrl+C para copiar',m.value);else toast('Falha ao ler arquivo.')}
 if(m.event==='tasks'&&$('#stats')){
  $('#stats').textContent=m.ads+' anúncios · '+m.trackers+' rastreadores bloqueados nesta sessão';
  $('#processes').innerHTML=m.list.map(p=>'<div class="line">'+(['Navegador','Página','Utilitário','Isolamento','GPU'][p.kind]||'Outro')+' · PID '+Number(p.pid)+'<span>'+mb(p.ram)+'</span></div>').join('')
 }
}
function bg(action,key){let url=action==='new'?prompt('Link público HTTPS para PDF, ZIP, MP3 ou MP4. O Windows mantém a transferência após o fechamento. Não use links privados.') : '';if(action!=='new'||url)post('background',{action,key,url})}
function bgPanel(rows){
 let box=$('#persistFiles');if(priv||!box||cur().type!=='jobs')return;
 box.innerHTML='<div class="line"><div>Retomada após reiniciar <small>Links públicos com suporte do servidor · BITS do Windows</small></div><button class="soft" onclick="bg(&quot;new&quot;)">Adicionar link</button></div>';
 for(let r of rows){
  let el=document.createElement('div');el.className='line';el.textContent=r.name+' · '+mb(r.bytes)+' · '+r.state;
  for(let [key,label] of Object.entries({pause:'Pausar',resume:'Retomar',cancel:'Cancelar'})){let b=document.createElement('button');b.textContent=label;b.onclick=()=>bg(key,r.key);el.append(b)}
  box.append(el)
 }
}
