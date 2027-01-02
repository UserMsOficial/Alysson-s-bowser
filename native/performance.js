let meterTimer=0
function memoryLabel(n){
 return n>=1024?(n/1024).toLocaleString(englishUI?'en':'pt-BR',{maximumFractionDigits:2})+' GB':Math.round(n)+' MB'
}
function performancePage(){
 clearInterval(meterTimer)
 const toggle=(key,title)=>`<label>${title}<input type="checkbox" role="switch" ${prefs[key]?'checked':''} onchange="configure('${key}',this.checked)"></label>`
 main.innerHTML=`<section class="page perf"><div class="row"><h2 class="grow">${names.performance}</h2><button class="soft" onclick="post('tasks')" title="${L('Atualizar','Refresh')}">↻</button></div>
 <div class="controlGrid">
 <article><div class="row"><h3 class="grow">${L('Memória','Memory')}</h3><span id="ramState"></span></div>
 <div class="dial"><svg viewBox="0 0 230 190" aria-hidden="true"><path d="M44 176 A100 100 0 1 1 186 176" pathLength="100"/><path id="usage" d="M44 176 A100 100 0 1 1 186 176" pathLength="100" stroke-dasharray="0 100"/></svg><div><strong id="used">—</strong><small>${L('RAM privada','Private RAM')}</small></div></div>
 </article>
 <div>
 <article><h3>${L('Abas em segundo plano','Background tabs')}</h3>
 ${toggle('eco',L('Suspender abas inativas','Suspend idle tabs'))}
 <label>${L('Suspender após','Suspend after')}<select onchange="configure('minutes',+this.value)">${[1,3,5,10,15,30,60].map(n=>'<option value="'+n+'" '+(prefs.minutes===n?'selected':'')+'>'+n+' min</option>').join('')}</select></label>
 ${toggle('discard',L('Liberar memória após 30 minutos','Free memory after 30 minutes'))}
 <p class="sub">${L('Ao voltar, a aba recarrega. Formulários não enviados podem ser perdidos.','Tabs reload when reopened. Unsaved form entries may be lost.')}</p>
 ${toggle('battery',L('Economizar na bateria','Save on battery'))}
 ${toggle('game',L('Modo jogo','Game mode'))}
 <p class="sub">${L('Áudio e downloads ativos continuam.','Audio and active downloads continue.')}</p>
 <div class="row"><small id="sleepCount" class="grow"></small><button class="primary" onclick="post('optimize')">${L('Suspender agora','Suspend now')}</button></div></article></div></div>
 <details><summary>${L('Processos e memória','Processes and memory')}</summary><div id="processes"></div></details></section>`
 post('tasks')
 meterTimer=setInterval(()=>{if(!$('#usage'))clearInterval(meterTimer);else if(!document.hidden)post('tasks')},3000)
}
function updateMeter(m){
 if(!$('#usage')||!Array.isArray(m.list))return
 const used=m.bytes/1048576,total=Math.max(512,Math.floor(m.total/268435456)*256),cap=total
 $('#used').textContent=memoryLabel(used)
 $('#usage').setAttribute('stroke-dasharray',Math.min(100,used/cap*100)+' 100')
 $('#ramState').textContent=L('de ','of ')+memoryLabel(cap)
 $('#sleepCount').textContent=m.sleeping+L(' suspensas',' suspended')
 $('#processes').replaceChildren(...m.list.map(p=>{
  const el=document.createElement('div');el.className='line'
  el.textContent=(p.kind===-1?'Aether Browser':'WebView2')+' · PID '+p.pid
  const size=document.createElement('span');size.textContent=memoryLabel(p.ram/1048576);el.append(size);return el
 }))
}
