// Only display metadata is sent to this document. Passwords use a native dialog.
let localAccounts=null;
const profileColors=['#6fe4d1','#94bdff','#c9aaff','#ffacd0','#ffbc91','#d0ec89'];
const accountDialog=()=>document.getElementById('accounts');
const myAccount=()=>localAccounts?.items.find(item=>item.id===localAccounts.active);
function acctNode(parent,tag,text='',cls=''){
 const el=document.createElement(tag);el.className=cls;el.textContent=text;parent.append(el);return el
}
function acctButton(parent,label,run,cls=''){
 const b=acctNode(parent,'button',label,cls);b.type='button';b.onclick=run;return b
}
function avatar(parent,item){
 const face=acctNode(parent,'span',Array.from(item.name.trim())[0]?.toUpperCase()||'A','accountFace');
 face.style.backgroundColor=profileColors[item.color]||profileColors[0];
 if(item.photo?.startsWith('data:image/jpeg;base64,')){
  face.replaceChildren();const img=acctNode(face,'img');img.alt='';img.src=item.photo
 }
 return face
}
function drawAccountButton(){
 const item=myAccount(),b=$('#identity');if(!item||priv)return;
 b.hidden=cur()?.space===5;
 b.title='Aether Accounts · '+item.name;b.setAttribute('aria-label',b.title);
 b.replaceChildren();avatar(b,item);
 if(cur()?.space)acctNode(b,'span',spaces()[cur().space]||'')
}
function accountsEvent(m){
 if(m.event==='init'){
  localAccounts=m.priv?null:m.accounts;
  if(m.guest)$('#private').textContent=m.english?'Guest':'Visitante'
 }
 if(m.event==='accounts'&&!priv){
  localAccounts=m.accounts;drawAccountButton();
  if(accountDialog().open)openAccounts()
 }
}
function accountHeader(title){
 const d=accountDialog();d.replaceChildren();
 const top=acctNode(d,'div','','row');
 const heading=acctNode(top,'h2',title,'grow');heading.id='accountsTitle';
 acctButton(top,'×',()=>d.close(),'accountClose').setAttribute('aria-label',L('Fechar','Close'));
 return d
}
function openAccounts(){
 if(priv||!myAccount()||$('#gate').open)return;
 const me=myAccount(),d=accountHeader('Aether Accounts');
 if(!d.open){
  panel='';$('#rail').hidden=true;addr.blur();d.showModal();layout();
 }
 const card=acctNode(d,'div','','accountCurrent row');avatar(card,me);
 const info=acctNode(card,'div','','grow clip');
 acctNode(info,'strong',me.name,'clip');acctNode(info,'small',L('Neste computador','This computer'));
 acctButton(card,L('Editar','Edit'),()=>editAccount(me));
 const tools=acctNode(d,'div','','row accountTools');
 acctButton(tools,me.protected?L('Alterar senha','Change password'):L('Criar senha','Set password'),()=>passwordHelp(me));
 if(me.protected)acctButton(tools,L('Bloquear','Lock'),()=>switchAccount(me,'lock'));
 acctNode(d,'h3',L('Trocar de conta','Switch account'));
 for(const item of localAccounts.items){
  if(item.id===me.id)continue;
  const b=acctButton(d,'',()=>switchAccount(item,'switch'),'row accountEntry');avatar(b,item);
  acctNode(b,'span',item.name,'clip grow');acctNode(b,'small',item.protected?L('Com senha','Protected'):'›')
 }
 acctButton(d,L('＋  Criar conta local','＋  Create local account'),()=>editAccount(),'accountEntry accountAdd');
 acctButton(d,L('Entrar como visitante','Browse as guest'),()=>switchAccount(null,'guest'),'accountEntry');
 if(['home','web'].includes(cur()?.type))acctButton(d,L('Identidades desta aba','Tab identities'),()=>{d.close();identityMenu(true)},'accountMore');
 acctNode(d,'div','','accountStatus').role='status';d.scrollTop=0
}
function accountActions(d,label,run){
 const row=acctNode(d,'div','','row accountActions');
 acctButton(row,L('Voltar','Back'),openAccounts);
 acctButton(row,label,run,'primary');
 acctNode(d,'div','','accountStatus').role='status'
}
function passwordHelp(item){
 const d=accountHeader(L('Senha local','Local password'));
 acctNode(d,'p',L('O Aether pede a senha ao abrir esta conta. Não há recuperação por e-mail.','Aether asks for the password when opening this account. There is no email recovery.'));
 acctNode(d,'small',L('Para separar os dados de outras pessoas neste PC, use contas diferentes do Windows.','Use separate Windows accounts for people sharing this PC.'));
 if(item.protected)acctButton(d,L('Remover senha','Remove password'),()=>post('accounts',{op:'removePassword'}),'accountEntry');
 accountActions(d,L('Continuar','Continue'),()=>post('accounts',{op:'password'}))
}
function switchAccount(item,op){
 const guest=op==='guest',lock=op==='lock';
 const d=accountHeader(guest?L('Visitante','Guest'):lock?L('Bloquear conta','Lock account'):L('Trocar de conta','Switch account'));
 if(item)acctNode(d,'strong',item.name);
 acctNode(d,'p',L('O navegador vai fechar e abrir de novo. Salve os formulários antes de continuar.','The browser will restart. Save your forms before continuing.'));
 if(guest)acctNode(d,'small',L('Sem histórico salvo. Os arquivos baixados ficam no computador. Feche a janela e abra o Aether para voltar.','History is not saved. Downloaded files remain on this computer. Close the window and reopen Aether to return.'));
 accountActions(d,lock?L('Bloquear','Lock'):L('Continuar','Continue'),()=>{persist();post('accounts',{op,target:item?.id})})
}
function editAccount(item){
 const d=accountHeader(item?L('Editar conta','Edit account'):L('Criar conta local','Create local account'));
 const draft=item?{...item}:{name:'',color:0,photo:''};
 const preview=acctNode(d,'div','','accountPreview');
 function repaint(){preview.replaceChildren();avatar(preview,draft)}
 repaint();
 const photo=acctNode(d,'input');photo.type='file';photo.accept='image/png,image/jpeg,image/webp';photo.hidden=true;
 const row=acctNode(d,'div','','row accountPhoto');
 acctButton(row,L('Escolher foto','Choose photo'),()=>photo.click());
 const remove=acctButton(row,L('Remover','Remove'),()=>{draft.photo='';photo.value='';remove.hidden=true;repaint()});remove.hidden=!draft.photo;
 photo.onchange=async()=>{
  const file=photo.files[0];if(!file)return;
  try{
   if(file.size>5242880||!['image/png','image/jpeg','image/webp'].includes(file.type))throw Error();
   const image=await createImageBitmap(file,{resizeWidth:192});
   const canvas=document.createElement('canvas');canvas.width=canvas.height=96;
   const s=Math.min(image.width,image.height);
   canvas.getContext('2d').drawImage(image,(image.width-s)/2,(image.height-s)/2,s,s,0,0,96,96);
   image.close();draft.photo=canvas.toDataURL('image/jpeg',.82);remove.hidden=false;repaint()
  }catch{toast(L('Escolha uma foto de até 5 MB.','Choose a photo up to 5 MB.'))}
 };
 const label=acctNode(d,'label',L('Nome da conta','Account name'));label.htmlFor='accountName';
 const input=acctNode(d,'input');input.id='accountName';input.maxLength=32;input.value=draft.name;input.autocomplete='off';
 input.oninput=()=>{draft.name=input.value;repaint()};
 const colors=acctNode(d,'div','','row accountColors');
 const labels=englishUI?['Mint','Blue','Purple','Pink','Peach','Lime']:['Menta','Azul','Roxo','Rosa','Pêssego','Lima'];
 profileColors.forEach((color,i)=>{
  const b=acctButton(colors,'',()=>{draft.color=i;[...colors.children].forEach((el,j)=>el.setAttribute('aria-pressed',i===j));repaint()});
  b.style.background=color;b.setAttribute('aria-label',labels[i]);b.setAttribute('aria-pressed',i===draft.color)
 });
 if(!item)acctNode(d,'small',L('A nova conta começa vazia. Você pode trocar de conta depois de criar.','The new account starts empty. You can switch after creating it.'));
 function save(){
  const name=input.value.trim();if(!name){input.focus();toast(L('Digite um nome.','Enter a name.'));return}
  post('accounts',{op:item?'edit':'create',name,color:draft.color,photo:draft.photo})
 }
 accountActions(d,item?L('Salvar','Save'):L('Criar','Create'),save);
 input.onkeydown=e=>{if(e.key==='Enter'&&!e.isComposing)save()};input.focus()
}
