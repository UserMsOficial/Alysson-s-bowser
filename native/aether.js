let split=0, matches=[],choice=-1;
function backHome(){
 let t=cur();if(!t.prior)return act('back');
 Object.assign(t,t.prior,{prior:null});select(t.id)
}
function arrange(){
 document.body.classList.toggle('vertical',!!prefs.vertical);
 document.body.classList.toggle('plain',!prefs.gradient);
}
function decorate(only){
 for(let [i,node] of only?[[tabs.indexOf(only),strip.querySelector('[data-id="'+only.id+'"]')]]:[...strip.children].entries()){
  let t=tabs[i];node.setAttribute('role','tab');node.tabIndex=t.id===selected?0:-1;node.setAttribute('aria-selected',String(t.id===selected));node.setAttribute('aria-label',node.title);node.querySelector('button').tabIndex=-1;node.classList.toggle('pin',!!t.pin);
  if(t.space){node.style.boxShadow="inset 3px 0 "+tones[t.space];node.title=(t.space===5?"ChatGPT":spaces()[t.space])+" · "+node.title}if(t.group){node.style.borderBottom='2px solid '+t.color;node.title=t.group+' · '+node.title;node.querySelector('.grow').prepend(t.group+' / ')}
 }
}
function context(id){
 select(id);let t=cur(),r=$('#rail');r.hidden=false;panel='tabs';r.replaceChildren();
 function button(s,f){let b=document.createElement('button');b.textContent=s;b.onclick=()=>{select(id);f();tabstrip();layout();persist()};r.append(b)}
 button(t.pin?'Desafixar':'Fixar',()=>{t.pin=!t.pin;tabs.sort((a,b)=>+!!b.pin-+!!a.pin)});
 if(t.space!==5&&(!t.url||recordable(t.url)))button('Duplicar',()=>add(t.url,t.type==='web'?'home':t.type,true,t.space));
 if(t.type==='web'&&t.live&&!t.pin&&t.space<4&&t.id<1e9)button(L('Liberar memória desta aba','Free tab memory'),()=>{
  if(confirm(L('A aba será recarregada. Dados de formulários podem ser perdidos.','The tab will reload. Unsaved form entries may be lost.')))post('discard',{id,url:t.url,manual:true})
 });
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
 split=other.id;other.discarded=false;if(!other.live){other.live=true;post('go',{id:split,url:other.url,space:other.space||0})}layout()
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
function homeExtras(){
 let el=$('#home section');
 el.insertAdjacentHTML('afterbegin','<div class="time"><span id="clock"></span></div>');
 if(prefs.clock)clock();else $('#clock').remove();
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
 if(m.event==='filterStats')listStatus(m);
 if(m.event==='tasks')updateMeter(m);
 if(m.event==='shield'){let t=tabs.find(a=>a.id===m.id);if(t&&hostOf(t.url)===m.host){t.blocked=m.count;t.domains=m.domains||{};showShield();if(t===cur()&&panel==='shield'){shieldBreakdown(t);if($('#shieldCount'))$('#shieldCount').textContent=m.count+L(' bloqueios',' blocked');layout()}}}
 if(m.event==='crash'){
  let t=tabs.find(t=>t.id===m.id);if(t){t.type='crash';t.loading=false;if(t===cur())render();tabstrip()}
 }
 if(m.event==='hash'){if(m.value)prompt('SHA-256 do arquivo • Ctrl+C para copiar',m.value);else toast('Falha ao ler arquivo.')}
 if(m.event==='tasks'&&$('#stats')){
  $('#stats').textContent=m.ads+' anúncios · '+m.trackers+' rastreadores bloqueados nesta sessão';
 }
}
