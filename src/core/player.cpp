#include "options.h"
#include "player.h"
#include "audiohandlers.h"
#include "config.h"
#include "logging.h"
#include "telnet.h"
#include "display.h"
#include "sdmanager.h"
#include "backlightcontrols.h"
#include "netserver.h"
#include "network.h"
#include "rgbled.h"
#include "utility.h"
#include "playlistvalidator.h"
#include "../locale/dsplocale.h"
#ifdef USE_SD
  #include "filemanager.h"
#endif

#ifdef USE_ES8311
  #include "../libraries/ES8311_Audio/es8311.h"
#endif

static constexpr uint32_t PLQ_SEND_DELAY = 100; // ms; xQueueSend timeout in player.sendCommand()
static constexpr uint32_t PLQ_CRITICAL_WAIT = 500; // ms; how long a queued COMMAND keeps trying a full queue

// A URL that connects and then never produces audio is not a verdict, so it may retry - but only this many times.
// STREAM_SETTLE_MS of audio with bytes in the ring is what proves an attempt was not the silent kind.
static constexpr uint8_t  STREAM_START_MAX_ATTEMPTS = 3;
static constexpr uint32_t STREAM_SETTLE_MS = 10000;
// Nothing else notices a connection that is never closed and never delivers: the libraries' only watchdog
// (streamDetection) runs after the first audio byte, so this deadline is what turns a silent endpoint into a
// stopped attempt the capped ladder can act on.
static constexpr uint32_t STREAM_START_DEADLINE_MS = 30000;

Player player;
QueueHandle_t playerQueue;

#if defined(USE_AUDIO_VS1053)
  Player::Player(): Audio(VS1053_CS, VS1053_DCS, VS1053_DREQ, &VS1053_SPIBUS) {}
  void ResetChip() {
    pinMode(VS1053_RST, OUTPUT);
    digitalWrite(VS1053_RST, LOW);
    delay(30);
    digitalWrite(VS1053_RST, HIGH);
    delay(100);
  }
#else
  Player::Player() {}
#endif

void Player::init() {
  BOOTLOGX("player.init\t");
  playerQueue=NULL;
  //_resumeFilePos = 0;
  playerQueue = xQueueCreate(10, sizeof(playerRequestParams_t));
  setOutputPins(false);
  delay(50);
  memset(_plError, 0, PLERR_LN);
  memset(burl, 0, sizeof(burl));
  if (MUTE_PIN!=255) pinMode(MUTE_PIN, OUTPUT);
  #if defined(USE_AUDIO_I2S)
    setPinout(I2S_BCLK, I2S_LRC, I2S_DOUT, I2S_DIN, I2S_MCLK);
    // Priority 3 of the PSRAM table: before the WebUI cache and the ring; getSpectrum() retries if it fails.
    vuScratchReserve();
  #else
    // SPI.begin(); // started in config.init()
    if (VS_PATCH_ENABLE) display.putRequest(BOOTVSPATCH);
    if (VS1053_RST>0) ResetChip();
    begin(); // chip query + patch load now handled inside begin()
  #endif
  setAudioTaskCore(AUDIO_CORE);
  #if defined(USE_ES8311) && defined(ES8311_I2C_SDA) && defined(ES8311_I2C_SCL)
    // leaving this here but it seems not needed?  (this is the only operation that uses I2C on ES8311)
    if (es.begin(ES8311_I2C_SDA, ES8311_I2C_SCL, 400000UL)) es.setVolume(0); /* Start codec muted (or low) to avoid very loud output before saved volume is applied */
  #endif
  setBalance(config.store.balance);
  setTone(config.store.bass, config.store.middle, config.store.treble);
  setVolume(0);
  //_status = STOPPED;
  ////setOutputPins(false);
  //_volTimer=false;
  ////randomSeed(analogRead(0));
  #if PLAYER_FORCE_MONO
    forceMono(true);
  #endif
  _loadVol(config.store.volume);
  #ifdef USE_ES8311
    uint8_t i2sVol_init = volToI2S(config.store.volume); /* Also apply stored volume to codec (knob only; the station cut is a separate gain) */
    es.setVolume((uint8_t)map(i2sVol_init, 0, VOLUME_SCALE, 0, 100)); /* Map I2S volume (0..VOLUME_SCALE) to codec volume 0..100 */
  #endif
  #ifdef CONNECT_HTTP_HTTPS_TIMEOUT // macro must be two numbers separated by a comma, ie: 1700, 3700
    setConnectionTimeout(CONNECT_HTTP_HTTPS_TIMEOUT);
  #endif
  if (rgbled.isInitialized()) rgbled.stopped();
  SERIALLOG("done");
}

// Two classes, because losing one of them is much worse than losing the other.  The periodic ticks (PR_CHECKSD,
// PR_VUTONUS) are idempotent and re-issued a couple of seconds later, so a nearly full queue may refuse them.
// Everything else is a command with a side effect and an order (PR_PLAY, PR_STOP, PR_PREV, PR_NEXT, PR_TOGGLE,
// PR_PAUSE, PR_VOL, PR_BURL, PR_DBCUT, PR_CUTRESET): losing one eats a user's Next, or leaves a queued PR_STOP
// behind a later PR_PLAY, so those wait for room rather than being dropped.
void Player::sendCommand(playerRequestParams_t request) {
  if (playerQueue==NULL) return;
  const bool tick = (request.type == PR_CHECKSD || request.type == PR_VUTONUS);
  // A tick never takes a slot a command might need: one free slot is kept back for exactly that.  With the ticks out of
  // the way the queue can only fill with commands, which is why the wait below is the rare path and not a stall risk.
  if (tick && uxQueueSpacesAvailable(playerQueue) <= 1) {
    FUNCTIONLOG("Queue", "playerQueue nearly full, tick cmd=%d skipped", request.type);
    return;
  }
  bool sent = xQueueSend(playerQueue, &request, pdMS_TO_TICKS(PLQ_SEND_DELAY)) == pdTRUE;
  const uint32_t waitFrom = millis();
  while (!sent && !tick && (millis() - waitFrom) < PLQ_CRITICAL_WAIT) {
    delay(1);
    sent = xQueueSend(playerQueue, &request, pdMS_TO_TICKS(PLQ_SEND_DELAY)) == pdTRUE;
  }
  if (!sent) FUNCTIONLOG("Queue", "playerQueue overflow, dropped cmd=%d", request.type);
}

void Player::resetQueue() {
	if (playerQueue!=NULL) xQueueReset(playerQueue);
}

void Player::stopSync() {
  _stop();  // synchronous stop — closes the audio file so SD can be unmounted safely
}

// Close the audio stream without _stop()'s side effects (a "[stopped]" title and client notifications).
// The playlist validator drives the audio directly and must not churn the title between stations.
void Player::stopStream() {
  stopSong();
}

void Player::stopInfo() {
  //telnet.info();
  netserver.requestOnChange(MODE, 0);
}

// Lives here because this file already owns the display locale: duplicating dsplocale.h into another
// translation unit embeds a second copy of every locale table, which costs tens of KB of flash.
void Player::setReady() {
  setError("");
  #ifdef USE_SD
    if (network.status == SDOFFLINE && !sdman.ready) { config.setTitle(l10n(L10N_MSG_NO_SD_CARD)); return; }
  #endif
  if (config.station.url[0] != '\0') config.setTitle(l10n(L10N_MSG_READY));
}

bool Player::isConnecting() {
  return strcmp_P(config.station.title, l10n(L10N_MSG_CONNECT)) == 0;
}

const char* Player::validatingLabel() {
  return l10n(L10N_LBL_VALIDATING);
}

void Player::setError(const char *e) {
  strlcpy(_plError, e, PLERR_LN);
  if (hasError()) {
    config.setTitle(_plError);
    ERRORLOG("%s", e);
  }
}

// The host answered 404/410: the URL is gone, so the ladder would only replay a guaranteed failure.
// Cancel any running ladder and let the arm gate stop instead of re-arming.
void Player::noteFatalStream() {
  _fatalStream = true;
  network.lostPlaying = false;  // a dead URL is not a resume IOU; also stops ticks() re-spawning the ladder
  network.cancelStreamRetry();
  char errbuf[STATION_FIELD_LENGTH];
  snprintf_P(errbuf, sizeof(errbuf), l10n(L10N_MSG_CONNECT_ERROR), config.station.url);
  setError(errbuf);
}

// Data stopped arriving and the library declared the stall.  Nothing else in the tree kicks the ladder for that: the
// 2026.11.03 change removed connecttohost() from streamDetection() and left reconnection to "the player", but the
// player was never told.  A stalled stream therefore sat silent until the user pressed pause and play - measured
// 2026.11.14, twice, once with the WebUI open and once during a display-heavy page.
void Player::noteStreamStalled() {
  if (network.lostPlaying) return;                 // the ladder is already climbing
  network.lostPlaying = true;
  spawnStreamRetry();
}

void Player::_stop(bool alreadyStopped) {
  log_i("%s called", __func__);
  _resumeFilePos = 0;      // a stop cancels a seek that was waiting for a play
  _seekPending = false;
  _status = STOPPED;
  _playingStationId = 0;
  setOutputPins(false);
  if (audioHandlers.clearArtwork()) netserver.requestOnChange(ARTWORK, 0);
  // An empty url means the station table was deliberately emptied - an empty card, or a playlist with nothing in
  // it - and config.setTitle("") was just written for exactly that reason.  Announcing "[stopped]" over it is what
  // kept a title line alive on a card with nothing to play.
  const bool noStation = (config.station.url[0] == '\0');
  if (!hasError() && !noStation) config.setTitle((display.mode()==LOST || display.mode()==UPDATING)?"":l10n(L10N_MSG_STOPPED));
  config.station.bitrate = 0;
  config.setBitrateFormat(BF_UNKNOWN);
  netserver.requestOnChange(BITRATE, 0);
  display.putRequest(DBITRATE);
  display.putRequest(PSTOP);
  setDefaults();
  if (!alreadyStopped) stopSong();
  if (!lockOutput) stopInfo();
  rgbled.stopped();
  backlightControls.restart();
}

// A local pause keeps the file, the input ring and the decoded block; only the decoder is held still.
void Player::_pauseLocal() {
  if (_status != PLAYING) return;
  if (!isRunning()) { _stop(); return; }   // the track already ended; pausing would revive it
  pauseResume();
  if (isRunning()) { _stop(); return; }    // the library refused, or the file died in between
  _status = PAUSED;
  setOutputPins(false);                    // hide the I2S DMA drain; the ring is still held
  display.putRequest(PSTOP);
  netserver.requestOnChange(MODE, 0);
  rgbled.stopped();
  FUNCTIONLOG("Player", "paused at %u of %u", (unsigned)getFilePos(), (unsigned)getFileSize());
}

bool Player::_resumeLocal() {
  if (_status != PAUSED) return false;
  setOutputPins(true);
  if (!isRunning()) {
    pauseResume();
    if (!isRunning()) { _status = STOPPED; setOutputPins(false); return false; }
  }
  _status = PLAYING;
  display.putRequest(PSTART);
  netserver.requestOnChange(MODE, 0);
  rgbled.playing();
  return true;
}

void Player::initHeaders(const char *file) {
  if (strlen(file)==0 || true) return; //TODO Read TAGs (SD Mode) (may never be implemented because I2S already handles metadata correctly, the issue only exists on VS1053 non-MP3)
  #ifdef USE_SD
    connecttoFS(sdman,file);
    eofHeader = false;
    while(!eofHeader) Audio::loop();
    //netserver.requestOnChange(SDPOS, 0);
  #endif
  setDefaults();
}

#ifndef PL_QUEUE_TICKS
  #define PL_QUEUE_TICKS 0
#endif
#ifndef PL_QUEUE_TICKS_ST
  #define PL_QUEUE_TICKS_ST 15
#endif
void Player::loop() {
  if (playerQueue==NULL) return;
  playerRequestParams_t requestP;
  if (xQueueReceive(playerQueue, &requestP, isRunning()?PL_QUEUE_TICKS:PL_QUEUE_TICKS_ST)) {
    #ifdef AUDIO_DEBUG
      // What the queue delivered and in what order: the only way to tell a stop we asked for from one that arrived late
      // behind a play.  The idle ticks are skipped - PR_VUTONUS fires several times a second whenever a meter is drawn,
      // and PR_CHECKSD is the card probe, neither carries an order.
      if (requestP.type != PR_VUTONUS && requestP.type != PR_CHECKSD) {
        const char* cmd = "?";
        switch (requestP.type) {
          case PR_PLAY:   cmd = "PLAY";   break;
          case PR_STOP:   cmd = "STOP";   break;
          case PR_PREV:   cmd = "PREV";   break;
          case PR_NEXT:   cmd = "NEXT";   break;
          case PR_VOL:    cmd = "VOL";    break;
          case PR_BURL:   cmd = "BURL";   break;
          case PR_TOGGLE: cmd = "TOGGLE"; break;
          case PR_PAUSE:  cmd = "PAUSE";  break;
          case PR_DBCUT:    cmd = "DBCUT";    break;
          case PR_CUTRESET: cmd = "CUTRESET"; break;
          default: break;
        }
        FUNCTIONLOG("Player", "queue: %s %d", cmd, (int)requestP.payload);
      }
    #endif
    switch (requestP.type) {
      case PR_STOP: _clearMute(); _stop(); break;
      case PR_PAUSE: {
        if (config.getMode()==PM_SDCARD) {
          if (_status==PAUSED) { if (!_resumeLocal()) sendCommand({PR_PLAY, config.lastStation()}); }
          else _pauseLocal();
        }
        break;
      }
      case PR_PLAY: {
        if (requestP.payload>0) {
          config.setLastStation((uint16_t)requestP.payload);
        }
        // Manual next/prev/playlist pick/station selection clears mute; the EOF auto-advance keeps it.
        if (!autoAdvance) _clearMute();
        // Re-derived on every PR_PLAY, which is the only call site of _play(): an EOF advance must not wake the panel,
        // restart its countdown or force a mode change, because none of that was the user's doing.
        _autoAdvancePlay = autoAdvance;
        autoAdvance = false;
        _play((uint16_t)abs(requestP.payload)); 
        break;
      }
      case PR_TOGGLE: {
        toggle();
        break;
      }
      case PR_VOL: {
        _clearMute();   // explicit volume change is a user action: clear mute
        config.setVolume(requestP.payload);
        config.saveValueButWait(&config.store.volume, (uint8_t)requestP.payload, 3000);
        _loadVol(requestP.payload);   // knob + station cut, in the one place that applies both
        break;
      }
      case PR_DBCUT: {
        const uint16_t idx = (uint16_t)((uint32_t)requestP.payload >> 16);
        const int16_t  dB  = (int16_t)(requestP.payload & 0xFFFF);
        if (idx == config.lastStation()) {
          config.station.dBcut = dB;
          _applyCut((float)dB);     // a slider is a person asking for that number now: no glide, no analysis
          _dbGlideTo = _dbApplied;  // ...and nothing left over from a decision may drag it back
          _dbPhase = DB_DONE;   // a human has spoken: the loop must not overwrite it
        }
        break;
      }
      case PR_CUTRESET: {
        _loadVol(config.store.volume);   // a switch changed what may be heard: re-read the file's cut
        _dbGlideTo = _dbApplied;         // nothing left over from a decision may drag it back
        break;
      }
      #ifdef USE_SD
        case PR_CHECKSD: {
          // Debounced: one failed raw read is a busy card, not a removal, and acting on it dropped the mode to web
          // right after the SD File Manager closed on a freshly remounted card.
          if (config.getMode()==PM_SDCARD && !sdman.cardPresentStable()) {
            // The probe shares the bus with the file being read, so three misses mean "busy" as easily as "gone" -
            // and unmounting under an open handle strands the audio library with no way to report it.  Close the
            // file first, then ask once more with nothing reading the card.
            FUNCTIONLOG("SD", "card probe failed %u times - stopping the file before the verdict", (unsigned)sdman.cardGoneStrikes());
            const bool wasPaused = (_status == PAUSED);
            stopSync();
            vTaskDelay(pdMS_TO_TICKS(50));  // let the card finish the block the closed read left in flight
            if (sdman.cardPresent()) {
              if (wasPaused) {
                FUNCTIONLOG("SD", "card answers again - the paused track stays stopped");
              } else {
                FUNCTIONLOG("SD", "card answers again - resuming the track");
                sendCommand({PR_PLAY, config.lastStation()});
              }
            } else if (network.status == SDOFFLINE) {
              sdman.stop();  // changeMode() refuses to act offline, so this mode does it here
              display.putRequest(NEWMODE, PLAYER);
              setReady();
            } else {
              config.changeMode(PM_WEB);  // stops (already stopped), unmounts, re-indexes
            }
          }
          break;
        }
      #endif
      case PR_VUTONUS: {
        if (config.vuThreshold>10) config.vuThreshold -=10;
        break;
      }
      case PR_BURL: {
        if (strlen(burl) > 0) browseUrl();
        break;
      }
      default: break;
    }
  }
  _dbcutTick();     // the learned cut: ramp, settle, freeze and write back
  Audio::loop();
  audioHandlers.tick();  // publishes the title line once a half has settled, or its partner has arrived

  // The audio library gives up on a URL exactly once and records why. A refusal is a STATION that will not play, not
  // a system fault: no LOST page and no fatal latch. The library has already stopped the stream, so the arm gate below
  // counts the attempt like any other and the cap decides when to give up - handle-unsupported-unrecognized.md §16.1.
  // The verdict is held until the next connection clears it, hence the seen-guard: act once, not once per tick.
  {
    const uint8_t why = refuseReason();
    if (why == STREAM_REFUSE_NONE) {
      _verdictSeen = STREAM_REFUSE_NONE;
    } else if (why != _verdictSeen) {
      _verdictSeen = why;
      // The playlist validator probes URLs on purpose, so a refusal here is its finding, not a station error.
      if (playlistValidator.active()) {
        ;  // consumed: never acted on later, when the validator has moved on
      } else {
        // A permanent verdict was reached by reading the FIRST answer, so a retry cannot change it: one attempt, the
        // message, no ladder. NO_HEAD stays a failed attempt - it is the genuinely ambiguous case (§12.5, §17.1).
        if (why == STREAM_REFUSE_NO_HEAD) {
          FUNCTIONLOG("Player", "stream produced no usable head - counted as a failed attempt");
        } else {
          noteFatalStream();                  // the message and no re-arm; the page stays where the user is
          FUNCTIONLOG("Player", "stream refused - not retried");
        }
        radioBrowserCancelClick();   // nothing played, so nothing is owed to the station directory (§16.2)
      }
    }
  }

  #if defined(USE_AUDIO_VS1053)
    // A decoder that answers 0x0000 to every register read is unpowered, held in reset, or has lost MISO.  No software
    // reset can reach it: softReset() is what begin() already does, and RST is not wired on these modules.  So stop,
    // instead of walking the playlist at five seconds a track.
    if (!_decoderDead && chipDeadStrikes() >= VS_CHIP_DEAD_STRIKES) {
      _decoderDead = true;
      sendCommand({PR_STOP, 0});
      noteFatalStream();                     // no ladder, and the arm gate must not re-arm
      setError("decoder not responding");    // sets the title and logs the reason
      FUNCTIONLOG("Player", "decoder unresponsive: %u stalled feeds with SCI_MODE 0x0000 - LOST", (unsigned)chipDeadStrikes());
      network.enterLost("decoder dead");
    }
  #endif

  #ifdef USE_SD
    // A card file that stops feeding prints no audio line at all, so this heartbeat is the record of when it stopped.
    // Re-armed on every entry, which makes the first line of a play land immediately.
    if (SD_PLAY_TRACE_MS > 0 && _status==PLAYING && isRunning() && config.getMode()==PM_SDCARD) {
      const uint32_t now = millis();
      if (_traceNextMs == 0 || (int32_t)(now - _traceNextMs) >= 0) {
        _traceNextMs = now + SD_PLAY_TRACE_MS;
        FUNCTIONLOG("SD", "play pos %u buffer %u card %u/%u", (unsigned)getFilePos(), (unsigned)inBufferFilled(),
            (unsigned)sdman.ready, (unsigned)sdman.cardGoneStrikes());
      }
    } else {
      _traceNextMs = 0;
    }
  #endif

  // Clear the "connecting" placeholder on player state
  if (isRunning() && isConnecting()) {
    config.setTitle("");
  }

  // Audio in the ring, for a while, is what makes an attempt a real one. A silent endpoint never gets past a few
  // trickled bytes, never settles, and so never earns back the retry budget.
  if (_status == PLAYING && isRunning() && inBufferFilled() > 4096) {
    _connectMs = 0;
    if (_playingSince == 0) _playingSince = millis();
    else if (millis() - _playingSince >= STREAM_SETTLE_MS) _startAttempts = 0;
  } else {
    _playingSince = 0;
    #ifdef AUDIO_DEBUG
      // Once a second while PLAYING with the ring empty: the three conditions below are what authorise the deadline
      // stopSong(), and a station stuck "playing" with no audio is exactly one of them being false.
      if (_status == PLAYING) {
        static uint32_t armTraceMs = 0;
        if (millis() - armTraceMs >= 1000) {
          armTraceMs = millis();
          FUNCTIONLOG("Player", "arm gate: running %d mode %u validator %d connectMs %lu ring %u",
                      (int)isRunning(), (unsigned)config.getMode(), (int)playlistValidator.active(),
                      (unsigned long)(_connectMs ? millis() - _connectMs : 0), (unsigned)inBufferFilled());
        }
      }
    #endif
    // The validator drives its own connects and owns the indicator, so the deadline stays out of its way.
    if (_status == PLAYING && isRunning() && config.getMode() == PM_WEB && !playlistValidator.active()) {
      if (_connectMs == 0) _connectMs = millis();
      else if (millis() - _connectMs >= STREAM_START_DEADLINE_MS) {
        _connectMs = 0;
        FUNCTIONLOG("Player", "no data in %u ms after connect - stopping this attempt", (unsigned)STREAM_START_DEADLINE_MS);
        stopSong();   // the same transition a dropped stream makes, so the capped arm gate below decides
      }
    } else {
      _connectMs = 0;
    }
  }

  if (!playlistValidator.active() && !isRunning() && _status==PLAYING) {
    // Name the state whenever the engine goes down under a live PLAYING status.  A clean end of track passes through
    // here too - it clears m_f_running inside Audio::loop() a few statements earlier - so an in-flight EOF advance is
    // not a fault and gets no line of its own; the two [Audio.info] lines already record it.  Anything else is news.
    if (!autoAdvance) {
      #ifdef USE_SD
        FUNCTIONLOG("Player", "audio stopped while PLAYING: pos %u dur %u buffer %u mode %u card %u/%u",
            (unsigned)getFilePos(), (unsigned)getAudioFileDuration(), (unsigned)inBufferFilled(),
            (unsigned)config.getMode(), (unsigned)sdman.ready, (unsigned)sdman.cardGoneStrikes());
      #else
        FUNCTIONLOG("Player", "audio stopped while PLAYING: pos %u dur %u buffer %u mode %u",
            (unsigned)getFilePos(), (unsigned)getAudioFileDuration(), (unsigned)inBufferFilled(),
            (unsigned)config.getMode());
      #endif
    }
    // Stream died unexpectedly - trigger reconnection if WiFi is still up and this is not a dead URL.
    // The attempts are capped: a station that answers and says nothing would otherwise loop forever, and the log
    // shows each cycle also costs a byurl lookup and a pending click.
    if (!_fatalStream && config.getMode() == PM_WEB && WiFi.status() == WL_CONNECTED && !network.lostPlaying) {
      if (_startAttempts >= STREAM_START_MAX_ATTEMPTS) {
        noteFatalStream();                   // the message and no re-arm; the page stays where the user is
        FUNCTIONLOG("Player", "no audio after %u attempts - giving up on this station", (unsigned)_startAttempts);
      } else {
        _startAttempts++;
        FUNCTIONLOG("Player", "Stream stopped unexpectedly. Starting reconnection attempts...");
        network.lostPlaying = true;
        // Launch retry task if not already running.  spawnStreamRetry() checks the create result, so a spawn that
        // failed on a fragmented heap cannot leave lostPlaying set with no task behind it - which used to close
        // this gate until a reboot (nothing else clears the flag except a fresh WiFi reconnect event).
        spawnStreamRetry();
      }
    }
    _stop(true);
  }
  if (strlen(burl) > 0) browseUrl();
  playlistValidator.loop();
}

bool Player::queueResolvedUrl(const char* url) {
  if (url == nullptr || url[0] == '\0') return false;
  if (strncmp(url, "http://", 7) != 0 && strncmp(url, "https://", 8) != 0) return false;

  uint16_t foundIdx = utility.findStationByUrl(url);
  if (foundIdx > 0) {
    sendCommand({PR_PLAY, foundIdx});
    return true;
  }

  if (strlen(url) >= sizeof(burl)) return false;
  strlcpy(burl, url, sizeof(burl));
  sendCommand({PR_BURL, 0});
  return true;
}

bool Player::resumeLastWebSource() {
  if (config.store.lastStationUrl[0] != '\0') {
    uint16_t foundIdx = utility.findStationByUrl(config.store.lastStationUrl);
    if (foundIdx > 0) {
      _ladderResume = true;   // the ladder's own resume must not reset the attempt budget (§16.3)
      sendCommand({PR_PLAY, foundIdx});
      return true;
    }
    return queueResolvedUrl(config.store.lastStationUrl);
  }

  uint16_t stationId = config.lastStation();
  if (stationId == 0) return false;

  _ladderResume = true;
  sendCommand({PR_PLAY, stationId});
  return true;
}

void Player::setOutputPins(bool isPlaying) {
  if (LED_PIN!=255) digitalWrite(LED_PIN, LED_INVERT?!isPlaying:isPlaying);
  bool _ml = MUTE_LOCK?!MUTE_VAL:(isPlaying?!MUTE_VAL:MUTE_VAL);
  if (MUTE_PIN!=255) digitalWrite(MUTE_PIN, _ml);
}

void Player::_play(uint16_t stationId) {
  _playInternal(stationId);
  connectSeq = connectSeq + 1;   // the attempt has ended, whatever its outcome
}

void Player::_playInternal(uint16_t stationId) {
  log_i("%s called, stationId=%d", __func__, stationId);
  _dbPhase = DB_IDLE;      // a new tune re-arms the learn; a stored cut skips it in _dbcutTick()
  _dbTickMs = 0;
  _dbLogMs = 0;
  _dbGlideTo = 0.0f;       // a glide belongs to the tune that decided it
  _dbWindow = 0;
  _dbRepeat = 0;
  _dbSum = 0.0;
  _dbN = 0;
  _dbFadeIn = false;
  // Every play starts with the honest identity.  The alternate user agent exists for exactly one retry after a 403
  // (see src/core/config.h), so it must not survive into the next station or the next user action.
  setAlternateUserAgent(false);
  #ifdef USE_SD
    // Nothing new starts while the SD File Manager is open
    if (filemanager.active()) {
      FUNCTIONLOG("SDFileManager", "play refused, SD File Manager is open");
      return;
    }
    // ...or while its close-time re-index is walking the card.  The walk is writing the derived pair, and a play
    // reads the same card underneath it - that contention is what the presence probe reports as a removed card, and
    // it is also what used to queue NEWMODE PLAYER over the scan screen.
    if (filemanager.rebuilding()) {
      FUNCTIONLOG("SDFileManager", "play refused, the SD index is being rebuilt");
      return;
    }
  #endif
  const bool seekPending = _seekPending;
  const uint32_t resumeAt = _resumeFilePos;
  _seekPending = false;
  _resumeFilePos = 0;
  if (stationId > 0 && stationId == _playingStationId) {
    if (_status == PLAYING && !seekPending) return;
    if (_status == PAUSED && !seekPending && _resumeLocal()) return;
  }
  #ifdef USE_SD
    if(config.getMode()==PM_SDCARD && config.store.sdshuffle && stationId > 0 && !_shuffleWalkOwns) {
      _shuffleRestart(stationId);  // Selkecting track manually resets the shuffle
    }
    _shuffleWalkOwns = false;
  #endif
  // A new track is starting: blank the screensaver's info line before anything about it is published.  This has to
  // be here, AHEAD of the title write further down, because that write is the first thing that repaints the line -
  // and over the gap nothing is playing (player.isRunning() is the audio engine's flag, and it let go at EOF), so
  // the line would be repainted with the WEATHER.  The handler gates on config.isScreensaver, which also excludes a
  // manual skip: screenSaverExit() queues its mode change before this request, so the device is awake by then.
  display.putRequest(SSHOLD);
  setError("");
  _fatalStream = false;  // a new station clears a previous permanent-error stop
  _verdictSeen = STREAM_REFUSE_NONE;  // ...and the library verdict that went with it
  _decoderDead = false;  // ...including a dead decoder: this play is the retry
  if (_ladderResume) {
    _ladderResume = false;   // a ladder resume is not a user play: the attempt budget carries over
  } else {
    _startAttempts = 0;      // a user play earns the station the full retry budget again
  }
  _playingSince = 0;
  _connectMs = 0;
  setDefaults();
  audioHandlers.resetMetadata();  // a new station: no half of the previous one may pair with this one's
  remoteStationName = false;
  if (audioHandlers.clearArtwork()) netserver.requestOnChange(ARTWORK, 0);
  if (!_autoAdvancePlay) config.setDspOn(1);   // setDspOn(true) wakes a blanked panel
  config.vuThreshold = 0;
  //display.putRequest(PSTOP);
  if (!_autoAdvancePlay) config.resetScreensaverTimers(SCREENSAVERSTARTUPDELAY);
  if (config.getMode()!=PM_SDCARD) {
    display.putRequest(PSTOP);
  }
  setOutputPins(false);
  //config.setTitle(config.getMode()==PM_WEB?const_PlConnect:"");
  if (!utility.loadStation(stationId)) return;
  config.setTitle(config.getMode()==PM_WEB?l10n(L10N_MSG_CONNECT):"[next track]");
  config.station.bitrate=0;
  config.setBitrateFormat(BF_UNKNOWN);

  _loadVol(config.store.volume);
  display.putRequest(DBITRATE);
  display.putRequest(NEWSTATION);
  netserver.requestOnChange(STATION, 0);
  bool isConnected = false;
  if (config.getMode()==PM_SDCARD && SD_CS!=255) {
    // Belt for the station table: a card-mode play with no file to point at must never reach the audio library,
    // which would try to open the mount point as a track and report a garbage format name.
    if (config.station.url[0] == '\0') {
      FUNCTIONLOG("SD", "nothing to play: station %u has no file (empty card?)", (unsigned)stationId);
      return;
    }
    #if (SD_PLAY_TRACE_MS > 0)
      uint32_t _t_cfs = millis();
    #endif
    isConnected=connecttoFS(sdman,config.station.url,resumeAt);
    #if (SD_PLAY_TRACE_MS > 0)
      FUNCTIONLOG("SD", "connecttoFS: %lums", millis() - _t_cfs);
    #endif
  } else {
    config.saveValue(&config.store.play_mode, static_cast<uint8_t>(PM_WEB));
  }
  if (config.getMode()==PM_WEB) {
    uint32_t _t_cth = millis();
    isConnected=connecttohost(config.station.url);
    lastConnectMs = millis() - _t_cth;
    FUNCTIONLOG("Player", "connecttohost: %lums", (unsigned long)lastConnectMs);
  }
  if (isConnected) {
    _status = PLAYING;
    _playingStationId = stationId;
    _loadVol(config.store.volume);   // re-apply volume (respects _muted) after connect* — setDefaults() inside it must not win
    if (config.getMode()==PM_SDCARD) {
      config.saveValueButWait(&config.store.lastSdStation, stationId, 3000);  // an NVS write here stalls the loop
    } else {
      config.saveLastStationUrl(config.station.url);
    }
    //config.setTitle("");
    netserver.requestOnChange(MODE, 0);
    setOutputPins(true);
    if (!_autoAdvancePlay) display.putRequest(NEWMODE, PLAYER);   // NEWMODE PLAYER is what leaves the screensaver
    display.putRequest(PSTART);
    #ifdef RADIO_BROWSER_SEND_CLICKS
      if (config.getMode()==PM_WEB && !network.lostPlaying) radioBrowserSendClick(config.station.url);
    #endif
    network.lostPlaying = false;  // Clear flag - we're playing again!
    rgbled.playing();
    backlightControls.restart();
  } else {
    // Self-healing: if the SD file vanished, the index no longer describes the card, so a re-index is owed.
    #ifdef USE_SD
      if (config.getMode()==PM_SDCARD && !sdman.exists(config.station.url)) {
        // This used to walk the card right here, on the player task, with no scan screen to show for it - and it
        // could do it beside the File Manager's own close-time walk, writing the same temp pair.  Now it only marks
        // the card as changed: FileManager::loop() pays the debt once, on its one visible path.
        FUNCTIONLOG("SD", "File not found. A re-index is owed.");
        filemanager.markCardChanged();
      }
    #endif
    ERRORLOG("Error connecting to %s", config.station.url);
    char errbuf[STATION_FIELD_LENGTH];
    snprintf_P(errbuf, sizeof(errbuf), l10n(L10N_MSG_CONNECT_ERROR), config.station.url);
    player.setError(errbuf);
    _clearMute();
    _stop(true);
    if (config.getMode() == PM_WEB && !network.lostPlaying) {
      network.noteConnectFailure(config.station.url);
    }
  };
}

void Player::browseUrl() {
  if (burl[0] == '\0') return;
  if (_status == PAUSED) _stop();  // this path is the player task, unlike the netserver direct-play task
  #ifdef AUDIO_DEBUG
    FUNCTIONLOG("Player", "browseUrl: %s", burl);
  #endif
  playUrl(burl);
  memset(burl, 0, sizeof(burl));
}

void Player::playUrl(const char* url) {
  setError("");
  _fatalStream = false;
  _verdictSeen = STREAM_REFUSE_NONE;
  _clearMute();
  remoteStationName = true;
  audioHandlers.resetMetadata();
  if (audioHandlers.clearArtwork()) netserver.requestOnChange(ARTWORK, 0);
  config.setDspOn(1);
  resumeAfterUrl = _status==PLAYING;
  display.putRequest(PSTOP);
  setOutputPins(false);
  config.setTitle(l10n(L10N_MSG_CONNECT));
  uint32_t _t_ctu = millis();
  const bool _urlConnected = connecttohost(url);
  lastConnectMs = millis() - _t_ctu;
  connectSeq = connectSeq + 1;
  #ifdef AUDIO_DEBUG
    // _play() logs its own connect; this path never did, so a play that connected and then died looked like nothing had
    // happened at all.  Pairs with browseUrl() above.
    FUNCTIONLOG("Player", "playUrl: connected %d in %lums for %s", (int)_urlConnected, (unsigned long)lastConnectMs, url);
  #endif
  if (_urlConnected) {
    _status = PLAYING;
    _loadVol(config.store.volume);
    config.saveLastStationUrl(url);
    config.setTitle("");
    netserver.requestOnChange(MODE, 0);
    setOutputPins(true);
    display.putRequest(PSTART);
    #ifdef RADIO_BROWSER_SEND_CLICKS
      if (!network.lostPlaying) radioBrowserSendClick(url);
    #endif
    rgbled.playing();
    backlightControls.restart();
  } else {
    ERRORLOG("Error connecting to %s", url);
    SET_PLAY_ERROR("Error connecting to %s", url);
    _clearMute();
    _stop(true);
    if (!network.lostPlaying) {
      network.noteConnectFailure(url);
    }
  }
}

// The shuffle walk:
// A Feistel network shuffle gives predictable shuffle without storing anything: the k-th track of a pass is computed from
// k and a per-pass key, and outputs >= n are skipped ("cycle-walking").  The domain is the smallest EVEN-bit power of two >= n,
// so fewer than half of all values are skipped and a step costs two checks on average.  Being a permutation it is invertible.

// The walk's raw value for counter x, before cycle-walking.  Four balanced Feistel rounds round the key.
uint32_t Player::_shuffleEnc(uint32_t x, uint32_t bits) {
    const uint32_t half = bits / 2;
    const uint32_t mask = (1ul << half) - 1ul;
    uint32_t l = (x >> half) & mask;
    uint32_t r = x & mask;
    for(uint32_t round = 0; round < 4; round++) {
        uint32_t f = (r ^ _shuffleKey ^ (0x9E3779B9ul * (round + 1ul))) * 2654435761ul;
        f ^= f >> 16;
        f &= mask;
        uint32_t t = l ^ f;
        l = r;
        r = t;
    }
    return ((l & mask) << half) | (r & mask);
}

// The first id this key would produce, without advancing the walk; -1 if the walk is degenerate.
int32_t Player::_shuffleFirst() {
    for(uint32_t c = 0; c < 4096; c++) {
        uint32_t v = _shuffleEnc(c, _shuffleBits);
        if(v < _shuffleN) return (int32_t)(v + 1);
    }
    return -1;
}

// Start a pass over the playlist.  Re-key until the pass does not OPEN with the track that just played, so the boundary
// between two passes cannot repeat a track either - the walk itself stays a permutation, nothing is dropped.
void Player::_shuffleStartPass(uint16_t avoidId) {
    for(uint8_t attempt = 0; attempt < 8; attempt++) {
        _shuffleKey = ((uint32_t)random(0x7FFFFFFF) << 1) ^ (uint32_t)micros() ^ ((uint32_t)millis() << 12);
        int32_t first = _shuffleFirst();
        if(first < 0 || (uint16_t)first != avoidId) break;
    }
    _shuffleRaw = 0;
    _shufflePass = 0;
    FUNCTIONLOG("Player", "shuffle pass over %u tracks", (unsigned)_shuffleN);
}

void Player::_shuffleRestart(uint16_t avoidId) {
    uint16_t n = utility.playlistLength();
    if(n < 2) return;
    _shuffleBits = 0;
    while(_shuffleBits < 32 && (1ul << _shuffleBits) < n) _shuffleBits++;
    if(_shuffleBits & 1) _shuffleBits++;  // a balanced Feistel split needs an even width
    _shuffleN = n;
    _shuffleStartPass(avoidId);
}

uint16_t Player::_shuffleNext() {
    uint16_t n = utility.playlistLength();
    if(n < 2) return n ? 1 : 0;  // nothing to shuffle
    if(_shuffleN != n) _shuffleRestart(config.lastStation());  // first shuffled next(), or the playlist changed
    if(_shufflePass >= _shuffleN) _shuffleStartPass(config.lastStation());  // that pass is complete
    for(uint16_t guard = 0; guard < 4096; guard++) {
        uint32_t v = _shuffleEnc(_shuffleRaw++, _shuffleBits);
        if(v < _shuffleN) { _shufflePass++; return (uint16_t)(v + 1); }
    }
    return (uint16_t)random(1, (long)n + 1);  // cannot happen: keep playing rather than stop
}

uint16_t Player::_shufflePrev() {
    uint16_t n = utility.playlistLength();
    if(n < 2) return n ? 1 : 0;
    if(_shuffleN != n) return 0;  // no walk for this playlist yet, so there is no "back"
    uint32_t c = (_shuffleRaw > 0) ? _shuffleRaw - 1 : 0;   // the counter that produced the current track
    uint16_t guard = 0;
    while(c > 0 && guard++ < 4096) {
        c--;
        uint32_t v = _shuffleEnc(c, _shuffleBits);
        if(v < _shuffleN) {
            _shuffleRaw = c + 1;  // a following next() reproduces the track we came from
            if(_shufflePass) _shufflePass--;
            return (uint16_t)(v + 1);
        }
    }
    return 0;  // this is the first track of the pass
}

void Player::prev() {
  network.cancelStreamRetry();
  if (config.getMode()==PM_WEB || !config.store.sdshuffle) {
    uint16_t lastStation = config.lastStation();
    if (lastStation == 1) config.lastStation(utility.playlistLength()); else config.lastStation(lastStation-1);
  } else {
    uint16_t id = _shufflePrev();
    if (id) { _shuffleWalkOwns = true; config.lastStation(id); }  // 0 = nothing behind this one: it restarts the track
  }
  sendCommand({PR_PLAY, config.lastStation()});
}

void Player::next() {
  // A dead decoder ends the playlist walk.  Only the automatic advance is refused: a hand-picked track is still the
  // user's attempt at a retry, and it clears the latch in _play().
  if (_decoderDead && autoAdvance) { autoAdvance = false; return; }
  network.cancelStreamRetry();
  if (config.getMode()==PM_WEB || !config.store.sdshuffle) {
    uint16_t lastStation = config.lastStation();
    if (lastStation == utility.playlistLength()) config.lastStation(1); else config.lastStation(lastStation+1);
  } else {
    uint16_t id = _shuffleNext();
    if (id) { _shuffleWalkOwns = true; config.lastStation(id); }
  }
  sendCommand({PR_PLAY, config.lastStation()});
}

void Player::toggle() {
  network.cancelStreamRetry();
  if (_status == PAUSED || _status == PLAYING) {
    sendCommand({config.getMode()==PM_SDCARD ? PR_PAUSE : PR_STOP, 0});
  } else {
    if (config.getMode() == PM_WEB) {
      resumeLastWebSource();
    } else {
      sendCommand({PR_PLAY, config.lastStation()});
    }
  }
}

void Player::stepVol(bool up) {
  if (up) {
    if (config.store.volume < VOLUME_SCALE) {
      setVol(config.store.volume + 1);
    } else {
      setVol(VOLUME_SCALE);
    }
  } else {
    if (config.store.volume > 0) {
      setVol(config.store.volume - 1);
    } else {
      setVol(0);
    }
  }
}

uint8_t Player::volToI2S(uint8_t volume) {
  // Knob in, knob out.  The station's cut is NOT part of this any more: it is a gain at the output
  // stage (_applyCut), so nothing here depends on which station is playing.
  #ifdef USE_ES8311
    // Apply gamma curve for ES3C28P to make low volumes more audible
    const int maxIn = VOLUME_SCALE;
    if (volume > (uint8_t)maxIn) volume = (uint8_t)maxIn;
    float vnorm = (float)volume / (float)maxIn; // 0..1
    if (vnorm < 0.0f) vnorm = 0.0f;
    if (vnorm > 1.0f) vnorm = 1.0f;
    // Apply a gamma curve (sqrt) to make low volumes more audible and the top end less aggressive
    const float gamma = 0.5f;
    float vout = powf(vnorm, gamma);
    int vol = (int)(vout * (float)VOLUME_SCALE + 0.5f);
    if (vol > VOLUME_SCALE) vol = VOLUME_SCALE;
    if (vol < 0) vol = 0;
    return (uint8_t)vol;
  #else
    int vol = map(volume, 0, VOLUME_SCALE, 0, VOLUME_SCALE);
    if (vol > VOLUME_SCALE) vol = VOLUME_SCALE;
    if (vol < 0) vol = 0;
    return vol;
  #endif
}

void Player::_loadVol(uint8_t volume) {
  const uint8_t v = _muted ? 0 : volToI2S(volume);
  setVolume(v);                              // the knob
  // -1 means "not measured": start at the fade-in value so a loud station is never blasted while it is learned.
  const int cut = config.station.dBcut;
  _applyCut((float)((cut < 0) ? (config.store.dbcutauto ? DBCUT_AUTO_START_DB : 0) : cut));
  #ifdef USE_ES8311
    es.setVolume((uint8_t)map(v, 0, VOLUME_SCALE, 0, 100));
  #endif
}

void Player::setVol(uint8_t volume) {
  player.sendCommand({PR_VOL, volume});
}

void Player::refreshCut() {
  sendCommand({PR_CUTRESET, 0});
}

void Player::setStationCut(uint16_t index, int value) {
  if (config.getMode() != PM_WEB) return;        // card rows carry no cut
  if (index != config.lastStation()) return;     // only the station that is loaded
  if (value < 0) value = 0;              // 0 is a measurement, not a lack of one
  if (value > DBCUT_AUTO_MAX) value = DBCUT_AUTO_MAX;
  sendCommand({PR_DBCUT, (int)(((uint32_t)index << 16) | (uint16_t)value)});
}

// The cut only attenuates, and only while a switch allows it: Auto honours by definition, Enable is the manual one.
// A refused cut still lands in _dbApplied, so the learner and the knob keep one number.  Audio task only.
void Player::_applyCut(float db) {
  if (db < 0.0f) db = 0.0f;              // -1 (not measured) and a fresh ramp both mean "no cut yet"
  if (db > (float)DBCUT_AUTO_MAX) db = (float)DBCUT_AUTO_MAX;
  _dbApplied = db;
  // Web streams only: a file on the card carries no measurement, and config.station.dBcut still holds the last
  // station's number while one plays.
  const bool honour = (config.getMode() == PM_WEB) && (config.store.dbcutauto || config.store.dbcutenable);
  setCutDb(honour ? db : 0.0f);
}

void Player::_writeCut(int dBcut) {
  static volatile bool s_busy = false;           // only one write in flight, cleared by the task
  if (s_busy) return;
  s_busy = true;
  const uint32_t pack = ((uint32_t)config.lastStation() << 8) | (uint8_t)dBcut;
  if (xTaskCreatePinnedToCore([](void* p) {
        const uint32_t v = (uint32_t)(uintptr_t)p;
        utility.writeStationCut((uint16_t)(v >> 8), (uint8_t)(v & 0xFF));
        s_busy = false;
        vTaskDelete(NULL);
      }, "dbcutWrite", 4096, (void*)(uintptr_t)pack, LOW_TASK_PRIORITY, nullptr, NETWORK_CORE) != pdPASS) {
    s_busy = false;
    FUNCTIONLOG("Player", "dbcut: write task did not start");
  }
}

// One step of the glide, every 200 ms: a correction is a drift, never a lurch.
void Player::_dbGlideTick() {
  const float togo = _dbGlideTo - _dbApplied;
  if (togo > (float)DBCUT_AUTO_STEP_DB)        _applyCut(_dbApplied + (float)DBCUT_AUTO_STEP_DB);
  else if (togo < -(float)DBCUT_AUTO_STEP_DB)  _applyCut(_dbApplied - (float)DBCUT_AUTO_STEP_DB);
  else if (togo != 0.0f)                       _applyCut(_dbGlideTo);   // the last fraction of a step
}

// Close this window, open the next.  Estimate windows restart the accumulator; the calculation stage restarts once.
void Player::_dbAdvanceWindow() {
  _dbT0 = millis() ? millis() : 1;
  _dbFadeIn = false;
  _dbAdjustMs = 0;
  if (_dbPhase == DB_ESTIMATE) {
    _dbSum = 0.0;
    _dbN = 0;
    loudnessReset();
    if (++_dbWindow < DBCUT_AUTO_ESTIMATE_WINDOWS) return;
    _dbPhase = DB_CALCULATE;
    _dbRepeat = 0;
    FUNCTIONLOG("Player", "dbcut: station %u estimated %d dB after %u s, now calculating",
                (unsigned)config.lastStation(), (int)(_dbApplied + 0.5f),
                (unsigned)(DBCUT_AUTO_ESTIMATE_WINDOWS * (DBCUT_AUTO_ESTIMATE_MS / 1000)));
    return;
  }
  if (++_dbRepeat < 2) return;                      // two calculations: 5 minutes, then 10 more
  _dbPhase = DB_DONE;
  FUNCTIONLOG("Player", "dbcut: station %u done at %d dB (file holds %d dB)",
              (unsigned)config.lastStation(), (int)(_dbApplied + 0.5f), _dbWritten);
}

// Half of the gap from the value in force - the file's, when it holds one - toward the running mean.  This is the lean:
// the target the cut walks toward inside a calculation window, and the value a boundary writes.
int Player::_dbLeaned() {
  float mean = (float)(_dbSum / (double)_dbN) - (float)DBCUT_AUTO_REF;
  if (mean < 0.0f) mean = 0.0f;
  if (mean > (float)DBCUT_AUTO_MAX) mean = (float)DBCUT_AUTO_MAX;
  const int anchor = (_dbWritten >= 0) ? _dbWritten : (int)(_dbApplied + 0.5f);
  const int gap = (int)(mean + 0.5f) - anchor;
  int leaned = anchor + (gap + (gap > 0 ? 1 : -1)) / 2;
  if (leaned < 0) leaned = 0;
  if (leaned > DBCUT_AUTO_MAX) leaned = DBCUT_AUTO_MAX;
  return leaned;
}

// Learn in two stages and write only from the second.  ESTIMATE is three short windows, each measured on its own so a
// preroll advert cannot poison the number; CALCULATE is two long ones whose mean keeps the whole stage.  The cut is HELD
// inside a window and moves only at a boundary, by half the remaining gap.  -1 means "not measured": that tune fades in
// from DBCUT_AUTO_START_DB, a calibrated one starts at the file's number.
void Player::_dbcutTick() {
  if (!config.store.dbcutauto) return;            // the WebUI switch; the analysis stays compiled either way
  if (config.getMode() != PM_WEB) return;
  if (_status != PLAYING) return;
  const uint32_t now = millis();
  if (_dbTickMs && (uint32_t)(now - _dbTickMs) < 200) return;   // 5 Hz is plenty
  _dbTickMs = now ? now : 1;

  if (_dbPhase == DB_IDLE) {
    const int stored = config.station.dBcut;
    // Read ONCE, on the first tick: a run that starts finishes both calculations, so calc 1 writing a value cannot make
    // calc 2 think the station was calibrated.  The master switch above is checked every tick.
    if (stored >= 0 && !config.store.dbcutautoalways) {
      _dbPhase = DB_DONE;                           // calibrated, and told to leave it alone
      _applyCut((float)stored);
      _dbGlideTo = _dbApplied;
      return;
    }
    if (stored < 0 && loudnessDb() <= -50.0f) return;      // nothing to measure yet
    _dbPhase = DB_ESTIMATE;
    _dbWindow = 0;
    _dbRepeat = 0;
    _dbT0 = now ? now : 1;
    _dbSum = 0.0;
    _dbN = 0;
    _dbWritten = stored;                            // -1: the file holds no measurement for this station
    _dbFadeIn = (stored < 0);
    loudnessReset();
    _applyCut((float)(_dbFadeIn ? DBCUT_AUTO_START_DB : stored));
    _dbGlideTo = _dbApplied;
    return;
  }
  if (_dbPhase == DB_DONE) { _dbGlideTick(); return; }

  const uint32_t elapsed = now - _dbT0;

  // Only the first window moves the cut while open - there is nothing to hold yet: a line from START_DB to 3 dB past
  // the live estimate, then 1 dB a tick for the last few.
  if (_dbFadeIn && _dbN) {
    float aim = (float)(_dbSum / (double)_dbN) - (float)DBCUT_AUTO_REF;
    if (aim < 0.0f) aim = 0.0f;
    if (aim > (float)DBCUT_AUTO_MAX) aim = (float)DBCUT_AUTO_MAX;
    if (elapsed < DBCUT_AUTO_RAMP_MS) {
      float to = aim + 3.0f;
      if (to > (float)DBCUT_AUTO_MAX) to = (float)DBCUT_AUTO_MAX;
      const float k = (float)elapsed / (float)DBCUT_AUTO_RAMP_MS;
      _applyCut((float)DBCUT_AUTO_START_DB + (to - (float)DBCUT_AUTO_START_DB) * k);
    } else if (_dbApplied > aim + 1.0f) {
      _applyCut(_dbApplied - 1.0f);
    } else if (_dbApplied < aim - 1.0f) {
      _applyCut(_dbApplied + 1.0f);
    }
    _dbGlideTo = _dbApplied;
  }

  const float measured = loudnessDb();
  if (measured > -50.0f) {                          // the firmware's gate, sample by sample
    _dbSum += measured;
    _dbN++;
  }

#if DBCUT_LEVEL_LOG
  // Two builds on one stream give ~60 aligned pairs per station: this is how the VS1053 meter was calibrated.
  if (_dbLogMs == 0 || (uint32_t)(now - _dbLogMs) >= 10000) {
    _dbLogMs = now ? now : 1;
    const int raw = loudnessRaw();
    if (raw >= 0)
      FUNCTIONLOG("Player", "dbcut: %us meter %d level %.1f dBFS cut %.1f dB",
                  (unsigned)(elapsed / 1000), raw, measured, _dbApplied);
    else
      FUNCTIONLOG("Player", "dbcut: %us level %.1f dBFS cut %.1f dB",
                  (unsigned)(elapsed / 1000), measured, _dbApplied);
  }
#endif

  // Inside a calculation window the cut walks toward the lean every DBCUT_AUTO_ADJUST_MS, so the trim is heard while the
  // mean firms up: half a step converges in about a minute and then holds.
  if (_dbPhase == DB_CALCULATE && _dbN &&
      (_dbAdjustMs == 0 || (uint32_t)(now - _dbAdjustMs) >= DBCUT_AUTO_ADJUST_MS)) {
    _dbAdjustMs = now ? now : 1;
    const int target = _dbLeaned();
    const int inForceNow = (int)(_dbApplied + 0.5f);
    const int gap = target - inForceNow;
    if (gap) {
      const int next = inForceNow + (gap + (gap > 0 ? 1 : -1)) / 2;
      config.station.dBcut = next;
      _dbGlideTo = (float)next;
    }
  }

  const uint32_t windowMs = (_dbPhase == DB_ESTIMATE) ? DBCUT_AUTO_ESTIMATE_MS
                            : ((_dbRepeat == 0) ? DBCUT_AUTO_CALCULATE1_MS : DBCUT_AUTO_CALCULATE2_MS);
  if (elapsed < windowMs) { _dbGlideTick(); return; }   // window still open

  // The window closed: one estimate, one blend, and a write only where writes are allowed.
  if (_dbN == 0) {                                  // silence for the whole window: change nothing, move on
    _dbAdvanceWindow();
    _dbGlideTick();
    return;
  }

  // A row that carries a cut is held through the estimate stage, so its number steps from the file's value - twice -
  // rather than jumping to the first estimate.  A fresh row has nothing to hold, so its estimates move it.
  const int inForce = (int)(_dbApplied + 0.5f);
  if (!(_dbPhase == DB_ESTIMATE && _dbWritten >= 0)) {
    const int blended = _dbLeaned();
    if (blended != inForce) {
      config.station.dBcut = blended;               // what is in force, which is not always what the file says
      _dbGlideTo = (float)blended;
      FUNCTIONLOG("Player", "dbcut: station %u %s %u/%u -> %d dB",
                  (unsigned)config.lastStation(),
                  (_dbPhase == DB_ESTIMATE) ? "estimate" : "calculate",
                  (unsigned)((_dbPhase == DB_ESTIMATE) ? _dbWindow + 1 : _dbRepeat + 1),
                  (unsigned)((_dbPhase == DB_ESTIMATE) ? DBCUT_AUTO_ESTIMATE_WINDOWS : 2), blended);
    }

    // No tolerance: a 1 dB step is audible.  Two calculations, so at most two writes; a settled row writes nothing.
    if (_dbPhase == DB_CALCULATE && blended != _dbWritten) {
      _dbWritten = blended;
      FUNCTIONLOG("Player", "dbcut: station %u written as %d dB", (unsigned)config.lastStation(), blended);
      _writeCut(blended);
    }
  }
  _dbAdvanceWindow();
  _dbGlideTick();
}

void Player::_clearMute() {
  if (!_muted) return;
  _muted = false;
  display.putRequest(DRAWVOL);   // the footer keeps the mute glyph until it is repainted
}

void Player::mute() {
  if (!_muted && config.store.volume == 0) return;   // already silent: there is nothing to mute
  if (_muted) {
    _muted = false;
    _loadVol(_muteVol);
  } else {
    _muteVol = config.store.volume;
    _muted = true;
    _loadVol(config.store.volume);
  }
  display.putRequest(DRAWVOL);   // the footer glyph follows the mute state, not the stored volume
}
