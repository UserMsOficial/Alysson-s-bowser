const fs=require('fs')
const read=f=>fs.readFileSync(f,'utf8')
fs.writeFileSync('packed.html',read('ui.html').replace('__LOGO__',fs.readFileSync('mark.png').toString('base64')).replace('</style>',()=>read('aether.css')+'\n</style>').replace('/*AETHER*/',()=>read('clean_link.js')+'\n'+read('shield_ui.js')+'\n'+read('performance.js')+'\n'+read('panels.js')+'\n'+read('aether.js')+'\n'+read('navigation.js')+'\n'+read('backup.js')+'\n'+read('accounts.js')+'\n'+read('experience.js')+'\n'+read('language.js')))
const hash=require('crypto').createHash('sha256')
hash.update(fs.readFileSync('packed.html'))
for(const name of ['easylist','easyprivacy','portuguese']){
 const raw=read('../build/'+name).replace(/\r/g,'')
 if(!raw.startsWith('[Adblock')||!raw.includes('! Licence: https://easylist.to/pages/licence.html')||raw.length<(name==='portuguese'?20000:500000))throw Error(name+' incompleta')
 fs.writeFileSync('../build/'+name+'.data',raw);hash.update(raw)
}
const page='(()=>{'+read('clean_link.js')+'\nreturn '+read('shield_page.js')+'})()'
fs.writeFileSync('../build/page.js',page);hash.update(page)
fs.writeFileSync('../build/resources.sha',hash.digest('hex'))
