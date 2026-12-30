const A = window.__WINNER_ASSETS || {};
document.getElementById('logo').src = A['assets/winner-logo.png'] || '';
document.getElementById('hero-logo').src = A['assets/winner-logo.png'] || '';
const servers = [
  ['hive','The Hive','16,521 playing'],['cubecraft','CubeCraft','8,168 playing'],
  ['mineville','Mineville','4,255 playing'],['witherbe','WitherBE','0 playing'],
  ['lifeboat','Lifeboat','4,408 playing'],['galaxite','Galaxite','1,384 playing']
];
const nav = document.getElementById('servers');
servers.forEach(([id,name,count],i)=>{
  const b=document.createElement('button');
  b.className='server'+(i===0?' expanded':'');
  b.title=name;
  b.innerHTML=`<img src="${A['assets/servers/'+id+'.png']||''}" alt="${name}"><span class="smeta"><strong>${name}</strong><small><i></i>${count}</small></span><span class="arrow">›</span>`;
  b.addEventListener('mouseenter',()=>{nav.querySelectorAll('.server').forEach(x=>x.classList.remove('expanded'));b.classList.add('expanded');});
  nav.appendChild(b);
});
document.querySelectorAll('.tabs button').forEach(b=>b.addEventListener('click',()=>{
  document.querySelectorAll('.tabs button').forEach(x=>x.classList.toggle('active',x===b));
  document.querySelectorAll('.view').forEach(v=>v.classList.toggle('active',v.id==='view-'+b.dataset.view));
}));
const status=document.getElementById('status'), bar=document.getElementById('bar'), btn=document.getElementById('launch');
btn.addEventListener('click', async ()=>{
  if(!window.winnerLauncher){ status.textContent='This is the browser preview. Install Winner. Client on Windows to launch Minecraft.'; return; }
  btn.disabled=true; btn.textContent='Launching…';
  const off=window.winnerLauncher.onStatus(st=>{
    status.textContent=st.message||st.stage;
    const pct={downloading:25,launching:45,waiting:65,injecting:85,done:100,error:100}[st.stage];
    if(pct) bar.style.width=pct+'%';
  });
  try{
    const res=await window.winnerLauncher.launch();
    status.textContent=res&&res.ok?'Winner. is in game. Press the menu key in Minecraft to open modules.':('Launch failed: '+((res&&res.message)||'unknown error'));
  }catch(e){ status.textContent='Launch failed: '+(e.message||e); }
  if(off)off(); btn.disabled=false; btn.textContent='Launch';
});
