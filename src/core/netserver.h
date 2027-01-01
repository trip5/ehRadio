#ifndef netserver_h
#define netserver_h

// ESP-IDF's FLAG_ATTR macro-generates a constexpr operator| that clashes with this library's own, which
// GCC reports as a spurious -Wattributes.  Scoped to the include so other attribute warnings stay visible.
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wattributes"
#include <ESPAsyncWebServer.h>
#pragma GCC diagnostic pop
#include "../displays/widgets/widgetsconfig.h"

// SDMANACTIVE is the file manager's own open/closed state, pushed so its page can follow the device without
// polling; it is deliberately NOT the play mode (see the case in netserver.cpp).
enum requestType_e : uint8_t  { PLAYLIST=1, STATION=2, STATIONNAME=3, ITEM=4, TITLE=5, VOLUME=6, NRSSI=7, BITRATE=8, MODE=9, EQUALIZER=10, BALANCE=11, PLAYLISTSAVED=12, GETINDEX=13, GETACTIVE=14, GETSYSTEM=15, GETSCREEN=16, GETLOCALE=17, GETWEATHER=18, GETCONTROLS=19, DSPON=20, SDPOS=21, SDLEN=22, SDSHUFFLE=23, SDINIT=24, GETPLAYERMODE=25, CHANGEMODE=26, SEARCH_DONE=27, SEARCH_FAILED=28, CURATED_INDEX_DONE=29, CURATED_PLAYLIST_DONE=30, CURATED_FAILED=31, GETMQTT=32, GETBATTERY=33, ARTWORK=34, PLAYLISTREADY=35, SDMANACTIVE=36, PLVALIDATE=37, GETSCREENSAVER=38, MUTESTATE=39, GETGOTOS=40, GETGOTO=41 };

// PSRAM-backed static file cache entry
struct CachedFile {
    char path[32];          /* URL path e.g. "/script.js" */
    const char* data;       /* PSRAM pointer (plain data, or NULL) */
    size_t size;            /* Size of plain data */
    const char* gzData;     /* PSRAM pointer (gzipped data, or NULL) */
    size_t gzSize;          /* Size of gzipped data */
    const char* contentType; /* MIME type string */
};

// PSRAM-backed static file cache — loads all WebUI files from LittleFS once at boot
class StaticFileCache {
public:
    StaticFileCache() : count(0) { memset(entries, 0, sizeof(entries)); }
    void loadAll();                 /* Read all wwwFiles[] from LittleFS into PSRAM */
    /* Load the cache once, at boot, before the audio ring; begin() calls it too and a second call is a no-op. */
    void prime();
    const CachedFile* find(const char* urlPath) const;  /* Lookup by URL path */
    bool invalidate(const char* urlPath);                /* Reload single file after update */
    void freeAll();                 /* Free all PSRAM allocations */
    size_t totalBytes() const;      /* Total PSRAM used by cached files */
private:
    static constexpr int MAX_ENTRIES = 32;
    CachedFile entries[MAX_ENTRIES];
    int count;
    bool _primed = false;           /* loadAll() has run against a mounted filesystem */
    void loadOne(const char* filename, int index);  /* Load single file into entries[index] */
};
enum import_e      : uint8_t  { IMDONE=0, IMPLAYLIST=1, IMWIFI=2 };
// The style of the two pages served with no WebUI files, held once in PROGMEM: each response
// streams head, this, tail. Theme-0 colours, since style.css and themes.css are not there; the
// logo paints itself, so it needs the two path rules below and an inline copy in #logo.
const char webPageStyle[] PROGMEM = R"(<style>
:root{--logo:#f81c00; --logo-shadow:#A80C02; --logo-text:#115fff; --page-bg:#000; --maintexts:#eecccc;}
html, body{margin: 0; padding: 0; height: 100%; background-color:var(--page-bg); color:var(--maintexts); font-size:20px; display:flex; flex-direction:column;}
hr{margin:20px 0;border:0; border-top:#555 1px solid;} p{text-align:center; margin-bottom:10px;} section{max-width:500px; text-align:center; margin:0 auto 30px auto; padding:20px; flex:1;}
.hidden{display:none;} a{color: #ccccee; font-size:14px; text-decoration: none; font-weight: bold;} a:hover{text-decoration: underline}
#copy{text-align: center; padding: 14px; font-size: 14px;}
input[type=file]{color:#ccc;} input[type=file]::file-selector-button, input[type=submit]{border:2px solid #eecccc;color:#000;padding:6px 16px; border-radius:25px; background-color:#eecccc;margin:0 6px; cursor:pointer;} input[type=file]:hover::file-selector-button, input[type=submit]:hover{background-color:#ccccee;border-color:#ccccee}
input[type=submit]{font-size:18px; padding:8px 26px; margin-top:10px; font-family:Times;} span{color:#ccc} .flex{display:flex; justify-content: space-around;margin-top:10px;}
input[type=text],input[type=password]{width:170px; background:#272727; color:#eecccc; padding:6px 12px; font-size:20px; border:#2d2d2d 1px solid; margin:4px 0 0 4px; border-radius:4px; outline:none;}
select{background:#272727; color:#eecccc; padding:4px 8px; font-size:16px; border:#2d2d2d 1px solid; border-radius:4px; margin-left:8px;}
#logo{text-align:center; padding:14px 0 0;} #logo svg{width:120px; height:auto;}
path#eh{fill:var(--logo); fill:url(#logo-gradient) #fff; stroke:var(--logo);}
path#radio{fill:var(--logo-text); stroke:var(--logo-text); stroke-width:.3px; filter:drop-shadow(1px 1px .8px rgba(0,0,0,.5));}
@media screen and (max-width:480px) {section{font-size:14px; max-width:100%; padding:10px;} h2{font-size:18px;} input[type=file]::file-selector-button, input[type=submit]{font-size:14px; padding:4px 12px; margin:0 3px;} input[type=text],input[type=password]{font-size:15px; width:140px; padding:4px 8px;} select{font-size:14px;} a{font-size:12px;}}
</style>)";
const char emptyfs_head[] PROGMEM = R"(
<!DOCTYPE html><html><head><meta name="viewport" content="width=device-width, initial-scale=1, minimum-scale=0.25"><meta charset="UTF-8">
<link rel="icon" type="image/png" href="/icon.png">
<title>WebUI Files Uploader</title>)";
const char emptyfs_tail[] PROGMEM = R"(
<script type="text/javascript" src="/variables.js"></script>
<script type="text/javascript" src="/locale.js"></script>
</head><body><section>
<div id="logo"></div>
<div id="localebox" style="text-align:center;padding:10px 20px 0;">
<span data-i18n="lbl_webui_locale">WebUI Locale</span>
<select id="localePicker"><option value="">Loading...</option></select>
</div>

<div id="uploader">
<h2 data-i18n="z_webui_uploader">WebUI Files Uploader</h2>
<hr />
<span data-i18n="z_select_webui_files">Select WebUI_Files.zip or ALL files from data/www/ and upload them using the form below</span>
<form action="/uploader" method="post" enctype="multipart/form-data">
<p><input type="file" name="www" id="www" multiple></p>
<p><input type="submit" name="submit" value="Upload Files" data-i18n="z_upload_files"></p>
</form>
<p id="uploadstatus"></p>
</div>

<div style="padding:10px 0 0;" id="wupload">
<h2 data-i18n="z_credentials">Credentials</h2>
<hr />
<form name="wifiform" method="post" enctype="multipart/form-data">
<div class="flex"><div><label for="ssid" data-i18n="z_ssid">SSID:</label><input type="text" id="ssid" name="ssid" value="" maxlength="30" autocomplete="off"></div>
<div><label for="pass" data-i18n="z_password">password:</label><input type="password" id="pass" name="pass" value="" maxlength="40" autocomplete="off"></div>
</div>
<p><input type="submit" name="submit" value="Save Credentials" data-i18n="z_save_credentials"></p>
</form>
</div>
</section>
<p><a href="/emergency" data-i18n="z_emergency_firmware_uploader">Emergency Firmware Uploader</a></p>
<div id="copy">powered by <a target="_blank" href="https://trip5.github.io/ehRadio/">ehRadio</a> | <span id="version"></span></div>
</body>
<script>
document.wifiform.action = `/${formAction}`;
if (playMode === 'player') {
document.getElementById("wupload").classList.add("hidden");
} else {
document.getElementById('uploader').classList.add("hidden");
}
document.getElementById("version").innerHTML=radioVersion;
fetch('/logo.svg').then(function(r){return r.text();}).then(function(s){document.getElementById('logo').innerHTML=s;});
var upform = document.querySelector('form[action="/uploader"]');
var upstatus = document.getElementById('uploadstatus');
var upbtn = upform ? upform.querySelector('input[type=submit]') : null;
var upinput = upform ? upform.querySelector('input[type=file]') : null;
function uploadFailed(){
if (upbtn) upbtn.disabled = false;
upstatus.textContent = t('msg_upload_failed', 'Upload Failed');
}
function uploadDone(){
upstatus.textContent = t('msg_upload_complete', 'Upload complete, rebooting...');
waitReady();
}
function pipeBytes(bytes, transform){
return new Response(new Blob([bytes]).stream().pipeThrough(transform)).arrayBuffer();
}
// A zip's entries as {name, bytes}: stored or deflated, read from the central directory
async function unzipEntries(buf){
var dv = new DataView(buf), u8 = new Uint8Array(buf);
var eocd = -1;
for (var i = buf.byteLength - 22; i >= Math.max(0, buf.byteLength - 65558); i--)
if (dv.getUint32(i, true) === 0x06054b50) { eocd = i; break; }
if (eocd < 0) throw new Error('not a zip');
var entries = dv.getUint16(eocd + 10, true);
var p = dv.getUint32(eocd + 16, true);
var out = [];
for (var k = 0; k < entries; k++) {
if (dv.getUint32(p, true) !== 0x02014b50) throw new Error('bad central directory');
var method = dv.getUint16(p + 10, true);
var comp = dv.getUint32(p + 20, true);
var nl = dv.getUint16(p + 28, true), el = dv.getUint16(p + 30, true), cl = dv.getUint16(p + 32, true);
var off = dv.getUint32(p + 42, true);
var name = new TextDecoder().decode(u8.subarray(p + 46, p + 46 + nl));
var from = off + 30 + dv.getUint16(off + 26, true) + dv.getUint16(off + 28, true);
var raw = u8.subarray(from, from + comp);
if (method === 0) out.push({ name: name, bytes: raw });
else if (method === 8) out.push({ name: name, bytes: new Uint8Array(await pipeBytes(raw, new DecompressionStream('deflate-raw'))) });
else throw new Error('unsupported zip method ' + method);
p += 46 + nl + el + cl;
}
return out;
}
// Every source is normalised the same way: plain bytes, then our own gzip as <name>.gz
async function buildForm(){
var picked = Array.prototype.slice.call(upinput.files || []);
var entries = [];
if (picked.length === 1 && /\.zip$/i.test(picked[0].name)) {
entries = await unzipEntries(await picked[0].arrayBuffer());
} else {
for (var i = 0; i < picked.length; i++)
entries.push({ name: picked[i].name, bytes: new Uint8Array(await picked[i].arrayBuffer()) });
}
var fd = new FormData();
for (var j = 0; j < entries.length; j++) {
var name = entries[j].name.split('/').pop();
if (!name || name.charAt(0) === '.') continue;
var bytes = entries[j].bytes;
if (/\.gz$/i.test(name)) {
name = name.slice(0, -3);
bytes = new Uint8Array(await pipeBytes(bytes, new DecompressionStream('gzip')));
}
fd.append('www', new File([await pipeBytes(bytes, new CompressionStream('gzip'))], name + '.gz'), name + '.gz');
}
return fd;
}
if (upform) upform.addEventListener('submit', function(ev){
ev.preventDefault();
if (upbtn) upbtn.disabled = true;
upstatus.textContent = '';
var bodySent = false;
var begun = false;
var xhr = new XMLHttpRequest();
function succeeded(){
if (begun) return;
begun = true;
uploadDone();
}
xhr.open('POST', '/uploader', true);
xhr.upload.onprogress = function(e){
if (e.lengthComputable && e.loaded >= e.total) { bodySent = true; succeeded(); }
};
xhr.upload.onload = function(){ bodySent = true; succeeded(); };
xhr.onload = function(){ bodySent = true; succeeded(); };
xhr.onerror = function(){
if (bodySent) succeeded(); else uploadFailed();
};
buildForm().then(function(fd){ xhr.send(fd); }, uploadFailed);
});
function waitReady(){
var started = Date.now();
var gap = false;
var notReady = 0;
var timer = setInterval(function(){
fetch('/ready?ts=' + Date.now(), {cache: 'no-store'})
.then(function(r){ return r.json(); })
.then(function(d){
if (d.ready === true) {
if (gap || Date.now() - started > 8000) { clearInterval(timer); window.location.replace('/'); }
return;
}
if (gap && ++notReady >= 2) { clearInterval(timer); uploadFailed(); }
})
.catch(function(){ gap = true; });
if (Date.now() - started > 180000) { clearInterval(timer); window.location.replace('/'); }
}, 2000);
}
if (window.location.pathname === '/') {
var activeLocale=(window.location.search.match(/l=([^&]+)/)||[])[1]||(typeof currentLocale!=='undefined'?currentLocale:'');
fetch('/wwwlocale.json').then(function(r){return r.json();}).then(function(locales){
var sel=document.getElementById('localePicker');
sel.innerHTML='';
Object.entries(locales).sort().forEach(function(e){
var o=document.createElement('option');
o.value=e[0];o.textContent=e[0]+': '+e[1];
sel.appendChild(o);
});
sel.value=activeLocale;
sel.onchange=function(){window.location='/?l='+this.value;};
});
} else {
document.getElementById('localebox').classList.add('hidden');
}
</script>
</html>
)";
const char index_html[] PROGMEM = R"(
<!DOCTYPE html>
<html>
<head>
<meta charset="UTF-8">
<meta name="viewport" content="width=device-width, initial-scale=1.0, maximum-scale=1.0, user-scalable=no">
<meta name="theme-color" content="#eecccc">
<meta name="apple-mobile-web-app-capable" content="yes">
<meta name="apple-mobile-web-app-status-bar-style" content="default">
<link rel="icon" type="image/png" href="icon.png">
<link rel="stylesheet" id="styleCSS" href="style.css" type="text/css" />
<script type="text/javascript" src="/variables.js"></script>
<script type="text/javascript" src="/locale.js"></script>
<script type="text/javascript" src="/script.js"></script>
<script type="text/javascript" src="/script2.js"></script>
</head>
<body>
<div id="content" class="hidden progmem"></div><!--content--><div id="progress"><span id="loader"></span></div>
</body>
</html>
)";
const char emergency_head[] PROGMEM = R"(
<!DOCTYPE html><html><head><meta name="viewport" content="width=device-width, initial-scale=1, minimum-scale=0.25"><meta charset="UTF-8">
<link rel="icon" type="image/png" href="/icon.png">
<title>Emergency Firmware Uploader</title>)";
const char emergency_tail[] PROGMEM = R"(
</head><body><section>
<div id="logo"></div>
<h2>Emergency Firmware Uploader</h2>
<hr />
<form method="POST" action="/update" enctype="multipart/form-data">
<input type="hidden" name="updatetarget" value="fw" />
<p><label for="uploadfile">Firmware .bin:</label> <input type="file" id="uploadfile" accept=".bin" name="update" /></p>
<p><input type="submit" value="Update" /></p>
</form>
<hr />
<p><a href="/">&larr; back</a></p>
</section>
<div id="copy">powered by <a target="_blank" href="https://trip5.github.io/ehRadio/">ehRadio</a></div>
<script>
fetch('/logo.svg').then(function(r){return r.text();}).then(function(s){document.getElementById('logo').innerHTML=s;});
</script>
</body></html>
)";
struct nsRequestParams_t
{
  requestType_e type;
  uint8_t clientId;
  uint8_t slot;   // GETGOTO: which go-to changed, so the page is not swept
};

void mqttplaylistSend();
char* updateError();
void handleSearch(AsyncWebServerRequest *request);
void handleSearchPost(AsyncWebServerRequest *request);
void handleReady(AsyncWebServerRequest *request);
const char *getFormat(BitrateFormat _format);
void handleUpload(AsyncWebServerRequest *request, String filename, size_t index, uint8_t *data, size_t len, bool final);
void onWsEvent(AsyncWebSocket *server, AsyncWebSocketClient *client, AwsEventType type, void *arg, uint8_t *data, size_t len);
void selectRadioBrowserServer();
void vTaskSearchRadioBrowser(void *pvParameters);
void vTaskFetchCuratedIndex(void *pvParameters);
void vTaskFetchCuratedPlaylist(void *pvParameters);
void launchPlaybackTask(const String& url, const String& name);
void radioBrowserSendClick(const char* stationUrl);
void radioBrowserCancelClick();
void processRadioBrowserClick();
void checkForOnlineUpdate();
void startOnlineUpdate();
void handleNotFound(AsyncWebServerRequest * request);
void handleIndex(AsyncWebServerRequest * request);

class NetServer {
  public:
    import_e importRequest = IMDONE;
    bool resumePlay = false;
    bool irRecordEnable = false;
    String newVersion = String(RADIOVERSION);
    bool newVersionAvailable = false;
  public:
    NetServer() {};
    bool begin(bool quiet=false);
    bool startLoopTask();
    void restartMdns();
    void chunkedHtmlPage(const String& contentType, AsyncWebServerRequest *request, const char * path);
    void loop();
    void irToWs(const char* protocol, uint64_t irvalue);
    void irValsToWs();
    void onWsMessage(void *arg, uint8_t *data, size_t len, uint8_t clientId);
    void requestOnChange(requestType_e request, uint8_t clientId, uint8_t slot = 0);
    void requestOnChangeDrop(requestType_e request, uint8_t clientId, uint8_t slot = 0);
    void resetQueue();
    void setBootReady(bool val) { bootReady = val; }
    bool isBootReady() const { return bootReady; }
    // True once begin() has actually registered the routes and started listening.  begin() creates a fresh
    // queue every call, so this is what makes the deferred start idempotent: the WebUI is now brought up from
    // Startup::loop() when the startup services are out of the way, and that check must not run twice.
    bool isListening() const { return listening; }
    bool loopTaskMissing() const { return nsLoopTaskPending; }

    void setRSSI(int val) { rssi = val; };
    int  getRSSI()        { return rssi; };

    /* PSRAM static file cache access */
    void invalidateCache(const char* urlPath) { fileCache.invalidate(urlPath); }
    void reloadCache() { fileCache.loadAll(); }
    /* Load the WebUI cache now if it has not been loaded yet: its size is unpredictable, so it must be spent before
       the audio ring asks for its block.  begin() calls the same thing. */
    void primeFileCache() { fileCache.prime(); }
    const StaticFileCache& getFileCache() const { return fileCache; }
    StaticFileCache& getFileCache() { return fileCache; } // non-const overload for free functions

  private:
    requestType_e request = PLAYLIST;
    QueueHandle_t nsQueue;
    int rssi = 0;
    bool bootReady = false;
    bool listening = false;
    bool _muteSeen = false;   // last mute state broadcast, so loop() announces each transition once
    bool nsLoopTaskPending = false;   // startLoopTask() failed; Startup::loop() retries
    StaticFileCache fileCache;   /* PSRAM-backed WebUI file cache */

    void processQueue();
    void processRequest(nsRequestParams_t request);
    void getPlaylist(uint8_t clientId);
    int _readPlaylistLine(File &file, char * line, size_t size);
};

extern NetServer netserver;
extern AsyncWebSocket websocket;
extern TaskHandle_t nsTaskHandle;

#endif
