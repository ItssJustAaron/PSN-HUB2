/* SPDX-License-Identifier: GPL-3.0-or-later
 * PSNH title registration follows the official SDK install_app sample.
 * Existing registrations are preserved; no automatic Store database edits.
 */
#define _DEFAULT_SOURCE
#include "integrated.h"
#include "home_icon.h"
#include <sqlite3.h>
#include <dlfcn.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>
static int manager_code,jailbreak_code,manager_ready,jailbreak_ready;
#ifndef HUB_HOST_TEST
static void trace_shortcut(const char *text){int fd=open("/data/psn-hub-shortcut-startup.log",O_WRONLY|O_CREAT|O_APPEND,0600);if(fd>=0){hub_write(fd,text,strlen(text));hub_write(fd,"\n",1);close(fd);}}
#ifndef HUB_UNIFIED_PREVIEW
static int (*app_initialize)(void);
static int installer_ready;
static int (*app_install)(const char *,const char *,void *);
static int load_installer(void){
 void *user=dlopen("libSceUserService.sprx",RTLD_LAZY);if(user){int (*initialize)(void *)=dlsym(user,"sceUserServiceInitialize");if(initialize)initialize(NULL);}
 void *app=dlopen("libSceAppInstUtil.sprx",RTLD_LAZY);if(!app)return -1;
 app_initialize=dlsym(app,"sceAppInstUtilInitialize");app_install=dlsym(app,"sceAppInstUtilAppInstallTitleDir");return app_initialize&&app_install?0:-1;
}
#endif
static int exists(sqlite3 *db,const char *title){
 sqlite3_stmt *s=NULL;int found=0;if(sqlite3_prepare_v2(db,"SELECT 1 FROM tbl_contentinfo WHERE titleId=?",-1,&s,NULL)==SQLITE_OK){sqlite3_bind_text(s,1,title,-1,SQLITE_STATIC);found=sqlite3_step(s)==SQLITE_ROW;}sqlite3_finalize(s);return found;
}
static int replaced(sqlite3 *db){
 sqlite3_stmt *s=NULL;int found=0;if(sqlite3_prepare_v2(db,"SELECT pprDeeplinkUri FROM tbl_contentinfo WHERE titleId='NPXS40047'",-1,&s,NULL)==SQLITE_OK&&sqlite3_step(s)==SQLITE_ROW){const char *url=(const char *)sqlite3_column_text(s,0);found=url&&!strcmp(url,"https://itssjustaaron.github.io/PSN-HUB2/");}sqlite3_finalize(s);return found;
}
#ifndef HUB_UNIFIED_PREVIEW
static int install(const char *id,const char *name,const char *url){
 int parent=hub_open_path("/user/app",0);if(parent<0)return -1;int title=hub_child(parent,id,1);close(parent);if(title<0)return -1;if(fchmod(title,0755)<0){close(title);return -1;}int sys=hub_child(title,"sce_sys",1);close(title);if(sys<0)return -1;if(fchmod(sys,0755)<0){close(sys);return -1;}
 char json[600];int n=snprintf(json,sizeof(json),"{\"titleId\":\"%s\",\"applicationCategoryType\":65536,\"deeplinkUri\":\"%s\",\"localizedParameters\":{\"defaultLanguage\":\"en-US\",\"en-US\":{\"titleName\":\"%s\"}}}",id,url,name);
 int result=n>0&&(size_t)n<sizeof(json)?hub_atomic(sys,"param.json",-1,(size_t)n,(unsigned char *)json,(size_t)n):-1;
 if(result==0)result=hub_atomic(sys,"icon0.png",-1,sizeof(home_icon),home_icon,sizeof(home_icon));
 if(result==0){const char *files[]={"param.json","icon0.png"};for(int i=0;i<2;i++){int fd=openat(sys,files[i],O_RDONLY|O_NOFOLLOW);if(fd<0){result=-1;break;}if(fchmod(fd,0644)<0)result=-1;close(fd);}}
 close(sys);return result<0?result:app_install(id,"/user/app/",NULL);
}
#endif
#endif
void hub_shortcuts_init(void){
#ifndef HUB_HOST_TEST
 trace_shortcut("opening read-only shortcut database");
 sqlite3 *db=NULL;if(sqlite3_open_v2("/system_data/priv/mms/app.db",&db,SQLITE_OPEN_READONLY,NULL)!=SQLITE_OK){if(db)sqlite3_close(db);manager_code=jailbreak_code=-1;return;}
 trace_shortcut("shortcut database opened");
 manager_ready=exists(db,"PSNH00001");jailbreak_ready=exists(db,"PSNH00002")||replaced(db);sqlite3_close(db);
 trace_shortcut(manager_ready&&jailbreak_ready?"existing shortcuts found":"shortcut registration is required");
#ifndef HUB_UNIFIED_PREVIEW
 if(manager_ready&&jailbreak_ready)return;int code=load_installer();if(code==0)code=app_initialize();if(code){manager_code=jailbreak_code=code;return;}
 installer_ready=1;
 if(!manager_ready){manager_code=install("PSNH00001","PSN-HUB Manager","http://127.0.0.1:8085/");manager_ready=manager_code==0;}
 if(!jailbreak_ready){jailbreak_code=install("PSNH00002","PSN-HUB JAILBREAK","https://itssjustaaron.github.io/PSN-HUB2/");jailbreak_ready=jailbreak_code==0;}
#endif
#endif
}
void hub_shortcuts_status(Buffer *b){
 buf_add(b,",\"manager\":{\"status\":\"%s\",\"stage\":\"%s\",\"code\":%d},\"jailbreak\":{\"status\":\"%s\",\"stage\":\"%s\",\"code\":%d},\"notification\":\"not sent\",\"notificationCode\":0,\"userServiceCode\":0",manager_ready?"success":"failed",manager_ready?"installed":"not registered",manager_code,jailbreak_ready?"success":"failed",jailbreak_ready?"installed or Store replacement present":"not registered",jailbreak_code);
}

#include <stdlib.h>
#include <time.h>
#include <errno.h>
#include <sys/stat.h>

#if !defined(HUB_HOST_TEST) && !defined(HUB_UNIFIED_PREVIEW)
typedef struct { char reserved[45],message[3075]; } InstallNotice;
int sceKernelSendNotificationRequest(int,InstallNotice *,size_t,int);

static int user_title(const char *id){
    return id && strlen(id)==9 && strspn(id,"ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789")==9 &&
           strncmp(id,"NPXS",4) && strncmp(id,"PSNH",4) && strncmp(id,"SCE",3);
}

static int install_folder(const char *id){
    char path[64];
    struct stat st;
    snprintf(path,sizeof(path),"/user/app/%s",id);
    if(lstat(path,&st)<0)return errno==ENOENT?0:-1;
    return S_ISDIR(st.st_mode)?1:-1;
}

static const char *uninstall_title(Buffer *b,const char *id,const char *code){
    static char pending[10],pin[7];
    static time_t issued;
    static int (*uninstall_app)(const char *);
    struct timespec now;
    if(clock_gettime(CLOCK_MONOTONIC,&now))return "Clock unavailable";
    if(!code){
        if(issued && now.tv_sec-issued<10)return "Wait ten seconds before requesting another code";
        if(!uninstall_app){
            if(!installer_ready){
                if(load_installer() || app_initialize())return "Installer unavailable";
                installer_ready=1;
            }
            void *lib=dlopen("libSceAppInstUtil.sprx",RTLD_LAZY);
            if(!lib)return "Uninstall service unavailable";
            uninstall_app=dlsym(lib,"sceAppInstUtilAppUnInstall");
            if(!uninstall_app){dlclose(lib);return "Uninstall unavailable on this firmware";}
        }
        InstallNotice notice={0};
        issued=now.tv_sec;
        pending[0]=0;
        snprintf(pin,sizeof(pin),"%06u",(unsigned)arc4random_uniform(1000000));
        snprintf(notice.message,sizeof(notice.message),"PSN-HUB: Uninstall %s? Code %s expires in 60 seconds. Never share it.",id,pin);
        if(sceKernelSendNotificationRequest(0,&notice,sizeof(notice),0))return "Could not display confirmation on PS5";
        strcpy(pending,id);
        buf_add(b,"{\"sent\":true}");
        return NULL;
    }
    int valid=!strcmp(pending,id) && now.tv_sec-issued<60 && !strcmp(code,pin);
    pending[0]=0;
    if(!valid || !uninstall_app)return "Invalid or expired code. Request a new code.";
    int rc=uninstall_app(id);
    buf_add(b,"{\"code\":%d,\"folder\":%d}",rc,install_folder(id));
    return NULL;
}
#endif

int hub_installed_icon(const char *id){
#if defined(HUB_HOST_TEST) || defined(HUB_UNIFIED_PREVIEW)
    (void)id;
    return -1;
#else
    return user_title(id) && install_folder(id)==1?hub_title_icon(id):-1;
#endif
}

const char *hub_installed(Buffer *b,const char *id,const char *code){
#if defined(HUB_HOST_TEST) || defined(HUB_UNIFIED_PREVIEW)
    (void)b;(void)id;(void)code;
    return "Installed titles require the live PS5 Manager";
#else
    sqlite3 *db=NULL;
    sqlite3_stmt *s=NULL;
    const char *error="Cannot read installed titles";
    if(id && !user_title(id))return "Protected or invalid title";
    if(sqlite3_open_v2("/system_data/priv/mms/app.db",&db,SQLITE_OPEN_READONLY,NULL)!=SQLITE_OK)goto done;
    if(id){
        error=exists(db,id) && install_folder(id)==1?NULL:"Title is no longer installed";
    }else{
        if(sqlite3_prepare_v2(db,"SELECT titleId,json_quote(coalesce(nullif(max(titleName),''),titleId)) FROM tbl_contentinfo GROUP BY titleId ORDER BY max(titleName) COLLATE NOCASE",-1,&s,NULL)!=SQLITE_OK)goto done;
        int count=0,rc;
        buf_add(b,"{\"items\":[");
        while((rc=sqlite3_step(s))==SQLITE_ROW){
            const char *key=(const char *)sqlite3_column_text(s,0);
            const char *name=(const char *)sqlite3_column_text(s,1);
            if(user_title(key) && name && install_folder(key)==1)
                buf_add(b,"%s{\"id\":\"%s\",\"name\":%s}",count++?",":"",key,name);
        }
        buf_add(b,"]}");
        if(rc==SQLITE_DONE && !b->failed)error=NULL;
    }
done:
    sqlite3_finalize(s);
    if(db)sqlite3_close(db);
    if(error || !id)return error;
    return uninstall_title(b,id,code);
#endif
}

#if !defined(HUB_HOST_TEST) && !defined(HUB_UNIFIED_PREVIEW)
#include <sys/socket.h>
#include <sys/time.h>

/* Fixed loopback operations only. ShadowMount owns the source and filesystem checks. */
static int shadow_request(Buffer *out,const char *op,const char *payload){
    int fd=hub_shadow_connect();
    if(fd<0)return -1;
    struct timeval timeout={5,0};
    setsockopt(fd,SOL_SOCKET,SO_RCVTIMEO,&timeout,sizeof(timeout));
    char request[512];
    int n=snprintf(request,sizeof(request),"POST /api/v1/games/%s HTTP/1.1\r\nHost: 127.0.0.1:10101\r\nConnection: close\r\nContent-Type: application/json\r\nContent-Length: %zu\r\n\r\n%s",op,strlen(payload),payload);
    int ok=-1;
    if(n>0 && (size_t)n<sizeof(request) && !hub_write(fd,request,(size_t)n)){
        char chunk[4097];
        while(out->len<262144 && !out->failed){
            ssize_t got=read(fd,chunk,sizeof(chunk)-1);
            if(got<0 && errno==EINTR)continue;
            if(got<=0 || memchr(chunk,0,(size_t)got))break;
            chunk[got]=0;
            buf_add(out,"%s",chunk);
            if(out->failed)break;
            char *body=strstr(out->data,"\r\n\r\n");
            if(!body)continue;
            if(strncmp(out->data,"HTTP/1.1 2",10) && strncmp(out->data,"HTTP/1.0 2",10))break;
            char *length=strstr(out->data,"\r\nContent-Length:");
            if(length && length<body && strtoul(length+17,NULL,10)>out->len-(size_t)(body+4-out->data))continue;
            body+=4;
            char *end=out->data+out->len;
            while(end>body && strchr(" \r\n\t",end[-1]))end--;
            if(end>body && end[-1]=='}' && *body=='{'){
                out->len=(size_t)(end-body);
                memmove(out->data,body,out->len);
                out->data[out->len]=0;
                ok=0;
                break;
            }
        }
    }
    close(fd);
    return ok;
}

static int shadow_info(sqlite3 *db,const char *id,char *quoted,size_t cap){
    char request[64];
    snprintf(request,sizeof(request),"{\"title_id\":\"%s\"}",id);
    Buffer response={0};
    sqlite3_stmt *s=NULL;
    int result=-1;
    const char *sql="SELECT json_quote(json_extract(?1,'$.path')) WHERE json_extract(?1,'$.status')=0"
        " AND json_extract(?1,'$.title_id')=?2 AND json_extract(?1,'$.source_type') IN ('folder','image')"
        " AND coalesce(json_extract(?1,'$.installed_pkg'),0)=0 AND coalesce(json_extract(?1,'$.can_manage_source'),1)=1"
        " AND json_extract(?1,'$.path') GLOB '/*/?*'";
    if(!shadow_request(&response,"info",request) && sqlite3_prepare_v2(db,sql,-1,&s,NULL)==SQLITE_OK){
        sqlite3_bind_text(s,1,response.data,-1,SQLITE_STATIC);
        sqlite3_bind_text(s,2,id,-1,SQLITE_STATIC);
        if(sqlite3_step(s)==SQLITE_ROW){
            const char *path=(const char *)sqlite3_column_text(s,0);
            if(path && strlen(path)<cap){strcpy(quoted,path);result=0;}
        }
    }
    sqlite3_finalize(s);
    buf_free(&response);
    return result;
}
#endif

const char *hub_shadow(Buffer *out,const char *id,const char *code,int status){
#if defined(HUB_HOST_TEST) || defined(HUB_UNIFIED_PREVIEW)
    (void)out;(void)id;(void)code;(void)status;
    return "Source removal requires the live PS5 Manager";
#else
    static char pending[10],pin[7],source[4096];
    static time_t issued;
    struct timespec now;
    if(!user_title(id) || clock_gettime(CLOCK_MONOTONIC,&now))return "Invalid source request";
    if(status)return shadow_request(out,"storage/status","{}")?"Check deletion status in ShadowMount+":NULL;
    if(code){
        int valid=!strcmp(pending,id) && now.tv_sec-issued<60 && !strcmp(code,pin);
        pending[0]=0;
        if(!valid)return "Invalid or expired source deletion code";
    }else if(issued && now.tv_sec-issued<10)return "Wait ten seconds before requesting another code";
    char path[4096];
    sqlite3 *db=NULL;
    int found=sqlite3_open_v2("/system_data/priv/mms/app.db",&db,SQLITE_OPEN_READONLY,NULL)==SQLITE_OK &&
        exists(db,id) && install_folder(id)==1 && !shadow_info(db,id,path,sizeof(path));
    if(db)sqlite3_close(db);
    if(!found)return "No manageable folder or image confirmed. Check ShadowMount+ Library on port 10101.";
    if(code){
        if(strcmp(source,path))return "Source changed. Review it again.";
        char payload[80];
        snprintf(payload,sizeof(payload),"{\"title_id\":\"%s\",\"confirm\":true}",id);
        return shadow_request(out,"delete",payload)?"Deletion unverified. Check ShadowMount+ before retrying.":NULL;
    }
    InstallNotice notice={0};
    issued=now.tv_sec;
    pending[0]=0;
    snprintf(pin,sizeof(pin),"%06u",(unsigned)arc4random_uniform(1000000));
    snprintf(notice.message,sizeof(notice.message),"PSN-HUB: Permanently DELETE source for %s? Code %s expires in 60 seconds.",id,pin);
    if(sceKernelSendNotificationRequest(0,&notice,sizeof(notice),0))return "Cannot display source deletion code";
    strcpy(pending,id);
    strcpy(source,path);
    buf_add(out,"{\"path\":%s}",source);
    return NULL;
#endif
}
