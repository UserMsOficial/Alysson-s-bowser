((site,selectors,clean,secure,yt)=>{
 if(location.hostname.toLowerCase()!==site||window.top!==window||document.getElementById('aether-shield-style'))return
 const style=document.createElement('style')
 style.id='aether-shield-style'
 style.textContent='ins.adsbygoogle,iframe[src*="//googleads.g.doubleclick.net/"],[id^="div-gpt-ad-"],[data-ad-slot][data-ad-client],.ad-placeholder,.advertisement-container'+selectors+'{display:none!important}'
 if(yt)style.textContent+='ytd-ad-slot-renderer,ytd-in-feed-ad-layout-renderer,ytd-promoted-sparkles-web-renderer,ytd-display-ad-renderer,ytd-promoted-video-renderer,ytd-companion-slot-renderer,ytd-banner-promo-renderer,ytm-promoted-sparkles-web-renderer,#masthead-ad,#player-ads,.ytp-ad-overlay-container,.ytp-ad-image-overlay{display:none!important}'
 ;(document.head||document.documentElement).append(style)
 if(clean||secure)for(const event of ['click','auxclick'])document.addEventListener(event,e=>{
  const a=e.target.closest?.('a[href]')
  if(!a||a.hasAttribute('download')||!/^https?:$/.test(a.protocol)||a.host===location.host&&a.pathname===location.pathname&&a.hash)return
  const next=cleanLink(a.href,clean,secure)
  if(next!==a.href)a.href=next
 },true)
 if(!yt)return
 // Use the player's own skip action only when it is visible and enabled.
 let queued=false
 const skip=()=>{
  queued=false
  const player=document.querySelector('#movie_player.ad-showing,#movie_player.ad-interrupting')
  if(!player)return
  const action=player.querySelector('button.ytp-skip-ad-button,button.ytp-ad-skip-button,button.ytp-ad-skip-button-modern,.ytp-ad-skip-button-container button')
  if(action&&!action.disabled&&action.getAttribute('aria-disabled')!=='true'&&action.getClientRects().length&&getComputedStyle(action).visibility==='visible')action.click()
 }
 function attach(){
  const player=document.getElementById('movie_player')
  if(!player||player===current)return
  current=player;observer.disconnect()
  observer.observe(player,{subtree:true,childList:true,attributes:true,attributeFilter:['class','disabled','aria-disabled','hidden']});skip()
 }
 let current
 const observer=new MutationObserver(records=>{
  if(queued||!current||!current.matches('.ad-showing,.ad-interrupting'))return
  queued=true;setTimeout(skip,150)
 })
 attach();document.addEventListener('yt-navigate-finish',attach);window.addEventListener('load',attach,{once:true})
})
