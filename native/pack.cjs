const fs=require('fs')
const read=f=>fs.readFileSync(f,'utf8')
fs.writeFileSync('packed.html',read('ui.html').replace('__LOGO__',fs.readFileSync('mark.png').toString('base64')).replace('</style>',()=>read('aether.css')+'\n</style>').replace('/*AETHER*/',()=>read('performance.js')+'\n'+read('panels.js')+'\n'+read('aether.js')+'\n'+read('navigation.js')+'\n'+read('experience.js')+'\n'+read('language.js')))
const hash=require('crypto').createHash('sha256')
hash.update(fs.readFileSync('packed.html'))
for(const name of ['easylist','easyprivacy']){
 const lines=read('../build/'+name).split(/\r?\n/)
 const skip=new Set(lines.map(l=>l.match(/^@@\|\|([a-z0-9.-]+)/i)?.[1]).filter(Boolean))
 const domains=new Set()
 for(const line of lines){
  const host=line.match(/^\|\|([a-z0-9.-]{3,253})\^$/)?.[1]
  if(host&&host.includes('.')&&!skip.has(host))domains.add(host)
 }
 if(domains.size<1000)throw Error(name+' incompleta')
 const data='\n'+[...domains].sort().join('\n')+'\n'
 console.log(name,domains.size)
 fs.writeFileSync('../build/'+name+'.domains',data);hash.update(data)
}
fs.writeFileSync('../build/resources.sha',hash.digest('hex'))
