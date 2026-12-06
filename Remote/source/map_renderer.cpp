#include "map_renderer.h"
// LVGL 9.6 exposes cache invalidation in this internal header, not lvgl.h.
#include <misc/cache/instance/lv_image_cache.h>
#include "offline_map.h"
#include "map_projection.h"
#include "map_source.h"
#include "map_auto_tile_fallback.h"
#include "lake_storage.h"
#include "online_tile_cache_store.h"
#include "online_tile_client.h"
#include "online_tile_decode.h"
#include "online_tile_cache_policy.h"
#include "network_clock.h"
#include "internet_probe.h"
#include <WiFi.h>
#include <Arduino.h>
#include <math.h>
#include <string.h>
#include <stdio.h>

static constexpr uint8_t TILE_GRID_WIDTH=4,TILE_GRID_HEIGHT=4;
static constexpr uint8_t TILE_SLOTS=TILE_GRID_WIDTH*TILE_GRID_HEIGHT;
static constexpr uint8_t MIN_ZOOM=5,MAX_ZOOM=19;
struct TileSlot { int32_t x,y; uint8_t z; OfflineMapStyle style; uint16_t *pixels; lv_image_dsc_t dsc; lv_obj_t *image; bool valid,readError,onlinePixels,fallbackAttempted; uint32_t retryAt; int32_t rotation10; };
static TileSlot tiles[TILE_SLOTS]={};
static TileSlot *pendingTile=nullptr;
enum OnlineWorkStage : uint8_t { ONLINE_WORK_NONE,ONLINE_WORK_CACHE_READ,ONLINE_WORK_WAIT_HTTP,ONLINE_WORK_WAIT_DECODE_CACHE,ONLINE_WORK_WAIT_DECODE_HTTP,ONLINE_WORK_WAIT_CACHE_WRITE };
static OnlineWorkStage onlineWorkStage=ONLINE_WORK_NONE;
static online_tile_request::TileKey onlineWorkKey={};
static OnlineTileCacheRead onlineHeldRead={};
static OnlineTileClientResult onlineHeldResponse={};
static OnlineTileDecodeResult onlineHeldDecode={};
static bool onlineWritePending=false;
static bool onlineDecodeFailed=false;
static lv_obj_t *view=nullptr,*boat=nullptr,*home=nullptr,*wps[16]={},*route=nullptr,*zoomText=nullptr,*attributionLabel=nullptr,*mapStatusLabel=nullptr;
static lv_point_precise_t routePoints[2];
static uint8_t visibleOnlineSources=0U; // bit 0: online pixels, bit 1: offline fallback
static uint8_t zoomLevel=15; static OfflineMapStyle mapStyle=OFFLINE_MAP_STREET;
static double centerLat=0,centerLon=0; static bool haveCenter=false,followBoat=true;
static double viewHeadingDeg=0.0; // Zero keeps north-up until fresh compass heading is available.
static lv_point_t dragPoint={};static bool dragging=false;
static int viewW=0,viewH=0;
// Convert the current compass heading to LVGL's tenths-of-a-degree image
// rotation, normalized to the positive 0–3599 range used by the renderer.
static int32_t headingRotation10(){
 int32_t angle=(int32_t)lround(-viewHeadingDeg*10.0);
 angle%=3600;if(angle<0)angle+=3600;return angle;
}
// Supply the neutral map background shown wherever neither source has a tile.
static lv_color_t missingColor(){return lv_color_hex(0x263746);}
// Show or hide the compact status overlay, sizing it to the current viewport.
static void setMapStatus(const char *message){
 if(!mapStatusLabel)return;
 if(!message||!*message){lv_obj_add_flag(mapStatusLabel,LV_OBJ_FLAG_HIDDEN);return;}
 lv_label_set_text(mapStatusLabel,message);
 lv_obj_set_width(mapStatusLabel,viewW>16?viewW-16:viewW);
 lv_obj_set_pos(mapStatusLabel,8,8);
 lv_obj_remove_flag(mapStatusLabel,LV_OBJ_FLAG_HIDDEN);
}
// Resolve explicit source selection and AUTO fallback from current connectivity.
static bool offlineSourceSelected(){
 const MapSourceMode mode=mapSource_getMode();
 if(mode==MAP_SOURCE_ONLINE)return false;
 if(mode==MAP_SOURCE_AUTO)return !mapSource_onlineAvailable();
 return true;
}
// Hide a tile image without releasing its reusable pixels or cache entry.
static void hideTile(TileSlot &t){if(t.image)lv_obj_add_flag(t.image,LV_OBJ_FLAG_HIDDEN);}
// Cancel a tile read owned by this slot, detach LVGL, free pixels and clear
// per-slot retry/fallback state before the slot is reused for another XYZ tile.
static void releaseTile(TileSlot &t){if(pendingTile==&t){offlineMap_cancelTile();pendingTile=nullptr;}if(t.image&&t.pixels){lv_image_set_src(t.image,nullptr);lv_image_cache_drop(&t.dsc);}if(t.pixels)offlineMap_freeTile(t.pixels);t.pixels=nullptr;t.valid=false;t.readError=false;t.onlinePixels=false;t.fallbackAttempted=false;}
// Parent deletion owns the image widgets; detach sources before freeing their buffers.
// Release every backing buffer and invalidate widget pointers as the viewport dies.
static void viewportDeleted(lv_event_t *e){
 if(lv_event_get_target_obj(e)!=view)return;
 for(auto &t:tiles){releaseTile(t);t.image=nullptr;}
 view=boat=home=route=zoomText=attributionLabel=mapStatusLabel=nullptr;
 for(auto &w:wps)w=nullptr;
 haveCenter=false;followBoat=true;dragging=false;
}
// Start one incremental SD read and bind its expected XYZ/style key to a slot.
static void loadTileInto(TileSlot &t,int32_t x,int32_t y,uint8_t z){
 releaseTile(t);t.x=x;t.y=y;t.z=z;t.style=mapStyle;t.valid=true;t.retryAt=millis()+3000U;
 if(offlineMap_startTile(mapStyle,z,(uint32_t)x,(uint32_t)y))pendingTile=&t;
 else t.readError=true;
}
// Advance the one active SD read; publish its RGB565 buffer to LVGL only after
// the storage layer reports a complete tile and transfer ownership to the slot.
static void stepTile(){
 if(!pendingTile)return;
 TileSlot &t=*pendingTile;
 uint16_t *buf=nullptr;
 int result=offlineMap_stepTile(buf);
 if(result==0)return;
 pendingTile=nullptr;t.retryAt=millis()+3000U;
 if(result<0){t.readError=true;return;}
 t.readError=false;
 t.pixels=buf;
 t.onlinePixels=false;
 if(t.fallbackAttempted)t.retryAt=millis();
 memset(&t.dsc,0,sizeof(t.dsc));t.dsc.header.magic=LV_IMAGE_HEADER_MAGIC;t.dsc.header.stride=OFFLINE_MAP_TILE_SIZE*2;t.dsc.header.cf=LV_COLOR_FORMAT_RGB565;t.dsc.header.w=OFFLINE_MAP_TILE_SIZE;t.dsc.header.h=OFFLINE_MAP_TILE_SIZE;t.dsc.data_size=OFFLINE_MAP_TILE_BYTES;t.dsc.data=(const uint8_t*)buf;
 lv_image_set_src(t.image,&t.dsc);
}
// Require hotspot association, a successful internet probe and valid time for
// certificate-checked HTTPS; Wi-Fi association alone is insufficient.
static bool onlineNetworkReady(){return WiFi.status()==WL_CONNECTED&&internetProbe_getState()==INTERNET_PROBE_REACHABLE&&network_clock::valid();}
// Return the cache read slot only when this renderer owns it.
static void releaseOnlineRead(){if(onlineHeldRead.ownsCacheSlot)onlineTileCache_releaseRead(onlineHeldRead);}
// Return the HTTP response and PSRAM buffer only when this renderer owns them.
static void releaseOnlineResponse(){if(onlineHeldResponse.ownsClientSlot)onlineTileClient_releaseResult(onlineHeldResponse);}
// Abort the current map transaction, release every held worker slot and apply
// a bounded retry delay to the tile matching the active request key.
static void onlineWorkFailed(){releaseOnlineRead();releaseOnlineResponse();onlineWritePending=false;onlineWorkStage=ONLINE_WORK_NONE;for(auto &t:tiles)if(t.valid&&t.z==onlineWorkKey.zoom&&static_cast<uint32_t>(t.x)==onlineWorkKey.x&&static_cast<uint32_t>(t.y)==onlineWorkKey.y){t.readError=true;t.retryAt=millis()+5000U;}}
// Mark only the tile addressed by the active online key as temporarily failed.
static void markOnlineTileError(){for(auto &t:tiles)if(t.valid&&t.z==onlineWorkKey.zoom&&static_cast<uint32_t>(t.x)==onlineWorkKey.x&&static_cast<uint32_t>(t.y)==onlineWorkKey.y){t.readError=true;t.retryAt=millis()+5000U;}}
// Submit one HTTPS tile request, attaching cache validators only when a cache
// entry is currently leased and network prerequisites are satisfied.
static void startOnlineHttp(bool conditional){
 OnlineTileClientRequest request={};request.key=onlineWorkKey;
 if(conditional&&onlineHeldRead.ownsCacheSlot){snprintf(request.etag,sizeof(request.etag),"%s",onlineHeldRead.etag);snprintf(request.lastModified,sizeof(request.lastModified),"%s",onlineHeldRead.lastModified);}
 if(!onlineNetworkReady()||!onlineTileClient_submit(request)){onlineWorkFailed();return;}
 onlineWorkStage=ONLINE_WORK_WAIT_HTTP;
}
// Queue PNG decoding off the UI task and record which transaction state should
// resume when the decoder returns the validated RGB565 tile.
static bool startOnlineDecode(const uint8_t *png,size_t length,OnlineWorkStage stage){
 if(!onlineTileDecode_submit(onlineWorkKey,png,length))return false;
 onlineWorkStage=stage;return true;
}
// Transfer decoded pixels to the visible matching slot only while online mode
// remains selected; stale or off-screen responses remain owned by the decoder.
static void attachOnlinePixels(){
 if(!onlineHeldDecode.pixels||
    !map_auto_tile_fallback::mayDisplayOnlinePixels(
        mapSource_getMode(),mapSource_onlineAvailable()))return;
 for(auto &t:tiles){
  if(!t.valid||t.z!=onlineWorkKey.zoom||static_cast<uint32_t>(t.x)!=onlineWorkKey.x||static_cast<uint32_t>(t.y)!=onlineWorkKey.y)continue;
  if(t.image&&t.pixels){lv_image_set_src(t.image,nullptr);lv_image_cache_drop(&t.dsc);}
  if(t.pixels)offlineMap_freeTile(t.pixels);
  t.pixels=onlineHeldDecode.pixels;onlineHeldDecode.pixels=nullptr;t.readError=false;t.onlinePixels=true;t.retryAt=millis()+30000U;
  memset(&t.dsc,0,sizeof(t.dsc));t.dsc.header.magic=LV_IMAGE_HEADER_MAGIC;t.dsc.header.stride=256U*2U;t.dsc.header.cf=LV_COLOR_FORMAT_RGB565;t.dsc.header.w=256;t.dsc.header.h=256;t.dsc.data_size=256U*256U*2U;t.dsc.data=(const uint8_t*)t.pixels;
  lv_image_set_src(t.image,&t.dsc);break;
 }
}
// Advance cache lookup, HTTPS, decode, and cache-write stages without blocking
// the LVGL update loop; each stage holds at most one bounded result buffer.
static void serviceOnlineWork(){
 if(onlineWorkStage==ONLINE_WORK_CACHE_READ){
  const OnlineTileCacheState state=onlineTileCache_state();
  if(state==ONLINE_TILE_CACHE_FAILED){onlineTileCache_clearFailure();startOnlineHttp(false);return;}
  if(state!=ONLINE_TILE_CACHE_READ_READY)return;
  if(!onlineTileCache_takeRead(onlineHeldRead)){startOnlineHttp(false);return;}
  if(onlineHeldRead.action==online_tile_cache::LookupAction::USE_CACHED){
   if(startOnlineDecode(onlineHeldRead.pngData,onlineHeldRead.pngSize,ONLINE_WORK_WAIT_DECODE_CACHE))return;
   onlineWorkFailed();return;
  }
  startOnlineHttp(onlineHeldRead.action==online_tile_cache::LookupAction::REVALIDATE);return;
 }
 if(onlineWorkStage==ONLINE_WORK_WAIT_HTTP){
  if(!onlineTileClient_takeResult(onlineHeldResponse))return;
  if(onlineHeldResponse.error!=ONLINE_TILE_ERROR_NONE){onlineWorkFailed();return;}
  if(onlineHeldResponse.httpStatus==304){
   releaseOnlineRead();
   if(!onlineTileCache_revalidate304(onlineHeldResponse)){onlineWorkFailed();return;}
   releaseOnlineResponse();
   onlineWorkStage=ONLINE_WORK_CACHE_READ;
   if(!onlineTileCache_startRead(onlineWorkKey)){onlineWorkFailed();}
   return;
  }
  if(onlineHeldResponse.httpStatus!=200){onlineWorkFailed();return;}
  // A stale cache read owns the store until released; the network body is now
  // authoritative for this request, so close the read before starting a write.
  releaseOnlineRead();
  onlineDecodeFailed=false;
  if(!startOnlineDecode(onlineHeldResponse.pngData,onlineHeldResponse.pngSize,ONLINE_WORK_WAIT_DECODE_HTTP)){
   onlineDecodeFailed=true;onlineWorkFailed();
  }
  return;
 }
 if(onlineWorkStage==ONLINE_WORK_WAIT_DECODE_CACHE||onlineWorkStage==ONLINE_WORK_WAIT_DECODE_HTTP){
  if(!onlineTileDecode_takeResult(onlineHeldDecode))return;
  const OnlineWorkStage completedStage=onlineWorkStage;
  const bool decoded=onlineHeldDecode.pixels!=nullptr;
  if(decoded)attachOnlinePixels();else{onlineDecodeFailed=true;markOnlineTileError();}
  onlineTileDecode_releaseResult(onlineHeldDecode);
  if(completedStage==ONLINE_WORK_WAIT_DECODE_CACHE){
   releaseOnlineRead();onlineWorkStage=ONLINE_WORK_NONE;
   if(!decoded){
    // Drop a corrupt cache entry and fetch a clean copy instead of retrying it forever.
    (void)onlineTileCache_invalidate(onlineWorkKey);
    startOnlineHttp(false);
   }
   return;
  }
  if(decoded){
   // Persist only after the PNG decoder has validated every row and CRC.
   onlineWritePending=onlineTileCache_startWrite(onlineHeldResponse);
   if(onlineWritePending)onlineWorkStage=ONLINE_WORK_WAIT_CACHE_WRITE;
   else{releaseOnlineResponse();onlineWorkStage=ONLINE_WORK_NONE;}
  }else{
   releaseOnlineResponse();onlineWorkStage=ONLINE_WORK_NONE;markOnlineTileError();
  }
  return;
 }
 if(onlineWorkStage==ONLINE_WORK_WAIT_CACHE_WRITE){
  bool stored=false;
  if(onlineTileCache_writeReady(stored)){(void)stored;onlineWritePending=false;releaseOnlineResponse();onlineWorkStage=ONLINE_WORK_NONE;if(onlineDecodeFailed)markOnlineTileError();}
 }
}
// Start a cache-first lookup for one missing visible tile, falling back to HTTP
// only when the cache is idle/unavailable and no transaction is already active.
static bool beginOnlineWork(const online_tile_request::TileKey &key){
 if(onlineWorkStage!=ONLINE_WORK_NONE)return false;
 onlineWorkKey=key;
 if(onlineTileCache_state()==ONLINE_TILE_CACHE_IDLE&&onlineTileCache_startRead(key))onlineWorkStage=ONLINE_WORK_CACHE_READ;
 else if(onlineTileCache_state()==ONLINE_TILE_CACHE_IDLE||onlineTileCache_state()==ONLINE_TILE_CACHE_UNAVAILABLE)startOnlineHttp(false);
 else return false;
 return onlineWorkStage!=ONLINE_WORK_NONE;
}
// Load the matching installed-map tile beneath missing online coverage and
// remember that this slot should retry its network tile after the fallback.
static void loadOfflineFallback(TileSlot &t,int32_t x,int32_t y,uint8_t z){
 if(pendingTile)return;
 releaseTile(t);t.x=x;t.y=y;t.z=z;t.style=mapStyle;t.valid=true;t.fallbackAttempted=true;t.retryAt=0U;
 if(offlineMap_startTile(mapStyle,z,(uint32_t)x,(uint32_t)y))pendingTile=&t;
 else{t.readError=true;t.retryAt=millis()+5000U;}
}
// Schedule the 4×4 online viewport, retaining cached imagery and selectively
// requesting missing tiles while showing licensed offline tiles as AUTO fallback.
static void drawOnlineTiles(){
 if(!view)return;
 visibleOnlineSources=0U;
 // AUTO may have started a local fallback read before the operator selected
 // explicit ONLINE. Do not let that read publish pixels after the mode switch.
 if(mapSource_getMode()!=MAP_SOURCE_AUTO){
  if(pendingTile)releaseTile(*pendingTile);
  for(auto &t:tiles)if(!t.onlinePixels&&(t.pixels||t.fallbackAttempted))releaseTile(t);
 }
 if(pendingTile)stepTile();
 if(!haveCenter){for(auto &t:tiles)hideTile(t);setMapStatus("WAITING FOR GPS / HOME");return;}
 const MapWorldPixel c=mapProjection_toWorldPixel(centerLat,centerLon,zoomLevel);
 double minX=0,maxX=0,minY=0,maxY=0;
 for(uint8_t corner=0;corner<4;corner++){
  const double sx=(corner&1U)?viewW/2.0:-viewW/2.0,sy=(corner&2U)?viewH/2.0:-viewH/2.0;
  const MapWorldPixel offset=mapProjection_screenOffsetToWorld(sx,sy,viewHeadingDeg);
  if(!corner){minX=maxX=offset.x;minY=maxY=offset.y;}else{minX=fmin(minX,offset.x);maxX=fmax(maxX,offset.x);minY=fmin(minY,offset.y);maxY=fmax(maxY,offset.y);}
 }
 const int32_t firstX=(int32_t)floor((c.x+minX)/256.0),firstY=(int32_t)floor((c.y+minY)/256.0),lastX=(int32_t)floor((c.x+maxX)/256.0),lastY=(int32_t)floor((c.y+maxY)/256.0),n=(1L<<zoomLevel);
 const int32_t rotation=headingRotation10();bool visibleMissing=false;
 for(int dy=0;dy<TILE_GRID_HEIGHT;dy++)for(int dx=0;dx<TILE_GRID_WIDTH;dx++){
  const uint8_t idx=(uint8_t)(dy*TILE_GRID_WIDTH+dx);TileSlot &t=tiles[idx];
  const int32_t displayX=firstX+dx,ty=firstY+dy;
  if(displayX>lastX||ty>lastY||ty<0||ty>=n){hideTile(t);if(onlineWorkStage==ONLINE_WORK_NONE)releaseTile(t);continue;}
  const uint32_t tx=(uint32_t)((displayX%n+n)%n);
  if(!t.valid||t.x!=(int32_t)tx||t.y!=ty||t.z!=zoomLevel||t.style!=mapStyle){releaseTile(t);t.x=(int32_t)tx;t.y=ty;t.z=zoomLevel;t.style=mapStyle;t.valid=true;t.retryAt=0U;}
  if(t.pixels){const double dxWorld=(displayX+0.5)*256.0-c.x,dyWorld=(ty+0.5)*256.0-c.y;const MapWorldPixel screen=mapProjection_screenOffsetToWorld(dxWorld,dyWorld,-viewHeadingDeg);lv_obj_set_pos(t.image,(int)round(viewW/2.0+screen.x-128.0),(int)round(viewH/2.0+screen.y-128.0));if(t.rotation10!=rotation){lv_image_set_rotation(t.image,rotation);t.rotation10=rotation;}lv_obj_remove_flag(t.image,LV_OBJ_FLAG_HIDDEN);if(t.onlinePixels)visibleOnlineSources|=1U;else{visibleOnlineSources|=2U;visibleMissing=true;if((int32_t)(millis()-t.retryAt)>=0&&onlineWorkStage==ONLINE_WORK_NONE&&!pendingTile){online_tile_request::TileKey key={zoomLevel,tx,(uint32_t)ty};beginOnlineWork(key);}}}
  else{hideTile(t);visibleMissing=true;const bool covered=offlineMap_hasMapData()&&offlineMap_tileCovered(zoomLevel,tx,(uint32_t)ty);if(map_auto_tile_fallback::shouldLoadOfflineFallback(mapSource_getMode(),true,false,covered,t.fallbackAttempted)&&!pendingTile){loadOfflineFallback(t,(int32_t)tx,ty,zoomLevel);}else if((int32_t)(millis()-t.retryAt)>=0&&onlineWorkStage==ONLINE_WORK_NONE&&!pendingTile){online_tile_request::TileKey key={zoomLevel,tx,(uint32_t)ty};beginOnlineWork(key);}}
 }
 if(onlineWorkStage==ONLINE_WORK_NONE&&visibleMissing&&!onlineNetworkReady())setMapStatus(mapSource_onlineUnavailableReason());
 else if(onlineWorkStage==ONLINE_WORK_NONE&&visibleMissing)setMapStatus("LOADING ONLINE MAP TILES");
 else setMapStatus(nullptr);
}
// Service async results, select online/AUTO/offline policy, and draw the active
// map source while preserving the one-SD-read-per-frame budget.
static void drawTiles()
{
 if(!view)return;
 // Finish any held network/cache/decode result even after the operator switches
 // source or connectivity drops, so no worker slot or cache buffer stays owned.
 serviceOnlineWork();
 // OSM's SD cache is an HTTP cache, not an offline map pack. Explicit ONLINE
 // must stay blank when the live network path is unavailable, even if a cached
 // tile is still fresh; AUTO selects the separately licensed offline pack.
 if(mapSource_getMode()==MAP_SOURCE_ONLINE&&!mapSource_onlineAvailable()){
  visibleOnlineSources=0U;
  for(auto &t:tiles){hideTile(t);releaseTile(t);}
  setMapStatus(mapSource_onlineUnavailableReason());
  return;
 }
 if(!offlineSourceSelected()){drawOnlineTiles();return;}
 // Once AUTO falls back, or OFFLINE is selected explicitly, discard last
 // online pixels so the chosen source and its attribution stay consistent.
 for(auto &t:tiles)if(t.onlinePixels)releaseTile(t);
 if(!offlineMap_hasMapData()){for(auto&t:tiles){hideTile(t);releaseTile(t);}setMapStatus("NO OFFLINE MAP INSTALLED");return;}
 if(!haveCenter){if(pendingTile)releaseTile(*pendingTile);for(auto&t:tiles)hideTile(t);setMapStatus("WAITING FOR GPS / HOME");return;}
 const MapWorldPixel c=mapProjection_toWorldPixel(centerLat,centerLon,zoomLevel);
 // Rotate the viewport corners into map coordinates so boat-up mode loads
 // every tile that can appear after the imagery is rotated around the boat.
 double minX=0,maxX=0,minY=0,maxY=0;
 for(uint8_t corner=0;corner<4;corner++){
  const double sx=(corner&1U)?viewW/2.0:-viewW/2.0;
  const double sy=(corner&2U)?viewH/2.0:-viewH/2.0;
  const MapWorldPixel offset=mapProjection_screenOffsetToWorld(sx,sy,viewHeadingDeg);
  if(corner==0){minX=maxX=offset.x;minY=maxY=offset.y;}
  else{minX=fmin(minX,offset.x);maxX=fmax(maxX,offset.x);minY=fmin(minY,offset.y);maxY=fmax(maxY,offset.y);}
 }
 const int32_t firstX=(int32_t)floor((c.x+minX)/256.0),firstY=(int32_t)floor((c.y+minY)/256.0);
 const int32_t lastX=(int32_t)floor((c.x+maxX)/256.0),lastY=(int32_t)floor((c.y+maxY)/256.0);
 const int32_t n=(1L<<zoomLevel);
 bool coverageComplete=true;
 for(int32_t y=firstY;y<=lastY;y++){
  if(y<0||y>=n){coverageComplete=false;continue;}
  for(int32_t x=firstX;x<=lastX;x++){
   const uint32_t wrappedX=(uint32_t)((x%n+n)%n);
   if(!offlineMap_tileCovered(zoomLevel,wrappedX,(uint32_t)y))coverageComplete=false;
  }
 }
 uint8_t loadsThisUpdate=0;bool tileReadError=false;
 // Cancel requests no longer matching the current viewport before doing I/O.
 if(pendingTile){
  const int idx=(int)(pendingTile-tiles),dx=idx%TILE_GRID_WIDTH,dy=idx/TILE_GRID_WIDTH;
  const int32_t tx=firstX+dx,ty=firstY+dy;
  if(tx>lastX||ty>lastY||ty<0||ty>=n||pendingTile->x!=(tx%n+n)%n||pendingTile->y!=ty||pendingTile->z!=zoomLevel||pendingTile->style!=mapStyle)releaseTile(*pendingTile);
 }
 if(pendingTile){stepTile();loadsThisUpdate=1;}
 // At most one 4 KiB read or one file-open per renderer update.
 const int32_t rotation=headingRotation10();
 for(int dy=0;dy<TILE_GRID_HEIGHT;dy++)for(int dx=0;dx<TILE_GRID_WIDTH;dx++)
 {
  const uint8_t idx=(uint8_t)(dy*TILE_GRID_WIDTH+dx);TileSlot &t=tiles[idx];hideTile(t);
  const int32_t displayX=firstX+dx,ty=firstY+dy;if(displayX>lastX||ty>lastY||ty<0||ty>=n){releaseTile(t);continue;}
  const int32_t tileX=(displayX%n+n)%n;
  const bool matches=t.valid&&t.x==tileX&&t.y==ty&&t.z==zoomLevel&&t.style==mapStyle&&(t.pixels||pendingTile==&t||(int32_t)(millis()-t.retryAt)<0);
  if(!matches)
  {
   if(loadsThisUpdate>=1||pendingTile)continue;
   loadTileInto(t,tileX,ty,zoomLevel);++loadsThisUpdate;
  }
  if(!t.pixels){if(t.readError)tileReadError=true;continue;}
  const double worldDx=(displayX+0.5)*256.0-c.x,worldDy=(ty+0.5)*256.0-c.y;
  const MapWorldPixel screen=mapProjection_screenOffsetToWorld(worldDx,worldDy,-viewHeadingDeg);
  lv_obj_set_pos(t.image,(int)round(viewW/2.0+screen.x-128.0),(int)round(viewH/2.0+screen.y-128.0));
  if(t.rotation10!=rotation){lv_image_set_rotation(t.image,rotation);t.rotation10=rotation;}
  lv_obj_remove_flag(t.image,LV_OBJ_FLAG_HIDDEN);
 }
 setMapStatus(tileReadError?"OFFLINE TILE READ ERROR":(coverageComplete?"":"OUTSIDE INSTALLED MAP COVERAGE"));
}
// Project a geographic coordinate into viewport pixels, taking the shortest
// wrapped longitude path and applying the current north-up/boat-up transform.
static bool projectPoint(float lat,float lon,int &x,int &y){
 if(!haveCenter)return false;MapWorldPixel c=mapProjection_toWorldPixel(centerLat,centerLon,zoomLevel),p=mapProjection_toWorldPixel(lat,lon,zoomLevel);
 double dx=p.x-c.x,dy=p.y-c.y;if(dx>=(double)(1UL<<zoomLevel)*256/2)dx-=((double)(1UL<<zoomLevel)*256);if(dx< -((double)(1UL<<zoomLevel)*256/2))dx+=((double)(1UL<<zoomLevel)*256);
 const MapWorldPixel screen=mapProjection_screenOffsetToWorld(dx,dy,-viewHeadingDeg);
 x=(int)round(viewW/2.0+screen.x);y=(int)round(viewH/2.0+screen.y);return x>=-24&&x<=viewW+24&&y>=-24&&y<=viewH+24;
}
// Track a pointer drag and pan the geographic center in screen-relative pixels;
// dragging also disables automatic boat-follow until recenter is requested.
static void panEvent(lv_event_t *e){
 if(!haveCenter)return;
 lv_indev_t *indev=lv_indev_active();if(!indev)return;
 lv_point_t p;lv_indev_get_point(indev,&p);
 if(lv_event_get_code(e)==LV_EVENT_PRESSED){dragPoint=p;dragging=true;return;}
 if(lv_event_get_code(e)==LV_EVENT_RELEASED||lv_event_get_code(e)==LV_EVENT_PRESS_LOST){dragging=false;return;}
 if(!dragging)return;
 int dx=p.x-dragPoint.x,dy=p.y-dragPoint.y;
 if(dx||dy){followBoat=false;const MapWorldPixel world=mapProjection_screenOffsetToWorld(dx,dy,viewHeadingDeg);mapProjection_pan(centerLat,centerLon,zoomLevel,-world.x,-world.y);dragPoint=p;}
}
// Create the map's tile and overlay widgets under the supplied LVGL viewport,
// install pointer/lifetime callbacks, and restore the previously saved zoom.
void mapRenderer_create(lv_obj_t *viewport){
 if(!viewport||view)return;
 view=viewport;lv_obj_add_event_cb(view,viewportDeleted,LV_EVENT_DELETE,nullptr);zoomLevel=lakeStorage_getZoom();viewW=lv_obj_get_width(view);viewH=lv_obj_get_height(view);
 lv_obj_set_style_bg_color(view,missingColor(),LV_PART_MAIN);lv_obj_set_style_pad_all(view,0,LV_PART_MAIN);lv_obj_set_style_clip_corner(view,true,LV_PART_MAIN);lv_obj_clear_flag(view,LV_OBJ_FLAG_SCROLLABLE);lv_obj_add_flag(view,LV_OBJ_FLAG_CLICKABLE);
 lv_obj_add_event_cb(view,panEvent,LV_EVENT_PRESSED,nullptr);lv_obj_add_event_cb(view,panEvent,LV_EVENT_PRESSING,nullptr);lv_obj_add_event_cb(view,panEvent,LV_EVENT_RELEASED,nullptr);lv_obj_add_event_cb(view,panEvent,LV_EVENT_PRESS_LOST,nullptr);
 for(uint8_t i=0;i<TILE_SLOTS;i++){tiles[i].image=lv_image_create(view);lv_obj_set_size(tiles[i].image,256,256);lv_obj_add_flag(tiles[i].image,LV_OBJ_FLAG_HIDDEN);tiles[i].valid=false;}
 route=lv_line_create(view);lv_line_set_points(route,routePoints,2);lv_obj_set_style_line_color(route,lv_color_hex(0xFFB300),LV_PART_MAIN);lv_obj_set_style_line_width(route,3,LV_PART_MAIN);lv_obj_set_style_line_opa(route,LV_OPA_COVER,LV_PART_MAIN);lv_obj_add_flag(route,LV_OBJ_FLAG_HIDDEN);
 boat=lv_label_create(view);lv_label_set_text(boat,"▲");lv_obj_set_style_text_color(boat,lv_color_hex(0x00D5FF),LV_PART_MAIN);lv_obj_set_style_text_font(boat,LV_FONT_DEFAULT,LV_PART_MAIN);lv_obj_add_flag(boat,LV_OBJ_FLAG_HIDDEN);
 home=lv_label_create(view);lv_label_set_text(home,"H");lv_obj_set_style_text_color(home,lv_color_hex(0xFFD740),LV_PART_MAIN);lv_obj_set_style_bg_color(home,lv_color_hex(0x162A38),LV_PART_MAIN);lv_obj_set_style_bg_opa(home,LV_OPA_COVER,LV_PART_MAIN);lv_obj_add_flag(home,LV_OBJ_FLAG_HIDDEN);
 for(uint8_t i=0;i<16;i++){wps[i]=lv_label_create(view);lv_label_set_text(wps[i],"WP");lv_obj_set_style_text_color(wps[i],lv_color_hex(0x7CFC00),LV_PART_MAIN);lv_obj_set_style_bg_color(wps[i],lv_color_hex(0x162A38),LV_PART_MAIN);lv_obj_set_style_bg_opa(wps[i],LV_OPA_COVER,LV_PART_MAIN);lv_obj_set_style_pad_all(wps[i],2,LV_PART_MAIN);lv_obj_add_flag(wps[i],LV_OBJ_FLAG_HIDDEN);}
 attributionLabel=lv_label_create(view);lv_obj_set_style_text_color(attributionLabel,lv_color_hex(0xFFFFFF),LV_PART_MAIN);lv_obj_set_style_bg_color(attributionLabel,lv_color_hex(0x101820),LV_PART_MAIN);lv_obj_set_style_bg_opa(attributionLabel,LV_OPA_80,LV_PART_MAIN);lv_obj_set_style_pad_all(attributionLabel,2,LV_PART_MAIN);lv_label_set_long_mode(attributionLabel,LV_LABEL_LONG_DOT);lv_obj_add_flag(attributionLabel,LV_OBJ_FLAG_HIDDEN);
 mapStatusLabel=lv_label_create(view);lv_obj_set_style_text_color(mapStatusLabel,lv_color_hex(0xFFFFFF),LV_PART_MAIN);lv_obj_set_style_bg_color(mapStatusLabel,lv_color_hex(0x101820),LV_PART_MAIN);lv_obj_set_style_bg_opa(mapStatusLabel,LV_OPA_90,LV_PART_MAIN);lv_obj_set_style_pad_all(mapStatusLabel,5,LV_PART_MAIN);lv_label_set_long_mode(mapStatusLabel,LV_LABEL_LONG_DOT);lv_obj_add_flag(mapStatusLabel,LV_OBJ_FLAG_HIDDEN);
}
// Refresh the map center, tile source, boat/home/waypoint markers and selected
// route from the latest Remote telemetry and mission state.
void mapRenderer_update(bool gpsValid,float boatLat,float boatLon,bool headingValid,float heading,bool homeValid,float homeLat,float homeLon,const MapRendererWaypoint *waypoints,uint8_t selectedIndex,bool returnHome){
 if(!view)return;
 const double nextHeading=headingValid&&isfinite(heading)&&heading>=0.0f&&heading<360.0f?heading:0.0;
 const bool headingChanged=fabs(nextHeading-viewHeadingDeg)>=0.25;
 viewHeadingDeg=nextHeading;
 if(offlineMap_hasMapData()&&mapStyle!=offlineMap_getStyle()){mapStyle=offlineMap_getStyle();for(auto&t:tiles)releaseTile(t);}
 if(followBoat)haveCenter=false;viewW=lv_obj_get_width(view);viewH=lv_obj_get_height(view);bool validCenter=gpsValid;if(!followBoat&&haveCenter){}else if(validCenter){centerLat=boatLat;centerLon=boatLon;haveCenter=true;}else if(homeValid){centerLat=homeLat;centerLon=homeLon;haveCenter=true;}else{for(uint8_t i=0;i<16;i++)if(waypoints&&waypoints[i].valid){centerLat=waypoints[i].lat;centerLon=waypoints[i].lon;haveCenter=true;break;}}
 if(headingChanged){const int32_t rotation=headingRotation10();for(auto &t:tiles)if(t.image&&t.pixels){lv_image_set_rotation(t.image,rotation);t.rotation10=rotation;}}
 drawTiles();
 if(attributionLabel){
  char attribution[128]={0};
  if(offlineSourceSelected())offlineMap_getAttribution(attribution,sizeof(attribution));
  else if(visibleOnlineSources&1U){
   snprintf(attribution,sizeof(attribution),"© OpenStreetMap contributors · openstreetmap.org/copyright");
   if(visibleOnlineSources&2U){char offlineAttribution[96]={0};if(offlineMap_getAttribution(offlineAttribution,sizeof(offlineAttribution))){size_t used=strlen(attribution);snprintf(attribution+used,sizeof(attribution)-used," · offline: %.80s",offlineAttribution);}}
  }else if(visibleOnlineSources&2U)offlineMap_getAttribution(attribution,sizeof(attribution));
  if(attribution[0]){lv_label_set_text(attributionLabel,attribution);lv_obj_set_size(attributionLabel,viewW,20);lv_obj_set_pos(attributionLabel,0,viewH-20);lv_obj_remove_flag(attributionLabel,LV_OBJ_FLAG_HIDDEN);}
  else lv_obj_add_flag(attributionLabel,LV_OBJ_FLAG_HIDDEN);
 }
 if(gpsValid){int x,y;if(projectPoint(boatLat,boatLon,x,y)){lv_obj_set_pos(boat,x-10,y-12);lv_obj_remove_flag(boat,LV_OBJ_FLAG_HIDDEN);}else lv_obj_add_flag(boat,LV_OBJ_FLAG_HIDDEN);}else lv_obj_add_flag(boat,LV_OBJ_FLAG_HIDDEN);
 if(homeValid){int x,y;if(projectPoint(homeLat,homeLon,x,y)){lv_obj_set_pos(home,x-6,y-8);lv_obj_remove_flag(home,LV_OBJ_FLAG_HIDDEN);}else lv_obj_add_flag(home,LV_OBJ_FLAG_HIDDEN);}else lv_obj_add_flag(home,LV_OBJ_FLAG_HIDDEN);
 for(uint8_t i=0;i<16;i++){if(waypoints&&waypoints[i].valid){char text[12];snprintf(text,sizeof(text),"W%02u%s%s",i+1,waypoints[i].bait?"B":"",waypoints[i].hook?"H":"");lv_label_set_text(wps[i],text);int x,y;if(projectPoint(waypoints[i].lat,waypoints[i].lon,x,y)){lv_obj_set_pos(wps[i],x-8,y-8);lv_obj_remove_flag(wps[i],LV_OBJ_FLAG_HIDDEN);}else lv_obj_add_flag(wps[i],LV_OBJ_FLAG_HIDDEN);}else lv_obj_add_flag(wps[i],LV_OBJ_FLAG_HIDDEN);}
 int boatX=0,boatY=0;bool boatVisible=gpsValid&&projectPoint(boatLat,boatLon,boatX,boatY);routePoints[0].x=boatX;routePoints[0].y=boatY;bool target=false;float targetLat=0,targetLon=0;
 if(returnHome&&homeValid){target=true;targetLat=homeLat;targetLon=homeLon;}else if(selectedIndex<16&&waypoints&&waypoints[selectedIndex].valid){target=true;targetLat=waypoints[selectedIndex].lat;targetLon=waypoints[selectedIndex].lon;}
 if(boatVisible&&target){int x,y;if(projectPoint(targetLat,targetLon,x,y)){routePoints[1].x=x;routePoints[1].y=y;lv_line_set_points(route,routePoints,2);lv_obj_remove_flag(route,LV_OBJ_FLAG_HIDDEN);}else lv_obj_add_flag(route,LV_OBJ_FLAG_HIDDEN);}else lv_obj_add_flag(route,LV_OBJ_FLAG_HIDDEN);
}
// Increase zoom within the supported tile range, persist it and discard tiles
// whose XYZ keys are no longer valid at the new level.
void mapRenderer_zoomIn(){if(zoomLevel<MAX_ZOOM){zoomLevel++;lakeStorage_setZoom(zoomLevel);for(auto&t:tiles)releaseTile(t);drawTiles();}}
// Decrease zoom within the supported tile range, persist it and reload the view.
void mapRenderer_zoomOut(){if(zoomLevel>MIN_ZOOM){zoomLevel--;lakeStorage_setZoom(zoomLevel);for(auto&t:tiles)releaseTile(t);drawTiles();}}
// Return the currently selected map zoom level for menu/status display.
uint8_t mapRenderer_getZoom(){return zoomLevel;}
// Change map style and invalidate the slot cache so tiles from another style
// are never left visible under the new selection.
void mapRenderer_setStyle(OfflineMapStyle style){if(style!=mapStyle){mapStyle=style;for(auto&t:tiles)releaseTile(t);drawTiles();}}

// Invalidate all tile slots after a map pack, source or cache operation changes.
void mapRenderer_invalidateTiles(){for(auto&t:tiles)releaseTile(t);drawTiles();}

// Restore follow-boat defaults and persisted zoom, clear tile and overlay state,
// and reset image rotation before the map profile is reused.
void mapRenderer_resetProfile(){haveCenter=false;followBoat=true;dragging=false;viewHeadingDeg=0.0;zoomLevel=lakeStorage_getZoom();for(auto&t:tiles){releaseTile(t);hideTile(t);t.rotation10=-1;}if(route)lv_obj_add_flag(route,LV_OBJ_FLAG_HIDDEN);if(home)lv_obj_add_flag(home,LV_OBJ_FLAG_HIDDEN);for(auto *w:wps)if(w)lv_obj_add_flag(w,LV_OBJ_FLAG_HIDDEN);}

// Re-enable automatic centering on the boat and end any pointer-drag gesture.
void mapRenderer_recenter(){followBoat=true;dragging=false;}

