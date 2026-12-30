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
// This module is installed only for explicit Core autostart. Some HMI builds
// load the module without constructing the headless PluginApp. Both paths
// check the private opt-in. The child checks enrollment and the service lease.
// HMI may load from sda0 before the private sda1 volume is available.
// Never wait on the loader thread. Join the worker before unloading its code.
pthread_mutex_t guard=PTHREAD_MUTEX_INITIALIZER;
pthread_t worker;
bool launched=false,waiting=false,unloading=false;
void* awaitVolume(void*){
    for(unsigned tick=1;tick<=600;++tick){
        usleep(100000);
        pthread_mutex_lock(&guard);
        if(!unloading && !launched && tick%10==0)
            launched=npmagent::startEnabledAgent();
        bool done=unloading || launched;
        pthread_mutex_unlock(&guard);
        if(done)break;
    }
    return 0;
}
__attribute__((constructor)) void moduleLoaded(){
    launched=npmagent::startEnabledAgent();
    if(!launched)waiting=pthread_create(&worker,0,awaitVolume,0)==0;
}
__attribute__((destructor)) void moduleUnloaded(){
    pthread_mutex_lock(&guard);
    unloading=true;
    pthread_mutex_unlock(&guard);
    if(waiting)pthread_join(worker,0);
}
bmw::PluginApp* create(bmw::IDispatcher& dispatcher,const char* name,
                       const bmw::Bundle& parameters,const bmw::Bundle& config) try {
    // The enabled service does not depend on RHMI model construction.
    pthread_mutex_lock(&guard);
    if(!launched)launched=npmagent::startEnabledAgent();
    pthread_mutex_unlock(&guard);
    void* memory=::operator new(sizeof(bmw::PluginApp));
    memset(memory,0,sizeof(bmw::PluginApp));
    try {
    return new(memory) bmw::PluginApp(dispatcher,
        bmw::BasicString<char>(name?name:"NpmManagerAgent"),1,0,
        bmw::RHMI_INTERFACE_VERSION_1,parameters,config);
    } catch (...) { ::operator delete(memory); return 0; }
} catch (...) { return 0; }

void destroy(void* object) try {
    if(!object)return;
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
