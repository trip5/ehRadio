// script2.js replaces formerly 4 .js files and is used in various places outside of the main player.html

// ===== IR Recorder functionality for ir.html =====

var irloaded=false;
function checkSelect(){
  var elements = document.getElementsByClassName("irradio");
  var chkid = 0;
  for (var i = 0; i < elements.length; i++) {
      elements[i].classList.remove("active");
      elements[i].parentElement.getElementsByClassName("irrecordvalue")[0].classList.remove("active");
      if(elements[i]===this) chkid=i;
  }
  var ts = this!==window?this:elements[0];
  ts.classList.add("active");
  ts.parentElement.getElementsByClassName("irrecordvalue")[0].classList.add("active");
  if(this!==window) websocket.send('chkid='+chkid);
  document.getElementById('protocol').innerText="";
}

// Caption shown under the "Codes for button" title, explaining what the selected button does.
// Keys are literal strings so src/locale/www_tool.py can discover them (t() pattern scan).
function irCaption(irid){
  switch(irid){
    case 'power':  return t('msg_ir_standby', 'toggle standby');
    case 'mute':   return t('msg_ir_mute',    'mute');
    case 'up':     return t('msg_ir_up',      'volume up');
    case 'down':   return t('msg_ir_down',    'volume down');
    case 'prev':   return t('msg_ir_prev',    'previous station/track');
    case 'next':   return t('msg_ir_next',    'next station/track');
    case 'play':   return t('msg_ir_play',    'start/stop playing');
    case 'mode':   return t('msg_ir_mode',    'mode switch (stations/SD)');
    case 'hash':   return t('msg_ir_hash',    'enter playlist / cancel number mode');
    default: return '';
  }
}
function setIrCaption(irid){
  var el = document.getElementById("irrecordcaption");
  if(el) el.textContent = irCaption(irid);
}

function irbuttonClick(){
  var elements = document.getElementsByClassName("irbutton");
  var hasactive = this.classList.contains("active");
  for (var i = 0; i < elements.length; i++) {
    elements[i].classList.remove("active");
  }
  // Buttons are identified by their data-irid name (not by DOM order); -1 stops recording.
  var irid = '-1';
  if(!hasactive) {
    irid = this.getAttribute('data-irid') || '-1';
    document.getElementById("irrecordtitle").innerHTML = t('msg_codes_for_button', 'Codes for button') + '<br /> <span>'+this.innerHTML+'</span>';
    document.getElementById("irrecord").classList.remove("hidden");
    document.getElementById("irstartrecord").classList.add("hidden");
    this.classList.add("active");
    checkSelect();
    setIrCaption(irid);
  }else{
    document.getElementById("irrecord").classList.add("hidden");
    document.getElementById("irstartrecord").classList.remove("hidden");
    setIrCaption(null);
  }
  document.getElementById('protocol').innerText="";
  websocket.send('irbtn='+irid);
}
function backRecord(){
  var elements = document.getElementsByClassName("irbutton");
  for (var i = 0; i < elements.length; i++) {
    elements[i].classList.remove("active");
  }
  document.getElementById("irrecord").classList.add("hidden");
  document.getElementById("irstartrecord").classList.remove("hidden");
  setIrCaption(null);
  websocket.send('irbtn=-1');
}
function irClear(el){
  el.parentElement.getElementsByClassName("irrecordvalue")[0].innerText="";
  document.getElementById('protocol').innerText="";
  websocket.send('irclr='+el.parentElement.getElementsByClassName("irradio")[0].getAttribute('data-id'));
}
function initControls(){
  if(irloaded) return;
  irloaded=true;
  var elements = document.getElementsByClassName("irbutton");
  for (var i = 0; i < elements.length; i++) {
      elements[i].addEventListener('click', irbuttonClick, false);
  }
  elements = document.getElementsByClassName("irradio");
  for (var i = 0; i < elements.length; i++) {
      elements[i].addEventListener('click', checkSelect, false);
  }
}

// ===== Update notice for the settings Update row =====

// GENERATOR_URL arrives as generatorurl.js, which the standalone pages never load
function showGeneratorLink() {
  if (typeof generatorUrl !== 'string' || generatorUrl === '') return;
  document.querySelectorAll('.generator-link').forEach(function(el) {
    el.href = generatorUrl;
    el.classList.remove('hidden');
  });
}

// One notice for every build: the version as text, or the button where OTA can act on it
function setUpdateNotice(available, version) {
  const row = getId('newversionrow');
  if (row) row.classList.toggle('hidden', !available);
  const badge = getId('update_available');
  if (badge) badge.classList.toggle('hidden', !available);
  if (!available) return;
  const msg = getId('newversionmsg');
  const ver = getId('newversion');
  const btn = getId('check_online_update');
  if (onlineUpdCapable && btn) {
    btn.dataset.action = 'start';
    btn.value = t('msg_update_to', 'Update to {0}', version);
    btn.disabled = false;
    btn.classList.remove('hidden');
    if (msg) msg.classList.add('hidden');
  } else {
    if (ver) ver.textContent = version;
    if (btn) btn.classList.add('hidden');
    if (msg) msg.classList.remove('hidden');
  }
}

function initOnlineUpdateChecker() {
  showGeneratorLink();
  setUpdateNotice(typeof newVerAvailable !== 'undefined' && newVerAvailable,
    typeof newVerVersion === 'string' ? newVerVersion : '');
}

function checkOnlineUpdate(button) {
  if (button.dataset.action !== 'start') return;
  console.log("Starting online update via HTTP");
  // Show and reset progress bar
  const bar = getId('updateprogress');
  if (bar) { bar.hidden = false; bar.value = 0; }

  button.disabled = true;
  fetch('/onlineupdatestart')
    .then(response => response.text())
    .then(data => {
      console.log("Start update response:", data);
      // Prepare UI: hide form, show status and progress bar
      const status = getId('uploadstatus');
      if (status) status.innerHTML = t('lbl_starting_online_update', 'Starting online update...');
      const form = getId('updateform');
      if (form) form.classList.add('hidden');
      const progress = getId('updateprogress');
      if (progress) { progress.value = 0; progress.hidden = false; }
      button.classList.add('hidden');
      // WebSocket messages will drive progress
    })
    .catch(error => {
      console.error("Error starting update:", error);
      button.disabled = false;
      const status = getId('uploadstatus');
      if (status) status.innerHTML = t('lbl_error_starting_online_update', 'Error starting online update');
      const form = getId('updateform');
      if (form) form.classList.remove('hidden');
      const progress = getId('updateprogress');
      if (progress) { progress.hidden = true; progress.value = 0; }
      button.classList.remove('hidden');
    });
}

// ===== Shared station preview/play functionality for search and playlist editor =====

function sendStationAction(name, url, addtoplaylist) {
  if (!name || !url) {
    console.error('Invalid station data:', { name, url });
    return;
  }
  
  const label = addtoplaylist ? "Added to playlist: " : "Preview: ";
  const formData = new URLSearchParams();
  formData.append('name', name);
  formData.append('url', url);
  formData.append('addtoplaylist', addtoplaylist);
  
  fetch('/search', {
    method: 'POST',
    headers: { 'Content-Type': 'application/x-www-form-urlencoded' },
    body: formData
  })
  .then(response => {
    if (!response.ok) throw new Error('Action failed');
    return response.text();
  })
  .then(responseText => {
    console.log(label + name, 'Response:', responseText);
  })
  .catch(error => console.error('Error sending station action:', error));
}
