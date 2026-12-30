// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
#include "framework.hpp"
#include <stdint.h>
#include <new>
#include <string.h>
#include <signal.h>
#include <pthread.h>
#include <unistd.h>
#include "agent_start.hpp"

namespace {
// A discovery dlopen must not launch Core. Start only from the App factory.
pthread_mutex_t guard=PTHREAD_MUTEX_INITIALIZER;
pthread_t worker;
bool waiting=false,unloading=false;
void* awaitVolume(void*){
    for(unsigned tick=0;tick<600;++tick){
        pthread_mutex_lock(&guard);
        bool done=unloading;
        pthread_mutex_unlock(&guard);
        if(done || (tick%10==0 && npmagent::startEnabledAgent()))break;
        usleep(100000);
    }
    return 0;
}
void beginBoot(){
    if(waiting)return;
    unloading=false;
    waiting=pthread_create(&worker,0,awaitVolume,0)==0;
    if(!waiting)npmagent::startEnabledAgent();
}
void endBoot(){
    pthread_mutex_lock(&guard);
    unloading=true;
    pthread_mutex_unlock(&guard);
    if(waiting)pthread_join(worker,0);
    waiting=false;
}
void* methods[36];
bmw::PluginApp* active=0;
bool refresh(void* context,const bmw::Parcel&) try {
    static_cast<bmw::PluginApp*>(context)->updateModel(14,npmagent::running()?"Bluetooth agent running":"Bluetooth agent stopped");
    return true;
} catch(...){return false;}
bool start(void* context,const bmw::Parcel& parcel) try {
    if(npmagent::running())return refresh(context,parcel);
    bool ok=npmagent::startEnabledAgent(true);
    static_cast<bmw::PluginApp*>(context)->updateModel(14,ok?"Start requested":"Cannot start Core");
    return ok;
} catch(...){return false;}
bool init(bmw::PluginApp* app) try {
    if(!app->onInit())return false;
    bmw::ActionDelegate action={app,&start};app->addHandler(130,action);
    bmw::ActionDelegate focus={app,&refresh};app->addHandler(10,1,focus);
    return true;
} catch(...){return false;}
bmw::PluginApp* create(bmw::IDispatcher& dispatcher,const char* name,
                       const bmw::Bundle& parameters,const bmw::Bundle& config) try {
    if(active)return 0;
    void* memory=::operator new(sizeof(bmw::PluginApp));
    memset(memory,0,sizeof(bmw::PluginApp));
    try {
    active=new(memory) bmw::PluginApp(dispatcher,
        bmw::BasicString<char>(name?name:"NpmManagerAgent"),1,0,
        bmw::RHMI_INTERFACE_VERSION_1,parameters,config);
    } catch (...) { ::operator delete(memory); return 0; }
    void** base=*reinterpret_cast<void***>(active);
    memcpy(methods,base-2,sizeof(methods));
    methods[24]=reinterpret_cast<void*>(&init);
    *reinterpret_cast<void***>(active)=methods+2;
    beginBoot();
    return active;
} catch (...) { return 0; }

void destroy(void* object) try {
    if(!object || object!=active)return;
    endBoot();active=0;
    void** methods=*reinterpret_cast<void***>(object);
    reinterpret_cast<void(*)(void*)>(methods[1])(object);
} catch (...) {}
}

extern "C" {
struct AgentEntry {
    uint16_t major,minor; const char *name,*vendor; uint32_t rhmi;
    bmw::PluginApp* (*create)(bmw::IDispatcher&,const char*,const bmw::Bundle&,const bmw::Bundle&);
    void (*release)(void*);
};
__attribute__((visibility("default"))) AgentEntry pluginAppInfo={1,0,"NBT Bluetooth","NBT-PM",1,&create,&destroy};
}
