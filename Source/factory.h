struct Maker:Factory{
 long refs=1;
 I query(const void* id,void** p)override{if(!p)return invalid;*p=nullptr;
 if(eq(id,unknown)||eq(id,f1)||eq(id,f2)){*p=this;addRef();return ok;}return missing;}
 U addRef()override{return _InterlockedIncrement(&refs);}U release()override{return _InterlockedDecrement(&refs);}
 I info(FactoryInfo* p)override{if(!p)return invalid;*p={};strcpy(p->vendor,"Tine Audio");p->flags=16;return ok;}
 I count()override{return 1;}
 I identify(I i,ClassInfo* p)override{if(i||!p)return invalid;*p={};p->id=classId;p->cardinality=0x7fffffff;strcpy(p->category,"Audio Module Class");strcpy(p->name,PRODUCT);return ok;}
 I identify2(I i,Class2* p)override{if(i||!p)return invalid;*p={};identify(i,&p->info);strcpy(p->sub,CATEGORY);strcpy(p->vendor,"Tine Audio");strcpy(p->version,"1.1.0");strcpy(p->sdk,"VST 3");return ok;}
 I create(const void* cid,const void* iid,void** p)override{if(!p)return invalid;*p=nullptr;if(!eq(cid,classId))return no;
 Plugin* q=new(std::nothrow) Plugin;if(!q)return no;I result=q->query(iid,p);q->release();return result;}
};
static Maker maker;
extern "C" __declspec(dllexport) Factory* GetPluginFactory(){maker.addRef();return &maker;}
extern "C" __declspec(dllexport) bool InitDll(){return true;}
extern "C" __declspec(dllexport) bool ExitDll(){return true;}

