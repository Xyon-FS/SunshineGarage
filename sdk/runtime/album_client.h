#include "album_wire.h"
// Only the serialized photo worker waits. Never block the phone's event loop.
int sun_album_read(int pid,uint32_t photo,uint64_t image,void *dst,unsigned length,int edges) {
    static uint32_t serial;
    struct album_query q={0}, echo;
    hdr(&q.h,SUN_ALBUM,sizeof q);
    q.photo=photo; q.serial=++serial; q.length=length; q.edges=edges; q.pid=pid;
    unlink(SUN_FRAME);
    if(sendto(g_sock,&q,sizeof q,MSG_DONTWAIT,(const struct sockaddr *)&g_host,sizeof g_host)!=sizeof q)return 0;
    for(int i=0;i<120 && !phone_job_cancelled() && phone_game_pid()==pid;i++){
        usleep(4000);
        if(rename(SUN_FRAME,SUN_FRAME ".reading"))continue;
        FILE *f=fopen(SUN_FRAME ".reading","rb");
        unlink(SUN_FRAME ".reading");
        if(!f)return 0;
        uint64_t resolved=0;
        int match=fread(&echo,1,sizeof echo,f)==sizeof echo && !memcmp(&q,&echo,sizeof q);
        int ok=match && fread(&resolved,1,sizeof resolved,f)==sizeof resolved && resolved==image &&
               fread(dst,1,length,f)==length && fgetc(f)==EOF && !ferror(f);
        fclose(f);
        if(match)return ok && phone_game_pid()==pid && !phone_job_cancelled();
    }
    unlink(SUN_FRAME);
    return 0;
}
