const fs=require('fs')
const read=f=>fs.readFileSync(f,'utf8')
fs.writeFileSync('packed.html',read('ui.html').replace('__LOGO__',fs.readFileSync('mark.png').toString('base64')).replace('</style>',()=>read('aether.css')+'\n</style>').replace('/*AETHER*/',()=>read('aether.js')))
