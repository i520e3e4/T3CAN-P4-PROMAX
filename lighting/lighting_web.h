#pragma once
static void httpLightingStats(){
  const uint32_t now=millis();
  portENTER_CRITICAL(&lightingSettingsMux);
  const bool permission=lightingPermission,running=lightingState.run.running;
  const uint8_t brakeMode=lightingBrakeMode;
  const bool strobeGesture=lightingStrobeGesture,strobeActive=lightingState.hs2.armed;
  const uint8_t pilotMode=lightingPilotMode;
  const bool reverseRearFog=lightingReverseRearFog;
  const bool hornFlash=lightingHornFlash;
  const bool hornActive=lightingState.horn.active;
  const bool rearFogBurstActive=lightingState.rearFogBurstEdges>0u;
  const bool rearFogLampOn=lightingState.rearFogLampOn&&lightingAgeOkPure(now,lightingState.rearFogLampMs,2000u);
  const bool rearFogTemplateReady=lightingState.vcCtrl.valid;
  const bool highBeamTemplateReady=lightingState.stalk.valid&&lightingAgeOkPure(now,lightingState.stalk.ms,1000u);
  const uint32_t ok=lightingTxOk,fail=lightingTxFail;
  const bool ambBlink=ambientBlink;
  const uint8_t ambPreset=ambientPreset,ambMode=ambientMode,ambHi=ambientHi,
                ambLo=ambientLo,ambRate=ambientRate,ambColor2=ambientColor2;
  const bool ambTemplate=lightingState.ambTemplateValid&&
      lightingAgeOkPure(now,lightingState.ambTemplateMs,AMBIENT_TEMPLATE_FRESH_MS_PURE);
  const bool ambActive=ambientTrackerActivePure(lightingState.ambTracker[0],now)||
      ambientTrackerActivePure(lightingState.ambTracker[1],now);
  const uint8_t ambBus=lightingState.ambTemplateBus;
  const uint8_t ambCarD4=lightingState.ambCarD4,ambPeak=lightingState.ambBrightPeak;
  const bool ambSession=lightingState.ambSession;
  const uint32_t ambOk=ambientTxOk,ambFail=ambientTxFail;
  portEXIT_CRITICAL(&lightingSettingsMux);
  String json;JsonWriterArduino jw(json);jw.boolean("ok",true);jw.boolean("apForcedHighBeam",permission);
  jw.u32("dynamicBrakeMode",brakeMode);jw.boolean("running",running);jw.boolean("apActive",lightingApSnapshot(now));
  jw.boolean("stalkSupported",activeTurnSignalVariant==TURN_SIGNAL_STALK);
  jw.boolean("bodyTxSupported",P4_LIGHTING_BODY_TX_SUPPORTED());
  jw.boolean("strobeGesture",strobeGesture);
  jw.boolean("strobeActive",strobeActive);
  jw.u32("pilotMode",pilotMode);
  jw.boolean("reverseRearFog",reverseRearFog);
  jw.boolean("hornFlash",hornFlash);
  jw.boolean("hornActive",hornActive);
  jw.boolean("rearFogBurstActive",rearFogBurstActive);
  jw.boolean("rearFogLampOn",rearFogLampOn);
  jw.boolean("rearFogTemplateReady",rearFogTemplateReady);
  jw.boolean("highBeamTemplateReady",highBeamTemplateReady);
  jw.u32("txOk",ok);jw.u32("txFail",fail);
  jw.boolean("ambientBlink",ambBlink);jw.u32("ambientPreset",ambPreset);
  jw.u32("ambientMode",ambMode);jw.u32("ambientHi",ambHi);jw.u32("ambientLo",ambLo);
  jw.u32("ambientRate",ambRate);jw.u32("ambientColor2",ambColor2);
  jw.boolean("ambientActive",ambActive);jw.boolean("ambientTemplate",ambTemplate);
  jw.u32("ambientBus",ambBus);jw.u32("ambientCarD4",ambCarD4);
  jw.u32("ambientBrightPeak",ambPeak);jw.boolean("ambientSession",ambSession);
  jw.u32("ambientTxOk",ambOk);jw.u32("ambientTxFail",ambFail);
  jw.finish();server.send(200,"application/json",json);
}
static void httpLightingUpdate(){
  portENTER_CRITICAL(&lightingSettingsMux);
  bool permission=lightingPermission;
  uint8_t mode=lightingBrakeMode;
  bool strobeGesture=lightingStrobeGesture;
  uint8_t pilotMode=lightingPilotMode;
  bool reverseRearFog=lightingReverseRearFog;
  bool hornFlash=lightingHornFlash;
  bool ambBlinkCur=ambientBlink;
  uint8_t ambPresetCur=ambientPreset,ambModeCur=ambientMode,ambHiCur=ambientHi,
          ambLoCur=ambientLo,ambRateCur=ambientRate,ambColor2Cur=ambientColor2;
  portEXIT_CRITICAL(&lightingSettingsMux);
  const bool hasAp=server.hasArg("apForcedHighBeam");
  const bool hasBrake=server.hasArg("dynamicBrakeMode");
  const bool hasStrobeGesture=server.hasArg("strobeGesture");
  const bool hasStrobeActive=server.hasArg("strobeActive");
  const bool hasPilotMode=server.hasArg("pilotMode");
  const bool hasRevFog=server.hasArg("reverseRearFog");
  const bool hasHornFlash=server.hasArg("hornFlash");
  const bool hasBurst=server.hasArg("rearFogBurst");
  const bool hasAmbBlink=server.hasArg("ambientBlink");
  const bool hasAmbPreset=server.hasArg("ambientPreset");
  const bool hasAmbMode=server.hasArg("ambientMode");
  const bool hasAmbHi=server.hasArg("ambientHi");
  const bool hasAmbLo=server.hasArg("ambientLo");
  const bool hasAmbRate=server.hasArg("ambientRate");
  const bool hasAmbColor2=server.hasArg("ambientColor2");
  const bool hasAmb=hasAmbBlink||hasAmbPreset||hasAmbMode||hasAmbHi||hasAmbLo||hasAmbRate||hasAmbColor2;
  if(!hasAp&&!hasBrake&&!hasStrobeGesture&&!hasStrobeActive&&!hasPilotMode&&!hasRevFog&&!hasHornFlash&&!hasBurst&&!hasAmb){
    server.send(400,"application/json","{\"error\":\"no-setting\"}");return;
  }
  if(hasAp&&!httpBoolArg("apForcedHighBeam",permission)){server.send(400,"application/json","{\"error\":\"invalid-permission\"}");return;}
  if(hasBrake){
    const String value=server.arg("dynamicBrakeMode");
    if(value!="0"&&value!="1"&&value!="2"){server.send(400,"application/json","{\"error\":\"invalid-brake-mode\"}");return;}
    mode=(uint8_t)value.toInt();
  }
  if(hasStrobeGesture&&!httpBoolArg("strobeGesture",strobeGesture)){server.send(400,"application/json","{\"error\":\"invalid-strobe-gesture\"}");return;}
  bool strobeActiveReq=false;
  if(hasStrobeActive&&!httpBoolArg("strobeActive",strobeActiveReq)){server.send(400,"application/json","{\"error\":\"invalid-strobe-active\"}");return;}
  if(hasPilotMode){
    const String value=server.arg("pilotMode");
    if(value!="0"&&value!="1"&&value!="2"&&value!="3"){server.send(400,"application/json","{\"error\":\"invalid-pilot-mode\"}");return;}
    pilotMode=(uint8_t)value.toInt();
  }
  if(hasRevFog&&!httpBoolArg("reverseRearFog",reverseRearFog)){server.send(400,"application/json","{\"error\":\"invalid-reverse-rear-fog\"}");return;}
  if(hasHornFlash&&!httpBoolArg("hornFlash",hornFlash)){server.send(400,"application/json","{\"error\":\"invalid-horn-flash\"}");return;}
  bool burstReq=false;
  if(hasBurst&&!httpBoolArg("rearFogBurst",burstReq)){server.send(400,"application/json","{\"error\":\"invalid-rear-fog-burst\"}");return;}
  if((hasAp&&permission||hasStrobeGesture&&strobeGesture||hasStrobeActive&&strobeActiveReq)&&activeTurnSignalVariant!=TURN_SIGNAL_STALK){
    server.send(409,"application/json","{\"error\":\"stalk-required\"}");return;
  }
  if((hasStrobeGesture||hasStrobeActive||hasPilotMode||hasRevFog||hasHornFlash||hasBurst)&&!P4_LIGHTING_BODY_TX_SUPPORTED()){
    server.send(409,"application/json","{\"error\":\"body-tx-unsupported\"}");return;
  }
  // Ambient keys validate before any mutation, mirroring the reference
  // handler's invalid-ambient-* errors. A missing key keeps the current
  // value, so each packed save writes the full group.
  bool ambBlinkReq=ambBlinkCur;uint8_t ambPresetReq=ambPresetCur,
       ambModeReq=ambModeCur,ambHiReq=ambHiCur,ambLoReq=ambLoCur,
       ambRateReq=ambRateCur,ambColor2Req=ambColor2Cur;
  if(hasAmbBlink&&!httpBoolArg("ambientBlink",ambBlinkReq)){server.send(400,"application/json","{\"error\":\"invalid-ambient-blink\"}");return;}
  if(hasAmbPreset){
    const String value=server.arg("ambientPreset");
    if(value!="1"&&value!="2"&&value!="3"&&value!="4"&&value!="5"&&value!="6"&&value!="7"){server.send(400,"application/json","{\"error\":\"invalid-ambient-preset\"}");return;}
    ambPresetReq=(uint8_t)value.toInt();
  }
  if(hasAmbMode){
    const String value=server.arg("ambientMode");
    if(value!="0"&&value!="1"){server.send(400,"application/json","{\"error\":\"invalid-ambient-mode\"}");return;}
    ambModeReq=(uint8_t)value.toInt();
  }
  auto ambUintArg=[&](const char *key,uint8_t &out,uint8_t lo,uint8_t hi)->bool{
    const String value=server.arg(key);
    if(value.length()==0u)return false;
    for(size_t i=0;i<value.length();i++)if(value[i]<'0'||value[i]>'9')return false;
    const long v=value.toInt();
    if(v<(long)lo||v>(long)hi)return false;
    out=(uint8_t)v;return true;
  };
  if(hasAmbHi&&!ambUintArg("ambientHi",ambHiReq,32,255)){server.send(400,"application/json","{\"error\":\"invalid-ambient-hi\"}");return;}
  if(hasAmbLo&&!ambUintArg("ambientLo",ambLoReq,0,128)){server.send(400,"application/json","{\"error\":\"invalid-ambient-lo\"}");return;}
  if(hasAmbRate&&!ambUintArg("ambientRate",ambRateReq,20,200)){server.send(400,"application/json","{\"error\":\"invalid-ambient-rate\"}");return;}
  if(hasAmbColor2&&!ambUintArg("ambientColor2",ambColor2Req,0,7)){server.send(400,"application/json","{\"error\":\"invalid-ambient-color2\"}");return;}
  if(hasAmb){
    // The packed group requires hi > lo on load; check the merged pair
    // (a partial update could otherwise invert it against the saved half).
    if(ambHiReq<=ambLoReq){server.send(400,"application/json","{\"error\":\"invalid-ambient-hi\"}");return;}
    if((hasAmbBlink||hasAmbPreset)&&!lightingAmbientSaveBlink(ambBlinkReq,ambPresetReq)){server.send(503,"application/json","{\"error\":\"ambient-save-failed-or-busy\"}");return;}
    if((hasAmbHi||hasAmbLo||hasAmbRate)&&!lightingAmbientSaveTune(ambRateReq,ambLoReq,ambHiReq)){server.send(503,"application/json","{\"error\":\"ambient-tune-save-failed-or-busy\"}");return;}
    if((hasAmbMode||hasAmbColor2)&&!lightingAmbientSaveAlt(ambModeReq,ambColor2Req)){server.send(503,"application/json","{\"error\":\"ambient-alt-save-failed-or-busy\"}");return;}
  }
  if(hasAp||hasBrake||hasStrobeGesture||hasPilotMode||hasRevFog||hasHornFlash){
    if(!lightingSettingsSaveAll(permission,mode,strobeGesture,pilotMode,reverseRearFog,hornFlash)){server.send(503,"application/json","{\"error\":\"save-failed-or-busy\"}");return;}
  }
  if(hasStrobeActive&&!lightingSetStrobeActive(strobeActiveReq)){
    server.send(409,"application/json","{\"error\":\"stalk-required\"}");return;
  }
  if(hasBurst&&burstReq&&!lightingTriggerRearFogBurst()){
    server.send(409,"application/json","{\"error\":\"body-tx-unsupported\"}");return;
  }
  httpLightingStats();
}
