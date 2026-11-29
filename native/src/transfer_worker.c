/* Opt-in PSNHUB hosted worker. The public connection is authenticated WSS. */
#define _DEFAULT_SOURCE
#include "transfer_worker.h"
#ifdef HUB_TRANSFER_WORKER
#include "hub.h"
#include <arpa/inet.h>
#include <curl/curl.h>
#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <poll.h>
#include <pthread.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/time.h>
#include <time.h>
#include <unistd.h>
#include "transfer_ca.h"

#define SAVE_LIMIT (128UL * 1024 * 1024)
#define CA_FILE "/data/psn-hub/transfer-ca.pem"
#define DEFAULT_BROKER "wss://psnhub-transfer.onrender.com"

typedef struct { CURL *curl; struct curl_slist *headers; curl_socket_t fd; } WebSocket;
typedef struct { char id[37]; unsigned port; } Job;
static char broker[240], bearer[220];
static atomic_int stopped, active;
static pthread_t worker;
static int running;

static int valid_host(const char *s) {
    if(strncmp(s,"wss://",6)||!isalnum((unsigned char)s[6]))return 0;
    for(s+=6;*s;s++)if(!isalnum((unsigned char)*s)&&*s!='.'&&*s!='-')return 0;
    return 1;
}

int hub_transfer_configure(int base) {
    char input[480];struct stat st;int fd=openat(base,"transfer-worker.conf",O_RDONLY|O_NOFOLLOW|O_NONBLOCK);
    if(fd<0)return 0;
    if(fstat(fd,&st)<0||!S_ISREG(st.st_mode)||(st.st_mode&077)!=0||
       st.st_size<=0||(size_t)st.st_size>=sizeof(input)){close(fd);return 0;}
    size_t used=0;
    while(used<(size_t)st.st_size){
        ssize_t n=read(fd,input+used,(size_t)st.st_size-used);
        if(n<0&&errno==EINTR)continue;
        if(n<=0){close(fd);return 0;}
        used+=(size_t)n;
    }
    close(fd);input[used]=0;
    char *lines=NULL,*first=strtok_r(input,"\r\n",&lines),*second=strtok_r(NULL,"\r\n",&lines);
    const char *host=second?first:DEFAULT_BROKER;
    const char *key=second?second:first;
    if(!host||!key||strtok_r(NULL,"\r\n",&lines)||!valid_host(host)||
       strlen(host)>=sizeof(broker)||strlen(key)<32||strlen(key)>160)return 0;
    for(const char *p=key;*p;p++)if(!isalnum((unsigned char)*p)&&*p!='-'&&*p!='_')return 0;
    if(strcmp(host,DEFAULT_BROKER)&&access(CA_FILE,R_OK)<0)return 0;
    strcpy(broker,host);
    snprintf(bearer,sizeof(bearer),"Authorization: Bearer %s",key);
    return 1;
}

static int loopback(unsigned port) {
    int fd=socket(AF_INET,SOCK_STREAM,0);
    if(fd<0)return -1;
    struct timeval timeout={8,0};
    struct sockaddr_in addr={0};addr.sin_family=AF_INET;addr.sin_port=htons((uint16_t)port);
    addr.sin_addr.s_addr=htonl(INADDR_LOOPBACK);
    setsockopt(fd,SOL_SOCKET,SO_RCVTIMEO,&timeout,sizeof(timeout));
    setsockopt(fd,SOL_SOCKET,SO_SNDTIMEO,&timeout,sizeof(timeout));
    if(connect(fd,(struct sockaddr *)&addr,sizeof(addr))<0){close(fd);return -1;}
    return fd;
}

static void ws_close(WebSocket *ws) {
    if(ws->curl)curl_easy_cleanup(ws->curl);
    curl_slist_free_all(ws->headers);
}
static int ws_open(WebSocket *ws,const char *route) {
    char url[330];
    snprintf(url,sizeof(url),"%s%s",broker,route);
    ws->curl=curl_easy_init();ws->headers=curl_slist_append(NULL,bearer);
    if(!ws->curl||!ws->headers)return -1;
    curl_easy_setopt(ws->curl,CURLOPT_URL,url);
    curl_easy_setopt(ws->curl,CURLOPT_HTTPHEADER,ws->headers);
    curl_easy_setopt(ws->curl,CURLOPT_HTTP_VERSION,CURL_HTTP_VERSION_1_1);
    curl_easy_setopt(ws->curl,CURLOPT_CONNECT_ONLY,2L);
    curl_easy_setopt(ws->curl,CURLOPT_CONNECTTIMEOUT,8L);
    curl_easy_setopt(ws->curl,CURLOPT_TIMEOUT,10L);
    curl_easy_setopt(ws->curl,CURLOPT_NOSIGNAL,1L);
    curl_easy_setopt(ws->curl,CURLOPT_PROXY,"");
    if(!strcmp(broker,DEFAULT_BROKER)){
        struct curl_blob ca={(void *)transfer_ca,sizeof(transfer_ca),CURL_BLOB_NOCOPY};
        if(curl_easy_setopt(ws->curl,CURLOPT_CAINFO_BLOB,&ca)!=CURLE_OK)return -1;
    }else if(curl_easy_setopt(ws->curl,CURLOPT_CAINFO,CA_FILE)!=CURLE_OK)return -1;
    curl_easy_setopt(ws->curl,CURLOPT_SSL_VERIFYPEER,1L);
    curl_easy_setopt(ws->curl,CURLOPT_SSL_VERIFYHOST,2L);
    if(curl_easy_perform(ws->curl)!=CURLE_OK)return -1;
    return curl_easy_getinfo(ws->curl,CURLINFO_ACTIVESOCKET,&ws->fd)==CURLE_OK?0:-1;
}

static int ws_wait(WebSocket *ws,short events,time_t deadline) {
    struct pollfd fd={ws->fd,events,0};
    while(!atomic_load(&stopped)&&(!deadline||time(NULL)<deadline)){
        int r=poll(&fd,1,500);
        if(r<0&&errno==EINTR)continue;
        if(r<0||(fd.revents&(POLLERR|POLLNVAL)))return -1;
        if(r>0)return 0;
    }
    return -1;
}

static ssize_t ws_read(WebSocket *ws,void *out,size_t size,int kind,int whole,time_t deadline) {
    while(!atomic_load(&stopped)&&(!deadline||time(NULL)<deadline)){
        size_t count=0;const struct curl_ws_frame *frame=NULL;
        CURLcode result=curl_ws_recv(ws->curl,out,size,&count,&frame);
        if(result==CURLE_AGAIN){if(ws_wait(ws,POLLIN,deadline)<0)return -1;continue;}
        if(result!=CURLE_OK||!frame||(frame->flags&CURLWS_CLOSE))return -1;
        if(frame->flags&(CURLWS_PING|CURLWS_PONG))continue;
        if(!(frame->flags&kind)||(whole&&(frame->bytesleft||frame->offset||(frame->flags&CURLWS_CONT))))return -1;
        if(count)return (ssize_t)count;
    }
    return -1;
}

static int ws_send(WebSocket *ws,const void *data,size_t size,unsigned kind,time_t deadline) {
    /* Explicit OFFSET keeps a short write in the same WebSocket frame. */
    size_t total=0;
    do{
        size_t sent=0;
        CURLcode result=curl_ws_send(ws->curl,(const unsigned char *)data+total,size-total,&sent,
            total==0?(curl_off_t)size:0,kind|CURLWS_OFFSET);
        total+=sent;
        if(total==size&&result==CURLE_OK)return 0;
        if(result!=CURLE_OK&&result!=CURLE_AGAIN)return -1;
        if(ws_wait(ws,POLLOUT,deadline)<0)return -1;
    }while(!atomic_load(&stopped)&&(!deadline||time(NULL)<deadline));
    return -1;
}

static int valid_resign(const char *path) {
    static const char prefix[]="/api/resign?aid=";
    if(strlen(path)!=sizeof(prefix)-1+16+5+8||strncmp(path,prefix,sizeof(prefix)-1))return 0;
    const char *aid=path+sizeof(prefix)-1;
    for(int i=0;i<16;i++)if(!isxdigit((unsigned char)aid[i]))return 0;
    if(strncmp(aid+16,"&uid=",5))return 0;
    for(int i=21;i<29;i++)if(!isxdigit((unsigned char)aid[i]))return 0;
    return 1;
}

/* Parse and rebuild the request so hop-by-hop headers and extra requests never reach the console. */
static int forward_http(WebSocket *ws,int fd,time_t deadline) {
    char bytes[65536],method[8],path[140],version[16],extra,*end=NULL;size_t used=0;
    while(used<16384&&!end){
        ssize_t n=ws_read(ws,bytes+used,sizeof(bytes)-used-1,CURLWS_BINARY,0,deadline);
        if(n<0)return -1;
        used+=(size_t)n;bytes[used]=0;end=strstr(bytes,"\r\n\r\n");
    }
    if(!end||end-bytes>16384)return -1;
    char *body=end+4,*line_end=strstr(bytes,"\r\n");
    if(!line_end)return -1;
    *line_end=0;
    if(sscanf(bytes,"%7s %139s %15s %c",method,path,version,&extra)!=3||strcmp(version,"HTTP/1.1"))return -1;
    int post=!strcmp(method,"POST")&&(!strcmp(path,"/api/import_encrypted")||valid_resign(path));
    int get=!strcmp(method,"GET")&&(!strcmp(path,"/api/status")||!strcmp(path,"/api/resign_download")||
        !strcmp(path,"/api/download_file?name=sce_sys%2Fparam.sfo")||!strcmp(path,"/api/unmount"));
    if(!post&&!get)return -1;
    unsigned long length=0;int have_length=0;
    for(char *line=line_end+2;line<end;){
        char *next=strstr(line,"\r\n");if(!next||next>end)return -1;*next=0;
        char *colon=strchr(line,':');if(!colon||colon==line)return -1;*colon=0;
        if(!strcasecmp(line,"Transfer-Encoding")||!strcasecmp(line,"Expect")||!strcasecmp(line,"Upgrade"))return -1;
        if(!strcasecmp(line,"Content-Length")){
            char *value=colon+1;while(*value==' '||*value=='\t')value++;
            if(have_length++||!isdigit((unsigned char)*value))return -1;
            char *tail;errno=0;length=strtoul(value,&tail,10);
            if(errno||*tail||length>SAVE_LIMIT)return -1;
        }
        line=next+2;
    }
    size_t initial=used-(size_t)(body-bytes);
    if((post&&length==0)||(get&&length!=0)||initial>length)return -1;
    char request[350];
    int n=snprintf(request,sizeof(request),"%s %s HTTP/1.1\r\nHost: localhost\r\nConnection: close\r\nContent-Length: %lu\r\n\r\n",method,path,length);
    if(n<=0||(size_t)n>=sizeof(request)||hub_write(fd,request,(size_t)n)<0||hub_write(fd,body,initial)<0)return -1;
    unsigned long remaining=length-initial;
    while(remaining){
        ssize_t count=ws_read(ws,bytes,sizeof(bytes),CURLWS_BINARY,0,deadline);
        if(count<0||(unsigned long)count>remaining||hub_write(fd,bytes,(size_t)count)<0)return -1;
        remaining-=(unsigned long)count;
    }
    unsigned long sent=0;
    while(!atomic_load(&stopped)&&(!deadline||time(NULL)<deadline)){
        ssize_t count=read(fd,bytes,sizeof(bytes));
        if(count<0&&errno==EINTR)continue;
        if(count<=0)return count==0?0:-1;
        sent+=(unsigned long)count;
        if(sent>SAVE_LIMIT+65536||ws_send(ws,bytes,(size_t)count,CURLWS_BINARY,deadline)<0)return -1;
    }
    return -1;
}

static int oracle(int fd,const unsigned char input[32],unsigned char result[40]) {
    if(hub_write(fd,input,32)<0)return -1;
    size_t used=0;
    while(used<40){
        ssize_t n=read(fd,result+used,40-used);
        if(n<0&&errno==EINTR)continue;
        if(n<=0)return -1;
        used+=(size_t)n;
    }
    return 0;
}

static void *bridge(void *argument) {
    Job job=*(Job *)argument;free(argument);
    WebSocket ws={0};char route[80];int fd=loopback(job.port);
    snprintf(route,sizeof(route),"/v1/bridge/%s",job.id);
    if(fd>=0&&ws_open(&ws,route)==0){
        time_t deadline=time(NULL)+600;
        if(job.port==8082)forward_http(&ws,fd,deadline);
        else{
            unsigned char input[32],result[40];size_t used=0;
            while(used<32){
                ssize_t n=ws_read(&ws,input+used,32-used,CURLWS_BINARY,0,deadline);
                if(n<0)break;
                used+=(size_t)n;
            }
            if(used==32&&oracle(fd,input,result)==0)ws_send(&ws,result,40,CURLWS_BINARY,deadline);
        }
        const unsigned char close_frame[]={3,232};
        ws_send(&ws,close_frame,sizeof(close_frame),CURLWS_CLOSE,time(NULL)+1);
    }
    if(fd>=0)close(fd);
    ws_close(&ws);
    atomic_fetch_sub(&active,1);
    return NULL;
}

static int helper_ready(void) {
    int save=loopback(8082),ppr=loopback(9022);int ready=0;
    if(save>=0&&ppr>=0){
        static const char status[]="GET /api/status HTTP/1.1\r\nHost: localhost\r\nConnection: close\r\n\r\n";
        char buffer[4096];unsigned char nonce[32],result[40];size_t used=0;
        arc4random_buf(nonce,sizeof(nonce));
        if(hub_write(save,status,sizeof(status)-1)==0){
            while(used<sizeof(buffer)-1){
                ssize_t n=read(save,buffer+used,sizeof(buffer)-1-used);
                if(n<0&&errno==EINTR)continue;
                if(n<=0)break;
                used+=(size_t)n;
            }
            buffer[used]=0;
            if(strstr(buffer,"\"mounted\":false")&&oracle(ppr,nonce,result)==0)
                for(size_t i=0;i<sizeof(result);i++)ready|=result[i];
        }
    }
    if(save>=0)close(save);
    if(ppr>=0)close(ppr);
    return ready!=0;
}

static int job_id(const char *id) {
    for(size_t i=0;i<36;i++)
        if((i==8||i==13||i==18||i==23)?id[i]!='-':!isxdigit((unsigned char)id[i]))return 0;
    return 1;
}

static void *run(void *unused) {
    (void)unused;
    while(!atomic_load(&stopped)){
        WebSocket ws={0};
        if(helper_ready()&&ws_open(&ws,"/v1/worker")==0){
            while(!atomic_load(&stopped)){
                char line[100];ssize_t n=ws_read(&ws,line,sizeof(line)-1,CURLWS_TEXT,1,0);
                if(n!=41)break;
                line[n]=0;
                if(!job_id(line)||line[36]!=' '||(strcmp(line+37,"8082")&&strcmp(line+37,"9022")))break;
                if(atomic_load(&active)>=4)continue;
                Job *job=calloc(1,sizeof(*job));if(!job)continue;
                memcpy(job->id,line,36);job->port=(unsigned)atoi(line+37);
                pthread_t thread;atomic_fetch_add(&active,1);
                if(pthread_create(&thread,NULL,bridge,job)==0)pthread_detach(thread);
                else{atomic_fetch_sub(&active,1);free(job);}
            }
        }
        ws_close(&ws);
        while(atomic_load(&active))sleep(1);
        for(int i=0;i<5&&!atomic_load(&stopped);i++)sleep(1);
    }
    return NULL;
}

void hub_transfer_start(void) {
    if(curl_global_init(CURL_GLOBAL_DEFAULT)!=CURLE_OK)return;
    if(pthread_create(&worker,NULL,run,NULL)==0)running=1;
    else curl_global_cleanup();
}
void hub_transfer_stop(void) {
    if(running){atomic_store(&stopped,1);pthread_join(worker,NULL);curl_global_cleanup();}
}
#endif
