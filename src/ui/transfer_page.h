// SPDX-License-Identifier: GPL-3.0-or-later
// No external resources. The PIN stays in the QR fragment until POST.
#define PAGE "<!doctype html><html lang=en><meta charset=utf-8>" \
"<meta name=viewport content='width=device-width,initial-scale=1'>" \
"<title>Tumblefly transfer</title><style>" \
"*{box-sizing:border-box}body{background:#101622;color:#edf4ff;font:16px/1.5 system-ui;" \
"margin:auto;max-width:46rem;padding:1rem}h1{font-size:1.55rem;margin:0}h1,b,a{color:#62ebc1}" \
"p,small{color:#b7c9e2}button,input,select{font:inherit;border:0;border-radius:.4rem;" \
"padding:.7rem;background:#26354c;color:inherit;max-width:100%}button{background:#62ebc1;" \
"color:#101622;font-weight:bold;cursor:pointer}a{display:block;padding:.8rem 0;" \
"overflow-wrap:anywhere;border-bottom:1px solid #38485f}small{display:block}" \
"output{display:block;color:#ffcb78;margin:1rem 0;overflow-wrap:anywhere}" \
"section{border:2px dashed #607893;border-radius:.8rem;padding:1rem;margin-top:1rem}" \
"progress{width:100%;accent-color:#62ebc1}</style><h1>Tumblefly / Transfer</h1>" \
"<p>Trusted home Wi-Fi only. HTTP is unencrypted.</p><output id=msg aria-live=polite></output>"

static const char login_page[]=PAGE
"<form><label>Brick PIN <input id=pin inputmode=numeric pattern='[0-9]{6}' maxlength=6 "
"size=7 autocomplete=off required></label> <button>Connect</button></form>"
"<script>const pin=document.querySelector('input'),msg=document.querySelector('output');"
"async function login(){try{let r=await fetch('/login',{method:'POST',body:pin.value});"
"if(r.ok)location.replace('/');else msg.textContent=await r.text()}catch{msg.textContent='Check Wi-Fi and the Transfer screen.'}}"
"document.forms[0].onsubmit=e=>{e.preventDefault();login()};"
"if(/^#[0-9]{6}$/.test(location.hash)){pin.value=location.hash.slice(1);history.replaceState(null,'','/');login()}"
"</script></html>";

static const char files_page[]=PAGE
"<select aria-label=Folder id=folder><option value=exports>Exports and jams</option>"
"<option value=samples>Samples</option><option value=songs>Songs</option>"
"<option value=sounds>My Sounds</option><option value=instruments>Instruments</option></select> "
"<button id=refresh>Refresh</button>"
"<section hidden id=drop>Drop files here or choose files<br><input id=pick multiple type=file>"
"<small id=note></small><progress value=0 max=1></progress></section>"
"<p id=where></p><div id=list></div><button hidden id=more>More files</button>"
"<script>const el=id=>document.getElementById(id),msg=el('msg'),folder=el('folder'),list=el('list'),"
"drop=el('drop'),pick=el('pick'),bar=document.querySelector('progress'),more=el('more');"
"let dir='',page=0,busy=false,serial=0;"
"const types={songs:'.tfly',samples:'.wav',sounds:'.tfs'};"
"function status(s){msg.textContent=s}"
"function link(label,url){let a=document.createElement('a');a.textContent=label;a.href=url;list.append(a);return a}"
"async function show(path,append=false){let id=++serial;dir=path;more.hidden=true;"
"if(!append){list.replaceChildren();page=0;drop.hidden=!types[path];pick.accept=types[path]||'';"
"el('note').textContent='200 MiB maximum. '+({samples:'PCM16 mono or stereo. Library limit 8 MiB per sample. Larger files are stored only.',"
"songs:'Use 01.tfly through 16.tfly for the song picker.',sounds:'TFS patches up to 4 KiB. Use a unique sound name.'}[path]||'');"
"el('where').textContent=path+'/';if(path.includes('/'))link('Back to instruments','#').onclick=e=>{e.preventDefault();show('instruments')}}"
"try{let r=await fetch('/list/'+page+'/'+path);if(r.status===401)return location.reload();"
"if(!r.ok)throw Error(await r.text());let rows=await r.json();if(id!==serial)return;"
"for(let [name,size,date] of rows){let file=path+'/'+encodeURIComponent(name);"
"let a=link(name+(size<0?'/':''),size<0?'#':'/file/'+file);"
"if(size<0)a.onclick=e=>{e.preventDefault();show(file)};else a.download=name;"
"let d=document.createElement('small');d.textContent=(size<0?'':size.toLocaleString()+' bytes · ')+new Date(date*1000).toLocaleString();a.append(d)}"
"if(!rows.length&&!append)list.append('Empty folder');more.hidden=rows.length<64;page++}"
"catch(e){status(e.message)}}"
"function upload(file,url,replace){return new Promise((ok,fail)=>{let x=new XMLHttpRequest();x.open('PUT',url);"
"if(replace)x.setRequestHeader('X-Replace','yes');x.upload.onprogress=e=>{if(e.lengthComputable)bar.value=e.loaded/e.total};"
"x.onload=()=>x.status===201?ok(x.responseText):fail(Error(x.responseText||'Upload failed'));"
"x.onerror=()=>fail(Error('Connection lost. Refresh and check the file.'));x.send(file)})}"
"async function send(files){if(busy||!types[dir])return;busy=folder.disabled=pick.disabled=true;"
"try{for(let f of files){bar.value=0;if(!f.name.toLowerCase().endsWith(types[dir])||f.size>209715200)"
"throw Error('Choose a '+types[dir]+' file up to 200 MiB.');"
"let url='/file/'+dir+'/'+encodeURIComponent(f.name),r=await fetch(url,{method:'HEAD'});"
"if(r.status===401)return location.reload();if(!r.ok&&r.status!==404)throw Error('Unavailable file name');"
"if(r.ok&&!confirm(f.name+' — Replace?')){status('Kept '+f.name);continue}"
"status('Sending '+f.name);let result=await upload(f,url,r.ok);bar.value=1;status(f.name+' · '+result)}}"
"catch(e){status(e.message)}finally{busy=folder.disabled=pick.disabled=false;pick.value='';show(dir)}}"
"pick.onchange=()=>send(Array.from(pick.files));document.ondragover=e=>e.preventDefault();"
"document.ondrop=e=>{e.preventDefault();send(Array.from(e.dataTransfer.files))};"
"folder.onchange=()=>{status('');show(folder.value)};el('refresh').onclick=()=>show(folder.value);"
"more.onclick=()=>show(dir,true);show(folder.value);"
"setInterval(()=>fetch('/ping').then(r=>{if(r.status===401)location.reload()}).catch(()=>status('Transfer offline')),15000)"
"</script></html>";
