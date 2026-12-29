// Fixed in-memory snapshot. No disk-backed history or background telemetry.
let health=null,signal=[],healthAt=0
function clearHealth(){health=null;signal=[];healthAt=0}
function readHealth(line){
 const [name,...parts]=line.trim().split(/ +/)
 if(name!=='HEALTH'&&name!=='SIGNAL')return false
 if(!parts.every(x=>/^-?\d{1,10}$/.test(x)))return true
 if(name==='HEALTH'&&parts.length===19){health=parts.map(Number);healthAt=Date.now()}
 if(name==='SIGNAL'&&parts.length<=30)signal=parts.map(Number)
 if(page===5)renderHealth()
 return true
}
function healthPanel(){
 return '<div id="monitor"></div>'+connectButton+'<button id="snapshot" disabled>'+t('Save snapshot','Momentopname opslaan')+'</button><p class="fine">'+t('RAM only · Last 30 signal samples. Counters reset when the puck loses power. A long report gap can also mean no movement.','Alleen RAM · Laatste 30 signaalmetingen. Tellers worden gewist als de puck stroom verliest. Een lange pauze kan ook betekenen dat je niets bewoog.')+'</p>'
}
function saveHealth(){
 if(!health||Date.now()-healthAt>3500)return
 const columns='uptime_ms,rssi_dbm,interval_1.25ms,timeout_10ms,tx_dbm,disconnects,reason,usb_errors,rumble_errors,longest_gap_ms,usb_sent,usb_recoveries,ble_stalls,sleep_disconnects,heap_headroom_bytes,main_stack_min_bytes,usb_stack_min_bytes,ble_stack_min_bytes,last_loss_ms'
 const csv=columns+',signal_dbm_old_to_new\r\n'+health.map((x,i)=>[1,4].includes(i)&&x===127?'':x).join(',')+','+signal.map(x=>x===127?'NA':x).join(' ')+'\r\n'
 const a=document.createElement('a')
 a.href=URL.createObjectURL(new Blob([csv],{type:'text/csv'}))
 a.download='Stadia-Health-1.7-'+Date.now()+'.csv';a.click();setTimeout(()=>URL.revokeObjectURL(a.href),3000)
}
function renderHealth(){
 const panel=$('#monitor')
 if(!panel)return
 const live=!!status&&Date.now()-last<3500,valid=live&&health&&Date.now()-healthAt<3500
 $('#snapshot').disabled=!valid
 if(!valid){
  panel.textContent=!live?t('Connect your puck to see live measurements.','Verbind de puck voor live metingen.'):status.version!=='1.7'?t('Install firmware 1.7 first.','Installeer eerst firmware 1.7.'):t('Waiting for data…','Wachten op gegevens…')
  return
 }
 const [ms,db,interval,timeout,tx,lost,reason,usb,motor,gap,sent,resets,stalls,sleep,ram,mainStack,usbStack,bleStack,at]=health
 const duration=n=>Math.floor(n/3600000)+'h '+Math.floor(n/60000)%60+'m '+Math.floor(n/1000)%60+'s'
 const row=(k,v)=>'<div><span>'+k+'</span><b>'+v+'</b></div>'
 const metric=(n,unit)=>status.ready&&n!==127?n+unit:'—'
 const reasonText=({8:t('Timeout','Time-out'),19:t('Remote closed','Controller verbrak'),22:t('Local closed','Puck verbrak'),62:t('Link failed','Koppeling mislukt')})[reason]||t('BLE code','BLE-code')
 const bars=signal.map(n=>'<i title="'+(n===127?'—':n+' dBm')+'" class="'+(n===127?'na':n< -80?'weak':'')+'" style="height:'+(n===127?3:Math.max(4,Math.min(100,(n+105)*1.45)))+'%"></i>').join('')
 panel.innerHTML='<div class="signalHead"><span>'+t('Signal · last 30 samples','Signaal · laatste 30 metingen')+'</span><strong>'+metric(db,' dBm')+'</strong></div><div class="spark">'+bars+'</div><div class="gridHealth">'+
 row(t('BLE interval','BLE-interval'),interval?metric(interval*1.25,' ms'):'—')+row(t('Radio output','Zendvermogen'),metric(tx,' dBm'))+
 row(t('Supervision timeout','BLE-time-out'),timeout?metric(timeout*10,' ms'):'—')+row(t('Uptime','Bedrijfstijd'),duration(ms))+
 row(t('Link losses','Verbrekingen'),lost)+row('USB Sleep',sleep)+row(t('USB errors','USB-fouten'),usb)+row(t('Rumble errors','Rumblefouten'),motor)+
 row(t('Longest input gap','Langste invoerpauze'),gap+' ms')+row(t('USB reports','USB-rapporten'),sent)+
 row(t('USB recoveries','USB-herstel'),resets)+row(t('BLE watchdog','BLE-bewaking'),stalls)+'</div><div class="fine">'+
 t('Last disconnect','Laatste verbreking')+' · '+(lost?reasonText+' (0x'+reason.toString(16).toUpperCase()+') · '+duration((ms-at)>>>0)+t(' ago',' geleden'):'—')+'<br>'+
 t('Heap headroom','Heapruimte')+' '+Math.round(ram/1024)+' KiB · '+t('Min. stack left','Min. stack over')+' (main / USB / BLE) '+mainStack+' / '+usbStack+' / '+bleStack+' B</div>'
}
