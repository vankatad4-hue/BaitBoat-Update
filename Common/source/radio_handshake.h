#pragma once
#include "radio_session_v2.h"
// All input messages require an independently root-HMAC-verified envelope.
// HELLO/CHALLENGE carry 64-bit nonces; PROOF/CONFIRM carry role-separated proofs.
// The session frame key is never sent. No legacy-session fallback.
enum SessionHandshakeMessage:uint8_t{SESSION_HELLO=10,SESSION_CHALLENGE=11,SESSION_PROOF=12,SESSION_CONFIRM=13};
enum SessionHandshakePhase:uint8_t{HS_IDLE,HS_WAIT_CHALLENGE,HS_WAIT_PROOF,HS_WAIT_CONFIRM,HS_ESTABLISHED};
struct SessionHandshakePacket{SessionHandshakeMessage type;uint8_t payload[8];};
// Serialize a session nonce as eight little-endian bytes.
inline void sessionNonceWrite(uint64_t n,uint8_t out[8]){for(unsigned i=0;i<8;++i)out[i]=(uint8_t)(n>>(8*i));}
// Decode an eight-byte little-endian session nonce.
inline uint64_t sessionNonceRead(const uint8_t in[8]){uint64_t n=0;for(unsigned i=0;i<8;++i)n|=(uint64_t)in[i]<<(8*i);return n;}
class SessionHandshake{
public:
 static constexpr uint32_t PrimaryWindowMs=8000U,BackupWindowMs=20000U;
 // Select the shorter primary-only or longer backup-configured handshake window.
 static constexpr uint32_t windowFor(bool backupConfigured){return backupConfigured?BackupWindowMs:PrimaryWindowMs;}
 // Return the handshake timeout selected when the current exchange started.
 uint32_t windowMs()const{return window_;}
 // Wipe derived keys and discard all partial handshake state.
 void reset(){radioSession_wipe(&keys_,sizeof(keys_));transcript_={};phase_=HS_IDLE;started_=0;window_=PrimaryWindowMs;}
 // Start a Remote-originated exchange with a caller-provided fresh nonce and bounded window.
 bool startRemote(uint64_t nonce,uint32_t now,uint32_t window=PrimaryWindowMs){
  if(!nonce||phase_!=HS_IDLE||!validWindow(window))return false;
  transcript_={nonce,0,1,2};started_=now;window_=window;phase_=HS_WAIT_CHALLENGE;return true;
 }
 // Expire only an in-progress exchange; IDLE and ESTABLISHED have no handshake timeout.
 bool timeout(uint32_t now)const{return phase_!=HS_IDLE&&phase_!=HS_ESTABLISHED&&uint32_t(now-started_)>=window_;}
 // Build the next Remote HELLO or role-separated PROOF packet for the current phase.
 bool remotePacket(SessionHandshakePacket &out)const{
  if(phase_==HS_WAIT_CHALLENGE){out.type=SESSION_HELLO;sessionNonceWrite(transcript_.remoteNonce,out.payload);return true;}
  if(phase_==HS_WAIT_CONFIRM){out.type=SESSION_PROOF;memcpy(out.payload,keys_.remoteProof,8);return true;}
  return false;
 }
 // Consume only an already root-authenticated challenge/confirm and advance the Remote state.
 bool remoteReceive(SessionHandshakeMessage type,const uint8_t payload[8],const uint8_t root[32],SessionHmac hmac,uint32_t now,bool valid){
  if(!valid||!payload||timeout(now))return false;
  if(type==SESSION_CHALLENGE&&phase_==HS_WAIT_CHALLENGE){
   transcript_.boatNonce=sessionNonceRead(payload);
   if(!radioSession_derive(root,transcript_,hmac,keys_)){reset();return false;}
   phase_=HS_WAIT_CONFIRM;return true;
  }
  if(type==SESSION_CONFIRM&&phase_==HS_WAIT_CONFIRM&&radioSession_verifyProof(keys_.boatProof,payload)){
   phase_=HS_ESTABLISHED;return true;
  }
  return false;
 }
 // Process a root-authenticated Remote HELLO/PROOF, emit the corresponding Boat response,
 // and report explicitly when a new frame-key epoch becomes established.
 bool boatReceive(SessionHandshakeMessage type,const uint8_t payload[8],uint64_t freshNonce,const uint8_t root[32],
                  SessionHmac hmac,uint32_t now,bool valid,SessionHandshakePacket &out,bool &newSession,uint32_t window=PrimaryWindowMs){
  newSession=false;if(!valid||!payload)return false;
  if(timeout(now))reset();
  if(type==SESSION_HELLO){
   const uint64_t remote=sessionNonceRead(payload);
   if(!remote||phase_==HS_ESTABLISHED)return false;
   if(phase_==HS_WAIT_PROOF&&remote!=transcript_.remoteNonce)return false;
   if(phase_==HS_IDLE){
    if(!validWindow(window))return false;
    transcript_={remote,freshNonce,1,2};
    if(!radioSession_derive(root,transcript_,hmac,keys_)){reset();return false;}
    started_=now;window_=window;phase_=HS_WAIT_PROOF;
   }
   if(phase_!=HS_WAIT_PROOF)return false;
   out.type=SESSION_CHALLENGE;sessionNonceWrite(transcript_.boatNonce,out.payload);return true;
  }
  if(type==SESSION_PROOF&&(phase_==HS_WAIT_PROOF||phase_==HS_ESTABLISHED)&&radioSession_verifyProof(keys_.remoteProof,payload)){
   newSession=phase_==HS_WAIT_PROOF;phase_=HS_ESTABLISHED;
   out.type=SESSION_CONFIRM;memcpy(out.payload,keys_.boatProof,8);return true;
  }
  return false;
 }
 // Report whether this peer has completed the proof/confirm exchange.
 bool established()const{return phase_==HS_ESTABLISHED;}
 // Copy the frame key only after authentication succeeds; wipe caller output on failure.
 bool frameKey(uint8_t out[32])const{
  if(!out)return false;
  if(!established()){radioSession_wipe(out,32);return false;}
  memcpy(out,keys_.frameKey,32);return true;
 }
private:
 // Restrict caller-selected timeout to the documented primary/backup windows.
 static bool validWindow(uint32_t n){return n==PrimaryWindowMs||n==BackupWindowMs;}
 RadioSessionTranscript transcript_{};RadioSessionKeys keys_{};SessionHandshakePhase phase_=HS_IDLE;uint32_t started_=0,window_=PrimaryWindowMs;
};
