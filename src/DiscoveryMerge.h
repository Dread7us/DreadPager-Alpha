// SPDX-License-Identifier: GPL-3.0-or-later
#pragma once
#include "AssetCatalog.h"
// Transport-independent, optimistic catalog updates. Names never establish identity.
namespace dreadlink {
using dreadassets::Asset;using dreadassets::Catalog;using dreadassets::Kind;
enum class MergeResult {Unchanged,Added,Updated,Conflict,Invalid,Full,MissingBase};
inline bool sameNames(const Asset &a,const Asset &b){return !strcmp(a.name,b.name)&&!strcmp(a.tag,b.tag)&&!strcmp(a.notes,b.notes);}
inline bool validRecord(const Asset &a){
 if(!memchr(a.name,0,sizeof(a.name))||!memchr(a.tag,0,sizeof(a.tag))||!memchr(a.notes,0,sizeof(a.notes))||!dreadassets::labelValid(a.name,32,true)||!dreadassets::labelValid(a.tag,24)||!dreadassets::labelValid(a.notes,48)||!a.identifierCount||a.identifierCount>dreadassets::MaxIdentifiers)return false;
 for(unsigned i=0;i<a.identifierCount;i++){char key[81];auto &id=a.identifiers[i];if(!memchr(id.value,0,sizeof(id.value))||unsigned(id.hint)>4||!dreadassets::normalize(id.kind,id.value,key,sizeof(key))||strcmp(id.value,key))return false;for(unsigned j=0;j<i;j++)if(id.kind==a.identifiers[j].kind&&!strcmp(id.value,a.identifiers[j].value))return false;}
 return true;
}
inline bool contains(const Asset &a,Kind kind,const char *key){for(unsigned i=0;i<a.identifierCount;i++)if(a.identifiers[i].kind==kind&&!strcmp(a.identifiers[i].value,key))return true;return false;}
inline bool sameIdentitySet(const Asset &a,const Asset &b){if(a.identifierCount!=b.identifierCount)return false;for(unsigned i=0;i<a.identifierCount;i++)if(!contains(b,a.identifiers[i].kind,a.identifiers[i].value))return false;return true;}
// A base snapshot is compared in full, rather than trusting clocks or local IDs.
// Observations and receiver RSSI are deliberately excluded from name edits.
inline bool sameEditable(const Asset &a,const Asset &b){return sameNames(a,b)&&sameIdentitySet(a,b);}
inline MergeResult merge(Catalog &candidate,const Asset &incoming,const Asset *base=nullptr){
 if(!validRecord(incoming)||(base&&!validRecord(*base)))return MergeResult::Invalid;
 int found=-1;
 for(unsigned i=0;i<incoming.identifierCount;i++){auto &id=incoming.identifiers[i];int index=candidate.find(id.kind,id.value);if(index>=0){if(found>=0&&found!=index)return MergeResult::Conflict;found=index;}}
 if(found<0){
  if(base)return MergeResult::MissingBase;
  if(candidate.count>=dreadassets::MaxAssets)return MergeResult::Full;
  int index=candidate.create(incoming.name,incoming.tag,incoming.notes);if(index<0)return MergeResult::Full;
  for(unsigned i=0;i<incoming.identifierCount;i++){auto &id=incoming.identifiers[i];candidate.addIdentifier(index,id.kind,id.value,id.hint);}
  return MergeResult::Added;
 }
 auto &local=candidate.assets[found];
 if(sameEditable(local,incoming))return MergeResult::Unchanged;
 if(!base||!sameEditable(local,*base))return MergeResult::Conflict;
 // The incoming update must retain every established identifier. Unlink/deletion
 // is a separate, explicit local action, never an automatic sync side effect.
 for(unsigned i=0;i<local.identifierCount;i++)if(!contains(incoming,local.identifiers[i].kind,local.identifiers[i].value))return MergeResult::Conflict;
 if(incoming.identifierCount>dreadassets::MaxIdentifiers)return MergeResult::Full;
 candidate.rename(found,incoming.name,incoming.tag,incoming.notes);
 for(unsigned i=0;i<incoming.identifierCount;i++){auto &id=incoming.identifiers[i];candidate.addIdentifier(found,id.kind,id.value,id.hint);}
 return MergeResult::Updated;
}
}
