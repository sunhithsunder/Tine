struct Maker:Factory{
 std::atomic<U> refs{1};
 I query(const void* id,void** p)override{if(!p)return invalid;*p=nullptr;
 if(eq(id,unknown)||eq(id,f1)||eq(id,f2)){*p=this;addRef();return ok;}return missing;}
 U addRef()override{return ++refs;}U release()override{return --refs;}
 I info(FactoryInfo* p)override{if(!p)return invalid;*p={};strcpy(p->vendor,"Tine Audio");p->flags=16;return ok;}
 I count()override{return 1;}
 I identify(I i,ClassInfo* p)override{if(i||!p)return invalid;*p={};p->id=classId;p->cardinality=0x7fffffff;strcpy(p->category,"Audio Module Class");strcpy(p->name,PRODUCT);return ok;}
 I identify2(I i,Class2* p)override{if(i||!p)return invalid;*p={};identify(i,&p->info);strcpy(p->sub,CATEGORY);strcpy(p->vendor,"Tine Audio");strcpy(p->version,"1.2.0");strcpy(p->sdk,"VST 3");return ok;}
 I create(const void* cid,const void* iid,void** p)override{if(!p)return invalid;*p=nullptr;if(!eq(cid,classId))return no;
 Plugin* q=new(std::nothrow) Plugin;if(!q)return no;I result=q->query(iid,p);q->release();return result;}
};
static Maker maker;
#ifdef __APPLE__
#define TINE_EXPORT extern "C" __attribute__((visibility("default")))
TINE_EXPORT bool bundleEntry(void*){return true;}
TINE_EXPORT bool bundleExit(){return true;}
#else
#define TINE_EXPORT extern "C" __declspec(dllexport)
TINE_EXPORT bool InitDll(){return true;}
TINE_EXPORT bool ExitDll(){return true;}
#endif
TINE_EXPORT Factory* GetPluginFactory(){maker.addRef();return &maker;}
