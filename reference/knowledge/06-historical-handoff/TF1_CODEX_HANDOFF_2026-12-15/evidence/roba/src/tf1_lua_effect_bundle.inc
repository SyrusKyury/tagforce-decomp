/* Worker-only multi-file G1 loading. No native registration or queue changes.
 * All files validate before one aggregate card plan is published. */
#ifdef TF1_HOST_TEST
#include <sys/stat.h>
#endif
static int bundle_name(const char *name) {
    size_t i,n=strlen(name);
    if(n<5 || n>63 || strcmp(name+n-4,".lua"))return 0;
    for(i=0;i<n-4;++i)if(!((name[i]>='a'&&name[i]<='z') ||
        (name[i]>='A'&&name[i]<='Z') || (name[i]>='0'&&name[i]<='9') ||
        name[i]=='_' || name[i]=='-'))return 0;
    return 1;
}
static int bundle_compare(const void *a,const void *b) {return strcmp(a,b);}
/* 0 absent; positive file count; negative malformed. */
static int bundle_files(const char *single,char *directory,size_t capacity,
                        char names[TF1_LUA_MAX_EFFECTS][64]) {
    const char *slash=strrchr(single,'/');
    unsigned n=0;
    if(!slash || strcmp(slash+1,"effect.lua"))return 0;
    if(snprintf(directory,capacity,"%.*s/effects",(int)(slash-single),single)>=(int)capacity)return -9;
#ifdef TF1_HOST_TEST
    {DIR *d;struct dirent *e;struct stat st;
     if(lstat(directory,&st)<0)return 0;
     if(!S_ISDIR(st.st_mode) || S_ISLNK(st.st_mode))return -9;
     d=opendir(directory);if(!d)return -9;
     while((e=readdir(d))!=NULL) {
         char path[320];
         if(!strcmp(e->d_name,".") || !strcmp(e->d_name,".."))continue;
         if(!bundle_name(e->d_name) || n>=TF1_LUA_MAX_EFFECTS ||
            snprintf(path,sizeof(path),"%s/%s",directory,e->d_name)>=(int)sizeof(path) ||
            lstat(path,&st)<0 || !S_ISREG(st.st_mode) || S_ISLNK(st.st_mode)) {closedir(d);return -9;}
         strcpy(names[n++],e->d_name);
     }
     closedir(d);}
#else
    {SceUID d;SceIoDirent e;SceIoStat st;
     if(sceIoGetstat(directory,&st)<0)return 0;
     if(!FIO_S_ISDIR(st.st_mode))return -9;
     d=sceIoDopen(directory);if(d<0)return -9;
     for(;;) {int r;memset(&e,0,sizeof(e));r=sceIoDread(d,&e);
         if(r<=0) {if(r<0){sceIoDclose(d);return -9;}break;}
         if(!strcmp(e.d_name,".") || !strcmp(e.d_name,".."))continue;
         if(!bundle_name(e.d_name) || n>=TF1_LUA_MAX_EFFECTS ||
            !FIO_S_ISREG(e.d_stat.st_mode)) {sceIoDclose(d);return -9;}
         strcpy(names[n++],e.d_name);
     }
     sceIoDclose(d);}
#endif
    if(!n)return -9;
    qsort(names,n,sizeof(names[0]),bundle_compare);
    return (int)n;
}
#if defined(TF1_LUA_RUNTIME_CTX) && defined(TF1_LUA_MINIMAL_TEST)
/* A lifecycle-only file has no native subscription or operations. */
static int lifecycle_only(lua_State *L) {
    int index = lua_gettop(L);
    int has_callback = 0;
    lua_pushnil(L);
    while (lua_next(L, index)) {
        const char *key = lua_type(L, -2) == LUA_TSTRING ? lua_tostring(L, -2) : NULL;
        if (key && (!strcmp(key, "on_duel_start") || !strcmp(key, "on_duel_end") ||
                    !strcmp(key, "on_duel_result"))) {
            has_callback = 1; /* valid_effect_table already checked its type */
        } else if (!key || strcmp(key, "card_id")) {
            lua_pop(L, 2);
            return 0;
        }
        lua_pop(L, 1);
    }
    return has_callback;
}

static int load_effect_bundle_core(uint16_t id,const char *single) {
    char names[TF1_LUA_MAX_EFFECTS][64],directory[256],path[320];
    static char source[TF1_LUA_MAX_SCRIPT_BYTES+1u];
    Tf1LuaNativeProgram aggregate;
    uint8_t effect_by_event[TF1_LUA_EVENT_CAPACITY]={0};
    size_t size=0;
    int n=bundle_files(single,directory,sizeof(directory),names),base=lua_gettop(s_vm);
    unsigned i;
    if(n<=0)return n;
    /* Coexisting formats are ambiguous; don't silently pick one. */
#ifdef TF1_HOST_TEST
    {struct stat st;if(lstat(single,&st)==0)return -9;}
#else
    {SceIoStat st;if(sceIoGetstat(single,&st)>=0)return -9;}
#endif
    if(s_count>=TF1_LUA_MAX_CARDS)return -3;
    memset(&aggregate,0,sizeof(aggregate));
    aggregate.card_id=id;aggregate.runtime_mode=1;aggregate.dynamic_condition=1;
    lua_newtable(s_vm); /* root contains the internal file table */
    lua_newtable(s_vm);
    for(i=0;i<(unsigned)n;++i) {
        Tf1LuaNativeProgram plan;unsigned code;int status;
        if(snprintf(path,sizeof(path),"%s/%s",directory,names[i])>=(int)sizeof(path))goto invalid;
        if(read_script(path,source,TF1_LUA_MAX_SCRIPT_BYTES,&size)!=1)goto invalid;
        status=luaL_loadbufferx(s_vm,source,size,path,"t");
        if(status!=LUA_OK)goto invalid;
        if(!make_environment(s_vm,id) || !lua_setupvalue(s_vm,-2,1))goto invalid;
        s_instruction_count=0;lua_sethook(s_vm,instruction_hook,LUA_MASKCOUNT,TF1_LUA_HOOK_STEP);
        status=lua_pcall(s_vm,0,1,0);lua_sethook(s_vm,NULL,0,0);
        if(status!=LUA_OK || !valid_effect_table(s_vm,id))goto invalid;
        if(lifecycle_only(s_vm)) {
            lua_rawseti(s_vm,-2,(lua_Integer)i+1);
            continue;
        }
        if(!compile_native(s_vm,id,&plan) || !plan.on_kind || !(plan.event_mask || plan.extended_event_mask) ||
           !plan.runtime_mode || (aggregate.event_mask&plan.event_mask) ||
           (aggregate.extended_event_mask&plan.extended_event_mask))goto invalid;
        if(aggregate.on_kind && aggregate.group!=plan.group)goto invalid;
        aggregate.group=plan.group;
        aggregate.on_kind|=plan.on_kind;aggregate.event_mask|=plan.event_mask;
        aggregate.extended_event_mask|=plan.extended_event_mask;
        if(plan.event_mask&TF1_LUA_EVENT_MASK_NORMAL)aggregate.observe_normal=plan.observe_normal;
        if(plan.event_mask&TF1_LUA_EVENT_MASK_FLIP)aggregate.observe_flip=plan.observe_flip;
        if(plan.event_mask&TF1_LUA_EVENT_MASK_SPECIAL)aggregate.observe_special=plan.observe_special;
        for(code=1u;code<TF1_LUA_EVENT_CAPACITY;++code) {
            if(!tf1_lua_native_subscribes(&plan,code)) continue;
            if(effect_by_event[code]) goto invalid;
            effect_by_event[code]=(uint8_t)(i+1u);
        }
        lua_rawseti(s_vm,-2,(lua_Integer)i+1);
    }
    lua_setfield(s_vm,-2,"__tf1_effects");
    s_cards[s_count].id=id;s_cards[s_count].bundle_count=(uint8_t)n;
    memcpy(s_cards[s_count].effect_by_event,effect_by_event,sizeof(effect_by_event));
    s_cards[s_count].disabled_effects=0;s_cards[s_count].callback_disabled=0;
    s_cards[s_count].registry_ref=luaL_ref(s_vm,LUA_REGISTRYINDEX);
    if(aggregate.on_kind)s_native_programs[s_native_count++]=aggregate;
    ++s_count;
    TF1_LUA_LOG("[TF1LUA] card=%u effects=%u\n",(unsigned)id,(unsigned)n);
    return 1;
invalid:
    lua_sethook(s_vm,NULL,0,0);lua_settop(s_vm,base);
    TF1_LUA_LOG("[TF1LUA] card=%u invalid effect bundle\n",(unsigned)id);
    TF1_LUA_LOG("[TF1LUA] file=%s\n",path);
    return -9;
}
/* Protect *all* bundle construction allocations, not only author callbacks. */
static int bundle_load_protected(lua_State *L) {
    uint16_t id=(uint16_t)lua_tointeger(L,1);
    const char *single=(const char*)lua_touserdata(L,2);
    int status=load_effect_bundle_core(id,single);
    lua_pushinteger(L,status);return 1;
}
static int load_effect_bundle(uint16_t id,const char *single) {
    int base=lua_gettop(s_vm),status,result;
    lua_pushcfunction(s_vm,bundle_load_protected);
    lua_pushinteger(s_vm,id);lua_pushlightuserdata(s_vm,(void*)single);
    status=lua_pcall(s_vm,2,1,0);lua_sethook(s_vm,NULL,0,0);
    if(status!=LUA_OK) {
        lua_settop(s_vm,base);
        TF1_LUA_LOG("[TF1LUA] card=%u bundle failure=%d\n",(unsigned)id,status);
        return -9;
    }
    result=(int)lua_tointeger(s_vm,-1);lua_settop(s_vm,base);return result;
}

#else
static int load_effect_bundle(uint16_t id,const char *single) {
    char names[TF1_LUA_MAX_EFFECTS][64],directory[256];
    int n=bundle_files(single,directory,sizeof(directory),names);
    (void)id;return n>0 ? -9 : n; /* unsupported configuration fails explicitly */
}
#endif
