function cleanLink(raw,clean,secure){
 let url
 try{url=new URL(raw)}catch{return raw}
 if(!/^https?:$/.test(url.protocol)||url.username||url.password||/[?&](signature|sig|oauth_signature|token|x-amz-signature|x-goog-signature|policy|code|state)=/i.test(raw))return raw
 const host=url.hostname
 if(secure&&url.protocol==='http:'&&!url.port&&host.includes('.')&&!/^[\d.]+$|\.(local|lan|localhost|internal|test)$/i.test(host))raw=raw.replace(/^http:/i,'https:')
 const hash=raw.indexOf('#'),base=hash<0?raw:raw.slice(0,hash),q=base.indexOf('?')
 if(!clean||q<0)return raw
 const keep=base.slice(q+1).split('&').filter(v=>!/^(utm_[^=]*|fbclid|gclid|dclid|msclkid|mc_cid|mc_eid)(=|$)/i.test(v))
 return base.slice(0,q)+(keep.length?'?'+keep.join('&'):'')+(hash<0?'':raw.slice(hash))
}
