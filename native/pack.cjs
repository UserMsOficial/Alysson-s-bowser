const fs=require('fs')
fs.writeFileSync('packed.html',fs.readFileSync('ui.html','utf8').replace('__LOGO__',fs.readFileSync('mark.png').toString('base64')))
