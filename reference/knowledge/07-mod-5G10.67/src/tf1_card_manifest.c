/* 5G10.53: deterministic file discovery. No effect evaluation or game-memory
 * access occurs here; all contents are read on the existing startup worker. */
#include "tf1_card_manifest.h"
#include <ctype.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#ifdef TF1_HOST_TEST
#include <dirent.h>
#else
#include <pspiofilemgr.h>
#include <pspkernel.h>
#endif
static Tf1Manifest s_entries[TF1_MANIFEST_MAX];
static unsigned s_count,s_errors;
static int s_scanned;
static int safe_component(const char *s) {
    size_t i,n;
    if (!s || !(n=strlen(s)) || n>=64 || s[0]=='.') return 0;
    for(i=0;i<n;++i) if(!((s[i]>='a'&&s[i]<='z')||(s[i]>='A'&&s[i]<='Z')||
        (s[i]>='0'&&s[i]<='9')||s[i]=='_'||s[i]=='-')) return 0;
    return 1;
}
static char *strip(char *s) {
    char *end;
    while(*s==' '||*s=='\t'||*s=='\r') ++s;
    end=s+strlen(s);
    while(end>s && (end[-1]==' '||end[-1]=='\t'||end[-1]=='\r')) --end;
    *end=0;return s;
}
/* Read only root id and mode. Reject duplicate/missing declarations. Unknown
 * keys are left for the strict full custom TOML parser to validate. */
static int header(const char *data,unsigned *id,int *vanilla) {
    char row[1024];size_t i=0;int got_id=0,got_mode=0,got_schema=0;const char *multiline=NULL;
    *id=0;*vanilla=0;
    while(data[i]) {
        size_t n=0;char *s,*sep,*key,*val;unsigned long value=0;
        while(data[i] && data[i]!='\n') {
            if(n+1>=sizeof(row))return -1;
            row[n++]=data[i++];
        }
        if(data[i]=='\n')++i;
        row[n]=0;s=strip(row);
        if(multiline){if(strstr(s,multiline))multiline=NULL;continue;}
        if(!*s||*s=='#')continue;
        if(*s=='[') break; /* fields inside tables cannot override root ID */
        /* A # inside a normal quoted root string is not needed here: these
         * two fields have a strict number and one fixed literal string. */
        sep=strchr(s,'=');if(!sep)continue;
        *sep=0;key=strip(s);val=strip(sep+1);
        if(!strcmp(key,"description")) {
            const char *delimiter=!strncmp(val,"\"\"\"",3) ? "\"\"\"" :
                                  (!strncmp(val,"'''",3) ? "'''" : NULL);
            if(delimiter && !strstr(val+3,delimiter)) {multiline=delimiter;continue;}
        }
        if(!strcmp(key,"schema_version")) {
            char *tail;
            if(got_schema++ || *val!='2')return -1;
            tail=strip(val+1);
            if(*tail&&*tail!='#')return -1;
        } else if(!strcmp(key,"id")) {
            char *end;
            if(got_id++ || *val<'0'||*val>'9')return -1;
            value=strtoul(val,&end,10);
            end=strip(end);
            if((*end&&*end!='#')||value<4000||value>6957)return -1;
            *id=(unsigned)value;
        } else if(!strcmp(key,"mode")) {
            if(got_mode++)return -1;
            if(!strncmp(val,"\"vanilla_effect\"",16) &&
               (val[16]==0||val[16]=='#'||val[16]==' ')) *vanilla=1;
            else return -1; /* reserved, explicit opt-in mode */
        }
    }
    return got_id==1 && got_schema==1 && !multiline ? 0 : -1;
}
int tf1_manifest_read(const char *path,char *buf,size_t cap) {
    int n=0,k;
    if(!path||!buf||cap<2)return -1;
#ifdef TF1_HOST_TEST
    {FILE *f=fopen(path,"rb");size_t r;
     if(!f)return -1;
     r=fread(buf,1,cap,f);
     if(ferror(f)){fclose(f);return -1;}
     fclose(f);if(r==cap||r==0)return -1;n=(int)r;}
#else
    {SceUID f=sceIoOpen(path,PSP_O_RDONLY,0);
     if(f<0)return -1;
     while(n<(int)cap) {k=sceIoRead(f,buf+n,cap-(size_t)n);if(k<=0)break;n+=k;}
     sceIoClose(f);if(n<1||n>=(int)cap)return -1;}
#endif
    buf[n]=0;(void)k;return n;
}
static int compare(const void *a,const void *b) {
    const Tf1Manifest *x=(const Tf1Manifest *)a,*y=(const Tf1Manifest *)b;
    return x->id<y->id?-1:x->id>y->id?1:0;
}
static int add(const char *root,const char *dir) {
    static char buffer[TF1_MANIFEST_MAX_BYTES+1u];
    char path[256];unsigned id;int vanilla;unsigned i;
    if(!safe_component(dir))return 0; /* ignore . and unrelated files */
    if(snprintf(path,sizeof(path),"%s/%s/card.toml",root,dir)>=(int)sizeof(path))return -1;
    if(tf1_manifest_read(path,buffer,sizeof(buffer))<0)return 0; /* Lua-only legacy directories */
    if(header(buffer,&id,&vanilla))return -1;
    if(s_count>=TF1_MANIFEST_MAX)return -1;
    for(i=0;i<s_count;++i) if(s_entries[i].id==id)return -1;
    /* Numeric legacy directories remain valid only when their number matches
     * the TOML. Non-numeric paths are *not* converted to an ID. */
    {const char *p=dir;unsigned n=0,all=1;
     while(*p) {if(!isdigit((unsigned char)*p)){all=0;break;}n=n*10u+(unsigned)(*p++-'0');if(n>6957){all=0;break;}}
     if(all && n!=id)return -1;}
    s_entries[s_count].id=(uint16_t)id;
    s_entries[s_count].vanilla_effect=(uint8_t)vanilla;
    strcpy(s_entries[s_count].dirname,dir);
    ++s_count;return 1;
}
int tf1_manifest_scan_once(const char *root) {
    if(s_scanned)return (int)s_count;
    if(!root||!root[0])return -1;
    s_count=0;s_errors=0;
#ifdef TF1_HOST_TEST
    {DIR *d=opendir(root);struct dirent *e;
     if(!d)return -1;
     while((e=readdir(d))!=NULL)if(add(root,e->d_name)<0)++s_errors;
     closedir(d);}
#else
    {SceUID d=sceIoDopen(root);SceIoDirent e;
     if(d<0)return -1;
     for(;;){int r;memset(&e,0,sizeof(e));r=sceIoDread(d,&e);if(r<=0){if(r<0)++s_errors;break;}
       if(add(root,e.d_name)<0)++s_errors;}
     sceIoDclose(d);}
#endif
    qsort(s_entries,s_count,sizeof(s_entries[0]),compare);
    s_scanned=1;
    return s_errors ? -2 : (int)s_count; /* fail closed if any ambiguity */
}
unsigned tf1_manifest_count(void){return s_count;}
const Tf1Manifest *tf1_manifest_at(unsigned i){return i<s_count?&s_entries[i]:NULL;}
const Tf1Manifest *tf1_manifest_find(uint16_t id){
    unsigned lo=0,hi=s_count;
    while(lo<hi){unsigned mid=lo+(hi-lo)/2;
        if(s_entries[mid].id<id)lo=mid+1;else hi=mid;}
    return lo<s_count && s_entries[lo].id==id?&s_entries[lo]:NULL;
}
int tf1_manifest_is_vanilla_effect(uint16_t id){
    const Tf1Manifest *e=tf1_manifest_find(id);return e&&e->vanilla_effect;
}
const char *tf1_manifest_dirname(uint16_t id){
    const Tf1Manifest *e=tf1_manifest_find(id);return e?e->dirname:NULL;
}
int tf1_manifest_path(char *out,size_t cap,const char *root,uint16_t id,const char *name){
    const char *dir=tf1_manifest_dirname(id);int n;
    const char *p;
    if(!out||!root||!name||!*name||strstr(name,".."))return -1;
    for(p=name;*p;++p) if(!isalnum((unsigned char)*p) && *p!='_' && *p!='-' && *p!='.')return -1;
    if(dir)n=snprintf(out,cap,"%s/%s/%s",root,dir,name);
    else n=snprintf(out,cap,"%s/%u/%s",root,(unsigned)id,name);
    return n<0||(size_t)n>=cap?-1:0;
}
unsigned tf1_manifest_errors(void){return s_errors;}
#ifdef TF1_HOST_TEST
void tf1_manifest_test_reset(void){memset(s_entries,0,sizeof(s_entries));s_scanned=0;s_count=s_errors=0;}
#endif
