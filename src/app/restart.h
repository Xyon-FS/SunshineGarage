#pragma once
#include <unistd.h>
// Structural slots shared by the two historical inventory reports.
#define STORAGE_SLOT 0x7802A00Fu
#define CONTAINER_SLOT 0x8D67A626u
#define PROPERTY_SLOT 0xE99F1E83u
#define GARAGE_SLOT 0x48C26615u // slotid_garage
#define S1_SLOT 0x1142580Eu  // slotid_vehicle_1
#define SCAN_TAG "mg370a"
// Save only the digest of a verified workspace after clean release.
#define SCAN_NOTE "garage370a.sha"
static int scanner_note(int pid,uint64_t base,const void *pages,int save,const char **reason){
    if(reason)*reason="State unreadable - restart GTA";
    char path[256],tmp[256],digest[65],prior[65];
    struct sha256 sha;
    sha256_init(&sha);
    sha256_update(&sha,SCAN_TAG,sizeof SCAN_TAG-1);
    sha256_update(&sha,&pid,sizeof pid);
    sha256_update(&sha,&base,sizeof base);
    sha256_update(&sha,pages,sizeof expected);
    sha256_hex(&sha,digest);
    int size=snprintf(path,sizeof path,"%s/" SCAN_NOTE,phone_dir());
    if(size<1 || size>=250)return 0;
    if(!save){
        FILE *f=fopen(path,"rb");
        if(!f){*reason="State missing - restart GTA";return 0;}
        int ok=fread(prior,1,64,f)==64 && fgetc(f)==EOF && !ferror(f);
        if(fclose(f) || !ok)return 0;
        if(memcmp(prior,digest,64)){*reason="State mismatch - restart GTA";return 0;}
        return 1;
    }
    memcpy(tmp,path,size);
    memcpy(tmp+size,".tmp",5);
    FILE *f=fopen(tmp,"wb");
    if(!f)return 0;
    int ok=fwrite(digest,1,64,f)==64 && !fflush(f) && !fsync(fileno(f));
    if(fclose(f)||!ok||rename(tmp,path)){unlink(tmp);return 0;}
    return 1;
}
static int valid_prefix(const uint32_t pages[11][64],int count){
    const uint32_t slots[]={S0_SLOT,S1_SLOT,S2_SLOT,STORAGE_SLOT,STORAGE_SLOT,GARAGE_SLOT,CONTAINER_SLOT,PROPERTY_SLOT,DOMINATORBUGGY_SLOT,STANIER55_SLOT};
    for(int i=0;i<10;i++)for(int j=0;j<64;j++){
        if(i>=count){if(pages[i][j])return 0;continue;}
        if(j==40){if(pages[i][j]>1024)return 0;continue;}
        uint32_t value=0;
        if(j>=16 && j<32 && (j<25 || j>28))value=j==17?slots[i]:UINT32_MAX;
        if(pages[i][j]!=value)return 0;
    }
    for(int j=0;j<64;j++)if((j<16||j>=32) && pages[10][j])return 0;
    return 1;
}
static int valid_filters(const uint32_t pages[11][64]){
    return valid_prefix(pages,10);
}
