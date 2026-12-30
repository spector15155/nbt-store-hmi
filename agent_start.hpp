// SPDX-License-Identifier: PolyForm-Noncommercial-1.0.0
#ifndef NBTPM_HMI_AGENT_START_HPP
#define NBTPM_HMI_AGENT_START_HPP
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#ifdef __QNX__
#include <spawn.h>
#endif
namespace npmagent {
inline bool running() throw(){
    int fd=open("/fs/sda1/opt/nbtpm/bt-agent.lock",O_RDWR|O_NONBLOCK);
    if(fd<0)return false;
    struct flock lock;memset(&lock,0,sizeof(lock));
    lock.l_type=F_WRLCK;lock.l_whence=SEEK_SET;
    bool held=fcntl(fd,F_GETLK,&lock)==0 && lock.l_type!=F_UNLCK;
    close(fd);return held;
}
inline bool runAgent(bool manual,bool stop) throw(){
#ifdef __QNX__
    const char* home="/fs/sda1/opt/nbtpm-bt/agent";
    struct stat s;if(lstat("/fs/sda1/opt/nbtpm-bt/autostart",&s)!=0 || !S_ISREG(s.st_mode) || s.st_uid!=0 || (s.st_mode&07777)!=0600)return false;
    if(lstat(home,&s)!=0 || !S_ISREG(s.st_mode) || s.st_uid!=0 || (s.st_mode&07777)!=0700)return false;
    int null=open("/dev/null",O_RDWR);if(null<0)return false;
    int map[]={null,null,null};inheritance inherited;memset(&inherited,0,sizeof(inherited));
    inherited.flags=SPAWN_SETGROUP|SPAWN_SETSIGMASK|SPAWN_SETSIGDEF|SPAWN_NOZOMBIE;inherited.pgroup=SPAWN_NEWPGROUP;sigemptyset(&inherited.sigmask);sigfillset(&inherited.sigdefault);
    char* args[]={(char*)home,(char*)(stop?"control":manual?"start-installed":"boot"),stop?(char*)"stop-installed":0,0};
    char* env[]={(char*)"PATH=/proc/boot:/bin:/usr/bin:/sbin:/usr/sbin",(char*)"LD_LIBRARY_PATH=/boot/lib:/lib:/usr/lib:/fs/sda0/opt/sys/lib:/opt/os/lib:/opt/core/lib:/opt/car/lib",(char*)"LC_ALL=C",0};
    const pid_t child=spawn(home,3,map,&inherited,args,env);close(null);
    return child>0;
#else
    return false;
#endif
}
inline bool startEnabledAgent(bool manual=false) throw(){return runAgent(manual,false);}
inline bool stopAgent() throw(){return runAgent(true,true);}
}
#endif
