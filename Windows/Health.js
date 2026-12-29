// Fixed in-memory snapshot. No disk-backed history or background telemetry.
let metrics=[],health=null,signal=[],healthAt=0
function clearHealth(){metrics=[];health=null;signal=[];healthAt=0}
function readHealth(line){
 const [name,...parts]=line.trim().split(/ +/)
 if(name!=='METRICS'&&name!=='HEALTH'&&name!=='SIGNAL')return false
 if(!parts.every(x=>/^-?\d{1,10}$/.test(x)))return true
 if(name==='HEALTH'&&parts.length===19){health=parts.map(Number);healthAt=Date.now()}
 if(name==='METRICS'&&parts.length===11)metrics=parts.map(Number)
 if(name==='SIGNAL'&&parts.length<=120)signal=parts.map(Number)
 if(page===5)renderHealth()
 return true
}
function healthPanel(){
 return '<div id="monitor"></div><label><input id="adaptive" type="checkbox" disabled> '+t('Adaptive radio · experimental, RAM only','Automatisch zendvermogen · experimenteel, alleen RAM')+'</label><br>'+connectButton+'<button id="snapshot" disabled>'+t('Save snapshot','Momentopname opslaan')+'</button><button id="resetStats" disabled>'+t('Reset counters','Tellers wissen')+'</button><p class="fine">'+t('RAM only · Last 120 signal samples. Counters reset when the puck loses power. A long report gap can also mean no movement.','Alleen RAM · Laatste 120 signaalmetingen. Tellers worden gewist als de puck stroom verliest. Een lange pauze kan ook betekenen dat je niets bewoog.')+'</p>'
}
function saveHealth(){
 if(!health||Date.now()-healthAt>3500)return
 const columns='uptime_ms,rssi_dbm,interval_1.25ms,timeout_10ms,tx_dbm,disconnects,reason,usb_errors,rumble_errors,longest_gap_ms,usb_sent,usb_recoveries,ble_stalls,sleep_disconnects,heap_headroom_bytes,main_stack_min_bytes,usb_stack_min_bytes,ble_stack_min_bytes,last_loss_ms'
 const csv=columns+',hz_x10,jitter_ms_x100,gaps_51_250ms,reconnect_ms,rumble_recovered,soft_usb_recovered,manual_reconnects,adaptive,minutes_left,long_charge,active_intervals,signal_dbm_old_to_new\r\n'+health.map((x,i)=>[1,4].includes(i)&&x===127?'':x).join(',')+','+(metrics.length?metrics:Array(11).fill('')).join(',')+','+signal.map(x=>x===127?'NA':x).join(' ')+'\r\n'
 const a=document.createElement('a')
 a.href=URL.createObjectURL(new Blob([csv],{type:'text/csv'}))
 a.download='Stadia-Health-1.8-'+Date.now()+'.csv';a.click();setTimeout(()=>URL.revokeObjectURL(a.href),3000)
}
function renderHealth(){
 const panel=$('#monitor')
 if(!panel)return
 const live=!!status&&Date.now()-last<3500,valid=live&&health&&Date.now()-healthAt<3500
 $('#snapshot').disabled=!valid
 $('#resetStats').disabled=$('#adaptive').disabled=!valid||status.version!=='1.8'||!metrics.length
 $('#adaptive').checked=valid&&!!metrics[7]
 if(!valid){
  panel.textContent=!live?t('Connect your puck to see live measurements.','Verbind de puck voor live metingen.'):status.version!=='1.8'?t('Install firmware 1.8 first.','Installeer eerst firmware 1.8.'):t('Waiting for data…','Wachten op gegevens…')
  return
 }
 const [ms,db,interval,timeout,tx,lost,reason,usb,motor,gap,sent,resets,stalls,sleep,ram,mainStack,usbStack,bleStack,at]=health
 const duration=n=>Math.floor(n/3600000)+'h '+Math.floor(n/60000)%60+'m '+Math.floor(n/1000)%60+'s'
 const row=(k,v)=>'<div><span>'+k+'</span><b>'+v+'</b></div>'
 const metric=(n,unit)=>status.ready&&n!==127?n+unit:'—'
 const reasonText=({8:t('Timeout','Time-out'),19:t('Remote closed','Controller verbrak'),22:t('Local closed','Puck verbrak'),62:t('Link failed','Koppeling mislukt')})[reason]||t('BLE code','BLE-code')
 const [rate,jitter,odd,rejoin,motorOk,softOk,manual,auto,minutes,longCharge,count]=metrics
 const samples=signal.filter(n=>n<0&&n>=-127)
 const avg=samples.length?Math.round(samples.reduce((a,b)=>a+b)/samples.length)+' dBm':'—'
 const low=samples.length?Math.min(...samples)+' dBm':'—'
 const bars=signal.map((n,i)=>'<i title="'+(n===127?'—':n+' dBm')+'" class="'+(n===127?'na':n< -80?'weak':'')+'" style="grid-column:'+(121-signal.length+i)+';height:'+(n===127?3:Math.max(4,Math.min(100,(n+105)*1.45)))+'%"></i>').join('')
 panel.innerHTML='<div class="signalBox"><div class="signalHead"><span>'+t('Signal · last 120 samples','Signaal · laatste 120 metingen')+'</span><strong>'+metric(db,' dBm')+'</strong></div><div class="spark">'+bars+'</div></div><div class="gridHealth">'+
 row(t('Average signal','Gemiddeld signaal'),avg)+row(t('Weakest signal','Zwakste signaal'),low)+
 row(t('Active input','Actieve invoer'),count?(rate/10).toFixed(1)+' Hz':'—')+row('Jitter',count>1?(jitter/100).toFixed(2)+' ms':'—')+
 (metrics.length?row(t('Gaps 51–250 ms','Pauzes 51–250 ms'),odd)+row(t('Last reconnect','Laatste herstel'),rejoin?rejoin+' ms':'—')+
 row(t('USB soft recovery','USB zonder reset'),softOk)+row(t('Rumble recovered','Trilling hersteld'),motorOk)+
 row(t('Manual reconnects','Handmatig verbonden'),manual)+row(t('Play time left ≈','Speeltijd over ≈'),status.ready&&minutes>=0?Math.floor(minutes/60)+'h '+minutes%60+'m':'—'):'')+
 row(t('BLE interval','BLE-interval'),interval?metric(interval*1.25,' ms'):'—')+row(t('Radio output','Zendvermogen'),metric(tx,' dBm'))+
 row(t('Supervision timeout','BLE-time-out'),timeout?metric(timeout*10,' ms'):'—')+row(t('Uptime','Bedrijfstijd'),duration(ms))+
 row(t('Link losses','Verbrekingen'),lost)+row('USB Sleep',sleep)+row(t('USB errors','USB-fouten'),usb)+row(t('Rumble errors','Rumblefouten'),motor)+
 row(t('Longest input gap','Langste invoerpauze'),gap+' ms')+row(t('USB reports','USB-rapporten'),sent)+
 row(t('USB recoveries','USB-herstel'),resets)+row(t('BLE watchdog','BLE-bewaking'),stalls)+'</div><div class="fine">'+
 (longCharge&&status.ready?t('Charging for 3+ hours · check battery<br>','Al 3 uur aan het laden · controleer de accu<br>'):'')+
 t('Last disconnect','Laatste verbreking')+' · '+(lost?reasonText+' (0x'+reason.toString(16).toUpperCase()+') · '+duration((ms-at)>>>0)+t(' ago',' geleden'):'—')+'<br>'+
 t('Heap headroom','Heapruimte')+' '+Math.round(ram/1024)+' KiB · '+t('Min. stack left','Min. stack over')+' (main / USB / BLE) '+mainStack+' / '+usbStack+' / '+bleStack+' B</div>'
}
