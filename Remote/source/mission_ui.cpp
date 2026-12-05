#include "mission_ui.h"
#include "mission_storage.h"
#include "boat_state.h"
#include "boat_telemetry.h"
#include "boat_radio.h"
#include "boat_commands.h"
#include "lake_storage.h"
#include <Arduino.h>
#include <stdio.h>
#include <string.h>
#include <SD.h>
#include <math.h>
#include <stddef.h>

static WaypointSlot slots[SLOT_COUNT] = {};
static bool homeValid=false; static float homeLat=0,homeLon=0; static int selectedSlot=-1;
static void setStatus(const char *s);
static void showExecution();
static lv_obj_t *planPanel=nullptr,*executionPanel=nullptr,*executionStatus=nullptr;
static lv_obj_t *channelButtons[4]={};
static uint8_t planMask=0;
static MissionPlan draftPlan{};
static MissionUploadState lastUploadState=UPLOAD_IDLE;
static bool storageReady=false,storageAttempted=false;
// Report whether the lake manager currently exposes a usable SD-backed mission store.
static bool sdMissionAvailable(){return lakeStorage_ready();}
static void applyStored(const StoredMission &r);
// Persist the current waypoint/home selection; on failure, restore the previous valid record.
static bool persist(){
 StoredMission r={};r.magic=STORE_MAGIC;memcpy(r.points,slots,sizeof(slots));r.homeValid=homeValid;r.homeLat=homeLat;r.homeLon=homeLon;r.selected=(int8_t)selectedSlot;r.crc=missionStorage_crc32(reinterpret_cast<const uint8_t*>(&r),offsetof(StoredMission,crc));
 if(missionStorage_write(r))return true;
 StoredMission old={}; if(missionStorage_read(old)){applyStored(old);}else{memset(slots,0,sizeof(slots));homeValid=false;selectedSlot=-1;storageReady=false;}return false;
}
// Sanitize a loaded record before exposing its points and selection to the UI.
static void applyStored(const StoredMission &r){
 StoredMission safe=r;missionStorage_sanitize(safe);
 memcpy(slots,safe.points,sizeof(slots));homeValid=safe.homeValid;homeLat=safe.homeLat;homeLon=safe.homeLon;selectedSlot=safe.selected;
}
// Load the active lake's mission once, preserving corruption evidence instead of overwriting it.
static void loadPersisted(){
 if(storageAttempted)return;storageAttempted=true;
 memset(slots,0,sizeof(slots));homeValid=false;homeLat=homeLon=0;selectedSlot=-1;
 storageReady=sdMissionAvailable();if(!storageReady)return;
 StoredMission record={};
 if(missionStorage_read(record)){applyStored(record);return;}
 // Never replace a corrupt profile with another lake's data or a legacy record.
 if(SD.exists(lakeStorage_path("/waypoints.bin").c_str())||
    SD.exists(lakeStorage_path("/waypoints.bak").c_str())){storageReady=false;return;}
 if(lakeStorage_active()==0 && missionStorage_readRecord("/missions/waypoints.bin",record)){
  if(missionStorage_write(record))applyStored(record);else storageReady=false;
 }
}
// Retry mission loading after the SD/lake storage subsystem has been initialized or recovered.
void missionUI_reloadStorage(){storageAttempted=false;loadPersisted();}
static lv_obj_t *screen=nullptr,*returnScreen=nullptr,*gpsLabel=nullptr,*homeLabel=nullptr,*slotLabels[SLOT_COUNT]={},*statusLabel=nullptr,*selectedLabel=nullptr,*targetMetricsLabel=nullptr;static lv_timer_t *refreshTimer=nullptr;
// Return the dark base color used by the mission screen and its panels.
static lv_color_t bg(){return lv_color_hex(0x081522);}
// Return the contrasting fill color used behind waypoint cards.
static lv_color_t panel(){return lv_color_hex(0x10243A);}
// Return the default blue action color for inactive controls.
static lv_color_t blue(){return lv_color_hex(0x174F92);}
// Return the green color used to show a selected or accepted action.
static lv_color_t green(){return lv_color_hex(0x20C979);}
// Return the red color reserved for destructive or emergency actions.
static lv_color_t red(){return lv_color_hex(0xD91E2B);}
// Create a wrapped white label at the supplied position and width.
static lv_obj_t *label(lv_obj_t *p,const char *t,int x,int y,int w){lv_obj_t *o=lv_label_create(p);lv_label_set_text(o,t);lv_obj_set_pos(o,x,y);lv_obj_set_width(o,w);lv_obj_set_style_text_color(o,lv_color_hex(0xFFFFFF),LV_PART_MAIN);lv_label_set_long_mode(o,LV_LABEL_LONG_WRAP);return o;}
// Create a consistently styled button with a centered text label and caller-selected fill color.
static lv_obj_t *button(lv_obj_t *p,const char *t,int x,int y,int w,int h,lv_color_t c){lv_obj_t *b=lv_button_create(p);lv_obj_set_size(b,w,h);lv_obj_set_pos(b,x,y);lv_obj_set_style_bg_color(b,c,LV_PART_MAIN);lv_obj_set_style_radius(b,8,LV_PART_MAIN);lv_obj_set_style_border_width(b,1,LV_PART_MAIN);lv_obj_set_style_border_color(b,lv_color_hex(0x347FC0),LV_PART_MAIN);lv_obj_set_style_text_color(b,lv_color_hex(0xFFFFFF),LV_PART_MAIN);lv_obj_t *l=lv_label_create(b);lv_label_set_text(l,t);lv_obj_center(l);return b;}
// Accept a GPS fix for saving/navigation only while its last update is within two seconds.
static bool currentFixIsFresh(){return boatState.gpsValid&&(uint32_t)(millis()-boatState.gpsLastUpdateMs)<=2000U;}
// Refresh coordinate, waypoint, selection and great-circle target metrics shown on screen.
static void refresh(){
 if(!screen)return;char b[180];
 if(currentFixIsFresh())snprintf(b,sizeof(b),"GPS: %.6f, %.6f | възраст %lu ms",boatState.latitude,boatState.longitude,(unsigned long)(millis()-boatState.gpsLastUpdateMs));
 else snprintf(b,sizeof(b),"GPS: НЕВАЛИДЕН / СТАР — ЗАПИСЪТ Е БЛОКИРАН");
 lv_label_set_text(gpsLabel,b);
 if(homeValid)snprintf(b,sizeof(b),"ДОМ: %.6f, %.6f",homeLat,homeLon);else snprintf(b,sizeof(b),"ДОМ: НЕ Е ЗАДАДЕН");
 lv_label_set_text(homeLabel,b);
 for(uint8_t i=0;i<SLOT_COUNT;i++){if(slots[i].valid)snprintf(b,sizeof(b),"Т%02u %s%s",(unsigned)(i+1),slots[i].baitMark?"З ":"",slots[i].hookMark?"К":"");else snprintf(b,sizeof(b),"Т%02u ПРАЗЕН",(unsigned)(i+1));lv_label_set_text(slotLabels[i],b);}
 if(selectedSlot>=0&&slots[selectedSlot].valid){
  snprintf(b,sizeof(b),"ИЗБРАНА Т%02u: %.6f, %.6f",(selectedSlot+1),slots[selectedSlot].lat,slots[selectedSlot].lon);lv_label_set_text(selectedLabel,b);
  if(currentFixIsFresh()){
   const double rad=0.017453292519943295;double la1=boatState.latitude*rad,la2=slots[selectedSlot].lat*rad,dl=(slots[selectedSlot].lon-boatState.longitude)*rad;
   double dlat=la2-la1;double a=sin(dlat/2)*sin(dlat/2)+cos(la1)*cos(la2)*sin(dl/2)*sin(dl/2);
   a=fmin(1.0,fmax(0.0,a));
   double dist=6371000.0*2.0*atan2(sqrt(a),sqrt(1.0-a));double y=sin(dl)*cos(la2),x=cos(la1)*sin(la2)-sin(la1)*cos(la2)*cos(dl);
   double brg=fmod(atan2(y,x)/rad+360.0,360.0);snprintf(b,sizeof(b),"ДИСТАНЦИЯ: %.0f m | ПОСОКА: %.0f° (GPS)",dist,brg);lv_label_set_text(targetMetricsLabel,b);
  }else lv_label_set_text(targetMetricsLabel,"ДИСТАНЦИЯ / ПОСОКА: НЯМА АКТУАЛЕН GPS");
 }else{lv_label_set_text(selectedLabel,"ИЗБРАНА ТОЧКА: НЯМА");lv_label_set_text(targetMetricsLabel,"ИЗБЕРИ ЗАПИСАНА ТОЧКА ЗА НАВИГАЦИЯ");}
}
// Update the mission status label when the screen has created one.
static void setStatus(const char *s){if(statusLabel)lv_label_set_text(statusLabel,s);}
// Select a populated waypoint after checking mission lock and SD availability, then persist it.
static void selectSlot(lv_event_t *e){if(boatRadio_missionLocked()){setStatus("ПЪРВО ОТКАЖИ ПОДГОТОВКАТА");return;}if(lv_event_get_code(e)!=LV_EVENT_CLICKED)return;if(!storageReady||!sdMissionAvailable()){setStatus("SD ГРЕШКА");return;}int i=(int)(intptr_t)lv_event_get_user_data(e);if(i<0||i>=SLOT_COUNT||!slots[i].valid){setStatus("ПРАЗНО — ЗАПИШИ АКТУАЛЕН GPS");return;}selectedSlot=i;bool ok=persist();refresh();setStatus(ok?"ТОЧКАТА Е ИЗБРАНА / SD ЗАПИСАНА":"ГРЕШКА ПРИ SD ЗАПИС");}
// Save the fresh current boat fix in the selected empty slot or the first available slot.
void missionUI_saveCurrent(){if(planPanel)return;if(boatRadio_missionLocked()){setStatus("ПЪРВО ОТКАЖИ ПОДГОТОВКАТА");return;}if(!storageReady||!sdMissionAvailable()){setStatus("SD ГРЕШКА");return;}if(!currentFixIsFresh()||!missionStorage_validCoordinate(boatState.latitude,boatState.longitude)){setStatus("БЛОКИРАНО: НУЖЕН Е GPS ПОД 2 СЕК.");return;}int i=(selectedSlot>=0)?selectedSlot:-1;if(i<0||slots[i].valid){i=-1;for(int n=0;n<SLOT_COUNT;n++)if(!slots[n].valid){i=n;break;}}if(i<0){setStatus("16 ТОЧКИ СА ЗАПЪЛНЕНИ — ИЗТРИЙ ИЛИ ИЗБЕР");return;}slots[i]={true,boatState.latitude,boatState.longitude,false,false};selectedSlot=i;bool ok=persist();refresh();setStatus(ok?"ТОЧКАТА Е ЗАПИСАНА НА SD":"SD ГРЕШКА — ЗАПИСЪТ НЕ Е ПОТВЪРДЕН");}
// Forward a click from the save button to the guarded waypoint-save operation.
static void saveCurrent(lv_event_t *e){if(lv_event_get_code(e)==LV_EVENT_CLICKED)missionUI_saveCurrent();}
// Store the current fresh GPS fix as the home coordinate after mission-lock and storage checks.
static void setHome(lv_event_t *e){if(boatRadio_missionLocked()){setStatus("ПЪРВО ОТКАЖИ ПОДГОТОВКАТА");return;}if(lv_event_get_code(e)!=LV_EVENT_CLICKED)return;if(!storageReady||!sdMissionAvailable()){setStatus("SD ГРЕШКА");return;}if(!currentFixIsFresh()||!missionStorage_validCoordinate(boatState.latitude,boatState.longitude)){setStatus("ДОМ: НУЖЕН Е АКТУАЛЕН GPS");return;}homeLat=boatState.latitude;homeLon=boatState.longitude;homeValid=true;bool ok=persist();refresh();setStatus(ok?"ДОМЪТ Е ЗАПИСАН НА SD":"SD WRITE FAILED");}
// Delete the selected waypoint only when mission preparation is not locked and storage is ready.
static void clearSlot(lv_event_t *e){if(boatRadio_missionLocked()){setStatus("ПЪРВО ОТКАЖИ ПОДГОТОВКАТА");return;}if(lv_event_get_code(e)!=LV_EVENT_CLICKED)return;if(!storageReady||!sdMissionAvailable()){setStatus("SD ГРЕШКА");return;}if(selectedSlot<0||!slots[selectedSlot].valid){setStatus("ИЗБЕРИ ТОЧКА ЗА ИЗТРИВАНЕ");return;}slots[selectedSlot]={};selectedSlot=-1;bool ok=persist();refresh();setStatus(ok?"ТОЧКАТА Е ИЗТРИТА / SD ЗАПИСАНА":"SD WRITE FAILED");}
// Toggle one selected waypoint's bait/hook planning marker and persist it; markers are not commands.
static void toggleFlag(lv_event_t *e,bool bait){if(boatRadio_missionLocked()){setStatus("ПЪРВО ОТКАЖИ ПОДГОТОВКАТА");return;}if(lv_event_get_code(e)!=LV_EVENT_CLICKED)return;if(!storageReady||!sdMissionAvailable()){setStatus("SD ГРЕШКА");return;}if(selectedSlot<0||!slots[selectedSlot].valid){setStatus("ПЪРВО ИЗБЕРИ ТОЧКА");return;}if(bait)slots[selectedSlot].baitMark=!slots[selectedSlot].baitMark;else slots[selectedSlot].hookMark=!slots[selectedSlot].hookMark;bool ok=persist();refresh();setStatus(ok?"МАРКЕРЪТ Е ЗАПИСАН — САМО ПЛАНИРАНЕ":"SD WRITE FAILED");}
// Route the bait marker button to the shared guarded marker toggle.
static void toggleBait(lv_event_t *e){toggleFlag(e,true);}
// Route the hook marker button to the shared guarded marker toggle.
static void toggleHook(lv_event_t *e){toggleFlag(e,false);}
// Per-upload explicit selection; historical marks are never inferred as commands.
// Discard the draft plan, clear callback widget references and remove the preparation panel.
static void closePlanPanel(){
 if(!planPanel)return;
 lv_obj_t *old=planPanel;planPanel=nullptr;for(auto &button:channelButtons)button=nullptr;
 planMask=0;draftPlan={};lv_obj_delete_async(old);
}
// Toggle one explicitly selected release channel in the current mission draft.
static void channelToggle(lv_event_t *e){
 if(!planPanel)return;
 uint8_t index=(uint8_t)(intptr_t)lv_event_get_user_data(e);
 if(index>=4)return;
 planMask^=(uint8_t)(1U<<index);
 lv_obj_set_style_bg_color(channelButtons[index],(planMask&(1U<<index))?green():blue(),LV_PART_MAIN);
}
// Submit the selected release mask for guarded mission preparation, then show its result.
static void confirmPlan(lv_event_t *){
 if(!planPanel)return;
 draftPlan.releaseMask=planMask;
 const bool accepted=storageReady&&sdMissionAvailable()&&draftPlan.lake==lakeStorage_active()&&boatRadio_prepareMission(draftPlan);
 closePlanPanel();
 setStatus(accepted?"ПОДГОТОВКА — БЕЗ ДВИЖЕНИЕ":"ПОДГОТОВКАТА Е БЛОКИРАНА");
 if(accepted)showExecution();
}
// Translate radio mission state and freshness/acknowledgement state into operator text.
static const char *phaseText(){
 if(boatRadio_missionUploadState()==UPLOAD_ACTIVE)return "ИЗПРАЩАНЕ НА ПЛАН";
 if(boatRadio_missionControlUnknown())return "НЯМА ПОТВЪРЖДЕНИЕ — ПРОВЕРИ STOP";
 if(boatRadio_missionControlPending())return "ИЗЧАКВАНЕ НА ПОТВЪРЖДЕНИЕ";
 if(!boatRadio_missionFeedbackFresh())return "НЯМА АКТУАЛЕН ОТГОВОР ОТ ЛОДКАТА";
 switch(boatRadio_missionPhase()){
 case MC_PREPARED:return "ПЛАНЪТ Е ПРИЕТ — ИЗЧАКВА СТАРТ";
 case MC_OUTBOUND:return "КЪМ ИЗБРАНАТА ТОЧКА";
 case MC_PAUSED:return "ПАУЗА";
 case MC_OVERRIDE_NEUTRAL:return "ПАУЗА — ВЪРНИ ДЖОЙСТИЦИТЕ В ЦЕНТЪРА";
 case MC_OVERRIDE_ACTIVE:return "ВРЕМЕННО РЪЧНО УПРАВЛЕНИЕ";
 case MC_RELEASING:return "ИЗПЪЛНЕНИЕ НА ЗАХРАНВАНЕ / КУКИ";
 case MC_RETURNING:return "ВРЪЩАНЕ КЪМ ДОМА";
 case MC_COMPLETE:return "МИСИЯТА Е ПРИКЛЮЧИЛА";
 case MC_ABORTED:return "МИСИЯТА Е ПРЕКРАТЕНА";
 case MC_MANUAL_REQUESTED:return "РЪЧЕН РЕЖИМ — ИЗЧАКВА ТЕЛЕМЕТРИЯ";
 default:return "НЯМА АКТИВНА МИСИЯ";
 }
}
// Remove the mission execution overlay and invalidate its LVGL object references.
static void closeExecutionPanel(){
 if(!executionPanel)return;
 lv_obj_t *old=executionPanel;executionPanel=nullptr;executionStatus=nullptr;lv_obj_delete_async(old);
}
// Dispatch execution overlay actions, preserving immediate STOP and explicit stop-clear checks.
static void executionAction(lv_event_t *e){
 const int id=(int)(intptr_t)lv_event_get_user_data(e);
 if(id==0){boatCommands_sendStop();boatState.emergencyStop=true;boatState.emergencyStopConfirmed=false;return;}
 if(id==7){if(!boatCommands_clearStop())lv_label_set_text(executionStatus,"STOP НЕ Е ОСВОБОДЕН — ПРОВЕРИ БЛОКИРОВКИТЕ");return;}
 if(id==8){closeExecutionPanel();return;}
 if(id==MCTRL_CANCEL&&boatRadio_missionUploadState()==UPLOAD_ACTIVE){boatRadio_cancelMissionPreparation();return;}
 if(!boatRadio_missionControl((MissionControlOp)id))lv_label_set_text(executionStatus,"КОМАНДАТА Е БЛОКИРАНА");
}
// Build the mission control overlay with STOP, mission controls, manual mode and back actions.
static void showExecution(){
 if(executionPanel||!screen)return;
 executionPanel=lv_obj_create(screen);lv_obj_set_size(executionPanel,800,480);lv_obj_set_pos(executionPanel,0,0);lv_obj_set_style_bg_color(executionPanel,bg(),LV_PART_MAIN);lv_obj_set_style_bg_opa(executionPanel,LV_OPA_COVER,LV_PART_MAIN);lv_obj_clear_flag(executionPanel,LV_OBJ_FLAG_SCROLLABLE);
 label(executionPanel,"УПРАВЛЕНИЕ НА МИСИЯ",12,8,740);
 executionStatus=label(executionPanel,phaseText(),12,47,740);
 label(executionPanel,"Стартирай само при потвърдено освободен STOP и центрирани джойстици.",12,90,740);
 const char *names[]={"STOP","СТАРТ","ПАУЗА","ПРОДЪЛЖИ","ПРЕКРАТИ","ВРЕМ. РЪЧНО","РЪЧЕН РЕЖИМ","ОСВОБОДИ STOP","НАЗАД"};
 const int actions[]={0,MCTRL_START,MCTRL_PAUSE,MCTRL_RESUME,MCTRL_CANCEL,MCTRL_TEMP_OVERRIDE,MCTRL_SWITCH_MANUAL,7,8};
 for(int i=0;i<9;++i){auto *b=button(executionPanel,names[i],12+(i%3)*250,150+(i/3)*85,235,65,i==0?red():blue());lv_obj_add_event_cb(b,executionAction,LV_EVENT_CLICKED,(void*)(intptr_t)actions[i]);}
}
// Validate current status, then build a release-channel draft; no actuator runs at this stage.
static void startMission(lv_event_t *e){
 if(lv_event_get_code(e)!=LV_EVENT_CLICKED||planPanel)return;
 const MissionUploadState state=boatRadio_missionUploadState();
 if(state==UPLOAD_ACTIVE||boatRadio_missionLocked()){showExecution();return;}
 const uint32_t batteryNow=millis();
 const bool batteryFresh=telemetry.batteryPercentValid&&
   (uint32_t)(batteryNow-telemetry.batteryPercentReceivedAtMs)<=1500U&&
   telemetry.batteryVoltageValid&&(uint32_t)(batteryNow-telemetry.batteryReceivedAtMs)<=5000U;
 if(!batteryFresh){setStatus("НЯМА АКТУАЛНИ ДАННИ ЗА БАТЕРИЯ");return;}
 if(boatState.criticalBattery){setStatus("КРИТИЧНА БАТЕРИЯ — STOP");return;}
 if(boatState.lowBattery||telemetry.batteryPercent<=20){setStatus("НИСКА БАТЕРИЯ — МИСИЯТА Е БЛОКИРАНА");return;}
 if(!storageReady||!sdMissionAvailable()||selectedSlot<0||selectedSlot>=SLOT_COUNT||!slots[selectedSlot].valid||!homeValid){setStatus("НУЖНИ СА ТОЧКА И ДОМ");return;}
 const WaypointSlot &w=slots[selectedSlot];
 if(!missionStorage_validCoordinate(w.lat,w.lon)||!missionStorage_validCoordinate(homeLat,homeLon)){setStatus("НЕВАЛИДНИ КООРДИНАТИ");return;}
 draftPlan={0,lakeStorage_active(),(uint8_t)selectedSlot,0,300,
   (int32_t)llround((double)w.lat*1e7),(int32_t)llround((double)w.lon*1e7),
   (int32_t)llround((double)homeLat*1e7),(int32_t)llround((double)homeLon*1e7)};
 planMask=0;
 planPanel=lv_obj_create(screen);lv_obj_set_size(planPanel,800,480);lv_obj_set_pos(planPanel,0,0);
 lv_obj_set_style_bg_color(planPanel,bg(),LV_PART_MAIN);lv_obj_set_style_bg_opa(planPanel,LV_OPA_COVER,LV_PART_MAIN);
 lv_obj_clear_flag(planPanel,LV_OBJ_FLAG_SCROLLABLE);
 label(planPanel,"ПОДГОТОВКА НА МИСИЯ — САМО ПЛАН",12,12,740);
 label(planPanel,"Избери механизми за тази мисия. По подразбиране: всички изключени.",12,55,740);
 const char *names[4]={"ЛЯВА ЗАХРАНКА","ДЯСНА ЗАХРАНКА","ЛЯВА КУКА","ДЯСНА КУКА"};
 for(uint8_t i=0;i<4;++i){
  channelButtons[i]=button(planPanel,names[i],20+(i%2)*365,115+(i/2)*78,345,62,blue());
  lv_obj_add_event_cb(channelButtons[i],channelToggle,LV_EVENT_CLICKED,(void*)(intptr_t)i);
 }
 label(planPanel,"Зелено: избрано. Синьо: изключено. Движението остава блокирано.",12,285,740);
 lv_obj_t *ok=button(planPanel,"ПОДГОТВИ",20,355,335,65,green());
 lv_obj_add_event_cb(ok,confirmPlan,LV_EVENT_CLICKED,nullptr);
 lv_obj_t *cancel=button(planPanel,"ОТКАЗ",385,355,335,65,blue());
 lv_obj_add_event_cb(cancel,[](lv_event_t*){closePlanPanel();},LV_EVENT_CLICKED,nullptr);
}
// Close the active mission view/overlay, cancel in-flight preparation and return to its caller.
bool missionUI_close(){if(!screen||lv_screen_active()!=screen)return false;if(planPanel){closePlanPanel();return true;}if(executionPanel){closeExecutionPanel();return true;}if(boatRadio_missionUploadState()==UPLOAD_ACTIVE)boatRadio_cancelMissionPreparation();if(refreshTimer){lv_timer_delete(refreshTimer);refreshTimer=nullptr;}lv_obj_t *old=screen;screen=nullptr;statusLabel=nullptr;if(returnScreen)lv_screen_load(returnScreen);if(old)lv_obj_delete_async(old);return true;}
// Route the back button click to the view's close/cancel handling.
static void back(lv_event_t *e){if(lv_event_get_code(e)==LV_EVENT_CLICKED)missionUI_close();}
// Refresh UI telemetry and mission-state text on the periodic LVGL timer.
static void timerRefresh(lv_timer_t *t){(void)t;refresh();if(!screen)return;if(executionStatus)lv_label_set_text(executionStatus,phaseText());if(boatRadio_missionLocked()&&boatRadio_missionUploadState()!=UPLOAD_ACTIVE){setStatus(phaseText());return;}const MissionUploadState state=boatRadio_missionUploadState();switch(state){case UPLOAD_ACTIVE:setStatus("ИЗПРАЩАНЕ НА ПЛАН — НАТИСНИ ПЛАН ЗА ОТКАЗ");break;case UPLOAD_PREPARED:setStatus("ПЛАНЪТ Е ПРИЕТ — ДВИЖЕНИЕТО Е БЛОКИРАНО");break;case UPLOAD_FAILED:if(lastUploadState!=state)setStatus("ПОДГОТОВКАТА Е ПРЕКРАТЕНА / НЕПОТВЪРДЕНА");break;default:break;}lastUploadState=state;}
// Create the waypoint/home screen, attach controls and timer, then make it the active LVGL screen.
void missionUI_open(lv_obj_t *main){if(screen)return;returnScreen=main;loadPersisted();screen=lv_obj_create(nullptr);lv_obj_set_style_bg_color(screen,bg(),LV_PART_MAIN);lv_obj_remove_flag(screen,LV_OBJ_FLAG_SCROLLABLE);label(screen,"НАВИГАЦИОННИ ТОЧКИ — 16 МЕСТА",12,8,770);gpsLabel=label(screen,"ПРОВЕРКА НА GPS",12,35,770);homeLabel=label(screen,"ДОМ: НЕ Е ЗАДАДЕН",12,60,770);
 lv_obj_t *p=lv_obj_create(screen);lv_obj_set_pos(p,8,88);lv_obj_set_size(p,784,246);lv_obj_set_style_radius(p,8,LV_PART_MAIN);lv_obj_set_style_bg_color(p,panel(),LV_PART_MAIN);lv_obj_set_style_pad_all(p,5,LV_PART_MAIN);lv_obj_set_style_border_width(p,1,LV_PART_MAIN);lv_obj_set_style_border_color(p,lv_color_hex(0x2366A4),LV_PART_MAIN);label(p,"ИЗБЕРИ ТОЧКА — SD / РЕЗЕРВНО КОПИЕ",4,3,760);
 for(uint8_t i=0;i<SLOT_COUNT;i++){int col=i%4,row=i/4;int x=col*190+5,y=row*50+25;slotLabels[i]=label(p,"Т00 ПРАЗЕН",x,y,118);lv_obj_t *s=button(p,"ИЗБ.",x+122,y-5,54,34,blue());lv_obj_add_event_cb(s,selectSlot,LV_EVENT_CLICKED,(void*)(intptr_t)i);}
 selectedLabel=label(screen,"ИЗБРАНА ТОЧКА: НЯМА",12,337,770);targetMetricsLabel=label(screen,"ИЗБЕРИ ЗАПИСАНА ТОЧКА ЗА НАВИГАЦИЯ",12,358,770);lv_obj_t *save=button(screen,"ЗАПИС GPS",10,382,130,38,green());lv_obj_add_event_cb(save,saveCurrent,LV_EVENT_CLICKED,nullptr);lv_obj_t *h=button(screen,"ЗАДАЙ ДОМ",148,382,125,38,blue());lv_obj_add_event_cb(h,setHome,LV_EVENT_CLICKED,nullptr);lv_obj_t *c=button(screen,"ИЗТРИЙ",281,382,100,38,red());lv_obj_add_event_cb(c,clearSlot,LV_EVENT_CLICKED,nullptr);lv_obj_t *b=button(screen,"ЗАХРАНКА",389,382,100,38,blue());lv_obj_add_event_cb(b,toggleBait,LV_EVENT_CLICKED,nullptr);lv_obj_t *k=button(screen,"КУКА",497,382,100,38,blue());lv_obj_add_event_cb(k,toggleHook,LV_EVENT_CLICKED,nullptr);lv_obj_t *start=button(screen,"МИСИЯ",605,382,90,38,red());lv_obj_add_event_cb(start,startMission,LV_EVENT_CLICKED,nullptr);lv_obj_t *bb=button(screen,"НАЗАД",700,382,90,38,blue());lv_obj_add_event_cb(bb,back,LV_EVENT_CLICKED,nullptr);statusLabel=label(screen,"МИСИЯ — ИЗБЕРИ ТОЧКА И ДОМ",12,430,770);refresh();lv_screen_load(screen);refreshTimer=lv_timer_create(timerRefresh,250,nullptr);}
// Ensure mission data is loaded after platform setup without repeating a completed load.
void missionUI_initStorage(){if(!storageReady)loadPersisted();}
// Copy a valid waypoint's coordinates and planning markers to caller-provided output pointers.
bool missionUI_getWaypoint(uint8_t i,float *lat,float *lon,bool *bait,bool *hook){if(!storageReady||!sdMissionAvailable()||i>=SLOT_COUNT||!slots[i].valid)return false;if(lat)*lat=slots[i].lat;if(lon)*lon=slots[i].lon;if(bait)*bait=slots[i].baitMark;if(hook)*hook=slots[i].hookMark;return true;}
// Copy the saved home coordinate to non-null outputs when active storage contains a valid home.
bool missionUI_getHome(float *lat,float *lon){if(!storageReady||!sdMissionAvailable()||!homeValid)return false;if(lat)*lat=homeLat;if(lon)*lon=homeLon;return true;}
// Return the selected valid waypoint index, or -1 when no usable selection exists.
int8_t missionUI_getSelectedIndex(){return (storageReady&&sdMissionAvailable()&&selectedSlot>=0&&selectedSlot<SLOT_COUNT&&slots[selectedSlot].valid)?(int8_t)selectedSlot:-1;}

// Select and persist the next populated waypoint, skipping empty slots and blocking while locked.
void missionUI_selectNext(){if(planPanel)return;if(boatRadio_missionLocked()){setStatus("ПЪРВО ОТКАЖИ ПОДГОТОВКАТА");return;}
 if(!storageReady||!sdMissionAvailable()){setStatus("SD ГРЕШКА");return;}
 for(int n=1;n<=SLOT_COUNT;++n){
  int i=(selectedSlot+n)%SLOT_COUNT;
  if(slots[i].valid){selectedSlot=i;bool ok=persist();refresh();setStatus(ok?"ТОЧКАТА Е ИЗБРАНА":"SD ГРЕШКА");return;}
 }
 setStatus("НЯМА ЗАПИСАНИ ТОЧКИ");
}
// Report whether this LVGL screen is currently the active screen.
bool missionUI_isOpen(){return screen&&lv_screen_active()==screen;}
