const $=s=>document.querySelector(s)
let nl=(localStorage.lang||location.hash.split('-').pop().replace('#',''))==='nl',page=location.hash.startsWith('#health-')?5:0,port,reader,session=0,status,last=0,working=false
const t=(a,b)=>nl?b:a, msg=x=>$('#msg').textContent=x
function controls(){
 let active=!!status&&Date.now()-last<3500
 $('#state').textContent=active?(status.ready?t('Controller connected','Controller verbonden'):t('Puck connected · waiting for controller','Puck verbonden · wacht op controller')):port?t('Checking USB…','USB controleren…'):t('Puck not connected to wizard','Puck niet verbonden met wizard')
 $('#stats').textContent=active?'v'+status.version+'   ·   '+status.frames+t(' input reports',' invoerrapporten'):''
 const v=active&&status.ready?status.battery:null
 const ok=Number.isInteger(v)&&v>=0&&v<=100
 $('#batteryLabel').textContent=t('Battery','Batterij')
 $('#percent').textContent=ok?v+'%':'—'
 $('#charge div').style.width=(ok?v:0)+'%'
 $('#power').classList.toggle('low',ok&&v>=10&&v<20)
 $('#power').classList.toggle('critical',ok&&v<10)
 $('#note').textContent=!active?'':status.battery===null?t('Update the puck to 1.8 for battery level.','Werk de puck bij naar 1.8 voor het batterijniveau.'):!status.ready?'':!ok?t('No battery reading yet','Nog geen batterijmeting'):v<20?t('Low battery · charge your controller','Batterij bijna leeg · laad je controller op'):''
 const diag=active&&status.raw!==undefined&&status.ready
 const pct=x=>x>=0&&x<=100?x+'%':'—'
 $('#diagnostics summary').textContent=t('Battery details','Batterijgegevens')
 $('#refresh').textContent=t('Read again','Opnieuw meten')
 $('#refresh').disabled=!diag
 $('#raw').textContent=diag?t('Last Bluetooth reading','Laatste Bluetooth-meting')+'  '+pct(status.raw)+'\n'+t('Recent notification','Recente melding')+'  '+pct(status.notify):t('Connect a controller and a 1.8 puck.','Verbind een controller en een 1.8-puck.')
 if(active&&status.raw===undefined)$('#note').textContent=t('Update the puck to 1.8 for the tray icon.','Werk de puck bij naar 1.8 voor het taakbalkpictogram.')
 $('#usb').hidden=!diag
 if(diag){
  $('#usb').dataset.power=status.usb
  $('#usb').textContent=t(['USB power unknown','USB power connected','No USB power'],['USB-voeding onbekend','USB-voeding aangesloten','Geen USB-voeding'])[status.usb]
  if(!status.usb)$('#raw').textContent+='\n'+t('No USB power information from the controller.','De controller geeft geen informatie over USB-voeding door.')
  if(status.usb===1)$('#raw').textContent+='\n'+t('USB power alone does not confirm charging.','USB-voeding alleen bevestigt niet dat de accu oplaadt.')
  const state=v===100?t('Full','Vol'):status.charge===4&&ok?t('⚡ Probably charging','⚡ Waarschijnlijk aan het opladen'):status.charge===1?t('⚡ Charging','⚡ Bezig met opladen'):[2,3].includes(status.charge)?t('Discharging','Ontladen'):t('Charging status unknown','Laadstatus onbekend')
  const mismatch=+status.notify>=0&&+status.raw>=0&&Math.abs(+status.raw- +status.notify)>5
  $('#note').textContent=state+(mismatch?t(' · Readings disagree',' · Metingen verschillen'):'')
  if(status.charge===4&&ok)$('#raw').textContent+='\n'+t('Estimate based on two increases in ten minutes.','Schatting op basis van twee stijgingen in tien minuten.')
  if(mismatch){$('#percent').textContent='—';$('#charge div').style.width='0%'}
 }
 if(active&&status.version!=='1.8')$('#stats').textContent+='\n'+t('Version mismatch · see Firmware for 1.8','Versieverschil · zie Firmware voor 1.8')
 refreshMap()
 if(page===5)renderHealth()
 if($('#dfu'))$('#dfu').disabled=!active
 if($('#pair'))$('#pair').disabled=!active||status.link!==65535||!status.saved
 if($('#connect')){$('#connect').disabled=working;$('#connect').textContent=port?t('Disconnect','Verbinding sluiten'):t('Connect puck','Puck verbinden')}
}
const connectButton='<button id="connect" class="primary"></button>'
$('#refresh').onclick=async()=>{
 if(!status?.ready||status.raw===undefined)return
 try{await send('REFRESH');msg(t('New reading requested.','Nieuwe meting aangevraagd.'))}catch{msg(t('Reconnect the puck.','Verbind de puck opnieuw.'))}
}
function draw(){
 document.documentElement.lang=nl?'nl':'en'
 $('#lang').textContent=nl?'English':'Nederlands'
 $('nav').innerHTML=t(['Connect','Firmware','Pair','Buttons','Test','Connection Health'],['Verbinden','Firmware','Koppelen','Knoppen','Testen','Verbinding']).map((v,i)=>'<button class="'+(i===page?'active':'')+'" data-step="'+i+'">0'+(i+1)+'　'+v+'</button>').join('')
 document.querySelectorAll('nav button').forEach((el,i)=>el.onclick=()=>go(i))
 $('h1').textContent=t(['Set up your Stadia Controller','Install puck firmware','Pair with the puck','Map your buttons','Check your controls','Connection Health'],['Stel je Stadia-controller in','Installeer puckfirmware','Koppel met de puck','Stel je knoppen in','Controleer de bediening','Verbindingsstatus'])[page]
 $('section').innerHTML=[
 t('<h2>Before you connect</h2><p><strong>Your Stadia Controller must already have Google’s Bluetooth firmware.</strong> This wizard only updates the USB puck.</p><p>Plug in the nRF52840 puck. If it already runs Stadia firmware, choose its USB serial port. For a new board, go to Firmware.</p>','<h2>Voordat je begint</h2><p><strong>Je Stadia-controller moet de Bluetooth-firmware van Google al hebben.</strong> Deze wizard werkt alleen de USB-puck bij.</p><p>Sluit de nRF52840-puck aan. Draait er al Stadia-firmware op? Kies dan de seriële USB-poort. Ga bij een nieuw bord naar Firmware.</p>')+connectButton,
 t('<h2>nRF52840 Pro Micro · 1.8</h2><p>Already on 1.8? Skip this step. Updating replaces the current puck firmware. Check for an Adafruit UF2 bootloader and S140 6.1.2 at app offset 0x26000.</p><p>On a blank board, double-tap reset as shown in the manual. On a connected Stadia puck, use the button below.</p>','<h2>nRF52840 Pro Micro · 1.8</h2><p>Heb je al 1.8? Sla deze stap over. Een update vervangt de puckfirmware. Controleer de Adafruit UF2-bootloader en S140 6.1.2 met applicatiestart 0x26000.</p><p>Reset een nieuw bord twee keer volgens de handleiding. Gebruik bij een verbonden Stadia-puck de knop hieronder.</p>')+'<button id="dfu">'+t('Enter DFU mode','DFU-modus starten')+'</button><p>'+t('Save the UF2 and copy it to the puck drive containing INFO_UF2.TXT. After restart, reconnect in step 3.','Sla de UF2 op en kopieer hem naar het puckstation met INFO_UF2.TXT. Verbind na de herstart opnieuw in stap 3.')+'</p><a download class="primary" href="Stadia-XInput-nRF52840-1.8.uf2">'+t('Save UF2','UF2 opslaan')+'</a>',
 t('<h2>Hold Stadia + Y for 2 seconds</h2><p>When the light pulses orange, keep the controller near the puck. Pairing is automatic. Leave Windows Bluetooth settings closed.</p><p>Move a stick and check that the report count increases. To switch controllers, turn off the saved controller first.</p>','<h2>Houd Stadia + Y 2 seconden vast</h2><p>Laat de controller bij de puck zodra het lampje oranje pulseert. Koppelen gaat automatisch. Laat het Bluetooth-menu van Windows gesloten.</p><p>Beweeg een stick en controleer of de teller oploopt. Zet de opgeslagen controller eerst uit als je wilt wisselen.</p>')+connectButton+'<button id="pair">'+t('Find another controller','Andere controller zoeken')+'</button>',
 mapPanel(),
 t('<h2>Press A and move both sticks</h2><p>Select the Xbox input below. If multiple pucks are connected, check which one responds. You can also use Win + R → joy.cpl.</p>','<h2>Druk op A en beweeg beide sticks</h2><p>Kies de Xbox-invoer hieronder. Controleer bij meerdere pucks welke reageert. Je kunt ook Win + R → joy.cpl gebruiken.</p>')+'<select aria-label="Gamepad" id="pads"></select><div id="live"></div><button disabled id="rumble">'+t('Test vibration','Trilling testen')+'</button><p>'+t('Change Capture, Assistant and Stadia in Buttons.<br>Close this wizard to play.','Wijzig de drie extra knoppen onder Knoppen.<br>Sluit de wizard om te spelen.')+'</p>',
 healthPanel()
 ][page]
 $('#back').disabled=!page;$('#back').textContent=t('← Back','← Terug')
 $('#next').textContent=page===5?t('Finish','Afronden'):t('Next →','Verder →')
 $('#manual').href=t('Manual.txt','Handleiding.txt');$('#manual').textContent=t('Manual','Handleiding')
 if($('#connect'))$('#connect').onclick=()=>port?closePort():openPort()
 if($('#dfu'))$('#dfu').onclick=()=>action('DFU')
 if($('#pair'))$('#pair').onclick=()=>action('PAIR')
 if(page===3)initMap()
 if(page===5){
  $('#snapshot').onclick=saveHealth
  const command=async s=>{try{await send(s+'\nHEALTH')}catch{msg(t('Reconnect the puck.','Verbind de puck opnieuw.'))}}
  $('#resetStats').onclick=()=>{if(confirm(t('Clear signal history and counters?','Signaalhistorie en tellers wissen?')))command('RESETSTATS')}
  $('#adaptive').onchange=e=>command('TXAUTO '+Number(e.target.checked))
  if(port?.writable&&!port.writable.locked)send('HEALTH').catch(()=>{})
 }
 if($('#rumble'))$('#rumble').onclick=vibrate
 controls()
}
function go(i){page=i;msg('');draw()}
$('#lang').onclick=()=>{nl=!nl;localStorage.lang=nl?'nl':'en';go(page)}
$('#back').onclick=()=>go(page-1)
$('#next').onclick=async()=>{if(page<5)return go(page+1);await closePort();window.close();msg(t('Setup complete. You can close this window.','Klaar. Je kunt het venster sluiten.'))}
async function closePort(){
 const r=reader,p=port;completeMap(false);clearHealth();session++;port=reader=status=null;controls()
 try{await r?.cancel()}catch{}
 try{await p?.close()}catch{}
}
async function send(cmd){
 const w=port.writable.getWriter()
 try{await w.write(new TextEncoder().encode(cmd+'\n'))}finally{w.releaseLock()}
}
async function action(cmd){
 if(!status||Date.now()-last>3500||!confirm(cmd==='DFU'?t('Restart this Stadia puck in UF2 mode?','Deze Stadia-puck herstarten in UF2-modus?'):t('Forget the saved controller address?','Opgeslagen controlleradres vergeten?')))return
 try{await send(cmd);if(cmd==='DFU'){await closePort();msg(t('Look for the UF2 drive.','Zoek het UF2-station.'))}}catch{msg(t('Check the USB drive or reconnect.','Controleer het USB-station of verbind opnieuw.'))}
}
async function read(r,id){
 let buf='',decoder=new TextDecoder()
 try{while(id===session){
  const {done,value}=await r.read();if(done||session!==id)break
  let lines=(buf+decoder.decode(value,{stream:true})).split('\n');buf=lines.pop().slice(-1024)
  for(const l of lines){
   if(readHealth(l))continue
   if(l.startsWith('MAP ')){completeMap(l.trim()==='MAP OK '+waiting);continue}
   const m=l.trim().match(/^Stadia v([0-9.]+) saved=([01]) connecting=[01] link=(\d+) ready=([01]) frames=(\d+) rumble=[01](?: keys=(\d+),(\d+))?(?: battery=(-?\d+))?(?: raw=(-?\d+) notify=(-?\d+))?(?: home=(\d+) charge=([0-4]))?(?: usb=([012]))?$/)
   if(m){status={usb:+m[13]||0,charge:+m[12]||0,raw:m[9],notify:m[10],battery:m[8]===undefined?null:Number(m[8]),version:m[1],saved:+m[2],link:+m[3],ready:+m[4],frames:+m[5],keys:m[6]&&keyboard[m[6]]&&keyboard[m[7]]&&(keyboard[m[11]]||[2,3,232].includes(+m[11]))?[m[6],m[7],m[11]]:null};last=Date.now();controls()}
  }
 }}catch{}finally{r.releaseLock();if(id===session)await closePort()}
}
async function openPort(){
 msg('');working=true;controls()
 try{
  port=await navigator.serial.requestPort({filters:[{usbVendorId:0x045e,usbProductId:0x0e60}]})
  await port.open({baudRate:115200});reader=port.readable.getReader()
  const id=++session;read(reader,id)
  last=Date.now();await send('STATUS')
 }catch(e){await closePort();msg(t('No port opened. Use Edge or Chrome, close other serial tools or go to Firmware.','Geen poort geopend. Gebruik Edge of Chrome, sluit andere seriële tools of ga naar Firmware.'))}
 finally{working=false;controls()}
}
setInterval(async()=>{
 if(!port||working||!reader)return
 if(Date.now()-last>4500){await closePort();msg(t('No Stadia reply. Check the port.','Geen Stadia-antwoord. Controleer de poort.'));return}
 try{if(!port.writable.locked)await send(page===5?'STATUS\nHEALTH':'STATUS')}catch{await closePort()}
},800)
function gamepads(){return Array.from(navigator.getGamepads()).filter(g=>g&&g.mapping==='standard')}
setInterval(()=>{
 let s=$('#pads');if(!s)return
 let list=gamepads(),ids=list.map(g=>g.index).join(',')
 if(s.dataset.ids!==ids){
  s.dataset.ids=ids;s.replaceChildren(...list.map(g=>new Option((g.index+1)+' · '+g.id,g.index)))
  if(!list.length)s.add(new Option(t('Waiting for input','Wacht op invoer'),'-1'))
 }
 let g=list.find(g=>g.index===+s.value)
 $('#rumble').disabled=!g?.vibrationActuator?.playEffect
 $('#live').textContent=g?'L  '+g.axes.slice(0,2).map(x=>x.toFixed(2)).join('  ')+'   R  '+g.axes.slice(2,4).map(x=>x.toFixed(2)).join('  ')+'\n'+g.buttons.map((b,i)=>b.pressed?['A','B','X','Y','LB','RB','LT','RT','View','Menu','L3','R3','↑','↓','←','→','Guide'][i]:'').filter(Boolean).join(' '):''
},70)
async function vibrate(){
 try{let g=gamepads().find(g=>g.index===+$('#pads').value)
 let result=await g.vibrationActuator.playEffect('dual-rumble',{duration:350,strongMagnitude:.55,weakMagnitude:.4});if(result!=='complete')throw Error()
 msg(t('Test sent. Check the controller for vibration.','Test verzonden. Controleer of je trilling voelt.'))}catch{msg(t('Vibration unavailable.','Trilling niet beschikbaar.'))}
}
draw()
