const keyboard=[];
function addKeys(start,labels){labels.split('|').forEach((label,i)=>keyboard[start+i]=label)}
keyboard[0]='Uit';
addKeys(4,[...'ABCDEFGHIJKLMNOPQRSTUVWXYZ1234567890'].join('|'));
addKeys(40,'Enter|Esc|Backspace|Tab|Spatie|-|=|[|]|\\|#|;|Apostrof|Accent grave|Komma|Punt|/|Caps Lock');
for(let i=0;i<12;i++){keyboard[58+i]='F'+(1+i);keyboard[104+i]='F'+(13+i)}
addKeys(70,'Print Screen|Scroll Lock|Pause|Insert|Home|Page Up|Delete|End|Page Down|Pijl rechts|Pijl links|Pijl omlaag|Pijl omhoog|Num Lock|Num /|Num *|Num -|Num +|Num Enter|Num 1|Num 2|Num 3|Num 4|Num 5|Num 6|Num 7|Num 8|Num 9|Num 0|Num punt|ISO extra toets|Contextmenu|Power|Num =');
addKeys(116,'Execute|Help|Menu|Select|Stop|Again|Undo|Cut|Copy|Paste|Find|Mute|Volume +|Volume -|Lock Caps|Lock Num|Lock Scroll|Num komma|Num = AS400');
addKeys(224,'Ctrl links|Shift links|Alt links|Windows links|Ctrl rechts|Shift rechts|Alt rechts (AltGr)|Windows rechts');
for(let i=135;i<153;i++)keyboard[i]=i<144?'International '+(i-134):'Lang '+(i-143);
addKeys(153,'Alt Erase|SysRq|Cancel|Clear|Prior|Return|Separator|Out|Oper|Clear Again|CrSel|ExSel');
addKeys(176,'00|000|Duizendtal|Decimaal|Valuta|Subvaluta|(|)|{|}|Tab|Backspace|A|B|C|D|E|F|XOR|^|%|<|>|&|&&|Verticale streep|Dubbele streep|:|#|Spatie|@|!|MS|MR|MC|M+|M-|M*|M/|±|Clear|CE|Bin|Oct|Dec|Hex'.split('|').map(x=>'Num '+x).join('|'));
keyboard[1]='Screenshot (Win + Print Screen)'
const english={0:'Disabled',44:'Space',52:'Apostrophe',53:'Grave accent',54:'Comma',55:'Period',79:'Right arrow',80:'Left arrow',81:'Down arrow',82:'Up arrow',99:'Num decimal',100:'ISO extra key',101:'Context menu',133:'Num comma',178:'Num thousands',179:'Num decimal separator',180:'Num currency',181:'Num subcurrency',201:'Num vertical bar',202:'Num double bar',205:'Num space',224:'Left Ctrl',225:'Left Shift',226:'Left Alt',227:'Windows key (left)',228:'Right Ctrl',229:'Right Shift',230:'Right Alt (AltGr)',231:'Right Windows'}
function label(k){return nl?(k===227?'Windows-toets (links)':keyboard[k]):english[k]||keyboard[k]}
let waiting='',timeout
function mapPanel(){
 return '<h2>'+t('Button assignments','Knoptoewijzing')+'</h2><p id="hint"></p>'+
 '<label>'+t('Capture · square','Capture · vierkant')+'<select id="capture"></select></label>'+
 '<label>'+t('Assistant · four dots','Assistent · vier bolletjes')+'<select id="assistant"></select></label>'+
 '<label>Stadia<select id="home"></select></label>'+
 '<button id="save" class="primary">'+t('Save to puck','Opslaan op puck')+'</button><button id="defaults">'+t('Defaults','Standaard')+'</button><br>'+connectButton
}
function initMap(){
 for(const el of [$('#capture'),$('#assistant'),$('#home')]){
  if(el.id==='home')for(const [v,s] of [[2,'Xbox Guide'],[232,'Steam · Stadia Battery'],[3,'Xbox Game Bar (Win + G)']])el.add(new Option(s,v))
  for(const k of [1,227,0,...keyboard.map((v,k)=>k).filter(k=>k>1&&k!==227)])el.add(new Option(label(k),k))
  el.onchange=()=>{msg('');refreshMap()}
 }
 $('#capture').value=1;$('#assistant').value=227;$('#home').value=2
 $('#defaults').onclick=()=>{$('#capture').value=1;$('#assistant').value=227;$('#home').value=2;msg('');refreshMap()}
 const fields=['#capture','#assistant','#home'].map($)
 const exp=document.createElement('button'),imp=document.createElement('button'),file=document.createElement('input')
 exp.textContent=t('Export buttons','Knoppen exporteren')
 imp.textContent=t('Import buttons','Knoppen importeren')
 file.type='file';file.accept='.json'
 $('#defaults').after(exp,imp)
 exp.onclick=()=>{
  const a=document.createElement('a')
  a.href=URL.createObjectURL(new Blob([JSON.stringify({format:'Stadia-1.9',buttons:fields.map(el=>Number(el.value))})],{type:'application/json'}))
  a.download='Stadia-Buttons-1.9.json';a.click();setTimeout(()=>URL.revokeObjectURL(a.href),3000)
 }
 imp.onclick=()=>{if(!waiting){file.value='';file.click()}}
 file.onchange=async()=>{
  try{
   const f=file.files[0];if(!f||f.size>4096)throw Error()
   const cfg=JSON.parse(await f.text()),k=cfg.buttons
   if(waiting||!fields[0].isConnected||!['Stadia-1.9','Stadia-1.8'].includes(cfg.format)||!Array.isArray(k)||k.length!==3||
     !k.every((v,i)=>Number.isInteger(v)&&Array.from(fields[i].options).some(o=>o.value===String(v))))throw Error()
   fields.forEach((el,i)=>el.value=k[i]);refreshMap()
   msg(t('Preview loaded. Save to apply changes.','Voorbeeld geladen. Sla op om wijzigingen toe te passen.'))
  }catch{msg(t('Invalid button file.','Ongeldig knoppenbestand.'))}
 }
 $('#save').onclick=async()=>{
  if(!status?.keys||waiting||Date.now()-last>3500)return
  waiting=$('#capture').value+' '+$('#assistant').value+' '+$('#home').value
  refreshMap()
  timeout=setTimeout(()=>completeMap(false),3500)
  try{await send('MAP '+waiting)}catch{completeMap(false)}
 }
}
function completeMap(ok){
 if(!waiting)return
 clearTimeout(timeout)
 if(ok&&status)status.keys=waiting.split(' ')
 waiting=''
 if($('#save')){refreshMap();msg(ok?t('Saved on the puck.','Op de puck opgeslagen.'):t('Save not confirmed. Reconnect and check.','Opslaan niet bevestigd. Verbind opnieuw en controleer.'))}
}
function refreshMap(){
 if(!$('#save'))return
 let active=status&&Date.now()-last<3500, keys=active&&status.keys
 let id=keys?session+'-'+keys.join(','):''
 if(keys&&$('#save').dataset.loaded!==id){
  $('#capture').value=keys[0];$('#assistant').value=keys[1];$('#home').value=keys[2]
 }
 $('#save').dataset.loaded=id
 let chosen=$('#capture').value+' '+$('#assistant').value+' '+$('#home').value
 $('#save').disabled=!keys||!!waiting||chosen===keys.join(' ')||!chosen.trim()
 for(let e of [$('#capture'),$('#assistant'),$('#home'),$('#defaults')])e.disabled=!!waiting
 $('#hint').textContent=waiting?t('Saving…','Bezig met opslaan…'):keys?t('Steam requires Stadia Battery running on Windows x64. Other mappings work independently.','Steam vereist dat Stadia Battery draait op Windows x64. De overige functies werken zelfstandig.'):active?t('Update the puck to 1.9 in Firmware first.','Werk de puck eerst bij naar 1.9 via Firmware.'):t('Preview the options. Connecting loads the saved choices.','Bekijk de opties. Bij verbinden worden de opgeslagen keuzes geladen.')
}
